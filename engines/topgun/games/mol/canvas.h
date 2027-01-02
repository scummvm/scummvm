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
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/libraries/sprite/sprite_v1_2.h"
#include "topgun/plugin.h"

namespace Topgun {

enum CanvasFunction {
	kCanvasFunctionNewCanvas,
	kCanvasFunctionFreeCanvas,
	kCanvasFunctionAttachSprite,
	kCanvasFunctionCreateView,
	kCanvasFunctionEnableClipping,
	kCanvasFunctionEnablePanning,
	kCanvasFunctionEnableScrollDC,
	kCanvasFunctionGetBounds,
	kCanvasFunctionGetDimensions,
	kCanvasFunctionGetFocus,
	kCanvasFunctionGetSprite,
	kCanvasFunctionGetViewDimensions,
	kCanvasFunctionGetViewPos,
	kCanvasFunctionGetViewBounds,
	kCanvasFunctionOffsetViewPos,
	kCanvasFunctionPaint,
	kCanvasFunctionScroll,
	kCanvasFunctionScrollFrameRate,
	kCanvasFunctionSetFocus,
	kCanvasFunctionSetViewPos,
	kCanvasFunctionShow,
	kCanvasFunctionBeginPan,
	kCanvasFunctionGetPan,
	kCanvasFunctionEndPan,
	kCanvasFunctionCount
};

enum {
	kCanvasNoCanvas = -1,
	kCanvasMaxPieces = 4,
	kCanvasMaxArguments = 5,
	kCanvasSpriteResourceType = 20,
	kCanvasDibWidthOffset = 4,
	kCanvasDibHeightOffset = 0x0C,
	kCanvasDibFlagsOffset = 0x10,
	kCanvasDibCompressedFlag = 0x80,
	kCanvasPictureCell = 0,
	kCanvasViewCell = 1,
	kCanvasPickModeHidden = 2,
	kCanvasMinPanFrames = 3,
	kCanvasMaxPanFrames = 500
};

struct CanvasRecord {
	uint16 sprite = 0;
	byte *pictureDib = nullptr;
	byte *viewDib = nullptr;
	int32 scrollDevice = 0;
	int32 shown = 0;
	int32 wrapX = 0;
	int32 wrapY = 0;
	int32 viewX = 0;
	int32 viewY = 0;
	int32 pictureWidth = 0;
	int32 pictureHeight = 0;
	int32 centerX = 0;
	int32 centerY = 0;
	int32 viewWidth = 0;
	int32 viewHeight = 0;
	int32 halfViewWidth = 0;
	int32 halfViewHeight = 0;
	int32 index = kCanvasNoCanvas;
	int32 pieceCount = 0;
	Common::Rect32 pictureBounds;
	Common::Rect32 viewBounds;
	Common::Rect32 scrollBounds;
	Common::Rect32 sourcePieces[kCanvasMaxPieces];
	Common::Rect32 destinationPieces[kCanvasMaxPieces];
};

struct CanvasSpriteData {
	bool used = false;
	int32 canvas = kCanvasNoCanvas;
	uint16 sprite = 0;
	int32 x = 0;
	int32 y = 0;
};

struct CanvasPan {
	bool used = false;
	Common::Array<int32> frames;
};

struct CanvasContext {
	Common::Array<CanvasRecord> canvases;
	Common::Array<CanvasSpriteData> spriteData;
	Common::Array<CanvasPan> pans;
	int32 focus = kCanvasNoCanvas;
};

class CanvasPlugin : public Plugin32, public SpriteBoundsProcedure {
public:
	CanvasPlugin(PluginServices32 *host);
	~CanvasPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;
	void sceneEvent(uint16 mode, const char *name) override;
	void resourceLoaded(int32 id, int32 type) override;
	void resourceUnloading(int32 id, int32 type) override;
	void spriteBoundsProc(uint16 sprite, Common::Rect32 &bounds) override;

private:
	PluginServices32 *_host;
	CanvasContext *_context = nullptr;

	// Lifecycle
	bool initContext();
	void freeContext();
	bool registerLibraryHooks();
	void resetLibraryHooks();

	// Sprite user data
	int32 createSpriteUserData(int32 canvas, uint16 sprite);
	void freeSpriteUserData(int32 data);
	CanvasSpriteData *spriteDataFromHandle(int32 data);

	// View
	void computeViewPieces(CanvasRecord &canvas);
	void composeView(CanvasRecord &canvas);
	bool scrollCanvas(CanvasRecord &canvas, int32 deltaX, int32 deltaY, bool paint);
	bool clampScrollStep(CanvasRecord &canvas, int32 &deltaX, int32 &deltaY, int32 &x, int32 &y);

	// Exports
	int32 scriptNewCanvas(int32 bitmap, int32 x, int32 y, int32 level);
	int32 scriptFreeCanvas(int32 index);
	int32 scriptCanvasAttachSprite(int32 index, int32 resource, int32 attach);
	int32 scriptCanvasCreateView(int32 index, int32 width, int32 height, int32 x, int32 y);
	int32 scriptCanvasEnableClipping(int32 index, int32 enable);
	int32 scriptCanvasEnablePanning(int32 index, int32 wrapX, int32 wrapY);
	int32 scriptCanvasEnableScrollDC(int32 index, int32 enable);
	int32 scriptCanvasGetBounds(int32 index, int32 left, int32 top, int32 right, int32 bottom);
	int32 scriptCanvasGetDimensions(int32 index, int32 width, int32 height);
	int32 scriptCanvasGetFocus();
	int32 scriptCanvasGetSprite(int32 index);
	int32 scriptCanvasGetViewDimensions(int32 index, int32 width, int32 height);
	int32 scriptCanvasGetViewPos(int32 index, int32 x, int32 y);
	int32 scriptCanvasGetViewBounds(int32 index, int32 left, int32 top, int32 right, int32 bottom);
	int32 scriptCanvasOffsetViewPos(int32 index, int32 deltaX, int32 deltaY);
	int32 scriptCanvasPaint(int32 index);
	int32 scriptCanvasScroll(int32 index, int32 deltaX, int32 deltaY);
	int32 scriptCanvasScrollFrameRate(int32 index, int32 deltaX, int32 deltaY, int32 milliseconds);
	int32 scriptCanvasSetFocus(int32 index);
	int32 scriptCanvasSetViewPos(int32 index, int32 x, int32 y);
	int32 scriptCanvasShow(int32 index, int32 show);
	int32 scriptCanvasBeginPan(int32 from, int32 to, int32 accelerationFrames, int32 decelerationFrames, int32 frames);
	int32 scriptCanvasGetPan(int32 pan, int32 frame);
	int32 scriptCanvasEndPan(int32 pan);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_CANVAS_H
