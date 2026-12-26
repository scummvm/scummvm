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
#include "common/endian.h"
#include "common/textconsole.h"
#include "common/util.h"
#include "graphics/screen.h"

#include "topgun/display.h"
#include "topgun/libraries/sprite/sprite_v1_2_4.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v1_2_4.h"

namespace Topgun {

bool SpriteLibrary_v1_2::intersectRectLocal(const Common::Rect32 &first, const Common::Rect32 &second, Common::Rect32 &result) {
	int32 left = MAX(first.left, second.left);
	int32 right = MIN(first.right, second.right);
	if (left >= right)
		return false;

	int32 top = MAX(first.top, second.top);
	int32 bottom = MIN(first.bottom, second.bottom);
	if (top >= bottom)
		return false;

	result.left = left;
	result.top = top;
	result.right = right;
	result.bottom = bottom;
	return true;
}

void SpriteLibrary_v1_2::unionRectLocal(const Common::Rect32 &first, const Common::Rect32 &second, Common::Rect32 &result) {
	int32 left = MIN(first.left, second.left);
	int32 right = MAX(first.right, second.right);
	int32 top = MIN(first.top, second.top);
	int32 bottom = MAX(first.bottom, second.bottom);

	result.left = left;
	result.top = top;
	result.right = right;
	result.bottom = bottom;
}

const byte *SpriteLibrary_v1_2::bitmapPixels(const byte *bitmap) const {
	return bitmap + READ_LE_UINT16(bitmap);
}

byte *SpriteLibrary_v1_2::bitmapPixels(byte *bitmap) const {
	return bitmap + READ_LE_UINT16(bitmap);
}

uint32 SpriteLibrary_v1_2::bitmapFlags(const byte *bitmap) const {
	if (_engine->is32Bit())
		return READ_LE_UINT32(bitmap + TG_SPR_V2_0_6_BITMAP_FLAGS_OFFSET);

	return READ_LE_UINT16(bitmap + TG_SPR_V1_2_6_BITMAP_FLAGS_OFFSET);
}

byte *SpriteLibrary_v1_2::spriteDibCreate(int32 width, int32 height, uint16 flags) {
	int32 pitch = _engine->wrapSize(width + 3) & ~3;
	uint32 size = (uint32)pitch * height + bitmapHeaderSize();

	byte *bitmap = engine()->utilsLibrary()->tgMalloc(size, flags);
	if (!bitmap)
		return nullptr;

	memset(bitmap, 0, bitmapHeaderSize());
	if (_engine->is32Bit()) {
		WRITE_LE_UINT32(bitmap, TG_SPR_V2_0_6_BITMAP_HEADER_SIZE);
		WRITE_LE_UINT32(bitmap + TG_SPR_V2_0_6_BITMAP_WIDTH_OFFSET, (uint32)width);
		WRITE_LE_UINT32(bitmap + TG_SPR_V2_0_6_BITMAP_PITCH_OFFSET, (uint32)pitch);
		WRITE_LE_UINT32(bitmap + TG_SPR_V2_0_6_BITMAP_HEIGHT_OFFSET, (uint32)height);
		return bitmap;
	}

	WRITE_LE_UINT16(bitmap, TG_SPR_V1_2_BITMAP_HEADER_SIZE);
	WRITE_LE_UINT16(bitmap + TG_SPR_BITMAP_WIDTH_OFFSET, (uint16)width);
	WRITE_LE_UINT16(bitmap + TG_SPR_V1_2_BITMAP_PITCH_OFFSET, (uint16)pitch);
	WRITE_LE_UINT16(bitmap + TG_SPR_BITMAP_HEIGHT_OFFSET, (uint16)height);
	return bitmap;
}

void SpriteLibrary_v1_2::spriteDibBlit(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 mode) {
	if (!destination || !source)
		return;

	switch (mode) {
	case 0:
		blitOpaqueRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, 0);
		break;

	case 1:
		blitDibDiffRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, 0);
		break;

	case 2:
		blitTransparentRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, 0);
		break;

	default:
		break;
	}
}

void SpriteLibrary_v1_2::spriteDibDiff(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) {
	if (!destination || !source) {
		warning("SpriteLibrary_v1_2::spriteDibDiff(): a bitmap is missing");
		return;
	}

	blitDibDiffRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, 0);
}

void SpriteLibrary_v1_2::spriteDibMerge(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) {
	if (!destination || !source) {
		warning("SpriteLibrary_v1_2::spriteDibMerge(): a bitmap is missing");
		return;
	}

	blitTransparentRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, 0);
}

void SpriteLibrary_v1_2::spriteDibSet(byte *bitmap, int32 x, int32 y, int32 width, int32 height, uint16 color) {
	if (!bitmap) {
		warning("SpriteLibrary_v1_2::spriteDibSet(): the bitmap is missing");
		return;
	}

	fillBitmapByte(bitmap, x, y, width, height, color);
}

void SpriteLibrary_v1_2::spriteCopyRect(Common::Rect32 &rect, byte *destination, const byte *source) {
	if (!source || !destination)
		return;

	int32 sourceWidth = _engine->wrapCoordinate(bitmapWidth(source));
	int32 sourceHeight = _engine->wrapCoordinate(bitmapHeight(source));

	if (sourceWidth < rect.right)
		rect.right = sourceWidth;

	if (sourceHeight < rect.bottom)
		rect.bottom = sourceHeight;

	int32 width = _engine->wrapCoordinate(rect.right - rect.left);
	int32 height = _engine->wrapCoordinate(rect.bottom - rect.top);
	if (width <= 0 || height <= 0)
		return;

	blitOpaqueRect(destination, source, width, height, rect.left, rect.top, rect.left, rect.top, 0);
}

bool SpriteLibrary_v1_2::blitSetupRaw(byte *destination, const byte *source, int32 &width, int32 &height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, BlitSetup_v1_2 &setup) {
	int32 sourceWidth = bitmapWidth(source);
	int32 sourcePitch = bitmapPitch(source);
	int32 sourceHeight = bitmapHeight(source);
	int32 destinationWidth = bitmapWidth(destination);
	int32 destinationPitch = bitmapPitch(destination);
	int32 destinationHeight = bitmapHeight(destination);

	bool inside = (destinationX >= 0 && destinationY >= 0 && sourceX >= 0 && sourceY >= 0 &&
	               destinationX + width <= destinationWidth && destinationY + height <= destinationHeight &&
	               sourceX + width <= sourceWidth && sourceY + height <= sourceHeight);

	if (!inside) {
		warning("SpriteLibrary_v1_2::blitSetupRaw(): the rectangle is outside the bitmaps");

		if (destinationX < 0 || destinationY < 0 || sourceX < 0 || sourceY < 0)
			return false;

		int availableWidth = MIN(sourceWidth - sourceX, destinationWidth - destinationX);
		int availableHeight = MIN(sourceHeight - sourceY, destinationHeight - destinationY);
		if (availableWidth <= 0 || availableHeight <= 0)
			return false;

		width = MIN((int)width, availableWidth);
		height = MIN((int)height, availableHeight);
	}

	bool mirror = ((flags & 0xFF) != 0);

	int32 sourceStride;
	int32 sourceRow;
	bool unflipped = (_engine->_version >= kVersionV1_2_3_1) ?((flags & TG_SPR_V1_2_3_1_FLIP_FLAG_MASK) == 0) : (((flags >> 8) & 0xFF) == source[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET]);

	if (unflipped) {
		sourceRow = _engine->wrapSize(sourceHeight - sourceY - height);
		sourceStride = sourcePitch;
	} else {
		sourceRow = _engine->wrapSize(sourceY + height - 1);
		sourceStride = -(int32)sourcePitch;
	}

	int32 sourceOffset = (int32)((uint32)sourceRow * sourcePitch);
	if (mirror)
		sourceOffset += (int32)sourceWidth - sourceX;
	else
		sourceOffset += sourceX;

	setup.source = bitmapPixels(source) + sourceOffset;

	bool topDown;
	if (_engine->_version >= kVersionV1_2_6)
		topDown = ((bitmapFlags(destination) & TG_SPR_V1_2_6_BITMAP_TOP_DOWN_FLAG) != 0);
	else
		topDown = (destination[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET] != 0);

	int32 destinationStride;
	int32 destinationRow;
	if (!topDown) {
		destinationRow = _engine->wrapSize(destinationHeight - destinationY - height);
		destinationStride = destinationPitch;
	} else {
		destinationRow = _engine->wrapSize(destinationY + height - 1);
		destinationStride = -(int32)destinationPitch;
	}

	setup.destination = bitmapPixels(destination) + (int32)((uint32)destinationRow * destinationPitch) + destinationX;

	if (mirror)
		setup.sourceSkip = sourceStride + width;
	else
		setup.sourceSkip = sourceStride - width;

	setup.destinationSkip = destinationStride - width;
	return true;
}

void SpriteLibrary_v1_2::blitOpaqueRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	if (width == 0 || height == 0)
		return;

	BlitSetup_v1_2 setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	for (int32 row = 0; row < height; row++) {
		memmove(setup.destination, setup.source, width);
		setup.destination += width;
		setup.source += width;
		setup.destination += setup.destinationSkip;
		setup.source += setup.sourceSkip;
	}
}

void SpriteLibrary_v1_2::blitDibDiffRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	if (width == 0 || height == 0)
		return;

	if (_engine->_version >= kVersionV1_2_6 && isRleBitmap(source))
		return;

	BlitSetup_v1_2 setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	for (int32 row = 0; row < height; row++) {
		for (int32 column = 0; column < width; column++) {
			if (setup.destination[column] == TG_SPR_V1_2_OPAQUE_FILL_BYTE)
				setup.destination[column] = setup.source[column];
		}

		setup.destination += width;
		setup.source += width;
		setup.destination += setup.destinationSkip;
		setup.source += setup.sourceSkip;
	}
}

void SpriteLibrary_v1_2::blitTransparentRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	if (width == 0 || height == 0)
		return;

	BlitSetup_v1_2 setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	bool mirror = ((flags & 1) != 0);

	for (int32 row = 0; row < height; row++) {
		for (int32 column = 0; column < width; column++) {
			byte pixel = mirror ? setup.source[-1 - (int32)column] : setup.source[column];
			if (pixel != 0)
				setup.destination[column] = pixel;
		}

		setup.destination += width;
		setup.source += mirror ? -(int32)width : (int32)width;
		setup.destination += setup.destinationSkip;
		setup.source += setup.sourceSkip;
	}
}

void SpriteLibrary_v1_2::blitMaskedRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	if (width == 0 || height == 0)
		return;

	BlitSetup_v1_2 setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	bool mirror = ((flags & 1) != 0);

	for (int32 row = 0; row < height; row++) {
		for (int32 column = 0; column < width; column++) {
			byte pixel = mirror ? setup.source[-1 - (int32)column] : setup.source[column];
			if (pixel != 0 && setup.destination[column] != 0)
				setup.destination[column] = pixel;
		}

		setup.destination += width;
		setup.source += mirror ? -(int32)width : (int32)width;
		setup.destination += setup.destinationSkip;
		setup.source += setup.sourceSkip;
	}
}

uint16 SpriteLibrary_v1_2::blitPixelOverlapTest(byte *first, const byte *second, int32 width, int32 height, int32 firstX, int32 firstY, int32 secondX, int32 secondY, uint16 flags) {
	if (width == 0 || height == 0)
		return 0;

	BlitSetup_v1_2 setup;
	if (!blitSetupRaw(first, second, width, height, firstX, firstY, secondX, secondY, flags, setup))
		return 0;

	bool mirror = ((flags & 1) != 0);

	for (int32 row = 0; row < height; row++) {
		for (int32 column = 0; column < width; column++) {
			byte pixel = mirror ? setup.source[-1 - (int32)column] : setup.source[column];
			if (pixel != 0 && setup.destination[column] != 0)
				return 1;
		}

		setup.destination += width;
		setup.source += mirror ? -(int32)width : (int32)width;
		setup.destination += setup.destinationSkip;
		setup.source += setup.sourceSkip;
	}

	return 0;
}

uint16 SpriteLibrary_v1_2::getBitmapPixel(const byte *bitmap, int32 x, int32 y, uint16 flip) {
	int32 pitch = READ_LE_UINT16(bitmap + TG_SPR_V1_2_BITMAP_PITCH_OFFSET);
	int32 height = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HEIGHT_OFFSET);

	int32 row;
	if (bitmap[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET] == 0)
		row = _engine->wrapSize(height - y - 1);
	else
		row = _engine->wrapSize(y);

	int32 column = _engine->wrapSize(((flip & 1) != 0) ? pitch - x : x);

	uint32 offset = (uint32)row * pitch + column;
	if (offset >= (uint32)pitch * height) {
		warning("SpriteLibrary_v1_2::getBitmapPixel(): the pixel is outside the bitmap");
		return 0;
	}

	return bitmapPixels(bitmap)[offset];
}

void SpriteLibrary_v1_2::fillBitmapByte(byte *bitmap, int32 x, int32 y, int32 width, int32 height, uint16 color) {
	int32 pitch = bitmapPitch(bitmap);
	int32 rowCount = bitmapHeight(bitmap);

	bool topDown;
	if (_engine->_version >= kVersionV1_2_6)
		topDown = ((bitmapFlags(bitmap) & TG_SPR_V1_2_6_BITMAP_TOP_DOWN_FLAG) != 0);
	else
		topDown = (bitmap[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET] != 0);

	int32 row;
	if (!topDown)
		row = _engine->wrapSize(rowCount - y - height);
	else
		row = _engine->wrapSize(y);

	if (x < 0 || (uint32)row + height > (uint32)rowCount || (uint32)x + width > (uint32)pitch) {
		warning("SpriteLibrary_v1_2::fillBitmapByte(): the rectangle is outside the bitmap");
		return;
	}

	byte *destination = bitmapPixels(bitmap) + (uint32)row * pitch + x;
	for (int32 i = 0; i < height; i++) {
		memset(destination, color & 0xFF, width);
		destination += pitch;
	}
}

