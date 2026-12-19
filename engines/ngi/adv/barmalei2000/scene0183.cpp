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

#include "common/array.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"
#include "ngi/adv/barmalei2000/tools.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kHeroId = 184,
	kParrotId = 560,
	kLibraryScene = 429,
	kShipScene = 3242,
	kSeaScene = 842,
	kScene = 183
};

// unk_4E0E58, word_4E0E80, unk_4E0EE0, word_4E0F40: the statics and the movements that the hero
// takes from the animation 430 and the statics at the ends of the movements
const uint16 kHeroStatics[20] = {
	317, 16701, 212, 16596, 215, 312, 111, 16495, 2906, 19290, 2259, 2926, 1325, 3882, 17709, 20266, 0, 0, 0, 0
};
const uint16 kHeroMovements[49] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 254, 109, 255, 1257, 1141, 625, 596, 2782, 2907, 2911,
	132, 2960, 2909, 2783, 2908, 2910, 2923, 2927, 2928, 3499, 3881, 1326, 3880, 3886, 3884, 3885, 3883, 1988, 4474, 4411, 4413, 4412, 4414, 0, 0
};
const uint16 kHeroPrev[49] = {
	16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 16461, 0, 0, 77, 16461, 0, 16461, 77, 0, 0,
	0, 77, 0, 16461, 0, 0, 77, 0, 0, 77, 0, 0, 0, 16461, 0, 0, 0, 77, 16461, 77, 77, 16461, 16461, 0, 0
};
const uint16 kHeroNext[49] = {
	0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	77, 77, 77, 0, 0, 16461, 0, 0, 77, 0, 0, 0, 77, 0, 0, 0, 16461, 77, 16461, 77, 77, 16461, 16461, 0, 0
};

// unk_4EA964, word_4E0FA0, unk_4E0FA8, word_4E0FB0: what the animation 185 takes
const uint16 kBoatStatics[1] = { 0 };
const uint16 kBoatMovements[4] = { 1766, 1067, 1842, 0 };
const uint16 kBoatPrev[4] = { 16635, 16662, 16662, 0 };
const uint16 kBoatNext[4] = { 251, 16662, 16635, 0 };

// word_4CD924: the animations of the rope that move with the hero
const uint16 kRopeAnis[3] = { 2763, 2764, 954 };

// the lines of the parrot: unk_4E0E20, unk_4E0CA0, unk_4E0E4C and the gates unk_4E0E30, unk_4E0CB0,
// unk_4E0E50
const uint16 kSpeechRope[7] = { 8068, 8069, 8070, 8071, 8072, 8073, 8074 };
const uint16 kSpeechHouse[7] = { 8054, 8055, 8056, 8057, 8058, 8059, 8060 };
const uint16 kSpeechShort[2] = { 8075, 8076 };
const int kGateSeven[7] = { 1, 1, 1, 1, 1, 1, 1 };
const int kGateShort[2] = { 1, 1 };

// dword_4EA920 to dword_4EA93C: the points of the two ropes (A, B up the cliff, C, D the second)
const int kRopeAx = 533;
const int kRopeAy = 1517;
const int kRopeBx = 424;
const int kRopeBy = 245;
const int kRopeCx = 447;
const int kRopeCy = 1585;
const int kRopeDx = 534;
const int kRopeDy = 265;

// the variables of the stage that only its code uses
struct State {
	/** word_4EA940: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4EA94C: the scene takes clicks; the message 2100 sets it */
	bool _inputEnabled = false;
	/** dword_4EA950: the hero hangs on a rope */
	bool _onRope = false;
	/** dword_4EA954: the parrot comes to the hero when it has stopped */
	bool _parrotComes = false;
	/** dword_4EA958: the parrot has been sent off the rope and goes on flying when it stops */
	bool _parrotFlies = false;
	/** dword_4EA95C: how often the parrot's speech movement repeats */
	int _speechRepeats = 0;
	/** dword_4EA960: how often the hero has been asked to leave for the finale */
	int _finaleAsks = 0;
	/** dword_4EA918: the item 7 is spent */
	bool _itemSpent = false;
	/** dword_4EA910, dword_4EA914: where the parrot is told to wait for the hero */
	int _parrotPlaceX = 0;
	int _parrotPlaceY = 0;
	/** dword_4F0E04: the movie flic4 has been played */
	bool _movieSeen = false;
	/** dword_4F0E08, dword_4F0E0C: the scene 3242 plays the first and the second part of the finale */
	bool _finaleFirst = false;
	bool _finaleSecond = false;
};

State s_state;

// the music is the sound: it loads, and when the music is not off it plays in a loop
void playMusic(Game &game, Sound *sound) {
	// crash guard: the original takes the sound without a test
	if (!sound)
		return;

	game._sound._music = sound;
	sound->load();

	if (sound->buffer() && game._sound._musicVolume > game._sound._minVolume) {
		sound->buffer()->setVolume(game._sound._musicVolume);
		sound->play(1);
	}
}

// the music of the stage stops
void stopMusic(Game &game) {
	if (game._sound._music) {
		game._sound._music->release();
		game._sound._music = nullptr;
	}
}

// the scene that runs goes to the scene (the menu of the interface goes first)
void switchScene(Game &game, int sceneId) {
	game.dropMenu();
	game._scene = game.sceneById(sceneId);
}

