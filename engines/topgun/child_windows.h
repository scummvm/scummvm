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

#ifndef TOPGUN_CHILD_WINDOWS_H
#define TOPGUN_CHILD_WINDOWS_H

#include "common/array.h"
#include "common/keyboard.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str.h"
#include "common/str-enc.h"

namespace Graphics {

class Font;
class ManagedSurface;
class Screen;

} // End of namespace Graphics

namespace Topgun {

class Plugin32;
class PluginBase;
class TopgunEngine_v1_2_4;
struct Message;

enum {
	kChildWindowGame = 1,
	kChildMessageFlag = 0x8000,
	kEditCharCopy = 3,
	kEditCharLineFeed = 10,
	kEditCharPaste = 22,
	kEditCharCut = 24,
	kEditCharDelete = 127,
	kEditFontHeight = 16,
	kEditCaretBlinkTime = 530,
	kEditDoubleClickTime = 500,
	kEditDoubleClickDistance = 2,
	kEditMaxLimit = 0x7FFE,
	kEditMaxSize = 4096,
	kEditColorBlack = 0,
	kEditColorHighlight = 4,
	kEditColorWhite = 255,
	kEditHighlightBlue = 128
};

class EditControl {
public:
	EditControl(const Graphics::Font *font, Common::CodePage codePage, int32 width);

	void setLimit(uint32 limit);
	void setText(const Common::String &text);
	const Common::String &getText() const { return _text; }

	void keyDown(Common::KeyCode keycode, bool shift, bool ctrl);
	void character(byte code);
	void mouseDown(int32 x, bool extend);
	void mouseDoubleClick(int32 x);
	void mouseDrag(int32 x);

	void draw(Graphics::ManagedSurface &surface, bool focused, bool caretVisible) const;

private:
	void drawText(Graphics::ManagedSurface &surface, uint32 first, uint32 last, int32 x, uint32 color) const;
	int32 textWidth(uint32 first, uint32 last) const;
	uint32 charFromPosition(int32 x) const;
	uint32 wordLeft(uint32 position) const;
	uint32 wordRight(uint32 position) const;
	void moveCaret(uint32 position, bool extend);
	void scrollToCaret();
	void deleteRange(uint32 start, uint32 end);
	void replaceSelection(const Common::String &text);
	bool hasSelection() const { return _caret != _anchor; }
	void deleteSelection();
	void copy() const;
	void cut();
	void paste();

	const Graphics::Font *_font;
	Common::CodePage _codePage;
	int32 _width;
	Common::String _text;
	uint32 _limit = kEditMaxLimit;
	uint32 _caret = 0;
	uint32 _anchor = 0;
	uint32 _firstVisible = 0;
};

struct ChildWindow {
	uint32 handle = 0;
	int32 x = 0;
	int32 y = 0;
	int32 width = 0;
	int32 height = 0;
	bool visible = true;
	uint32 userData = 0;
	uint16 font = 0;
	Plugin32 *windowProc = nullptr;
	EditControl *edit = nullptr;
};

class ChildWindowList {
public:
	ChildWindowList(TopgunEngine_v1_2_4 *engine);
	~ChildWindowList();

	// Children
	void getClientSize(uint32 window, int32 &width, int32 &height) const;
	uint32 createEditWindow(int32 x, int32 y, int32 width, int32 height);
	bool destroyWindow(uint32 window);
	void getHandles(Common::Array<uint32> &handles) const;
	bool setWindowPosition(uint32 window, int32 x, int32 y);
	bool showWindow(uint32 window, bool visible);
	bool updateWindow(uint32 window);
	uint32 getWindowUserData(uint32 window) const;
	void setWindowUserData(uint32 window, uint32 data);
	void setWindowProc(uint32 window, Plugin32 *plugin);
	void removeWindowProc(const PluginBase *plugin);

	// Edit windows
	void setEditLimit(uint32 window, uint32 limit);
	bool setEditText(uint32 window, const char *text);
	uint32 getEditText(uint32 window, Common::String &text, uint32 size) const;

	// Focus and capture
	uint32 getFocus() const { return _focus; }
	uint32 setFocus(uint32 window);
	void setGameCapture(bool capture) { _gameCapture = capture; }
	void releaseCapture();

	// Messages
	bool routeKey(const Common::KeyState &state, Message &message) const;
	void routeMouse(Message &message) const;
	bool handleMessage(const Message &message);

	// Painting
	void paint(Graphics::Screen *screen);
	void restore(Graphics::Screen *screen);

private:
	struct SavedArea {
		Common::Rect area;
		Common::Array<byte> pixels;
	};

	ChildWindow *findWindow(uint32 window) const;
	uint32 windowFromPoint(int32 x, int32 y) const;
	bool getScreenArea(const ChildWindow *window, Common::Rect &area) const;
	void invalidateWindow(const ChildWindow *window);
	void handleKeyMessage(const Common::KeyState &state);
	uint32 translateCharacter(const Common::KeyState &state) const;
	void handleMouseMessage(const Message &message);

	TopgunEngine_v1_2_4 *_engine;
	Common::Array<ChildWindow *> _children;
	Common::Array<Common::Rect> _invalidAreas;
	Common::Array<SavedArea> _savedAreas;
	uint32 _lastHandle = kChildWindowGame;
	uint32 _focus = kChildWindowGame;
	uint32 _capture = 0;
	bool _gameCapture = false;
	uint32 _caretTime = 0;
	uint32 _clickWindow = 0;
	uint32 _clickTime = 0;
	Common::Point _clickPosition;
};

} // End of namespace Topgun

#endif // TOPGUN_CHILD_WINDOWS_H
