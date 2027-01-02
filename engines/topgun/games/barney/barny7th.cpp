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

enum {
	kFunctionFillRectRgb,
	kFunctionFillRectPalIndex,
	kFunctionFloodFillRgb,
	kFunctionFloodFillPalIndex,
	kFunctionGridCreate,
	kFunctionGridClear,
	kFunctionGridDelete,
	kFunctionGridSetEntry,
	kFunctionGridGetEntry,
	kFunctionGridEnumerate,
	kFunctionGridSurrounding,
	kFunctionRandomCreate,
	kFunctionRandomCreateRange,
	kFunctionRandomDelete,
	kFunctionRandomGetIndex,
	kFunctionRandomPutIndex,
	kFunctionRandomReset,
	kFunctionWinCheckButton,
	kFunctionWinDestroy,
	kFunctionWinDestroyChildren,
	kFunctionWinEnable,
	kFunctionWinGetBrowse,
	kFunctionWinGetExtra,
	kFunctionWinGetFocus,
	kFunctionWinGetId,
	kFunctionWinGetParent,
	kFunctionWinGetSprite,
	kFunctionWinPause,
	kFunctionWinSetExtra,
	kFunctionWinSetFocus,
	kFunctionWinSetPos,
	kFunctionWinSetSprite,
	kFunctionWinShow,
	kFunctionWinRedraw,
	kFunctionWinUpdateBrowse,
	kFunctionWinCreateControl,
	kFunctionWinCreateMenu,
	kFunctionWinCreateDlg,
	kFunctionWinDestroyDlg,
	kFunctionWinCheckDlgButton,
	kFunctionWinCheckRadioButton,
	kFunctionWinEnableDlgControl,
	kFunctionWinGetDlgItem,
	kFunctionWinGetDlgGroupItem,
	kFunctionWinGetDlgTabItem,
	kFunctionWinGetDlgNext,
	kFunctionWinIsDlgButtonChecked,
	kFunctionWinIsDlgButtonEnabled,
	kFunctionWinSetDlgCursorPos,
	kFunctionWinPopCursor,
	kFunctionWinPushCursor,
	kFunctionWinSetCursor,
	kFunctionWinSetCursorHot,
	kFunctionWinShowCursor,
	kFunctionWinCarry,
	kFunctionWinCancelCarry,
	kFunctionWinInCarryMode,
	kFunctionWinCreateRect,
	kFunctionWinDestroyRect,
	kFunctionWinDestroyRectRect,
	kFunctionWinEnableRect,
	kFunctionWinEnableRectRect,
	kFunctionWinPtInRect,
	kFunctionWinPtInRectRect,
	kFunctionWinSystemBeep,
	kFunctionWinCtrlMouse,
	kFunctionWinCtrlBrowse,
	kFunctionWinCtrlKeyboard
};

static const char *const kBarny7thFunctionNames[kBarny7thFunctionCount] = {
	"FillRectRgb",
	"FillRectPalIndex",
	"FloodFillRgb",
	"FloodFillPalIndex",
	"GridCreate",
	"GridClear",
	"GridDelete",
	"GridSetEntry",
	"GridGetEntry",
	"GridEnumerate",
	"GridSurrounding",
	"RandomCreate",
	"RandomCreateRange",
	"RandomDelete",
	"RandomGetIndex",
	"RandomPutIndex",
	"RandomReset",
	"Win_CheckButton",
	"Win_Destroy",
	"Win_DestroyChildren",
	"Win_Enable",
	"Win_GetBrowse",
	"Win_GetExtra",
	"Win_GetFocus",
	"Win_GetID",
	"Win_GetParent",
	"Win_GetSprite",
	"Win_Pause",
	"Win_SetExtra",
	"Win_SetFocus",
	"Win_SetPos",
	"Win_SetSprite",
	"Win_Show",
	"Win_Redraw",
	"Win_UpdateBrowse",
	"Win_CreateControl",
	"Win_CreateMenu",
	"Win_CreateDlg",
	"Win_DestroyDlg",
	"Win_CheckDlgButton",
	"Win_CheckRadioButton",
	"Win_EnableDlgControl",
	"Win_GetDlgItem",
	"Win_GetDlgGroupItem",
	"Win_GetDlgTabItem",
	"Win_GetDlgNext",
	"Win_IsDlgButtonChecked",
	"Win_IsDlgButtonEnabled",
	"Win_SetDlgCursorPos",
	"Win_PopCursor",
	"Win_PushCursor",
	"Win_SetCursor",
	"Win_SetCursorHot",
	"Win_ShowCursor",
	"Win_Carry",
	"Win_CancelCarry",
	"Win_InCarryMode",
	"Win_CreateRect",
	"Win_DestroyRect",
	"Win_DestroyRectRect",
	"Win_EnableRect",
	"Win_EnableRectRect",
	"Win_PtInRect",
	"Win_PtInRectRect",
	"Win_SystemBeep",
	"WinCtrl_Mouse",
	"WinCtrl_Browse",
	"WinCtrl_Keyboard"
};