bool SpriteLibrary_v1_2::ensureComposeBufferSize(int32 width, int32 height) {
	int32 pitch = _engine->wrapSize(width + 3) & ~3;
	uint32 size = (uint32)pitch * height + bitmapHeaderSize();

	if (_engine->_version < kVersionV1_2_6)
		_composeBuffer[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET] = 0;

	if (_engine->is32Bit()) {
		WRITE_LE_UINT32(_composeBuffer + TG_SPR_V2_0_6_BITMAP_WIDTH_OFFSET, (uint32)width);
		WRITE_LE_UINT32(_composeBuffer + TG_SPR_V2_0_6_BITMAP_PITCH_OFFSET, (uint32)pitch);
		WRITE_LE_UINT32(_composeBuffer + TG_SPR_V2_0_6_BITMAP_HEIGHT_OFFSET, (uint32)height);
	} else {
		WRITE_LE_UINT16(_composeBuffer + TG_SPR_BITMAP_WIDTH_OFFSET, (uint16)width);
		WRITE_LE_UINT16(_composeBuffer + TG_SPR_V1_2_BITMAP_PITCH_OFFSET, (uint16)pitch);
		WRITE_LE_UINT16(_composeBuffer + TG_SPR_BITMAP_HEIGHT_OFFSET, (uint16)height);
	}

	if (size > _composeBufferCapacity) {
		byte *grown = engine()->utilsLibrary()->tgRealloc(_composeBuffer, size, 0);
		if (!grown)
			return false;

		_composeBuffer = grown;
		_composeBufferCapacity = size;
	}

	return true;
}

bool SpriteLibrary_v1_2::renderRect(const Common::Rect32 &rect) {
	if (_syncFlag != 0)
		return true;

	Common::Rect32 visible;
	if (!intersectRectLocal(rect, _clipRect, visible))
		return true;

	if (_engine->_version >= kVersionV2_0_4 && _stretch) {
		visible.left -= 2;
		visible.top -= 2;
		visible.right += 2;
		visible.bottom += 2;
		intersectRectLocal(visible, _clipRect, visible);
	}

	if (!_composeBuffer) {
		warning("SpriteLibrary_v1_2::renderRect(): the compose buffer does not exist");
		return false;
	}

	int32 width = _engine->wrapSize(visible.right - visible.left);
	int32 height = _engine->wrapSize(visible.bottom - visible.top);
	if (!ensureComposeBufferSize(width, height))
		return false;

	if (_engine->_version >= kVersionV1_2_7_1 && _engine->_version <= kVersionV1_2_11 && _rubberBandActive)
		rubberBandRepaint(visible);

	if (!_noComposeBackground) {
		if (_scrollSurface)
			blitOpaqueRect(_composeBuffer, _scrollSurface, width, height, 0, 0, _engine->wrapCoordinate(visible.left + _scrollX), _engine->wrapCoordinate(visible.top + _scrollY), 0);
		else if (_backgroundBitmap)
			blitOpaqueRect(_composeBuffer, _backgroundBitmap, width, height, 0, 0, _engine->wrapCoordinate(visible.left - _scrollPosX + _scrollX), _engine->wrapCoordinate(visible.top - _scrollPosY + _scrollY), 0);
		else if (_fillColor != TG_SPR_V1_2_FILL_NONE)
			fillBitmapByte(_composeBuffer, 0, 0, width, height, _fillColor);
	}

	compositeSpritesInRect(visible);
	blitSpriteToScreen(visible.left, visible.top, _composeBuffer);

	if (_engine->_version >= kVersionV1_2_7_1 && _engine->_version <= kVersionV1_2_11 && _rubberBandActive)
		rubberBandRepaint(visible);

	return true;
}

bool SpriteLibrary_v1_2::repaintUnionOfCurrentAndPreviousRect(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "repaintUnionOfCurrentAndPreviousRect");
	if (!object)
		return false;

	Common::Rect32 combined;
	unionRectLocal(object->boundingBox, object->previousBox, combined);
	return renderRect(combined);
}

void SpriteLibrary_v1_2::compositeSpritesInRect(const Common::Rect32 &rect) {
	for (uint16 i = 0; i < _spriteCount; i++) {
		uint16 handle = _spriteTable[i];
		SpriteObject_v1_2 *object = findSprite(handle, "compositeSpritesInRect");
		if (!object || !object->visible)
			continue;

		if (_engine->_version >= kVersionV2_0_1 && _engine->_version < kVersionV2_0_4 && object->level < TG_SPR_V2_0_1_LOWEST_DRAWN_LEVEL)
			continue;

		Common::Rect32 common;
		if (!intersectRectLocal(rect, object->boundingBox, common))
			continue;

		if (object->partCount != 0) {
			compositeSpritePartsIntoBuffer(handle, rect);
			continue;
		}

		if (!object->currentFrame) {
			warning("SpriteLibrary_v1_2::compositeSpritesInRect(): the sprite has no frame");
			continue;
		}

		if (_engine->_version >= kVersionV1_2_12) {
			if (object->scrollable && !intersectRectLocal(common, _scrollRegion, common))
				continue;

			if (object->hasClipBox && !intersectRectLocal(common, object->clipBox, common))
				continue;
		}

		int32 width = _engine->wrapSize(common.right - common.left);
		int32 height = _engine->wrapSize(common.bottom - common.top);
		int32 destinationX = _engine->wrapCoordinate(common.left - rect.left);
		int32 destinationY = _engine->wrapCoordinate(common.top - rect.top);
		int32 sourceX = _engine->wrapCoordinate(common.left - object->boundingBox.left);
		int32 sourceY = _engine->wrapCoordinate(common.top - object->boundingBox.top);

		bool masked = (_bkgTransparent && handle != _topmostSprite);
		if (_engine->_version >= kVersionV2_0_4) {
			SpriteLibrary_v1_2_4 *library = static_cast<SpriteLibrary_v1_2_4 *>(this);
			if (masked)
				library->blitColorMapMaskedRect(_composeBuffer, object->currentFrame, width, height, destinationX, destinationY, sourceX, sourceY, flipFlags(object), object->colorMap);
			else
				library->blitColorMapTransparentRect(_composeBuffer, object->currentFrame, width, height, destinationX, destinationY, sourceX, sourceY, flipFlags(object), object->colorMap);
		} else if (masked) {
			blitMaskedRect(_composeBuffer, object->currentFrame, width, height, destinationX, destinationY, sourceX, sourceY, flipFlags(object));
		} else {
			blitTransparentRect(_composeBuffer, object->currentFrame, width, height, destinationX, destinationY, sourceX, sourceY, flipFlags(object));
		}
	}
}

void SpriteLibrary_v1_2::compositeSpritePartsIntoBuffer(uint16 sprite, const Common::Rect32 &rect) {
	SpriteObject_v1_2 *object = findSprite(sprite, "compositeSpritePartsIntoBuffer");
	if (!object)
		return;

	if (!object->parts) {
		warning("SpriteLibrary_v1_2::compositeSpritePartsIntoBuffer(): the multipart sprite has no parts");
		return;
	}

	for (uint16 i = 0; i < object->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		const SpritePart &part = object->parts->parts[i];

		Common::Rect32 common;
		if (!intersectRectLocal(rect, part.box, common))
			continue;

		if (_engine->_version >= kVersionV1_2_12) {
			if (object->scrollable && !intersectRectLocal(common, _scrollRegion, common))
				continue;

			if (object->hasClipBox && !intersectRectLocal(common, object->clipBox, common))
				continue;
		}

		if (!part.frame) {
			warning("SpriteLibrary_v1_2::compositeSpritePartsIntoBuffer(): the sprite part has no frame");
			continue;
		}

		int32 width = _engine->wrapSize(common.right - common.left);
		int32 height = _engine->wrapSize(common.bottom - common.top);
		int32 destinationX = _engine->wrapCoordinate(common.left - rect.left);
		int32 destinationY = _engine->wrapCoordinate(common.top - rect.top);
		int32 sourceX = _engine->wrapCoordinate(common.left - part.box.left);
		int32 sourceY = _engine->wrapCoordinate(common.top - part.box.top);

		bool masked = (_bkgTransparent && sprite != _topmostSprite);
		if (_engine->_version >= kVersionV2_0_4) {
			SpriteLibrary_v1_2_4 *library = static_cast<SpriteLibrary_v1_2_4 *>(this);
			if (masked)
				library->blitColorMapMaskedRect(_composeBuffer, part.frame, width, height, destinationX, destinationY, sourceX, sourceY, flipFlags(object), object->colorMap);
			else
				library->blitColorMapTransparentRect(_composeBuffer, part.frame, width, height, destinationX, destinationY, sourceX, sourceY, flipFlags(object), object->colorMap);
		} else if (masked) {
			blitMaskedRect(_composeBuffer, part.frame, width, height, destinationX, destinationY, sourceX, sourceY, flipFlags(object));
		} else {
			blitTransparentRect(_composeBuffer, part.frame, width, height, destinationX, destinationY, sourceX, sourceY, flipFlags(object));
		}
	}
}

void SpriteLibrary_v1_2::compositeSpriteIntoBackground(uint16 sprite, uint16 flag) {
	if (!_backgroundBitmap)
		return;

	SpriteObject_v1_2 *object = findSprite(sprite, "compositeSpriteIntoBackground");
	if (!object || !object->visible)
		return;

	Common::Rect32 common;
	if (intersectRectLocal(_clipRect, object->boundingBox, common)) {
		if (object->partCount != 0) {
			compositeMultipartIntoBackground(sprite, common);
		} else if (!object->currentFrame) {
			warning("SpriteLibrary_v1_2::compositeSpriteIntoBackground(): the sprite has no frame");
		} else {
			blitTransparentRect(_backgroundBitmap, object->currentFrame, _engine->wrapSize(common.right - common.left), _engine->wrapSize(common.bottom - common.top),
			                    _engine->wrapCoordinate(common.left + _scrollX), _engine->wrapCoordinate(common.top + _scrollY),
			                    _engine->wrapCoordinate(common.left - object->boundingBox.left), _engine->wrapCoordinate(common.top - object->boundingBox.top), flipFlags(object));
		}
	}

	if (_engine->_version >= kVersionV1_2_1) {
		if (flag == 0) {
			spriteHide(sprite, false);
			spriteEmptyQueue(sprite);
		}
	} else {
		spriteHide(sprite, true);
	}
}

void SpriteLibrary_v1_2::spriteCompToBackground(uint16 sprite, uint16 flag) {
	if (sprite != 0) {
		compositeSpriteIntoBackground(sprite, flag);
		return;
	}

	for (uint16 i = 0; i < _spriteCount; i++)
		compositeSpriteIntoBackground(_spriteTable[i], flag);
}

void SpriteLibrary_v1_2::compositeMultipartIntoBackground(uint16 sprite, const Common::Rect32 &rect) {
	SpriteObject_v1_2 *object = findSprite(sprite, "compositeMultipartIntoBackground");
	if (!object)
		return;

	if (!object->parts) {
		warning("SpriteLibrary_v1_2::compositeMultipartIntoBackground(): the multipart sprite has no parts");
		return;
	}

	for (uint16 i = 0; i < object->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		const SpritePart &part = object->parts->parts[i];

		Common::Rect32 common;
		if (!intersectRectLocal(rect, part.box, common))
			continue;

		if (!part.frame) {
			warning("SpriteLibrary_v1_2::compositeMultipartIntoBackground(): the sprite part has no frame");
			continue;
		}

		const Common::Rect32 &origin = (_engine->_version >= kVersionV1_2_1) ? part.box : object->boundingBox;

		blitTransparentRect(_backgroundBitmap, part.frame, _engine->wrapSize(common.right - common.left), _engine->wrapSize(common.bottom - common.top),
		                    _engine->wrapCoordinate(common.left + _scrollX), _engine->wrapCoordinate(common.top + _scrollY),
		                    _engine->wrapCoordinate(common.left - origin.left), _engine->wrapCoordinate(common.top - origin.top), flipFlags(object));
	}
}

void SpriteLibrary_v1_2::blitSpriteToScreen(int32 x, int32 y, const byte *bitmap) {
	int32 width = bitmapWidth(bitmap);
	int32 pitch = bitmapPitch(bitmap);
	int32 height = bitmapHeight(bitmap);
	const byte *pixels = bitmapPixels(bitmap);

	if (_zoomActive || _stretch) {
		int32 destinationX = _engine->wrapCoordinate(_engine->wrapCoordinate(_zoomFactor) * x - _zoomOffsetX);
		int32 destinationY = _engine->wrapCoordinate(_engine->wrapCoordinate(_zoomFactor) * y - _zoomOffsetY);

		engine()->display()->putBitmapRowsStretched((int16)destinationX, (int16)destinationY, (uint16)(width * _zoomFactor), (uint16)(height * _zoomFactor), (uint16)width, (uint16)height, pixels, (uint16)pitch, &_colorTable[0][0]);
	} else {
		engine()->display()->putBitmapRows((int16)x, (int16)y, (uint16)width, (uint16)height, pixels, (uint16)pitch, &_colorTable[0][0]);
	}
}

uint16 SpriteLibrary_v1_2::spritePicked(int32 x, int32 y) {
	if (_clipRect.left > x || _clipRect.right <= x || _clipRect.top > y || _clipRect.bottom <= y)
		return 0;

	for (int index = (int)_spriteCount - 1; index >= 0; index--) {
		uint16 handle = _spriteTable[index];
		if (spriteIsPicked(handle, x, y) != 0)
			return handle;
	}

	return 0;
}

uint16 SpriteLibrary_v1_2::spriteIsPicked(uint16 sprite, int32 x, int32 y) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteIsPicked");
	if (!object)
		return 0;

	if (_engine->_version >= kVersionV1_2_9) {
		if (object->pickMode == 2 || (!object->visible && object->pickMode != 1))
			return 0;
	} else if (!object->visible && !object->pickInvisible) {
		return 0;
	}

	const Common::Rect32 &box = object->boundingBox;
	if (box.left > x || box.right <= x || box.top > y || box.bottom <= y)
		return 0;

	if (object->pickWholeBox)
		return 1;

	if (object->partCount != 0) {
		if (!object->parts) {
			warning("SpriteLibrary_v1_2::spriteIsPicked(): the multipart sprite has no parts");
			return 0;
		}

		for (uint16 part = 0; part < object->partCount && part < TG_SPR_V1_2_NUM_SPRITE_PARTS; part++) {
			const SpritePart &spritePart = object->parts->parts[part];
			if (spritePart.box.left > x || spritePart.box.right <= x || spritePart.box.top > y || spritePart.box.bottom <= y)
				continue;

			if (!spritePart.frame) {
				warning("SpriteLibrary_v1_2::spriteIsPicked(): the sprite part has no frame");
				continue;
			}

			if (getBitmapPixel(spritePart.frame, _engine->wrapCoordinate(x - spritePart.box.left), _engine->wrapCoordinate(y - spritePart.box.top), flipFlags(object)) != 0)
				return 1;
		}

		return 0;
	}

	if (!object->currentFrame) {
		warning("SpriteLibrary_v1_2::spriteIsPicked(): the sprite has no frame");
		return 0;
	}

	return (getBitmapPixel(object->currentFrame, _engine->wrapCoordinate(x - box.left), _engine->wrapCoordinate(y - box.top), flipFlags(object)) != 0) ? 1 : 0;
}

