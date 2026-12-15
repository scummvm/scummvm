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

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_26 = 326,
	PIC_SC26_CELL_01 = 851,
	PIC_SC26_CELL_02 = 852,
	PIC_SC26_CELL_03 = 853,
	PIC_SC26_CELL_04 = 854,
	PIC_SC26_CELL_05 = 855,
	PIC_SC26_CELL_06 = 856,
	PIC_SC26_CELL_07 = 857,
	PIC_SC26_CELL_08 = 858,
	PIC_SC26_CELL_09 = 859,
	PIC_SC26_CELL_10 = 860,
	SND_26_002 = 7252
};

// the logic variable Звонок (bell) and its states Дверь_не_открывается, Дверь_открывается
const char kVarZvonok[] = "\xC7\xE2\xEE\xED\xEE\xEA";
const char kStateDverNeOtkryvaetsya[] = "\xC4\xE2\xE5\xF0\xFC_\xED\xE5_\xEE\xF2\xEA\xF0\xFB\xE2\xE0\xE5\xF2\xF1\xFF";
const char kStateDverOtkryvaetsya[] = "\xC4\xE2\xE5\xF0\xFC_\xEE\xF2\xEA\xF0\xFB\xE2\xE0\xE5\xF2\xF1\xFF";

const int kCellCount = 10;

// the pictures of the tiles (48294C)
const int kCellPictures[kCellCount] = {
	PIC_SC26_CELL_01, PIC_SC26_CELL_02, PIC_SC26_CELL_03, PIC_SC26_CELL_04, PIC_SC26_CELL_05,
	PIC_SC26_CELL_06, PIC_SC26_CELL_07, PIC_SC26_CELL_08, PIC_SC26_CELL_09, PIC_SC26_CELL_10
};

// the directions of the keypad: 8 up, 6 right, 2 down, 4 left
const int kUp = 8;

// How long the solved puzzle stays before the door scene (7D0)
const int kSolvedTime = 2000;

// One tile of the puzzle, a ring selector of the rotation with the pixels of its picture
class Cell : public Ring {
public:
	int _pictureId; // +24
	Common::Array<byte> _visited; // +32: one byte for every pixel, set when the pixel was moved
	const Bitmap *_pixels = nullptr; // +48
	PictureObject *_picture = nullptr; // +52

	// scene26_cell_ctor (40DFB0)
	explicit Cell(int pictureId);
	// scene26_cell_init (40E0B0)
	bool init(Scene *scene);
	// scene26_cell_shuffle (40E230)
	void shuffle();
	// scene26_cell_rotate (40E260)
	void rotate(bool clockwise);
	// scene26_cell_isHit (40E390)
	bool isHit() const;

private:
	// scene26_cell_swap4 (40E310): the pixel (x, y) goes to (destX, destY), then the one there goes on
	void swap4(Common::Array<uint32> &memory, int x, int y, int destX, int destY, bool clockwise);
};

Cell::Cell(int pictureId) : _pictureId(pictureId) {
	_items.push_back(8);
	_items.push_back(6);
	_items.push_back(2);
	_items.push_back(4);
}

bool Cell::init(Scene *scene) {
	_picture = scene->findPictureObjectById(static_cast<int16>(_pictureId), 0);

	if (!_picture)
		return false;

	_pixels = _picture->_picture->getPixelData();

	if (!_pixels)
		return false;

	_visited.clear();
	_visited.resize(_pixels->_width * _pixels->_height);

	shuffle();

	return true;
}

void Cell::shuffle() {
	const int turns = g_ngi->_rnd.getRandomNumber(32767) % 4;

	for (int i = 0; i < turns; i++)
		rotate(true);
}

void Cell::swap4(Common::Array<uint32> &memory, int x, int y, int destX, int destY, bool clockwise) {
	const int width = _pixels->_width;
	const int height = _pixels->_height;
	const int source = x + y * width;
	const int dest = destX + destY * width;

	// guard: the original works on tiles that are square, the indices of other sizes leave the image
	if (source < 0 || source >= static_cast<int>(memory.size()) || dest < 0 || dest >= static_cast<int>(memory.size()))
		return;

	if (_visited[source] || (x == destX && y == destY))
		return;

	const uint32 pixel = memory[source];

	_visited[source] = 1;

	if (clockwise)
		swap4(memory, destX, destY, destY, width - destX - 1, true);
	else
		swap4(memory, destX, destY, height - destY - 1, destX, false);

	memory[dest] = pixel;
}

