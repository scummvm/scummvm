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
#include "common/util.h"

#include "topgun/games/barney/barny7th.h"

namespace Topgun {

int32 Barny7thPlugin::scriptCreateRect(int32 left, int32 top, int32 right, int32 bottom, uint32 flags, int32 id, int32 script, int32 priority) {
	Common::List<BarnyHotRect>::iterator position = _context->hotRects.begin();

	while (position != _context->hotRects.end() && position->priority > priority)
		++position;

	if (right < left)
		SWAP(left, right);

	if (bottom < top)
		SWAP(top, bottom);

	BarnyHotRect rect;
	rect.handle = ++_lastHandle;
	rect.script = script;
	rect.flags = flags;
	rect.id = id;
	rect.priority = priority;
	rect.bounds.left = left;
	rect.bounds.top = top;
	rect.bounds.right = right;
	rect.bounds.bottom = bottom;

	_context->hotRects.insert(position, rect);

	return rect.handle;
}

int32 Barny7thPlugin::scriptDestroyRect(int32 handle) {
	Barny7thContext *context = _context;

	if (handle != 0) {
		BarnyHotRect *rect = findHotRect(handle);
		if (!rect)
			return 0;

		if (context->hotRect == handle) {
			hotRectNotifyScript(*rect, kBarnyNotifyRectBrowse, 0, 0);

			if (isContextLost(context, "scriptDestroyRect"))
				return 1;

			context->hotRect = 0;
		}

		if (context->pressedRect == handle)
			context->pressedRect = 0;

		for (Common::List<BarnyHotRect>::iterator current = context->hotRects.begin(); current != context->hotRects.end(); ++current) {
			if (current->handle == handle) {
				context->hotRects.erase(current);
				return 1;
			}
		}

		warning("Barny7thPlugin::scriptDestroyRect(): the rectangle %d was destroyed during a script", handle);
		return 1;
	}

	while (!context->hotRects.empty()) {
		int32 head = context->hotRects.front().handle;

		if (context->hotRect == head) {
			hotRectNotifyScript(context->hotRects.front(), kBarnyNotifyRectBrowse, 0, 0);

			if (isContextLost(context, "scriptDestroyRect"))
				return 1;

			context->hotRect = 0;
		}

		if (context->hotRects.empty() || context->hotRects.front().handle != head) {
			warning("Barny7thPlugin::scriptDestroyRect(): the rectangle %d was destroyed during a script", head);
			continue;
		}

		context->hotRects.pop_front();
	}

	context->pressedRect = 0;

	return 1;
}

int32 Barny7thPlugin::hotRectNotifyScript(const BarnyHotRect &rect, int32 code, int32 first, int32 second) {
	if (rect.script == 0)
		return 1;

	int32 arguments[5] = { rect.handle, code, rect.id, first, second };

	return _host->runMessage(rect.script, arguments, 5);
}

int32 Barny7thPlugin::scriptDestroyRectRect(int32 left, int32 top, int32 right, int32 bottom) {
	const BarnyHotRect *rect = hotRectFindByRect(left, top, right, bottom);
	if (!rect)
		return 0;

	return scriptDestroyRect(rect->handle);
}

BarnyHotRect *Barny7thPlugin::hotRectFindByRect(int32 left, int32 top, int32 right, int32 bottom) {
	if (right < left)
		SWAP(left, right);

	if (bottom < top)
		SWAP(top, bottom);

	for (Common::List<BarnyHotRect>::iterator rect = _context->hotRects.begin(); rect != _context->hotRects.end(); ++rect) {
		if (rect->bounds.left == left || rect->bounds.top == top || rect->bounds.right == right || rect->bounds.bottom == bottom)
			return &(*rect);
	}

	return nullptr;
}

int32 Barny7thPlugin::scriptEnableRect(int32 handle, int32 enable) {
	if (handle != 0) {
		BarnyHotRect *rect = findHotRect(handle);

		if (rect) {
			if (enable != 0)
				rect->enableCounter++;
			else
				rect->enableCounter--;
		}
	} else {
		for (Common::List<BarnyHotRect>::iterator rect = _context->hotRects.begin(); rect != _context->hotRects.end(); ++rect) {
			if (enable != 0)
				rect->enableCounter++;
			else
				rect->enableCounter--;
		}
	}

	cursorRepost();

	return enable;
}

int32 Barny7thPlugin::scriptEnableRectRect(int32 left, int32 top, int32 right, int32 bottom, int32 enable) {
	const BarnyHotRect *rect = hotRectFindByRect(left, top, right, bottom);
	if (!rect)
		return 0;

	return scriptEnableRect(rect->handle, enable);
}

int32 Barny7thPlugin::scriptPtInRect(int32 x, int32 y, int32 handle) {
	if (handle == 0)
		return 0;

	const BarnyHotRect *rect = findHotRect(handle);
	if (!rect)
		return 0;

	return (rect->bounds.left <= x && rect->bounds.right > x && rect->bounds.top <= y && rect->bounds.bottom > y) ? 1 : 0;
}

int32 Barny7thPlugin::scriptPtInRectRect(int32 x, int32 y, int32 left, int32 top, int32 right, int32 bottom) {
	if (right < left)
		SWAP(left, right);

	if (bottom < top)
		SWAP(top, bottom);

	return (left <= x && right > x && top <= y && bottom > y) ? 1 : 0;
}

void Barny7thPlugin::hotRectOnBrowse(int32 sprite) {
	if (sprite == 0) {
		hotRectTrackMouse();
		return;
	}

	if (_context->hotRect == 0)
		return;

	const BarnyHotRect *rect = findHotRect(_context->hotRect);
	if (!rect || (rect->flags & kBarnyHotRectStaysOverSprites))
		return;

	Barny7thContext *context = _context;

	hotRectNotifyScript(*rect, kBarnyNotifyRectBrowse, 0, 0);

	if (isContextLost(context, "hotRectOnBrowse"))
		return;

	context->hotRect = 0;
}

void Barny7thPlugin::hotRectMouseDown() {
	if (_context->captureWindow || _context->hotRect == 0)
		return;

	const BarnyHotRect *rect = findHotRect(_context->hotRect);

	if (rect && rect->enableCounter >= 0)
		_context->pressedRect = _context->hotRect;
}

void Barny7thPlugin::hotRectMouseUp() {
	Barny7thContext *context = _context;

	if (context->hotRect != 0 && context->hotRect == context->pressedRect) {
		const BarnyHotRect *rect = findHotRect(context->hotRect);

		if (rect)
			hotRectNotifyScript(*rect, kBarnyNotifyRectClick, 1, 1);

		if (isContextLost(context, "hotRectMouseUp"))
			return;
	}

	context->pressedRect = 0;
}

void Barny7thPlugin::hotRectTrackMouse() {
	Barny7thContext *context = _context;
	const uint32 *variables = _host->variableTable();
	int32 x = (int32)variables[kBarny7thVariableMouseX];
	int32 y = (int32)variables[kBarny7thVariableMouseY];

	for (Common::List<BarnyHotRect>::iterator rect = context->hotRects.begin(); rect != context->hotRects.end(); ++rect) {
		if (rect->bounds.left > x || rect->bounds.right <= x || rect->bounds.top > y || rect->bounds.bottom <= y || rect->enableCounter < 0)
			continue;

		int32 found = rect->handle;

		if (context->hotRect == found) {
			if (context->browseSprite != 0 && !(rect->flags & kBarnyHotRectStaysOverSprites)) {
				hotRectNotifyScript(*rect, kBarnyNotifyRectBrowse, 0, 0);

				if (isContextLost(context, "hotRectTrackMouse"))
					return;

				context->hotRect = 0;
			}

			return;
		}

		if (context->hotRect != 0) {
			const BarnyHotRect *previous = findHotRect(context->hotRect);

			if (previous)
				hotRectNotifyScript(*previous, kBarnyNotifyRectBrowse, 0, 0);

			if (isContextLost(context, "hotRectTrackMouse"))
				return;
		}

		const BarnyHotRect *entered = findHotRect(found);

		if (!entered || (context->browseSprite != 0 && !(entered->flags & kBarnyHotRectStaysOverSprites))) {
			context->hotRect = 0;
			return;
		}

		hotRectNotifyScript(*entered, kBarnyNotifyRectBrowse, 1, 1);

		if (isContextLost(context, "hotRectTrackMouse"))
			return;

		context->hotRect = findHotRect(found) ? found : 0;
		return;
	}

	if (context->hotRect != 0) {
		const BarnyHotRect *previous = findHotRect(context->hotRect);

		if (previous)
			hotRectNotifyScript(*previous, kBarnyNotifyRectBrowse, 0, 0);

		if (isContextLost(context, "hotRectTrackMouse"))
			return;

		context->hotRect = 0;
	}
}

BarnyHotRect *Barny7thPlugin::findHotRect(int32 handle) {
	for (Common::List<BarnyHotRect>::iterator rect = _context->hotRects.begin(); rect != _context->hotRects.end(); ++rect) {
		if (rect->handle == handle)
			return &(*rect);
	}

	warning("Barny7thPlugin::findHotRect(): the rectangle %d does not exist", handle);
	return nullptr;
}

} // End of namespace Topgun
