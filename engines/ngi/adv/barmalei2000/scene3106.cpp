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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei/sound.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/savegame.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"
#include "ngi/adv/barmalei2000/tools.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kSceneId = 3106,
	kCutsceneId = 3330,
	kHeroId = 3149,
	kHeroMessageId = 430,
	kParrotId = 560,
	kLionId = 3157,
	kTiedId = 3145,
	kTriggerId = 3147,
	kPickupId = 3195,
	kExitSignId = 3176,
	kPictureId = 4548,
	kTiedStatics = 3009
};

/** The statics, movements and the statics before and after them that the hero borrows */
const uint16 kHeroStatics[17] = {
	317, 16701, 212, 16596, 215, 312, 111, 16495, 2906, 19290, 4340, 20724, 1325, 3882, 17709, 20266, 0
};

const uint16 kHeroMovements[45] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213, 216, 313, 254, 109, 255, 1257, 1141, 625,
	596, 4401, 4403, 1041, 4399, 4404, 4339, 4356, 4341, 4357, 3499, 3881, 1326, 3880, 3886, 3884, 3885, 3883, 1988, 4474,
	4411, 4413, 4412, 4414, 0
};

const uint16 kHeroPrev[44] = {
	16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0, 0, 0, 16461, 0, 0, 77, 16461, 0,
	16461, 77, 0, 16461, 16461, 0, 77, 0, 16461, 0, 77, 0, 0, 0, 16461, 0, 0, 0, 77, 16461,
	77, 77, 16461, 16461
};

const uint16 kHeroNext[44] = {
	0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 77, 16461, 0, 16461, 0, 77, 0, 16461, 0, 0, 0, 77, 0, 0, 0, 16461, 77, 16461,
	77, 77, 16461, 16461
};

/** The lines of the parrot, after the tied one is found and before, and two lines for nothing */
const uint16 kSpeechFirst[6] = { 8231, 8232, 8233, 8234, 8235, 8236 };
const int kGateFirst[6] = { 1, 1, 1, 1, 1, 1 };
const uint16 kSpeechSecond[7] = { 8259, 8260, 8261, 8262, 8263, 8264, 8265 };
const int kGateSecond[7] = { 1, 1, 1, 1, 1, 1, 1 };
const uint16 kSpeechShort[2] = { 8240, 8241 };
const int kGateShort[2] = { 1, 1 };

/** The ways the parrot can take to the tree, the first and the second one */
const int kPerchX[2] = { 290, 370 };
const int kPerchLimitY[2] = { 180, 190 };
const int kPerchLandX[2] = { 280, 330 };
const int kPerchLandY[2] = { 320, 273 };
const int kPerchStartX = 330;
const int kPerchStartY = 187;
const uint16 kTreeQueue[2] = { 3235, 3232 };
const uint16 kBarkLines[3] = { 8251, 8269, 8268 };

/** The clicks that the hero walks to: the tied one, and the way out */
const int kTiedClickX = 527;
const int kTiedClickY = 331;
const int kExitClickX = 1327;
const int kExitClickY = 331;
const int kLionLimitX = kTiedClickX + 200;

// the variables of the stage that only its code uses
struct State {
	/** dword_4F0BC8: the part of the stage that is to be switched to, 0 for none */
	int _switchTo = 0;
	/** word_4F0BCC: the picture of the held item at the click, 0 without one */
	uint16 _heldItem = 0;
	/** dword_4F0BD0: the parrot goes to the first or to the second place */
	int _perch = 0;
	/** dword_4F0BD8, dword_4F0BD4: the timed messages of the parrot and of the object 3195 */
	TimedCommand *_timerParrot = nullptr;
	TimedCommand *_timerPickup = nullptr;
	/** dword_4F0BE8: the tied one has been clicked */
	bool _tiedClicked = false;
	/** dword_4F0C20: the input is on */
	bool _inputEnabled = false;
	/** dword_4F0C24: the hero has been sent to the tied one */
	bool _tiedQueued = false;
	/** dword_4F0C28: the parrot has been sent to its place */
	bool _parrotPlaced = false;
	/** dword_4F0C2C: the parrot falls to the place */
	bool _parrotFalling = false;
	/** dword_4F0C30: the parrot may talk */
	bool _parrotTalks = false;
	/** dword_4F0C34: the parrot flies to its place */
	bool _parrotFlies = false;
	/** dword_4F0DB0: the tied one has been spoken to */
	bool _tiedSpoken = false;
	/** dword_4F0DD8: the picture of the way out shows */
	bool _pictureShown = false;
	/** dword_4E2720: the parrot says its lines of the second set */
	bool _speechOn = true;
};

State s_state;

// the z of a command of the queue of the scene that the copies come from
void setTemplateZ(Game &game, int queueId, int index, int z) {
	setCommandZ(game._scene->queueById(queueId), index, z);
}

// the lion
AniObject *lion(Game &game) {
	return aniOf(game, kLionId);
}

