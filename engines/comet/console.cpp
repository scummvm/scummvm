/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 */

#include "comet/console.h"
#include "comet/animationmgr.h"
#include "comet/comet.h"
#include "comet/comet_gui.h"
#include "comet/input.h"
#include "comet/resourcemgr.h"
#include "comet/screen.h"
#include "comet/talktext.h"

#include "gui/debugger.h"

namespace Comet {

bool debugRectangles;
bool debugWalkBoxes;
bool debugZones;
bool debugShowActorNum;
bool debugTestPuzzle;
bool debugPuzzleCheat;

CometConsole::CometConsole(CometEngine *vm) : GUI::Debugger(), _vm(vm) {
	registerCmd("toggleRects", WRAP_METHOD(CometConsole, Cmd_ToggleDebugRectangles));
	registerCmd("walkBoxes", WRAP_METHOD(CometConsole, Cmd_ToggleWalkBoxes));
	registerCmd("zones", WRAP_METHOD(CometConsole, Cmd_ToggleZones));
	registerCmd("showActorNum", WRAP_METHOD(CometConsole, Cmd_ShowActorNum));
	registerCmd("dumpResource", WRAP_METHOD(CometConsole, Cmd_DumpResource));
	registerCmd("module", WRAP_METHOD(CometConsole, Cmd_Module));
	registerCmd("scene", WRAP_METHOD(CometConsole, Cmd_Scene));
	registerCmd("var", WRAP_METHOD(CometConsole, Cmd_Var));
	registerCmd("testBeamRoom", WRAP_METHOD(CometConsole, Cmd_TestBeamRoom));
	registerCmd("testPuzzle", WRAP_METHOD(CometConsole, Cmd_TestPuzzle));
	registerCmd("puzzleCheat", WRAP_METHOD(CometConsole, Cmd_PuzzleCheat));
	registerCmd("viewCursor", WRAP_METHOD(CometConsole, Cmd_ViewCursor));
	registerCmd("giveItem", WRAP_METHOD(CometConsole, Cmd_GiveItem));
	registerCmd("takeItem", WRAP_METHOD(CometConsole, Cmd_TakeItem));
	registerCmd("voice", WRAP_METHOD(CometConsole, Cmd_Voice));

	debugRectangles = false;
	debugWalkBoxes = false;
	debugZones = false;
	debugShowActorNum = false;
	debugTestPuzzle = false;
	debugPuzzleCheat = false;
}

CometConsole::~CometConsole() {
}

bool CometConsole::Cmd_ToggleDebugRectangles(int argc, const char **argv) {
	debugRectangles = !debugRectangles;
	debugPrintf("Debug Rectangles: %s\n", debugRectangles ? "Enabled" : "Disabled");
	return true;
}

bool CometConsole::Cmd_ToggleZones(int argc, const char **argv) {
	debugZones = !debugZones;
	debugPrintf("Script zones: %s\n", debugZones ? "Enabled" : "Disabled");
	return true;
}

bool CometConsole::Cmd_ToggleWalkBoxes(int argc, const char **argv) {
	debugWalkBoxes = !debugWalkBoxes;
	debugPrintf("Walk boxes: %s\n", debugWalkBoxes ? "Enabled" : "Disabled");
	return true;
}

bool CometConsole::Cmd_ShowActorNum(int argc, const char **argv) {
	debugPrintf("Enabling Display of Actor Number...\n");
	debugShowActorNum = true;
	return true;
}

bool CometConsole::Cmd_DumpResource(int argc, const char **argv) {
	if (argc != 3) {
		debugPrintf("Usage: dumpResource <Pak Name> <Resource Number>\n");
		return true;
	}

	Common::String pakName = Common::String(argv[1]);
	pakName += ".pak";

	uint32 resourceNum = atoi(argv[2]);

	uint32 size = 0;
	byte *buf = _vm->_res->loadRawFromPak(pakName.c_str(), resourceNum, &size);

	Common::String outFileName;
	outFileName = outFileName.format("%s-%03d.dump", argv[1], resourceNum);
	Common::DumpFile *outFile = new Common::DumpFile();
	outFile->open(Common::Path(outFileName));
	outFile->write(buf, size);
	outFile->flush();
	outFile->close();
	delete outFile;

	free(buf);
	return true;
}

bool CometConsole::Cmd_Module(int argc, const char **argv) {
	int16 moduleNum;
	switch (argc) {
	case 1:
		debugPrintf("Current Module: %d\n", _vm->_moduleNumber);
		break;
	case 2:
		moduleNum = atoi(argv[1]);
		debugPrintf("Changing to Module: %d\n", moduleNum);
		_vm->_moduleNumber = moduleNum;
		break;
	default:
		debugPrintf("Usage: module <Module Number>\n");
		break;
	}
	return true;
}

bool CometConsole::Cmd_Scene(int argc, const char **argv) {
	int16 sceneNum;
	switch (argc) {
	case 1:
		debugPrintf("Current Scene: %d\n", _vm->_sceneNumber);
		break;
	case 2:
		sceneNum = atoi(argv[1]);
		debugPrintf("Changing to Scene: %d\n", sceneNum);
		_vm->_sceneNumber = sceneNum;
		break;
	default:
		debugPrintf("Usage: scene <Scene Number>\n");
		break;
	}
	return true;
}

bool CometConsole::Cmd_Var(int argc, const char **argv) {
	if (argc < 2 || argc > 3) {
		debugPrintf("Usage: var <story variable 0-255> [value]\n");
		return true;
	}
	const int index = atoi(argv[1]);
	if (index < 0 || index >= (int)ARRAYSIZE(_vm->_scriptVars)) {
		debugPrintf("The story variable must be 0 to %d\n", (int)ARRAYSIZE(_vm->_scriptVars) - 1);
		return true;
	}
	if (argc == 3)
		_vm->_scriptVars[index] = (int16)atoi(argv[2]);
	debugPrintf("Story variable %d = %d\n", index, (int)(uint16)_vm->_scriptVars[index]);
	return true;
}

bool CometConsole::Cmd_GiveItem(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: giveItem <item 0-255>\n");
		return true;
	}
	const int index = atoi(argv[1]);
	if (index < 0 || index > 255) {
		debugPrintf("The item must be 0 to 255\n");
		return true;
	}
	_vm->_inventory.requestGetItem(index);
	debugPrintf("Item %d added\n", index);
	return true;
}

