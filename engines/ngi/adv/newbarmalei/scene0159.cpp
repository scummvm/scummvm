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
#include "ngi/messages.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kStage = 5,
	kVineCount = 7,
	kSpeechCount = 5
};

// the statics and the movements that the hero takes over from the library scene, with the statics
// at the start and at the end of the movements (unk_4E0D68, 4E0D78, 4E0D90, 4E0DA8)
const uint16 kHeroStatics[] = { 324, 111, 212, 312, 0 };
const uint16 kHeroMovements[] = { 323, 328, 325, 1031, 316, 319, 320, 309, 213, 315, 313, 0 };
const uint16 kHeroPrevStatics[] = { 77, 0, 0, 77, 77, 0, 0, 77, 0, 77, 0, 0 };
const uint16 kHeroNextStatics[] = { 0, 77, 0, 77, 0, 0, 77, 0, 0, 0, 0, 0 };

// the places of the vines (4E7B88)
const int kVineX[kVineCount] = { 420, 703, 986, 1269, 1552, 1835, 2118 };
const int kVineY = 25;
// dword_4E7C38, 4E7C3C: where the vines hang to the hero
const int kVineOffsetX = 130;
const int kVineOffsetY = -235;
// dword_4E7C40: the step of the parrot after every vine (the 4E7C40 pairs)
const int kParrotStepX[kVineCount + 1] = { 16, 16, 16, 16, 16, 16, 16, 16 };
const int kParrotStepY[kVineCount + 1] = { 0, 0, -3, 0, 0, -1, -4, -4 };
// dword_4CE700, 4CE720: where the parrot turns and the height of the hero after every vine
const int kParrotStops[8] = { 520, 750, 1100, 1350, 1520, 1750, 2070, 2400 };
const int kHeroDrop[8] = { 0, -5, -10, -11, -14, -20, -20, 0 };
// dword_4E0D3C, 4E0D2C: the frames of the swing in which a jump succeeds, by the difficulty
const int kJumpLate[3] = { 0, 6, 2 };
const int kJumpEarly[3] = { 0, 5, 2 };
// word_4E0D58: what the parrot says
const uint16 kParrotSpeech[kSpeechCount] = { 2511, 2512, 2513, 2514, 2515 };

// dword_4E7BE8: where the foreground pictures stand, the four of the scene and then the six copies
const int kForegroundPlaces[10][2] = {
	{ 300, -50 }, { 1000, -50 }, { 1270, -70 }, { -350, 370 }, { 2650, -70 },
	{ 1550, -50 }, { 2150, -50 }, { 2400, -70 }, { 2900, -50 }, { 3150, -50 }
};

// the copies of the foreground pictures that the scene makes: the id, the copy and the place
struct ForegroundCopy {
	int _id;
	int _copy;
	int _place;
};

const ForegroundCopy kForegroundCopies[] = {
	{ 1690, 1, 4 },
	{ 181, 1, 5 },
	{ 1679, 1, 6 },
	{ 1690, 2, 7 },
	{ 1679, 2, 8 },
	{ 181, 2, 9 }
};

// The variables of the scene
struct State {
	// dword_4E7B30: the vines; dword_4E7B50: where they stand
	AniObject *_vines[kVineCount] = {};
	int _vineCount = 0;
	int _vineX[kVineCount] = { 420, 703, 986, 1269, 1552, 1835, 2118 };
	int _vineY[kVineCount] = { 25, 25, 25, 25, 25, 25, 25 };
	// dword_4E7BC0: the vine the hero swings to; dword_4E7BC4: the vine he hangs on
	AniObject *_nextVine = nullptr;
	AniObject *_heldVine = nullptr;
	// unk_4E7BC8: the pictures that scroll with the view
	PictureObject *_foreground[10] = {};
	int _foregroundCount = 0;
	// dword_4E7B28: the ticks before the parrot goes on
	int _parrotCountdown = 0;
	// dword_4E7B2C
	int _launched = 0;
	// dword_4E7C80: the run is over and the view goes back
	int _finished = 0;
	// dword_4E7C84: the input is on
	int _inputEnabled = 0;
	// dword_4E7C88: the parrot flies
	int _parrotFlying = 0;
	// dword_4E7C8C: the view passed 1300
	int _passed = 0;
	// dword_4E7C90: what the parrot said
	int _spoken[kSpeechCount] = {};
	// dword_4E7CA4: the ticks that it talks
	int _speechTicks = 0;
	// dword_4E7CA8: the vine that is next; dword_4E7CAC: the stop of the parrot
	int _vineCounter = 0;
	int _parrotStop = 0;
	// dword_4E7CB0
	int _exit = 0;
	// dword_4E7CBC: the music of the end fades
	int _fadeMusic = 0;
	// dword_4E0D4C: the hero did not jump yet; dword_4E0D50: he hangs on a vine
	int _waiting = 1;
	int _onVine = 1;
} s;