// Scene3106_lionFreed (44E110): the lion comes out
void lionFreed(Game &game) {
	AniObject *ani = lion(game);

	if (ani->_flags & 4)
		return;

	sendGlobal(game, 0, 4666);
	ani->_z = 80;
	Ani::setStaticsAt(ani, 380, 400, 866, 0);
	Ani::startAnimEx(ani, 866, 0);
}

// Scene3106_lionHide (44E2E0)
void lionHide(Game &game) {
	AniObject *ani = lion(game);

	if (!(ani->_flags & 4))
		return;

	Ani::stopAnimPlain(ani);
	Ani::hide(ani);
}

// Scene3106_lionTieAnim (44E370): the lion stands tied
void lionTieAnim(Game &game) {
	if (!(game._progressFlags & 8) || game._statusBar->_inventory->itemState(2) != 2)
		return;

	AniObject *ani = lion(game);

	Ani::queueMessageQueue(ani, nullptr);
	Ani::stopAnimPlain(ani);
	ani->_z = 80;
	Ani::setStaticsAt(ani, 380, 400, 316, 0);
	Ani::startAnim(ani, 316, 0);
}

// Scene3106_boyTriggersTiedAni (449EE0): the hero passes the tied one and it reacts
void boyTriggersTiedAni(Game &game) {
	AniObject *tied = aniOf(game, kTriggerId);

	if (!(game._progressFlags & 0x10) || game._hero->pivotX() <= tied->pivotX() + 70 || !heroFacesRight(game))
		return;

	if (staticsIdOf(tied) == kTiedStatics && !(tied->_flags & 1))
		queueOn(tied, copyQueue(game._scene, 3224));
}

// Scene3106_scrollByHero (44E6D0)
void scrollByHero(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;
	const int x = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if (x <= view.right - 400 || view.right >= backgroundWidth(scene) - step) {
			if (scene->_x < 0)
				scene->_x = 0;
		} else {
			scene->_x = step;
		}
	} else if (x >= view.left + 400 && x >= 700) {
		if (scene->_x > 0)
			scene->_x = 0;
	} else {
		scene->_x = -8;
	}
}

// Scene3106_updateCursor (44E4B0): the cursor of the object under the mouse
void updateCursor(Game &game) {
	// GetCursor is never empty here
	if (!game._active || game._menu || !s_state._inputEnabled)
		return;

	game._statusBar->_inventory->cursor();

	const int x = game._mouse.x + g_ngi->_sceneRect.left;
	const int y = game._mouse.y + g_ngi->_sceneRect.top;
	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor = edgeCursor(game, x, y);

	if (id > kTiedId) {
		if (id > kExitSignId) {
			if (id == 3445 || id == kPickupId || id == 3452 || id == 4436)
				cursor = kCursorHand;
		} else if (id == kExitSignId) {
			if (s_state._pictureShown)
				cursor = kCursorRightUp;
		} else if (id == kHeroId) {
			cursor = heldItemCursor(game);
		}
	} else if (id == kTiedId || id == 2018) {
		cursor = kCursorHand;
	}

	game.setCursor(cursor);
}

// Scene3106_parrotLogic (44E7D0): the parrot goes to its place in the tree
void parrotLogic(Game &game) {
	AniObject *parrot = aniOf(game, kParrotId);
	const int x = parrot->pivotX();

	if (s_state._parrotPlaced) {
		if (!s_state._parrotFalling && s_state._parrotFlies && parrot->currMovement()) {
			if (movementIdOf(parrot) == 562 && x < kPerchX[s_state._perch]) {
				game._parrot.release();
				Ani::setStepMove(parrot, 0, 0, -6, 0);
				s_state._parrotFalling = true;

				if (!s_state._perch)
					parrot->_z = 250;
			}
		}

		return;
	}

	if ((game._progressFlags & 8) || x >= 1000) {
		if ((game._progressFlags & 0x10) || x >= 1000) {
			if ((game._progressFlags & 0x10) && x < 800) {
				s_state._parrotPlaced = true;

				if (s_state._speechOn) {
					game._parrot.setSpeechList(7, kSpeechSecond, kGateSecond);
					game._parrot.setSpeechFlags(2);
				}
			}
		} else {
			s_state._parrotPlaced = true;
			s_state._parrotFlies = true;
			game._parrot.leave();
			s_state._perch = 1;
			game._parrot.setPerch(kPerchX[1] - 50, 30);
			game._parrot.setMode(1);
		}
	} else {
		s_state._parrotPlaced = true;
		s_state._parrotFlies = true;

		if (stageVars()._rightMusicFlag) {
			game._parrot.leave();
			s_state._perch = 0;
			game._parrot.setPerch(240, 30);
			game._parrot.setMode(1);
		} else {
			MessageQueue *queue = copyQueue(game._scene, 4461);

			game.post(new Message(0, 1001, 0, 0, 0, 1, 0, 0, 0));
			s_state._inputEnabled = false;
			game.setWaitCursor();
			game._parrot.release();
			queueOn(parrot, queue);
		}
	}
}

