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

#include "topgun/games/mol/canvas.h"

namespace Topgun {

static const char *const kCanvasFunctionNames[kCanvasFunctionCount] = {
	"NewCanvas",
	"FreeCanvas",
	"CanvasAttachSprite",
	"CanvasCreateView",
	"CanvasEnableClipping",
	"CanvasEnablePanning",
	"CanvasEnableScrollDC",
	"CanvasGetBounds",
	"CanvasGetDimensions",
	"CanvasGetFocus",
	"CanvasGetSprite",
	"CanvasGetViewDimensions",
	"CanvasGetViewPos",
	"CanvasGetViewBounds",
	"CanvasOffsetViewPos",
	"CanvasPaint",
	"CanvasScroll",
	"CanvasScrollFrameRate",
	"CanvasSetFocus",
	"CanvasSetViewPos",
	"CanvasShow",
	"CanvasBeginPan",
	"CanvasGetPan",
	"CanvasEndPan"
};

CanvasPlugin::CanvasPlugin(PluginServices32 *host) : _host(host) {
}

CanvasPlugin::~CanvasPlugin() {
	delete _context;
}

bool CanvasPlugin::init() {
	_context = new CanvasContext();

	if (!initContext()) {
		freeContext();
		return false;
	}

	return true;
}

void CanvasPlugin::free() {
	freeContext();
}

int CanvasPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kCanvasFunctionCount; i++) {
		if (name == kCanvasFunctionNames[i])
			return i;
	}

	return -1;
}

int32 CanvasPlugin::callFunction(int function, const int32 *, uint32) {
	if (function < 0 || function >= kCanvasFunctionCount) {
		warning("CanvasPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	warning("CanvasPlugin::callFunction(): the function '%s' is not implemented", kCanvasFunctionNames[function]);
	return 0;
}

void CanvasPlugin::sceneEvent(uint16 mode, const char *) {
	if (mode != kPluginSceneSwitching && mode != kPluginSceneClosed)
		return;

	for (uint32 i = 0; i < _context->canvases.size(); i++) {
		if (_context->canvases[i].index != kCanvasNoCanvas) {
			int32 index = i;
			callFunction(kCanvasFunctionFreeCanvas, &index, 1);
		}
	}

	_context->focus = kCanvasNoCanvas;
}

bool CanvasPlugin::initContext() {
	_context->canvases.clear();

	return registerLibraryHooks();
}

void CanvasPlugin::freeContext() {
	if (!_context)
		return;

	resetLibraryHooks();

	delete _context;
	_context = nullptr;
}

bool CanvasPlugin::registerLibraryHooks() {
	_hasSceneCallback = true;
	_context->focus = kCanvasNoCanvas;

	return true;
}

void CanvasPlugin::resetLibraryHooks() {
	_context->canvases.clear();
	_context->focus = kCanvasNoCanvas;
}

} // End of namespace Topgun
