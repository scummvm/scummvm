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

#include "common/endian.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/display.h"
#include "topgun/libraries/sprite/sprite_v1_2_4.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v1_2_4.h"

namespace Topgun {

SpriteLibrary_v1_2::SpriteLibrary_v1_2(TopgunEngine_v1_2 *engine) : SpriteLibrary(engine) {
	memset(_eventRecord, 0, sizeof(_eventRecord));
}

SpriteLibrary_v1_2::~SpriteLibrary_v1_2() {
}

TopgunEngine_v1_2 *SpriteLibrary_v1_2::engine() const {
	return static_cast<TopgunEngine_v1_2 *>(_engine);
}

SpriteLibrary_v1_2::SpriteObject_v1_2 *SpriteLibrary_v1_2::findSprite(uint16 sprite, const char *caller) {
	return static_cast<SpriteObject_v1_2 *>(SpriteLibrary::findSprite(sprite, caller));
}

SpriteLibrary_v1_2::SpriteObject_v1_2 *SpriteLibrary_v1_2::lookupSprite(uint16 sprite) {
	if (sprite == 0 || !_sprites.contains(sprite))
		return nullptr;

	return static_cast<SpriteObject_v1_2 *>(_sprites[sprite]);
}

uint16 SpriteLibrary_v1_2::flipFlags(const SpriteObject_v1_2 *object) const {
	return (uint16)((object->mirrorX ? 1 : 0) | (object->flipY ? 0x100 : 0));
}

uint16 SpriteLibrary_v1_2::currentTickSprite() const {
	if (_tickCursor < 0 || _tickCursor >= TG_SPR_TABLE_SIZE)
		return 0;

	return _spriteTable[_tickCursor];
}

void SpriteLibrary_v1_2::setSpriteActive(uint16 sprite, int32 mode, bool refresh) {
	SpriteObject_v1_2 *object = findSprite(sprite, "setSpriteActive");
	if (!object)
		return;

	mode = _engine->wrapSize(mode);

	if (object->active == mode)
		return;

	if (_engine->is32Bit())
		object->active = mode;
	else if (_engine->_version >= kVersionV1_2_12)
		object->active = (byte)(mode & 1);
	else
		object->active = (byte)mode;

	if (object->active != 0) {
		object->x = object->shadowX;
		object->y = object->shadowY;
		object->mirrorX = object->shadowMirrorX;
		object->flipY = object->shadowFlipY;

		if (refresh) {
			if (object->partCount != 0)
				recomputeCelBoxArray(sprite);
			else
				recomputeSpriteBoundingBox(sprite);

			renderSpriteToSurface(sprite);
		}
	} else {
		object->shadowX = object->x;
		object->shadowY = object->y;
		object->shadowMirrorX = object->mirrorX;
		object->shadowFlipY = object->flipY;
	}
}

void SpriteLibrary_v1_2::appendFrame(SpriteObject_v1_2 *object, const CelReference &cel) {
	object->frames.push_back(cel.bitmap);
	object->frameIds.push_back(cel.id);
}

int32 SpriteLibrary_v1_2::decodeOperand(int32 raw, byte variableFlag) const {
	if (!_variableTable)
		return raw;

	if (_engine->_version >= kVersionV2_0) {
		if (variableFlag == 0)
			return raw;

		if ((uint32)raw > TG_SPR_V1_2_3_2_VARIABLE_LAST_INDEX) {
			warning("SpriteLibrary_v1_2::decodeOperand(): variable %d is out of range", raw);
			return 0;
		}
	} else if (_engine->_version >= kVersionV1_2_3_2) {
		if (raw > TG_SPR_V1_2_3_2_VARIABLE_LAST_INDEX)
			return (uint16)(raw + TG_SPR_V1_2_3_2_LITERAL_BIAS);
	} else if (raw > TG_SPR_V1_2_VARIABLE_LAST_INDEX) {
		return (uint16)(raw + TG_SPR_V1_2_LITERAL_BIAS);
	}

	if (_engine->is32Bit())
		return (int32)_variableTable->longs[raw];

	return _variableTable->words[raw];
}

uint16 SpriteLibrary_v1_2::spriteObjectAlloc(int32 level) {
	uint16 maxSprites = TG_SPR_V1_2_MAX_SPRITES;
	if (_engine->_version >= kVersionV2_0_7)
		maxSprites = TG_SPR_V2_0_7_MAX_SPRITES;
	else if (_engine->_version >= kVersionV2_0_4)
		maxSprites = TG_SPR_V2_0_6_MAX_SPRITES;
	else if (_engine->_version >= kVersionV1_2_12)
		maxSprites = TG_SPR_V1_2_12_MAX_SPRITES;
	else if (_engine->_version >= kVersionV1_2_4)
		maxSprites = TG_SPR_V1_2_4_MAX_SPRITES;
	else if (_engine->_version == kVersionV1_2_3_3)
		maxSprites = TG_SPR_V1_2_3_3_MAX_SPRITES;

	if (_spriteCount >= maxSprites) {
		warning("SpriteLibrary_v1_2::spriteObjectAlloc(): the sprite table is full");
		return 0;
	}

	SpriteObject_v1_2 *object = new SpriteObject_v1_2();
	uint16 handle = registerSprite(object);
	if (handle == 0) {
		delete object;
		return 0;
	}

	object->level = level;

	int slot = 0;
	if (_spriteCount != 0) {
		int index = (int)_spriteCount - 1;
		if (_topmostSprite != 0)
			index--;

		while (index >= 0) {
			SpriteObject_v1_2 *other = lookupSprite(_spriteTable[index]);
			if (other && other->level <= level)
				break;

			index--;
		}

		slot = index + 1;
	}

	uint16 moveCount = _spriteCount - slot;
	if (moveCount != 0) {
		if (_tickNesting != 0 && _tickCursor >= slot)
			_tickCursor++;

		memmove(&_spriteTable[slot + 1], &_spriteTable[slot], moveCount * sizeof(uint16));
	}

	_spriteTable[slot] = handle;
	_spriteCount++;
	return handle;
}

void SpriteLibrary_v1_2::freeDistinctCelBitmaps(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "freeDistinctCelBitmaps");
	if (!object)
		return;

	for (uint16 i = 0; i < object->frames.size(); i++) {
		bool distinct = true;
		for (uint16 j = 0; j < i; j++) {
			if (object->frames[j] == object->frames[i] && (_engine->is32Bit() || object->frameIds[j] == object->frameIds[i])) {
				distinct = false;
				break;
			}
		}

		if (distinct && object->frames[i])
			engine()->utilsLibrary()->tgFree(object->frames[i]);
	}

	if (object->celCacheCount != 0)
		releaseAllCachedBitmaps(sprite);
}

bool SpriteLibrary_v1_2::initSpriteFromFirstCel(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "initSpriteFromFirstCel");
	if (!object)
		return false;

	if (object->frames.empty()) {
		warning("SpriteLibrary_v1_2::initSpriteFromFirstCel(): the sprite has no frames");
		return false;
	}

	byte *frame = object->frames[0];
	if (!frame) {
		frame = getCelBitmap(object->frameIds[0], sprite);

		object = findSprite(sprite, "initSpriteFromFirstCel");
		if (!object)
			return false;
	}

	if (!frame)
		return false;

	object->currentFrame = frame;

	int32 width = _engine->wrapCoordinate(bitmapWidth(frame));
	int32 height = _engine->wrapCoordinate(bitmapHeight(frame));
	int32 hotX = bitmapHotX(frame);
	int32 hotY = bitmapHotY(frame);
	int32 heightMinusOne = _engine->wrapCoordinate(height - 1);

	if (_engine->_version >= kVersionV1_2_2 && _engine->_version <= kVersionV1_2_3) {
		if (object->anchorX)
			hotX = _engine->wrapCoordinate(object->pivotX - hotX);

		if (object->anchorY)
			hotY = _engine->wrapCoordinate(object->pivotY - hotY);
	}

	object->boundingBox.left = _engine->wrapCoordinate(_engine->wrapCoordinate(1 - width) / 2 + hotX + object->x);
	object->boundingBox.right = _engine->wrapCoordinate(width + object->boundingBox.left);
	object->boundingBox.top = _engine->wrapCoordinate(object->y + hotY - heightMinusOne / 2);
	object->boundingBox.bottom = _engine->wrapCoordinate(height + object->boundingBox.top);

	if (_engine->_version >= kVersionV1_2_12 && object->scrollable)
		translateRect(object->boundingBox, _scrollPosX, _scrollPosY);

	return true;
}

