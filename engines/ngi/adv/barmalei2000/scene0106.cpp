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

void registerScene0106(Game &game) {
	game.registerStage(kStageSavanna, savannaInit);
}

} // End of namespace Barmalei2000

} // End of namespace NGI