// Scene0159_moveCallback (42B9F0)
void moveCallback(int frame, Common::Point *point, int x, int y) {
	point->y += 5;
}

// the picture of the first copy goes to a copy that the scene may not have yet
PictureObject *foregroundCopy(Scene *scene, int id, int copy, int x, int y) {
	PictureObject *picture = scene->pictureById(id, copy);

	if (!picture) {
		PictureObject *source = scene->pictureById(id, 0);

		// crash guard: the original copies the picture without a test
		if (!source)
			return nullptr;

		picture = new PictureObject(source);
		scene->addPicture(picture);
	}

	picture->setPos(x, y);

	return picture;
}

// the vine of the list
AniObject *vineAt(int index) {
	return index >= 0 && index < s._vineCount ? s._vines[index] : nullptr;
}

// Scene0159_hitTestMask (42BA10)
bool hitTestMask(Game &game) {
	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	const Common::Point offset = hero->getSomeXY();
	const int x = hero->pivotX() - offset.x;
	const int y = hero->pivotY() - offset.y;
	const int tile = g_ngi->_pictureScale;
	const int half = tile >> 1;
	const Common::Point size = Ani::currentSize(hero);
	Texture *texture = hero->getTexture();

	for (int i = 0; i < size.x / tile; i++) {
		for (int j = 0; j < size.y / tile; j++) {
			if (!texture || !texture->getPixelAtPosEx(i, j))
				continue;

			if (objectIdAt(scene->_pictureObjects[0]->_picture, tile * i + half + x, tile * j + half + y) == 178)
				return true;
		}
	}

	return false;
}

// Scene0159_jumpCheck (42BB80)
bool jumpCheck(Game &game) {
	int frame = 0;

	// crash guard: the original reads the movement of the vine without a test
	if (s._nextVine && s._nextVine->currMovement())
		frame = s._nextVine->currMovement()->_curFrame;

	bool result = false;

	if ((randomNumber() % 2 && frame > 8 - kJumpLate[game._difficulty] && frame <= 8)
			|| (frame > 8 - kJumpEarly[game._difficulty] && frame <= 8)) {
		result = true;

		for (int i = 9 - frame; i > 0; i--)
			Ani::update(s._nextVine);
	}

	return result;
}

// the foreground pictures and the vines that are not yet hanging move with the view
void shiftForeground(int dx, int dy) {
	for (int i = 0; i < s._foregroundCount; i++) {
		// crash guard: the original moves every picture of the list
		if (s._foreground[i])
			s._foreground[i]->setPos(s._foreground[i]->pivotX() - dx, s._foreground[i]->pivotY() - dy);
	}
}

// the vines from the counter on hang in a row from the point
void layVines(int x, int y) {
	for (int i = s._vineCounter; i < kVineCount; i++) {
		s._vineX[i] = x + (i - s._vineCounter) + 282 * (i - s._vineCounter);
		s._vineY[i] = y;

		if (AniObject *vine = vineAt(i))
			vine->setPos(s._vineX[i], s._vineY[i]);
	}
}

// the x of the vine before the counter (before the first one the original reads a list field, 10)
int heldVineX() {
	return s._vineCounter > 0 ? s._vineX[s._vineCounter - 1] : 10;
}