void SpriteLibrary_v1_2::renderSpriteToSurface(uint16 sprite) {
	if (_engine->_version >= kVersionV1_2_4) {
		SpriteObject_v1_2 *object = findSprite(sprite, "renderSpriteToSurface");
		if (!object)
			return;

		object->renderPending = false;

		if (_engine->_version >= kVersionV1_2_7 && !object->active)
			return;
	}

	SpriteLibrary::renderSpriteToSurface(sprite);
}

uint16 SpriteLibrary_v1_2::spriteHitDetect(uint16 spriteA, uint16 spriteB) {
	SpriteObject_v1_2 *first = findSprite(spriteA, "spriteHitDetect");
	SpriteObject_v1_2 *second = findSprite(spriteB, "spriteHitDetect");
	if (!first || !second || !second->visible || !first->visible)
		return 0;

	Common::Rect32 overlap;
	if (!intersectRectLocal(first->boundingBox, second->boundingBox, overlap))
		return 0;

	if (first->partCount != 0 || second->partCount != 0)
		return 1;

	if (!first->currentFrame || !second->currentFrame) {
		warning("SpriteLibrary_v1_2::spriteHitDetect(): the sprite has no current frame");
		return 0;
	}

	int32 width = _engine->wrapCoordinate(overlap.right - overlap.left);
	int32 height = _engine->wrapCoordinate(overlap.bottom - overlap.top);
	int32 firstX = _engine->wrapCoordinate(overlap.left - first->boundingBox.left);
	int32 firstY = _engine->wrapCoordinate(overlap.top - first->boundingBox.top);
	int32 secondX = _engine->wrapCoordinate(overlap.left - second->boundingBox.left);
	int32 secondY = _engine->wrapCoordinate(overlap.top - second->boundingBox.top);

	if (first->mirrorX)
		firstX = _engine->wrapCoordinate(READ_LE_UINT16(first->currentFrame + TG_SPR_BITMAP_WIDTH_OFFSET) - firstX - width);

	if (first->flipY)
		firstY = _engine->wrapCoordinate(READ_LE_UINT16(first->currentFrame + TG_SPR_BITMAP_HEIGHT_OFFSET) - firstY - height);

	if (second->mirrorX)
		secondX = _engine->wrapCoordinate(READ_LE_UINT16(second->currentFrame + TG_SPR_BITMAP_WIDTH_OFFSET) - secondX - width);

	if (second->flipY)
		secondY = _engine->wrapCoordinate(READ_LE_UINT16(second->currentFrame + TG_SPR_BITMAP_HEIGHT_OFFSET) - secondY - height);

	return blitPixelOverlapTest(first->currentFrame, second->currentFrame, _engine->wrapSize(width), _engine->wrapSize(height), firstX, firstY, secondX, secondY, 0);
}

uint16 SpriteLibrary_v1_2_4::hitTestMultipartDispatch(const SpriteObject_v1_2 *first, const SpriteObject_v1_2 *second) {
	if (first->partCount != 0 && second->partCount != 0)
		return hitTestMultipartPair(first, second);

	if (first->partCount != 0)
		return hitTestMultipartVsSingle(second, first);

	return hitTestMultipartVsSingle(first, second);
}

uint16 SpriteLibrary_v1_2_4::hitTestMultipartPair(const SpriteObject_v1_2 *first, const SpriteObject_v1_2 *second) {
	if (!first->parts || !second->parts) {
		warning("SpriteLibrary_v1_2_4::hitTestMultipartPair(): the multipart sprite has no parts");
		return 0;
	}

	for (uint16 i = 0; i < first->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		const SpritePart &firstPart = first->parts->parts[i];

		for (uint16 j = 0; j < second->partCount && j < TG_SPR_V1_2_NUM_SPRITE_PARTS; j++) {
			const SpritePart &secondPart = second->parts->parts[j];

			Common::Rect32 overlap;
			if (!intersectRectLocal(firstPart.box, secondPart.box, overlap))
				continue;

			if (!firstPart.frame || !secondPart.frame) {
				warning("SpriteLibrary_v1_2_4::hitTestMultipartPair(): the sprite part has no frame");
				continue;
			}

			uint16 hit = blitPixelOverlapTest(firstPart.frame, secondPart.frame, _engine->wrapSize(overlap.right - overlap.left), _engine->wrapSize(overlap.bottom - overlap.top),
			                                  _engine->wrapCoordinate(overlap.left - firstPart.box.left), _engine->wrapCoordinate(overlap.top - firstPart.box.top),
			                                  _engine->wrapCoordinate(overlap.left - secondPart.box.left), _engine->wrapCoordinate(overlap.top - secondPart.box.top),
			                                  flipFlags(first), flipFlags(second));
			if (hit != 0)
				return 1;
		}
	}

	return 0;
}

uint16 SpriteLibrary_v1_2_4::hitTestMultipartVsSingle(const SpriteObject_v1_2 *single, const SpriteObject_v1_2 *multipart) {
	if (!multipart->parts) {
		warning("SpriteLibrary_v1_2_4::hitTestMultipartVsSingle(): the multipart sprite has no parts");
		return 0;
	}

	for (uint16 i = 0; i < multipart->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		const SpritePart &part = multipart->parts->parts[i];

		Common::Rect32 overlap;
		if (!intersectRectLocal(single->boundingBox, part.box, overlap))
			continue;

		if (!single->currentFrame || !part.frame) {
			warning("SpriteLibrary_v1_2_4::hitTestMultipartVsSingle(): the sprite has no frame");
			continue;
		}

		uint16 hit = blitPixelOverlapTest(single->currentFrame, part.frame, _engine->wrapSize(overlap.right - overlap.left), _engine->wrapSize(overlap.bottom - overlap.top),
		                                  _engine->wrapCoordinate(overlap.left - single->boundingBox.left), _engine->wrapCoordinate(overlap.top - single->boundingBox.top),
		                                  _engine->wrapCoordinate(overlap.left - part.box.left), _engine->wrapCoordinate(overlap.top - part.box.top),
		                                  flipFlags(single), flipFlags(multipart));
		if (hit != 0)
			return 1;
	}

	return 0;
}

uint16 SpriteLibrary_v1_2_4::spriteHitDetect(uint16 spriteA, uint16 spriteB, uint16 allowInvisibleA, uint16 allowInvisibleB, uint16 sameLevelOnly) {
	SpriteObject_v1_2 *first = findSprite(spriteA, "spriteHitDetect");
	SpriteObject_v1_2 *second = findSprite(spriteB, "spriteHitDetect");
	if (!first || !second)
		return 0;

	if (sameLevelOnly != 0 && _engine->_version >= kVersionV1_2_4 && first->level != second->level)
		return 0;

	if (!first->visible && allowInvisibleA == 0)
		return 0;

	if (!second->visible && allowInvisibleB == 0)
		return 0;

	Common::Rect32 overlap;
	if (!intersectRectLocal(first->boundingBox, second->boundingBox, overlap))
		return 0;

	if (first->partCount == 0 && second->partCount == 0) {
		if (!first->currentFrame || !second->currentFrame) {
			if (_engine->_version < kVersionV1_2_3_3)
				warning("SpriteLibrary_v1_2_4::spriteHitDetect(): the sprite has no current frame");

			return 0;
		}

		return blitPixelOverlapTest(first->currentFrame, second->currentFrame, _engine->wrapSize(overlap.right - overlap.left), _engine->wrapSize(overlap.bottom - overlap.top),
		                            _engine->wrapCoordinate(overlap.left - first->boundingBox.left), _engine->wrapCoordinate(overlap.top - first->boundingBox.top),
		                            _engine->wrapCoordinate(overlap.left - second->boundingBox.left), _engine->wrapCoordinate(overlap.top - second->boundingBox.top),
		                            flipFlags(first), flipFlags(second));
	}

	if (_engine->_version == kVersionV1_2_3_1)
		return 1;

	return hitTestMultipartDispatch(first, second);
}

uint16 SpriteLibrary_v1_2_4::spriteHitDetectRect(uint16 spriteA, uint16 spriteB, const Common::Rect32 &rect) {
	SpriteObject_v1_2 *first = findSprite(spriteA, "spriteHitDetectRect");
	SpriteObject_v1_2 *second = findSprite(spriteB, "spriteHitDetectRect");
	if (!first || !second)
		return 0;

	if (!first->visible || !second->visible)
		return 0;

	Common::Rect32 overlap;
	if (!intersectRectLocal(rect, second->boundingBox, overlap))
		return 0;

	if (first->partCount == 0 && second->partCount == 0) {
		if (!first->currentFrame || !second->currentFrame) {
			if (_engine->_version < kVersionV1_2_3_3)
				warning("SpriteLibrary_v1_2_4::spriteHitDetectRect(): the sprite has no current frame");

			return 0;
		}

		return blitPixelOverlapTest(first->currentFrame, second->currentFrame, _engine->wrapSize(overlap.right - overlap.left), _engine->wrapSize(overlap.bottom - overlap.top),
		                            _engine->wrapCoordinate(overlap.left - first->boundingBox.left), _engine->wrapCoordinate(overlap.top - first->boundingBox.top),
		                            _engine->wrapCoordinate(overlap.left - second->boundingBox.left), _engine->wrapCoordinate(overlap.top - second->boundingBox.top),
		                            flipFlags(first), flipFlags(second));
	}

	if (_engine->_version == kVersionV1_2_3_1)
		return 1;

	return hitTestMultipartDispatch(first, second);
}

void SpriteLibrary_v1_2_4::spriteDibGetBox(const byte *bitmap, Common::Rect32 &box) {
	int32 width = _engine->wrapCoordinate(bitmapWidth(bitmap));
	int32 height = _engine->wrapCoordinate(bitmapHeight(bitmap));
	int32 heightMinusOne = _engine->wrapCoordinate(height - 1);
	int32 negatedHalfWidth = _engine->wrapCoordinate(1 - width) / 2;

	if (_engine->is32Bit()) {
		heightMinusOne = (int16)(height - 1);
		negatedHalfWidth = -((int16)(width - 1) / 2);
	}

	box.left = _engine->wrapCoordinate(negatedHalfWidth + bitmapHotX(bitmap));
	box.right = _engine->wrapCoordinate(width + box.left);
	box.top = _engine->wrapCoordinate(bitmapHotY(bitmap) - heightMinusOne / 2);
	box.bottom = _engine->wrapCoordinate(height + box.top);
}

void SpriteLibrary_v1_2_4::spriteDibErase(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) {
	if (!destination || !source) {
		warning("SpriteLibrary_v1_2_4::spriteDibErase(): a bitmap is missing");
		return;
	}

	blitEraseRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, 0);
}

void SpriteLibrary_v1_2_4::blitEraseRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	if (width == 0 || height == 0)
		return;

	if (isRleBitmap(source))
		return;

	if (isRleBitmap(destination)) {
		warning("SpriteLibrary_v1_2_4::blitEraseRect(): the destination bitmap is compressed");
		return;
	}

	BlitSetup_v1_2 setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	for (int32 row = 0; row < height; row++) {
		for (int32 column = 0; column < width; column++) {
			if (setup.source[column] != 0)
				setup.destination[column] = 0;
		}

		setup.destination += width;
		setup.source += width;
		setup.destination += setup.destinationSkip;
		setup.source += setup.sourceSkip;
	}
}

void SpriteLibrary_v1_2_4::spriteCompToSprite(uint16 sprite, uint16 other) {
	int32 index = findSpriteIndex(sprite);

	if (other != 0) {
		if (findSpriteIndex(other) > index)
			compositeSpriteIntoSprite(sprite, other);

		return;
	}

	for (int32 i = index + 1; i < _spriteCount; i++)
		compositeSpriteIntoSprite(sprite, _spriteTable[i]);
}

void SpriteLibrary_v1_2_4::compositeSpriteIntoSprite(uint16 sprite, uint16 other) {
	SpriteObject_v1_2 *object = findSprite(sprite, "compositeSpriteIntoSprite");
	SpriteObject_v1_2 *source = findSprite(other, "compositeSpriteIntoSprite");
	if (!object || !source || !source->visible)
		return;

	Common::Rect32 common;
	if (!intersectRectLocal(object->boundingBox, source->boundingBox, common))
		return;

	if (source->partCount != 0) {
		compositeMultipartIntoSprite(sprite, other, common);
		return;
	}

	if (object->partCount != 0)
		return;

	if (!object->currentFrame || !source->currentFrame) {
		warning("SpriteLibrary_v1_2_4::compositeSpriteIntoSprite(): the sprite has no frame");
		return;
	}

	if (isRleBitmap(object->currentFrame)) {
		warning("SpriteLibrary_v1_2_4::compositeSpriteIntoSprite(): the destination bitmap is compressed");
		return;
	}

	blitTransparentRect(object->currentFrame, source->currentFrame, _engine->wrapSize(common.right - common.left), _engine->wrapSize(common.bottom - common.top),
	                    _engine->wrapCoordinate(common.left - object->boundingBox.left), _engine->wrapCoordinate(common.top - object->boundingBox.top),
	                    _engine->wrapCoordinate(common.left - source->boundingBox.left), _engine->wrapCoordinate(common.top - source->boundingBox.top), flipFlags(source));
}

void SpriteLibrary_v1_2_4::compositeMultipartIntoSprite(uint16 sprite, uint16 other, const Common::Rect32 &rect) {
	SpriteObject_v1_2 *object = findSprite(sprite, "compositeMultipartIntoSprite");
	SpriteObject_v1_2 *source = findSprite(other, "compositeMultipartIntoSprite");
	if (!object || !source)
		return;

	if (!source->parts) {
		warning("SpriteLibrary_v1_2_4::compositeMultipartIntoSprite(): the multipart sprite has no parts");
		return;
	}

	for (uint16 i = 0; i < source->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		const SpritePart &part = source->parts->parts[i];

		Common::Rect32 common;
		if (!intersectRectLocal(part.box, rect, common))
			continue;

		if (!object->currentFrame || !part.frame) {
			warning("SpriteLibrary_v1_2_4::compositeMultipartIntoSprite(): the sprite part has no frame");
			continue;
		}

		if (isRleBitmap(object->currentFrame)) {
			warning("SpriteLibrary_v1_2_4::compositeMultipartIntoSprite(): the destination bitmap is compressed");
			continue;
		}

		blitTransparentRect(object->currentFrame, part.frame, _engine->wrapSize(common.right - common.left), _engine->wrapSize(common.bottom - common.top),
		                    _engine->wrapCoordinate(common.left - object->boundingBox.left), _engine->wrapCoordinate(common.top - object->boundingBox.top),
		                    _engine->wrapCoordinate(common.left - part.box.left), _engine->wrapCoordinate(common.top - part.box.top), flipFlags(source));
	}
}

