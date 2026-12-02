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

#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/games/mol/canvas.h"

namespace Topgun {

void CanvasPlugin::computeViewPieces(CanvasRecord &canvas) {
	Common::Rect32 *source = canvas.sourcePieces;
	Common::Rect32 *destination = canvas.destinationPieces;
	int32 width = canvas.pictureWidth;
	int32 height = canvas.pictureHeight;
	int32 viewWidth = canvas.viewWidth;
	int32 viewHeight = canvas.viewHeight;
	Common::Rect32 rect;

	canvas.pieceCount = 1;

	rect.left = canvas.viewX - canvas.halfViewWidth;
	rect.top = canvas.viewY - canvas.halfViewHeight;
	rect.right = rect.left + viewWidth;
	rect.bottom = rect.top + viewHeight;

	if (rect.left < 0 || width < rect.right || rect.top < 0 || height < rect.bottom) {
		if (rect.left >= 0) {
			if (width > rect.right) {
				if (rect.top >= 0) {
					if (height <= rect.bottom) {
						canvas.pieceCount = 2;

						source[0].left = rect.left;
						source[0].top = rect.top;
						source[0].bottom = height;
						source[0].right = rect.right;
						destination[0].left = 0;
						destination[0].top = 0;
						destination[0].bottom = viewHeight - (rect.bottom - height);
						destination[0].right = viewWidth;

						source[1].top = 0;
						source[1].left = rect.left;
						source[1].bottom = rect.bottom - height;
						source[1].right = rect.right;
						destination[1].top = destination[0].bottom;
						destination[1].left = 0;
						destination[1].bottom = viewHeight;
						destination[1].right = viewWidth;
					}
				} else {
					canvas.pieceCount = 2;

					source[0].top = rect.top + height;
					source[0].left = rect.left;
					source[0].bottom = height;
					source[0].right = rect.right;
					destination[0].left = 0;
					destination[0].top = 0;
					destination[0].bottom = -rect.top;
					destination[0].right = viewWidth;

					source[1].top = 0;
					source[1].left = rect.left;
					source[1].right = rect.right;
					source[1].bottom = rect.bottom;
					destination[1].top = -rect.top;
					destination[1].left = 0;
					destination[1].right = viewWidth;
					destination[1].bottom = viewHeight;
				}
			} else if (rect.top < 0 || height < rect.bottom) {
				canvas.pieceCount = 4;

				if (rect.top >= 0) {
					source[0].left = rect.left;
					source[0].right = width;
					source[0].top = rect.top;
					source[0].bottom = height;
					destination[0].top = 0;
					destination[0].bottom = viewHeight - (rect.bottom - height);
					destination[0].left = 0;
					destination[0].right = viewWidth - (rect.right - width);

					source[1].left = rect.left;
					source[1].right = width;
					source[1].top = 0;
					source[1].bottom = rect.bottom - height;
					destination[1].top = destination[0].bottom;
					destination[1].bottom = viewHeight;
					destination[1].left = 0;
					destination[1].right = viewWidth - (rect.right - width);

					source[2].left = 0;
					source[2].right = rect.right - width;
					source[2].top = rect.top;
					source[2].bottom = height;
					destination[2].top = 0;
					destination[2].bottom = viewHeight - (rect.bottom - height);
					destination[2].left = destination[0].right;
					destination[2].right = viewWidth;

					source[3].left = 0;
					source[3].right = rect.right - width;
					source[3].top = 0;
					source[3].bottom = rect.bottom - height;
					destination[3].top = destination[0].bottom;
				} else {
					source[0].left = rect.left;
					source[0].right = width;
					source[0].top = rect.top + height;
					source[0].bottom = height;
					destination[0].top = 0;
					destination[0].bottom = -rect.top;
					destination[0].left = 0;
					destination[0].right = viewWidth - (rect.right - width);

					source[1].left = rect.left;
					source[1].right = width;
					source[1].top = 0;
					source[1].bottom = rect.bottom;
					destination[1].top = -rect.top;
					destination[1].bottom = viewHeight;
					destination[1].left = 0;
					destination[1].right = viewWidth - (rect.right - width);

					source[2].left = 0;
					source[2].right = rect.right - width;
					source[2].top = rect.top + height;
					source[2].bottom = height;
					destination[2].top = 0;
					destination[2].bottom = -rect.top;
					destination[2].left = destination[0].right;
					destination[2].right = viewWidth;

					source[3].left = 0;
					source[3].right = rect.right - width;
					source[3].top = 0;
					source[3].bottom = rect.bottom;
					destination[3].top = -rect.top;
				}

				destination[3].bottom = viewHeight;
				destination[3].left = destination[0].right;
				destination[3].right = viewWidth;
			} else {
				canvas.pieceCount = 2;

				source[0].left = rect.left;
				source[0].top = rect.top;
				source[0].right = width;
				source[0].bottom = rect.bottom;
				destination[0].left = 0;
				destination[0].top = 0;
				destination[0].right = viewWidth - (rect.right - width);
				destination[0].bottom = viewHeight;

				source[1].left = 0;
				source[1].top = rect.top;
				source[1].right = rect.right - width;
				source[1].bottom = rect.bottom;
				destination[1].left = destination[0].right;
				destination[1].top = 0;
				destination[1].right = viewWidth;
				destination[1].bottom = viewHeight;
			}
		} else if (rect.top < 0 || height < rect.bottom) {
			canvas.pieceCount = 4;

			if (rect.top >= 0) {
				source[0].left = rect.left + width;
				source[0].right = width;
				source[0].top = rect.top;
				source[0].bottom = height;
				destination[0].left = 0;
				destination[0].right = -rect.left;
				destination[0].top = 0;
				destination[0].bottom = viewHeight - (rect.bottom - height);

				source[1].left = rect.left + width;
				source[1].right = width;
				source[1].top = 0;
				source[1].bottom = rect.bottom - height;
				destination[1].left = 0;
				destination[1].right = -rect.left;
				destination[1].top = destination[0].bottom;
				destination[1].bottom = viewHeight;

				source[2].left = 0;
				source[2].right = rect.right;
				source[2].top = rect.top;
				source[2].bottom = height;
				destination[2].left = -rect.left;
				destination[2].right = viewWidth;
				destination[2].top = 0;
				destination[2].bottom = viewHeight - (rect.bottom - height);

				source[3].left = 0;
				source[3].right = rect.right;
				source[3].top = 0;
				source[3].bottom = rect.bottom - height;
				destination[3].left = -rect.left;
				destination[3].right = viewWidth;
				destination[3].top = destination[0].bottom;
			} else {
				source[0].left = rect.left + width;
				source[0].right = width;
				source[0].top = rect.top + height;
				source[0].bottom = height;
				destination[0].left = 0;
				destination[0].right = -rect.left;
				destination[0].top = 0;
				destination[0].bottom = -rect.top;

				source[1].left = rect.left + width;
				source[1].right = width;
				source[1].top = 0;
				source[1].bottom = rect.bottom;
				destination[1].left = 0;
				destination[1].right = -rect.left;
				destination[1].top = -rect.top;
				destination[1].bottom = viewHeight;

				source[2].left = 0;
				source[2].right = rect.right;
				source[2].top = rect.top + height;
				source[2].bottom = height;
				destination[2].left = -rect.left;
				destination[2].right = viewWidth;
				destination[2].top = 0;
				destination[2].bottom = -rect.top;

				source[3].left = 0;
				source[3].right = rect.right;
				source[3].top = 0;
				source[3].bottom = rect.bottom;
				destination[3].left = -rect.left;
				destination[3].right = viewWidth;
				destination[3].top = -rect.top;
			}

			destination[3].bottom = viewHeight;
		} else {
			canvas.pieceCount = 2;

			source[0].left = rect.left + width;
			source[0].top = rect.top;
			source[0].right = width;
			source[0].bottom = rect.bottom;
			destination[0].left = 0;
			destination[0].top = 0;
			destination[0].right = -rect.left;
			destination[0].bottom = viewHeight;

			source[1].left = 0;
			source[1].top = rect.top;
			source[1].right = rect.right;
			source[1].bottom = rect.bottom;
			destination[1].left = -rect.left;
			destination[1].top = 0;
			destination[1].right = viewWidth;
			destination[1].bottom = viewHeight;
		}
	} else {
		source[0] = rect;
		destination[0].left = 0;
		destination[0].top = 0;
		destination[0].right = viewWidth;
		destination[0].bottom = viewHeight;
	}
}

void CanvasPlugin::composeView(CanvasRecord &canvas) {
	for (int32 i = 0; i < canvas.pieceCount; i++) {
		const Common::Rect32 &source = canvas.sourcePieces[i];
		const Common::Rect32 &destination = canvas.destinationPieces[i];

		_host->spriteDibCopy(canvas.viewDib, canvas.pictureDib, destination.right - destination.left, destination.bottom - destination.top, destination.left, destination.top, source.left, source.top);
	}
}

bool CanvasPlugin::scrollCanvas(CanvasRecord &canvas, int32 deltaX, int32 deltaY, bool paint) {
	deltaX = -deltaX;
	deltaY = -deltaY;

	int32 x = canvas.viewX;
	int32 y = canvas.viewY;

	if (!clampScrollStep(canvas, deltaX, deltaY, x, y))
		return false;

	canvas.viewX = x;
	canvas.viewY = y;

	_host->offsetAuxiliaryScrollPos(-deltaX, -deltaY);

	Common::Point32 auxiliary = _host->spriteGetAuxiliaryScrollPos();

	if (canvas.wrapX) {
		if (canvas.pictureBounds.left < auxiliary.x) {
			if (canvas.pictureBounds.right <= auxiliary.x)
				_host->offsetAuxiliaryScrollPos(-canvas.pictureWidth, 0);
		} else {
			_host->offsetAuxiliaryScrollPos(canvas.pictureWidth, 0);
		}
	}

	if (canvas.wrapY) {
		if (canvas.pictureBounds.top < auxiliary.y) {
			if (canvas.pictureBounds.bottom <= auxiliary.y)
				_host->offsetAuxiliaryScrollPos(0, -canvas.pictureHeight);
		} else {
			_host->offsetAuxiliaryScrollPos(0, canvas.pictureHeight);
		}
	}

	for (uint32 i = 0; i < _host->spriteGetNumSprites(); i++) {
		uint16 sprite = _host->spriteGetSprite(i);
		if (sprite == 0)
			continue;

		int32 data = _host->spriteGetUserData(sprite);
		if (data == 0)
			continue;

		CanvasSpriteData *entry = spriteDataFromHandle(data);
		if (!entry || entry->canvas != canvas.index)
			continue;

		Common::Rect32 bounds;

		_host->spriteScrollOffset(sprite, -deltaX, -deltaY);
		_host->spriteGetBounds(sprite, bounds);

		if (canvas.wrapX) {
			if (canvas.pictureBounds.left <= bounds.right) {
				if (canvas.pictureBounds.right < bounds.left)
					_host->spriteScrollOffset(sprite, -canvas.pictureWidth, 0);
			} else {
				_host->spriteScrollOffset(sprite, canvas.pictureWidth, 0);
			}
		}

		if (canvas.wrapY) {
			if (canvas.pictureBounds.top <= bounds.bottom) {
				if (canvas.pictureBounds.bottom < bounds.top)
					_host->spriteScrollOffset(sprite, 0, -canvas.pictureHeight);
			} else {
				_host->spriteScrollOffset(sprite, 0, canvas.pictureHeight);
			}
		}
	}

	computeViewPieces(canvas);
	composeView(canvas);

	if (paint && canvas.scrollDevice) {
		Common::Rect32 update;

		_host->spriteScrollDC(canvas.scrollBounds, -deltaX, -deltaY, update);
		_host->spritePaintRect(update, false);
	} else if (paint) {
		_host->spritePaint(canvas.sprite);
	}

	return true;
}

bool CanvasPlugin::clampScrollStep(CanvasRecord &canvas, int32 &deltaX, int32 &deltaY, int32 &x, int32 &y) {
	bool result = true;

	if (deltaX != 0 && canvas.wrapX) {
		x += deltaX;
		x %= canvas.pictureWidth;
		if (x < 0)
			x += canvas.pictureWidth;
	} else if (deltaX != 0) {
		int32 target = deltaX + x;
		int32 margin = canvas.halfViewWidth + 2;

		if (canvas.halfViewWidth < target) {
			if (canvas.pictureWidth - margin <= target) {
				deltaX = canvas.pictureWidth - margin - x;
				target = canvas.pictureWidth - margin;
				if (deltaX == 0)
					result = false;
			}
		} else {
			deltaX = canvas.halfViewWidth - x;
			target = canvas.halfViewWidth;
			if (deltaX == 0)
				result = false;
		}

		x = target;
	}

	if (deltaY != 0 && canvas.wrapY) {
		y += deltaY;
		y %= canvas.pictureHeight;
		if (y < 0)
			y += canvas.pictureHeight;
	} else if (deltaY != 0) {
		int32 target = deltaY + y;
		int32 margin = canvas.halfViewHeight + 2;

		if (canvas.halfViewHeight < target) {
			if (canvas.pictureHeight - margin <= target) {
				deltaY = canvas.pictureHeight - margin - y;
				target = canvas.pictureHeight - margin;
				if (deltaY == 0)
					result = false;
			}
		} else {
			deltaY = canvas.halfViewHeight - y;
			target = canvas.halfViewHeight;
			if (deltaY == 0)
				result = false;
		}

		y = target;
	}

	return result;
}

int32 CanvasPlugin::scriptCanvasOffsetViewPos(int32 index, int32 deltaX, int32 deltaY) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];
	if (!canvas.viewDib)
		return 0;

	return scrollCanvas(canvas, deltaX, deltaY, false) ? 1 : 0;
}

