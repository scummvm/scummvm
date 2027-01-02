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

#ifndef TOPGUN_LIBRARIES_SPRITE_SPRITE_V1_2_4_H
#define TOPGUN_LIBRARIES_SPRITE_SPRITE_V1_2_4_H

#include "topgun/libraries/sprite/sprite_v1_2.h"

// Limits
#define TG_SPR_V1_2_4_NOTIFICATION_RECORD_SIZE 4
#define TG_SPR_V1_2_3_1_MAX_HOST_EVENT_WORDS   4
#define TG_SPR_V1_2_6_MAX_HOST_EVENT_WORDS     6
#define TG_SPR_V1_2_3_1_MAX_HOST_EVENT_COUNT   4
#define TG_SPR_V1_2_3_2_MAX_HOST_EVENT_COUNT   6
// Cel ids that fit in a multi-cel record: (0x0E - 2) / 2
#define TG_SPR_V1_2_3_2_MAX_MULTI_CEL_FRAMES   6

// Bitmap header: bit 7 of the byte at +9 marks a line-RLE bitmap
#define TG_SPR_V1_2_3_1_BITMAP_FLAGS_OFFSET    9
#define TG_SPR_V1_2_3_1_BITMAP_RLE_FLAG        0x80

// Bitmap header: the word at +8 holds the flags, 0x80 marks a line-RLE bitmap and 0x40 a top-down one
#define TG_SPR_V1_2_6_BITMAP_FLAGS_OFFSET      8
#define TG_SPR_V1_2_6_BITMAP_RLE_FLAG          0x80
#define TG_SPR_V1_2_6_BITMAP_TOP_DOWN_FLAG     0x40

// RLE rows: 0 ends the row, 1..0x7F is a run of one byte, 0x80..0xFE a literal of (0xFF - code) bytes,
// 0xFF a literal whose length is in the next byte and whose zero bytes are transparent
#define TG_SPR_V1_2_3_1_RLE_LAST_RUN_CODE      0x7F
#define TG_SPR_V1_2_3_1_RLE_TESTED_LITERAL_CODE 0xFF

#define TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK       0x00FF

// Tile cell bitmaps: bits 4 and 5 of the flags word at +8 mirror and flip the cell
#define TG_SPR_V1_2_12_TILE_MIRROR_FLAG        0x10
#define TG_SPR_V1_2_12_TILE_FLIP_FLAG          0x20
#define TG_SPR_V1_2_12_TILE_STAGGERED_LAYOUT   1

namespace Topgun {

enum SpriteMessage_v1_2_4 {
	kSprV1_2_4MsgPlayRange = 1,
	kSprV1_2_4MsgMultiCel = 2,
	kSprV1_2_4MsgComposite = 4,
	kSprV1_2_4MsgQuadPath = 5,
	kSprV1_2_4MsgFlip = 7,
	kSprV1_2_4MsgHide = 8,
	kSprV1_2_4MsgLinearMove = 9,
	kSprV1_2_4MsgWait = 11,
	kSprV1_2_4MsgSetPosition = 12,
	kSprV1_2_4MsgTimingMode = 13,
	kSprV1_2_4MsgFrameInterval = 14,
	kSprV1_2_4MsgSetRange = 15,
	kSprV1_2_4MsgMoveInterval = 16,
	kSprV1_2_4MsgShowFrame = 17,
	kSprV1_2_4MsgHostEvent = 21
};

// Messages of the games that renumber them: 10 and 14 are new and the following ones move up by one
enum SpriteMessage_v1_2_7 {
	kSprV1_2_7MsgDelayedMove = 10,
	kSprV1_2_7MsgSetActive = 14,
	kSprV1_2_7MsgFrameInterval,
	kSprV1_2_7MsgSetRange,
	kSprV1_2_7MsgMoveInterval,
	kSprV1_2_7MsgShowFrame,
	kSprV1_2_7MsgHostEvent = 22
};

// Messages of the games that mark the start of a queue loop and jump back to it
enum SpriteMessage_v1_2_12 {
	kSprV1_2_12MsgMarkLoopStart = 3,
	kSprV1_2_12MsgLoopJump = 6
};

enum SpriteQueueOpcode_v2_0_6 {
	kSprV2_0_6OpSwapOrder = 24
};

enum SpriteMessage_v2_0_6 {
	kSprV2_0_6MsgSwapOrder = 24
};

enum RleBlitMode_v1_2_4 {
	kSprV1_2_4BlitCopy,
	kSprV1_2_4BlitTransparent,
	kSprV1_2_4BlitMasked
};

enum RleSegment_v2_0_6 {
	kSprV2_0_6SegmentRun,
	kSprV2_0_6SegmentLiteral,
	kSprV2_0_6SegmentCoded
};

struct SpriteInfo_v1_2_4 : public SpriteInfo_v1_2 {
	uint16 rangeStart;
	uint16 rangeEnd;
	uint16 nextFrame;
	uint16 forward;