int32 SpriteLibrary_v1_2::spriteObjectSetCelRange(uint16 sprite, int32 startFrame, int32 first, int32 last) {
	if (_engine->_version >= kVersionV1_2_3) {
		int32 result = SpriteLibrary::spriteObjectSetCelRange(sprite, startFrame, first, last);
		if (result == 0)
			return 0;

		SpriteObject_v1_2 *object = findSprite(sprite, "spriteObjectSetCelRange");
		if (object)
			object->animates = (_engine->wrapSize(last) != _engine->wrapSize(first));

		return result;
	}

	if (_engine->wrapSize(first) == 0)
		return 1;

	uint16 decodedStart = decodeOperand(_engine->wrapSize(startFrame));
	uint16 decodedFirst = decodeOperand(_engine->wrapSize(first));
	uint16 decodedLast = decodeOperand(_engine->wrapSize(last));

	int32 result = SpriteLibrary::spriteObjectSetCelRange(sprite, decodedStart, decodedFirst, decodedLast);
	if (result == 0)
		return 0;

	SpriteObject_v1_2 *object = findSprite(sprite, "spriteObjectSetCelRange");
	if (object)
		object->animates = (object->rangeEnd != object->rangeStart);

	return result;
}

void SpriteLibrary_v1_2::recomputeSpriteBoundingBox(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "recomputeSpriteBoundingBox");
	if (!object)
		return;

	if (_engine->_version >= kVersionV1_2_7 && !object->active)
		return;

	byte *frame = object->currentFrame;
	if (!frame) {
		warning("SpriteLibrary_v1_2::recomputeSpriteBoundingBox(): the sprite has no frame");
		return;
	}

	int32 width = _engine->wrapCoordinate(bitmapWidth(frame));
	int32 height = _engine->wrapCoordinate(bitmapHeight(frame));
	int32 widthMinusOne = _engine->wrapCoordinate(width - 1);
	int32 heightMinusOne = _engine->wrapCoordinate(height - 1);

	Common::Rect32 oldBox = object->boundingBox;

	int32 hotX = bitmapHotX(frame);
	int32 hotY = bitmapHotY(frame);

	if (_engine->_version >= kVersionV1_2_3_2) {
		if (object->mirrorX)
			hotX = _engine->wrapCoordinate(-hotX);

		if (object->flipY)
			hotY = _engine->wrapCoordinate(-hotY);
	} else if (_engine->_version >= kVersionV1_2_2 && _engine->_version <= kVersionV1_2_3) {
		if (object->anchorX)
			hotX = _engine->wrapCoordinate(object->pivotX - hotX);

		if (object->anchorY)
			hotY = _engine->wrapCoordinate(object->pivotY - hotY);
	}

	object->boundingBox.left = _engine->wrapCoordinate(object->x + hotX - widthMinusOne / 2);
	object->boundingBox.right = _engine->wrapCoordinate(width + object->boundingBox.left);
	object->boundingBox.top = _engine->wrapCoordinate(object->y + hotY - heightMinusOne / 2);
	object->boundingBox.bottom = _engine->wrapCoordinate(height + object->boundingBox.top);

	if (_engine->_version >= kVersionV1_2_12 && object->scrollable)
		translateRect(object->boundingBox, _scrollPosX, _scrollPosY);

	if (_engine->_version >= kVersionV2_0_7 && object->boundsProc)
		object->boundsProc->spriteBoundsProc(sprite, object->boundingBox);

	object->useUnionRefresh = intersectRectLocal(oldBox, object->boundingBox, oldBox);
}

void SpriteLibrary_v1_2::recomputeCelBoxArray(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "recomputeCelBoxArray");
	if (!object || object->partCount == 0)
		return;

	if (_engine->_version >= kVersionV1_2_7 && !object->active)
		return;

	if (!object->parts) {
		warning("SpriteLibrary_v1_2::recomputeCelBoxArray(): the multipart sprite has no parts");
		return;
	}

	for (uint16 i = 0; i < object->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		SpritePart &part = object->parts->parts[i];
		byte *frame = part.frame;
		if (!frame) {
			warning("SpriteLibrary_v1_2::recomputeCelBoxArray(): the sprite part has no frame");
			continue;
		}

		int32 width = _engine->wrapCoordinate(bitmapWidth(frame));
		int32 height = _engine->wrapCoordinate(bitmapHeight(frame));
		int32 heightMinusOne = _engine->wrapCoordinate(height - 1);
		int32 hotX = bitmapHotX(frame);
		int32 hotY = bitmapHotY(frame);

		// The anchors are applied before the mirroring
		if (_engine->_version == kVersionV1_2_2) {
			if (object->anchorX)
				hotX = _engine->wrapCoordinate(object->pivotX - hotX);

			if (object->anchorY)
				hotY = _engine->wrapCoordinate(object->pivotY - hotY);
		}

		if (_engine->_version >= kVersionV1_2_1 && _engine->_version != kVersionV1_2_3 && object->mirrorX)
			hotX = _engine->wrapCoordinate(-hotX);

		if (_engine->_version >= kVersionV1_2_1 && _engine->_version != kVersionV1_2_3 && object->flipY)
			hotY = _engine->wrapCoordinate(-hotY);

		part.box.left = _engine->wrapCoordinate(_engine->wrapCoordinate(1 - width) / 2 + hotX + object->x);
		part.box.right = _engine->wrapCoordinate(width + part.box.left);
		part.box.top = _engine->wrapCoordinate(hotY + object->y - heightMinusOne / 2);
		part.box.bottom = _engine->wrapCoordinate(height + part.box.top);

		if (_engine->_version >= kVersionV1_2_12 && object->scrollable)
			translateRect(part.box, _scrollPosX, _scrollPosY);

		if (_engine->_version >= kVersionV2_0_7 && object->boundsProc)
			object->boundsProc->spriteBoundsProc(sprite, part.box);

		if (i == 0)
			object->boundingBox = part.box;
		else
			unionRectLocal(object->boundingBox, part.box, object->boundingBox);
	}

	if (_engine->_version != kVersionV1_2_3 || (!object->mirrorX && !object->flipY && !object->anchorX && !object->anchorY))
		return;

	int32 sumX = _engine->wrapCoordinate(object->boundingBox.left + object->boundingBox.right);
	int32 sumY = _engine->wrapCoordinate(object->boundingBox.top + object->boundingBox.bottom);
	int32 shiftX = 0;
	int32 shiftY = 0;

	if (object->anchorX)
		shiftX = _engine->wrapCoordinate(object->x * 2 + object->pivotX - sumX);

	if (object->anchorY)
		shiftY = _engine->wrapCoordinate(object->y * 2 + object->pivotY - sumY);

	for (uint16 i = 0; i < object->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		SpritePart &part = object->parts->parts[i];
		if (!part.frame)
			continue;

		int32 width = (int16)READ_LE_UINT16(part.frame + TG_SPR_BITMAP_WIDTH_OFFSET);
		int32 height = (int16)READ_LE_UINT16(part.frame + TG_SPR_BITMAP_HEIGHT_OFFSET);

		if (object->mirrorX)
			part.box.left = _engine->wrapCoordinate(shiftX - part.box.right + sumX);
		else if (object->anchorX)
			part.box.left = _engine->wrapCoordinate(part.box.left + shiftX);

		part.box.right = _engine->wrapCoordinate(width + part.box.left);

		if (object->flipY)
			part.box.top = _engine->wrapCoordinate(shiftY - part.box.bottom + sumY);
		else if (object->anchorY)
			part.box.top = _engine->wrapCoordinate(part.box.top + shiftY);

		part.box.bottom = _engine->wrapCoordinate(height + part.box.top);
	}

	if (object->anchorX) {
		object->boundingBox.left = _engine->wrapCoordinate(object->boundingBox.left + shiftX);
		object->boundingBox.right = _engine->wrapCoordinate(object->boundingBox.right + shiftX);
	}

	if (object->anchorY) {
		object->boundingBox.top = _engine->wrapCoordinate(object->boundingBox.top + shiftY);
		object->boundingBox.bottom = _engine->wrapCoordinate(object->boundingBox.bottom + shiftY);
	}
}