// Scene0159_restart (42BD70)
void restart(Game &game) {
	Scene *scene = game._scene;

	s._finished = 0;
	s._onVine = 0;
	s._inputEnabled = 0;
	Ani::queueMessageQueue(game._hero, nullptr);

	AniObject *parrot = game.sceneById(429)->aniById(560, 0);

	if (!scene->aniById(560, 0))
		scene->enterAni(parrot, true);

	Ani::reset(parrot);
	parrot->_initialCounter = 0;
	s._parrotFlying = 0;
	s._parrotStop = 0;
	s._vineCounter = 0;
	s._parrotCountdown = 0;

	if (MessageQueue *queue = scene->queueById(1692))
		queue->getCommandByIndex(2)->_z = 2518 + randomNumber() % 4;

	MessageQueue *queue = copyQueue(scene, 1668);

	if (queue)
		queue->next();

	scene->_x = 0;

	for (int i = 0; i < kVineCount; i++) {
		s._vineX[i] = kVineX[i];
		s._vineY[i] = kVineY;

		if (AniObject *vine = vineAt(i))
			Ani::setStaticsAt(vine, s._vineX[i], s._vineY[i], 451, 0);
	}

	for (int i = 0; i < s._foregroundCount; i++) {
		if (s._foreground[i])
			s._foreground[i]->setPos(kForegroundPlaces[i][0], kForegroundPlaces[i][1]);
	}
}

// the view scrolls by the step of the hero and the parrot goes on (1008, 2001)
void scrollView(Game &game) {
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;
	int shift = 0;

	if (static_cast<int>(scene->_x) < step || view.right >= scene->_pictureObjects[0]->getFullSize().x - step) {
		if (static_cast<int>(scene->_x) <= -step && view.left > 0)
			shift = step / -2;
	} else {
		shift = step / 2;
	}

	shiftForeground(shift, 0);

	if (!s._passed)
		s._passed = view.left > 1300;

	if (s._finished && !shift) {
		AniObject *parrot = scene->aniById(560, 0);

		// crash guard: the original reads the parrot and its statics without a test
		if (parrot && !(parrot->_flags & 1) && ((parrot->_flags & 8) || (parrot->currStatics() && parrot->currStatics()->_id == 16461)))
			restart(game);
	}

	if (s._fadeMusic && game._music2 && game._music2->buffer()) {
		SoundBuffer *buffer = game._music2->buffer();
		const int volume = buffer->volume();

		if (volume <= -1000) {
			buffer->stop();
			game._music2->release();
			game._music2 = nullptr;
		} else {
			buffer->setVolume(volume - 40);
		}
	}
}

