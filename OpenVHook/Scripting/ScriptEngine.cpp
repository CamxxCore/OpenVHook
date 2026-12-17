#include "ScriptEngine.h"
#include "..\Input\InputHook.h"
#include "..\Utility\Log.h"

using namespace Utility;

ScriptEngine & ScriptEngine::Get() {

	static ScriptEngine & engine = GetGameImage().id == GameId::GTAVI ? GetVersionVI() : GetVersionV();
	return engine;
}

StartupStatus ScriptEngine::Run( Step step ) {

	switch ( step ) {
		case Step::AttachInput:		return InputHook::Attach();
		// Plugins run without an overlay, so a failure here does not end startup.
		case Step::HookOverlay:		return GetOverlay().Hook() == StartupStatus::Pending ? StartupStatus::Pending : StartupStatus::Done;
		case Step::Initialize:		return Initialize() ? StartupStatus::Done : StartupStatus::Failed;
		case Step::AwaitRuntime:	return IsRuntimeReady() ? StartupStatus::Done : StartupStatus::Pending;
		case Step::Attach:			return Attach() ? StartupStatus::Done : StartupStatus::Failed;
		default:					return StartupStatus::Done;
	}
}

void ScriptEngine::Update() {

	static const char * const stepNames[] = { "", "attach to the title's window", "hook the overlay", "find the script runtime", "wait for the script runtime", "attach to the script runtime" };

	const Step step = m_step;
	if ( step == Step::Failed || step == Step::Running ) {
		return;
	}

	switch ( Run( step ) ) {

		case StartupStatus::Pending:
			break;

		case StartupStatus::Failed:
			LOG_ERROR( "Startup stopped: unable to %s", stepNames[static_cast<int>( step )] );
			m_step = Step::Failed;
			break;

		case StartupStatus::Done:
			m_step = static_cast<Step>( static_cast<int>( step ) + 1 );
			if ( m_step == Step::Running ) {
				LOG_PRINT( "Initialization finished" );
			}
			break;
	}
}

namespace {

	struct NativeFault {
		DWORD		code;
		uintptr_t	address;
		uintptr_t	access;
		uintptr_t	target;
		uintptr_t	imageOffset;
	};

	int RecordNativeFault( const EXCEPTION_POINTERS * exception, NativeFault & fault ) {

		const EXCEPTION_RECORD * record = exception->ExceptionRecord;
		fault.code = record->ExceptionCode;
		fault.address = reinterpret_cast<uintptr_t>( record->ExceptionAddress );
		fault.access = record->NumberParameters > 0 ? record->ExceptionInformation[0] : 0;
		fault.target = record->NumberParameters > 1 ? record->ExceptionInformation[1] : 0;

		const GameImage & image = GetGameImage();
		fault.imageOffset = fault.address >= image.codeBegin && fault.address < image.codeEnd ? fault.address - image.base : 0;
		return EXCEPTION_EXECUTE_HANDLER;
	}
}

uint64_t * ScriptEngine::CallNative( uint64_t hash, NativeContext & context ) {

	NativeInvoker::Native * native = m_natives.Find( hash );

	if ( native != nullptr && native->cutoff.Allows( GetTickCount64() ) ) {

		NativeFault fault = {};
		const uint32_t lockDepth = NativeLockDepth();
		__try {

			uint64_t * const results = m_natives.Invoke( *native, context );
			native->cutoff.Returned();
			return results;
		} __except ( RecordNativeFault( GetExceptionInformation(), fault ) ) {
			LOG_ERROR( "Native %p faulted in handler %p (first argument %x): exception %08X at %p (image +0x%llX), access %llu of %p, thread %lu",
				hash, native->handler, context.GetArgument<uint64_t>( 0 ), fault.code, reinterpret_cast<void *>( fault.address ),
				static_cast<unsigned long long>( fault.imageOffset ), static_cast<unsigned long long>( fault.access ),
				reinterpret_cast<void *>( fault.target ), GetCurrentThreadId() );
			ReleaseNativeLock( lockDepth );
			if ( native->cutoff.Faulted( GetTickCount64() ) ) {
				LOG_ERROR( "Native %p faulted %u calls in a row; its calls return zero for %llu seconds",
					hash, FaultCutoff::FaultLimit, FaultCutoff::PauseMilliseconds / 1000 );
			}
		}
	}

	context.ClearResult();
	return reinterpret_cast<uint64_t *>( context.GetResultPointer() );
}

uint8_t * ScriptEngine::GetEntityAddress( int handle ) {

	return handle != -1 ? FindEntity( handle ) : nullptr;
}

int ScriptEngine::GetEntityHandle( uint8_t * address ) {

	return address != nullptr ? FindHandle( address ) : 0;
}
