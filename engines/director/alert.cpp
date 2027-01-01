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
 */


#include "common/system.h"

#include "graphics/font.h"
#include "graphics/managed_surface.h"
#include "graphics/macgui/macdialog.h"
#include "graphics/macgui/macfontmanager.h"
#include "graphics/macgui/macwindowmanager.h"

#include "gui/message.h"

#include "director/director.h"
#include "director/alert.h"
#include "director/shape-mask.h"
#include "director/videoworks-window.h"

namespace Director {

// All relative to the top left corner of the alert
struct AlertLayout {
	int16 width, height;
	int16 iconX, iconY;
	int16 textX, textY;
	int16 buttonX, buttonY, buttonWidth, buttonHeight;
};

static const AlertLayout alertMac2 = { 322, 152, -1, -1, 24, 14, 223, 113, 88, 28 };	// Without an icon, also Director 3
static const AlertLayout alertMac4 = { 396, 186, 31, 21, 84, 18, 291, 141, 88, 28 };
static const AlertLayout alertMac5 = { 405, 104, 28, 18, 84, 18, 303, 60, 87, 26 };
static const AlertLayout alertMac7 = { 428, 171, 19, 18, 70, 23, 350, 135, 64, 26 };
static const AlertLayout alertMac8 = { 374, 110, 23, 15, 75, 15, 298, 72, 64, 26 };
static const AlertLayout alertWin4 = { 386, 195, 26, 35, 78, 32, 290, 159, 80, 20 };
static const AlertLayout alertWin5 = { 345, 125, 14, 33, 54, 33, 135, 88, 75, 23 };

enum {
	kAlertMenuBarHeight = 20,
	kAlertIconSize = 32,
	kAlertMargin = 13,
	kAlertTitleHeight = 18
};

class AlertDialog : public Graphics::MacDialog {
public:
	AlertDialog(const Common::U32String &text, Graphics::MacDialogButtonArray *buttons);

	void paint() override;
	bool fitsScreen() const { return _bbox.left >= 0 && _bbox.top >= 0 && _bbox.right < _screen->w && _bbox.bottom < _screen->h; }

protected:
	/** Only an empty box like the one of old alerts for Mac, with its outer rect. */
	AlertDialog(const Common::Rect &box, Graphics::MacDialogButtonArray *buttons);

	uint32 color(uint32 rgb) const { return _wm->findBestColor(rgb >> 16, (rgb >> 8) & 0xff, rgb & 0xff); }
	const Graphics::Font *windowsFont(const char *name, int size, int slant) const;
	void drawEdges(const Common::Rect &r, uint32 topLeft, uint32 bottomRight);
	void drawBevel(Common::Rect r);
	void drawPattern(int x, int y, const char *row, int width, int repeated);
	void drawIcon(int x, int y);
	void drawMacBox();
	void drawMacOS9Box(const Common::Rect &button, bool pressed);
	void drawMacButton(const Common::Rect &button, bool isDefault, bool pressed);
	void drawWindowsBox(const Common::Rect &button, bool pressed);