Barny7thPlugin::Barny7thPlugin(PluginServices32 *host) : _host(host) {
}

Barny7thPlugin::~Barny7thPlugin() {
	deleteRetiredContexts();
	delete _context;
}

Barny7thContext *Barny7thPlugin::createContext() {
	return new Barny7thContext();
}

bool Barny7thPlugin::init() {
	_context = createContext();

	if (!initPluginContext()) {
		freePluginContext();
		return false;
	}

	return true;
}

void Barny7thPlugin::free() {
	if (_callDepth != 0 && _context) {
		warning("Barny7thPlugin::free(): the plug-in is freed during a script");
		retirePluginContext();
		return;
	}

	freePluginContext();
}

void Barny7thPlugin::retirePluginContext() {
	_context->rootWindow.destroyed = true;

	for (uint32 i = 0; i < _context->windows.size(); i++)
		_context->windows[i]->destroyed = true;

	_retiredContexts.push_back(_context);
	_context = nullptr;
}

void Barny7thPlugin::deleteRetiredContexts() {
	for (uint32 i = 0; i < _retiredContexts.size(); i++)
		delete _retiredContexts[i];

	_retiredContexts.clear();
}

int Barny7thPlugin::functionCount() const {
	return kBarny7thFunctionCount;
}

const char *Barny7thPlugin::functionName(int function) const {
	return kBarny7thFunctionNames[function];
}

int Barny7thPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < functionCount(); i++) {
		if (name == functionName(i))
			return i;
	}

	return -1;
}

