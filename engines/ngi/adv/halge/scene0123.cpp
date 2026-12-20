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

#include "ngi/ngi.h"
#include "ngi/adv/barmalei/cursor.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/halge/help.h"
#include "ngi/adv/halge/inventory.h"
#include "ngi/adv/halge/scenes.h"
#include "ngi/adv/halge/statusbar.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kOwlAni = 859,
	kOwlMovement = 864,
	kMinusAni = 1226,
	kMinusMovement = 1227,
	kPlusAni = 1222,
	kPlusMovement = 1223,
	kWebAni = 124,
	kQuitAni = 1282,
	kHiddenX = -1000,
	kHiddenY = -1000,
	kVolumeLevels = 22,
	kQuitPage = 37,
	kLoadPage = 38,
	kQuestionQuit = 3,
	kQuestionLoad = 4,
	kHintType = 4,
	kQuestionType = 5
};

// word_4FA5B6: the picture that shows the state of a tower
const int16 kStatePictures[14] = {0, 1294, 1295, 1296, 1297, 1298, 919, 920, 921, 922, 923, 924, 925, 926};

// unk_4FA5D4: what the mouse hits on the tower that the owl shows
const int16 kTowerIds[Globals::kTowers] = {906, 907, 908, 910, 918, 1229, 1328};

// word_4FA5E4: the picture of every volume level
const int16 kVolumePictures[kVolumeLevels + 1] = {
	1130, 1131, 1132, 1139, 1141, 1142, 1143, 1145, 1146, 1147, 1148, 1149, 1150, 1151, 1152, 1186, 1215, 1216,
	1217, 1218, 1219, 1220, 1221
};

// word_4FA614: the picture of every tower
const int16 kTowerPictures[Globals::kTowers] = {1144, 1230, 1231, 1232, 1233, 1234, 1305};

void hidePicture(Game &game, int id) {
	PictureObject *picture = game._scene->pictureById(id, 0);

	if (picture)
		picture->setPos(kHiddenX, kHiddenY);
}

void showPicture(Game &game, int id, int x, int y) {
	PictureObject *picture = game._scene->pictureById(id, 0);

	if (picture)
		picture->setPos(x, y);
}

void hideTowerPictures(Game &game) {
	for (int i = 0; i < Globals::kTowers; i++)
		hidePicture(game, kTowerPictures[i]);
}

// Scene0123_applyVolume (41C380): the picture and the volume of the level; true announces it
void applyVolume(Game &game, bool announce) {
	for (int i = 0; i <= kVolumeLevels; i++) {
		PictureObject *picture = game._scene->pictureById(kVolumePictures[i], 0);

		if (picture) {
			picture->_z = 30;
			picture->setPos(kHiddenX, kHiddenY);
		}
	}

	PictureObject *level = game._scene->pictureById(kVolumePictures[game._volumeLevel], 0);

	if (level) {
		level->setPos(157, 128);
		level->_z = 50;
	}

	const int minVolume = game._sound._minVolume;

	game._volumeSetting = static_cast<int>(static_cast<double>(minVolume) - static_cast<double>(game._volumeLevel) * static_cast<double>(minVolume) * static_cast<double>(0.045454547f));
	game._sound._musicVolume = minVolume + 7 * (game._volumeSetting - minVolume) / 10;
	game._sound.resetAllVolumes();

	if (game._sound._music && game._sound._music->buffer())
		game._sound._music->buffer()->setVolume(game._sound._musicVolume);

	if (announce) {
		Message message(0, 1154, 0, 0, 0, 1, 0, 0, 0);

		Game::globalHandler(game, &message);
	}
}

// Scene0123_selectTower (41C290)
void selectTower(Game &game, int tower) {
	Globals &globals = game._globals;

	if (globals._owlState != 2 || globals._selectedTower == tower) {
		globals._selectedTower = tower;

		return;
	}

	hidePicture(game, kStatePictures[globals._towerState[globals._selectedTower]]);
	showPicture(game, kStatePictures[globals._towerState[tower]], 620, 87);
	hideTowerPictures(game);
	showPicture(game, kTowerPictures[tower], 287, 300);
	globals._selectedTower = tower;
}