// Scene3106_sceneSwitch (44EBC0): the scene of the way continues in the scene 3330 and back
void sceneSwitch(Game &game) {
	switch (s_state._switchTo) {
	case 1:
	case 3:
		game.dropMenu();
		game._scene = game.sceneById(kCutsceneId);
		game._scene->reset();
		aniOrLibrary(game, 593);
		runQueue(copyQueue(game._scene, s_state._switchTo == 1 ? 4249 : 4250));
		break;

	case 2:
	case 4: {
		removeAniById(game, 593);
		game.dropMenu();
		game._scene = game.sceneById(kSceneId);
		game._faList = sceneFa(game);
		addFaAnis(game, sceneFa(game));

		Sound *sound = sceneSound(game, game._scene, 4662);

		// crash guard: the original takes the sound without a test
		if (sound && game._sound.list(game._scene->_sceneId))
			sound->setAniId(4255);

		if (s_state._switchTo == 2) {
			Ani::queueMessageQueue(aniOf(game, kParrotId), nullptr);
			game._parrot.release();
			runQueue(copyQueue(game._scene, 4251));
		} else {
			runQueue(copyQueue(game._scene, 4442));
		}
		break;
	}

	default:
		break;
	}

	s_state._switchTo = 0;
}

// Scene3106_handleMessage (44A050): the message 2004 of the hero
void handleHeroCommand(Game &game, Message *message) {
	switch (message->_z) {
	case 15:
	case 16: {
		const bool first = message->_z == 15;
		MessageQueue *queue = libraryQueue(game, first ? 2896 : 2897, true);

		setCommandNumber(queue, 3, first ? 4339 : 4341);
		setCommandNumber(queue, 4, first ? 4356 : 4357);

		// crash guard: the original takes the queue without a test
		if (queue) {
			Ani::setQueueObject(queue, kHeroId, 0);
			Ani::queueMessageQueue(game._hero, queue);
		}
		break;
	}

	case 41: {
		MessageQueue *queue = copyQueue(game._scene, 3172);

		setCommandNumber(queue, 1, (game._hero->_flags & 8) ? 4399 : 4401);
		queueOn(game._hero, queue);

		AniObject *parrot = aniOf(game, kParrotId);

		if (game._parrotPresent && parrot->pivotX() < g_ngi->_sceneRect.left - 100) {
			game._parrot.release();
			s_state._parrotTalks = false;

			MessageQueue *fly = copyQueue(game._scene, 4478);

			setCommandX(fly, 0, g_ngi->_sceneRect.left - 70);
			queueOn(parrot, fly);
		}
		break;
	}

	default:
		break;
	}
}

// Scene3106_handleMessage (44A050): the message 2004 of the parrot
void handleParrotCommand(Game &game, Message *message) {
	AniObject *parrot = aniOf(game, kParrotId);

	switch (message->_z) {
	case 0:
		game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());
		chooseSpeechSet(game);
		break;

	case 1:
		game._parrot.attach();
		game._parrot.leave();
		break;

	case 3:
	case 5:
		game._parrot.attach();
		game.post(new Message(kParrotId, 1012, 0, 0, 1048, 1, 0, 0, 0));
		break;

	case 4:
		game._parrot.release();
		Ani::setStepMove(parrot, 0, 0, 2, 0);
		break;

	case 6:
		game._parrot.release();
		break;

	case 25:
		game._parrot.attach();
		game._parrot.leave();
		stageVars()._rightMusicFlag = false;
		parrot->setPos(parrot->pivotX(), parrot->pivotY() - 60);
		Ani::setStepMove(parrot, 0, 0, -16, 0);
		s_state._perch = 0;
		game._parrot.setPerch(240, 30);
		game._parrot.setMode(1);
		game.post(new Message(kParrotId, 1012, 0, 0, 562, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// Scene3106_handleMessage (44A050): the message 2004 of the lion
void handleLionCommand(Game &game, Message *message) {
	AniObject *ani = lion(game);

	if (message->_z == 0) {
		queueOn(ani, copyQueue(game._scene, 3907));
	} else if (message->_z == 3) {
		Ani::queueMessageQueue(ani, nullptr);
		Ani::startAnimEx(ani, 866, 0);
	} else if (message->_z == 10) {
		Ani::queueMessageQueue(ani, nullptr);
		Ani::hide(ani);
		Ani::stopAnimPlain(ani);
	}
}

// Scene3106_handleMessage (44A050): the message 2004 without an object, the music changes
void handleMusicCommand(Game &game) {
	if (!game._sound._music)
		return;

	Sound *sound = sceneSound(game, game.sceneById(kCutsceneId), 4776);

	// crash guard: the original takes the sound without a test
	if (!sound)
		return;

	sound->load();

	if (sound->buffer()) {
		sound->buffer()->setVolume(game._sound._musicVolume);
		sound->play(1);
		game._sound._music->release();
		game._sound._music = sound;
	}
}

// Scene3106_handleMessage (44A050): the message 2102 of the timers
void handleTimer(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);

	if (!ani)
		return;

	if (id == kParrotId) {
		uint16 soundId = 0;

		if (s_state._parrotTalks && game._parrot.playNextSpeech(soundId, 213, ani)) {
			MessageQueue *queue = libraryQueue(game, kTreeQueue[s_state._perch]);

			setCommandZ(queue, 0, soundId);
			queueOn(ani, queue);
		}
	} else if (id == kPickupId && s_state._parrotTalks && !(randomNumber() % 3)) {
		runQueue(copyQueue(game._scene, 4665));
	}
}

// Scene3106_handleMessage (44A050): the message 2103, the click on an object
void handleObjectClick(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	Inventory *inventory = game._statusBar->_inventory.get();
	uint16 soundId;

	if (id == 151) {
		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		return;
	}

	if (id == 3452) {
		PictureObject *picture = game._scene->pictureById(id, message->_param);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);

		inventory->addItem(23, true);
		soundId = inventory->itemState(24) ? 8239 : 8238;
	} else if (id == 4436) {
		PictureObject *picture = game._scene->pictureById(id, message->_param);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);

		inventory->addItem(24, true);
		soundId = inventory->itemState(23) ? 8239 : 8238;
	} else {
		return;
	}

	gestureSound(game, game._hero->pivotX(), soundId, kHeroId);
}

