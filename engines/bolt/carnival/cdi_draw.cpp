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

#include "bolt/bolt.h"

namespace Bolt {

bool BoltEngine::isViewPort(const byte *object) {
	return (object[0] & 0x80) != 0;
}

void BoltEngine::drawPic(byte *src, byte *dest, int16 x, int16 y) {
	byte *destObject = dest;
	byte *clipRectPtr;
	byte *srcPixels;
	byte *destPixels;
	byte *destRow;
	const byte *token;
	byte colorMap[256];
	byte rect[8];
	byte maskValue;
	byte xorValue;
	byte value;
	byte color;
	byte first;
	byte count;
	uint16 srcFlags;
	uint16 page;
	uint16 counter;
	uint16 skipLeft = 0;
	uint16 skipTop = 0;
	uint32 srcOffset = 0;
	uint32 destSize;
	int32 destOffset;
	int32 rowOffset;
	int32 srcStride;
	int32 destStride;
	int16 srcX;
	int16 srcY;
	int16 destX;
	int16 destY;
	int16 width;
	int16 height;
	int16 srcWidth;
	int16 destWidth;
	int16 destHeight;
	int16 left;
	int16 right;
	int16 top;
	int16 bottom;
	int16 delta;
	int16 remaining;
	int16 skipCount;
	int16 runLength;
	int16 row;
	int16 column;
	int32 i;
	bool needSkip = false;
	bool transparent;
	bool recolor;
	bool crossingRun;
	bool rowDone;
	ViewPortAddHook addHook;

	if (isViewPort(dest))
		dest = getResolvedPtr(dest, CDI_VIEWPORT_PAGE_PIC);

	if (isViewPort(src))
		src = getResolvedPtr(src, CDI_VIEWPORT_PAGE_PIC);

	if (src == nullptr || dest == nullptr) {
		warning("BoltEngine::drawPic(): The picture or the view port has no page");
		return;
	}

	srcPixels = getResolvedPtr(src, 0x12);
	destPixels = getResolvedPtr(dest, 0x12);
	if (srcPixels == nullptr || destPixels == nullptr) {
		warning("BoltEngine::drawPic(): The picture has no pixels");
		return;
	}

	srcFlags = READ_UINT16(src);
	srcX = (int16)READ_UINT16(src + 6);
	srcY = (int16)READ_UINT16(src + 8);
	destX = (int16)READ_UINT16(dest + 6);
	destY = (int16)READ_UINT16(dest + 8);
	srcWidth = (int16)READ_UINT16(src + 0x0A);
	destWidth = (int16)READ_UINT16(dest + 0x0A);
	destHeight = (int16)READ_UINT16(dest + 0x0C);

	x = (int16)(x + srcX);
	x = (int16)(x - destX);
	y = (int16)(y + srcY);
	y = (int16)(y - destY);
	width = srcWidth;
	height = (int16)READ_UINT16(src + 0x0C);

	transparent = (srcFlags & 0x0002) != 0;
	maskValue = src[3];
	xorValue = src[4];
	recolor = (maskValue != 0xFF);

	for (i = 0; i < 256; i++)
		colorMap[i] = recolor ? (byte)((i & maskValue) ^ xorValue) : (byte)i;

	if (srcFlags & 0x0001) {
		if (_clipPtr != nullptr)
			clipRectPtr = _clipPtr;
		else if (isViewPort(destObject))
			clipRectPtr = destObject + CDI_VIEWPORT_CLIP_RECT;
		else
			clipRectPtr = nullptr;

		if (clipRectPtr != nullptr) {
			left = (int16)(READ_BE_UINT16(clipRectPtr) - destX);
			right = (int16)(left + READ_BE_UINT16(clipRectPtr + 4));
			top = (int16)(READ_BE_UINT16(clipRectPtr + 2) - destY);
			bottom = (int16)(top + READ_BE_UINT16(clipRectPtr + 6));
		} else {
			left = 0;
			top = 0;
			bottom = destHeight;
			right = destWidth;
		}

		delta = (int16)(x - left);
		if (delta < 0) {
			x = left;
			width = (int16)(width + delta);
			if (width <= 0)
				return;

			srcOffset = (uint16)(0 - delta);
			skipLeft = (uint16)(0 - delta);
			needSkip = true;
		}

		delta = (int16)(y - top);
		if (delta < 0) {
			y = top;
			height = (int16)(height + delta);
			if (height <= 0)
				return;

			srcOffset += (uint32)(uint16)(0 - delta) * (uint16)srcWidth;
			skipTop = (uint16)(0 - delta);
			needSkip = true;
		}

		delta = (int16)(x + width - right);
		if (delta > 0) {
			width = (int16)(width - delta);
			if (width <= 0)
				return;

			needSkip = true;
		}

		delta = (int16)(y + height - bottom);
		if (delta > 0) {
			height = (int16)(height - delta);
			if (height <= 0)
				return;
		}
	}

	if (!(srcFlags & 0x0800) && _saveBack != 0 && isViewPort(destObject)) {
		addHook = getViewPortAddHook(destObject, CDI_VIEWPORT_ADD_HOOK);

		if (addHook != nullptr) {
			WRITE_BE_UINT16(rect, (uint16)(x + destX));
			WRITE_BE_UINT16(rect + 2, (uint16)(y + destY));
			WRITE_BE_UINT16(rect + 4, (uint16)width);
			WRITE_BE_UINT16(rect + 6, (uint16)height);

			addHook(destObject, READ_BE_UINT16(destObject + CDI_VIEWPORT_PAGE), rect);
		} else {
			page = READ_BE_UINT16(destObject + CDI_VIEWPORT_PAGE);
			counter = READ_BE_UINT16(destObject + CDI_VIEWPORT_RECT_COUNTS + page * 2);

			if (counter != 0xFFFF) {
				clipRectPtr = getResolvedPtr(destObject, CDI_VIEWPORT_RECT_LISTS + page * 4);

				if (clipRectPtr == nullptr || counter >= 32) {
					warning("BoltEngine::drawPic(): The save rectangle list of page %u is full or missing", page);
					WRITE_BE_UINT16(destObject + CDI_VIEWPORT_RECT_COUNTS + page * 2, 0xFFFF);
				} else {
					clipRectPtr += counter * 8;
					WRITE_BE_UINT16(clipRectPtr, (uint16)(x + destX));
					WRITE_BE_UINT16(clipRectPtr + 2, (uint16)(y + destY));
					WRITE_BE_UINT16(clipRectPtr + 4, (uint16)width);
					WRITE_BE_UINT16(clipRectPtr + 6, (uint16)height);
					WRITE_BE_UINT16(destObject + CDI_VIEWPORT_RECT_COUNTS + page * 2, (uint16)(counter + 1));
				}
			}
		}
	}

	destSize = (uint32)(uint16)destWidth * (uint16)destHeight;
	destOffset = (int32)((uint32)(uint16)y * (uint16)destWidth) + x;

	if (!(srcFlags & 0x0100)) {
		srcPixels += srcOffset;
		srcStride = srcWidth - width;
		destStride = destWidth - width;

		if (height <= 0) {
			warning("BoltEngine::drawPic(): The picture has no rows");
			return;
		}

		for (row = 0; row < height; row++) {
			if (destOffset < 0 || (uint32)destOffset + width > destSize) {
				warning("BoltEngine::drawPic(): The picture is drawn outside of its destination");
				return;
			}

			destRow = destPixels + destOffset;

			if (maskValue == 0xFF) {
				if (!transparent) {
					memcpy(destRow, srcPixels, width);
				} else {
					for (column = 0; column < width; column++) {
						if (srcPixels[column] != 0)
							destRow[column] = srcPixels[column];
					}
				}
			} else {
				for (column = 0; column < width; column++) {
					if (!transparent || srcPixels[column] != 0)
						destRow[column] = colorMap[srcPixels[column]];
				}
			}

			srcPixels += width + srcStride;
			destOffset += width + destStride;
		}

		return;
	}

	token = srcPixels;

	if (!needSkip) {
		for (row = 0; row < height; row++) {
			rowOffset = destOffset + row * destWidth;
			if (rowOffset < 0 || (uint32)rowOffset + width > destSize) {
				warning("BoltEngine::drawPic(): The picture is drawn outside of its destination");
				return;
			}

			destRow = destPixels + rowOffset;
			remaining = width;

			for (;;) {
				first = *token++;

				if (!(first & 0x80)) {
					if (remaining == 0) {
						warning("BoltEngine::drawPic(): The row has more pixels than the picture width");
						return;
					}

					if (!transparent || first != 0)
						*destRow = colorMap[first];

					destRow++;
					remaining--;
					continue;
				}

				count = *token++;
				color = first & 0x7F;

				if (count != 0) {
					if (count > remaining) {
						warning("BoltEngine::drawPic(): The run is longer than the rest of the row");
						return;
					}

					remaining = (int16)(remaining - count);

					if (!transparent || color != 0) {
						value = colorMap[color];
						for (i = 0; i < count; i++)
							destRow[i] = value;
					}

					destRow += count;
					continue;
				}

				if (!transparent || color != 0) {
					value = colorMap[color];
					for (i = 0; i < remaining; i++)
						destRow[i] = value;
				}

				break;
			}
		}

		return;
	}

	token += _xp->rleDataSize(token, skipTop);

	for (row = 0; row < height; row++) {
		rowOffset = destOffset + row * destWidth;
		if (rowOffset < 0 || (uint32)rowOffset + width > destSize) {
			warning("BoltEngine::drawPic(): The picture is drawn outside of its destination");
			return;
		}

		destRow = destPixels + rowOffset;
		remaining = width;
		skipCount = (int16)skipLeft;
		crossingRun = false;
		rowDone = false;
		runLength = 0;
		color = 0;

		for (;;) {
			skipCount--;
			if (skipCount == -1)
				break;

			first = *token++;
			if (!(first & 0x80))
				continue;

			count = *token++;
			color = first & 0x7F;

			if (count == 0) {
				if (!transparent || color != 0) {
					value = colorMap[color];
					for (i = 0; i < remaining; i++)
						destRow[i] = value;
				}

				rowDone = true;
				break;
			}

			runLength = (int16)(count - 1);
			if (runLength > skipCount) {
				runLength = (int16)(runLength - skipCount);
				crossingRun = true;
				break;
			}

			skipCount = (int16)(skipCount - runLength);
		}

		if (!rowDone) {
			for (;;) {
				if (!crossingRun) {
					first = *token++;

					if (!(first & 0x80)) {
						if (!transparent || first != 0)
							*destRow = colorMap[first];

						destRow++;
						remaining--;

						if (remaining == 0) {
							token += _xp->rleDataSize(token, 1);
							break;
						}

						continue;
					}

					count = *token++;
					color = first & 0x7F;

					if (count == 0) {
						if (!transparent || color != 0) {
							value = colorMap[color];
							for (i = 0; i < remaining; i++)
								destRow[i] = value;
						}

						break;
					}

					runLength = count;
				}

				crossingRun = false;

				if (runLength > remaining)
					runLength = remaining;

				remaining = (int16)(remaining - runLength);

				if (!transparent || color != 0) {
					value = colorMap[color];
					for (i = 0; i < runLength; i++)
						destRow[i] = value;
				}

				destRow += runLength;

				if (remaining == 0) {
					token += _xp->rleDataSize(token, 1);
					break;
				}
			}
		}
	}
}

void BoltEngine::fillPic(byte *pic, byte color) {
	byte *pixels;
	uint32 count;
	uint16 height;
	uint16 i;

	if (isViewPort(pic))
		pic = getResolvedPtr(pic, CDI_VIEWPORT_PAGE_PIC);

	pixels = getResolvedPtr(pic, 0x12);

	if (pixels == nullptr) {
		warning("BoltEngine::fillPic(): The picture has no pixels");
		return;
	}

	if (!(READ_UINT16(pic) & 0x0100)) {
		count = (uint32)READ_UINT16(pic + 0x0A) * READ_UINT16(pic + 0x0C);

		if (count == 0) {
			warning("BoltEngine::fillPic(): The picture is empty");
			return;
		}

		memset(pixels, color, count - 1);
		return;
	}

	height = READ_UINT16(pic + 0x0C);

	if (height == 0) {
		warning("BoltEngine::fillPic(): The picture has no rows");
		return;
	}

	for (i = 0; i < height; i++) {
		*pixels++ = color | 0x80;
		*pixels++ = 0;
	}
}

int32 BoltEngine::readPix(byte *pic, int16 x, int16 y) {
	byte *pixels;
	const byte *token;
	uint32 offset;
	uint32 size;
	int32 position;
	int16 row;
	int16 column;
	uint16 width;
	uint16 counter;
	byte first;
	byte count;
	byte low;

	if (isViewPort(pic))
		pic = getResolvedPtr(pic, CDI_VIEWPORT_PAGE_PIC);

	pixels = getResolvedPtr(pic, 0x12);

	row = (int16)(y - (int16)READ_UINT16(pic + 8));
	column = (int16)(x - (int16)READ_UINT16(pic + 6));

	if (!(READ_UINT16(pic) & 0x0100)) {
		width = READ_UINT16(pic + 0x0A);
		offset = (uint32)width * (uint16)row;
		position = (int32)offset + column;
		size = (uint32)width * READ_UINT16(pic + 0x0C);

		if (position < 0 || (uint32)position >= size) {
			warning("BoltEngine::readPix(): The position (%d, %d) is outside of the picture", x, y);
			return 0;
		}

		return pixels[position];
	}

	if (row < 0)
		return -1;

	token = pixels;

	token += _xp->rleDataSize(token, (uint16)row);

	if (column < 0)
		return -1;

	counter = (uint16)column;

	for (;;) {
		first = *token++;

		if (!(first & 0x80)) {
			counter--;
			if (counter == 0xFFFF)
				return (int32)(0xFFFFFF00 | first);

			continue;
		}

		count = *token++;

		if (count != 0) {
			low = (byte)(counter - count);
			counter = (uint16)((counter & 0xFF00) | low);

			if (!(low & 0x80))
				continue;
		}

		return (int32)(0xFFFFFF00 | (first & 0x7F));
	}
}

void BoltEngine::quickBox(byte *pic, int16 width, int16 height) {
	byte *destPic = pic;
	byte *pixels;
	int16 rect[4];
	int16 destWidth;
	int32 offset;
	int32 rowOffset;
	uint32 destSize;
	int16 alignment;
	int16 rowWidth;
	int16 row;

	if (isViewPort(pic))
		destPic = getResolvedPtr(pic, CDI_VIEWPORT_PAGE_PIC);

	rect[0] = _drawInfo.x;
	rect[1] = _drawInfo.y;
	rect[2] = width;
	rect[3] = height;

	if (!clipRectCDi(pic, rect))
		return;

	pixels = getResolvedPtr(destPic, 0x12);
	destWidth = (int16)READ_UINT16(destPic + 0x0A);
	destSize = (uint32)(uint16)destWidth * READ_UINT16(destPic + 0x0C);

	rect[0] = (int16)(rect[0] - (int16)READ_UINT16(destPic + 6));
	rect[1] = (int16)(rect[1] - (int16)READ_UINT16(destPic + 8));

	offset = (int32)((uint32)(uint16)rect[1] * (uint16)destWidth) + rect[0];

	alignment = (int16)(offset & 3);
	if (alignment != 0) {
		rect[2] = (int16)(rect[2] + alignment);
		offset -= alignment;
	}

	if (rect[2] > 0x180) {
		warning("BoltEngine::quickBox(): The box is wider than a plane line");
		return;
	}

	rowWidth = (int16)((rect[2] + 3) & 0xFFFC);

	for (row = 0; row < rect[3]; row++) {
		rowOffset = offset + row * destWidth;
		if (rowOffset < 0 || (uint32)rowOffset + rowWidth > destSize) {
			warning("BoltEngine::quickBox(): The box is outside of the picture");
			return;
		}

		memset(pixels + rowOffset, (byte)_drawInfo.color, rowWidth);
	}
}

bool BoltEngine::clipRectCDi(byte *object, int16 *rect) {
	int32 clipLeft;
	int32 clipTop;
	int32 clipRight;
	int32 clipBottom;
	int32 x = rect[0];
	int32 y = rect[1];
	int32 w = rect[2];
	int32 h = rect[3];

	if (_clipPtr != nullptr) {
		clipLeft = (int16)READ_BE_UINT16(_clipPtr);
		clipTop = (int16)READ_BE_UINT16(_clipPtr + 2);
		clipRight = (int16)(clipLeft + READ_BE_UINT16(_clipPtr + 4));
		clipBottom = (int16)(clipTop + READ_BE_UINT16(_clipPtr + 6));
	} else if (isViewPort(object)) {
		clipLeft = (int16)READ_BE_UINT16(object + CDI_VIEWPORT_CLIP_RECT);
		clipTop = (int16)READ_BE_UINT16(object + CDI_VIEWPORT_CLIP_RECT + 2);
		clipRight = (int16)(clipLeft + READ_BE_UINT16(object + CDI_VIEWPORT_CLIP_RECT + 4));
		clipBottom = (int16)(clipTop + READ_BE_UINT16(object + CDI_VIEWPORT_CLIP_RECT + 6));
	} else {
		clipLeft = (int16)READ_UINT16(object + 6);
		clipTop = (int16)READ_UINT16(object + 8);
		clipRight = (int16)(clipLeft + READ_UINT16(object + 0x0A));
		clipBottom = (int16)(clipTop + READ_UINT16(object + 0x0C));
	}

	if (clipLeft > x) {
		if (clipLeft >= w + x)
			return false;

		w = (int16)(w + x - clipLeft);
		x = clipLeft;
	}

	if (clipRight <= w + x) {
		if (clipRight <= x)
			return false;

		w = (int16)(clipRight - x);
	}

	if (clipTop > y) {
		if (clipTop >= h + y)
			return false;

		h = (int16)(h + y - clipTop);
		y = clipTop;
	}

	if (clipBottom <= h + y) {
		if (clipBottom <= y)
			return false;

		h = (int16)(clipBottom - y);
	}

	rect[0] = (int16)x;
	rect[1] = (int16)y;
	rect[2] = (int16)w;
	rect[3] = (int16)h;

	return true;
}

void BoltEngine::restoreBack(byte *list, uint16 count, byte *background, byte *dest) {
	int16 savedSaveBack = _saveBack;

	_saveBack = 0;

	if (count == 0xFFFF) {
		_clipPtr = nullptr;
		drawPic(background, dest, 0, 0);
	} else if (count != 0) {
		do {
			count--;
			_clipPtr = list + (uint32)count * 8;
			drawPic(background, dest, 0, 0);
		} while (count != 0);
	}

	_saveBack = savedSaveBack;
}

void BoltEngine::replaceBack(byte *list, uint16 count, uint16 color, byte *dest) {
	uint16 savedColor = _drawInfo.color;
	byte *rect;

	_drawInfo.color = color;

	if (count == 0xFFFF) {
		_drawInfo.x = 0;
		_drawInfo.y = 0;
		quickBox(dest, (int16)READ_UINT16(dest + 0x0A), (int16)READ_UINT16(dest + 0x0C));
	} else if (count != 0) {
		do {
			count--;
			rect = list + (uint32)count * 8;
			_drawInfo.x = (int16)READ_BE_UINT16(rect);
			_drawInfo.y = (int16)READ_BE_UINT16(rect + 2);
			quickBox(dest, (int16)READ_BE_UINT16(rect + 4), (int16)READ_BE_UINT16(rect + 6));
		} while (count != 0);
	}

	_drawInfo.color = savedColor;
}

void BoltEngine::setUpViewPort(byte *viewPort, byte *clipObject, const byte *rect, ViewPortHook setUpHook, ViewPortAddHook addHook, ViewPortHook restoreHook) {
	byte *page = getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PIC);
	int16 x;
	int16 y;
	uint16 w;
	uint16 h;
	int16 clipX = 0;
	int16 clipY = 0;
	int16 clipW = 0;
	int16 clipH = 0;
	int16 delta;
	int16 pass;

