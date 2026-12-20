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
#include "ngi/adv/halge/statusbar.h"

namespace NGI {

namespace Halge {

// StatusBar_ctor (40B8B0)
StatusBar::StatusBar(Game &game) : Barmalei::StatusBar(game), _inventory(new Inventory(game)) {
	_movementPlace = 262;
}

namespace {

enum {
	kStatusScene = 117,
	kCellsRight = 946,
	kCellsY = 60,
	kBarHeight = 120,
	kBarRight = 800,
	kBarMiddle = 400,
	kHidden = -100
};

// staticInit_statusBarPositions (40B880) and unk_4E6380
const int kIconPlaces[Barmalei::StatusBar::kRows][2] = {{146, 44}, {146, 44}};
const int kIconDirections[Barmalei::StatusBar::kRows] = {1, -1};

AniObject *makeCopy(Scene *scene, AniObject *source) {
	AniObject *copy = new AniObject(source);

	scene->addStaticAni(copy, true);

	return copy;
}

}

// StatusBar_setup (40BA80)
void StatusBar::setup(int icon0, int count0, int ticks, int goal, int left, int marker, int extra, int icon1, int count1) {
	Core &game = _game;
	Scene *scene = game.sceneById(kStatusScene);

	game._status = scene;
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

			int x = kCellsRight - _cellCount * _cellSpacing;

			_cellPlace = Common::Point(x, kCellsY);
			Ani::update(ani);
			Ani::setStaticsAt(ani, x, kCellsY, _movementPlace, 0);

			for (int i = 1; i < _cellCount; i++) {
				AniObject *copy = makeCopy(scene, ani);

				x += _cellSpacing;
				Ani::setStaticsAt(copy, x, kCellsY, _movementPlace, 0);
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
		_spacing[row] = kIconDirections[row] * (Ani::currentSize(ani).x + 10);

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

	// the pictures wait above the bar, but the ones of the strip
	for (uint i = 0; i < scene->_pictureObjects.size(); i++) {
		PictureObject *picture = scene->_pictureObjects[i];

		if (!_inventory->isArrowOrMarker(picture->_id & 0xFFFF))
			picture->setPos(static_cast<int>(picture->_x), kHidden);
	}

	if (_mode != kModeMarker)
		return;

	const int pictureIds[4] = {goal, left, marker, extra};
	const int places[4] = {kBarRight, kBarMiddle, kBarMiddle, kBarMiddle};
	const bool minusWidth[4] = {true, true, false, false};

	for (int i = 0; i < 4; i++) {
		if (i == 3 && !static_cast<uint16>(extra))
			break;

		// crash guard: the original takes the pictures without a test
		PictureObject *picture = scene->pictureById(pictureIds[i], 0);

		if (!picture)
			continue;

		const Common::Point size = picture->getFullSize();

		picture->setPos(places[i] - (minusWidth[i] ? size.x : 0), (kBarHeight - size.y) / 2);
	}
}

} // End of namespace Halge

} // End of namespace NGI
