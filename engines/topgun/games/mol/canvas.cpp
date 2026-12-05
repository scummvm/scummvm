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

#include "topgun/games/mol/canvas.h"
#include "topgun/topgun_v1_0.h"

namespace Topgun {

static const char *const kCanvasFunctionNames[kCanvasFunctionCount] = {
	"NewCanvas",
	"FreeCanvas",
	"CanvasAttachSprite",
	"CanvasCreateView",
	"CanvasEnableClipping",
	"CanvasEnablePanning",
	"CanvasEnableScrollDC",
	"CanvasGetBounds",
	"CanvasGetDimensions",
	"CanvasGetFocus",
	"CanvasGetSprite",
	"CanvasGetViewDimensions",
	"CanvasGetViewPos",
	"CanvasGetViewBounds",
	"CanvasOffsetViewPos",
	"CanvasPaint",
	"CanvasScroll",
	"CanvasScrollFrameRate",
	"CanvasSetFocus",
	"CanvasSetViewPos",
	"CanvasShow",
	"CanvasBeginPan",
	"CanvasGetPan",
	"CanvasEndPan"
};

CanvasPlugin::CanvasPlugin(PluginServices32 *host) : _host(host) {
}

CanvasPlugin::~CanvasPlugin() {
	delete _context;
}

bool CanvasPlugin::init() {
	_context = new CanvasContext();

	if (!initContext()) {
		freeContext();
		return false;
	}

	return true;
}

void CanvasPlugin::free() {
	freeContext();
}

int CanvasPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kCanvasFunctionCount; i++) {
		if (name == kCanvasFunctionNames[i])
			return i;
	}

	return -1;
}

int32 CanvasPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kCanvasFunctionCount) {
		warning("CanvasPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	if (!_context) {
		warning("CanvasPlugin::callFunction(): the function '%s' is called without a context", kCanvasFunctionNames[function]);
		return 0;
	}

	uint32 expected = 0;
	switch (function) {
	case kCanvasFunctionFreeCanvas:
	case kCanvasFunctionGetSprite:
	case kCanvasFunctionPaint:
	case kCanvasFunctionSetFocus:
	case kCanvasFunctionEndPan:
		expected = 1;
		break;
	case kCanvasFunctionEnableClipping:
	case kCanvasFunctionEnableScrollDC:
	case kCanvasFunctionShow:
	case kCanvasFunctionGetPan:
		expected = 2;
		break;
	case kCanvasFunctionAttachSprite:
	case kCanvasFunctionEnablePanning:
	case kCanvasFunctionGetDimensions:
	case kCanvasFunctionGetViewDimensions:
	case kCanvasFunctionGetViewPos:
	case kCanvasFunctionOffsetViewPos:
	case kCanvasFunctionScroll:
	case kCanvasFunctionSetViewPos:
		expected = 3;
		break;
	case kCanvasFunctionNewCanvas:
	case kCanvasFunctionScrollFrameRate:
		expected = 4;
		break;
	case kCanvasFunctionCreateView:
	case kCanvasFunctionGetBounds:
	case kCanvasFunctionGetViewBounds:
	case kCanvasFunctionBeginPan:
		expected = 5;
		break;
	default:
		break;
	}

	if (count < expected)
		warning("CanvasPlugin::callFunction(): function '%s' expects %u arguments, got %u", kCanvasFunctionNames[function], expected, count);

	int32 values[kCanvasMaxArguments];
	for (uint32 i = 0; i < ARRAYSIZE(values); i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kCanvasFunctionNewCanvas:
		return scriptNewCanvas(values[0], values[1], values[2], values[3]);
	case kCanvasFunctionFreeCanvas:
		return scriptFreeCanvas(values[0]);
	case kCanvasFunctionAttachSprite:
		return scriptCanvasAttachSprite(values[0], values[1], values[2]);
	case kCanvasFunctionCreateView:
		return scriptCanvasCreateView(values[0], values[1], values[2], values[3], values[4]);
	case kCanvasFunctionEnableClipping:
		return scriptCanvasEnableClipping(values[0], values[1]);
	case kCanvasFunctionEnablePanning:
		return scriptCanvasEnablePanning(values[0], values[1], values[2]);
	case kCanvasFunctionEnableScrollDC:
		return scriptCanvasEnableScrollDC(values[0], values[1]);
	case kCanvasFunctionGetBounds:
		return scriptCanvasGetBounds(values[0], values[1], values[2], values[3], values[4]);
	case kCanvasFunctionGetDimensions:
		return scriptCanvasGetDimensions(values[0], values[1], values[2]);
	case kCanvasFunctionGetFocus:
		return scriptCanvasGetFocus();
	case kCanvasFunctionGetSprite:
		return scriptCanvasGetSprite(values[0]);
	case kCanvasFunctionGetViewDimensions:
		return scriptCanvasGetViewDimensions(values[0], values[1], values[2]);
	case kCanvasFunctionGetViewPos:
		return scriptCanvasGetViewPos(values[0], values[1], values[2]);
	case kCanvasFunctionGetViewBounds:
		return scriptCanvasGetViewBounds(values[0], values[1], values[2], values[3], values[4]);
	case kCanvasFunctionOffsetViewPos:
		return scriptCanvasOffsetViewPos(values[0], values[1], values[2]);
	case kCanvasFunctionPaint:
		return scriptCanvasPaint(values[0]);
	case kCanvasFunctionScroll:
		return scriptCanvasScroll(values[0], values[1], values[2]);
	case kCanvasFunctionScrollFrameRate:
		return scriptCanvasScrollFrameRate(values[0], values[1], values[2], values[3]);
	case kCanvasFunctionSetFocus:
		return scriptCanvasSetFocus(values[0]);
	case kCanvasFunctionSetViewPos:
		return scriptCanvasSetViewPos(values[0], values[1], values[2]);
	case kCanvasFunctionShow:
		return scriptCanvasShow(values[0], values[1]);
	case kCanvasFunctionBeginPan:
		return scriptCanvasBeginPan(values[0], values[1], values[2], values[3], values[4]);
	case kCanvasFunctionGetPan:
		return scriptCanvasGetPan(values[0], values[1]);
	case kCanvasFunctionEndPan:
		return scriptCanvasEndPan(values[0]);
	}

	warning("CanvasPlugin::callFunction(): the function '%s' is not implemented", kCanvasFunctionNames[function]);
	return 0;
}

