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
#include "topgun/libraries/sprite/sprite.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun.h"

namespace Topgun {

// Unlike Common::Rect::findIntersectingRect() this ACCEPTS inverted rectangles :P
// This mirrors the original IntersectRect call...
bool SpriteLibrary::intersectRects(const Common::Rect32 &first, const Common::Rect32 &second, Common::Rect32 &result) {
	int32 left = MAX(first.left, second.left);
	int32 top = MAX(first.top, second.top);
	int32 right = MIN(first.right, second.right);
	int32 bottom = MIN(first.bottom, second.bottom);

	if (left >= right || top >= bottom) {
		result = Common::Rect32();
		return false;
	}

	result.setRect(left, top, right, bottom);
	return true;
}

// And this, unlike Common::Rect::extend() doesn't ignore empty rectangles, mirroring the original UnionRect call...
Common::Rect32 SpriteLibrary::unionRects(const Common::Rect32 &first, const Common::Rect32 &second) {
	if (first.isEmpty() && second.isEmpty())
		return Common::Rect32();

	if (first.isEmpty())
		return second;

	if (second.isEmpty())
		return first;

	Common::Rect32 result;
	result.setRect(MIN(first.left, second.left), MIN(first.top, second.top), MAX(first.right, second.right), MAX(first.bottom, second.bottom));
	return result;
}

Common::Rect SpriteLibrary::narrowRect(const Common::Rect32 &rect) {
	Common::Rect result;
	result.setRect((int16)rect.left, (int16)rect.top, (int16)rect.right, (int16)rect.bottom);
	return result;
}

Common::Rect32 SpriteLibrary::widenRect(const Common::Rect &rect) {
	Common::Rect32 result;
	result.setRect(rect.left, rect.top, rect.right, rect.bottom);
	return result;
}

void SpriteLibrary::spritePaint(uint16 sprite) {
	if (sprite != 0) {
		renderSpriteToSurface(sprite);
		return;
	}

	if (_engine->_version >= kVersionV1_2_12 && renderRect(_clipRect)) {
		if (_engine->_version < kVersionV2_0_6)
			spriteResetComposeBuffer();

		return;
	}

	if (_backgroundBitmap)
		blitSpriteToScreen(_engine->wrapCoordinate(_scrollPosX - _scrollX), _engine->wrapCoordinate(_scrollPosY - _scrollY), _backgroundBitmap);

	for (uint16 i = 0; i < _spriteCount; i++)
		renderSpriteToSurface(_spriteTable[i]);
}

void SpriteLibrary::spritePaintRect(const Common::Rect32 &rect, bool backgroundCoordinates) {
	Common::Rect32 local = rect;

	if (backgroundCoordinates)
		translateRect(local, -_scrollX, -_scrollY);

	renderRect(local);
}

void SpriteLibrary::spriteSetBackground(byte *background, Common::Rect32 *outClipRect) {
	_clipRect.left = 0;
	_clipRect.top = 0;
	_backgroundBitmap = background;

	if (background) {
		_clipRect.right = (int16)READ_LE_UINT16(background + TG_SPR_BITMAP_WIDTH_OFFSET);
		_clipRect.bottom = (int16)READ_LE_UINT16(background + TG_SPR_BITMAP_HEIGHT_OFFSET);
	} else {
		_clipRect.right = _engine->wrapCoordinate(_engine->display()->width());
		_clipRect.bottom = _engine->wrapCoordinate(_engine->display()->height());
	}

	_scrollY = _engine->wrapCoordinate((_clipRect.bottom - 1) / 2);
	_scrollX = _engine->wrapCoordinate((_clipRect.right - 1) / 2);
	translateRect(_clipRect, -_scrollX, -_scrollY);

	if (outClipRect)
		*outClipRect = _clipRect;
}

void SpriteLibrary::spriteSetBkgTransparent(bool flag) {
	_bkgTransparent = flag;
}

uint16 SpriteLibrary::spritePicked(int32 x, int32 y) {
	if (_clipRect.left > x || _clipRect.right <= x || _clipRect.top > y || _clipRect.bottom <= y)
		return 0;

	for (int index = (int)_spriteCount - 1; index >= 0; index--) {
		uint16 handle = _spriteTable[index];
		SpriteObject *object = findSprite(handle, "spritePicked");
		if (!object || !object->visible)
			continue;

		const Common::Rect32 &box = object->boundingBox;
		if (box.left > x || box.right <= x || y < box.top || y >= box.bottom)
			continue;

		if (object->partCount != 0) {
			if (!object->parts) {
				warning("SpriteLibrary::spritePicked(): the multipart sprite has no parts");
				continue;
			}

			for (uint16 part = 0; part < object->partCount; part++) {
				const SpritePart &spritePart = object->parts->parts[part];
				if (spritePart.box.left > x || spritePart.box.right <= x || y < spritePart.box.top || y >= spritePart.box.bottom)
					continue;

				if (!spritePart.frame) {
					warning("SpriteLibrary::spritePicked(): the sprite part has no frame");
					continue;
				}

				if (getBitmapPixel(spritePart.frame, _engine->wrapCoordinate(x - spritePart.box.left), _engine->wrapCoordinate(y - spritePart.box.top)) != 0)
					return handle;
			}
		} else {
			if (!object->currentFrame) {
				warning("SpriteLibrary::spritePicked(): the sprite has no frame");
				continue;
			}

			if (getBitmapPixel(object->currentFrame, _engine->wrapCoordinate(x - box.left), _engine->wrapCoordinate(y - box.top)) != 0)
				return handle;
		}
	}

	return 0;
}

void SpriteLibrary::spriteCopyRect(Common::Rect32 &rect, const byte *source, byte *destination) {
	if (!source || !destination)
		return;

	int32 sourceWidth = (int16)READ_LE_UINT16(source + TG_SPR_BITMAP_WIDTH_OFFSET);
	int32 sourceHeight = (int16)READ_LE_UINT16(source + TG_SPR_BITMAP_HEIGHT_OFFSET);

	if (sourceWidth < rect.right)
		rect.right = sourceWidth;

	if (sourceHeight < rect.bottom)
		rect.bottom = sourceHeight;

	int32 width = _engine->wrapCoordinate(rect.right - rect.left);
	int32 height = _engine->wrapCoordinate(rect.bottom - rect.top);
	if (width <= 0 || height <= 0)
		return;

	blitOpaqueRect(destination, source, width, height, rect.left, rect.top, rect.left, rect.top);
}

void SpriteLibrary::spriteDibFree(byte *bitmap) {
	_engine->utilsLibrary()->tgFree(bitmap);
}

bool SpriteLibrary::renderRect(const Common::Rect32 &rect) {
	Common::Rect32 visible;
	if (!intersectRects(rect, _clipRect, visible))
		return true;

	if (!_composeBuffer) {
		warning("SpriteLibrary::renderRect(): the compose buffer does not exist");
		return false;
	}

	int32 width = _engine->wrapSize(visible.width());
	int32 height = _engine->wrapSize(visible.height());
	if (!ensureComposeBufferSize(width, height))
		return false;

	if (_backgroundBitmap)
		blitOpaqueRect(_composeBuffer, _backgroundBitmap, width, height, 0, 0, _engine->wrapCoordinate(visible.left + _scrollX), _engine->wrapCoordinate(visible.top + _scrollY));
	else
		fillBitmapByte(_composeBuffer, 0);

	compositeSpritesInRect(visible);
	blitSpriteToScreen(visible.left, visible.top, _composeBuffer);
	return true;
}

bool SpriteLibrary::repaintUnionOfCurrentAndPreviousRect(uint16 sprite) {
	SpriteObject *object = findSprite(sprite, "repaintUnionOfCurrentAndPreviousRect");
	if (!object)
		return false;

	return renderRect(unionRects(object->boundingBox, object->previousBox));
}

void SpriteLibrary::repaintPreviousRect(uint16 sprite, bool excludeCurrent) {
	SpriteObject *object = findSprite(sprite, "repaintPreviousRect");
	if (!object)
		return;

	Display *display = _engine->display();
	int savedState = 0;

	if (excludeCurrent) {
		savedState = display->saveClipState();
		display->excludeClipRect(narrowRect(object->boundingBox));
	}

	bool wasVisible = object->visible;
	object->visible = false;
	renderRect(object->previousBox);
	object->visible = wasVisible;

	if (savedState != 0)
		display->restoreClipState(savedState);
}

void SpriteLibrary::renderSpriteToSurface(uint16 sprite) {
	SpriteObject *object = findSprite(sprite, "renderSpriteToSurface");
	if (!object || !object->visible)
		return;

	if (object->framePending) {
		applyFrameChange(sprite);

		object = findSprite(sprite, "renderSpriteToSurface");
		if (!object)
			return;
	}

	bool repainted = false;
	if (object->previousValid && object->useUnionRefresh)
		repainted = repaintUnionOfCurrentAndPreviousRect(sprite);

	if (!repainted) {
		if (object->previousValid)
			repaintPreviousRect(sprite, true);

		renderRect(object->boundingBox);
	}

	object->previousBox = object->boundingBox;
	object->previousValid = true;
}

void SpriteLibrary::compositeSpritesInRect(const Common::Rect32 &rect) {
	for (uint16 i = 0; i < _spriteCount; i++) {
		uint16 handle = _spriteTable[i];
		SpriteObject *object = findSprite(handle, "compositeSpritesInRect");
		if (!object || !object->visible)
			continue;

		Common::Rect32 common;
		if (!intersectRects(rect, object->boundingBox, common))
			continue;

		if (_engine->_version >= kVersionV1_1 && object->collisionTarget != 0)
			checkCollision(handle);

		if (object->partCount != 0) {
			if (!object->parts) {
				warning("SpriteLibrary::compositeSpritesInRect(): the multipart sprite has no parts");
				continue;
			}

			compositeSpritePartsIntoBuffer(handle, object->partCount, object->parts->parts, rect);
			continue;
		}

		if (!object->currentFrame) {
			warning("SpriteLibrary::compositeSpritesInRect(): the sprite has no frame");
			continue;
		}

		int32 width = _engine->wrapSize(common.width());
		int32 height = _engine->wrapSize(common.height());
		int32 destinationX = _engine->wrapCoordinate(common.left - rect.left);
		int32 destinationY = _engine->wrapCoordinate(common.top - rect.top);
		int32 sourceX = _engine->wrapCoordinate(common.left - object->boundingBox.left);
		int32 sourceY = _engine->wrapCoordinate(common.top - object->boundingBox.top);

		if (_bkgTransparent && handle != _topmostSprite)
			blitMaskedRect(_composeBuffer, object->currentFrame, width, height, destinationX, destinationY, sourceX, sourceY);
		else
			blitTransparentRect(_composeBuffer, object->currentFrame, width, height, destinationX, destinationY, sourceX, sourceY);
	}
}

void SpriteLibrary::checkCollision(uint16 sprite) {
	SpriteObject *object = findSprite(sprite, "checkCollision");
	if (!object)
		return;

	SpriteObject *target = nullptr;
	for (uint16 i = 0; i < _spriteCount; i++) {
		SpriteObject *candidate = findSprite(_spriteTable[i], "checkCollision");
		if (candidate && candidate->id == object->collisionTarget) {
			target = candidate;
			break;
		}
	}

	if (!target || object->frames.empty() || target->frames.empty() || !target->visible)
		return;

	Common::Rect32 overlap;
	if (!intersectRects(target->boundingBox, object->boundingBox, overlap))
		return;

	if (!object->currentFrame || !target->currentFrame) {
		warning("SpriteLibrary::checkCollision(): the sprite has no current frame");
		return;
	}

	for (int32 y = overlap.top; y < overlap.bottom; y++) {
		for (int32 x = overlap.left; x < overlap.right; x++) {
			if (getBitmapPixel(target->currentFrame, _engine->wrapCoordinate(x - target->boundingBox.left), _engine->wrapCoordinate(y - target->boundingBox.top)) != 0 &&
				getBitmapPixel(object->currentFrame, _engine->wrapCoordinate(x - object->boundingBox.left), _engine->wrapCoordinate(y - object->boundingBox.top)) != 0) {
				_engine->postMessage(kMsgRunScript, object->collisionValue, 0);
				return;
			}
		}
	}
}

void SpriteLibrary::recomputeCelBoxArray(uint16 sprite, const byte *command) {
	SpriteObject *object = findSprite(sprite, "recomputeCelBoxArray");
	if (!object)
		return;

	uint16 count = command[0x0D];
	if (count > TG_SPR_NUM_SPRITE_PARTS) {
		warning("SpriteLibrary::recomputeCelBoxArray(): %d parts do not fit in the part block", count);
		count = TG_SPR_NUM_SPRITE_PARTS;
	}

	object->partCount = (byte)count;

	for (uint16 i = 0; i < count; i++) {
		uint16 index = READ_LE_UINT16(command + 2 + 2 * i);
		if (index >= object->frames.size()) {
			warning("SpriteLibrary::recomputeCelBoxArray(): frame index %d is out of range", index);
			break;
		}

		byte *frame = object->frames[index];
		int32 width = (int16)READ_LE_UINT16(frame + TG_SPR_BITMAP_WIDTH_OFFSET);
		int32 height = (int16)READ_LE_UINT16(frame + TG_SPR_BITMAP_HEIGHT_OFFSET);
		int32 widthMinusOne = _engine->wrapCoordinate(width - 1);
		int32 heightMinusOne = _engine->wrapCoordinate(height - 1);

		SpritePart &part = object->parts->parts[i];
		part.frame = frame;
		part.box.left = _engine->wrapCoordinate(object->x + READ_LE_INT16(frame + TG_SPR_BITMAP_HOT_X_OFFSET) - widthMinusOne / 2);
		part.box.right = _engine->wrapCoordinate(width + part.box.left);
		part.box.top = _engine->wrapCoordinate(object->y + READ_LE_INT16(frame + TG_SPR_BITMAP_HOT_Y_OFFSET) - heightMinusOne / 2);
		part.box.bottom = _engine->wrapCoordinate(height + part.box.top);

		if (i == 0)
			object->boundingBox = part.box;
		else
			object->boundingBox = unionRects(object->boundingBox, part.box);
	}
}

void SpriteLibrary::compositeSpritePartsIntoBuffer(uint16 sprite, uint16 count, const SpritePart *parts, const Common::Rect32 &rect) {
	for (uint16 i = 0; i < count; i++) {
		const SpritePart &part = parts[i];

		Common::Rect32 common;
		if (!intersectRects(rect, part.box, common))
			continue;

		if (!part.frame) {
			warning("SpriteLibrary::compositeSpritePartsIntoBuffer(): the sprite part has no frame");
			continue;
		}

		int32 width = _engine->wrapSize(common.width());
		int32 height = _engine->wrapSize(common.height());
		int32 destinationX = _engine->wrapCoordinate(common.left - rect.left);
		int32 destinationY = _engine->wrapCoordinate(common.top - rect.top);
		int32 sourceX = _engine->wrapCoordinate(common.left - part.box.left);
		int32 sourceY = _engine->wrapCoordinate(common.top - part.box.top);

		if (_bkgTransparent && sprite != _topmostSprite)
			blitMaskedRect(_composeBuffer, part.frame, width, height, destinationX, destinationY, sourceX, sourceY);
		else
			blitTransparentRect(_composeBuffer, part.frame, width, height, destinationX, destinationY, sourceX, sourceY);
	}
}

void SpriteLibrary::blitSpriteToScreen(int32 x, int32 y, const byte *bitmap) {
	int32 dataOffset = READ_LE_UINT16(bitmap);
	int32 width = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_WIDTH_OFFSET);
	int32 pitch = READ_LE_UINT16(bitmap + 4);
	int32 height = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HEIGHT_OFFSET);

	_engine->display()->putBitmapRows((int16)x, (int16)y, (uint16)width, (uint16)height, bitmap + dataOffset, (uint16)pitch, &_colorTable[0][0]);
}