	const AlertLayout *_layout;
	const Graphics::Font *_textFont;
	Common::Array<Common::U32String> _lines;
	bool _windows, _old;
	bool _wasPressed = false;
	bool _isMacOS9 = false;	// Director 7 has its own box there, later ones have the alert of the system
};

AlertDialog::AlertDialog(const Common::U32String &text, Graphics::MacDialogButtonArray *buttons) :
	MacDialog(g_director->_wm->_screen, g_director->_wm, 0, nullptr, 0, buttons, 0) {
	_windows = g_director->getPlatform() == Common::kPlatformWindows;
	_old = g_director->getVersion() < 500;
	const bool isMac2 = !_windows && g_director->getVersion() < 400;
	_isMacOS9 = !_windows && g_director->getVersion() >= 700;
	_layout = _isMacOS9 ? (g_director->getVersion() < 800 ? &alertMac7 : &alertMac8) : _windows ? (_old ? &alertWin4 : &alertWin5) : isMac2 ? &alertMac2 : (_old ? &alertMac4 : &alertMac5);

	_textFont = _font;
	if (_windows)
		_textFont = _old ? windowsFont("System", 12, Graphics::kMacFontRegular) : windowsFont("MS Sans Serif", 9, Graphics::kMacFontRegular);
	// The Mac fonts have their characters at the places of Mac Roman
	_textFont->wordWrapText(_windows ? text : Common::U32String(text.encode(Common::kMacRoman), Common::kISO8859_1), _layout->width - _layout->textX - kAlertMargin, _lines);

	// The box grows with the text, but Director 4 and 7 have a fixed one that we only enlarge when needed
	const int textSpace = _layout == &alertMac8 ? _textFont->getFontHeight() : _old || _isMacOS9 ? _layout->buttonY - _layout->textY - 4 : kAlertIconSize;
	const int extra = MAX<int>(0, _lines.size() * _textFont->getFontHeight() - textSpace);
	const int height = _layout->height + extra;

	// The Mac centres it below the menu bar, only Director 4 has its own place. On Mac OS 9 a fifth of the free space is above it. The ones of Windows are above the centre
	const int space = _screen->h - height;
	const int free = _screen->h - kAlertMenuBarHeight - (_layout->height + 1);	// With the shadow
	const int top = _isMacOS9 ? CLIP(kAlertMenuBarHeight + free / 5, 0, MAX(space - 2, 0)) : _windows ? space / 4 : _layout == &alertMac4 ? CLIP(_screen->h / 4 - 35, 0, MAX(space - 1, 0)) : (space + kAlertMenuBarHeight) / 2;
	const int left = _isMacOS9 ? (_screen->w - (_layout->width + 1)) / 2 : (_screen->w - _layout->width + (_windows ? 0 : 1)) / 2;
	_bbox = Common::Rect(Common::Point(left, top), _layout->width, height);
	(*_buttons)[0]->bounds = Common::Rect(Common::Point(_bbox.left + _layout->buttonX, _bbox.top + _layout->buttonY + extra), _layout->buttonWidth, _layout->buttonHeight);
	_tempSurface->create(_bbox.width() + 1, _bbox.height() + 1, _screen->format);
}

AlertDialog::AlertDialog(const Common::Rect &box, Graphics::MacDialogButtonArray *buttons) :
	MacDialog(g_director->_wm->_screen, g_director->_wm, 0, nullptr, 0, buttons, 0), _layout(nullptr), _textFont(_font), _windows(false), _old(true) {
	_bbox = box;
	_tempSurface->create(_bbox.width() + 1, _bbox.height() + 1, _screen->format);
}

const Graphics::Font *AlertDialog::windowsFont(const char *name, int size, int slant) const {
	const int id = _wm->_fontMan->registerWindowsFont(name);
	return id == -1 ? _font : _wm->_fontMan->getFont(Graphics::MacFont(id, size, slant));
}

void AlertDialog::drawEdges(const Common::Rect &r, uint32 topLeft, uint32 bottomRight) {
	_screen->hLine(r.left, r.top, r.right - 1, topLeft);
	_screen->vLine(r.left, r.top, r.bottom - 1, topLeft);
	_screen->hLine(r.left, r.bottom - 1, r.right - 1, bottomRight);
	_screen->vLine(r.right - 1, r.top, r.bottom - 1, bottomRight);
}

void AlertDialog::drawBevel(Common::Rect r) {
	static const uint32 colors[2][2] = { { 0xdfdfdf, 0x000000 }, { 0xffffff, 0x808080 } };
	for (int i = 0; i < 2; i++) {
		drawEdges(r, color(colors[i][0]), color(colors[i][1]));
		r.grow(-1);
	}
}

// The caution icon of the Mac, a triangle with an exclamation mark
static const uint32 macCautionIcon[kAlertIconSize] = {
	0x00018000, 0x0003c000, 0x0003c000, 0x00066000, 0x00066000, 0x000c3000, 0x000c3000, 0x00181800,
	0x00199800, 0x0033cc00, 0x0033cc00, 0x0063c600, 0x0063c600, 0x00c3c300, 0x00c3c300, 0x0183c180,
	0x0183c180, 0x0303c0c0, 0x0303c0c0, 0x0603c060, 0x06018060, 0x0c018030, 0x0c000030, 0x18000018,
	0x18018018, 0x3003c00c, 0x3003c00c, 0x60018006, 0x60000006, 0xc0000003, 0xffffffff, 0x7ffffffe,
};

// The one of Mac OS 9 in its colors
static const char *const macOS9CautionIcon[kAlertIconSize] = {
	"...............00...............", "..............0000..............",
	"..............0880..............", ".............00yf00.............",
	".............08yf80.............", "............00yfyn00............",
	"............08yfyy80............", "...........00yfyyyn00...........",
	"...........08yfyyyy80...........", "..........00yfyyyyyn00..........",
	"..........08yf8448yy80..........", ".........00yfy4004yyn00.........",
	".........08yfy0000yyy80.........", "........00yfyy0000yyyn00........",
	"........08yfyy0000yyyy80........", ".......00yfyyy0000yyyyn00.......",
	".......08yfyyy0000yyyyy80.......", "......00yfyyyy0000yyyyyn00......",
	"......08yfyyyy0000yyyyyy80......", ".....00yfyyyyy4004yyyyyyn00.....",
	".....08yfyyyyy8008yyyyyyy80.....", "....00yfyyyyyyy44yyyyyyyyn00....",
	"....08yfyyyyyyyyyyyyyyyyyy80....", "...00yfyyyyyyyyyyyyyyyyyyyn00...",
	"...08yfyyyyyyy8008yyyyyyyyy80...", "..00yfyyyyyyyy0000yyyyyyyyyn00..",
	"..08yfyyyyyyyy0000yyyyyyyyyy80..", ".00yfyyyyyyyyy8008yyyyyyyyyyn00.",
	".08yfyyyyyyyyyyyyyyyyyyyyyyyy80.", "00nnnnnnnnnnnnnnnnnnnnnnnnnnnn00",
	"00555555555555555555555555555500", ".000000000000000000000000000000.",
};

// The default button of Mac OS 9 with its ring: 9 columns of the left and of the right side, the ones between them are the same.
// The row in the middle is repeated, too
enum { kMacOS9ButtonRows = 15, kMacOS9ButtonSide = 9, kMacOS9ButtonRepeated = 7 };
static const char *const macOS9Button[2][kMacOS9ButtonRows] = { {
	"...200000000002...", "..0dddddddddddc0..", ".0ddaaaaaaaaaaab0.",
	"2dda7200000027aa82", "0da70bddddddb07a70", "0da2bfffffffdb2a70",
	"0da0dffddddda70a70", "0da0dfdddddda70a70", "0da0dfdddddaa70a70",
	"0da2bdaaaaaa772a70", "0da70b777777707a70", "2caa7200000027a872",
	".0baaaaaaaaaaa870.", "..08777777777770..", "...200000000002...",
}, {
	"...200000000002...", "..0dddddddddddc0..", ".0ddaaaaaaaaaaab0.",
	"2dda7200000027aa82", "0da704444444407a70", "0da244555555672a70",
	"0da045566666780a70", "0da045666666780a70", "0da045666667780a70",
	"0da246777777882a70", "0da707888888807a70", "2caa7200000027a872",
	".0baaaaaaaaaaa870.", "..08777777777770..", "...200000000002...",
} };

// Draws a row of pixels: 0 to f are greys, y and n yellow and brown, dots are left out. The one in the middle is repeated
void AlertDialog::drawPattern(int x, int y, const char *row, int width, int repeated) {
	for (int i = 0; i < width; i++) {
		if (row[i] != '.') {
			const uint32 grey = (row[i] <= '9' ? row[i] - '0' : row[i] - 'a' + 10) * 0x111111;
			const int count = i == width / 2 ? repeated + 1 : 1;
			_screen->hLine(x, y, x + count - 1, color(row[i] == 'y' ? 0xffff00 : row[i] == 'n' ? 0xcc9966 : grey));
			x += count;
		} else {
			x++;
		}
	}
}

// Windows has a similar one with a shadow
void AlertDialog::drawIcon(int x, int y) {
	const uint32 black = color(0), yellow = color(0xffff00), shadow = color(0x808080);

	if (_isMacOS9) {
		for (int i = 0; i < kAlertIconSize; i++)
			drawPattern(x, y + i, macOS9CautionIcon[i], kAlertIconSize, 0);
		return;
	}

	if (!_windows) {
		for (int i = 0; i < kAlertIconSize; i++)
			for (int j = 0; j < kAlertIconSize; j++)
				if (macCautionIcon[i] & (0x80000000u >> j))
					_screen->setPixel(x + j, y + i, black);

		return;
	}

	const int last = kAlertIconSize - 1;
	for (int i = 0; i <= last - 2; i++)
		_screen->hLine(x + last / 2 - i / 2 + 2, y + i + 2, x + last / 2 + 2 + i / 2, shadow);

	for (int i = 0; i <= last - 2; i++) {
		const int left = x + last / 2 - i / 2, right = x + last / 2 + 1 + i / 2;
		_screen->hLine(left, y + i, right, i == last - 2 ? black : yellow);
		_screen->hLine(left, y + i, left, black);
		_screen->hLine(right, y + i, right, black);
	}

	_screen->fillRect(Common::Rect(x + 14, y + 10, x + 18, y + 18), black);
	_screen->fillRect(Common::Rect(x + 15, y + 18, x + 17, y + 21), black);
	_screen->fillRect(Common::Rect(x + 14, y + 23, x + 18, y + 26), black);
}

void AlertDialog::drawMacBox() {
	const uint32 frame[] = { 0xccccff, 0xbbbbbb, _old ? 0x666699u : 0x7a7a99u };	// The first one is what 256 colors have
	const uint32 back = color(_old ? 0xffffff : 0xdddddd), black = color(0);
	Common::Rect r(_bbox);
	_screen->fillRect(r, black);
	for (uint i = 0; i < ARRAYSIZE(frame); i++) {
		r.grow(-1);
		drawEdges(r, color(frame[i]), color(frame[ARRAYSIZE(frame) - 1 - i]));
	}

	// Both corners of the inner edge are dark, too
	_screen->setPixel(r.right - 1, r.top, color(frame[ARRAYSIZE(frame) - 1]));
	_screen->setPixel(r.left, r.bottom - 1, color(frame[ARRAYSIZE(frame) - 1]));
	r.grow(-1);
	_screen->frameRect(r, black);
	r.grow(-1);
	_screen->fillRect(r, back);
}

void AlertDialog::drawMacOS9Box(const Common::Rect &button, bool pressed) {
	const bool isSystem = _layout == &alertMac8;
	const uint32 edges[2][2] = {
		{ isSystem ? 0xff9999u : 0xbbbbbbu, isSystem ? 0xff6666u : 0x555555u },
		{ 0xffffff, 0x999999 }
	};

	Common::Rect r(_bbox);
	_screen->fillRect(r, color(isSystem ? 0xdddddd : 0xffffff));
	_screen->frameRect(r, color(0));
	_screen->hLine(r.left + 2, r.bottom, r.right, color(0));
	_screen->vLine(r.right, r.top + 2, r.bottom, color(0));

	for (int i = 0; i < 2; i++) {
		r.grow(-1);
		drawEdges(r, color(edges[i][0]), color(edges[i][1]));
		_screen->setPixel(r.right - 1, r.top, color(edges[0][0]));
		_screen->setPixel(r.left, r.bottom - 1, color(edges[0][0]));
	}

	for (int y = 0; y < button.height(); y++) {
		const int after = y - (button.height() - kMacOS9ButtonRows);
		drawPattern(button.left, button.top + y, macOS9Button[pressed][MAX(MIN<int>(y, kMacOS9ButtonRepeated), after)], 2 * kMacOS9ButtonSide, button.width() - 2 * kMacOS9ButtonSide);
	}

	// Director 7 draws the ring first, so the corners of the button are white until it is pressed
	_wasPressed |= pressed;
	if (isSystem || _wasPressed)
		return;

	r = button;
	r.grow(-3);

	for (int i = 0; i < 2; i++) {
		const int y = i ? r.bottom - 1 : r.top, next = i ? y - 1 : y + 1;
		_screen->hLine(r.left, y, r.left + 1, color(0xffffff));
		_screen->hLine(r.right - 2, y, r.right - 1, color(0xffffff));
		_screen->setPixel(r.left, next, color(0xffffff));
		_screen->setPixel(r.right - 1, next, color(0xffffff));
	}
}

// The rect of the default button is the one of its ring
void AlertDialog::drawMacButton(const Common::Rect &button, bool isDefault, bool pressed) {
	const uint32 back = color(_old ? 0xffffff : 0xdddddd), black = color(0);
	const uint32 inside = pressed ? black : color(_old ? 0xffffff : 0xeeeeee);
	const uint32 fills[] = { black, back, black, inside };
	static const int insets[] = { 0, 3, 4, 5 };
	const int radius = (button.height() - (isDefault ? 8 : 0)) / 4;
	const int radii[] = { 8, 5, radius, radius - 1 };

	for (uint i = isDefault ? 0 : 2; i < ARRAYSIZE(fills); i++) {
		Common::Rect b(button);
		b.grow(-(insets[i] - (isDefault ? 0 : 4)));

		const ShapeMask shape(kImageShapeRoundRect, b.width(), b.height(), radii[i]);
		for (int y = 0; y < b.height(); y++)
			for (int x = 0; x < b.width(); x++)
				if (shape.contains(x, y))
					_screen->setPixel(b.left + x, b.top + y, fills[i]);
	}
}

void AlertDialog::drawWindowsBox(const Common::Rect &button, bool pressed) {
	const uint32 grey = color(0xc0c0c0), black = color(0), white = color(0xffffff);
	_screen->fillRect(_bbox, grey);
	drawBevel(_bbox);

	Common::Rect r(_bbox);
	r.grow(-3);
	Common::Rect title(r.left, r.top, r.right, r.top + kAlertTitleHeight);
	_screen->fillRect(title, color(0x000080));

	const Graphics::Font *font = windowsFont("MS Sans Serif", 9, Graphics::kMacFontBold);
	Common::String name = g_director->getEXEName();
	if (name.contains('.'))
		name = Common::String(name.c_str(), name.findLastOf('.'));
	font->drawString(_screen, name.empty() ? "Director" : name, title.left + 2, title.top + (title.height() - font->getFontHeight()) / 2, title.width() - 24, white);

	Common::Rect close(title.right - 18, title.top + 2, title.right - 2, title.bottom - 2);
	_screen->fillRect(close, grey);
	drawBevel(close);
	for (int i = 0; i < 2; i++) {
		_screen->drawLine(close.left + 4 + i, close.top + 3, close.left + 10 + i, close.top + 9, black);
		_screen->drawLine(close.left + 10 + i, close.top + 3, close.left + 4 + i, close.top + 9, black);
	}

	r.top = title.bottom + 1;
	if (_old)
		_screen->fillRect(r, white);

	_screen->fillRect(button, grey);
	_screen->frameRect(button, black);
	Common::Rect b(button);
	b.grow(-1);
	if (pressed)
		_screen->frameRect(b, color(0x808080));
	else
		drawBevel(b);

	b.grow(-3);
	for (int x = b.left; x < b.right; x++)
		for (int y = b.top; y < b.bottom; y++)
			if ((x == b.left || x == b.right - 1 || y == b.top || y == b.bottom - 1) && !((x + y) & 1))
				_screen->setPixel(x, y, black);
}

void AlertDialog::paint() {
	if (!_needsRedraw)
		return;
	_needsRedraw = false;

	const Common::Rect &button = (*_buttons)[0]->bounds;
	const bool pressed = _pressedButton == 0 && _mouseOverPressedButton;
	if (_windows) {
		drawWindowsBox(button, pressed);
	} else if (_isMacOS9) {
		drawMacOS9Box(button, pressed);
	} else {
		drawMacBox();
		drawMacButton(button, true, pressed);
	}

	if (_layout->iconX >= 0)
		drawIcon(_bbox.left + _layout->iconX, _bbox.top + _layout->iconY);

	const int height = _textFont->getFontHeight();
	for (uint i = 0; i < _lines.size(); i++)
		_textFont->drawString(_screen, _lines[i], _bbox.left + _layout->textX, _bbox.top + _layout->textY + i * height, _layout->width - _layout->textX, color(0));

	const int push = _windows && pressed ? 1 : 0;
	_textFont->drawString(_screen, (*_buttons)[0]->text, button.left + push, button.top + push + (button.height() - height) / 2, button.width(), color(pressed && !_windows ? 0xffffff : 0), Graphics::kTextAlignCenter);
}

void showAlert(const Common::U32String &text) {
	Graphics::MacDialogButtonArray buttons;
	buttons.push_back(new Graphics::MacDialogButton("OK", 0, 0, 2, 2)); // The dialog places and deletes it
	AlertDialog alert(text, &buttons);
	if (alert.fitsScreen()) {
		g_director->_wm->sayText(text);
		alert.run();
	} else {
		GUI::MessageDialog dialog(text);
		dialog.runModal();
	}
}

enum {
	kListBoxWidth = 300,
	kListBoxHeight = 157,
	kListBoxFrame = 8,
	kListRows = 10,
	kListRowHeight = 15,
	kListThumbSlopX = 24,	// The mouse can leave the scroll bar this far while it drags the thumb
	kListThumbSlopY = 112,
	kListScrollDelay = 200	// Before a pressed arrow repeats
};

class ListDialog : public AlertDialog {
public:
	ListDialog(const Common::Point &pos, Graphics::MacDialogButtonArray *buttons, const Common::StringArray &items, ListMode mode);

