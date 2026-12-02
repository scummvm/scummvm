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

#ifndef TOPGUN_LIBRARIES_SPRITE_SPRITE_V1_2_H
#define TOPGUN_LIBRARIES_SPRITE_SPRITE_V1_2_H

#include "topgun/libraries/sprite/sprite.h"

// Limits
#define TG_SPR_V1_2_MAX_SPRITES                100
#define TG_SPR_V1_2_NUM_SPRITE_PARTS           10
#define TG_SPR_V1_2_NUM_QUEUE_OPCODES          22
#define TG_SPR_V1_2_CEL_CACHE_SIZE             30
#define TG_SPR_V1_2_EVENT_RECORD_SIZE          256
#define TG_SPR_V1_2_NOTIFICATION_RECORD_SIZE   0x1E
#define TG_SPR_V1_2_FRAME_NOTIFICATION         0x12
#define TG_SPR_V1_2_2_FRAME_NOTIFICATION       0x13
#define TG_SPR_V1_2_UNION_REFRESH_LIMIT        32
#define TG_SPR_V1_2_QUEUE_BLOCK_ROUNDING       0xFFC0
#define TG_SPR_V1_2_QUEUE_BLOCK_SLACK          0x3F

// Limits of the versions after this one
#define TG_SPR_V1_2_1_CEL_CACHE_SIZE           20
#define TG_SPR_V1_2_3_FLIP_RECORD_SIZE         0x0C
#define TG_SPR_V1_2_3_3_MAX_SPRITES            200
#define TG_SPR_V1_2_4_MAX_SPRITES              250
#define TG_SPR_V1_2_12_MAX_SPRITES             400
#define TG_SPR_V2_0_6_MAX_SPRITES              1000
#define TG_SPR_V2_0_7_MAX_SPRITES              2000
#define TG_SPR_V2_0_6_QUEUE_BLOCK_ROUNDING     0xFFFFFF80
#define TG_SPR_V2_0_6_QUEUE_BLOCK_SLACK        0x7F
#define TG_SPR_V1_2_12_QUEUE_BLOCK_ROUNDING    0xFFF0
#define TG_SPR_V1_2_12_QUEUE_BLOCK_SLACK       0x0F
#define TG_SPR_V1_2_2_LAST_QUEUE_OPCODE        22
#define TG_SPR_V1_2_7_LAST_QUEUE_OPCODE        23
#define TG_SPR_V1_2_3_1_FLIP_FLAG_MASK         0xFF00
#define TG_SPR_V1_2_3_2_VARIABLE_LAST_INDEX    0x159E
// A literal n is stored as n + 0x8ACF, so adding 0x7531 (0x10000 - 0x8ACF) recovers it
#define TG_SPR_V1_2_3_2_LITERAL_BIAS           0x7531
#define TG_SPR_V2_0_NUM_SPRITE_PARTS           8
#define TG_SPR_V2_0_QUEUE_BLOCK_ROUNDING       0xFFE0
#define TG_SPR_V2_0_QUEUE_BLOCK_SLACK          0x1F
#define TG_SPR_V2_0_1_QUEUE_BLOCK_ROUNDING     0xFF80
#define TG_SPR_V2_0_1_QUEUE_BLOCK_SLACK        0x7F
#define TG_SPR_V2_0_1_LOWEST_DRAWN_LEVEL       (-0x7FFF)

// Bitmap header
#define TG_SPR_V1_2_BITMAP_HEADER_SIZE         0x14
#define TG_SPR_V1_2_BITMAP_PITCH_OFFSET        4
#define TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET  8

// A literal n is stored as n + 0x82FF, so adding 0x7D01 (0x10000 - 0x82FF) recovers it
#define TG_SPR_V1_2_VARIABLE_LAST_INDEX        0x5FE
#define TG_SPR_V1_2_LITERAL_BIAS               0x7D01