// Scene3106_handleMessage (44A050): the message 1011, the start of a movement
void handleMovementStart(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (id == kParrotId) {
		if (message->_z == 1039)
			ani->setPos(kPerchStartX, kPerchStartY);
		else if (message->_z == 1040)
			ani->_shadowsOn = 1;
	} else if (id == kTiedId) {
		s_state._tiedClicked = false;
	} else if (id == kHeroId) {
		if (message->_z == 3151) {
			if (!(game._progressFlags & 0x10) && (game._progressFlags & 8)) {
				AniObject *parrot = aniOf(game, kParrotId);

				Ani::queueMessageQueue(parrot, nullptr);
				game._parrot.attach();
				game._parrot.leave();

				const int statics = staticsIdOf(parrot);

				if (statics == 40 || statics == 77 || statics == 212) {
					Ani::moveToStatic(parrot, 40);
					Ani::setStepMove(parrot, 0, 0, 0, 0);
				} else if (parrot->_flags & 8) {
					Ani::setStepMove(parrot, 0, 0, -24, 0);
				} else {
					Ani::setStepMove(parrot, 0, 0, 24, 0);
				}

				game._parrot.setPerch(-1, 30);
				game._parrot.setMode(0);
				game._parrot.setFollowDistance(200);
				s_state._parrotFalling = false;
				s_state._parrotTalks = false;
				s_state._parrotFlies = false;
			}
		} else if (message->_z == 3153 && !(game._progressFlags & 0x10) && (game._progressFlags & 8)) {
			s_state._parrotFalling = false;
			s_state._parrotFlies = true;
		}
	}
}

// Scene3106_handleMessage (44A050): the end of the movement 3153 of the hero
void heroLooksAtTied(Game &game) {
	Inventory *inventory = game._statusBar->_inventory.get();

	if (!s_state._inputEnabled || !(game._progressFlags & 8) || (game._progressFlags & 0x20))
		return;

	MessageQueue *queue = copyQueue(game._scene, 3161);

	if (inventory->itemState(2) == 2) {
		if (game._progressFlags & 0x10) {
			setCommandZ(queue, 2, randomNumber() % 5 + 8255);

			if (queue && queue->getCommandByIndex(2) && queue->getCommandByIndex(2)->_z == 8259)
				setCommandZ(queue, 2, 8249);
		} else {
			setCommandZ(queue, 2, randomNumber() % 3 + 8249);
		}
	} else {
		setCommandZ(queue, 2, (randomNumber() & 1) ? 8251 : 8269);
	}

	queueOn(aniOf(game, kTiedId), queue);
}

