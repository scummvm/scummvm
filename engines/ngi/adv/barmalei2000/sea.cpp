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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/sea.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"
#include "ngi/adv/barmalei2000/tools.h"

namespace NGI {

namespace Barmalei2000 {

namespace Sea {

// word_4E0850, dword_4E0860
const uint16 kCreatureIds[kTypes] = { 900, 906, 909, 916, 917, 2083, 2084 };
const int kCreatureLevel[kTypes] = { 1, 2, 2, 1, 2, 4, 4 };

namespace {

enum {
	kBoyId = 843,
	kSharkId = 14,
	kCrabId = 923,
	kSeaScene = 842,
	kMapScene = 702,
	kLibraryScene = 429
};

// dword_4CD9AC: the mines a layer sets by the level
const int kMinesByLevel[4] = { 0, 1, 2, 3 };
// dword_4CDA24: how near the hand of the boy has to be to a floater, by the level
const int kReach[4] = { 13, 70, 70, 70 };
// dword_4CD9C0: the push of a mine; dword_4CD9F0: the steps of a hit of the boy
const int kMinePushSteps[12] = { 0, 2, 4, 8, 10, 12, 16, 20, 15, 10, 5, 0 };
const int kKnockSteps[14] = { 0, 1, 2, 3, 4, 8, 16, 18, 23, 25, 23, 18, 16, 13 };

// the statics the boy is sent to by the cursor: left and right, and the four diagonals
enum {
	kStaticsRight = 17,
	kStaticsRightDown = 852,
	kStaticsRightUp = 855,
	kStaticsLeft = 16401,
	kStaticsLeftDown = 17236,
	kStaticsLeftUp = 17239
};

// the animations of the far scenery: six rows of six, one row is used
const uint16 kFarAnis[6][6] = {
	{ 863, 1943, 1949, 1941, 1947, 1953 },
	{ 863, 1943, 1949, 1941, 1947, 1953 },
	{ 864, 1944, 1950, 865, 1945, 1951 },
	{ 863, 1943, 1949, 1941, 1947, 1953 },
	{ 1892, 1946, 1952, 1942, 1948, 1954 },
	{ 1892, 1946, 1952, 1942, 1948, 1954 }
};
// the pictures near the boy: six rows of nine, the walk of the loop goes on into the next row
const uint16 kNearPictures[55] = {
	1915, 1917, 1925, 1930, 1931, 0, 0, 0, 0,
	915, 1903, 1924, 1904, 1912, 1917, 1932, 0, 0,
	1919, 1920, 1905, 1906, 1907, 1908, 1926, 1935, 1933,
	1914, 1916, 1917, 1921, 1925, 1910, 1936, 1937, 0,
	1903, 1904, 1923, 1927, 1909, 1920, 1939, 0, 0,
	1916, 1915, 1917, 1921, 1938, 1933, 1935, 0, 0,
	0
};
// the pictures of the layer between: six rows of six, seven are read of a row
const uint16 kMidPictures[36] = {
	884, 885, 886, 887, 894, 0,
	875, 882, 883, 888, 897, 0,
	889, 877, 878, 879, 914, 0,
	890, 892, 893, 876, 898, 0,
	891, 880, 881, 896, 882, 0,
	895, 888, 891, 876, 882, 899
};
// the pictures that follow the near ones
const uint16 kNearMore[10] = { 1911, 1913, 1918, 1922, 1928, 1929, 1910, 1906, 1940, 1934 };
// the floaters of the top layer
const uint16 kFloatPictures[2] = { 1956, 1957 };

// the index of the creature id in the table, 7 when it is none of them
int creatureIndex(int id) {
	int index = 0;

	while (index < kTypes && kCreatureIds[index] != id)
		index++;

	return index;
}

// the index into the tables of a creature, 5 * type + copy
int creatureSlot(int id, int copy) {
	return 5 * creatureIndex(id) + copy;
}

// crash guard: the table of a creature has no slot for the id that is none of them
bool validSlot(int slot) {
	return slot >= 0 && slot < kTypes * kCopies;
}

// a queue of the sea scene is for the creature; none for a scene without it
MessageQueue *seaQueue(Game &game, int queueId) {
	return copyQueue(game.sceneById(kSeaScene), queueId, true);
}

void addLayerObject(Layer &layer, VisibleObject *object) {
	if (layer._count < kLayerMax)
		layer._objects[layer._count++] = object;
}

// the movement of the boy ends and he goes to the statics
void goToStatics(AniObject *boy, int staticsId) {
	if (boy->currMovement())
		resetMovement(boy);

	Ani::moveToStaticOrIdle(boy, staticsId);
}

// the same, and the queue is dropped when it holds nothing (it is the empty one, id 3333)
void goToStaticsDropIdle(AniObject *boy, int staticsId) {
	dropIdleQueue(Ani::moveToStaticOrIdle(boy, staticsId));
}

// the cursor of the statics the boy is sent to; -1 for any other value
int staticsCursor(int staticsId) {
	if (staticsId > kStaticsLeft) {
		if (staticsId == kStaticsLeftDown)
			return kCursorLeftDown;

		return staticsId == kStaticsLeftUp ? kCursorLeftUp : -1;
	}

	if (staticsId > 852 && staticsId <= kStaticsLeft)
		return staticsId == kStaticsLeft ? kCursorLeft : kCursorRightUp;

	if (staticsId == kStaticsRightDown)
		return kCursorRightDown;

	return staticsId == kStaticsRight ? kCursorRight : -1;
}

// the view runs ahead of the boy: the drift that followCursor takes up
void startDrift(AniObject *boy) {
	State &s = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int x = boy->pivotX();
	const bool flipped = (boy->_flags & 8) != 0;

	s._drift = view.left - x + 400;

	if (ABS(view.right - s._viewMax) > 200 || flipped) {
		if (ABS(view.left - s._viewMin) <= 200 && flipped)
			s._drift = s._viewMin + s._leftMargin - x;
	} else {
		s._drift = s._viewMax - s._rightMargin - x;
	}
}

// the boy goes on with a movement: no queue, the drift, the movement again
void restartMovement(AniObject *boy, int movementId) {
	Ani::queueMessageQueue(boy, nullptr);
	startDrift(boy);
	Ani::startAnimEx(boy, movementId, 0);
}

// the same without the drift
void restartWithoutDrift(AniObject *boy, int movementId) {
	Ani::queueMessageQueue(boy, nullptr);
	Ani::startAnimEx(boy, movementId, 0);
}

} // End of anonymous namespace

State &state() {
	static State s_state;

	return s_state;
}

// GetCursorPos
Common::Point cursorPosition(Game &game) {
	return Common::Point(game._mouse.x, game._mouse.y + 40);
}

// vrtRectangle and vrtFlush of the panel
void clearPanel(Game &game) {
	game._bottom->rectangle(0, 0, 0, 800, 600);
	game.flush(*game._bottom);
}

// StatusBar_tick of the sea: the bar runs while an icon has time left
void tickBar(Game &game) {
	StatusBar *bar = game._statusBar.get();

	// the time of the icon that runs next, none without one
	if (bar->_icons[0] && bar->_timers[0] + bar->_icons[0]->_copyId * bar->_ticks)
		bar->tick(0);
}

// sub_401352 (434ED0)
void setNoRise(int value) {
	state()._noRise = value;
}

// AniObject_resetMovement (431F90)
void resetMovement(AniObject *ani) {
	Movement *movement = ani->currMovement();

	if (!movement)
		return;

	movement->setLast();
	ani->setPos(ani->pivotX(), ani->pivotY());
}

// Scene0842_resetFlags (434E50)
void resetFlags(Game &game) {
	State &s = state();

	s._inZone = 0;
	s._eaten = 0;
	s._knock = 0;
	s._boyFree = 1;
	s._slope = 1;
	s._mineLimit = kMinesByLevel[game._difficulty];
	s._wrapLimit = 16000;
	s._rightMargin = 100;
	s._leftMargin = 100;
	s._atExit = 1;
}

// Scene0842_setCreatureLimits (410F60)
void setCreatureLimits(Game &game, int spread, int left, int right, int level) {
	State &s = state();
	Scene *scene = game._scene;

	for (int copy = 1; copy < 5; copy++) {
		const int ids[2] = { 900, 916 };

		for (int i = 0; i < 2; i++) {
			if (!scene->aniById(ids[i], copy)) {
				AniObject *source = scene->aniById(ids[i], 0);

				// crash guard: the original copies the animation without a test
				if (source)
					scene->enterAni(new AniObject(source), true);
			}
		}
	}

	s._spread = spread;
	s._limitLeft = left;
	s._limitRight = right;
	s._creatureLevel = level;
}

// Scene0842_buildScenery (434060)
void buildScenery(Game &game, bool first, bool full) {
	State &s = state();
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;

	if (first) {
		setObjectFlags(scene->_pictureObjects[0], true, false);
		g_ngi->_scrollSpeed = 2;
	}

	const int row = randomNumber() % 6;

	for (int r = 0; r < 6; r++) {
		for (int i = 0; i < 6; i++) {
			// crash guard: the original hides the animation without a test
			if (AniObject *ani = aniOf(game, kFarAnis[r][i]))
				Ani::hide(ani);
		}
	}

	s._farCount = 0;
	s._far._count = 0;

	for (int i = 0, x = 0; x < 1500; i++, x += 250) {
		AniObject *ani = aniOf(game, kFarAnis[row][i]);

		// crash guard: the original takes the animation without a test
		if (!ani)
			continue;

		Ani::setStaticsAt(ani, 0, -1000, -1, 0);

		const int y = ani->pivotY();

		ani->setPos(view.left + x + 100, y);
		s._farCount++;
		Ani::startAnimEx(ani, 866, 0);
		ani->_z = 2;
		addLayerObject(s._far, ani);
	}

	if (full) {
		// the pictures that are above the water line go down by it
		for (int r = 0; r < 6; r++) {
			for (int i = 0; i < 9; i++) {
				PictureObject *picture = scene->pictureById(kNearPictures[r * 9 + i], 0);

				if (picture && picture->pivotY() < 1000)
					picture->setPos(picture->pivotX(), picture->pivotY() + 1000);
			}

			// seven are read of a row of six: the last one of the table is the number of the row
			for (int i = 0; i < 7; i++) {
				const int index = r * 6 + i;
				PictureObject *picture = scene->pictureById(index < 36 ? kMidPictures[index] : row, 0);

				if (picture && picture->pivotY() < 1000)
					picture->setPos(picture->pivotX(), picture->pivotY() + 1000);
			}
		}

		if (first) {
			s._midCount = 0;
			s._nearCount = 0;
			s._mid._count = 0;
			s._near._count = 0;
		}

		for (int i = 0, x = 0; x <= 3150; i++, x += 350) {
			const int id = kNearPictures[9 * row + i];
			PictureObject *picture = scene->pictureById(id, 0);

			if (!picture)
				continue;

			const bool far = id == 1925;
			const int px = view.left + x + 500;

			if (first)
				addLayerObject(s._near, picture);

			int py = 530 - picture->getFullSize().y + randomNumber() % 40;

			if (!far) {
				py = picture->pivotY();

				if (py > 1000)
					py -= 1000;
			}

			picture->setPos(px, py);
			s._nearCount++;
		}

		int offset = 350 * s._nearCount;

		for (int i = 0; i < 11; i++, offset += 350) {
			PictureObject *picture = scene->pictureById(i < 10 ? kNearMore[i] : kNearPictures[0], 0);

			if (!picture)
				continue;

			const int px = view.left + offset + 500;

			if (first)
				addLayerObject(s._near, picture);

			const int py = 530 - picture->getFullSize().y + randomNumber() % 40;

			picture->setPos(px, py);

			if (first)
				s._nearCount++;
		}

		for (int i = 0, x = 550; x <= 4750; i++, x += 700) {
			PictureObject *picture = scene->pictureById(kMidPictures[row * 6 + i < 36 ? row * 6 + i : 0], 0);

			if (!picture)
				continue;

			if (first)
				addLayerObject(s._mid, picture);

			randomNumber();

			int py = picture->pivotY();

			if (py > 1000)
				py -= 1000;

			picture->setPos(x, py);

			if (first)
				s._midCount++;
		}
	} else {
		s._midCount = 0;
		s._nearCount = 0;
		s._mid._count = 0;
		s._near._count = 0;
	}

	if (first || !full) {
		s._floatCount = 0;
		s._float._count = 0;
	}

	for (int i = 0, x = 0; x < 1200; i++, x += 600) {
		PictureObject *picture = scene->pictureById(kFloatPictures[i], 0);

		if (!picture)
			continue;

		const bool add = first || !full;
		const int px = view.left + x + 500;

		if (add)
			addLayerObject(s._float, picture);

		randomNumber();

		int py = picture->pivotY();

		if (py > 1000)
			py -= 1000;

		picture->setPos(px, py);

		if (add)
			s._floatCount++;
	}

	if (first) {
		for (int id = 938; id <= 941; id++) {
			AniObject *mine = aniOf(game, id, 0);

			// crash guard: the original takes the animation without a test
			if (!mine)
				continue;

			mine->_z = 95;

			for (int copy = 1; copy < 4; copy++) {
				if (!aniOf(game, id, copy))
					scene->enterAni(new AniObject(mine), true);
			}
		}
	}

	s._cursorX = -1;
	s._cursorY = -1;
	resetFlags(game);
}

// Scene0842_teleportBoy (434EF0)
void teleportBoy(Game &game, bool right) {
	State &s = state();
	AniObject *boy = game._hero;

	s._boyFree = 0;
	s._waitStatics = 0;
	s._hit = 1;
	Ani::setStepMove(boy, 0, 0, 0, 0);
	resetMovement(boy);
	boy->setPos(right ? 3670 : 3385, boy->pivotY());
	Ani::queueMessageQueue(boy, copyQueue(game._scene, right ? 3241 : 3228, 0));
	boy->_z = 194;
}

// Scene0842_onClick (4350B0)
void onClick(Game &game) {
	State &s = state();
	AniObject *boy = game._hero;
	int statics = 0;
	int movement = 0;

	if (boy->currMovement()) {
		switch (movementIdOf(boy)) {
		case 859:
			statics = kStaticsRightDown;
			movement = 2046;
			break;

		case 860:
			statics = kStaticsLeftDown;
			movement = 2053;
			break;

		case 16:
			statics = kStaticsRight;
			movement = 2040;
			break;

		case 3:
			statics = kStaticsLeft;
			movement = 2052;
			break;

		default:
			break;
		}
	}

	if (statics) {
		s._boyFree = 0;
		Ani::moveToStaticWait(boy, statics);
		Ani::startAnim(boy, movement, 0);
		s._boyFree = 1;
	}
}

// Scene0842_hitBoy (432FA0)
bool hitBoy(Game &game, AniObject *ani, int flipped, int side) {
	State &s = state();
	AniObject *boy = game._hero;

	if (!Ani::pixelOverlap(ani, boy))
		return false;

	s._hit = 1;
	Ani::queueMessageQueue(boy, nullptr);
	resetMovement(boy);
	s._waitStatics = 0;
	s._boyFree = 0;
	Ani::stopAnimPlain(boy);

	if (!flipped) {
		s._waitStatics = 17;

		if (side >= 0) {
			if (side <= 1)
				s._knock = -13;
			else if (side == 2)
				s._knock = 13;
		}

		Ani::startAnim(boy, 475, 0);
	} else {
		s._waitStatics = 16401;

		if (side == 0 || side == 2) {
			s._knock = 13;
		} else if (side == 1) {
			s._knock = -13;
		}

		Ani::startAnim(boy, 546, 0);
	}

	s._drift = 0;

	return true;
}

// Scene0842_crabStep (430EF0)
bool crabStep(Game &game, AniObject *crab) {
	AniObject *boy = game._hero;
	bool result = false;
	const int crabMovement = movementIdOf(crab);

	if ((crabMovement == 1 || crabMovement == 928) && boy->currMovement()) {
		const int movement = movementIdOf(boy);

		if (movement != 475 && movement != 546) {
			result = true;

			if (hitBoy(game, crab, boy->_flags & 8, ((crab->_flags >> 3) & 1) + 1)) {
				PictureObject *marker = game._scene->pictureById(3236, 0);

				// crash guard: the original takes the picture without a test
				if (marker && g_ngi->_sceneRect.right < marker->pivotX() - 250)
					game._statusBar->stepIcon(6, 0);
			}
		}
	}

	return result;
}

// Scene0842_updateScroll (432D70)
void updateScroll(Game &game, bool flipped) {
	State &s = state();
	Scene *scene = game._scene;
	Common::Rect &view = g_ngi->_sceneRect;
	AniObject *boy = game._hero;
	const int left = view.left;
	const int right = view.right;
	const int step = g_ngi->_scrollSpeed;
	int direction = 0;

	if (!flipped) {
		if (view.right < s._viewMax - step)
			direction = boy->pivotX() > view.left + 100;
	} else if (view.left > step + s._viewMin) {
		if (boy->pivotX() < view.right - 100)
			direction = -1;
	}

	if ((direction == 1 && view.right >= s._viewMax) || (direction == -1 && view.left <= s._viewMin))
		direction = 0;

	if (direction == -1)
		scene->_x = -20;
	else if (direction)
		scene->_x = 20;
	else
		scene->_x = 0;

	if (right > s._viewMax) {
		if (static_cast<int>(scene->_x) > 0)
			scene->_x = 0;

		view.translate(s._viewMax - 4 * step - right, 0);
	} else if (left < s._viewMin) {
		if (static_cast<int>(scene->_x) < 0)
			scene->_x = 0;

		view.translate(s._viewMin + 4 * step - left, 0);
	}

	const int movement = movementIdOf(boy);

	if (boy->pivotY() - boy->getSomeXY().y >= view.top || !boy->currMovement() || movement == 859 || movement == 860 || movement == 849 || movement == 21) {
		if (boy->pivotY() <= view.bottom - 280)
			scene->_y = 0;
		else
			scene->_y = 20;
	} else {
		scene->_y = -2 * step;
	}
}

// Scene0842_updateScrollStep (433130)
void updateScrollStep(Game &game) {
	State &s = state();
	AniObject *boy = game._hero;
	const int knock = s._knock;
	const Common::Rect &view = g_ngi->_sceneRect;

	if (!knock) {
		g_ngi->_scrollSpeed = 2;

		return;
	}

	g_ngi->_scrollSpeed = 4;

	if (knock > 0 && view.right < s._viewMax - 8) {
		game._scene->_x = 20;
	} else if (knock < 0 && view.left > s._viewMin + 8) {
		game._scene->_x = -20;
	} else {
		game._scene->_x = 0;
	}

	const int x = boy->pivotX();
	const int y = boy->pivotY();
	int newX;

	if (knock <= 0) {
		newX = x - kKnockSteps[-knock];
		s._knock = knock + 1;
	} else {
		newX = x + kKnockSteps[knock];
		s._knock = knock - 1;
	}

	boy->setPos(newX, y);
}

// Scene0842_scrollByBoyState (433240)
void scrollByBoyState(Game &game) {
	AniObject *boy = game._hero;
	const int id = boy->currMovement() ? movementIdOf(boy) : staticsIdOf(boy);

	if (id > 3240) {
		if (id == 16571)
			return;
	} else if (id >= 3238 || (id >= 186 && id <= 187)) {
		return;
	}

	const int dx = static_cast<int>(game._scene->_x);

	if (dx > 0)
		boy->setPos(boy->pivotX() + g_ngi->_scrollSpeed, boy->pivotY());
	else if (dx < 0)
		boy->setPos(boy->pivotX() - g_ngi->_scrollSpeed, boy->pivotY());
}

// Scene_testBoyZone (42FF60)
void testBoyZone(Game &game) {
	State &s = state();
	AniObject *boy = game._hero;

	scrollByBoyState(game);

	if (game._progressFlags & 0x80)
		return;

	const Common::Point size = Ani::currentSize(boy);
	Common::Rect box(-(size.x / 2), -(size.y / 2), size.x / 2, size.y / 2);

	box.translate(boy->pivotX(), boy->pivotY());

	const Common::Rect zone(340, 350, 600, 680);
	const Common::Rect common = zone.findIntersectingRect(box);

	if (!common.isEmpty() && common == box && !s._eaten) {
		if (movementIdOf(boy) != 3) {
			boy->_z = 50;
			s._inZone = 0;
		} else {
			boy->_z = 180;
			s._inZone = 1;
			Ani::setStepMove(boy, 0, 0, -8, 0);
		}
	}

	if (static_cast<int>(boy->_z) == 180 && box.right < 150 && (boy->_flags & 8)) {
		game._exitCode = 1;
		game.sceneEnd();
	}
}

// Scene0842_onBoyMovementEnd (4332E0)
void onBoyMovementEnd(Game &game, Message *message) {
	State &s = state();
	AniObject *boy = game._hero;

	// crash guard: the original takes the statics of the boy without a test
	if (boy->currStatics() && s._waitStatics == staticsIdOf(boy)) {
		s._boyFree = 1;
		s._hit = 0;
		s._waitStatics = 0;
	}

	if (!s._boyFree)
		return;

	switch (message->_z) {
	case 3:
	case 16:
		startDrift(boy);
		break;

	case 21:
		setNoRise(0);

		if (!game._menu)
			game.setCursor(kCursorLeft);

		s._hit = 0;
		restartMovement(boy, 3);
		break;

	case 475:
		restartMovement(boy, 16);
		break;

	case 546:
		restartMovement(boy, 3);
		break;

	case 693:
	case 799:
		Ani::moveToStaticOrIdle(boy, 945);
		s._boyFree = 0;
		s._waitStatics = 945;
		break;

	case 845:
		Ani::startAnim(boy, 847, 0);
		break;

	case 847:
		Ani::startAnim(boy, 848, 0);
		break;

	case 848:
	case 853:
	case 856:
	case 858:
		restartMovement(boy, 16);
		break;

	case 849:
		setNoRise(0);

		if (!game._menu)
			game.setCursor(kCursorRight);

		s._hit = 0;
		restartMovement(boy, 16);
		break;

	case 851:
		restartWithoutDrift(boy, 859);
		break;

	case 854:
		restartWithoutDrift(boy, 861);
		break;

	case 857:
	case 869:
	case 871:
	case 873:
		restartMovement(boy, 3);
		break;

	case 867:
		Ani::startAnim(boy, 868, 0);
		break;

	case 868:
		Ani::startAnim(boy, 869, 0);
		break;

	case 870:
		restartWithoutDrift(boy, 860);
		break;

	case 872:
		restartWithoutDrift(boy, 862);
		break;

	case 950:
		Ani::queueMessageQueue(boy, nullptr);
		Ani::startAnimEx(boy, 944, 0);
		Ani::setStepMove(boy, 0, 0, 0, 8);
		break;

	case 2040:
	case 2046:
	case 2052:
	case 2053:
		checkArmReach(game, message->_z);
		break;

	case 2042:
	case 2044:
	case 2047:
	case 2049:
		restartMovement(boy, 16);
		break;

	case 2043:
	case 2045:
	case 2050:
	case 2051:
		restartMovement(boy, 3);
		break;

	default:
		break;
	}
}

// Scene0842_checkArmReach (4339C0)
void checkArmReach(Game &game, int movementId) {
	AniObject *boy = game._hero;
	// word_4CDA34, word_4CDA38, word_4CDA3C, dword_4CDA40: the floaters, the movements, the items
	static const uint16 floaters[2] = { 1994, 2881 };
	static const uint16 caught[2] = { 2042, 2044 };
	static const uint16 caughtDown[2] = { 2049, 2047 };
	static const int items[2] = { 5, 4 };
	int x = boy->pivotX();
	int y = boy->pivotY();
	int missed = 0;

	switch (movementId) {
	case 2040:
		x += 118;
		y += 37;
		missed = 2044;
		break;

	case 2046:
		x += 83;
		y += 97;
		missed = 2047;
		break;

	case 2052:
		x -= 118;
		y += 37;
		missed = 2045;
		break;

	case 2053:
		x -= 83;
		y += 97;
		missed = 2051;
		break;

	default:
		break;
	}

	for (int i = 0; i < 2; i++) {
		AniObject *ani = aniOf(game, floaters[i], 0);
		int fx = -10000;
		int fy = -10000;

		if (ani && (ani->_flags & 4)) {
			fx = ani->pivotX();
			fy = ani->pivotY();
		}

		int movement = movementId - 2040;

		switch (movementId - 2040) {
		case 0:
			movement = caught[i];
			break;

		case 6:
			movement = caughtDown[i];
			break;

		case 12:
			movement = Ani::mirrorMovementId(boy, caught[i]);
			break;

		case 13:
			movement = Ani::mirrorMovementId(boy, caughtDown[i]);
			break;

		default:
			break;
		}

		const int reach = kReach[game._difficulty];

		if (ABS(x - fx) <= reach && ABS(y - fy) <= reach && ani && (ani->_flags & 4)) {
			Ani::startAnim(boy, movement, 0);
			Ani::hide(ani);
			game._statusBar->_inventory->addItem(items[i], true);

			return;
		}
	}

	Ani::startAnim(boy, missed, 0);
}

// Scene0842_onSharkMovementEnd (433D10)
void onSharkMovementEnd(Game &game, Message *message, bool inReach) {
	State &s = state();
	AniObject *boy = game._hero;
	AniObject *ani = aniOf(game, kSharkId, message->_param);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	const int z = message->_z;

	if (z == 194) {
		Ani::startAnimEx(ani, 697, 0);

		return;
	}

	if (z == 696) {
		Ani::startAnimEx(ani, 3, 0);

		return;
	}

	if (z == 695) {
		Ani::startAnimEx(ani, 16, 0);

		return;
	}

	if (z == 467) {
		Ani::startAnimEx(ani, 698, 0);

		return;
	}

	if (z != 1 && z != 928)
		return;

	const int x = ani->pivotX();
	const int y = ani->pivotY();
	const int reach = (ani->_flags & 8) ? x - ani->getSomeXY().x : ani->getSomeXY().x + x;

	if (inReach && !s._eaten && ABS(reach - boy->pivotX()) < 100 && ABS(y - boy->pivotY()) < 100 && Ani::pixelOverlap(ani, boy)) {
		s._eaten = 1;
		game.showCursor(false);
		postMessage(game, 0, 1298);
		s._hit = 1;
		s._waitStatics = 0;

		if (ani->_flags & 8)
			Ani::startAnim(ani, 467, 0);
		else
			Ani::startAnim(ani, 194, 0);

		Ani::queueMessageQueue(boy, nullptr);
		Ani::hide(boy);
	} else if (ani->_flags & 8) {
		Ani::startAnim(ani, 696, 0);
	} else {
		Ani::startAnim(ani, 695, 0);
	}
}

// Scene0842_followCursor (432080)
void followCursor(Game &game) {
	State &s = state();
	AniObject *boy = game._hero;

	if (s._hit)
		return;

	if (!(boy->_flags & 4))
		return;

	const Common::Rect &view = g_ngi->_sceneRect;
	int step = g_ngi->_scrollSpeed;

	if (step >= 2)
		step = 2;

	int mouseX = s._cursorX;
	int mouseY = s._cursorY;

	if (mouseY == -1) {
		const Common::Point mouse = cursorPosition(game);

		mouseX = mouse.x;
		mouseY = mouse.y;
	}

	const int cursorX = view.left + mouseX;
	const int screenY = view.top + mouseY - 40;
	int cursorY = screenY;
	const int height = game._scene->_pictureObjects[0]->getFullSize().y;

	if (cursorY > height - 100)
		cursorY = height - 100;

	if (s._atExit) {
		if (!(cursorY >= 30 && !s._noRise))
			cursorY = -130;
	} else if (cursorY < 200) {
		cursorY = 200;
	}

	const int x = boy->pivotX();
	const int y = boy->pivotY();
	const int movement = movementIdOf(boy);
	const bool flipped = (boy->_flags & 8) != 0;
	int target = 0;

	if (cursorX < x - 100 && !flipped) {
		s._boyFree = 0;
		resetMovement(boy);
		Ani::moveToStaticOrIdle(boy, kStaticsLeft);
		s._boyFree = 1;
		target = kStaticsLeft;
	} else if (cursorX > x + 100 && flipped) {
		s._boyFree = 0;
		resetMovement(boy);
		Ani::moveToStaticOrIdle(boy, kStaticsRight);
		s._boyFree = 1;
		target = kStaticsRight;
	} else if (movement == 859 || movement == 16) {
		// on the way to the right: the ramp at the end of the sea takes the boy up
		bool ramp = false;

		if (s._cursorY != -1)
			ramp = boy->pivotX() >= 3385;

		if (ramp) {
			resetMovement(boy);

			if (s._cursorY == -1) {
				Ani::moveToStaticOrIdle(boy, kStaticsRightUp);
				target = kStaticsRightUp;
			} else {
				teleportBoy(game, false);
				target = 187;
			}
		}

		if (!target && movement == 859) {
			target = kStaticsRightDown;

			if (cursorY < y - 100) {
				goToStatics(boy, kStaticsRightUp);
				target = kStaticsRightUp;
			} else if (cursorY < y + 50) {
				goToStaticsDropIdle(boy, kStaticsRight);
				target = kStaticsRight;
			}
		} else if (!target) {
			target = kStaticsRight;

			if (cursorY > y + 100) {
				goToStatics(boy, kStaticsRightDown);
				target = kStaticsRightDown;
			} else if (cursorY < y - 100) {
				goToStatics(boy, kStaticsRightUp);
				target = kStaticsRightUp;
			} else if (cursorY > y + 20) {
				boy->setPos(x, step + y);
			} else if (cursorY < y - 20) {
				boy->setPos(x, y - step);
			}
		}
	} else if (movement == 860 || movement == 3) {
		bool slope = false;

		if (s._slope && x < s._viewMin - (510 - y) / 3 + 380)
			slope = y < 300;

		if (slope) {
			resetMovement(boy);
			Ani::moveToStaticOrIdle(boy, kStaticsLeftUp);
			target = kStaticsLeftUp;
		} else if (x < 3375) {
			s._cursorX = 800;
		}

		if (!target && movement == 860) {
			target = kStaticsLeftDown;

			if (cursorY < y - 100) {
				goToStatics(boy, kStaticsLeftUp);
				target = kStaticsLeftUp;
			} else if (cursorY < y + 50) {
				goToStaticsDropIdle(boy, kStaticsLeft);
				target = kStaticsLeft;
			}
		} else if (!target) {
			target = kStaticsLeft;

			if (!s._inZone) {
				if (cursorY > y + 100) {
					goToStatics(boy, kStaticsLeftDown);
					target = kStaticsLeftDown;
				} else if (cursorY < y - 100) {
					goToStatics(boy, kStaticsLeftUp);
					target = kStaticsLeftUp;
				} else if (cursorY > y + 20) {
					boy->setPos(x, step + y);
				} else if (cursorY < y - 20) {
					boy->setPos(x, y - step);
				}
			}
		}
	} else if (movement == 861) {
		bool ramp = false;

		if (s._cursorY != -1)
			ramp = boy->pivotX() >= 3385;

		if (!ramp) {
			target = kStaticsRightUp;

			if (cursorY > y + 100) {
				goToStatics(boy, kStaticsRightDown);
				target = kStaticsRightDown;
			} else if (cursorY > y - 50) {
				goToStaticsDropIdle(boy, kStaticsRight);
				target = kStaticsRight;
			}
		}
	} else if (movement == 862) {
		bool slope = false;

		if (s._slope && x < s._viewMin - (510 - y) / 3 + 380)
			slope = y < 300;

		if (!slope) {
			target = kStaticsLeftUp;

			if (cursorY > y + 100) {
				goToStatics(boy, kStaticsLeftDown);
				target = kStaticsLeftDown;
			} else if (cursorY > y - 50) {
				goToStaticsDropIdle(boy, kStaticsLeft);
				target = kStaticsLeft;
			}
		}
	}

	int cursor = game._menu ? -1 : staticsCursor(target);

	if (screenY > view.bottom)
		cursor = game._statusBar->_inventory->cursor();

	if (cursor >= 0)
		game.setCursor(cursor);

	const bool scrolling = static_cast<int>(game._scene->_x) != 0;

	if (s._drift > 1) {
		if ((scrolling && boy->pivotX() >= view.left + 50) || (boy->_flags & 8))
			boy->setPos(boy->pivotX() + step, boy->pivotY());
		else
			boy->setPos(boy->pivotX() + 4 * step, boy->pivotY());

		s._drift -= step;
	} else if (s._drift < -1) {
		if ((scrolling && boy->pivotX() <= view.right - 50) || !(boy->_flags & 8))
			boy->setPos(boy->pivotX() - step, boy->pivotY());
		else
			boy->setPos(boy->pivotX() - 4 * step, boy->pivotY());

		s._drift += step;
	}
}

// Scene0842_updateCreatures (40FD30)
void updateCreatures(Game &game) {
	State &s = state();
	AniObject *boy = game._hero;

	for (int type = 0; type < kTypes; type++) {
		for (int copy = 0; copy < kCopies; copy++) {
			AniObject *ani = aniOf(game, kCreatureIds[type], copy);
			const int slot = 5 * type + copy;

			if (!ani || !(ani->_flags & 4))
				continue;

			if (Ani::pixelOverlap(ani, boy)) {
				switch (type) {
				case 0:
				case 3:
				case 1:
				case 4:
					if (s._speed[slot] < 12)
						postMessage(game, 0, (type == 0 || type == 3) ? 2742 : 2743);

					s._speed[slot] = 12;
					break;

				case 2:
				case 5:
				case 6:
					if (boy->currMovement()) {
						const int movement = movementIdOf(boy);

						if (movement != 475 && movement != 546) {
							hitBoy(game, ani, boy->_flags & 8, (boy->pivotX() > ani->pivotX()) + 1);

							if (type != 2) {
								MessageQueue *queue;

								if (ani->_flags & 8) {
									queue = seaQueue(game, 2087);

									// crash guard: the original edits the queue without a test
									if (queue && type == 6)
										queue->addCommand(0, new Command(0, 19, 17196, 0, 0, 0, 1, 0, 0, 0));
								} else {
									queue = seaQueue(game, 2086);

									// crash guard: the original edits the queue without a test
									if (queue && type == 6)
										queue->addCommand(0, new Command(0, 19, 812, 0, 0, 0, 1, 0, 0, 0));
								}

								// crash guard: the original takes the queue without a test
								if (queue) {
									setQueueObject(queue, ani->_id & 0xFFFF, ani->_copyId);
									s._state[slot] = 1;
									Ani::gotoMovementEnd(ani);
									Ani::queueMessageQueue(ani, queue);
								}
							}
						}
					}
					break;

				default:
					break;
				}
			}

			int direction = (ani->_flags & 8) ? -1 : 1;

			if (ani->currMovement()) {
				const int movement = movementIdOf(ani);

				if (movement == 253 || movement == 259)
					direction = 0;
				else if ((movement == 131 || movement == 904) && s._state[slot])
					direction = 0;
			}

			ani->setPos(ani->pivotX() + direction * s._speed[slot], ani->pivotY());
		}
	}
}

// Scene0842_onCreatureMove (410270)
void onCreatureMove(Game &game, Message *message) {
	State &s = state();
	AniObject *boy = game._hero;
	const Common::Rect &view = g_ngi->_sceneRect;
	const int id = message->_parentId & 0xFFFF;
	const int copy = message->_param;
	AniObject *ani = aniOf(game, id, copy);

	// crash guard: the original takes the animation without a test
	if (!ani)
		return;

	const int x = ani->pivotX();
	const int y = ani->pivotY();
	MessageQueue *queue = nullptr;
	const int boyX = boy->pivotX();
	const int boyY = boy->pivotY();

	if (x < view.left - 100 || x > view.right + 100) {
		Ani::queueMessageQueue(ani, nullptr);
		Ani::hide(ani);

		if (id == 2083 || id == 2084)
			s._pairGone = 1;

		return;
	}

	if (id == 2083 || id == 2084)
		return;

	const int z = message->_z;

	if (z == 3 || z == 903) {
		if ((x <= boyX || x >= boyX + 300 || ABS(boyY - y) >= 80) && (!s._limitLeft || x >= s._limitLeft)) {
			// the creature is not near and there is no limit on its left: it goes on
		} else {
			int queueId = 913 - (randomNumber() & 1);

			if (id == 906)
				queueId = 913;

			queue = seaQueue(game, queueId);

			// crash guard: the original edits the queue without a test
			if (queue && id == 906)
				queue->addCommand(0, new Command(0, 19, 17196, 0, 0, 0, 1, 0, 0, 0));

			const int slot = creatureSlot(id, copy);

			if (validSlot(slot))
				s._state[slot] = 1;
		}
	} else if (z == 16 || z == 902) {
		if ((x >= boyX || x <= boyX - 300 || ABS(boyY - y) >= 80) && (!s._limitRight || x <= s._limitRight)) {
			// the creature is not near and there is no limit on its right: it goes on
		} else {
			int queueId = 910;

			if (id != 909 && !(randomNumber() % 2))
				queueId = 911;

			if (id == 906)
				queueId = 911;

			queue = seaQueue(game, queueId);

			// crash guard: the original edits the queue without a test
			if (queue && id == 906)
				queue->addCommand(0, new Command(0, 19, 812, 0, 0, 0, 1, 0, 0, 0));

			const int slot = creatureSlot(id, copy);

			if (validSlot(slot))
				s._state[slot] = 1;
		}
	}

	if (queue) {
		setQueueObject(queue, id, copy);
		Ani::queueMessageQueue(ani, queue);
	}
}

// Scene0842_spawnCreature (4106F0)
void spawnCreature(Game &game, Message *message) {
	State &s = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	AniObject *target = aniOf(game, message->_parentId & 0xFFFF, message->_param);
	bool available[kTypes] = {};
	int count = 0;

	for (int type = 0; type < kTypes; type++) {
		if (s._creatureLevel < kCreatureLevel[type])
			continue;

		AniObject *ani = aniOf(game, kCreatureIds[type], 0);

		// crash guard: the original takes the animation without a test
		if (!ani)
			continue;

		const int x = ani->pivotX();

		if (x < view.left - 100 || x > view.right + 100) {
			Ani::queueMessageQueue(ani, nullptr);

			if (ani->_flags & 4) {
				Ani::hide(ani);

				if (type > 5)
					s._pairGone = 1;
			}
		}

		if ((ani->_flags & 4) || s._creatureLevel < kCreatureLevel[type])
			continue;

		// the original leaves the entry of the types 5 and 6 as it was on the stack otherwise
		if (type < 5 || s._pairGone) {
			available[type] = true;
			count++;
		}
	}

	int id = 0;

	if (count) {
		int pick = randomNumber() % count;
		int type = -1;

		do {
			type++;

			while (!available[type])
				type++;
		} while (pick-- > 0);

		id = kCreatureIds[type];

		if (type > 4)
			s._pairGone = 0;
	}

	if (!id)
		return;

	bool fromLeft;

	if (id == 2083 || id == 2084)
		fromLeft = randomNumber() % 2;
	else if (s._limitLeft && s._limitLeft > view.left)
		fromLeft = false;
	else if (s._limitRight && s._limitRight < view.right)
		fromLeft = true;
	else
		fromLeft = (game._hero->_flags & 8) != 0;

	MessageQueue *queue;

	if (fromLeft) {
		int queueId = 901;

		if (id != 909 && randomNumber() % 2 == 0)
			queueId = 921;

		queue = seaQueue(game, queueId);

		// crash guard: the original edits the queue without a test
		if (!queue)
			return;

		setCommandX(queue, 0, view.left - 120);

		if (!((id == 2084 || id == 906) && queueId != 921)) {
			queue->addCommand(randomNumber() % 4 + 5, new Command(0, 1, 131, 0, 0, 0, 1, 0, 0, 0));

			if (id == 909 || randomNumber() % 3 != 0)
				queue->addCommand(4, new Command(0, 1, 131, 0, 0, 0, 1, 0, 0, 0));
		}
	} else {
		int queueId = 905;

		if (id != 909 && randomNumber() % 2 == 0)
			queueId = 922;

		queue = seaQueue(game, queueId);

		// crash guard: the original edits the queue without a test
		if (!queue)
			return;

		setCommandX(queue, 0, view.right + 120);

		if (!((id == 2084 || id == 906) && queueId != 922)) {
			queue->addCommand(randomNumber() % 4 + 5, new Command(0, 1, 904, 0, 0, 0, 1, 0, 0, 0));

			if (id == 909 || randomNumber() % 3 != 0)
				queue->addCommand(4, new Command(0, 1, 904, 0, 0, 0, 1, 0, 0, 0));
		}
	}

	// crash guard: the original divides by the spread without a test
	const int y = s._spread ? randomNumber() % s._spread + 150 : 150;

	setCommandPos(queue, 0, queue->getCommandByIndex(0)->_x, y);

	if (id == 900 || id == 916) {
		setCommandZ(queue, 0, 120);

		for (int copy = 1, number = 2; number < 10; number += 2, copy++) {
			MessageQueue *other = new MessageQueue(queue, 0, 1);
			const int dy = randomNumber() % 40;
			const int dx = randomNumber() % 70;
			Command *command = other->getCommandByIndex(0);

			command->_x += dx;
			command->_y += dy;
			other->addCommand(0, new Command(0, 2, number, 0, 0, 0, 1, 0, 0, 0));
			setQueueObject(other, id, copy);
			other->next();

			const int slot = creatureSlot(id, copy);

			if (validSlot(slot)) {
				s._state[slot] = 0;
				s._speed[slot] = 4;
			}
		}
	} else {
		setCommandZ(queue, 0, 90);
	}

	setQueueObject(queue, id, 0);

	// crash guard: the original takes the animation without a test
	if (target)
		Ani::queueMessageQueue(target, queue);

	const int slot = 5 * creatureIndex(id);

	if (validSlot(slot)) {
		s._state[slot] = 0;
		s._speed[slot] = 4;
	}
}

// Scene0842_startFloater (4110F0)
void startFloater(Game &game, int id) {
	AniObject *ani = aniOf(game, id + randomNumber() % 2, 0);

	// crash guard: the original takes the animation without a test
	if (!ani || (ani->_flags & 4))
		return;

	MessageQueue *queue = seaQueue(game, 2854);

	// crash guard: the original edits the queue without a test
	if (!queue)
		return;

	setQueueObject(queue, ani->_id & 0xFFFF, 0);
	setCommandX(queue, 0, randomNumber() % 800 + g_ngi->_sceneRect.left);
	setCommandPos(queue, 0, queue->getCommandByIndex(0)->_x, game._scene->_pictureObjects[0]->getFullSize().y);
	Ani::queueMessageQueue(ani, queue);
}

// Scene0842_checkFloaterPickup (411260)
void checkFloaterPickup(Game &game, int id) {
	if (static_cast<int>(game._hero->_z) >= 180)
		return;

	for (int i = 0; i < 2; i++) {
		AniObject *ani = aniOf(game, id + i, 0);

		// crash guard: the original takes the animation without a test
		if (!ani || !(ani->_flags & 4))
			continue;

		int objectId = id;

		if (Ani::overlapsTiled(game._hero, ani, objectId) && objectId == 2855) {
			Ani::queueMessageQueue(ani, nullptr);
			Ani::hide(ani);
			game._statusBar->placeIcon(0);
		}
	}
}

// Scene0842_updateMines (431830)
void updateMines(Game &game) {
	State &s = state();
	Scene *scene = game._scene;
	const Common::Rect &view = g_ngi->_sceneRect;
	AniObject *boy = game._hero;

	for (int id = 938; id <= 941; id++) {
		for (int copy = 0; copy < 4; copy++) {
			const int index = 4 * (id - 938) + copy;
			AniObject *ani = aniOf(game, id, copy);

			// crash guard: the original takes the animation without a test
			if (!ani)
				continue;

			const int x = ani->pivotX();
			const int y = ani->pivotY();
			const int dx = static_cast<int>(scene->_x);

			if ((ani->_flags & 4) && s._mineActive[index] && (y < view.top - 50 || (x < view.left - 50 && dx > 0) || (x > view.right + 50 && dx < 0))) {
				Ani::queueMessageQueue(ani, nullptr);
				Ani::hide(ani);
				s._minePush[index] = 0;
			}

			const int flags = ani->_flags;

			if ((flags & 4) && !(flags & 1) && y > 350) {
				if (s._eaten || (flags & 2) || ABS(boy->pivotX() - x) >= 150) {
					if (s._mineActive[index]) {
						if (dx > 0)
							ani->setPos(x - 1, y);
						else if (dx < 0)
							ani->setPos(x + 1, y);
					}
				} else {
					MessageQueue *queue = copyQueue(scene, 942, true);

					// crash guard: the original edits the queue without a test
					if (queue && queue->getCommandByIndex(0)) {
						setQueueObject(queue, id, copy);
						setCommandNumber(queue, 0, s._mineParam[index]);
						queue->next();
					}
				}
			}

			const int push = s._minePush[index];

			// crash guard: the table of the pushes ends
			if (push && ABS(push) < 12) {
				int newX;

				if (push >= 0) {
					newX = kMinePushSteps[push] + x;
					s._minePush[index] = push - 1;
				} else {
					newX = x - kMinePushSteps[-push];
					s._minePush[index] = push + 1;
				}

				ani->setPos(newX, y);
			}
		}
	}
}

namespace {

// a mine comes up at the picture that wraps (the mines of a wrap are set one after the other)
void spawnMines(Game &game, VisibleObject *picture) {
	State &s = state();
	int count = randomNumber() % 3 + 1;

	if (s._mineLimit > -1 && count > s._mineLimit)
		count = s._mineLimit;

	int offset = 0;

	// crash guard: the original asks for a free mine without end
	for (int tries = 0; count > 0 && tries < 1000; tries++) {
		int id = randomNumber() % 4 + 938;
		const int copy = randomNumber() % 4;
		AniObject *mine = aniOf(game, id, copy);

		if (mine && (mine->_flags & 4))
			id = 0;

		if (!id || !mine)
			continue;

		Ani::setStaticsAt(mine, picture->pivotX() + 100, picture->pivotY() + 40, 16, 0);

		const int index = 4 * (mine->_id - 938) + mine->_copyId;

		if (index >= 0 && index < kMines) {
			s._mineParam[index] = offset;
			s._mineActive[index] = 1;
		}

		offset += 30;
		count--;
	}
}

// Scene0842_wrapLayer (431D20)
void wrapLayer(Game &game, Layer &layer, int span, bool spawn) {
	State &s = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int dx = static_cast<int>(game._scene->_x);

	for (int i = 0; i < layer._count; i++) {
		VisibleObject *picture = layer._objects[i];
		PictureObject *object = static_cast<PictureObject *>(picture);
		const int x = picture->pivotX();
		const int y = picture->pivotY();
		bool wrapped = false;

		if (dx > 0) {
			const int width = object->getFullSize().x;

			if (x + width < view.left && view.right + span < s._wrapLimit) {
				const int newX = view.right + span - view.left + x;

				if (newX < view.left - width || newX > view.right)
					picture->setPos(newX, y);

				wrapped = true;
			}
		}

		if (!wrapped && dx < 0 && x > view.right) {
			const int newX = view.left - span - view.right + x;

			if (newX < view.left - object->getFullSize().x || newX > view.right)
				picture->setPos(newX, y);

			wrapped = true;
		}

		if (wrapped && spawn)
			spawnMines(game, picture);
	}
}

} // End of anonymous namespace

// Scene0842_scrollLayers (431B20)
void scrollLayers(Game &game, bool spawn) {
	State &s = state();
	const Common::Rect &view = g_ngi->_sceneRect;
	const int dx = static_cast<int>(game._scene->_x);

	for (int i = 0; i < s._far._count; i++) {
		AniObject *ani = static_cast<AniObject *>(s._far._objects[i]);
		const int x = ani->pivotX();
		const int y = ani->pivotY();
		const int span = 250 * s._farCount - 800;
		int newX;

		if (dx <= 0 || x + ani->getSomeXY().x >= view.left || view.right + span >= s._wrapLimit) {
			if (dx >= 0)
				continue;

			if (x - ani->getSomeXY().x <= view.right)
				continue;

			newX = view.left - view.right - span + x;

			if (newX <= 500)
				continue;
		} else {
			newX = span + view.right - view.left + x;
		}

		ani->setPos(newX, y);
	}

	for (int i = 0; i < s._float._count; i++) {
		VisibleObject *picture = s._float._objects[i];

		if (dx > 0)
			picture->setPos(picture->pivotX() - 1, picture->pivotY());
		else if (dx < 0)
			picture->setPos(picture->pivotX() + 1, picture->pivotY());
	}

	wrapLayer(game, s._mid, 700 * s._midCount - 800, false);
	wrapLayer(game, s._near, 350 * s._nearCount - 800, false);
	wrapLayer(game, s._float, 600 * s._floatCount - 800, spawn);
}

// Sound2709_resume (4023B0)
void resumeSound(Game &game) {
	SoundList *list = game._sound.list(kSeaScene);

	if (!list || game._sound._musicVolume <= game._sound._minVolume)
		return;

	Sound *sound = list->byId(2709);

	if (!sound)
		return;

	if (sound->buffer() && (sound->buffer()->status() & SoundBuffer::kStatusLooping))
		return;

	sound->load();

	if (sound->buffer()) {
		sound->buffer()->setVolume(game._sound._musicVolume);
		sound->play(1);
	}
}

// Scene0702_updateMapPictures (418F70)
void updateMapPictures(Game &game, bool shown) {
	// dword_4EA6F0: the places of the pictures of the map, four of each of the ten sets
	static const int places[10][4][2] = {
		{ { 6, 172 }, { 608, 174 }, { 689, 185 }, { 129, 270 } },
		{ { 615, 208 }, { 21, 171 }, { 662, 177 }, { 6, 1 } },
		{ { 0, 193 }, { 603, 172 }, { 661, 174 }, { 758, 191 } },
		{ { 0, 175 }, { 639, 161 }, { 6, 1 }, { 6, 1 } },
		{ { 719, 169 }, { 0, 159 }, { 226, 172 }, { 6, 1 } },
		{ { 26, 169 }, { 153, 215 }, { 671, 215 }, { 6, 1 } },
		{ { 14, 170 }, { 651, 206 }, { 6, 1 }, { 6, 1 } },
		{ { 48, 207 }, { 667, 167 }, { 6, 1 }, { 6, 1 } },
		{ { 717, 169 }, { 562, 166 }, { 9, 168 }, { 6, 1 } },
		{ { 117, 170 }, { 648, 157 }, { 6, 1 }, { 6, 1 } }
	};
	// unk_4CD890: the pictures of each set
	static const uint16 sets[10][4] = {
		{ 4087, 4088, 4105, 0 }, { 4094, 4088, 4096, 0 }, { 4097, 4110, 4105, 4101 }, { 4092, 4087, 0, 0 },
		{ 4088, 4087, 4105, 0 }, { 4088, 4094, 4103, 0 }, { 4088, 4106, 0, 0 }, { 4106, 4105, 0, 0 },
		{ 4110, 4087, 4096, 0 }, { 4105, 4087, 0, 0 }
	};
	// unk_4E0A20: the pictures that leave the view
	static const uint16 away[18] = {
		4087, 4088, 4089, 4090, 4091, 4092, 4093, 4094, 4096, 4097, 4110, 4100, 4101, 4102, 4103, 4104, 4105, 4106
	};
	Scene *scene = game._scene;

	if (!shown) {
		static const uint16 hidden[4] = { 4109, 797, 776, 775 };

		for (int i = 0; i < 4; i++) {
			PictureObject *picture = scene->pictureById(hidden[i], 0);

			// crash guard: the original takes the picture without a test
			if (picture)
				picture->setPos(-2000, 0);
		}

		AniObject *ani = scene->aniById(4107, 0);

		// crash guard: the original takes the animation without a test
		if (ani) {
			Ani::stopAnimPlain(ani);
			Ani::hide(ani);
		}
	}

	PictureObject *map = scene->pictureById(774, 0);

	if (map)
		map->setPos(0, 240);

	for (int i = 0; i < 18; i++) {
		PictureObject *picture = scene->pictureById(away[i], 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(-2000, 0);
	}

	const int set = randomNumber() % 10;

	for (int i = 0; i < 4; i++) {
		if (!sets[set][i])
			continue;

		PictureObject *picture = scene->pictureById(sets[set][i], 0);

		// crash guard: the original takes the picture without a test
		if (picture)
			picture->setPos(places[set][i][0], g_ngi->_sceneRect.top + places[set][i][1]);
	}
}

// sub_401DE0 (401DE0)
void leaveToMap(Game &game, int messageId) {
	State &s = state();
	AniObject *boy = game._hero;

	game.stopSound2709();
	game.showCursor(false);
	s._paused = true;

	AniObject *shark = game._scene->aniById(kSharkId, 0);

	if (shark)
		Ani::hide(shark);

	s._savedView = g_ngi->_sceneRect;
	s._savedBoy = Common::Point(boy->pivotX(), boy->pivotY() + 20);
	s._savedMovement = (boy->_flags & 8) ? 21 : 849;

	MessageQueue *leave = copyQueue(game.sceneById(kSeaScene), 1999, false);
	const int offset = boy->pivotX() - s._savedView.left;
	const int movement = (boy->_flags & 8) ? 2027 : 2032;

	// crash guard: the original edits the queue without a test
	if (leave) {
		setCommandX(leave, 1, offset);
		setCommandNumber(leave, 1, movement);
		setCommandNumber(leave, 2, (boy->_flags & 8) ? 2027 : 2032);
	}

	game._status = nullptr;
	clearPanel(game);
	game.dropMenu();
	game._scene = game.sceneById(kMapScene);
	Ani::queueMessageQueue(boy, nullptr);
	s._waitStatics = 0;
	s._boyFree = 0;
	Ani::stopAnimPlain(boy);
	Ani::hide(boy);
	s._boyFree = 1;

	if (leave)
		leave->next();

	game._status = nullptr;

	AniObject *parrot = game.sceneById(kLibraryScene)->aniById(560, 0);

	if (messageId) {
		// crash guard: the original takes the animation without a test
		if (parrot) {
			if (!game._scene->aniById(560, 0))
				game._scene->enterAni(parrot, true);

			Ani::setStaticsAt(parrot, offset, 400, 1093, 0);
			Ani::startAnimEx(parrot, 1093, 0);
		}

		postMessage(game, 0, messageId);
	} else if (parrot) {
		Ani::hide(parrot);
	}

	game.setScenePalette(game._scene, false, true);
}

// sub_4021F0 (4021F0)
void returnFromMap(Game &game, int icons, int sceneId) {
	State &s = state();

	s._paused = false;
	removeAniById(game, 560);
	game.dropMenu();
	game._scene = game.sceneById(sceneId);
	game._status = game.sceneById(965);
	g_ngi->_sceneRect = s._savedView;
	Ani::setStaticsAt(game._hero, s._savedBoy.x, s._savedBoy.y, s._savedMovement, 0);
	Ani::update(game._hero);
	Ani::startAnim(game._hero, s._savedMovement, 0);
	game.setScenePalette(game._scene, false, true);

	for (int i = 0; i < icons + 1; i++)
		game._statusBar->placeIcon(0);

	setNoRise(0);
	game.showCursor(true);
}

} // End of namespace Sea

} // End of namespace Barmalei2000

} // End of namespace NGI
