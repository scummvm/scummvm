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
	kStartPaintMessage = 900,
	kResultQueue = 263,
	kFilmHideQueue = 909,
	kLargeMovement = 237,
	kPaintObject = 325,
	kFilmHintMovement = 326,
	kHideX = -1000,
	kPictureCenterX = 407,
	kPictureCenterY = 218,
	kFilmRows = 6,
	kFilmStepY = 85,
	kSwatches = 20,
	kUnpaintedColour = 230
};

static AniObject *sceneAni(int id) {
	return sceneAniObject(g_ngi->_currentScene, id);
}

// Movement_unload (4125E0) and Movement_load_data (412590)
void reloadMovement(Movement *movement) {
	for (uint i = 0; i < movement->_phases.size(); i++) {
		if (movement->_phases[i])
			movement->_phases[i]->unload();
	}

	if (movement->_prevStatic)
		static_cast<Phase *>(movement->_prevStatic)->unload();
}

void setPhaseDib(Phase *phase, const Dib &dib) {
	Bitmap *bitmap = const_cast<Bitmap *>(phase->getPixelData());
	Bitmap *encoded = encodeBitmap(dib);

	bitmap->_dib = encoded->_dib;
	bitmap->_type = encoded->_type;
	bitmap->_dataSize = encoded->_dataSize;

	delete encoded;
}

static int signedColour(byte pixel) {
	return static_cast<int8>(pixel);
}

// AlbumPaint_ctor (4074A0)
AlbumPaint::AlbumPaint(Dispatcher *dispatcher, int index) : AlbumGame(dispatcher), _brush(nullptr), _down(-1, -1),
		_colour(0), _large(nullptr), _picture(nullptr) {
	memset(_regions, 0, sizeof(_regions));
	memset(_paints, 0, sizeof(_paints));

	_kind = 2;

	copyQueue(sceneQueue(g_ngi->_currentScene, kFilmHideQueue), 0)->next();

	PictureObject *brushFile = albumLoadPicture("brush.dib");

	_brush = new AlbumPiece(decodeBitmap(*brushFile->_picture->getPixelData()), 0);
	delete brushFile;

	dispatchKind(kStartPaintMessage);

	const Common::Point cursor = cursorPos();
	const bool cursorShown = CursorMan.isVisible();

	_brush->_x = cursor.x - 2;
	_brush->_y = cursor.y;
	CursorMan.showMouse(false);

	_taskId = albumTaskId(index);
	_film->_slots.clear();
	_film->_slots.resize(kSwatches);

	AniObject *paint = sceneAni(kPaintObject);
	Movement *swatches = paint->getMovement(kFilmHintMovement);

	swatches->gotoFirstFrame();

	_colour = signedColour(phaseDib(swatches->getPhase(swatches->_curFrame)).pixel(41, 41));

	Dib brushDib = _brush->_dib;

	replaceColor(brushDib, 1, _colour);
	_brush->setDib(brushDib);

	_pieces.resize(kSwatches);

	int x = 0 + 41 + 1;
	int y = 0 - 85 + 85 + 1;

	for (int i = 0; i < kSwatches; i++) {
		if (i > 1 && !((i - 1) % (kFilmRows - 1))) {
			const int count = _film->_slots.size();
			const int first = _film->_first;

			if (count - kFilmRows + 1 > first) {
				int steps = count - first - kFilmRows + 1;

				if (steps >= kFilmRows - 1)
					steps = kFilmRows - 1;

				_film->scrollBy(-steps, false, nullptr);
				_film->bounce(steps > 0 ? -1 : 1, false, nullptr);
			}

			y += kFilmStepY * (1 - kFilmRows);

			const int rest = _pieces.size() % (kFilmRows - 1);

			if (static_cast<int>(_pieces.size()) - rest < i)
				y += kFilmStepY * (kFilmRows - rest - 1);
		}

		AlbumPiece *piece;

		if (i) {
			piece = new AlbumPiece(phaseDib(swatches->getPhase(swatches->_curFrame)), 0);
			_pieces[i] = piece;
			swatches->setNext(nullptr, nullptr);
		} else {
			piece = new AlbumPiece(phaseDib(swatches->_prevStatic), 0);
			_pieces[0] = piece;
		}

		_film->dropThumb(x, y, piece, this);

		y += kFilmStepY;
	}

	for (int pass = 0; pass < 256 / kFilmRows + 1; pass++) {
		const int first = _film->_first;

		if (first > 0) {
			const int steps = MIN(kFilmRows - 1, first);

			_film->scrollBy(steps, false, nullptr);
			_film->bounce(steps < 0 ? -1 : 1, false, nullptr);
		}
	}

	setup();
	_inputEnabled = true;

	CursorMan.showMouse(cursorShown);
}

