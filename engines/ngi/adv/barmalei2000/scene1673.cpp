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
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei2000/scene1673.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kLibraryScene = 429,
	kBoyId = 430,
	kParrotId = 560,
	kChaserId = 1164
};

// unk_4E0A50: the messages the idle parrot sends
const uint16 kAmbient[3] = {4573, 4574, 4575};

// the speech of the parrot: the sounds (aDEZI, 4E0A58) and the gate of each (unk_4E0A68)
const uint16 kSpeech[5] = {2500, 2501, 2502, 2503, 2504};
const int kSpeechGate[5] = {1, 1, 1, 1, 1};

// the places of the five birds that fly in the scene
const Common::Point kBirds[5] = {
	Common::Point(450, 400), Common::Point(710, 410), Common::Point(1150, 400), Common::Point(1450, 410), Common::Point(2150, 370)
};

// the picture of a copy that the scene has not got yet
PictureObject *pictureCopy(Game &game, int id, int copy) {
	PictureObject *picture = game._scene->pictureById(id, copy);

	if (picture)
		return picture;

	PictureObject *source = game._scene->pictureById(id, 0);

	// crash guard: the original copies the picture without a test
	if (!source)
		return nullptr;

	picture = new PictureObject(source);
	game._scene->addPicture(picture);

	return picture;
}

// the picture joins the list of the pictures that move with the view
void addScrolled(PictureObject *picture) {
	// crash guard: the original takes the picture without a test
	if (picture)
		jungleState()._scrolled.push_back(picture);
}

// the queue goes to the global list and the object runs it, the command ends it
void runWithCommand(Game &game, AniObject *ani, MessageQueue *queue, Command *command) {
	g_ngi->_globalMessageQueueList->addMessageQueue(queue);
	queue->addCommandToEnd(command);
	Ani::queueMessageQueue(ani, queue);
}

// Scene1673_handleMessage (419B80): the view follows the hero, the pictures and the birds move
void scrollView(Game &game) {
	JungleState &state = jungleState();
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	const int speed = g_ngi->_scrollSpeed;
	const int heroX = hero->pivotX();

	if (facesRight(hero)) {
		if (heroX > 948 && view.left < 948) {
			scene->_x = 948 - view.left;
			scene->_y = 0;
		} else if (heroX > view.right - 400 && view.right < backgroundWidth(scene) - speed) {
			scene->_x = speed;
		} else if (scene->_x < 0) {
			scene->_x = 0;
		}
	} else if (heroX < view.left + 400) {
		scene->_x = -8;
	} else if (scene->_x > 0) {
		scene->_x = 0;
	}

	int shiftX = 0;

	if (static_cast<int>(scene->_x) >= speed)
		shiftX = speed / 2;
	else if (static_cast<int>(scene->_x) <= -speed && view.left > 0)
		shiftX = -(speed / 2);

	shiftObjects(state._scrolled, shiftX, 0);
	game._flock.offsetAll(shiftX, 0);
	playAmbientMessage(game);
}

// Scene1673_handleMessage (419B80): the movement of the boy ends, the parrot comes to him
void boyMovementEnded(Game &game) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	Movement *movement = hero->currMovement();

	if (!movement)
		return;

	const int id = movement->_id & 0xFFFF;

	if (id == 1988 || id == 4318 || (id >= 4411 && id <= 4414) || id == 4474) {
		boyMovementEnd(game);
		return;
	}

	AniObject *parrot = aniOf(game, kParrotId);

	// crash guard: the original takes the animation without a test
	if (!parrot)
		return;

	Ani::setStaticsAt(parrot, hero->pivotX() + 29, hero->pivotY() + 32, 2958, 0);

	if (state._parrotFollows) {
		game._parrot.start(100, kParrotId, parrot->pivotX(), parrot->pivotY());
		game._parrot.setSpeechList(5, kSpeech, kSpeechGate);
		game._parrot.setRightLimit(2300);
		stageVars()._parrotX = -1;
		stageVars()._parrotY = -1;
	} else {
		queueOn(parrot, libraryQueue(game, 2971));
	}
}

