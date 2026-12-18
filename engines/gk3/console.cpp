/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/str-array.h"
#include "common/util.h"

#include "gk3/console.h"
#include "gk3/debug.h"
#include "gk3/gk3.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Sheep/SheepScript.h"
#include "gk3/Engine/Tools/Tools.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/InventoryManager.h"
#include "gk3/GK3/Layers/LayerManager.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/GK3/Timeblock.h"

namespace GK3 {

namespace {

// Splits a command line into words. Words can be double quoted to include spaces; the quotes are removed.
Common::StringArray splitWords(const char *input) {
	Common::StringArray words;
	const char *p = input;
	while (*p) {
		while (Common::isSpace(*p))
			++p;
		if (!*p)
			break;

		Common::String word;
		if (*p == '"') {
			++p;
			while (*p && *p != '"')
				word += *p++;
			if (*p == '"')
				++p;
		} else {
			while (*p && !Common::isSpace(*p))
				word += *p++;
		}
		words.push_back(word);
	}
	return words;
}

// True for a value of 1/true/yes/on, false for 0/false/no/off. Returns false if it is neither.
bool parseSwitch(const char *text, bool &value) {
	return Common::parseBool(text, value);
}

// Sheep string literals have no escapes, so a quote can't be passed through.
bool isSheepSafeString(const char *text) {
	return strchr(text, '"') == nullptr;
}

} // End of anonymous namespace

Console::Console() : GUI::Debugger(), _sheepCounter(0) {
	// Anything that isn't a command is Sheep, like G-Engine's console.
	registerDefaultCmd(WRAP_DEFAULTCOMMAND(Console, processInput));

	registerCmd("sheep", WRAP_METHOD(Console, cmdSheep));
	registerCmd("loc", WRAP_METHOD(Console, cmdLocation));
	registerCmd("time", WRAP_METHOD(Console, cmdTime));
	registerCmd("scene", WRAP_METHOD(Console, cmdScene));
	registerCmd("flag", WRAP_METHOD(Console, cmdFlag));
	registerCmd("flags", WRAP_METHOD(Console, cmdFlags));
	registerCmd("var", WRAP_METHOD(Console, cmdVar));
	registerCmd("score", WRAP_METHOD(Console, cmdScore));
	registerCmd("give", WRAP_METHOD(Console, cmdGive));
	registerCmd("take", WRAP_METHOD(Console, cmdTake));
	registerCmd("debugflag", WRAP_METHOD(Console, cmdDebugFlag));
	registerCmd("debugflags", WRAP_METHOD(Console, cmdDebugFlags));
	registerCmd("layers", WRAP_METHOD(Console, cmdLayers));
	registerCmd("timescale", WRAP_METHOD(Console, cmdTimeScale));
	registerCmd("tools", WRAP_METHOD(Console, cmdTools));
}

Console::~Console() {
}

void Console::print(const Common::String &text) {
	debugPrintf("%s", text.c_str());
	if (text.empty() || text.lastChar() != '\n')
		debugPrintf("\n");
}

void Console::executeSheep(const Common::String &sheep) {
	// The Sheep compiler wants a block.
	Common::String block = sheep;
	if (block.firstChar() != '{')
		block.insertChar('{', 0);
	if (block.lastChar() != '}')
		block += '}';

	Common::String scriptName = Common::String::format("`Console`:%u", _sheepCounter++);
	debugC(1, kDebugLog, "console command: '%s'", sheep.c_str());
	SheepScript *script = gSheepManager->Compile(scriptName, block);
	if (script == nullptr) {
		debugPrintf("Failed to compile '%s'\n", sheep.c_str());
		return;
	}

	// Run it as a "global" Sheep (attached to the bottom layer) so it isn't killed if it pops the top layer.
	gSheepManager->Execute(script, [script]() { delete script; }, gLayerManager->GetBottomLayerName());
}

bool Console::processInput(const char *input) {
	Common::StringArray words = splitWords(input);

	// An empty command does nothing, but acknowledges it.
	if (words.empty()) {
		debugPrintf("----------------------------------------\n");
		return true;
	}

	Common::Array<const char *> argv;
	for (uint i = 0; i < words.size(); ++i)
		argv.push_back(words[i].c_str());

	_input = input;
	bool keepRunning = true;
	if (handleCommand(argv.size(), &argv[0], keepRunning))
		return keepRunning;

	// Not a command: it's Sheep.
	Common::String sheep = input;
	sheep.trim();
	executeSheep(sheep);
	return true;
}

bool Console::cmdSheep(int argc, const char **argv) {
	// Skip "sheep" in the raw input.
	const char *sheep = _input.c_str();
	while (Common::isSpace(*sheep))
		++sheep;
	while (*sheep && !Common::isSpace(*sheep))
		++sheep;
	Common::String code = sheep;
	code.trim();

	if (code.empty()) {
		debugPrintf("Usage: %s <sheep code>\n", argv[0]);
		debugPrintf("Any input that is not a command is also run as Sheep, e.g.: SetFlag(\"MY_FLAG\");\n");
		return true;
	}
	executeSheep(code);
	return true;
}

bool Console::cmdLocation(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("Location: %s (last: %s)\n", gLocationManager->GetLocation().c_str(), gLocationManager->GetLastLocation().c_str());
		debugPrintf("Usage: %s <location code, e.g. R25>\n", argv[0]);
		return true;
	}
	if (!isSheepSafeString(argv[1]) || !gLocationManager->IsValidLocation(argv[1])) {
		debugPrintf("'%s' is not a valid location code\n", argv[1]);
		return true;
	}
	executeSheep(Common::String::format("SetLocation(\"%s\");", argv[1]));
	return true;
}

