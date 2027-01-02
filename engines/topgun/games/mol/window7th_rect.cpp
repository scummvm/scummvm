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

#include "topgun/games/mol/window7th.h"

namespace Topgun {

int32 Window7thPlugin::scriptCreateRect(int32 left, int32 top, int32 right, int32 bottom, uint32 flags, int32 id, int32 script, int32 priority) {
	int32 result = Barny7thPlugin::scriptCreateRect(left, top, right, bottom, flags, id, script, priority);

	cursorRepost();

	return result;
}

int32 Window7thPlugin::scriptDestroyRect(int32 handle) {
	int32 result = Barny7thPlugin::scriptDestroyRect(handle);

	if (result != 0)
		cursorRepost();

	return result;
}

int32 Window7thPlugin::scriptOffsetRect(int32 handle, int32 deltaX, int32 deltaY) {
	if (handle != 0) {
		BarnyHotRect *rect = findHotRect(handle);
		if (!rect)
			return 0;

		rect->bounds.translate(deltaX, deltaY);
	} else {
		for (Common::List<BarnyHotRect>::iterator rect = _context->hotRects.begin(); rect != _context->hotRects.end(); ++rect)
			rect->bounds.translate(deltaX, deltaY);
	}

	return 1;
}

int32 Window7thPlugin::scriptRectDebugDraw(int32 flag) {
	windowContext()->rectDebug = flag;

	_host->spritePaint(0);

	return 0;
}

int32 Window7thPlugin::scriptIsRectEnabled(int32 handle) {
	const BarnyHotRect *rect = findHotRect(handle);
	if (!rect)
		return 0;

	return rect->enableCounter;
}

BarnyHotRect *Window7thPlugin::hotRectFromPoint(int32 x, int32 y) {
	BarnyHotRect *found = nullptr;

	for (Common::List<BarnyHotRect>::iterator rect = _context->hotRects.begin(); rect != _context->hotRects.end(); ++rect) {
		Common::Rect32 bounds;

		if (rect->flags & kWindow7thHotRectScrollRelative)
			hotRectScrolledBounds(bounds, rect->bounds);
		else
			bounds = rect->bounds;

		if (rect->enableCounter >= 0 && bounds.left <= x && bounds.right > x && bounds.top <= y && bounds.bottom > y &&
				(!found || rect->priority > found->priority))
			found = &(*rect);
	}

	return found;
}

void Window7thPlugin::hotRectScrolledBounds(Common::Rect32 &destination, const Common::Rect32 &source) {
	Common::Point32 scroll = _host->spriteGetAuxiliaryScrollPos();
	int32 scrollWidth = windowContext()->scrollWidth;
	int32 scrollHeight = windowContext()->scrollHeight;
	int32 width = source.right - source.left;
	int32 height = source.bottom - source.top;

	destination = source;

	if (scroll.x >= 0 || destination.left >= 0) {
		if (scroll.x <= 0 || destination.left <= 0) {
			destination.left += scroll.x;
		} else if (ABS(scroll.x) <= (scrollWidth >> 2)) {
			destination.left = ABS(scroll.x) + ABS(destination.left);
		} else {
			destination.left = ABS(scroll.x) - (scrollWidth - ABS(destination.left));
		}
	} else if (ABS(scroll.x) <= (scrollWidth >> 2)) {
		destination.left = -(ABS(scroll.x) + ABS(destination.left));
	} else {
		destination.left = scrollWidth - ABS(destination.left) - ABS(scroll.x);
	}

	destination.right = width + destination.left;

	if (scroll.y >= 0 || destination.top >= 0) {
		if (scroll.y <= 0 || destination.top <= 0) {
			destination.top += scroll.y;
		} else if (ABS(scroll.y) <= (scrollHeight >> 2)) {
			destination.top = ABS(scroll.y) + ABS(destination.top);
		} else {
			destination.top = ABS(scroll.y) - (scrollHeight - ABS(destination.top));
		}
	} else if (ABS(scroll.y) <= (scrollHeight >> 2)) {
		destination.top = -(ABS(scroll.y) + ABS(destination.top));
	} else {
		destination.top = scrollHeight - ABS(destination.top) - ABS(scroll.y);
	}

	destination.bottom = height + destination.top;
}

void Window7thPlugin::hotRectTrackMouse() {
	Barny7thContext *context = _context;
	const uint32 *variables = _host->variableTable();
	int32 x = (int32)variables[kBarny7thVariableMouseX];
	int32 y = (int32)variables[kBarny7thVariableMouseY];
	BarnyHotRect *hit = nullptr;

	for (Common::List<BarnyHotRect>::iterator rect = context->hotRects.begin(); rect != context->hotRects.end() && !hit; ++rect) {
		if (rect->enableCounter < 0)
			continue;

		Common::Rect32 bounds;

		if (rect->flags & kWindow7thHotRectScrollRelative)
			hotRectScrolledBounds(bounds, rect->bounds);
		else
			bounds = rect->bounds;

		if (bounds.left <= x && bounds.right > x && bounds.top <= y && bounds.bottom > y)
			hit = &(*rect);
	}

	bool browsePicked = false;

	if (hit) {
		int32 found = hit->handle;

		if (context->hotRect == found) {
			if (context->browseSprite != 0 && !(hit->flags & kBarnyHotRectStaysOverSprites)) {
				hotRectNotifyScript(*hit, kBarnyNotifyRectBrowse, 0, 0);

				if (isContextLost(context, "hotRectTrackMouse"))
					return;

				context->hotRect = 0;
				browsePicked = true;
			}
		} else {
			if (context->hotRect != 0) {
				const BarnyHotRect *previous = findHotRect(context->hotRect);

				if (previous)
					hotRectNotifyScript(*previous, kBarnyNotifyRectBrowse, 0, 0);

				if (isContextLost(context, "hotRectTrackMouse"))
					return;
			}

			const BarnyHotRect *entered = findHotRect(found);

			if (!entered) {
				context->hotRect = 0;
				return;
			}

			if (context->browseSprite != 0 && !(entered->flags & kBarnyHotRectStaysOverSprites)) {
				context->hotRect = 0;
				browsePicked = true;
			} else {
				hotRectNotifyScript(*entered, kBarnyNotifyRectBrowse, 1, 1);

				if (isContextLost(context, "hotRectTrackMouse"))
					return;

				context->hotRect = findHotRect(found) ? found : 0;
			}
		}
	} else if (context->hotRect != 0) {
		const BarnyHotRect *previous = findHotRect(context->hotRect);

		if (previous)
			hotRectNotifyScript(*previous, kBarnyNotifyRectBrowse, 0, 0);

		if (isContextLost(context, "hotRectTrackMouse"))
			return;

		context->hotRect = 0;
		browsePicked = true;
	}

	if (browsePicked) {
		uint16 sprite = _host->spritePicked(x, y);

		if (sprite != 0)
			scriptCtrlBrowse(_host->spriteGetId(sprite), 1);
	}
}

} // End of namespace Topgun