void SpriteLibrary_v1_2_4::spriteScreenShake(int32 deltaX, int32 deltaY) {
	Display *display = engine()->display();

	int32 clientWidth = _engine->wrapCoordinate(display->clientWidth());
	int32 clientHeight = _engine->wrapCoordinate(display->clientHeight());

	if (_engine->_version >= kVersionV2_0_4) {
		clientWidth++;
		clientHeight++;
	}

	int32 widthDifference = _engine->wrapCoordinate(clientWidth - _clipRect.right + _clipRect.left - 1);
	int32 heightDifference = _engine->wrapCoordinate(clientHeight - _clipRect.bottom + _clipRect.top - 1);

	Common::Rect32 area = _clipRect;
	if (widthDifference < 0 || heightDifference < 0) {
		int32 inflateX = widthDifference / 2;
		int32 inflateY = heightDifference / 2;
		area.left = _engine->wrapCoordinate(area.left - inflateX);
		area.right = _engine->wrapCoordinate(area.right + inflateX);
		area.top = _engine->wrapCoordinate(area.top - inflateY);
		area.bottom = _engine->wrapCoordinate(area.bottom + inflateY);
	}

	display->scrollDevice(narrowRect(area), (int16)deltaX, (int16)deltaY);
	display->scrollDevice(narrowRect(area), (int16)(-2 * deltaX), (int16)(-2 * deltaY));
	display->scrollDevice(narrowRect(area), (int16)deltaX, (int16)deltaY);

	int32 stripWidth = (deltaX < 0) ? _engine->wrapCoordinate(-deltaX) : deltaX;
	int32 stripHeight = (deltaY < 0) ? _engine->wrapCoordinate(-deltaY) : deltaY;

	int32 extraPixel = (_engine->_version >= kVersionV2_0_4) ? 1 : 0;

	if (stripWidth != 0) {
		Common::Rect32 strip = area;
		strip.right = _engine->wrapCoordinate(stripWidth + strip.left + extraPixel);
		spritePaintRect(strip, false);

		strip.right = area.right;
		strip.left = _engine->wrapCoordinate(area.right - stripWidth);
		spritePaintRect(strip, false);
	}

	if (stripHeight != 0) {
		Common::Rect32 strip = area;
		strip.bottom = _engine->wrapCoordinate(stripHeight + strip.top);
		spritePaintRect(strip, false);

		strip.bottom = area.bottom;
		strip.top = _engine->wrapCoordinate(area.bottom - stripHeight - extraPixel);
		spritePaintRect(strip, false);
	}
}

bool SpriteLibrary_v1_2::isRleBitmap(const byte *bitmap) const {
	if (_engine->_version >= kVersionV1_2_6)
		return (bitmapFlags(bitmap) & TG_SPR_V1_2_6_BITMAP_RLE_FLAG) != 0;

	return (bitmap[TG_SPR_V1_2_3_1_BITMAP_FLAGS_OFFSET] & TG_SPR_V1_2_3_1_BITMAP_RLE_FLAG) != 0;
}

byte SpriteLibrary_v1_2_4::RleRowCursor::peek() {
	if (position >= size) {
		overrun = true;
		return 0;
	}

	return pixels[position];
}

void SpriteLibrary_v1_2_4::RleRowCursor::loadCode() {
	byte code = peek();
	position++;

	if (code <= TG_SPR_V1_2_3_1_RLE_LAST_RUN_CODE) {
		count = code;
		literal = false;
		return;
	}

	count = (byte)(TG_SPR_V1_2_3_1_RLE_TESTED_LITERAL_CODE - code);
	literal = true;
	if (count == 0) {
		count = peek();
		position++;
	}
}

void SpriteLibrary_v1_2_4::RleRowCursor::skip(int32 length) {
	for (;;) {
		int32 segment = count;
		position += literal ? segment : 1;
		length -= segment;
		if (length < 0 || overrun)
			break;

		loadCode();
	}

	if (literal)
		position += length;
	else
		position--;

	count = (byte)-length;
}

void SpriteLibrary_v1_2_4::RleRowCursor::take() {
	if (literal)
		position++;

	count--;
	if (count != 0)
		return;

	if (!literal)
		position++;

	loadCode();
}

uint32 SpriteLibrary_v1_2_4::rleDataSize(const byte *bitmap) const {
	int32 width = bitmapWidth(bitmap);
	int32 height = bitmapHeight(bitmap);
	const byte *pixels = bitmapPixels(bitmap);
	uint32 size = 2 * (uint32)height;

	for (int32 row = 0; row < height; row++) {
		uint32 position = READ_LE_UINT16(pixels + 2 * row);
		uint32 column = 0;

		while (column < (uint32)width) {
			byte code = pixels[position];
			if (code == 0)
				break;

			position++;

			if (code <= TG_SPR_V1_2_3_1_RLE_LAST_RUN_CODE) {
				column += code;
				position++;
			} else {
				uint32 length = TG_SPR_V1_2_3_1_RLE_TESTED_LITERAL_CODE - code;
				if (length == 0)
					length = pixels[position++];

				column += length;
				position += length;
			}
		}

		size = MAX(size, position + 1);
	}

	return size;
}

void SpriteLibrary_v1_2_4::decodeRleRow(const byte *bitmap, int32 row, int32 firstColumn, int32 count, byte *values, byte *forced) const {
	const byte *pixels = bitmapPixels(bitmap);
	const byte *position = pixels + READ_LE_UINT16(pixels + 2 * row);

	int32 column = 0;
	int32 filled = 0;

	while (filled < count) {
		byte code = *position++;
		if (code == 0)
			break;

		uint16 length;
		bool literal = false;
		bool tested = false;
		byte runValue = 0;

		if (code <= TG_SPR_V1_2_3_1_RLE_LAST_RUN_CODE) {
			length = code;
			runValue = *position++;
		} else {
			length = (uint16)(TG_SPR_V1_2_3_1_RLE_TESTED_LITERAL_CODE - code);
			literal = true;
			if (length == 0) {
				length = *position++;
				tested = true;
			}
		}

		for (uint16 i = 0; i < length; i++) {
			byte value = literal ? *position++ : runValue;
			if (column >= firstColumn && filled < count) {
				values[filled] = value;
				forced[filled] = (literal && !tested) ? 1 : 0;
				filled++;
			}

			column++;
		}
	}

	if (filled < count) {
		warning("SpriteLibrary_v1_2_4::decodeRleRow(): the row ends before the requested pixels");
		for (; filled < count; filled++) {
			values[filled] = 0;
			forced[filled] = 0;
		}
	}
}

bool SpriteLibrary_v1_2_4::blitSetupRleSource(byte *destination, const byte *source, int32 &width, int32 &height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, RleBlitSetup &setup) {
	int32 sourceWidth = bitmapWidth(source);
	int32 sourceHeight = bitmapHeight(source);
	int32 destinationWidth = bitmapWidth(destination);
	int32 destinationPitch = bitmapPitch(destination);
	int32 destinationHeight = bitmapHeight(destination);

	bool inside = (destinationX >= 0 && destinationY >= 0 && sourceX >= 0 && sourceY >= 0 &&
	               destinationX + width <= destinationWidth && destinationY + height <= destinationHeight &&
	               sourceX + width <= sourceWidth && sourceY + height <= sourceHeight);

	if (!inside) {
		warning("SpriteLibrary_v1_2_4::blitSetupRleSource(): the rectangle is outside the bitmaps");

		if (destinationX < 0 || destinationY < 0 || sourceX < 0 || sourceY < 0)
			return false;

		int availableWidth = MIN(sourceWidth - sourceX, destinationWidth - destinationX);
		int availableHeight = MIN(sourceHeight - sourceY, destinationHeight - destinationY);
		if (availableWidth <= 0 || availableHeight <= 0)
			return false;

		width = MIN((int)width, availableWidth);
		height = MIN((int)height, availableHeight);
	}

	bool mirror = ((flags & TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK) != 0);
	bool flip = ((flags & TG_SPR_V1_2_3_1_FLIP_FLAG_MASK) != 0);

	if (mirror)
		setup.firstColumn = _engine->wrapSize(sourceWidth - width - sourceX);
	else
		setup.firstColumn = _engine->wrapSize(sourceX);

	if (flip)
		setup.firstRow = (int32)sourceHeight - sourceY - 1;
	else
		setup.firstRow = (int32)sourceY + height - 1;

	bool topDown;
	if (_engine->_version >= kVersionV1_2_6)
		topDown = ((bitmapFlags(destination) & TG_SPR_V1_2_6_BITMAP_TOP_DOWN_FLAG) != 0);
	else
		topDown = (destination[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET] == 1);

	int32 destinationRow;
	if (!topDown) {
		if (flip) {
			destinationRow = (int32)destinationHeight - destinationY - 1;
			setup.destinationStride = -(int32)destinationPitch;
		} else {
			destinationRow = (int32)destinationHeight - destinationY - height;
			setup.destinationStride = destinationPitch;
		}
	} else {
		if (flip) {
			destinationRow = destinationY;
			setup.destinationStride = destinationPitch;
		} else {
			destinationRow = (int32)destinationY + height - 1;
			setup.destinationStride = -(int32)destinationPitch;
		}
	}

	setup.destination = bitmapPixels(destination) + destinationRow * (int32)destinationPitch + destinationX;
	return true;
}

void SpriteLibrary_v1_2_4::blitRleRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, RleBlitMode_v1_2_4 mode) {
	RleBlitSetup setup;
	if (!blitSetupRleSource(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	bool mirror = ((flags & TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK) != 0);

	// Bug in the original: the high byte of the row count leaks into the segment lengths
	if (mode == kSprV1_2_4BlitTransparent && _engine->_version < kVersionV1_2_3_3 && (height >> 8) != 0 &&
	    setup.firstColumn == 0 && width != READ_LE_UINT16(source + TG_SPR_BITMAP_WIDTH_OFFSET)) {
		const byte *pixels = bitmapPixels(source);
		uint32 dataSize = rleDataSize(source);
		byte *base = bitmapPixels(destination);
		int32 destinationSize = (int32)READ_LE_UINT16(destination + TG_SPR_V1_2_BITMAP_PITCH_OFFSET) * READ_LE_UINT16(destination + TG_SPR_BITMAP_HEIGHT_OFFSET);

		int32 offset = (int32)(setup.destination - base);
		int32 step = 1;
		int32 rowAdvance = setup.destinationStride - width;
		if (mirror) {
			offset += width - 1;
			step = -1;
			rowAdvance = setup.destinationStride + width;
		}

		uint16 length = (uint16)height;
		bool outside = false;

		for (int32 row = 0; row < height && !outside; row++) {
			uint32 position = READ_LE_UINT16(pixels + 2 * (setup.firstRow - row));
			int16 remaining = (int16)width;

			while (remaining > 0 && !outside) {
				if (position + 1 >= dataSize) {
					outside = true;
					break;
				}

				byte code = pixels[position++];
				bool run = (code <= TG_SPR_V1_2_3_1_RLE_LAST_RUN_CODE);
				bool opaque = false;

				if (!run) {
					code ^= 0xFF;
					if (code == 0)
						code = pixels[position++];
					else
						opaque = true;
				}

				length = (uint16)((length & 0xFF00) | code);

				int32 left = (int32)remaining - (int16)length;
				if (left < 0)
					length = (uint16)(length + left);

				remaining = (int16)left;

				byte value = 0;
				uint32 count;
				if (run) {
					value = pixels[position++];
					if (value == 0) {
						count = length;
					} else {
						uint16 low = length & 0xFF;
						uint16 words = (uint16)((length & 0xFF00) | (low >> 1));
						count = (low & 1) + 2 * (uint32)words;
						length = 0;
					}
				} else {
					uint16 low = length & 0xFF;
					if (!opaque) {
						count = (low != 0) ? low : 0x100;
					} else if (low == 1) {
						count = 1;
					} else {
						uint16 words = low >> 1;
						if (words == 0)
							words = 0x100;

						count = (low & 1) + 2 * (uint32)words;
					}

					length &= 0xFF00;
				}

				for (uint32 i = 0; i < count; i++, offset += step) {
					if (!run) {
						if (position >= dataSize) {
							outside = true;
							break;
						}

						value = pixels[position++];
					}

					if (value == 0 && !opaque)
						continue;

					if (offset < 0 || offset >= destinationSize) {
						outside = true;
						break;
					}

					base[offset] = value;
				}
			}

			offset += rowAdvance;
		}

		if (outside)
			warning("SpriteLibrary_v1_2_4::blitRleRect(): a right clipped bitmap leaves its buffers");

		return;
	}

	Common::Array<byte> values;
	Common::Array<byte> forced;
	values.resize(width);
	forced.resize(width);

	for (int32 row = 0; row < height; row++) {
		decodeRleRow(source, _engine->wrapSize(setup.firstRow - row), setup.firstColumn, width, &values[0], &forced[0]);

		byte *line = setup.destination + (int32)row * setup.destinationStride;
		for (int32 column = 0; column < width; column++) {
			int32 index = mirror ? _engine->wrapSize(width - 1 - column) : column;
			byte value = values[index];
			bool opaque = (value != 0 || forced[index] != 0);

			switch (mode) {
			case kSprV1_2_4BlitCopy:
				line[column] = value;
				break;

			case kSprV1_2_4BlitTransparent:
				if (opaque)
					line[column] = value;

				break;

			case kSprV1_2_4BlitMasked:
				if (opaque && line[column] != 0)
					line[column] = value;

				break;
			}
		}
	}
}

void SpriteLibrary_v1_2_4::blitOpaqueRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	if (width == 0 || height == 0)
		return;

	if (!isRleBitmap(source))
		SpriteLibrary_v1_2::blitOpaqueRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags);
	else if (_engine->_version >= kVersionV2_0_4)
		blitCopyRleRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags);
	else
		blitRleRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, kSprV1_2_4BlitCopy);
}

