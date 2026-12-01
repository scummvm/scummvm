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

#include "common/textconsole.h"

#include "topgun/games/barney/barny7th.h"

namespace Topgun {

int32 Barny7thPlugin::scriptCtrlMouse(int32 event) {
	Barny7thContext *context = _context;

	switch (event) {
	case kBarnyMouseEventDown:
		if (context->carry.active)
			return carryWndProc(kBarnyMessageMouseDown, 0);

		if (context->browseWindow) {
			BarnyWindow *top = context->browseWindow;
			if (isWindowLost(top, "scriptCtrlMouse"))
				break;

			if (top->state & kBarnyWindowEffectivelyEnabled) {
				while (top->parent && top->parent != &context->rootWindow)
					top = top->parent;

				if (context->activeWindow != top) {
					windowActivate(top, false);

					if (isContextLost(context, "scriptCtrlMouse"))
						return 1;
				}
			}

			if (!context->browseWindow) {
				warning("Barny7thPlugin::scriptCtrlMouse(): the browsed window is gone");
				break;
			}

			windowSendMessage(context->browseWindow, kBarnyMessageMouseDown, 0, 0);
		} else {
			windowSetFocus(&context->rootWindow);
		}

		break;
	case kBarnyMouseEventUp:
		if (context->carry.active)
			return carryWndProc(kBarnyMessageMouseUp, 0);

		if (context->captureWindow)
			windowSendMessage(context->captureWindow, kBarnyMessageMouseUp, 0, 0);
		else
			hotRectMouseUp();

		return 1;
	case kBarnyMouseEventMove:
		if (context->carry.active)
			return carryWndProc(kBarnyMessageMouseMove, 0);

		if (context->captureWindow)
			windowSendMessage(context->captureWindow, kBarnyMessageMouseMove, 0, 0);
		else
			hotRectTrackMouse();

		if (isContextLost(context, "scriptCtrlMouse"))
			return 1;

		cursorOnMouseMessage(kBarnyMessageMouseMove);
		return 1;
	default:
		return 1;
	}

	if (isContextLost(context, "scriptCtrlMouse"))
		return 1;

	hotRectMouseDown();
	return 1;
}

int32 Barny7thPlugin::scriptCtrlBrowse(int32 sprite, int32 entering) {
	if (sprite == 0)
		return 0;

	Barny7thContext *context = _context;

	if (entering != 0) {
		hotRectOnBrowse(sprite);

		if (isContextLost(context, "scriptCtrlBrowse"))
			return 1;
	}

	BarnyWindow *window = windowFindBySprite(&context->rootWindow, sprite);

	context->browseWindow = (entering != 0) ? window : nullptr;
	context->browseSprite = (entering != 0) ? sprite : 0;

	if (window && (window->state & kBarnyWindowEffectivelyEnabled)) {
		if (window->flags & kBarnyFlagNotifiesHover) {
			BarnyWindow *notified = window;
			if ((window->flags & kBarnyFlagControl) && window->script == 0)
				notified = window->parent;

			if (notified)
				windowNotifyScript(notified, kBarnyNotifyHover, window->id, window->handle, entering);

			if (isContextLost(context, "scriptCtrlBrowse"))
				return 1;
		}

		if (!context->carry.active && !isWindowLost(window, "scriptCtrlBrowse")) {
			if (window->flags & kBarnyFlagSendsHover)
				windowSendMessage(window, kBarnyMessageHover, entering, 0);

			if (isContextLost(context, "scriptCtrlBrowse"))
				return 1;

			int32 hot = 0;
			if (entering != 0)
				hot = windowSendMessage(window, kBarnyMessageWantsHotCursor, 0, 0);

			scriptSetCursorHot(hot);

			if (isContextLost(context, "scriptCtrlBrowse"))
				return 1;

			if (entering != 0 && (window->inheritedFlags & kBarnyInheritedHoverFocus) && !context->captureWindow &&
					(context->activeWindow->type != kBarnyWindowMenu || windowIsDescendant(context->activeWindow, window))) {
				if (!isWindowLost(window, "scriptCtrlBrowse"))
					windowSetFocus(window);

				if (isContextLost(context, "scriptCtrlBrowse"))
					return 1;
			}
		}
	}

	if (entering == 0)
		hotRectOnBrowse(0);

	return 1;
}

int32 Barny7thPlugin::scriptCtrlKeyboard(int32 down, int32 key) {
	uint32 message = (down != 0) ? kBarnyMessageKeyDown : kBarnyMessageKeyUp;

	if (_context->carry.active)
		return carryWndProc(message, key);

	if (_context->focusWindow)
		return windowSendMessage(_context->focusWindow, message, key, 0);

	return 1;
}

} // End of namespace Topgun