	if (page == nullptr) {
		warning("BoltEngine::setUpViewPort(): The view port has no page");
		return;
	}

	x = (int16)(READ_BE_UINT16(viewPort + CDI_VIEWPORT_X) + READ_UINT16(page + 6));
	y = (int16)(READ_BE_UINT16(viewPort + CDI_VIEWPORT_Y) + READ_UINT16(page + 8));
	w = READ_BE_UINT16(viewPort + CDI_VIEWPORT_WIDTH);
	h = READ_BE_UINT16(viewPort + CDI_VIEWPORT_HEIGHT);

	for (pass = 0; pass < 2; pass++) {
		if (pass == 0) {
			if (clipObject == nullptr)
				continue;

			clipX = (int16)READ_UINT16(clipObject + 6);
			clipY = (int16)READ_UINT16(clipObject + 8);
			clipW = (int16)READ_UINT16(clipObject + 0x0A);
			clipH = (int16)READ_UINT16(clipObject + 0x0C);
		} else {
			if (rect == nullptr)
				continue;

			clipX = (int16)READ_BE_UINT16(rect);
			clipY = (int16)READ_BE_UINT16(rect + 2);
			clipW = (int16)READ_BE_UINT16(rect + 4);
			clipH = (int16)READ_BE_UINT16(rect + 6);
		}

		delta = (int16)(clipX - x);
		if (delta > 0) {
			x = clipX;
			w = (uint16)((w >= delta) ? (w - delta) : 0);
		}

		delta = (int16)(clipY - y);
		if (delta > 0) {
			y = clipY;
			h = (uint16)((h >= delta) ? (h - delta) : 0);
		}

		delta = (int16)((int16)(x + w) - (int16)(clipX + clipW));
		if (delta > 0)
			w = (uint16)((w >= delta) ? (w - delta) : 0);

		delta = (int16)((int16)(y + h) - (int16)(clipY + clipH));
		if (delta > 0)
			h = (uint16)((h >= delta) ? (h - delta) : 0);
	}

