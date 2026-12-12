#include "ScriptEngine.h"
#include "RageV.h"
#include "RageVI.h"
#include "..\Utility\GameImage.h"

ScriptEngine & ScriptEngine::Get() {

	static ScriptEngine & engine = Utility::GetGameImage().id == Utility::GameId::GTAVI
		? static_cast<ScriptEngine &>( RageVI::Instance() )
		: RageV::Instance();

	return engine;
}
