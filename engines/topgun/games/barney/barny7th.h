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

#ifndef TOPGUN_GAMES_BARNEY_BARNY7TH_H
#define TOPGUN_GAMES_BARNEY_BARNY7TH_H

#include "common/array.h"
#include "common/list.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kBarny7thFunctionCount = 68,
	kBarny7thMaxArguments = 10,
	kBarny7thMaxListEntries = 0x1000000,
	kBarny7thMaxDibSize = 0x7FFF,
	kBarny7thDibColorCount = 257,
	kBarny7thButtonCelCount = 5,
	kBarny7thSpriteResourceType = 20,
	kBarny7thFrontLevel = 0x8000,
	kBarny7thNoReportedState = 0xFFFF,
	kBarny7thVariableMouseX = 5005,
	kBarny7thVariableMouseY = 5006
};

enum BarnyWindowType {
	kBarnyControlStatic = 0,
	kBarnyControlPushButton = 1,
	kBarnyControlDefaultPushButton = 2,
	kBarnyControlCheckBox = 3,
	kBarnyControlRadioButton = 4,
	kBarnyControlAutoRadioButton = 5,
	kBarnyWindowDialog = 6,
	kBarnyWindowMenu = 7,
	kBarnyControlStateButton = 8
};

enum BarnyWindowFlag : uint32 {
	kBarnyFlagModal = 0x1,
	kBarnyFlagTabStop = 0x2,
	kBarnyFlagGroupStart = 0x4,
	kBarnyFlagControl = 0x8,
	kBarnyFlagNoHotCursor = 0x10,
	kBarnyFlagReportsState = 0x20,
	kBarnyFlagSendsHover = 0x100,
	kBarnyFlagNotifiesHover = 0x200,
	kBarnyFlagHidden = 0x400,
	kBarnyFlagDisabled = 0x800,
	kBarnyFlagCopySprite = 0x1000,
	kBarnyFlagDeleteSprite = 0x2000,
	kBarnyFlagKeepSprite = 0x4000,
	kBarnyFlagSpriteMask = 0x7000,
	kBarnyFlagStatic = 0x40000000,
	kBarnyFlagRedrawing = 0x80000000
};

enum BarnyWindowState {
	kBarnyWindowEnabled = 0x1,
	kBarnyWindowVisible = 0x2,
	kBarnyWindowChecked = 0x4,
	kBarnyWindowEffectivelyEnabled = 0x100,
	kBarnyWindowEffectivelyVisible = 0x200,
	kBarnyWindowCreating = 0x1000,
	kBarnyWindowDestroyRequested = 0x2000
};

enum BarnyInheritedFlag {
	kBarnyInheritedTreeTab = 0x1,
	kBarnyInheritedHoverFocus = 0x2
};

enum BarnyWindowProcedure {
	kBarnyProcedureNone,
	kBarnyProcedureRoot,
	kBarnyProcedureStatic,
	kBarnyProcedureButton,
	kBarnyProcedureDialog,
	kBarnyProcedureMenu
};

enum BarnyMessage {
	kBarnyMessageCreate = 0x8000,
	kBarnyMessageDestroy = 0x8001,
	kBarnyMessagePaint = 0x8002,
	kBarnyMessageCheck = 0x8003,
	kBarnyMessageMouseDown = 0x8004,
	kBarnyMessageMouseUp = 0x8005,
	kBarnyMessageMouseMove = 0x8006,
	kBarnyMessageHover = 0x8007,
	kBarnyMessageSetFocus = 0x8008,
	kBarnyMessageKillFocus = 0x8009,
	kBarnyMessageActivate = 0x800A,
	kBarnyMessageKeyDown = 0x800C,
	kBarnyMessageKeyUp = 0x800D,
	kBarnyMessageSetCheck = 0x800E,
	kBarnyMessageWantsHotCursor = 0x800F,
	kBarnyMessageMnemonic = 0x8010,
	kBarnyMessageDescendantDestroyed = 0x8011
};

