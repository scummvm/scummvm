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


#include "common/file.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/data.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei/statusbar.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/scene0106.h"
#include "ngi/adv/barmalei2000/scenes.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei/sound.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kStageSavanna = 22
};

// dword_4CD93C, dword_4CD94C: the icons of the bar and the ticks of one by the level
const int kIcons[4] = { 0, 9, 7, 4 };
const int kIconTicks[4] = { 0, 40, 40, 40 };
// dword_4E166C (from the second one), dword_4E167C, dword_4E168C: when an obstacle is taken again,
// the chance of the lion, the icons that a hit takes
const int kRecycleDistance[4] = { 0, 2000, 1600, 1000 };
const int kLionChance[4] = { 1, 2, 3, 4 };
const int kHitIcons[4] = { 0, 1, 2, 3 };

// the pictures of the far rows (unk_4EAA44) with their places and of the near rows (unk_4EAACC)
const int kFarPictures[9] = { 29, 30, 35, 31, 36, 32, 37, 33, 34 };
const int kFarPlaces[9] = { 0, -800, -1600, -2400, -3200, -4000, -4600, -5400, -6200 };
const int kNearPictures[14] = { 49, 50, 51, 52, 53, 60, 61, 63, 66, 69, 70, 71, 72, 73 };

// the obstacles that stand at the start and where (id, x, y)
const int kObstacles[7][3] = {
	{ 38, 0, 755 }, { 39, 50, 755 }, { 42, 170, 765 }, { 43, 220, 755 }, { 44, 300, 788 }, { 48, 390, 785 }, { 82, 450, 755 }
};

SavannaState &run() {
	return savannaState();
}

int level(Game &game) {
	return CLIP(game._difficulty, 0, 3);
}

void clearLists() {
	SavannaState &state = run();

	state._hit.clear();
	state._active.clear();
	state._pool.clear();
	state._far.clear();
	state._near.clear();
}

template<class T>
bool contains(const Common::Array<T *> &list, const T *item) {
	for (uint i = 0; i < list.size(); i++) {
		if (list[i] == item)
			return true;
	}

	return false;
}

// the picture of the scene is where the place says; nothing without the picture
void placePicture(Game &game, int id, int x, int y) {
	PictureObject *picture = game._scene->pictureById(id, 0);

	// crash guard: the original takes the picture without a test
	if (picture)
		picture->setPos(x, y);
}

// AniObject_getSomeXY (474A60)
Common::Point anchorOf(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (movement) {
		Phase *phase = movement->getPhase(movement->_curFrame);

		return phase ? Common::Point(phase->_someX, phase->_someY) : Common::Point();
	}

	return ani->currStatics() ? ani->currStatics()->getSomeXY() : Common::Point();
}

// IntersectRect: the rectangles have something in common
bool rectsIntersect(const Common::Rect &first, const Common::Rect &second) {
	if (first.isEmpty() || second.isEmpty())
		return false;

	return first.left < second.right && second.left < first.right && first.top < second.bottom && second.top < first.bottom;
}

// Scene0106_jumpStartOffset (428E60)
void jumpStartOffset(int frame, Common::Point *delta, int, int) {
	if (frame > 0) {
		delta->y -= 20;
		run()._slideOffset += 20;
	}
}

// Scene0106_jumpEndOffset (428E90)
void jumpEndOffset(int, Common::Point *delta, int, int) {
	SavannaState &state = run();

	if (state._slideOffset >= 50) {
		delta->y += 50;
		state._slideOffset -= 50;
	} else if (state._slideOffset <= 0) {
		Game *game = activeGame();

		// crash guard: the original takes the boy without a test
		if (game && game->_hero)
			game->_hero->_callback1 = nullptr;
	} else {
		delta->y += state._slideOffset;
		state._slideOffset = 0;
	}
}

// Scene0106_recycleObstacle (42B470)
AniObject *recycleObstacle(Game &game) {
	SavannaState &state = run();
	int steps = randomNumber() % 5 + 1;

	// crash guard: the original takes an obstacle of an empty list
	if (state._pool.empty())
		return nullptr;

	uint index = 0;

	while (index + 1 < state._pool.size() && steps > 1) {
		index++;
		steps--;
	}

	AniObject *obstacle = state._pool[index];

	state._pool.remove_at(index);

	const int y = obstacle->pivotY();
	int x = g_ngi->_sceneRect.left - randomNumber() % 300 - 700;
	AniObject *last = state._lastObstacle;

	if (last) {
		const int lastX = last->pivotX();

		if (lastX - x - Ani::currentSize(obstacle).x < 340)
			x = lastX - 340 - Ani::currentSize(obstacle).x;
	}

	obstacle->setPos(x, y);
	state._lastObstacle = obstacle;

	if (!(randomNumber() % kLionChance[level(game)])) {
		AniObject *lion = aniOf(game, 2797);

		// crash guard: the original takes the lion without a test
		if (lion && lion->pivotX() > g_ngi->_sceneRect.right + 200)
			Ani::setStaticsAt(lion, g_ngi->_sceneRect.left - 80, 500, 116, 0);
	}

	return obstacle;
}

// Scene0106_clampObjectRight_stage22 (42B3F0): a picture far right of the view comes back
void clampObjectRight(PictureObject *picture, int back) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = picture->pivotX();

	if (x - picture->getFullSize().x > view.right)
		picture->setPos(x + view.left - back - view.right, picture->pivotY());
}

// Scene0106_clearScene (42B350)
void clearScene(Game &game) {
	Scene *scene = game._scene;

	for (uint i = 1; i < scene->_pictureObjects.size(); i++) {
		PictureObject *picture = scene->_pictureObjects[i];

		picture->setPos(-2000, picture->pivotY());
		setObjectFlags2(picture, false, false);
		setObjectFlags(picture, false, false);
	}

	for (uint i = 0; i < scene->_renderableAnis.size(); i++)
		scene->_renderableAnis[i]->setPos(0, 0);
}

// Scene0106_testObstacleHit (42B5F0): 0 no hit, 1 the boy is right of the obstacle, -1 left of it
int testObstacleHit(Game &game, AniObject *obstacle) {
	AniObject *hero = game._hero;
	const int block = g_ngi->_pictureScale;
	const Common::Point size = Ani::currentSize(hero);
	const Common::Point heroAnchor = anchorOf(hero);
	const int originX = hero->pivotX() - heroAnchor.x;
	const int originY = hero->pivotY() - heroAnchor.y;
	Common::Rect heroRect(originX, originY, originX + size.x, originY + size.y);

	const Common::Point obstacleSize = Ani::currentSize(obstacle);
	const Common::Point obstacleAnchor = anchorOf(obstacle);
	const int left = obstacle->pivotX() - obstacleAnchor.x;
	const int top = obstacle->pivotY() - obstacleAnchor.y;
	const int right = left + obstacleSize.x;
	Common::Rect obstacleRect;

	obstacleRect.top = top;
	obstacleRect.bottom = obstacleSize.y + top;
	obstacleRect.left = left + 45 * (right - left) / 100;
	obstacleRect.right = 8 * (4 * (left - right) - (right - left)) / 100 + right;

	if (!rectsIntersect(heroRect, obstacleRect))
		return 0;

	Movement *movement = hero->currMovement();
	Texture *texture = nullptr;

	if (movement) {
		Phase *phase = movement->getPhase(movement->_curFrame);

		texture = phase ? phase->getTexture() : nullptr;
	} else if (hero->currStatics()) {
		texture = hero->currStatics()->getTexture();
	}

	// crash guard: the original takes the picture without a test
	if (!texture)
		return 0;

	for (int column = 0; column < size.x / block; column++) {
		for (int row = 0; row < size.y / block; row++) {
			if (!static_cast<uint16>(texture->getPixelAtPosEx(column, row)))
				continue;

			const Common::Rect cell(block * column + originX, block * row + originY, block * column + originX + block, block * row + originY + block);

			if (rectsIntersect(cell, obstacleRect))
				return hero->pivotX() >= obstacle->pivotX() ? 1 : -1;
		}
	}

	return 0;
}

// Scene0106_updateProgress_stage22 (428F50): true when the robber has the boy
bool updateProgress(Game &game) {
	SavannaState &state = run();

	if (state._stopped)
		return false;

	state._ticks++;

	const int value = 720 - 320 * state._ticks / (24 * kIconTicks[level(game)]);

	game._statusBar->setMarker(value, 1);

	AniObject *robber = aniOf(game, 75);

	// crash guard: the original takes the robber without a test
	if (!robber)
		return false;

	if (value >= 400 || robber->pivotX() >= g_ngi->_sceneRect.left - 50) {
		int robberValue = (robber->pivotX() - game._hero->pivotX()) / -10 + value;

		if (robberValue > 720)
			robberValue = 720;

		if (robberValue < 400)
			postMessage(game, 0, 130, 0, 0, 1);

		game._statusBar->setMarker(robberValue, 0);

		return false;
	}

	state._lose = 900;
	postMessage(game, 0, 130, 0, 0, 3);

	return true;
}

// the sound 1507 of the scene 429 plays for the last picture, the old music is released
void startFinaleMusic(Game &game) {
	SoundList *list = game._sound.list(429);

	if (!list)
		return;

	// crash guard: the original takes the music without a test
	if (game._sound._music)
		game._sound._music->release();

	Sound *music = list->byId(1507);

	game._sound._music = music;

	// crash guard: the original takes the sound and its buffer without a test
	if (!music)
		return;

	music->load();

	if (music->buffer()) {
		music->buffer()->setVolume(SoundBuffer::kVolumeMin);

		if (game._sound._musicVolume > game._sound._minVolume)
			music->play(1);
	}
}

// the animation of the scene 429 joins this scene when it is not there; its depth may be set
void addFromLibrary(Game &game, int aniId, int depth, bool setDepth) {
	if (aniOf(game, aniId))
		return;

	AniObject *ani = game.sceneById(429)->aniById(aniId, 0);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (setDepth)
		ani->_z = depth;

	game._scene->enterAni(ani, true);
}