void SpriteLibrary_v1_2_4::blitTransparentRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	if (width == 0 || height == 0)
		return;

	if (_engine->_version >= kVersionV2_0_4) {
		if (isRleBitmap(source))
			blitCodedRleRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, nullptr, false);
		else
			blitCodedRawRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, nullptr, false);
	} else if (isRleBitmap(source)) {
		blitRleRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, kSprV1_2_4BlitTransparent);
	} else {
		SpriteLibrary_v1_2::blitTransparentRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags);
	}
}

void SpriteLibrary_v1_2_4::blitMaskedRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	if (width == 0 || height == 0)
		return;

	if (_engine->_version >= kVersionV2_0_4) {
		if (isRleBitmap(source))
			blitCodedRleRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, nullptr, true);
		else
			blitCodedRawRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, nullptr, true);
	} else if (isRleBitmap(source)) {
		blitRleRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, kSprV1_2_4BlitMasked);
	} else {
		SpriteLibrary_v1_2::blitMaskedRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags);
	}
}

void SpriteLibrary_v1_2_4::blitColorMapTransparentRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, const byte *colorMap) {
	if (!colorMap) {
		blitTransparentRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags);
		return;
	}

	if (width == 0 || height == 0)
		return;

	if (isRleBitmap(source))
		blitCodedRleRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, colorMap, false);
	else
		blitCodedRawRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, colorMap, false);
}

void SpriteLibrary_v1_2_4::blitColorMapMaskedRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, const byte *colorMap) {
	if (!colorMap) {
		blitMaskedRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags);
		return;
	}

	if (width == 0 || height == 0)
		return;

	if (isRleBitmap(source))
		blitCodedRleRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, colorMap, true);
	else
		blitCodedRawRect(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, colorMap, true);
}

byte SpriteLibrary_v1_2_4::applyPixelCode(byte value, byte under) const {
	switch (value) {
	case 1:
		return _shadowColorTable[under];

	case 2:
		return _hiliteColorTable[under];

	case 3:
		return _spotColor;

	default:
		return value;
	}
}

void SpriteLibrary_v1_2_4::loadRleSegment(const byte *pixels, uint32 size, uint32 &position, byte code, RleSegment_v2_0_6 &segment, int32 &length) const {
	if (code <= TG_SPR_V1_2_3_1_RLE_LAST_RUN_CODE) {
		segment = kSprV2_0_6SegmentRun;
		length = code;
		return;
	}

	segment = kSprV2_0_6SegmentLiteral;
	length = TG_SPR_V1_2_3_1_RLE_TESTED_LITERAL_CODE - code;
	if (length == 0) {
		segment = kSprV2_0_6SegmentCoded;
		if (position < size)
			length = pixels[position++];
	}
}

bool SpriteLibrary_v1_2_4::skipRleColumns(const byte *pixels, uint32 size, uint32 &position, int32 columns, RleSegment_v2_0_6 &segment, int32 &length) const {
	int32 remaining = columns;

	while (position < size) {
		byte code = pixels[position++];
		loadRleSegment(pixels, size, position, code, segment, length);

		if (segment == kSprV2_0_6SegmentRun)
			position++;
		else
			position += length;

		remaining -= length;
		if (remaining >= 0)
			continue;

		length = -remaining;
		if (segment == kSprV2_0_6SegmentRun)
			position--;
		else
			position -= length;

		return true;
	}

	return false;
}

void SpriteLibrary_v1_2_4::blitCopyRleRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags) {
	RleBlitSetup setup;
	if (!blitSetupRleSource(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	bool mirror = ((flags & TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK) != 0);
	const byte *pixels = bitmapPixels(source);
	uint32 size = rleDataSize(source);

	for (int32 row = 0; row < height; row++) {
		uint32 position;
		if (row == 0)
			position = READ_LE_UINT16(pixels + 2 * setup.firstRow);
		else
			position = READ_LE_UINT32(pixels + 2 * (setup.firstRow - row));

		RleSegment_v2_0_6 segment = kSprV2_0_6SegmentRun;
		int32 length = 0;
		if (position >= size || !skipRleColumns(pixels, size, position, setup.firstColumn, segment, length)) {
			warning("SpriteLibrary_v1_2_4::blitCopyRleRect(): row %d leaves the bitmap data", (int)row);
			return;
		}

		byte *line = setup.destination + row * setup.destinationStride;
		int32 column = 0;

		for (;;) {
			if (length == 0 && segment != kSprV2_0_6SegmentRun) {
				warning("SpriteLibrary_v1_2_4::blitCopyRleRect(): row %d has a literal without pixels", (int)row);
				return;
			}

			length = MIN(length, width - column);

			for (int32 i = 0; i < length; i++, column++) {
				if (position >= size) {
					warning("SpriteLibrary_v1_2_4::blitCopyRleRect(): row %d leaves the bitmap data", (int)row);
					return;
				}

				line[mirror ? width - 1 - column : column] = pixels[position];

				if (segment != kSprV2_0_6SegmentRun)
					position++;
			}

			if (segment == kSprV2_0_6SegmentRun)
				position++;

			if (column >= width)
				break;

			if (position >= size) {
				warning("SpriteLibrary_v1_2_4::blitCopyRleRect(): row %d leaves the bitmap data", (int)row);
				return;
			}

			byte code = pixels[position++];
			loadRleSegment(pixels, size, position, code, segment, length);
		}
	}
}

void SpriteLibrary_v1_2_4::blitCodedRleRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, const byte *colorMap, bool masked) {
	RleBlitSetup setup;
	if (!blitSetupRleSource(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	bool mirror = ((flags & TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK) != 0);
	const byte *pixels = bitmapPixels(source);
	uint32 size = rleDataSize(source);

	bool clippedLeft = (setup.firstColumn != 0);
	bool clippedRight = (setup.firstColumn + width != bitmapWidth(source));

	bool counted = clippedRight || (masked && clippedLeft);
	uint32 position = 0;

	for (int32 row = 0; row < height; row++) {
		if (row == 0 || counted)
			position = READ_LE_UINT16(pixels + 2 * (setup.firstRow - row));

		RleSegment_v2_0_6 segment = kSprV2_0_6SegmentRun;
		int32 length = 0;
		bool pending = false;

		if (clippedLeft || (masked && counted)) {
			if (!skipRleColumns(pixels, size, position, setup.firstColumn, segment, length)) {
				warning("SpriteLibrary_v1_2_4::blitCodedRleRect(): row %d leaves the bitmap data", (int)row);
				return;
			}

			pending = true;
		}

		byte *line = setup.destination + row * setup.destinationStride;
		int32 column = 0;

		for (;;) {
			if (!pending) {
				if (counted && column >= width)
					break;

				if (position >= size) {
					warning("SpriteLibrary_v1_2_4::blitCodedRleRect(): row %d leaves the bitmap data", (int)row);
					return;
				}

				byte code = pixels[position++];
				if (!counted && code == 0)
					break;

				loadRleSegment(pixels, size, position, code, segment, length);
				if (length == 0) {
					warning("SpriteLibrary_v1_2_4::blitCodedRleRect(): row %d ends before the requested pixels", (int)row);
					break;
				}
			}

			pending = false;

			if (length > width - column) {
				if (!counted)
					warning("SpriteLibrary_v1_2_4::blitCodedRleRect(): row %d is longer than the bitmap", (int)row);

				length = width - column;
			}

			byte runValue = 0;
			if (segment == kSprV2_0_6SegmentRun) {
				if (position >= size) {
					warning("SpriteLibrary_v1_2_4::blitCodedRleRect(): row %d leaves the bitmap data", (int)row);
					return;
				}

				runValue = pixels[position++];
				if (colorMap)
					runValue = colorMap[runValue];

				if (masked && runValue == 3)
					runValue = _spotColor;
			}

			for (int32 i = 0; i < length; i++, column++) {
				byte *pixel = line + (mirror ? width - 1 - column : column);

				if (segment == kSprV2_0_6SegmentRun) {
					if (runValue == 0 || (masked && *pixel == 0))
						continue;

					if (runValue < 3)
						*pixel = applyPixelCode(runValue, *pixel);
					else if (runValue == 3 && !masked)
						*pixel = _spotColor;
					else
						*pixel = runValue;

					continue;
				}

				if (position >= size) {
					warning("SpriteLibrary_v1_2_4::blitCodedRleRect(): row %d leaves the bitmap data", (int)row);
					return;
				}

				byte value = pixels[position++];

				if (segment == kSprV2_0_6SegmentLiteral) {
					if (!masked || *pixel != 0)
						*pixel = colorMap ? colorMap[value] : value;
				} else if (!masked) {
					if (colorMap)
						value = colorMap[value];

					if (value != 0)
						*pixel = applyPixelCode(value, *pixel);
				} else if (value != 0 && *pixel != 0) {
					if (colorMap)
						value = colorMap[value];

					if (value > 3)
						*pixel = value;
					else if (value == 2)
						*pixel = _hiliteColorTable[*pixel];
					else
						*pixel = _shadowColorTable[*pixel];
				}
			}
		}
	}
}

void SpriteLibrary_v1_2_4::blitCodedRawRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, uint16 flags, const byte *colorMap, bool masked) {
	BlitSetup_v1_2 setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, flags, setup))
		return;

	bool mirror = masked ? ((flags & 1) != 0) : ((flags & TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK) != 0);
	const byte *end = bitmapPixels(destination) + bitmapPitch(destination) * bitmapHeight(destination);

	for (int32 row = 0; row < height; row++) {
		byte *line = setup.destination;
		int32 column = 0;

		if (masked && (width & 1) != 0) {
			byte value = mirror ? setup.source[-1] : setup.source[0];
			if (colorMap)
				value = colorMap[value];

			if (value != 0 && line[0] != 0)
				line[0] = applyPixelCode(value, line[0]);

			column = 1;
		}

		while (width - column >= 2) {
			int32 first = column;
			int32 second = column + 1;

			if (mirror && !masked && (width & ~3) > column) {
				first = (column & ~3) + 3 - (column & 3);
				second = first - 1;
			} else if (mirror) {
				first = column + 1;
				second = column;
			}

			byte firstValue = mirror ? setup.source[-1 - first] : setup.source[first];
			byte secondValue = mirror ? setup.source[-1 - second] : setup.source[second];
			if (colorMap) {
				firstValue = colorMap[firstValue];
				secondValue = colorMap[secondValue];
			}

			if (masked) {
				if (firstValue != 0 && line[first] != 0)
					line[first] = applyPixelCode(firstValue, line[first]);

				if (secondValue != 0 && line[second] != 0)
					line[second] = applyPixelCode(secondValue, line[second]);
			} else if (firstValue != 0 || secondValue != 0) {
				firstValue = applyPixelCode(firstValue, line[first]);
				secondValue = applyPixelCode(secondValue, line[second]);

				if (firstValue != 0)
					line[first] = firstValue;

				if (firstValue == 0 || secondValue != 0)
					line[second] = secondValue;
			}

			column += 2;
		}

		if (column < width) {
			byte value = mirror ? setup.source[-1 - column] : setup.source[column];
			if (colorMap)
				value = colorMap[value];

			if (value != 0) {
				byte under = line[column];

				if (mirror && value < 3) {
					if (line + column + 1 < end)
						under = line[column + 1];
					else
						warning("SpriteLibrary_v1_2_4::blitCodedRawRect(): the pixel after the row is outside the bitmap");
				}

				line[column] = applyPixelCode(value, under);
			}
		}

		setup.destination += width + setup.destinationSkip;
		setup.source += (mirror ? -width : width) + setup.sourceSkip;
	}
}

void SpriteLibrary_v1_2_4::fetchBitmapRow(const byte *bitmap, int32 row, int32 firstColumn, int32 count, byte *values) const {
	int32 width = bitmapWidth(bitmap);
	int32 height = bitmapHeight(bitmap);

	memset(values, 0, count);

	if (row < 0 || row >= height)
		return;

	int32 from = MAX(firstColumn, (int32)0);
	int32 to = MIN(firstColumn + count, width);
	if (from >= to)
		return;

	int32 length = _engine->wrapSize(to - from);

	if (isRleBitmap(bitmap)) {
		Common::Array<byte> forced;
		forced.resize(length);
		decodeRleRow(bitmap, _engine->wrapSize(row), _engine->wrapSize(from), length, values + (from - firstColumn), &forced[0]);
	} else {
		int32 pitch = bitmapPitch(bitmap);
		const byte *line = bitmapPixels(bitmap) + (int32)(height - 1 - row) * pitch;
		memcpy(values + (from - firstColumn), line + from, length);
	}
}

