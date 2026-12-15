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

#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/input.h"
#include "ngi/interaction.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/modal.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/ui.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Dobrynya {

AniObject *g_dobAni = nullptr;
AniObject *g_eliAni = nullptr;
AniObject *g_heroAni = nullptr;
Scene *g_inventoryScene = nullptr;
Scene *g_loadingScene = nullptr;
int g_scrollSpeed = 4;
bool g_inventoryEnabled = true;
bool g_debugMenu = false;
int (*g_sceneCursorCallback)(int *cursor, int objectId, CObject *arg3) = nullptr;
bool (*g_sceneEnterCallback)(Scene *scene, GameVar *var) = nullptr;
void (*g_sceneFrameCallback)() = nullptr;

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_MAINMENU = 370,
	SC_55_MINI = 7000,
	PIC_MNU_SAVE = 516,
	PIC_MNU_LOAD = 517,
	PIC_MNU_BACK = 518,
	PIC_MNU_SETUP = 520,
	PIC_MNU_DEBUG = 521,
	PIC_MNU_NEW = 522,
	PIC_MNU_CREDITS = 894,
	PIC_EXIT_YES = 902,
	PIC_NEW_YES = 905,
	SC_EXITMENU = 901,
	SC_NEWGAMEMENU = 904,
	PIC_CSR_DEFAULT = 379,
	PIC_CSR_ITN = 380,
	PIC_CSR_MOVE = 385,
	PIC_LOC1_FIRSTPART = 920,
	PIC_LOC1_SECONDPART = 921,
	PIC_LOC4_FIRST = 922,
	PIC_LOC4_SECOND = 923,
	PIC_LOC4_THIRD = 924,
	ANI_INV_PAPER = 450,
	ANI_INV_PAPER_2 = 5137,
	ANI_INV_PAGE_1 = 5857,
	ANI_INV_PAGE_2 = 5861,
	ANI_INV_PAGE_3 = 5865,
	SND_00_010 = 8376,
	SND_00_011 = 8404,
	SND_00_012 = 1209,
	SND_00_013 = 1210,
	SND_00_014 = 1211,
	MSG_CMDPROCSCINV = 65,
	MSG_HELP = 109,
	MSG_SAVETEMP_WRITE = 110,
	MSG_SAVETEMP_ARM = 111,
	CMDPROCSCINV_OPEN = 11,
	CMDPROCSCINV_SOUND_A = 12,
	CMDPROCSCINV_SOUND_B = 13
};

enum {
	kVkEscape = 27,
	kVkSpace = 32,
	kVkI = 73,
	kVkF11 = 122,
	kVkF12 = 123
};

// 48F250 is the frame throttle of popovich, cheat FASTER
// 493C70: F11, a screenshot every frame
bool g_autoScreenshot = false;
// 493C50: the item under the pointer the last time
int g_lastHoverItem = 0;

// 48FB00 and 48FAFC, 493C64: the cheat word that is typed and the position in it
int g_cheatWord = -1;
int g_cheatPos = 0;

// 482590: the scenes of the mini games, the menu has the flag
bool isMiniGameScene(int sceneId) {
	switch (sceneId) {
	case 314:
	case 326:
	case 335:
	case 337:
	case 347:
	case 363:
	case 365:
		return true;
	default:
		return false;
	}
}

} // End of anonymous namespace

// game_cursorCallback (403480)
int game_cursorCallback(int *cursor, int objectId, CObject *arg3) {
	const int item = g_inventoryEnabled ? getGameLoaderInventory()->onMouseMove(g_ngi->_mouseScreenPos) : 0;

	if (item) {
		*cursor = PIC_CSR_ITN;

		if (g_lastHoverItem != static_cast<int16>(item)) {
			Popovich::sound_playById(SND_00_011, 0, 0, -1);
			g_lastHoverItem = static_cast<int16>(item);
		}

		return 1;
	}

	updateCursorCommon();

	int result = 0;

	if (g_sceneCursorCallback)
		result = g_sceneCursorCallback(cursor, objectId, arg3);

	g_lastHoverItem = 0;

	return result;
}