enum BarnyNotification {
	kBarnyNotifyClick = 0x100,
	kBarnyNotifyButtonState = 0x101,
	kBarnyNotifyFirstCommand = 0x100,
	kBarnyNotifyLastCommand = 0x1FF,
	kBarnyNotifyActivate = 0x1000,
	kBarnyNotifyShow = 0x1001,
	kBarnyNotifyDestroy = 0x1002,
	kBarnyNotifySetFocus = 0x1003,
	kBarnyNotifyKillFocus = 0x1004,
	kBarnyNotifyHover = 0x1005,
	kBarnyNotifyDialogInit = 0x2000,
	kBarnyNotifyDialogReady = 0x2001,
	kBarnyNotifyDialogKey = 0x2002,
	kBarnyNotifyDialogRelease = 0x2003,
	kBarnyNotifyMenuInit = 0x2100,
	kBarnyNotifyMenuShow = 0x2101,
	kBarnyNotifyCarryDrop = 0x2200,
	kBarnyNotifyCarryMove = 0x2201,
	kBarnyNotifyCarryCancel = 0x2202,
	kBarnyNotifyRectBrowse = 0x2300,
	kBarnyNotifyRectClick = 0x2301
};

enum BarnyKey {
	kBarnyKeyTab = 0x09,
	kBarnyKeyReturn = 0x0D,
	kBarnyKeyShift = 0x10,
	kBarnyKeyEscape = 0x1B,
	kBarnyKeySpace = 0x20,
	kBarnyKeyArrowLeft = 0x25,
	kBarnyKeyArrowUp = 0x26,
	kBarnyKeyArrowRight = 0x27,
	kBarnyKeyArrowDown = 0x28
};

enum BarnyMouseEvent {
	kBarnyMouseEventDown = 1,
	kBarnyMouseEventUp = 2,
	kBarnyMouseEventMove = 4
};

enum BarnyCursorShape {
	kBarnyCursorShapeArrow = 1,
	kBarnyCursorShapeHidden = 4,
	kBarnyCursorShapeSprite = 9
};

enum BarnyHotRectFlag {
	kBarnyHotRectStaysOverSprites = 0x1
};

enum BarnyGridNeighbor {
	kBarnyGridUp = 0x1,
	kBarnyGridUpRight = 0x2,
	kBarnyGridRight = 0x4,
	kBarnyGridDownRight = 0x8,
	kBarnyGridDown = 0x10,
	kBarnyGridDownLeft = 0x20,
	kBarnyGridLeft = 0x40,
	kBarnyGridUpLeft = 0x80
};

enum BarnyFloodFillType {
	kBarnyFloodFillBorder = 0,
	kBarnyFloodFillSurface = 1
};

enum BarnyFloodFillArea {
	kBarnyFloodFillOutside = 0,
	kBarnyFloodFillInside = 1,
	kBarnyFloodFillDone = 2
};

struct BarnyGrid {
	int32 handle = 0;
	uint32 rows = 0;
	uint32 columns = 0;
	Common::Array<int32> entries;
};

struct BarnyRandomList {
	int32 handle = 0;
	uint32 position = 0;
	Common::Array<uint32> values;
};

struct BarnyBitmapDib {
	int32 width = 0;
	int32 height = 0;
	byte *bits = nullptr;
	Common::Array<byte> pixels;
	byte colors[kBarny7thDibColorCount * 3] = {};
};

struct BarnyCursorEntry {
	int32 sprite = 0;
	int32 cursors[2] = {};
	bool isQueue[2] = {};
	int32 hotFlag = 0;
};

struct BarnyCarry {
	int32 data = 0;
	uint32 flags = 0;
	int32 sprite = 0;
	int32 queue = 0;
	int32 hotQueue = 0;
	int32 currentQueue = 0;
	int32 script = 0;
	bool active = false;
	int32 target = 0;
	int32 offsetX = 0;
	int32 offsetY = 0;
};

struct BarnyHotRect {
	int32 handle = 0;
	int32 script = 0;
	int32 enableCounter = 0;
	uint32 flags = 0;
	int32 id = 0;
	int32 priority = 0;
	Common::Rect32 bounds;
};

