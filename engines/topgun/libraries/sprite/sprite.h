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

#ifndef TOPGUN_LIBRARIES_SPRITE_SPRITE_H
#define TOPGUN_LIBRARIES_SPRITE_SPRITE_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/rect.h"
#include "common/scummsys.h"

#include "topgun/display.h"

#define TG_SPR_BITMAP_HEADER_SIZE     16
#define TG_SPR_BITMAP_HEADER_SIZE_V1_1 20
#define TG_SPR_BITMAP_WIDTH_OFFSET    2
#define TG_SPR_BITMAP_PITCH_OFFSET    4
#define TG_SPR_BITMAP_HEIGHT_OFFSET   6
#define TG_SPR_BITMAP_HOT_X_OFFSET    10
#define TG_SPR_BITMAP_HOT_Y_OFFSET    12

// Bitmap header of the 32 bit versions
#define TG_SPR_V2_0_6_BITMAP_HEADER_SIZE   0x24
#define TG_SPR_V2_0_6_BITMAP_WIDTH_OFFSET  4
#define TG_SPR_V2_0_6_BITMAP_PITCH_OFFSET  8
#define TG_SPR_V2_0_6_BITMAP_HEIGHT_OFFSET 0x0C
#define TG_SPR_V2_0_6_BITMAP_FLAGS_OFFSET  0x10
#define TG_SPR_V2_0_6_BITMAP_HOT_X_OFFSET  0x14
#define TG_SPR_V2_0_6_BITMAP_HOT_Y_OFFSET  0x18

#define TG_SPR_COMPOSE_BUFFER_WIDTH   256
#define TG_SPR_COMPOSE_BUFFER_HEIGHT  254
#define TG_SPR_MAX_SPRITES            50
#define TG_SPR_NUM_SPRITE_PARTS       3
#define TG_SPR_NUM_QUEUE_COMMANDS     29
#define TG_SPR_QUEUE_RECORD_COPY_SIZE 18
#define TG_SPR_FRAME_NOTIFICATION     28
#define TG_SPR_TABLE_SIZE             2000
#define TG_SPR_PART_BLOCK_SIZE        10

namespace Topgun {

class TopgunEngine;

struct SpriteInfo {
	const byte *currentCommand;
	byte *frames[3];
	uint16 scriptActive;
	uint16 visible;
	uint16 frameCount;
	int32 id;
	int32 x;
	int32 y;
	Common::Rect32 boundingBox;

	SpriteInfo() : currentCommand(nullptr), scriptActive(0), visible(0), frameCount(0), id(0), x(0), y(0) {
		frames[0] = nullptr;
		frames[1] = nullptr;
		frames[2] = nullptr;
	}
};

class SpriteLibrary {
public:
	SpriteLibrary(TopgunEngine *engine);
	virtual ~SpriteLibrary();

	virtual void spriteAnimate();
	bool spriteAppendBitmap(uint16 sprite, byte *frame);
	bool spriteAppendBitmaps(uint16 sprite, byte **frames, uint16 count);
	void spriteBreakLoops(uint16 sprite);
	bool spriteChangePalette(uint16 first, uint16 count, const byte *entries);
	void spriteClearUpdate(uint16 sprite);
	virtual uint16 spriteCopy(uint16 sprite);
	void spriteCopyRect(Common::Rect32 &rect, const byte *source, byte *destination);
	uint16 spriteCreate(byte *frame);
	virtual byte *spriteDibCreate(int32 width, int32 height, uint16 flags);
	virtual void spriteEmptyQueue(uint16 sprite);
	void spriteEnable(uint16 sprite, uint16 enable);
	void spriteExitLibrary();
	virtual uint16 spriteDestroy(uint16 sprite, bool hideRefresh, bool freeFrames);
	void spriteDestroyAll(bool hideRefresh);
	bool spriteFadePalette(uint16 mult, uint16 divisor, uint16 first, uint16 count);
	void spriteDibFree(byte *bitmap);
	int32 spriteGetId(uint16 sprite);
	uint16 spriteGetNumSprites() const;
	uint16 spriteGetSprite(uint32 index) const;
	void spriteGetInfo(uint16 sprite, SpriteInfo &info);
	void spriteGetPalette(byte *destination, uint16 first, uint16 count);
	virtual void spriteHide(uint16 sprite, bool refresh);
	virtual bool spriteInitLibrary(uint16 mode = 0);
	void spritePaint(uint16 sprite);
	void spritePaintRect(const Common::Rect32 &rect, bool backgroundCoordinates);
	virtual uint16 spritePicked(int32 x, int32 y);
	bool spriteRealizePalette();
	void spriteSetBackground(byte *background, Common::Rect32 *outClipRect);
	void spriteSetBkgTransparent(bool flag);
	void spriteSetCollision(uint16 sprite, uint16 targetId, uint16 notifyValue);
	bool spriteResetComposeBuffer();
	void spriteSetDebugProc(uint32 value);
	void spriteSetId(uint16 sprite, int32 id);
	void spriteSetMessageProc();
	void spriteSetMotion(uint16 sprite, uint32 milliseconds);
	bool spriteSetPalette(const byte *entries);
	void spriteSetPosition(uint16 sprite, int32 x, int32 y);
	bool spriteSetQueue(uint16 sprite, const byte *queue, uint32 size, uint16 tag = 0);
	void spriteSetServiceProc();
	void spriteSetSpeed(uint16 sprite, uint32 milliseconds);
	virtual void spriteSetTopMost(uint16 sprite);
	virtual void spriteShow(uint16 sprite, int32 frame, bool refresh);
	virtual bool spriteSwapOrder(uint16 spriteA, uint16 spriteB, bool onlyIfBAbove, bool refresh);
	virtual void spriteTransfer(uint16 source, uint16 destination);
	void spriteCallback(uint16 sprite, bool notifyOnFrame);

