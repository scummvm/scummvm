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
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scenes.h"
#include "ngi/adv/newbarmalei/scenetools.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

namespace {

enum {
	kStageSavanna = 2
};

// dword_4CE764, dword_4CE774: the hearts of the bar and the time of one by the difficulty
const int kHearts[4] = {0, 7, 4, 2};
const int kHeartTicks[4] = {0, 40, 40, 40};
// dword_4E0DEC, dword_4E0DFC: when an obstacle is taken again, the chance of the clone
const int kRecycleDistance[4] = {0, 600, 400, 250};
const int kCloneChance[4] = {0, 2, 3, 5};
// dword_4CE788, word_4CE798, dword_4E0E18: where the parrot speaks, what it says, the commands
const int kThresholds[4] = {465, 500, 550, 625};
const int kThresholdSpeech[4] = {1313, 1314, 1315, 1316};
const int kThresholdCopies[4] = {0, 1, 1, 1};
// word_4CE7A0: what the parrot says when the boy is hit
const int kHitSpeech[4] = {1341, 1343, 1344, 1345};

// the ids of the pictures of the far rows (4E7D38) and of the near rows (4E7DB0)
const int kFarPictures[9] = {29, 30, 35, 31, 36, 32, 37, 33, 34};
const int kFarPlaces[9] = {0, 800, 1600, 2400, 3200, 4000, 5000, 5800, 6600};
const int kNearPictures[14] = {49, 50, 51, 52, 53, 60, 61, 63, 66, 69, 70, 71, 72, 73};

// the obstacles that stand at the start and where (id, x, y)
const int kObstacles[7][3] = {
	{38, 0, 315}, {39, 50, 315}, {42, 170, 325}, {43, 220, 315}, {44, 300, 348}, {48, 390, 345}, {82, 450, 315}
};

// a short list of objects as the lists of the scene keep them
template<class T, int N>
class ObjectList {
public:
	void clear() { _count = 0; }
	int size() const { return _count; }
	T *at(int index) const { return _items[index]; }

	void addTail(T *item) {
		// crash guard: the list of the original grows without a limit
		if (_count < N)
			_items[_count++] = item;
	}

	void addHead(T *item) {
		// crash guard: the list of the original grows without a limit
		if (_count >= N)
			return;

		for (int i = _count; i > 0; i--)
			_items[i] = _items[i - 1];

		_items[0] = item;
		_count++;
	}

	void removeAt(int index) {
		for (int i = index; i < _count - 1; i++)
			_items[i] = _items[i + 1];

		_count--;
	}

