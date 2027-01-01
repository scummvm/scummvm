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
 * MacDraw II Training, sections A to F. The scene is in c, m is an item of the menu "Pen".
 * Answers in e: 0 the user goes on, for the other ones see the scenes.
 */
class Eagle2 : public Lesson {
public:
	Eagle2() : Lesson(13) {}

private:
	void play() override;

	void resizeShape();
	void showResizing();
	void showMoving();
	void movePart();
	void arrangeShapes();
	void chooseWidth();
	void drawLine();
	void showLine();
	void choosePenPattern();
	void showPicture();
	void editLines();

	// The pattern is for the pen if its box or forPen was used, otherwise the answer is false
	bool choosePatternAt(Common::Point &pos, bool forPen = false);
	const Common::Rect kPenBox = Common::Rect(494, 41, 508, 55);

	static int getWidth(int item) { return item > 2 ? (item - 1) * 2 : item; }
	void drawLineHandles(const Common::Point &from, const Common::Point &to, int width);
	void setLongHint(int ticks, int x, int y);
};

void openEagle2() {
	Eagle2().open();
}

void Eagle2::play() {
	switch (_scene) {
	case 1:
		resizeShape();
		break;
	case 2:
	case 9:
	case 22:
	case 23:
		showResizing();
		break;
	case 4:
	case 5:
	case 26:
	case 27:
	case 28:
		showMoving();
		break;
	case 6:
		movePart();
		break;
	case 7:
	case 29:
		arrangeShapes();
		break;
	case 8:
		openEagle3();		// The same dissolve
		break;
	case 10:
	case 11:
	case 30:
		chooseWidth();
		break;
	case 12:
		drawLine();
		break;
	case 15:
		showLine();
		break;
	case 16:
	case 17:
	case 21:
	case 25:
		choosePenPattern();
		break;
	case 18:
	case 19:
	case 20:
		showPicture();
		break;
	case 24:
		editLines();
		break;
	default:
		warning("Eagle2::play(): Unhandled scene %d", _scene);
		break;
	}
}

void Eagle2::setLongHint(int ticks, int x, int y) {
	Common::StringArray lines;
	lines.push_back(getString(0x18ce));
	lines.push_back(getString(0x18ba));
	lines.push_back(getString(0x18aa));
	setHint(ticks, x, y, lines);
}

// The user drags the lower left corner of a round rectangle, the new one is in l, t, r and b. 2 if something else was clicked
void Eagle2::resizeShape() {
	const Common::Rect area(29, 57, 492, 207);
	Common::Rect rect(326, 95, 403, 145);
	const Common::Point anchor(rect.right, rect.top);

	waitPress();

	if (!Common::Rect(rect.left - 3, rect.bottom - 3, rect.left + 3, rect.bottom + 3).contains(_mouse)) {
		if (!kPanel.contains(_mouse)) {
			savedVarVW('e') = 2;
			savedVarVW('h') = anchor.x;
			savedVarVW('v') = anchor.y;
		}

		return;
	}

	while (button() && !_quit) {
		rect = getSpan(anchor, _mouse, area);
		const Shape shape = makeRound(rect, 15, 15, true);
		paint(shape, _ants, kPatXor);
		wait(3);
		paint(shape, _ants, kPatXor);
		moveAnts();
	}

	savedVarVW('l') = rect.left;
	savedVarVW('t') = rect.top;
	savedVarVW('r') = rect.right;
	savedVarVW('b') = rect.bottom;
}

// The corner of a shape is dragged as if somebody did it
void Eagle2::showResizing() {
	Common::Point anchor(57, 85), pos, end;
	switch (_scene) {
	case 2:
		anchor = Common::Point(112, 95);
		pos = Common::Point(190, 145);
		end = Common::Point(222, 175);
		break;

	case 9:
		pos = anchor;
		end = Common::Point(355, 153);
		setPointer(Graphics::kMacCursorBeam);
		break;

	case 22:
		pos = Common::Point(355, 153);
		end = Common::Point(155, 275);
		setPointer(Graphics::kMacCursorArrow);
		break;

	default:
		pos = Common::Point(155, 275);
		end = Common::Point(215, 191);
		setPointer(Graphics::kMacCursorArrow);
		break;
	}

	const Common::Point mouse = _mouse;

	while (pos != end && !_quit) {
		setMouse(pos);
		pos.x += (end.x > pos.x) - (end.x < pos.x);
		pos.y += (end.y > pos.y) - (end.y < pos.y);

		const Common::Rect rect(anchor.x, anchor.y, pos.x, pos.y);
		const Shape shape = _scene == 2 ? makeRound(rect, 15, 15, true) : makeRect(rect);
		paint(shape, _ants, kPatXor);
		wait(_scene == 2 ? 3 : 1);
		paint(shape, _ants, kPatXor);
		moveAnts();
	}

	setMouse(mouse);
}