void CanvasPlugin::sceneEvent(uint16 mode, const char *) {
	if (!_context)
		return;

	if (mode != kPluginSceneSwitching && mode != kPluginSceneClosed)
		return;

	for (uint32 i = 0; i < _context->canvases.size(); i++) {
		if (_context->canvases[i].index != kCanvasNoCanvas)
			scriptFreeCanvas(i);
	}

	_context->focus = kCanvasNoCanvas;
}

void CanvasPlugin::resourceLoaded(int32 id, int32 type) {
	if (!_context || _context->focus == kCanvasNoCanvas)
		return;

	if (type != kCanvasSpriteResourceType)
		return;

	ResourceRecord *record = _host->getResource(id);
	if (!record || record->handle == 0)
		return;

	uint16 sprite = record->handle;
	if (!_host->spriteIsScrollable(sprite))
		return;

	int32 data = _host->spriteGetUserData(sprite);
	CanvasSpriteData *entry = nullptr;
	if (data != 0)
		entry = spriteDataFromHandle(data);

	if (entry && entry->canvas == _context->focus)
		return;

	if (data == 0)
		data = createSpriteUserData(_context->focus, sprite);

	entry = spriteDataFromHandle(data);
	if (!entry)
		return;

	entry->canvas = _context->focus;

	const CanvasRecord &canvas = _context->canvases[_context->focus];
	_host->spriteScrollOffset(sprite, canvas.centerX - canvas.viewX, canvas.centerY - canvas.viewY);
	_host->spriteSetUserData(sprite, data);
}

void CanvasPlugin::resourceUnloading(int32 id, int32 type) {
	if (!_context || type != kCanvasSpriteResourceType)
		return;

	ResourceRecord *record = _host->getResource(id);
	if (!record || record->handle == 0)
		return;

	uint16 sprite = record->handle;
	if (!_host->spriteIsScrollable(sprite))
		return;

	int32 data = _host->spriteGetUserData(sprite);
	if (data == 0)
		return;

	freeSpriteUserData(data);
	_host->spriteSetUserData(sprite, 0);
}

