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

int32 Barny7thPlugin::scriptCreateMenu(int32 owner, int32 sprite, uint32 flags, int32 id, int32 script, int32 level) {
	if (script == 0)
		return 0;

	BarnyWindow *ownerWindow = scriptWindowOrRoot(owner, "scriptCreateMenu");
	if (!ownerWindow)
		return 0;

	BarnyWindow *window = windowCreate(nullptr, sprite, kBarnyWindowMenu, flags, id, script, level, 0, kBarnyProcedureMenu);
	if (!window)
		return 0;

	if (isWindowLost(window, "scriptCreateMenu"))
		return 0;

	window->menuOwner = owner;
	window->inheritedFlags &= ~(uint32)kBarnyInheritedTreeTab;
	window->hasChildList = true;

	windowNotifyScript(window, kBarnyNotifyMenuInit, id, 0, 0);
	if (isWindowLost(window, "scriptCreateMenu"))
		return 0;

	int32 handle = window->handle;

	if ((window->state & kBarnyWindowVisible) && (ownerWindow->state & kBarnyWindowEffectivelyVisible)) {
		windowShowTree(window, 1);

		if (!isWindowLost(window, "scriptCreateMenu"))
			windowSetFocus(window);
	}

	return handle;
}

int32 Barny7thPlugin::menuWndProc(BarnyWindow *window, uint32 message, int32 first, int32 second) {
	if (message > kBarnyMessagePaint) {
		switch (message) {
		case kBarnyMessageSetFocus:
			windowSetFocus(dialogFirstFocusItem(window));
			return 1;
		case kBarnyMessageActivate:
			if (first == 0)
				menuClose(window);

			return 1;
		case kBarnyMessageKeyDown:
			return menuKeyDown(window, first, second);
		case kBarnyMessageWantsHotCursor:
			return 0;
		default:
			return 1;
		}
	}

	if (message == kBarnyMessagePaint) {
		if (first != 0) {
			menuDraw(window);
			window->painting = 1;

			if (windowNotifyScript(window, kBarnyNotifyMenuShow, window->id, first, 0) == 0 && !isWindowLost(window, "menuWndProc"))
				windowSetFocus(dialogFirstFocusItem(window));

			window->painting = 0;
		} else {
			uint16 sprite = windowResolveSprite(window->sprite);
			if (sprite != 0)
				_host->spriteHide(sprite, true);
		}
	} else if (message == kBarnyNotifyClick) {
		BarnyWindow *source = findWindow(first);
		if (!source) {
			warning("Barny7thPlugin::menuWndProc(): the window %d does not exist", first);
			return 1;
		}

		if (windowNotifyScript(window, kBarnyNotifyClick, source->id, first, second) != 0 && !isWindowLost(window, "menuWndProc"))
			menuClose(window);
	}

	return 1;
}

void Barny7thPlugin::menuClose(BarnyWindow *window) {
	if (window->painting != 0)
		return;

	while (window->parent != &_context->rootWindow) {
		if (!window->parent) {
			warning("Barny7thPlugin::menuClose(): the window %d is not in the tree", window->handle);
			return;
		}

		window = window->parent;
	}

	windowShow(window, 0);
}

int32 Barny7thPlugin::menuKeyDown(BarnyWindow *window, int32 key, int32 source) {
	if (source == 0)
		return 1;

	switch (key) {
	case kBarnyKeyTab: {
		int32 previous = _host->isKeyDown(kBarnyKeyShift) ? 0x8000 : 0;
		int32 item = scriptGetDlgTabItem(window->handle, source, previous);

		cursorWarpToWindow(scriptWindow(item, "menuKeyDown"));
		return 0;
	}
	case kBarnyKeyEscape:
		menuClose(window);
		return 0;
	case kBarnyKeyArrowLeft:
	case kBarnyKeyArrowUp:
	case kBarnyKeyArrowRight:
	case kBarnyKeyArrowDown: {
		int32 previous = (key == kBarnyKeyArrowLeft || key == kBarnyKeyArrowUp) ? 1 : 0;
		int32 item = scriptGetDlgGroupItem(window->handle, source, previous);

		if (item == source)
			return 1;

		cursorWarpToWindow(scriptWindow(item, "menuKeyDown"));
		return 0;
	}
	default:
		break;
	}

	BarnyWindow *found = windowFindByMnemonic(window, key);
	if (!found)
		return 1;

	if (windowNotifyScript(window, kBarnyNotifyClick, found->id, found->handle, 4) != 0 && !isWindowLost(window, "menuKeyDown"))
		menuClose(window);

	return 0;
}

void Barny7thPlugin::menuDraw(BarnyWindow *window) {
	uint16 sprite = windowResolveSprite(window->sprite);
	if (sprite != 0)
		_host->spriteShow(sprite, 0, true);
}

} // End of namespace Topgun
