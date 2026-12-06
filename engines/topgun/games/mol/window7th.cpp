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

static const char *const kWindow7thOwnFunctionNames[kWindow7thOwnFunctionCount] = {
	"Grid_CleanUp",
	"RandomCleanUp",
	"Win_CleanUp",
	"Win_KeyboardEnable",
	"Win_OffsetRect",
	"Win_RectDebugDraw",
	"Win_IsRectEnabled",
	"WinCtrl_SetScrollSize"
};

Window7thPlugin::Window7thPlugin(PluginServices32 *host) : Barny7thPlugin(host) {
}

int Window7thPlugin::functionCount() const {
	return kWindow7thFunctionCount;
}

const char *Window7thPlugin::functionName(int function) const {
	if (function < kBarny7thFunctionCount)
		return Barny7thPlugin::functionName(function);

	return kWindow7thOwnFunctionNames[function - kBarny7thFunctionCount];
}

uint32 Window7thPlugin::expectedArgumentCount(int function) const {
	switch (function) {
	case kWindow7thFunctionKeyboardEnable:
	case kWindow7thFunctionRectDebugDraw:
	case kWindow7thFunctionIsRectEnabled:
		return 1;
	case kWindow7thFunctionCtrlSetScrollSize:
		return 2;
	case kWindow7thFunctionOffsetRect:
		return 3;
	default:
		break;
	}

	if (function < kBarny7thFunctionCount)
		return Barny7thPlugin::expectedArgumentCount(function);

	return 0;
}

int32 Window7thPlugin::runFunction(int function, const int32 *values) {
	switch (function) {
	case kWindow7thFunctionGridCleanUp:
		return scriptGridCleanUp();
	case kWindow7thFunctionRandomCleanUp:
		return scriptRandomCleanUp();
	case kWindow7thFunctionCleanUp:
		return scriptCleanUp();
	case kWindow7thFunctionKeyboardEnable:
		return scriptKeyboardEnable(values[0]);
	case kWindow7thFunctionOffsetRect:
		return scriptOffsetRect(values[0], values[1], values[2]);
	case kWindow7thFunctionRectDebugDraw:
		return scriptRectDebugDraw(values[0]);
	case kWindow7thFunctionIsRectEnabled:
		return scriptIsRectEnabled(values[0]);
	case kWindow7thFunctionCtrlSetScrollSize:
		return scriptCtrlSetScrollSize(values[0], values[1]);
	default:
		break;
	}

	return Barny7thPlugin::runFunction(function, values);
}

Barny7thContext *Window7thPlugin::createContext() {
	return new Window7thContext();
}

Window7thContext *Window7thPlugin::windowContext() const {
	return static_cast<Window7thContext *>(_context);
}

bool Window7thPlugin::initPluginContext() {
	windowContext()->keyboardDisabled = false;

	return Barny7thPlugin::initPluginContext();
}

bool Window7thPlugin::windowSystemInit() {
	Window7thContext *context = windowContext();

	context->scrollWidth = 0;
	context->scrollHeight = 0;
	context->keyboardDisabled = false;

	return Barny7thPlugin::windowSystemInit();
}

void Window7thPlugin::windowSystemFree() {
	Barny7thPlugin::windowSystemFree();

	Window7thContext *context = windowContext();

	context->scrollWidth = 0;
	context->scrollHeight = 0;
	context->keyboardDisabled = false;
}

bool Window7thPlugin::hotRectListInit() {
	bool result = Barny7thPlugin::hotRectListInit();

	windowContext()->rectDebug = 0;

	return result;
}

int32 Window7thPlugin::scriptGridCleanUp() {
	_context->grids.clear();

	return 0;
}

int32 Window7thPlugin::scriptRandomCleanUp() {
	_context->randomLists.clear();

	return 0;
}

int32 Window7thPlugin::scriptCleanUp() {
	Barny7thContext *context = _context;

	BarnyWindow *child = listHead(context->rootWindow.children);

	while (child) {
		scriptDestroyChildren(child->handle);

		if (isContextLost(context, "scriptCleanUp"))
			return 0;

		if (isWindowLost(child, "scriptCleanUp"))
			break;

		child = listNext(context->rootWindow.children, child);
	}

	while (!context->rootWindow.children.empty())
		windowRemove(context->rootWindow.children.back());

	cursorStackReset();
	hotRectListReset();

	context->browseWindow = nullptr;
	context->focusWindow = &context->rootWindow;
	context->activeWindow = &context->rootWindow;
	context->captureWindow = nullptr;
	context->browseSprite = 0;

	return 0;
}

void Window7thPlugin::cursorStackReset() {
	cursorStackFree();
	cursorStackInit();
}

void Window7thPlugin::hotRectListReset() {
	_context->hotRects.clear();
	_context->hotRect = 0;
}

int32 Window7thPlugin::scriptKeyboardEnable(int32 enable) {
	windowContext()->keyboardDisabled = (enable == 0);

	return 0;
}

int32 Window7thPlugin::scriptCtrlSetScrollSize(int32 width, int32 height) {
	Window7thContext *context = windowContext();

	context->scrollWidth = width;
	context->scrollHeight = height;

	return height;
}

int32 Window7thPlugin::resourceLevel(int32 resource) {
	uint16 sprite = windowResolveSprite(resource);

	if (sprite == 0) {
		warning("Window7thPlugin::resourceLevel(): the resource %d is not a loaded sprite", resource);
		return 0;
	}

	return _host->spriteGetLevel(sprite);
}

} // End of namespace Topgun
