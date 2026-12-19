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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene2962.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kBoyId = 2985,
	kHippoId = 2968,
	kParrotId = 560,
	kLibraryScene = 429,
	kStatusScene = 965
};

// the statics, the movements and what comes before and after them that the boy takes from the
// animation of the library (unk_4E23A0, word_4E23C8, unk_4E2428, word_4E2488)
const uint16 kBorrowStatics[17] = {
	317, 16701, 212, 16596, 215, 312, 111, 16495, 2906, 19290, 2926, 19310,
	1325, 3882, 17709, 20266, 0
};
const uint16 kBorrowMovements[46] = {
	318, 322, 309, 314, 315, 253, 259, 316, 320, 319, 321, 213,
	216, 313, 254, 109, 255, 1257, 1141, 625, 596, 2923, 3019, 2928,
	3017, 2927, 3018, 4401, 4403, 4399, 4404, 3499, 3881, 1326, 3880, 3886,
	3884, 3885, 3883, 1988, 4474, 4411, 4413, 4412, 4414, 0
};
const uint16 kBorrowPrev[45] = {
	16461, 0, 77, 77, 77, 77, 16461, 77, 0, 0, 0, 0,
	0, 0, 16461, 0, 0, 77, 16461, 0, 16461, 77, 16461, 0,
	0, 0, 0, 77, 0, 16461, 0, 77, 0, 0, 0, 16461,
	0, 0, 0, 77, 16461, 77, 77, 16461, 16461
};
const uint16 kBorrowNext[45] = {
	0, 16461, 0, 0, 0, 16461, 77, 0, 77, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 77,
	16461, 0, 0, 0, 77, 0, 16461, 0, 0, 0, 77, 0,
	0, 0, 16461, 77, 16461, 77, 77, 16461, 16461
};

// word_4E2360: the queue of the click on the hippo by the progress; word_4CE618: the queue of the
// click when the hippo stands up; word_4CE628, word_4CE638: its first queue and the lines of it
const uint16 kClickQueue[8] = {0, 2993, 2992, 2994, 0, 2993, 2992, 3008};
const uint16 kWalkQueue[8] = {0, 3000, 2999, 3001, 0, 3000, 2999, 3001};
const uint16 kEntryQueue[8] = {0, 3020, 3021, 3020, 0, 3020, 3021, 0};
const uint16 kEntryLine[4] = {0, 8121, 8118, 8124};

// pointTable (4F0B48): where the boy walks to by the progress (446400)
const int kPointX[8] = {0, 566, 543, 701, -543, 566, 543, 701};
const int kPointY[8] = {0, 298, 298, 298, -298, 298, 298, 298};

// initStatic_stage12TargetPoint (4464C0)
const int kTargetX = 735;
const int kTargetY = 298;

// the lines the parrot says on the perch: unk_4E2370 and unk_4E2380, unk_4E2208 and unk_4E2228
const uint16 kPerchLinesNear[7] = {8136, 8137, 8138, 8139, 8140, 8141, 8142};
const int kPerchGateNear[7] = {1, 1, 1, 1, 1, 1, 1};
const uint16 kPerchLinesFar[14] = {8104, 8105, 8106, 8107, 8108, 8109, 8110, 8111, 8112, 8113, 8114, 8115, 8116, 8117};
const int kPerchGateFar[14] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};

void stopTimer(TimedCommand *timer) {
	// crash guard: the original stops the timer without a test
	if (timer)
		timer->stop();
}

// AniObject_queueMessageQueue(ani, 0): the queue of the animation is dropped
void clearQueue(Game &game, int aniId) {
	AniObject *ani = aniOf(game, aniId);

	// crash guard: the original takes the animation without a test
	if (ani)
		Ani::queueMessageQueue(ani, nullptr);
}

void startTimer(TimedCommand *timer) {
	// crash guard: the original starts the timer without a test
	if (timer)
		timer->startAt(-1);
}

// a queue of the scene, none for an id that it does not have
MessageQueue *sceneQueue(Game &game, int queueId) {
	return copyQueue(game._scene, queueId, 0);
}

// the lines of the speech of the parrot (parrotPerchA, B, C) go to the parrot
void setPerchSpeech(Game &game) {
	HippoState &state = hippoState();

	game._parrot.setSpeechList(state._perchCount, state._perchLines, state._perchGate);
	game._parrot.setSpeechFlags(2);
}

// Scene2962_handleMessage (4464F0): the music of the stage 4767 takes over from the one that plays
void switchMusic(Game &game) {
	Sound *sound = sceneSound(game, game.sceneById(3331), 4767);

	// crash guard: the original takes the sound without a test
	if (!sound)
		return;

	if (game._sound._musicVolume > game._sound._minVolume) {
		sound->load();

		if (sound->buffer()) {
			sound->buffer()->setVolume(game._sound._musicVolume);
			sound->play(1);

			// crash guard: the original takes the music without a test
			if (game._sound._music)
				game._sound._music->release();
		}
	}

	if (sound->buffer())
		game._sound._music = sound;
}