// AniObject_hide of an animation of the scene
void hideAni(Game &game, int id) {
	AniObject *ani = aniOf(game, id);

	// crash guard: the original takes the animation without a test
	if (ani)
		Ani::hide(ani);
}

// AniObject_placeAtMovement of an animation of the scene
void placeAni(Game &game, int id, int x, int y, int movement) {
	AniObject *ani = aniOf(game, id);

	// crash guard: the original takes the animation without a test
	if (ani)
		Ani::setStaticsAt(ani, x, y, movement, 0);
}

// ExCommand_ctor and the append at the end of the queue (sub_4A331B)
void appendCommand(MessageQueue *queue, int parentId, int kind, int number, int x, int y, int z, int wait) {
	queue->addCommandToEnd(new Command(parentId, kind, number, x, y, z, wait, 0, 0, 0));
}

// Scene0183_isRopeUsable (422290): the second rope can be used, the animation 2763 shows
bool isRopeUsable(Game &game, int x) {
	if (s_state._inputEnabled && x > kRopeBx + 50) {
		AniObject *rope = aniOf(game, 2763);

		// crash guard: the original takes the animation without a test
		return rope && (rope->_flags & 4);
	}

	return false;
}

// Scene0183_isLeftOfRopeD (423010)
bool isLeftOfRopeD(int x, int y) {
	return y > kRopeAy - 50 && x < kRopeCx;
}

// Scene0183_isLeftOfRopeB (423060)
bool isLeftOfRopeB(int x, int y) {
	return y < kRopeDy + 100 && x < kRopeBx;
}

// Scene0183_buildGroundWalkQueue (421770)
MessageQueue *buildGroundWalkQueue(Game &game, bool fit, int startStatics, int x, int y, int startX, int startY) {
	AniObject *hero = game._hero;
	MessageQueue *queue = nullptr;
	int fromX = startX;
	int fromY = startY;

	if (startX == -1 && startY == -1) {
		fromX = hero->pivotX();
		fromY = hero->pivotY();
	}

	bool ropeUsable = false;
	bool toRope = false;

	if (x > kRopeBx - 100) {
		ropeUsable = isRopeUsable(game, x);

		if (fromY >= 1000) {
			x = kRopeCx;
			y = kRopeCy;
		} else {
			if (!ropeUsable && x > kRopeBx + 50)
				toRope = true;

			x = kRopeBx;
			y = kRopeBy;
		}

		fit = true;
	}

	if (!fit && x < 150)
		x = fromY >= 1000 ? 80 : -280;

	if (ABS(x - fromX) > 60 || hero->currMovement() || (fit && ABS(x - fromX) > 5)) {
		uint16 cycle[2] = { 0, 0 };
		int endStatics;

		if (x <= fromX) {
			cycle[0] = 321;
			endStatics = 16461;
		} else {
			cycle[0] = 319;
			endStatics = 77;
		}

		queue = Ani::makeRunQueue(hero, x, y, 1, cycle, endStatics, 0, startStatics, startX, startY, fit);
	}

	const int heroZ = static_cast<int>(hero->_z);

	if (ropeUsable) {
		if (!queue)
			queue = new MessageQueue(0x1EC6);

		appendCommand(queue, kHeroId, 17, 2100, x, y, 0, 0);
		appendCommand(queue, kHeroId, 5, 253, x, y, heroZ, 1);

		if (x == kRopeBx && y == kRopeBy) {
			appendCommand(queue, kHeroId, 1, 2760, 0, 0, 0, 1);

			if (!game._parrotPresent)
				appendCommand(queue, kHeroId, 18, 3005, 0, 0, 0, 1);
		} else {
			appendCommand(queue, 2764, 6, 2761, x, y, heroZ, 0);
			appendCommand(queue, kHeroId, 1, 2771, 0, 0, 0, 1);
		}

		if (game._parrotPresent) {
			appendCommand(queue, kHeroId, 17, 2004, x, y, 0, 0);
			appendCommand(queue, kHeroId, 17, 2100, x, y, 1, 0);
		}
	} else if (toRope) {
		if (!queue)
			queue = new MessageQueue(0x1EC6);

		appendCommand(queue, kHeroId, 18, 2929, 0, 0, 0, 1);
	}

	return queue;
}