bool CometConsole::Cmd_Voice(int argc, const char **argv) {
	if (argc != 3 || _vm->isFloppy()) {
		debugPrintf("Usage: voice <speech file 0-7> <line>   (CD only; plays line <line> of D0<file>.NAR)\n");
		return true;
	}
	const int file = atoi(argv[1]), line = atoi(argv[2]);
	if (file < 0 || file > 7 || line < 1) {
		debugPrintf("The speech file must be 0 to 7 and the line 1 or more\n");
		return true;
	}
	// Spoken like a script does it: the text of the line is shown (the talk text must be set, or drawing it crashes) and the speech plays in modes 1 and 2
	TextResource *table = _vm->_textReader->loadTextResource(file + 3);
	const uint lineCount = table->count();
	delete table;
	if ((uint)line >= lineCount) {
		debugPrintf("D%02d has no line %d\n", file, line);
		return true;
	}
	_vm->_talkText->setTextTableIndex(file);
	_vm->_talkText->setVoiceFileIndex(file);
	if (_vm->_talkText->getTalkieMode() == 0)
		_vm->_talkText->setTalkieMode(1);
	_vm->_talkText->actorTalk(0, line, 21);
	debugPrintf("Playing line %d of D%02d.NAR (speech mode %d)\n", line, file, _vm->_talkText->getTalkieMode());
	return true;
}

bool CometConsole::Cmd_TakeItem(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: takeItem <item 0-255>\n");
		return true;
	}
	const int index = atoi(argv[1]);
	if (index < 0 || index > 255) {
		debugPrintf("The item must be 0 to 255\n");
		return true;
	}
	_vm->_inventory.setStatus(index, 0);
	_vm->_inventory.testSelectedItemRemoved();
	debugPrintf("Item %d removed\n", index);
	return true;
}

bool CometConsole::Cmd_TestBeamRoom(int argc, const char **argv) {
	debugPrintf("Jump To Beam Room For Test...\n");
	_vm->_scriptVars[116] = 1;
	_vm->_scriptVars[139] = 1;
	_vm->_moduleNumber = 7;
	_vm->_sceneNumber = 4;
	return true;
}

bool CometConsole::Cmd_TestPuzzle(int argc, const char **argv) {
	debugPrintf("Testing Block Puzzle...\n");
	debugTestPuzzle = true;
	return true;
}

bool CometConsole::Cmd_PuzzleCheat(int argc, const char **argv) {
	debugPrintf("Enabling Block Puzzle Cheating...\n");
	debugPuzzleCheat = true;
	return true;
}

bool CometConsole::Cmd_ViewCursor(int argc, const char **argv) {
	if (argc != 2) {
		debugPrintf("Usage: viewCursor <Resource Number>\n");
		return true;
	}

	uint32 resourceNum = atoi(argv[1]);

	_vm->_screen->setFullPalette(_vm->_gamePalette);
	AnimationResource *anim;
	AnimationCel *currCel;
	bool done = false;
	uint celIndex = 0;
	anim = _vm->_animationMan->loadAnimationResource("RES.PAK", resourceNum);
	while (!done && !_vm->shouldQuit()) {
		int16 x, y;
		_vm->_input->handleEvents();
		switch (_vm->_input->getKeyCode()) {
		case Common::KEYCODE_UP:
			if (celIndex >= anim->getCelCount())
				celIndex = 0;
			else
				celIndex++;
			break;
		case Common::KEYCODE_DOWN:
			if (celIndex == 0)
				celIndex = anim->getCelCount() - 1;
			else
				celIndex--;
			break;
		case Common::KEYCODE_ESCAPE:
			done = true;
			break;
		default:
			break;
		}
		debug(0, "celIndex = %d", celIndex);
		currCel = anim->getCel(celIndex);
		x = _vm->_input->getMouseX() + 20;
		y = _vm->_input->getMouseY() + 20;
		_vm->_screen->clear();
		_vm->_screen->drawAnimationCelSprite(*currCel, x, y, 0);
		_vm->_screen->update();
	}
	delete anim;

	return true;
}

} // End of namespace Comet