// Scene2962_handleMessage (4464F0): the sound 4588 of the scene plays as the music
void switchAmbient(Game &game, Message *msg) {
	Sound *sound = sceneSound(game, game._scene, 4588);

	if (!sound)
		return;

	if (msg->_z) {
		if (msg->_z != 1)
			error("illegal iZ MSG_ACT Boy");

		return;
	}

	sound->play(1);

	if (game._sound._music)
		game._sound._music->release();

	game._sound._music = sound;
}

// AniObject_placeAtMovement with the place -1 only sets the flag 4; the statics 77 follow
void showAnimation(Game &game, int aniId, bool standing) {
	AniObject *ani = aniOf(game, aniId);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	Ani::setStaticsAt(ani, -1, -1, -1, 0);

	if (standing)
		Ani::setStatic(ani, 77);
}

// the view follows the boy (Scene2962_handleMessage 4464F0, the label of the message 2001)
void scrollView(Game &game) {
	if (game._scene->_sceneId != 2962)
		return;

	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._hero->pivotX();

	if (heroFacesRight(game)) {
		if (x <= view.right - 400 || view.right >= backgroundWidth(scene) - g_ngi->_scrollSpeed) {
			if (scene->_x < 0)
				scene->_x = 0;
		} else {
			scene->_x = g_ngi->_scrollSpeed;
		}
	} else if (x < view.left + 400 || x < 700) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}
}

// Scene2962_handleMessage (4464F0): the third file of the objects of the scene 2962
const Fa *thirdFa(Game &game) {
	if (game._scene->_faObjects.size() < 3)
		return nullptr;

	return game._scene->_faObjects[2];
}

// Scene2962_handleMessage (4464F0): the stage goes on in the scene 3229 (the bridge)
void enterBridge(Game &game) {
	StageVars &vars = stageVars();
	Inventory *inventory = game._statusBar->_inventory.get();

	game.fadePalette(0, 256, -1, true);
	game._keepMusic = false;

	if (game._sound._music)
		game._sound._music->release();

	game.dropMenu();
	game._scene = game.sceneById(3229);

	Scene *scene = game._scene;

	scene->reset();

	PictureObject *picture = scene->pictureById(3083, 1);

	if (inventory->itemState(8)) {
		if (picture)
			picture->setPos(-1000, 325);
	} else {
		if (!picture) {
			PictureObject *source = game.sceneById(kStatusScene)->pictureById(3080, 0);

			// crash guard: the original copies the picture without a test
			if (source) {
				picture = new PictureObject(source);
				scene->addPicture(picture);
			}
		}

		// crash guard: the original takes the picture without a test
		if (picture) {
			picture->_z = 25;
			picture->setPos(-40, 325);
		}
	}

	MessageQueue *queue = sceneQueue(game, 3939);

	game._faList = sceneFa(game);
	addFaAnis(game, sceneFa(game));

	AniObject *reflected = aniOf(game, 593);

	// crash guard: the original takes the animation without a test
	if (reflected)
		Ani::setReflection(reflected, true);

	runQueue(queue);
	vars._bridgeEntered = true;
	game._reflectionOffset = 60;
	game._shadeRatio = 0.4f;

	SoundList *list = game._sound.list(scene->_sceneId);

	if (list)
		game._sound._lists.push_back(list);

	game.setScenePalette(scene, true, true);
}

// Scene2962_handleMessage (4464F0): the stage goes on in the scene 3331 (the robber)
void enterRobber(Game &game) {
	game.showCursor(false);
	game.dropMenu();
	game._scene = game.sceneById(3331);

	Scene *scene = game._scene;

	scene->reset();
	aniOrLibrary(game, 593);

	const int hidden[3] = {4260, 4261, 4269};

	for (int i = 0; i < 3; i++) {
		AniObject *ani = aniOf(game, hidden[i]);

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_shadowsOn = 0;
	}

	runQueue(sceneQueue(game, 3977));
}

// Scene2962_handleMessage (4464F0): the stage goes back to the scene 2962
void leaveRobber(Game &game) {
	game._hero->setPos(0, 0);

	AniObject *helper = aniOf(game, 593);

	// crash guard: the original takes the animation without a test
	if (helper)
		game._scene->removeAni(helper);

	game.dropMenu();
	game._scene = game.sceneById(2962);

	Scene *scene = game._scene;

	scene->reset();
	game._faList = thirdFa(game);
	addFaAnis(game, thirdFa(game));
	runQueue(sceneQueue(game, 3978));

	if (game._sound.list(scene->_sceneId) && game.sceneById(2937) && game._sound.list(2937))
		game._sound._lists.push_back(game._sound.list(2937));
}

