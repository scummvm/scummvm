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

BarnyWindow *Barny7thPlugin::dialogFirstFocusItem(BarnyWindow *window) {
	if (!window->hasChildList)
		return window;

	BarnyWindow *item = listHead(window->children);
	if (!item)
		return window;

	while (item && (!(item->flags & kBarnyFlagTabStop) || !(item->state & kBarnyWindowEnabled) || !(item->state & kBarnyWindowVisible)))
		item = listNext(window->children, item);

	if (item)
		return item;

	return listHead(window->children);
}

int32 Barny7thPlugin::scriptCreateDlg(int32 parent, int32 sprite, uint32 flags, int32 id, int32 script, int32 level, uint32 extraCount, int32 argument) {
	if (script == 0)
		return 0;

	BarnyWindow *parentWindow = scriptWindowOrRoot(parent, "scriptCreateDlg");
	if (!parentWindow)
		return 0;

	if (flags & kBarnyFlagModal) {
		windowEnable(parentWindow, 0);

		if (isWindowLost(parentWindow, "scriptCreateDlg"))
			return 0;
	}

	BarnyWindow *window = windowCreate(parentWindow, sprite, kBarnyWindowDialog, flags, id, script, level, extraCount, kBarnyProcedureDialog);
	if (!window) {
		if ((flags & kBarnyFlagModal) && !isWindowLost(parentWindow, "scriptCreateDlg"))
			windowEnable(parentWindow, 1);

		return 0;
	}

	if (isWindowLost(window, "scriptCreateDlg"))
		return 0;

	window->state &= ~(uint32)kBarnyWindowEffectivelyVisible;

	if (flags & kBarnyFlagModal)
		window->inheritedFlags &= ~(uint32)kBarnyInheritedTreeTab;

	window->hasChildList = true;
	window->state |= kBarnyWindowCreating;

	windowNotifyScript(window, kBarnyNotifyDialogInit, id, argument, 0);
	if (isWindowLost(window, "scriptCreateDlg"))
		return 0;

	int32 result = 1;
	if (!(window->state & kBarnyWindowDestroyRequested))
		result = windowNotifyScript(window, kBarnyNotifyDialogReady, id, argument, 0);

	if (isWindowLost(window, "scriptCreateDlg"))
		return 0;

	window->state ^= kBarnyWindowCreating;

	if (window->state & kBarnyWindowDestroyRequested) {
		scriptDestroyDlg(window->handle);

		if ((flags & kBarnyFlagModal) && !isWindowLost(parentWindow, "scriptCreateDlg"))
			windowEnable(parentWindow, 1);

		return 0;
	}

	int32 handle = window->handle;

	if ((window->state & kBarnyWindowVisible) && (parentWindow->state & kBarnyWindowEffectivelyVisible)) {
		windowShowTree(window, 1);

		if (result != 0 && !isWindowLost(window, "scriptCreateDlg")) {
			if (!(window->inheritedFlags & kBarnyInheritedHoverFocus) || (flags & kBarnyFlagModal))
				windowSetFocus(window);
			else
				_host->updateBrowse();
		}
	}

	return handle;
}

int32 Barny7thPlugin::scriptDestroyDlg(int32 dialog) {
	BarnyWindow *window = scriptWindow(dialog, "scriptDestroyDlg");
	if (!window)
		return 0;

	window->state |= kBarnyWindowDestroyRequested;

	if (window->state & kBarnyWindowCreating)
		return 1;

	if (window->flags & kBarnyFlagModal) {
		if (!window->parent) {
			warning("Barny7thPlugin::scriptDestroyDlg(): the window %d has no parent", dialog);
			return 0;
		}

		windowEnable(window->parent, 1);

		if (isWindowLost(window, "scriptDestroyDlg"))
			return 0;
	}

	return windowDestroy(window);
}

int32 Barny7thPlugin::scriptCheckDlgButton(int32 dialog, int32 id, int32 value) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptCheckDlgButton");
	if (!window)
		return 0;

	BarnyWindow *child = windowFindChildById(window, id);
	if (!child)
		return 0;

	return scriptCheckButton(child->handle, value);
}

int32 Barny7thPlugin::scriptCheckRadioButton(int32 dialog, int32 first, int32 last, int32 checked) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptCheckRadioButton");
	if (!window)
		return 0;

	BarnyWindow *child = windowFindChildById(window, first);

	while (child && !child->destroyed) {
		scriptCheckButton(child->handle, (child->id == checked) ? 1 : 0);

		if (isWindowLost(child, "scriptCheckRadioButton"))
			break;

		if (child->id == last)
			return 1;

		child = listNext(child->parent->children, child);
	}

	return 1;
}