	bool contains(const T *item) const {
		for (int i = 0; i < _count; i++) {
			if (_items[i] == item)
				return true;
		}

		return false;
	}

private:
	T *_items[N] = {};
	int _count = 0;
};

// the variables of the scene (4E7D54 to 4E7E0C, 4E0DE8, 4E0E0C, 4E0E10)
struct RunState {
	// dword_4E7D54: what the jump lifted the boy by and is still to give back
	int _slideOffset = 0;
	// dword_4E7D74: the ticks of the run
	int _ticks = 0;
	// s106_lastObstacle (4E7DE8): the obstacle that was put out last
	AniObject *_lastObstacle = nullptr;
	// heroAni (4E74D4): the boy
	AniObject *_hero = nullptr;
	// dword_4E0E10: the hearts that are left
	int _lives = 17;
	// the tears of the boy: 0 none, 1 shown, 2 over
	int _tearState = 0;
	// dword_4E7E0C: the steps of the fall before the tears
	int _tearDelay = 0;
	// dword_4E7D98, dword_4E7D9C: the speed of the scrolling
	int _scrollX = 0;
	int _scrollY = 0;
	// dword_4E7DD0, dword_4E7DD4: the move of the far rows; 4E7DD8, 4E7DDC: of the near ones
	int _farX = 2;
	int _farY = 0;
	int _nearX = 10;
	int _nearY = 0;
	// dword_4E7DA0: the places of the bar that the parrot has spoken at
	bool _passed[4] = {false, false, false, false};
	// dword_4E0DE8: the boy may jump
	bool _jumpEnabled = true;
	// dword_4E0E0C: the parrot comments the run
	bool _parrotComments = true;
	// dword_4E7DF8: the run is over
	bool _finished = false;
	// dword_4E7DFC: the parrot has flown ahead
	bool _parrotAhead = false;
	// dword_4E7E00: the boy has fallen for the last time
	bool _fallen = false;
	// dword_4E7E04: the parrot is busy with a comment
	bool _parrotBusy = false;
	// dword_4E7DEC: the robber took the boy
	bool _caught = false;
	// dword_4E7DF0: the end of the parrot has been sent
	bool _parrotEnd = false;
	// dword_4E7DF4: the last picture is on
	bool _finale = false;
	// unk_4E7D18, unk_4E7D58, unk_4E7D78: the obstacles that can hit, that are on the way, that wait
	ObjectList<AniObject, 16> _hit;
	ObjectList<AniObject, 16> _active;
	ObjectList<AniObject, 16> _pool;
	// unk_4E7D38, unk_4E7DB0: the far and the near rows of pictures
	ObjectList<PictureObject, 16> _far;
	ObjectList<PictureObject, 16> _near;
};

RunState g_run;

AniObject *aniOf(Game &game, int id, int copy = 0) {
	return game._scene->aniById(id, copy);
}

void clearLists() {
	g_run._hit.clear();
	g_run._active.clear();
	g_run._pool.clear();
	g_run._far.clear();
	g_run._near.clear();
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

// StatusBar_getItemValue (430F10): the time that is left in the icons of a row
int itemValue(Game &game, int row) {
	AniObject *icon = game._statusBar->_icons[row];

	if (!icon)
		return 0;

	return game._statusBar->_timers[row] + static_cast<uint16>(icon->_copyId) * game._statusBar->_ticks;
}

// Scene0106_jumpStartOffset (42E850)
void jumpStartOffset(int frame, Common::Point *delta, int, int) {
	if (frame > 0) {
		delta->y -= 20;
		g_run._slideOffset += 20;
	}
}

// Scene0106_jumpEndOffset (42E880)
void jumpEndOffset(int, Common::Point *delta, int, int) {
	if (g_run._slideOffset >= 50) {
		delta->y += 50;
		g_run._slideOffset -= 50;
	} else if (g_run._slideOffset <= 0) {
		// crash guard: the original takes the boy without a test
		if (g_run._hero)
			g_run._hero->_callback1 = nullptr;
	} else {
		delta->y += g_run._slideOffset;
		g_run._slideOffset = 0;
	}
}

// Scene0106_spawnObstacle (42E8F0)
AniObject *spawnObstacle(Game &game) {
	ObjectList<AniObject, 16> &pool = g_run._pool;
	int steps = randomNumber() % 5 + 1;

	// crash guard: the original takes an obstacle of an empty pool
	if (!pool.size())
		return nullptr;

	int index = 0;

	while (index + 1 < pool.size() && steps > 1) {
		index++;
		steps--;
	}

	AniObject *obstacle = pool.at(index);

	pool.removeAt(index);

	const int y = obstacle->pivotY();
	int x = randomNumber() % 300 + g_ngi->_sceneRect.right + 700;
	AniObject *last = g_run._lastObstacle;

	if (last) {
		const int lastX = last->pivotX();

		if (x - lastX - Ani::currentSize(last).x < 340 && x - lastX + Ani::currentSize(obstacle).x > 100)
			x = Ani::currentSize(last).x + lastX + 340;
	}

	obstacle->setPos(x, y);
	g_run._lastObstacle = obstacle;

	if (!(randomNumber() % kCloneChance[CLIP(game._difficulty, 0, 3)])) {
		AniObject *clone = aniOf(game, 1082, 1);

		// crash guard: the original takes the clone without a test
		if (clone && clone->pivotX() < g_ngi->_sceneRect.left - 200)
			Ani::setStaticsAt(clone, g_ngi->_sceneRect.right + 80, 100, 866, 0);
	}

	return obstacle;
}

// Scene0106_recycleObstacles (42EAA0)
void recycleObstacles(Game &game) {
	ObjectList<AniObject, 16> &active = g_run._active;
	int i = 0;

	while (i < active.size()) {
		AniObject *obstacle = active.at(i);

		if (obstacle->pivotX() >= g_ngi->_sceneRect.left - kRecycleDistance[CLIP(game._difficulty, 0, 3)]) {
			i++;
			continue;
		}

		AniObject *fresh = spawnObstacle(game);

		// crash guard: the original takes the obstacle of an empty pool
		if (!fresh) {
			i++;
			continue;
		}

		active.removeAt(i);
		active.addTail(fresh);
		g_run._pool.addTail(obstacle);

		if (!g_run._hit.contains(fresh))
			g_run._hit.addHead(fresh);
	}
}

// scene_wrapScrollObjects 42EB60 is Scene0106_wrapParallax (430FF0) for every picture of a list
void wrapParallax(PictureObject *picture, int extra) {
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = picture->pivotX();
	const int y = picture->pivotY();

	if (x + picture->getFullSize().x < view.left)
		picture->setPos(view.right + extra - view.left + x, y);
}

// Scene0106_clearScene (430F50)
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

// Scene0106_testObstacleHit (431070): 0 no hit, 1 the boy is right of the obstacle, -1 left of it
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
	obstacleRect.left = left + 30 * (right - left) / 100;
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

// Scene0106_updateProgress (42EC30): true when the run has come to its end
bool updateProgress(Game &game) {
	if (g_run._finished)
		return false;

	const int difficulty = CLIP(game._difficulty, 0, 3);

	g_run._ticks++;

	const int value = 320 * g_run._ticks / (48 * kHeartTicks[difficulty]) + 400;

	if (game._statusBar->setMarker(value, 1)) {
		g_run._parrotComments = false;
		postMessage(game, 0, 130, 0, 0, 2);
		return true;
	}

	AniObject *robber = aniOf(game, 75);
	int robberValue = value;

	// crash guard: the original takes the robber without a test
	if (robber)
		robberValue = (game._hero->pivotX() - robber->pivotX()) / 10 + value;

	if (robberValue < 390)
		robberValue = 390;

	if (game._statusBar->setMarker(robberValue, 0)) {
		postMessage(game, 0, 130, 0, 0, 1);
		return false;
	}

	int index = 0;

	while (g_run._passed[index] || robberValue <= kThresholds[index]) {
		if (++index >= 4)
			return false;
	}

	MessageQueue *queue = copyQueue(game._scene, 1085, true);

	// crash guard: the original takes the queue without a test
	if (queue) {
		queue->getCommandByIndex(0)->_z = kThresholdSpeech[index];

		for (int i = 0; i < kThresholdCopies[index]; i++)
			queue->addCommand(1, new Command(queue->getCommandByIndex(1)));
	}

	g_run._passed[index] = true;
	g_run._parrotBusy = true;
	queueOn(aniOf(game, 1077), queue);

	return false;
}

// the music of the scene 429 for the end of the run, the old one is released
void startFinaleMusic(Game &game) {
	Scene *scene = game.sceneById(429);

	// crash guard: the original takes the scene without a test
	if (!scene)
		return;

	SoundList *list = game._sound.list(429);

	if (!list)
		return;

	Sound *old = game._sound._music;

	if (old)
		old->release();

	Sound *music = list->byId(1507);

	game._sound._music = music;

	// crash guard: the original takes the sound and its buffer without a test
	if (!music)
		return;

	music->load();

	if (music->buffer())
		music->buffer()->setVolume(SoundBuffer::kVolumeMin);

	if (game._sound._musicVolume > game._sound._minVolume)
		music->play(1);
}

// the animation of the scene 429 joins this scene when it is not there; its priority is set
void addFromLibrary(Game &game, int aniId, int priority, bool setPriority) {
	if (aniOf(game, aniId))
		return;

	AniObject *ani = game.sceneById(429)->aniById(aniId, 0);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	if (setPriority)
		ani->_z = priority;

	game._scene->enterAni(ani, true);
}

// the end of Scene0106_handleMessage (42EF80): the view, the rows of pictures and the parrot move
void scrollView(Game &game) {
	Scene *scene = game._scene;
	AniObject *hero = game._hero;
	Common::Rect &view = g_ngi->_sceneRect;
	const int speed = g_ngi->_scrollSpeed;
	int left = view.left;
	int shiftX = 0;

	if (g_run._scrollX > 0) {
		AniObject *clone = aniOf(game, 1082, 1);

		// crash guard: the original takes the clone without a test
		if (clone)
			clone->setPos(clone->pivotX() - 8, clone->pivotY());

		left = view.left;
	}

	if (!g_run._finished) {
		AniObject *robber = aniOf(game, 75);

		// crash guard: the original takes the robber without a test
		if (!robber)
			return;

		if (hero->pivotX() >= left + 200 || g_run._scrollX <= 0) {
			if (hero->pivotX() > left + 300)
				shiftX = 3;
		} else {
			view.translate(-1, 0);
		}

		if (robber->pivotX() < view.left - 850)
			robber->setPos(robber->pivotX() + 2, robber->pivotY());

		Movement *movement = hero->currMovement();
		int moved = shiftX - speed + 8;

		if (movement && shiftX < 3 && movementIdOf(hero) > 114 && movementIdOf(hero) <= 116) {
			moved = 0;
			scene->_x = 0;
			scene->_y = 0;
			robber->setPos(robber->pivotX() + 4, robber->pivotY());
		}

		if (g_run._scrollX > 0) {
			PictureObject *ground = scene->pictureById(28, 0);

			// crash guard: the original takes the picture without a test
			if (ground)
				ground->setPos(ground->pivotX() - moved, ground->pivotY());

			for (int i = 0; i < g_run._active.size(); i++) {
				AniObject *obstacle = g_run._active.at(i);

				obstacle->setPos(obstacle->pivotX() - moved, obstacle->pivotY());
			}
		}

		if (moved >= g_run._farX) {
			if (g_run._scrollX > 0) {
				for (int i = 0; i < g_run._far.size(); i++) {
					PictureObject *picture = g_run._far.at(i);

					picture->setPos(picture->pivotX() - (shiftX + g_run._farX), picture->pivotY() - g_run._farY);
				}

				for (int i = 0; i < g_run._near.size(); i++) {
					PictureObject *picture = g_run._near.at(i);

					picture->setPos(picture->pivotX() - (shiftX + g_run._nearX), picture->pivotY() - g_run._nearY);
				}

				hero->setPos(hero->pivotX() - shiftX, hero->pivotY());
			}

			if (hero->currMovement() && movementIdOf(hero) >= 115 && movementIdOf(hero) <= 116) {
				robber->setPos(robber->pivotX() + 7, robber->pivotY());
				hero->setPos(hero->pivotX() - shiftX, hero->pivotY());
			}
		} else {
			if (g_run._scrollX > 0) {
				for (int i = 0; i < g_run._far.size(); i++)
					g_run._far.at(i)->setPos(g_run._far.at(i)->pivotX() - moved, g_run._far.at(i)->pivotY());

				for (int i = 0; i < g_run._near.size(); i++)
					g_run._near.at(i)->setPos(g_run._near.at(i)->pivotX() - moved, g_run._near.at(i)->pivotY());
			}

			if (robber->currMovement()) {
				const int id = movementIdOf(robber);

				if (id != 112 && id != 76 && id != 78)
					robber->setPos(robber->pivotX() + 7, robber->pivotY());
			}
		}
	}

	AniObject *parrot = aniOf(game, 1077);

	// crash guard: the original takes the parrot without a test
	if (!parrot)
		return;

	int parrotX = speed + parrot->pivotX();
	const int heroMovement = movementIdOf(hero);

	if (heroMovement < 115 || heroMovement > 116) {
		if (parrot->pivotX() > view.left + 600)
			parrotX -= speed;
	} else {
		parrotX += speed;
	}

	if (parrotX > view.right + 10) {
		if (g_run._parrotAhead) {
			if (!g_run._parrotEnd) {
				postMessage(game, 0, 130, 0, 0, 5);
				g_run._parrotEnd = true;
				return;
			}
		} else {
			parrotX = view.right + 10;
		}
	}

	if (g_run._parrotAhead && movementIdOf(parrot) != 1322)
		parrotX += 18;

	parrot->setPos(parrotX, parrot->pivotY());

	if (!g_run._fallen || g_run._caught)
		return;

	if (!g_run._tearState && hero->currMovement() && hero->currMovement()->_curFrame == 13) {
		if (g_run._tearDelay <= 6) {
			g_run._tearDelay++;
		} else if (g_run._parrotComments) {
			g_run._tearState = 1;

			AniObject *tear = aniOf(game, 1655);

			// crash guard: the original takes the tear without a test
			if (tear) {
				Ani::setStaticsAt(tear, hero->pivotX() + 90, hero->pivotY(), 866, 0);
				tear->_z = hero->_z - 1;
				Ani::update(tear);
				Ani::startAnim(tear, 866, 0);
			}
		} else {
			g_run._tearState = 2;
		}
	}

	AniObject *robber = aniOf(game, 75);

	// crash guard: the original takes the robber without a test
	if (!robber)
		return;

	robber->setPos(robber->pivotX() + 8, robber->pivotY());

	if (robber->pivotX() > view.right + 50 && g_run._tearState == 2) {
		Movement *fall = hero->getMovement(115);
		Phase *phase = fall ? fall->getPhase(13) : nullptr;

		// crash guard: the original takes the movement and its phase without a test
		if (phase)
			phase->_delay = 0;

		g_run._caught = true;
		postMessage(game, 0, 130, 0, 0, 3);
	}
}

// the boy hit an obstacle: he falls, the bar loses an icon, the parrot says something
void heroHit(Game &game, AniObject *obstacle, int result) {
	AniObject *hero = game._hero;

	g_run._jumpEnabled = false;
	Ani::queueMessageQueue(hero, nullptr);
	Ani::gotoMovementEnd(hero);
	Ani::stopAnimPlain(hero);

	if (result == 1) {
		Ani::setStatic(hero, 113);
		hero->_callback1 = jumpEndOffset;
		Ani::startAnim(hero, 115, 0);
	} else {
		Ani::setStatic(hero, 111);
		hero->_callback1 = jumpEndOffset;
		Ani::startAnim(hero, 116, 0);
	}

	g_run._jumpEnabled = true;
	game._statusBar->stepIcon(6, 0);

	if (g_run._lives > 0) {
		AniObject *parrot = aniOf(game, 1077);
		MessageQueue *queue = copyQueue(game._scene, 1080, false);

		// crash guard: the original takes the queue without a test
		if (queue)
			queue->getCommandByIndex(3)->_z = kHitSpeech[randomNumber() % 4];

		queueOn(parrot, queue);
		g_run._parrotBusy = false;
	}

	g_run._lives = itemValue(game, 0);
	Ani::startAnim(obstacle, 866, 0);
}

// Scene0106_handleMessage (42EF80)
void handleMessage(Game &game, Message *msg) {
	Game::globalHandler(game, msg);

	AniObject *hero = game._hero;
	Scene *scene = game._scene;
	Common::Rect &view = g_ngi->_sceneRect;
	const int pid = msg->_parentId & 0xFFFF;

	switch (msg->_cmd) {
	case 130:
		switch (msg->_z) {
		case 1: {
			g_run._scrollX = 0;
			scene->_x = 0;
			g_run._finished = true;

			AniObject *robber = aniOf(game, 75);

			if (robber)
				Ani::setStepMove(robber, 0, 0, 4, 0);
			break;
		}

		case 2: {
			MessageQueue *queue = copyQueue(scene, 1080, false);

			g_run._parrotBusy = false;

			// crash guard: the original takes the queue without a test
			if (g_run._parrotComments && queue)
				queue->getCommandByIndex(3)->_z = 1317;

			queueOn(aniOf(game, 1077), queue);
			Ani::queueMessageQueue(hero, nullptr);
			g_run._jumpEnabled = false;
			hero->_callback1 = nullptr;
			Ani::setStatic(hero, 113);
			hero->_callback1 = jumpEndOffset;
			Ani::startAnim(hero, 115, 0);

			Movement *fall = hero->getMovement(115);
			Phase *phase = fall ? fall->getPhase(13) : nullptr;

			// crash guard: the original takes the movement and its phase without a test
			if (phase)
				phase->_delay = 1000;

			g_run._finished = true;
			g_run._fallen = true;
			g_run._scrollX = 0;
			scene->_x = 0;
			break;
		}

		case 3:
		case 5: {
			AniObject *robber = aniOf(game, 75);

			// crash guard: the original takes the robber without a test
			if (robber) {
				robber->_shadowsOn = 0;
				Ani::setStepMove(robber, 0, 0, 0, 0);
				Ani::queueMessageQueue(robber, nullptr);
			}

			hero->_shadowsOn = 0;

			if (msg->_z == 5) {
				Ani::queueMessageQueue(hero, nullptr);
				Ani::setStepMove(hero, 0, 0, 0, 0);
				Ani::stopAnimPlain(hero);
			}

			clearScene(game);

			if (msg->_z == 5)
				g_run._jumpEnabled = false;

			placePicture(game, 1175, 1800, 315);
			placePicture(game, 1173, 1000, 0);
			placePicture(game, 1174, 1800, 0);

			if (msg->_z == 5) {
				placePicture(game, 1194, 2600, 0);
				placePicture(game, 1510, 2500, 400);
				placePicture(game, 1511, 2800, 400);
				placePicture(game, 1195, 3000, 0);
			}

			runQueue(copyQueue(scene, msg->_z == 3 ? 1181 : 1196, false));
			break;
		}

		case 4:
			clearLists();
			game.changeStage(kStageSavanna);
			break;

		case 6:
			g_run._finale = true;
			game.drawLoadingScreen(true, scene->_sceneId != 183);
			startFinaleMusic(game);
			addFromLibrary(game, 593, 1, true);
			addFromLibrary(game, 560, 0, false);
			addFromLibrary(game, 430, 0, false);
			addFromLibrary(game, 1163, 0, true);
			game.loadFadeTables("fade.nl", true);
			Ani::setStepMove(hero, 0, 0, 0, 0);

			{
				MessageQueue *queue = copyQueue(scene, 1197, false);

				game._flock.spawnArea(1, 2650, 20, 3350, 300, 1, 0, 256);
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

			game._menuKind = 1;
			game._menuAllowed = false;
			break;

		case 7:
			clearLists();
			game.sceneEnd();
			break;

		default:
			break;
		}
		break;

	case 359: {
		AniObject *ani = aniOf(game, pid, msg->_param);

		// crash guard: the original takes the animation without a test
		if (ani)
			ani->_z = msg->_z;
		break;
	}

	case 1001:
		// Hook_returnZero (45B630) answers no
		game.post(new Message(107, 2103, 0, 0, 0, 1, 0, 0, 0));
		break;

	case 1006:
		break;

	case 1007:
		game.post(new Message(0, 2004, 0, 0, 0, 1, 0, 0, 0));
		break;

	case 1008:
	case 2001:
		if (msg->_cmd == 1008) {
			if (hero->pivotX() > view.left + 200 && !g_run._finished)
				g_run._scrollX = 100;

			scene->_x = g_run._scrollX;
			scene->_y = g_run._scrollY;

			if (!g_run._finished) {
				for (int i = 0; i < g_run._hit.size(); i++) {
					AniObject *obstacle = g_run._hit.at(i);
					const int result = testObstacleHit(game, obstacle);

					if (!result)
						continue;

					g_run._hit.removeAt(i);
					heroHit(game, obstacle, result);
					break;
				}

				AniObject *clone = aniOf(game, 1082, 1);

				// crash guard: the original takes the clone without a test
				if (clone && Ani::pixelOverlap(clone, hero)) {
					clone->setPos(clone->pivotX() - 800, clone->pivotY());
					game._statusBar->placeIcon(0);

					Message *gained = new Message(0, 1502, 0, 0, 0, 1, 0, 0, 0);

					Game::globalHandler(game, gained);
					delete gained;
					g_run._lives = itemValue(game, 0);
				}

				recycleObstacles(game);

				for (int i = 0; i < g_run._far.size(); i++)
					wrapParallax(g_run._far.at(i), 5640);

				for (int i = 0; i < g_run._near.size(); i++)
					wrapParallax(g_run._near.at(i), 11700);

				if (g_run._scrollX > 0)
					Ani::setStepMove(hero, 0, 0, 1, 0);
				else
					Ani::setStepMove(hero, 0, 0, hero->pivotX() <= 400 ? 24 : 12, 0);
			} else if (g_run._fallen || g_run._finale) {
				Movement *movement = hero->currMovement();

				if (!movement || movement->_curFrame >= 13)
					Ani::setStepMove(hero, 0, 0, 0, 0);
			} else {
				Ani::setStepMove(hero, 0, 0, 28, 0);

				if (!g_run._parrotAhead && hero->pivotX() > view.right + 40) {
					queueOn(aniOf(game, 1077), copyQueue(scene, 1338, false));
					g_run._parrotAhead = true;
				}
			}

			if (updateProgress(game))
				break;
		}

		scrollView(game);
		break;

	case 1011:
		if (pid == 107) {
			switch (msg->_z) {
			case 112:
				if (g_run._jumpEnabled) {
					g_run._slideOffset = 0;
					hero->_callback1 = jumpStartOffset;
				}
				break;

			case 114:
				hero->_callback1 = jumpEndOffset;
				break;

			case 116:
				hero->_shadowsOn = 1;
				break;

			case 122:
				if (!g_run._finished)
					Ani::setStepMove(hero, 0, 0, 1, 0);
				break;

			default:
				break;
			}
		}
		break;

	case 1012: {
		if (game._flock.rebounce(msg))
			break;

		AniObject *ani = aniOf(game, pid, msg->_param);
		bool backToRun = false;

		if (pid > 107) {
			if (pid == 1077) {
				// crash guard: the original takes the parrot without a test
				if (msg->_z == 54 && ani && !g_run._parrotBusy) {
					Ani::queueMessageQueue(ani, nullptr);
					Ani::startAnim(ani, 54, 0);
				} else if (msg->_z == 1078) {
					g_run._parrotBusy = false;
				}
			} else if (pid == 1655) {
				g_run._tearState = 2;
			}
		} else if (pid == 107) {
			switch (msg->_z) {
			case 1176:
				placePicture(game, 1175, -1800, 340);
				break;

			case 124:
			case 115:
				backToRun = true;
				break;

			case 112:
			case 114:
				hero->_callback1 = nullptr;
				break;

			case 116:
				hero->_shadowsOn = 370;
				backToRun = true;
				break;

			default:
				break;
			}

			// crash guard: the original takes the animation without a test
			if (backToRun && g_run._jumpEnabled && ani) {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::startAnimEx(ani, 109, 0);
			}
		} else if (pid == 75 && msg->_z == 109) {
			AniObject *robber = ani;

			// crash guard: the original takes the robber without a test
			if (!robber)
				break;

			Movement *movement = hero->currMovement();

			if (movement && (movementIdOf(hero) == 116 || movementIdOf(hero) == 115)
				&& robber->pivotX() > hero->pivotX() + 200 && !(randomNumber() % 3)) {
				queueOn(robber, copyQueue(scene, 81, false));
			} else {
				Ani::queueMessageQueue(robber, nullptr);
				Ani::startAnim(robber, 109, 0);
			}
		}
		break;
	}

	case 2000: {
		if (g_run._finished)
			break;

		Movement *movement = hero->currMovement();

		if (!movement)
			break;

		const int id = movementIdOf(hero);

		if (id == 109 || id == 124) {
			g_run._jumpEnabled = false;
			Ani::gotoMovementEnd(hero);
			Ani::stopAnimPlain(hero);
			Ani::setStatic(hero, 123);

			MessageQueue *queue = copyQueue(scene, 120, false);

			g_run._jumpEnabled = true;
			queueOn(hero, queue);
		} else if (id == 114 && movement->_curFrame >= 2) {
			queueOn(hero, copyQueue(scene, 120, false));
		}
		break;
	}

	case 2004:
		if (pid) {
			if (pid == 1717 && g_run._caught) {
				clearLists();
				game.changeStage(kStageSavanna);
			}
		} else if (hero->_callback1 == jumpStartOffset) {
			hero->_callback1 = nullptr;
		}
		break;

	case 2102:
		break;

	case 2103:
		if (pid == 107)
			game.post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));
		break;

	default:
		break;
	}
}

// Scene0106_init (4313D0)
void init(Game &game) {
	clearLists();
	game._scene->reset();

	Scene *scene = game._scene;
	AniObject *hero = aniOf(game, 107);

	game._hero = hero;
	g_run._hero = hero;
	game._startQueue = copyQueue(scene, 117, false);
	game._handler = handleMessage;

	// crash guard: the original copies the queue without a test
	if (game._startQueue)
		runQueue(new MessageQueue(game._startQueue, 0, 0));

	scene->update(1);
	Ani::startAnimEx(hero, 109, 0);

	AniObject *robber = aniOf(game, 75);

	Ani::startAnim(robber, 109, 0);
	Ani::setStepMove(robber, 0, 0, 0, 0);
	robber->_shadowsOn = 0;
	hero->_shadowsOn = 370;
	setObjectFlags(scene->_pictureObjects[0], true, false);

	// crash guard: the original takes the picture without a test
	if (scene->pictureById(28, 0)) {
		setObjectFlags(scene->pictureById(28, 0), true, false);
		setObjectFlags2(scene->pictureById(28, 0), true, false);
	}

	g_run._jumpEnabled = true;

	for (int i = 0; i < 7; i++)
		aniOf(game, kObstacles[i][0])->_shadowsOn = 0;

	g_run._lastObstacle = nullptr;

	for (int i = 0; i < 7; i++)
		Ani::setStaticsAt(aniOf(game, kObstacles[i][0]), kObstacles[i][1], kObstacles[i][2], 866, 0);

	for (int i = 0; i < 2; i++) {
		g_run._active.addTail(aniOf(game, kObstacles[i][0]));
		g_run._hit.addTail(aniOf(game, kObstacles[i][0]));
	}

	for (int i = 2; i < 7; i++)
		g_run._pool.addTail(aniOf(game, kObstacles[i][0]));

	AniObject *first = g_run._hit.at(0);
	AniObject *second = g_run._hit.at(1);

	first->setPos(first->pivotX() + 1500, first->pivotY());
	first->_z = 40;
	second->setPos(second->pivotX() + 700, second->pivotY());
	second->_z = 40;

	for (int i = 0; i < g_run._pool.size(); i++) {
		AniObject *obstacle = g_run._pool.at(i);

		obstacle->setPos(obstacle->pivotX() - 1000, obstacle->pivotY());
		obstacle->_z = 40;
	}

	g_run._ticks = 0;

	// the lists are empty here, so the pictures all go in
	for (int i = 0; i < 9; i++) {
		PictureObject *picture = scene->pictureById(kFarPictures[i], 0);

		// crash guard: the original takes the picture without a test
		if (!picture)
			continue;

		g_run._far.addTail(picture);
		picture->setPos(kFarPlaces[i], picture->pivotY());
	}

	for (int i = 0; i < 14; i++) {
		PictureObject *picture = scene->pictureById(kNearPictures[i], 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			g_run._near.addTail(picture);
	}

	for (int i = 0; i < g_run._near.size(); i++) {
		PictureObject *picture = g_run._near.at(i);

		picture->setPos(200 + 900 * i, 480 - picture->getFullSize().y);
	}

	const int difficulty = CLIP(game._difficulty, 0, 3);

	game._statusBar->setup(1082, kHearts[difficulty], kHeartTicks[difficulty], 1028, 1035, 1026, 1027, 0, 0);
	g_ngi->_scrollSpeed = 1;
	aniOf(game, 1077)->_shadowsOn = 0;
	queueOn(aniOf(game, 1077), copyQueue(scene, 1086, false));

	if (!aniOf(game, 1082, 1)) {
		AniObject *source = game.sceneById(965)->aniById(1082, 0);

		// crash guard: the original copies the animation without a test
		if (source)
			scene->enterAni(new AniObject(source), true);
	}

	for (int i = 0; i < 4; i++)
		g_run._passed[i] = false;

	g_run._finished = false;
	g_run._parrotAhead = false;
	g_run._fallen = false;
	g_run._caught = false;
	g_run._parrotEnd = false;
	g_run._finale = false;
	g_run._parrotComments = true;
	g_run._parrotBusy = false;
	g_run._lives = 17;
	g_run._tearState = 0;
	g_run._tearDelay = 0;
	g_run._scrollX = 0;

	placePicture(game, 1194, -1000, 0);
	placePicture(game, 1173, -1000, 0);
	placePicture(game, 1174, -1000, 0);
	placePicture(game, 1175, -2000, 340);
	placePicture(game, 1195, -2000, 340);
	placePicture(game, 1510, -2000, 400);
	placePicture(game, 1511, -2000, 400);
	aniOf(game, 1179)->_shadowsOn = 0;
	aniOf(game, 1655)->_shadowsOn = 0;

	SoundList *list = game._sound.list(scene->_sceneId);

	if (list)
		game._sound._music = list->byId(1492);

	game.showCursor(false);
	game._menuKind = 0;
}

} // End of anonymous namespace

void registerScene0106(Game &game) {
	game.registerStage(kStageSavanna, init);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