// Scene0183_buildRopeWalkQueue (422310)
MessageQueue *buildRopeWalkQueue(Game &game, int startStatics, int x, int y, int startX, int startY) {
	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	MessageQueue *queue = nullptr;
	int fromY = startY;

	if (startX == -1 && startY == -1)
		fromY = hero->pivotY();

	bool fit = false;
	bool climb = false;

	if (isLeftOfRopeD(x, y)) {
		x = kRopeAx;
		y = kRopeAy;
		fit = true;
		climb = true;
	}

	if (y <= kRopeAy - 100) {
		if (isLeftOfRopeB(x, y)) {
			x = kRopeDx;
			y = kRopeDy;
			fit = true;
			climb = true;
		} else if (y < 300) {
			x = kRopeDx;
			y = kRopeDy;
			fit = true;
		}
	} else {
		x = kRopeAx;
		y = kRopeAy;
		fit = true;
	}

	if (ABS(y - fromY) > 60 || hero->currMovement() || (fit && ABS(y - fromY) > 5)) {
		uint16 cycle[2] = { static_cast<uint16>(y <= fromY ? 186 : 2755), 0 };

		queue = Ani::makeRunQueue(hero, x, y, 1, cycle, 187, 1, startStatics, startX, startY, fit);

		if (y <= fromY || static_cast<int>(scene->_x) >= 0) {
			if (y < fromY && scene->_y > 0)
				scene->_y = 0;
		} else {
			scene->_y = 0;
		}
	}

	if (climb) {
		const int heroZ = static_cast<int>(hero->_z);

		if (!queue)
			queue = new MessageQueue(0x1EC6);

		if (x == kRopeDx && y == kRopeDy) {
			appendCommand(queue, kHeroId, 17, 2100, x, y, 0, 0);
			appendCommand(queue, kHeroId, 5, 2761, x, y, heroZ, 1);
			appendCommand(queue, 2763, 6, 2761, x, y, heroZ, 0);
			appendCommand(queue, kHeroId, 1, 2761, 0, 0, 0, 1);
		} else {
			appendCommand(queue, kHeroId, 17, 2100, x, y, 0, 0);
			appendCommand(queue, kHeroId, 5, 2762, x, y, heroZ, 1);
			appendCommand(queue, 2764, 6, 2761, x, y, heroZ, 0);
			appendCommand(queue, kHeroId, 1, 2762, 0, 0, 0, 1);
		}

		appendCommand(queue, kHeroId, 17, 2004, x, y, 1, 0);
		appendCommand(queue, kHeroId, 17, 2100, x, y, 1, 0);
	}

	return queue;
}

// Scene0183_leaveToFinale (421520)
void leaveToFinale(Game &game) {
	State &state = s_state;

	if (++state._finaleAsks <= 1)
		return;

	if (state._finaleSecond) {
		postMessage(game, 0, 130, 0, 0, 56);

		return;
	}

	state._finaleSecond = true;
	switchScene(game, kShipScene);

	Scene *scene = game._scene;

	scene->reset();

	AniObject *item = game.sceneById(kLibraryScene)->aniById(593, 0);

	// crash guard: the original takes the animation without a test
	if (item)
		scene->enterAni(item, true);

	runQueue(copyQueue(scene, 3476, 0));
}

// Scene0183_scrollByHero (4230B0): the view follows the hero up and down the rope
void scrollByHero(Game &game) {
	Scene *scene = game._scene;
	const int y = game._hero->pivotY();
	const int movement = movementIdOf(game._hero);
	const int step = g_ngi->_scrollSpeed;
	const Common::Rect &view = g_ngi->_sceneRect;

	if (movement >= 2760 && (movement <= 2762 || movement == 2771))
		return;

	if (y <= view.top + 250) {
		if (y < view.top + 230)
			scene->_y = -3 * step;
	} else {
		scene->_y = 3 * step;
	}

	if (movement == 186) {
		if (scene->_y > 0)
			scene->_y = 0;
	} else if (movement == 2755 && scene->_y < 0) {
		scene->_y = 0;
	}
}

// Scene0183_steerParrot (423220): the parrot follows the hero up and down the rope
void steerParrot(Game &game) {
	AniObject *parrot = aniOf(game, kParrotId);

	if (!parrot)
		return;

	const int parrotMovement = movementIdOf(parrot);
	const int heroMovement = movementIdOf(game._hero);
	const int x = parrot->pivotX();
	const int y = parrot->pivotY();
	const int heroY = game._hero->pivotY();
	int stepX = 0;
	int stepY = 0;

	if (parrotMovement != 23 && parrotMovement != 1093) {
		if (parrotMovement == 562) {
			if (x > 250)
				stepX = -8;

			if (y <= (heroY >= 1000 ? 1552 : 227)) {
				if (y < (heroY >= 1000 ? 1548 : 223))
					stepY = 2;
			} else {
				stepY = -2;
			}

			if (!stepX && !stepY) {
				Ani::moveToStaticOrIdle(parrot, 317);
				s_state._parrotComes = true;
			}
		}

		Ani::setStepMove(parrot, 0, 0, stepX, stepY);

		return;
	}

	if (s_state._onRope || heroMovement == 2760 || heroMovement == 2771) {
		if (x < 250)
			stepX = 8;

		if (y < heroY - 30) {
			Ani::setStepMove(parrot, 0, 0, stepX, 8);

			return;
		}

		if (y > heroY + 30)
			stepY = -8;
	} else {
		Ani::stopAnimPlain(parrot);
		game._groups->fadeOut(kParrotId);
		Ani::moveToStatic(parrot, 16424);
	}

	Ani::setStepMove(parrot, 0, 0, stepX, stepY);
}