// Scene0123_setOwlState (41C050): 1 the owl waits, 2 a tower shows, 3 the owl speaks
void setOwlState(Game &game, int state) {
	Globals &globals = game._globals;
	AniObject *owl = game._scene->aniById(kOwlAni, 0);

	if (state == 1) {
		if (globals._owlState == 2) {
			hidePicture(game, kStatePictures[globals._towerState[globals._selectedTower]]);

			if (owl) {
				Ani::setStaticsAt(owl, 681, 153, kOwlMovement, 0);
				owl->_z = 50;
			}

			globals._selectedTower = -1;
			hideTowerPictures(game);
			showPicture(game, kTowerPictures[globals._tower], 287, 300);
		}
	} else if (state == 2) {
		if (globals._owlState == 1 || globals._owlState == 3) {
			if (owl)
				owl->setPos(kHiddenX, kHiddenY);

			showPicture(game, kStatePictures[globals._towerState[globals._selectedTower]], 620, 87);
			hideTowerPictures(game);
			showPicture(game, kTowerPictures[globals._selectedTower], 287, 300);
		}
	} else if (state == 3) {
		if (globals._owlState != 1)
			return;

		// crash guard: the original takes the animation without a test
		if (!owl)
			return;

		Ani::setStaticsAt(owl, 681, 153, kOwlMovement, 0);
		owl->_z = 50;
		Ani::startAnim(owl, kOwlMovement, 0);

		Movement *movement = owl->getMovement(kOwlMovement);

		// Movement +84 is the count of the phases of the movement that it copies, else of its own
		if (movement)
			globals._owlTicks = (movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size()) + 1;
	}

	globals._owlState = state;
}

// Scene0123_hoverVoice (41C4F0): the help page of the hint for what the mouse is over
int hintPageOf(int id) {
	if (id > 1152) {
		switch (id) {
		case 1186:
		case 1215:
		case 1216:
		case 1217:
		case 1218:
		case 1219:
		case 1220:
		case 1221:
		case 1222:
		case 1226:
			return 32;

		case 1229:
		case 1328:
			return 33;

		case 1230:
		case 1231:
		case 1232:
		case 1233:
		case 1234:
		case 1305:
			return 35;

		case 1282:
			return 34;

		default:
			return 0;
		}
	}

	if (id >= 1145)
		return 32;

	if (id > 918) {
		switch (id) {
		case 1130:
		case 1131:
		case 1132:
		case 1139:
		case 1141:
		case 1142:
		case 1143:
			return 32;

		case 1144:
			return 35;

		default:
			return 0;
		}
	}

	if (id == 918 || id == 910 || id == 907 || id == 908)
		return 33;

	if (id == 124)
		return 36;

	if (id == 906)
		return 43;

	return 0;
}

void hoverVoice(Game &game, int id) {
	const int page = hintPageOf(id);

	if (page) {
		if (game._globals._hintPage != page) {
			game._help->openPage(page, kHintType);
			game._globals._hintPage = page;
		}
	} else if (game._globals._hintPage) {
		game._help->close(kHintType);
		game._globals._hintPage = 0;
	}
}

// Scene0123_confirmDialog (41C6B0): 1 answers the question, 3 asks to quit, 4 to load a tower
void confirmDialog(Game &game, int kind, int value) {
	Globals &globals = game._globals;

	if (kind == 1) {
		if (!globals._question)
			return;

		const int answer = game._help->hitAndClose(value);

		if (!answer)
			return;

		if (globals._question == kQuestionQuit) {
			if (answer == 2) {
				game._help->close(kQuestionType);
				game.postClose();
			}
		} else if (globals._question == kQuestionLoad && answer == 2) {
			globals._tower = globals._questionTower;
			globals._returnStage = 52;
			globals._question = 0;
			game._progress = globals._towerState[globals._questionTower];

			return;
		}

		globals._question = 0;
	} else if ((kind == kQuestionQuit || kind == kQuestionLoad) && !globals._question) {
		game._help->openPage(kind == kQuestionQuit ? kQuitPage : kLoadPage, kQuestionType);
		globals._questionTower = value;
		globals._question = kind;
	}
}

bool isHandCursorId(int id) {
	switch (id) {
	case 124:
	case 906:
	case 907:
	case 908:
	case 910:
	case 918:
	case 1001:
	case 1140:
	case 1144:
	case 1222:
	case 1226:
	case 1229:
	case 1230:
	case 1231:
	case 1232:
	case 1233:
	case 1234:
	case 1282:
	case 1305:
		return true;

	default:
		return false;
	}
}

// Scene0123_handleMessage (41BAB0): the stage a click on a tower of the way leads to
int returnStageOf(int stage) {
	if (stage == 48)
		return 43;

	if (stage == 49)
		return 47;

	if ((stage >= 50 && stage <= 53) || !stage)
		return 52;

	return stage;
}

bool isTowerPicture(int id) {
	for (int i = 0; i < Globals::kTowers; i++) {
		if (kTowerPictures[i] == id)
			return true;
	}

	return false;
}

void leave(Game &game) {
	Globals &globals = game._globals;

	globals._nextStage = returnStageOf(globals._returnStage);
	globals._returnStage = 0;
	game._loadScreenOverride = 1;
	game._help->close(kHintType);
	game.sceneEnd();
}

void handleVolume(Game &game, int id) {
	if (id == kMinusAni) {
		if (game._volumeLevel) {
			game._volumeLevel--;
			applyVolume(game, true);
		}
	} else if (id == kPlusAni && game._volumeLevel < kVolumeLevels) {
		game._volumeLevel++;
		applyVolume(game, true);
	}
}