// the end of Scene0106_handleMessage (429180): the view, the rows of pictures and the parrot move
void scrollView(Game &game) {
	SavannaState &state = run();
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	const int step = g_ngi->_scrollSpeed;

	if (scene->_sceneId != 106)
		return;

	if (state._scrollX < 0) {
		AniObject *lion = aniOf(game, 2797);

		// crash guard: the original takes the lion without a test
		if (lion)
			lion->setPos(lion->pivotX() - state._groundMove, lion->pivotY());
	}

	int shift = 0;

	if (!state._stopped) {
		AniObject *robber = aniOf(game, 75);

		// crash guard: the original takes the robber without a test
		if (!robber)
			return;

		const int x = hero->pivotX();
		const int y = hero->pivotY();

		if (x <= view.right - 200 || state._scrollX >= 0 || x >= 760) {
			if (x < view.right - 300)
				shift = state._boyMove;
		} else {
			view.translate(1, 0);

			if (hero->currMovement() && movementIdOf(hero) == 109)
				hero->setPos(state._boyMove + x, y);
		}

		if (robber->pivotX() > view.right + 850)
			robber->setPos(robber->pivotX() - 2, robber->pivotY());

		int moved = step + shift + state._groundMove;

		if (hero->currMovement() && shift > -3 && movementIdOf(hero) > 114 && movementIdOf(hero) <= 116) {
			moved = 0;
			scene->_x = 0;
			scene->_y = 0;
			robber->setPos(robber->pivotX() - 4, robber->pivotY());
		}

		if (state._scrollX < 0) {
			PictureObject *ground = scene->pictureById(28, 0);

			// crash guard: the original takes the picture without a test
			if (ground)
				ground->setPos(ground->pivotX() - moved, ground->pivotY());

			for (uint i = 0; i < state._active.size(); i++)
				state._active[i]->setPos(state._active[i]->pivotX() - moved, state._active[i]->pivotY());
		}

		if (moved <= state._farMove) {
			if (state._scrollX < 0) {
				for (uint i = 0; i < state._far.size(); i++) {
					PictureObject *picture = state._far[i];

					picture->setPos(picture->pivotX() - (shift + state._farMove), picture->pivotY() - state._farLift);
				}

				for (uint i = 0; i < state._near.size(); i++) {
					PictureObject *picture = state._near[i];

					picture->setPos(picture->pivotX() - (shift + state._nearMove), picture->pivotY() - state._nearLift);
				}

				hero->setPos(hero->pivotX() - shift, hero->pivotY());
			}

			if (hero->currMovement() && movementIdOf(hero) >= 115 && movementIdOf(hero) <= 116) {
				robber->setPos(robber->pivotX() - 7, robber->pivotY());
				hero->setPos(hero->pivotX() - shift, hero->pivotY());
			}
		} else {
			if (state._scrollX < 0) {
				for (uint i = 0; i < state._far.size(); i++)
					state._far[i]->setPos(state._far[i]->pivotX() - moved, state._far[i]->pivotY());

				for (uint i = 0; i < state._near.size(); i++)
					state._near[i]->setPos(state._near[i]->pivotX() - moved, state._near[i]->pivotY());
			}

			if (robber->currMovement()) {
				const int id = movementIdOf(robber);

				if (id != 461 && id != 254 && id != 256)
					robber->setPos(robber->pivotX() - 7, robber->pivotY());
			}
		}
	}

	AniObject *parrot = aniOf(game, 1077);

	// crash guard: the original takes the parrot without a test
	if (!parrot)
		return;

	int parrotX = parrot->pivotX() - step;
	const int heroMovement = hero->currMovement() ? movementIdOf(hero) : 0;

	if ((heroMovement >= 115 && heroMovement <= 116) || parrot->pivotX() < view.right - 600)
		parrotX += step;

	if (parrotX < view.left - 40) {
		if (state._parrotAhead) {
			if (!state._parrotEnd) {
				postMessage(game, 0, 130, 0, 0, 5);
				state._parrotEnd = true;
				return;
			}
		} else {
			parrotX = view.right + 10;
		}
	}

	if (state._parrotAhead && !state._over) {
		const int parrotMovement = parrot->currMovement() ? movementIdOf(parrot) : 0;

		if (parrotMovement != 2830)
			parrotX -= 18;
	}

	parrot->setPos(parrotX, parrot->pivotY());
}

// Scene0106_handleMessage_stage22 (429180): the scene of the state shows with the next tick
void showState(Game &game) {
	SavannaState &state = run();
	int queueId = 0;

	if (state._state >= 17) {
		if (game._faList) {
			removeFaAnis(game, game._faList);
			game._faList = nullptr;
		}

		game.dropMenu();
		game._scene = game.sceneById(106);
	} else {
		game.dropMenu();
		game._scene = game.sceneById(3927);
		game._faList = sceneFa(game);
		addFaAnis(game, game._faList);
	}

	game._scene->reset();

	switch (state._state) {
	case 1:
		queueId = 3933;
		break;

	case 2:
		queueId = 4554;
		game._status = nullptr;
		break;

	case 3:
		queueId = 3934;
		break;

	case 17:
		clearScene(game);
		Ani::queueMessageQueue(aniOf(game, 1077), nullptr);
		queueId = 4560;
		state._over = true;
		break;

	default:
		break;
	}

	if (queueId) {
		runQueue(copyQueue(game._scene, queueId, 0));
		game.setScenePalette(game._scene, false, true);
	}

	state._state = 0;
}

// Scene0106_handleMessage_stage22 (429180): the boy runs off, the robber has him, the movie
void tickStopped(Game &game, bool &leave) {
	SavannaState &state = run();
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;

	if (state._caught || state._finale) {
		if (state._movieShown)
			return;

		AniObject *robber = aniOf(game, 75);

		// crash guard: the original takes the robber without a test
		if (!robber)
			return;

		if (state._runOff) {
			Ani::setStepMove(hero, 0, 0, 15, 0);
			Ani::setStepMove(robber, 0, 0, -30, 0);

			if (hero->pivotX() > view.right + 100) {
				state._movieShown = false;
				state._lose = 200;
				game._exitCode = 3;
				game._keepMusic = true;
				game.sceneEnd();
				leave = true;
				return;
			}
		} else if (hero->pivotX() >= view.right - state._lose) {
			Ani::setStepMove(hero, 0, 0, -30, 0);

			if (!(hero->_flags & 1))
				Ani::startAnim(hero, 109, 0);
		} else {
			Ani::setStepMove(hero, 0, 0, 0, 0);
			state._jumpEnabled = false;

			if (hero->currMovement() && movementIdOf(hero) == 109)
				Ani::stopAnimPlain(hero);

			if (robber->pivotX() < view.left - 100) {
				game._status = nullptr;
				game.renderStatusPanel(true);

				if (!game.playMovie("flic14", false, true)) {
					state._over = true;
					Ani::queueMessageQueue(aniOf(game, 1077), nullptr);
					runQueue(copyQueue(game._scene, 3926, 0));

					for (uint i = 0; i < state._active.size(); i++)
						state._active[i]->setPos(0, -1000);

					for (uint i = 0; i < state._pool.size(); i++)
						state._pool[i]->setPos(0, -1000);

					for (uint i = 0; i < state._hit.size(); i++)
						state._hit[i]->setPos(0, -1000);

					Ani::hide(aniOf(game, 2797));
					state._movieShown = true;
					game.setScenePalette(game._scene, false, true);
					leave = true;
					return;
				}
			}
		}

		Ani::setStepMove(robber, 0, 0, -30, 0);
		return;
	}

	Ani::setStepMove(hero, 0, 0, -28, 0);
	Ani::setStepMove(aniOf(game, 75), 0, 0, -14, 0);

	if (!state._parrotAhead && hero->pivotX() < view.left - 40) {
		queueOn(aniOf(game, 1077), copyQueue(game._scene, 2832, 0));
		state._parrotAhead = true;
	}
}

// Scene0106_handleMessage_stage22 (429180): the run, the obstacles, the lion and the rows move
void tickRunning(Game &game) {
	SavannaState &state = run();
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;

	for (uint i = 0; i < state._hit.size(); i++) {
		AniObject *obstacle = state._hit[i];

		if (!testObstacleHit(game, obstacle))
			continue;

		state._hit.remove_at(i);
		state._jumpEnabled = false;
		Ani::queueMessageQueue(hero, nullptr);
		Ani::gotoMovementEnd(hero);
		Ani::stopAnimPlain(hero);
		Ani::setStatic(hero, 111);
		hero->_callback1 = jumpEndOffset;
		Ani::startAnim(hero, 116, 0);
		state._jumpEnabled = true;
		game._statusBar->stepIcon(kHitIcons[level(game)], 0);
		Ani::startAnim(obstacle, 866, 0);
		break;
	}

	AniObject *lion = aniOf(game, 2797);

	// crash guard: the original takes the lion without a test
	if (lion && Ani::pixelOverlap(lion, hero)) {
		lion->setPos(lion->pivotX() - 800, lion->pivotY());
		game._statusBar->placeIcon(0);
		sendGlobal(game, 0, 1502, 0, 0, 0);
	}

	for (uint i = 0; i < state._active.size();) {
		AniObject *obstacle = state._active[i];

		if (obstacle->pivotX() <= view.right + kRecycleDistance[level(game)]) {
			i++;
			continue;
		}

		AniObject *fresh = recycleObstacle(game);

		// crash guard: the original takes the obstacle of an empty list
		if (!fresh) {
			i++;
			continue;
		}

		state._active.remove_at(i);
		state._active.push_back(fresh);
		state._pool.push_back(obstacle);

		if (!contains(state._hit, fresh))
			state._hit.insert_at(0, fresh);
	}

	for (uint i = 0; i < state._far.size(); i++)
		clampObjectRight(state._far[i], 5640);

	for (uint i = 0; i < state._near.size(); i++)
		clampObjectRight(state._near[i], 11700);

	if (state._scrollX >= 0)
		Ani::setStepMove(hero, 0, 0, hero->pivotX() >= 400 ? -24 : -12, 0);
	else
		Ani::setStepMove(hero, 0, 0, -1, 0);
}