int32 Barny7thPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= functionCount()) {
		warning("Barny7thPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	if (!_context) {
		warning("Barny7thPlugin::callFunction(): the function '%s' is called without a context", functionName(function));
		return 0;
	}

	uint32 expected = expectedArgumentCount(function);

	if (count < expected)
		warning("Barny7thPlugin::callFunction(): function %d expects %u arguments, got %u", function, expected, count);

	int32 values[kBarny7thMaxArguments];
	for (uint32 i = 0; i < kBarny7thMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	_callDepth++;
	int32 result = runFunction(function, values);
	_callDepth--;

	if (_callDepth == 0)
		deleteRetiredContexts();

	return result;
}

uint32 Barny7thPlugin::expectedArgumentCount(int function) const {
	uint32 expected = 0;
	switch (function) {
	case kFunctionGridClear:
	case kFunctionGridDelete:
	case kFunctionRandomCreate:
	case kFunctionRandomDelete:
	case kFunctionRandomGetIndex:
	case kFunctionRandomReset:
	case kFunctionWinDestroy:
	case kFunctionWinDestroyChildren:
	case kFunctionWinGetId:
	case kFunctionWinGetParent:
	case kFunctionWinGetSprite:
	case kFunctionWinSetFocus:
	case kFunctionWinDestroyDlg:
	case kFunctionWinSetCursorHot:
	case kFunctionWinShowCursor:
	case kFunctionWinDestroyRect:
	case kFunctionWinSystemBeep:
	case kFunctionWinCtrlMouse:
		expected = 1;
		break;
	case kFunctionGridCreate:
	case kFunctionGridEnumerate:
	case kFunctionRandomCreateRange:
	case kFunctionRandomPutIndex:
	case kFunctionWinCheckButton:
	case kFunctionWinEnable:
	case kFunctionWinGetExtra:
	case kFunctionWinPause:
	case kFunctionWinShow:
	case kFunctionWinRedraw:
	case kFunctionWinGetDlgItem:
	case kFunctionWinIsDlgButtonChecked:
	case kFunctionWinIsDlgButtonEnabled:
	case kFunctionWinSetDlgCursorPos:
	case kFunctionWinEnableRect:
	case kFunctionWinCtrlBrowse:
	case kFunctionWinCtrlKeyboard:
		expected = 2;
		break;
	case kFunctionGridGetEntry:
	case kFunctionGridSurrounding:
	case kFunctionWinSetExtra:
	case kFunctionWinSetSprite:
	case kFunctionWinCheckDlgButton:
	case kFunctionWinEnableDlgControl:
	case kFunctionWinGetDlgGroupItem:
	case kFunctionWinGetDlgTabItem:
	case kFunctionWinGetDlgNext:
	case kFunctionWinPushCursor:
	case kFunctionWinSetCursor:
	case kFunctionWinPtInRect:
		expected = 3;
		break;
	case kFunctionGridSetEntry:
	case kFunctionWinSetPos:
	case kFunctionWinCheckRadioButton:
	case kFunctionWinDestroyRectRect:
		expected = 4;
		break;
	case kFunctionWinEnableRectRect:
		expected = 5;
		break;
	case kFunctionFillRectPalIndex:
	case kFunctionFloodFillPalIndex:
	case kFunctionWinCreateMenu:
	case kFunctionWinCarry:
	case kFunctionWinPtInRectRect:
		expected = 6;
		break;
	case kFunctionWinCreateControl:
		expected = 7;
		break;
	case kFunctionFillRectRgb:
	case kFunctionWinCreateDlg:
	case kFunctionWinCreateRect:
		expected = 8;
		break;
	case kFunctionFloodFillRgb:
		expected = 10;
		break;
	}

	return expected;
}

int32 Barny7thPlugin::runFunction(int function, const int32 *values) {
	switch (function) {
	case kFunctionFillRectRgb:
		return fillRectRgb(values[0], values[1], values[2], values[3], values[4], values[5], values[6], values[7]);
	case kFunctionFillRectPalIndex:
		return fillRectPalIndex(values[0], values[1], values[2], values[3], values[4], values[5]);
	case kFunctionFloodFillRgb:
		return floodFillRgb(values[0], values[1], values[2], values[3], values[4], values[5], values[6], values[7], values[8], values[9]);
	case kFunctionFloodFillPalIndex:
		return floodFillPalIndex(values[0], values[1], values[2], values[3], values[4], values[5]);
	case kFunctionGridCreate:
		return gridCreate(values[0], values[1]);
	case kFunctionGridClear:
		return gridClear(values[0]);
	case kFunctionGridDelete:
		return gridDelete(values[0]);
	case kFunctionGridSetEntry:
		return gridSetEntry(values[0], values[1], values[2], values[3]);
	case kFunctionGridGetEntry:
		return gridGetEntry(values[0], values[1], values[2]);
	case kFunctionGridEnumerate:
		return gridEnumerate(values[0], values[1]);
	case kFunctionGridSurrounding:
		return gridSurrounding(values[0], values[1], values[2]);
	case kFunctionRandomCreate:
		return randomCreate(values[0]);
	case kFunctionRandomCreateRange:
		return randomCreateRange(values[0], values[1]);
	case kFunctionRandomDelete:
		return randomDelete(values[0]);
	case kFunctionRandomGetIndex:
		return randomGetIndex(values[0]);
	case kFunctionRandomPutIndex:
		return randomPutIndex(values[0], values[1]);
	case kFunctionRandomReset:
		return randomReset(values[0]);
	case kFunctionWinCheckButton:
		return scriptCheckButton(values[0], values[1]);
	case kFunctionWinDestroy:
		return scriptDestroy(values[0]);
	case kFunctionWinDestroyChildren:
		return scriptDestroyChildren(values[0]);
	case kFunctionWinEnable:
		return scriptEnable(values[0], values[1]);
	case kFunctionWinGetBrowse:
		return scriptGetBrowse();
	case kFunctionWinGetExtra:
		return scriptGetExtra(values[0], values[1]);
	case kFunctionWinGetFocus:
		return scriptGetFocus();
	case kFunctionWinGetId:
		return scriptGetId(values[0]);
	case kFunctionWinGetParent:
		return scriptGetParent(values[0]);
	case kFunctionWinGetSprite:
		return scriptGetSprite(values[0]);
	case kFunctionWinPause:
		return scriptPause(values[0], values[1]);
	case kFunctionWinSetExtra:
		return scriptSetExtra(values[0], values[1], values[2]);
	case kFunctionWinSetFocus:
		return scriptSetFocus(values[0]);
	case kFunctionWinSetPos:
		return scriptSetPos(values[0], values[1], values[2], values[3]);
	case kFunctionWinSetSprite:
		return scriptSetSprite(values[0], values[1], values[2]);
	case kFunctionWinShow:
		return scriptShow(values[0], values[1]);
	case kFunctionWinRedraw:
		return scriptRedraw(values[0], values[1]);
	case kFunctionWinUpdateBrowse:
		return scriptUpdateBrowse();
	case kFunctionWinCreateControl:
		return scriptCreateControl(values[0], values[1], values[2], values[3], values[4], values[5], values[6]);
	case kFunctionWinCreateMenu:
		return scriptCreateMenu(values[0], values[1], values[2], values[3], values[4], values[5]);
	case kFunctionWinCreateDlg:
		return scriptCreateDlg(values[0], values[1], values[2], values[3], values[4], values[5], values[6], values[7]);
	case kFunctionWinDestroyDlg:
		return scriptDestroyDlg(values[0]);
	case kFunctionWinCheckDlgButton:
		return scriptCheckDlgButton(values[0], values[1], values[2]);
	case kFunctionWinCheckRadioButton:
		return scriptCheckRadioButton(values[0], values[1], values[2], values[3]);
	case kFunctionWinEnableDlgControl:
		return scriptEnableDlgControl(values[0], values[1], values[2]);
	case kFunctionWinGetDlgItem:
		return scriptGetDlgItem(values[0], values[1]);
	case kFunctionWinGetDlgGroupItem:
		return scriptGetDlgGroupItem(values[0], values[1], values[2]);
	case kFunctionWinGetDlgTabItem:
		return scriptGetDlgTabItem(values[0], values[1], values[2]);
	case kFunctionWinGetDlgNext:
		return scriptGetDlgNext(values[0], values[1], values[2]);
	case kFunctionWinIsDlgButtonChecked:
		return scriptIsDlgButtonChecked(values[0], values[1]);
	case kFunctionWinIsDlgButtonEnabled:
		return scriptIsDlgButtonEnabled(values[0], values[1]);
	case kFunctionWinSetDlgCursorPos:
		return scriptSetDlgCursorPos(values[0], values[1]);
	case kFunctionWinPopCursor:
		return scriptPopCursor();
	case kFunctionWinPushCursor:
		return scriptPushCursor(values[0], values[1], values[2]);
	case kFunctionWinSetCursor:
		return scriptSetCursor(values[0], values[1], values[2]);
	case kFunctionWinSetCursorHot:
		return scriptSetCursorHot(values[0]);
	case kFunctionWinShowCursor:
		return scriptShowCursor(values[0]);
	case kFunctionWinCarry:
		return scriptCarry(values[0], values[1], values[2], values[3], values[4], values[5]);
	case kFunctionWinCancelCarry:
		return scriptCancelCarry();
	case kFunctionWinInCarryMode:
		return scriptInCarryMode();
	case kFunctionWinCreateRect:
		return scriptCreateRect(values[0], values[1], values[2], values[3], values[4], values[5], values[6], values[7]);
	case kFunctionWinDestroyRect:
		return scriptDestroyRect(values[0]);
	case kFunctionWinDestroyRectRect:
		return scriptDestroyRectRect(values[0], values[1], values[2], values[3]);
	case kFunctionWinEnableRect:
		return scriptEnableRect(values[0], values[1]);
	case kFunctionWinEnableRectRect:
		return scriptEnableRectRect(values[0], values[1], values[2], values[3], values[4]);
	case kFunctionWinPtInRect:
		return scriptPtInRect(values[0], values[1], values[2]);
	case kFunctionWinPtInRectRect:
		return scriptPtInRectRect(values[0], values[1], values[2], values[3], values[4], values[5]);
	case kFunctionWinSystemBeep:
		return scriptSystemBeep(values[0]);
	case kFunctionWinCtrlMouse:
		return scriptCtrlMouse(values[0]);
	case kFunctionWinCtrlBrowse:
		return scriptCtrlBrowse(values[0], values[1]);
	case kFunctionWinCtrlKeyboard:
		return scriptCtrlKeyboard(values[0], values[1]);
	}

	warning("Barny7thPlugin::callFunction(): the function '%s' is not implemented", functionName(function));
	return 0;
}

bool Barny7thPlugin::initPluginContext() {
	_context->ready = false;
	_context->paletteDevice = _host->isPaletteDevice();

	return pluginSubsystemsInit();
}

void Barny7thPlugin::freePluginContext() {
	if (!_context)
		return;

	if (_context->ready)
		pluginSubsystemsFree();

	delete _context;
	_context = nullptr;
}

bool Barny7thPlugin::pluginSubsystemsInit() {
	if (_context->ready)
		return true;

	_context->ready = gridListInit() && randomListInit() && windowSystemInit();

	_host->windowAddDoubleClickStyle();

	return _context->ready;
}

void Barny7thPlugin::pluginSubsystemsFree() {
	if (!_context->ready)
		return;

	gridListFree();
	randomListFree();
	windowSystemFree();

	_context->ready = false;
}

bool Barny7thPlugin::gridListInit() {
	_context->grids.clear();

	return true;
}

void Barny7thPlugin::gridListFree() {
	_context->grids.clear();
}

bool Barny7thPlugin::randomListInit() {
	_context->randomLists.clear();

	return true;
}

void Barny7thPlugin::randomListFree() {
	_context->randomLists.clear();
}

bool Barny7thPlugin::windowSystemInit() {
	_context->rootWindow = BarnyWindow();
	_context->rootWindow.handle = ++_lastHandle;
	_context->rootWindow.state = kBarnyWindowEnabled | kBarnyWindowVisible | kBarnyWindowEffectivelyEnabled | kBarnyWindowEffectivelyVisible;
	_context->rootWindow.procedure = kBarnyProcedureRoot;
	_context->rootWindow.hasChildList = true;
	_context->browseWindow = nullptr;
	_context->focusWindow = &_context->rootWindow;
	_context->activeWindow = &_context->rootWindow;
	_context->captureWindow = nullptr;
	_context->browseSprite = 0;
	_context->carry = BarnyCarry();
	_context->pressedRect = 0;

	return cursorStackInit() && hotRectListInit();
}

void Barny7thPlugin::windowSystemFree() {
	_context->rootWindow.children.clear();
	_context->rootWindow.hasChildList = false;

	for (uint32 i = 0; i < _context->windows.size(); i++)
		delete _context->windows[i];

	_context->windows.clear();
	cursorStackFree();
	hotRectListFree();

	_context->browseWindow = nullptr;
	_context->focusWindow = nullptr;
	_context->activeWindow = nullptr;
	_context->captureWindow = nullptr;
	_context->browseSprite = 0;
	_context->carry = BarnyCarry();
	_context->cursorVisible = 0;
	_context->cursorEntry = nullptr;
	_context->hotRect = 0;
	_context->pressedRect = 0;
}

bool Barny7thPlugin::cursorStackInit() {
	BarnyCursorEntry entry;
	entry.cursors[0] = kBarnyCursorShapeArrow;
	entry.cursors[1] = kBarnyCursorShapeArrow;

	_context->cursorStack.clear();
	_context->cursorStack.push_front(entry);
	_context->cursorEntry = &_context->cursorStack.front();
	_context->cursorVisible = 1;

	return true;
}

void Barny7thPlugin::cursorStackFree() {
	_context->cursorStack.clear();
}

bool Barny7thPlugin::hotRectListInit() {
	_context->hotRects.clear();
	_context->hotRect = 0;

	return true;
}

void Barny7thPlugin::hotRectListFree() {
	_context->hotRects.clear();
}

} // End of namespace Topgun