// updateCursorCommon (406230)
void updateCursorCommon() {
	NGIEngine *e = g_ngi;
	Scene *scene = e->_currentScene;

	VisibleObject *object = scene->findAniObjectAtPos(e->_mouseVirtX, e->_mouseVirtY);
	PictureObject *picture = scene->findPictureObjectAtPos(e->_mouseVirtX, e->_mouseVirtY);

	if (!object || (picture && picture->_z < object->_z))
		object = picture;

	const int selected = static_cast<int16>(getGameLoaderInventory()->getSelectedItemId());

	e->_objectAtCursor = object;

	bool freeCell = false;
	MctlCompound *compound = getSc2MctlCompoundBySceneId(scene->_sceneId);

	// guard: the original calls the compound without a test; MctlCompound_getMotionController
	// (44A6C0) returns null beyond the last child
	Popovich::MctlGrid *grid = nullptr;

	if (compound && compound->getNumChildren() > 0)
		grid = static_cast<Popovich::MctlGrid *>(Popovich::MctlCompound_getMotionController(compound, 0));

	if (grid) {
		const Common::Point cell = grid->pointToCell(e->_mouseVirtX, e->_mouseVirtY);

		freeCell = grid->getCell(cell.x, cell.y) == 0;
	}

	uint32 pixel;

	// guard: the original calls the animation of the hero without a test
	if (g_dobAni && g_dobAni->getPixelAtPos(e->_mouseVirtX, e->_mouseVirtY, &pixel)) {
		e->_cursorId = PIC_CSR_DEFAULT;
		return;
	}

	const Common::Rect &rc = e->_sceneRect;

	if (object) {
		const uint id = static_cast<uint16>(object->_id);

		e->_objectIdAtCursor = id;

		if (selected) {
			e->_cursorId = PIC_CSR_ITN;
			return;
		}

		if (id >= static_cast<uint>(e->_minCursorId) && id <= static_cast<uint>(e->_maxCursorId)) {
			const int cursor = e->_objectIdCursors[id - e->_minCursorId];

			if (cursor) {
				e->_cursorId = cursor;
				return;
			}
		}

		if (rc.right - e->_mouseVirtX < 50 && rc.right < e->_sceneWidth - 1) {
			e->_cursorId = PIC_CSR_DEFAULT;
			return;
		}

		if (e->_mouseVirtX - rc.left < 50 && rc.left > 0)
			e->_cursorId = PIC_CSR_DEFAULT;
		else
			e->_cursorId = PIC_CSR_ITN;

		return;
	}

	e->_objectIdAtCursor = 0;

	if (selected) {
		e->_cursorId = PIC_CSR_DEFAULT;
		return;
	}

	if (rc.right - e->_mouseVirtX < 50 && rc.right < e->_sceneWidth - 1) {
		e->_cursorId = PIC_CSR_DEFAULT;
		return;
	}

	if (e->_mouseVirtX - rc.left < 50 && rc.left > 0)
		e->_cursorId = PIC_CSR_DEFAULT;
	else
		e->_cursorId = freeCell ? PIC_CSR_MOVE : PIC_CSR_DEFAULT;
}

// game_openMenu (403940)
void game_openMenu() {
	const int sceneId = g_ngi->_currentScene->_sceneId;

	if (sceneId == SC_55_MINI)
		return;

	g_ngi->_modalObject = new Menu(isMiniGameScene(sceneId) ? 1 : 0, 0);
}