void handleClick(Game &game, Message *message) {
	Globals &globals = game._globals;
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

	confirmDialog(game, 1, id);

	if (!globals._question) {
		if (isTowerPicture(id)) {
			leave(game);
		} else if (id == kQuitAni) {
			confirmDialog(game, kQuestionQuit, 0);
		} else if (id == kWebAni) {
			// ShellExecute of the address of link.txt
			warning("STUB/untested: Halge: the web button does not open \"%s\"", globals._link.c_str());
		} else {
			handleVolume(game, id);
		}

		for (int i = 0; i < Globals::kTowers; i++) {
			if (kTowerIds[i] == id)
				confirmDialog(game, kQuestionLoad, i);
		}
	}

	game._scene->clickHit(x, y);

	PictureObject *held = game._statusBar->_inventory->held();

	if (held) {
		globals._heldPicture = held->_id & 0xFFFF;

		if (!globals._heldPicture)
			return;

		game._statusBar->_inventory->dropHeld(false);
	}

	globals._heldPicture = 0;
}

void handleHover(Game &game, Message *message) {
	Globals &globals = game._globals;

	if (globals._question)
		return;

	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

	hoverVoice(game, id);

	if (!id || id == 897)
		setOwlState(game, 1);

	for (int i = 0; i < Globals::kTowers; i++) {
		if (kTowerIds[i] == id) {
			selectTower(game, i);
			setOwlState(game, 2);
		}
	}
}

// the message 1008: the cursor, and the owl that speaks now and then
void handleTick(Game &game) {
	Globals &globals = game._globals;
	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));

	game.setCursor(isHandCursorId(id) ? Barmalei::kCursorHand : Barmalei::kCursorPointer);
	game.showCursor(true);

	int ticks = globals._owlTicks;

	if (ticks)
		ticks = --globals._owlTicks;

	if (globals._owlState == 3) {
		if (ticks)
			return;

		globals._owlState = 1;
	} else if (globals._owlState != 1) {
		return;
	}

	if (!(randomNumber() % 12))
		setOwlState(game, 3);
}

// Scene0123_handleMessage (41BAB0)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	switch (message->_cmd) {
	case 1001:
		handleClick(game, message);
		break;

	case 1006:
		handleHover(game, message);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2100:
		game._globals._inputEnabled = message->_z != 0;

		if (!game._globals._inputEnabled)
			game.setWaitCursor();
		break;

	case 111124:
		confirmDialog(game, kQuestionQuit, 0);
		break;

	default:
		break;
	}
}

// Scene0123_init (41C7A0)
void init(Game &game) {
	Globals &globals = game._globals;

	globals._nextStage = 0;
	game._scene->reset();
	game._handler = handler;
	game._scene->update(0);
	game._scene->update(0);
	game.setCursor(Barmalei::kCursorPointer);
	game.showCursor(true);

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->showPicture(1113, true);

	game.readProgress();

	for (int i = globals._opened + 1; i < Globals::kTowers; i++)
		hidePicture(game, kTowerIds[i]);

	for (int i = 0; i < Globals::kTowers; i++) {
		PictureObject *picture = game._scene->pictureById(kTowerPictures[i], 0);

		if (picture) {
			picture->setPos(kHiddenX, kHiddenY);
			picture->_z = 100;
		}
	}

	hidePicture(game, 740);
	showPicture(game, kTowerPictures[globals._tower], 287, 300);
	globals._owlTicks = 0;
	globals._selectedTower = -1;
	globals._owlState = 1;

	for (int i = 1; i < 14; i++)
		hidePicture(game, kStatePictures[i]);

	AniObject *owl = game._scene->aniById(kOwlAni, 0);

	if (owl) {
		owl->setPos(681, 153);
		owl->_z = 50;
	}

	globals._hintPage = 0;

	for (int i = 0; i <= kVolumeLevels; i++) {
		PictureObject *picture = game._scene->pictureById(kVolumePictures[i], 0);

		if (picture) {
			picture->_z = 30;
			picture->setPos(kHiddenX, kHiddenY);
		}
	}

	game._volumeSetting = 0;
	applyVolume(game, false);

	AniObject *minus = game._scene->aniById(kMinusAni, 0);

	if (minus) {
		Ani::setStaticsAt(minus, 173, 202, kMinusMovement, 0);
		minus->setPos(173, 202);
		minus->_z = 20;
		Ani::startAnimEx(minus, kMinusMovement, 0);
	}

	AniObject *plus = game._scene->aniById(kPlusAni, 0);

	if (plus) {
		Ani::setStaticsAt(plus, 207, 202, kPlusMovement, 0);
		plus->setPos(207, 202);
		plus->_z = 20;
		Ani::startAnimEx(plus, kPlusMovement, 0);
	}

	globals._heldPicture = 0;
	game._hero = nullptr;
	game.readLink();
}

} // End of anonymous namespace

// Scene0123 (stage 55): the owl menu
void registerScene0123(Game &game) {
	game.registerStage(55, init);
}

} // End of namespace Halge

} // End of namespace NGI