int32 Barny7thPlugin::scriptEnableDlgControl(int32 dialog, int32 id, int32 enable) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptEnableDlgControl");
	if (!window)
		return 0;

	BarnyWindow *child = windowFindChildById(window, id);
	if (!child)
		return 0;

	return scriptEnable(child->handle, enable);
}

int32 Barny7thPlugin::scriptGetDlgItem(int32 dialog, int32 id) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptGetDlgItem");
	if (!window)
		return 0;

	return windowHandle(windowFindChildById(window, id));
}

int32 Barny7thPlugin::scriptGetDlgGroupItem(int32 dialog, int32 item, int32 previous) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptGetDlgGroupItem");
	if (!window)
		return 0;

	BarnyWindow *start = scriptWindow(item, "scriptGetDlgGroupItem");
	if (!start)
		return 0;

	if (!window->hasChildList) {
		warning("Barny7thPlugin::scriptGetDlgGroupItem(): the window %d has no children", window->handle);
		return 0;
	}

	BarnyWindow *current = start;
	uint32 steps = 0;

	do {
		if (previous != 0)
			current = groupPreviousItem(window->children, current);
		else
			current = groupNextItem(window->children, current);

		steps++;

		if (!current || steps > _context->windows.size()) {
			warning("Barny7thPlugin::scriptGetDlgGroupItem(): the window %d is not in a group of the window %d", item, window->handle);
			return 0;
		}
	} while (current != start && (!(current->state & kBarnyWindowEnabled) || !(current->state & kBarnyWindowVisible)));

	return current->handle;
}

BarnyWindow *Barny7thPlugin::groupNextItem(const Common::Array<BarnyWindow *> &list, BarnyWindow *item) const {
	BarnyWindow *current = listNextCircular(list, item);
	if (!current)
		return nullptr;

	if ((current->flags & kBarnyFlagGroupStart) && current != item) {
		current = item;
		uint32 steps = 0;

		while (current && !(current->flags & kBarnyFlagGroupStart)) {
			current = listPreviousCircular(list, current);

			steps++;
			if (steps > list.size()) {
				warning("Barny7thPlugin::groupNextItem(): the group of the window %d has no start", item->handle);
				return nullptr;
			}
		}
	}

	return current;
}

BarnyWindow *Barny7thPlugin::groupPreviousItem(const Common::Array<BarnyWindow *> &list, BarnyWindow *item) const {
	if (!(item->flags & kBarnyFlagGroupStart))
		return listPreviousCircular(list, item);

	BarnyWindow *last = item;
	BarnyWindow *current = listNextCircular(list, item);
	uint32 steps = 0;

	while (current && !(current->flags & kBarnyFlagGroupStart) && item != current) {
		last = current;
		current = listNextCircular(list, current);

		steps++;
		if (steps > list.size()) {
			warning("Barny7thPlugin::groupPreviousItem(): the group of the window %d has no end", item->handle);
			return nullptr;
		}
	}

	return last;
}

int32 Barny7thPlugin::groupNextVisibleItem(int32 dialog, int32 item, int32 previous) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "groupNextVisibleItem");
	if (!window)
		return 0;

	BarnyWindow *start = scriptWindow(item, "groupNextVisibleItem");
	if (!start)
		return 0;

	if (!window->hasChildList) {
		warning("Barny7thPlugin::groupNextVisibleItem(): the window %d has no children", window->handle);
		return 0;
	}

	BarnyWindow *current = start;
	uint32 steps = 0;

	while (true) {
		if (previous != 0)
			current = groupPreviousItem(window->children, current);
		else
			current = groupNextItem(window->children, current);

		steps++;

		if (!current || steps > _context->windows.size()) {
			warning("Barny7thPlugin::groupNextVisibleItem(): the window %d is not in a group of the window %d", item, window->handle);
			return 0;
		}

		if (current == start)
			break;

		if ((current->state & kBarnyWindowEffectivelyEnabled) && (current->state & kBarnyWindowEffectivelyVisible)) {
			uint16 sprite = windowResolveSprite(current->sprite);
			if (sprite != 0 && _host->spriteIsVisible(sprite))
				break;
		}
	}

	return current->handle;
}

