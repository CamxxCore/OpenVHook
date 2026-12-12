#include "ScriptEngine.h"
#include "ScriptEngine_V.h"
#include "ScriptEngine_VI.h"
#include "..\Utility\GameImage.h"

using namespace Utility;

ScriptEngine & ScriptEngine::For( GameId game ) {

	switch ( game ) {
		case GameId::GTAVI:	return ScriptEngine_VI::Instance();
		default:			return ScriptEngine_V::Instance();
	}
}

ScriptEngine & ScriptEngine::Get() {

	static ScriptEngine & engine = For( GetGameImage().id );
	return engine;
}