void SpriteLibrary_v1_2::updateSpritePosition(uint16 sprite, int32 x, int32 y, uint16 relative, bool refresh) {
	SpriteObject_v1_2 *object = findSprite(sprite, "updateSpritePosition");
	if (!object)
		return;

	Common::Rect32 oldBox = object->boundingBox;

	if (_engine->_version >= kVersionV1_2_1 && object->framePending && (_engine->_version < kVersionV1_2_7 || object->active)) {
		applyFrameChange(sprite);

		object = findSprite(sprite, "updateSpritePosition");
		if (!object)
			return;
	}

	bool shadow = (_engine->_version >= kVersionV1_2_7 && !object->active);
	int32 positionX = object->x;
	int32 positionY = object->y;
	if (shadow) {
		positionX = object->shadowX;
		positionY = object->shadowY;
	}

	if (relative != 0) {
		x = _engine->wrapCoordinate(x + positionX);
		y = _engine->wrapCoordinate(y + positionY);
	}

	int32 deltaX = _engine->wrapCoordinate(x - positionX);
	int32 deltaY = _engine->wrapCoordinate(y - positionY);

	if (shadow) {
		object->shadowX = x;
		object->shadowY = y;
		return;
	}

	object->x = x;
	object->y = y;

	translateRect(object->boundingBox, deltaX, deltaY);

	if (_engine->_version >= kVersionV1_2_1) {
		if (_engine->_version >= kVersionV1_2_4)
			object->multipartValid = false;

		object->useUnionRefresh = intersectRectLocal(oldBox, object->boundingBox, oldBox);
	} else {
		object->useUnionRefresh = (deltaX > -TG_SPR_V1_2_UNION_REFRESH_LIMIT && deltaX < TG_SPR_V1_2_UNION_REFRESH_LIMIT &&
		                           deltaY > -TG_SPR_V1_2_UNION_REFRESH_LIMIT && deltaY < TG_SPR_V1_2_UNION_REFRESH_LIMIT);
	}

	if (object->parts) {
		for (uint16 i = 0; i < object->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++)
			translateRect(object->parts->parts[i].box, deltaX, deltaY);
	}

	if (refresh)
		renderSpriteToSurface(sprite);
}

bool SpriteLibrary_v1_2::spriteInitLibrary(uint16 mode) {
	if (mode > 4)
		mode = 0;

	_directMode = (mode != 0 && _engine->_version < kVersionV2_0_4);
	_tickNesting = 0;
	_bkgTransparent = false;
	_debugProcSet = false;
	_messageProcSet = false;
	_movieProcSet = false;
	_streamProcSet = false;
	_queueDoneProcSet = false;
	_serviceProcSet = false;
	_serviceWord = 0;
	_variableTable = nullptr;

	if (_engine->_version >= kVersionV2_0)
		_literalBias = 0;
	else if (_engine->_version >= kVersionV1_2_3_2)
		_literalBias = TG_SPR_V1_2_3_2_LITERAL_BIAS;
	else
		_literalBias = TG_SPR_V1_2_LITERAL_BIAS;
	_inHostCallback = false;
	_hostEventsSuppressed = false;
	_syncFlag = 0;
	_zoomActive = false;
	_stretch = false;
	_noComposeBackground = false;
	_zoomFactor = (_engine->_version >= kVersionV2_0_4) ? 1 : 0;
	_zoomOffsetX = 0;
	_zoomOffsetY = 0;
	_rubberBandActive = false;
	_userClipBox = Common::Rect32();
	_fillColor = 0;
	_composeBuffer = nullptr;
	_composeBufferCapacity = 0;
	_backgroundBitmap = nullptr;
	_topmostSprite = 0;
	_tickCursor = 0;
	_spriteCount = 0;
	_clipRect = Common::Rect32();
	_scrollX = 0;
	_scrollY = 0;
	_scrollPosX = 0;
	_scrollPosY = 0;
	_scrollBox = Common::Rect32();
	_scrollSurface = nullptr;
	_tileBackground = nullptr;
	_hasLogicalPalette = false;
	_dibColorUsage = 0;
	memset(_paletteCopy, 0, sizeof(_paletteCopy));
	memset(_colorTable, 0, sizeof(_colorTable));

	if (!createComposeBuffer())
		return false;

	_initialized = true;

	Display *display = engine()->display();
	int32 screenWidth = _engine->wrapCoordinate(display->width());
	int32 screenHeight = _engine->wrapCoordinate(display->height());

	display->setViewportOrigin((int16)(screenWidth / 2), (int16)(screenHeight / 2));

	if (_engine->_version >= kVersionV1_2_12) {
		_screenRect.left = _engine->wrapCoordinate((1 - screenWidth) / 2);
		_screenRect.top = _engine->wrapCoordinate((1 - screenHeight) / 2);
		_screenRect.right = _engine->wrapCoordinate(_screenRect.left + screenWidth);
		_screenRect.bottom = _engine->wrapCoordinate(_screenRect.top + screenHeight);
		_scrollRegion = _screenRect;
		spriteSetBackground(nullptr, false, 0, nullptr);
	} else {
		_clipRect.right = screenWidth;
		_clipRect.bottom = screenHeight;
		_scrollX = _engine->wrapCoordinate((screenWidth - 1) / 2);
		_scrollY = _engine->wrapCoordinate((screenHeight - 1) / 2);
		translateRect(_clipRect, -_scrollX, -_scrollY);
	}

	initQueueRecordSizeTable();
	return true;
}

bool SpriteLibrary_v1_2::createComposeBuffer() {
	uint16 zeroInit = (_engine->_version >= kVersionV2_0_1) ? 1 : 0;
	_composeBuffer = spriteDibCreate(TG_SPR_COMPOSE_BUFFER_WIDTH, TG_SPR_COMPOSE_BUFFER_HEIGHT, zeroInit);
	if (!_composeBuffer)
		return false;

	_composeBufferCapacity = (uint32)bitmapPitch(_composeBuffer) * bitmapHeight(_composeBuffer) + bitmapHeaderSize();
	return true;
}

void SpriteLibrary_v1_2::computeClipRect() {
	if (_engine->_version >= kVersionV1_2_12) {
		_scrollPosX = 0;
		_scrollPosY = 0;
	}

	_clipRect.top = 0;
	_clipRect.left = 0;

	if (_backgroundBitmap) {
		_clipRect.right = _engine->wrapCoordinate(bitmapWidth(_backgroundBitmap));
		_clipRect.bottom = _engine->wrapCoordinate(bitmapHeight(_backgroundBitmap));
	} else {
		_clipRect.right = _engine->wrapCoordinate(engine()->display()->width());
		_clipRect.bottom = _engine->wrapCoordinate(engine()->display()->height());
	}

	_scrollX = _engine->wrapCoordinate((_clipRect.right - 1) / 2);
	_scrollY = _engine->wrapCoordinate((_clipRect.bottom - 1) / 2);
	translateRect(_clipRect, -_scrollX, -_scrollY);

	if (_engine->_version >= kVersionV1_2_12)
		_backupRect = _clipRect;

	bool userBoxSet = (_userClipBox.left < _userClipBox.right);
	if (_engine->_version < kVersionV1_2_12)
		userBoxSet = (userBoxSet && _userClipBox.top < _userClipBox.bottom);

	if (userBoxSet) {
		if (_engine->_version >= kVersionV2_0_1) {
			intersectRectLocal(_clipRect, _userClipBox, _clipRect);
		} else {
			Common::Rect32 intersection;
			intersectRects(_clipRect, _userClipBox, intersection);
			_clipRect = intersection;
		}
	}

	if (_engine->_version >= kVersionV2_0_1)
		intersectRectLocal(_clipRect, _screenRect, _clipRect);

	if (_engine->_version >= kVersionV1_2_12)
		setScrollRegion(_scrollBox);
}

void SpriteLibrary_v1_2::setScrollRegion(const Common::Rect32 &box) {
	if (box.right > box.left && box.bottom > box.top) {
		intersectRectLocal(_screenRect, box, _scrollRegion);
		intersectRectLocal(_scrollRegion, _clipRect, _scrollRegion);
	} else {
		_scrollRegion = _screenRect;
	}

	if (_tileBackground)
		intersectRectLocal(_scrollRegion, _tileBackground->bounds, _scrollRegion);
	else if (_backgroundBitmap)
		intersectRectLocal(_scrollRegion, _backupRect, _scrollRegion);
}

