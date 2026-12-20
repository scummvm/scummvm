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
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei/statusbar.h"

namespace NGI {

namespace Barmalei {

namespace {

// g_statusIconPos (45E9A0): the first icon of the rows
const int kIconPlaces[StatusBar::kRows][2] = {{20, 40}, {780, 40}};
// unk_4CF1F0: the direction in which the copies of a row follow each other
const int kIconDirections[StatusBar::kRows] = {1, -1};
// the places of the pictures from the top of the bar: the bar is 80 high
const int kBarHeight = 80;
// the places of the picture of the goal and the middle of the bar
const int kBarRight = 800;
const int kBarMiddle = 400;
// the pictures wait above the bar
const int kHidden = -100;

int centered(PictureObject *picture) {
	return (kBarHeight - picture->getFullSize().y) / 2;
}

// the copy of an icon: the animation is the copy of the first one and has its own number
AniObject *makeCopy(Scene *scene, AniObject *source) {
	AniObject *copy = new AniObject(source);

	scene->addStaticAni(copy, true);

	return copy;
}

}

// StatusBar_ctor (45E9E0)
StatusBar::StatusBar(Core &game) : _game(game) {
}

// StatusBar_clear (45EA50)
void StatusBar::clear() {
	Scene *scene = _game._status;

	for (int row = 0; row < kRows; row++) {
		if (!_counts[row] || !scene)
			continue;

		for (int copy = _counts[row] - 1; copy >= 1; copy--) {
			AniObject *ani = scene->aniById(_iconIds[row], copy);

			if (ani) {
				scene->removeAni(ani);
				delete ani;
			}
		}

		_counts[row] = 0;
	}

	if (_cellCount && scene) {
		for (int copy = _cellCount - 1; copy >= 1; copy--) {
			AniObject *ani = scene->aniById(_goalId, copy);

			if (ani) {
				scene->removeAni(ani);
				delete ani;
			}
		}

		_cellCount = 0;
	}
}

// StatusBar_setup (45EB90)
void StatusBar::setup(int icon0, int count0, int ticks, int goal, int left, int marker, int extra, int icon1, int count1) {
	Scene *scene = _game.sceneById(965);

	_game._status = scene;
	clear();

	const Common::Rect view = g_ngi->_sceneRect;

	scene->reset();
	g_ngi->_sceneRect = view;

	_iconIds[0] = icon0;
	_counts[0] = count0;
	_iconIds[1] = icon1;
	_counts[1] = count1;
	_goalId = goal;
	_markerIds[0] = marker;
	_markerIds[1] = extra;
	_ticks = ticks;

	if (static_cast<uint16>(marker)) {
		_mode = kModeMarker;
		_cellCount = 0;
	} else if (static_cast<uint16>(extra)) {
		_mode = kModeCells;
		_cellCount = static_cast<uint16>(extra);
		_cells = 0;

		// crash guard: the original takes the animation without a test
		AniObject *ani = scene->aniById(static_cast<uint16>(goal), 0);

		if (ani) {
			Ani::setStaticsAt(ani, 0, 0, _movementPlace, 0);
			_cellSpacing = Ani::currentSize(ani).x + 10;

			int x = kBarRight - _cellCount * _cellSpacing;
			const int y = 40;

			_cellPlace = Common::Point(x, y);
			Ani::update(ani);
			Ani::setStaticsAt(ani, x, y, _movementPlace, 0);

			for (int i = 1; i < _cellCount; i++) {
				AniObject *copy = makeCopy(scene, ani);

				x += _cellSpacing;
				Ani::setStaticsAt(copy, x, y, _movementPlace, 0);
			}
		}
	} else {
		_mode = kModeNone;
	}

	for (int row = 0; row < kRows; row++) {
		AniObject *ani = scene->aniById(_iconIds[row], 0);

		_icons[row] = ani;

		if (!ani)
			continue;

		ani->_shadowsOn = 0;
		_places[row] = Common::Point(kIconPlaces[row][0], kIconPlaces[row][1]);
		Ani::setStaticsAt(ani, _places[row].x, _places[row].y, _movementPlace, 0);
		_spacing[row] = (Ani::currentSize(ani).x + 10) * kIconDirections[row];

		AniObject *last = ani;
		int x = _places[row].x;

		for (int i = 1; i < _counts[row]; i++) {
			last = makeCopy(scene, ani);
			x += _spacing[row];
			Ani::setStaticsAt(last, x, _places[row].y, _movementPlace, 0);
		}

		_icons[row] = last;
		_timers[row] = _ticks;
	}

	// the pictures wait above the bar
	for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
		if (!keepsPicture(scene->_pictureObjects[i]))
			scene->_pictureObjects[i]->setPos(static_cast<int>(scene->_pictureObjects[i]->_x), kHidden);
	}

	if (_mode != kModeMarker)
		return;

	// crash guard: the original takes the pictures without a test
	PictureObject *picture = scene->pictureById(goal, 0);

	if (picture)
		picture->setPos(kBarRight - picture->getFullSize().x, centered(picture));

	picture = scene->pictureById(left, 0);

	if (picture)
		picture->setPos(kBarMiddle - picture->getFullSize().x, centered(picture));

	picture = scene->pictureById(marker, 0);

	if (picture)
		picture->setPos(kBarMiddle, centered(picture));