// Scene2962_handleMessage (4464F0): the message 1008 changes the scene when it was asked for
void changeScene(Game &game) {
	HippoState &state = hippoState();

	state._sceneChangeStep = false;
	state._inputEnabled = 0;
	game.setWaitCursor();

	if (state._sceneChangeKind == 1)
		enterRobber(game);
	else if (state._sceneChangeKind == 2)
		leaveRobber(game);
	else if (!state._sceneChangeKind)
		enterBridge(game);

	state._sceneChangeKind = -1;
}

// Scene2962_handleMessage (4464F0): the cursor over the scene
void chooseCursor(Game &game) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = game._mouse.x + view.left;
	const int y = game._mouse.y + view.top;

	game._statusBar->_inventory->cursor();

	const int id = static_cast<uint16>(game._scene->hitTest(x, y, nullptr));
	int cursor;

	if (id <= 2968) {
		if (id == 2968 || id == 2018)
			cursor = kCursorHand;
		else
			cursor = edgeCursor(game, x, y);
	} else if (id > 2985) {
		if (id <= 2988)
			cursor = kCursorHand;
		else if (id == 3372 && stageVars()._robberOut)
			cursor = kCursorRight;
		else
			cursor = edgeCursor(game, x, y);
	} else if (id == 2985) {
		cursor = heldItemCursor(game);
	} else if (id >= 2978 && id <= 2980) {
		cursor = kCursorHand;
	} else {
		cursor = edgeCursor(game, x, y);
	}

	game.setCursor(cursor);
}

// Scene2962_handleMessage (4464F0): every tick
void handleTick(Game &game) {
	HippoState &state = hippoState();
	StageVars &vars = stageVars();

	if (state._sceneChangeStep) {
		changeScene(game);

		return;
	}

	if (game._scene->_sceneId != 2962)
		return;

	if (state._inputEnabled) {
		const int direction = exitDirection(game);

		if (direction) {
			if (direction == 2) {
				if (!vars._elefReleased || vars._helperHintShown) {
					game._exitCode = 0;
					game.sceneEnd();
				} else {
					vars._helperHintShown = true;
					enterWays(game, 115);
					state._inputEnabled = 0;
					game.setWaitCursor();
				}

				return;
			}

			game._exitCode = 2;
			game._keepMusic = true;
			game.sceneEnd();

			return;
		}
	}

	if (game._active && !game._menu && state._inputEnabled)
		chooseCursor(game);

	if (state._hippoWakePending) {
		if (game._hero->pivotX() > 400) {
			if (randomNumber() % 2) {
				AniObject *hippo = aniOf(game, kHippoId);

				// crash guard: the original takes the animation without a test
				if (hippo)
					Ani::moveToStatic(hippo, 2977);
			}

			state._hippoWakePending = false;
		}
	}

	scrollView(game);
}

// Scene2962_handleMessage (4464F0): the message 130 of the queues
void handleExit(Game &game, Message *msg) {
	HippoState &state = hippoState();
	const int z = msg->_z;

	if (z == 16) {
		if (stageVars()._bridgeEntered) {
			game._exitCode = 1;
			game._keepMusic = true;
			game.sceneEnd();
		} else {
			state._sceneChangeStep = true;
			state._sceneChangeKind = 0;
		}
	} else if (z == 17) {
		game._progressFlags |= 0x40;
		state._sceneChangeStep = true;
		state._sceneChangeKind = 1;
		game._parrot.release();
		stopTimer(state._timerC);
	} else if (z >= 115 && z <= 117) {
		game._exitCode = z - 115;

		if (game._exitCode > 1)
			game._keepMusic = true;

		game.sceneEnd();
	} else if (z == 931) {
		state._sceneChangeStep = true;
		state._sceneChangeKind = 2;
	}
}

// Scene2962_handleMessage (4464F0): the click on the robber walks the boy to him
void clickRobber(Game &game) {
	MessageQueue *queue = buildWalkQueueLimited(game, true, 298, kTargetX, kTargetY, 50);

	if (queue) {
		queue->addCommandToEnd(new Command(kBoyId, 17, 2004, 0, 0, 41, 0, 0, 0, 0));
		runOnObject(game._hero, queue);
	} else {
		game.post(new Message(kBoyId, 2004, 0, 0, 41, 1, 0, 0, 0));
	}
}

