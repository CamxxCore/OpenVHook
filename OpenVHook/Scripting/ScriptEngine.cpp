#include "ScriptEngine.h"
#include "ScriptEngine_V.h"
#include "ScriptEngine_VI.h"
#include "..\Utility\GameImage.h"

ScriptEngine & ScriptEngine::Get() {

	static ScriptEngine & engine = Utility::GetGameImage().id == Utility::GameId::GTAVI
		? static_cast<ScriptEngine &>( ScriptEngine_VI::Instance() )
		: ScriptEngine_V::Instance();

	return engine;
}