// Scene0183_getCursor (4234C0): the cursor of the place under the mouse
void updateCursor(Game &game) {
	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled)
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;

	if (y >= view.bottom) {
		game.setCursor(game._statusBar->_inventory->cursor());

		return;
	}

	if (s_state._onRope) {
		int cursor;

		if (isLeftOfRopeB(x, y) || isLeftOfRopeD(x, y))
			cursor = kCursorLeft;
		else if (y < view.top + 200)
			cursor = kCursorUp;
		else if (y <= view.bottom - 200)
			cursor = kCursorPointer;
		else
			cursor = kCursorDown;

		game.setCursor(cursor);

		return;
	}

	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	bool other = false;
	int cursor = kCursorPointer;

	if (id <= 560) {
		if (id == kParrotId) {
			AniObject *parrot = aniOf(game, kParrotId);

			if (staticsIdOf(parrot) == 2977)
				cursor = kCursorHand;
			else
				other = true;
		} else if (id == kHeroId) {
			cursor = heldItemCursor(game);
		} else {
			other = true;
		}
	} else if (id > 2773) {
		if (id == 2794 || id == 4718)
			cursor = kCursorHand;
		else
			other = true;
	} else if (id == 2773) {
		cursor = kCursorRightDown;
	} else if (id == 2018) {
		cursor = kCursorHand;
	} else {
		other = true;
	}

	if (other) {
		if (isRopeUsable(game, x))
			cursor = kCursorRight;
		else if (y >= 1000)
			cursor = kCursorPointer;
		else
			cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene0183_handleMessage (41D850): the message 130, the end of a part of the stage
void handleStageCommand(Game &game, Message *message) {
	State &state = s_state;

	switch (message->_z) {
	case 5:
		leaveToFinale(game);
		break;

	case 34: {
		bool played = state._movieSeen;

		if (!state._movieSeen && !game.playMovie("flic4", false, true)) {
			state._movieSeen = true;
			played = true;
		}

		if (!played)
			break;

		if (state._finaleFirst) {
			SoundList *list = game._sound.list(game._scene->_sceneId);
			Sound *sound = list ? list->byId(1846) : nullptr;

			if (sound)
				sound->release();

			postMessage(game, 0, 130, 0, 0, 55);
		} else {
			state._finaleFirst = true;
			switchScene(game, kShipScene);

			Scene *scene = game._scene;

			scene->reset();

			AniObject *item = game.sceneById(kLibraryScene)->aniById(593, 0);

			// crash guard: the original takes the animation without a test
			if (item)
				scene->enterAni(item, true);

			MessageQueue *queue = copyQueue(scene, 3464, 0);

			if (game._sound.list(scene->_sceneId)) {
				Sound *sound = sceneSound(game, game.sceneById(kScene), 1846);

				if (sound)
					sound->release();
			}

			runQueue(queue);
		}
		break;
	}

	case 55: {
		game.fadePalette(0, 256, -1, true);

		if (game._sound._music) {
			// crash guard: the original takes the buffer without a test
			if (game._sound._music->buffer())
				game._sound._music->buffer()->stop();

			game._sound._music->release();
			playMusic(game, sceneSound(game, game.sceneById(kScene), 4764));
		}

		removeAniById(game, 593);
		switchScene(game, kScene);

		Scene *scene = game._scene;

		queueOn(game._hero, copyQueue(scene, 3478, 0));
		game.setScenePalette(scene, true, true);
		break;
	}

	default: {
		AniObject *parrot = aniOf(game, kParrotId);

		if (parrot && game._parrotPresent && (parrot->_flags & 4)) {
			Ani::setStatic(parrot, 40);
			Ani::startAnimEx(parrot, 23, 0);
			Ani::setStepMove(parrot, 0, 0, 4, -2);
		}

		game._exitCode = 1;

		if (game._sound._music && game._sound._music->id() == 4763)
			game._keepMusic = true;

		game.sceneEnd();
		break;
	}
	}
}

// Scene0183_handleMessage (41D850): the message 284, a movement of the hero has started
void handleMovementStart(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != kHeroId)
		return;

	if (movementIdOf(game._hero) == 2960)
		hideAni(game, kParrotId);
	else if (game._hero->pivotY() >= 1000)
		hideAni(game, 2764);
	else
		hideAni(game, 2763);
}

// Scene0183_handleMessage (41D850): the message 285, the end of a movement that the scene started
void handleMovementDone(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == 2018) {
		parrotPickup(game);

		return;
	}

	if (id != kHeroId)
		return;

	AniObject *hero = game._hero;
	const int movement = movementIdOf(hero);

	if (movement == 2960) {
		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (!parrot)
			return;

		Ani::setStaticsAt(parrot, hero->pivotX() + 29, hero->pivotY() + 27, 2958, 0);

		if (game._parrotPresent) {
			game._parrot.start(100, kParrotId, parrot->pivotX(), parrot->pivotY());
			game._parrot.setRightLimit(300);
			stageVars()._parrotX = -1;
			stageVars()._parrotY = -1;
		} else {
			queueOn(parrot, libraryQueue(game, 2971, false));
		}

		return;
	}

	if (movement == 1988 || movement == 4318 || (movement >= 4411 && movement <= 4414) || movement == 4474) {
		boyMovementEnd(game);

		return;
	}

	if (hero->pivotY() >= 1000)
		placeAni(game, 2764, 519, 1360, 866);
	else
		placeAni(game, 2763, 517, 379, 866);
}

