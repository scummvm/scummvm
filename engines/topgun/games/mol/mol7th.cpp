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

#include "topgun/games/mol/mol7th.h"
#include "topgun/topgun_v1_0.h"

namespace Topgun {

static const char *const kMol7thFunctionNames[kMol7thFunctionCount] = {
	"DIB_CopyRect",
	"DIB_GetHeight",
	"DIB_GetWidth",
	"DIB_Scale",
	"DIB_ScaleClip",
	"MOL_HideAllSprites",
	"MOL_GetSignonPath",
	"MOL_GetBinName"
};

Mol7thPlugin::Mol7thPlugin(PluginServices32 *host) : _host(host) {
}

Mol7thPlugin::~Mol7thPlugin() {
	delete _context;
}

bool Mol7thPlugin::init() {
	_context = new Mol7thContext();

	if (!initPluginContext()) {
		freePluginContext();
		return false;
	}

	return true;
}

void Mol7thPlugin::free() {
	freePluginContext();
}

int Mol7thPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kMol7thFunctionCount; i++) {
		if (name == kMol7thFunctionNames[i])
			return i;
	}

	return -1;
}

int32 Mol7thPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kMol7thFunctionCount) {
		warning("Mol7thPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	if (!_context) {
		warning("Mol7thPlugin::callFunction(): the function '%s' is called without a context", kMol7thFunctionNames[function]);
		return 0;
	}

	uint32 expected = 0;
	switch (function) {
	case kMol7thFunctionDibGetHeight:
	case kMol7thFunctionDibGetWidth:
	case kMol7thFunctionGetSignonPath:
	case kMol7thFunctionGetBinName:
		expected = 1;
		break;
	case kMol7thFunctionDibScale:
		expected = 5;
		break;
	case kMol7thFunctionDibCopyRect:
	case kMol7thFunctionDibScaleClip:
		expected = 7;
		break;
	}

	if (count < expected)
		warning("Mol7thPlugin::callFunction(): function %d expects %u arguments, got %u", function, expected, count);

	int32 values[7];
	for (uint32 i = 0; i < ARRAYSIZE(values); i++)
		values[i] = (i < count) ? arguments[i] : 0;

	switch (function) {
	case kMol7thFunctionDibCopyRect:
		return scriptDibCopyRect(values[0], values[1], values[2], values[3], values[4], values[5], values[6]);
	case kMol7thFunctionDibGetHeight:
		return scriptDibGetHeight(values[0]);
	case kMol7thFunctionDibGetWidth:
		return scriptDibGetWidth(values[0]);
	case kMol7thFunctionDibScale:
		return scriptDibScale(values[0], values[1], values[2], values[3], values[4]);
	case kMol7thFunctionDibScaleClip:
		return scriptDibScaleClip(values[0], values[1], values[2], values[3], values[4], values[5], values[6]);
	case kMol7thFunctionHideAllSprites:
		return scriptHideAllSprites();
	case kMol7thFunctionGetSignonPath:
		return scriptGetSignonPath(values[0]);
	case kMol7thFunctionGetBinName:
		return scriptGetBinName(values[0]);
	}

	warning("Mol7thPlugin::callFunction(): the function '%s' is not implemented", kMol7thFunctionNames[function]);
	return 0;
}

bool Mol7thPlugin::initPluginContext() {
	_context->ready = false;

	return pluginSubsystemsInit();
}

void Mol7thPlugin::freePluginContext() {
	if (!_context)
		return;

	if (_context->ready)
		pluginSubsystemsFree();

	delete _context;
	_context = nullptr;
}

bool Mol7thPlugin::pluginSubsystemsInit() {
	if (_context->ready)
		return true;

	_context->paletteDevice = _host->isPaletteDevice();
	_context->ready = true;

	return _context->ready;
}

void Mol7thPlugin::pluginSubsystemsFree() {
	if (!_context->ready)
		return;

	_context->ready = false;
}

int32 Mol7thPlugin::scriptGetSignonPath(int32 slot) {
	_host->setString(slot, _host->getSignonPath().c_str());

	return 0;
}

int32 Mol7thPlugin::scriptGetBinName(int32 slot) {
	_host->setString(slot, _host->getSceneName());

	return 0;
}

int32 Mol7thPlugin::scriptHideAllSprites() {
	uint32 count = _host->spriteGetNumSprites();

	for (uint32 i = 0; i < count; i++) {
		uint16 sprite = _host->spriteGetSprite(i);

		_host->spriteEmptyQueue(sprite);
		_host->spriteHide(sprite, true);
	}

	return count;
}

int32 Mol7thPlugin::scriptDibGetHeight(int32 bitmap) {
	if (bitmap == 0)
		return 0;

	int32 type = _host->getResourceType(bitmap);
	if (type != kMol7thBitmapResourceType && type != kMol7thTextResourceType)
		return 0;

	if (!_host->loadResource(bitmap))
		return 0;

	const ResourceRecord *record = _host->getResource(bitmap);
	if (!record || !record->data) {
		warning("Mol7thPlugin::scriptDibGetHeight(): the resource %d has no bitmap", bitmap);
		return 0;
	}

	return READ_LE_INT32(record->data + kMol7thDibHeightOffset);
}