// Scene1673_handleMessage (419B80): the cursor of the mouse over the scene
void chooseCursor(Game &game) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const Common::Point point(game._mouse.x + view.left, game._mouse.y + view.top);
	const int id = static_cast<uint16>(game._scene->hitTest(point.x, point.y, nullptr));
	int cursor = kCursorPointer;
	bool other = false;

	if (id <= kParrotId) {
		if (id == kParrotId)
			cursor = kCursorHand;
		else if (id == kBoyId)
			cursor = heldItemCursor(game);
		else
			other = true;
	} else if (id > 1678) {
		if (id == 2018 || id == 2961)
			cursor = kCursorHand;
		else
			other = true;
	} else if (id == 1678 || id == kChaserId) {
		cursor = jungleState()._chaseState != 1 ? kCursorPointer : kCursorHand;
	} else {
		other = true;
	}

	if (other) {
		cursor = game._flock.cursorAt(id);

		if (cursor == kCursorPointer)
			cursor = edgeCursor(game, point.x, point.y);
	}

	game.setCursor(cursor);
}

// Scene1673_handleMessage (419B80): the music of the stage fades out and the second one follows
void fadeMusic(Game &game) {
	Sound *music = game._sound._music;

	if (!music || !music->buffer())
		return;

	SoundBuffer *buffer = music->buffer();
	const int volume = buffer->volume();

	if (volume <= -1000) {
		buffer->stop();
		music->release();
		game._sound._music = game._music2;
		game._music2 = nullptr;
		jungleState()._fadeMusic = false;
	} else {
		buffer->setVolume(volume - 30);
	}
}

} // End of anonymous namespace

JungleState &jungleState() {
	static JungleState state;

	return state;
}

// Scene1673_parrotTimer (419A90)
void jungleParrotTimer(Game &game) {
	if (!game._entryQueue)
		return;

	AniObject *parrot = aniOf(game, kParrotId);

	// crash guard: the original takes the animation without a test
	if (!parrot)
		return;

	if (parrot->pivotX() < g_ngi->_sceneRect.right && parrot->pivotY() <= 0 && !(parrot->_flags & 1))
		queueOn(parrot, copyQueue(game._scene, 2746, 0));
}

// Scene1673_buildRunQueue (41B4A0)
MessageQueue *buildJungleRunQueue(Game &game, bool fit, int startStatics, int x, int y, int startX, int startY) {
	JungleState &state = jungleState();
	AniObject *hero = game._hero;
	const int width = backgroundWidth(game._scene);
	const int fromX = (startX == -1 && startY == -1) ? hero->pivotX() : startX;
	int targetX = x;

	if (targetX > width - 150) {
		if (!state._parrotFollows) {
			MessageQueue *blocked = new MessageQueue(0x399B);

			blocked->addCommandToEnd(new Command(0, 18, 3003, 0, 0, 0, 1, 0, 0, 0));

			return blocked;
		}

		targetX = width + 300;
		game._parrot.setRightEdgeFree(1);
	}

	if (targetX < 50)
		targetX = 80;

	const int distance = ABS(targetX - fromX);

	if (distance <= 60 && !hero->currMovement() && (!fit || distance <= 5))
		return nullptr;

	uint16 cycle[2] = {0, 0};
	int endStatics;

	if (targetX <= fromX) {
		cycle[0] = 321;
		endStatics = fit ? 77 : 16461;
	} else {
		cycle[0] = 319;
		endStatics = 77;
	}

	MessageQueue *queue = Ani::makeRunQueue(hero, targetX, y, 1, cycle, endStatics, false, startStatics, startX, startY, fit);
	Scene *scene = game._scene;

	if (targetX > fromX && scene->_x < 0)
		scene->_x = 0;
	else if (targetX < fromX && scene->_x > 0)
		scene->_x = 0;

	return queue;
}

