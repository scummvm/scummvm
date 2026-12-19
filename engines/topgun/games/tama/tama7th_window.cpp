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

#include "topgun/games/tama/tama7th.h"

namespace Topgun {

bool Tama7thPlugin::attachToParentWindow() {
	_context->windowAttached = true;
	_host->windowSetCallback(this);

	return true;
}

void Tama7thPlugin::detachFromParentWindow() {
	if (!_context->windowAttached)
		return;

	_host->windowSetCallback(nullptr);
	_context->activeScriptId = 0;
}

int32 Tama7thPlugin::hostWindowCallback(uint32 message, uint32 wParam, uint32 lParam) {
	if (message == kPluginWindowQueryClose)
		return confirmCloseWithScript();

	if (message != kPluginWindowSize)
		return 0;

	uint32 width = lParam & 0xFFFF;
	uint32 height = lParam >> 16;

	if (!_context->sizeMismatch || (width == _context->canvasWidth && height == _context->canvasHeight)) {
		windowSetupNormalViewport();
		repositionEditCtrlChildren();
	} else {
		windowSetupStretchedViewport();
	}

	bool wasZoomed = _context->lastZoomed;
	_context->lastZoomed = _host->windowIsZoomed();

	if (_context->lastZoomed != wasZoomed && _context->activeScriptId != 0)
		_host->runScript(_context->activeScriptId, kTama7thMessageZoomed, _context->lastZoomed ? 1 : 0);

	return 0;
}

int32 Tama7thPlugin::windowShow(uint32 normalWidth, uint32 normalHeight, uint32 maxWidth, uint32 maxHeight, int32 script) {
	_context->activeScriptId = script;
	_context->sizeMismatch = (maxWidth != normalWidth || maxHeight != normalHeight);

	if (_context->sizeMismatch) {
		computeAspectConstrainedWindowSize(maxWidth, maxHeight);
		computeAspectConstrainedWindowSize(normalWidth, normalHeight);
	}

	_context->canvasWidth = normalWidth;
	_context->canvasHeight = normalHeight;
	_context->maxViewportWidth = maxWidth;
	_context->maxViewportHeight = maxHeight;

	saveOrRestoreWindowPlacement(normalWidth, normalHeight);

	return 1;
}

int32 Tama7thPlugin::windowShowFullScreen(int32 script) {
	windowEnterFullScreen(script);

	return 1;
}

void Tama7thPlugin::windowEnterFullScreen(int32 script) {
	_context->sizeMismatch = false;
	_context->activeScriptId = script;

	uint32 screenWidth = 0;
	uint32 screenHeight = 0;
	_host->windowGetScreenSize(screenWidth, screenHeight);

	_context->canvasWidth = screenWidth;
	_context->canvasHeight = screenHeight;
	_context->maxViewportWidth = screenWidth;
	_context->maxViewportHeight = screenHeight;

	saveOrRestoreWindowPlacement(screenWidth, screenHeight);
}

void Tama7thPlugin::computeAspectConstrainedWindowSize(uint32 &width, uint32 &height) const {
	if (height >= width)
		width = 4 * height / 3;
	else
		height = (3 * width) >> 2;
}

void Tama7thPlugin::saveOrRestoreWindowPlacement(uint32 width, uint32 height) {
	bool zoomed = _host->windowIsZoomed();

	_host->windowSetPlacement(width, height, _context->sizeMismatch);

	if (zoomed) {
		uint32 clientWidth = 0;
		uint32 clientHeight = 0;
		_host->windowGetClientSize(clientWidth, clientHeight);

		hostWindowCallback(kPluginWindowSize, 0, (clientHeight << 16) | (clientWidth & 0xFFFF));
	}
}

void Tama7thPlugin::windowSetupNormalViewport() {
	_host->spriteSetStretch(0);
	_host->setWindowBox(true);

	uint32 width = 0;
	uint32 height = 0;
	_host->windowGetClientSize(width, height);

	_host->windowSetExtents(1, 1, 1, 1);
	_host->windowSetViewportOrigin((int32)width / 2, (int32)height / 2);
	_host->updateBrowse();
}

void Tama7thPlugin::windowSetupStretchedViewport() {
	_host->spriteSetStretch(1);
	_host->setWindowBox(false);

	uint32 width = 0;
	uint32 height = 0;
	_host->windowGetClientSize(width, height);

	int32 viewportWidth = MIN((int32)_context->maxViewportWidth, (int32)width);
	int32 viewportHeight = MIN((int32)_context->maxViewportHeight, (int32)height);

	_host->windowSetExtents(_context->canvasWidth, _context->canvasHeight, viewportWidth, viewportHeight);
	_host->windowSetViewportOrigin((int32)width / 2, (int32)height / 2);
	_host->updateBrowse();
}

int32 Tama7thPlugin::windowClose() {
	if (!_context->windowAttached)
		return 0;

	_host->windowClose();

	return 1;
}

int32 Tama7thPlugin::windowFlashTitleBar() const {
	return 1;
}

int32 Tama7thPlugin::windowGenerateMouseMove() {
	_host->windowGenerateMouseMove();

	return 1;
}

int32 Tama7thPlugin::windowRestore() const {
	return 0;
}

int32 Tama7thPlugin::windowSetName(int32 name) {
	if (!_context->windowAttached)
		return 1;

	Common::String title = _resources.loadString(kTama7thStringTitle);

	if (name != 0) {
		title += ": ";

		const char *text = _host->getString(name);
		if (text)
			title += text;
	}

	if (title.size() > kTama7thMaxTitleLength) {
		warning("Tama7thPlugin::windowSetName(): the title is longer than %d characters", kTama7thMaxTitleLength);
		title = title.substr(0, kTama7thMaxTitleLength);
	}

	_host->windowSetCaption(title);

	return 1;
}

int32 Tama7thPlugin::confirmCloseWithScript() {
	if (_context->activeScriptId == 0)
		return 1;

	int32 arguments[2] = { kTama7thMessageQueryClose, 0 };

	if (_host->runMessage(_context->activeScriptId, arguments, 2) == 0)
		return 1;

	int32 answer = messageBoxScriptStringArg(kTama7thStringTitle, kTama7thStringCareCenterBeforeLeaving, 0, kTama7thBoxYesNoCancel, false);

	if (answer == kTama7thResultYes) {
		_host->runScript(_context->activeScriptId, kTama7thMessageCareCenter, 0);
		return 1;
	}

	return (answer != kTama7thResultCancel) ? 1 : 0;
}

} // End of namespace Topgun