// AlbumPaint_dtor (407A80)
AlbumPaint::~AlbumPaint() {
	delete _picture;

	if (_large)
		reloadMovement(_large);

	delete _brush;
}

// sub_404860 and the picture and the brush
void AlbumPaint::render() {
	AlbumGame::render();

	if (!_closing)
		albumDrawPicture(_picture);

	albumDrawPicture(_brush);
}

// AlbumPaint_setup (407B30)
void AlbumPaint::setup() {
	delete _picture;
	_picture = nullptr;

	if (_large)
		reloadMovement(_large);

	_large = sceneAni(_taskId)->getMovement(kLargeMovement);
	_large->gotoFirstFrame();

	Phase *first = _large->getPhase(_large->_curFrame);
	const Dims size = first->getDimensions();
	const int originX = kPictureCenterX - size.x / 2;
	const int originY = kPictureCenterY - size.y / 2;

	first->_x = originX;
	first->_y = originY;

	Dib outline = phaseDib(_large->_prevStatic);

	outline._flags = paletteWhite() | 0x1000000;
	_picture = new AlbumPiece(outline, 0);
	_picture->_x = originX;
	_picture->_y = originY;

	for (int i = 0; i < 256; i++) {
		_regions[i] = -1;
		_paints[i] = -1;
	}

	const int black = paletteBlack();
	const int white = paletteWhite();
	int used[256];

	memset(used, 0, sizeof(used));
	markUsedColors(phaseDib(first), used);

	int number = 0;

	for (int colour = 0; colour < 256; colour++) {
		if (colour != black && white != colour && used[colour]) {
			_regions[number] = colour;
			_paints[number] = kUnpaintedColour;
			number++;
		}
	}
}

// AlbumPaint_mouseUp (407E60)
bool AlbumPaint::mouseUp(const Common::Point &pos) {
	if (!_inputEnabled)
		return true;

	if (_down == pos)
		_down = Common::Point(-1, -1);

	const int x = static_cast<int>(_brush->_x);
	const int y = static_cast<int>(_brush->_y);

	_brush->_x = -1000;
	_brush->_y = -1000;

	const bool result = AlbumGame::mouseUp(pos);

	_brush->_x = x;
	_brush->_y = y;

	return result;
}

// AlbumPaint_mouseDown (407F00)
bool AlbumPaint::mouseDown(const Common::Point &pos) {
	if (!_inputEnabled)
		return true;

	_down = pos;

	const bool result = AlbumGame::mouseDown(pos);
	Phase *first = _large->getPhase(_large->_curFrame);
	const Dib firstDib = phaseDib(first);
	const int px = pos.x - first->_x;
	const int py = pos.y - first->_y;
	const bool hit = px >= 0 && py >= 0 && px < firstDib._width && py < firstDib._height && firstDib.pixel(px, py) != paletteWhite();

	if (_closing || _grabbed || !hit) {
		if (_grabbed) {
			const int colour = signedColour(_grabbed->_dib.pixel(41, 41));
			const int old = _colour;

			_colour = colour;

			if (old != colour) {
				Dib dib = _brush->_dib;

				replaceColor(dib, old, colour);
				_brush->setDib(dib);
			}
		}

		return result;
	}

	const byte region = firstDib.pixel(px, py);
	const uint32 rgb = g_ngi->_globalPalette->pal[region];
	const int sum = static_cast<int8>(rgb & 0xFF) + static_cast<int8>((rgb >> 8) & 0xFF) + static_cast<int8>((rgb >> 16) & 0xFF);

	if (sum) {
		Dib mask = firstDib;
		Dib paint = _picture->_dib;

		recolorByPick(mask, _colour, pos.x - static_cast<int>(_picture->_x), pos.y - static_cast<int>(_picture->_y), &paint);
		_picture->setDib(paint);

		int slot = 0;

		while (slot < 256 && _regions[slot] != -1 && _regions[slot] != region)
			slot++;

		if (slot < 256) {
			_regions[slot] = region;
			_paints[slot] = _colour;
		}
	}

	return result;
}