void SpriteLibrary_v1_2::initQueueRecordSizeTable() {
	for (int i = 0; i < TG_SPR_NUM_QUEUE_COMMANDS; i++)
		_queueCommandSizeTable[i] = 0;

	_queueCommandSizeTable[kSprV1_2OpPlayRange] = 0x0A;
	_queueCommandSizeTable[kSprV1_2OpMultiCel] = (_engine->_version >= kVersionV1_2_6) ? 0x10 : 0x0E;
	_queueCommandSizeTable[kSprV1_2OpReserved3] = 2;
	_queueCommandSizeTable[kSprV1_2OpCompositeBackground] = 2;
	_queueCommandSizeTable[kSprV1_2OpLoop] = 8;
	_queueCommandSizeTable[kSprV1_2OpHide] = 2;
	_queueCommandSizeTable[kSprV1_2OpLinearMove] = (_engine->_version >= kVersionV1_2_6) ? 0x18 : 0x16;
	_queueCommandSizeTable[kSprV1_2OpFrameInterval] = 4;
	_queueCommandSizeTable[kSprV1_2OpSetRange] = 8;
	_queueCommandSizeTable[kSprV1_2OpMoveInterval] = 6;
	_queueCommandSizeTable[kSprV1_2OpShowFrame] = 4;
	_queueCommandSizeTable[kSprV1_2OpReserved18] = 4;
	_queueCommandSizeTable[kSprV1_2OpHostEvent] = 2;
	_queueCommandSizeTable[kSprV1_2OpHostEventPayload] = 4;

	if (_engine->_version >= kVersionV1_2_3_1) {
		_queueCommandSizeTable[kSprV1_2OpQuadPath] = 0x1E;
		_queueCommandSizeTable[kSprV1_2OpFlip] = 0x0A;
		_queueCommandSizeTable[kSprV1_2OpDelayedMove] = 8;
		_queueCommandSizeTable[kSprV1_2OpWait] = 6;
		_queueCommandSizeTable[kSprV1_2OpSetPosition] = 8;
		_queueCommandSizeTable[kSprV1_2OpTimingMode] = 4;
		_queueCommandSizeTable[kSprV1_2_4OpHostEventFixed] = (_engine->_version >= kVersionV1_2_6) ? 0x12 : 0x0E;
		_queueCommandSizeTable[kSprV1_2_4OpMovieFrame] = 0x0C;
	} else {
		_queueCommandSizeTable[kSprV1_2OpQuadPath] = 0x1D;
		_queueCommandSizeTable[kSprV1_2OpFlip] = (_engine->_version >= kVersionV1_2_3) ? TG_SPR_V1_2_3_FLIP_RECORD_SIZE : 6;
		_queueCommandSizeTable[kSprV1_2OpDelayedMove] = 7;
		_queueCommandSizeTable[kSprV1_2OpWait] = 5;
		_queueCommandSizeTable[kSprV1_2OpSetPosition] = 7;
		_queueCommandSizeTable[kSprV1_2OpTimingMode] = 3;
		_queueCommandSizeTable[kSprV1_2OpMovieFrame] = 0x0B;
	}

	if (_engine->_version == kVersionV1_2_2) {
		_queueCommandSizeTable[kSprV1_2_2OpSetAnchor] = 8;
		_queueCommandSizeTable[kSprV1_2_2OpReserved19] = 4;
		_queueCommandSizeTable[kSprV1_2_2OpHostEvent] = 2;
		_queueCommandSizeTable[kSprV1_2_2OpHostEventPayload] = 4;
		_queueCommandSizeTable[kSprV1_2_2OpMovieFrame] = 0x0B;
	}

	if (_engine->_version >= kVersionV1_2_7) {
		_queueCommandSizeTable[kSprV1_2_7OpSetActive] = 4;
		_queueCommandSizeTable[kSprV1_2_7OpFrameInterval] = 4;
		_queueCommandSizeTable[kSprV1_2_7OpSetRange] = 8;
		_queueCommandSizeTable[kSprV1_2_7OpMoveInterval] = 6;
		_queueCommandSizeTable[kSprV1_2_7OpShowFrame] = 4;
		_queueCommandSizeTable[kSprV1_2_7OpReserved19] = 4;
		_queueCommandSizeTable[kSprV1_2_7OpHostEvent] = 2;
		_queueCommandSizeTable[kSprV1_2_7OpHostEventPayload] = 4;
		_queueCommandSizeTable[kSprV1_2_7OpHostEventFixed] = 0x12;
		_queueCommandSizeTable[kSprV1_2_7OpMovieFrame] = 0x0C;
	}

	if (_engine->_version >= kVersionV1_2_7_1)
		_queueCommandSizeTable[kSprV1_2OpMultiCel] = 0x1C;

	if (_engine->_version >= kVersionV2_0) {
		_queueCommandSizeTable[kSprV1_2OpPlayRange] = 0x0C;
		_queueCommandSizeTable[kSprV1_2OpMultiCel] = 0x18;
		_queueCommandSizeTable[kSprV1_2OpFlip] = 0x0C;
		_queueCommandSizeTable[kSprV1_2OpLinearMove] = 0x16;
		_queueCommandSizeTable[kSprV1_2_7OpFrameInterval] = 6;
		_queueCommandSizeTable[kSprV1_2_7OpSetRange] = 0x0A;
		_queueCommandSizeTable[kSprV1_2_7OpMoveInterval] = 8;
	}

	if (_engine->_version >= kVersionV2_0_2) {
		_queueCommandSizeTable[kSprV1_2OpPlayRange] = 0x0E;
		_queueCommandSizeTable[kSprV1_2OpMultiCel] = 0x1A;
		_queueCommandSizeTable[kSprV1_2OpQuadPath] = 0x22;
		_queueCommandSizeTable[kSprV1_2OpFlip] = 0x0E;
		_queueCommandSizeTable[kSprV1_2OpLinearMove] = 0x1A;
		_queueCommandSizeTable[kSprV1_2OpDelayedMove] = 0x0A;
		_queueCommandSizeTable[kSprV1_2OpSetPosition] = 0x0A;
		_queueCommandSizeTable[kSprV1_2_7OpSetRange] = 0x0C;
	}

	if (_engine->is32Bit()) {
		_queueCommandSizeTable[kSprV1_2OpPlayRange] = 0x16;
		_queueCommandSizeTable[kSprV1_2OpMultiCel] = 0x2E;
		_queueCommandSizeTable[kSprV1_2OpQuadPath] = 0x3C;
		_queueCommandSizeTable[kSprV1_2OpLoop] = 0x0E;
		_queueCommandSizeTable[kSprV1_2OpFlip] = 0x16;
		_queueCommandSizeTable[kSprV1_2OpLinearMove] = 0x2C;
		_queueCommandSizeTable[kSprV1_2OpDelayedMove] = 0x0E;
		_queueCommandSizeTable[kSprV1_2OpWait] = 8;
		_queueCommandSizeTable[kSprV1_2OpSetPosition] = 0x0E;
		_queueCommandSizeTable[kSprV1_2OpTimingMode] = 6;
		_queueCommandSizeTable[kSprV1_2_7OpSetActive] = 6;
		_queueCommandSizeTable[kSprV1_2_7OpFrameInterval] = 8;
		_queueCommandSizeTable[kSprV1_2_7OpSetRange] = 0x12;
		_queueCommandSizeTable[kSprV1_2_7OpMoveInterval] = 0x0C;
		_queueCommandSizeTable[kSprV1_2_7OpShowFrame] = 6;
		_queueCommandSizeTable[kSprV1_2_7OpReserved19] = 6;
		_queueCommandSizeTable[kSprV1_2_7OpHostEvent] = 2;
		_queueCommandSizeTable[kSprV1_2_7OpHostEventPayload] = 6;
		_queueCommandSizeTable[kSprV1_2_7OpHostEventFixed] = 0x22;
		_queueCommandSizeTable[kSprV1_2_7OpMovieFrame] = 0x10;
		_queueCommandSizeTable[kSprV2_0_6OpSwapOrder] = 0x0C;
	}
}

void SpriteLibrary_v1_2::spriteResetLibrary() {
	if (_engine->_version >= kVersionV1_2_3) {
		_zoomOffsetX = 0;
		_zoomOffsetY = 0;
		_zoomFactor = 1;
	}

	_zoomActive = false;
	_syncFlag = 0;

	if (_engine->_version >= kVersionV1_2_12) {
		_scrollPosX = 0;
		_scrollPosY = 0;
	}

	_userClipBox = Common::Rect32();

	if (_engine->_version >= kVersionV2_0_7)
		_auxiliaryScrollPos = Common::Point32();

	if (_engine->_version >= kVersionV1_2_12) {
		_scrollBox = Common::Rect32();
		_scrollRegion = _screenRect;
		_backupRect = _screenRect;
	}

	_fillColor = 0;
	_backgroundBitmap = nullptr;

	if (_engine->_version >= kVersionV1_2_12) {
		_tileBackground = nullptr;

		if (_scrollSurface) {
			spriteDibFree(_scrollSurface);
			_scrollSurface = nullptr;
		}
	}

	if (_engine->_version >= kVersionV1_2_7_1 && _engine->_version <= kVersionV1_2_11)
		_rubberBandActive = false;

	if (_engine->_version >= kVersionV2_0_1) {
		spriteResetComposeBuffer();
		return;
	}

	if (_composeBuffer)
		spriteDibFree(_composeBuffer);

	createComposeBuffer();
}

void SpriteLibrary_v1_2::callServiceProc() {
	engine()->spriteServiceProc(_serviceWord);
}