// Scene3106_handleMessage (44A050): the message 1012 of the hero
void handleHeroMovementEnd(Game &game, Message *message) {
	Inventory *inventory = game._statusBar->_inventory.get();

	if (message->_z > 3151) {
		if (message->_z == 3153) {
			heroLooksAtTied(game);
		} else if (message->_z == 3880 || message->_z == 3883) {
			inventory->setItemState(19, 0);
			inventory->addItem(19, true);
		}
	} else if (message->_z == 3151) {
		lionTieAnim(game);
	} else if (message->_z == 319) {
		s_state._tiedQueued = false;
		lionHide(game);
	} else if (message->_z == 321 && game._hero->pivotX() < kLionLimitX) {
		if (inventory->itemState(2) == 2)
			lionFreed(game);
		else if (game._progressFlags & 8)
			sendGlobal(game, 0, 4737);

		s_state._pictureShown = true;

		PictureObject *picture = game._scene->pictureById(kPictureId, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->resetHome();
	}
}

// Scene3106_handleMessage (44A050): the message 1012 of the tied one
void handleTiedMovementEnd(Game &game, Message *message, AniObject *ani) {
	Inventory *inventory = game._statusBar->_inventory.get();

	if (message->_z == 319) {
		if (s_state._tiedClicked) {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::startAnim(ani, 319, 0);
		} else {
			MessageQueue *queue = copyQueue(game._scene, 3162);

			setTemplateZ(game, 3161, 2, inventory->itemState(2) == 2 ? randomNumber() % 3 + 8249 : kBarkLines[randomNumber() % 3]);
			queueOn(ani, queue);
		}
	} else if (message->_z == 325) {
		if (s_state._tiedClicked) {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::startAnim(ani, 325, 0);
		} else {
			MessageQueue *queue = copyQueue(game._scene, 3163);

			setTemplateZ(game, 3161, 2, randomNumber() % 5 + 8255);

			Command *command = game._scene->queueById(3161) ? game._scene->queueById(3161)->getCommandByIndex(2) : nullptr;

			if (command && command->_z == 8259)
				command->_z = 8249;

			queueOn(ani, queue);
		}
	}
}

// Scene3106_handleMessage (44A050): the message 1012 of the parrot
void handleParrotMovementEnd(Game &game, Message *message, AniObject *ani) {
	const int movement = message->_z;
	const int perch = s_state._perch;

	switch (movement) {
	case 1037:
		Ani::queueMessageQueue(ani, nullptr);
		ani->_shadowsOn = 0;
		game._parrot.onMovementEnd(message);
		return;

	case 564:
		if (s_state._parrotFalling) {
			Ani::startAnim(ani, 23, 0);
			return;
		}
		break;

	case 1039:
		Ani::setStepMove(ani, 0, 0, 0, 0);
		ani->setPos(kPerchLandX[perch], kPerchLandY[perch]);
		Ani::startAnim(ani, 309, 0);
		s_state._timerParrot->startAt(-1);
		s_state._parrotTalks = true;
		stageVars()._parrotMiddleSet = true;
		game._parrot.setSpeechList(7, kSpeechSecond, kGateSecond);
		return;

	case 1040:
		Ani::setStepMove(ani, 0, 0, 0, 0);
		Ani::startAnim(ani, 596, 0);
		s_state._timerParrot->startAt(-1);
		s_state._timerPickup->startAt(-1);

		if (s_state._parrotFalling) {
			if (stageVars()._rightMusicFlag)
				s_state._parrotTalks = true;
			else
				stageVars()._rightMusicFlag = true;

			game._parrot.setSpeechList(6, kSpeechFirst, kGateFirst);
		}
		return;

	case 23:
		if (s_state._parrotFalling) {
			if (ani->pivotY() <= kPerchLimitY[perch]) {
				Ani::startAnim(ani, 23, 0);
			} else {
				Ani::startAnim(ani, 1039, 0);
				Ani::setStepMove(ani, 0, 0, 0, (kPerchLandY[perch] - ani->pivotY() - 53) / 10);
			}

			return;
		}
		break;

	case 562:
		if (s_state._parrotFalling) {
			if (ani->pivotY() <= kPerchLimitY[perch]) {
				const bool closeIn = ani->pivotX() < kPerchX[perch] - 2;

				if (closeIn)
					Ani::setStepMove(ani, 0, 0, 0, 8);

				if (closeIn && perch)
					Ani::startAnim(ani, 564, 0);
				else
					Ani::startAnim(ani, 562, 0);
			} else {
				Ani::startAnim(ani, 1040, 0);
			}
		}

		ani->_shadowsOn = 0;
		break;

	case 1038:
		ani->_shadowsOn = 0;
		break;

	default:
		break;
	}

	game._parrot.onMovementEnd(message);
}

// Scene3106_handleMessage (44A050): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (id > kTiedId) {
		if (id == kHeroId)
			handleHeroMovementEnd(game, message);
		else if (id == kLionId && message->_z == 316)
			Ani::startAnimEx(ani, 291, 0);
	} else if (id == kTiedId) {
		handleTiedMovementEnd(game, message, ani);
	} else if (id == kParrotId) {
		handleParrotMovementEnd(game, message, ani);
	}
}

// Scene3106_handleMessage (44A050): the click on the object 3195, the hero walks to it and takes it
void clickPickup(Game &game) {
	AniObject *ani = aniOf(game, kPickupId);
	const int heroX = game._hero->pivotX();
	int x = ani->pivotX();
	const int y = ani->pivotY();
	int turned;

	if (x + 50 >= heroX) {
		if (x - 50 <= heroX) {
			turned = game._hero->_flags & 8;
		} else {
			x -= 50;
			turned = 0;
		}
	} else {
		x += 50;
		turned = 1;
	}

	MessageQueue *queue = buildWalkQueueLimited(game, true, 331, x, y, 50, -1, -1, 0);

	if (!queue)
		queue = new MessageQueue(0x913);

	appendCommand(queue, kHeroMessageId, 17, 2004, 0, 0, turned + 15, 0);
	runOnObject(game._hero, queue);
}