// the message 130 of the scene: the end of the run in its parts
void handleEnd(Game &game, Message *message) {
	SavannaState &state = run();
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	AniObject *robber = aniOf(game, 75);
	Common::Rect &view = g_ngi->_sceneRect;

	switch (message->_z) {
	case 1:
		state._scrollX = -20;
		scene->_x = -20;
		state._stopped = true;

		// crash guard: the original takes the robber without a test
		if (robber)
			Ani::setStepMove(robber, 0, 0, 0, 0);
		break;

	case 2:
		Ani::queueMessageQueue(hero, nullptr);
		state._stopped = true;
		state._caught = true;
		hero->_callback1 = nullptr;
		state._runOff = true;
		state._scrollX = -20;
		scene->_x = -20;

		// crash guard: the original takes the robber without a test
		if (robber) {
			Ani::setStepMove(robber, 0, 0, -100, 0);

			if (robber->pivotX() > view.right + 20)
				robber->setPos(view.right + 20, robber->pivotY());
		}

		sendGlobal(game, 0, 4740, 0, 0, 0);
		Ani::setStepMove(hero, 0, 0, 120, 0);
		break;

	case 3:
		Ani::queueMessageQueue(hero, nullptr);
		hero->_callback1 = nullptr;
		state._stopped = true;
		state._caught = true;
		state._scrollX = 0;
		scene->_x = 0;

		// crash guard: the original takes the robber without a test
		if (robber)
			Ani::setStepMove(robber, 0, 0, -100, 0);
		break;

	case 4:
		clearLists();
		game.startStage();
		break;

	case 5:
		state._state = 2;
		break;

	case 6:
		state._finale = true;
		game.drawLoadingScreen(true, true);
		startFinaleMusic(game);
		addFromLibrary(game, 593, 1, true);
		addFromLibrary(game, 560, 0, false);
		addFromLibrary(game, 430, 0, false);
		addFromLibrary(game, 1163, 0, true);
		game.loadFadeTables("fade.nl", true);
		Ani::setStepMove(hero, 0, 0, 0, 0);

		{
			MessageQueue *queue = copyQueue(scene, 1197, 0);

			game._flock.spawnArea(1, 2650, 20, 3350, 300, true, 10, 256);
			runQueue(queue);
		}

		scene->render();
		game._status = nullptr;
		game._bottom->rectangle(0, 0, 0, 800, 600);
		game.flush(*game._bottom);
		game.flush(*game._play);

		{
			const Common::Rect saved = view;

			game.setScenePalette(game.sceneById(429), true, false);
			view = saved;
		}

		game._menuVariant = true;
		break;

	case 7:
		clearLists();
		game.sceneEnd();
		break;

	default:
		break;
	}
}

// the message 1012 of the animation 2819 (the boy)
void handleBoyMovementEnd(Game &game, Message *message, AniObject *ani) {
	SavannaState &state = run();
	AniObject *hero = game._hero;
	const int id = message->_z;

	if (id > 1176)
		return;

	if (id == 1176) {
		placePicture(game, 1175, -1800, 340);
		return;
	}

	if (id == 114) {
		hero->_callback1 = nullptr;
		return;
	}

	if (id == 116)
		hero->_shadowsOn = 380;
	else if (id != 112)
		return;

	hero->_callback1 = nullptr;

	if (state._jumpEnabled && ani) {
		Ani::queueMessageQueue(ani, nullptr);
		Ani::startAnimEx(ani, 109, 0);
	}
}

// Scene0106_handleMessage_stage22 (429180): the message 1012
void handleMovementEnd(Game &game, Message *message) {
	SavannaState &state = run();

	if (game._flock.rebounce(message))
		return;

	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);
	AniObject *hero = game._hero;

	if (id > 1077) {
		if (id == 2819)
			handleBoyMovementEnd(game, message, ani);
	} else if (id == 1077) {
		if (message->_z == 20) {
			if (!state._parrotHeld && !state._over && ani) {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::startAnim(ani, 20, 0);
			}
		} else if (message->_z == 2828) {
			state._parrotHeld = false;
		}
	} else if (id == 75 && message->_z == 255) {
		// crash guard: the original takes the robber without a test
		if (!ani)
			return;

		if (hero->currMovement() && (movementIdOf(hero) == 116 || movementIdOf(hero) == 115)
			&& ani->pivotX() > hero->pivotX() + 200 && !(randomNumber() % 3)) {
			queueOn(ani, copyQueue(game._scene, 81, 0));
		} else {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::startAnim(ani, 255, 0);
		}
	}
}

// Scene0106_handleMessage_stage22 (429180): the message 2000, the boy jumps
void handleJump(Game &game) {
	SavannaState &state = run();
	AniObject *hero = game._hero;

	if (state._stopped)
		return;

	Movement *movement = hero->currMovement();

	if (!movement)
		return;

	const int id = movementIdOf(hero);

	if (id == 109 || id == 124) {
		state._jumpEnabled = false;
		Ani::gotoMovementEnd(hero);
		Ani::stopAnimPlain(hero);
		Ani::setStatic(hero, 111);

		MessageQueue *queue = copyQueue(game._scene, 2822, 0);

		state._jumpEnabled = true;
		Ani::queueMessageQueue(hero, queue);
	} else if (id == 114 && movement->_curFrame >= 2) {
		Ani::queueMessageQueue(hero, copyQueue(game._scene, 2822, 0));
	}
}

// Scene0106_handleMessage_stage22 (429180): the message 2004
void handleCommand(Game &game, Message *message) {
	SavannaState &state = run();

	if (static_cast<uint16>(message->_parentId))
		return;

	switch (message->_z) {
	case 210:
		state._state = 1;
		break;

	case 211:
		state._movieShown = false;
		state._lose = 200;
		game._exitCode = 3;
		game._keepMusic = true;
		game.sceneEnd();
		break;

	case 217:
		state._state = 17;
		break;

	case 218:
		state._state = 3;
		break;

	case 220:
		if (!game.playMovie("flic15", false, true)) {
			game._exitCode = 1;
			game.sceneEnd();
		}
		break;

	default:
		if (game._hero->_callback1 == jumpStartOffset)
			game._hero->_callback1 = nullptr;
		break;
	}
}

// the message 1008: a tick
void handleTick(Game &game) {
	SavannaState &state = run();
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;

	if (state._state) {
		showState(game);
		return;
	}

	if (game._scene->_sceneId != 106 || state._over)
		return;

	game.setCursor(game._statusBar->_inventory->cursor());

	if (hero->pivotX() < view.right - 200 && !state._stopped)
		state._scrollX = -100;

	game._scene->_x = state._scrollX;
	game._scene->_y = state._scrollY;
	Ani::setStepMove(aniOf(game, 75), 0, 0, -1, 0);

	if (!state._stopped) {
		tickRunning(game);
	} else {
		bool leave = false;

		tickStopped(game, leave);

		if (leave)
			return;
	}

	if (!updateProgress(game))
		scrollView(game);
}

// Scene0106_handleMessage_stage22 (429180)
void handler(Game &game, Message *message) {
	SavannaState &state = run();

	Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		handleEnd(game, message);
		break;

	case 359: {
		AniObject *ani = aniOf(game, static_cast<uint16>(message->_parentId), message->_param);

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_z = message->_z;
		break;
	}

	case 1001:
		if (!taken) {
			const int held = heldItemId(game);

			// Hook_returnZero (45B630) answers no
			postMessage(game, 107, 2103);

			if (held)
				game._statusBar->_inventory->dropHeld(false);
		}
		break;

	case 1007:
		postMessage(game, 0, 2004);
		break;

	case 1008:
		handleTick(game);
		break;

	case 1011:
		if (static_cast<uint16>(message->_parentId) == 2819 && message->_z == 122 && !state._stopped)
			Ani::setStepMove(game._hero, 0, 0, 1, 0);
		break;

	case 1012:
		handleMovementEnd(game, message);
		break;

	case 2000:
		handleJump(game);
		break;

	case 2001:
		scrollView(game);
		break;

	case 2004:
		handleCommand(game, message);
		break;

	case 2103:
		if (static_cast<uint16>(message->_parentId) == 107)
			postMessage(game, 0, 2000);
		break;

	default:
		break;
	}
}

}