	static bool intersectRects(const Common::Rect32 &first, const Common::Rect32 &second, Common::Rect32 &result);
	static Common::Rect32 unionRects(const Common::Rect32 &first, const Common::Rect32 &second);
	static Common::Rect narrowRect(const Common::Rect32 &rect);
	static Common::Rect32 widenRect(const Common::Rect &rect);

protected:
	struct BlitSetup {
		byte *destination;
		const byte *source;
		uint32 destinationSkip;
		uint32 sourceSkip;

		BlitSetup() : destination(nullptr), source(nullptr), destinationSkip(0), sourceSkip(0) {}
	};

	struct SpritePart {
		byte *frame;
		Common::Rect32 box;

		SpritePart() : frame(nullptr) {}
	};

	struct SpritePartBlock {
		SpritePart parts[TG_SPR_PART_BLOCK_SIZE];
	};
	typedef Common::SharedPtr<SpritePartBlock> SpritePartBlockPtr;

	struct SpriteObject {
		int32 x;
		int32 y;
		Common::Rect32 boundingBox;
		Common::Rect32 previousBox;
		uint32 moveDue;
		uint32 frameDue;
		uint32 moveInterval;
		uint32 frameInterval;
		byte *currentFrame;
		SpritePartBlockPtr parts;
		Common::Array<byte *> frames;
		byte *queueStart;
		byte *queueCurrent;
		byte *queueEnd;
		int32 id;
		uint16 currentFrameIndex;
		uint16 nextFrameIndex;
		uint16 rangeStart;
		uint16 rangeEnd;
		bool visible;
		bool notifyOnFrame;
		bool framePending;
		bool useUnionRefresh;
		bool forward;
		bool previousValid;
		byte timingMode;
		bool inCallback;
		bool loopsDisabled;
		byte scriptActive;
		byte partCount;
		uint16 collisionTarget;
		uint16 collisionValue;
		uint16 queueTag;
		byte *queueCapacityStart;
		uint32 queueCapacity;

		SpriteObject() : x(0), y(0), moveDue(0), frameDue(0), moveInterval(0), frameInterval(0), currentFrame(nullptr),
			queueStart(nullptr), queueCurrent(nullptr), queueEnd(nullptr), id(0), currentFrameIndex(0),
			nextFrameIndex(0), rangeStart(0), rangeEnd(0), visible(false), notifyOnFrame(false),
			framePending(false), useUnionRefresh(false), forward(false), previousValid(false),
			timingMode(0), inCallback(false), loopsDisabled(false), scriptActive(0), partCount(0),
			collisionTarget(0), collisionValue(0), queueTag(0), queueCapacityStart(nullptr), queueCapacity(0) {}

		virtual ~SpriteObject() {}
	};

	typedef Common::HashMap<uint16, SpriteObject *> SpriteMap;

	// Library
	virtual void initQueueRecordSizeTable();
	uint16 bitmapHeaderSize() const;
	void translateRect(Common::Rect32 &rect, int32 deltaX, int32 deltaY) const;

	// Bitmap headers
	int32 bitmapWidth(const byte *bitmap) const;
	int32 bitmapHeight(const byte *bitmap) const;
	int32 bitmapPitch(const byte *bitmap) const;
	int32 bitmapHotX(const byte *bitmap) const;
	int32 bitmapHotY(const byte *bitmap) const;

