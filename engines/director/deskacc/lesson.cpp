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
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macmenu.h"

#include "image/pict.h"

#include "director/director.h"
#include "director/archive.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/window.h"
#include "director/lingo/lingo.h"
#include "director/deskacc/deskacc.h"
#include "director/deskacc/lesson.h"

namespace Director {

Lesson::Lesson(int driver) : _ants(0xf0783c1e0f87c3e1), _pattern(kWhite), _firstPattern(1), _scene(0), _quit(false),
		_hintTicks(INT_MAX), _menu(-1), _menuItem(-1), _resId(-16384 + 32 * driver), _down(false), _newButton(false), _pointer(Graphics::kMacCursorCustom) {
	_window = g_director->getCurrentWindow();
	_stage = _window->getSurface();

	const uint32 tag = MKTAG('D', 'R', 'V', 'R');
	for (auto &it : g_director->_allSeenResFiles) {
		if (!it._value->hasResource(tag, driver) || !it._value->hasResource(MKTAG('P', 'A', 'T', '#'), _resId))
			continue;
		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(it._value->getResource(tag, driver));
		_code.resize(stream->size());
		stream->read(_code.data(), _code.size());
		break;
	}
}

void Lesson::open() {
	if (_code.empty()) {
		warning("Lesson::open(): The player with the lesson was not found");
		return;
	}

	for (const char *c = "ehv"; *c; c++)
		savedVarVW(*c) = 0;
	_scene = savedVarVW('c').asInt();
	_down = g_director->_wm->_mouseDown;
	_mouse = _window->getMousePos();
	debugC(3, kDebugLingoExec, "Lesson::open(): scene %d", _scene);

	play();

	g_director->_wm->_mouseDown = _down;
	_window->setDirty(true);
	_window->getCurrentMovie()->getScore()->renderCursor(_window->getMousePos(), true);
}

Lesson::Shape::Shape(const Common::Rect &rect, bool filled) : bounds(rect) {
	pixels.resize(rect.width() * rect.height());
	Common::fill(pixels.begin(), pixels.end(), filled);
}

bool Lesson::Shape::contains(int x, int y) const {
	return bounds.contains(x, y) && pixels[(y - bounds.top) * bounds.width() + x - bounds.left];
}

void Lesson::Shape::set(int x, int y) {
	if (bounds.contains(x, y))
		pixels[(y - bounds.top) * bounds.width() + x - bounds.left] = true;
}

Common::Rect Lesson::inset(const Common::Rect &rect, int by) {
	if (rect.width() <= by * 2 || rect.height() <= by * 2)
		return Common::Rect();
	return Common::Rect(rect.left + by, rect.top + by, rect.right - by, rect.bottom - by);
}

Lesson::Shape Lesson::makeRound(const Common::Rect &rect, int ovalWidth, int ovalHeight, bool isFrame) {
	Shape shape(rect);
	const int height = rect.height();
	ovalWidth = MIN<int>(ovalWidth, rect.width());
	ovalHeight = MIN(ovalHeight, height);
	for (int y = 0; y < height; y++) {
		int start = 0;
		if (y < ovalHeight / 2)
			start = getMacOvalStart(ovalWidth, ovalHeight, y);
		else if (y >= height - (ovalHeight + 1) / 2)
			start = getMacOvalStart(ovalWidth, ovalHeight, y - height + ovalHeight);
		for (int x = start; x < rect.width() - start; x++)
			shape.set(rect.left + x, rect.top + y);
	}

	if (isFrame) {
		const Shape inner = makeRound(inset(rect, 1), MAX(ovalWidth - 2, 0), MAX(ovalHeight - 2, 0), false);
		uint i = 0;
		for (int y = rect.top; y < rect.bottom; y++)
			for (int x = rect.left; x < rect.right; x++, i++)
				if (inner.contains(x, y))
					shape.pixels[i] = false;
	}
	return shape;
}

Lesson::Shape Lesson::makePolygon(const Common::Array<Common::Point> &points) {
	Common::Rect bounds(points[0].x, points[0].y, points[0].x, points[0].y);
	for (auto &it : points)
		bounds.extend(Common::Rect(it.x, it.y, it.x, it.y));

	Shape shape(bounds);
	for (int y = bounds.top; y < bounds.bottom; y++) {
		Common::Array<int> edges;
		for (uint i = 0; i < points.size(); i++) {
			Common::Point a = points[i], b = points[(i + 1) % points.size()];
			if (a.y > b.y)
				SWAP(a, b);
			const int dx = b.x - a.x, dy = b.y - a.y;
			if (y < a.y || y >= b.y)
				continue;
			// A steep edge to the right is where the line is in the next row
			if (dx > 0 && dx < dy)
				edges.push_back(MIN<int>(getLinePos(a, b, y - a.y + 2), b.x));
			else
				edges.push_back(getLinePos(a, b, y - a.y + 1) + (-dx > dy ? 1 : 0));
		}
		Common::sort(edges.begin(), edges.end());
		for (uint i = 0; i + 1 < edges.size(); i += 2)
			for (int x = edges[i]; x < edges[i + 1]; x++)
				shape.set(x, y);
	}
	return shape;
}

// The pixels which have one outside of the shape next to them
Lesson::Shape Lesson::makeBorder(const Shape &shape) {
	Shape border(shape.bounds);
	for (int y = shape.bounds.top; y < shape.bounds.bottom; y++) {
		for (int x = shape.bounds.left; x < shape.bounds.right; x++) {
			bool isInner = true;
			for (int i = 0; i < 9 && isInner; i++)
				isInner = shape.contains(x + i % 3 - 1, y + i / 3 - 1);
			if (!isInner && shape.contains(x, y))
				border.set(x, y);
		}
	}
	return border;
}

// Where a line from a down to b is between this row and the one above
int Lesson::getLinePos(const Common::Point &a, const Common::Point &b, int row) {
	const int slope = ((b.x - a.x) * 65536) / (b.y - a.y);
	return ((a.x * 65536 + 0x8000) + ((slope * (2 * row - 1)) >> 1)) >> 16;
}

Lesson::Shape Lesson::makeLine(const Common::Point &from, const Common::Point &to, int penWidth, int penHeight) {
	Shape shape(Common::Rect(MIN(from.x, to.x), MIN(from.y, to.y), MAX(from.x, to.x) + penWidth, MAX(from.y, to.y) + penHeight));
	Common::Point a(from), b(to);
	if (a.y > b.y)
		SWAP(a, b);
	const int dx = b.x - a.x, dy = b.y - a.y;
	for (int row = 0; row <= dy; row++) {
		// The first and the last pixel of the row
		int left = a.x, right = b.x;
		if (dx < dy && -dx <= dy) {
			left = right = row == 0 ? a.x : row == dy ? b.x : getLinePos(a, b, row + 1);
		} else if (dy) {
			if (row)
				left = getLinePos(a, b, row);
			if (row < dy)
				right = getLinePos(a, b, row + 1) - (dx > 0 ? 1 : -1);
		}
		if (left > right)
			SWAP(left, right);
		for (int x = left; x < right + penWidth; x++)
			for (int y = 0; y < penHeight; y++)
				shape.set(x, a.y + row + y);
	}
	return shape;
}

bool Lesson::isBlack(int x, int y) const {
	return x >= 0 && y >= 0 && x < _stage->w && y < _stage->h && _stage->getPixel(x, y) != (uint32)g_director->_wm->_colorWhite;
}

void Lesson::paint(const Shape &shape, uint64 pattern, PenMode mode) {
	const uint32 black = g_director->_wm->_colorBlack, white = g_director->_wm->_colorWhite;
	Common::Rect rect(shape.bounds);
	rect.clip(Common::Rect(_stage->w, _stage->h));
	for (int y = rect.top; y < rect.bottom; y++) {
		const byte row = pattern >> (56 - 8 * (y & 7));
		for (int x = rect.left; x < rect.right; x++) {
			const bool isSet = row & (0x80 >> (x & 7));
			if ((!isSet && mode != kPatCopy) || !shape.contains(x, y))
				continue;
			bool isDark = isSet;
			if (mode == kPatXor)
				isDark = !isBlack(x, y);
			else if (mode == kPatBic)
				isDark = false;
			_stage->setPixel(x, y, isDark ? black : white);
		}
	}
}

void Lesson::drawHandles(const Common::Rect &rect) {
	for (int i = 0; i < 4; i++)
		invert(getHandle(rect, i));
}

Common::Rect Lesson::getHandle(const Common::Rect &rect, int num) {
	Common::Rect handle(5, 5);
	handle.translate(num & 1 ? rect.right - 3 : rect.left - 2, num & 2 ? rect.bottom - 3 : rect.top - 2);
	return handle;
}

void Lesson::drawText(const Common::String &text, int x, int y, const char *fontName, int size, TextMode mode) {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	const Graphics::Font *font = fontMan->getFont(Graphics::MacFont(fontMan->getFontIdByName(fontName), size));
	const int width = font->getStringWidth(text), height = font->getFontHeight();
	if (!width)
		return;

	Graphics::ManagedSurface surface(width, height, Graphics::PixelFormat::createFormatCLUT8());
	font->drawString(&surface, text, 0, 0, width, 1);
	Common::Rect rect(width, height);
	rect.translate(x, y - font->getFontAscent());
	Shape shape(rect);
	for (int i = 0; i < width * height; i++)
		shape.pixels[i] = surface.getPixel(i % width, i / width);

	if (mode == kSrcCopy)
		paintRect(rect, kWhite);
	paint(shape, kBlack, mode == kSrcXor ? kPatXor : kPatOr);
}

void Lesson::drawTextBox(const Common::String &text, const Common::Rect &rect) {
	Graphics::MacFontManager *fontMan = g_director->_wm->_fontMan;
	const Graphics::Font *font = fontMan->getFont(Graphics::MacFont(fontMan->getFontIdByName("Garamond"), 14));
	Common::String line;
	int y = rect.top + font->getFontAscent();
	for (uint start = 0; start < text.size();) {
		uint space = start, end;
		while (space < text.size() && text[space] != ' ')
			space++;
		for (end = space; end < text.size() && text[end] == ' '; end++)
			;
		if (font->getStringWidth(line + text.substr(start, space - start)) >= rect.width()) {
			drawText(line, rect.left + 1, y, "Garamond", 14, kSrcOr);
			line.clear();
			y += font->getFontHeight();
		}
		line += text.substr(start, end - start);
		start = end;
	}
	drawText(line, rect.left + 1, y, "Garamond", 14, kSrcOr);
}

Common::Rect Lesson::getSpan(const Common::Point &start, const Common::Point &pos, const Common::Rect &area) {
	Common::Rect rect(MIN(start.x, pos.x), MIN(start.y, pos.y), MAX(start.x, pos.x), MAX(start.y, pos.y));
	rect.clip(area);
	return rect;
}

Lesson::Shape Lesson::loadPicture(int num) {
	Common::ScopedPtr<Common::SeekableReadStreamEndian> stream;
	for (auto &it : g_director->_allSeenResFiles) {
		if (it._value->hasResource(MKTAG('P', 'I', 'C', 'T'), _resId + num))
			stream.reset(it._value->getResource(MKTAG('P', 'I', 'C', 'T'), _resId + num));
	}
	Image::PICTDecoder pict;
	if (!stream || stream->size() < 10)
		return Shape();

	int16 side[4];		// Top, left, bottom and right
	stream->seek(2);
	for (int i = 0; i < 4; i++)
		side[i] = stream->readSint16BE();
	stream->seek(0);
	pict.setFontManager(g_director->_wm->_fontMan);
	if (side[1] > side[3] || side[0] > side[2] || !pict.loadStream(*stream) || !pict.getSurface() || !pict.getPalette().empty()) {
		warning("Lesson::loadPicture(): Picture %d is damaged", _resId + num);
		return Shape();
	}

	const Graphics::Surface *surface = pict.getSurface();
	Shape shape(Common::Rect(side[1], side[0], side[3], side[2]));
	for (int y = 0; y < MIN<int>(surface->h, shape.bounds.height()); y++) {
		for (int x = 0; x < MIN<int>(surface->w, shape.bounds.width()); x++) {
			// They have one bit per pixel and no palette
			if (surface->getPixel(x, y))
				shape.set(shape.bounds.left + x, shape.bounds.top + y);
		}
	}
	return shape;
}

Common::String Lesson::getString(uint offset) const {
	if (offset >= _code.size() || offset + _code[offset] >= _code.size())
		return Common::String();
	return Common::String((const char *)&_code[offset + 1], _code[offset]);
}

Common::String Lesson::getIndString(int num) {
	for (auto &it : g_director->_allSeenResFiles) {
		if (!it._value->hasResource(MKTAG('S', 'T', 'R', '#'), _resId))
			continue;
		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(it._value->getResource(MKTAG('S', 'T', 'R', '#'), _resId));
		if (num > stream->readUint16BE())
			break;
		while (--num > 0)
			stream->skip(stream->readByte());
		return stream->readPascalString(false);
	}
	return Common::String();
}

uint64 Lesson::getIndPattern(int num) {
	for (auto &it : g_director->_allSeenResFiles) {
		if (!it._value->hasResource(MKTAG('P', 'A', 'T', '#'), _resId))
			continue;
		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(it._value->getResource(MKTAG('P', 'A', 'T', '#'), _resId));
		if (num > stream->readUint16BE())
			break;
		stream->skip(8 * (num - 1));
		return stream->readUint64BE();
	}
	return _pattern;
}

int Lesson::getTicks() const {
	return g_director->getMacTicks();
}

void Lesson::handleEvents() {
	Common::Event event;
	while (!_newButton && g_director->pollEvent(event)) {
		switch (event.type) {
		case Common::EVENT_QUIT:
			g_director->processEventQUIT();
			_quit = true;
			break;
		case Common::EVENT_LBUTTONDOWN:
		case Common::EVENT_LBUTTONUP:
			_down = event.type == Common::EVENT_LBUTTONDOWN;
			_newButton = true;
			if (_down)
				_press = event;
			break;
		default:
			break;
		}
	}
	_mouse = _window->getMousePos();
	_quit |= g_director->shouldQuit();
}

void Lesson::wait(int ticks) {
	const uint32 end = g_system->getMillis() + ticks * 1000 / 60;
	_window->setDirty(true);
	handleEvents();
	g_director->draw();
	while (g_system->getMillis() < end && !_quit) {
		g_system->delayMillis(5);
		handleEvents();
		g_system->updateScreen();
	}
}

bool Lesson::button() {
	handleEvents();
	_newButton = false;
	return _down;
}

void Lesson::update() {
	if (!_hint.empty() && getTicks() > _hintTicks) {
		for (uint i = 0; i < _hint.size(); i++)
			drawText(_hint[i], _hintPos.x, _hintPos.y + 15 * i, "Garamond", 14, kSrcCopy);
		_hint.clear();
		_hintTicks = INT_MAX;
	}
	if (!_workArea.isEmpty())
		setPointer(_workArea.contains(_mouse) && !_textBox.contains(_mouse) ? Graphics::kMacCursorCrossHair : Graphics::kMacCursorArrow);
}

void Lesson::waitPress() {
	while (!button() && !_quit)
		idle();
}

void Lesson::waitRelease() {
	while (button() && !_quit)
		idle();
}

void Lesson::waitInput() {
	waitClick();
	_menuItem = -1;
	Graphics::MacMenu *menu = g_director->_wm->getMenu();
	if (_quit || _mouse.y >= 20 || !menu)
		return;

	// Returns when the button is up again
	_menuItem = 0;
	g_director->_wm->processEvent(_press);
	_down = false;
	_menu = menu->getLastSelectedMenuItem();
	const int item = menu->getLastSelectedSubmenuItem() + 1;
	if (_menu >= 0 && item >= 1 && item <= 6 && menu->getEnabled(menu->getMenuItem(_menu)) && menu->getEnabled(menu->getSubMenuItem(menu->getMenuItem(_menu), item - 1))) {
		_menuItem = item;
		tickMenuItem(_menu, item);
	}
}

void Lesson::tickMenuItem(int menuNum, int item) {
	Graphics::MacMenu *menu = g_director->_wm->getMenu();
	Graphics::MacMenuItem *menuItem = menu ? menu->getMenuItem(menuNum) : nullptr;
	for (int i = 0; i < 6 && menuItem && menuItem->submenu && i < menu->numberOfMenuItems(menuItem); i++)
		menu->setCheckMark(menu->getSubMenuItem(menuItem, i), i == item - 1);
}

void Lesson::setHint(int ticks, int x, int y, const Common::StringArray &lines) {
	_hintTicks = getTicks() + ticks;
	_hintPos = Common::Point(x, y);
	_hint = lines;
}

void Lesson::setPointer(Graphics::MacCursorType type) {
	if (type != _pointer)
		g_director->_wm->replaceCursor(type);
	_pointer = type;
}

void Lesson::setMouse(const Common::Point &pos) {
	const Common::Rect &rect = _window->getMacWindow()->getInnerDimensions();
	g_system->warpMouse(rect.left + pos.x, rect.top + pos.y);
}

void Lesson::initPatterns() {
	static const byte kArrow[][2] = { { 44, 47 }, { 50, 41 }, { 50, 44 }, { 55, 44 }, { 55, 50 }, { 50, 50 }, { 50, 53 } };
	for (int i = 0; i < 2; i++) {
		Common::Array<Common::Point> points;
		for (int j = 0; j < ARRAYSIZE(kArrow); j++)
			points.push_back(Common::Point(i ? 534 - kArrow[j][0] : kArrow[j][0], kArrow[j][1]));
		_arrows[i] = makePolygon(points);
	}
	_firstPattern = 1;
}

void Lesson::drawArrow(bool isRight) {
	static const byte kArrow[][2] = { { 44, 47 }, { 50, 41 }, { 50, 44 }, { 55, 44 }, { 55, 50 }, { 50, 50 }, { 50, 53 }, { 44, 47 } };
	for (int i = 0; i + 1 < ARRAYSIZE(kArrow); i++) {
		if (isRight)
			line(534 - kArrow[i][0], kArrow[i][1], 534 - kArrow[i + 1][0], kArrow[i + 1][1]);
		else
			line(kArrow[i][0], kArrow[i][1], kArrow[i + 1][0], kArrow[i + 1][1]);
	}
}

void Lesson::drawNoPattern(int x) {
	line(x + 4, 44, x + 6, 46);
	line(x + 9, 44, x + 7, 46);
	line(x + 3, 47, x + 10, 47);
	line(x + 4, 50, x + 6, 48);
	line(x + 7, 48, x + 9, 50);
}

void Lesson::scrollPatterns(Common::Point pos) {
	const Common::Rect arrows[] = { Common::Rect(42, 41, 59, 55), Common::Rect(476, 41, 493, 55) };
	int count = 0;
	bool isRight = false;
	while ((arrows[0].contains(pos) || arrows[1].contains(pos)) && button() && !_quit) {
		isRight = arrows[1].contains(pos);
		if (!count++)
			paint(_arrows[isRight], kBlack);

		if (_firstPattern != (isRight ? 14 : 1)) {
			_firstPattern += isRight ? 1 : -1;
			_pattern = getIndPattern(isRight ? _firstPattern + 25 : _firstPattern);

			const Common::Rect &bar = kPatternBar;
			Common::Rect cell(bar.left, bar.top, bar.left + 16, bar.bottom);
			if (isRight)
				cell.translate(bar.width() - 16, 0);
			Graphics::ManagedSurface old;
			old.copyFrom(_stage->getSubArea(bar));
			_stage->copyRectToSurface(old, bar.left + (isRight ? 0 : 16), bar.top, Common::Rect(isRight ? 16 : 0, 0, bar.width() - (isRight ? 0 : 16), bar.height()));
			const bool isNone = _firstPattern == 1;
			paintRect(cell, isNone ? kWhite : _pattern);
			if (isNone)
				drawNoPattern(60);
			line(cell.left, bar.top, cell.left, bar.bottom);
		}
		wait(count == 1 ? 4 : 1);
		pos = _mouse;
	}

	if (count) {
		paintRect(inset(arrows[isRight], 1), kWhite);
		drawArrow(isRight);
	}
}

bool Lesson::takePattern(const Common::Point &pos, int x, const Common::Rect &box) {
	const bool isNone = _firstPattern == 1 && Common::Rect(60, 41, 75, 54).contains(pos);
	_pattern = kWhite;
	for (int i = 0; i < 64 && !isNone; i++) {
		const int row = i / 8;		// The last row of the pattern is the one above the first
		_pattern = _pattern << 1 | (isBlack(x + i % 8, row == 7 ? 47 : 48 + row) ? 1 : 0);
	}

	paintRect(box, _pattern);
	if (isNone)
		drawNoPattern(box.left);
	return !isNone;
}

} // End of namespace Director