// Scene0183_handleMessage (41D850): the message 1001
void handleClick(Game &game, Message *message, bool taken) {
	State &state = s_state;
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		MessageQueue *queue = nullptr;

		if (state._onRope) {
			queue = buildRopeWalkQueue(game, 0, x, y, -1, -1);
		} else {
			const int id = static_cast<uint16>(game._scene->clickHit(x, y));
			bool walk = false;

			if (id > 560) {
				if (id > 2773) {
					if (id != 2794) {
						if (id == 4718)
							sendGlobal(game, 0, 4734);
						else
							walk = true;
					}
				} else if (id != 2773) {
					if (id == 2018)
						parrotItemQueue(game, true);
					else
						walk = true;
				}
			} else if (id != kParrotId && id != kHeroId) {
				walk = true;
			}

			if (walk && !state._heldItem)
				queue = buildGroundWalkQueue(game, false, 0, x, y, -1, -1);
		}

		runOnObject(game._hero, queue);
	}

	if (state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		state._heldItem = 0;
	}
}

// Scene0183_handleMessage (41D850): the message 1008, the exit, the parrot, the cursor, the view
void handleTick(Game &game) {
	Scene *scene = game._scene;

	if (scene->_sceneId != kScene)
		return;

	if (game._hero && game._hero->pivotY() < 1000) {
		if (exitDirection(game)) {
			game._exitCode = 0;
			game._keepMusic = true;
			game.sceneEnd();

			return;
		}
	}

	steerParrot(game);
	updateCursor(game);
	scrollByHero(game);
}

// Scene0183_handleMessage (41D850): the message 1011, a movement of the hero is about to start
void handleMovementStarted(Game &game, Message *message) {
	if (static_cast<uint16>(message->_parentId) != kHeroId)
		return;

	switch (message->_z) {
	case 2760:
	case 2771:
		if (game._parrotPresent) {
			AniObject *parrot = aniOf(game, kParrotId);

			if (parrot) {
				game._parrot.release();
				game._parrot.setSpeechList(7, kSpeechRope, kGateSeven);
				game._parrot.setSpeechFlags(2);
				s_state._parrotFlies = true;
				Ani::moveToStaticOrIdle(parrot, 40);
			}
		}
		break;

	case 2761:
	case 2762:
		for (int i = 0; i < 3; i++) {
			AniObject *ani = aniOf(game, kRopeAnis[i]);

			// crash guard: the original takes the animation without a test
			if (ani)
				Ani::moveToStaticWait(ani, 844);
		}
		break;

	case 2782:
		if (stageVars()._houseVariant) {
			game._statusBar->_inventory->clickSlot7();
			game._parrot.setLeftEdgeFree(0);
		}
		break;

	default:
		break;
	}
}

// Scene0183_handleMessage (41D850): the message 1012 of the hero
void handleHeroMovementEnd(Game &game, Message *message) {
	Inventory *inventory = game._statusBar->_inventory.get();
	const int movement = message->_z;

	if (movement <= 2755) {
		if (movement == 2755) {
			if (game._hero->pivotY() > 1500)
				postMessage(game, 0, 1001, 100, 400, 0);
		} else if (movement == 813 && game._sound._music && game._sound._music->id() != 4763) {
			game._sound._music->release();
			game._sound._music = nullptr;
		}

		return;
	}

	if (movement <= 2771) {
		if (movement == 2771 || movement == 2760) {
			for (int i = 0; i < 3; i++) {
				AniObject *ani = aniOf(game, kRopeAnis[i]);

				// crash guard: the original takes the animation without a test
				if (ani && !(ani->_flags & 1))
					Ani::startAnimEx(ani, 866, 0);
			}
		} else if (movement > 2760 && movement <= 2762) {
			for (int i = 0; i < 3; i++) {
				AniObject *ani = aniOf(game, kRopeAnis[i]);

				// crash guard: the original takes the animation without a test
				if (ani && (ani->_flags & 1))
					Ani::stopAnimPlain(ani);
			}
		}

		return;
	}

	if (movement > 3880) {
		if (movement != 3883)
			return;
	} else if (movement != 3880) {
		switch (movement) {
		case 2909:
			if (inventory->itemState(7) != 1) {
				inventory->setItemState(7, 0);
				inventory->addItem(7, true);
			}
			break;

		case 2910:
			inventory->setItemState(7, 0);
			inventory->addItem(7, true);
			break;

		case 2911:
			if (inventory->held())
				inventory->dropHeld(false);

			inventory->setItemState(7, 2);

			if (game._sound._music) {
				game._sound._music->release();
				game._sound._music = nullptr;
				playMusic(game, sceneSound(game, game._scene, 4859));
			}
			break;

		default:
			break;
		}

		return;
	}

	inventory->setItemState(19, 0);
	inventory->addItem(19, true);
}

