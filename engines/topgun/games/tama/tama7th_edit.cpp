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

#include "common/array.h"
#include "common/keyboard.h"

#include "topgun/child_windows.h"
#include "topgun/games/tama/tama7th.h"

namespace Topgun {

bool Tama7thPlugin::registerEditCtrlHooks() {
	_hasSceneCallback = true;

	return true;
}

void Tama7thPlugin::unregisterEditCtrlHooks() {
	_hasSceneCallback = false;
}

int32 Tama7thPlugin::editCtrlCreate(int32 x, int32 y, int32 width, int32 height, int32 limit, int32 text) {
	ChildWindowList *list = _host->childWindowList();

	int32 clientWidth = 0;
	int32 clientHeight = 0;
	list->getClientSize(kChildWindowGame, clientWidth, clientHeight);

	uint32 window = list->createEditWindow(clientWidth / 2 + x, y + clientHeight / 2, width, height);

	if (window != 0) {
		list->setWindowUserData(window, (uint16)x | ((uint32)(uint16)y << 16));
		list->setEditLimit(window, limit);

		if (text != 0)
			list->setEditText(window, _host->getString(text));

		list->setWindowProc(window, this);
	}

	return window;
}

bool Tama7thPlugin::editCtrlSubclassProc(uint32 window, uint32 message, uint32 wParam) {
	if (message != kPluginWindowChar || wParam != Common::ASCII_RETURN || _context->activeScriptId == 0)
		return false;

	_host->runScript(_context->activeScriptId, kTama7thMessageEnter, 0);

	return true;
}

int32 Tama7thPlugin::editCtrlDestroy(uint32 window) {
	if (window == 0)
		return 1;

	return _host->childWindowList()->destroyWindow(window) ? 1 : 0;
}

int32 Tama7thPlugin::editCtrlHasFocus(uint32 window) const {
	return (_host->childWindowList()->getFocus() == window) ? 1 : 0;
}

int32 Tama7thPlugin::editCtrlKillFocus() {
	return _host->childWindowList()->setFocus(kChildWindowGame);
}

int32 Tama7thPlugin::editCtrlSetFocus(uint32 window) {
	if (window == 0)
		return 0;

	return _host->childWindowList()->setFocus(window);
}

int32 Tama7thPlugin::editCtrlSetText(uint32 window, int32 text) {
	if (window == 0)
		return 1;

	return _host->childWindowList()->setEditText(window, _host->getString(text)) ? 1 : 0;
}

int32 Tama7thPlugin::editCtrlGetText(uint32 window, int32 text) {
	if (window == 0)
		return 0;

	Common::String string;
	int32 length = _host->childWindowList()->getEditText(window, string, kTama7thEditTextSize);

	_host->setString(text, string.c_str());

	return length;
}

int32 Tama7thPlugin::editCtrlShow(uint32 window, int32 show) {
	if (window == 0)
		return 1;

	return _host->childWindowList()->showWindow(window, show != 0) ? 1 : 0;
}

int32 Tama7thPlugin::editCtrlUpdateWindow(uint32 window) {
	if (window == 0)
		return 1;

	return _host->childWindowList()->updateWindow(window) ? 1 : 0;
}

bool Tama7thPlugin::destroyEditCtrlWindow(uint32 window) {
	_host->childWindowList()->destroyWindow(window);

	return true;
}

bool Tama7thPlugin::repositionEditCtrlChildProc(uint32 window) {
	ChildWindowList *list = _host->childWindowList();
	uint32 offsets = list->getWindowUserData(window);

	uint32 clientWidth = 0;
	uint32 clientHeight = 0;
	_host->windowGetClientSize(clientWidth, clientHeight);

	list->setWindowPosition(window, (offsets & 0xFFFF) + clientWidth / 2, (offsets >> 16) + clientHeight / 2);

	return true;
}

void Tama7thPlugin::repositionEditCtrlChildren() {
	Common::Array<uint32> handles;
	_host->childWindowList()->getHandles(handles);

	for (uint32 i = 0; i < handles.size(); i++)
		repositionEditCtrlChildProc(handles[i]);
}

void Tama7thPlugin::sceneEvent(uint16 mode, const char *name) {
	if (mode < kPluginSceneSwitching || mode > kPluginSceneClosed)
		return;

	Common::Array<uint32> handles;
	_host->childWindowList()->getHandles(handles);

	for (uint32 i = 0; i < handles.size(); i++)
		destroyEditCtrlWindow(handles[i]);
}

} // End of namespace Topgun
