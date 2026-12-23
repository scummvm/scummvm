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


#include "common/system.h"
#include "common/events.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/album.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/rules.h"

namespace NGI {

namespace Mdream {

enum {
	kAlbumScene = 232,
	kFilmRows = 6,
	kDropLeft = 43,
	kFilmStepX = 0,
	kFilmStepY = 85,
	kFrameMs = 83
};

// g_albumTaskIds (44E488): the object of the picture of every game
static const uint16 kTaskIds[9] = { 950, 322, 952, 951, 955, 953, 949, 337, 948 };

// word_44E480: the movements of the buttons in BUTTONS
static const int kButtonMovements[3] = { 419, 420, 968 };

// the pictures of the buttons and of the buttons under the cursor (off_44E460, off_44E470)
static const char *const kButtonFiles[3] = { "04180419.sta", "04180420.sta", "04180435.sta" };
static const char *const kHoverFiles[3] = { "lampbut.dib", "clocpbut.dib", "book.dib" };

// dword_4511D8 and dword_451250: the places of the buttons and of the buttons under the cursor
static const int kButtonPos[3][2] = { { 429, 409 }, { 585, 342 }, { 222, 372 } };
static const int kHoverPos[3][2] = { { 422, 400 }, { 578, 334 }, { 206, 365 } };

// rc (451198): where the cursor shows the button under it
static const int kButtonRects[3][4] = { { 415, 400, 485, 460 }, { 485, 330, 625, 510 }, { 210, 365, 410, 505 } };

// stru_451100: the 3 x 3 cells of the pictures of the album
static const int kCellX[3] = { 261, 365, 469 };
static const int kCellY[3] = { 106, 187, 268 };
static const int kCellWidth = 95;
static const int kCellHeight = 72;

// dword_4511F8: where the picture of a game is shown
static const int kGamePos[9][2] = {
	{ 376, 306 }, { 366, 366 }, { 366, 296 }, { 436, 316 }, { 396, 316 }, { 506, 386 }, { 386, 256 }, { 396, 326 },
	{ 366, 276 }
};

static const Common::Point *g_testCursor = nullptr;

int albumTaskIndex(uint16 taskId) {
	for (int i = 0; i < 9; i++) {
		if (kTaskIds[i] == taskId)
			return i;
	}

	return 9;
}

uint16 albumTaskId(int index) {
	return kTaskIds[CLIP(index, 0, 8)];
}

Common::Point albumGamePos(int index) {
	const int slot = CLIP(index, 0, 8);

	// the sixth place is 50 pixels further left in the build of 1999
	if (czechRules() && slot == 5)
		return Common::Point(456, kGamePos[slot][1]);

	return Common::Point(kGamePos[slot][0], kGamePos[slot][1]);
}

PictureObject *albumLoadPicture(const char *name) {
	NGI::Scene *scene = g_ngi->_currentScene;

	g_ngi->_currArchive = scene->_libHandle.get();

	PictureObject *picture = new PictureObject(Common::Path(name), true);

	g_ngi->_currArchive = nullptr;

	// Texture_hit (40C6F0) loads the picture when it is first used
	picture->_picture->getPixelData();

	return picture;
}

void albumDrawPicture(PictureObject *picture) {
	picture->_picture->render(static_cast<int>(picture->_x), static_cast<int>(picture->_y), 0, 0);
}

bool albumPictureHit(PictureObject *picture, int x, int y) {
	const Bitmap *bitmap = picture->_picture->getPixelData();

	if (!bitmap)
		return false;

	const Dib dib = decodeBitmap(*bitmap);
	const int px = x - static_cast<int>(picture->_x);
	const int py = y - static_cast<int>(picture->_y);

	if (px < 0 || py < 0 || px >= dib._width || py >= dib._height)
		return false;

	return dib.pixel(px, py) != paletteWhite();
}

// ---- AlbumPiece ----

AlbumPiece::AlbumPiece(const Dib &dib, int index) : PictureObject(displayBitmap(dib)), _dib(dib), _index(index),
		_homeX(0), _homeY(0), _soundMessage(0) {
}

void AlbumPiece::setDib(const Dib &dib) {
	_dib = dib;

	delete _picture;
	_picture = new Texture(displayBitmap(dib));
}

// ---- FilmStrip ----

// FilmStrip_ctor (402EF0)
FilmStrip::FilmStrip() : _first(0) {
	_film = albumLoadPicture("film__.dib");
	_film->_z = 256;
	_film->_x = 41;
	_film->_y = -85;

	_elem = albumLoadPicture("elem1.dib");
	_elem->_z = 0;
}

FilmStrip::~FilmStrip() {
	delete _elem;
	delete _film;
}

// FilmStrip_draw (403000)
void FilmStrip::draw() {
	albumDrawPicture(_film);

	if (!_thumbs.empty()) {
		for (int i = -1; i < kFilmRows + 1; i++) {
			const int index = i + _first;

			if (index < static_cast<int>(_slots.size()) && index > -1) {
				Phase *phase = index < static_cast<int>(_thumbs.size()) ? _thumbs[index] : nullptr;

				if (!phase)
					continue;

				phase->_x = static_cast<int>(_film->_x) + 32;
				phase->_y = i * 85 + static_cast<int>(_film->_y) + 98;
				phase->render(-1, -1, 0, 0);
			}
		}
	}

	albumDrawPicture(_elem);
}

// FilmStrip_shift (4030E0)
void FilmStrip::shift(int dx, int dy, bool redraw, AlbumOverlay *overlay) {
	for (uint i = 0; i < _slots.size(); i++) {
		if (_slots[i]) {
			_slots[i]->_x += dx;
			_slots[i]->_y += dy;
		}
	}

	_film->_x += dx;
	_film->_y += dy;

	if (!redraw)
		return;

	if (overlay) {
		Scene *scene = static_cast<Scene *>(g_ngi->_currentScene);

		scene->draw();
		overlay->render();
		g_ngi->presentRect(0, 0, 640, 480);
	} else {
		rt()->updateFrame();
	}
}

// FilmStrip_scrollBy (4031A0, 401640 of 2004): the build of 2004 moves the strip in smaller steps
void FilmStrip::scrollBy(int steps, bool redraw, AlbumOverlay *overlay) {
	const int bigStep = rules2004() ? 5 : 17;
	int step = bigStep;
	int direction = -1;
	int stepY = kFilmStepY;
	int total = steps * kFilmStepY;

	if (total < 0) {
		step = -bigStep;
		direction = 1;
		stepY = -kFilmStepY;
	}

	if (!total)
		return;

	const int limit = ABS(step);
	const int rest = ABS(stepY - step);

	do {
		int part = stepY;

		if (rest > limit) {
			do {
				shift(0, step, redraw, overlay);
				part -= step;
			} while (ABS(part - step) > limit);
		}

		shift(kFilmStepX, part, redraw, overlay);
		_film->_x = _film->_x - kFilmStepX;
		_film->_y = _film->_y - stepY;
		_first += direction;
		total -= stepY;
	} while (total);
}

// FilmStrip_bounce (403300, 401760 of 2004): the build of 2004 shakes the strip less
void FilmStrip::bounce(int direction, bool redraw, AlbumOverlay *overlay) {
	const int bigStep = rules2004() ? 5 : 17;
	const int smallStep = rules2004() ? 2 : 9;
	int big = bigStep;
	int small = smallStep;

	if (direction < 0) {
		big = -bigStep;
		small = -smallStep;
	}

	shift(0, big, redraw, overlay);
	shift(0, -big, redraw, overlay);
	shift(0, -small, redraw, overlay);
	shift(0, small, redraw, overlay);
}

// FilmStrip_dropThumb (4033B0, 4017A0)
void FilmStrip::dropThumb(int x, int y, AlbumPiece *piece, AlbumGame *game) {
	if (!_film->isPointInside(x, y))
		return;

	for (int i = 0; i < static_cast<int>(_slots.size()); i++) {
		const int top = static_cast<int>(_film->_y);

		if (top + (i + 1) * 85 < y && top + 85 * (i + 2) > y) {
			const int slot = i + _first;

			if (czechRules() && slot >= 0 && slot < static_cast<int>(_slots.size())) {
				const Dims size = piece->_picture->getDimensions();

				piece->_x = 79 + 41 - size.x / 2;
				piece->_y = 134 + -85 + i * 85 - size.y / 2;

				if (!_slots[slot])
					_slots[slot] = piece;
				else if (game)
					game->placeBesideFilm(piece);
			} else if (slot >= 0 && slot < static_cast<int>(_slots.size()) && _slots[slot]) {
				piece->_x += 150;
			} else if (slot >= 0 && slot < static_cast<int>(_slots.size())) {
				const Dims size = piece->_picture->getDimensions();

				_slots[slot] = piece;
				piece->_x = 79 + 41 - size.x / 2;
				piece->_y = 134 + -85 + i * 85 - size.y / 2;
			}
		}
	}
}

// FilmStrip_hitTest (4034E0)
Phase *FilmStrip::hitTest(int x, int y) {
	Phase *phase = nullptr;

	if (_thumbs.empty() || !_film->isPointInside(x, y))
		return phase;

	const int top = static_cast<int>(_film->_y);

	for (int i = 0; i < static_cast<int>(_slots.size()); i++) {
		if (top + (i + 1) * 85 < y && top + 85 * (i + 2) > y) {
			const int index = i + _first;

			if (index) {
				if (index <= 7)
					phase = index < static_cast<int>(_thumbs.size()) ? _thumbs[index] : nullptr;
				else
					phase = nullptr;
			} else {
				phase = _thumbs[0];
			}
		}
	}

	return phase;
}

// ---- AlbumScreen ----

static AniObject *sceneAni(int id) {
	return sceneAniObject(g_ngi->_currentScene, id);
}

// AlbumScreen_ctor (4035A0)
AlbumScreen::AlbumScreen(Dispatcher *dispatcher) : _dispatcher(dispatcher), _kind(0), _closing(0), _buttonCount(3),
		_buttons(nullptr), _hovers(nullptr), _pressed(nullptr), _film(nullptr),
		_taskId(0), _inputEnabled(false), _track18Started(false) {
	_savedView = g_ngi->_sceneRect;
	_savedScene = g_ngi->_currentScene;
	g_ngi->_sceneRect = Common::Rect(0, 0, kScreenWidth - 1, kScreenHeight - 1);

	_dispatcher->env()->enterScene(kAlbumScene);

	_buttons = new PictureObject *[_buttonCount];
	_hovers = new PictureObject *[_buttonCount];

	for (int i = 0; i < _buttonCount; i++) {
		_buttons[i] = albumLoadPicture(kButtonFiles[i]);
		_buttons[i]->_x = kButtonPos[i][0];
		_buttons[i]->_y = kButtonPos[i][1];
	}

	for (int i = 0; i < _buttonCount; i++) {
		_hovers[i] = albumLoadPicture(kHoverFiles[i]);
		_hovers[i]->_x = kHoverPos[i][0];
		_hovers[i]->_y = kHoverPos[i][1];
	}

	_film = new FilmStrip();

	AniObject *clock = sceneAni(422);

	if (clock) {
		const Common::Point origin = clock->getMovement(256)->_prevStatic->getSomeXY();

		clock->show2(origin.x + 545, origin.y + 402, 256, -1);
		aniStartAnimEx(clock, 256, 0);
	}

	MessageQueue *queue = copyQueue(sceneQueue(g_ngi->_currentScene, 908), 0);

	queue->next();
	_dispatcher->env()->setPalette(1);
}

// AlbumScreen_dtor (403910)
AlbumScreen::~AlbumScreen() {
	delete _film;

	for (int i = 0; i < _buttonCount; i++) {
		delete _hovers[i];
		delete _buttons[i];
	}

	delete[] _hovers;
	delete[] _buttons;

	g_ngi->_sceneRect = _savedView;
	g_ngi->_currentScene = _savedScene;

	// the exe of 1999 hides the goats that were not played, with the scene back
	if (czechRules())
		_dispatcher->handle(new Message(0, 2999, 0, 0, 0, 0, 0, 0, 0), true);

	// the exe of 1999 does not show the pot again once the game was finished
	const bool potAllowed = !czechRules() || !_dispatcher->_finishedOnce;

	if (_dispatcher->_albumSolvedCount >= _dispatcher->albumGamesNeeded() && !_dispatcher->_potGiven && potAllowed && g_ngi->_currentScene->_sceneId == 288) {
		AniObject *pot = sceneAni(672);

		if (pot)
			pot->show2(362, 400, 673, -1);
	}

	if (_dispatcher->_albumResetsPalette)
		_dispatcher->env()->setPalette(1);
}

void AlbumScreen::dispatchKind(int kind) {
	_dispatcher->handle(new Message(0, kind, 0, 0, 0, 1, 0, 0, 0), true);
}

Common::Point AlbumScreen::cursorPos() const {
	if (g_testCursor)
		return *g_testCursor;

	return g_system->getEventManager()->getMousePos();
}

void AlbumScreen::setTestCursor(const Common::Point *pos) {
	g_testCursor = pos;
}

// the loops of the original run Scene_draw, the overlay, the shadow of the object and a flush
void AlbumScreen::modalFrame(AniObject *shadowObject) {
	Scene *scene = static_cast<Scene *>(g_ngi->_currentScene);
	Common::Event event;
	const uint32 start = g_system->getMillis();

	while (g_system->getEventManager()->pollEvent(event)) {
	}

	scene->draw();
	render();

	if (shadowObject)
		scene->drawShadow(shadowObject);

	g_ngi->presentRect(0, 0, kScreenWidth, kScreenHeight);
	rt()->updateAniObjects(scene);

	const int rest = start + kFrameMs - g_system->getMillis();

	if (rest > 0)
		g_system->delayMillis(rest);
}

void AlbumScreen::redraw() {
	g_ngi->_currentScene->draw();
	render();
	g_ngi->presentRect(0, 0, kScreenWidth, kScreenHeight);
}

// AlbumScreen_update (403AA0)
void AlbumScreen::render() {
	_film->draw();

	const Common::Point cursor = cursorPos();

	if (!_buttons)
		return;

	const bool overPiece = czechRules() && pieceAt(cursor);

	for (int i = 0; i < _buttonCount; i++) {
		albumDrawPicture(_buttons[i]);

		if (overPiece || _closing || !_inputEnabled || !_hovers || !Common::Rect(kButtonRects[i][0], kButtonRects[i][1], kButtonRects[i][2], kButtonRects[i][3]).contains(cursor))
			continue;

		AniObject *buttonsAni = sceneAni(418);

		if (!(buttonsAni->_flags & 1) || !buttonsAni->currMovement() || buttonsAni->currMovement()->_id != kButtonMovements[i])
			albumDrawPicture(_hovers[i]);
	}
}

bool AlbumScreen::pieceAt(const Common::Point &pos) const {
	return false;
}

// AlbumScreen_mouseDown (403BC0)
bool AlbumScreen::mouseDown(const Common::Point &pos) {
	if (!_inputEnabled)
		return true;

	for (int i = 0; i < _buttonCount; i++) {
		if (_buttons[i]->isPointInside(pos.x, pos.y))
			_pressed = _buttons[i];
	}

	return true;
}

// AlbumScreen_mouseUp (403C20)
bool AlbumScreen::mouseUp(const Common::Point &pos) {
	if (!_inputEnabled)
		return true;

	bool result = true;

	if (_closing) {
		int changed = -1;

		for (int i = 0; i < 9; i++) {
			const Common::Rect cell(kCellX[i % 3], kCellY[i / 3], kCellX[i % 3] + kCellWidth, kCellY[i / 3] + kCellHeight);

			if (cell.contains(pos)) {
				const uint16 task = kTaskIds[i];

				changed = _taskId != task;
				_taskId = task;
				break;
			}
		}

		if (changed >= 0) {
			AniObject *buttonsAni = sceneAni(418);

			aniSetQueue(buttonsAni, copyQueue(sceneQueue(g_ngi->_currentScene, 438), 0));

			while (!(buttonsAni->_flags & 1) && !g_ngi->shouldQuit())
				modalFrame(buttonsAni);

			do {
				modalFrame(buttonsAni);
			} while ((buttonsAni->_flags & 1) && !g_ngi->shouldQuit());

			_closing = 0;
			_buttons[2]->_x = kButtonPos[2][0];
			_buttons[2]->_y = kButtonPos[2][1];

			if (changed == 1) {
				for (int i = 0; i < 9; i++) {
					AniObject *task = sceneAni(kTaskIds[i]);

					if (task && (task->_flags & 4)) {
						aniSetQueue(task, nullptr);
						aniStopMovement(task);
						task->hide();
					}
				}

				setup();
			} else {
				showResult();
			}
		}
	} else {
		for (int i = 0; i < _buttonCount; i++) {
			if (_buttons[i] == _pressed && albumPictureHit(_buttons[i], pos.x, pos.y)) {
				result = buttonPressed(i);
				_pressed = nullptr;
			}
		}
	}

	return result;
}

// AlbumScreen_mouseMove (403E80)
bool AlbumScreen::mouseMove(const Common::Point &pos) {
	scrollFilm(pos);

	return true;
}

// a row of the strip at a time: the player can stop it, and the cursor is read again
void AlbumScreen::scrollPause() {
	g_system->delayMillis(2 * kFrameMs);
	rt()->queueEvents();
}

// the part of the mouse move handlers that scrolls the strip at the edges of the screen
void AlbumScreen::scrollFilm(const Common::Point &pos, bool holding) {
	if (pos.x >= 200)
		return;

	// wider than the 20 pixels of the original, hard to hit; kept at 20 to drop a piece in the end places
	const int edge = holding ? 20 : 40;
	const int bottom = kScreenHeight - edge;
	const int count = _film->_slots.size();

	if (pos.y >= edge) {
		if (pos.y > bottom && count - kFilmRows + 1 > _film->_first) {
			do {
				if (count - kFilmRows + 1 <= _film->_first)
					break;

				_film->scrollBy(-1, true, nullptr);
				scrollPause();

				if (cursorPos().x > 200)
					break;
			} while (cursorPos().y >= bottom);

			_film->bounce(-1, true, nullptr);
		}
	} else if (_film->_first > 0) {
		do {
			if (_film->_first <= 0)
				break;

			_film->scrollBy(1, true, nullptr);
			scrollPause();

			if (cursorPos().x > 200)
				break;
		} while (cursorPos().y <= edge);

		_film->bounce(1, true, nullptr);
	}
}

// AlbumGame_autoCheck (4050A0), vtable slot 5 of the screen is a null sub (4038E0)
void AlbumScreen::autoCheck() {
}

// AlbumScreen_buttonPressed (404060)
bool AlbumScreen::buttonPressed(int button) {
	bool result = true;

	if (button == 1) {
		AniObject *clock = sceneAni(422);

		aniStopMovementClearAnimEx(clock);

		const Common::Point origin = clock->getMovement(256)->_prevStatic->getSomeXY();

		clock->show2(origin.x + 545, origin.y + 402, 256, -1);
		aniStartAnimEx(clock, 256, 0);
	} else if (button == 2) {
		_closing = 1;

		AniObject *task = sceneAni(_taskId);

		if (task) {
			aniSetQueue(task, nullptr);
			task->hide();
		}
	}

	AniObject *buttonsAni = sceneAni(418);
	Movement *movement = button >= 0 && button < 3 ? buttonsAni->getMovement(kButtonMovements[button]) : nullptr;

	if (movement) {
		_buttons[button]->_x = -1000;
		_buttons[button]->_y = -1000;

		const Common::Point origin = movement->_prevStatic->getSomeXY();
		const int id = movement->_id;

		buttonsAni->show2(origin.x + kButtonPos[button][0], origin.y + kButtonPos[button][1], id, -1);
		aniStartMovement(buttonsAni, id, 0);

		while ((buttonsAni->_flags & 1) && !g_ngi->shouldQuit())
			modalFrame(buttonsAni);

		if (button != 2) {
			_buttons[button]->_x = kButtonPos[button][0];
			_buttons[button]->_y = kButtonPos[button][1];
		}
	}

	switch (button) {
	case 0:
		result = false;
		break;

	case 1:
		if (_taskId == 322 && (sceneAni(322)->_flags & 1)) {
			aniSetQueue(sceneAni(322), nullptr);
			_dispatcher->env()->cdQueueRandomTrack();
			_track18Started = false;
			showResult();
		} else if (isSolved() || _kind == 64) {
			if (!(_dispatcher->_albumSolvedMask & _kind)) {
				_dispatcher->_albumSolvedCount++;
				_dispatcher->_albumSolvedMask |= _kind;
			}
		}

		break;

	case 10: {
		const int first = _film->_first;

		if (first > 0) {
			const int steps = MIN(kFilmRows - 1, first);

			_film->scrollBy(steps, true, nullptr);
			_film->bounce(steps < 0 ? -1 : 1, true, nullptr);
		}

		break;
	}

	case 20: {
		const int count = _film->_slots.size();

		if (count - kFilmRows + 1 > _film->_first) {
			const int steps = MIN(count - _film->_first - kFilmRows + 1, kFilmRows - 1);

			_film->scrollBy(-steps, true, nullptr);
			_film->bounce(steps > 0 ? -1 : 1, true, nullptr);
		}

		break;
	}

	default:
		break;
	}

	return result;
}

bool AlbumScreen::isSolved() {
	return true;
}

bool AlbumScreen::showResult() {
	return true;
}

void AlbumScreen::setup() {
}

} // End of namespace Mdream

} // End of namespace NGI
