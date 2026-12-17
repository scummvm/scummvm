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


#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/album.h"
#include "ngi/adv/mdream/mdream.h"

namespace NGI {

namespace Mdream {

enum {
	kStartFifteenMessage = 832,
	kResultQueue = 263,
	kPreResultQueue = 628,
	kFilmHideQueue = 909,
	kLargeMovement = 237,
	kHideX = -1000,
	kPictureCenterX = 407,
	kPictureCenterY = 218,
	kFilmRows = 6
};

static AniObject *sceneAni(int id) {
	return sceneAniObject(g_ngi->_currentScene, id);
}

// AlbumPuzzle15_ctor (406220)
AlbumPuzzle15::AlbumPuzzle15(Dispatcher *dispatcher, int index, int side) : AlbumGame(dispatcher), _side(side),
		_tileWidth(0), _tileHeight(0), _blank(nullptr), _ready(false), _lastBlankX(0), _lastBlankY(0) {
	dispatchKind(kStartFifteenMessage);

	_kind = 1;
	_taskId = albumTaskId(index);

	copyQueue(sceneQueue(g_ngi->_currentScene, kFilmHideQueue), 0)->next();

	setup();
}

// AlbumPuzzle15_dtor (406390)
AlbumPuzzle15::~AlbumPuzzle15() {
	delete _blank;
}

// AlbumPuzzle15_shuffle (406410)
void AlbumPuzzle15::setup() {
	const bool cursorShown = CursorMan.isVisible();

	CursorMan.showMouse(false);

	delete _blank;
	_blank = nullptr;
	freePieces();

	_inputEnabled = false;
	_ready = false;

	Movement *large = sceneAni(_taskId)->getMovement(kLargeMovement);

	redraw();

	if (large) {
		const int count = _side * _side - 1;

		large->gotoFirstFrame();

		Phase *picture = large->getPhase(0);
		const Dims size = picture->getDimensions();
		const int originY = kPictureCenterY - size.y / 2;
		const int originX = kPictureCenterX - size.x / 2;
		const int tileWidth = size.x / _side;
		const int tileHeight = size.y / _side;
		const Dib full = phaseDib(picture);
		int number = 0;

		_pieces.resize(count);
		_tileHeight = tileHeight + 1;
		_tileWidth = tileWidth + 1;

		for (int column = 0; column < _side; column++) {
			for (int row = 0; row < _side; row++) {
				Dib tile = cutDib(full, column * tileWidth, row * tileHeight, tileWidth, tileHeight);
				const int x = originX + column * tileWidth;
				const int y = originY + row * tileHeight;

				if (column == _side - 1 && row == _side - 1) {
					_blank = new PictureObject(displayBitmap(tile));
					_blank->_x = x;
					_blank->_y = y;
				} else {
					tile._flags = paletteWhite() | 0x1000000;
					drawBlackBorder(tile);

					AlbumPiece *piece = new AlbumPiece(tile, 0);

					piece->_x = x;
					piece->_y = y;
					piece->_homeX = x;
					piece->_homeY = y;
					_pieces[number++] = piece;
				}
			}
		}

		_film->_slots.clear();
		_film->_slots.resize(count + kFilmRows + 2);

		for (int i = 0; i < count; i++) {
			_pieces[i]->_x = _pieces[i]->_homeX;
			_pieces[i]->_y = _pieces[i]->_homeY;
		}

		redraw();

		_lastBlankX = static_cast<int>(_blank->_x);
		_lastBlankY = static_cast<int>(_blank->_y);

		for (int step = 0; step < 2 * count * count; step++) {
			const int x = originX + tileWidth * (_dispatcher->env()->crtRand() % _side);
			const int y = originY + tileHeight * (_dispatcher->env()->crtRand() % _side);

			if (_lastBlankX != x || _lastBlankY != y) {
				mouseDown(Common::Point(x, y));
				mouseUp(Common::Point(x, y));
				redraw();
			}
		}
	}

	_inputEnabled = true;
	_ready = true;

	CursorMan.showMouse(cursorShown);
}

bool AlbumPuzzle15::mouseDown(const Common::Point &pos) {
	if (_inputEnabled || !_ready)
		return AlbumGame::mouseDown(pos);

	return true;
}

// AlbumPuzzle15_mouseUp (406B00)
bool AlbumPuzzle15::mouseUp(const Common::Point &pos) {
	if (!_inputEnabled && _ready)
		return true;

	if (!_grabbed)
		return AlbumScreen::mouseUp(pos);

	const int x = static_cast<int>(_grabbed->_x);
	const int y = static_cast<int>(_grabbed->_y);
	const int blankX = static_cast<int>(_blank->_x);
	const int blankY = static_cast<int>(_blank->_y);
	const int distanceX = ABS(x - blankX);

	if (_tileWidth > distanceX) {
		const int distanceY = ABS(y - blankY);

		if (_tileHeight > distanceY && (!distanceX || !distanceY)) {
			_lastBlankX = blankX;
			_lastBlankY = blankY;
			_blank->_x = x;
			_blank->_y = y;

			const int stepX = (blankX - x) / 3;

			for (int i = 0; i < 3; i++) {
				const int oldY = static_cast<int>(_grabbed->_y);

				_grabbed->_x += stepX;
				_grabbed->_y = oldY + (blankY - y) / 3;
				redraw();
			}

			_grabbed->_x = blankX;
			_grabbed->_y = blankY;
		}
	}

	_grabbed = nullptr;

	// sub_404950: the check waits for its timer
	if (czechRules()) {
		checkAfterDrop();
		return true;
	}

	if (_inputEnabled) {
		if (showResult())
			markSolved();

		isSolved();
	}

	return true;
}

// AlbumPuzzle15_mouseMove (406CF0)
bool AlbumPuzzle15::mouseMove(const Common::Point &pos) {
	return AlbumScreen::mouseMove(pos);
}

bool AlbumPuzzle15::tilesHome() {
	bool home = true;

	if (!_pieces.empty() && static_cast<int>(_pieces[0]->_x) < -100)
		moveTiles(-kHideX);

	for (uint i = 0; i < _pieces.size(); i++) {
		if (_pieces[i]->_homeX != static_cast<int>(_pieces[i]->_x) || _pieces[i]->_homeY != static_cast<int>(_pieces[i]->_y))
			home = false;
	}

	return home;
}

void AlbumPuzzle15::moveTiles(int dx) {
	for (uint i = 0; i < _pieces.size(); i++)
		_pieces[i]->_x += dx;
}

AlbumPiece *AlbumPuzzle15::firstTile() const {
	AlbumPiece *first = _pieces[0];

	for (uint i = 1; i < _pieces.size(); i++) {
		if (static_cast<int>(_pieces[i]->_x) <= static_cast<int>(first->_x) && static_cast<int>(first->_y) >= static_cast<int>(_pieces[i]->_y))
			first = _pieces[i];
	}

	return first;
}

// AlbumPuzzle15_checkSolved (406ED0)
bool AlbumPuzzle15::isSolved() {
	if (czechRules())
		disarmCheck();

	if (!tilesHome()) {
		_inputEnabled = true;
		return true;
	}

	MessageQueue *queue = copyQueue(sceneQueue(g_ngi->_currentScene, kResultQueue), 0);

	aniSetQueue(sceneAni(_taskId), nullptr);

	Command *first = queueCommand(queue, 0);

	first->_parentId = _taskId;

	AlbumPiece *corner = firstTile();

	first->_x = static_cast<int>(corner->_x);
	first->_y = static_cast<int>(corner->_y);

	const Common::Point origin = sceneAni(_taskId)->getMovement(first->_messageNum)->_prevStatic->getSomeXY();

	first->_x += origin.x;
	first->_y += origin.y;

	queueCommand(queue, 2)->_parentId = _taskId;
	moveTiles(kHideX);

	if (_taskId == 322 && !_track18Started) {
		_dispatcher->env()->cdPlayTrack(18);
		_track18Started = true;
	}

	queue->addCommandToEnd(newCommand(0, 17, 3100, 0, 0, 0, 0, 0, 0, 0));

	if (_taskId == 950)
		sceneAni(950)->_initialCounter = 12;

	queue->next();

	return true;
}

// AlbumPuzzle15_showResult (407220)
bool AlbumPuzzle15::showResult() {
	if (!tilesHome()) {
		_inputEnabled = true;
		return true;
	}

	MessageQueue *queue = copyQueue(sceneQueue(g_ngi->_currentScene, kPreResultQueue), 0);
	Command *first = queueCommand(queue, 0);

	first->_parentId = _taskId;

	AlbumPiece *corner = firstTile();

	first->_x = static_cast<int>(corner->_x);
	first->_y = static_cast<int>(corner->_y);

	const Common::Point origin = sceneAni(_taskId)->getMovement(first->_messageNum)->_prevStatic->getSomeXY();

	first->_x += origin.x;
	first->_y += origin.y;

	queueSetParentIdAll(queue, _taskId);
	moveTiles(kHideX);
	queue->next();

	return true;
}

AlbumOverlay *createAlbumPuzzle15(Dispatcher *dispatcher, int piece, int size) {
	return new AlbumPuzzle15(dispatcher, piece, size);
}

} // End of namespace Mdream

} // End of namespace NGI