	setResolvedPtr(viewPort, CDI_VIEWPORT_BACKGROUND, clipObject);
	WRITE_BE_UINT16(viewPort + CDI_VIEWPORT_UNUSED_WORD, 0);
	WRITE_BE_UINT16(viewPort + CDI_VIEWPORT_CLIP_RECT, (uint16)x);
	WRITE_BE_UINT16(viewPort + CDI_VIEWPORT_CLIP_RECT + 2, (uint16)y);
	WRITE_BE_UINT16(viewPort + CDI_VIEWPORT_CLIP_RECT + 4, w);
	WRITE_BE_UINT16(viewPort + CDI_VIEWPORT_CLIP_RECT + 6, h);

	setViewPortHook(viewPort, CDI_VIEWPORT_SETUP_HOOK, setUpHook);
	setViewPortAddHook(viewPort, CDI_VIEWPORT_ADD_HOOK, addHook);
	setViewPortHook(viewPort, CDI_VIEWPORT_RESTORE_HOOK, restoreHook);

	if (setUpHook != nullptr)
		setUpHook(viewPort);
}

void BoltEngine::setUpNoSaveBack(byte *viewPort) {
	byte *background = getResolvedPtr(viewPort, CDI_VIEWPORT_BACKGROUND);
	byte *savedClipPtr;
	uint16 pages;
	uint16 i;

	if (background != nullptr) {
		WRITE_UINT16(background, READ_UINT16(background) | 0x0001);

		savedClipPtr = _clipPtr;
		_clipPtr = viewPort + CDI_VIEWPORT_CLIP_RECT;
		drawPic(background, getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PIC), 0, 0);
		_clipPtr = savedClipPtr;
	}

	pages = READ_BE_UINT16(viewPort + CDI_VIEWPORT_PAGE_COUNT);

	for (i = 0; i < pages; i++)
		WRITE_BE_UINT16(viewPort + CDI_VIEWPORT_RECT_COUNTS + i * 2, (READ_BE_UINT16(viewPort + CDI_VIEWPORT_PAGE) == i) ? 0 : 0xFFFF);
}