struct BarnyWindow {
	int32 handle = 0;
	uint32 type = 0;
	uint32 flags = 0;
	int32 id = 0;
	int32 sprite = 0;
	uint32 state = 0;
	int32 script = 0;
	int32 level = 0;
	uint32 inheritedFlags = 0;
	Common::Point32 position;
	BarnyWindowProcedure procedure = kBarnyProcedureNone;
	BarnyWindow *parent = nullptr;
	bool hasChildList = false;
	Common::Array<BarnyWindow *> children;
	Common::Array<int32> extraValues;
	bool destroyed = false;

	// Static controls and buttons
	int32 mnemonic = 0;
	int32 cels[kBarny7thButtonCelCount] = {};
	int32 hovered = 0;
	int32 keyPressed = 0;
	int32 clicking = 0;
	uint32 reportedState = 0;

	// Dialogs
	int32 savedFocus = 0;

	// Menus
	int32 menuOwner = 0;
	int32 painting = 0;
};

struct Barny7thContext {
	virtual ~Barny7thContext() {
		for (uint32 i = 0; i < windows.size(); i++)
			delete windows[i];
	}

	bool ready = false;
	bool paletteDevice = false;

	Common::List<BarnyGrid> grids;
	Common::List<BarnyRandomList> randomLists;

	BarnyWindow rootWindow;
	Common::Array<BarnyWindow *> windows;
	BarnyWindow *browseWindow = nullptr;
	BarnyWindow *focusWindow = nullptr;
	BarnyWindow *activeWindow = nullptr;
	BarnyWindow *captureWindow = nullptr;
	int32 browseSprite = 0;
	BarnyCarry carry;

	int32 cursorVisible = 0;
	BarnyCursorEntry *cursorEntry = nullptr;
	Common::List<BarnyCursorEntry> cursorStack;

	Common::List<BarnyHotRect> hotRects;
	int32 hotRect = 0;
	int32 pressedRect = 0;
};

class Barny7thPlugin : public Plugin32 {
public:
	Barny7thPlugin(PluginServices32 *host);
	~Barny7thPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;

protected:
	PluginServices32 *_host;
	Barny7thContext *_context = nullptr;
	Common::Array<Barny7thContext *> _retiredContexts;
	int32 _lastHandle = 0;
	uint32 _callDepth = 0;

	// Function table
	virtual int functionCount() const;
	virtual const char *functionName(int function) const;
	virtual uint32 expectedArgumentCount(int function) const;
	virtual int32 runFunction(int function, const int32 *values);

	// Lifecycle
	virtual Barny7thContext *createContext();
	void retirePluginContext();
	void deleteRetiredContexts();
	virtual bool initPluginContext();
	void freePluginContext();
	bool pluginSubsystemsInit();
	void pluginSubsystemsFree();

	// Fills
	int32 fillRectRgb(int32 bitmap, int32 left, int32 top, int32 right, int32 bottom, int32 red, int32 green, int32 blue);
	int32 fillRectBitmap(int32 bitmap, int32 left, int32 top, int32 right, int32 bottom, uint32 color, bool paletteIndex);
	int32 fillRectPalIndex(int32 bitmap, int32 left, int32 top, int32 right, int32 bottom, uint32 color);
	int32 floodFillRgb(int32 bitmap, int32 x, int32 y, uint32 type, int32 boundaryRed, int32 boundaryGreen, int32 boundaryBlue,
			int32 red, int32 green, int32 blue);
	int32 floodFillBitmap(int32 bitmap, int32 x, int32 y, uint32 boundary, uint32 color, uint32 type, bool paletteIndex);
	int32 floodFillPalIndex(int32 bitmap, int32 x, int32 y, uint32 type, uint32 boundary, uint32 color);

	// Bitmaps
	bool bitmapDibOpen(int32 bitmap, BarnyBitmapDib &dib);
	void bitmapDibCreateInfo(const byte *bitmap, BarnyBitmapDib &dib);
	void bitmapDibClose(const BarnyBitmapDib &dib);
	uint32 dibColor(const BarnyBitmapDib &dib, uint32 index) const;
	byte dibNearestColor(const BarnyBitmapDib &dib, uint32 color) const;

