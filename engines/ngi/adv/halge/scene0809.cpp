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
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/halge/inventory.h"
#include "ngi/adv/halge/scenes.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/tools.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kFaceAni = 810,
	kChasePicture = 835,
	kLostPicture = 1302,
	kStageOwlMenu = 55,
	kSelectorChase = 13,
	kSelectorFailed = 14,
	kSelectorCaught = 15,
	kFinalTower = 7,
	kEndPhase = 74
};

// the variables of the scene (gameGlobals 4 .. 56)
struct FaceState {
	// the ticks of the chase
	int _chaseTicks = 0;
	// the share of the way that the picture goes towards the face in a tick
	float _follow = 0.0f;
	int _chaseCount = 0;
	// the phase of the end: 0 none, counts up to 74
	int _phase = 0;
	// the ticks until the face may wink again
	int _winkWait = 0;
	// the ticks that the level-up waits
	int _delay = 0;
	bool _inputEnabled = true;
};

FaceState s_state;

// Scene0809_startLevelUp (410BD0)
void startLevelUp(Game &game) {
	Message message(0, 1128, 0, 0, 0, 1, 0, 0, 0);

	Game::globalHandler(game, &message);
	s_state._delay = 18;

	AniObject *face = aniOf(game, kFaceAni);

	if (face)
		Ani::setStaticsAt(face, 400, 250, 814, 0);
}

// the tower of the level that was won is saved with the others
void saveProgress(Game &game) {
	Globals &globals = game._globals;
	const int tower = globals._tower;

	if (tower < Globals::kTowers) {
		if (game._progress > globals._towerState[tower])
			globals._towerState[tower] = game._progress;
		else if (globals._opened >= tower)
			return;

		if (globals._opened < tower)
			globals._opened = tower;

		game.writeProgress();
	}
}

// the end of the scene: the next stage, or the end of the game
void leave(Game &game) {
	Globals &globals = game._globals;

	globals._nextStage = globals._returnStage;
	globals._returnStage = 0;
	game._loadScreenOverride = 1;
	game._statusBar->_inventory->showPicture(976, false);
	game.sceneEnd();
}

void finishGame(Game &game) {
	Globals &globals = game._globals;

	game.showCursor(false);

	if (game._progress >= 1 && game._progress <= 10)
		game.playMovie("Fin6", false, false);
	else if (game._progress >= 11 && game._progress <= 13)
		game.playMovie("Fin12", false, false);

	game.fadePalette(0, 256, -1, false);
	game.showCursor(true);

	// the sound of the list on top of the stack, when the scene has a list
	SoundList *top = game._sound._lists.empty() ? nullptr : game._sound._lists.back();
	Sound *sound = game._sound.list(game._scene->_sceneId) && top ? top->byId(1352) : nullptr;

	if (sound)
		sound->release();

	globals._tower = 0;
	game._progress = 6;
	globals._returnStage = kStageOwlMenu;
	game._loadScreenOverride = 2;
	game.resetMainRoom();
	leave(game);
}

// the message 1008 with the level won: the next step of the end
void tickEnd(Game &game) {
	Globals &globals = game._globals;

	if (globals._tower == kFinalTower) {
		if (game._progress) {
			Message message(0, 1352, 0, 0, 0, 1, 0, 0, 0);

			Game::globalHandler(game, &message);
		}

		finishGame(game);
	} else if (game._progress) {
		leave(game);
	} else {
		finishGame(game);
	}
}

// the face that follows the picture, in the chase of the selector 13
void tickChase(Game &game) {
	Globals &globals = game._globals;
	AniObject *face = aniOf(game, kFaceAni);
	PictureObject *picture = game._scene->pictureById(kChasePicture, 0);

	// crash guard: the original takes the objects without a test
	if (!face || !picture)
		return;

	s_state._follow = 0.5f;

	const int targetX = face->pivotX() + 4 - 23;
	const int targetY = face->pivotY() - 104 - 23;
	const int pictureX = static_cast<int>(picture->_x);
	const int pictureY = static_cast<int>(picture->_y);

	s_state._follow = static_cast<float>(static_cast<double>(randomNumber() % 11 - 5) * 0.0099999998 + s_state._follow);

	if (s_state._follow >= 0.2) {
		if (s_state._follow > 0.80000001)
			s_state._follow = 0.8f;
	} else {
		s_state._follow = 0.2f;
	}

	const int x = static_cast<int>(static_cast<double>(targetX - pictureX) * s_state._follow) + pictureX;
	const int y = static_cast<int>(static_cast<double>(targetY - pictureY) * s_state._follow) + pictureY;

	picture->setPos(x, y);

	if (++s_state._chaseCount != s_state._chaseTicks)
		return;

	const int faceX = face->pivotX();
	const int faceY = face->pivotY();

	Ani::stopAnimPlain(face);
	picture->setPos(-1000, -1000);
	s_state._phase = 1;
	game._keepMusic = true;

	const int dx = faceX - x;
	const int dy = faceY - y;

	if (dx * dx + dy * dy >= 16900) {
		globals._selector = kSelectorFailed;
		Ani::startAnim(face, 805, 0);
	} else {
		globals._selector = kSelectorCaught;

		if (--game._progress) {
			Ani::startAnim(face, 812, 0);
		} else {
			PictureObject *lost = game._scene->pictureById(kLostPicture, 0);

			if (lost)
				lost->setPos(151, 216);

			Ani::startAnim(face, 1300, 0);
		}
	}
}