	SpriteInfo_v1_2_4() : rangeStart(0), rangeEnd(0), nextFrame(0), forward(0) {}
};

class SpriteLibrary_v1_2_4 : public SpriteLibrary_v1_2 {
public:
	SpriteLibrary_v1_2_4(TopgunEngine_v1_2 *engine);
	~SpriteLibrary_v1_2_4() override;

	// Library
	void spriteScreenShake(int32 deltaX, int32 deltaY);
	void spriteScrollScreen(int32 deltaX, int32 deltaY);
	void spriteRubberBand(bool enable, int32 x, int32 y, bool move);
	void spriteSetScrollPos(int32 x, int32 y);
	Common::Point32 spriteGetScrollPos();
	void spriteScroll(int32 deltaX, int32 deltaY, bool useScrollDevice);
	void spriteSetScrollBox(const Common::Rect32 *box);
	Common::Rect32 spriteGetScrollBox();
	void spriteSetScrollable(uint16 sprite, uint16 flag);
	bool spriteIsScrollable(uint16 sprite);
	void spriteScrollOffset(uint16 sprite, int32 deltaX, int32 deltaY);
	void spriteScrollPosition(uint16 sprite, int32 x, int32 y);
	bool spriteSetTileBackground(TileBackground *tile, Common::Rect32 *outClipRect);
	void spriteBoxInBackground(byte *bitmap, uint16 steps, bool insetBoth);
	void spriteBoxOutBackground(byte *bitmap, uint16 steps, bool insetBoth);

	// Sprites
	void spriteHide(uint16 sprite, bool refresh) override;
	void spriteBreakLoops(uint16 sprite, uint16 flag);
	void spriteSetPickMode(uint16 sprite, uint16 wholeBox, uint16 pickInvisible);
	void spritePause(uint16 sprite, uint16 flag);
	void spriteSkipMessage(uint16 sprite, uint16 count);
	int32 spriteGetExtraId(uint16 sprite);
	void spriteSetExtraId(uint16 sprite, int32 extraId);
	int32 spriteGetNumCels(uint16 sprite);
	void spriteSetSpriteClipBox(uint16 sprite, const Common::Rect32 *box);
	void spriteSetColorMap(uint16 sprite, const byte *colorMap);
	void spriteSetSpotColor(byte color);
	void spriteCompToSprite(uint16 sprite, uint16 other);

	// Z order
	void moveSpriteInOrder(uint16 sprite, uint16 other, int32 above);

	// Messages
	bool spritePostMessage(uint16 sprite, uint16 count, const int32 *words);
	bool spriteSendMessage(uint16 sprite, uint16 count, const int32 *words) override;

	// Paths
	Common::Point32 spriteLinePoint(int32 step, int32 total, int32 x0, int32 y0, int32 x1, int32 y1);
	Common::Point32 spriteCurvePoint(int32 step, int32 steps, int32 x0, int32 y0, int32 viaX, int32 viaY, int32 endX, int32 endY);