namespace {

// Scene1673_handleMessage (419B80)
void handleMessage(Game &game, Message *msg) {
	JungleState &state = jungleState();
	StageVars &vars = stageVars();

	Game::globalHandler(game, msg);

	Inventory *inventory = game._statusBar->_inventory.get();
	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	Common::Rect &view = g_ngi->_sceneRect;
	const bool inventoryTook = inventory->handleMessage(msg);
	const int mouseX = msg->_x + view.left;
	const int mouseY = msg->_y + view.top;
	const int pid = msg->_parentId & 0xFFFF;
	const int z = msg->_z;

	switch (msg->_cmd) {
	case 130:
		if (z == 7) {
			game._exitCode = 1;
			game.sceneEnd();
		} else {
			game._statusBar->refresh(6, false);
		}
		break;

	case 284: {
		AniObject *ani = aniOf(game, pid == 593 ? 282 : kParrotId);

		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::hide(ani);
		break;
	}

	case 285:
		if (pid == kBoyId) {
			boyMovementEnded(game);
		} else if (pid == 593) {
			AniObject *ani = aniOf(game, 282);

			// crash guard: the original takes the animation without a test
			if (ani) {
				Ani::setStaticsAt(ani, 1613, 368, 283, 0);
				ani->_z = 70;
			}
		} else if (pid == 2018) {
			parrotPickup(game);
		}
		break;

	case 359: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		// crash guard: the original takes the animation and its movement without a test
		if (ani && ani->currMovement() && movementIdOf(ani) == 140)
			ani->_z = 60;
		break;
	}

	case 361: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::setStepMove(ani, 0, 0, msg->_x, msg->_y);
		break;
	}

	case 1001: {
		// dword_4EA8A4 (a box that shows the click) is never set
		if (inventoryTook)
			break;

		state._heldId = heldItemId(game);

		const int hit = scene->clickHit(mouseX, mouseY);
		bool onObject = false;

		if (hit == kParrotId || hit == kChaserId || hit == 1165 || hit == 1167 || hit == 1169 || hit == 1171 || hit == 1228 || hit == 2961) {
			onObject = true;
		} else if (hit == 2018) {
			if (state._inputEnabled)
				parrotItemQueue(game, randomNumber() % 2 != 0);

			onObject = true;
		} else if (hit == kBoyId) {
			if (state._inputEnabled)
				useHeldItem(game, state._heldId);

			onObject = true;
		}

		if (!onObject && state._inputEnabled && !state._heldId) {
			MessageQueue *queue = buildJungleRunQueue(game, false, 0, mouseX, mouseY, -1, -1);

			if (queue)
				runOnObject(hero, queue);
		}

		if (state._heldId) {
			inventory->dropHeld(false);
			state._heldId = 0;
		}
		break;
	}

	case 1006:
	case 1007:
	case 2000:
		break;

	case 1008: {
		if (game._active && !game._menu && state._inputEnabled)
			chooseCursor(game);

		if (game._entryQueue && !state._chaseState && view.left > 350 && facesRight(hero)) {
			state._chaseState = 1;
			runQueue(libraryQueue(game, 1685));
		}

		if (state._fadeMusic)
			fadeMusic(game);

		const int width = backgroundWidth(scene);

		if (hero->pivotX() > width + 50) {
			if (vars._jungleLeft) {
				if (state._inputEnabled) {
					game.post(new Message(0, 130, 0, 0, 7, 1, 0, 0, 0));
					break;
				}
			} else {
				state._inputEnabled = 0;
				game.setWaitCursor();

				AniObject *parrot = aniOf(game, kParrotId);

				// crash guard: the original takes the animation without a test
				if (parrot && parrot->pivotX() > width + 50) {
					vars._jungleLeft = true;

					MessageQueue *queue = copyQueue(scene, 3386, 0);
					const Fa *fa = sceneFa(game);

					game._faList = fa;
					addFaAnis(game, fa);
					state._inputEnabled = 0;
					game.setWaitCursor();
					runQueue(queue);
					game._parrot.setRightLimit(3300);
					game._parrot.setLeftLimit(3300);
				}
			}
		}

		game._statusBar->setMarker(350 * hero->pivotX() / width + 400, 0);
		game._statusBar->tick(0);
		scrollView(game);
		break;
	}

	case 2001:
		scrollView(game);
		break;

	case 1011:
		if (pid == kBoyId && z == 2782)
			clickItemSlot7(game);
		break;

