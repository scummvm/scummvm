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

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/deskacc/deskacc.h"
#include "director/deskacc/lesson.h"

namespace Director {

/*
 * MacDraw II Training, sections A, B and F. The scene is in c. Answers in e: 0 the user goes on,
 * for the other ones see the scenes. z is 1 while no pattern is chosen.
 */
class Eagle : public Lesson {
public:
	Eagle() : Lesson(12) {}

private:
	void play() override;

	void showText();
	void drawShape();
	void showDrawing();
	void drawLines();
	void fillShapes();
	void fillTriangles();
	void scrollOnce();
	void choosePattern();
	void showFilledOval();

	bool choosePatternAt(const Common::Point &pos);
	void chooseLastPattern();
	void setHint(int ticks, int x, int y) { Lesson::setHint(ticks, x, y, Common::StringArray(1, getString(0x210))); }

	// Shapes which can be selected and filled. 0 is none
	struct Item {
		Common::Rect rect;
		Shape shape;
		bool isFilled;
		uint64 pattern;
	};
	Common::Array<Item> _items;
	void addItem(const Common::Rect &rect, const Shape &shape);
	void fillItem(int num);
	int findItem(const Common::Point &pos) const;
	void drawItemHandles(int num) { drawHandles(inflate(_items[num].rect)); }
	static Common::Rect inflate(const Common::Rect &rect) { return Common::Rect(rect.left - 1, rect.top - 1, rect.right + 1, rect.bottom + 1); }
};

void openEagle() {
	Eagle().open();
}

void Eagle::play() {
	switch (_scene) {
	case 1:
	case 2:
	case 18:
	case 19:
		showText();
		break;
	case 3:
	case 13:
	case 23:
	case 26:
		drawShape();
		break;
	case 4:
	case 5:
	case 6:
	case 11:
	case 12:
	case 15:
	case 22:
		showDrawing();
		break;
	case 7:
		drawLines();
		break;
	case 8:
	case 9:
		fillShapes();
		break;
	case 14:
		fillTriangles();
		break;
	case 16:
		scrollOnce();
		break;
	case 17:
	case 24:
	case 25:
		choosePattern();
		break;
	case 20:
	case 21:
		showFilledOval();
		break;
	default:
		warning("Eagle::play(): Unhandled scene %d", _scene);
		break;
	}
}

// All but a part of the window dissolves, a picture and a text about this part appear, then the window comes back
void Eagle::showText() {
	static const struct {
		int scene;
		Common::Rect part, text, box;
	} kTexts[] = {
		{ 1, Common::Rect(1, 40, 27, 194), Common::Rect(192, 205, 434, 254), Common::Rect(179, 194, 445, 260) },
		{ 2, Common::Rect(26, 40, 508, 56), Common::Rect(164, 183, 414, 235), Common::Rect(150, 173, 427, 239) },
		{ 18, Common::Rect(1, 309, 27, 340), Common::Rect(80, 181, 364, 245), Common::Rect(63, 170, 371, 252) },
		{ 19, Common::Rect(1, 275, 27, 310), Common::Rect(112, 198, 365, 246), Common::Rect(98, 187, 374, 252) }
	};

	int num = 0;
	while (kTexts[num].scene != _scene)
		num++;
	const Common::Rect part = kTexts[num].part, text = kTexts[num].text;
	Common::Rect box = kTexts[num].box;
	const Common::Rect panel(kPanel.left, kPanel.top, kPanel.right + 1, kPanel.bottom + 1);

	Graphics::ManagedSurface before;
	before.copyFrom(*_stage);
	Shape around(Common::Rect(512, 342), true);
	for (int y = 0; y < 342; y++)
		for (int x = 0; x < 512; x++)
			if (part.contains(x, y) || panel.contains(x, y))
				around.pixels[y * 512 + x] = false;

	waitRelease();
	bool stop = false;
	for (int step = 1; step < kDissolveSteps && !stop && !_quit; step++) {
		wait(4);
		paint(around, getDissolvePattern(step), kPatBic);
		stop = button() && panel.contains(_mouse);
	}

	if (!stop)
		wait(4);
	paint(around, kBlack, kPatBic);

	const Shape picture = loadPicture(num);
	paintRect(picture.bounds, kWhite);
	paint(picture, kBlack);
	drawTextBox(getIndString(num + 1), text);
	paint(makeRect(box), kBlack);

	line(box.left + 1, box.bottom, box.right, box.bottom);
	line(box.right, box.bottom, box.right, box.top + 1);
	line(box.right + 1, box.top + 1, box.right + 1, box.bottom + 1);
	line(box.right + 1, box.bottom + 1, box.left + 1, box.bottom + 1);
	box.right += 2;
	box.bottom += 2;
	before.simpleBlitFrom(*_stage, picture.bounds, Common::Point(picture.bounds.left, picture.bounds.top));
	before.simpleBlitFrom(*_stage, box, Common::Point(box.left, box.top));

	for (int end = getTicks() + 200; !stop && getTicks() < end && !_quit; stop = button())
		wait(1);

	for (int step = 1; step <= kDissolveSteps && !_quit; step++) {
		if (stop)
			step = kDissolveSteps;
		const uint64 pattern = getDissolvePattern(step);
		for (int y = 0; y < 342; y++)
			for (int x = 0; x < 512; x++)
				if (pattern >> (63 - 8 * (y & 7) - (x & 7)) & 1)
					_stage->setPixel(x, y, before.getPixel(x, y));

		wait(1);
		stop |= button() && panel.contains(_mouse);
	}

	if (stop)
		waitRelease();
}

// The user draws a rectangle or an oval. 1 outside of the window, 2 too small, 3 done
void Eagle::drawShape() {
	const bool isRect = _scene == 3 || _scene == 26;

	if (_scene == 13)
		_workArea = Common::Rect(28, 57, 492, 232);
	else if (_scene == 23)
		_workArea = Common::Rect(246, 57, 491, 303);
	else if (_scene == 26)
		_workArea = Common::Rect(29, 57, 492, 225);
	else
		_workArea = Common::Rect(29, 57, 492, 207);

	waitPress();
	const Common::Point start = _mouse;
	if (_quit || kPanel.contains(start))
		return;

	if (!_workArea.contains(start)) {
		savedVarVW('e') = 1;
		return;
	}

	Common::Rect rect;
	while (button() && !_quit) {
		rect = getSpan(start, _mouse, _workArea);
		const Shape shape = isRect ? makeRect(rect) : makeOval(rect);
		paint(shape, _ants, kPatXor);
		wait(4);
		paint(shape, _ants, kPatXor);
		moveAnts();
	}

	int answer = 3;
	if (isRect) {
		paint(makeRect(rect), kBlack);
		if (rect.isEmpty())
			answer = 2;

		rect = inset(rect, 1);

		if (rect.isEmpty())
			answer = 2;
		else
			drawHandles(inflate(rect));
	} else {
		paint(makeOval(rect), kBlack);

		chooseLastPattern();
		rect = inset(rect, 1);
		paint(makeFilledOval(rect), _pattern, kPatXor);
		rect = inset(rect, 1);

		if (rect.isEmpty())
			answer = 2;
		else
			drawHandles(inflate(rect));
	}

	savedVarVW('e') = answer;
}

// A shape grows as if somebody drew it
void Eagle::showDrawing() {
	Common::Rect rect;
	switch (_scene) {
	case 4:
		rect = Common::Rect(217, 100, 272, 137);
		break;

	case 5:
		rect = Common::Rect(340, 141, 446, 220);
		break;

	case 6:
		rect = Common::Rect(171, 128, 245, 200);
		break;

	case 11:
		rect = Common::Rect(260, 96, 350, 186);
		break;

	case 12:
		rect = Common::Rect(273, 102, 399, 175);
		break;

	case 15:
		rect = Common::Rect(308, 87, 410, 189);
		break;

	default:
		rect = Common::Rect(172, 137, 223, 188);
		break;
	}

	const bool isRect = _scene == 6 || _scene == 11, isRound = _scene == 15 || _scene == 22;
	const int ticks = isRound ? _scene * 2 / 8 : _scene == 5 || _scene == 12 ? 0 : _scene * 3 / 8;

	int width = rect.width(), height = rect.height();
	Common::Point start(rect.left, rect.top), pos(rect.left + 1, rect.top + 1);
	do {
		const Shape across = makeLine(Common::Point(pos.x - 6, pos.y), Common::Point(pos.x + 6, pos.y));
		const Shape down = makeLine(Common::Point(pos.x, pos.y - 6), Common::Point(pos.x, pos.y + 6));
		paint(across, kBlack, kPatXor);
		paint(down, kBlack, kPatXor);
		rect = Common::Rect(start.x, start.y, pos.x, pos.y);

		const Shape shape = isRect ? makeRect(rect) : isRound ? makeRound(rect, 15, 15, true) : makeOval(rect);
		paint(shape, _ants, kPatXor);
		wait(ticks + (isRect || isRound ? 1 : 0));
		paint(shape, _ants, kPatXor);
		moveAnts();
		paint(across, kBlack, kPatXor);
		paint(down, kBlack, kPatXor);

		width -= 3;
		height -= 3;
		if (width >= 0)
			pos.x += 3;
		if (height >= 0)
			pos.y += 3;
		if (_scene == 22)
			start -= Common::Point(3, 3);
	} while ((button() || width >= 0 || height >= 0) && !_quit);

	// The round rectangles are already in the movie
	if (!isRound)
		paint(isRect ? makeRect(rect) : makeOval(rect), kBlack, kPatXor);
	if (_scene == 12) {
		chooseLastPattern();
		paint(makeFilledOval(inset(rect, 1)), _pattern, kPatXor);
	}
}

// Free exercise
void Eagle::drawLines() {
	_workArea = Common::Rect(29, 58, 490, 189);
	setHint(900, 71, 290);
	waitRelease();

	while (!_quit) {
		waitPress();
		while (!kPanel.contains(_mouse) && !_workArea.contains(_mouse) && !_quit) {
			idle();
			waitPress();
		}

		if (kPanel.contains(_mouse) || _quit)
			return;

		const Common::Point start = _mouse;
		Common::Point pos = start;
		do {
			pos.x = CLIP(_mouse.x, _workArea.left, _workArea.right);
			pos.y = CLIP(_mouse.y, _workArea.top, _workArea.bottom);

			const Shape shape = makeLine(start, pos);
			paint(shape, _ants, kPatXor);
			wait(3);
			if (pos != start)
				paint(shape, _ants, kPatXor);

			moveAnts();
			update();
		} while (button() && !_quit);

		paint(makeLine(start, pos), kBlack);
	}
}

void Eagle::addItem(const Common::Rect &rect, const Shape &shape) {
	_items.push_back({ rect, shape, false, kWhite });
}

void Eagle::fillItem(int num) {
	Item &item = _items[num];
	if (item.isFilled)
		paint(item.shape, item.pattern, kPatXor);
	paint(item.shape, _pattern, kPatXor);
	item.isFilled = true;
	item.pattern = _pattern;
}

int Eagle::findItem(const Common::Point &pos) const {
	for (uint i = 1; i < _items.size(); i++)
		if (_items[i].shape.contains(pos))
			return i;
	return 0;
}

// Four shapes to be filled with patterns. In 8 the rectangle is selected and the answer is 2, in 9 all can be selected
void Eagle::fillShapes() {
	const Common::Rect kRects[] = { Common::Rect(50, 113, 112, 175), Common::Rect(128, 113, 190, 175), Common::Rect(207, 113, 378, 175) };
	addItem(Common::Rect(), Shape());
	addItem(kRects[0], makeFilledOval(kRects[0]));
	addItem(kRects[1], Shape(kRects[1], true));
	addItem(kRects[2], Shape(kRects[2], true));
	const Common::Point kTriangle[] = { Common::Point(395, 113), Common::Point(471, 143), Common::Point(395, 175) };
	addItem(Common::Rect(395, 113, 472, 175), makePolygon(Common::Array<Common::Point>(kTriangle, 3)));

	initPatterns();
	int selected = 0;
	Common::Point pos(28, 42);
	if (_scene == 8) {
		selected = 2;

		_items[2].isFilled = true;
		_items[2].pattern = 0x8822882288228822;
		setHint(720, 67, 292);
		waitPress();
		pos = _mouse;
		if (kPanel.contains(pos))
			return;

		bool isFilled = false;
		while (choosePatternAt(pos) && !_quit) {
			fillItem(selected);
			isFilled = true;
			waitPress();
			pos = _mouse;
			waitRelease();
		}

		if (!isFilled) {
			waitPress();
			pos = _mouse;
			waitRelease();
			if (kPanel.contains(pos))
				return;
		}

		savedVarVW('e') = 2;
		return;
	}

	setHint(1500, 89, 284);

	do {
		while (choosePatternAt(pos) && selected) {
			drawItemHandles(selected);
			fillItem(selected);
			drawItemHandles(selected);
			pos = Common::Point();
		}

		if (const int item = findItem(pos)) {
			if (selected)
				drawItemHandles(selected);
			selected = item;
			drawItemHandles(selected);
		}

		waitPress();
		pos = _mouse;
		waitRelease();
	} while (!kPanel.contains(pos) && !_quit);

	if (selected && _items[selected].isFilled)
		drawItemHandles(selected);
}

// A drawing to be filled with patterns
void Eagle::fillTriangles() {
	static const struct {
		int16 rect[4];
		int count;
		int16 points[6][2];
	} kShapes[] = {
		{ { 283, 190, 378, 238 }, 4, { { 284, 203 }, { 365, 192 }, { 377, 200 }, { 367, 237 } } },
		{ { 359, 200, 417, 265 }, 6, { { 379, 201 }, { 400, 216 }, { 416, 261 }, { 414, 266 }, { 360, 241 }, { 369, 239 } } },
		{ { 407, 263, 416, 279 }, 3, { { 408, 264 }, { 415, 267 }, { 412, 278 } } },
		{ { 360, 176, 378, 199 }, 4, { { 361, 177 }, { 375, 177 }, { 377, 198 }, { 366, 190 } } },
		{ { 376, 179, 402, 217 }, 3, { { 377, 180 }, { 400, 213 }, { 379, 199 } } },
		{ { 374, 85, 430, 189 }, 4, { { 375, 174 }, { 395, 86 }, { 431, 167 }, { 384, 188 } } },
		{ { 385, 169, 454, 228 }, 4, { { 387, 189 }, { 426, 171 }, { 453, 227 }, { 402, 214 } } },
		{ { 448, 213, 466, 228 }, 3, { { 449, 214 }, { 466, 215 }, { 454, 227 } } }
	};

	addItem(Common::Rect(), Shape());

	for (auto &it : kShapes) {
		Common::Array<Common::Point> points;
		for (int i = 0; i < it.count; i++)
			points.push_back(Common::Point(it.points[i][0], it.points[i][1]));
		addItem(Common::Rect(it.rect[0], it.rect[1], it.rect[2], it.rect[3]), makePolygon(points));
	}

	Common::StringArray lines;
	lines.push_back(getString(0x2d6));
	lines.push_back(getString(0x2c2));
	Lesson::setHint(1800, 60, 262, lines);
	initPatterns();
	waitPress();

	int selected = 0;
	while (!_quit) {
		const Common::Point pos = _mouse;
		const int item = findItem(pos);
		if (item)
			waitRelease();

		if (item != selected && !Common::Rect(42, 41, 493, 54).contains(pos)) {
			if (selected)
				drawItemHandles(selected);
			if (item)
				drawItemHandles(item);
			selected = item;
		}

		if (choosePatternAt(pos) && selected) {
			drawItemHandles(selected);
			fillItem(selected);
			drawItemHandles(selected);
			waitRelease();
		}

		scrollPatterns(pos);
		if (kPanel.contains(pos))
			break;

		waitClick();
	}

	if (selected)
		drawItemHandles(selected);
}

// The user has to scroll the patterns to the right, otherwise the answer is 2
void Eagle::scrollOnce() {
	initPatterns();
	waitClick();
	if (Common::Rect(476, 41, 493, 55).contains(_mouse))
		scrollPatterns(_mouse);
	else
		savedVarVW('e') = 2;
}

// The user has to choose a pattern, otherwise the answer is 2
void Eagle::choosePattern() {
	_workArea = Common::Rect(26, 55, 493, 304);

	if (_scene == 17)
		_textBox = Common::Rect(135, 153, 388, 227);
	else if (_scene == 24)
		_textBox = Common::Rect(128, 188, 393, 241);
	else
		_textBox = Common::Rect(140, 160, 374, 219);

	waitClick();
	if (!choosePatternAt(_mouse))
		savedVarVW('e') = 2;
}

void Eagle::showFilledOval() {
	const Common::Rect rect = _scene == 20 ? Common::Rect(273, 102, 399, 175) : Common::Rect(299, 100, 431, 217);
	chooseLastPattern();
	paint(makeOval(rect), kBlack);
	paint(makeFilledOval(inset(rect, 1)), _pattern, kPatXor);
}

// Takes a pattern from the bar, or the one used before from its box
bool Eagle::choosePatternAt(const Common::Point &pos) {
	const bool isLast = kFillBox.contains(pos);
	savedVarVW('z') = 0;
	if (!isLast && !isInPatterns(pos))
		return false;
	if (!takePattern(pos, isLast ? 32 : (pos.x - 44) / 16 * 16 + 48, kFillBox))
		savedVarVW('z') = 1;
	return true;
}

void Eagle::chooseLastPattern() {
	if (savedVarVW('z').asInt())
		_pattern = kWhite;
	else
		choosePatternAt(Common::Point(28, 42));
}

} // End of namespace Director