void Cell::rotate(bool clockwise) {
	Graphics::ManagedSurface *surface = _pixels->_surface;
	const int width = _pixels->_width;
	const int height = _pixels->_height;

	// guard: the original does not test the pixels
	if (!surface || width <= 0 || height <= 0)
		return;

	// the pixels of the original are in the order of a DIB: the bottom row first
	Common::Array<uint32> memory(width * height);

	for (int row = 0; row < height; row++)
		memcpy(memory.data() + width * (height - 1 - row), surface->getBasePtr(0, row), 4 * width);

	if (clockwise) {
		for (int i = 0; i < width; i++) {
			for (int j = 0; j < height; j++)
				swap4(memory, i, j, j, width - i - 1, true);
		}

		next();
	} else {
		for (int k = 0; k < width; k++) {
			for (int m = 0; m < height; m++)
				swap4(memory, k, m, height - m - 1, k, false);
		}

		prev();
	}

	for (int row = 0; row < height; row++)
		memcpy(surface->getBasePtr(0, row), memory.data() + width * (height - 1 - row), 4 * width);

	memset(_visited.data(), 0, _visited.size());
}

bool Cell::isHit() const {
	return _picture->hit(g_ngi->_mouseVirtX, g_ngi->_mouseVirtY);
}

// the puzzle (vtable 482988): ten tiles that have to be turned up
class Sc26Puzzle : public SceneObject {
public:
	Cell *_cells[kCellCount]; // +8
	int _timer = 0; // +48
	bool _solved = false; // +52

	// scene26_puzzle_ctor (40E3C0)
	Sc26Puzzle();
	// scene26_puzzle_dtor (40E470)
	~Sc26Puzzle() override;
	// scene26_puzzle_init (40E500)
	bool init(Scene *scene) override;
	// scene26_puzzle_onFrame (40E540)
	void update(int ms) override;
	// scene26_puzzle_onLDown (40E570)
	void onLeftDown() override;
	// scene26_puzzle_onRDown (40E580)
	void onRightDown() override;

	// scene26_puzzle_click (40E590)
	void click(bool clockwise);
	// scene26_puzzle_isSolved (40E5F0)
	bool isSolved() const;
	// scene26_puzzle_finish (40E620)
	void finish();
};

Sc26Puzzle::Sc26Puzzle() {
	for (int i = 0; i < kCellCount; i++)
		_cells[i] = new Cell(kCellPictures[i]);
}

Sc26Puzzle::~Sc26Puzzle() {
	for (int i = 0; i < kCellCount; i++)
		delete _cells[i];
}

bool Sc26Puzzle::init(Scene *scene) {
	if (!SceneObject::init(scene))
		return false;

	for (int i = 0; i < kCellCount; i++) {
		if (!_cells[i]->init(scene))
			return false;
	}

	return true;
}

void Sc26Puzzle::update(int ms) {
	if (!_solved)
		return;

	_timer += ms;

	if (static_cast<uint>(_timer) >= static_cast<uint>(kSolvedTime))
		finish();
}

void Sc26Puzzle::onLeftDown() {
	if (!_solved)
		click(true);
}

void Sc26Puzzle::onRightDown() {
	if (!_solved)
		click(false);
}

void Sc26Puzzle::click(bool clockwise) {
	for (int i = 0; i < kCellCount; i++) {
		if (!_cells[i]->isHit())
			continue;

		Popovich::sound_playById(SND_26_002, 0, 0, -1);

		_cells[i]->rotate(clockwise);

		if (isSolved())
			_solved = true;
	}
}

bool Sc26Puzzle::isSolved() const {
	for (int i = 0; i < kCellCount; i++) {
		if (_cells[i]->getCurrent() != kUp)
			return false;
	}

	return true;
}

void Sc26Puzzle::finish() {
	logicVar_setState(kVarZvonok, kStateDverOtkryvaetsya);

	Popovich::gameLoaderPreloadScene(SC_26, SC_26);
}

}

// scene26_initScene (40DDC0)
void scene26_initScene(Scene *scene, const Entrance &entrance) {
	if (!logicVar_isState(kVarZvonok, kStateDverNeOtkryvaetsya))
		return;

	sceneObjects().push_back(new Sc26Puzzle());
}

} // End of namespace Dobrynya

} // End of namespace NGI