// Scene2962_handleMessage (4464F0): the click on the hippo when the boy stands up from the tie
bool clickHippo(Game &game) {
	HippoState &state = hippoState();
	AniObject *boy = game._hero;
	const int progress = game._progressFlags;
	const int index = progress & 7;

	if (!(boy->_flags & 1) && staticsIdOf(boy) == 16659) {
		MessageQueue *source = game._scene->queueById(kClickQueue[index]);

		if (source) {
			clearQueue(game, 2987);
			clearQueue(game, 2986);
			clearQueue(game, kHippoId);

			MessageQueue *queue = new MessageQueue(source, 0, 0);

			if (index == 3) {
				for (int count = randomNumber() % 5; count > 0; count--)
					queue->addCommand(1, new Command(2980, 1, 2983, 0, 0, 0, 1, 0, 0, 0));
			}

			queue->next();
			state._inputEnabled = 0;
			game.setWaitCursor();
		}

		return false;
	}

	if (kWalkQueue[index]) {
		if (index == 7) {
			if (state._clickCount > 0)
				setCommandNumber(game._scene->queueById(3001), 4, 3008);

			state._clickCount++;
		}

		MessageQueue *queue = buildWalkQueueLimited(game, true, 298, kPointX[index], kPointY[index], 50);

		if (queue) {
			queue->addCommandToEnd(new Command(0, 18, kWalkQueue[progress & 7], 0, 0, 0, 1, 0, 0, 0));
			runOnObject(boy, queue);
		} else {
			queueOn(boy, sceneQueue(game, kWalkQueue[progress & 7]));
		}

		state._inputEnabled = 0;
		game.setWaitCursor();

		return false;
	}

	AniObject *hippo = aniOf(game, kHippoId);

	if (hippo && staticsIdOf(hippo) == 2163) {
		MessageQueue *queue = sceneQueue(game, 3027);

		setCommandZ(queue, 1, randomNumber() % 3 + 8093);
		runQueue(queue);
		state._hippoWakePending = true;

		return false;
	}

	return true;
}

// Scene2962_handleMessage (4464F0): the click on something that is not special walks the boy
void clickWalk(Game &game, int x, int y) {
	HippoState &state = hippoState();
	StageVars &vars = stageVars();
	const int progress = game._progressFlags;
	bool fit = true;

	if ((progress & 0x40) || ((progress & 7) != 0 && (progress & 7) != 4) || x >= 400)
		fit = false;
	else
		x = 300;

	MessageQueue *queue = buildWalkQueueLimited(game, fit, 298, x, y, 50);

	if (fit) {
		if (!queue)
			queue = new MessageQueue(0x231D);

		if (vars._firstWalkDone) {
			queue->addCommandToEnd(new Command(0, 18, 3026, 0, 0, 0, 1, 0, 0, 0));

			const int line = randomNumber() % 3 + 8100;

			setCommandZ(game._scene->queueById(3026), 4, line);
		} else {
			queue->addCommandToEnd(new Command(0, 18, 4297, 0, 0, 0, 1, 0, 0, 0));
			vars._firstWalkDone = true;
			state._inputEnabled = 0;
			game.setWaitCursor();
		}
	}

	if (queue)
		runOnObject(game._hero, queue);
}

// Scene2962_handleMessage (4464F0): the click; true when the held item is to be dropped
bool clickObject(Game &game, int id, int x, int y) {
	HippoState &state = hippoState();

	if (id > 2968) {
		if (id > 2985) {
			if (id > 2988) {
				if (id == 3372) {
					if (state._heldItem)
						return false;

					if (stageVars()._robberOut) {
						clickRobber(game);

						return false;
					}
				}

				return true;
			}
		} else {
			if (id == kBoyId) {
				useHeldItem(game, state._heldItem);

				return false;
			}

			if (id < 2978 || id > 2980)
				return true;
		}
	} else if (id != kHippoId) {
		if (id == 2018) {
			parrotItemQueue(game, false);

			return false;
		}

		return true;
	}

	return clickHippo(game);
}

// Scene2962_handleMessage (4464F0): the click on the scene
void handleClick(Game &game, Message *msg, bool taken) {
	HippoState &state = hippoState();
	const int x = msg->_x + g_ngi->_sceneRect.left;
	const int y = msg->_y + g_ngi->_sceneRect.top;

	// dword_4F0B88 (a box that shows the click) is never set
	if (taken)
		return;

	stopTimer(state._timerD);
	state._heldItem = heldItemId(game);

	if (state._inputEnabled) {
		const int id = static_cast<uint16>(game._scene->clickHit(x, y));

		if (clickObject(game, id, x, y) && !state._heldItem)
			clickWalk(game, x, y);
	}

	if (state._heldItem) {
		game._statusBar->_inventory->dropHeld(false);
		state._heldItem = 0;
	}
}

// Scene2962_handleMessage (4464F0): the message 2004 of the parrot
void parrotCommand(Game &game, Message *msg) {
	HippoState &state = hippoState();

	switch (msg->_z) {
	case 0: {
		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (parrot)
			game._parrot.start(static_cast<int>(parrot->_z), kParrotId, parrot->pivotX(), parrot->pivotY());

		if (stageVars()._robberOut && state._perchCount)
			setPerchSpeech(game);
		break;
	}

	case 1:
		game._parrot.attach();
		game._parrot.leave();
		break;

	case 3:
	case 5:
		game._parrot.attach();
		game.post(new Message(kParrotId, 1012, 0, 0, 1048, 1, 0, 0, 0));
		break;

	case 4: {
		game._parrot.release();

		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (parrot)
			Ani::setStepMove(parrot, 0, 0, 2, 0);
		break;
	}

	case 6:
		game._parrot.release();
		break;

	case 117:
		startTimer(state._timerC);

		if (state._perchCount)
			setPerchSpeech(game);
		break;

	default:
		break;
	}
}