// the parrot has landed or the movement of the parrot is over (1012 of the parrot)
void parrotMovementEnd(Game &game, AniObject *parrot, int movementId) {
	Scene *scene = game._scene;

	switch (movementId) {
	case 23:
		if (parrot->pivotX() >= kParrotStops[s._parrotStop]) {
			if (s._parrotStop >= s._vineCounter) {
				Ani::startAnim(parrot, 1039, 0);
				Ani::setStepMove(parrot, 0, 0, 0, 0);

				return;
			}

			s._parrotStop++;
			parrot->setPos(parrot->pivotX(), parrot->pivotY() + 30);
			Ani::setStepMove(parrot, 0, 0, kParrotStepX[s._parrotStop], kParrotStepY[s._parrotStop]);
		}

		Ani::startAnim(parrot, 23, 0);

		return;

	case 213:
	case 309:
		if (s._parrotStop >= s._vineCounter) {
			Ani::startAnim(parrot, 213, 0);

			return;
		}

		Ani::startAnim(parrot, 626, 0);
		s._parrotStop++;

		return;

	case 253:
		if (s._finished)
			s._parrotFlying = 0;
		else
			Ani::startAnim(parrot, 596, 0);

		return;

	case 259:
		Ani::startAnim(parrot, 1037, 0);
		parrot->_shadowsOn = 0;

		return;

	case 319:
		Ani::startAnim(parrot, 1048, 0);

		return;

	case 562:
		if (parrot->pivotX() >= 580) {
			if (parrot->pivotX() < 610)
				Ani::setStepMove(parrot, 0, 0, -8, 0);

			Ani::startAnim(parrot, 562, 0);
		} else {
			Ani::setStepMove(parrot, 0, 0, 0, 0);
			Ani::startAnim(parrot, 1040, 0);
		}

		return;

	case 596:
	case 639:
		break;

	case 625:
		if (--s._speechTicks)
			Ani::startAnim(parrot, 625, 0);
		else
			Ani::startAnim(parrot, 639, 0);

		return;

	case 626:
		Ani::startAnim(parrot, 1037, 0);
		parrot->_shadowsOn = 0;

		return;

	case 627:
		Ani::startAnim(parrot, 259, 0);

		return;

	case 1037:
		Ani::startAnim(parrot, 23, 0);
		Ani::setStepMove(parrot, 0, 0, kParrotStepX[s._parrotStop], kParrotStepY[s._parrotStop]);

		return;

	case 1038: {
		Ani::startAnim(parrot, 562, 0);
		Ani::setStepMove(parrot, 0, 0, parrot->pivotX() < 610 ? -8 : -16, 0);

		return;
	}

	case 1039:
		Ani::startAnim(parrot, 253, 0);

		return;

	case 1044:
		Ani::startAnim(parrot, 319, 0);

		return;

	case 1048:
		Ani::startAnim(parrot, 1037, 0);
		parrot->_shadowsOn = 0;

		return;

	default:
		return;
	}

	if (s._parrotStop < s._vineCounter) {
		Ani::startAnim(parrot, 627, 0);
		s._parrotStop++;

		return;
	}

	if (!s._waiting && !(randomNumber() % 6)) {
		int spoken = 0;

		for (int i = 0; i < kSpeechCount; i++)
			spoken += s._spoken[i];

		if (spoken == kSpeechCount) {
			for (int i = 0; i < kSpeechCount; i++)
				s._spoken[i] = 0;
		}

		int pick = randomNumber() % kSpeechCount;

		while (s._spoken[pick])
			pick = randomNumber() % kSpeechCount;

		s._spoken[pick] = 1;

		int ticks = 0;
		Sound *sound = game._sound.findSound(kParrotSpeech[pick]);

		if (sound) {
			AniObject *talker = scene->aniById(560, 0);
			Movement *movement = talker ? talker->getMovement(213) : nullptr;
			const int duration = movement ? movement->calcDuration() : 0;

			// crash guard: the original divides by the duration without a test
			if (duration) {
				const double ratio = (double)sound->durationTicks() / (double)duration;

				ticks = (int)((double)sound->durationTicks() / (double)duration + (ratio < 0.0 ? -0.5 : 0.5));
			}
		}

		game.post(new Message(0, kParrotSpeech[pick], 0, 0, 0, 1, 0, 0, 0));
		s._speechTicks = ticks;

		if (ticks)
			Ani::startAnim(parrot, 625, 0);
		else
			Ani::startAnim(parrot, 639, 0);

		return;
	}

	if (!(randomNumber() % 2)) {
		s._parrotCountdown = 6;

		return;
	}

	Ani::startAnim(parrot, 639, 0);
}

// the hero lands or swings (1012 of the hero)
void heroMovementEnd(Game &game, AniObject *hero, int movementId) {
	Scene *scene = game._scene;

	if (movementId > 116) {
		if (movementId <= 1663) {
			if (movementId != 1663) {
				if (movementId >= 166 && movementId <= 168) {
					if (s._nextVine) {
						const int width = scene->_pictureObjects[0]->getFullSize().x;

						game._statusBar->setMarker(370 * (hero->pivotX() - 200) / (width - 220) + 400, 0);

						if (s._heldVine)
							layVines(hero->pivotX() + kVineOffsetX, hero->pivotY() + kVineOffsetY);
					} else {
						game._statusBar->setMarker(770, 0);
						Ani::queueMessageQueue(hero, copyQueue(scene, 1693));
					}
				}

				return;
			}

			if (jumpCheck(game))
				return;

			game.post(new Message(0, 2000, 0, 0, 3, 1, 0, 0, 0));

			return;
		}

		if (movementId != 1664)
			return;

		scene->_x = hero->pivotX() - g_ngi->_sceneRect.left - 200;
		s._heldVine = s._nextVine;
	} else {
		if (movementId == 116) {
			game._statusBar->setMarker(400, 0);

			return;
		}

		if (movementId != 112)
			return;
	}

	hero->_callback1 = nullptr;
	s._vineCounter++;
	s._nextVine = vineAt(s._vineCounter);

	if (s._nextVine) {
		Ani::startAnim(s._nextVine, 451, 0);

		for (int i = 0; i < 7; i++)
			Ani::update(s._nextVine);
	}

	const int width = scene->_pictureObjects[0]->getFullSize().x;

	game._statusBar->setMarker(370 * (hero->pivotX() - 200) / (width - 220) + 400, 0);

	if (hero->pivotX() > 1700) {
		Sound *sound = sceneSound(game, scene, 1884);

		// crash guard: the original plays the sound without a test
		if (sound)
			sound->play(1);
	}
}

