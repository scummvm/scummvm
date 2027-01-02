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

#include "topgun/games/mol/window7th.h"

namespace Topgun {

int32 Window7thPlugin::scriptUpdateBrowse() {
	Barny7thContext *context = _context;
	const uint32 *variables = _host->variableTable();

	context->hotRect = 0;
	context->browseWindow = nullptr;
	context->browseSprite = 0;
	context->captureWindow = nullptr;

	int32 x = (int32)variables[kBarny7thVariableMouseX];
	int32 y = (int32)variables[kBarny7thVariableMouseY];
	int32 id = 0;
	BarnyWindow *window = nullptr;

	uint16 sprite = _host->spritePicked(x, y);
	if (sprite != 0)
		id = _host->spriteGetId(sprite);

	if (id != 0)
		window = windowFindBySprite(&context->rootWindow, id);

	BarnyHotRect *rect = hotRectFromPoint(x, y);
	int32 rectHandle = rect ? rect->handle : 0;
	int32 result = rectHandle;

	bool browseWindow = (window && (window->state & kBarnyWindowEffectivelyEnabled));
	bool enterRect = (rect && rect->enableCounter >= 0);

	if (browseWindow && enterRect) {
		if (rect->priority < resourceLevel(id))
			enterRect = false;
		else
			browseWindow = false;
	}

	if (browseWindow) {
		context->browseWindow = window;
		context->browseSprite = id;
		result = windowHandle(window);

		if (window->flags & kBarnyFlagNotifiesHover) {
			BarnyWindow *notified = window;
			if ((window->flags & kBarnyFlagControl) && window->script == 0)
				notified = window->parent;

			if (notified)
				result = windowNotifyScript(notified, kBarnyNotifyHover, window->id, window->handle, 1);

			if (isContextLost(context, "scriptUpdateBrowse"))
				return result;
		}
	}

	if (enterRect) {
		const BarnyHotRect *entered = findHotRect(rectHandle);

		if (entered) {
			context->hotRect = rectHandle;
			result = hotRectNotifyScript(*entered, kBarnyNotifyRectBrowse, 1, 1);
		}
	}

	return result;
}

bool Window7thPlugin::windowActivate(BarnyWindow *window, bool moveFocus) {
	if (!_context->activeWindow)
		return true;

	return Barny7thPlugin::windowActivate(window, moveFocus);
}

int32 Window7thPlugin::scriptCtrlMouse(int32 event) {
	if (event != kBarnyMouseEventDown)
		return Barny7thPlugin::scriptCtrlMouse(event);

	Barny7thContext *context = _context;

	if (context->carry.active)
		return carryWndProc(kBarnyMessageMouseDown, 0);

	bool browseWindow = false;

	if (context->browseWindow) {
		const BarnyHotRect *rect = nullptr;

		if (context->hotRect != 0)
			rect = findHotRect(context->hotRect);

		browseWindow = (!rect || rect->enableCounter < 0 || rect->priority <= resourceLevel(context->browseWindow->sprite));
	}

	if (browseWindow) {
		windowMouseDown();
		return 1;
	}

	windowSetFocus(&context->rootWindow);

	if (isContextLost(context, "scriptCtrlMouse"))
		return 1;

	hotRectMouseDown();

	return 1;
}

int32 Window7thPlugin::scriptCtrlBrowse(int32 sprite, int32 entering) {
	if (sprite == 0)
		return 0;

	Barny7thContext *context = _context;

	if (entering == 0) {
		hotRectOnBrowse(0);

		if (isContextLost(context, "scriptCtrlBrowse"))
			return 1;
	}

	BarnyWindow *window = windowFindBySprite(&context->rootWindow, sprite);

	if (window && context->hotRect != 0) {
		const BarnyHotRect *rect = findHotRect(context->hotRect);

		if (rect && rect->enableCounter >= 0 && rect->priority > resourceLevel(sprite)) {
			context->browseWindow = nullptr;
			context->browseSprite = 0;
			return 1;
		}
	}

	if (entering != 0) {
		hotRectOnBrowse(sprite);

		if (isContextLost(context, "scriptCtrlBrowse"))
			return 1;

		if (window && isWindowLost(window, "scriptCtrlBrowse"))
			return 1;
	}

	context->browseWindow = (entering != 0) ? window : nullptr;
	context->browseSprite = (entering != 0) ? sprite : 0;

	if (window && (window->state & kBarnyWindowEffectivelyEnabled)) {
		if (windowBrowse(window, entering))
			return 1;
	}

	return 1;
}

int32 Window7thPlugin::scriptCtrlKeyboard(int32 down, int32 key) {
	if (windowContext()->keyboardDisabled)
		return 1;

	return Barny7thPlugin::scriptCtrlKeyboard(down, key);
}

} // End of namespace Topgun