uint16 SpriteLibrary_v1_2::callDebugProc(uint16 sprite) {
	if (!_debugProcSet)
		return 0;

	warning("spriteDebugService UNIMPLEMENTED");
	return 0;
}

uint16 SpriteLibrary_v1_2::spriteCreate(int32 level, const CelReference &cel) {
	uint16 sprite = spriteObjectAlloc(_engine->wrapCoordinate(level));
	if (sprite == 0)
		return 0;

	if (_engine->_version >= kVersionV1_2_7) {
		SpriteObject_v1_2 *created = findSprite(sprite, "spriteCreate");
		if (created)
			created->active = 1;
	}

	if (!cel.bitmap && (cel.id == 0 || _engine->is32Bit()))
		return sprite;

	SpriteObject_v1_2 *object = findSprite(sprite, "spriteCreate");
	if (!object)
		return 0;

	object->forward = true;
	appendFrame(object, cel);

	if (!initSpriteFromFirstCel(sprite)) {
		spriteDestroy(sprite, false, false);
		return 0;
	}

	return sprite;
}

uint16 SpriteLibrary_v1_2::spriteCopy(uint16 sprite) {
	SpriteObject_v1_2 *source = findSprite(sprite, "spriteCopy");
	if (!source)
		return 0;

	uint16 copy = spriteObjectAlloc(source->level);
	if (copy == 0)
		return 0;

	SpriteObject_v1_2 *object = findSprite(copy, "spriteCopy");
	if (!object)
		return 0;

	Common::Array<byte *> duplicate;
	if (!duplicateSpriteData(source->frames, duplicate)) {
		spriteDestroy(copy, false, false);
		return 0;
	}

	*object = *source;
	object->frames = duplicate;
	object->queueStart = nullptr;
	object->queueCurrent = nullptr;
	object->queueEnd = nullptr;

	if (source->queueStart) {
		if (!spriteSetQueue(copy, source->queueStart, _engine->wrapSize((int32)(source->queueEnd - source->queueStart)), source->queueTag)) {
			spriteDestroy(copy, false, false);
			return 0;
		}
	}

	object = findSprite(copy, "spriteCopy");
	if (!object)
		return 0;

	object->visible = false;
	return copy;
}

uint16 SpriteLibrary_v1_2::spriteDestroy(uint16 sprite, bool hideRefresh, bool freeFrames) {
	int16 index = findSpriteIndex(sprite);
	if (index < 0)
		return 0;

	SpriteObject_v1_2 *object = findSprite(sprite, "spriteDestroy");
	if (!object)
		return 0;

	if (object->visible && hideRefresh)
		spriteHide(sprite, true);

	if (freeFrames)
		freeDistinctCelBitmaps(sprite);

	if (_tickNesting != 0 && _tickCursor >= index)
		_tickCursor--;

	cleanupSpriteData(sprite);

	for (uint16 i = index; i < _spriteCount - 1; i++)
		_spriteTable[i] = _spriteTable[i + 1];

	_spriteCount--;
	return 0;
}

bool SpriteLibrary_v1_2::spriteAppendBitmap(uint16 sprite, const CelReference &cel) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteAppendBitmap");
	if (!object)
		return false;

	uint16 count = object->frames.size();
	appendFrame(object, cel);

	if (_engine->_version >= kVersionV1_2_12)
		object->currentFrame = object->frames[0];

	if (count == 0) {
		if (!initSpriteFromFirstCel(sprite)) {
			object = findSprite(sprite, "spriteAppendBitmap");
			if (object) {
				object->frames.pop_back();
				object->frameIds.pop_back();
			}

			return false;
		}

		object = findSprite(sprite, "spriteAppendBitmap");
		if (!object)
			return false;

		object->rangeEnd = 1;
		object->forward = true;
	} else if (object->forward) {
		if ((uint16)(count - object->rangeEnd - 1) == 0)
			object->rangeEnd++;
	} else {
		if ((uint16)(count - object->rangeStart - 1) == 0)
			object->rangeStart++;
	}

	object->animates = (object->rangeStart != object->rangeEnd);
	return true;
}

bool SpriteLibrary_v1_2::spriteAppendBitmaps(uint16 sprite, const CelReference *cels, uint16 count) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteAppendBitmaps");
	if (!object)
		return false;

	uint16 oldCount = object->frames.size();
	if (count == 0 && oldCount == 0) {
		warning("SpriteLibrary_v1_2::spriteAppendBitmaps(): there are no frames to append to a sprite without frames");
		return true;
	}

	if (_engine->_version >= kVersionV1_2_12) {
		if (oldCount != 0)
			object->currentFrame = object->frames[0];
		else
			object->currentFrame = nullptr;
	}

	for (uint16 i = 0; i < count; i++)
		appendFrame(object, cels[i]);

	if (oldCount == 0) {
		if (!initSpriteFromFirstCel(sprite)) {
			object = findSprite(sprite, "spriteAppendBitmaps");
			if (object) {
				for (uint16 i = 0; i < count; i++) {
					object->frames.pop_back();
					object->frameIds.pop_back();
				}
			}

			return false;
		}

		object = findSprite(sprite, "spriteAppendBitmaps");
		if (!object)
			return false;

		object->rangeEnd = (uint16)(count - 1);
		object->forward = true;
	} else if (object->forward) {
		if ((uint16)(oldCount - object->rangeEnd - 1) == 0)
			object->rangeEnd += count;
	} else {
		if ((uint16)(oldCount - object->rangeStart - 1) == 0)
			object->rangeStart += count;
	}

	object->animates = (object->rangeStart != object->rangeEnd);
	return true;
}

void SpriteLibrary_v1_2::spriteReplaceBitmap(uint16 sprite, const CelReference &oldCel, const CelReference &newCel) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteReplaceBitmap");
	if (!object || object->frames.empty())
		return;

	bool replaced = false;
	for (uint16 i = 0; i < object->frames.size(); i++) {
		bool same;
		if (oldCel.bitmap || _engine->is32Bit())
			same = (object->frames[i] == oldCel.bitmap);
		else
			same = (!object->frames[i] && object->frameIds[i] == oldCel.id);

		if (same) {
			object->frames[i] = newCel.bitmap;
			object->frameIds[i] = newCel.id;
			replaced = true;
		}
	}

	if (!replaced)
		return;

	if (object->partCount != 0) {
		bool changed = false;
		if (object->parts) {
			for (uint16 i = 0; i < object->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
				if (oldCel.bitmap && object->parts->parts[i].frame == oldCel.bitmap) {
					object->parts->parts[i].frame = newCel.bitmap;
					changed = true;
				}
			}
		}

		if (!changed)
			return;

		recomputeCelBoxArray(sprite);
	} else {
		if (!oldCel.bitmap || object->currentFrame != oldCel.bitmap)
			return;

		object->currentFrame = newCel.bitmap;
		recomputeSpriteBoundingBox(sprite);
	}

	object = findSprite(sprite, "spriteReplaceBitmap");
	if (!object)
		return;

	object->framePending = false;

	if (_engine->_version >= kVersionV1_2_3_1)
		object->multipartValid = false;

	renderSpriteToSurface(sprite);
}

bool SpriteLibrary_v1_2::spriteGetCell(uint16 sprite, uint32 cel, byte *&bitmap) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteGetCell");
	if (!object)
		return false;

	if (object->frames.size() <= cel)
		return false;

	bitmap = object->frames[cel];
	return true;
}

void SpriteLibrary_v1_2::spriteSetCell(uint16 sprite, uint32 cel) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetCell");
	if (!object)
		return;

	if (object->visible && object->currentFrameIndex <= object->frames.size())
		spriteShow(sprite, cel, true);

	if (object->currentFrameIndex == cel)
		return;

	setSpriteActive(sprite, 1, false);
	object->multipartValid = false;

	if (object->frames.size() <= cel) {
		if (!object->currentFrame) {
			object->nextFrameIndex = object->currentFrameIndex;
			object->framePending = true;
		}
	} else {
		object->nextFrameIndex = cel;
		object->framePending = true;
	}

	if (object->framePending)
		applyFrameChange(sprite);
}

void SpriteLibrary_v1_2::spriteShow(uint16 sprite, int32 frame, bool refresh) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteShow");
	if (!object)
		return;

	uint32 index = _engine->wrapSize(frame);
	if (object->visible && object->currentFrameIndex == index)
		return;

	if (_engine->_version >= kVersionV1_2_7)
		setSpriteActive(sprite, 1, false);

	object->visible = (object->frames.size() != 0);

	if (_engine->_version >= kVersionV1_2_3_1)
		object->multipartValid = false;

	if (object->frames.size() > index) {
		object->nextFrameIndex = index;
		object->framePending = true;
	} else if (_engine->_version >= kVersionV1_2_3_2 && !object->currentFrame) {
		object->nextFrameIndex = object->currentFrameIndex;
		object->framePending = true;
	}

	if (refresh)
		renderSpriteToSurface(sprite);
}