// the hero stands and a click or a message 2000 makes him jump or let go (2000)
void jump(Game &game, Message *message) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	if (!s._inputEnabled)
		return;

	stopSceneSound(game, scene, 1884);

	if (!(hero->_flags & 1)) {
		Statics *statics = hero->currStatics();

		if (statics && (statics->_id == 123 || statics->_id == 77)) {
			Ani::queueMessageQueue(hero, copyQueue(scene, 171));

			if (s._waiting)
				s._waiting = 0;

			return;
		}
	}

	if (message->_z != 3) {
		Movement *movement = hero->currMovement();

		if (!movement)
			return;

		if (movement->_id != 142 || (s._nextVine && (movement->_curFrame < 7 || movement->_curFrame > 13))) {
			if (movement->_id == 142) {
				int x = 0;

				if (movement->_curFrame >= 7 && movement->_curFrame <= 13)
					x = heldVineX() + 20;

				Ani::moveToStaticWait(hero, 161);

				const int y = hero->pivotY();

				if (!x)
					x = hero->pivotX();

				MessageQueue *queue = copyQueue(scene, 1669);

				if (queue) {
					queue->getCommandByIndex(0)->_x = x;
					queue->getCommandByIndex(0)->_y = y;
				}

				Ani::queueMessageQueue(hero, queue);

				// crash guard: the original takes the vine without a test
				if (s._heldVine)
					Ani::gotoMovementEnd(s._heldVine);
			}

			return;
		}
	}

	Movement *movement = hero->currMovement();
	const int frame = movement && movement->_id == 142 ? movement->_curFrame : 0;

	Ani::gotoMovementEnd(hero);

	int x = hero->pivotX();
	int y = kHeroDrop[s._vineCounter] + hero->pivotY();

	if (s._nextVine) {
		if (frame >= 7 && frame <= 13)
			x = heldVineX() + 20;
	} else {
		y = 62;

		if (AniObject *parrot = scene->aniById(560, 0))
			parrot->_z = hero->_z + 10;
	}

	hero->setPos(x, y);
	Ani::queueMessageQueue(hero, nullptr);
	Ani::startAnim(hero, 162, 0);

	while (hero->_flags & 1)
		Ani::update(hero);

	MessageQueue *queue = copyQueue(scene, s._nextVine || !hitTestMask(game) ? 180 : 170);

	if (queue) {
		queue->getCommandByIndex(0)->_x = x;
		queue->getCommandByIndex(0)->_y = y;
	}

	Ani::queueMessageQueue(hero, queue);
	s._launched = 1;
	s._onVine = 0;

	// crash guard: the original takes the vine without a test
	if (s._heldVine)
		Ani::gotoMovementEnd(s._heldVine);
}

// the parrot of the library scene joins the end of the run (2004 of the scene)
void endOfRun(Game &game, Message *message) {
	Scene *scene = game._scene;
	const int parent = message->_parentId & 0xFFFF;

	if (!parent) {
		if (message->_z)
			return;

		scene->_x = -g_ngi->_sceneRect.left;
		s._finished = 1;
		scene->_y = 0;

		AniObject *parrot = scene->aniById(560, 0);

		if (parrot->pivotX() >= 580) {
			Ani::setStepMove(parrot, 0, 0, 0, 0);
			Ani::startAnim(parrot, 1038, 0);
			parrot->setPos(parrot->pivotX(), 299);
		} else {
			s._vineCounter = 0;

			if (!s._parrotFlying) {
				if (game._groups)
					game._groups->fadeOut(560);

				Ani::queueMessageQueue(parrot, nullptr);
				Ani::startAnim(parrot, 1037, 0);
				s._parrotFlying = 1;
				s._parrotCountdown = 0;

				return;
			}

			if (parrot->_flags & 8) {
				s._parrotFlying = 0;
				Ani::setStepMove(parrot, 0, 0, 0, 0);
				s._parrotCountdown = 0;

				return;
			}
		}

		s._parrotCountdown = 0;

		return;
	}

	if (parent != 560) {
		if (parent == 1671) {
			MessageQueue *queue = copyQueue(scene, 1896, 1);

			if (queue) {
				Ani::setQueueObject(queue, 803, 1);
				queue->next();
			}
		}

		return;
	}

	switch (message->_z) {
	case 0:
		if (s._finished)
			return;

		s._parrotFlying = 1;
		game.post(new Message(560, 1012, 0, 0, 1048, 1, 0, 0, 0));

		return;

	case 1:
		s._parrotFlying = 0;

		return;

	case 3:
		s._parrotFlying = 1;
		game.post(new Message(560, 1012, 0, 0, 625, 1, 0, 0, 0));
		s._speechTicks = 1;

		return;

	default:
		return;
	}
}