// A shape moves as if somebody dragged it
void Eagle2::showMoving() {
	static const struct {
		int scene;
		Common::Rect rect;
		int dx, dy, steps, ticks;
	} kMoves[] = {
		{ 4, Common::Rect(123, 102, 215, 193), 6, 0, 36, 4 },
		{ 5, Common::Rect(115, 162, 139, 186), 1, 0, 45, 1 },
		{ 26, Common::Rect(281, 161, 328, 177), 0, -1, 80, 2 },
		{ 27, Common::Rect(398, 209, 425, 225), 0, -2, 38, 4 },
		{ 28, Common::Rect(398, 134, 425, 150), 0, -2, 32, 4 }
	};

	int num = 0;
	while (kMoves[num].scene != _scene)
		num++;

	const Common::Point mouse = _mouse;
	Common::Rect rect = kMoves[num].rect, frame(115, 90, 160, 210);
	for (int i = 0; i < kMoves[num].steps && !_quit; i++) {
		setMouse(Common::Point(rect.left + rect.width() / 2, rect.top + rect.height() / 2));
		const Shape shape = _scene == 4 || _scene == 5 ? makeOval(rect) : makeRect(rect);
		paint(shape, _ants, kPatXor);
		if (_scene == 5)
			paint(makeRect(frame), _ants, kPatXor);

		wait(kMoves[num].ticks);
		paint(shape, _ants, kPatXor);
		if (_scene == 5)
			paint(makeRect(frame), _ants, kPatXor);
		moveAnts();
		rect.translate(kMoves[num].dx, kMoves[num].dy);
		frame.translate(kMoves[num].dx, kMoves[num].dy);
	}

	setMouse(mouse);
}

// The user drags a corner cut out of a rectangle. The new place is in h and v. 2 if it did not move or something else was clicked
void Eagle2::movePart() {
	const Common::Rect area(27, 57, 494, 231);
	const Common::Rect old(149, 85, 203, 158);
	Shape part(old, true);
	const Shape oval = makeFilledOval(Common::Rect(95, 13, 203, 158));
	uint i = 0;
	for (int y = old.top; y < old.bottom; y++)
		for (int x = old.left; x < old.right; x++, i++)
			part.pixels[i] = !oval.contains(x, y);

	waitPress();
	Common::Point pos = _mouse;
	if (part.contains(pos)) {
		Shape border = makeBorder(part);
		Common::Rect rect(old);
		do {
			const Common::Point by = _mouse - pos;
			Common::Rect moved(rect);
			moved.translate(by.x, by.y);

			if (area.contains(moved.left, moved.top) && area.contains(moved.right, moved.bottom)) {
				rect = moved;
				border.moveBy(by.x, by.y);
				pos = _mouse;
			}

			paint(border, _ants, kPatXor);
			wait(4);
			paint(border, _ants, kPatXor);
			moveAnts();
		} while (button() && !_quit);

		setMouse(pos);

		if (rect != old) {
			savedVarVW('h') = rect.left;
			savedVarVW('v') = rect.top;
			return;
		}
	}

	savedVarVW('e') = 2;
	savedVarVW('h') = pos.x;
	savedVarVW('v') = pos.y;
}

