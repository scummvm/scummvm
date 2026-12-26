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
#include "common/ustr.h"
#include "common/util.h"
#include "graphics/font.h"
#include "graphics/fontman.h"
#include "graphics/managed_surface.h"
#include "graphics/screen.h"

#include "topgun/child_windows.h"
#include "topgun/display.h"
#include "topgun/plugin.h"
#include "topgun/topgun_v1_2_4.h"

namespace Topgun {

EditControl::EditControl(const Graphics::Font *font, Common::CodePage codePage, int32 width) : _font(font), _codePage(codePage), _width(width) {
}

void EditControl::setLimit(uint32 limit) {
	if (limit == 0)
		limit = kEditMaxLimit;

	_limit = limit;
}

void EditControl::setText(const Common::String &text) {
	_text = text;
	_caret = 0;
	_anchor = 0;
	_firstVisible = 0;
}

void EditControl::keyDown(Common::KeyCode keycode, bool shift, bool ctrl) {
	switch (keycode) {
	case Common::KEYCODE_LEFT:
	case Common::KEYCODE_UP:
		if (ctrl)
			moveCaret(wordLeft(_caret), shift);
		else if (_caret > 0)
			moveCaret(_caret - 1, shift);
		else
			moveCaret(0, shift);

		break;

	case Common::KEYCODE_RIGHT:
	case Common::KEYCODE_DOWN:
		if (ctrl)
			moveCaret(wordRight(_caret), shift);
		else if (_caret < _text.size())
			moveCaret(_caret + 1, shift);
		else
			moveCaret(_caret, shift);

		break;

	case Common::KEYCODE_HOME:
		moveCaret(0, shift);
		break;

	case Common::KEYCODE_END:
		moveCaret(_text.size(), shift);
		break;

	case Common::KEYCODE_DELETE:
		if (shift && ctrl)
			break;

		if (hasSelection()) {
			if (shift)
				cut();
			else
				deleteSelection();
		} else if (shift) {
			if (_caret > 0)
				deleteRange(_caret - 1, _caret);
		} else if (ctrl) {
			deleteRange(_caret, _text.size());
		} else if (_caret < _text.size()) {
			deleteRange(_caret, _caret + 1);
		}

		break;

	case Common::KEYCODE_INSERT:
		if (shift)
			paste();
		else if (ctrl)
			copy();

		break;

	default:
		break;
	}
}

void EditControl::character(byte code) {
	switch (code) {
	case Common::ASCII_BACKSPACE:
		if (hasSelection())
			deleteSelection();
		else if (_caret > 0)
			deleteRange(_caret - 1, _caret);

		break;

	case kEditCharCopy:
		copy();
		break;

	case kEditCharPaste:
		paste();
		break;

	case kEditCharCut:
		cut();
		break;

	default:
		if (code >= Common::ASCII_SPACE && code != kEditCharDelete)
			replaceSelection(Common::String((char)code));

		break;
	}
}

void EditControl::mouseDown(int32 x, bool extend) {
	moveCaret(charFromPosition(x), extend);
}

void EditControl::mouseDoubleClick(int32 x) {
	uint32 position = charFromPosition(x);

	uint32 start = position;
	while (start > 0 && _text[start - 1] != ' ')
		start--;

	uint32 end = position;
	while (end < _text.size() && _text[end] != ' ')
		end++;

	while (end < _text.size() && _text[end] == ' ')
		end++;

	_anchor = start;
	_caret = end;
	scrollToCaret();
}

void EditControl::mouseDrag(int32 x) {
	moveCaret(charFromPosition(x), true);
}

void EditControl::draw(Graphics::ManagedSurface &surface, bool focused, bool caretVisible) const {
	uint32 black = kEditColorBlack;
	uint32 white = kEditColorWhite;
	uint32 highlight = kEditColorHighlight;

	if (surface.format.bytesPerPixel != 1) {
		black = surface.format.RGBToColor(0, 0, 0);
		white = surface.format.RGBToColor(255, 255, 255);
		highlight = surface.format.RGBToColor(0, 0, kEditHighlightBlue);
	}

	surface.fillRect(Common::Rect(surface.w, surface.h), white);

	uint32 start = _firstVisible;
	uint32 end = _firstVisible;

	if (focused) {
		start = MAX(MIN(_caret, _anchor), _firstVisible);
		end = MAX(MAX(_caret, _anchor), _firstVisible);
	}

	int32 lineHeight = MIN<int32>(_font->getFontHeight(), surface.h);

	drawText(surface, _firstVisible, start, 0, black);

	if (end > start) {
		int32 left = textWidth(_firstVisible, start);
		int32 right = MIN<int32>(textWidth(_firstVisible, end), surface.w);

		if (left < right)
			surface.fillRect(Common::Rect((int16)left, 0, (int16)right, (int16)lineHeight), highlight);

		drawText(surface, start, end, left, white);
	}

	drawText(surface, end, _text.size(), textWidth(_firstVisible, end), black);

	if (focused && caretVisible && _caret >= _firstVisible) {
		int32 position = textWidth(_firstVisible, _caret);

		if (position < surface.w)
			surface.fillRect(Common::Rect((int16)position, 0, (int16)(position + 1), (int16)lineHeight), black);
	}
}

void EditControl::drawText(Graphics::ManagedSurface &surface, uint32 first, uint32 last, int32 x, uint32 color) const {
	if (first >= last || x >= surface.w)
		return;

	Common::U32String text(_text.substr(first, last - first), _codePage);

	_font->drawString(&surface, text, x, 0, surface.w - x, color, Graphics::kTextAlignLeft, 0, false, true);
}

int32 EditControl::textWidth(uint32 first, uint32 last) const {
	if (last <= first)
		return 0;

	return _font->getStringWidth(Common::U32String(_text.substr(first, last - first), _codePage));
}

uint32 EditControl::charFromPosition(int32 x) const {
	if (x < 0) {
		if (_firstVisible > 0)
			return _firstVisible - 1;

		return 0;
	}

	uint32 position = _firstVisible;

	while (position < _text.size()) {
		if (x < (textWidth(_firstVisible, position) + textWidth(_firstVisible, position + 1)) / 2)
			break;

		position++;
	}

	return position;
}

uint32 EditControl::wordLeft(uint32 position) const {
	while (position > 0 && _text[position - 1] == ' ')
		position--;

	while (position > 0 && _text[position - 1] != ' ')
		position--;

	return position;
}

uint32 EditControl::wordRight(uint32 position) const {
	while (position < _text.size() && _text[position] != ' ')
		position++;

	while (position < _text.size() && _text[position] == ' ')
		position++;

	return position;
}

void EditControl::moveCaret(uint32 position, bool extend) {
	_caret = position;

	if (!extend)
		_anchor = position;

	scrollToCaret();
}

void EditControl::scrollToCaret() {
	int32 width = MAX<int32>(_width - 1, 0);

	if (_caret < _firstVisible) {
		_firstVisible = _caret;

		while (_firstVisible > 0 && textWidth(_firstVisible, _caret) < width / 3)
			_firstVisible--;

		return;
	}

	if (textWidth(_firstVisible, _caret) <= width)
		return;

	while (_firstVisible < _caret && textWidth(_firstVisible, _caret) > width - width / 3 && textWidth(_firstVisible, _text.size()) > width)
		_firstVisible++;
}

void EditControl::deleteRange(uint32 start, uint32 end) {
	_text.erase(start, end - start);
	_caret = start;
	_anchor = start;
	scrollToCaret();
}

void EditControl::replaceSelection(const Common::String &text) {
	uint32 start = MIN(_caret, _anchor);
	uint32 end = MAX(_caret, _anchor);
	uint32 remaining = _text.size() - (end - start);
	uint32 room = 0;

	if (_limit > remaining)
		room = _limit - remaining;

	Common::String inserted = text.substr(0, room);

	_text = _text.substr(0, start) + inserted + _text.substr(end);
	_caret = start + inserted.size();
	_anchor = _caret;
	scrollToCaret();
}

void EditControl::deleteSelection() {
	deleteRange(MIN(_caret, _anchor), MAX(_caret, _anchor));
}

void EditControl::copy() const {
	if (!hasSelection())
		return;

	uint32 start = MIN(_caret, _anchor);
	uint32 end = MAX(_caret, _anchor);

	g_system->setTextInClipboard(Common::U32String(_text.substr(start, end - start), _codePage));
}

void EditControl::cut() {
	if (!hasSelection())
		return;

	copy();
	deleteSelection();
}

void EditControl::paste() {
	if (!g_system->hasTextInClipboard())
		return;

	Common::U32String clipboard = g_system->getTextFromClipboard();
	Common::String text;

	for (uint32 i = 0; i < clipboard.size(); i++) {
		if (clipboard[i] == '\r' || clipboard[i] == '\n')
			break;

		Common::String encoded;
		Common::U32String(clipboard[i]).encode(encoded, _codePage, '?');
		text += encoded;
	}

	replaceSelection(text);
}

ChildWindowList::ChildWindowList(TopgunEngine_v1_2_4 *engine) : _engine(engine) {
}

ChildWindowList::~ChildWindowList() {
	while (!_children.empty())
		destroyWindow(_children[0]->handle);
}

void ChildWindowList::getClientSize(uint32 window, int32 &width, int32 &height) const {
	width = 0;
	height = 0;

	if (window == kChildWindowGame) {
		width = _engine->display()->clientWidth() + 1;
		height = _engine->display()->clientHeight() + 1;
		return;
	}

	const ChildWindow *child = findWindow(window);
	if (child) {
		width = child->width;
		height = child->height;
	}
}

uint32 ChildWindowList::createEditWindow(int32 x, int32 y, int32 width, int32 height) {
	ChildWindow *window = new ChildWindow();

	_lastHandle++;
	window->handle = _lastHandle;
	window->x = x;
	window->y = y;
	window->width = CLIP<int32>(width, 0, kEditMaxSize);
	window->height = CLIP<int32>(height, 0, kEditMaxSize);
	window->font = _engine->createTextObjectFont(kEditFontHeight, "System Bold");

	const Graphics::Font *font = _engine->getTextFont(window->font);
	if (!font)
		font = FontMan.getFontByUsage(Graphics::FontManager::kBigGUIFont);

	window->edit = new EditControl(font, _engine->getTextCodePage(), window->width);

	_children.push_back(window);

	return window->handle;
}

bool ChildWindowList::destroyWindow(uint32 window) {
	for (uint32 i = 0; i < _children.size(); i++) {
		ChildWindow *child = _children[i];
		if (child->handle != window)
			continue;

		if (_focus == window)
			setFocus(kChildWindowGame);

		if (_capture == window)
			_capture = 0;

		invalidateWindow(child);

		if (child->font != 0)
			_engine->deleteTextObjectFont(child->font);

		_children.remove_at(i);
		delete child->edit;
		delete child;

		return true;
	}

	return false;
}

void ChildWindowList::getHandles(Common::Array<uint32> &handles) const {
	handles.clear();

	for (uint32 i = 0; i < _children.size(); i++)
		handles.push_back(_children[i]->handle);
}

bool ChildWindowList::setWindowPosition(uint32 window, int32 x, int32 y) {
	ChildWindow *child = findWindow(window);
	if (!child)
		return false;

	invalidateWindow(child);
	child->x = x;
	child->y = y;

	return true;
}

bool ChildWindowList::showWindow(uint32 window, bool visible) {
	ChildWindow *child = findWindow(window);
	if (!child)
		return false;

	bool wasVisible = child->visible;
	child->visible = visible;

	if (!visible) {
		invalidateWindow(child);

		if (_focus == window)
			setFocus(kChildWindowGame);

		if (_capture == window)
			_capture = 0;
	}

	return wasVisible;
}

bool ChildWindowList::updateWindow(uint32 window) {
	ChildWindow *child = findWindow(window);
	if (!child)
		return false;

	invalidateWindow(child);

	return true;
}

uint32 ChildWindowList::getWindowUserData(uint32 window) const {
	const ChildWindow *child = findWindow(window);
	if (!child)
		return 0;

	return child->userData;
}

void ChildWindowList::setWindowUserData(uint32 window, uint32 data) {
	ChildWindow *child = findWindow(window);
	if (child)
		child->userData = data;
}

void ChildWindowList::setWindowProc(uint32 window, Plugin32 *plugin) {
	ChildWindow *child = findWindow(window);
	if (child)
		child->windowProc = plugin;
}

void ChildWindowList::removeWindowProc(const PluginBase *plugin) {
	for (uint32 i = 0; i < _children.size(); i++) {
		if (_children[i]->windowProc == plugin)
			_children[i]->windowProc = nullptr;
	}
}

void ChildWindowList::setEditLimit(uint32 window, uint32 limit) {
	ChildWindow *child = findWindow(window);
	if (child)
		child->edit->setLimit(limit);
}

bool ChildWindowList::setEditText(uint32 window, const char *text) {
	ChildWindow *child = findWindow(window);
	if (!child)
		return false;

	Common::String string;
	if (text)
		string = text;

	child->edit->setText(string);
	_caretTime = g_system->getMillis();

	return true;
}

uint32 ChildWindowList::getEditText(uint32 window, Common::String &text, uint32 size) const {
	text.clear();

	const ChildWindow *child = findWindow(window);
	if (!child || size == 0)
		return 0;

	text = child->edit->getText().substr(0, size - 1);

	return text.size();
}

uint32 ChildWindowList::setFocus(uint32 window) {
	if (window != kChildWindowGame && !findWindow(window))
		return 0;

	uint32 previous = _focus;

	if (window != previous) {
		_focus = window;
		_caretTime = g_system->getMillis();
		g_system->setFeatureState(OSystem::kFeatureVirtualKeyboard, window != kChildWindowGame);
	}

	return previous;
}

void ChildWindowList::releaseCapture() {
	_capture = 0;
	_gameCapture = false;
}

bool ChildWindowList::routeKey(const Common::KeyState &state, Message &message) const {
	if (_focus == kChildWindowGame)
		return false;

	message.id = kChildMessageFlag | kMsgKeyDown;
	message.param = state.flags;
	message.data = ((uint32)state.ascii << 16) | (uint16)state.keycode;

	return true;
}

void ChildWindowList::routeMouse(Message &message) const {
	uint32 target = _capture;

	if (target == 0) {
		if (_gameCapture)
			return;

		target = windowFromPoint((int16)(message.data & 0xFFFF), (int16)(message.data >> 16));
	}

	if (target == 0)
		return;

	message.id |= kChildMessageFlag;
	message.param = target;
}

bool ChildWindowList::handleMessage(const Message &message) {
	if ((message.id & kChildMessageFlag) == 0)
		return false;

	if ((message.id & ~kChildMessageFlag) == kMsgKeyDown)
		handleKeyMessage(Common::KeyState((Common::KeyCode)(message.data & 0xFFFF), (uint16)(message.data >> 16), message.param));
	else
		handleMouseMessage(message);

	return true;
}

void ChildWindowList::paint(Graphics::Screen *screen) {
	Common::Rect bounds(screen->w, screen->h);

	for (uint32 i = 0; i < _invalidAreas.size(); i++) {
		Common::Rect area = _invalidAreas[i];
		area.clip(bounds);

		if (!area.isEmpty())
			screen->addDirtyRect(area);
	}

	_invalidAreas.clear();

	bool caretVisible = (((g_system->getMillis() - _caretTime) / kEditCaretBlinkTime) % 2 == 0);

	for (uint32 i = 0; i < _children.size(); i++) {
		const ChildWindow *window = _children[i];

		Common::Rect area;
		if (!window->visible || !getScreenArea(window, area))
			continue;

		area.clip(bounds);
		if (area.isEmpty())
			continue;

		Graphics::ManagedSurface surface(window->width, window->height, screen->format);
		window->edit->draw(surface, window->handle == _focus, caretVisible);

		int32 left = _engine->display()->windowOrigin().x + window->x;
		int32 top = _engine->display()->windowOrigin().y + window->y;
		uint32 rowSize = area.width() * screen->format.bytesPerPixel;

		SavedArea saved;
		saved.area = area;
		saved.pixels.resize(rowSize * area.height());

		for (int row = area.top; row < area.bottom; row++) {
			memcpy(&saved.pixels[(row - area.top) * rowSize], screen->getBasePtr(area.left, row), rowSize);
			memcpy(screen->getBasePtr(area.left, row), surface.getBasePtr(area.left - left, row - top), rowSize);
		}

		screen->addDirtyRect(area);
		_savedAreas.push_back(saved);
	}
}

void ChildWindowList::restore(Graphics::Screen *screen) {
	while (!_savedAreas.empty()) {
		const SavedArea &saved = _savedAreas.back();
		uint32 rowSize = saved.area.width() * screen->format.bytesPerPixel;

		for (int row = saved.area.top; row < saved.area.bottom; row++)
			memcpy(screen->getBasePtr(saved.area.left, row), &saved.pixels[(row - saved.area.top) * rowSize], rowSize);

		_savedAreas.pop_back();
	}
}

ChildWindow *ChildWindowList::findWindow(uint32 window) const {
	for (uint32 i = 0; i < _children.size(); i++) {
		if (_children[i]->handle == window)
			return _children[i];
	}

	return nullptr;
}

uint32 ChildWindowList::windowFromPoint(int32 x, int32 y) const {
	for (uint32 i = 0; i < _children.size(); i++) {
		Common::Rect area;
		if (_children[i]->visible && getScreenArea(_children[i], area) && area.contains((int16)x, (int16)y))
			return _children[i]->handle;
	}

	return 0;
}

bool ChildWindowList::getScreenArea(const ChildWindow *window, Common::Rect &area) const {
	int32 left = _engine->display()->windowOrigin().x + window->x;
	int32 top = _engine->display()->windowOrigin().y + window->y;
	int32 right = MIN<int32>(left + window->width, _engine->display()->clientWidth());
	int32 bottom = MIN<int32>(top + window->height, _engine->display()->clientHeight());

	left = MAX<int32>(left, 0);
	top = MAX<int32>(top, 0);

	if (left >= right || top >= bottom)
		return false;

	area = Common::Rect((int16)left, (int16)top, (int16)right, (int16)bottom);

	return true;
}

void ChildWindowList::invalidateWindow(const ChildWindow *window) {
	Common::Rect area;
	if (getScreenArea(window, area))
		_invalidAreas.push_back(area);
}

void ChildWindowList::handleKeyMessage(const Common::KeyState &state) {
	static const Common::KeyCode kKeypadKeys[] = {
		Common::KEYCODE_INSERT, Common::KEYCODE_END, Common::KEYCODE_DOWN, Common::KEYCODE_PAGEDOWN, Common::KEYCODE_LEFT,
		Common::KEYCODE_INVALID, Common::KEYCODE_RIGHT, Common::KEYCODE_HOME, Common::KEYCODE_UP, Common::KEYCODE_PAGEUP,
		Common::KEYCODE_DELETE
	};

	ChildWindow *window = findWindow(_focus);
	if (!window)
		return;

	Common::KeyState key = state;

	if ((key.flags & Common::KBD_NUM) == 0 && key.keycode >= Common::KEYCODE_KP0 && key.keycode <= Common::KEYCODE_KP_PERIOD) {
		key.keycode = kKeypadKeys[key.keycode - Common::KEYCODE_KP0];
		key.ascii = 0;
	}

	bool shift = (key.flags & Common::KBD_SHIFT) != 0;
	bool ctrl = (key.flags & Common::KBD_CTRL) != 0;
	bool alt = (key.flags & Common::KBD_ALT) != 0;

	_caretTime = g_system->getMillis();

	if (!alt || ctrl)
		window->edit->keyDown(key.keycode, shift, ctrl);

	uint32 code = translateCharacter(key);
	if (code == 0)
		return;

	uint32 handle = window->handle;
	if (window->windowProc && window->windowProc->editCtrlSubclassProc(handle, kPluginWindowChar, code))
		return;

	window = findWindow(handle);
	if (window)
		window->edit->character((byte)code);
}

uint32 ChildWindowList::translateCharacter(const Common::KeyState &state) const {
	bool ctrl = (state.flags & Common::KBD_CTRL) != 0;
	bool alt = (state.flags & Common::KBD_ALT) != 0;

	if (alt && state.ascii < 0x80 && tolower(state.ascii) == state.keycode)
		return 0;

	switch (state.keycode) {
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		if (ctrl)
			return kEditCharLineFeed;

		return Common::ASCII_RETURN;

	case Common::KEYCODE_BACKSPACE:
		if (ctrl)
			return kEditCharDelete;

		return Common::ASCII_BACKSPACE;

	case Common::KEYCODE_TAB:
		return Common::ASCII_TAB;

	case Common::KEYCODE_ESCAPE:
		return Common::ASCII_ESCAPE;

	default:
		break;
	}

	if (ctrl && !alt) {
		if (state.keycode >= Common::KEYCODE_a && state.keycode <= Common::KEYCODE_z)
			return state.keycode - Common::KEYCODE_a + 1;

		return 0;
	}

	if (state.keycode == Common::KEYCODE_DELETE || (state.keycode >= Common::KEYCODE_UP && state.keycode <= Common::KEYCODE_F15))
		return 0;

	if (state.ascii < Common::ASCII_SPACE || state.ascii == kEditCharDelete)
		return 0;

	Common::String encoded;
	Common::U32String character((Common::u32char_type_t)state.ascii);

	if (character.encode(encoded, _engine->getTextCodePage(), '?') != Common::kStringEncodingResultSucceeded || encoded.size() != 1)
		return 0;

	return (byte)encoded[0];
}

void ChildWindowList::handleMouseMessage(const Message &message) {
	ChildWindow *window = findWindow(message.param);
	if (!window)
		return;

	uint16 id = message.id & ~kChildMessageFlag;
	int16 x = (int16)(message.data & 0xFFFF);
	int16 y = (int16)(message.data >> 16);
	int32 position = x - (_engine->display()->windowOrigin().x + window->x);

	if (id == kMsgLButtonDown) {
		uint32 now = g_system->getMillis();
		bool doubleClick = _clickWindow == window->handle && now - _clickTime <= kEditDoubleClickTime &&
				ABS(x - _clickPosition.x) <= kEditDoubleClickDistance && ABS(y - _clickPosition.y) <= kEditDoubleClickDistance;

		setFocus(window->handle);
		_capture = window->handle;
		_caretTime = now;

		if (doubleClick) {
			window->edit->mouseDoubleClick(position);
			_clickWindow = 0;
		} else {
			window->edit->mouseDown(position, message.shift);
			_clickWindow = window->handle;
			_clickTime = now;
			_clickPosition = Common::Point(x, y);
		}
	} else if (id == kMsgRButtonDown) {
		setFocus(window->handle);
	} else if (id == kMsgV1_2MouseMove) {
		if (_capture == window->handle) {
			window->edit->mouseDrag(position);
			_caretTime = g_system->getMillis();
		}
	} else if (id == kMsgV1_2LButtonUp) {
		if (_capture == window->handle)
			_capture = 0;
	}
}

} // End of namespace Topgun