uint16 SpriteLibrary_v1_2_4::blitPixelOverlapTest(const byte *first, const byte *second, int32 width, int32 height, int32 firstX, int32 firstY, int32 secondX, int32 secondY, uint16 firstFlags, uint16 secondFlags) {
	if (width == 0 || height == 0)
		return 0;

	int32 firstWidth = _engine->wrapCoordinate(bitmapWidth(first));
	int32 firstHeight = _engine->wrapCoordinate(bitmapHeight(first));
	int32 secondWidth = _engine->wrapCoordinate(bitmapWidth(second));
	int32 secondHeight = _engine->wrapCoordinate(bitmapHeight(second));

	if ((firstFlags & TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK) != 0)
		firstX = _engine->wrapCoordinate(firstWidth - firstX - width);

	if ((firstFlags & TG_SPR_V1_2_3_1_FLIP_FLAG_MASK) != 0)
		firstY = _engine->wrapCoordinate(firstHeight - firstY - height);

	if ((secondFlags & TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK) != 0)
		secondX = _engine->wrapCoordinate(secondWidth - secondX - width);

	if ((secondFlags & TG_SPR_V1_2_3_1_FLIP_FLAG_MASK) != 0)
		secondY = _engine->wrapCoordinate(secondHeight - secondY - height);

	if (firstX < 0 || firstY < 0 || firstX + width > firstWidth || firstY + height > firstHeight ||
	    secondX < 0 || secondY < 0 || secondX + width > secondWidth || secondY + height > secondHeight)
		warning("SpriteLibrary_v1_2_4::blitPixelOverlapTest(): the rectangle is outside the bitmaps");

	bool firstRle = isRleBitmap(first);
	bool secondRle = isRleBitmap(second);

	// The original reads both bitmaps in the format of the second one and overruns them
	if (_engine->_version == kVersionV1_2_3_1 && firstRle != secondRle)
		warning("SpriteLibrary_v1_2_4::blitPixelOverlapTest(): the two bitmaps have different formats");

	if (firstRle && secondRle) {
		// Two bugs in the original: skipping in the second bitmap clears the literal flag of the first,
		// and taking a transparent run whole loses a pixel of the width or of the other bitmap
		bool losesLiteralFlag = (_engine->_version < kVersionV1_2_3_3);
		bool takesRunsWhole = (_engine->_version < kVersionV1_2_3_3 || _engine->_version >= kVersionV1_2_6);

		RleRowCursor firstCursor;
		firstCursor.pixels = bitmapPixels(first);
		firstCursor.size = rleDataSize(first);

		RleRowCursor secondCursor;
		secondCursor.pixels = bitmapPixels(second);
		secondCursor.size = rleDataSize(second);

		for (int32 row = height - 1; row >= 0; row--) {
			int32 firstRowIndex = firstY + row;
			int32 secondRowIndex = secondY + row;
			if (firstRowIndex < 0 || firstRowIndex >= firstHeight || secondRowIndex < 0 || secondRowIndex >= secondHeight ||
			    firstX < 0 || secondX < 0)
				continue;

			firstCursor.position = READ_LE_UINT16(firstCursor.pixels + 2 * firstRowIndex);
			firstCursor.overrun = false;
			firstCursor.loadCode();
			firstCursor.skip(firstX);

			if (losesLiteralFlag)
				firstCursor.literal = false;

			secondCursor.position = READ_LE_UINT16(secondCursor.pixels + 2 * secondRowIndex);
			secondCursor.overrun = false;
			secondCursor.loadCode();
			secondCursor.skip(secondX);

			int32 remaining = width;
			while (--remaining >= 0 && !firstCursor.overrun && !secondCursor.overrun) {
				byte secondValue = secondCursor.peek();
				if (takesRunsWhole && !secondCursor.literal && secondValue == 0) {
					byte run = secondCursor.count;
					remaining -= run;
					if (remaining <= 0)
						break;

					secondCursor.position++;
					firstCursor.skip(run);
					secondCursor.loadCode();
					continue;
				}

				secondCursor.take();

				byte firstValue = firstCursor.peek();
				if (takesRunsWhole && !firstCursor.literal && firstValue == 0) {
					byte run = firstCursor.count;
					remaining -= run;
					if (remaining <= 0)
						break;

					firstCursor.position++;
					secondCursor.skip(run);
					firstCursor.loadCode();
					continue;
				}

				firstCursor.take();

				if (firstValue != 0 && secondValue != 0)
					return 1;
			}

			if (firstCursor.overrun || secondCursor.overrun)
				warning("SpriteLibrary_v1_2_4::blitPixelOverlapTest(): a row leaves the bitmap data");
		}

		return 0;
	}

	bool firstTopDown = false;
	bool secondTopDown = false;
	if (_engine->_version == kVersionV1_2_3_1) {
		firstTopDown = (!firstRle && !secondRle && first[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET] != 0);
	} else if (_engine->_version >= kVersionV1_2_6) {
		firstTopDown = (!firstRle && secondRle && (bitmapFlags(first) & TG_SPR_V1_2_6_BITMAP_TOP_DOWN_FLAG) != 0);
		secondTopDown = (firstRle && !secondRle && (bitmapFlags(second) & TG_SPR_V1_2_6_BITMAP_TOP_DOWN_FLAG) != 0);
	} else {
		firstTopDown = (!firstRle && secondRle && first[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET] == 1);
		secondTopDown = (firstRle && !secondRle && second[TG_SPR_V1_2_BITMAP_ORIENTATION_OFFSET] == 1);
	}

	Common::Array<byte> firstRow;
	Common::Array<byte> secondRow;
	firstRow.resize(width);
	secondRow.resize(width);

	for (int32 row = 0; row < height; row++) {
		int32 firstRowIndex = firstY + row;
		if (firstTopDown)
			firstRowIndex = firstHeight - 1 - firstRowIndex;

		int32 secondRowIndex = secondY + row;
		if (secondTopDown)
			secondRowIndex = secondHeight - 1 - secondRowIndex;

		fetchBitmapRow(first, firstRowIndex, firstX, width, &firstRow[0]);
		fetchBitmapRow(second, secondRowIndex, secondX, width, &secondRow[0]);

		for (int32 column = 0; column < width; column++) {
			if (firstRow[column] != 0 && secondRow[column] != 0)
				return 1;
		}
	}

	return 0;
}

uint16 SpriteLibrary_v1_2_4::getBitmapPixel(const byte *bitmap, int32 x, int32 y, uint16 flags) {
	int32 width = bitmapWidth(bitmap);
	int32 height = bitmapHeight(bitmap);

	bool mirror = ((flags & TG_SPR_V1_2_3_1_MIRROR_FLAG_MASK) != 0);
	bool flip = ((flags & TG_SPR_V1_2_3_1_FLIP_FLAG_MASK) != 0);

	int32 column = mirror ? width - x - 1 : x;
	int32 row = flip ? height - y - 1 : y;

	if (column < 0 || column >= width || row < 0 || row >= height) {
		warning("SpriteLibrary_v1_2_4::getBitmapPixel(): the pixel is outside the bitmap");
		return 0;
	}

	if (isRleBitmap(bitmap)) {
		byte value = 0;
		byte forced = 0;
		decodeRleRow(bitmap, _engine->wrapSize(row), _engine->wrapSize(column), 1, &value, &forced);
		return value;
	}

	int32 pitch = bitmapPitch(bitmap);
	return bitmapPixels(bitmap)[(height - 1 - row) * pitch + column];
}

void SpriteLibrary_v1_2_4::scrollSprite(uint16 sprite, int32 deltaX, int32 deltaY) {
	SpriteObject_v1_2 *object = findSprite(sprite, "scrollSprite");
	if (!object)
		return;

	if (_engine->_version >= kVersionV1_2_7_3 && _engine->_version <= kVersionV1_2_11) {
		object->x = _engine->wrapCoordinate(object->x + deltaX);
		object->y = _engine->wrapCoordinate(object->y + deltaY);
	}

	translateRect(object->boundingBox, deltaX, deltaY);
	translateRect(object->previousBox, deltaX, deltaY);

	if ((_engine->_version < kVersionV1_2_7_3 || _engine->_version >= kVersionV1_2_10) && object->parts) {
		for (uint16 i = 0; i < object->partCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++)
			translateRect(object->parts->parts[i].box, deltaX, deltaY);
	}

	byte *command = object->queueCurrent;
	if (!command)
		return;

	uint16 size = queueFieldSize();

	if (READ_LE_UINT16(command) == kSprV1_2_4OpQuadPath) {
		uint16 firstOffset = (_engine->_version >= kVersionV2_0_2) ? 0x12 : 0x0E;
		if (_engine->is32Bit())
			firstOffset = 0x1C;

		for (uint16 offset = firstOffset; offset <= firstOffset + 4 * size; offset += 2 * size) {
			addQueueField(command + offset, deltaX);
			addQueueField(command + offset + size, deltaY);
		}
	} else if (READ_LE_UINT16(command) == kSprV1_2_4OpLinearMove) {
		uint16 firstOffset = (_engine->_version >= kVersionV2_0) ? 0x0A : 0x0C;
		if (_engine->_version >= kVersionV2_0_2)
			firstOffset = 0x0E;

		if (_engine->is32Bit())
			firstOffset = 0x14;

		for (uint16 offset = firstOffset; offset <= firstOffset + 2 * size; offset += 2 * size) {
			addQueueField(command + offset, deltaX);
			addQueueField(command + offset + size, deltaY);
		}
	}
}

void SpriteLibrary_v1_2_4::spriteScrollScreen(int32 deltaX, int32 deltaY) {
	engine()->display()->scrollDevice(narrowRect(_clipRect), (int16)deltaX, (int16)deltaY);

	for (uint16 i = 0; i < _spriteCount; i++)
		scrollSprite(_spriteTable[i], deltaX, deltaY);

	if (deltaX != 0) {
		Common::Rect32 strip = _clipRect;
		if (deltaX < 0)
			strip.left = _engine->wrapCoordinate(strip.right + deltaX);
		else
			strip.right = _engine->wrapCoordinate(strip.left + deltaX);

		spritePaintRect(strip, false);
	}

	if (deltaY != 0) {
		Common::Rect32 strip = _clipRect;
		if (deltaY < 0)
			strip.top = _engine->wrapCoordinate(strip.bottom + deltaY);
		else
			strip.bottom = _engine->wrapCoordinate(strip.top + deltaY);

		spritePaintRect(strip, false);
	}
}

bool SpriteLibrary_v1_2_4::clampScrollOffsetToBounds(Common::Point32 &delta, Common::Rect32 &outRect) {
	if (!_backgroundBitmap) {
		outRect = _clipRect;
		return (delta.x | delta.y) != 0;
	}

	outRect = _scrollRegion;

	Common::Rect32 bounds = _backupRect;
	if (_tileBackground)
		bounds = _tileBackground->bounds;

	int32 value = _engine->wrapCoordinate(delta.x + _scrollPosX + bounds.left);
	if (value > outRect.left) {
		value = _engine->wrapCoordinate(outRect.left - bounds.left);
		delta.x = _engine->wrapCoordinate(value - _scrollPosX);
	} else {
		value = _engine->wrapCoordinate(delta.x + _scrollPosX + bounds.right);
		if (value < outRect.right) {
			value = _engine->wrapCoordinate(outRect.right - bounds.right);
			delta.x = _engine->wrapCoordinate(value - _scrollPosX);
		}
	}

	value = _engine->wrapCoordinate(delta.y + _scrollPosY + bounds.top);
	if (value > outRect.top) {
		value = _engine->wrapCoordinate(outRect.top - bounds.top);
		delta.y = _engine->wrapCoordinate(value - _scrollPosY);
	} else {
		value = _engine->wrapCoordinate(delta.y + _scrollPosY + bounds.bottom);
		if (value < outRect.bottom) {
			value = _engine->wrapCoordinate(outRect.bottom - bounds.bottom);
			delta.y = _engine->wrapCoordinate(value - _scrollPosY);
		}
	}

	return (delta.x | delta.y) != 0;
}

void SpriteLibrary_v1_2_4::spriteSetScrollPos(int32 x, int32 y) {
	Common::Point32 delta(_engine->wrapCoordinate(x - _scrollPosX), _engine->wrapCoordinate(y - _scrollPosY));
	Common::Rect32 region;

	if (!clampScrollOffsetToBounds(delta, region))
		return;

	_scrollPosX = _engine->wrapCoordinate(_scrollPosX + delta.x);
	_scrollPosY = _engine->wrapCoordinate(_scrollPosY + delta.y);

	for (uint16 i = 0; i < _spriteCount; i++) {
		SpriteObject_v1_2 *object = lookupSprite(_spriteTable[i]);
		if (object && object->scrollable)
			scrollSprite(_spriteTable[i], delta.x, delta.y);
	}

	if (_scrollSurface)
		renderTileBackgroundRect(&_scrollRegion);

	spritePaintRect(_scrollRegion, false);
}

Common::Point32 SpriteLibrary_v1_2_4::spriteGetScrollPos() {
	return Common::Point32(_scrollPosX, _scrollPosY);
}

void SpriteLibrary_v1_2_4::spriteScroll(int32 deltaX, int32 deltaY, bool useScrollDevice) {
	Common::Point32 delta(deltaX, deltaY);
	Common::Rect32 region;

	if (!clampScrollOffsetToBounds(delta, region))
		return;

	_scrollPosX = _engine->wrapCoordinate(_scrollPosX + delta.x);
	_scrollPosY = _engine->wrapCoordinate(_scrollPosY + delta.y);

	if (useScrollDevice)
		engine()->display()->scrollDevice(narrowRect(region), (int16)delta.x, (int16)delta.y);

	for (uint16 i = 0; i < _spriteCount; i++) {
		SpriteObject_v1_2 *object = lookupSprite(_spriteTable[i]);
		if (object && object->scrollable)
			scrollSprite(_spriteTable[i], delta.x, delta.y);
	}

	if (_scrollSurface)
		performScrollOperation(_scrollSurface, delta.x, delta.y, region);

	if (!useScrollDevice) {
		spritePaintRect(_scrollRegion, false);
		return;
	}

	if (delta.x != 0)
		repaintScrollBoxRevealedColumn(delta.x, region);

	if (delta.y != 0)
		repaintScrollBoxRevealedRow(delta.y, region);

	if (_engine->_version >= kVersionV2_0_4) {
		Common::Rect32 update = region;
		if (delta.y == 0 && delta.x > 0)
			update.right = MIN(region.left + delta.x, region.right);
		else if (delta.y == 0)
			update.left = MAX(region.right + delta.x, region.left);
		else if (delta.x == 0 && delta.y > 0)
			update.bottom = MIN(region.top + delta.y, region.bottom);
		else if (delta.x == 0)
			update.top = MAX(region.bottom + delta.y, region.top);

		spritePaintRect(update, false);
	}
}

void SpriteLibrary_v1_2_4::repaintScrollBoxRevealedColumn(int32 deltaX, Common::Rect32 rect) {
	if (deltaX < 0)
		rect.left = _engine->wrapCoordinate(rect.right + deltaX);
	else
		rect.right = _engine->wrapCoordinate(rect.left + deltaX);

	if (_tileBackground)
		renderTileBackgroundRect(&rect);

	spritePaintRect(rect, false);
}

void SpriteLibrary_v1_2_4::repaintScrollBoxRevealedRow(int32 deltaY, Common::Rect32 rect) {
	if (deltaY < 0)
		rect.top = _engine->wrapCoordinate(rect.bottom + deltaY);
	else
		rect.bottom = _engine->wrapCoordinate(rect.top + deltaY);

	if (_tileBackground)
		renderTileBackgroundRect(&rect);

	spritePaintRect(rect, false);
}