bool SpriteLibrary::ensureComposeBufferSize(int32 width, int32 height) {
	int32 pitch = _engine->wrapSize(width + 3) & ~3;
	uint32 size = (uint32)pitch * height + bitmapHeaderSize();

	WRITE_LE_UINT16(_composeBuffer + 8, size > 0xFDE8 ? 1 : 0);
	WRITE_LE_UINT16(_composeBuffer + TG_SPR_BITMAP_WIDTH_OFFSET, (uint16)width);
	WRITE_LE_UINT16(_composeBuffer + 4, (uint16)pitch);
	WRITE_LE_UINT16(_composeBuffer + TG_SPR_BITMAP_HEIGHT_OFFSET, (uint16)height);

	if (size > _composeBufferCapacity) {
		byte *grown = _engine->utilsLibrary()->tgRealloc(_composeBuffer, size, 0);
		if (!grown)
			return false;

		_composeBuffer = grown;
		_composeBufferCapacity = size;
	}

	return true;
}

bool SpriteLibrary::blitSetupRaw(byte *destination, const byte *source, int32 &width, int32 &height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY, BlitSetup &setup) {
	int32 sourceOffset = READ_LE_UINT16(source);
	int32 sourceWidth = READ_LE_UINT16(source + TG_SPR_BITMAP_WIDTH_OFFSET);
	int32 sourcePitch = READ_LE_UINT16(source + 4);
	int32 sourceHeight = READ_LE_UINT16(source + TG_SPR_BITMAP_HEIGHT_OFFSET);
	int32 destinationOffset = READ_LE_UINT16(destination);
	int32 destinationWidth = READ_LE_UINT16(destination + TG_SPR_BITMAP_WIDTH_OFFSET);
	int32 destinationPitch = READ_LE_UINT16(destination + 4);
	int32 destinationHeight = READ_LE_UINT16(destination + TG_SPR_BITMAP_HEIGHT_OFFSET);

	bool inside = (destinationX >= 0 && destinationY >= 0 && sourceX >= 0 && sourceY >= 0 &&
	               destinationX + width <= destinationWidth && destinationY + height <= destinationHeight &&
	               sourceX + width <= sourceWidth && sourceY + height <= sourceHeight);

	if (!inside) {
		warning("SpriteLibrary::blitSetupRaw(): the rectangle is outside the bitmaps");

		if (destinationX < 0 || destinationY < 0 || sourceX < 0 || sourceY < 0)
			return false;

		int availableWidth = MIN(sourceWidth - sourceX, destinationWidth - destinationX);
		int availableHeight = MIN(sourceHeight - sourceY, destinationHeight - destinationY);
		if (availableWidth <= 0 || availableHeight <= 0)
			return false;

		width = MIN((int)width, availableWidth);
		height = MIN((int)height, availableHeight);
	}

	int32 sourceRow = _engine->wrapSize(sourceHeight - sourceY - height);
	setup.source = source + sourceOffset + (uint32)sourceRow * sourcePitch + sourceX;
	int32 destinationRow = _engine->wrapSize(destinationHeight - destinationY - height);
	setup.destination = destination + destinationOffset + (uint32)destinationRow * destinationPitch + destinationX;
	setup.sourceSkip = sourcePitch - width;
	setup.destinationSkip = destinationPitch - width;
	return true;
}