	// Sprite information
	void spriteGetInfo(uint16 sprite, SpriteInfo_v1_2_4 &info);
	uint16 spriteHitDetect(uint16 spriteA, uint16 spriteB, uint16 allowInvisibleA, uint16 allowInvisibleB, uint16 sameLevelOnly);
	uint16 spriteHitDetectRect(uint16 spriteA, uint16 spriteB, const Common::Rect32 &rect);
	uint16 spriteIsValid(uint16 sprite);

	// Bitmaps
	void spriteDibGetBox(const byte *bitmap, Common::Rect32 &box);
	void spriteDibErase(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY);

protected:
	friend class SpriteLibrary_v1_2;

	struct RleBlitSetup {
		byte *destination;
		int32 destinationStride;
		int32 firstRow;
		int32 firstColumn;

		RleBlitSetup() : destination(nullptr), destinationStride(0), firstRow(0), firstColumn(0) {}
	};

	struct RleRowCursor {
		const byte *pixels;
		uint32 size;
		uint32 position;
		byte count;
		bool literal;
		bool overrun;

		RleRowCursor() : pixels(nullptr), size(0), position(0), count(0), literal(false), overrun(false) {}

		byte peek();
		void loadCode();
		void skip(int32 length);
		void take();
	};

	// Sprite objects
	void pauseResumeSprite(uint16 sprite, bool pause);
	void scrollSprite(uint16 sprite, int32 deltaX, int32 deltaY);

	// Library
	bool clampScrollOffsetToBounds(Common::Point32 &delta, Common::Rect32 &outRect);
	void repaintScrollBoxRevealedColumn(int32 deltaX, Common::Rect32 rect);
	void repaintScrollBoxRevealedRow(int32 deltaY, Common::Rect32 rect);
	void performScrollOperation(byte *surface, int32 deltaX, int32 deltaY, const Common::Rect32 &rect);
	byte *initTileBackgroundLayout(TileBackground *tile);
	void renderTileBackgroundRect(const Common::Rect32 *rect);
	void renderStaggeredTileRows();
	void renderStaggeredTileRow(uint32 cellIndex, int32 column, int32 y, int32 sourceX, int32 sourceY, int32 visibleWidth, int32 height, bool shifted);
	void renderGridTiles();
	void computeWipeStepRect(bool insetBoth, uint16 steps, uint16 step, Common::Rect32 &out);
	void wipeBoxFromCenter(bool insetBoth, uint16 steps);
	void wipeBoxToCenter(bool insetBoth, uint16 steps);
	void drawWipeStepAndRepaint(Common::Rect32 rect);
	void drawWholeWipeRect();
	void drawWipeSideStrips(const Common::Rect32 &outer, const Common::Rect32 &inner);
	void drawWipeTopBottomStrips(const Common::Rect32 &outer, const Common::Rect32 &inner);
	// Queue interpreter
	bool processSpriteQueueCommand(uint16 sprite) override;
	bool processSpriteAnimationStep(uint16 sprite) override;
	bool tickMultiCelRecord(uint16 sprite);
	void tickSwapOrderRecord(uint16 sprite, const byte *command);

	// Z order
	uint16 findSpriteById(int32 id);

	// Compositing
	void compositeSpriteIntoSprite(uint16 sprite, uint16 other);
	void compositeMultipartIntoSprite(uint16 sprite, uint16 other, const Common::Rect32 &rect);