// Free exercise: an oval, a round rectangle and an octagon can be moved and resized (7), three names can be moved (29)
void Eagle2::arrangeShapes() {
	const bool isText = _scene == 29;
	static const uint kNames[] = { 0x3a1a, 0x3a10, 0x3a04 };
	static const int16 kOctagon[][2] = { { 69, 164 }, { 92, 141 }, { 188, 141 }, { 211, 164 }, { 211, 165 }, { 190, 186 }, { 90, 186 }, { 69, 165 } };
	const Common::Rect area(31, 61, 490, isText ? 230 : 243), octagon(69, 141, 211, 188);
	Common::Rect rects[3];
	if (isText) {
		rects[0] = Common::Rect(54, 113, 81, 129);
		rects[1] = Common::Rect(54, 136, 116, 152);
		rects[2] = Common::Rect(54, 159, 129, 175);
	} else {
		rects[0] = Common::Rect(228, 139, 310, 185);
		rects[1] = Common::Rect(349, 140, 439, 185);
		rects[2] = octagon;
	}

	setLongHint(1500, 354, 257);
	int selected = -1;
	while (!_quit) {
		waitPress();

		if (kPanel.contains(_mouse)) {
			if (selected >= 0 && !isText)
				drawHandles(rects[selected]);
			return;
		}

		const Common::Point start = _mouse;
		int handle = -1, item = -1;
		for (int i = 0; i < 4 && selected >= 0 && !isText; i++)
			if (getHandle(rects[selected], i).contains(start))
				handle = i;
		for (int i = 0; i < 3 && handle < 0 && item < 0; i++)
			if (rects[i].contains(start))
				item = i;

		if (handle < 0 && item != selected) {
			if (selected >= 0)
				drawHandles(rects[selected]);
			if (item >= 0)
				drawHandles(rects[item]);
			selected = item;
		}

		if (selected < 0) {
			waitRelease();
			continue;
		}

		const Common::Rect old(rects[selected]);
		Common::Rect &rect = rects[selected];

		// The corner on the other side stays where it is
		const Common::Point anchor(handle & 1 ? old.left : old.right, handle & 2 ? old.top : old.bottom);
		Common::Point last = start;
		do {
			if (handle >= 0) {
				rect = getSpan(anchor, _mouse, area);
			} else {
				Common::Rect moved(rect);
				moved.translate(_mouse.x - last.x, _mouse.y - last.y);
				if (area.contains(moved.left, moved.top) && area.contains(moved.right, moved.bottom)) {
					rect = moved;
					last = _mouse;
				}
			}

			const Shape shape = isText || selected == 2 ? makeRect(rect) : selected ? makeRound(rect, 30, 20, true) : makeOval(rect);
			paint(shape, _ants, kPatXor);
			wait(isText || handle >= 0 ? 4 : 1);
			paint(shape, _ants, kPatXor);
			moveAnts();
			update();
		} while (button() && !_quit);

		drawHandles(old);
		if (isText) {
			const Common::String name = getString(kNames[selected]);
			drawText(name, old.left + 1, old.top + 13, "Geneva", 12, kSrcXor);
			drawHandles(rect);
			drawText(name, rect.left + 1, rect.top + 13, "Geneva", 12, kSrcXor);
			continue;
		}

		paintRect(Common::Rect(old.left - 1, old.top - 1, old.right + 1, old.bottom + 1), kWhite);
		Common::Array<Common::Point> points;
		for (auto &it : kOctagon)
			points.push_back(Common::Point(rects[2].left + ((it[0] - octagon.left) * rects[2].width() + octagon.width() / 2) / octagon.width(),
				rects[2].top + ((it[1] - octagon.top) * rects[2].height() + octagon.height() / 2) / octagon.height()));

		paint(makePolygon(points), kBlack);
		for (uint i = 0; i < points.size(); i++)
			paint(makeLine(points[i], points[(i + 1) % points.size()]), kBlack);

		paint(makeRound(rects[1], 30, 20, false), getDissolvePattern(14));
		paint(makeRound(rects[1], 30, 20, true), kBlack);
		paint(makeFilledOval(rects[0]), kWhite);
		paint(makeOval(rects[0]), kBlack);
		drawHandles(rect);
	}
}

// The user chooses the width of the pen in the menu. In 10 a line gets it, and only a click ends the scene, 1 is one in
// the menu without an item. In 11 and 30 the item is in m. 2 is a click somewhere else
void Eagle2::chooseWidth() {
	if (_scene == 10) {
		setLongHint(720, 68, 279);
	} else {
		_workArea = Common::Rect(26, 55, 493, 304);
		_textBox = _scene == 11 ? Common::Rect(54, 169, 203, 299) : Common::Rect(60, 176, 195, 291);
	}

	while (!_quit) {
		waitInput();

		if (_menuItem < 0) {
			if (!kPanel.contains(_mouse))
				savedVarVW('e') = 2;
			return;
		}

		if (!_menuItem) {
			savedVarVW('e') = _scene == 10 ? 1 : 2;
			return;
		}

		if (_scene != 10) {
			savedVarVW('m') = _menuItem;
			return;
		}

		const int width = getWidth(_menuItem), longer = MAX(_menuItem - 2, 0);
		const Common::Point from(413 - longer, 79 - longer), to(413 - longer, 258 + longer);
		paint(makeLine(Common::Point(409, 75), Common::Point(409, 262), 10, 10), kWhite);
		paint(makeLine(from, to, width, width), kBlack);
		drawLineHandles(from, to, width);
		invert(Common::Rect(414, 128, 415, 129));
		invert(Common::Rect(414, 200, 415, 201));
	}
}