#define TG_SPR_V1_2_LEVEL_TOPMOST              0xFFFF
#define TG_SPR_V1_2_FILL_NONE                  0xFFFF
#define TG_SPR_V1_2_INTERVAL_KEEP              0xFFFF
#define TG_SPR_V2_0_6_INTERVAL_KEEP            (-1)
#define TG_SPR_V1_2_OPAQUE_FILL_BYTE           0xFF

namespace Topgun {

class TopgunEngine_v1_2;
union VariableTable_v1_2;

enum SpriteQueueOpcode_v1_2 {
	kSprV1_2OpPlayRange = 1,
	kSprV1_2OpMultiCel,
	kSprV1_2OpReserved3,
	kSprV1_2OpCompositeBackground,
	kSprV1_2OpQuadPath,
	kSprV1_2OpLoop,
	kSprV1_2OpFlip,
	kSprV1_2OpHide,
	kSprV1_2OpLinearMove,
	kSprV1_2OpDelayedMove,
	kSprV1_2OpWait,
	kSprV1_2OpSetPosition,
	kSprV1_2OpTimingMode,
	kSprV1_2OpFrameInterval,
	kSprV1_2OpSetRange,
	kSprV1_2OpMoveInterval,
	kSprV1_2OpShowFrame,
	kSprV1_2OpReserved18,
	kSprV1_2OpHostEvent,
	kSprV1_2OpHostEventPayload,
	kSprV1_2OpMovieFrame
};

// Queue opcodes of the German and French TuneLand: 18 sets the anchors and the following ones move up by one
enum SpriteQueueOpcode_v1_2_2 {
	kSprV1_2_2OpSetAnchor = 18,
	kSprV1_2_2OpReserved19,
	kSprV1_2_2OpHostEvent,
	kSprV1_2_2OpHostEventPayload,
	kSprV1_2_2OpMovieFrame
};

enum SpriteQueueOpcode_v1_2_4 {
	kSprV1_2_4OpPlayRange = 1,
	kSprV1_2_4OpMultiCel,
	kSprV1_2_4OpReserved3,
	kSprV1_2_4OpCompositeBackground,
	kSprV1_2_4OpQuadPath,
	kSprV1_2_4OpLoop,
	kSprV1_2_4OpFlip,
	kSprV1_2_4OpHide,
	kSprV1_2_4OpLinearMove,
	kSprV1_2_4OpDelayedMove,
	kSprV1_2_4OpWait,
	kSprV1_2_4OpSetPosition,
	kSprV1_2_4OpTimingMode,
	kSprV1_2_4OpFrameInterval,
	kSprV1_2_4OpSetRange,
	kSprV1_2_4OpMoveInterval,
	kSprV1_2_4OpShowFrame,
	kSprV1_2_4OpReserved18,
	kSprV1_2_4OpHostEvent,
	kSprV1_2_4OpHostEventPayload,
	kSprV1_2_4OpHostEventFixed,
	kSprV1_2_4OpMovieFrame
};

// Queue opcodes of the games that renumber them: 14 is new and the following ones move up by one
enum SpriteQueueOpcode_v1_2_7 {
	kSprV1_2_7OpSetActive = 14,
	kSprV1_2_7OpFrameInterval,
	kSprV1_2_7OpSetRange,
	kSprV1_2_7OpMoveInterval,
	kSprV1_2_7OpShowFrame,
	kSprV1_2_7OpReserved19,
	kSprV1_2_7OpHostEvent,
	kSprV1_2_7OpHostEventPayload,
	kSprV1_2_7OpHostEventFixed,
	kSprV1_2_7OpMovieFrame
};

struct CelReference {
	byte *bitmap;
	int32 id;

	CelReference() : bitmap(nullptr), id(0) {}
	CelReference(byte *celBitmap, int32 celId) : bitmap(celBitmap), id(celId) {}
};

// Tile background. The host fills id, cells, cellCount, tileWidth, tileHeight, columns, rows and layout, the library derives the rest
struct TileBackground {
	int32 id;
	byte **cells;
	int32 cellCount;
	int32 tileWidth;
	int32 tileHeight;
	int32 columns;
	int32 rows;
	uint16 layout;
	int32 centerX;
	int32 centerY;
	int32 halfWidth;
	int32 halfHeight;
	int32 width;
	int32 height;
	Common::Rect32 bounds;
	Common::Rect32 visible;