void CanvasPlugin::spriteBoundsProc(uint16 sprite, Common::Rect32 &bounds) {
	int32 data = _host->spriteGetUserData(sprite);
	if (data == 0)
		return;

	CanvasSpriteData *entry = spriteDataFromHandle(data);
	if (!entry || entry->canvas == kCanvasNoCanvas)
		return;

	const CanvasRecord &canvas = _context->canvases[entry->canvas];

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

bool CanvasPlugin::initContext() {
	_context->canvases.clear();
	_context->spriteData.clear();
	_context->pans.clear();

	return registerLibraryHooks();
}

void CanvasPlugin::freeContext() {
	if (!_context)
		return;

	resetLibraryHooks();

	delete _context;
	_context = nullptr;
}

bool CanvasPlugin::registerLibraryHooks() {
	_hasSceneCallback = true;
	_host->setResourceLoadProc(this);
	_host->setResourceUnloadProc(this);
	_context->focus = kCanvasNoCanvas;

	return true;
}

void CanvasPlugin::resetLibraryHooks() {
	_host->setResourceLoadProc(nullptr);
	_host->setResourceUnloadProc(nullptr);

	_context->canvases.clear();
	_context->focus = kCanvasNoCanvas;
}

int32 CanvasPlugin::createSpriteUserData(int32 canvas, uint16 sprite) {
	int32 handle = 0;

	for (uint32 i = 0; i < _context->spriteData.size(); i++) {
		if (!_context->spriteData[i].used) {
			handle = i + 1;
			break;
		}
	}

	if (handle == 0) {
		_context->spriteData.push_back(CanvasSpriteData());
		handle = _context->spriteData.size();
	}

	CanvasSpriteData &entry = _context->spriteData[handle - 1];
	entry = CanvasSpriteData();
	entry.used = true;
	entry.canvas = canvas;
	entry.sprite = sprite;

	_host->spriteGetPosition(sprite, entry.x, entry.y);
	_host->spriteSetBoundsProc(sprite, this);

	return handle;
}

void CanvasPlugin::freeSpriteUserData(int32 data) {
	if (data == 0)
		return;

	CanvasSpriteData *entry = spriteDataFromHandle(data);
	if (!entry)
		return;

	_host->spriteSetBoundsProc(entry->sprite, nullptr);
	*entry = CanvasSpriteData();
}

CanvasSpriteData *CanvasPlugin::spriteDataFromHandle(int32 data) {
	if (data <= 0 || (uint32)data > _context->spriteData.size() || !_context->spriteData[data - 1].used) {
		warning("CanvasPlugin::spriteDataFromHandle(): the sprite user data %d does not exist", data);
		return nullptr;
	}

	return &_context->spriteData[data - 1];
}

int32 CanvasPlugin::scriptNewCanvas(int32 bitmap, int32 x, int32 y, int32 level) {
	_host->loadResource(bitmap);

	ResourceRecord *record = _host->getResource(bitmap);
	byte *source = record ? record->data : nullptr;
	if (!source)
		return -1;

	byte *picture = source;
	if (source[kCanvasDibFlagsOffset] & kCanvasDibCompressedFlag)
		picture = _host->expandBitmap(source);

	if (!picture)
		return -1;

	int32 width = READ_LE_INT32(picture + kCanvasDibWidthOffset);
	int32 height = READ_LE_INT32(picture + kCanvasDibHeightOffset);

	byte *dib = _host->spriteDibCreate(width, height, false);
	if (!dib) {
		if (picture == source)
			_host->unloadResource(bitmap);
		else
			_host->tgFree(picture);

		return -1;
	}

	_host->spriteDibCopy(dib, picture, width, height, 0, 0, 0, 0);

	if (picture != source)
		_host->tgFree(picture);

	_host->unloadResource(bitmap);

	uint16 sprite = _host->spriteCreate(level, dib);
	if (sprite == 0) {
		_host->spriteDibFree(dib);
		return -1;
	}

	_host->spriteSetId(sprite, 0);
	_host->spriteSetPickMode(sprite, 0, kCanvasPickModeHidden);
	_host->spriteSetScrollable(sprite, false);
	_host->spriteSetPosition(sprite, x, y, 0);

	int32 slot = kCanvasNoCanvas;
	for (uint32 i = 0; i < _context->canvases.size(); i++) {
		if (_context->canvases[i].index == kCanvasNoCanvas) {
			slot = i;
			break;
		}
	}

	if (slot == kCanvasNoCanvas) {
		slot = _context->canvases.size();
		_context->canvases.push_back(CanvasRecord());
	}

	CanvasRecord &canvas = _context->canvases[slot];
	canvas.index = slot;
	canvas.sprite = sprite;
	canvas.pictureDib = dib;
	canvas.pictureWidth = width;
	canvas.pictureHeight = height;
	canvas.centerX = (uint32)(width - 1) >> 1;
	canvas.centerY = (uint32)(height - 1) >> 1;

	if (_context->focus == kCanvasNoCanvas)
		_context->focus = slot;

	return slot;
}

int32 CanvasPlugin::scriptFreeCanvas(int32 index) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];

	scriptCanvasAttachSprite(index, -1, 0);

	if (canvas.sprite != 0)
		_host->spriteDestroy(canvas.sprite, true, true);

	canvas = CanvasRecord();

	return 0;
}