void updateCursor(Game &game) {
	if (!game._active)
		return;

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;

	game.setCursor(edgeCursor(game, x, y));
}

// the message 1008 (Scene0809_handleMessage 4100E0)
void handleTick(Game &game) {
	Globals &globals = game._globals;

	if (globals._selector == kSelectorChase)
		tickChase(game);

	if (globals._selector && globals._selector <= 12) {
		if (s_state._delay) {
			s_state._delay--;
		} else {
			game._progress++;
			globals._selector = 0;
			globals._tower++;

			AniObject *face = aniOf(game, kFaceAni);

			if (face) {
				Ani::setStaticsAt(face, 400, 250, 814, 0);
				Ani::startAnim(face, 814, 0);
			}

			s_state._phase = 24;
			saveProgress(game);
		}
	}

	if (s_state._phase) {
		s_state._phase++;

		if (s_state._phase == kEndPhase) {
			tickEnd(game);
			updateCursor(game);

			return;
		}
	}

	updateCursor(game);
}

// the message 1006: the face follows the mouse in the chase and now and then winks
void handleHover(Game &game, Message *message) {
	if (game._globals._selector != kSelectorChase)
		return;

	AniObject *face = aniOf(game, kFaceAni);

	// crash guard: the original takes the animation without a test
	if (!face)
		return;

	const int mouseX = g_ngi->_sceneRect.left + message->_x;
	const int mouseY = g_ngi->_sceneRect.top + message->_y;
	const int faceX = face->pivotX();
	const int faceY = face->pivotY();
	const Common::Point size = Ani::currentSize(face);

	int x = static_cast<int>(static_cast<double>(mouseX - faceX) * 0.2 + static_cast<double>(faceX));
	int y = static_cast<int>(static_cast<double>(mouseY - faceY) * 0.2 + static_cast<double>(faceY));

	if (size.x / 2 + x > 800)
		x = 800 - size.x / 2;

	if (size.y / 2 + y > 512)
		y = 512 - size.y / 2;

	if (x - size.x / 2 < 0)
		x = size.x / 2;

	if (y - size.y / 2 < 0)
		y = size.y / 2;

	face->setPos(x, y);

	if (!s_state._winkWait || !--s_state._winkWait) {
		if (!(randomNumber() & 7)) {
			Movement *movement = face->getMovement(811);

			if (movement)
				s_state._winkWait = (movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size()) + 1;

			Ani::startAnim(face, 811, 0);
		}
	}
}

void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 1001:
		game._scene->clickHit(g_ngi->_sceneRect.left + message->_x, g_ngi->_sceneRect.top + message->_y);

		if (!taken)
			dropHeldAfterClick(game);
		break;

	case 1006:
		handleHover(game, message);
		break;

	case 1008:
		handleTick(game);
		break;

	case 2001:
		updateCursor(game);
		break;

	case 2100:
		s_state._inputEnabled = message->_z != 0;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 151) {
			Message end(0, 2000, 0, 0, 0, 1, 0, 0, 0);

			handler(game, &end);
		}
		break;

	default:
		break;
	}
}

// Scene0809_init (410A80)
void init(Game &game) {
	Globals &globals = game._globals;

	game._scene->reset();
	game._hero = nullptr;
	game._handler = handler;

	game.sceneById(867);

	SoundList *list = game._sound.list(867);

	if (list)
		game._sound._lists.push_back(list);

	s_state._phase = 0;
	s_state._delay = 0;

	if (globals._selector == kSelectorChase) {
		AniObject *face = aniOf(game, kFaceAni);

		if (face) {
			Ani::setStaticsAt(face, 400, 250, 811, 0);
			face->_z = 100;
		}

		PictureObject *picture = game._scene->pictureById(kChasePicture, 0);

		if (picture) {
			picture->setPos(400, 0);
			picture->_z = 50;
		}

		randomNumber();
		s_state._chaseTicks = 12;
		s_state._chaseCount = 0;
	} else {
		startLevelUp(game);
	}

	game._scene->update(0);

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->hideAllIcons();
	inventory->setPage(1);
	inventory->resetPage();
	inventory->showPicture(976, true);
	s_state._winkWait = 0;
}

} // End of anonymous namespace

// Scene0809 (stage 54): the face of the owl after a tower
void registerScene0809(Game &game) {
	game.registerStage(54, init);
}

} // End of namespace Halge

} // End of namespace NGI