// Scene0106_init_stage22 (42B950)
void savannaInit(Game &game) {
	SavannaState &state = run();
	Common::File file;
	Common::String line;

	// the speeds of the rows are in lion.000, a line each
	if (file.open(Common::Path("lion.000"))) {
		if (Barmalei::readLine(file, line))
			state._groundMove = atoi(line.c_str());

		if (Barmalei::readLine(file, line))
			state._nearMove = atoi(line.c_str());

		if (Barmalei::readLine(file, line))
			state._boyMove = atoi(line.c_str());
	}

	clearLists();
	game._scene->reset();

	Scene *scene = game._scene;
	AniObject *hero = aniOf(game, 2819);

	game._hero = hero;
	game._entryQueue = copyQueue(scene, 2821, 0);
	game._handler = handler;
	hero->_shadowsOn = 380;
	setObjectFlags(scene->_pictureObjects[0], true, true);

	// crash guard: the original takes the picture without a test
	if (PictureObject *ground = scene->pictureById(28, 0)) {
		setObjectFlags(ground, true, false);
		setObjectFlags2(ground, true, false);
	}

	runQueue(game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr);
	scene->update(0);
	scene->update(0);
	scene->update(0);
	Ani::startAnimEx(hero, 109, 0);

	AniObject *robber = aniOf(game, 75);

	Ani::startAnim(robber, 255, 0);
	Ani::setStepMove(robber, 0, 0, 0, 0);
	robber->_shadowsOn = 0;
	state._jumpEnabled = true;

	for (int i = 0; i < 7; i++)
		aniOf(game, kObstacles[i][0])->_shadowsOn = 0;

	clearLists();
	state._lastObstacle = nullptr;

	for (int i = 0; i < 7; i++)
		Ani::setStaticsAt(aniOf(game, kObstacles[i][0]), kObstacles[i][1], kObstacles[i][2], 866, 0);

	for (int i = 0; i < 2; i++) {
		state._active.push_back(aniOf(game, kObstacles[i][0]));
		state._hit.push_back(aniOf(game, kObstacles[i][0]));
	}

	for (int i = 2; i < 7; i++)
		state._pool.push_back(aniOf(game, kObstacles[i][0]));

	AniObject *first = state._hit[0];
	AniObject *second = state._hit[1];

	first->setPos(first->pivotX() - 1500, first->pivotY());
	first->_z = 40;
	second->setPos(second->pivotX() - 700, second->pivotY());
	second->_z = 40;

	for (uint i = 0; i < state._pool.size(); i++) {
		AniObject *obstacle = state._pool[i];

		obstacle->setPos(obstacle->pivotX() + 1000, obstacle->pivotY());
		obstacle->_z = 40;
	}

	state._ticks = 0;

	// the lists are empty here, so the pictures all go in
	for (int i = 0; i < 9; i++) {
		PictureObject *picture = scene->pictureById(kFarPictures[i], 0);

		// crash guard: the original takes the picture without a test
		if (!picture)
			continue;

		state._far.push_back(picture);
		picture->setPos(kFarPlaces[i], picture->pivotY());
	}

	for (int i = 0; i < 14; i++) {
		PictureObject *picture = scene->pictureById(kNearPictures[i], 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			state._near.push_back(picture);
	}

	int place = 200;

	for (uint i = 0; i < state._near.size(); i++) {
		PictureObject *picture = state._near[i];

		picture->setPos(place, 1020 - picture->getFullSize().y);
		place -= 900;
	}

	game._statusBar->setup(969, kIcons[level(game)], kIconTicks[level(game)], 1035, 2843, 2844, 2845, 0, 0);
	game._statusBar->_inventory->hideAll();
	g_ngi->_scrollSpeed = 1;

	AniObject *parrot = aniOf(game, 1077);

	Ani::startAnim(parrot, 20, 0);
	parrot->_shadowsOn = 0;
	aniOf(game, 2797)->setPos(1000, 0);
	state._stopped = false;
	state._parrotAhead = false;
	state._caught = false;
	state._parrotEnd = false;
	state._finale = false;
	state._parrotHeld = false;
	state._scrollX = 0;
	aniOf(game, 1179)->_shadowsOn = 0;

	SoundList *list = game._sound.list(scene->_sceneId);

	if (list)
		game._sound._music = list->byId(1492);

	game.showCursor(false);
	game._menuVariant = false;
	state._state = 0;
	state._movieShown = false;
	state._over = false;
	state._runOff = false;

	Inventory *inventory = game._statusBar->_inventory.get();

	inventory->setItemState(9, 2);
	inventory->setItemState(10, 2);
	inventory->setItemState(23, 2);
	inventory->setItemState(24, 2);
	inventory->setItemState(22, 2);
}

SavannaState &savannaState() {
	static SavannaState state;

	return state;
}

namespace {

enum {
	kStageFlight = 24,
	kPlane = 2799,
	kPursuer = 2849,
	kBird = 2796,
	kPickup = 2797,
	kShot = 2802,
	kMovementLevel = 54,
	kMovementDive = 131,
	kBottomMargin = 50
};

// dword_4CD24C, dword_4CD25C, dword_4CD26C, dword_4CD27C: by the level, the number that the pickup
// gives, the icons that a hit takes, the icons of the bar and the ticks of one
const int kPickupNumber[4] = { 0, 48, 48, 12 };
const int kHitCost[4] = { 0, 1, 2, 3 };
const int kFlightIcons[4] = { 0, 8, 7, 6 };
const int kFlightTicks[4] = { 0, 200, 200, 200 };
// dword_4CD23C: how many birds a level has and how many ticks a bird takes of the counter
const int kBirdCount[4] = { 0, 1, 1, 2 };
// word_4CD234: the movements of the birds
const int kBirdMovements[4] = { 64, 65, 23, 0 };
// dbl_4CD290: the share of the push back after a hit that each step takes
const double kRecoilShare[8] = { 7.0 / 24.0, 5.0 / 24.0, 1.0 / 12.0, 1.0 / 12.0, 1.0 / 12.0, 1.0 / 12.0, 1.0 / 24.0, 1.0 / 24.0 };

// dword_4CD2D0: the steps of the plane while it flies into the view
const int kEntrySteps[132] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2, 3, 3, 3, 3, 3, 4, 4,
	4, 4, 4, 5, 5, 5, 5, 5, 6, 6, 6, 6, 6, 7, 7, 7, 7, 7, 8, 8,
	8, 8, 8, 9, 9, 9, 9, 9, 10, 10, 10, 10, 10, 11, 11, 11, 11, 11, 12, 12,
	12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
	12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12,
	12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 12, 0
};

// unk_4CD4E0: the pictures that the layers of the flight put out of the view
const int kLayerPictures[23] = { 29, 30, 31, 32, 33, 35, 34, 36, 37, 49, 50, 51, 52, 53, 60, 61, 63, 66, 69, 70, 71, 72, 73 };

// the obstacles that stand at the start and where (id, x, y)
const int kFlightObstacles[4][3] = { { 38, 0, 755 }, { 39, 50, 755 }, { 42, 170, 765 }, { 43, 220, 755 } };

FlightState &flight() {
	return flightState();
}

// Scene0106_startLoopSound1107 (411B30): the sound of the engine starts with the scene
void startLoopSound(Game &game) {
	FlightState &state = flight();

	if (state._loop)
		return;

	SoundList *list = game._sound.list(game._scene->_sceneId);

	if (!list)
		return;

	state._loop = list->byId(1107);

	if (state._loop && !state._loop->buffer()) {
		state._loop->load();

		// crash guard: the sound has a buffer after it is loaded
		if (state._loop->buffer()) {
			state._loop->buffer()->play(SoundBuffer::kPlayLooping);
			state._pitchBase = state._loop->buffer()->frequency();
		}
	}
}

// Scene0009_getPlaneAngle (415650): the angle of the plane in degrees
int planeAngle(Game &game) {
	AniObject *hero = game._hero;
	Movement *movement = hero->currMovement();

	// crash guard: the original takes the movement without a test
	if (!movement || static_cast<uint16>(movement->_id) != kMovementLevel)
		return 0;

	const uint16 rotation = static_cast<uint16>(hero->_encodedRotation);

	if (rotation & 0x8000)
		return (-static_cast<int>(rotation)) ^ 0x8000;

	if (rotation & 0x4000)
		return rotation ^ 0x4000;

	return 0;
}

}

// Scene0009_steerPlane (414B40): the plane flies at the angle, in degrees
void flightSteerPlane(Game &game, int angle) {
	FlightState &state = flight();
	AniObject *hero = game._hero;

	if (!hero->currMovement())
		return;

	// crash guard: the original takes the buffer of the sound without a test
	if (state._loop && state._loop->buffer())
		state._loop->buffer()->setFrequency(state._pitchBase + 150 * angle);

	int degrees = angle % 360;

	if (degrees < -35)
		degrees = -35;

	if (degrees > 35)
		degrees = 35;

	if (degrees >= 0)
		hero->_encodedRotation = degrees | 0x4000;
	else
		hero->_encodedRotation = (-degrees) | 0x8000;

	double speed;

	if (state._atTop)
		speed = 4.0;
	else
		speed = degrees * static_cast<double>(0.09f) + static_cast<double>(2 * state._speedBase);

	if (degrees > 0)
		speed = speed + static_cast<double>(degrees / 3);

	const double radians = degrees * kDegrees;
	const double cosine = cos(radians);
	const double sine = sin(radians);

	state._planeVx = roundAway(speed * cosine);

	const int rise = roundAway(speed * sine);

	state._planeVy = rise;
	state._goalY = -rise;
	state._goalX = -state._groundSpeed;

	int stepX = state._planeVx;

	if (!state._crashing) {
		stepX = g_ngi->_scrollSpeed;
		state._planeVx = stepX;
	}

	const double length = sqrt(static_cast<double>(state._driftY * state._driftY + state._driftX * state._driftX));

	state._driftX = -roundAway(length * cosine);
	state._driftY = -roundAway(sine * length);

	int stepY = rise;

	if (degrees && !state._crashing) {
		if (degrees <= 0)
			stepY = roundAway(-2.0 - (degrees - 7.0) * -0.14285714285714285) - g_ngi->_scrollSpeed;
		else
			stepY = (degrees + 18) / 6;

		state._planeVy = stepY;
	}

	Ani::setStepMove(hero, 0, 0, stepX, stepY);

	if (degrees <= 0)
		state._lean = degrees >= 0 ? 0 : -10;
	else
		state._lean = 10;
}

namespace {

// Scene0009_hitTest30 (4156A0): the box of the obstacle, scaled, meets the plane below the top
bool hitTest30(Game &game, AniObject *obstacle, AniObject *hero, float scale) {
	Common::Point size = Ani::currentSize(obstacle);

	size.x = roundAway(size.x * static_cast<double>(scale));
	size.y = roundAway(size.y * static_cast<double>(scale));

	Common::Rect obstacleRect(obstacle->pivotX(), obstacle->pivotY(), size.x + obstacle->pivotX(), size.y + obstacle->pivotY());

	obstacleRect.translate(size.x / -2, size.y / -2);

	const Common::Point heroSize = Ani::currentSize(hero);
	Common::Rect heroRect(hero->pivotX(), hero->pivotY(), heroSize.x + hero->pivotX(), heroSize.y + hero->pivotY());

	heroRect.translate(heroSize.x / -2, heroSize.y / -2);

	Movement *movement = game._hero->currMovement();

	if (movement && static_cast<uint16>(movement->_id) == kMovementDive)
		heroRect.top += heroSize.y / 3;
	else
		heroRect.top += heroSize.y / 5;

	heroRect.bottom += heroSize.y / -4;

	return intersectRect(obstacleRect, heroRect);
}

}

// Scene0106_flightVector (415CC0): the push back after a hit, along the angle of the plane
void flightVector(Game &game) {
	FlightState &state = flight();
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;

	state._recoilOn = true;
	state._pursuerRecoil = true;

	int angle = planeAngle(game);

	if (angle == 36)
		angle = 60;
	else if (angle == -36)
		angle = -60;

	const double tangent = tan(angle * kDegrees);
	double distance;

	if (state._planeVy >= 0) {
		const int x = hero->pivotX();

		if (state._planeVy <= 0)
			distance = x - view.left;
		else if ((hero->pivotY() - view.top) / tangent <= static_cast<double>(x - view.left))
			distance = (hero->pivotY() - view.top) / tangent;
		else
			distance = x - view.left;
	} else if ((hero->pivotY() - view.bottom) / tangent <= static_cast<double>(hero->pivotX() - view.left)) {
		distance = (hero->pivotY() - view.bottom) / tangent;
	} else {
		distance = hero->pivotX() - view.left;
	}

	if (distance <= 150.0) {
		if (distance < 0.0)
			distance = -distance;
	} else {
		distance = 150.0;
	}

	for (int i = 0; i < 8; i++)
		state._recoil[i][0] = static_cast<int>(static_cast<int64>(kRecoilShare[i] * distance));

	for (int i = 0; i < 8; i++)
		state._recoil[i][1] = roundAway(state._recoil[i][0] * tangent);

	state._recoilIndex = 0;
	state._pursuerRecoilTicks = 0;
}