// Scene2962_handleMessage (4464F0): the message 2004 of the boy
void boyCommand(Game &game, Message *msg) {
	AniObject *boy = game._hero;

	if (msg->_z == 41) {
		MessageQueue *queue = sceneQueue(game, 3370);

		setCommandNumber(queue, 1, (boy->_flags & 8) ? 4399 : 4401);
		queueOn(boy, queue);
	} else if (msg->_z == 50) {
		if ((boy->_flags & 4) && !(boy->_flags & 1) && staticsIdOf(boy) == 16659)
			Ani::moveToStatic(boy, 16461);
	}
}

// Scene2962_handleMessage (4464F0): the message 2004, the commands of the queues
void handleCommand(Game &game, Message *msg) {
	HippoState &state = hippoState();
	const int pid = static_cast<uint16>(msg->_parentId);

	if (pid <= 560) {
		if (pid == kParrotId)
			parrotCommand(game, msg);
		else if (!pid && game._sound._music)
			switchMusic(game);

		return;
	}

	if (pid > 2978) {
		if (pid > 2985) {
			if (pid == 4280) {
				if (msg->_z == 3) {
					state._timerA = game.addTimedCommand(new Message(4280, 2102, 0, 0, 0, 1, 0, 0, 0), 28, 1008, false, 0);
					startTimer(state._timerA);
				} else if (msg->_z == 5) {
					stopTimer(state._timerA);
				}
			}

			return;
		}

		if (pid == kBoyId) {
			boyCommand(game, msg);

			return;
		}

		if (pid == 2979) {
			showAnimation(game, 2987, true);
			showAnimation(game, kHippoId, false);
		} else if (pid == 2980) {
			showAnimation(game, 2986, true);
			showAnimation(game, 2987, true);
			showAnimation(game, kHippoId, false);
		} else {
			return;
		}
	} else if (pid == 2978) {
		showAnimation(game, 2986, true);
		showAnimation(game, kHippoId, false);
	} else if (pid == 593) {
		if (msg->_z)
			return;

		stageVars()._robberOut = true;

		PictureObject *picture = game._scene->pictureById(4547, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->resetHome();

		if (state._perchCount)
			setPerchSpeech(game);

		return;
	} else {
		return;
	}

	showAnimation(game, kBoyId, false);
}

// Scene2962_handleMessage (4464F0): the message 2100
void handleInput(Game &game, Message *msg) {
	HippoState &state = hippoState();
	const int pid = static_cast<uint16>(msg->_parentId);

	if (pid == 2951) {
		startTimer(state._timerB);
	} else if (pid == kHippoId) {
		state._hippoState = msg->_z;
	} else {
		if (msg->_z == 5) {
			if (state._timerD)
				state._timerD->start();

			msg->_z = 1;
		}

		state._inputEnabled = msg->_z;

		if (!state._inputEnabled)
			game.setWaitCursor();
	}
}

// Scene2962_handleMessage (4464F0): the timer of the parrot
void parrotTimer(Game &game, AniObject *ani) {
	if ((ani->_flags & 1) || !(randomNumber() % 2))
		return;

	const int pick = randomNumber() % 3;

	if (pick) {
		Ani::startAnim(ani, 210, 0);

		return;
	}

	uint16 soundId = 0;

	if (!game._parrot.playNextSpeech(soundId, 213, ani))
		return;

	MessageQueue *queue = libraryQueue(game, 3232, false);

	setCommandZ(queue, 0, soundId);
	queueOn(ani, queue);
}

// Scene2962_handleMessage (4464F0): the timer of the hippo and of the two helpers
void hippoTimer(Game &game, int pid, AniObject *ani) {
	HippoState &state = hippoState();
	const int progress = game._progressFlags;

	if (!state._hippoReady || !state._inputEnabled || !(randomNumber() % 2) || !state._hippoState)
		return;

	ani = aniOf(game, pid);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (!(ani->_flags & 4) || (ani->_flags & 1))
		return;

	const int statics = staticsIdOf(ani);

	if (statics != 77) {
		if (statics == 2163) {
			queueOn(ani, sceneQueue(game, 3028));
		} else if (statics == 2977 && !(randomNumber() % 4)) {
			game.post(new Message(0, randomNumber() % 3 + 8093, 0, 0, 0, 1, 0, 0, 0));
		}

		return;
	}

	const bool other = (progress & 7) != 7 && staticsIdOf(game._hero) != 275;
	int queueId = 2995;

	if (pid != kHippoId) {
		if (pid == 2986) {
			if (other)
				queueId = (randomNumber() % 3 != 0) + 3022;
			else
				queueId = 2997;
		} else if (pid == 2987) {
			if (!other || (progress & 1))
				queueId = 2996;
			else
				queueId = (randomNumber() % 3 != 0) + 3024;
		}
	}

	MessageQueue *queue = sceneQueue(game, queueId);

	if (queueId == 3022) {
		const int line = (progress & 2) ? randomNumber() % 3 + 8124 : randomNumber() % 3 + 8121;

		setCommandZ(queue, 1, line);
	} else if (queueId == 3023 || queueId == 3025) {
		setCommandNumber(queue, 1, randomNumber() % 24 + 12);
	} else if (queueId == 3024) {
		setCommandZ(queue, 1, randomNumber() % 3 + 8118);
	}

	queueOn(ani, queue);
}

// Scene2962_handleMessage (4464F0): the message 2102
void handleTimer(Game &game, Message *msg) {
	const int pid = static_cast<uint16>(msg->_parentId);
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (!ani)
		return;

	if (pid > 2968) {
		if (pid < 2986)
			return;

		if (pid > 2987) {
			if (pid == 4280 && !(ani->_flags & 1))
				Ani::startAnim(ani, 233, 0);

			return;
		}
	} else if (pid != kHippoId) {
		if (pid == kParrotId)
			parrotTimer(game, ani);

		return;
	}

	hippoTimer(game, pid, ani);
}

// Scene2962_handleMessage (4464F0): the message 2000
void handleSignal(Game &game, Message *msg) {
	const int pid = static_cast<uint16>(msg->_parentId);

	if (pid == 151) {
		switchAmbient(game, msg);
	} else if (pid == 2986) {
		clearQueue(game, 2987);
		clearQueue(game, 2986);
		clearQueue(game, kHippoId);
	}
}

// Scene2962_handleMessage (4464F0): the end of a movement of the boy
void boyMovementEnded(Game &game, Message *msg) {
	HippoState &state = hippoState();
	Inventory *inventory = game._statusBar->_inventory.get();
	const int progress = game._progressFlags;
	const int z = msg->_z;

	if (z > 3197) {
		if (z == 3880 || z == 3883) {
			inventory->setItemState(19, 0);
			inventory->addItem(19, true);
		}

		return;
	}

	if (z == 3197) {
		PictureObject *picture = game._scene->pictureById(2988, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(state._hippoPicX, state._hippoPicY);

		MessageQueue *source = game._scene->queueById(4298);

		setCommandZ(source, 0, randomNumber() % 6 + 8127);

		// crash guard: the original copies the queue without a test
		if (!source && (progress & 3) != 0)
			return;

		if ((progress & 3) != 1) {
			if ((progress & 3) == 2) {
				MessageQueue *queue = new MessageQueue(source, 0, 1);

				queueOn(aniOf(game, kHippoId), queue);
				state._inputEnabled = 0;
				game.setWaitCursor();

				Command *command = new Command(0, 17, 2100, 0, 0, 0, 1, 0, 0, 0);

				command->_z = 1;
				command->_wait = 0;

				queue->addCommandToEnd(command);

				return;
			}

			if ((progress & 3) != 3)
				return;
		}

		MessageQueue *queue = sceneQueue(game, 4299);

		setCommandZ(queue, 2, randomNumber() % 3 + 8133);
		queueOn(aniOf(game, kHippoId), queue);
		state._inputEnabled = 0;
		game.setWaitCursor();
	} else if (z == 259 && (progress & 3) == 0) {
		AniObject *hippo = aniOf(game, kHippoId);

		if (hippo) {
			MessageQueue *queue = sceneQueue(game, 3479);

			setCommandNumber(queue, 0, randomNumber() % 30 + 6);
			queueOn(hippo, queue);
			state._hippoState = 0;
		}
	}
}

// Scene2962_handleMessage (4464F0): the message 1012
void handleMovementEnd(Game &game, Message *msg) {
	HippoState &state = hippoState();
	const int pid = static_cast<uint16>(msg->_parentId);
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid > 2978) {
		if (pid == kBoyId)
			boyMovementEnded(game, msg);
		else if (pid > 2985 && pid <= 2987 && msg->_z == 2981)
			state._hippoReady = true;
	} else if (pid == 2978) {
		stageVars()._elefReleased = true;
	} else if (pid == kParrotId) {
		// crash guard: the original takes the animation without a test
		if (ani && msg->_z == 1038)
			ani->_shadowsOn = 0;

		game._parrot.onMovementEnd(msg);
	}
}

// Scene2962_handleMessage (4464F0): the message 1011
void handleMovementStart(Game &game, Message *msg) {
	HippoState &state = hippoState();
	const int pid = static_cast<uint16>(msg->_parentId);
	AniObject *ani = aniOf(game, pid, msg->_param);

	if (pid == kParrotId) {
		// crash guard: the original takes the animation without a test
		if (ani && msg->_z == 1040)
			ani->_shadowsOn = 1;
	} else if (pid == kBoyId && msg->_z == 3197) {
		state._inputEnabled = 0;
		game.setWaitCursor();
	}
}

// Scene2962_handleMessage (4464F0)
void handler(Game &game, Message *msg) {
	HippoState &state = hippoState();

	if (game._scene->_sceneId == 3229) {
		if (msg->_cmd == 4138)
			msg->_cmd = 4698;
		else if (msg->_cmd == 4135)
			msg->_cmd = 4699;
	}

	Game::globalHandler(game, msg);

	const bool taken = game._statusBar->_inventory->handleMessage(msg);
	const int pid = static_cast<uint16>(msg->_parentId);

	switch (msg->_cmd) {
	case 130:
		handleExit(game, msg);
		break;

	case 284: {
		PictureObject *picture = game._scene->pictureById(2988, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(state._hippoPicX, state._hippoPicY);
		break;
	}

	case 285:
		if (pid == 2018) {
			parrotPickup(game);
		} else if (pid == 2980) {
			AniObject *hippo = aniOf(game, kHippoId);

			// crash guard: the original takes the animation without a test
			if (hippo)
				Ani::setStaticsAt(hippo, 345, 263, 112, 0);
		} else if (pid == kBoyId) {
			boyMovementEnd(game);
		}
		break;

	case 1001:
		handleClick(game, msg, taken);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1011:
		handleMovementStart(game, msg);
		break;

	case 1012:
		handleMovementEnd(game, msg);
		break;

	case 2000:
		handleSignal(game, msg);
		break;

	case 2001:
		scrollView(game);
		break;

	case 2004:
		handleCommand(game, msg);
		break;

	case 2100:
		handleInput(game, msg);
		break;

	case 2102:
		handleTimer(game, msg);
		break;

	case 2103:
		if (pid == 151)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// Scene2962_init (448F00): the queue of the boy by the exit code of the scene before
MessageQueue *entryQueue(Game &game, int width) {
	MessageQueue *queue = nullptr;

	if (game._exitCode == 0) {
		queue = copyQueue(game._scene, 3371, 1);
	} else if (game._exitCode == 1) {
		queue = libraryQueue(game, 2758, true);
		setCommandX(queue, 0, width - 800);
		setCommandX(queue, 1, width + 80);
	} else if (game._exitCode == 2) {
		queue = libraryQueue(game, 2756, true);
	}

	if (game._exitCode == 1 || game._exitCode == 2) {
		setCommandY(queue, 1, 298);

		// crash guard: the original takes the queue without a test
		if (queue)
			Ani::setQueueObject(queue, kBoyId, 0);
	}

	return queue;
}

// Scene2962_init (448F00): the queue of the parrot by the exit code of the scene before
MessageQueue *parrotEntry(Game &game, int width) {
	HippoState &state = hippoState();
	const int progress = game._progressFlags;
	MessageQueue *queue;

	if (!progress || (progress & 7) == 4 || (progress & 0x40)) {
		if (game._exitCode == 2) {
			queue = libraryQueue(game, 2757, true);
			setCommandZ(queue, 0, 40);
			setCommandY(queue, 0, 365);
		} else if (game._exitCode) {
			queue = libraryQueue(game, 2759, true);
			setCommandZ(queue, 0, 40);
			setCommandY(queue, 0, 365);
			setCommandX(queue, 0, width + 70);
		} else {
			queue = libraryQueue(game, 4447, true);
			setCommandX(queue, 0, 910);
			setCommandY(queue, 0, 285);
		}
	} else {
		queue = libraryQueue(game, 3029, true);
		setCommandX(queue, 0, 1050);
		setCommandY(queue, 0, 50);
		state._timerC = game.addTimedCommand(new Message(kParrotId, 2102, 0, 0, 0, 1, 0, 0, 0), 13, 1008, false, 0);

		AniObject *parrot = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (parrot)
			parrot->_shadowsOn = 0;
	}

	return queue;
}

// Scene2962_init (448F00): the queue of the sleeping or standing hippo and the limits of the walks
void hippoEntry(Game &game) {
	const int progress = game._progressFlags;

	if (progress & 0x40) {
		setWalkLimits(0, 0);
		game._scrollLimits.init(game._scene, true, true);
		game._parrot.setLeftLimit(-550);

		return;
	}

	if (progress & 4)
		aniOrLibrary(game, 1163);

	MessageQueue *queue;
	int limit;

	if (!(progress & 1)) {
		if (!(progress & 2)) {
			queue = copyQueue(game._scene, 2969, 0);
			limit = 400;
		} else {
			queue = copyQueue(game._scene, 2990, 0);
			limit = 500;
		}
	} else if (progress & 2) {
		queue = copyQueue(game._scene, 2991, 0);
		limit = 650;
	} else {
		queue = copyQueue(game._scene, 2989, 0);
		limit = 500;
	}

	setWalkLimits(0, limit);
	runQueue(queue);
	game._scene->update(0);
	game._scene->update(0);
	game._scene->update(0);
	game._scrollLimits.init(game._scene, true, false);
	game._parrot.setLeftLimit(550);
}

// Scene2962_init (448F00): the first queue of the hippo and where its picture stands
void hippoStart(Game &game) {
	HippoState &state = hippoState();
	const int progress = game._progressFlags;
	const int index = progress & 7;

	if ((progress & 0x40) || !kEntryQueue[index]) {
		state._hippoReady = true;

		if (index == 7) {
			PictureObject *picture = game._scene->pictureById(2988, 0);

			// crash guard: the original takes the picture without a test
			if (picture) {
				state._hippoPicX = picture->pivotX();
				state._hippoPicY = picture->pivotY();
			}
		} else {
			state._hippoPicX = -100;
			state._hippoPicY = -100;
		}

		return;
	}

	MessageQueue *queue = sceneQueue(game, kEntryQueue[index]);

	setCommandZ(queue, 2, kEntryLine[progress & 3] + randomNumber() % 3);
	runQueue(queue);
	state._hippoReady = false;
	game._scene->update(0);
	game._scene->update(0);

	PictureObject *picture = game._scene->pictureById(2988, 0);

	// crash guard: the original takes the picture without a test
	if (picture) {
		state._hippoPicX = picture->pivotX();
		state._hippoPicY = picture->pivotY();
	}
}

// Scene2962_init (448F00)
void init(Game &game) {
	HippoState &state = hippoState();
	StageVars &vars = stageVars();
	Inventory *inventory = game._statusBar->_inventory.get();
	Scene *scene = game._scene;

	g_ngi->_scrollSpeed = 4;
	game._hero = aniOf(game, kBoyId);
	game._borrow.borrowMovements(kBorrowStatics, kBorrowMovements, kBorrowPrev, kBorrowNext);
	aniOrLibrary(game, kParrotId);

	// the timers are made again with the scene, the old ones are gone
	state._timerA = nullptr;
	state._timerC = nullptr;

	state._timerB = game.addTimedCommand(new Message(2987, 2102, 0, 0, 0, 1, 0, 0, 0), 17, 1008, false, 0);
	startTimer(state._timerB);
	state._timerHelper = game.addTimedCommand(new Message(2986, 2102, 0, 0, 0, 1, 0, 0, 0), 19, 1008, false, 0);
	startTimer(state._timerHelper);
	state._timerHippo = game.addTimedCommand(new Message(kHippoId, 2102, 0, 0, 0, 1, 0, 0, 0), 13, 1008, false, 0);
	startTimer(state._timerHippo);
	state._timerD = game.addTimedCommand(new Message(kBoyId, 2004, 650, 400, 50, 1, 0, 0, 0), 18, 1008, true, 0);
	game._handler = handler;

	const int width = backgroundWidth(scene);

	runQueue(entryQueue(game, width));

	MessageQueue *queue = parrotEntry(game, width);

	runQueue(queue);
	hippoEntry(game);

	game._parrot.setLeftEdgeFree(game._progressFlags & 0x40 ? 1 : 0);
	hippoStart(game);

	const int progress = game._progressFlags;

	if (progress & 0x40) {
		state._perchCount = 0;
	} else if (progress & 3) {
		state._perchCount = 7;
		state._perchLines = kPerchLinesNear;
		state._perchGate = kPerchGateNear;
	} else {
		state._perchCount = 14;
		state._perchLines = kPerchLinesFar;
		state._perchGate = kPerchGateFar;
	}

	game._parrot.setRightLimit(1200);
	game._parrot.setRightEdgeFree(1);
	game._parrot.setHoverOffset(60);
	game._parrot.setFollowDistance(240);
	state._inputEnabled = 0;
	game.setWaitCursor();
	game._statusBar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	inventory->setPage(0);
	inventory->resetPage();

	AniObject *ani = aniOf(game, 2987);

	// crash guard: the original takes the animations without a test
	if (ani)
		ani->_shadowsOn = 0;

	ani = aniOf(game, 2986);

	if (ani)
		ani->_shadowsOn = 0;

	state._heldItem = 0;
	state._hippoWakePending = false;
	state._hippoState = 1;
	state._sceneChangeStep = false;
	startLeftStagesMusic(game);

	if (!vars._robberOut) {
		PictureObject *picture = scene->pictureById(4547, 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-1000, -1000);
	}

	setCommandNumber(scene->queueById(3001), 4, 2994);
	state._clickCount = 0;
}

} // End of anonymous namespace

HippoState &hippoState() {
	static HippoState state;

	return state;
}

void registerScene2962(Game &game) {
	game.registerStage(12, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