	// Grids
	bool gridListInit();
	void gridListFree();
	int32 gridCreate(int32 rows, int32 columns);
	int32 gridClear(int32 handle);
	int32 gridDelete(int32 handle);
	int32 gridSetEntry(int32 handle, uint32 row, uint32 column, int32 value);
	int32 gridGetEntry(int32 handle, uint32 row, uint32 column);
	int32 gridEnumerate(int32 handle, int32 script);
	int32 gridSurrounding(int32 handle, uint32 row, uint32 column);
	BarnyGrid *findGrid(int32 handle);
	int32 readGridEntry(const BarnyGrid &grid, uint32 index) const;

	// Random lists
	bool randomListInit();
	void randomListFree();
	int32 randomCreate(uint32 count);
	void randomShuffle(BarnyRandomList &list);
	int32 randomCreateRange(uint32 low, uint32 high);
	int32 randomDelete(int32 handle);
	int32 randomGetIndex(int32 handle);
	int32 randomPutIndex(int32 handle, uint32 value);
	int32 randomReset(int32 handle);
	BarnyRandomList *findRandomList(int32 handle);

	// Window system
	virtual bool windowSystemInit();
	virtual void windowSystemFree();
	BarnyWindow *windowCreate(BarnyWindow *parent, int32 sprite, uint32 type, uint32 flags, int32 id, int32 script, int32 level,
			uint32 extraCount, BarnyWindowProcedure procedure);
	void windowRemove(BarnyWindow *window);
	int32 windowDestroy(BarnyWindow *window);
	int32 rootWndProc(uint32 message, int32 first, int32 second);
	void windowSetCapture(BarnyWindow *window, bool capture);
	int32 windowEnable(BarnyWindow *window, int32 enable);
	void windowEnableTree(BarnyWindow *window, int32 enable);
	int32 windowShow(BarnyWindow *window, int32 show);
	void windowShowTree(BarnyWindow *window, int32 show);
	int32 windowRedrawTree(BarnyWindow *window, int32 recurse);
	void windowRepaint(BarnyWindow *window, int32 argument);
	void windowPauseTree(BarnyWindow *window, int32 pause);
	int32 windowMove(BarnyWindow *window, int32 x, int32 y, int32 relative);
	int32 windowSetSpriteId(BarnyWindow *window, int32 sprite, uint32 flags);
	void windowReleaseState(BarnyWindow *window);
	bool windowActivateNext(BarnyWindow *window);
	virtual bool windowActivate(BarnyWindow *window, bool moveFocus);
	BarnyWindow *windowMoveFocus(BarnyWindow *window);
	BarnyWindow *windowSetFocus(BarnyWindow *window);
	BarnyWindow *windowGetFocus() const;
	BarnyWindow *windowGetParentOf(const BarnyWindow *window) const;
	bool windowIsDescendant(const BarnyWindow *ancestor, const BarnyWindow *window) const;
	BarnyWindow *windowFindChildById(BarnyWindow *window, int32 id);
	BarnyWindow *windowFindBySprite(BarnyWindow *window, int32 sprite);
	BarnyWindow *windowFindByMnemonic(BarnyWindow *window, int32 key);
	int32 windowGetExtraValue(const BarnyWindow *window, uint32 index) const;
	int32 windowSetExtraValue(BarnyWindow *window, uint32 index, int32 value);
	uint16 windowResolveSprite(int32 sprite);
	int32 windowNotifyScript(BarnyWindow *window, int32 code, int32 id, int32 first, int32 second);
	int32 windowSendMessage(BarnyWindow *window, uint32 message, int32 first, int32 second);
	void windowSendToAncestors(BarnyWindow *window, uint32 message, int32 argument);
	int32 windowNotifyParent(BarnyWindow *window, uint32 message, int32 argument);
	int32 windowForwardToParent(BarnyWindow *window, uint32 message, int32 first, int32 second);
	void cursorWarpToWindow(BarnyWindow *window);
	void cursorRepost();