void SpriteLibrary_v1_2::spriteSetPosition(uint16 sprite, int32 x, int32 y, int32 relative) {
	updateSpritePosition(sprite, x, y, (_engine->wrapSize(relative) != 0) ? 1 : 0);
}

void SpriteLibrary_v1_2::spriteOffset(uint16 sprite, int32 deltaX, int32 deltaY) {
	updateSpritePosition(sprite, deltaX, deltaY, 1);

	SpriteObject_v1_2 *object = findSprite(sprite, "spriteOffset");
	if (!object || !object->queueCurrent)
		return;

	byte *command = object->queueCurrent;
	uint16 quadPathOffset = (_engine->_version >= kVersionV1_2_3_1) ? 0x12 : 0x11;
	uint16 linearMoveOffset = (_engine->_version >= kVersionV1_2_6 && _engine->_version < kVersionV2_0) ? 0x10 : 0x0E;

	if (_engine->_version >= kVersionV2_0_2) {
		quadPathOffset = 0x16;
		linearMoveOffset = 0x12;
	}

	if (_engine->is32Bit()) {
		quadPathOffset = 0x24;
		linearMoveOffset = 0x1C;
	}

	uint16 size = queueFieldSize();

	switch (READ_LE_UINT16(command)) {
	case kSprV1_2OpQuadPath:
		addQueueField(command + quadPathOffset, deltaX);
		addQueueField(command + quadPathOffset + size, deltaY);
		addQueueField(command + quadPathOffset + 2 * size, deltaX);
		addQueueField(command + quadPathOffset + 3 * size, deltaY);
		break;

	case kSprV1_2OpLinearMove:
		addQueueField(command + linearMoveOffset, deltaX);
		addQueueField(command + linearMoveOffset + size, deltaY);
		break;

	default:
		break;
	}
}

void SpriteLibrary_v1_2::spriteSetPriority(uint16 sprite, uint16 mode) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetPriority");
	if (!object)
		return;

	if (_engine->is32Bit())
		object->timingMode = (mode != 0) ? 1 : 0;
	else if (_engine->_version >= kVersionV1_2_12)
		object->timingMode = (byte)(mode & 1);
	else
		object->timingMode = (byte)mode;

	object->moveDue = 0;

	if (mode != 0)
		object->frameDue = engine()->getEngineMillis();
	else
		object->frameDue = 0;
}

void SpriteLibrary_v1_2::spriteSetPickMode(uint16 sprite, uint16 flag) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetPickMode");
	if (!object)
		return;

	object->pickWholeBox = ((flag & 0xFF) != 0);
}

void SpriteLibrary_v1_2::spriteSetTopMost(uint16 sprite) {
	int16 index = findSpriteIndex(sprite);
	if (sprite == 0)
		_topmostSprite = 0;

	if (index < 0)
		return;

	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetTopMost");
	if (!object)
		return;

	for (uint16 i = index; i < _spriteCount - 1; i++)
		_spriteTable[i] = _spriteTable[i + 1];

	object->level = (int16)TG_SPR_V1_2_LEVEL_TOPMOST;
	_spriteTable[_spriteCount - 1] = sprite;
	_topmostSprite = _spriteTable[_spriteCount - 1];

	bool framePending = object->framePending;
	object->framePending = false;
	renderSpriteToSurface(sprite);

	object = findSprite(sprite, "spriteSetTopMost");
	if (object)
		object->framePending = framePending;
}

void SpriteLibrary_v1_2::spriteSetLevel(uint16 sprite, int32 level) {
	level = _engine->wrapCoordinate(level);

	int16 index = findSpriteIndex(sprite);
	if (index < 0)
		return;

	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetLevel");
	if (!object)
		return;

	if (_tickNesting != 0 && _tickCursor >= index)
		_tickCursor--;

	memmove(&_spriteTable[index], &_spriteTable[index + 1], (_spriteCount - index - 1) * sizeof(uint16));
	_spriteCount--;

	object->level = level;

	if (_spriteCount == 0) {
		_spriteTable[0] = sprite;
	} else {
		int slot = (int)_spriteCount - 1;
		if (_topmostSprite != 0)
			slot--;

		while (slot >= 0) {
			SpriteObject_v1_2 *other = lookupSprite(_spriteTable[slot]);
			if (other && other->level <= level)
				break;

			slot--;
		}

		slot++;

		uint16 moveCount = _spriteCount - slot;
		if (moveCount != 0) {
			if (_tickNesting != 0 && _tickCursor >= slot)
				_tickCursor++;

			memmove(&_spriteTable[slot + 1], &_spriteTable[slot], moveCount * sizeof(uint16));
		}

		_spriteTable[slot] = sprite;
	}

	_spriteCount++;
}

bool SpriteLibrary_v1_2::spriteSwapOrder(uint16 spriteA, uint16 spriteB, bool onlyIfBAbove, bool refresh) {
	int16 indexA = findSpriteIndex(spriteA);
	int16 indexB = findSpriteIndex(spriteB);
	if (indexA < 0 || indexB < 0)
		return false;

	SpriteObject_v1_2 *objectA = findSprite(spriteA, "spriteSwapOrder");
	SpriteObject_v1_2 *objectB = findSprite(spriteB, "spriteSwapOrder");
	if (!objectA || !objectB || objectA->level != objectB->level)
		return false;

	if (onlyIfBAbove && indexB <= indexA)
		return false;

	uint16 temp = _spriteTable[indexA];
	_spriteTable[indexA] = _spriteTable[indexB];
	_spriteTable[indexB] = temp;

	if (refresh) {
		renderSpriteToSurface(_spriteTable[indexB > indexA ? indexA : indexB]);
		renderSpriteToSurface(_spriteTable[indexB < indexA ? indexA : indexB]);
	}

	return true;
}

void SpriteLibrary_v1_2::spriteTransfer(uint16 source, uint16 destination) {
	SpriteObject_v1_2 *from = lookupSprite(source);
	SpriteObject_v1_2 *to = lookupSprite(destination);

	SpriteLibrary::spriteTransfer(source, destination);

	if (from && to) {
		from->celCacheCount = 0;

		if (_engine->_version >= kVersionV1_2_1)
			from->currentFrame = nullptr;
	}
}

void SpriteLibrary_v1_2::spriteEmptyQueue(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteEmptyQueue");
	if (!object)
		return;

	SpriteLibrary::spriteEmptyQueue(sprite);

	if (_engine->_version >= kVersionV1_2_7)
		object->active = 1;

	object->advancePending = false;
	object->movieFrame = nullptr;
}

void SpriteLibrary_v1_2::spriteGetInfo(uint16 sprite, SpriteInfo_v1_2 &info) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteGetInfo");
	if (!object)
		return;

	info.frames[0] = object->currentFrame;
	info.frameCount = object->currentFrame ? 1 : 0;

	if (object->partCount != 0) {
		if (object->partCount > TG_SPR_V1_2_NUM_SPRITE_PARTS || !object->parts)
			warning("SpriteLibrary_v1_2::spriteGetInfo(): invalid multipart record count %d", object->partCount);

		for (uint16 i = 0; i < object->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS && object->parts; i++)
			info.frames[i] = object->parts->parts[i].frame;

		info.frameCount = object->partCount;
	}

	info.scriptActive = object->scriptActive;
	info.visible = object->visible ? 1 : 0;
	info.x = object->x;
	info.y = object->y;
	info.boundingBox = object->boundingBox;
	info.id = object->id;
	info.currentCommand = object->queueCurrent;
}

bool SpriteLibrary_v1_2::spriteGetBounds(uint16 sprite, Common::Rect32 &bounds) {
	if (sprite == 0)
		return false;

	SpriteObject_v1_2 *object = findSprite(sprite, "spriteGetBounds");
	if (!object)
		return false;

	bounds = object->boundingBox;

	if (_engine->_version >= kVersionV1_2_12 && object->scrollable)
		translateRect(bounds, -_scrollPosX, -_scrollPosY);

	return true;
}

bool SpriteLibrary_v1_2::spriteGetPosition(uint16 sprite, int32 &x, int32 &y) {
	if (sprite == 0)
		return false;

	SpriteObject_v1_2 *object = findSprite(sprite, "spriteGetPosition");
	if (!object)
		return false;

	x = object->x;
	y = object->y;
	return true;
}

int32 SpriteLibrary_v1_2::spriteGetLevel(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteGetLevel");
	if (!object)
		return 0;

	return object->level;
}