// cheat_typeKey (403A70): the nine words, STUFF FASTER OHWAIT HELP GUBED KIL ILTER PERF DESTUFF
void cheat_typeKey(char key) {
	// 48FB00: nine words of eight bytes
	static const char *const kCheatWords[] = {
		"STUFF", "FASTER", "OHWAIT", "HELP", "GUBED", "KIL", "ILTER", "PERF", "DESTUFF"
	};
	const int kCheatWordCount = ARRAYSIZE(kCheatWords);

	int word = g_cheatWord;
	int pos = g_cheatPos;

	for (;;) {
		if (word == -1) {
			int i = 0;

			while (i < kCheatWordCount && kCheatWords[i][0] != key)
				i++;

			if (i == kCheatWordCount)
				return;

			word = i;
			pos = 0;
			g_cheatWord = i;
			g_cheatPos = 0;
		}

		if (kCheatWords[word][pos] == key) {
			g_cheatPos = pos + 1;

			if (kCheatWords[word][pos + 1])
				return;

			break;
		}

		word = -1;
		pos = 0;
		g_cheatPos = 0;
		g_cheatWord = -1;
	}

	Inventory2 *inventory = getGameLoaderInventory();

	switch (word) {
	case 0: // STUFF: every item of the pool
		for (uint i = 0; i < inventory->getItemsPoolCount(); i++) {
			const int id = inventory->getInventoryPoolItemIdAtIndex(i);

			if (!inventory->getCountItemsWithId(id)) {
				inventory->addItem(id, 1);
				inventory->setItemExtra(id, 1);
			}
		}

		inventory->recalcItemPos();
		break;
	case 1: // FASTER
		Popovich::g_frameThrottle = !Popovich::g_frameThrottle;
		break;
	case 2: // OHWAIT: the game stands, the key SPACE makes a step
		g_ngi->_gamePaused = true;
		g_ngi->_flgGameIsRunning = false;
		break;
	case 3: { // HELP
		Command *cmd = new Command(0, kCmdMessage, MSG_HELP, 0, 0, 0, 1, 0, 0, 0);

		cmd->_excFlags |= 3;
		cmd->handle();
		break;
	}
	case 4: // GUBED
		g_debugMenu = !g_debugMenu;
		break;
	case 5: { // KIL: the item under the pointer goes
		const int item = inventory->onMouseMove(g_ngi->_mouseScreenPos);

		if (item) {
			inventory->removeItem(item, 1);
			inventory->recalcItemPos();
		}

		break;
	}
	case 8: // DESTUFF: the items of STUFF go
		for (uint i = 0; i < inventory->getItemsPoolCount(); i++) {
			const int id = inventory->getInventoryPoolItemIdAtIndex(i);

			if (inventory->getItemExtra(id) & 1) {
				inventory->removeItem(id, 1);
				inventory->setItemExtra(id, 0);
			}
		}

		inventory->recalcItemPos();
		break;
	default:
		// ILTER and PERF: the debug filter and the benchmark are not in this build
		break;
	}

	g_cheatPos = 0;
	g_cheatWord = -1;
}

// game_messageHandler (403D10): the message handler 4 of the game
int game_messageHandler(Command *cmd) {
	NGIEngine *e = g_ngi;
	Inventory2 *inventory = getGameLoaderInventory();
	bool process = true;
	int started = 0;

	// 495E2C: the input is off, clicks and keys are swallowed
	if (e->_inputDisabled) {
		if (cmd->_cmd != kCmdMessage) {
			process = false;
		} else {
			switch (cmd->_messageNum) {
			case kMsgLButtonDown:
			case kMsgLButtonUp:
			case kMsgKeyDown:
			case 106:
				cmd->_cmd = kCmdNone;
				break;
			default:
				break;
			}
		}
	}

	if (process && cmd->_cmd == kCmdMessage) {
		switch (cmd->_messageNum) {
		case kMsgLButtonDown:
			if (g_inventoryScene) {
				if (inventory->onMouseLKeyDown(cmd))
					cmd->_cmd = kCmdNone;
			}

			break;
		case kMsgUpdate:
			Popovich::music_tick();

			if (g_autoScreenshot)
				g_system->saveScreenshot();

			break;
		case kMsgKeyDown:
			cheat_typeKey(static_cast<char>(cmd->_param));

			switch (cmd->_param) {
			case kVkEscape:
				if (e->_currentScene && !e->_modalObject && g_loadingScene != e->_currentScene
						&& e->_currentScene->_sceneId != SC_55_MINI) {
					inventory->unselectItem(false);
					game_openMenu();
					cmd->_cmd = kCmdNone;
				}

				break;
			case kVkSpace:
				if (e->_currentScene) {
					DialogController *dialog = e->_currentScene->_dialogs;

					if (dialog)
						dialog->stopTalk(0);
				}

				break;
			case kVkI:
				if (inventory->getIsInventoryOut()) {
					inventory->setIsLocked(false);
					inventory->slideIn(); // Inventory_slideIn (446E10, 442490 of popovich)
				} else if (!inventory->getIsLocked()) {
					inventory->slideOut(); // Inventory_slideOut (446EB0, 442530 of popovich)
					inventory->setIsLocked(true);
				}

				break;
			case kVkF11:
				g_autoScreenshot = !g_autoScreenshot;
				cmd->_cmd = kCmdNone;
				break;
			case kVkF12:
				g_system->saveScreenshot();
				cmd->_cmd = kCmdNone;
				break;
			default:
				break;
			}

			break;
		case kMsgRButtonDown2004:
			if (inventory->getSelectedItemId()) {
				inventory->unselectItem(false);
				cmd->_cmd = kCmdNone;
				Popovich::sound_playById(SND_00_013, 0, 0, -1);
			}

			break;
		case MSG_CMDPROCSCINV:
			switch (cmd->_auxParam) {
			case CMDPROCSCINV_OPEN: {
				int picture = 0;

				switch (cmd->_z) {
				case ANI_INV_PAPER:
					picture = PIC_LOC1_FIRSTPART;
					break;
				case ANI_INV_PAPER_2:
					picture = PIC_LOC1_SECONDPART;
					break;
				case ANI_INV_PAGE_1:
					picture = PIC_LOC4_FIRST;
					break;
				case ANI_INV_PAGE_2:
					picture = PIC_LOC4_SECOND;
					break;
				case ANI_INV_PAGE_3:
					picture = PIC_LOC4_THIRD;
					break;
				default:
					warning("CmdProcScInv: inventory notification message received, but id of sender is unknown.");
					break;
				}

				ModalObject *viewer = new ModalObject(picture, cmd->_invId);

				if (viewer->initPicture())
					e->_modalObject = viewer;
				else
					delete viewer;

				started = 1;
				break;
			}
			case CMDPROCSCINV_SOUND_A:
				Popovich::sound_playById(SND_00_014, 0, 0, -1);
				break;
			case CMDPROCSCINV_SOUND_B:
				Popovich::sound_playById(SND_00_012, 0, 0, -1);
				break;
			default:
				break;
			}

			break;
		case MSG_SAVETEMP_WRITE:
			Popovich::savetemp_write(cmd);
			break;
		case MSG_SAVETEMP_ARM:
			Popovich::savetemp_arm();
			break;
		default:
			break;
		}
	}

	if (cmd->_cmd == 56) {
		inventory->recalcItemPos();
		Popovich::sound_playById(SND_00_010, 0, 0, -1);
		return 1;
	}

	if (cmd->_cmd == 57) {
		inventory->recalcItemPos();
		return 1;
	}

	return started;
}