// AlbumPaint_mouseMove (4080A0)
bool AlbumPaint::mouseMove(const Common::Point &pos) {
	_brush->_x = pos.x - 2;
	_brush->_y = pos.y;

	return AlbumGame::mouseMove(pos);
}

// sub_408290, sub_405D60: the build of 1999 puts the brush picture back here
bool AlbumPaint::showResult() {
	if (czechRules()) {
		resetBrush(true);
		return true;
	}

	if (static_cast<int>(_picture->_x) < -100)
		sceneAni(_taskId)->show2(0, 0, -1, -1);

	return true;
}

// sub_4082D0, sub_405E40: the build of 1999 checks the game of the task 322 here
void AlbumPaint::autoCheck() {
	if (czechRules()) {
		if (_taskId == 322)
			isSolved();
		else
			resetBrush(false);

		return;
	}

	if (static_cast<int>(_picture->_x) >= -100)
		return;

	_picture->_x += -kHideX;
	_picture->_y -= 0;

	AniObject *task = sceneAni(_taskId);

	aniSetQueue(task, nullptr);
	task->hide();

	if (_large) {
		reloadMovement(_large);
		_large->gotoFirstFrame();

		Phase *first = _large->getPhase(_large->_curFrame);
		const Dims size = first->getDimensions();

		first->_x = kPictureCenterX - size.x / 2;
		first->_y = kPictureCenterY - size.y / 2;
	}
}

// the picture that the brush draws comes back, the object of the task is hidden (1999)
void AlbumPaint::resetBrush(bool stop) {
	if (static_cast<int>(_picture->_x) >= -100)
		return;

	_picture->_x += -kHideX;
	_picture->_y -= 0;

	AniObject *task = sceneAni(_taskId);

	aniSetQueue(task, nullptr);

	if (stop)
		aniStopMovement(task);

	task->hide();

	if (_large) {
		_large->gotoFirstFrame();

		Phase *first = _large->getPhase(_large->_curFrame);
		const Dims size = first->getDimensions();

		first->_x = kPictureCenterX - size.x / 2;
		first->_y = kPictureCenterY - size.y / 2;
	}
}

// AlbumPaint_checkSolved (4083D0)
bool AlbumPaint::isSolved() {
	_inputEnabled = false;

	int count = 0;

	while (count < 256 && _regions[count] != -1)
		count++;

	const bool visible = static_cast<int>(_picture->_x) > -100;

	if (visible) {
		Phase *first = _large->getPhase(_large->_curFrame);
		Dib dib = phaseDib(first);

		remapColors(dib, count, _regions, _paints);
		setPhaseDib(first, dib);
	}

	MessageQueue *queue = copyQueue(sceneQueue(g_ngi->_currentScene, kResultQueue), 0);

	aniSetQueue(sceneAni(_taskId), nullptr);

	Command *first = queueCommand(queue, 0);

	first->_parentId = _taskId;

	if (static_cast<int>(_picture->_x) < -100)
		_picture->_x += -kHideX;

	const Common::Point origin = _large->_prevStatic->getSomeXY();

	first->_x = static_cast<int>(_picture->_x) + origin.x;
	first->_y = static_cast<int>(_picture->_y) + origin.y;
	_picture->_x += kHideX;
	queueCommand(queue, 2)->_parentId = _taskId;

	rt()->_modalRunning = true;

	if (_taskId == 322 && !_track18Started) {
		_dispatcher->env()->cdPlayTrack(18);
		_track18Started = true;
	}

	queue->addCommandToEnd(newCommand(0, 17, 3100, 0, 0, 0, 0, 0, 0, 0));
	queue->next();
	rt()->updateFrame();

	if (visible) {
		_large->gotoFirstFrame();
		_large->setNext(nullptr, nullptr);

		do {
			Phase *phase = _large->getPhase(_large->_curFrame);
			Dib dib = phaseDib(phase);

			remapColors(dib, count, _regions, _paints);
			setPhaseDib(phase, dib);
		} while (_large->setNext(nullptr, nullptr));
	}

	if (_taskId == 950)
		sceneAni(950)->_initialCounter = 12;

	_large->gotoFirstFrame();
	rt()->_modalRunning = false;
	_inputEnabled = true;

	return true;
}

AlbumOverlay *createAlbumPaint(Dispatcher *dispatcher, int piece) {
	return new AlbumPaint(dispatcher, piece);
}

} // End of namespace Mdream

} // End of namespace NGI