// Scene3106_handleMessage (44A050): the click on the tied one; false when the hero is to walk
bool clickTied(Game &game) {
	Inventory *inventory = game._statusBar->_inventory.get();
	AniObject *parrot = aniOf(game, kParrotId);
	const int movement = parrot->currMovement() ? movementIdOf(parrot) : 0;

	if (!s_state._heldItem && movement != 1039 && movement != 1040) {
		MessageQueue *walk = nullptr;
		int queueId;

		if (staticsIdOf(game._hero) != 19393)
			walk = buildWalkQueueLimited(game, true, 331, kTiedClickX, kTiedClickY, 50, -1, -1, 0);

		if (inventory->itemState(2) == 2 && (game._progressFlags & 8)) {
			if (game._progressFlags & 0x20) {
				if ((game._progressFlags & 4) && game._parrotPresent) {
					queueId = 3902;
					aniOrLibrary(game, 1163);
					game._parrot.setSpeechList(0, kSpeechShort, kGateShort);
					s_state._speechOn = false;
				} else {
					queueId = 3903;

					if (!(game._progressFlags & 4)) {
						stageVars()._dogChained = true;
						stageVars()._helperHint = false;
					}
				}
			} else if (game._progressFlags & 0x10) {
				queueId = 3226;
			} else {
				queueId = 3227;

				if (s_state._tiedSpoken) {
					setCommandNumber(game._scene->queueById(3227), 5, 3219);
				} else {
					setCommandNumber(game._scene->queueById(3227), 5, 3196);
					s_state._tiedSpoken = true;
					s_state._inputEnabled = false;
					game.setWaitCursor();
				}
			}
		} else if (game._progressFlags & 8) {
			queueId = 4477;
			setTemplateZ(game, 3161, 2, kBarkLines[randomNumber() % 3]);
		} else {
			queueId = 4438;
			setTemplateZ(game, 4438, 10, randomNumber() % 4 + 8242);
		}

		if (walk) {
			appendCommand(walk, 0, 18, queueId, 0, 0, 0, 1);
		} else {
			walk = copyQueue(game._scene, queueId);
			lionTieAnim(game);
		}

		runOnObject(game._hero, walk);
		s_state._tiedQueued = true;

		return true;
	}

	if (s_state._heldItem == 4292) {
		game._statusBar->_inventory->dropHeld(true);
		lionFreed(game);

		if (s_state._parrotTalks) {
			game._parrot.setSpeechList(2, kSpeechShort, kGateShort);
			game._parrot.setSpeechFlags(1);
		}

		return true;
	}

	return false;
}

// Scene3106_handleMessage (44A050): the click on the sign of the way out
void clickExitSign(Game &game) {
	MessageQueue *queue = buildWalkQueueLimited(game, true, 331, kExitClickX, kExitClickY, 50, -1, -1, 0);

	if (queue) {
		appendCommand(queue, kHeroMessageId, 17, 2004, 0, 0, 41, 0);
		runOnObject(game._hero, queue);
	} else {
		game.post(new Message(kHeroMessageId, 2004, 0, 0, 41, 1, 0, 0, 0));
	}
}

// Scene3106_handleMessage (44A050): the click on the picture of the item 18
void clickItem18(Game &game) {
	PictureObject *picture = game._scene->pictureById(3445, 1);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(-1000, -1000);

	game._statusBar->_inventory->addItem(18, true);
	gestureSound(game, game._hero->pivotX() - 1, 0x202D, kHeroId);
}

// Scene3106_handleMessage (44A050): the click on the scene
void handleClick(Game &game, Message *message, bool taken) {
	const int x = g_ngi->_sceneRect.left + message->_x;
	const int y = g_ngi->_sceneRect.top + message->_y;

	if (taken)
		return;

	s_state._heldItem = heldItemId(game);

	const int id = static_cast<uint16>(game._scene->clickHit(x, y));

	if (id == kTiedId)
		s_state._tiedClicked = true;

	if (s_state._inputEnabled) {
		bool walk = false;

		if (id <= 2018) {
			if (id == 2018) {
				parrotItemQueue(game, false);
			} else if (id == kParrotId) {
				if (!(game._progressFlags & 8) && s_state._parrotTalks && aniOf(game, kParrotId)->pivotX() < 300)
					runQueue(copyQueue(game._scene, 4665));
			} else {
				walk = true;
			}
		} else if (id > kHeroId) {
			if (id > kPickupId) {
				if (id == 3445)
					clickItem18(game);
				else if (id != 3452 && id != 4436)
					walk = true;
			} else if (id == kPickupId) {
				clickPickup(game);
			} else if (id == kExitSignId) {
				if (!s_state._heldItem) {
					if (s_state._pictureShown)
						clickExitSign(game);
					else
						walk = true;
				}
			} else {
				walk = true;
			}
		} else if (id == kHeroId) {
			useHeldItem(game, s_state._heldItem);
		} else if (id == kTiedId) {
			walk = !clickTied(game);
		} else {
			walk = true;
		}

		if (walk && !s_state._heldItem) {
			MessageQueue *queue = buildWalkQueueLimited(game, false, 330, x, y, 50, -1, -1, 0);

			runOnObject(game._hero, queue);
		}
	}

	if (s_state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		s_state._heldItem = 0;
	}
}