int32 CanvasPlugin::scriptCanvasAttachSprite(int32 index, int32 resource, int32 attach) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	const CanvasRecord &canvas = _context->canvases[index];
	if (!canvas.viewDib)
		return 0;

	uint16 single = 0;
	uint32 total;

	if (resource >= 0) {
		ResourceRecord *record = _host->getResource(resource);
		single = record ? record->handle : 0;
		if (single == 0)
			return 0;

		total = 1;
	} else {
		total = _host->spriteGetNumSprites();
	}

	for (uint32 i = 0; i < total; i++) {
		uint16 sprite = single;
		if (resource < 0)
			sprite = _host->spriteGetSprite(i);

		if (attach) {
			if (!_host->spriteIsScrollable(sprite))
				continue;

			Common::Rect32 bounds;
			Common::Rect32 intersection;

			_host->spriteGetBounds(sprite, bounds);
			if (!SpriteLibrary::intersectRects(bounds, canvas.pictureBounds, intersection))
				continue;

			int32 data = _host->spriteGetUserData(sprite);
			if (data == 0)
				data = createSpriteUserData(index, sprite);

			CanvasSpriteData *entry = spriteDataFromHandle(data);
			if (entry) {
				entry->canvas = index;
				_host->spriteSetUserData(sprite, data);
			}
		} else {
			int32 data = _host->spriteGetUserData(sprite);
			if (data == 0)
				continue;

			CanvasSpriteData *entry = spriteDataFromHandle(data);
			if (entry && entry->canvas == index)
				entry->canvas = kCanvasNoCanvas;
		}
	}

	return 1;
}

int32 CanvasPlugin::scriptCanvasCreateView(int32 index, int32 width, int32 height, int32 x, int32 y) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];

	if (width <= 0 || height <= 0 || canvas.pictureWidth < width || canvas.pictureHeight < height)
		return 0;

	if (canvas.viewDib)
		_host->spriteDibFree(canvas.viewDib);

	canvas.viewDib = _host->spriteDibCreate(width, height, true);
	if (!canvas.viewDib) {
		warning("CanvasPlugin::scriptCanvasCreateView(): the view of %dx%d cannot be created", width, height);
		return 0;
	}

	canvas.viewWidth = width;
	canvas.halfViewWidth = (width - 1) >> 1;
	canvas.viewHeight = height;
	canvas.halfViewHeight = (height - 1) >> 1;

	canvas.viewX = (canvas.centerX + x) % canvas.pictureWidth;
	if (canvas.viewX < 0)
		canvas.viewX += canvas.pictureWidth;

	canvas.viewY = (canvas.centerY + y) % canvas.pictureHeight;
	if (canvas.viewY < 0)
		canvas.viewY += canvas.pictureHeight;

	byte *oldView = nullptr;
	if (_host->spriteGetCell(canvas.sprite, kCanvasViewCell, oldView))
		_host->spriteReplaceBitmap(canvas.sprite, oldView, canvas.viewDib);
	else
		_host->spriteAppendBitmap(canvas.sprite, canvas.viewDib);

	_host->spriteSetCell(canvas.sprite, kCanvasPictureCell);
	_host->spriteGetBounds(canvas.sprite, canvas.pictureBounds);
	_host->spriteSetCell(canvas.sprite, kCanvasViewCell);
	_host->spriteGetBounds(canvas.sprite, canvas.viewBounds);

	canvas.scrollBounds = canvas.viewBounds;

	computeViewPieces(canvas);
	composeView(canvas);

	return 1;
}