	// Message builders
	bool dispatchSpriteMessage(uint16 mode, uint16 count, const int32 *words, uint16 sprite);
	bool buildMultiCelMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite);
	bool markQueueLoopStart(uint16 mode, uint16 sprite);
	bool buildQueueLoopJumpMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite);
	bool buildCompositeMessage(uint16 mode, uint16 sprite);
	bool buildFlipMessage(uint16 mode, const int32 *params, uint16 sprite);
	bool buildHideMessage(uint16 mode, uint16 sprite);
	bool buildHostEventMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite);
	bool buildWaitMessage(uint16 mode, const int32 *params, uint16 sprite);
	bool buildDelayedMoveMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite);
	bool buildSetActiveMessage(uint16 mode, const int32 *params, uint16 sprite);
	bool buildSetPositionMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite);
	bool buildTimingModeMessage(uint16 mode, const int32 *params, uint16 sprite);
	bool buildSetRangeMessage(uint16 mode, const int32 *params, uint16 sprite);
	bool buildFrameIntervalMessage(uint16 mode, const int32 *params, uint16 sprite);
	bool buildMoveIntervalMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite);
	bool buildShowFrameMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite);
	bool buildSwapOrderMessage(uint16 mode, const int32 *params, uint16 sprite);

	// Hit tests
	uint16 hitTestMultipartDispatch(const SpriteObject_v1_2 *first, const SpriteObject_v1_2 *second);
	uint16 hitTestMultipartPair(const SpriteObject_v1_2 *first, const SpriteObject_v1_2 *second);
	uint16 hitTestMultipartVsSingle(const SpriteObject_v1_2 *single, const SpriteObject_v1_2 *multipart);

	// Blitters
	uint32 rleDataSize(const byte *bitmap) const;
	void decodeRleRow(const byte *bitmap, int32 row, int32 firstColumn, int32 count, byte *values, byte *forced) const;
	bool blitSetupRleSource(byte *destination, const byte *source, int32 &width, int32 &height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, RleBlitSetup &setup);
	void blitOpaqueRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) override;
	void blitTransparentRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) override;
	void blitMaskedRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) override;
	void blitRleRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, RleBlitMode_v1_2_4 mode);
	void blitColorMapTransparentRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, const byte *colorMap);
	void blitColorMapMaskedRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, const byte *colorMap);
	bool skipRleColumns(const byte *pixels, uint32 size, uint32 &position, int32 columns, RleSegment_v2_0_6 &segment, int32 &length) const;
	void loadRleSegment(const byte *pixels, uint32 size, uint32 &position, byte code, RleSegment_v2_0_6 &segment, int32 &length) const;
	void blitCopyRleRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags);
	void blitCodedRleRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, const byte *colorMap, bool masked);
	void blitCodedRawRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, const byte *colorMap, bool masked);
	void blitEraseRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags);
	byte applyPixelCode(byte value, byte under) const;
	void fetchBitmapRow(const byte *bitmap, int32 row, int32 firstColumn, int32 count, byte *values) const;
	uint16 blitPixelOverlapTest(const byte *first, const byte *second, int32 width, int32 height, int32 firstX, int32 firstY, int32 secondX, int32 secondY, uint16 firstFlags, uint16 secondFlags);
	uint16 getBitmapPixel(const byte *bitmap, int32 x, int32 y, uint16 flags) override;

	Common::Rect32 _oldPartBoxes[TG_SPR_V1_2_NUM_SPRITE_PARTS];

	// Colors of the pixel codes
	byte _shadowColorTable[TG_DISPLAY_NUM_PALETTE_ENTRIES];
	byte _hiliteColorTable[TG_DISPLAY_NUM_PALETTE_ENTRIES];
	byte _spotColor = 0;

	// State shared by the tile background renderers
	Common::Rect32 _tileClip;
	byte *_tileSurface = nullptr;
	int32 _tileDestOriginX = 0;
	int32 _tileDestOriginY = 0;
	int32 _tileCountX = 0;
	int32 _tileWidth = 0;
	int32 _tileHalfWidth = 0;

	// State shared by the box wipes
	int32 _wipeExtentX = 0;
	int32 _wipeExtentY = 0;
	byte *_wipeNewBitmap = nullptr;
	bool _wipeDrawFromNew = false;
};

} // End of namespace Topgun

#endif // TOPGUN_LIBRARIES_SPRITE_SPRITE_V1_2_4_H