// Scene0159_handleMessage (42C000)
void handleMessage(Game &game, Message *message) {
	Game::globalHandler(game, message);

	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	switch (message->_cmd) {
	case 130:
		if (message->_z == 2)
			s._exit = 1;
		else
			game.sceneEnd();

		break;

	case 173: {
		int id = 0;

		switch (randomNumber() % 3) {
		case 0:
			id = 172;
			break;

		case 1:
			id = 174;
			break;

		case 2:
			id = 175;
			break;

		default:
			break;
		}

		MessageQueue *queue = id ? copyQueue(scene, id) : nullptr;

		// crash guard: the original sets the command of a queue that it may not have made
		if (queue) {
			queue->getCommandByIndex(0)->_messageNum = hero->pivotX() - g_ngi->_sceneRect.left - 200;
			Ani::queueMessageQueue(hero, queue);
		}

		break;
	}

	case 176: {
		stopSceneSound(game, scene, 1884);

		MessageQueue *queue = copyQueue(scene, 1703);

		if (queue) {
			queue->getCommandByIndex(0)->_x = hero->pivotX();
			queue->getCommandByIndex(0)->_y = hero->pivotY();
		}

		Ani::queueMessageQueue(hero, queue);
		s._waiting = 1;

		// crash guard: the original takes the vine without a test
		if (s._heldVine) {
			Ani::setStatic(s._heldVine, 144);

			MessageQueue *swing = copyQueue(scene, 1702);

			if (swing) {
				Ani::setQueueObject(swing, 803, s._heldVine->_copyId);
				Ani::queueMessageQueue(s._heldVine, swing);
			}
		}

		break;
	}

	case 285: {
		// the first vine of the original is the flag of the call that deletes the message
		int best = 0;
		int distance = 1000;

		for (int i = 0; i < kVineCount; i++) {
			const int x = s._vineX[i];

			if (x < hero->pivotX() && hero->pivotX() - x < distance) {
				best = i;
				distance = hero->pivotX() - x;
			}
		}

		s._vineCounter = best;
		s._heldVine = vineAt(best);

		// crash guard: the original takes the vine without a test
		if (s._heldVine) {
			Ani::startAnim(s._heldVine, 451, 0);
			hero->setPos(s._heldVine->pivotX() + 35, s._heldVine->pivotY() + 136);
		}

		s._onVine = 1;
		hero->_callback1 = nullptr;

		break;
	}

	case 1001:
		game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

		break;

	case 1006:
	case 1007:
		break;

	case 1008:
		if (game._music2 && !game._music2->buffer()) {
			game._music2->load();

			// crash guard: the original sets the volume of the buffer without a test
			if (game._music2->buffer())
				game._music2->buffer()->setVolume(0);

			game._music2->play(1);
		}

		if (s._parrotCountdown) {
			if (--s._parrotCountdown < 1)
				game.post(new Message(560, 1012, 0, 0, 639, 1, 0, 0, 0));
		}

		scrollView(game);

		break;

	case 1011:
		if ((message->_parentId & 0xFFFF) == 160) {
			if (message->_z == 112)
				hero->_callback1 = moveCallback;
			else if (message->_z == 319)
				s._fadeMusic = 1;
		}

		break;

	case 1012: {
		const int parent = message->_parentId & 0xFFFF;
		AniObject *ani = scene->aniById(parent, message->_param);

		// crash guard: the original takes the object without a test
		if (!ani)
			break;

		if (parent == 160) {
			heroMovementEnd(game, ani, message->_z);
		} else if (parent == 803) {
			if (message->_z == 142 || message->_z == 451) {
				if (s._onVine)
					Ani::startAnim(ani, 142, 0);
				else if (!s._waiting)
					Ani::startAnim(ani, 143, 0);
			}
		} else if (parent == 560 && s._parrotFlying) {
			parrotMovementEnd(game, ani, message->_z);
		}

		break;
	}

	case 2000:
		jump(game, message);

		break;

	case 2001:
		scrollView(game);

		break;

	case 2004:
		endOfRun(game, message);

		break;

	case 2100:
		s._inputEnabled = message->_z;

		break;

	default:
		break;
	}
}

