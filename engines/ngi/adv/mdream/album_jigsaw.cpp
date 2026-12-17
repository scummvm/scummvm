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
	kStartPuzzleMessage = 899,
	kResultQueue = 263,
	kPreResultQueue = 628,
	kFilmHideQueue = 909,
	kLargeMovement = 237,
	kHideX = -1000,
	kFilmRows = 6,
	kGames = 9,
	kPieces = 9,
	kPiecesInRow = 3,
	kTableX = 220,
	kTableY = 80,
	kTopWinTrack = 18
};

// lpString (44E4A0): the pictures of the game, the colours of the pieces
static const char *const kColourFiles[kGames] = {
	"lbear_2.dib", "dbear_2.dib", "sq_2.dib", "stump_2.dib", "wolf_2.dib", "voron_2.dib", "koz2_2.dib", "mush_2.dib",
	"koz1_2.dib"
};

// off_44E4C8: the pictures with the black lines between the pieces
static const char *const kMaskFiles[kGames] = {
	"lbear_1.dib", "dbear_1.dib", "sq_1.dib", "stump_1.dib", "wolf_1.dib", "voron_1.dib", "koz2_1.dib", "mush_1.dib",
	"koz1_1.dib"
};

static AniObject *sceneAni(int id) {
	return sceneAniObject(g_ngi->_currentScene, id);
}

static int pieceX(const AlbumPiece *piece) {
	return static_cast<int>(piece->_x);
}

static int pieceY(const AlbumPiece *piece) {
	return static_cast<int>(piece->_y);
}

// AlbumJigsaw_ctor (408710)
AlbumJigsaw::AlbumJigsaw(Dispatcher *dispatcher, int index) : AlbumGame(dispatcher), _large(nullptr) {
	const bool cursorShown = CursorMan.isVisible();

	CursorMan.showMouse(false);

	_kind = 4;
	dispatchKind(kStartPuzzleMessage);

	_taskId = albumTaskId(index);
	_large = sceneAni(_taskId)->getMovement(kLargeMovement);

	_film->_slots.clear();
	_film->_slots.resize(kFilmRows * ((kFilmRows + 9) / kFilmRows));

	build(kPieces);

	_inputEnabled = true;
	CursorMan.showMouse(cursorShown);

	copyQueue(sceneQueue(g_ngi->_currentScene, kFilmHideQueue), 0)->next();
}

// AlbumJigsaw_setup (408AB0)
void AlbumJigsaw::build(int count) {
	redraw();

	_pieces.clear();
	_pieces.resize(count);

	const int index = albumTaskIndex(_taskId);

	if (index >= kGames) {
		warning("AlbumJigsaw: no pictures for the object %d", _taskId);
		_pieces.clear();
		return;
	}

	PictureObject *colourFile = albumLoadPicture(kColourFiles[index]);
	PictureObject *maskFile = albumLoadPicture(kMaskFiles[index]);

	if (!colourFile || !maskFile) {
		warning("AlbumJigsaw: the pictures of the object %d are missing", _taskId);
		delete colourFile;
		delete maskFile;
		_pieces.clear();
		return;
	}

	const Dib colours = decodeBitmap(*colourFile->_picture->getPixelData());
	const Dib mask = decodeBitmap(*maskFile->_picture->getPixelData());
	Common::Point seed(10, 10);
	int column = 0;
	int row = 0;

	for (int i = 0; i < count; i++) {
		Common::Point origin;
		const Dib dib = extractRegion(mask, colours, &seed, &origin);
		AlbumPiece *piece = new AlbumPiece(dib, i);

		_pieces[i] = piece;
		piece->_x = origin.x;
		piece->_y = origin.y;

		if (column) {
			Link link;

			link._first = i - 1;
			link._second = i;
			link._dx = pieceX(piece) - pieceX(_pieces[i - 1]);
			link._dy = pieceY(piece) - pieceY(_pieces[i - 1]);
			_links.push_back(link);
		}

		if (row) {
			Link link;

			link._first = i - kPiecesInRow;
			link._second = i;
			link._dx = pieceX(piece) - pieceX(_pieces[i - kPiecesInRow]);
			link._dy = pieceY(piece) - pieceY(_pieces[i - kPiecesInRow]);
			_links.push_back(link);
		}

		if (++column == kPiecesInRow) {
			const AlbumPiece *top = _pieces[i - 2];

			row++;
			column = 0;
			seed.x = pieceX(top) + 10;
			seed.y = pieceY(top) + top->_dib._height + 10;
		}
	}

	for (int i = 0; i < count; i++) {
		int x = pieceX(_pieces[i]);
		int y = pieceY(_pieces[i]);

		x += _dispatcher->env()->crtRand() % 300 + 150;

		if (kTableX > x)
			x = kTableX + 10;

		if (x > 600)
			x = kTableX + 10;

		y += _dispatcher->env()->crtRand() % 300 + 50;

		if (kTableY > y)
			y = kTableY + 10;

		if (y > 450)
			y = kTableY + 10;

		_pieces[i]->_x = x;
		_pieces[i]->_y = y;
	}

	delete maskFile;
	delete colourFile;
}