	case 1012: {
		if (game._flock.rebounce(msg))
			break;

		AniObject *ani = aniOf(game, pid, msg->_param);

		if (pid == kBoyId) {
			if (z > 2909) {
				if (z == 2910) {
					inventory->setItemState(7, 0);
					inventory->addItem(7, true);
				} else if (z == 3880 || z == 3883) {
					inventory->setItemState(19, 0);
					inventory->addItem(19, true);
				}
			} else if (z == 2909) {
				if (inventory->itemState(7) != 1) {
					inventory->setItemState(7, 0);
					inventory->addItem(7, true);
				}
			}
		} else if (pid == kParrotId) {
			game._parrot.onMovementEnd(msg);

			// crash guard: the original takes the animation without a test
			if (z == 1040 && ani)
				ani->_shadowsOn = 1;
		} else if (pid == kChaserId && state._chaseState == 1) {
			switch (z) {
			case 254:
				state._standing = 0;
				break;

			case 256:
				if (!state._standing) {
					MessageQueue *queue = libraryQueue(game, 1685);

					// crash guard: the original takes the queue without a test
					if (queue)
						queue->getCommandByIndex(0)->_messageNum = randomNumber() % 12 + 12;

					queueOn(ani, queue);
				}
				break;

			case 259:
			case 461: {
				MessageQueue *queue = libraryQueue(game, 1685);

				// crash guard: the original takes the queue without a test
				if (queue)
					queue->getCommandByIndex(0)->_messageNum = 6;

				queueOn(ani, queue);
				break;
			}

			default:
				break;
			}
		}
		break;
	}

	case 2004:
		if (!pid) {
			state._fadeMusic = true;
		} else if (pid == kBoyId) {
			AniObject *parrot = aniOf(game, kParrotId);

			// crash guard: the original takes the animation without a test
			if (parrot && state._inputEnabled && !(parrot->_flags & 1) && staticsIdOf(parrot) == 2977) {
				MessageQueue *queue = libraryQueue(game, 2970);

				setCommandPos(queue, 3, state._meetX, state._meetY);
				queueOn(hero, queue);
			}
		} else if (pid == kParrotId) {
			AniObject *parrot = aniOf(game, kParrotId);

			if (z == 1) {
				vars._parrotX = -1;
				vars._parrotY = -1;
				queueOn(parrot, copyQueue(scene, 3943, 0));
			} else if (z == 3) {
				game._parrot.attach();
			} else if (z == 4) {
				game._parrot.release();

				// crash guard: the original takes the animation without a test
				if (parrot)
					Ani::setStepMove(parrot, 0, 0, 2, 0);
			}
		}
		break;

	case 2100:
		state._inputEnabled = z;

		if (!state._inputEnabled)
			game.setWaitCursor();
		break;

	case 2102:
		if (pid == 1165 || pid == 1167 || pid == 1169 || pid == 1171 || pid == 1228)
			game._flock.startQueue(msg);
		break;

	case 2103: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		if (pid > kChaserId) {
			if (pid == 2961) {
				PictureObject *picture = scene->pictureById(2961, 1);

				// crash guard: the original takes the picture without a test
				if (picture)
					picture->setPos(-1000, -1000);

				inventory->addItem(9, true);
			} else if (pid == 1165 || pid == 1167 || pid == 1169 || pid == 1171 || pid == 1228) {
				game._flock.goStatics(msg);
			}
			break;
		}

		if (pid == kChaserId) {
			if (state._chaseState == 1) {
				MessageQueue *queue = libraryQueue(game, 1684, true);

				// crash guard: the original takes the queue and the animation without a test
				if (queue)
					Ani::setQueueObject(queue, pid, msg->_param);

				if (ani) {
					Ani::setStatic(ani, 16461);
					queueOn(ani, queue);
				}
			}
			break;
		}

		// crash guard: the original takes the animation without a test
		if (pid != kParrotId || !ani || (ani->_flags & 1) || staticsIdOf(ani) != 2977)
			break;

		if (state._heldId) {
			if (state._heldId == 3452) {
				queueOn(ani, libraryQueue(game, 3448));
				inventory->dropHeld(true);
				state._heldId = 0;
				state._parrotFollows = true;
				game._parrotPresent = true;
				state._inputEnabled = 0;
				game.setWaitCursor();

				MessageQueue *queue = buildJungleRunQueue(game, false, 0, state._meetX + 300, state._meetY, -1, -1);

				if (queue) {
					runWithCommand(game, hero, queue, new Command(kBoyId, 19, 16461, 0, 0, 0, 1, 0, 0, 0));
				} else {
					Ani::moveToStatic(hero, 16461);
				}

				sendGlobal(game, 0, 4601);
			}
			break;
		}

		if (state._parrotFollows)
			break;

		MessageQueue *queue = buildJungleRunQueue(game, true, 0, state._meetX, state._meetY, -1, -1);