int32 Mol7thPlugin::scriptDibGetWidth(int32 bitmap) {
	if (bitmap == 0)
		return 0;

	int32 type = _host->getResourceType(bitmap);
	if (type != kMol7thBitmapResourceType && type != kMol7thTextResourceType)
		return 0;

	if (!_host->loadResource(bitmap))
		return 0;

	const ResourceRecord *record = _host->getResource(bitmap);
	if (!record || !record->data) {
		warning("Mol7thPlugin::scriptDibGetWidth(): the resource %d has no bitmap", bitmap);
		return 0;
	}

	return READ_LE_INT32(record->data + kMol7thDibWidthOffset);
}

int32 Mol7thPlugin::scriptDibCopyRect(int32 sprite, int32 bitmap, int32 source, uint32 left, uint32 top, uint32 right, uint32 bottom) {
	if (!dibCheckResources(sprite, bitmap, source))
		return 0;

	return dibCopyRect(sprite, bitmap, source, left, top, right, bottom);
}

int32 Mol7thPlugin::scriptDibScale(int32 sprite, int32 bitmap, int32 source, int32 percentX, int32 percentY) {
	if (!dibCheckResources(sprite, bitmap, source))
		return 0;

	return dibScale(sprite, bitmap, source, percentX, percentY, 0, 0);
}

int32 Mol7thPlugin::scriptDibScaleClip(int32 sprite, int32 bitmap, int32 source, int32 percentX, int32 percentY, uint32 clipWidth, uint32 clipHeight) {
	if (!dibCheckResources(sprite, bitmap, source))
		return 0;

	return dibScale(sprite, bitmap, source, percentX, percentY, clipWidth, clipHeight);
}

bool Mol7thPlugin::dibCheckResources(int32 sprite, int32 bitmap, int32 source) {
	if (sprite == 0 || bitmap == 0 || source == 0)
		return false;

	if (_host->getResourceType(sprite) != kMol7thSpriteResourceType)
		return false;

	if (_host->getResourceType(bitmap) != kMol7thBitmapResourceType)
		return false;

	if (_host->getResourceType(source) != kMol7thBitmapResourceType && _host->getResourceType(source) != kMol7thTextResourceType)
		return false;

	return _host->loadResource(sprite) && _host->loadResource(bitmap) && _host->loadResource(source);
}

byte *Mol7thPlugin::dibSourceBitmap(const ResourceRecord *source, bool &expanded) {
	byte *bitmap = source->data;

	expanded = false;

	if (READ_LE_UINT32(bitmap + kMol7thDibFlagsOffset) & kMol7thDibCompressedFlag) {
		bitmap = _host->expandBitmap(bitmap);
		expanded = (bitmap != nullptr);
	}

	return bitmap;
}

int32 Mol7thPlugin::dibCopyRect(int32 sprite, int32 bitmap, int32 source, uint32 left, uint32 top, uint32 right, uint32 bottom) {
	ResourceRecord *record = _host->getResource(bitmap);
	const ResourceRecord *sourceRecord = _host->getResource(source);

	if (!record || !record->data || !sourceRecord || !sourceRecord->data) {
		warning("Mol7thPlugin::dibCopyRect(): the resources %d and %d have no bitmap", bitmap, source);
		return 1;
	}

	byte *oldBitmap = record->data;
	bool expanded = false;
	byte *sourceBitmap = dibSourceBitmap(sourceRecord, expanded);

	if (!sourceBitmap) {
		warning("Mol7thPlugin::dibCopyRect(): the bitmap of the resource %d cannot be expanded", source);
		return 1;
	}

	uint32 sourceWidth = READ_LE_UINT32(sourceBitmap + kMol7thDibWidthOffset);
	uint32 sourceHeight = READ_LE_UINT32(sourceBitmap + kMol7thDibHeightOffset);

	if (sourceWidth == 0 || sourceHeight == 0) {
		warning("Mol7thPlugin::dibCopyRect(): the bitmap of the resource %d is empty", source);

		if (expanded)
			_host->tgFree(sourceBitmap);

		return 1;
	}

	if (sourceWidth <= left)
		left = sourceWidth - 1;

	if (sourceWidth <= right)
		right = sourceWidth - 1;

	if (sourceHeight <= top)
		top = sourceHeight - 1;

	if (sourceHeight <= bottom)
		bottom = sourceHeight - 1;

	if (right < left) {
		uint32 difference = right ^ left;
		right ^= difference;
		left = right ^ difference;
	}

	if (bottom < top) {
		uint32 difference = bottom ^ top;
		bottom ^= difference;
		top = bottom ^ difference;
	}

	int32 width = right - left + 1;
	int32 height = bottom - top + 1;
	byte *newBitmap = _host->spriteDibCreate(width, height, false);

	if (newBitmap) {
		_host->spriteDibCopy(newBitmap, sourceBitmap, width, height, 0, 0, left, top);

		record->data = newBitmap;
		WRITE_LE_UINT32(oldBitmap + kMol7thDibFlagsOffset, READ_LE_UINT32(oldBitmap + kMol7thDibFlagsOffset) & ~kMol7thDibCompressedFlag);

		dibReplaceSpriteBitmap(sprite, oldBitmap, newBitmap);
	}

	if (expanded)
		_host->tgFree(sourceBitmap);

	return 1;
}