	// Window lists
	BarnyWindow *listHead(const Common::Array<BarnyWindow *> &list) const;
	BarnyWindow *listTail(const Common::Array<BarnyWindow *> &list) const;
	BarnyWindow *listNext(const Common::Array<BarnyWindow *> &list, BarnyWindow *window) const;
	BarnyWindow *listPrevious(const Common::Array<BarnyWindow *> &list, BarnyWindow *window) const;
	BarnyWindow *listNextCircular(const Common::Array<BarnyWindow *> &list, BarnyWindow *window) const;
	BarnyWindow *listPreviousCircular(const Common::Array<BarnyWindow *> &list, BarnyWindow *window) const;

	// Window handles
	BarnyWindow *findWindow(int32 handle) const;
	BarnyWindow *scriptWindow(int32 handle, const char *caller) const;
	BarnyWindow *scriptWindowOrRoot(int32 handle, const char *caller) const;
	int32 windowHandle(const BarnyWindow *window) const;
	bool isWindowLost(const BarnyWindow *window, const char *caller) const;
	bool isContextLost(const Barny7thContext *context, const char *caller) const;

	// Window functions
	int32 scriptCheckButton(int32 window, int32 value);
	int32 scriptDestroy(int32 window);
	int32 scriptDestroyChildren(int32 window);
	int32 scriptEnable(int32 window, int32 enable);
	int32 scriptGetBrowse();
	int32 scriptGetExtra(int32 window, uint32 index);
	int32 scriptGetFocus();
	int32 scriptGetId(int32 window);
	int32 scriptGetParent(int32 window);
	int32 scriptGetSprite(int32 window);
	int32 scriptPause(int32 window, int32 pause);
	int32 scriptSetExtra(int32 window, uint32 index, int32 value);
	int32 scriptSetFocus(int32 window);
	int32 scriptSetPos(int32 window, int32 x, int32 y, int32 relative);
	int32 scriptSetSprite(int32 window, int32 sprite, uint32 flags);
	int32 scriptShow(int32 window, int32 show);
	int32 scriptSystemBeep(uint32 type);
	int32 scriptRedraw(int32 window, int32 recurse);
	virtual int32 scriptUpdateBrowse();

	// Controls
	int32 scriptCreateControl(int32 parent, int32 sprite, uint32 type, uint32 flags, int32 id, int32 mnemonic, uint32 extraCount);
	int32 staticWndProc(BarnyWindow *window, uint32 message, int32 argument);
	int32 staticInit(BarnyWindow *window);
	void staticDraw(BarnyWindow *window);
	int32 buttonWndProc(BarnyWindow *window, uint32 message, int32 argument);
	void buttonDraw(BarnyWindow *window);
	void buttonNotifyState(BarnyWindow *window, uint32 state);
	void buttonApplyClick(BarnyWindow *window, bool notify);
	int32 buttonInitCels(BarnyWindow *window);
	void buttonMouseDown(BarnyWindow *window);
	void buttonMouseUp(BarnyWindow *window);
	int32 buttonKeyDown(BarnyWindow *window, int32 key);
	void buttonKeyUp(BarnyWindow *window, int32 key);
	void buttonMouseMove(BarnyWindow *window);

	// Dialogs
	int32 scriptCreateDlg(int32 parent, int32 sprite, uint32 flags, int32 id, int32 script, int32 level, uint32 extraCount, int32 argument);
	int32 scriptDestroyDlg(int32 dialog);
	int32 scriptCheckDlgButton(int32 dialog, int32 id, int32 value);
	int32 scriptCheckRadioButton(int32 dialog, int32 first, int32 last, int32 checked);
	int32 scriptEnableDlgControl(int32 dialog, int32 id, int32 enable);
	int32 scriptGetDlgItem(int32 dialog, int32 id);
	int32 scriptGetDlgGroupItem(int32 dialog, int32 item, int32 previous);
	BarnyWindow *groupNextItem(const Common::Array<BarnyWindow *> &list, BarnyWindow *item) const;
	BarnyWindow *groupPreviousItem(const Common::Array<BarnyWindow *> &list, BarnyWindow *item) const;
	int32 groupNextVisibleItem(int32 dialog, int32 item, int32 previous);
	int32 scriptGetDlgTabItem(int32 dialog, int32 item, int32 previous);
	BarnyWindow *dialogNextTreeItem(BarnyWindow *parent, BarnyWindow *item);
	BarnyWindow *dialogPreviousTreeItem(BarnyWindow *parent, BarnyWindow *item);
	int32 scriptGetDlgNext(int32 dialog, int32 item, int32 previous);
	int32 scriptIsDlgButtonChecked(int32 dialog, int32 id);
	int32 scriptIsDlgButtonEnabled(int32 dialog, int32 id);
	int32 scriptSetDlgCursorPos(int32 dialog, int32 id);
	BarnyWindow *dialogFirstFocusItem(BarnyWindow *window);
	int32 dialogWndProc(BarnyWindow *window, uint32 message, int32 first, int32 second);
	void dialogDraw(BarnyWindow *window);
	void dialogMouseDown(BarnyWindow *window);
	void dialogMouseUp(BarnyWindow *window);
	int32 dialogKeyDown(BarnyWindow *window, uint32 key, int32 source);
	void dialogSaveFocus(BarnyWindow *window);
	bool dialogRestoreFocus(BarnyWindow *window);