bool Console::cmdTime(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("Timeblock: %s\n", gGameProgress->GetTimeblock().ToString().c_str());
		debugPrintf("Usage: %s <timeblock, e.g. 110A or 212P>\n", argv[0]);
		return true;
	}

	// Timeblocks are a day digit, two hour digits, and A or P.
	Common::String timeblock = argv[1];
	timeblock.toUppercase();
	if (timeblock.size() != 4 || !Common::isDigit(timeblock[0]) || !Common::isDigit(timeblock[1]) ||
		!Common::isDigit(timeblock[2]) || (timeblock[3] != 'A' && timeblock[3] != 'P')) {
		debugPrintf("'%s' is not a valid timeblock (expected e.g. 110A or 212P)\n", argv[1]);
		return true;
	}
	executeSheep(Common::String::format("SetTime(\"%s\");", timeblock.c_str()));
	return true;
}

bool Console::cmdScene(int argc, const char **argv) {
	if (argc < 2) {
		debugPrintf("Usage: %s <scene name, e.g. R25>\n", argv[0]);
		return true;
	}
	gSceneManager->LoadScene(argv[1]);
	return true;
}

bool Console::cmdFlag(int argc, const char **argv) {
	if (argc < 2 || argc > 3) {
		debugPrintf("Usage: %s <flag> [0|1]\n", argv[0]);
		return true;
	}

	bool value = false;
	if (argc == 3) {
		if (!parseSwitch(argv[2], value)) {
			debugPrintf("Invalid value '%s': use 0 or 1\n", argv[2]);
			return true;
		}
		if (value)
			gGameProgress->SetFlag(argv[1]);
		else
			gGameProgress->ClearFlag(argv[1]);
	}
	debugPrintf("flag \"%s\" is %s\n", argv[1], gGameProgress->GetFlag(argv[1]) ? "true" : "false");
	return true;
}

bool Console::cmdFlags(int argc, const char **argv) {
	gGameProgress->DumpFlags();
	return true;
}