int32 Mol7thPlugin::dibScale(int32 sprite, int32 bitmap, int32 source, int32 percentX, int32 percentY, uint32 clipWidth, uint32 clipHeight) {
	ResourceRecord *record = _host->getResource(bitmap);
	const ResourceRecord *sourceRecord = _host->getResource(source);

	if (!record || !record->data || !sourceRecord || !sourceRecord->data) {
		warning("Mol7thPlugin::dibScale(): the resources %d and %d have no bitmap", bitmap, source);
		return 1;
	}

	byte *oldBitmap = record->data;
	bool expanded = false;
	byte *sourceBitmap = dibSourceBitmap(sourceRecord, expanded);

	if (!sourceBitmap) {
		warning("Mol7thPlugin::dibScale(): the bitmap of the resource %d cannot be expanded", source);
		return 1;
	}

	uint32 sourceWidth = READ_LE_UINT32(sourceBitmap + kMol7thDibWidthOffset);
	uint32 sourcePitch = READ_LE_UINT32(sourceBitmap + kMol7thDibPitchOffset);
	uint32 sourceHeight = READ_LE_UINT32(sourceBitmap + kMol7thDibHeightOffset);
	uint32 destinationWidth = (uint32)percentX * sourceWidth / 100;
	uint32 destinationHeight = (uint32)percentY * sourceHeight / 100;
	int32 originX = 0;
	int32 originY = 0;
	uint32 width = destinationWidth;
	uint32 height = destinationHeight;

	if (clipWidth != 0 && clipWidth < destinationWidth) {
		originX = -(int32)((destinationWidth - clipWidth) >> 1);
		width = clipWidth;
	}

	if (clipHeight != 0 && clipHeight < destinationHeight) {
		originY = -(int32)((destinationHeight - clipHeight) >> 1);
		height = clipHeight;
	}

	byte *newBitmap = _host->spriteDibCreate(width, height, false);

	if (newBitmap) {
		uint32 pitch = READ_LE_UINT32(newBitmap + kMol7thDibPitchOffset);
		uint32 area = pitch * height;
		uint32 copied = width * height;
		byte *pixels = newBitmap + READ_LE_UINT32(newBitmap);
		const byte *sourcePixels = sourceBitmap + READ_LE_UINT32(sourceBitmap);

		for (uint32 offset = 0; offset < area; offset++) {
			pixels[offset] = 0;

			if (offset >= copied || destinationWidth == 0 || destinationHeight == 0)
				continue;

			int32 column = (int32)(offset % pitch);
			int32 row = (int32)height - 1 - (int32)(offset / pitch);
			int32 deltaX = column - originX;
			int32 deltaY = row - originY;

			if (deltaX < 0 || deltaY < 0 || (uint32)deltaX >= destinationWidth || (uint32)deltaY >= destinationHeight)
				continue;

			uint32 sourceColumn = (uint32)((uint64)(uint32)deltaX * sourceWidth / destinationWidth);
			uint32 sourceRow = sourceHeight - 1 - (uint32)((uint64)(uint32)deltaY * sourceHeight / destinationHeight);

			pixels[offset] = sourcePixels[sourceRow * sourcePitch + sourceColumn];
		}

		record->data = newBitmap;
		WRITE_LE_UINT32(oldBitmap + kMol7thDibFlagsOffset, READ_LE_UINT32(oldBitmap + kMol7thDibFlagsOffset) & ~kMol7thDibCompressedFlag);

		dibReplaceSpriteBitmap(sprite, oldBitmap, newBitmap);
	}

	if (expanded)
		_host->tgFree(sourceBitmap);

	return 1;
}

void Mol7thPlugin::dibReplaceSpriteBitmap(int32 sprite, byte *oldBitmap, byte *newBitmap) {
	if (!oldBitmap || sprite == 0)
		return;

	const ResourceRecord *record = _host->getResource(sprite);
	if (!record) {
		warning("Mol7thPlugin::dibReplaceSpriteBitmap(): the resource %d does not exist", sprite);
		return;
	}

	_host->spriteReplaceBitmap(record->handle, oldBitmap, newBitmap);
	_host->tgFree(oldBitmap);
}

} // End of namespace Topgun