// The original draws a line with four patterns without a break, this is the last one
static const uint64 kLineAnts = 0xbbdd77eebbdd77ee;

// The user draws a line, its width is in m. 1 too short, 2 outside of the window, 3 done
void Eagle2::drawLine() {
	_workArea = Common::Rect(29, 58, 483, 210);
	waitClick();
	const Common::Point start = _mouse;
	if (kPanel.contains(start))
		return;

	if (!_workArea.contains(start)) {
		savedVarVW('e') = 2;
		return;
	}

	const int width = getWidth(savedVarVW('m').asInt()), pen = MAX(width, 1);
	Common::Point pos = start;
	do {
		const Common::Point last = pos;
		pos.x = CLIP(_mouse.x, _workArea.left, _workArea.right);
		pos.y = CLIP(_mouse.y, _workArea.top, _workArea.bottom);

		if (pos != last)
			paint(makeLine(start, last, pen, pen), kLineAnts, kPatXor);
		if (pos != start)
			paint(makeLine(start, pos, pen, pen), kLineAnts);

		wait(8);
		update();
	} while (button() && !_quit);

	if (pos == start) {
		savedVarVW('e') = 1;
		return;
	}

	paint(makeLine(start, pos, pen, pen), kBlack);
	drawLineHandles(start, pos, width);
	savedVarVW('e') = 3;
}

// A line grows to the left as if somebody drew it, then it gets the pattern of the pen
void Eagle2::showLine() {
	const Common::Point mouse = _mouse, start(426, 156);
	Common::Point pos = start;
	initPatterns();
	setPointer(Graphics::kMacCursorCrossHair);

	while (pos.x > 182 && !_quit) {
		if (pos != start)
			paint(makeLine(start, pos, 10, 10), kLineAnts);
		wait(2);
		pos.x -= 4;
		setMouse(Common::Point(pos.x, pos.y + 5));
	}

	takePattern(Common::Point(496, 43), 496, kPenBox);
	paint(makeLine(start, pos, 10, 10), _pattern);
	drawLineHandles(Common::Point(182, 156), Common::Point(436, 156), 10);
	setMouse(mouse);
	setPointer(Graphics::kMacCursorArrow);
}

// The user has to choose a pattern for the pen, otherwise the answer is 2. In 17 and 21 the box of the pen comes first and a line gets the pattern
void Eagle2::choosePenPattern() {
	_workArea = Common::Rect(26, 55, 493, 304);

	switch (_scene) {
	case 16:
		_textBox = Common::Rect(99, 153, 411, 255);
		break;

	case 17:
		_textBox = Common::Rect(51, 193, 471, 290);
		break;

	case 21:
		_textBox = Common::Rect(66, 206, 306, 304);
		break;

	default:
		_textBox = Common::Rect(110, 187, 409, 227);
		break;
	}

	const bool forPen = _scene == 16 || _scene == 25;
	if (forPen)
		initPatterns();

	waitClick();
	Common::Point pos = _mouse;
	waitRelease();
	if (kPanel.contains(pos))
		return;
	if (!forPen)
		initPatterns();
	_workArea = Common::Rect();

	if (!choosePatternAt(pos, forPen)) {
		savedVarVW('e') = 2;
	} else if (!forPen) {
		paint(makeLine(Common::Point(426, 156), Common::Point(182, 156), 10, 10), _pattern);
		drawLineHandles(Common::Point(182, 156), Common::Point(436, 156), 10);
	}
}

// A picture comes and goes on top of the window
void Eagle2::showPicture() {
	const Shape picture = loadPicture(_scene - 18);
	if (picture.bounds.isEmpty())
		return;

	setPointer(Graphics::kMacCursorOff);
	Graphics::ManagedSurface before;
	before.copyFrom(*_stage);
	for (int step = 1; step <= kDissolveSteps && !_quit; step++) {
		paint(picture, getDissolvePattern(step), kPatOr);
		wait(1);
	}

	wait(200);

	for (int step = 1; step <= kDissolveSteps && !_quit; step++) {
		_stage->copyFrom(before);
		paint(picture, ~getDissolvePattern(step), kPatOr);
		wait(1);
	}
}