	TileBackground() : id(0), cells(nullptr), cellCount(0), tileWidth(0), tileHeight(0), columns(0), rows(0), layout(0),
		centerX(0), centerY(0), halfWidth(0), halfHeight(0), width(0), height(0) {}
};

struct SpriteInfo_v1_2 {
	const byte *currentCommand;
	byte *frames[TG_SPR_V1_2_NUM_SPRITE_PARTS];
	uint16 scriptActive;
	uint16 visible;
	uint16 frameCount;
	int32 id;
	int32 x;
	int32 y;
	Common::Rect32 boundingBox;

	SpriteInfo_v1_2() : currentCommand(nullptr), scriptActive(0), visible(0), frameCount(0), id(0), x(0), y(0) {
		for (int i = 0; i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++)
			frames[i] = nullptr;
	}
};

class SpriteBoundsProcedure {
public:
	virtual ~SpriteBoundsProcedure() {}

	virtual void spriteBoundsProc(uint16 sprite, Common::Rect32 &bounds) = 0;
};

class SpriteLibrary_v1_2 : public SpriteLibrary {
public:
	SpriteLibrary_v1_2(TopgunEngine_v1_2 *engine);
	~SpriteLibrary_v1_2() override;

	// Library
	bool spriteInitLibrary(uint16 mode = 0) override;
	virtual void spriteResetLibrary();
	void spriteAnimate() override;

	// Sprites
	uint16 spriteCreate(int32 level, const CelReference &cel);
	uint16 spriteCopy(uint16 sprite) override;
	uint16 spriteDestroy(uint16 sprite, bool hideRefresh, bool freeFrames) override;
	bool spriteAppendBitmap(uint16 sprite, const CelReference &cel);
	bool spriteAppendBitmaps(uint16 sprite, const CelReference *cels, uint16 count);
	virtual void spriteReplaceBitmap(uint16 sprite, const CelReference &oldCel, const CelReference &newCel);
	bool spriteGetCell(uint16 sprite, uint32 cel, byte *&bitmap);
	void spriteSetCell(uint16 sprite, uint32 cel);
	void spriteShow(uint16 sprite, int32 frame, bool refresh) override;
	void spriteSetPosition(uint16 sprite, int32 x, int32 y, int32 relative);
	virtual void spriteOffset(uint16 sprite, int32 deltaX, int32 deltaY);
	void spriteSetPriority(uint16 sprite, uint16 mode);
	void spriteSetPickMode(uint16 sprite, uint16 flag);
	void spriteSetTopMost(uint16 sprite) override;
	void spriteSetLevel(uint16 sprite, int32 level);
	void spriteCompToBackground(uint16 sprite, uint16 flag = 0);
	bool spriteSwapOrder(uint16 spriteA, uint16 spriteB, bool onlyIfBAbove, bool refresh) override;
	void spriteTransfer(uint16 source, uint16 destination) override;
	void spriteEmptyQueue(uint16 sprite) override;
	uint16 spritePicked(int32 x, int32 y) override;
	uint16 spriteIsPicked(uint16 sprite, int32 x, int32 y);
	uint16 spriteHitDetect(uint16 spriteA, uint16 spriteB);

	// Sprite information
	void spriteGetInfo(uint16 sprite, SpriteInfo_v1_2 &info);
	bool spriteGetBounds(uint16 sprite, Common::Rect32 &bounds);
	bool spriteGetPosition(uint16 sprite, int32 &x, int32 &y);
	int32 spriteGetLevel(uint16 sprite);
	Common::Point32 spriteGetAuxiliaryScrollPos() const;
	void spriteSetAuxiliaryScrollPos(const Common::Point32 &position);
	void spriteOffsetAuxiliaryScrollPos(int32 deltaX, int32 deltaY);
	int32 spriteGetUserData(uint16 sprite);
	int32 spriteSetUserData(uint16 sprite, int32 data);
	void spriteSetBoundsProc(uint16 sprite, SpriteBoundsProcedure *procedure);
	uint16 spriteIsVisible(uint16 sprite);