// AlbumJigsaw_restart (408F00)
void AlbumJigsaw::setup() {
	const bool cursorShown = CursorMan.isVisible();

	CursorMan.showMouse(false);
	_inputEnabled = false;
	_links.clear();

	for (uint i = 0; i < _pieces.size(); i++) {
		const int first = _film->_first;

		if (first > 0) {
			const int steps = MIN(kFilmRows - 1, first);

			_film->scrollBy(steps, false, nullptr);
			_film->bounce(steps < 0 ? -1 : 1, false, nullptr);
		}
	}

	freePieces();

	_large = sceneAni(_taskId)->getMovement(kLargeMovement);
	build(kPieces);
	_inputEnabled = true;
	CursorMan.showMouse(cursorShown);
}

// AlbumJigsaw_mouseUp (409100)
bool AlbumJigsaw::mouseUp(const Common::Point &pos) {
	if (!_inputEnabled)
		return true;

	AlbumPiece *grabbed = _grabbed;

	if (!grabbed)
		return AlbumGame::mouseUp(pos);

	AlbumGame::mouseUp(pos);

	int snapX = -1;
	int snapY = -1;
	int best = 1000;

	for (uint i = 0; i < _links.size(); i++) {
		const Link &link = _links[i];

		if (grabbed->_index == link._first) {
			for (uint j = 0; j < _pieces.size(); j++) {
				const AlbumPiece *piece = _pieces[j];

				if (piece->_index != link._second)
					continue;

				const int dx = ABS(pieceX(piece) - link._dx - pieceX(grabbed));
				const int dy = ABS(pieceY(piece) - link._dy - pieceY(grabbed));

				if (dx < 8 && dy < 8 && best > dx + dy) {
					best = dx + dy;
					snapX = pieceX(piece) - link._dx;
					snapY = pieceY(piece) - link._dy;
				}
			}
		}

		if (link._second == grabbed->_index) {
			for (uint j = 0; j < _pieces.size(); j++) {
				const AlbumPiece *piece = _pieces[j];

				if (piece->_index != link._first)
					continue;

				const int dx = ABS(pieceX(grabbed) - link._dx - pieceX(piece));
				const int dy = ABS(pieceY(grabbed) - link._dy - pieceY(piece));

				if (dx < 8 && dy < 8 && best > dx + dy) {
					best = dx + dy;
					snapX = link._dx + pieceX(piece);
					snapY = link._dy + pieceY(piece);
				}
			}
		}
	}

	if (snapX > 0) {
		grabbed->_x = snapX;
		grabbed->_y = snapY;
	}

	// sub_406A20: the check waits for its timer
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

// AlbumJigsaw_mouseDown (4093C0)
bool AlbumJigsaw::mouseDown(const Common::Point &pos) {
	if (_inputEnabled)
		return AlbumGame::mouseDown(pos);

	return true;
}

// AlbumJigsaw_mouseMove (4093F0)
bool AlbumJigsaw::mouseMove(const Common::Point &pos) {
	if (!_inputEnabled)
		return true;

	return AlbumGame::mouseMove(pos);
}

bool AlbumJigsaw::joined() const {
	for (uint i = 0; i < _links.size(); i++) {
		const Link &link = _links[i];
		const AlbumPiece *first = nullptr;
		const AlbumPiece *second = nullptr;

		for (uint j = 0; j < _pieces.size(); j++) {
			if (_pieces[j]->_index == link._first)
				first = _pieces[j];

			if (_pieces[j]->_index == link._second)
				second = _pieces[j];
		}

		// the exe reads the pieces it did not find from the stack
		if (!first || !second)
			return false;

		if (pieceX(second) - link._dx != pieceX(first) || link._dy != pieceY(second) - pieceY(first))
			return false;
	}

	return true;
}

AlbumPiece *AlbumJigsaw::cornerPiece() const {
	AlbumPiece *corner = _pieces[0];

	for (uint i = 1; i < _pieces.size(); i++) {
		if (pieceX(corner) >= pieceX(_pieces[i]) && pieceY(corner) >= pieceY(_pieces[i]))
			corner = _pieces[i];
	}

	return corner;
}

void AlbumJigsaw::movePieces(int dx) {
	for (uint i = 0; i < _pieces.size(); i++)
		_pieces[i]->_x += dx;
}

void AlbumJigsaw::startResult(MessageQueue *queue) {
	const AlbumPiece *corner = cornerPiece();
	const Common::Point origin = _large->_prevStatic->getSomeXY();
	Command *first = queueCommand(queue, 0);

	first->_x = pieceX(corner) + origin.x;
	first->_y = pieceY(corner) + origin.y;
}

// AlbumJigsaw_checkSolved (4095E0)
bool AlbumJigsaw::isSolved() {
	if (czechRules())
		disarmCheck();

	if (!joined() || _pieces.empty()) {
		_inputEnabled = true;
		return false;
	}

	if (pieceX(_pieces[0]) < -100)
		movePieces(-kHideX);

	MessageQueue *queue = copyQueue(sceneQueue(g_ngi->_currentScene, kResultQueue), 0);

	aniSetQueue(sceneAni(_taskId), nullptr);
	queueCommand(queue, 0)->_parentId = _taskId;
	startResult(queue);
	queueCommand(queue, 2)->_parentId = _taskId;
	movePieces(kHideX);

	if (_taskId == 322 && !_track18Started) {
		_dispatcher->env()->cdPlayTrack(kTopWinTrack);
		_track18Started = true;
	}

	queue->addCommandToEnd(newCommand(0, 17, 3100, 0, 0, 0, 0, 0, 0, 0));

	if (_taskId == 950)
		sceneAni(950)->_initialCounter = 12;

	queue->next();

	return true;
}

// AlbumJigsaw_showResult (409960)
bool AlbumJigsaw::showResult() {
	if (!joined() || _pieces.empty()) {
		_inputEnabled = true;
		return false;
	}

	if (pieceX(_pieces[0]) < -100)
		movePieces(-kHideX);

	MessageQueue *queue = copyQueue(sceneQueue(g_ngi->_currentScene, kPreResultQueue), 0);

	startResult(queue);
	queueSetParentIdAll(queue, _taskId);
	movePieces(kHideX);
	queue->next();

	return true;
}

AlbumOverlay *createAlbumJigsaw(Dispatcher *dispatcher, int piece) {
	return new AlbumJigsaw(dispatcher, piece);
}

} // End of namespace Mdream

} // End of namespace NGI