int32 Barny7thPlugin::scriptGetDlgTabItem(int32 dialog, int32 item, int32 previous) {
	if (!scriptWindowOrRoot(dialog, "scriptGetDlgTabItem"))
		return 0;

	BarnyWindow *start = scriptWindow(item, "scriptGetDlgTabItem");
	if (!start)
		return 0;

	bool treeTab = (start->inheritedFlags & kBarnyInheritedTreeTab) != 0;
	BarnyWindow *current = start;
	uint32 steps = 0;

	while (true) {
		BarnyWindow *parent = current->parent;
		if (!parent) {
			warning("Barny7thPlugin::scriptGetDlgTabItem(): the window %d has no parent", current->handle);
			return 0;
		}

		if (treeTab) {
			if (previous != 0)
				current = dialogPreviousTreeItem(parent, current);
			else
				current = dialogNextTreeItem(parent, current);
		} else if (previous != 0) {
			current = listPreviousCircular(parent->children, current);
		} else {
			current = listNextCircular(parent->children, current);
		}

		steps++;

		if (!current || steps > _context->windows.size() + 1) {
			warning("Barny7thPlugin::scriptGetDlgTabItem(): the tab order does not lead back to the window %d", item);
			return 0;
		}

		if (current == start)
			break;

		if ((current->flags & kBarnyFlagTabStop) && (current->state & kBarnyWindowEffectivelyEnabled) &&
				(current->state & kBarnyWindowEffectivelyVisible)) {
			uint16 sprite = windowResolveSprite(current->sprite);
			if (sprite != 0 && _host->spriteIsVisible(sprite))
				break;
		}
	}

	return current->handle;
}

BarnyWindow *Barny7thPlugin::dialogNextTreeItem(BarnyWindow *parent, BarnyWindow *item) {
	BarnyWindow *next = listNext(parent->children, item);

	if (!next) {
		if (parent != &_context->rootWindow) {
			if (!parent->parent) {
				warning("Barny7thPlugin::dialogNextTreeItem(): the window %d has no parent", parent->handle);
				return nullptr;
			}

			return dialogNextTreeItem(parent->parent, parent);
		}

		next = &_context->rootWindow;
	}

	while (next->hasChildList && !next->children.empty())
		next = listHead(next->children);

	return next;
}

BarnyWindow *Barny7thPlugin::dialogPreviousTreeItem(BarnyWindow *parent, BarnyWindow *item) {
	BarnyWindow *previous = listPrevious(parent->children, item);

	if (!previous) {
		if (parent != &_context->rootWindow) {
			if (!parent->parent) {
				warning("Barny7thPlugin::dialogPreviousTreeItem(): the window %d has no parent", parent->handle);
				return nullptr;
			}

			return dialogPreviousTreeItem(parent->parent, parent);
		}

		previous = &_context->rootWindow;
	}

	while (previous->hasChildList && !previous->children.empty())
		previous = listTail(previous->children);

	return previous;
}

int32 Barny7thPlugin::scriptGetDlgNext(int32 dialog, int32 item, int32 previous) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptGetDlgNext");
	if (!window || item == 0)
		return 0;

	BarnyWindow *current = scriptWindow(item, "scriptGetDlgNext");
	if (!current)
		return 0;

	if (previous != 0)
		return windowHandle(listPrevious(window->children, current));

	return windowHandle(listNext(window->children, current));
}

int32 Barny7thPlugin::scriptIsDlgButtonChecked(int32 dialog, int32 id) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptIsDlgButtonChecked");
	if (!window)
		return 0;

	BarnyWindow *child = windowFindChildById(window, id);
	if (!child)
		return 0;

	return child->state & kBarnyWindowChecked;
}

int32 Barny7thPlugin::scriptIsDlgButtonEnabled(int32 dialog, int32 id) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptIsDlgButtonEnabled");
	if (!window)
		return 0;

	BarnyWindow *child = windowFindChildById(window, id);
	if (!child)
		return 0;

	return child->state & kBarnyWindowEnabled;
}

int32 Barny7thPlugin::scriptSetDlgCursorPos(int32 dialog, int32 id) {
	BarnyWindow *window = scriptWindowOrRoot(dialog, "scriptSetDlgCursorPos");
	if (!window)
		return 0;

	BarnyWindow *child = windowFindChildById(window, id);
	if (!child)
		return 0;

	cursorWarpToWindow(child);
	return 1;
}