		if (queue) {
			runWithCommand(game, hero, queue, new Command(kBoyId, 17, 2004, 0, 0, 0, 1, 0, 0, 0));
		} else {
			game.post(new Message(kBoyId, 2004, 0, 0, 0, 1, 0, 0, 0));
		}
		break;
	}

	default:
		break;
	}
}

} // End of anonymous namespace

namespace {

// Scene1673_init (41B740)
void init(Game &game) {
	JungleState &state = jungleState();
	StageVars &vars = stageVars();
	Scene *library = game.sceneById(kLibraryScene);
	AniObject *boy = library->aniById(kBoyId, 0);

	game._hero = boy;

	// crash guard: the original takes the animation without a test
	if (!aniOf(game, kBoyId))
		game._scene->enterAni(boy, true);

	AniObject *parrot = takeFromScene(game, kLibraryScene, kParrotId);

	// crash guard: the original takes the animation without a test
	if (parrot)
		parrot->setPos(2000, 0);

	game._scene->reset();
	takeFromScene(game, kLibraryScene, kChaserId);
	game._status = game.sceneById(965);
	game._statusBar->setup(1030, 6, 100, 1821, 1029, 0, 0, 0, 0);
	game._statusBar->_inventory->setPage(0);
	game._statusBar->_inventory->resetPage();
	game._handler = handleMessage;
	state._parrotFollows = true;

	if (game._exitCode == 1) {
		game._entryQueue = copyQueue(game._scene, 1672, 0);

		// crash guard: the original copies the queue without a test
		if (game._entryQueue)
			runQueue(new MessageQueue(game._entryQueue, 0, 0));

		AniObject *ani = aniOf(game, kParrotId);

		// crash guard: the original takes the animation without a test
		if (ani) {
			vars._parrotX = ani->pivotX();
			vars._parrotY = ani->pivotY();
		}

		state._parrotFollows = false;
	} else if (game._exitCode == 0) {
		MessageQueue *queue = libraryQueue(game, 2758, true);
		const int width = backgroundWidth(game._scene);

		// crash guard: the original takes the queue and its commands without a test
		if (queue && queue->getCommandByIndex(0) && queue->getCommandByIndex(1)) {
			queue->getCommandByIndex(0)->_x = width - 800;
			queue->getCommandByIndex(1)->_x = width + 80;
			queue->getCommandByIndex(1)->_y += 50;
		}

		runQueue(queue);
	}

	game._scene->update(1);
	game._flock.spawn(5, kBirds);
	game._flock.spawnArea(randomNumber() % 2 + 3, -10, 0, 2000, 300, true, 10, 256);
	g_ngi->_scrollSpeed = 4;
	state._scrolled.clear();

	static const int kScrolled[6] = {1675, 1676, 1677, 1713, 1714, 1715};

	for (int i = 0; i < 6; i++)
		addScrolled(game._scene->pictureById(kScrolled[i], 0));

	PictureObject *picture = pictureCopy(game, 1677, 1);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(0, 0);

	addScrolled(picture);
	picture = pictureCopy(game, 1676, 1);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(1600, 0);

	addScrolled(picture);
	picture = pictureCopy(game, 1675, 1);

	// crash guard: the original takes the picture without a test
	if (picture) {
		picture->setPos(1750, 0);
		picture->_z = 52;
	}

	addScrolled(picture);

	SoundList *list = game._sound.list(game._scene->_sceneId);

	if (list) {
		if (game._exitCode == 1) {
			game._sound._music = sceneSound(game, game.sceneById(4747), 4761);
			game._music2 = list->byId(4571);
		} else if (game._exitCode == 0) {
			game._sound._music = list->byId(4571);
		}
	}

	setAmbientMessages(kAmbient, 3);
	state._inputEnabled = 0;
	game.setWaitCursor();
	game._scrollLimits.init(game._scene, true, false);
	state._standing = 0;
	state._chaseState = 0;
	state._heldId = 0;

	AniObject *ani = aniOf(game, kParrotId);

	// crash guard: the original takes the animation without a test
	if (ani) {
		state._meetX = ani->pivotX() - 85;
		state._meetY = ani->pivotY() - 65;
	}
}

} // End of anonymous namespace

void registerScene1673(Game &game) {
	game.registerStage(0, init);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