int32 CanvasPlugin::scriptCanvasEnableClipping(int32 index, int32 enable) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	if (enable)
		_host->spriteSetClipBox(&_context->canvases[index].viewBounds);
	else
		_host->spriteSetClipBox(nullptr);

	return 1;
}

int32 CanvasPlugin::scriptCanvasEnablePanning(int32 index, int32 wrapX, int32 wrapY) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];
	canvas.wrapX = wrapX;
	canvas.wrapY = wrapY;

	return 1;
}

int32 CanvasPlugin::scriptCanvasEnableScrollDC(int32 index, int32 enable) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	CanvasRecord &canvas = _context->canvases[index];
	if (!canvas.viewDib)
		return 0;

	int32 previous = canvas.scrollDevice;
	canvas.scrollDevice = enable;

	return previous;
}

int32 CanvasPlugin::scriptCanvasGetBounds(int32 index, int32 left, int32 top, int32 right, int32 bottom) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	const CanvasRecord &canvas = _context->canvases[index];
	_host->writeAddress(left, canvas.pictureBounds.left);
	_host->writeAddress(top, canvas.pictureBounds.top);
	_host->writeAddress(right, canvas.pictureBounds.right);
	_host->writeAddress(bottom, canvas.pictureBounds.bottom);

	return 1;
}

int32 CanvasPlugin::scriptCanvasGetDimensions(int32 index, int32 width, int32 height) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	const CanvasRecord &canvas = _context->canvases[index];
	_host->writeAddress(width, canvas.pictureWidth);
	_host->writeAddress(height, canvas.pictureHeight);

	return 1;
}

int32 CanvasPlugin::scriptCanvasGetFocus() {
	if (_context->focus == kCanvasNoCanvas)
		return -1;

	return _context->canvases[_context->focus].index;
}

int32 CanvasPlugin::scriptCanvasGetSprite(int32 index) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	uint16 sprite = _context->canvases[index].sprite;
	if (sprite == 0) {
		warning("CanvasPlugin::scriptCanvasGetSprite(): the canvas %d has no sprite", index);
		return 0;
	}

	return _host->spriteGetId(sprite);
}

int32 CanvasPlugin::scriptCanvasGetViewDimensions(int32 index, int32 width, int32 height) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	const CanvasRecord &canvas = _context->canvases[index];
	_host->writeAddress(width, canvas.viewWidth);
	_host->writeAddress(height, canvas.viewHeight);

	return 1;
}

int32 CanvasPlugin::scriptCanvasGetViewPos(int32 index, int32 x, int32 y) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	const CanvasRecord &canvas = _context->canvases[index];
	_host->writeAddress(x, canvas.centerX - canvas.viewX);
	_host->writeAddress(y, canvas.centerY - canvas.viewY);

	return 1;
}

int32 CanvasPlugin::scriptCanvasGetViewBounds(int32 index, int32 left, int32 top, int32 right, int32 bottom) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	const CanvasRecord &canvas = _context->canvases[index];
	_host->writeAddress(left, canvas.viewBounds.left);
	_host->writeAddress(top, canvas.viewBounds.top);
	_host->writeAddress(right, canvas.viewBounds.right);
	_host->writeAddress(bottom, canvas.viewBounds.bottom);

	return 1;
}

int32 CanvasPlugin::scriptCanvasSetFocus(int32 index) {
	if (index < 0 || (uint32)index >= _context->canvases.size())
		return 0;

	_context->focus = index;
	scriptCanvasAttachSprite(index, -1, 1);

	return 1;
}

} // End of namespace Topgun
