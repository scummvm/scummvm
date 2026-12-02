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

#ifndef TOPGUN_GAMES_MOL_CANVAS_H
#define TOPGUN_GAMES_MOL_CANVAS_H

#include "common/array.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"

namespace Topgun {

enum {
	kCanvasFunctionCount = 24,
	kCanvasFunctionFreeCanvas = 1,
	kCanvasNoCanvas = -1
};

struct CanvasRecord {
	int32 index = kCanvasNoCanvas;
};

struct CanvasContext {
	Common::Array<CanvasRecord> canvases;
	int32 focus = kCanvasNoCanvas;
};

class CanvasPlugin : public Plugin32 {
public:
	CanvasPlugin(PluginServices32 *host);
	~CanvasPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;
	void sceneEvent(uint16 mode, const char *name) override;

private:
	PluginServices32 *_host;
	CanvasContext *_context = nullptr;

	// Lifecycle
	bool initContext();
	void freeContext();
	bool registerLibraryHooks();
	void resetLibraryHooks();
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_CANVAS_H