// Scene0159_init (42DCB0)
void init(Game &game) {
	Scene *scene = game._scene;

	game._hero = scene->aniById(160, 0);
	game._borrow.borrowMovements(kHeroStatics, kHeroMovements, kHeroPrevStatics, kHeroNextStatics);
	game._status = game.sceneById(965);
	game._statusBar->setup(1030, 6, 100, 1821, 1029, 1023, 0, 0, 0);
	game._handler = handleMessage;

	AniObject *vine = scene->aniById(803, 0);
	Scene *library = game.sceneById(429);

	AniObject *talker = library->aniById(1671, 0);

	if (!scene->aniById(talker->_id, 0))
		scene->enterAni(talker, true);

	AniObject *hero593 = library->aniById(593, 0);

	if (!scene->aniById(hero593->_id, 0))
		scene->enterAni(hero593, true);

	scene->reset();

	game._startQueue = copyQueue(scene, 1667);

	MessageQueue *queue = game._startQueue ? new MessageQueue(game._startQueue, 0, 0) : nullptr;

	// crash guard: the original runs the queue without a test
	if (queue)
		queue->next();

	for (int i = 0; i < 3; i++)
		scene->update(1);

	s._waiting = 1;
	g_ngi->_scrollSpeed = 6;

	s._vineCount = 0;
	s._vines[s._vineCount++] = vine;
	vine->_z = 10;

	for (int i = 1; i < kVineCount; i++) {
		AniObject *copy = scene->aniById(803, i);

		if (!copy) {
			copy = new AniObject(vine);
			scene->enterAni(copy, true);
		}

		Ani::setStaticsAt(copy, s._vineX[i], s._vineY[i], 451, 0);
		copy->_z = 10;
		s._vines[s._vineCount++] = copy;
	}

	// the four animations that stay still: their queue is one that does not exist
	static const uint16 stillIds[4] = { 27, 45, 241, 265 };

	for (int i = 0; i < 4; i++) {
		// crash guard: the original starts the animation without a test
		if (AniObject *still = scene->aniById(stillIds[i], 0))
			Ani::startAnimEx(still, 866, 11111);
	}

	AniObject *parrot = library->aniById(560, 0);

	if (!scene->aniById(560, 0))
		scene->enterAni(parrot, true);

	Ani::reset(parrot);
	parrot->_initialCounter = 0;
	s._parrotFlying = 0;
	s._parrotStop = 0;
	s._vineCounter = 0;
	s._parrotCountdown = 0;

	s._foregroundCount = 0;

	static const int firstIds[4] = { 181, 1679, 1690, 1697 };

	for (int i = 0; i < 4; i++)
		s._foreground[s._foregroundCount++] = scene->pictureById(firstIds[i], 0);

	for (uint i = 0; i < ARRAYSIZE(kForegroundCopies); i++) {
		const ForegroundCopy &copy = kForegroundCopies[i];

		s._foreground[s._foregroundCount++] = foregroundCopy(scene, copy._id, copy._copy, kForegroundPlaces[copy._place][0],
			kForegroundPlaces[copy._place][1]);
	}

	game._sound._minVolume = -1000;

	if (game._sound.list(scene->_sceneId)) {
		game._sound._music = sceneSound(game, scene, 1885);
		game._music2 = sceneSound(game, game.sceneById(208), 1498);
	}

	s._fadeMusic = 0;
	s._finished = 0;
	s._inputEnabled = 0;
	s._parrotFlying = 0;
	s._passed = 0;
	s._speechTicks = 0;
	s._waiting = 1;
	s._onVine = 1;
}

} // End of anonymous namespace

void registerScene0159(Game &game) {
	game.registerStage(kStage, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
