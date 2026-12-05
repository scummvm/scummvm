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
#include "topgun/libraries/sprite/sprite_v1_2_4.h"
#include "topgun/topgun_v1_0.h"

namespace Topgun {

BarnyWindow *Barny7thPlugin::windowCreate(BarnyWindow *parent, int32 sprite, uint32 type, uint32 flags, int32 id, int32 script, int32 level,
		uint32 extraCount, BarnyWindowProcedure procedure) {
	if (!parent)
		parent = &_context->rootWindow;

	if (!parent->hasChildList) {
		warning("Barny7thPlugin::windowCreate(): the window %d cannot have children", parent->handle);
		return nullptr;
	}

	if (extraCount > kBarny7thMaxListEntries) {
		warning("Barny7thPlugin::windowCreate(): %u extra values are not valid", extraCount);
		return nullptr;
	}

	BarnyWindow *window = new BarnyWindow();
	window->handle = ++_lastHandle;
	window->type = type;
	window->flags = flags;
	window->id = id;
	window->level = level;
	window->parent = parent;
	window->script = script;
	window->inheritedFlags = parent->inheritedFlags;
	window->extraValues.resize(extraCount);

	_context->windows.push_back(window);
	parent->children.push_back(window);

	if (!(flags & kBarnyFlagHidden)) {
		window->state |= kBarnyWindowVisible;

		if (parent->state & kBarnyWindowEffectivelyVisible)
			window->state |= kBarnyWindowEffectivelyVisible;
	}

	if (!(flags & kBarnyFlagDisabled)) {
		window->state |= kBarnyWindowEnabled;

		if (parent->state & kBarnyWindowEffectivelyEnabled)
			window->state |= kBarnyWindowEffectivelyEnabled;
	}

	if (sprite != 0) {
		if (_host->getResourceType(sprite) != kBarny7thSpriteResourceType) {
			windowRemove(window);
			return nullptr;
		}

		if (flags & kBarnyFlagCopySprite) {
			window->sprite = _host->copyResource(sprite);
			if (window->sprite == 0) {
				windowRemove(window);
				return nullptr;
			}

			window->flags |= kBarnyFlagDeleteSprite;
		} else {
			window->sprite = sprite;
		}

		if (!_host->loadResource(window->sprite))
			return nullptr;

		_host->resourceSetLevel(window->sprite, level);
		_host->spriteGetPosition(windowResolveSprite(window->sprite), window->position.x, window->position.y);
	}

	window->procedure = procedure;

	if (windowSendMessage(window, kBarnyMessageCreate, 0, 0) == -1) {
		windowDestroy(window);
		return nullptr;
	}

	if (sprite != 0 && _context->browseSprite == sprite)
		scriptCtrlBrowse(window->sprite, 1);

	return window;
}

void Barny7thPlugin::windowRemove(BarnyWindow *window) {
	Common::Array<BarnyWindow *> &siblings = window->parent->children;

	for (uint32 i = 0; i < siblings.size(); i++) {
		if (siblings[i] == window) {
			siblings.remove_at(i);
			break;
		}
	}

	window->destroyed = true;
}

int32 Barny7thPlugin::windowDestroy(BarnyWindow *window) {
	if (isWindowLost(window, "windowDestroy"))
		return 0;

	if (window->type == kBarnyWindowDialog && !(window->state & kBarnyWindowDestroyRequested))
		return scriptDestroyDlg(window->handle);

	windowShow(window, 0);
	if (isWindowLost(window, "windowDestroy"))
		return 0;

	if (window->hasChildList) {
		while (!window->children.empty()) {
			windowDestroy(listHead(window->children));

			if (isWindowLost(window, "windowDestroy"))
				return 0;
		}

		if (window != &_context->rootWindow)
			window->hasChildList = false;
	}

	windowSetCapture(window, false);
	windowSendMessage(window, kBarnyMessageDestroy, 0, 0);
	windowNotifyScript(window, kBarnyNotifyDestroy, window->id, 0, 0);

	if (isWindowLost(window, "windowDestroy"))
		return 0;

	if (window == &_context->rootWindow) {
		warning("Barny7thPlugin::windowDestroy(): the root window is destroyed");
		return 0;
	}

	windowSendToAncestors(window, kBarnyMessageDescendantDestroyed, 0);

	if (window->sprite != 0) {
		if (window->flags & kBarnyFlagDeleteSprite)
			_host->deleteResource(window->sprite);
		else if (!(window->flags & kBarnyFlagKeepSprite))
			_host->unloadResource(window->sprite);
	}

	windowRemove(window);

	return 0;
}

int32 Barny7thPlugin::rootWndProc(uint32 message, int32 first, int32) {
	if (message >= kBarnyMessageKeyDown) {
		if (message <= kBarnyMessageKeyUp) {
			if (_context->carry.active)
				return carryWndProc(message, first);
		} else if (message == kBarnyMessageWantsHotCursor) {
			return 0;
		}
	}

	return 1;
}

void Barny7thPlugin::windowSetCapture(BarnyWindow *window, bool capture) {
	if (capture) {
		_context->captureWindow = window;
		cursorRepost();
	} else if (_context->captureWindow == window || !window) {
		_context->captureWindow = nullptr;
		cursorRepost();
	}
}

int32 Barny7thPlugin::windowEnable(BarnyWindow *window, int32 enable) {
	if (window == &_context->rootWindow) {
		BarnyWindow *child = listHead(window->children);

		while (child) {
			if (child->type == kBarnyWindowDialog) {
				windowEnableTree(child, enable);

				if (isWindowLost(child, "windowEnable"))
					break;
			}

			child = listNext(window->children, child);
		}
	} else {
		if (((window->state & kBarnyWindowEnabled) != 0) != (enable != 0))
			window->state ^= kBarnyWindowEnabled;

		uint32 effective = (enable != 0) ? kBarnyWindowEffectivelyEnabled : 0;

		if ((window->state & kBarnyWindowEffectivelyEnabled) != effective)
			windowEnableTree(window, enable);
	}

	if (enable != 0)
		_host->updateBrowse();

	return 1;
}

void Barny7thPlugin::windowEnableTree(BarnyWindow *window, int32 enable) {
	if (enable != 0) {
		if ((window->state & (kBarnyWindowEffectivelyEnabled | kBarnyWindowEnabled)) != kBarnyWindowEnabled)
			return;

		window->state ^= kBarnyWindowEffectivelyEnabled;
		windowRepaint(window, 1);

		if (isWindowLost(window, "windowEnableTree"))
			return;

		if (window->sprite != 0 && _context->browseSprite == window->sprite)
			scriptCtrlBrowse(window->sprite, 1);
	} else {
		if (!(window->state & kBarnyWindowEffectivelyEnabled))
			return;

		window->state ^= kBarnyWindowEffectivelyEnabled;
		windowRepaint(window, 1);
	}

	if (isWindowLost(window, "windowEnableTree"))
		return;

	if (window->hasChildList) {
		BarnyWindow *child = listHead(window->children);

		while (child) {
			windowEnableTree(child, enable);

			if (isWindowLost(child, "windowEnableTree"))
				break;

			child = listNext(window->children, child);
		}
	}

	if (isWindowLost(window, "windowEnableTree"))
		return;

	if (enable == 0)
		windowReleaseState(window);
}

int32 Barny7thPlugin::windowShow(BarnyWindow *window, int32 show) {
	if (window == &_context->rootWindow)
		return 1;

	uint32 visible = (show != 0) ? kBarnyWindowVisible : 0;

	if ((window->state & kBarnyWindowVisible) == visible)
		return 1;

	window->state ^= kBarnyWindowVisible;

	if (window->parent->state & kBarnyWindowEffectivelyVisible) {
		windowShowTree(window, show);

		if (show != 0)
			_host->updateBrowse();
	}

	return 1;
}

void Barny7thPlugin::windowShowTree(BarnyWindow *window, int32 show) {
	if (show != 0) {
		if ((window->state & (kBarnyWindowEffectivelyVisible | kBarnyWindowVisible)) != kBarnyWindowVisible)
			return;

		window->state ^= kBarnyWindowEffectivelyVisible;
		windowNotifyScript(window, kBarnyNotifyShow, window->id, 1, 0);

		if (isWindowLost(window, "windowShowTree"))
			return;

		windowSendMessage(window, kBarnyMessagePaint, 1, 0);
	} else {
		if (!(window->state & kBarnyWindowEffectivelyVisible))
			return;

		window->state ^= kBarnyWindowEffectivelyVisible;
		windowNotifyScript(window, kBarnyNotifyShow, window->id, 0, 0);

		if (isWindowLost(window, "windowShowTree"))
			return;

		windowSendMessage(window, kBarnyMessagePaint, 0, 0);
	}

	if (isWindowLost(window, "windowShowTree"))
		return;

	if (window->hasChildList) {
		BarnyWindow *child = listHead(window->children);

		while (child) {
			windowShowTree(child, show);

			if (isWindowLost(child, "windowShowTree"))
				break;

			child = listNext(window->children, child);
		}
	}

	if (isWindowLost(window, "windowShowTree"))
		return;

	if (show == 0)
		windowReleaseState(window);
}

int32 Barny7thPlugin::windowRedrawTree(BarnyWindow *window, int32 recurse) {
	if (!(window->state & kBarnyWindowEffectivelyVisible))
		return window->handle;

	window->flags |= kBarnyFlagRedrawing;
	windowSendMessage(window, kBarnyMessagePaint, 1, 0);
	window->flags &= ~(uint32)kBarnyFlagRedrawing;

	if (recurse == 0)
		return window->handle;

	if (isWindowLost(window, "windowRedrawTree"))
		return 0;

	if (!window->hasChildList)
		return window->handle;

	BarnyWindow *child = listHead(window->children);

	while (child) {
		windowRedrawTree(child, 1);

		if (isWindowLost(child, "windowRedrawTree"))
			break;

		child = listNext(window->children, child);
	}

	return 0;
}

void Barny7thPlugin::windowRepaint(BarnyWindow *window, int32 argument) {
	if (window->state & kBarnyWindowEffectivelyVisible)
		windowSendMessage(window, kBarnyMessagePaint, argument, 0);
}

void Barny7thPlugin::windowPauseTree(BarnyWindow *window, int32 pause) {
	uint16 sprite = windowResolveSprite(window->sprite);
	if (sprite != 0)
		_host->spritePause(sprite, pause != 0);

	if (!window->hasChildList)
		return;

	for (BarnyWindow *child = listHead(window->children); child; child = listNext(window->children, child))
		windowPauseTree(child, pause);
}

int32 Barny7thPlugin::windowMove(BarnyWindow *window, int32 x, int32 y, int32 relative) {
	Common::Point32 previous = window->position;

	if (window->sprite != 0) {
		uint16 sprite = windowResolveSprite(window->sprite);
		if (sprite != 0)
			_host->spriteSetPosition(sprite, x, y, relative);

		_host->spriteGetPosition(windowResolveSprite(window->sprite), window->position.x, window->position.y);
	} else if (relative != 0) {
		window->position.x += x;
		window->position.y += y;
	} else {
		window->position.x = x;
		window->position.y = y;
	}

	if (!window->hasChildList)
		return window->handle;

	if (relative == 0) {
		x -= previous.x;
		y -= previous.y;
	}

	for (BarnyWindow *child = listHead(window->children); child; child = listNext(window->children, child))
		windowMove(child, x, y, 1);

	return 0;
}

int32 Barny7thPlugin::windowSetSpriteId(BarnyWindow *window, int32 sprite, uint32 flags) {
	if (sprite == 0)
		return 0;

	if (_host->getResourceType(sprite) != kBarny7thSpriteResourceType)
		return 0;

	int32 used = sprite;

	if (flags & kBarnyFlagCopySprite) {
		used = _host->copyResource(sprite);
		if (used == 0)
			return 0;

		flags |= kBarnyFlagDeleteSprite;
	}

	if (!_host->loadResource(used))
		return 0;

	_host->resourceSetLevel(used, window->level);
	windowReleaseState(window);

	if (isWindowLost(window, "windowSetSpriteId"))
		return 0;

	if (window->sprite != 0 && window->sprite != used) {
		if (window->flags & kBarnyFlagDeleteSprite)
			_host->deleteResource(window->sprite);
		else if (!(window->flags & kBarnyFlagKeepSprite))
			_host->unloadResource(window->sprite);
	}

	window->sprite = used;
	window->flags &= ~(uint32)kBarnyFlagSpriteMask;
	window->flags |= flags & kBarnyFlagSpriteMask;

	if (window->sprite != 0)
		_host->spriteSetPosition(windowResolveSprite(window->sprite), window->position.x, window->position.y, 0);

	if (_context->browseSprite == used)
		scriptCtrlBrowse(used, 1);

	if (isWindowLost(window, "windowSetSpriteId"))
		return 1;

	windowRedrawTree(window, 0);
	_host->updateBrowse();

	return 1;
}

void Barny7thPlugin::windowReleaseState(BarnyWindow *window) {
	if (_context->captureWindow == window)
		windowSetCapture(window, false);

	if (_context->focusWindow == window) {
		windowSetFocus(nullptr);

		if (isWindowLost(window, "windowReleaseState"))
			return;
	}

	if (_context->activeWindow == window) {
		windowActivateNext(window);

		if (isWindowLost(window, "windowReleaseState"))
			return;
	}

	if (_context->carry.sprite == window->sprite) {
		scriptCancelCarry();
		return;
	}

	if (_context->browseWindow == window) {
		scriptSetCursorHot(0);

		if (isWindowLost(window, "windowReleaseState"))
			return;

		_context->browseWindow = nullptr;
		_host->updateBrowse();
	}
}

bool Barny7thPlugin::windowActivateNext(BarnyWindow *window) {
	BarnyWindow *parent = window->parent;
	bool listed = false;

	for (uint32 i = 0; parent && i < parent->children.size(); i++) {
		if (parent->children[i] == window)
			listed = true;
	}

	if (!listed) {
		warning("Barny7thPlugin::windowActivateNext(): the window %d has no siblings", window->handle);
		return windowActivate(nullptr, true);
	}

	BarnyWindow *current = window;

	while (true) {
		current = listNext(parent->children, current);
		if (!current)
			current = listHead(parent->children);

		if (current == window)
			break;

		if ((current->state & kBarnyWindowEffectivelyVisible) && (current->state & kBarnyWindowEffectivelyEnabled))
			return windowActivate(current, true);
	}

	return windowActivate(nullptr, true);
}

bool Barny7thPlugin::windowActivate(BarnyWindow *window, bool moveFocus) {
	if (!window)
		window = &_context->rootWindow;

	if (_context->activeWindow == window)
		return true;

	Barny7thContext *context = _context;
	BarnyWindow *previous = context->activeWindow;

	windowNotifyScript(previous, kBarnyNotifyActivate, previous->id, 0, 0);
	if (isContextLost(context, "windowActivate"))
		return false;

	windowSendMessage(previous, kBarnyMessageActivate, 0, 0);
	if (isContextLost(context, "windowActivate"))
		return false;

	if (context->activeWindow != previous)
		return false;

	context->activeWindow = window;

	windowNotifyScript(window, kBarnyNotifyActivate, window->id, 1, 0);
	if (isContextLost(context, "windowActivate"))
		return false;

	windowSendMessage(window, kBarnyMessageActivate, 1, 0);
	if (isContextLost(context, "windowActivate"))
		return false;

	if (moveFocus && !windowIsDescendant(window, context->focusWindow)) {
		windowMoveFocus(window);

		if (isContextLost(context, "windowActivate"))
			return false;
	}

	return context->activeWindow == window;
}

BarnyWindow *Barny7thPlugin::windowMoveFocus(BarnyWindow *window) {
	if (isWindowLost(window, "windowMoveFocus"))
		return nullptr;

	Barny7thContext *context = _context;
	BarnyWindow *previous = context->focusWindow;
	context->focusWindow = window;

	int32 result = windowNotifyScript(previous, kBarnyNotifyKillFocus, previous->id, window->handle, 0);
	if (isContextLost(context, "windowMoveFocus"))
		return previous;

	if (result != 0) {
		windowSendMessage(previous, kBarnyMessageKillFocus, window->handle, 0);

		if (isContextLost(context, "windowMoveFocus"))
			return previous;
	}

	if (context->focusWindow == window) {
		result = windowNotifyScript(window, kBarnyNotifySetFocus, window->id, previous->handle, 0);
		if (isContextLost(context, "windowMoveFocus"))
			return previous;

		if (result != 0)
			windowSendMessage(window, kBarnyMessageSetFocus, previous->handle, 0);
	}

	return previous;
}

BarnyWindow *Barny7thPlugin::windowSetFocus(BarnyWindow *window) {
	if (!window)
		window = &_context->rootWindow;

	if (_context->focusWindow == window)
		return window;

	if (!(window->state & kBarnyWindowVisible) || !(window->state & kBarnyWindowEffectivelyEnabled))
		return nullptr;

	BarnyWindow *top = window;

	if (window != &_context->rootWindow) {
		while (top->parent != &_context->rootWindow) {
			if (!top->parent) {
				warning("Barny7thPlugin::windowSetFocus(): the window %d is not in the tree", window->handle);
				return nullptr;
			}

			top = top->parent;
		}
	}

	if (_context->activeWindow != top) {
		windowActivate(top, false);

		if (isWindowLost(window, "windowSetFocus"))
			return nullptr;
	}

	return windowMoveFocus(window);
}

BarnyWindow *Barny7thPlugin::windowGetFocus() const {
	return _context->focusWindow;
}

BarnyWindow *Barny7thPlugin::windowGetParentOf(const BarnyWindow *window) const {
	return window->parent;
}

bool Barny7thPlugin::windowIsDescendant(const BarnyWindow *ancestor, const BarnyWindow *window) const {
	while (window) {
		if (window == ancestor)
			return true;

		window = window->parent;
	}

	return false;
}

BarnyWindow *Barny7thPlugin::windowFindChildById(BarnyWindow *window, int32 id) {
	if (!window)
		window = &_context->rootWindow;

	if (!window->hasChildList)
		return nullptr;

	for (BarnyWindow *child = listHead(window->children); child; child = listNext(window->children, child)) {
		if (child->id == id)
			return child;
	}

	return nullptr;
}

BarnyWindow *Barny7thPlugin::windowFindBySprite(BarnyWindow *window, int32 sprite) {
	if (window->sprite == sprite)
		return window;

	if (!window->hasChildList)
		return nullptr;

	for (BarnyWindow *child = listHead(window->children); child; child = listNext(window->children, child)) {
		BarnyWindow *found = windowFindBySprite(child, sprite);
		if (found)
			return found;
	}

	return nullptr;
}

BarnyWindow *Barny7thPlugin::windowFindByMnemonic(BarnyWindow *window, int32 key) {
	if (!window->hasChildList)
		return nullptr;

	for (BarnyWindow *child = listHead(window->children); child; child = listNext(window->children, child)) {
		if (windowSendMessage(child, kBarnyMessageMnemonic, key, 0) == 0)
			return child;
	}

	return nullptr;
}

int32 Barny7thPlugin::windowGetExtraValue(const BarnyWindow *window, uint32 index) const {
	if (index == 0xFFFFFFFF)
		return window->inheritedFlags;

	if (window->extraValues.size() > index)
		return window->extraValues[index];

	return 0;
}

int32 Barny7thPlugin::windowSetExtraValue(BarnyWindow *window, uint32 index, int32 value) {
	int32 previous = 0;

	if (index == 0xFFFFFFFF) {
		previous = window->inheritedFlags;
		window->inheritedFlags = value;
	} else {
		if (window->extraValues.size() <= index)
			return 0;

		previous = window->extraValues[index];
		window->extraValues[index] = value;
	}

	return previous;
}

uint16 Barny7thPlugin::windowResolveSprite(int32 sprite) {
	if (sprite == 0)
		return 0;

	ResourceRecord *record = _host->getResource(sprite);
	if (!record)
		return 0;

	return record->handle;
}

int32 Barny7thPlugin::windowNotifyScript(BarnyWindow *window, int32 code, int32 id, int32 first, int32 second) {
	if (isWindowLost(window, "windowNotifyScript"))
		return 1;

	if (window->script == 0)
		return 1;

	int32 arguments[5] = { window->handle, code, id, first, second };

	return _host->runMessage(window->script, arguments, 5);
}

int32 Barny7thPlugin::windowSendMessage(BarnyWindow *window, uint32 message, int32 first, int32 second) {
	if (isWindowLost(window, "windowSendMessage"))
		return 0;

	switch (window->procedure) {
	case kBarnyProcedureRoot:
		return rootWndProc(message, first, second);
	case kBarnyProcedureStatic:
		return staticWndProc(window, message, first);
	case kBarnyProcedureButton:
		return buttonWndProc(window, message, first);
	case kBarnyProcedureDialog:
		return dialogWndProc(window, message, first, second);
	case kBarnyProcedureMenu:
		return menuWndProc(window, message, first, second);
	default:
		break;
	}

	warning("Barny7thPlugin::windowSendMessage(): the window %d has no procedure", window->handle);
	return 0;
}

void Barny7thPlugin::windowSendToAncestors(BarnyWindow *window, uint32 message, int32 argument) {
	for (BarnyWindow *current = window; current->parent; current = current->parent)
		windowSendMessage(current->parent, message, window->handle, argument);
}

int32 Barny7thPlugin::windowNotifyParent(BarnyWindow *window, uint32 message, int32 argument) {
	if (isWindowLost(window, "windowNotifyParent"))
		return 0;

	if (!window->parent) {
		warning("Barny7thPlugin::windowNotifyParent(): the window %d has no parent", window->handle);
		return 0;
	}

	return windowSendMessage(window->parent, message, window->handle, argument);
}

int32 Barny7thPlugin::windowForwardToParent(BarnyWindow *window, uint32 message, int32 first, int32 second) {
	if (isWindowLost(window, "windowForwardToParent"))
		return 0;

	if (!window->parent) {
		warning("Barny7thPlugin::windowForwardToParent(): the window %d has no parent", window->handle);
		return 0;
	}

	return windowSendMessage(window->parent, message, first, second);
}

void Barny7thPlugin::cursorWarpToWindow(BarnyWindow *window) {
	if (!window || window == &_context->rootWindow || window->sprite == 0)
		return;

	uint16 sprite = windowResolveSprite(window->sprite);
	if (sprite == 0)
		return;

	SpriteInfo_v1_2_4 info;
	_host->spriteGetInfo(sprite, info);

	Common::Point32 origin = _host->getViewportOrigin();
	_host->warpMouse((info.boundingBox.left + info.boundingBox.right) / 2 + origin.x,
			(info.boundingBox.top + info.boundingBox.bottom) / 2 + origin.y);

	windowSetFocus(window);
}

void Barny7thPlugin::cursorRepost() {
	_host->windowGenerateMouseMove();
}

BarnyWindow *Barny7thPlugin::listHead(const Common::Array<BarnyWindow *> &list) const {
	return list.empty() ? nullptr : list.front();
}

BarnyWindow *Barny7thPlugin::listTail(const Common::Array<BarnyWindow *> &list) const {
	return list.empty() ? nullptr : list.back();
}

BarnyWindow *Barny7thPlugin::listNext(const Common::Array<BarnyWindow *> &list, BarnyWindow *window) const {
	if (!window)
		return listHead(list);

	if (window->parent) {
		const Common::Array<BarnyWindow *> &siblings = window->parent->children;

		for (uint32 i = 0; i < siblings.size(); i++) {
			if (siblings[i] != window)
				continue;

			if (i + 1 < siblings.size())
				return siblings[i + 1];

			return nullptr;
		}
	}

	warning("Barny7thPlugin::listNext(): the window %d is not in a list", window->handle);
	return nullptr;
}

BarnyWindow *Barny7thPlugin::listPrevious(const Common::Array<BarnyWindow *> &list, BarnyWindow *window) const {
	if (!window)
		return listTail(list);

	if (window->parent) {
		const Common::Array<BarnyWindow *> &siblings = window->parent->children;

		for (uint32 i = 0; i < siblings.size(); i++) {
			if (siblings[i] != window)
				continue;

			if (i != 0)
				return siblings[i - 1];

			return nullptr;
		}
	}

	warning("Barny7thPlugin::listPrevious(): the window %d is not in a list", window->handle);
	return nullptr;
}

BarnyWindow *Barny7thPlugin::listNextCircular(const Common::Array<BarnyWindow *> &list, BarnyWindow *window) const {
	BarnyWindow *next = listNext(list, window);
	if (!next)
		return listHead(list);

	return next;
}

BarnyWindow *Barny7thPlugin::listPreviousCircular(const Common::Array<BarnyWindow *> &list, BarnyWindow *window) const {
	BarnyWindow *previous = listPrevious(list, window);
	if (!previous)
		return listTail(list);

	return previous;
}

BarnyWindow *Barny7thPlugin::findWindow(int32 handle) const {
	if (handle == _context->rootWindow.handle)
		return &_context->rootWindow;

	for (uint32 i = 0; i < _context->windows.size(); i++) {
		if (_context->windows[i]->handle == handle)
			return _context->windows[i];
	}

	return nullptr;
}

BarnyWindow *Barny7thPlugin::scriptWindow(int32 handle, const char *caller) const {
	if (!_context) {
		warning("Barny7thPlugin::%s(): the page changed during a script", caller);
		return nullptr;
	}

	BarnyWindow *window = findWindow(handle);
	if (!window || window->destroyed) {
		warning("Barny7thPlugin::%s(): the window %d does not exist", caller, handle);
		return nullptr;
	}

	return window;
}

BarnyWindow *Barny7thPlugin::scriptWindowOrRoot(int32 handle, const char *caller) const {
	if (handle == 0 && _context)
		return &_context->rootWindow;

	return scriptWindow(handle, caller);
}

int32 Barny7thPlugin::windowHandle(const BarnyWindow *window) const {
	return window ? window->handle : 0;
}

bool Barny7thPlugin::isWindowLost(const BarnyWindow *window, const char *caller) const {
	if (!window->destroyed)
		return false;

	warning("Barny7thPlugin::%s(): the window %d was destroyed during a script", caller, window->handle);
	return true;
}

bool Barny7thPlugin::isContextLost(const Barny7thContext *context, const char *caller) const {
	if (_context == context)
		return false;

	warning("Barny7thPlugin::%s(): the page changed during a script", caller);
	return true;
}

int32 Barny7thPlugin::scriptCheckButton(int32 window, int32 value) {
	if (window == 0)
		return 0;

	BarnyWindow *button = scriptWindow(window, "scriptCheckButton");
	if (!button)
		return 0;

	return windowSendMessage(button, kBarnyMessageCheck, value, 0);
}

int32 Barny7thPlugin::scriptDestroy(int32 window) {
	BarnyWindow *target = scriptWindowOrRoot(window, "scriptDestroy");
	if (!target)
		return 0;

	return windowDestroy(target);
}

int32 Barny7thPlugin::scriptDestroyChildren(int32 window) {
	BarnyWindow *target = scriptWindowOrRoot(window, "scriptDestroyChildren");
	if (!target)
		return 0;

	if (target->hasChildList) {
		while (!target->children.empty()) {
			windowDestroy(listHead(target->children));

			if (isWindowLost(target, "scriptDestroyChildren"))
				break;
		}
	}

	return 1;
}

int32 Barny7thPlugin::scriptEnable(int32 window, int32 enable) {
	BarnyWindow *target = scriptWindowOrRoot(window, "scriptEnable");
	if (!target)
		return 0;

	return windowEnable(target, enable);
}

int32 Barny7thPlugin::scriptGetBrowse() {
	return windowHandle(_context->browseWindow);
}

int32 Barny7thPlugin::scriptGetExtra(int32 window, uint32 index) {
	BarnyWindow *target = scriptWindowOrRoot(window, "scriptGetExtra");
	if (!target)
		return 0;

	return windowGetExtraValue(target, index);
}

int32 Barny7thPlugin::scriptGetFocus() {
	return windowHandle(windowGetFocus());
}

int32 Barny7thPlugin::scriptGetId(int32 window) {
	if (window == 0)
		return 0;

	BarnyWindow *target = scriptWindow(window, "scriptGetId");
	if (!target)
		return 0;

	return target->id;
}

int32 Barny7thPlugin::scriptGetParent(int32 window) {
	if (window == 0)
		return 0;

	BarnyWindow *target = scriptWindow(window, "scriptGetParent");
	if (!target)
		return 0;

	return windowHandle(windowGetParentOf(target));
}

int32 Barny7thPlugin::scriptGetSprite(int32 window) {
	if (window == 0)
		return 0;

	BarnyWindow *target = scriptWindow(window, "scriptGetSprite");
	if (!target)
		return 0;

	return target->sprite;
}

int32 Barny7thPlugin::scriptPause(int32 window, int32 pause) {
	BarnyWindow *target = scriptWindowOrRoot(window, "scriptPause");
	if (!target)
		return 0;

	windowPauseTree(target, pause);

	const BarnyCursorEntry *entry = _context->cursorEntry;
	if (entry->sprite == 0)
		return 1;

	uint16 sprite = windowResolveSprite(entry->sprite);
	if (sprite == 0)
		return 0;

	_host->spritePause(sprite, false);
	return 1;
}

int32 Barny7thPlugin::scriptSetExtra(int32 window, uint32 index, int32 value) {
	BarnyWindow *target = scriptWindowOrRoot(window, "scriptSetExtra");
	if (!target)
		return 0;

	return windowSetExtraValue(target, index, value);
}

int32 Barny7thPlugin::scriptSetFocus(int32 window) {
	BarnyWindow *target = nullptr;

	if (window != 0) {
		target = scriptWindow(window, "scriptSetFocus");
		if (!target)
			return 0;
	}

	return windowHandle(windowSetFocus(target));
}

int32 Barny7thPlugin::scriptSetPos(int32 window, int32 x, int32 y, int32 relative) {
	if (window == 0)
		return 1;

	BarnyWindow *target = scriptWindow(window, "scriptSetPos");
	if (!target)
		return 0;

	return windowMove(target, x, y, relative);
}

int32 Barny7thPlugin::scriptSetSprite(int32 window, int32 sprite, uint32 flags) {
	if (window == 0)
		return 0;

	BarnyWindow *target = scriptWindow(window, "scriptSetSprite");
	if (!target)
		return 0;

	return windowSetSpriteId(target, sprite, flags);
}

int32 Barny7thPlugin::scriptShow(int32 window, int32 show) {
	BarnyWindow *target = scriptWindowOrRoot(window, "scriptShow");
	if (!target)
		return 0;

	return windowShow(target, show);
}

int32 Barny7thPlugin::scriptSystemBeep(uint32) {
	return 1;
}

int32 Barny7thPlugin::scriptRedraw(int32 window, int32 recurse) {
	BarnyWindow *target = scriptWindowOrRoot(window, "scriptRedraw");
	if (!target)
		return 0;

	return windowRedrawTree(target, recurse);
}

int32 Barny7thPlugin::scriptUpdateBrowse() {
	_host->updateBrowse();
	return 1;
}

} // End of namespace Topgun