void SpriteLibrary_v1_2_4::performScrollOperation(byte *surface, int32 deltaX, int32 deltaY, const Common::Rect32 &rect) {
	int32 width = bitmapWidth(surface);
	int32 pitch = bitmapPitch(surface);
	int32 height = bitmapHeight(surface);

	int32 rows = (rect.bottom - rect.top) - ABS((int32)deltaY);
	int32 bytes = (rect.right - rect.left) - ABS((int32)deltaX);
	if (rows <= 0 || bytes <= 0)
		return;

	// The surface rows are stored bottom up
	int32 firstColumn = (width - 1) / 2 + rect.left;
	int32 firstRow = height - (rect.top + height / 2);

	int32 sourceColumn = firstColumn;
	int32 destinationColumn = firstColumn;
	if (deltaX < 0)
		sourceColumn -= deltaX;
	else
		destinationColumn += deltaX;

	int32 sourceRow = 0;
	int32 destinationRow = 0;
	if (deltaY < 0)
		sourceRow = -deltaY;
	else
		destinationRow = deltaY;

	int32 highestRow = firstRow - MIN(sourceRow, destinationRow);
	int32 lowestRow = firstRow - (MAX(sourceRow, destinationRow) + rows - 1);
	if (lowestRow < 0 || highestRow >= height || MIN(sourceColumn, destinationColumn) < 0 || MAX(sourceColumn, destinationColumn) + bytes > pitch) {
		warning("SpriteLibrary_v1_2_4::performScrollOperation(): the scrolled rectangle is outside the surface");
		return;
	}

	byte *pixels = bitmapPixels(surface);
	for (int32 i = 0; i < rows; i++) {
		int32 index = (deltaY > 0) ? rows - 1 - i : i;
		byte *destination = pixels + (firstRow - (destinationRow + index)) * pitch + destinationColumn;
		byte *source = pixels + (firstRow - (sourceRow + index)) * pitch + sourceColumn;
		memmove(destination, source, bytes);
	}
}

void SpriteLibrary_v1_2_4::spriteSetScrollBox(const Common::Rect32 *box) {
	Common::Rect32 oldRegion = _scrollRegion;

	if (box) {
		_scrollBox = *box;

		if (_scrollBox.left < _scrollBox.right && _scrollBox.top < _scrollBox.bottom) {
			_scrollBox.right = _engine->wrapCoordinate(_scrollBox.right + 1);
			_scrollBox.bottom = _engine->wrapCoordinate(_scrollBox.bottom + 1);
		}
	} else {
		_scrollBox = Common::Rect32();
	}

	setScrollRegion(_scrollBox);

	if (oldRegion.left != _scrollRegion.left || oldRegion.right != _scrollRegion.right ||
	    oldRegion.top != _scrollRegion.top || oldRegion.bottom != _scrollRegion.bottom) {
		Common::Rect32 combined;
		unionRectLocal(oldRegion, _scrollRegion, combined);
		spritePaintRect(combined, false);
	}
}

Common::Rect32 SpriteLibrary_v1_2_4::spriteGetScrollBox() {
	return _scrollBox;
}

void SpriteLibrary_v1_2_4::spriteSetScrollable(uint16 sprite, uint16 flag) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteSetScrollable");
	if (!object)
		return;

	bool scrollable = (flag != 0);
	if (scrollable == object->scrollable)
		return;

	if (scrollable)
		scrollSprite(sprite, _scrollPosX, _scrollPosY);
	else
		scrollSprite(sprite, _engine->wrapCoordinate(-_scrollPosX), _engine->wrapCoordinate(-_scrollPosY));

	object->scrollable = scrollable;
}

bool SpriteLibrary_v1_2_4::spriteIsScrollable(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteIsScrollable");
	if (!object)
		return false;

	return object->scrollable;
}

void SpriteLibrary_v1_2_4::spriteScrollOffset(uint16 sprite, int32 deltaX, int32 deltaY) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteScrollOffset");
	if (!object)
		return;

	scrollSprite(sprite, deltaX, deltaY);

	if (_engine->_version >= kVersionV2_0_7) {
		object->x += deltaX;
		object->y += deltaY;
	}
}

void SpriteLibrary_v1_2_4::spriteScrollPosition(uint16 sprite, int32 x, int32 y) {
	SpriteObject_v1_2 *object = findSprite(sprite, "spriteScrollPosition");
	if (!object)
		return;

	object->x = x;
	object->y = y;

	byte *frame = nullptr;
	if (object->currentFrame)
		frame = object->currentFrame;
	else if (object->parts)
		frame = object->parts->parts[0].frame;

	if (!frame)
		return;

	int32 width = bitmapWidth(frame);
	int32 height = bitmapHeight(frame);
	int32 heightMinusOne = height - 1;

	object->boundingBox.left = bitmapHotX(frame) + object->x - (width - 1) / 2;
	object->boundingBox.right = width + object->boundingBox.left;
	object->boundingBox.top = bitmapHotY(frame) + object->y - heightMinusOne / 2;
	object->boundingBox.bottom = height + object->boundingBox.top;

	if (object->scrollable)
		translateRect(object->boundingBox, _scrollPosX, _scrollPosY);
}

bool SpriteLibrary_v1_2_4::spriteSetTileBackground(TileBackground *tile, Common::Rect32 *outClipRect) {
	byte *surface = nullptr;
	if (tile)
		surface = initTileBackgroundLayout(tile);

	if (!surface) {
		spriteSetBackground(nullptr, false, 0, outClipRect);
		return true;
	}

	_fillColor = 0;
	_tileBackground = tile;

	if (_scrollSurface)
		spriteDibFree(_scrollSurface);

	_scrollSurface = surface;
	_backgroundBitmap = surface;
	computeClipRect();

	if (outClipRect)
		*outClipRect = _clipRect;

	renderTileBackgroundRect(&_scrollRegion);
	return true;
}

byte *SpriteLibrary_v1_2_4::initTileBackgroundLayout(TileBackground *tile) {
	int32 columns = tile->columns;
	int32 rows = tile->rows;
	int32 tileWidth = tile->tileWidth;
	int32 tileHeight = tile->tileHeight;

	bool staggered = (tile->layout == TG_SPR_V1_2_12_TILE_STAGGERED_LAYOUT);
	if (tileWidth == 0 || tileHeight == 0 || (staggered && tileHeight < 2)) {
		warning("SpriteLibrary_v1_2_4::initTileBackgroundLayout(): the tile size %dx%d is not valid", tileWidth, tileHeight);
		return nullptr;
	}

	Common::Rect32 bounds;

	if (staggered) {
		int32 halfWidth = _engine->wrapCoordinate(tileWidth >> 1);
		int32 halfHeight = _engine->wrapCoordinate(tileHeight >> 1);
		int32 parityShift = 0;
		if ((rows & 1) == 0)
			parityShift = _engine->wrapCoordinate(halfHeight / 2);

		tile->width = _engine->wrapCoordinate(columns * tileWidth + halfWidth);
		tile->halfWidth = _engine->wrapCoordinate(tile->width / 2);
		tile->height = _engine->wrapCoordinate(halfHeight * _engine->wrapCoordinate(rows + 1));
		tile->halfHeight = _engine->wrapCoordinate(tile->height / 2);

		bounds.left = _engine->wrapCoordinate(halfWidth / 2 - tile->halfWidth + halfWidth);
		bounds.top = _engine->wrapCoordinate(parityShift - tile->halfHeight + halfHeight);
		bounds.right = _engine->wrapCoordinate(tile->width - halfWidth + bounds.left - tileWidth);
		bounds.bottom = _engine->wrapCoordinate(bounds.top + _engine->wrapCoordinate(tile->height - parityShift * 2 - tileHeight));
	} else {
		tile->width = _engine->wrapCoordinate(columns * tileWidth);
		tile->halfWidth = _engine->wrapCoordinate(tile->width / 2);
		tile->height = _engine->wrapCoordinate(tileHeight * rows);
		tile->halfHeight = _engine->wrapCoordinate(tile->height / 2);

		bounds.left = _engine->wrapCoordinate(-tile->halfWidth);
		bounds.top = _engine->wrapCoordinate(-tile->halfHeight);
		bounds.right = _engine->wrapCoordinate(tile->width + bounds.left);
		bounds.bottom = _engine->wrapCoordinate(tile->height + bounds.top);
	}

	tile->bounds = bounds;

	Display *display = engine()->display();
	byte *surface = spriteDibCreate(display->width(), display->height(), 1);
	if (!surface)
		return nullptr;

	int32 surfaceWidth = _engine->wrapCoordinate(bitmapWidth(surface));
	int32 surfaceHeight = _engine->wrapCoordinate(bitmapHeight(surface));

	Common::Rect32 surfaceRect;
	surfaceRect.left = 0;
	surfaceRect.top = 0;
	surfaceRect.right = surfaceWidth;
	surfaceRect.bottom = surfaceHeight;

	tile->centerX = _engine->wrapCoordinate((surfaceWidth - 1) / 2);
	tile->centerY = _engine->wrapCoordinate((surfaceHeight - 1) / 2);
	translateRect(surfaceRect, -tile->centerX, -tile->centerY);

	intersectRectLocal(surfaceRect, bounds, tile->visible);
	return surface;
}

void SpriteLibrary_v1_2_4::renderTileBackgroundRect(const Common::Rect32 *rect) {
	if (!_tileBackground)
		return;

	_tileClip = _scrollRegion;

	if (rect && !intersectRectLocal(_tileClip, *rect, _tileClip))
		return;

	if (!intersectRectLocal(_tileClip, _tileBackground->visible, _tileClip))
		return;

	if (_tileBackground->layout == TG_SPR_V1_2_12_TILE_STAGGERED_LAYOUT)
		renderStaggeredTileRows();
	else
		renderGridTiles();
}

void SpriteLibrary_v1_2_4::renderStaggeredTileRows() {
	TileBackground *tile = _tileBackground;
	_tileSurface = _scrollSurface;

	int32 rows = _engine->wrapCoordinate(tile->rows);
	int32 tileHeight = _engine->wrapCoordinate(tile->tileHeight);
	int32 halfHeight = _engine->wrapCoordinate(tileHeight >> 1);
	int32 parityShift = 0;
	if ((rows & 1) == 0)
		parityShift = _engine->wrapCoordinate(halfHeight / 2);

	int32 verticalOffset = _engine->wrapCoordinate(tile->halfHeight - parityShift - _scrollPosY);
	int32 row = _engine->wrapCoordinate(_engine->wrapCoordinate(verticalOffset + _tileClip.top) / halfHeight - 1);
	int32 sourceY = _engine->wrapCoordinate(verticalOffset - _engine->wrapCoordinate(row * halfHeight) + _tileClip.top);
	int32 height = _engine->wrapCoordinate(tileHeight - sourceY);
	bool shifted = ((row & 1) != 0);

	_tileDestOriginX = tile->centerX;
	_tileDestOriginY = tile->centerY;
	_tileCountX = tile->columns;
	_tileWidth = tile->tileWidth;
	_tileHalfWidth = _engine->wrapCoordinate(_engine->wrapCoordinate(_tileWidth) >> 1);

	int32 horizontalOffset = _engine->wrapCoordinate(tile->halfWidth - (_tileHalfWidth >> 1) - _scrollPosX);
	int32 column = _engine->wrapCoordinate(_engine->wrapCoordinate(horizontalOffset + _tileClip.left) / _engine->wrapCoordinate(_tileWidth));
	int32 sourceX = _engine->wrapCoordinate(horizontalOffset - _engine->wrapCoordinate(column * _engine->wrapCoordinate(_tileWidth)) + _tileClip.left);
	int32 visibleWidth = _engine->wrapCoordinate(_engine->wrapCoordinate(_tileWidth) - sourceX);

	uint32 cellIndex = _engine->wrapSize(row * _tileCountX + column);
	int32 count = _engine->wrapCoordinate((_tileClip.bottom - _tileClip.top) * 2);
	if (count <= 0)
		return;

	int32 destinationY = _tileClip.top;

	for (;;) {
		renderStaggeredTileRow(cellIndex, column, destinationY, sourceX, sourceY, visibleWidth, height, shifted);

		row = _engine->wrapCoordinate(row + 1);
		if (row >= rows)
			return;

		cellIndex += _tileCountX;
		count = _engine->wrapCoordinate(count - height);
		destinationY = _engine->wrapCoordinate(destinationY + height - halfHeight);

		if (destinationY < _tileClip.top) {
			sourceY = _engine->wrapCoordinate(_tileClip.top - destinationY);
			destinationY = _tileClip.top;
		} else {
			sourceY = 0;
		}

		height = _engine->wrapCoordinate(tileHeight - sourceY);
		renderStaggeredTileRow(cellIndex, column, destinationY, sourceX, sourceY, visibleWidth, height, !shifted);

		row = _engine->wrapCoordinate(row + 1);
		if (row >= rows)
			return;

		cellIndex += _tileCountX;
		count = _engine->wrapCoordinate(count - height);
		destinationY = _engine->wrapCoordinate(destinationY + height - halfHeight);
		sourceY = 0;
		height = tileHeight;

		if (count <= 0)
			return;
	}
}

void SpriteLibrary_v1_2_4::renderStaggeredTileRow(uint32 cellIndex, int32 column, int32 y, int32 sourceX, int32 sourceY, int32 visibleWidth, int32 height, bool shifted) {
	if (_tileClip.bottom - y < height)
		height = _engine->wrapCoordinate(_tileClip.bottom - y);

	if (height <= 0)
		return;

	int32 width = visibleWidth;

	if (shifted) {
		if (_tileHalfWidth >= width) {
			width = _engine->wrapCoordinate(width + _tileHalfWidth);
		} else {
			width = _engine->wrapCoordinate(width - _tileHalfWidth);
			if (column != 0)
				cellIndex--;
		}

		sourceX = _engine->wrapCoordinate(_tileWidth - width);
	}

	int32 destinationY = _engine->wrapCoordinate(y + _tileDestOriginY);
	int32 x = _tileClip.left;
	if (x >= _tileClip.right)
		return;

	for (;;) {
		if (_tileClip.right - x < width)
			width = _engine->wrapCoordinate(_tileClip.right - x);

		if (width <= 0)
			return;

		byte *cell = nullptr;
		if (cellIndex < (uint32)_tileBackground->cellCount)
			cell = _tileBackground->cells[cellIndex];
		else
			warning("SpriteLibrary_v1_2_4::renderStaggeredTileRow(): the tile cell %d does not exist", (int)cellIndex);

		if (cell)
			blitTransparentRect(_tileSurface, cell, _engine->wrapSize(width), _engine->wrapSize(height), _engine->wrapCoordinate(_tileDestOriginX + x), destinationY, sourceX, sourceY, 0);

		x = _engine->wrapCoordinate(x + width);
		width = _engine->wrapCoordinate(_tileWidth);
		sourceX = 0;
		cellIndex++;

		if (_tileClip.right <= x)
			return;
	}
}