int32 CanvasPlugin::scriptCanvasPaint(int32 index) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];
	if (!canvas.viewDib)
		return 0;

	_host->spritePaint(canvas.sprite);

	return 1;
}

int32 CanvasPlugin::scriptCanvasScroll(int32 index, int32 deltaX, int32 deltaY) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];
	if (!canvas.viewDib)
		return 0;

	return scrollCanvas(canvas, deltaX, deltaY, true) ? 1 : 0;
}

int32 CanvasPlugin::scriptCanvasScrollFrameRate(int32 index, int32 deltaX, int32 deltaY, int32 milliseconds) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];
	if (!canvas.viewDib)
		return 0;

	uint32 deadline = g_system->getMillis() + milliseconds;
	int32 result = scrollCanvas(canvas, deltaX, deltaY, true) ? 1 : 0;

	while (g_system->getMillis() < deadline)
		_host->spriteAnimate();

	return result;
}

int32 CanvasPlugin::scriptCanvasSetViewPos(int32 index, int32 x, int32 y) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];
	if (!canvas.viewDib)
		return 0;

	_host->spriteSetAuxiliaryScrollPos(Common::Point32(0, 0));

	canvas.viewX = canvas.centerX;
	canvas.viewY = canvas.centerY;

	for (uint32 i = 0; i < _host->spriteGetNumSprites(); i++) {
		uint16 sprite = _host->spriteGetSprite(i);
		if (sprite == 0)
			continue;

		int32 data = _host->spriteGetUserData(sprite);
		if (data == 0)
			continue;

		CanvasSpriteData *entry = spriteDataFromHandle(data);
		if (entry && entry->canvas == index)
			_host->spriteScrollPosition(sprite, entry->x, entry->y);
	}

	return scrollCanvas(canvas, x, y, false) ? 1 : 0;
}

int32 CanvasPlugin::scriptCanvasShow(int32 index, int32 show) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];
	if (!canvas.viewDib)
		return 0;

	int32 previous = canvas.shown;
	canvas.shown = show;

	_host->spriteShow(canvas.sprite, kCanvasViewCell, canvas.shown != 0);

	return previous;
}

} // End of namespace Topgun