// Scene0183_handleMessage (41D850): the message 1012 of the parrot
void handleParrotMovementEnd(Game &game, Message *message) {
	State &state = s_state;
	AniObject *parrot = aniOf(game, kParrotId, message->_param);
	const int movement = message->_z;

	if (movement > 563) {
		if (movement > 1037) {
			if (movement == 1044) {
				if (state._parrotComes) {
					state._parrotComes = false;
					Ani::queueMessageQueue(parrot, nullptr);
					game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());

					if (game._hero->pivotY() >= 600) {
						game._parrot.setSpeechList(2, kSpeechShort, kGateShort);
						game._parrot.setSpeechFlags(1);
					} else {
						game._parrot.setSpeechList(7, kSpeechHouse, kGateSeven);
						game._parrot.setSpeechFlags(2);
					}

					return;
				}
			} else if (movement == 1093) {
				if (state._speechRepeats <= 1) {
					Ani::startAnim(parrot, 23, 0);
				} else {
					state._speechRepeats--;
					Ani::startAnim(parrot, 1093, 0);
				}

				return;
			} else if (movement == 2958) {
				stageVars()._parrotX = parrot->pivotX();
				stageVars()._parrotY = parrot->pivotY();
				state._parrotPlaceX = stageVars()._parrotX - 85;
				state._parrotPlaceY = stageVars()._parrotY - 60;
				game._parrotPresent = false;

				return;
			}
		} else if (movement == 1037 || movement == 564) {
			if (state._parrotFlies) {
				state._parrotFlies = false;
				Ani::queueMessageQueue(parrot, nullptr);
				Ani::startAnim(parrot, 23, 0);
			}

			return;
		}
	} else {
		if (movement == 563) {
			Ani::queueMessageQueue(parrot, nullptr);
			Ani::startAnimEx(parrot, 562, 0);

			return;
		}

		if (movement == 23) {
			if (randomNumber() % 7) {
				Ani::startAnim(parrot, 23, 0);
			} else {
				uint16 soundId = 0;

				state._speechRepeats = game._parrot.playNextSpeech(soundId, 1093, parrot);

				if (state._speechRepeats) {
					Ani::startAnim(parrot, 1093, 0);
					postMessage(game, 0, soundId, 0, 0, 0);
				} else {
					Ani::startAnim(parrot, 23, 0);
				}
			}

			return;
		}
	}

	game._parrot.onMovementEnd(message);
}

// Scene0183_handleMessage (41D850): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);

	if (id == kHeroId) {
		handleHeroMovementEnd(game, message);
	} else if (id == kParrotId) {
		handleParrotMovementEnd(game, message);
	} else if (id == 2754) {
		AniObject *ani = aniOf(game, id, message->_param);

		if (!ani)
			ani = game.sceneById(kScene)->aniById(2754, 0);

		// crash guard: the original takes the animation without a test
		if (ani) {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::startAnim(ani, 866, 0);
		}
	}
}

// Scene0183_handleMessage (41D850): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	State &state = s_state;
	AniObject *parrot = aniOf(game, kParrotId);

	switch (message->_z) {
	case 0:
		if (!state._itemSpent && stageVars()._houseVariant) {
			queueOn(parrot, copyQueue(game._scene, 3972, 0));
		} else {
			game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
			game._parrot.setRightLimit(300);
			stageVars()._parrotX = -1;
			stageVars()._parrotY = -1;
			game._parrot.setLeftEdgeFree(1);

			if (stageVars()._houseVariant) {
				if (g_ngi->_sceneRect.top < 200) {
					game._parrot.setSpeechList(7, kSpeechHouse, kGateSeven);
					game._parrot.setSpeechFlags(2);
				} else {
					game._parrot.setSpeechList(7, kSpeechRope, kGateSeven);
					game._parrot.setSpeechFlags(2);
				}
			}
		}
		break;

	case 1:
		runQueue(copyQueue(game._scene, 3960, 0));
		stageVars()._parrotX = -1;
		stageVars()._parrotY = -1;
		break;

	case 3:
		game._parrot.attach();
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(aniOf(game, kParrotId), 0, 0, 2, 0);
		break;

	case 5:
		game._parrot.release();
		break;

	default:
		break;
	}
}

// Scene0183_handleMessage (41D850): the message 2004
void handleCommand(Game &game, Message *message) {
	State &state = s_state;
	const int id = static_cast<uint16>(message->_parentId);

	if (id > 430) {
		if (id == kParrotId) {
			handleParrotCommand(game, message);
		} else if (id == 2754) {
			if (message->_z == 1 || message->_z == 2) {
				if (game._sound.list(game._scene->_sceneId))
					playMusic(game, sceneSound(game, game._scene, message->_z == 1 ? 4577 : 4578));
			}
		}
	} else if (id == 430) {
		if (state._inputEnabled && !state._onRope && !game._parrotPresent) {
			MessageQueue *queue = libraryQueue(game, 2970, false);

			setCommandPos(queue, 3, state._parrotPlaceX, state._parrotPlaceY);
			setQueueObject(queue, kHeroId, 0);
			queueOn(game._hero, queue);
		}
	} else if (id == kHeroId) {
		if (message->_z == 0)
			state._onRope = true;
		else if (message->_z == 1)
			state._onRope = false;
		else if (message->_z == 1717)
			game.enterSea();
	}
}