// Scene3106_handleMessage (44A050): the message 130
void handleExit(Game &game, Message *message) {
	switch (message->_z) {
	case 11:
		game._progressFlags |= 0x80;
		s_state._switchTo = 1;
		break;

	case 12:
	case 13:
		game._exitCode = message->_z - 11;

		if (game._exitCode == 2 && game._sound._music && game._sound._music->id() == rightStagesMusicId(game))
			game._keepMusic = true;

		game.sceneEnd();
		break;

	case 111:
		s_state._switchTo = 2;
		break;

	case 112:
	case 113:
		s_state._switchTo = message->_z - 109;
		break;

	case 114:
		game._exitCode = 1;
		game.sceneEnd();
		break;

	default:
		break;
	}
}

// Scene3106_handleMessage (44A050): every tick
void handleTick(Game &game) {
	Inventory *inventory = game._statusBar->_inventory.get();
	const Common::Rect &view = g_ngi->_sceneRect;

	if (s_state._switchTo) {
		sceneSwitch(game);

		return;
	}

	if (game._scene->_sceneId != kSceneId)
		return;

	if (exitDirection(game) == 2) {
		game._exitCode = 0;

		if (game._sound._music && game._sound._music->id() == 4761)
			game._keepMusic = true;

		game.sceneEnd();

		return;
	}

	updateCursor(game);

	AniObject *trigger = aniOf(game, kTriggerId);

	if (!heroFacesRight(game) && s_state._inputEnabled && (game._progressFlags & 0x10) && view.left < 500 && staticsIdOf(trigger) != kTiedStatics && !(trigger->_flags & 1))
		runQueue(copyQueue(game._scene, 3170));

	if (!s_state._tiedQueued && (game._progressFlags & 8) && !(game._progressFlags & 0x20) && view.left < 200 && !heroFacesRight(game)) {
		s_state._tiedQueued = true;

		if (s_state._inputEnabled) {
			MessageQueue *queue = copyQueue(game._scene, 3161);

			if (inventory->itemState(2) == 2) {
				setCommandZ(queue, 2, randomNumber() % 3 + 8246);

				if ((game._progressFlags & 0x10) && queue && queue->getCommandByIndex(2))
					queue->getCommandByIndex(2)->_z += 6;
			} else {
				setCommandZ(queue, 2, randomNumber() % 2 + 8267);
			}

			runQueue(queue);
		}
	}

	parrotLogic(game);
	boyTriggersTiedAni(game);
	scrollByHero(game);
}

// Scene3106_handleMessage (44A050)
void handler(Game &game, Message *message) {
	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);
	const int parent = static_cast<uint16>(message->_parentId);

	switch (message->_cmd) {
	case 130:
		handleExit(game, message);
		break;

	case 284:
		game._statusBar->_inventory->addItem(11, true);
		Ani::hide(aniOf(game, kPickupId));
		break;

	case 285:
		if (parent == 2018) {
			parrotPickup(game);
		} else if (parent == kTiedId) {
			AniObject *ani = aniOf(game, kTiedId);
			MessageQueue *queue = copyQueue(game._scene, 3906);

			setCommandPos(queue, 0, ani->pivotX() + 7, ani->pivotY() - 18);
			runQueue(queue);
		} else if (parent == kHeroId) {
			boyMovementEnd(game);
		}
		break;

	case 1001:
		handleClick(game, message, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1011:
		handleMovementStart(game, message);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2000:
		if (parent == kParrotId && message->_z == 177) {
			if (game._progressFlags & 8)
				game._parrot.setSpeechList(7, kSpeechSecond, kGateSecond);
			else
				game._parrot.setSpeechList(6, kSpeechFirst, kGateFirst);

			game._parrot.setSpeechFlags(2);
		}
		break;

	case 2001:
		if (game._scene->_sceneId == kSceneId)
			scrollByHero(game);
		break;

	case 2004:
		if (parent > kHeroMessageId) {
			if (parent == kParrotId)
				handleParrotCommand(game, message);
			else if (parent == kLionId)
				handleLionCommand(game, message);
		} else if (parent == kHeroMessageId) {
			handleHeroCommand(game, message);
		} else if (!parent) {
			handleMusicCommand(game);
		}
		break;

	case 2100:
		if (parent == kParrotId) {
			s_state._parrotTalks = message->_z != 0;
		} else {
			s_state._inputEnabled = message->_z != 0;

			if (!s_state._inputEnabled)
				game.setWaitCursor();
		}
		break;

	case 2102:
		handleTimer(game, message);
		break;

	case 2103:
		handleObjectClick(game, message);
		break;

	default:
		break;
	}
}