void SpriteLibrary::blitOpaqueRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) {
	if (width == 0 || height == 0)
		return;

	BlitSetup setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, setup))
		return;

	for (int32 row = 0; row < height; row++) {
		memmove(setup.destination, setup.source, width);
		setup.destination += width + setup.destinationSkip;
		setup.source += width + setup.sourceSkip;
	}
}

void SpriteLibrary::blitTransparentRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) {
	if (width == 0 || height == 0)
		return;

	BlitSetup setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, setup))
		return;

	for (int32 row = 0; row < height; row++) {
		for (int32 column = 0; column < width; column++) {
			byte pixel = setup.source[column];
			if (pixel != 0)
				setup.destination[column] = pixel;
		}

		setup.destination += width + setup.destinationSkip;
		setup.source += width + setup.sourceSkip;
	}
}

void SpriteLibrary::blitMaskedRect(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) {
	if (width == 0 || height == 0)
		return;

	BlitSetup setup;
	if (!blitSetupRaw(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, setup))
		return;

	for (int32 row = 0; row < height; row++) {
		for (int32 column = 0; column < width; column++) {
			byte pixel = setup.source[column];
			if (pixel != 0 && setup.destination[column] != 0)
				setup.destination[column] = pixel;
		}

		setup.destination += width + setup.destinationSkip;
		setup.source += width + setup.sourceSkip;
	}
}

uint16 SpriteLibrary::getBitmapPixel(const byte *bitmap, int32 x, int32 y) {
	int32 dataOffset = READ_LE_UINT16(bitmap);
	int32 width = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_WIDTH_OFFSET);
	int32 pitch = READ_LE_UINT16(bitmap + 4);
	int32 height = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HEIGHT_OFFSET);

	if (x < 0 || x >= width || y < 0 || y >= height) {
		warning("SpriteLibrary::getBitmapPixel(): the pixel is outside the bitmap");
		return 0;
	}

	int32 row = _engine->wrapSize(height - y - 1);
	return bitmap[dataOffset + (uint32)row * pitch + x];
}

void SpriteLibrary::fillBitmapByte(byte *bitmap, uint16 color) {
	int32 dataOffset = READ_LE_UINT16(bitmap);
	int32 pitch = READ_LE_UINT16(bitmap + 4);
	int32 height = READ_LE_UINT16(bitmap + TG_SPR_BITMAP_HEIGHT_OFFSET);

	memset(bitmap + dataOffset, color & 0xFF, (uint32)height * pitch);
}

} // End of namespace Topgun