	// Bitmaps and drawing
	byte *spriteDibCreate(int32 width, int32 height, uint16 flags) override;
	void spriteDibBlit(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 mode);
	void spriteDibDiff(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY);
	void spriteDibMerge(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY);
	void spriteDibSet(byte *bitmap, int32 x, int32 y, int32 width, int32 height, uint16 color);
	void spriteCopyRect(Common::Rect32 &rect, byte *destination, const byte *source);
	void spriteSetBackground(byte *background, bool noClear, uint16 colorWord, Common::Rect32 *outClipRect);
	void spriteSetScreenSize();
	void spriteSetClipBox(const Common::Rect32 *box);
	virtual bool spriteSetZoom(uint16 factor, int32 panX, int32 panY);
	void spriteSetStretch(int32 flag);
	void spriteSetNoComposeBackground(bool flag);
	bool getSpriteStretchEnabled() const { return _stretch; }

	// Messages
	virtual bool spriteSendMessage(uint16 sprite, uint16 count, const int32 *words);

	// Palette
	bool spriteChangePalette(uint16 first, uint16 count, const byte *entries, bool animate, bool replicate = false);
	uint16 spriteGetRgbPalette(byte *destination, uint16 first, uint16 count);
	uint16 spriteSelectPalette();

	// Host procedures and settings
	void spriteSetMessageProc(bool set);
	void spriteSetServiceProc(bool set, uint16 serviceWord);
	void spriteSetMovieProc(bool set);
	void spriteSetStreamProc(bool set);
	void spriteSetDebugProc(bool set);
	void spriteSetQueueDoneProc(bool enabled);
	uint16 spriteSetSendMsg(int32 flag);
	void spriteSetVarTable(const VariableTable_v1_2 *table);
	void spriteSetSync(int32 flag);

protected:
	struct BlitSetup_v1_2 {
		byte *destination;
		const byte *source;
		int32 destinationSkip;
		int32 sourceSkip;

		BlitSetup_v1_2() : destination(nullptr), source(nullptr), destinationSkip(0), sourceSkip(0) {}
	};

	struct CelCacheBlock {
		CelReference entries[TG_SPR_V1_2_CEL_CACHE_SIZE];
	};
	typedef Common::SharedPtr<CelCacheBlock> CelCacheBlockPtr;

	struct SpriteObject_v1_2 : public SpriteObject {
		int32 level;
		bool mirrorX;
		bool flipY;
		bool pickWholeBox;
		bool advancePending;
		bool animates;
		int32 pivotX;
		int32 pivotY;
		bool anchorX;
		bool anchorY;
		Common::Array<int32> frameIds;
		CelCacheBlockPtr celCache;
		uint16 celCacheCount;
		byte *movieFrame;
		uint32 pauseTime;
		int32 extraId;
		bool renderPending;
		bool multipartValid;
		bool paused;
		bool pickInvisible;
		uint16 pickMode;
		int32 active;
		int32 shadowX;
		int32 shadowY;
		bool shadowMirrorX;
		bool shadowFlipY;
		bool scrollable;
		bool hasClipBox;
		Common::Rect32 clipBox;
		uint32 queueLoopStart;
		const byte *colorMap;
		int32 userData;
		SpriteBoundsProcedure *boundsProc;

		SpriteObject_v1_2() : level(0), mirrorX(false), flipY(false), pickWholeBox(false), advancePending(false),
			animates(false), pivotX(0), pivotY(0), anchorX(false), anchorY(false), celCacheCount(0), movieFrame(nullptr), pauseTime(0), extraId(0), renderPending(false),
			multipartValid(false), paused(false), pickInvisible(false), pickMode(0), active(0), shadowX(0), shadowY(0), shadowMirrorX(false), shadowFlipY(false),
			scrollable(false), hasClipBox(false), queueLoopStart(0), colorMap(nullptr), userData(0), boundsProc(nullptr) {}
	};