Common::Point32 SpriteLibrary_v1_2::spriteGetAuxiliaryScrollPos() const {
	return _auxiliaryScrollPos;
}

void SpriteLibrary_v1_2::spriteSetAuxiliaryScrollPos(const Common::Point32 &position) {
	_auxiliaryScrollPos = position;
}

void SpriteLibrary_v1_2::spriteOffsetAuxiliaryScrollPos(int32 deltaX, int32 deltaY) {
	_auxiliaryScrollPos.x += deltaX;
	_auxiliaryScrollPos.y += deltaY;
}

int32 SpriteLibrary_v1_2::spriteGetUserData(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteGetUserData");
	if (!object)
		return 0;

	return object->userData;
}

int32 SpriteLibrary_v1_2::spriteSetUserData(uint16 sprite, int32 data) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetUserData");
	if (!object)
		return 0;

	int32 previous = object->userData;
	object->userData = data;
	return previous;
}

void SpriteLibrary_v1_2::spriteSetBoundsProc(uint16 sprite, SpriteBoundsProcedure *procedure) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetBoundsProc");
	if (!object)
		return;

	object->boundsProc = procedure;
}

uint16 SpriteLibrary_v1_2::spriteIsVisible(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteIsVisible");
	if (!object)
		return 0;

	return object->visible ? 1 : 0;
}

void SpriteLibrary_v1_2::spriteSetBackground(byte *background, bool noClear, uint16 colorWord, Common::Rect32 *outClipRect) {
	_backgroundBitmap = nullptr;

	if (_engine->_version >= kVersionV1_2_12) {
		if (_tileBackground) {
			spriteResetComposeBuffer();
			_tileBackground = nullptr;
		}

		if (_scrollSurface) {
			spriteDibFree(_scrollSurface);
			_scrollSurface = nullptr;
		}
	}

	_fillColor = 0;

	if (_engine->_version < kVersionV1_2_12 || !_directMode) {
		if (noClear)
			_fillColor = TG_SPR_V1_2_FILL_NONE;
		else if (background)
			_backgroundBitmap = background;
		else
			_fillColor = colorWord & 0xFF;
	}

	computeClipRect();

	if (outClipRect)
		*outClipRect = _clipRect;
}

void SpriteLibrary_v1_2::spriteSetScreenSize() {
	Display *display = engine()->display();
	int32 screenWidth = _engine->wrapCoordinate(display->width());
	int32 screenHeight = _engine->wrapCoordinate(display->height());

	_screenRect.left = _engine->wrapCoordinate((1 - screenWidth) / 2);
	_screenRect.top = _engine->wrapCoordinate((1 - screenHeight) / 2);
	_screenRect.right = _engine->wrapCoordinate(_screenRect.left + screenWidth);
	_screenRect.bottom = _engine->wrapCoordinate(_screenRect.top + screenHeight);

	display->setViewportOrigin((int16)(screenWidth / 2), (int16)(screenHeight / 2));

	spriteSetBackground(nullptr, true, 0, nullptr);
}

void SpriteLibrary_v1_2::spriteSetClipBox(const Common::Rect32 *box) {
	if (box) {
		_userClipBox = *box;

		if (_engine->_version >= kVersionV1_2_7_3 && _engine->_version != kVersionV1_2_8) {
			if (_userClipBox.left < _userClipBox.right && _userClipBox.top < _userClipBox.bottom) {
				_userClipBox.right = _engine->wrapCoordinate(_userClipBox.right + 1);
				_userClipBox.bottom = _engine->wrapCoordinate(_userClipBox.bottom + 1);
			}
		} else {
			_clipRect = _userClipBox;
		}
	} else {
		_userClipBox = Common::Rect32();
	}

	computeClipRect();
}

bool SpriteLibrary_v1_2::spriteSetZoom(uint16 factor, int32 panX, int32 panY) {
	bool previous = _zoomActive;

	_zoomOffsetX = _engine->wrapCoordinate(panX * _engine->wrapCoordinate(factor) - 1);
	_zoomOffsetY = _engine->wrapCoordinate(panY * _engine->wrapCoordinate(factor) - 1);
	_zoomFactor = factor;

	_zoomActive = (factor != 0 && (factor != 1 || panX != 0 || panY != 0));

	if (_engine->_version >= kVersionV1_2_3 && !_zoomActive) {
		_zoomOffsetX = 0;
		_zoomOffsetY = 0;
		_zoomFactor = 1;
	}

	return _zoomActive != previous;
}

void SpriteLibrary_v1_2::spriteSetStretch(int32 flag) {
	if (_engine->is32Bit())
		_stretch = (flag != 0);
	else
		_stretch = ((flag & 0xFF) != 0);
}

void SpriteLibrary_v1_2::spriteSetNoComposeBackground(bool flag) {
	_noComposeBackground = flag;
}

void SpriteLibrary_v1_2::spriteSetMessageProc(bool set) {
	_messageProcSet = set;
}

void SpriteLibrary_v1_2::spriteSetServiceProc(bool set, uint16 serviceWord) {
	_serviceProcSet = set;
	_serviceWord = serviceWord;
}

void SpriteLibrary_v1_2::spriteSetMovieProc(bool set) {
	_movieProcSet = set;
}

void SpriteLibrary_v1_2::spriteSetStreamProc(bool set) {
	_streamProcSet = set;
}

void SpriteLibrary_v1_2::spriteSetDebugProc(bool set) {
	_debugProcSet = set;
}

void SpriteLibrary_v1_2::spriteSetQueueDoneProc(bool enabled) {
	_queueDoneProcSet = enabled;
}

uint16 SpriteLibrary_v1_2::spriteSetSendMsg(int32 flag) {
	uint16 previous = _hostEventsSuppressed ? 0 : 1;
	_hostEventsSuppressed = (_engine->wrapSize(flag) == 0);
	return previous;
}

void SpriteLibrary_v1_2::spriteSetVarTable(const VariableTable_v1_2 *table) {
	_variableTable = table;
}

void SpriteLibrary_v1_2::spriteSetSync(int32 flag) {
	flag = _engine->wrapSize(flag);

	if (flag == 0 && _syncFlag == 0)
		return;

	_syncFlag = flag;

	if (_syncFlag == 0)
		renderRect(_clipRect);
}

byte *SpriteLibrary_v1_2::callStreamProc(uint16 sprite, int32 id, uint16 release) {
	if (!_streamProcSet)
		return nullptr;

	SpriteObject_v1_2 *object = findSprite(sprite, "callStreamProc");
	if (!object)
		return nullptr;

	if (_engine->_version >= kVersionV1_2_1)
		_inHostCallback = true;

	object->scriptActive = 0;
	object->inCallback = true;

	byte *result = engine()->spriteBitmapProvider(id, release != 0);

	if (_engine->_version >= kVersionV1_2_1)
		_inHostCallback = false;

	if (currentTickSprite() != sprite && findSpriteIndex(sprite) == -1)
		return nullptr;

	object = lookupSprite(sprite);
	if (!object || !object->inCallback)
		return nullptr;

	object->scriptActive = 1;
	object->inCallback = false;
	return result;
}

byte *SpriteLibrary_v1_2::getCelBitmap(int32 id, uint16 sprite) {
	byte *bitmap = findBitmapInCelCache(id, sprite);
	if (bitmap)
		return bitmap;

	bitmap = callStreamProc(sprite, id, 0);
	if (!bitmap)
		return nullptr;

	if (addBitmapToCelCache(sprite, bitmap, id))
		return bitmap;

	releaseCachedBitmap(sprite, id);
	return nullptr;
}

byte *SpriteLibrary_v1_2::findBitmapInCelCache(int32 id, uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "findBitmapInCelCache");
	if (!object || object->celCacheCount == 0 || !object->celCache)
		return nullptr;

	CelReference *entries = object->celCache->entries;
	for (uint16 i = 0; i < object->celCacheCount; i++) {
		if (entries[i].id != id)
			continue;

		CelReference found = entries[i];
		for (uint16 j = i; j > 0; j--)
			entries[j] = entries[j - 1];

		entries[0] = found;
		return found.bitmap;
	}

	return nullptr;
}