// Scene0183_handleMessage (41D850): the click on the rope at the foot of the cliff
void clickRope(Game &game) {
	State &state = s_state;
	MessageQueue *queue = buildGroundWalkQueue(game, false, 0, kRopeCx, kRopeCy, -1, -1);

	if (!queue)
		queue = new MessageQueue(0x15B3);

	appendCommand(queue, kHeroId, 1, 813, 0, 0, 0, 1);
	appendCommand(queue, kHeroId, 6, 813, 0, 0, 0, 0);
	appendCommand(queue, kHeroId, 2, 1, 0, 0, 0, 1);

	AniObject *parrot = aniOf(game, kParrotId);

	appendCommand(queue, kHeroId, 17, 130, 0, 0, 5, 0);

	if (!parrot)
		leaveToFinale(game);

	runOnObject(game._hero, queue);

	if (parrot) {
		queue = libraryQueue(game, 3958, true);
		setCommandZ(queue, 1, 8077);
		appendCommand(queue, kHeroId, 17, 130, 0, 0, 5, 0);
		game._parrot.release();

		const int y = parrot->pivotY();
		const int x = parrot->pivotX();

		if (y < 1600) {
			Ani::queueMessageQueue(parrot, nullptr);
			Ani::setStaticsAt(parrot, x, 1620, 1044, 0);
		}

		queueOn(parrot, queue);
	}

	state._inputEnabled = false;
	game.setWaitCursor();
	state._parrotComes = false;
}

// Scene0183_handleMessage (41D850): the click on the parrot that sits on the ground
void clickParrot(Game &game) {
	State &state = s_state;
	AniObject *parrot = aniOf(game, kParrotId);

	// crash guard: the original takes the animation without a test
	if (!parrot || (parrot->_flags & 1) || staticsIdOf(parrot) != 2977)
		return;

	if (state._heldItem) {
		if (state._heldItem != 3452 && state._heldItem != 4436)
			return;

		MessageQueue *queue = libraryQueue(game, 3448, true);

		setCommandZ(queue, 3, 8050);
		setCommandNumber(queue, 7, 24);
		queueOn(parrot, queue);
		game._statusBar->_inventory->dropHeld(true);
		state._heldItem = 0;
		game._parrotPresent = true;
		state._inputEnabled = false;
		game.setWaitCursor();
		state._itemSpent = true;

		const int target = MIN(parrot->pivotX() + 200, 400);

		queue = buildGroundWalkQueue(game, false, 0, target, 300, -1, -1);

		if (queue) {
			appendCommand(queue, kHeroId, 19, 16461, 0, 0, 0, 1);
			runOnObject(game._hero, queue);
		} else {
			Ani::moveToStatic(game._hero, 16461);
		}

		sendGlobal(game, 0, 4601);

		return;
	}

	if (state._inputEnabled && !state._onRope && !game._parrotPresent) {
		MessageQueue *queue = buildGroundWalkQueue(game, true, 0, state._parrotPlaceX, state._parrotPlaceY, -1, -1);

		if (queue) {
			appendCommand(queue, 430, 17, 2004, 0, 0, 0, 1);
			runOnObject(game._hero, queue);
		} else {
			postMessage(game, 430, 2004);
		}
	}
}

// Scene0183_handleMessage (41D850): the message 2103, the click on an object
void handleObjectClick(Game &game, Message *message) {
	State &state = s_state;
	const int id = static_cast<uint16>(message->_parentId);

	if (id > 560) {
		if (id == 2773) {
			clickRope(game);
		} else if (id == 2794 && state._heldItem == 2820) {
			runQueue(copyQueue(game._scene, 2795, 0));
			game._statusBar->_inventory->dropHeld(true);
			state._heldItem = 0;
		}
	} else if (id == kParrotId) {
		clickParrot(game);
	} else if (id == kHeroId) {
		useHeldItem(game, state._heldItem);
	}
}

// Scene0183_handleMessage (41D850)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 12:
		if (game._sound.list(game._scene->_sceneId)) {
			stopMusic(game);

			Sound *sound = sceneSound(game, game._scene, 1846);

			// crash guard: the original takes the sound without a test
			if (sound)
				sound->play(1);
		}
		break;

	case 130:
		handleStageCommand(game, message);
		break;

	case 284:
		handleMovementStart(game, message);
		break;

	case 285:
		handleMovementDone(game, message);
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1011:
		handleMovementStarted(game, message);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2000:
		if (static_cast<uint16>(message->_parentId) == kParrotId && message->_z == 177) {
			game._parrot.setSpeechList(7, kSpeechRope, kGateSeven);
			game._parrot.setSpeechFlags(2);
		}
		break;

	case 2001:
		if (game._scene->_sceneId == kScene)
			scrollByHero(game);
		break;

	case 2004:
		handleCommand(game, message);
		break;

	case 2100:
		s_state._inputEnabled = message->_z != 0;

		if (!s_state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		if (static_cast<uint16>(message->_parentId) == 151 && s_state._onRope) {
			if (game._hero->pivotY() >= kRopeDy + 70)
				queueOn(game._hero, copyQueue(game._scene, 2949, 0));
			else
				postMessage(game, 0, 1001, 100, 100, 0);
		}
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	default:
		break;
	}
}

