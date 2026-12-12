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

#ifndef TOPGUN_GAMES_MOL_WINDOW7TH_H
#define TOPGUN_GAMES_MOL_WINDOW7TH_H

#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/games/barney/barny7th.h"
#include "topgun/plugin.h"

namespace Topgun {

enum {
	kWindow7thOwnFunctionCount = 8,
	kWindow7thFunctionCount = kBarny7thFunctionCount + kWindow7thOwnFunctionCount
};

enum Window7thFunction {
	kWindow7thFunctionGridCleanUp = kBarny7thFunctionCount,
	kWindow7thFunctionRandomCleanUp,
	kWindow7thFunctionCleanUp,
	kWindow7thFunctionKeyboardEnable,
	kWindow7thFunctionOffsetRect,
	kWindow7thFunctionRectDebugDraw,
	kWindow7thFunctionIsRectEnabled,
	kWindow7thFunctionCtrlSetScrollSize
};

enum Window7thHotRectFlag {
	kWindow7thHotRectScrollRelative = 0x2
};

struct Window7thContext : public Barny7thContext {
	int32 scrollWidth = 0;
	int32 scrollHeight = 0;
	bool keyboardDisabled = false;
	int32 rectDebug = 0;
};

class Window7thPlugin : public Barny7thPlugin {
public:
	Window7thPlugin(PluginServices32 *host);

protected:
	// Function table
	int functionCount() const override;
	const char *functionName(int function) const override;
	uint32 expectedArgumentCount(int function) const override;
	int32 runFunction(int function, const int32 *values) override;

	// Lifecycle
	Barny7thContext *createContext() override;
	bool initPluginContext() override;
	bool windowSystemInit() override;
	void windowSystemFree() override;
	bool hotRectListInit() override;
	Window7thContext *windowContext() const;

	// Clean up
	int32 scriptGridCleanUp();
	int32 scriptRandomCleanUp();
	int32 scriptCleanUp();
	void cursorStackReset();
	void hotRectListReset();

	// Window functions
	int32 scriptKeyboardEnable(int32 enable);
	int32 scriptCtrlSetScrollSize(int32 width, int32 height);
	int32 scriptUpdateBrowse() override;
	bool windowActivate(BarnyWindow *window, bool moveFocus) override;
	int32 resourceLevel(int32 resource);

	// Hot rectangles
	int32 scriptCreateRect(int32 left, int32 top, int32 right, int32 bottom, uint32 flags, int32 id, int32 script, int32 priority) override;
	int32 scriptDestroyRect(int32 handle) override;
	int32 scriptOffsetRect(int32 handle, int32 deltaX, int32 deltaY);
	int32 scriptRectDebugDraw(int32 flag);
	int32 scriptIsRectEnabled(int32 handle);
	BarnyHotRect *hotRectFromPoint(int32 x, int32 y);
	void hotRectScrolledBounds(Common::Rect32 &destination, const Common::Rect32 &source);
	void hotRectTrackMouse() override;

	// Input
	int32 scriptCtrlMouse(int32 event) override;
	int32 scriptCtrlBrowse(int32 sprite, int32 entering) override;
	int32 scriptCtrlKeyboard(int32 down, int32 key) override;
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_WINDOW7TH_H