	TopgunEngine_v1_2 *engine() const;

	// Sprite objects
	SpriteObject_v1_2 *findSprite(uint16 sprite, const char *caller) override;
	SpriteObject_v1_2 *lookupSprite(uint16 sprite);
	virtual uint16 spriteObjectAlloc(int32 level);
	void appendFrame(SpriteObject_v1_2 *object, const CelReference &cel);
	void freeDistinctCelBitmaps(uint16 sprite) override;
	bool initSpriteFromFirstCel(uint16 sprite);
	int32 spriteObjectSetCelRange(uint16 sprite, int32 startFrame, int32 first, int32 last) override;
	virtual void recomputeSpriteBoundingBox(uint16 sprite);
	virtual void recomputeCelBoxArray(uint16 sprite);
	virtual void updateSpritePosition(uint16 sprite, int32 x, int32 y, uint16 relative, bool refresh = true);
	uint16 flipFlags(const SpriteObject_v1_2 *object) const;
	uint16 currentTickSprite() const;
	void setSpriteActive(uint16 sprite, int32 mode, bool refresh);

	// Library
	bool createComposeBuffer();
	void computeClipRect();
	void setScrollRegion(const Common::Rect32 &box);
	void initQueueRecordSizeTable() override;
	virtual int32 decodeOperand(int32 raw, byte variableFlag = 0) const;
	void callServiceProc();
	uint16 callDebugProc(uint16 sprite);
	uint16 callMovieProc(uint16 sprite);
	virtual byte *callStreamProc(uint16 sprite, int32 id, uint16 release);

	// Cel cache
	byte *getCelBitmap(int32 id, uint16 sprite);
	byte *findBitmapInCelCache(int32 id, uint16 sprite);
	virtual bool addBitmapToCelCache(uint16 sprite, byte *bitmap, int32 id);
	void releaseCachedBitmap(uint16 sprite, int32 id);
	void releaseAllCachedBitmaps(uint16 sprite);

	// Queue interpreter
	uint16 queueFieldSize() const;
	int32 readQueueField(const byte *field) const;
	void writeQueueField(byte *field, int32 value) const;
	void addQueueField(byte *field, int32 delta) const;
	bool processSpriteQueueCommand(uint16 sprite) override;
	virtual bool processSpriteAnimationStep(uint16 sprite);
	byte *nextQueueRecordWithLoops(uint16 sprite);
	void computeInterpolatedMoveSteps(byte *command);
	bool fireSpriteQueueCallbackMsg(uint16 sprite, uint32 size);
	virtual void notifySpriteFrameChange(uint16 sprite);
	bool tickPlayRangeRecord(uint16 sprite);
	bool tickMultiCelRecord(uint16 sprite);
	bool tickQuadPathRecord(uint16 sprite);
	bool tickLinearMoveRecord(uint16 sprite);
	bool tickDelayedMoveRecord(uint16 sprite);
	bool tickWaitRecord(uint16 sprite);
	void tickFlipRecord(uint16 sprite);
	void tickSetPositionRecord(uint16 sprite, const byte *command);
	void tickSetAnchorRecord(uint16 sprite, const byte *command);
	bool tickMovieFrameRecord(uint16 sprite);
	virtual bool stepQuadPath(uint16 sprite);
	bool stepLinearMove(uint16 sprite);
	void applyFrameChange(uint16 sprite) override;

	// Message builders
	byte *allocQueueRecord(uint16 explicitSize, uint16 opcode, uint16 sprite);
	byte *growQueueForRecord(uint16 explicitSize, uint16 opcode, uint16 sprite);
	void resetQueueForImmediate(uint16 sprite);
	void runImmediateRecord(byte *record, uint16 sprite);
	bool buildPlayRangeMessage(uint16 mode, const int32 *params, uint16 sprite);
	bool buildQuadPathMessage(uint16 mode, const int32 *params, uint16 sprite);
	bool buildLinearMoveMessage(uint16 mode, const int32 *params, uint16 sprite);