// the hero takes the statics and the movements of the animation 731 of the scene 702 (the sea trip)
void borrowFromTrip(Game &game) {
	AniObject *hero = game._hero;
	AniObject *source = game.sceneById(702)->aniById(731, 0);

	// crash guard: the original takes the animation without a test
	if (!source)
		return;

	Statics *statics = source->getStatic(814);
	Movement *movement = source->getMovement(813);

	movement->_prevStatic = hero->getStatic(77);
	Ani::addStatics(hero, statics);
	Ani::addMovement(hero, movement);

	statics = source->getStatic(182);
	movement = source->getMovement(1000);
	movement->_nextStatic = hero->getStatic(77);
	Ani::addStatics(hero, statics);
	Ani::addMovement(hero, movement);

	movement = source->getMovement(2057);
	movement->_nextStatic = hero->getStatic(16461);
	statics = source->getStatic(17194);
	Ani::addMovement(hero, movement);
	Ani::addStatics(hero, statics);
}

// Scene0183_init (423880): the entry of the hero by the exit that was taken
void enterByExit(Game &game) {
	Scene *scene = game._scene;
	Inventory *inventory = game._statusBar->_inventory.get();
	StageVars &vars = stageVars();

	switch (game._exitCode) {
	case 0:
	case 2: {
		inventory->setItemState(1, 2);

		MessageQueue *queue;

		if (game._exitCode == 2) {
			runQueue(copyQueue(scene, 2834, 0));
			queue = copyQueue(scene, 3976, 0);
		} else {
			queue = copyQueue(scene, 2833, 0);

			if (game._progressFlags & 0x80) {
				PictureObject *picture = scene->pictureById(4660, 0);

				// crash guard: the original takes the picture without a test
				if (picture) {
					picture->setPos(-177, 1499);
					picture->_z = 200;
				}
			} else {
				runQueue(queue);
				queue = libraryQueue(game, 2757, true);
				setCommandPos(queue, 0, queue && queue->getCommandByIndex(0) ? queue->getCommandByIndex(0)->_x : 0, 1600);
			}
		}

		runQueue(queue);
		break;
	}

	case 1: {
		if (inventory->itemState(7) == 1 && vars._houseVariant) {
			runQueue(copyQueue(scene, 2786, 0));
		} else {
			MessageQueue *queue = libraryQueue(game, 2756, true);

			setQueueObject(queue, kHeroId, 0);
			addCommandY(queue, 1, -50);
			runQueue(queue);
		}

		if (game._parrotPresent) {
			MessageQueue *queue = libraryQueue(game, 2757, true);

			addCommandY(queue, 0, -40);

			Command *command = queue ? queue->getCommandByIndex(0) : nullptr;

			if (command)
				command->_x -= 110;

			runQueue(queue);
		} else {
			AniObject *parrot = aniOf(game, kParrotId);

			// crash guard: the original takes the animation without a test
			if (parrot) {
				Ani::setStaticsAt(parrot, vars._parrotX, vars._parrotY, 2959, 0);
				parrot->_z = 55;
			}
		}
		break;
	}

	case 4:
		runQueue(copyQueue(scene, 3480, 0));
		break;

	default:
		break;
	}
}

// Scene0183_init (423880)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();
	State &state = s_state;

	game._hero = scene->aniById(kHeroId, 0);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);
	borrowFromTrip(game);
	game._borrow.borrowMovementsFor(kBoatStatics, kBoatMovements, kBoatPrev, kBoatNext, scene->aniById(185, 0));

	AniObject *parrot = aniOf(game, kParrotId);

	if (parrot || game._exitCode >= 4) {
		if (game._exitCode == 4 && parrot)
			removeAniById(game, kParrotId);
	} else {
		AniObject *library = game.sceneById(kLibraryScene)->aniById(kParrotId, 0);

		// crash guard: the original takes the animation without a test
		if (library)
			scene->enterAni(library, true);
	}

	game._handler = handler;
	game._entryQueue = copyQueue(scene, 198, 0);

	// crash guard: the original takes the queue without a test
	if (game._entryQueue)
		runQueue(new MessageQueue(game._entryQueue, 0, 0));

	scene->update(0);
	scene->update(0);
	state._inputEnabled = false;
	game.setWaitCursor();
	enterByExit(game);
	state._itemSpent = inventory->itemState(7) == 2;

	if ((game._progressFlags & 0x80) || inventory->itemState(1) != 2) {
		if (inventory->itemState(1) == 2)
			hideAni(game, 2764);
	} else {
		placeAni(game, 2763, 517, 379, 866);

		// crash guard: the original takes the animation without a test
		if (AniObject *rope = aniOf(game, 2763))
			rope->_z = 100;
	}

	g_ngi->_scrollSpeed = 4;
	game._parrot.setRightLimit(300);
	game._parrot.setLeftLimit(200);
	game._parrot.setRightEdgeFree(0);
	game._parrot.setLeftEdgeFree(1);
	game._parrot.setHoverOffset(60);
	state._onRope = false;
	state._parrotComes = false;
	state._parrotFlies = false;
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();
	game._scrollLimits.init(scene, false, true);

	if (game._sound.list(scene->_sceneId)) {
		if (game._progressFlags & 0x80)
			game._sound._music = sceneSound(game, game.sceneById(kSeaScene), 4763);
		else
			startHouseMusic(game);
	}

	state._heldItem = 0;
	state._speechRepeats = 0;

	if (!game._parrotPresent) {
		state._parrotPlaceX = stageVars()._parrotX - 85;
		state._parrotPlaceY = stageVars()._parrotY - 65;
	}

	state._finaleAsks = 0;
}

}

void registerScene0183(Game &game) {
	game.registerStage(3, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