	// Menus
	int32 scriptCreateMenu(int32 owner, int32 sprite, uint32 flags, int32 id, int32 script, int32 level);
	int32 menuWndProc(BarnyWindow *window, uint32 message, int32 first, int32 second);
	void menuClose(BarnyWindow *window);
	int32 menuKeyDown(BarnyWindow *window, int32 key, int32 source);
	void menuDraw(BarnyWindow *window);

	// Input
	virtual int32 scriptCtrlMouse(int32 event);
	bool windowMouseDown();
	virtual int32 scriptCtrlBrowse(int32 sprite, int32 entering);
	bool windowBrowse(BarnyWindow *window, int32 entering);
	virtual int32 scriptCtrlKeyboard(int32 down, int32 key);

	// Cursors
	bool cursorStackInit();
	void cursorStackFree();
	int32 scriptPopCursor();
	void cursorApply(BarnyCursorEntry *entry);
	void cursorFollowMouse(const BarnyCursorEntry *entry);
	int32 scriptPushCursor(int32 sprite, int32 normal, int32 hot);
	void cursorPushEntry(int32 sprite, int32 normal, int32 hot, bool keep);
	int32 scriptSetCursor(int32 sprite, int32 normal, int32 hot);
	int32 scriptSetCursorHot(int32 hot);
	int32 scriptShowCursor(int32 show);
	void cursorOnMouseMessage(uint32 message);
	BarnyCursorEntry *nextCursorEntry(const BarnyCursorEntry *entry);
	void deleteCursorEntry(const BarnyCursorEntry *entry);

	// Carry mode
	int32 scriptCarry(int32 sprite, int32 queue, int32 hotQueue, uint32 flags, int32 data, int32 script);
	void carryUpdateSprite();
	int32 scriptCancelCarry();
	int32 carryNotifyScript(int32 code, int32 target);
	int32 scriptInCarryMode() const;
	int32 carryWndProc(uint32 message, int32 argument);

	// Hot rectangles
	virtual bool hotRectListInit();
	void hotRectListFree();
	virtual int32 scriptCreateRect(int32 left, int32 top, int32 right, int32 bottom, uint32 flags, int32 id, int32 script, int32 priority);
	virtual int32 scriptDestroyRect(int32 handle);
	int32 hotRectNotifyScript(const BarnyHotRect &rect, int32 code, int32 first, int32 second);
	int32 scriptDestroyRectRect(int32 left, int32 top, int32 right, int32 bottom);
	BarnyHotRect *hotRectFindByRect(int32 left, int32 top, int32 right, int32 bottom);
	int32 scriptEnableRect(int32 handle, int32 enable);
	int32 scriptEnableRectRect(int32 left, int32 top, int32 right, int32 bottom, int32 enable);
	int32 scriptPtInRect(int32 x, int32 y, int32 handle);
	int32 scriptPtInRectRect(int32 x, int32 y, int32 left, int32 top, int32 right, int32 bottom);
	void hotRectOnBrowse(int32 sprite);
	void hotRectMouseDown();
	void hotRectMouseUp();
	virtual void hotRectTrackMouse();
	BarnyHotRect *findHotRect(int32 handle);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_BARNEY_BARNY7TH_H