// Free exercise: three lines get other widths and patterns
void Eagle2::editLines() {
	struct {
		Common::Point from, to;
		int item;
		uint64 pattern;
	} lines[] = {
		{ Common::Point(176, 147), Common::Point(317, 147), 1, kBlack },
		{ Common::Point(120, 85), Common::Point(120, 164), 4, kBlack },
		{ Common::Point(351, 89), Common::Point(434, 172), 6, kBlack }
	};

	auto draw = [&](int num) {
		const int width = getWidth(lines[num].item);
		paint(makeLine(lines[num].from, lines[num].to, num ? width : 1, width), lines[num].pattern, kPatXor);
	};

	auto drawEnds = [&](int num) {
		drawLineHandles(lines[num].from, lines[num].to, getWidth(lines[num].item));
	};

	setHint(1800, 51, 287, Common::StringArray(1, getString(0x89c)));
	for (int i = 0; i < 3; i++)
		draw(i);
	initPatterns();
	_pattern = kBlack;

	int selected = -1;
	while (!_quit) {
		waitInput();
		const bool isMenu = _menuItem >= 0;
		const int item = _menuItem;
		Common::Point pos = _mouse;

		int hit = -1;
		for (int i = 0; i < 3 && hit < 0 && !isMenu; i++) {
			Common::Rect rect(lines[i].from.x, lines[i].from.y, lines[i].to.x, lines[i].to.y);
			const int half = lines[i].item / 2;
			if (i == 0)
				rect = Common::Rect(rect.left, rect.top - 6 + half, rect.right, rect.bottom + 6 + half);
			else if (i == 1)
				rect = Common::Rect(rect.left - 6 + half, rect.top, rect.right + 6 + half, rect.bottom);
			if (rect.contains(pos) && (i < 2 || ABS((pos.y - rect.top) - (pos.x - rect.left)) * 10 / 14 <= 6))
				hit = i;
		}

		if (hit >= 0)
			waitRelease();
		else if (isMenu || Common::Rect(42, 41, 508, 54).contains(pos))
			hit = selected;

		if (hit != selected) {
			if (selected >= 0)
				drawEnds(selected);
			if (hit >= 0)
				drawEnds(hit);
			selected = hit;
		}

		const bool isPen = choosePatternAt(pos);
		if ((isPen || item > 0) && selected >= 0) {
			drawEnds(selected);
			draw(selected);
			if (item > 0)
				lines[selected].item = item;
			else
				lines[selected].pattern = _pattern;

			draw(selected);
			drawEnds(selected);
			waitRelease();
		}

		if (selected >= 0)
			tickMenuItem(5, lines[selected].item);
		scrollPatterns(pos);
		if (kPanel.contains(pos))
			break;

		waitRelease();
	}
}

bool Eagle2::choosePatternAt(Common::Point &pos, bool forPen) {
	bool isPattern = isInPatterns(pos);
	if (!forPen && kPenBox.contains(pos)) {
		// Then the next click is for the pen, if it comes before the hint
		forPen = true;

		for (int i = 0; i < 3 && getTicks() <= _hintTicks; i++) {
			while (button() == !(i & 1) && getTicks() <= _hintTicks && !_quit)
				wait(1);
			if (i == 1)
				pos = _mouse;
		}

		isPattern = getTicks() <= _hintTicks && isInPatterns(pos);
	}

	if (!isPattern)
		return false;

	takePattern(pos, (pos.x - 44) / 16 * 16 + 48, forPen ? kPenBox : kFillBox);

	return forPen;
}

// Two small boxes at the ends of a line, their places depend on its width and direction
void Eagle2::drawLineHandles(const Common::Point &from, const Common::Point &to, int width) {
	const int half = width / 2, dx = to.x - from.x, dy = to.y - from.y, more = width == 4 ? 1 : 0;
	if (!dy && dx > 0) {
		const int by = width == 1 ? 5 : width == 4 ? 4 : width < 4 ? width + 3 : 0, down = half + 1;
		Common::Rect left(from.x + 3 - by, from.y - 3 + down - more, from.x + 7 - by + more, from.y + 1 + down + more);
		if (width == 2)
			left.translate(1, 0);
		invert(left);
		invert(Common::Rect(to.x - 7 + by, to.y - 3 + down - more, to.x - 3 + by + more, to.y + 1 + down + more));
	} else {
		const bool isDiagonal = dx > 0 && dx == ABS(dy);
		const int before = 2 + (isDiagonal ? 0 : more), after = 2 + (!isDiagonal && (width == 1 || width == 4) ? 1 : 0);
		const int by = isDiagonal ? width : half;
		Common::Rect box(from.x - before, from.y - before, from.x + after, from.y + after);
		box.translate(by, by);
		invert(box);
		box = Common::Rect(to.x - before, to.y - before, to.x + after, to.y + after);

		if (!isDiagonal)		// The original forgets it for the diagonal ones
			box.translate(by, by);
		invert(box);
	}
}

} // End of namespace Director