// game_onEndModal (403670)
BaseModalObject *game_onEndModal(BaseModalObject *modal) {
	BaseModalObject *next = modal->_parentObj;
	Popovich::Modal5 *dialog = dynamic_cast<Popovich::Modal5 *>(modal);
	bool done = false;

	if (!dialog) {
		delete modal;

		return next;
	}

	BaseModalObject *chained = nullptr;

	switch (dialog->_result) {
	case PIC_MNU_CREDITS:
		chained = new Credits();
		break;
	case PIC_MNU_DEBUG:
		chained = new DbgMenu();
		break;
	case PIC_MNU_NEW:
		chained = new YesNoDialog(SC_NEWGAMEMENU, PIC_NEW_YES, PIC_NEW_YES + 1);
		break;
	case PIC_MNU_SETUP:
		chained = new OptionsDlg();
		break;
	case PIC_MNU_SAVE:
		chained = new SlotScreen(1);
		break;
	case PIC_MNU_LOAD:
		chained = new SlotScreen(2);
		break;
	case PIC_MNU_BACK + 1:
		chained = new YesNoDialog(SC_EXITMENU, PIC_EXIT_YES, PIC_EXIT_YES + 1);
		break;
	case PIC_MNU_BACK:
		Popovich::soundLists_resumeAll();
		done = true;
		break;
	case PIC_EXIT_YES:
		NGIEngine::quitGame();
		done = true;
		break;
	case PIC_NEW_YES:
		game_newGame();
		done = true;
		delete next;
		next = nullptr;
		break;
	case 0:
		if (dynamic_cast<Menu *>(modal))
			Popovich::soundLists_resumeAll();

		done = true;
		break;
	default:
		warning("gameOnEndModal : unexpected %s dialog result: %i.Doing nothing", "dialog", dialog->_result);
		done = true;
		break;
	}

	if (chained) {
		chained->_parentObj = modal;
		next = chained;
	}

	dialog->_result = -1;

	if (done)
		delete modal;

	return next;
}

// updateScreen_step (4017D0): the modal on top is over, game_onEndModal gives the next one
void modalClosed() {
	g_ngi->_modalObject = game_onEndModal(g_ngi->_modalObject);
}

} // End of namespace Dobrynya

} // End of namespace NGI
