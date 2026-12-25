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

#ifndef DIRECTOR_DESKACC_LESSON_H
#define DIRECTOR_DESKACC_LESSON_H

#include "common/array.h"
#include "common/events.h"
#include "common/rect.h"
#include "common/str-array.h"

#include "graphics/macgui/macwindowmanager.h"

#include "director/director.h"

namespace Graphics {
class ManagedSurface;
}

namespace Director {

class Window;

/**
 * What the lessons of MacDraw II Training have in common: a small QuickDraw in black and white, which draws
 * on the Stage, the mouse, and the palette of patterns of MacDraw II, which is a part of the Stage.
 */
class Lesson {
public:
	virtual ~Lesson() {}
	void open();

protected:
	/** @param driver	Number of the DRVR resource in the player. Its texts, pictures and patterns are used. */
	Lesson(int driver);
	virtual void play() = 0;

	enum PenMode {
		kPatCopy,
		kPatOr,
		kPatXor,
		kPatBic
	};
	enum TextMode {
		kSrcCopy,
		kSrcOr,
		kSrcXor
	};

	// A set of pixels, like a region
	struct Shape {
		Common::Rect bounds;
		Common::Array<bool> pixels;

		explicit Shape(const Common::Rect &rect = Common::Rect(), bool filled = false);
		bool contains(int x, int y) const;
		bool contains(const Common::Point &pos) const { return contains(pos.x, pos.y); }
		void set(int x, int y);
		void moveBy(int dx, int dy) { bounds.translate(dx, dy); }
	};

	// Patterns have a row in each byte, the first one in the highest
	static const uint64 kWhite = 0;
	static const uint64 kBlack = 0xffffffffffffffff;
	uint64 _ants;		// A moving dashed line
	void moveAnts() { _ants = _ants >> 8 | _ants << 56; }

	// The pixels of QuickDraw
	static Shape makeRound(const Common::Rect &rect, int ovalWidth, int ovalHeight, bool isFrame);
	static Shape makeRect(const Common::Rect &rect) { return makeRound(rect, 0, 0, true); }
	static Shape makeOval(const Common::Rect &rect) { return makeRound(rect, rect.width(), rect.height(), true); }
	static Shape makeFilledOval(const Common::Rect &rect) { return makeRound(rect, rect.width(), rect.height(), false); }
	static Shape makePolygon(const Common::Array<Common::Point> &points);
	static Shape makeBorder(const Shape &shape);
	static Shape makeLine(const Common::Point &from, const Common::Point &to, int penWidth = 1, int penHeight = 1);
	static int getLinePos(const Common::Point &a, const Common::Point &b, int row);
	static Common::Rect inset(const Common::Rect &rect, int by);

	void paint(const Shape &shape, uint64 pattern, PenMode mode = kPatCopy);
	void paintRect(const Common::Rect &rect, uint64 pattern) { paint(Shape(rect, true), pattern); }
	void line(int x1, int y1, int x2, int y2) { paint(makeLine(Common::Point(x1, y1), Common::Point(x2, y2)), kBlack); }
	void invert(const Common::Rect &rect) { paint(Shape(rect, true), kBlack, kPatXor); }
	/** The small boxes at the corners: top left, top right, bottom left, bottom right. */
	static Common::Rect getHandle(const Common::Rect &rect, int num);
	void drawHandles(const Common::Rect &rect);
	void drawText(const Common::String &text, int x, int y, const char *font, int size, TextMode mode);

	void drawTextBox(const Common::String &text, const Common::Rect &rect);
	/** The rectangle between a point in an area and another one, as far as it is in the area. */
	static Common::Rect getSpan(const Common::Point &start, const Common::Point &pos, const Common::Rect &area);

	bool isBlack(int x, int y) const;
	/** The black pixels of the picture with this number, from 0 on. */
	Shape loadPicture(int num);
	/** A text inside of the code. */
	Common::String getString(uint offset) const;
	Common::String getIndString(int num);
	uint64 getIndPattern(int num);

	int getTicks() const;
	/** Shows the Stage and handles events for this time. */
	void wait(int ticks);
	/** Is the button down? */
	bool button();
	void waitPress();
	void waitRelease();
	void waitClick() { waitRelease(); waitPress(); }
	/** A click in the window or the choice of a menu item: _menuItem is its number from 1 on, 0 for none, or -1 without a menu. */
	void waitInput();
	void tickMenuItem(int menu, int item);
	int _menu;
	int _menuItem;
	void setMouse(const Common::Point &pos);
	void setPointer(Graphics::MacCursorType type);
	/** After this time a text tells how to go on. */
	void setHint(int ticks, int x, int y, const Common::StringArray &lines);

	// The bar with the patterns, its scroll arrows and the pattern used now
	void initPatterns();
	void scrollPatterns(Common::Point pos);
	void drawArrow(bool isRight);
	void drawNoPattern(int x);
	/** Takes the pattern at a place in the bar into a box, which shows the current one. False if it was "none". */
	bool takePattern(const Common::Point &pos, int x, const Common::Rect &box);
	static bool isInPatterns(const Common::Point &pos) { return Common::Rect(60, 41, 474, 54).contains(pos); }
	uint64 _pattern;	// The current one
	int _firstPattern;

	const Common::Rect kPanel = Common::Rect(355, 305, 472, 331);	// The arrows of the tour
	const Common::Rect kPatternBar = Common::Rect(59, 41, 475, 55);
	const Common::Rect kFillBox = Common::Rect(27, 41, 41, 55);

	int _scene;
	Common::Point _mouse;
	bool _quit;
	Window *_window;
	Graphics::ManagedSurface *_stage;

	// The pointer is a cross in here, but not in the box with the text. Not used if it is empty
	Common::Rect _workArea;
	Common::Rect _textBox;
	int _hintTicks;		// When the hint comes, INT_MAX if it does not

	/** The hint and the pointer. */
	void update();
	void idle() { update(); wait(1); }

private:
	void handleEvents();

	Common::Array<byte> _code;
	int _resId;		// The first one of the resources which belong to the accessory
	bool _down;
	bool _newButton;	// The lesson has to see each change
	Common::Event _press;
	Graphics::MacCursorType _pointer;
	Common::Point _hintPos;
	Common::StringArray _hint;
	Shape _arrows[2];
};

} // End of namespace Director

#endif