namespace {

// Scene0106_spawnObstacle (414A10): an obstacle of the waiting ones goes far to the right
AniObject *spawnObstacle(Game &game) {
	FlightState &state = flight();
	int steps = randomNumber() % 2 + 1;

	// crash guard: the original takes an obstacle of an empty list
	if (state._pool.empty())
		return nullptr;

	uint index = 0;

	while (index + 1 < state._pool.size() && steps > 1) {
		index++;
		steps--;
	}

	AniObject *obstacle = state._pool[index];

	state._pool.remove_at(index);

	const int y = obstacle->pivotY();
	int x = randomNumber() % 300 + g_ngi->_sceneRect.right + 700;
	AniObject *last = state._lastObstacle;

	if (last) {
		const int lastX = last->pivotX();
		const int lastWidth = Ani::currentSize(last).x;

		if (x - lastX - lastWidth < 340 && x - lastX + Ani::currentSize(obstacle).x > 100)
			x = lastWidth + lastX + 340;
	}

	obstacle->setPos(x, y);
	state._lastObstacle = obstacle;

	return obstacle;
}

// Scene0009_spawnEnemy (415880): the bird blows up, a pickup falls out of one that carries it
void spawnEnemy(Game &game, AniObject *bird) {
	Scene *scene = game._scene;
	MessageQueue *explosion = copyQueue(scene, 2800, 1);
	AniObject *spark = new AniObject(scene->aniById(2798, 0));

	scene->enterAni(spark, true);
	spark->_shadowsOn = 0;
	setQueueObject(explosion, 2798, spark->_copyId);
	setCommandPos(explosion, 0, bird->pivotX(), bird->pivotY());
	runQueue(explosion);

	Movement *movement = bird->currMovement();
	bool carries;

	if (movement) {
		carries = static_cast<uint16>(movement->_id) == 959;
	} else {
		// crash guard: a bird that stands has a statics
		carries = bird->currStatics() && static_cast<uint16>(bird->currStatics()->_id) == 960;
	}

	if (carries) {
		AniObject *pickup = scene->aniById(kPickup, 0);

		if (pickup->_flags & 4) {
			pickup = new AniObject(pickup);
			scene->enterAni(pickup, true);
		}

		pickup->_shadowsOn = 0;

		MessageQueue *fall = copyQueue(scene, 2801, 1);

		setQueueObject(fall, kPickup, pickup->_copyId);
		setCommandPos(fall, 0, bird->pivotX(), bird->pivotY());
		setCommandNumber(fall, 1, kPickupNumber[level(game)]);

		// crash guard: the original takes the queue without a test
		if (fall && !pickup->_copyId)
			fall->removeCommand(4, true);

		runQueue(fall);
	}

	bird->setPos(bird->pivotX() - 1000, bird->pivotY());
}

// Scene0009_pickupCollision (415B50): the pickups are taken by the plane or drift
void pickupCollision(Game &game) {
	FlightState &state = flight();

	if (state._crashing || state._leaving)
		return;

	for (int i = 0; i < 10; i++) {
		AniObject *pickup = aniOf(game, kPickup, i);

		if (!pickup || !(pickup->_flags & 4))
			continue;

		if (Ani::pixelOverlap(pickup, game._hero)) {
			Ani::queueMessageQueue(pickup, nullptr);
			Ani::hide(pickup);

			if (pickup->_copyId)
				game._tempAnis.push_back(pickup);

			game._statusBar->placeIcon(0);
			sendGlobal(game, 0, 1502, 0, 0, 0);
		} else {
			pickup->setPos(state._driftX + pickup->pivotX(), pickup->pivotY());
		}
	}
}

// Scene0106_setupFlightLayers (415260): the lists, the layers and the variables of a flight
void setupFlightLayers(Game &game) {
	FlightState &state = flight();
	Scene *scene = game._scene;

	state._hit.clear();
	state._active.clear();
	state._pool.clear();
	state._lastObstacle = nullptr;

	for (int i = 0; i < 4; i++)
		Ani::setStaticsAt(aniOf(game, kFlightObstacles[i][0]), kFlightObstacles[i][1], kFlightObstacles[i][2], 866, 0);

	for (int i = 0; i < 2; i++) {
		state._active.push_back(aniOf(game, kFlightObstacles[i][0]));
		state._hit.push_back(aniOf(game, kFlightObstacles[i][0]));
	}

	for (int i = 2; i < 4; i++)
		state._pool.push_back(aniOf(game, kFlightObstacles[i][0]));

	AniObject *first = state._hit[0];
	AniObject *second = state._hit[1];

	first->setPos(first->pivotX() - 3500, first->pivotY());
	first->_z = 40;
	second->setPos(second->pivotX() - 5100, second->pivotY());
	second->_z = 40;

	for (uint i = 0; i < state._pool.size(); i++) {
		AniObject *obstacle = state._pool[i];

		obstacle->setPos(obstacle->pivotX() - 1000, obstacle->pivotY());
		obstacle->_z = 40;
	}

	for (int i = 0; i < 23; i++) {
		PictureObject *picture = scene->pictureById(kLayerPictures[i], 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(picture->pivotX() - 2000, picture->pivotY());
	}

	state._inputEnabled = true;
	state._collisions = true;
	state._loop = nullptr;
	state._frame = 0;
	state._atTop = false;
	state._canisterBird = false;
	state._canisterNext = false;
	state._crashing = false;
	state._birdPhase = 0;
	state._recoilOn = false;
	state._pursuerRecoil = false;
	state._recoilIndex = 0;
	state._pursuerRecoilTicks = 0;
	state._entered = false;
	state._leaving = false;
	state._atTopWait = 0;
	state._steerBias = 0;
	state._atBottom = false;
	state._steerKey = 0;
	state._mouseMoved = false;
	state._entryStep = 0;
	state._leaveY = 0;
	state._leaveX = 0;
	state._left = false;
	state._mouseX = 0;
	state._mouseY = 0;
}

// Scene0106_resetFlight (414F40): the plane starts again
void resetFlight(Game &game);

}

namespace {

// Scene0106_handleMessage_stage24 (411BC0): the message 130, the end of a part of the flight
void flightEnd(Game &game, Message *message) {
	FlightState &state = flight();
	Scene *scene = game._scene;
	AniObject *hero = game._hero;

	switch (message->_z) {
	case 0:
		game._exitCode = 4;
		game.sceneEnd();
		state._lean = 0;
		scene->_y = 0;
		break;

	case 2:
	case 3:
		if (static_cast<uint16>(hero->_id) == kPlane) {
			state._inputEnabled = false;
			state._collisions = false;
			state._recoilOn = false;
			state._pursuerRecoil = false;
			state._leaving = true;
			state._planeVy = 0;
			state._lean = 0;
			flightSteerPlane(game, 0);

			if (message->_z == 2) {
				sendGlobal(game, 0, 4740, 0, 0, 0);
				state._leaveX = -3;
			} else {
				sendGlobal(game, 0, 4741, 0, 0, 0);
				state._leaveY = -2;
				state._leaveX = -2;
			}
		}
		break;

	case 4:
		state._crashing = true;
		Ani::setStepMove(hero, 0, 0, 0, -state._verticalStep);
		scene->_y = -g_ngi->_sceneRect.top;
		state._lean = -8;
		scene->_x = 0;
		break;

	case 6:
		game._status = nullptr;
		game.renderStatusPanel(true);

		// crash guard: the original takes the buffer of the sound without a test
		if (state._loop && state._loop->buffer())
			state._loop->buffer()->stop();

		if (!game.playMovie("island9", false, true) && !game.playMovie("shipfo39", false, true)) {
			game.dropMenu();
			game._scene = game.sceneById(3242);
			game._scene->reset();

			AniObject *ani = game.sceneById(429)->aniById(593, 0);

			// crash guard: the original takes the animation without a test
			if (ani)
				game._scene->enterAni(ani, true);

			runQueue(copyQueue(game._scene, 3969, 0));
		}
		break;

	case 107:
		game._exitCode = 4;
		game.sceneEnd();
		break;

	default:
		break;
	}
}

// Scene0106_handleMessage_stage24 (411BC0): the message 2000, the plane shoots
void shoot(Game &game) {
	FlightState &state = flight();
	AniObject *hero = game._hero;
	AniObject *shot = aniOf(game, kShot);

	if (!state._inputEnabled || !state._entered || static_cast<uint16>(hero->_id) != kPlane || !state._mouseY || !state._mouseX)
		return;

	// crash guard: the original takes the shot without a test
	if (!shot || (shot->_flags & 4) || state._crashing || state._leaving)
		return;

	const int x = hero->pivotX();
	const int y = hero->pivotY();
	const int angle = planeAngle(game);
	const double radians = angle * kDegrees;
	const double cosine = cos(radians);
	const double sine = sin(radians);

	Ani::setStaticsAt(shot, static_cast<int>(static_cast<int64>(x - cosine * -80.0)), static_cast<int>(static_cast<int64>(y - sine * -80.0)), 866, 0);
	Ani::update(shot);
	postMessage(game, 0, 1514, 0, 0, 0);
	Ani::startAnimEx(shot, 866, 0);
	Ani::setStepMove(shot, 0, 0, static_cast<int>(static_cast<int64>(cosine * 30.0)), static_cast<int>(static_cast<int64>(sine * 30.0)));

	if (angle >= 0)
		shot->_encodedRotation = angle | 0x4000;
	else
		shot->_encodedRotation = -angle | 0x8000;

	game._statusBar->stepIcon(1, 0);
}

// Scene0106_handleMessage_stage24 (411BC0): the message 1006, the mouse moves
void mouseMoved(Game &game, Message *message) {
	FlightState &state = flight();

	if (!state._entered)
		return;

	if (message->_y >= state._mouseY) {
		if (state._mouseMoved && message->_y > state._mouseY)
			state._steerBias = 1;
	} else {
		state._steerBias = -1;
		state._mouseMoved = true;
	}

	state._mouseX = message->_x;
	state._mouseY = message->_y;
}

// Scene0106_handleMessage_stage24 (411BC0): the message 1012 of a bird, the next movement
void birdMovementEnd(Game &game, AniObject *bird) {
	FlightState &state = flight();

	if (state._canisterNext && staticsIdOf(bird) == 960) {
		Ani::startAnim(bird, 959, 0);
		return;
	}

	// crash guard: the table has four entries
	Ani::startAnim(bird, state._birdPhase < 4 ? kBirdMovements[state._birdPhase] : 0, 0);

	if (--state._distance[0] <= 0) {
		state._distance[0] = 15 * kBirdCount[level(game)];
		state._birdPhase++;

		if (state._birdPhase == 2)
			state._birdPhase = 1;
	}
}

// Scene0106_handleMessage_stage24 (411BC0): the message 1012
void flightMovementEnd(Game &game, Message *message) {
	FlightState &state = flight();
	const int id = static_cast<uint16>(message->_parentId);
	AniObject *ani = aniOf(game, id, message->_param);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (id == kBird) {
		birdMovementEnd(game, ani);
	} else if (id == kPlane) {
		if (message->_z == 1037)
			Ani::startAnimEx(ani, kMovementLevel, 0);
	} else if (id == kPursuer) {
		if (message->_z == 116) {
			state._driftX = 0;
			state._birdsFall = true;
			state._driftY = -10;

			// crash guard: the original takes the first bird without a test
			if (!state._birds.empty())
				state._birds[0]->setPos(g_ngi->_sceneRect.left + 300, g_ngi->_sceneRect.bottom - 100);

			state._birdPhase = 2;
		} else if (message->_z == 2856) {
			Ani::startAnimEx(ani, 23, 0);
			game._hero = ani;

			if (state._loop)
				state._loop->setAniId(kPursuer);

			state._topMargin = 150;
			state._crashing = false;
			g_ngi->_scrollSpeed = 4;
			state._collisions = true;

			// crash guard: the original takes the timer without a test
			if (state._crashTimer)
				state._crashTimer->startAt(-1);
		}
	}
}

// Scene0106_handleMessage_stage24 (411BC0): the message 2102, the birds come in
void flightBirds(Game &game, Message *message) {
	FlightState &state = flight();
	Scene *scene = game._scene;

	if (static_cast<uint16>(message->_parentId) != kBird || state._crashing)
		return;

	const int count = kBirdCount[level(game)];

	state._distance[0] = 15 * count;

	int x = 0;
	int y = 30;

	for (int i = 0; i < count; i++) {
		AniObject *bird = scene->aniById(kBird, i + 1);

		if (!bird) {
			bird = new AniObject(scene->aniById(kBird, 0));
			scene->enterAni(bird, true);
			bird->_shadowsOn = 0;
		}

		bird->_z = 10;
		Ani::setStaticsAt(bird, x + g_ngi->_sceneRect.right, y, 64, 0);
		Ani::update(bird);
		Ani::startAnim(bird, 64, 0);

		for (int n = randomNumber() % 4; n > 0; n--)
			Ani::update(bird);

		state._birds.push_back(bird);
		x += 370;
		y += 200;
	}
}

// Scene0106_handleMessage_stage24 (411BC0): the message 2004, the flight starts or starts again
void flightCommand(Game &game, Message *message) {
	FlightState &state = flight();

	if (message->_z == 7) {
		resetFlight(game);
		return;
	}

	if (message->_z != 1)
		return;

	AniObject *hero = game._hero;

	g_ngi->_scrollSpeed = 1;
	state._running = true;
	Ani::startAnim(hero, 1037, 0);
	Ani::setStepMove(hero, 0, 0, state._planeVx, state._planeVy);
	flightSteerPlane(game, -9);
	state._planeVx = g_ngi->_scrollSpeed;
	state._planeVy = 0;
	Ani::setStepMove(hero, 0, 0, 0, 0);
	state._lean = 0;
	state._scrollX = 20;
	state._pursuer = aniOf(game, kPursuer);

	// crash guard: the original takes the animation without a test
	if (!state._pursuer)
		return;

	state._pursuer->_initialCounter = 1;
	Ani::startAnimEx(state._pursuer, 109, 0);
	Ani::setStepMove(state._pursuer, 0, 0, 2, 0);
}

}

namespace {

// Scene0106_handleMessage_stage24 (411BC0), 1008: the ground and the obstacles move with the plane
void moveGround(Game &game) {
	FlightState &state = flight();
	const int step = state._groundSpeed + g_ngi->_scrollSpeed;
	PictureObject *ground = game._scene->pictureById(28, 0);

	// crash guard: the original takes the picture without a test
	if (ground)
		ground->setPos(ground->pivotX() - step, ground->pivotY());

	for (uint i = 0; i < state._active.size(); i++)
		state._active[i]->setPos(state._active[i]->pivotX() - step, state._active[i]->pivotY());

	AniObject *ani = aniOf(game, 2851);

	// crash guard: the original takes the animation without a test
	if (ani && (ani->_flags & 4) && !(ani->_flags & 1))
		ani->setPos(ani->pivotX() - step, ani->pivotY());
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the birds fall with the crash; the test of y
// against the right edge is the one of the original
void fallBirds(Game &game) {
	FlightState &state = flight();
	const Common::Rect &view = g_ngi->_sceneRect;

	for (uint i = 0; i < state._birds.size(); i++) {
		AniObject *bird = state._birds[i];

		if (bird->currMovement() && movementIdOf(bird) != 23)
			Ani::startAnim(bird, 23, 0);

		bird->setPos(state._driftX + bird->pivotX(), state._driftY + bird->pivotY());

		const int y = bird->pivotY();

		if (bird->pivotX() < view.left - 100 || y > view.right + 100 || y < view.top - 100 || y > view.bottom + 120)
			bird->setPos(randomNumber() % 600 + view.left + 100, view.bottom + 100);
	}
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the shot flies on with the view
void moveShot(Game &game) {
	AniObject *shot = aniOf(game, kShot);
	const Common::Rect &view = g_ngi->_sceneRect;

	if (shot && (shot->_flags & 4)) {
		const int scrollY = static_cast<int>(game._scene->_y);

		if (scrollY > 0)
			shot->setPos(shot->pivotX(), shot->pivotY() + g_ngi->_scrollSpeed);
		else if (scrollY < 0)
			shot->setPos(shot->pivotX(), shot->pivotY() - g_ngi->_scrollSpeed);

		if (shot->pivotX() > view.right + 20 || shot->pivotY() > view.bottom + 20 || shot->pivotY() < view.top - 20) {
			Ani::hide(shot);
			Ani::stopAnimPlain(shot);
		}
	}

	game._statusBar->tick(0);
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: a passed obstacle goes far to the right
void recycleObstacles(Game &game) {
	FlightState &state = flight();

	if (!state._mouseMoved)
		return;

	for (uint i = 0; i < state._active.size();) {
		AniObject *obstacle = state._active[i];

		if (obstacle->pivotX() >= g_ngi->_sceneRect.left - state._distance[level(game)]) {
			i++;
			continue;
		}

		AniObject *fresh = spawnObstacle(game);

		// crash guard: the original takes the obstacle of an empty list
		if (!fresh) {
			i++;
			continue;
		}

		state._active.remove_at(i);
		state._active.push_back(fresh);
		state._pool.push_back(obstacle);

		if (!contains(state._hit, fresh))
			state._hit.insert_at(0, fresh);
	}
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the animation in front lands the plane
void landPlane(Game &game) {
	FlightState &state = flight();
	AniObject *hero = game._hero;
	AniObject *pursuer = state._pursuer;

	// crash guard: the original takes the animation without a test
	if (!pursuer)
		return;

	const Common::Point anchor = anchorOf(pursuer);
	const int dx = anchor.x + pursuer->pivotX() - hero->pivotX() - 50;
	const int dy = anchor.y + pursuer->pivotY() - hero->pivotY() - 380;

	if (ABS(dx) >= 50 || planeAngle(game) >= 17 || dy >= 100)
		return;

	flightSteerPlane(game, 0);
	state._crashing = true;
	Ani::moveToStaticWait(pursuer, 111);

	AniObject *carried = aniOf(game, 2851);

	// crash guard: the original takes the animation without a test
	if (!carried)
		return;

	carried->_initialCounter = 1;
	Ani::setStaticsAt(carried, pursuer->pivotX(), pursuer->pivotY() + 50, 109, 0);
	carried->_z = 18;
	Ani::startAnimEx(carried, 109, 0);
	Ani::setStepMove(carried, 0, 0, -2, 0);
	Ani::startAnim(pursuer, 2856, 0);
	pursuer->_shadowsOn = 0;
	pursuer->_z = 19;
	state._collisions = false;
	state._lean = 800 - g_ngi->_sceneRect.bottom;
	state._fall = dy / 15;
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the shot and the plane meet the birds
bool hitBirds(Game &game) {
	FlightState &state = flight();
	AniObject *hero = game._hero;
	AniObject *shot = aniOf(game, kShot);

	pickupCollision(game);

	if (static_cast<uint16>(game._hero->_id) != kPlane)
		return false;

	for (uint i = 0; i < state._birds.size(); i++) {
		AniObject *bird = state._birds[i];

		if (!bird->currMovement())
			continue;

		if (shot && shot->currMovement() && Ani::pixelOverlap(shot, bird)) {
			Ani::stopAnimPlain(shot);
			Ani::hide(shot);
			spawnEnemy(game, bird);
		} else if (hitTest30(game, bird, hero, 0.3f)) {
			if (game._statusBar->stepIcon(kHitCost[level(game)], 0))
				return true;

			flightVector(game);
			spawnEnemy(game, bird);
			break;
		}
	}

	return false;
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the plane meets the obstacles, the push back ends
bool hitObstacles(Game &game) {
	FlightState &state = flight();
	AniObject *hero = game._hero;
	const bool plane = static_cast<uint16>(hero->_id) == kPlane;

	for (uint i = 0; i < state._hit.size(); i++) {
		AniObject *obstacle = state._hit[i];

		if (!(plane ? hitTest30(game, obstacle, hero, 0.9f) : Ani::pixelOverlap(obstacle, hero)))
			continue;

		if (game._statusBar->stepIcon(kHitCost[level(game)], 0))
			return true;

		if (plane)
			flightVector(game);

		Ani::startAnim(obstacle, 866, 0);
		state._hit.remove_at(i);
		break;
	}

	if (state._recoilOn) {
		if (state._recoilIndex >= 8) {
			state._planeVx = g_ngi->_scrollSpeed;
			Ani::setStepMove(hero, 0, 0, g_ngi->_scrollSpeed, state._planeVy);
			state._recoilOn = false;
		}
	} else if (state._pursuerRecoil && state._pursuerRecoilTicks > 12) {
		state._pursuerRecoil = false;

		// crash guard: the original takes the animation without a test
		if (state._pursuer)
			Ani::setStepMove(state._pursuer, 0, 0, 2, 0);
	}

	return false;
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the view and the steering of the plane
void steerFlight(Game &game) {
	FlightState &state = flight();
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;

	if (static_cast<uint16>(hero->_id) != kPlane) {
		if (state._steerBias == -1) {
			hero->setPos(hero->pivotX(), hero->pivotY() - state._verticalStep);
			state._lean = -20;
		} else if (state._steerBias == 1) {
			hero->setPos(hero->pivotX(), hero->pivotY() + state._verticalStep);
			state._lean = 20;
		}

		return;
	}

	const int angle = planeAngle(game);

	if (angle <= 0 || hero->pivotY() <= view.top + 150) {
		if (hero->pivotY() < view.bottom - 110) {
			if (angle < -15)
				view.translate(0, -2);
			else if (angle < 0)
				view.translate(0, -1);
		}
	} else if (angle <= 15) {
		view.translate(0, 2);
	} else {
		view.translate(0, 4);
	}

	if (state._atTop) {
		if (state._atTopWait) {
			state._atTopWait--;
			return;
		}

		state._atTopWait = 1;
	}

	int bias;

	if (state._atBottom && angle <= -6) {
		bias = 0;
		state._atBottom = false;
		state._steerBias = 0;
	} else {
		bias = state._steerBias;
	}

	if (hero->pivotY() >= 110) {
		if (hero->pivotY() > 650 && angle > 0) {
			state._atBottom = true;
			bias = -1;
			state._steerBias = -1;
			state._mouseY -= 10;
		}
	} else {
		bias = 1;
		state._atTop = true;
		state._steerBias = 1;
	}

	if (bias > 0) {
		flightSteerPlane(game, angle + 1);
	} else if (bias < 0) {
		int next;

		if (angle <= 0) {
			next = angle - 1;
		} else {
			double share = (static_cast<double>(ABS(state._driftY)) + static_cast<double>(ABS(state._driftX))
				+ static_cast<double>(ABS(state._planeVy)) - 17.0) * 0.125;

			if (share < 1.0)
				share = 1.0;

			if (share > 4.0)
				share = 4.0;

			if (share <= static_cast<double>(angle))
				next = static_cast<int>(static_cast<int64>(angle - share));
			else
				next = 0;
		}

		flightSteerPlane(game, next);
	}

	if (angle > 0)
		state._atTop = false;
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the plane in the view, hits, steering, obstacles
void flyPlane(Game &game) {
	FlightState &state = flight();
	AniObject *hero = game._hero;

	landPlane(game);

	if (!state._crashing) {
		if (state._collisions && (hero->pivotX() >= g_ngi->_sceneRect.left || state._recoilOn)) {
			// a hit that empties the tank leaves the rest of the checks out
			if (!hitBirds(game))
				hitObstacles(game);
		}

		steerFlight(game);
	}

	recycleObstacles(game);
}

}

namespace {

// Scene0106_handleMessage_stage24 (411BC0), 1008: the plane flies in and stays in the view
void limitPlane(Game &game) {
	FlightState &state = flight();
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	int x = hero->pivotX();
	int y = hero->pivotY();

	if (!state._entered) {
		if (static_cast<uint16>(hero->_id) == kPlane) {
			if (x > 400) {
				state._mouseY = 1800;
				state._entered = true;
			} else {
				// crash guard: the table has 132 steps
				x += state._entryStep < 132 ? kEntrySteps[state._entryStep] : 0;
				state._entryStep++;
				hero->setPos(x, y);
			}
		}
	} else if (!state._pursuerRecoil && !state._leaving) {
		const int limit = view.bottom - kBottomMargin;

		if (y > limit) {
			y -= 8;

			if (y <= limit)
				y = limit;

			hero->setPos(x, y);
		} else if (!state._crashing) {
			const int top = view.top + state._topMargin;

			if (y < top) {
				y += 6;

				if (y >= top)
					y = top;

				hero->setPos(x, y);
			}
		}
	}

	if (x < view.left - 20 && !state._crashing && !state._leaving) {
		x = view.left - 20;
		hero->setPos(x, y);
	}

	if (y <= view.bottom || state._leaving || !state._entered) {
		if (y < view.top && !state._crashing && !state._leaving) {
			y = view.top;
			hero->setPos(x, y);
		}
	} else {
		y = view.bottom;
		hero->setPos(x, y);
	}

	hero = game._hero;

	if (static_cast<uint16>(hero->_id) != kPursuer)
		return;

	if (state._crashing && y < 170) {
		Ani::stopAnimPlain(hero);

		MessageQueue *queue = copyQueue(game._scene, 3967, 0);

		setCommandPos(queue, 0, hero->pivotX() + 80, hero->pivotY() - 110);
		queueOn(hero, queue);
		state._running = false;
	} else if (y > 620) {
		hero->setPos(x, 620);
	}
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: a bird that left the view comes back
void returnBird(Game &game, AniObject *bird) {
	FlightState &state = flight();
	AniObject *hero = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	int stepX = state._planeVx - state._driftX;
	int stepY = state._planeVy - state._driftY;
	const int spanX = view.right - hero->pivotX() + 100;
	const int spanY = stepY <= 0 ? view.top - hero->pivotY() - 100 : view.bottom - hero->pivotY() + 100;
	int times;

	if (stepY) {
		if (stepX) {
			const int byX = spanX / stepX;
			const int byY = spanY / stepY;

			times = byX < byY ? byX + 1 : byY + 1;
		} else {
			times = spanY / stepY + 1;
		}
	} else if (stepX) {
		times = spanX / stepX + 1;
	} else {
		times = 0;
	}

	stepX *= times;
	stepY *= times;

	int newX = hero->pivotX() + stepX;
	int newY = hero->pivotY() + stepY;

	if (newX < view.left + 300)
		newX = view.left + 300;

	if (newY > 550) {
		newY = 550;
		newX = view.right + 200;
	}

	for (uint i = 0; i < state._birds.size(); i++) {
		AniObject *other = state._birds[i];

		if (other == bird)
			continue;

		const int otherY = other->pivotY();

		if (ABS(otherY - newY) + ABS(other->pivotX() - newX) < 200) {
			if (newX <= view.right)
				newX += 150;
			else if (otherY >= 240)
				newY = otherY - 240;
			else
				newY = otherY + 240;
		}
	}

	bird->setPos(newX, newY);

	if (randomNumber() % 3 || state._canisterBird || state._crashing) {
		// crash guard: the original takes the movement without a test
		if (bird->currMovement() && movementIdOf(bird) == 959) {
			state._canisterNext = false;
			Ani::stopAnim(bird);
			state._canisterBird = false;
		}
	} else {
		state._canisterBird = true;
		state._canisterNext = true;
		Ani::startAnim(bird, 959, 0);
	}
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the birds drift with the view and come back
void moveBirds(Game &game) {
	FlightState &state = flight();
	const Common::Rect &view = g_ngi->_sceneRect;

	for (uint i = 0; i < state._birds.size(); i++) {
		AniObject *bird = state._birds[i];

		bird->setPos(state._driftX + bird->pivotX(), state._driftY + bird->pivotY());

		const int y = bird->pivotY();

		if (bird->pivotX() >= view.left - 100 && y >= view.top - 100 && y <= view.bottom + 100)
			continue;

		if (!state._crashing && !state._leaving && static_cast<uint16>(game._hero->_id) == kPlane)
			returnBird(game, bird);
		else
			bird->setPos(-1000, -1000);
	}
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the drift goes to its goal
void easeDrift(Game &game) {
	FlightState &state = flight();

	if (state._leaving || state._crashing
		|| ((state._pursuerRecoil || state._frame % 3) && state._frame % 6)
		|| (state._driftX == state._goalX && state._driftY == state._goalY)
		|| state._recoilOn)
		return;

	if (state._driftX > state._goalX)
		state._driftX--;
	else if (state._driftX < state._goalX)
		state._driftX++;

	if (state._driftY > state._goalY)
		state._driftY--;
	else if (state._driftY < state._goalY)
		state._driftY++;

	if (state._planeVy < 0) {
		const double value = -1.0 - sqrt(static_cast<double>(state._driftY * state._driftY + state._driftX * state._driftX))
			* static_cast<double>(0.05f);

		state._planeVy = roundAway(value);

		if (g_ngi->_sceneRect.top > 0)
			state._planeVy -= g_ngi->_scrollSpeed;

		Ani::setStepMove(game._hero, 0, 0, state._planeVx, state._planeVy);
	}
}

// Scene0106_handleMessage_stage24 (411BC0), 1008: the end of the tick, the bar and the marker
void endTick(Game &game) {
	FlightState &state = flight();
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *pursuer = state._pursuer;

	state._frame++;

	// crash guard: the original takes the animation without a test
	if (!pursuer)
		return;

	if (!state._recoilOn && !state._pursuerRecoil) {
		if (pursuer->pivotX() > view.left + 240)
			pursuer->setPos(pursuer->pivotX() - 1, pursuer->pivotY());
	}

	if (view.top > 436)
		view.translate(0, 436 - view.top);
	else if (view.top < 2)
		view.translate(0, 2 - view.top);

	AniObject *hero = game._hero;

	game._statusBar->setMarker(hero->pivotX() / 10 + 400, 0);

	const Common::Point anchor = anchorOf(pursuer);

	if (game._statusBar->setMarker((anchor.x + pursuer->pivotX()) / 10 + 400, 1) && !state._leaving)
		postMessage(game, 0, 130, 0, 0, 3);

	if (state._leaving) {
		if (pursuer->pivotX() < view.right + 200)
			pursuer->setPos(pursuer->pivotX() + 10, pursuer->pivotY());

		hero->setPos(state._leaveX + hero->pivotX(), state._leaveY + hero->pivotY());

		if (state._leaveX >= 0 || hero->pivotX() >= view.left - 150) {
			if (!state._left && state._leaveY < 0 && hero->pivotY() < view.top - 100) {
				queueOn(aniOf(game, kPursuer), copyQueue(game._scene, 4751, 0));
				state._left = true;
				g_ngi->_scrollSpeed = 1;
			}
		} else {
			resetFlight(game);
		}
	} else if (state._crashing && static_cast<uint16>(hero->_id) == kPlane) {
		hero->setPos(hero->pivotX(), state._fall + hero->pivotY());
	}
}

}

namespace {

// Scene0106_handleMessage_stage24 (411BC0): the message 1008
void flightTick(Game &game) {
	FlightState &state = flight();
	Scene *scene = game._scene;
	Common::Rect &view = g_ngi->_sceneRect;

	if (state._mouseY == 1800 && !state._mouseMoved)
		postMessage(game, 0, 1006, 400, 400, 0);

	if (!state._left && (state._entered || (!state._running && !state._crashing)) && scene->_sceneId == 106)
		moveGround(game);

	if (!state._running) {
		if (state._crashing && state._birdsFall)
			fallBirds(game);

		return;
	}

	game.setCursor(game._statusBar->_inventory->cursor());
	startLoopSound(game);
	game.clearTempList();

	if (!state._crashing && !state._leaving)
		moveShot(game);

	AniObject *hero = game._hero;

	if (!state._recoilOn && !state._crashing && state._entered && hero->pivotX() < view.left + 300)
		hero->setPos(hero->pivotX() + g_ngi->_scrollSpeed, hero->pivotY());

	if (state._recoilOn) {
		// the push back has eight steps; the ninth is the speed of the view that follows the table
		const int index = state._recoilIndex;
		const int dx = index < 8 ? state._recoil[index][0] : (index == 8 ? state._scrollX : 0);
		const int dy = index < 8 ? state._recoil[index][1] : (index == 8 ? state._lean : 0);

		hero->setPos(hero->pivotX() - dx, hero->pivotY() - dy);

		if (state._driftX < 0)
			state._driftX += 3;

		if (state._planeVy > 0 && state._driftY < -2)
			state._driftY += 3;
		else if (state._planeVy < 0 && state._driftY > 2)
			state._driftY -= 3;

		state._recoilIndex++;
	}

	if (state._pursuerRecoil)
		state._pursuerRecoilTicks++;

	if (state._entered && !state._crashing) {
		scene->_x = state._scrollX;
		scene->_y = state._lean;

		if (!state._leaving)
			flyPlane(game);
	}

	if (!state._crashing && state._entered && !state._leaving && state._steerKey && static_cast<uint16>(game._hero->_id) == kPlane) {
		const int angle = planeAngle(game);

		flightSteerPlane(game, state._steerKey == 1 ? angle - 1 : angle + 1);
	}

	limitPlane(game);
	moveBirds(game);
	easeDrift(game);
	endTick(game);
}

// Scene0106_handleMessage_stage24 (411BC0)
void flightHandler(Game &game, Message *message) {
	FlightState &state = flight();

	if (message->_cmd != 1875)
		Game::globalHandler(game, message);

	const bool taken = game._statusBar->_inventory->handleMessage(message);

	switch (message->_cmd) {
	case 130:
		flightEnd(game, message);
		break;

	case 284: {
		AniObject *ani = aniOf(game, 2851);

		Ani::hide(game._hero);

		// crash guard: the original takes the animations without a test
		if (ani)
			Ani::setStepMove(ani, 0, 0, -28, 0);

		if (state._pursuer)
			Ani::setStepMove(state._pursuer, 0, 0, 4 * g_ngi->_scrollSpeed, -2);
		break;
	}

	case 285: {
		const int id = static_cast<uint16>(message->_parentId);
		AniObject *ani = aniOf(game, 2851);

		// crash guard: the original takes the animation without a test
		if (id == 2851) {
			if (ani)
				Ani::startAnimEx(ani, 1182, 0);
		} else if (id == 3953) {
			if (ani) {
				Ani::stopAnimPlain(ani);
				Ani::queueMessageQueue(ani, copyQueue(game._scene, 3963, 0));
			}
		} else {
			state._speedBase = 2;
		}
		break;
	}

	case 1001:
		if (!taken) {
			if (heldItemId(game))
				game._statusBar->_inventory->dropHeld(false);

			// Hook_returnZero (45B630) answers no
			if (state._inputEnabled)
				postMessage(game, 0, 2000);
		}
		break;

	case 1002:
		if (state._planeVy <= 0)
			Ani::setStepMove(game._hero, 0, 0, state._planeVx, state._planeVy - 3);
		break;

	case 1003:
		if (state._planeVy >= 0)
			Ani::setStepMove(game._hero, 0, 0, state._planeVx, state._planeVy + 3);
		break;

	case 1004:
		state._steerKey = 1;
		break;

	case 1005:
		state._steerKey = -1;
		break;

	case 1006:
		mouseMoved(game, message);
		break;

	case 1008:
		flightTick(game);
		break;

	case 1012:
		flightMovementEnd(game, message);
		break;

	case 2000:
		if (!static_cast<uint16>(message->_parentId))
			shoot(game);
		break;

	case 2004:
		flightCommand(game, message);
		break;

	case 2021:
		if (message->_param) {
			AniObject *ani = aniOf(game, static_cast<uint16>(message->_parentId), message->_param);

			// crash guard: the original takes the animation without a test
			if (ani)
				game._tempAnis.push_back(ani);
		}
		break;

	case 2100:
		state._inputEnabled = message->_z != 0;
		break;

	case 2102:
		flightBirds(game, message);
		break;

	case 3012:
	case 3013:
		Ani::setStepMove(game._hero, 0, 0, state._planeVx, state._planeVy);
		break;

	case 3014:
	case 3015:
		state._steerKey = 0;
		break;

	default:
		break;
	}
}

// Scene0106_resetFlight (414F40): the plane starts again from the left
void resetFlight(Game &game) {
	FlightState &state = flight();
	Sound *music = game._sound._music;

	game._sound._music = nullptr;
	game.fadePalette(0, 256, -1, false);
	game.dropMenu();
	game._scene->reset();
	setupFlightLayers(game);

	AniObject *hero = game._hero;

	hero->_z = 30;
	Ani::setStaticsAt(hero, 100, 740, 1037, 0);
	g_ngi->_sceneRect.translate(0, 440);
	Ani::update(hero);
	state._planeVy = 0;
	state._planeVx = g_ngi->_scrollSpeed;
	state._driftY = 0;
	state._goalY = 0;
	state._driftX = g_ngi->_scrollSpeed - 2 * state._speedBase;
	state._goalX = state._driftX;
	state._birds.clear();
	Ani::startAnim(hero, 1037, 0);
	Ani::setStepMove(hero, 0, 0, state._planeVx, state._planeVy);
	flightSteerPlane(game, -9);
	state._planeVy = 0;
	state._planeVx = g_ngi->_scrollSpeed;
	Ani::setStepMove(hero, 0, 0, g_ngi->_scrollSpeed, 0);
	state._lean = 0;
	postMessage(game, 0, 2004, 0, 0, 1);

	// crash guard: the original takes the animation without a test
	if (state._pursuer) {
		Ani::setStaticsAt(state._pursuer, 2000, 740, 109, 0);
		state._pursuer->_z = 20;
		Ani::startAnimEx(state._pursuer, 109, 0);
		Ani::setStepMove(state._pursuer, 0, 0, 2, 0);
	}

	state._birdTimer->startAt(-1);

	for (int i = 0; i < kFlightIcons[level(game)]; i++)
		game._statusBar->placeIcon(0);

	game._statusBar->setMarker(400, 0);
	game.renderStatusPanel(false);
	state._birdTimer->start();
	game.setScenePalette(game._scene, true, true);
	game._sound._music = music;
}

}

// Scene0106_init_stage24 (415FF0)
void flightInit(Game &game) {
	FlightState &state = flight();
	Common::File file;
	Common::String line;

	// the speeds are in lion.000, a line each
	if (file.open(Common::Path("lion.000"))) {
		if (Barmalei::readLine(file, line))
			state._groundSpeed = -atoi(line.c_str());

		// the second line is read and not used
		Barmalei::readLine(file, line);
		Barmalei::readLine(file, line);

		if (Barmalei::readLine(file, line))
			state._verticalStep = atoi(line.c_str());
	}

	Scene *scene = game._scene;

	scene->reset();
	setupFlightLayers(game);

	for (int i = 0; i < 4; i++)
		aniOf(game, kFlightObstacles[i][0])->_shadowsOn = 0;

	g_ngi->_scrollSpeed = 1;
	state._birds.clear();
	game._handler = flightHandler;
	setObjectFlags(scene->_pictureObjects[0], true, true);

	AniObject *hero = aniOf(game, kPlane);

	game._hero = hero;
	hero->_shadowsOn = 0;
	state._pursuer = nullptr;
	state._planeVx = g_ngi->_scrollSpeed;
	state._speedBase = 8;
	state._planeVy = 0;
	state._driftX = g_ngi->_scrollSpeed - 16;
	state._driftY = 0;
	state._goalX = g_ngi->_scrollSpeed - 16;
	state._goalY = 0;
	aniOf(game, kShot)->_shadowsOn = 0;

	state._birdTimer = game.addTimedCommand(new Message(kBird, 2102, 0, 0, 0, 1, 0, 0, 0), 230, 1008, true, 0);
	state._birdTimer->startAt(-1);
	state._crashTimer = game.addTimedCommand(new Message(0, 130, 0, 0, 4, 1, 0, 0, 0), 500, 1008, true, 0);
	game.addTimedCommand(new Message(0, 130, 0, 0, 5, 1, 0, 0, 0), 100, 1008, true, 0);

	SoundList *list = game._sound.list(scene->_sceneId);

	if (list) {
		// crash guard: the original takes the sounds without a test
		if (Sound *sound = list->byId(1107))
			sound->setAniId(kPlane);

		if (Sound *sound = list->byId(1519))
			sound->setAniId(kPickup);
	}

	game._statusBar->setup(969, kFlightIcons[level(game)], kFlightTicks[level(game)], 968, 1035, 2850, 2827, 0, 0);
	game._statusBar->_inventory->hideAll();
	state._inputEnabled = true;

	if (list)
		game._sound._music = list->byId(1492);

	// crash guard: the original takes the picture without a test
	if (PictureObject *ground = scene->pictureById(28, 0)) {
		setObjectFlags(ground, true, false);
		setObjectFlags2(ground, true, false);
	}

	aniOf(game, 3953)->_initialCounter = 1;
	aniOf(game, 2851)->_initialCounter = 1;
	game.showCursor(false);
	state._running = false;
	state._topMargin = 100;
	state._birdsFall = false;
	game._entryQueue = copyQueue(scene, 2803, 0);
	runQueue(game._entryQueue ? new MessageQueue(game._entryQueue, 0, 0) : nullptr);
	scene->update(0);
	scene->update(0);
	state._leaveY = 0;
	state._leaveX = 0;
	state._left = false;
}

FlightState &flightState() {
	static FlightState state;

	return state;
}


void registerScene0106(Game &game) {
	game.registerStage(kStageSavanna, savannaInit);
	game.registerStage(kStageFlight, flightInit);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