	void paint() override;
	bool processEvent(const Common::Event &event) override;

	Common::Array<bool> _isSelected;

private:
	enum Drag {
		kDragNone,
		kDragOne,		// Only the item below the mouse is selected
		kDragRange,		// All from _anchor to the mouse
		kDragSet		// All below the mouse become _setsSelected
	};

	int maxTop() const { return MAX<int>(0, _items.size() - kListRows); }
	int thumbPos() const { return 16 + (maxTop() ? (_bar.height() - 48) * _top / maxTop() : 0); }
	void scrollTo(int top);
	void drawShadedBar(const Common::Point &pattern);
	void drawThumbOutline(const Common::Point &pattern, bool isShaded);
	void dragThumb(const Common::Point &pos);
	void select(int from, int to, bool isSelected);
	void selectAll(bool isSelected) { select(0, _items.size() - 1, isSelected); }
	void press(int row);
	void drag(int row);

	const Common::StringArray &_items;
	const ListMode _mode;
	Common::Rect _list, _bar;
	int _top = 0;
	int _arrow = 0;			// Pressed
	int _thumbOffset = -1;	// While it is dragged
	int _outline = -1;		// Place of the dragged outline, -1 if the mouse is too far away
	Drag _drag = kDragNone;
	int _anchor = 0;
	int _lastRow = -1;
	bool _setsSelected = true;
	uint32 _lastClick = 0;
	uint32 _nextScroll = 0;
};

ListDialog::ListDialog(const Common::Point &pos, Graphics::MacDialogButtonArray *buttons, const Common::StringArray &items, ListMode mode) :
	AlertDialog(Common::Rect(pos.x - kListBoxFrame, pos.y - kListBoxFrame, pos.x + kListBoxWidth + kListBoxFrame, pos.y + kListBoxHeight + kListBoxFrame), buttons), _items(items), _mode(mode) {
	_isSelected.resize(_items.size());
	if (!_items.empty())
		_isSelected[0] = true;
	_list = Common::Rect(Common::Point(pos.x + 4, pos.y + 4), 176, kListRows * kListRowHeight);
	_bar = Common::Rect(_list.right, _list.top - 1, _list.right + 16, _list.bottom + 1);
	(*_buttons)[0]->bounds = Common::Rect(Common::Point(pos.x + 201, pos.y + 33), 96, 36);
	(*_buttons)[1]->bounds = Common::Rect(Common::Point(pos.x + 205, pos.y + 92), 88, 28);
}

void ListDialog::scrollTo(int top) {
	top = CLIP(top, 0, maxTop());
	_needsRedraw |= top != _top;
	_top = top;
}

void ListDialog::select(int from, int to, bool isSelected) {
	for (int i = MIN(from, to); i <= MAX(from, to); i++)
		_isSelected[i] = isSelected;
	_needsRedraw = true;
}

void ListDialog::press(int row) {
	const int flags = _mode == kListSingle ? 0 : g_system->getEventManager()->getModifierState();
	const bool isShift = flags & Common::KBD_SHIFT;
	const bool isCommand = flags & (Common::KBD_CTRL | Common::KBD_META);
	const bool isItem = row < (int)_items.size();
	_drag = kDragSet;
	_setsSelected = isShift || !isItem || !_isSelected[row];

	if (isShift && _mode == kListContiguous) {
		// From the first selected item, or from the last one if this is above them
		int first = 0, last = _items.size() - 1;
		while (first < last && !_isSelected[first])
			first++;
		while (last > first && !_isSelected[last])
			last--;
		_drag = kDragRange;
		_anchor = !isItem || !_isSelected[first] ? row : row < first ? last : first;
	} else if (!isShift && !isCommand) {
		_drag = kDragOne;
	}

	if (_drag != kDragSet || (isCommand && _mode == kListContiguous))
		selectAll(false);
	if (!isItem)
		_drag = kDragNone;
	else if (_drag == kDragRange)
		select(_anchor, row, true);
	else
		select(row, row, _drag == kDragOne || _setsSelected);
	_lastRow = row;
}

void ListDialog::drag(int row) {
	row = MIN<int>(row, _items.size() - 1);
	if (row == _lastRow)
		return;
	if (_drag != kDragSet)
		selectAll(false);
	select(_drag == kDragRange ? _anchor : _drag == kDragSet ? _lastRow : row, row, _drag != kDragSet || _setsSelected);
	_lastRow = row;
}

bool ListDialog::processEvent(const Common::Event &event) {
	const Common::Point pos(event.mouse);
	switch (event.type) {
	case Common::EVENT_LBUTTONDOWN:
		if (_list.contains(pos)) {
			const int row = _top + (pos.y - _list.top) / kListRowHeight;
			const uint32 now = g_system->getMillis();
			_shouldClose = row == _lastRow && now - _lastClick < g_system->getDoubleClickTime();

			if (_shouldClose)
				_pressedButton = 0;
			_lastClick = now;
			press(row);
			return true;
		}

		if (_bar.contains(pos)) {
			const int y = pos.y - _bar.top;
			if (!maxTop()) {
				return true;
			} else if (y < 16 || y >= _bar.height() - 16) {
				_arrow = y < 16 ? -1 : 1;
				_needsRedraw = true;
				scrollTo(_top + _arrow);
				_nextScroll = g_system->getMillis() + kListScrollDelay;
			} else if (y < thumbPos()) {
				scrollTo(_top - (kListRows - 1));
			} else if (y >= thumbPos() + 16) {
				scrollTo(_top + (kListRows - 1));
			} else {
				_thumbOffset = y - thumbPos();
				dragThumb(pos);
			}

			return true;
		}
		break;

	case Common::EVENT_MOUSEMOVE:
		if (_drag && pos.x >= _list.left && pos.x < _list.right) {
			if (pos.y < _list.top || pos.y >= _list.bottom)
				scrollTo(_top + (pos.y < _list.top ? -1 : 1));
			drag(_top + CLIP<int>(pos.y - _list.top, 0, _list.height() - 1) / kListRowHeight);
		}

		if (_thumbOffset >= 0)
			dragThumb(pos);
		return _drag || _arrow || _thumbOffset >= 0;

	case Common::EVENT_LBUTTONUP: {
		const bool wasPressed = _drag || _arrow || _thumbOffset >= 0;
		_needsRedraw |= _arrow != 0;
		_drag = kDragNone;
		_arrow = 0;

		if (_thumbOffset >= 0) {
			dragThumb(pos);
			if (_outline >= 0)
				scrollTo(((_outline - 16) * maxTop() + (_bar.height() - 48) / 2) / (_bar.height() - 48));
		}

		_thumbOffset = -1;
		_outline = -1;
		return wasPressed;
	}

	default:
		break;
	}

	return false;
}

// The scroll bar of System 7 on a screen with at least 256 colors
void ListDialog::drawShadedBar(const Common::Point &pattern) {
	static const uint16 outline[] = { 0x0100, 0x0280, 0x0440, 0x0820, 0x1010, 0x3c78, 0x0440, 0x0440, 0x0440, 0x07c0 };
	static const uint16 inside[] = { 0, 0x0100, 0x0380, 0x07c0, 0x0fe0, 0x0380, 0x0380, 0x0380, 0x0380, 0 };
	static const uint16 disabled[] = { 0x0180, 0x0240, 0x0420, 0x0810, 0x1008, 0x3c3c, 0x0420, 0x0420, 0x0420, 0x07e0 };
	const uint32 black = color(0), light = color(0xffffff), face = color(0xdddddd), dark = color(0x777777);
	const uint32 thumbLight = color(0xccccff), thumbDark = color(0x333366), purple = color(0xa3a3d7);
	const bool isEnabled = maxTop() > 0;
	const int length = _bar.height(), size = _bar.width();

	_screen->fillRect(_bar, isEnabled ? face : color(0xeeeeee));
	_screen->frameRect(_bar, black);

	for (int end = 0; end < 2; end++) {
		const Common::Rect button(_bar.left + 1, end ? _bar.bottom - size + 1 : _bar.top + 1, _bar.right - 1, end ? _bar.bottom - 1 : _bar.top + size - 1);
		_screen->hLine(button.left, end ? button.top - 1 : button.bottom, button.right - 1, isEnabled ? black : dark);
		if (isEnabled)
			drawEdges(button, light, dark);

		const bool isPressed = _arrow == (end ? 1 : -1);
		for (int row = 0; row < ARRAYSIZE(outline); row++) {
			const int y = end ? _bar.bottom - 4 - row : _bar.top + 3 + row;
			for (int x = 0; x < size; x++) {
				const uint16 bit = 0x8000 >> x;
				if (!isEnabled) {
					if (disabled[row] & bit)
						_screen->setPixel(_bar.left + x, y, dark);
				} else if ((outline[row] | inside[row]) & bit) {
					_screen->setPixel(_bar.left + x, y, isPressed ? black : outline[row] & bit ? thumbDark : purple);
				}
			}
		}
	}

	if (!isEnabled)
		return;

	for (int y = size; y < length - size; y++) {
		for (int x = 1; x < size - 1; x++) {
			if (((pattern.x + x) & 3) == ((pattern.y + y) & 1 ? 2 : 0))
				_screen->setPixel(_bar.left + x, _bar.top + y, dark);
		}
	}

	const Common::Rect thumb(Common::Point(_bar.left + 1, _bar.top + thumbPos()), size - 2, size);
	_screen->fillRect(thumb, color(0xaaaaaa));
	drawEdges(Common::Rect(thumb.left, thumb.top + 1, thumb.right, thumb.bottom), thumbLight, thumbDark);
	_screen->hLine(thumb.left, thumb.top, thumb.right - 1, color(0x555555));
	for (int row = 0; row < 10; row++)
		_screen->hLine(thumb.left + 4, thumb.top + 3 + row, thumb.left + 9, row == 0 ? purple : row & 1 ? thumbLight : color(0x666699));
}

// Everything but the dots of the pattern is inverted. A shaded thumb covers the outline.
void ListDialog::drawThumbOutline(const Common::Point &pattern, bool isShaded) {
	const uint32 black = color(0), white = color(0xffffff);
	const int thumb = thumbPos(), size = _bar.width();
	for (int y = _outline; y < _outline + size; y++) {
		for (int x = 1; x < size - 1; x++) {
			const bool atEdge = y == _outline || y == _outline + size - 1 || x == 1 || x == size - 2;
			const bool isDot = ((pattern.x + x) & 3) == ((pattern.y + y) & 1 ? 2 : 0);
			if (!atEdge || isDot || (isShaded && y >= thumb && y < thumb + size))
				continue;

			const bool isBlack = _screen->getPixel(_bar.left + x, _bar.top + y) == black;
			_screen->setPixel(_bar.left + x, _bar.top + y, isBlack ? white : black);
		}
	}
}

void ListDialog::dragThumb(const Common::Point &pos) {
	const Common::Rect slop(_bar.left - kListThumbSlopX, _bar.top - kListThumbSlopY, _bar.right + kListThumbSlopX, _bar.bottom + kListThumbSlopY);
	_outline = slop.contains(pos) ? CLIP<int>(pos.y - _bar.top - _thumbOffset, 16, _bar.height() - 32) : -1;
	_needsRedraw = true;
}

void ListDialog::paint() {
	if (!_needsRedraw)
		return;
	if (_arrow && g_system->getMillis() >= _nextScroll)
		scrollTo(_top + _arrow);
	_needsRedraw = _arrow != 0;

	const uint32 black = color(0), white = color(0xffffff);
	drawMacBox();
	const int height = _textFont->getFontHeight();
	for (uint i = 0; i < _buttons->size(); i++) {
		const Graphics::MacDialogButton *button = (*_buttons)[i];
		const Common::Rect &r = button->bounds;
		const bool pressed = _pressedButton == (int)i && _mouseOverPressedButton;
		drawMacButton(r, i == 0, pressed);
		_textFont->drawString(_screen, button->text, r.left, r.top + (r.height() - height) / 2, r.width(), pressed ? white : black, Graphics::kTextAlignCenter);
	}

	Common::Rect frame(_list);
	frame.grow(1);
	_screen->frameRect(frame, black);

	for (int row = 0; row < kListRows && _top + row < (int)_items.size(); row++) {
		const Common::Rect r(_list.left, _list.top + row * kListRowHeight, _list.right, _list.top + (row + 1) * kListRowHeight);
		const bool isSelected = _isSelected[_top + row];
		if (isSelected)
			_screen->fillRect(r, black);
		_textFont->drawString(_screen, _items[_top + row], r.left + 4, r.top, r.width() - 4, isSelected ? white : black);
	}

	const Common::Point pattern(_bar.left - _bbox.left - kListBoxFrame, _bar.top - _bbox.top - kListBoxFrame);
	const bool isShaded = g_director->getVersion() >= 300 && g_director->_colorDepth >= 8;
	if (isShaded)
		drawShadedBar(pattern);
	else
		drawMacScrollBar(_screen, _bar, true, thumbPos(), maxTop() > 0, true, _arrow, pattern);
	if (_outline >= 0)
		drawThumbOutline(pattern, isShaded);
}

Common::Array<int> showListDialog(const Common::Point &pos, const Common::String &okTitle, const Common::String &cancelTitle, const Common::StringArray &items, ListMode mode) {
	Common::Array<int> selected;
	Graphics::MacDialogButtonArray buttons;	// The dialog places and deletes them
	buttons.push_back(new Graphics::MacDialogButton(okTitle.c_str(), 0, 0, 2, 2));
	buttons.push_back(new Graphics::MacDialogButton(cancelTitle.c_str(), 0, 0, 2, 2));

	ListDialog dialog(pos, &buttons, items, mode);
	if (!dialog.fitsScreen()) {
		warning("showListDialog: No space for the dialog");
		return selected;
	}

	const int button = dialog.run();
	if (button == Graphics::kMacDialogQuitRequested)
		g_director->processEventQUIT();
	for (uint i = 0; i < items.size() && button == 0; i++) {
		if (dialog._isSelected[i])
			selected.push_back(i);
	}

	return selected;
}

} // End of namespace Director