bool Console::cmdVar(int argc, const char **argv) {
	if (argc < 2 || argc > 3) {
		debugPrintf("Usage: %s <variable> [value]\n", argv[0]);
		return true;
	}
	if (argc == 3)
		gGameProgress->SetGameVariable(argv[1], atoi(argv[2]));
	debugPrintf("%s = %d\n", argv[1], gGameProgress->GetGameVariable(argv[1]));
	return true;
}

bool Console::cmdScore(int argc, const char **argv) {
	if (argc == 2)
		gGameProgress->SetScore(atoi(argv[1]));
	debugPrintf("Score: %d / %d\n", gGameProgress->GetScore(), gGameProgress->GetMaxScore());
	if (argc > 2)
		debugPrintf("Usage: %s [score]\n", argv[0]);
	return true;
}

bool Console::cmdGive(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: %s <inventory item>\n", argv[0]);
		return true;
	}
	if (!gInventoryManager->IsValidInventoryItem(argv[1])) {
		debugPrintf("'%s' is not a valid inventory item\n", argv[1]);
		return true;
	}
	gInventoryManager->AddInventoryItem(argv[1]);
	return true;
}

bool Console::cmdTake(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: %s <inventory item>\n", argv[0]);
		return true;
	}
	if (!gInventoryManager->IsValidInventoryItem(argv[1])) {
		debugPrintf("'%s' is not a valid inventory item\n", argv[1]);
		return true;
	}
	gInventoryManager->RemoveInventoryItem(argv[1]);
	return true;
}

bool Console::cmdDebugFlag(int argc, const char **argv) {
	if (argc < 2 || argc > 3) {
		debugPrintf("Usage: %s <debug flag> [0|1]\n", argv[0]);
		debugPrintf("Debug flags change what the engine draws, e.g. ShowBoundingBoxes, ShowWalkerPaths, DrawDebugShapesOverGeometry\n");
		return true;
	}

	bool value = false;
	if (argc == 3) {
		if (!parseSwitch(argv[2], value)) {
			debugPrintf("Invalid value '%s': use 0 or 1\n", argv[2]);
			return true;
		}
		if (value)
			Debug::SetFlag(argv[1]);
		else
			Debug::ClearFlag(argv[1]);
	} else {
		Debug::ToggleFlag(argv[1]);
	}
	debugPrintf("debug flag \"%s\" is %s\n", argv[1], Debug::GetFlag(argv[1]) ? "true" : "false");
	return true;
}

bool Console::cmdDebugFlags(int argc, const char **argv) {
	Debug::DumpFlags();
	return true;
}

bool Console::cmdLayers(int argc, const char **argv) {
	gLayerManager->DumpLayerStack();
	return true;
}

bool Console::cmdTimeScale(int argc, const char **argv) {
	GEngine *engine = GEngine::Instance();
	if (argc == 2) {
		float scale = (float)atof(argv[1]);
		if (scale < 0.0f) {
			debugPrintf("The time scale can't be negative\n");
			return true;
		}
		engine->SetTimeMultiplier(scale);
	}
	debugPrintf("Time scale: %f\n", engine->GetTimeMultiplier());
	if (argc > 2)
		debugPrintf("Usage: %s [scale]\n", argv[0]);
	return true;
}

bool Console::cmdTools(int argc, const char **argv) {
	if (!Tools::Available()) {
		debugPrintf("The tools need a ScummVM build with imgui and the Tools debug channel (-d Tools)\n");
		return true;
	}
	Tools::SetActive(!Tools::Active());
	debugPrintf("Tools %s\n", Tools::Active() ? "shown" : "hidden");
	return true;
}

void ConsolePrint(const Common::String &text) {
	Console *console = (g_engine != nullptr) ? g_engine->getConsole() : nullptr;
	if (console != nullptr)
		console->print(text);
	else
		debugC(1, kDebugLog, "%s", text.c_str());
}

} // End of namespace GK3