void BoltEngine::setUpSaveRect(byte *viewPort) {
	byte *background = getResolvedPtr(viewPort, CDI_VIEWPORT_BACKGROUND);
	byte *savedClipPtr;
	uint16 pages;
	uint16 i;

	if (background != nullptr) {
		WRITE_UINT16(background, READ_UINT16(background) | 0x0001);

		savedClipPtr = _clipPtr;
		_clipPtr = viewPort + CDI_VIEWPORT_CLIP_RECT;
		drawPic(background, getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PIC), 0, 0);
		_clipPtr = savedClipPtr;
	}

	pages = READ_BE_UINT16(viewPort + CDI_VIEWPORT_PAGE_COUNT);

	for (i = 0; i < pages; i++)
		WRITE_BE_UINT16(viewPort + CDI_VIEWPORT_RECT_COUNTS + i * 2, (READ_BE_UINT16(viewPort + CDI_VIEWPORT_PAGE) == i) ? 0 : 0xFFFF);
}

void BoltEngine::setUpFillRect(byte *viewPort) {
	byte *background = getResolvedPtr(viewPort, CDI_VIEWPORT_BACKGROUND);
	byte *page;
	byte *savedClipPtr;
	uint16 pages;
	uint16 i;

	if (background != nullptr) {
		WRITE_UINT16(background, READ_UINT16(background) | 0x0001);

		savedClipPtr = _clipPtr;
		_clipPtr = viewPort + CDI_VIEWPORT_CLIP_RECT;
		drawPic(background, getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PIC), 0, 0);
		_clipPtr = savedClipPtr;
	} else {
		_drawInfo.color = READ_BE_UINT16(viewPort + CDI_VIEWPORT_FILL_COLOR);
		_drawInfo.x = 0;
		_drawInfo.y = 0;

		page = getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PIC);
		quickBox(page, (int16)READ_UINT16(page + 0x0A), (int16)READ_UINT16(page + 0x0C));
	}

	pages = READ_BE_UINT16(viewPort + CDI_VIEWPORT_PAGE_COUNT);

	for (i = 0; i < pages; i++)
		WRITE_BE_UINT16(viewPort + CDI_VIEWPORT_RECT_COUNTS + i * 2, (READ_BE_UINT16(viewPort + CDI_VIEWPORT_PAGE) == i) ? 0 : 0xFFFF);
}