	if (static_cast<uint16>(extra)) {
		picture = scene->pictureById(extra, 0);

		if (picture)
			picture->setPos(kBarMiddle, centered(picture));
	}
}

// StatusBar_setMarker (45F150)
bool StatusBar::setMarker(int x, int row) {
	Scene *scene = _game._status;
	PictureObject *picture = scene ? scene->pictureById(_markerIds[row], 0) : nullptr;

	if (!picture)
		return false;

	picture->setPos(x, static_cast<int>(picture->_y));

	// crash guard: the picture of the goal is not tested in the original
	PictureObject *goal = scene->pictureById(_goalId, 0);

	if (!goal)
		return false;

	return x + picture->getFullSize().x >= static_cast<int>(goal->_x) + 5;
}

// StatusBar_stepIcon (45F210)
bool StatusBar::stepIcon(int count, int row) {
	Scene *scene = _game._status;

	_game.post(new Message(0, 1875, 0, 0, 0, 1, 0, 0, 0));

	for (int i = 0; i < count; i++) {
		AniObject *ani = _icons[row];

		if (!ani) {
			_game.post(new Message(0, 130, 0, 0, row + 2, 1, 0, 0, 0));

			return true;
		}

		Movement *movement = ani->currMovement();

		if (movement) {
			if (!movement->setNext(nullptr, nullptr)) {
				Ani::hide(ani);

				if (!ani->_copyId) {
					_icons[row] = nullptr;
					_game.post(new Message(0, 130, 0, 0, row + 2, 1, 0, 0, 0));

					return true;
				}

				_icons[row] = scene ? scene->aniById(_iconIds[row], static_cast<uint16>(ani->_copyId) - 1) : nullptr;
			}
		} else {
			Ani::startAnim(ani, _movementPlace, 0);
		}
	}

	_timers[row] = _ticks;

	return false;
}

// StatusBar_placeIcon (45F430)
void StatusBar::placeIcon(int row) {
	Scene *scene = _game._status;
	AniObject *ani = _icons[row];

	if (!ani) {
		// crash guard: the original takes the animation without a test
		ani = scene ? scene->aniById(_iconIds[row], 0) : nullptr;
		_icons[row] = ani;

		if (ani) {
			const int product = static_cast<uint16>(ani->_copyId) * _spacing[row];

			Ani::setStaticsAt(ani, _places[row].x + static_cast<int16>(product), _places[row].y + static_cast<int16>(static_cast<uint32>(product) >> 16),
				_movementPlace, 0);
		}

		return;
	}

	Movement *movement = ani->currMovement();
	const int frame = movement ? movement->_curFrame : -1;
	int product = static_cast<uint16>(ani->_copyId) * _spacing[row];

	Ani::setStaticsAt(ani, _places[row].x + static_cast<int16>(product), _places[row].y + static_cast<int16>(static_cast<uint32>(product) >> 16),
		_movementPlace, 0);

	if (static_cast<uint16>(ani->_copyId) >= _counts[row] - 1)
		return;

	ani = scene ? scene->aniById(_iconIds[row], static_cast<uint16>(ani->_copyId) + 1) : nullptr;
	_icons[row] = ani;

	if (!ani)
		return;

	product = static_cast<uint16>(ani->_copyId) * _spacing[row];
	Ani::setStaticsAt(ani, _places[row].x + static_cast<int16>(product), _places[row].y + static_cast<int16>(static_cast<uint32>(product) >> 16),
		_movementPlace, 0);

	if (frame <= -1)
		return;

	Ani::startAnim(ani, _movementPlace, 0);

	movement = ani->currMovement();

	for (int i = 0; i < frame && movement; i++)
		movement->setNext(nullptr, nullptr);
}

// StatusBar_tick (45F5C0)
bool StatusBar::tick(int row) {
	_timers[row]--;

	if (_timers[row] <= 0)
		return stepIcon(1, row);

	return false;
}

// StatusBar_addCells (45F600)
bool StatusBar::addCells(int count) {
	Scene *scene = _game._status;
	const int total = _cellCount;
	int end = _cells + count;

	if (end > total)
		end = total;

	for (int i = _cells; i < end; i++) {
		AniObject *ani = scene ? scene->aniById(static_cast<uint16>(_goalId), i) : nullptr;

		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::startAnim(ani, _movementPlace, 0);
	}

	_cells = end;

	return end == total;
}

// StatusBar_removeCells (45F6A0)
bool StatusBar::removeCells(int count) {
	Scene *scene = _game._status;
	int left = _cells - count;

	if (left < 0)
		left = 0;

	for (int i = _cells - 1; i >= left; i--) {
		AniObject *ani = scene ? scene->aniById(static_cast<uint16>(_goalId), i) : nullptr;

		// crash guard: the original takes the animation without a test
		if (ani)
			Ani::setStaticsAt(ani, _cellPlace.x + i * _cellSpacing, _cellPlace.y, _movementPlace, 0);
	}

	_cells = left;

	return left == 0;
}

// StatusBar_refresh (45F760)
void StatusBar::refresh(int count, bool marker) {
	Scene *scene = _game._status;

	if (marker) {
		PictureObject *picture = scene ? scene->pictureById(_markerIds[0], 0) : nullptr;

		if (picture)
			picture->setPos(kBarMiddle, static_cast<int>(picture->_y));
	}

	for (int i = 0; i < count; i++) {
		for (int row = 0; row < kRows; row++) {
			if (_iconIds[row])
				placeIcon(row);
		}
	}
}

// StatusBar_setMarkerPicture (45F830)
void StatusBar::setMarkerPicture(int id) {
	Scene *scene = _game._status;
	PictureObject *picture = scene ? scene->pictureById(_markerIds[0], 0) : nullptr;

	// crash guard: the original takes the pictures without a test
	if (!picture)
		return;

	const int x = static_cast<int>(picture->_x);

	picture->setPos(x, kHidden);
	_markerIds[0] = static_cast<uint16>(id);
	picture = scene->pictureById(id, 0);

	if (picture)
		picture->setPos(x, centered(picture));
}

}

}