// Scene3106_init (44F020): the lion of the scene 3105 lends its movements to the tied one
void borrowLionMovements(Game &game) {
	AniObject *tied = aniOf(game, kTiedId);
	AniObject *source = game.sceneById(3105)->aniById(3130, 0);

	// crash guard: the original takes the animations without a test
	if (!tied || !source)
		return;

	static const int kStatics[3] = { 111, 1191, 3133 };
	static const int kMovements[6] = { 109, 76, 3131, 1333, 3132, 1329 };

	for (int i = 0; i < 3; i++) {
		Statics *statics = source->getStatic(kStatics[i]);

		if (statics)
			Ani::addStatics(tied, statics);
	}

	for (int i = 0; i < 6; i++) {
		Movement *movement = source->getMovement(kMovements[i]);

		if (movement)
			Ani::addMovement(tied, movement);
	}
}

// Scene3106_init (44F020)
void init(Game &game) {
	Scene *scene = game._scene;
	StatusBar *bar = game._statusBar.get();
	Inventory *inventory = bar->_inventory.get();
	StageVars &vars = stageVars();

	g_ngi->_scrollSpeed = 4;
	game._hero = aniOf(game, kHeroId);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrev, kHeroNext);
	aniOrLibrary(game, kParrotId);
	borrowLionMovements(game);
	game._handler = handler;

	MessageQueue *queue = nullptr;

	if (game._exitCode == 1) {
		if (!vars._flowerTriggered) {
			vars._flowerTriggered = true;
			aniOrLibrary(game, 1164);

			MessageQueue *flower = libraryQueue(game, 4383, true);

			setCommandX(flower, 0, 2400);
			runQueue(flower);
		}

		MessageQueue *enter = libraryQueue(game, 2758, true);

		setCommandPos(enter, 1, 1700, 331);
		Ani::setQueueObject(enter, kHeroId, 0);
		runQueue(enter);
		g_ngi->_sceneRect.translate(900, 0);

		if (game._parrotPresent) {
			queue = libraryQueue(game, 2759, true);
			setCommandPos(queue, 0, 1750, 365);
			setCommandZ(queue, 0, 45);
		}
	} else if (game._exitCode > 1 && game._exitCode <= 3) {
		runQueue(copyQueue(scene, 3173, 1));
		g_ngi->_sceneRect.translate(900, 0);

		if (game._parrotPresent) {
			queue = libraryQueue(game, 4447, true);
			setCommandZ(queue, 0, 605);
			setCommandPos(queue, 0, 1550, 305);
		}
	}

	if (game._parrotPresent)
		runQueue(queue);

	startRightStagesMusic(game);

	if (game._progressFlags & 0x20) {
		queue = copyQueue(scene, 3160);

		if (vars._helperHint)
			game._progressFlags &= ~4;

		runQueue(queue);
	} else if (game._progressFlags & 0x10) {
		runQueue(copyQueue(scene, 3165));
	} else if (game._progressFlags & 8) {
		runQueue(copyQueue(scene, 3159));
	} else {
		runQueue(copyQueue(scene, 3158));
	}

	game._parrot.setRightLimit(1700);
	game._parrot.setLeftLimit(0);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setLeftEdgeFree(0);
	game._parrot.setHoverOffset(60);
	s_state._timerParrot = game.addTimedCommand(new Message(kParrotId, 2102, 0, 0, 0, 1, 0, 0, 0), 63, 1008, false, 0);
	s_state._timerPickup = game.addTimedCommand(new Message(kPickupId, 2102, 0, 0, 0, 1, 0, 0, 0), 61, 1008, false, 0);
	game._scrollLimits.init(scene, true, false);
	s_state._inputEnabled = false;
	game.setWaitCursor();
	setWalkLimits(0, 500);
	bar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	placeSceneItem(game, 18, 190, 300, 300, 1);
	placeSceneItem(game, 23, 215, 726, 338, 1);
	placeSceneItem(game, 24, 225, 749, 333, 1);
	inventory->resetPage();
	aniOf(game, kLionId)->_shadowsOn = 0;
	aniOf(game, kPickupId)->_shadowsOn = 420;

	if (!inventory->itemState(11) && s_state._tiedSpoken)
		runQueue(copyQueue(scene, 3196));

	s_state._heldItem = 0;
	s_state._tiedQueued = false;
	s_state._parrotPlaced = false;
	s_state._parrotFalling = false;
	s_state._parrotTalks = false;
	s_state._switchTo = 0;
	game._parrot.setSpeed(20);
	s_state._parrotFlies = false;
	s_state._speechOn = true;

	Sound *sound = sceneSound(game, scene, 4662);

	// crash guard: the original takes the sound without a test
	if (sound)
		sound->setAniId(kLionId);

	if (!s_state._pictureShown) {
		PictureObject *picture = scene->pictureById(kPictureId, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);
	}
}

}

void registerScene3106(Game &game) {
	game.registerStage(21, init);
	savedSlots().bind(0x4F0DB0, s_state._tiedSpoken);
	savedSlots().bind(0x4F0DD8, s_state._pictureShown);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