int32 Barny7thPlugin::dialogWndProc(BarnyWindow *window, uint32 message, int32 first, int32 second) {
	switch (message) {
	case kBarnyMessagePaint:
		if (first != 0) {
			dialogDraw(window);
		} else {
			uint16 sprite = windowResolveSprite(window->sprite);
			if (sprite != 0)
				_host->spriteHide(sprite, true);
		}

		return 1;
	case kBarnyMessageMouseDown:
		dialogMouseDown(window);
		return 1;
	case kBarnyMessageMouseUp:
		dialogMouseUp(window);
		return 1;
	case kBarnyMessageSetFocus:
		if (!(window->state & kBarnyWindowDestroyRequested) && !dialogRestoreFocus(window)) {
			BarnyWindow *item = dialogFirstFocusItem(window);

			if (window->flags & kBarnyFlagTabStop)
				cursorWarpToWindow(item);
			else
				windowSetFocus(item);
		}

		return 1;
	case kBarnyMessageActivate:
		if (first != 0)
			dialogRestoreFocus(window);
		else
			dialogSaveFocus(window);

		return 1;
	case kBarnyMessageKeyDown:
		return dialogKeyDown(window, first, second);
	case kBarnyMessageWantsHotCursor:
		return 0;
	case kBarnyMessageDescendantDestroyed:
		if (window->savedFocus == first)
			window->savedFocus = 0;

		return 1;
	default:
		break;
	}

	if (message < kBarnyNotifyFirstCommand || message > kBarnyNotifyLastCommand)
		return 1;

	BarnyWindow *source = findWindow(first);
	if (!source) {
		warning("Barny7thPlugin::dialogWndProc(): the window %d does not exist", first);
		return 1;
	}

	return windowNotifyScript(window, message, source->id, first, second);
}

void Barny7thPlugin::dialogDraw(BarnyWindow *window) {
	uint16 sprite = windowResolveSprite(window->sprite);
	if (sprite != 0)
		_host->spriteShow(sprite, 0, true);
}

void Barny7thPlugin::dialogMouseDown(BarnyWindow *window) {
	if (_context->captureWindow)
		return;

	if ((window->state & kBarnyWindowEffectivelyEnabled) && (window->state & kBarnyWindowEffectivelyVisible))
		windowSetCapture(window, true);
}

void Barny7thPlugin::dialogMouseUp(BarnyWindow *window) {
	windowSetCapture(window, false);

	if (_context->browseWindow == window)
		windowNotifyScript(window, kBarnyNotifyDialogRelease, window->id, window->handle, 0);
}

int32 Barny7thPlugin::dialogKeyDown(BarnyWindow *window, uint32 key, int32 source) {
	if (source == 0)
		return 1;

	if (key == kBarnyKeyTab) {
		int32 previous = _host->isKeyDown(kBarnyKeyShift) ? 0x8000 : 0;
		int32 item = scriptGetDlgTabItem(window->handle, source, previous);

		cursorWarpToWindow(scriptWindow(item, "dialogKeyDown"));
		return 0;
	}

	if (key >= kBarnyKeyArrowLeft && key <= kBarnyKeyArrowDown) {
		int32 previous = (key == kBarnyKeyArrowLeft || key == kBarnyKeyArrowUp) ? 1 : 0;
		int32 item = groupNextVisibleItem(window->handle, source, previous);

		BarnyWindow *itemWindow = scriptWindow(item, "dialogKeyDown");
		if (itemWindow && !(itemWindow->flags & kBarnyFlagStatic))
			cursorWarpToWindow(itemWindow);

		return 0;
	}

	return windowNotifyScript(window, kBarnyNotifyDialogKey, window->id, key, 0);
}

void Barny7thPlugin::dialogSaveFocus(BarnyWindow *window) {
	if (!windowIsDescendant(window, _context->focusWindow))
		return;

	if (window->savedFocus == 0 && _context->focusWindow != window)
		window->savedFocus = windowHandle(_context->focusWindow);
}

bool Barny7thPlugin::dialogRestoreFocus(BarnyWindow *window) {
	if (window->savedFocus == 0)
		return false;

	BarnyWindow *saved = findWindow(window->savedFocus);

	if (!saved || saved->destroyed) {
		window->savedFocus = 0;
		return false;
	}

	if (window->flags & kBarnyFlagTabStop)
		cursorWarpToWindow(saved);
	else if (saved->inheritedFlags & kBarnyInheritedHoverFocus)
		_host->updateBrowse();
	else
		windowSetFocus(saved);

	window->savedFocus = 0;
	return true;
}

} // End of namespace Topgun