void SpriteLibrary_v1_2_4::renderGridTiles() {
	TileBackground *tile = _tileBackground;
	byte *surface = _scrollSurface;
	int32 columns = tile->columns;

	int32 offsetX = _engine->wrapCoordinate(tile->halfWidth - _scrollPosX);
	int32 offsetY = _engine->wrapCoordinate(tile->halfHeight - _scrollPosY);
	int32 row = _engine->wrapSize(_engine->wrapSize(offsetY + _tileClip.top) / tile->tileHeight);
	if (_engine->is32Bit())
		row = (int32)((uint32)(offsetY + _tileClip.top) / (uint32)tile->tileHeight);

	int32 y = _tileClip.top;

	if (y >= _tileClip.bottom)
		return;

	int32 rowBase = _engine->wrapSize(row * columns);

	for (;;) {
		int32 column = _engine->wrapSize(_engine->wrapSize(offsetX + _tileClip.left) / tile->tileWidth);
		if (_engine->is32Bit())
			column = (int32)((uint32)(offsetX + _tileClip.left) / (uint32)tile->tileWidth);

		if ((uint32)column >= (uint32)columns)
			return;

		int32 sourceY = _engine->wrapCoordinate(y + offsetY - _engine->wrapSize(tile->tileHeight * row));
		int32 height = _engine->wrapCoordinate(tile->tileHeight - sourceY);
		if (height > _tileClip.bottom - y)
			height = _engine->wrapCoordinate(_tileClip.bottom - y);

		int32 x = _tileClip.left;
		if (x < _tileClip.right) {
			for (;;) {
				int32 sourceX = _engine->wrapCoordinate(offsetX - _engine->wrapSize(tile->tileWidth * column) + x);
				int32 width = _engine->wrapCoordinate(tile->tileWidth - sourceX);
				if (width > _tileClip.right - x)
					width = _engine->wrapCoordinate(_tileClip.right - x);

				int32 index = _engine->wrapSize(column + rowBase);
				byte *cell = nullptr;
				if ((uint32)index < (uint32)tile->cellCount)
					cell = tile->cells[index];
				else
					warning("SpriteLibrary_v1_2_4::renderGridTiles(): the tile cell %d does not exist", index);

				if (cell) {
					uint32 cellFlags = bitmapFlags(cell);
					uint16 flags = 0;
					if ((cellFlags & TG_SPR_V1_2_12_TILE_MIRROR_FLAG) != 0)
						flags |= 1;

					if ((cellFlags & TG_SPR_V1_2_12_TILE_FLIP_FLAG) != 0)
						flags |= 0x100;

					blitTransparentRect(surface, cell, _engine->wrapSize(width), _engine->wrapSize(height), _engine->wrapCoordinate(tile->centerX + x), _engine->wrapCoordinate(tile->centerY + y), sourceX, sourceY, flags);
				}

				column = _engine->wrapSize(column + 1);
				x = _engine->wrapCoordinate(x + width);

				if (x >= _tileClip.right)
					break;
			}
		}

		rowBase = _engine->wrapSize(rowBase + columns);
		row = _engine->wrapSize(row + 1);
		y = _engine->wrapCoordinate(y + height);

		if (y >= _tileClip.bottom)
			return;
	}
}

void SpriteLibrary_v1_2_4::spriteBoxInBackground(byte *bitmap, uint16 steps, bool insetBoth) {
	if (!engine()->display()->hasPalette() && !_backgroundBitmap) {
		bool bkgTransparent = _bkgTransparent;
		_bkgTransparent = false;
		spritePaintRect(_clipRect, false);
		_bkgTransparent = bkgTransparent;
		_engine->presentScreenAndWait();
		return;
	}

	if (!_backgroundBitmap)
		return;

	_wipeExtentX = _engine->wrapSize(_backupRect.right - _backupRect.left);
	_wipeExtentY = _engine->wrapSize(_backupRect.bottom - _backupRect.top);
	_wipeNewBitmap = bitmap;
	_wipeDrawFromNew = true;
	wipeBoxFromCenter(insetBoth, (steps < 2) ? 2 : steps);
	_backgroundBitmap = bitmap;
}

void SpriteLibrary_v1_2_4::spriteBoxOutBackground(byte *bitmap, uint16 steps, bool insetBoth) {
	if (!bitmap)
		return;

	_backgroundBitmap = bitmap;
	_wipeExtentX = _engine->wrapSize(_backupRect.right - _backupRect.left);
	_wipeExtentY = _engine->wrapSize(_backupRect.bottom - _backupRect.top);
	_wipeDrawFromNew = false;
	wipeBoxToCenter(insetBoth, (steps < 2) ? 2 : steps);
	_backgroundBitmap = bitmap;
}

void SpriteLibrary_v1_2_4::computeWipeStepRect(bool insetBoth, uint16 steps, uint16 step, Common::Rect32 &out) {
	uint32 divisor = _engine->wrapSize(steps * 2 - 1);

	if (insetBoth)
		out.left = _engine->wrapCoordinate((int32)((uint32)step * _wipeExtentX / divisor));
	else
		out.left = 0;

	out.right = _engine->wrapCoordinate(_wipeExtentX - out.left);
	out.top = _engine->wrapCoordinate((int32)((uint32)step * _wipeExtentY / divisor));
	out.bottom = _engine->wrapCoordinate(_wipeExtentY - out.top);
}

void SpriteLibrary_v1_2_4::wipeBoxFromCenter(bool insetBoth, uint16 steps) {
	Common::Rect32 inner;
	Common::Rect32 outer;

	if (_engine->skipFade()) {
		drawWholeWipeRect();
		return;
	}

	computeWipeStepRect(insetBoth, steps, (uint16)(steps - 1), inner);
	drawWipeStepAndRepaint(inner);
	_engine->presentScreenAndWait();

	for (int32 step = _engine->wrapCoordinate(steps - 2); step >= 0; step--) {
		if (_engine->skipFade()) {
			drawWholeWipeRect();
			return;
		}

		if (_engine->_version >= kVersionV2_0_1) {
			bool hostEventsSuppressed = _hostEventsSuppressed;
			_hostEventsSuppressed = true;
			spriteAnimate();
			_hostEventsSuppressed = hostEventsSuppressed;
		} else {
			spriteAnimate();
		}

		computeWipeStepRect(insetBoth, steps, (uint16)step, outer);

		if (insetBoth)
			drawWipeSideStrips(outer, inner);

		drawWipeTopBottomStrips(outer, inner);
		_engine->presentScreenAndWait();
		inner = outer;
	}
}

void SpriteLibrary_v1_2_4::wipeBoxToCenter(bool insetBoth, uint16 steps) {
	Common::Rect32 inner;
	Common::Rect32 outer;

	computeWipeStepRect(insetBoth, steps, (uint16)(steps - 1), inner);
	computeWipeStepRect(insetBoth, steps, 0, outer);

	for (uint16 step = 1; step < steps; step++) {
		if (_engine->skipFade()) {
			drawWholeWipeRect();
			return;
		}

		computeWipeStepRect(insetBoth, steps, step, inner);
		drawWipeTopBottomStrips(outer, inner);

		if (insetBoth)
			drawWipeSideStrips(outer, inner);

		spriteAnimate();
		_engine->presentScreenAndWait();
		outer = inner;
	}

	drawWipeStepAndRepaint(inner);
	_engine->presentScreenAndWait();
}

void SpriteLibrary_v1_2_4::drawWholeWipeRect() {
	Common::Rect32 whole;
	whole.left = 0;
	whole.top = 0;
	whole.right = _wipeExtentX;
	whole.bottom = _wipeExtentY;
	drawWipeStepAndRepaint(whole);
	_engine->presentScreenAndWait();
}

void SpriteLibrary_v1_2_4::drawWipeStepAndRepaint(Common::Rect32 rect) {
	if (_wipeDrawFromNew)
		spriteCopyRect(rect, _backgroundBitmap, _wipeNewBitmap);
	else
		fillBitmapByte(_backgroundBitmap, rect.left, rect.top, _engine->wrapSize(rect.right - rect.left), _engine->wrapSize(rect.bottom - rect.top), 0);

	translateRect(rect, _scrollPosX, _scrollPosY);
	spritePaintRect(rect, true);
}

void SpriteLibrary_v1_2_4::drawWipeSideStrips(const Common::Rect32 &outer, const Common::Rect32 &inner) {
	Common::Rect32 strip;
	strip.left = outer.left;
	strip.top = inner.top;
	strip.right = inner.left;
	strip.bottom = inner.bottom;
	drawWipeStepAndRepaint(strip);

	strip.left = inner.right;
	strip.right = outer.right;
	drawWipeStepAndRepaint(strip);
}

void SpriteLibrary_v1_2_4::drawWipeTopBottomStrips(const Common::Rect32 &outer, const Common::Rect32 &inner) {
	Common::Rect32 strip;
	strip.left = outer.left;
	strip.top = outer.top;
	strip.right = outer.right;
	strip.bottom = inner.top;
	drawWipeStepAndRepaint(strip);

	strip.top = inner.bottom;
	strip.bottom = outer.bottom;
	drawWipeStepAndRepaint(strip);
}

void SpriteLibrary_v1_2_4::spriteRubberBand(bool enable, int32 x, int32 y, bool move) {
	if (enable) {
		if (!_rubberBandActive)
			rubberBandBegin(x, y);
		else
			rubberBandUpdate(x, y, move);
	} else if (_rubberBandActive) {
		rubberBandEnd();
	}
}

void SpriteLibrary_v1_2::rubberBandBegin(int32 x, int32 y) {
	_rubberBandActive = true;
	_rubberBandAnchorX = x;
	_rubberBandAnchorY = y;
	_rubberBandLastX = x;
	_rubberBandLastY = y;
	_rubberBandRect = Common::Rect32(x, y, x, y);
	rubberBandDraw();
}

void SpriteLibrary_v1_2::rubberBandEnd() {
	rubberBandDraw();
	_rubberBandActive = false;
}

void SpriteLibrary_v1_2::rubberBandRepaint(const Common::Rect32 &rect) {
	Common::Rect32 common;
	if (intersectRectLocal(rect, _rubberBandRect, common))
		rubberBandDraw();
}

void SpriteLibrary_v1_2::rubberBandUpdate(int32 x, int32 y, bool move) {
	rubberBandDraw();

	if (move) {
		int32 deltaX = _engine->wrapCoordinate(x - _rubberBandLastX);
		int32 deltaY = _engine->wrapCoordinate(y - _rubberBandLastY);
		_rubberBandAnchorX = _engine->wrapCoordinate(_rubberBandAnchorX + deltaX);
		_rubberBandAnchorY = _engine->wrapCoordinate(_rubberBandAnchorY + deltaY);
		translateRect(_rubberBandRect, deltaX, deltaY);
	} else {
		_rubberBandRect.left = MIN(_rubberBandAnchorX, x);
		_rubberBandRect.right = MAX(_rubberBandAnchorX, x);
		_rubberBandRect.top = MIN(_rubberBandAnchorY, y);
		_rubberBandRect.bottom = MAX(_rubberBandAnchorY, y);
	}

	_rubberBandLastX = x;
	_rubberBandLastY = y;
	rubberBandDraw();
}

void SpriteLibrary_v1_2::rubberBandDraw() {
	if (_rubberBandRect.right <= _rubberBandRect.left || _rubberBandRect.bottom <= _rubberBandRect.top)
		return;

	Display *display = engine()->display();
	Graphics::Screen *screen = engine()->screen();

	// The pen is the yellow of the system palette on a palette screen and plain yellow on any other screen
	uint32 pen = 0;
	if (screen->format.bytesPerPixel == 1) {
		byte systemColors[TG_DISPLAY_NUM_PALETTE_ENTRIES * TG_DISPLAY_PALETTE_ENTRY_SIZE];
		display->getSystemPaletteEntries(systemColors, 0, TG_DISPLAY_NUM_PALETTE_ENTRIES);

		for (int i = 0; i < TG_DISPLAY_NUM_PALETTE_ENTRIES; i++) {
			const byte *entry = systemColors + i * TG_DISPLAY_PALETTE_ENTRY_SIZE;
			if (entry[0] == 255 && entry[1] == 255 && entry[2] == 0) {
				pen = i;
				break;
			}
		}
	} else {
		pen = screen->format.RGBToColor(255, 255, 0);
	}

	Common::Rect32 outline = _rubberBandRect;
	translateRect(outline, display->viewportOrigin().x, display->viewportOrigin().y);

	// The corners belong to the horizontal edges so that every pixel of the outline is inverted once
	Common::Rect32 edges[4];
	edges[0].left = outline.left;
	edges[0].right = outline.right;
	edges[0].top = outline.top;
	edges[0].bottom = _engine->wrapCoordinate(outline.top + 1);

	if (outline.bottom - 1 != outline.top) {
		edges[1].left = outline.left;
		edges[1].right = outline.right;
		edges[1].top = _engine->wrapCoordinate(outline.bottom - 1);
		edges[1].bottom = outline.bottom;
	}

	edges[2].left = outline.left;
	edges[2].right = _engine->wrapCoordinate(outline.left + 1);
	edges[2].top = _engine->wrapCoordinate(outline.top + 1);
	edges[2].bottom = _engine->wrapCoordinate(outline.bottom - 1);

	if (outline.right - 1 != outline.left) {
		edges[3].left = _engine->wrapCoordinate(outline.right - 1);
		edges[3].right = outline.right;
		edges[3].top = _engine->wrapCoordinate(outline.top + 1);
		edges[3].bottom = _engine->wrapCoordinate(outline.bottom - 1);
	}

	Common::Rect32 screenRect(0, 0, _engine->wrapCoordinate(display->width()), _engine->wrapCoordinate(display->height()));
	for (int i = 0; i < 4; i++) {
		Common::Rect32 edge;
		if (!intersectRectLocal(edges[i], screenRect, edge))
			continue;

		for (int32 row = edge.top; row < edge.bottom; row++) {
			for (int32 column = edge.left; column < edge.right; column++) {
				byte *pixel = (byte *)screen->getBasePtr(column, row);

				if (screen->format.bytesPerPixel == 1)
					*pixel ^= (byte)pen;
				else if (screen->format.bytesPerPixel == 2)
					WRITE_UINT16(pixel, READ_UINT16(pixel) ^ (uint16)pen);
				else
					WRITE_UINT32(pixel, READ_UINT32(pixel) ^ pen);
			}
		}

		screen->addDirtyRect(narrowRect(edge));
	}
}

} // End of namespace Topgun