	// Sprite objects
	uint16 spriteObjectAlloc();
	virtual void freeDistinctCelBitmaps(uint16 sprite);
	void cleanupSpriteData(uint16 sprite);
	void initSpriteFromFirstCel(uint16 sprite);
	bool duplicateSpriteData(const Common::Array<byte *> &frames, Common::Array<byte *> &duplicate);
	int16 findSpriteIndex(uint16 sprite);
	virtual int32 spriteObjectSetCelRange(uint16 sprite, int32 startFrame, int32 first, int32 last);
	virtual SpriteObject *findSprite(uint16 sprite, const char *caller);
	uint16 registerSprite(SpriteObject *object);

	// Animation
	virtual bool processSpriteQueueCommand(uint16 sprite);
	bool processSpriteAnimationStep(uint16 sprite);
	byte *nextQueueRecordWithLoops(uint16 sprite);
	void computeInterpolatedMoveSteps(byte *command);
	void fireSpriteQueueCallbackMsg(uint16 sprite);
	void notifySpriteFrameChange(uint16 sprite);
	bool tickPlayRangeRecord(uint16 sprite);
	bool tickMultiCelRecord(uint16 sprite);
	bool tickQuadPathRecord(uint16 sprite);
	bool tickLinearMoveRecord(uint16 sprite);
	bool tickDelayedMoveRecord(uint16 sprite);
	bool tickWaitRecord(uint16 sprite);
	bool stepQuadPath(uint16 sprite);
	bool stepLinearMove(uint16 sprite);
	Common::Point32 computeQuadCurvePoint(int32 step, int32 steps, int32 x0, int32 y0, int32 viaX, int32 viaY, int32 endX, int32 endY);
	Common::Point32 computeLinePoint(int32 step, int32 total, int32 x0, int32 y0, int32 x1, int32 y1);
	virtual void applyFrameChange(uint16 sprite);
	uint16 tickCursorSprite();

	// Rendering
	virtual bool renderRect(const Common::Rect32 &rect);
	virtual bool repaintUnionOfCurrentAndPreviousRect(uint16 sprite);
	void repaintPreviousRect(uint16 sprite, bool excludeCurrent);
	virtual void renderSpriteToSurface(uint16 sprite);
	void compositeSpritesInRect(const Common::Rect32 &rect);
	void checkCollision(uint16 sprite);
	void recomputeCelBoxArray(uint16 sprite, const byte *command);
	void compositeSpritePartsIntoBuffer(uint16 sprite, uint16 count, const SpritePart *parts, const Common::Rect32 &rect);
	virtual void blitSpriteToScreen(int32 x, int32 y, const byte *bitmap);
	virtual bool ensureComposeBufferSize(int32 width, int32 height);

	// Blitters
	bool blitSetupRaw(byte *destination, const byte *source, int32 &width, int32 &height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, BlitSetup &setup);
	void blitOpaqueRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY);
	void blitTransparentRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY);
	void blitMaskedRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY);
	uint16 getBitmapPixel(const byte *bitmap, int32 x, int32 y);
	void fillBitmapByte(byte *bitmap, uint16 color);

	// Palette
	void scalePaletteEntries(byte *destination, const byte *source, uint16 mult, uint16 divisor, uint16 count);
	virtual bool createIdentityLogicalPalette();
	void buildDibColorTableFromPalette(uint16 first, uint16 end);
	void releasePaletteResources();

	TopgunEngine *_engine;
	bool _initialized = false;
	bool _messageProcSet = false;
	bool _serviceProcSet = false;
	bool _inTick = false;
	bool _bkgTransparent = false;
	uint32 _debugProc = 0;
	byte *_composeBuffer = nullptr;
	uint32 _composeBufferCapacity = 0;
	byte *_backgroundBitmap = nullptr;
	uint16 _topmostSprite = 0;
	uint16 _spriteCount = 0;
	int _tickCursor = 0;
	Common::Rect32 _clipRect;
	// Origin of the background coordinates
	int32 _scrollX = 0;
	int32 _scrollY = 0;
	// Scroll position of the scrollable background
	int32 _scrollPosX = 0;
	int32 _scrollPosY = 0;
	bool _hasLogicalPalette = false;
	uint16 _dibColorUsage = 0;
	byte _paletteCopy[TG_DISPLAY_NUM_PALETTE_ENTRIES][TG_DISPLAY_PALETTE_ENTRY_SIZE];
	byte _colorTable[TG_DISPLAY_NUM_PALETTE_ENTRIES][TG_DISPLAY_PALETTE_ENTRY_SIZE];
	uint16 _queueCommandSizeTable[TG_SPR_NUM_QUEUE_COMMANDS];
	uint16 _spriteTable[TG_SPR_TABLE_SIZE];
	SpriteMap _sprites;
	uint16 _nextSpriteHandle = 1;
};

} // End of namespace Topgun

#endif // TOPGUN_LIBRARIES_SPRITE_SPRITE_H