	// Rendering
	bool renderRect(const Common::Rect32 &rect) override;
	void renderSpriteToSurface(uint16 sprite) override;
	bool repaintUnionOfCurrentAndPreviousRect(uint16 sprite) override;
	void compositeSpritesInRect(const Common::Rect32 &rect);
	void compositeSpritePartsIntoBuffer(uint16 sprite, const Common::Rect32 &rect);
	void compositeSpriteIntoBackground(uint16 sprite, uint16 flag = 0);
	void compositeMultipartIntoBackground(uint16 sprite, const Common::Rect32 &rect);
	void blitSpriteToScreen(int32 x, int32 y, const byte *bitmap) override;
	bool ensureComposeBufferSize(int32 width, int32 height) override;

	// Blitters
	const byte *bitmapPixels(const byte *bitmap) const;
	byte *bitmapPixels(byte *bitmap) const;
	uint32 bitmapFlags(const byte *bitmap) const;
	bool isRleBitmap(const byte *bitmap) const;
	virtual bool blitSetupRaw(byte *destination, const byte *source, int32 &width, int32 &height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, BlitSetup_v1_2 &setup);
	virtual void blitOpaqueRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags);
	void blitDibDiffRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags);
	virtual void blitTransparentRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags);
	virtual void blitMaskedRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags);
	uint16 blitPixelOverlapTest(byte *first, const byte *second, int32 width, int32 height, int32 firstX, int32 firstY, int32 secondX, int32 secondY, uint16 flags);
	virtual uint16 getBitmapPixel(const byte *bitmap, int32 x, int32 y, uint16 flip);
	void fillBitmapByte(byte *bitmap, int32 x, int32 y, int32 width, int32 height, uint16 color);

	// Palette
	bool createIdentityLogicalPalette() override;

	// Rectangles
	static bool intersectRectLocal(const Common::Rect32 &first, const Common::Rect32 &second, Common::Rect32 &result);
	static void unionRectLocal(const Common::Rect32 &first, const Common::Rect32 &second, Common::Rect32 &result);

	// Rubber band
	void rubberBandBegin(int32 x, int32 y);
	void rubberBandEnd();
	void rubberBandRepaint(const Common::Rect32 &rect);
	void rubberBandUpdate(int32 x, int32 y, bool move);
	void rubberBandDraw();

	uint16 _tickNesting = 0;
	bool _debugProcSet = false;
	bool _movieProcSet = false;
	bool _streamProcSet = false;
	bool _queueDoneProcSet = false;
	bool _inHostCallback = false;
	bool _hostEventsSuppressed = false;
	int32 _syncFlag = 0;
	uint16 _serviceWord = 0;
	const VariableTable_v1_2 *_variableTable = nullptr;
	uint16 _literalBias = 0;
	Common::Rect32 _userClipBox;
	Common::Point32 _auxiliaryScrollPos;
	uint16 _fillColor = 0;
	bool _zoomActive = false;
	bool _stretch = false;
	bool _noComposeBackground = false;
	uint16 _zoomFactor = 0;
	int32 _zoomOffsetX = 0;
	int32 _zoomOffsetY = 0;
	byte _eventRecord[TG_SPR_V1_2_EVENT_RECORD_SIZE];
	bool _rubberBandActive = false;
	Common::Rect32 _rubberBandRect;
	int32 _rubberBandAnchorX = 0;
	int32 _rubberBandAnchorY = 0;
	int32 _rubberBandLastX = 0;
	int32 _rubberBandLastY = 0;
	bool _directMode = false;
	Common::Rect32 _screenRect;
	Common::Rect32 _scrollBox;
	Common::Rect32 _scrollRegion;
	Common::Rect32 _backupRect;
	byte *_scrollSurface = nullptr;
	TileBackground *_tileBackground = nullptr;
};

} // End of namespace Topgun

#endif // TOPGUN_LIBRARIES_SPRITE_SPRITE_V1_2_H