void BoltEngine::addRectNoSaveBack(byte *viewPort, uint16 page, byte *rect) {
}

void BoltEngine::restoreNoSaveBack(byte *viewPort) {
}

void BoltEngine::restoreSaveRect(byte *viewPort) {
	byte *background = getResolvedPtr(viewPort, CDI_VIEWPORT_BACKGROUND);
	uint16 page;

	if (background != nullptr) {
		page = READ_BE_UINT16(viewPort + CDI_VIEWPORT_PAGE);
		restoreBack(getResolvedPtr(viewPort, CDI_VIEWPORT_RECT_LISTS + page * 4), READ_BE_UINT16(viewPort + CDI_VIEWPORT_RECT_COUNTS + page * 2), background, getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PIC));
	}
}

void BoltEngine::restoreFillRect(byte *viewPort) {
	byte *background = getResolvedPtr(viewPort, CDI_VIEWPORT_BACKGROUND);
	uint16 page = READ_BE_UINT16(viewPort + CDI_VIEWPORT_PAGE);
	uint16 count = READ_BE_UINT16(viewPort + CDI_VIEWPORT_RECT_COUNTS + page * 2);
	byte *list = getResolvedPtr(viewPort, CDI_VIEWPORT_RECT_LISTS + page * 4);

	if (count == 0xFFFF && background != nullptr)
		restoreBack(list, 0xFFFF, background, getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PIC));
	else
		replaceBack(list, count, READ_BE_UINT16(viewPort + CDI_VIEWPORT_FILL_COLOR), getResolvedPtr(viewPort, CDI_VIEWPORT_PAGE_PIC));
}

void BoltEngine::setUpNoSaveBackCb(byte *viewPort) {
	((BoltEngine *)g_engine)->setUpNoSaveBack(viewPort);
}

void BoltEngine::setUpSaveRectCb(byte *viewPort) {
	((BoltEngine *)g_engine)->setUpSaveRect(viewPort);
}

void BoltEngine::setUpFillRectCb(byte *viewPort) {
	((BoltEngine *)g_engine)->setUpFillRect(viewPort);
}

void BoltEngine::addRectNoSaveBackCb(byte *viewPort, uint16 page, byte *rect) {
	((BoltEngine *)g_engine)->addRectNoSaveBack(viewPort, page, rect);
}

void BoltEngine::restoreNoSaveBackCb(byte *viewPort) {
	((BoltEngine *)g_engine)->restoreNoSaveBack(viewPort);
}

void BoltEngine::restoreSaveRectCb(byte *viewPort) {
	((BoltEngine *)g_engine)->restoreSaveRect(viewPort);
}

void BoltEngine::restoreFillRectCb(byte *viewPort) {
	((BoltEngine *)g_engine)->restoreFillRect(viewPort);
}

} // End of namespace Bolt