bool SpriteLibrary_v1_2::addBitmapToCelCache(uint16 sprite, byte *bitmap, int32 id) {
	SpriteObject_v1_2 *object = findSprite(sprite, "addBitmapToCelCache");
	if (!object)
		return false;

	uint16 cacheSize = (_engine->_version >= kVersionV1_2_1) ? TG_SPR_V1_2_1_CEL_CACHE_SIZE : TG_SPR_V1_2_CEL_CACHE_SIZE;

	if (!object->celCache)
		object->celCache = CelCacheBlockPtr(new CelCacheBlock());

	if (object->celCacheCount >= cacheSize) {
		releaseCachedBitmap(sprite, object->celCache->entries[cacheSize - 1].id);

		object = findSprite(sprite, "addBitmapToCelCache");
		if (!object)
			return false;

		object->celCacheCount--;
	}

	CelReference *entries = object->celCache->entries;
	if (object->celCacheCount != 0) {
		for (uint16 j = cacheSize - 1; j > 0; j--)
			entries[j] = entries[j - 1];
	}

	entries[0] = CelReference(bitmap, id);
	object->celCacheCount++;
	return true;
}

void SpriteLibrary_v1_2::releaseCachedBitmap(uint16 sprite, int32 id) {
	callStreamProc(sprite, id, 1);
}

void SpriteLibrary_v1_2::releaseAllCachedBitmaps(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "releaseAllCachedBitmaps");
	if (!object)
		return;

	uint16 i = 0;
	while (i < object->celCacheCount && object->celCache) {
		callStreamProc(sprite, object->celCache->entries[i].id, 1);

		object = lookupSprite(sprite);
		if (!object)
			return;

		i++;
	}

	object->celCacheCount = 0;
}

SpriteLibrary_v1_2_4::SpriteLibrary_v1_2_4(TopgunEngine_v1_2 *engine) : SpriteLibrary_v1_2(engine) {
	for (int i = 0; i < TG_DISPLAY_NUM_PALETTE_ENTRIES; i++) {
		_shadowColorTable[i] = (byte)i;
		_hiliteColorTable[i] = (byte)i;
	}
}

SpriteLibrary_v1_2_4::~SpriteLibrary_v1_2_4() {
}

void SpriteLibrary_v1_2_4::spriteHide(uint16 sprite, bool refresh) {
	SpriteLibrary::spriteHide(sprite, refresh);

	SpriteObject_v1_2 *object = lookupSprite(sprite);
	if (object)
		object->multipartValid = false;
}

void SpriteLibrary_v1_2_4::spriteBreakLoops(uint16 sprite, uint16 flag) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteBreakLoops");
	if (!object)
		return;

	if (_engine->_version < kVersionV1_2_4)
		object->loopsDisabled = true;
	else if (_engine->is32Bit())
		object->loopsDisabled = (flag != 0);
	else if (_engine->_version >= kVersionV1_2_12)
		object->loopsDisabled = ((flag & 1) != 0);
	else
		object->loopsDisabled = ((flag & 0xFF) != 0);
}

void SpriteLibrary_v1_2_4::spriteSetPickMode(uint16 sprite, uint16 wholeBox, uint16 pickInvisible) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetPickMode");
	if (!object)
		return;

	if (_engine->is32Bit())
		object->pickWholeBox = (wholeBox != 0);
	else if (_engine->_version >= kVersionV1_2_12)
		object->pickWholeBox = ((wholeBox & 1) != 0);
	else
		object->pickWholeBox = ((wholeBox & 0xFF) != 0);

	if (_engine->_version >= kVersionV1_2_9)
		object->pickMode = pickInvisible;
	else if (_engine->_version >= kVersionV1_2_3_3)
		object->pickInvisible = ((pickInvisible & 0xFF) != 0);
}

void SpriteLibrary_v1_2_4::pauseResumeSprite(uint16 sprite, bool pause) {
	SpriteObject_v1_2 *object = findSprite(sprite, "pauseResumeSprite");
	if (!object)
		return;

	if (pause == object->paused)
		return;

	uint32 now = engine()->getEngineMillis();
	if (pause)
		object->pauseTime = now;
	else
		object->frameDue += now - object->pauseTime;

	object->paused = pause;
}

void SpriteLibrary_v1_2_4::spritePause(uint16 sprite, uint16 flag) {
	bool pause = (flag != 0);

	if (sprite != 0) {
		pauseResumeSprite(sprite, pause);
		return;
	}

	for (uint16 i = 0; i < _spriteCount; i++)
		pauseResumeSprite(_spriteTable[i], pause);
}

void SpriteLibrary_v1_2_4::spriteSkipMessage(uint16 sprite, uint16 count) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSkipMessage");
	if (!object)
		return;

	while (count != 0) {
		count--;

		object->queueCurrent = nextQueueRecordWithLoops(sprite);
		if (!object->queueCurrent)
			break;
	}
}

int32 SpriteLibrary_v1_2_4::spriteGetExtraId(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteGetExtraId");
	if (!object)
		return 0;

	return object->extraId;
}

void SpriteLibrary_v1_2_4::spriteSetExtraId(uint16 sprite, int32 extraId) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetExtraId");
	if (!object)
		return;

	object->extraId = extraId;
}

int32 SpriteLibrary_v1_2_4::spriteGetNumCels(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteGetNumCels");
	if (!object)
		return 0;

	return _engine->wrapSize(object->frames.size());
}

void SpriteLibrary_v1_2_4::spriteSetSpriteClipBox(uint16 sprite, const Common::Rect32 *box) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetSpriteClipBox");
	if (!object)
		return;

	if (box && box->right > box->left && box->bottom > box->top) {
		object->hasClipBox = true;
		object->clipBox = *box;
	} else {
		object->hasClipBox = false;
		object->clipBox = Common::Rect32();
	}
}

void SpriteLibrary_v1_2_4::spriteGetInfo(uint16 sprite, SpriteInfo_v1_2_4 &info) {
	SpriteLibrary_v1_2::spriteGetInfo(sprite, info);

	SpriteObject_v1_2 *object = lookupSprite(sprite);
	if (!object)
		return;

	info.rangeStart = object->rangeStart;
	info.rangeEnd = object->rangeEnd;
	info.nextFrame = object->nextFrameIndex;
	info.forward = object->forward ? 1 : 0;
}

uint16 SpriteLibrary_v1_2_4::spriteIsValid(uint16 sprite) {
	return (findSpriteIndex(sprite) >= 0) ? 1 : 0;
}

Common::Point32 SpriteLibrary_v1_2_4::spriteLinePoint(int32 step, int32 total, int32 x0, int32 y0, int32 x1, int32 y1) {
	return computeLinePoint(step, total, x0, y0, x1, y1);
}

Common::Point32 SpriteLibrary_v1_2_4::spriteCurvePoint(int32 step, int32 steps, int32 x0, int32 y0, int32 viaX, int32 viaY, int32 endX, int32 endY) {
	return computeQuadCurvePoint(step, steps, x0, y0, viaX, viaY, endX, endY);
}

void SpriteLibrary_v1_2_4::spriteSetColorMap(uint16 sprite, const byte *colorMap) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetColorMap");
	if (!object)
		return;

	object->colorMap = colorMap;
}

void SpriteLibrary_v1_2_4::spriteSetSpotColor(byte color) {
	_spotColor = color;
}

uint16 SpriteLibrary_v1_2_4::findSpriteById(int32 id) {
	for (uint16 i = 0; i < _spriteCount; i++) {
		SpriteObject_v1_2 *object = lookupSprite(_spriteTable[i]);
		if (object && object->id == id)
			return _spriteTable[i];
	}

	return 0;
}

void SpriteLibrary_v1_2_4::moveSpriteInOrder(uint16 sprite, uint16 other, int32 above) {
	int16 index = findSpriteIndex(sprite);
	if (index < 0)
		return;

	SpriteObject_v1_2 *object = findSprite(sprite, "moveSpriteInOrder");
	if (!object)
		return;

	int32 slot;
	if (other != 0) {
		slot = findSpriteIndex(other);
		if (slot < 0)
			return;

		if (above != 0 && slot < index)
			slot++;
		else if (above == 0 && slot > index)
			slot--;
	} else if (above != 0) {
		if (_spriteCount - 1 == index)
			return;

		slot = index + 1;
	} else {
		if (index == 0)
			return;

		slot = index - 1;
	}

	SpriteObject_v1_2 *occupant = findSprite(_spriteTable[slot], "moveSpriteInOrder");
	if (!occupant)
		return;

	if (above != 0 && _topmostSprite == _spriteTable[slot])
		_topmostSprite = sprite;

	object->level = occupant->level;

	if (slot >= index) {
		if (_tickNesting != 0 && _tickCursor > index && _tickCursor <= slot)
			_tickCursor--;

		memmove(&_spriteTable[index], &_spriteTable[index + 1], (slot - index) * sizeof(uint16));
	} else {
		if (_tickNesting != 0 && _tickCursor >= slot && _tickCursor < index)
			_tickCursor++;

		memmove(&_spriteTable[slot + 1], &_spriteTable[slot], (index - slot) * sizeof(uint16));
	}

	_spriteTable[slot] = sprite;
}

} // End of namespace Topgun
