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

#include "topgun/display.h"
#include "topgun/libraries/audio/audio.h"
#include "topgun/libraries/resource/resource.h"
#include "topgun/libraries/sprite/sprite.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v2_0.h"

#define TG_LOADER_MAX_FRAME_BATCH       50
#define TG_LOADER_NUM_SYSTEM_COLORS     10
#define TG_LOADER_NUM_FILE_COLORS       200
#define TG_LOADER_LIBRARY_COLORS_FIRST  (TG_LOADER_NUM_SYSTEM_COLORS + TG_LOADER_NUM_FILE_COLORS)
#define TG_LOADER_NUM_LIBRARY_COLORS    36

namespace Topgun {

void TopgunEngine_v1_0::freeBitmapBlobIfUnreferenced(int32 id) {
	ResourceRecord &record = _records[id];

	if (record.data && record.refCount == 0) {
		if (_backgroundId == id) {
			_buffer2 = record.data;
			_backgroundId = 0;
		} else {
			utilsLibrary()->tgFree(record.data);
		}

		record.data = nullptr;
	}
}

void TopgunEngine_v1_0::destroyDataResourceObject(int32 id) {
	ResourceRecord &record = _records[id];

	if (record.data)
		utilsLibrary()->tgFree(record.data);

	record.data = nullptr;
}

bool TopgunEngine_v1_0::destroyGroupResourceObject(int32 id) {
	ResourceRecord &record = _records[id];

	if (!record.data) {
		if (!loadOrGetResourceData(id))
			return false;
	}

	byte *list = record.data;
	uint16 count = (uint16)(record.size >> 1);

	for (uint16 i = 0; i < count; i++) {
		int32 member = READ_LE_UINT16(list + 2 * i);
		destroyResourceObjectByType(member, resourceLibrary()->resGetType(_file, member));
	}

	if (count != 0)
		warning("TopgunEngine_v1_0::destroyGroupResourceObject(): the group list is freed through its original pointer");

	utilsLibrary()->tgFree(list);
	record.data = nullptr;
	return true;
}

bool TopgunEngine_v1_0::destroySpriteResourceObject(int32 id) {
	ResourceRecord &record = _records[id];

	uint16 sprite = record.handle;
	if (_freeingAll && _sceneSprite == sprite)
		return true;

	if (sprite != 0)
		spriteLibrary()->spriteDestroy(sprite, !_freeingAll, false);

	record.handle = 0;

	if (!record.idList)
		return true;

	byte *list = record.idList;
	record.idList = nullptr;

	uint16 count = record.numMembers;
	for (uint16 i = 0; i < count; i++) {
		int32 member = READ_LE_UINT16(list + 2 * i);
		uint16 type = resourceLibrary()->resGetType(_file, member);

		if (type == kResourceBitmap && _records[member].refCount != 0)
			_records[member].refCount--;

		destroyResourceObjectByType(member, type);
	}

	if (_sceneSprite == sprite)
		_sceneSprite = 0;

	utilsLibrary()->tgFree(list);
	return true;
}

void TopgunEngine_v1_0::destroyWaveResourceObject(int32 id) {
	ResourceRecord &record = _records[id];

	if (_freeingAll && record.handle == _sceneSpriteWave)
		return;

	if (record.handle != 0)
		audioLibrary()->audioCommand(kDestroySoundCommand, record.handle, 0, nullptr);

	if (record.handle == _sceneSpriteWave)
		_sceneSpriteWave = 0;

	record.handle = 0;
}

bool TopgunEngine_v1_0::ensureBitmapResourceLoaded(int32 id) {
	ResourceRecord &record = _records[id];

	if (record.data)
		return true;

	byte *bitmap = loadResourceWithProcessingPause(id, nullptr);
	if (!bitmap)
		return false;

	record.data = bitmap;
	record.refCount = 0;
	return true;
}

bool TopgunEngine_v1_0::loadOrGetResourceData(int32 id) {
	ResourceRecord &record = _records[id];

	if (record.data)
		return true;

	uint32 size = 0;
	byte *block = loadResourceWithProcessingPause(id, &size);
	if (!block)
		return false;

	record.data = block;
	record.size = size;
	return true;
}

bool TopgunEngine_v1_0::ensureGroupResourceLoaded(int32 id) {
	uint32 size = 0;
	byte *list = loadResourceWithProcessingPause(id, &size);
	if (!list)
		return false;

	uint16 count = (uint16)(size >> 1);
	uint16 loaded = 0;

	while (loaded < count) {
		int32 member = READ_LE_UINT16(list + 2 * loaded);
		if (!validateAndGetResourceByType(member, resourceLibrary()->resGetType(_file, member)))
			break;

		loaded++;
	}

	if (loaded != 0)
		warning("TopgunEngine_v1_0::ensureGroupResourceLoaded(): the group list is freed through its original pointer");

	utilsLibrary()->tgFree(list);
	return loaded == count;
}

bool TopgunEngine_v1_0::loadTransPaletteResource(int32 id) {
	if (!loadOrGetResourceData(id))
		return false;

	ResourceRecord &record = _records[id];
	spriteLibrary()->spriteChangePalette(TG_LOADER_LIBRARY_COLORS_FIRST, (uint16)(record.size >> 2), record.data);
	return true;
}

byte *TopgunEngine_v1_0::loadResourceWithProcessingPause(int32 id, uint32 *sizeOut) {
	uint16 type = resourceLibrary()->resGetType(_file, id);
	if (type == kResourceScript)
		return resourceLibrary()->resLoadResource(_file, id, sizeOut);

	if (_cdAudioPlaying)
		audioLibrary()->audioCommand(kStopCDCommand, 0, 0, nullptr);

	_cdAudioPlaying = false;

	resourceLoadProgressCallback();

	bool previousCallback = resourceLibrary()->resSetCallback(_file, true, TG_HOST_PROGRESS_INTERVAL);
	bool savedLoading = _loading;
	_loading = true;
	int32 savedId = _loadingResourceId;
	_loadingResourceId = id;

	byte *block = resourceLibrary()->resLoadResource(_file, id, sizeOut);

	_loading = savedLoading;
	_loadingResourceId = savedId;
	resourceLibrary()->resSetCallback(_file, previousCallback, TG_HOST_PROGRESS_INTERVAL);
	return block;
}

bool TopgunEngine_v1_0::ensureSpriteResourceLoaded(int32 id) {
	ResourceRecord &record = _records[id];

	if (record.handle != 0)
		return true;

	uint32 size = 0;
	byte *list = loadResourceWithProcessingPause(id, &size);
	if (!list)
		return false;

	uint16 sprite = spriteLibrary()->spriteCreate(nullptr);
	if (sprite == 0) {
		if (!utilsLibrary()->tgFree(list))
			return false;

		return true;
	}

	spriteLibrary()->spriteSetId(sprite, id);

	record.idList = list;
	record.handle = sprite;

	uint16 count = (uint16)(size >> 1);
	record.numMembers = count;

	bool attached = attachResourceListToSprite(sprite, list, count);
	if (!attached)
		destroySpriteResourceObject(id);
	else
		spriteLibrary()->spriteEnable(sprite, 1);

	return attached;
}

bool TopgunEngine_v1_0::attachResourceListToSprite(uint16 spriteHandle, const byte *idList, uint16 count) {
	byte *frames[TG_LOADER_MAX_FRAME_BATCH];
	uint16 numFrames = 0;
	uint16 waveHandle = 0;
	uint16 index = 0;

	while (index < count) {
		int32 member = READ_LE_UINT16(idList + 2 * index);
		uint16 type = resourceLibrary()->resGetType(_file, member);

		if (!validateAndGetResourceByType(member, type))
			break;

		if (type == kResourceTransPalette) {
			_sceneSprite = spriteHandle;
		} else if (type == kResourceBitmap) {
			frames[numFrames] = _records[member].data;
			_records[member].refCount++;
			numFrames++;

			if (numFrames >= TG_LOADER_MAX_FRAME_BATCH) {
				if (!spriteLibrary()->spriteAppendBitmaps(spriteHandle, frames, numFrames))
					break;

				numFrames = 0;
			}
		} else if (type == kResourceWave) {
			waveHandle = _records[member].handle;
		}

		index++;
	}

	if (index < count)
		return false;

	if (numFrames != 0) {
		if (!spriteLibrary()->spriteAppendBitmaps(spriteHandle, frames, numFrames))
			return false;
	}

	if (spriteHandle == _sceneSprite)
		_sceneSpriteWave = waveHandle;

	return true;
}

bool TopgunEngine_v1_0::ensureWaveResourceLoaded(int32 id) {
	ResourceRecord &record = _records[id];

	if (record.handle != 0)
		return true;

	if (_cdAudioPlaying)
		audioLibrary()->audioCommand(kStopCDCommand, 0, 0, nullptr);

	_cdAudioPlaying = false;

	record.handle = resourceLibrary()->resCreateWaveEvent(_file, id);
	return record.handle != 0;
}

bool TopgunEngine_v1_0::destroyResourceObjectByType(int32 id, uint16 type) {
	if (!_records || (uint32)id >= (uint32)_numResources) {
		warning("TopgunEngine_v1_0::destroyResourceObjectByType(): resource id %d is out of range", id);
		return true;
	}

	bool result = true;

	switch (type) {
	case kResourceBitmap:
		freeBitmapBlobIfUnreferenced(id);
		break;
	case kResourceBlob:
	case kResourceTransPalette:
		destroyDataResourceObject(id);
		break;
	case kResourceWave:
		destroyWaveResourceObject(id);
		break;
	case kResourceGroup:
		result = destroyGroupResourceObject(id);
		break;
	case kResourceSprite:
		result = destroySpriteResourceObject(id);
		break;
	default:
		break;
	}

	return result;
}

void TopgunEngine_v1_0::resetResourcesAndTransientState() {
	_freeingAll = true;

	for (int32 id = 0; id < _numResources; id++)
		destroyResourceObjectByType(id, resourceLibrary()->resGetType(_file, id));

	_freeingAll = false;
	_backgroundId = 0;
	_numHotspots = 0;
	_numTimers = 0;

	for (int32 id = 0; id < _numResources; id++) {
		utilsLibrary()->tgFree(_records[id].idList);
		_records[id].idList = nullptr;
	}

	_numResources = 0;

	delete[] _records;
	_records = nullptr;

	if (_resourceNamesTable)
		_resourceNamesTable = utilsLibrary()->tgFree(_resourceNamesTable);
}

void TopgunEngine_v1_0::destroySceneMainObjects() {
	if (_sceneSprite != 0)
		_sceneSprite = spriteLibrary()->spriteDestroy(_sceneSprite, true, true);

	if (_sceneSpriteWave != 0)
		audioLibrary()->audioCommand(kDestroySoundCommand, _sceneSpriteWave, 0, nullptr);

	_sceneSpriteWave = 0;
}

bool TopgunEngine_v1_0::validateAndGetResourceByType(int32 id, uint16 type) {
	if (!_records || (uint32)id >= (uint32)_numResources) {
		warning("TopgunEngine_v1_0::validateAndGetResourceByType(): resource id %d is out of range", id);
		return false;
	}

	switch (type) {
	case kResourceBitmap:
		return ensureBitmapResourceLoaded(id);
	case kResourceBlob:
	case kResourceScript:
		return loadOrGetResourceData(id);
	case kResourceWave:
		return ensureWaveResourceLoaded(id);
	case kResourceGroup:
		return ensureGroupResourceLoaded(id);
	case kResourceSprite:
		return ensureSpriteResourceLoaded(id);
	case kResourceTransPalette:
		return loadTransPaletteResource(id);
	default:
		return false;
	}
}

bool TopgunEngine_v1_0::isResourceObjectLoaded(int32 id) {
	uint16 type = resourceLibrary()->resGetType(_file, id);

	if (type == kResourceBitmap || type == kResourceBlob || type == kResourceScript)
		return _records[id].data;

	if (type == kResourceWave || type == kResourceSprite)
		return _records[id].handle != 0;

	return false;
}

void TopgunEngine_v1_0::decrementResourceRefCountAndMaybeDestroy(int32 bitmapId) {
	if (!_records || (uint32)bitmapId >= (uint32)_numResources) {
		warning("TopgunEngine_v1_0::decrementResourceRefCountAndMaybeDestroy(): resource id %d is out of range", bitmapId);
		return;
	}

	if (_records[bitmapId].refCount != 0)
		_records[bitmapId].refCount--;

	if (_records[bitmapId].refCount == 0)
		destroyResourceObjectByType(bitmapId, kResourceBitmap);
}

void TopgunEngine_v1_0::refreshGamePalette(byte *buffer) {
	if (display()->hasPalette())
		display()->getSystemPaletteEntries(buffer, 0, TG_DISPLAY_NUM_PALETTE_ENTRIES);
	else
		memset(buffer, 0, TG_DISPLAY_NUM_PALETTE_ENTRIES * TG_DISPLAY_PALETTE_ENTRY_SIZE);

	resourceLibrary()->resLoadPalette(_file, buffer + TG_LOADER_NUM_SYSTEM_COLORS * TG_DISPLAY_PALETTE_ENTRY_SIZE);
	spriteLibrary()->spriteGetPalette(buffer + TG_LOADER_LIBRARY_COLORS_FIRST * TG_DISPLAY_PALETTE_ENTRY_SIZE, TG_LOADER_LIBRARY_COLORS_FIRST, TG_LOADER_NUM_LIBRARY_COLORS);
	spriteLibrary()->spriteSetPalette(buffer);
	spriteLibrary()->spriteFadePalette(0, 0, TG_LOADER_NUM_SYSTEM_COLORS, TG_LOADER_NUM_FILE_COLORS);
	spriteLibrary()->spriteRealizePalette();
}

bool TopgunEngine_v1_0::openResourceFileAndInit(const Common::String &name) {
	_file = resourceLibrary()->resOpenFile(name);
	if (_file == 0)
		return false;

	_numResources = resourceLibrary()->resCountResources(_file);
	_records = new ResourceRecord[_numResources];
	_numTimers = 0;
	return true;
}

int32 TopgunEngine_v1_2::readResourceField(const byte *field) const {
	if (is32Bit())
		return (int32)READ_LE_UINT32(field);

	return READ_LE_UINT16(field);
}

void TopgunEngine_v1_2::writeResourceField(byte *field, int32 value) const {
	if (is32Bit())
		WRITE_LE_UINT32(field, value);
	else
		WRITE_LE_UINT16(field, (uint16)value);
}

void TopgunEngine_v1_2::freeBitmapBlobIfUnreferenced(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "freeBitmapBlobIfUnreferenced"))
		return;

	ResourceRecord &record = _records[index];

	if (record.data && record.refCount == 0) {
		// The demo keeps the index of the background resource, the other versions keep its operand
		int32 backgroundKey = (_version >= kVersionV1_2_3_1) ? index : id;

		if (_version < kVersionV1_2_3_2 && backgroundKey == _backgroundId) {
			_backgroundBitmap = nullptr;
			spriteLib()->spriteSetBackground(nullptr, true, 0, nullptr);

			if (_version >= kVersionV1_2_3_1)
				_backgroundId = 0;
		}

		utilsLibrary()->tgFree(record.data);
		record.data = nullptr;
	}
}

bool TopgunEngine_v1_2::destroyGroupResourceObject(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "destroyGroupResourceObject"))
		return false;

	ResourceRecord &record = _records[index];

	if (!record.data) {
		if (!loadOrGetResourceData(id))
			return false;
	}

	const byte *list = record.data;
	uint32 entrySize = is32Bit() ? 4 : 2;
	int32 count = (uint16)(record.size >> 1);
	if (is32Bit())
		count = (int32)(record.size >> 2);

	for (int32 i = 0; i < count; i++) {
		int32 member = readResourceField(list + entrySize * i);
		destroyResourceObjectByType(member, resourceLib()->resGetType(_file, operandValue(member)));
	}

	record.data = nullptr;
	return true;
}

bool TopgunEngine_v1_2::destroySpriteResourceObject(int32 id) {
	if (_dragSpriteId == id)
		_dragSpriteId = 0;

	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "destroySpriteResourceObject"))
		return true;

	ResourceRecord &record = _records[index];
	uint16 sprite = record.handle;

	if (_freeingAll && sprite != 0 && _sceneSprite == sprite)
		return releaseSceneSpriteRecord(id);

	if (sprite != 0)
		spriteLib()->spriteDestroy(sprite, !_freeingAll, false);

	record.handle = 0;

	bool hadObject = (record.object != 0);

	if (hadObject) {
		const byte *data = record.data;
		record.object = 0;

		if (!data) {
			warning("TopgunEngine_v1_2::destroySpriteResourceObject(): the sprite object has no data");
		} else {
			uint16 shift = 0;
			if (_version >= kVersionV1_2_7_1)
				shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;

			uint16 countOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBER_COUNT : TG_HOST_V1_2_SPRITE_DATA_MEMBER_COUNT);
			if (is32Bit())
				countOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBER_COUNT;

			int32 count = readResourceField(data + countOffset);

			uint16 membersOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBERS : TG_HOST_V1_2_SPRITE_DATA_MEMBERS);
			if (is32Bit())
				membersOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBERS;
			else if (_version >= kVersionV2_0_2)
				membersOffset = TG_HOST_V2_0_2_SPRITE_DATA_MEMBERS;
			else if (_version >= kVersionV1_2_12)
				membersOffset = TG_HOST_V1_2_12_SPRITE_DATA_MEMBERS;

			uint32 entrySize = is32Bit() ? 4 : 2;

			for (int32 i = 0; i < count; i++) {
				int32 member = readResourceField(data + membersOffset + entrySize * i);
				int32 memberIndex = operandValue(member);
				if (!isRecordIndexValid(memberIndex, "destroySpriteResourceObject"))
					continue;

				uint16 type = resourceLib()->resGetType(_file, memberIndex);
				bool isText;
				bool isReferenceCounted;

				if (_version >= kVersionV2_0_1) {
					isText = (type == kResV2_0_1Text);
					isReferenceCounted = (type == kResV2_0_1Bitmap || type == kResV2_0_1Movie || type == kResV2_0_1Text || type == kResV2_0_1Cell);
				} else if (_version >= kVersionV1_2_12) {
					isText = (type == kResV1_2_12Text);
					isReferenceCounted = (type == kResV1_2_12Bitmap || type == kResV1_2_12Movie || type == kResV1_2_12Text || type == kResV1_2_12Cell);
				} else if (_version >= kVersionV1_2_6) {
					isText = (type == kResV1_2_6Text);
					isReferenceCounted = (type == kResV1_2_4Bitmap || type == kResV1_2_6Movie || type == kResV1_2_6Text || type == kResV1_2_6BitmapGroup);
				} else if (_version >= kVersionV1_2_3_1) {
					isText = (type == kResV1_2_4Text);
					isReferenceCounted = (type == kResV1_2_4Bitmap || type == kResV1_2_4Movie || type == kResV1_2_4Text || type == kResV1_2_4BitmapGroup);
				} else if (_version >= kVersionV1_2_3) {
					isText = (type == kResV1_2_3Text);
					isReferenceCounted = (type == kResV1_2_3Bitmap || type == kResV1_2_3Movie || type == kResV1_2_3Text || type == kResV1_2_3BitmapGroup);
				} else if (_version >= kVersionV1_2_1) {
					isText = (type == kResV1_2_1Text);
					isReferenceCounted = (type == kResV1_2_1Bitmap || type == kResV1_2_1Movie || type == kResV1_2_1Text || type == kResV1_2_1BitmapGroup);
				} else {
					isText = (type == kResV1_2Text);
					isReferenceCounted = (type == kResV1_2Bitmap || type == kResV1_2Movie || type == kResV1_2Text);
				}

				if (isText)
					unregisterTextObjectSpriteUse(_records[memberIndex].object, sprite);

				if (isReferenceCounted && _records[memberIndex].refCount != 0)
					_records[memberIndex].refCount--;

				destroyResourceObjectByType(member, type);
			}
		}
	}

	if (sprite == _sceneSprite && (_version >= kVersionV1_2_3_2 || hadObject))
		_sceneSprite = 0;

	return true;
}

bool TopgunEngine_v1_2::releaseSceneSpriteRecord(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "releaseSceneSpriteRecord"))
		return true;

	_records[index].handle = 0;
	_records[index].object = 0;
	return true;
}

void TopgunEngine_v1_2::destroyWaveResourceObject(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "destroyWaveResourceObject"))
		return;

	ResourceRecord &record = _records[index];

	if (_freeingAll && record.handle == _sceneSpriteWave)
		return;

	if (record.handle != 0)
		audioLib()->audioDestroyWave(record.handle);

	if (record.handle == _sceneSpriteWave)
		_sceneSpriteWave = 0;

	record.handle = 0;
}

bool TopgunEngine_v1_2::ensureBitmapResourceLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureBitmapResourceLoaded"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.data)
		return true;

	byte *bitmap = loadResourceWithProcessingPause(id, nullptr);
	if (!bitmap)
		return false;

	record.data = bitmap;
	record.refCount = 0;
	return true;
}

bool TopgunEngine_v1_2::loadOrGetResourceData(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "loadOrGetResourceData"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.data)
		return true;

	uint32 size = 0;
	byte *block = loadResourceWithProcessingPause(id, &size);
	if (!block)
		return false;

	record.data = block;
	record.size = size;
	return true;
}

bool TopgunEngine_v1_2::ensureGroupResourceLoaded(int32 id) {
	int32 index = 0;

	if (_version >= kVersionV2_0_4) {
		index = operandValue(id);
		if (!isRecordIndexValid(index, "ensureGroupResourceLoaded"))
			return false;

		if (_records[index].data)
			return true;
	}

	uint32 size = 0;
	byte *list = loadResourceWithProcessingPause(id, &size);

	if (_version >= kVersionV2_0_4) {
		if (!list)
			return false;

		_records[index].data = list;
		_records[index].size = size;
	}

	uint32 entrySize = is32Bit() ? 4 : 2;
	int32 count = (uint16)(size >> 1);
	if (is32Bit())
		count = (int32)(size >> 2);

	int32 loaded = 0;

	if (list) {
		while (loaded < count) {
			int32 member = readResourceField(list + entrySize * loaded);
			if (!validateAndGetResourceByType(member, resourceLib()->resGetType(_file, operandValue(member))))
				break;

			loaded++;
		}
	}

	return count == loaded;
}

bool TopgunEngine_v1_2::loadTransPaletteResource(int32 id) {
	destroySceneMainObjects(_releaseOnPalette);

	if (!loadOrGetResourceData(id))
		return false;

	const ResourceRecord &record = _records[operandValue(id)];
	uint16 first = (_version >= kVersionV1_2_1) ? (uint16)(TG_HOST_V1_2_1_PALETTE_LAST_COLOR - _maxTransColors) : TG_HOST_V1_2_TRANS_PALETTE_FIRST;

	spriteLib()->spriteChangePalette(first, (uint16)(record.size >> 2), record.data, true);
	return true;
}

bool TopgunEngine_v1_2::ensureSpriteResourceLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureSpriteResourceLoaded"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.handle != 0)
		return true;

	ensureResourceDataLoaded(id);

	byte *data = record.data;
	if (!data) {
		warning("TopgunEngine_v1_2::ensureSpriteResourceLoaded(): resource %d has no data", index);
		return false;
	}

	uint16 shift = 0;
	if (_version >= kVersionV1_2_7_1)
		shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;

	if (_version >= kVersionV1_2_3_1) {
		uint16 memberCountOffset = shift + TG_HOST_V1_2_4_SPRITE_DATA_MEMBER_COUNT;
		uint16 originalCountOffset = shift + TG_HOST_V1_2_4_SPRITE_DATA_ORIGINAL_COUNT;
		if (is32Bit()) {
			memberCountOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBER_COUNT;
			originalCountOffset = TG_HOST_V2_0_6_SPRITE_DATA_ORIGINAL_COUNT;
		}

		writeResourceField(data + memberCountOffset, readResourceField(data + originalCountOffset));
	}

	uint16 levelOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_LEVEL : TG_HOST_V1_2_SPRITE_DATA_LEVEL);
	if (is32Bit())
		levelOffset = TG_HOST_V2_0_6_SPRITE_DATA_LEVEL;

	int32 level = readResourceField(data + levelOffset);
	if (_version >= kVersionV1_2_3_1 && !is32Bit())
		level = operandValue(level);

	uint16 sprite = spriteLib()->spriteCreate(wrapCoordinate(level), CelReference());
	if (sprite == 0)
		return false;

	uint16 literalBias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	spriteLib()->spriteSetId(sprite, wrapValue(index - literalBias));

	bool deferBitmaps;

	if (_version >= kVersionV1_2_3_1) {
		uint16 wholeBoxOffset = shift + TG_HOST_V1_2_4_SPRITE_DATA_WHOLE_BOX;
		uint16 pickInvisibleOffset = shift + TG_HOST_V1_2_4_SPRITE_DATA_PICK_INVISIBLE;
		uint16 scrollableOffset = TG_HOST_V1_2_12_SPRITE_DATA_SCROLLABLE;
		uint16 paletteFlagOffset = shift + TG_HOST_V1_2_4_SPRITE_DATA_PALETTE_FLAG;

		if (is32Bit()) {
			wholeBoxOffset = TG_HOST_V2_0_6_SPRITE_DATA_WHOLE_BOX;
			pickInvisibleOffset = TG_HOST_V2_0_6_SPRITE_DATA_PICK_INVISIBLE;
			scrollableOffset = TG_HOST_V2_0_6_SPRITE_DATA_SCROLLABLE;
			paletteFlagOffset = TG_HOST_V2_0_6_SPRITE_DATA_PALETTE_FLAG;
		} else if (_version >= kVersionV2_0_2) {
			pickInvisibleOffset = TG_HOST_V2_0_2_SPRITE_DATA_PICK_INVISIBLE;
			scrollableOffset = TG_HOST_V2_0_2_SPRITE_DATA_SCROLLABLE;
			paletteFlagOffset = TG_HOST_V2_0_2_SPRITE_DATA_PALETTE_FLAG;
		}

		if (_version >= kVersionV1_2_3_3)
			static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteSetPickMode(sprite, data[wholeBoxOffset], data[pickInvisibleOffset]);
		else if (data[wholeBoxOffset] != 0)
			spriteLib()->spriteSetPickMode(sprite, 1);

		if (_version >= kVersionV1_2_12)
			static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteSetScrollable(sprite, data[scrollableOffset]);

		if (data[paletteFlagOffset] != 0) {
			applySpritePaletteExtension(data);
			_sceneSprite = sprite;
		}

		deferBitmaps = (_version < kVersionV2_0 && data[shift + TG_HOST_V1_2_4_SPRITE_DATA_DEFER_FLAG] != 0);
	} else {
		if (data[TG_HOST_V1_2_SPRITE_DATA_PICK_FLAG] != 0)
			spriteLib()->spriteSetPickMode(sprite, 1);

		deferBitmaps = (data[TG_HOST_V1_2_SPRITE_DATA_DEFER_FLAG] != 0 && (_version >= kVersionV1_2_1 || _deferBitmapLoading));
	}

	uint16 membersOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBERS : TG_HOST_V1_2_SPRITE_DATA_MEMBERS);
	if (is32Bit())
		membersOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBERS;
	else if (_version >= kVersionV2_0_2)
		membersOffset = TG_HOST_V2_0_2_SPRITE_DATA_MEMBERS;
	else if (_version >= kVersionV1_2_12)
		membersOffset = TG_HOST_V1_2_12_SPRITE_DATA_MEMBERS;

	uint16 memberCountOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBER_COUNT : TG_HOST_V1_2_SPRITE_DATA_MEMBER_COUNT);
	if (is32Bit())
		memberCountOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBER_COUNT;

	if (!attachResourceListToSprite(sprite, data + membersOffset, readResourceField(data + memberCountOffset), deferBitmaps)) {
		destroySpriteResourceObject(id);
		return false;
	}

	record.handle = sprite;
	record.object = 1;
	spriteLib()->spriteEnable(sprite, 1);
	return true;
}

bool TopgunEngine_v1_2::attachResourceListToSprite(uint16 spriteHandle, const byte *idList, int32 count, bool deferBitmaps) {
	CelReference frames[TG_HOST_V1_2_MAX_FRAME_BATCH];
	uint16 numFrames = 0;
	uint16 waveHandle = 0;
	uint16 midiHandle = 0;
	int32 index = 0;
	uint32 entrySize = is32Bit() ? 4 : 2;

	while (index < count) {
		int32 member = readResourceField(idList + entrySize * index);
		int32 memberIndex = operandValue(member);
		uint16 type = resourceLib()->resGetType(_file, memberIndex);
		bool isBitmap;
		bool isText;
		bool isBitmapGroup = false;
		bool isMovie;
		bool isWave;
		bool isMidi = false;
		bool isTransPalette = false;

		if (_version >= kVersionV2_0_1) {
			isBitmap = (type == kResV2_0_1Bitmap);
			isText = (type == kResV2_0_1Text);
			isBitmapGroup = (type == kResV2_0_1Cell);
			isMovie = (type == kResV2_0_1Movie);
			isWave = (type == kResV2_0_1Wave);
			isMidi = (type == kResV2_0_1Midi);
		} else if (_version >= kVersionV1_2_12) {
			isBitmap = (type == kResV1_2_12Bitmap);
			isText = (type == kResV1_2_12Text);
			isBitmapGroup = (type == kResV1_2_12Cell);
			isMovie = (type == kResV1_2_12Movie);
			isWave = (type == kResV1_2_12Wave);
			isMidi = (type == kResV1_2_12Midi);
		} else if (_version >= kVersionV1_2_6) {
			isBitmap = (type == kResV1_2_4Bitmap);
			isText = (type == kResV1_2_6Text);
			isBitmapGroup = (type == kResV1_2_6BitmapGroup);
			isMovie = (type == kResV1_2_6Movie);
			isWave = (type == kResV1_2_6Wave);
			isMidi = (type == kResV1_2_4Midi);
		} else if (_version >= kVersionV1_2_3_1) {
			isBitmap = (type == kResV1_2_4Bitmap);
			isText = (type == kResV1_2_4Text);
			isBitmapGroup = (type == kResV1_2_4BitmapGroup);
			isMovie = (type == kResV1_2_4Movie);
			isWave = (type == kResV1_2_4Wave);
			isMidi = (type == kResV1_2_4Midi);
		} else if (_version >= kVersionV1_2_3) {
			isBitmap = (type == kResV1_2_3Bitmap);
			isText = (type == kResV1_2_3Text);
			isBitmapGroup = (type == kResV1_2_3BitmapGroup);
			isMovie = (type == kResV1_2_3Movie);
			isWave = (type == kResV1_2_3Wave);
			isTransPalette = (type == kResV1_2_3Palette);
		} else if (_version >= kVersionV1_2_1) {
			isBitmap = (type == kResV1_2_1Bitmap);
			isText = (type == kResV1_2_1Text);
			isBitmapGroup = (type == kResV1_2_1BitmapGroup);
			isMovie = (type == kResV1_2_1Movie);
			isWave = (type == kResV1_2_1Wave);
			isTransPalette = (type == kResV1_2_1Palette);
		} else {
			isBitmap = (type == kResV1_2Bitmap);
			isText = (type == kResV1_2Text);
			isMovie = (type == kResV1_2Movie);
			isWave = (type == kResV1_2Wave);
			isTransPalette = (type == kResV1_2TransPalette);
		}

		if (!(deferBitmaps && (isBitmap || isBitmapGroup))) {
			if (!validateAndGetResourceByType(member, type))
				break;
		}

		if (!isRecordIndexValid(memberIndex, "attachResourceListToSprite"))
			break;

		ResourceRecord &record = _records[memberIndex];

		if (isTransPalette) {
			_sceneSprite = spriteHandle;
		} else if (isBitmap || isText || isBitmapGroup) {
			if (!record.data) {
				frames[numFrames] = CelReference(nullptr, member);
			} else {
				uint16 idOffset = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_BITMAP_RESOURCE_ID : TG_HOST_V1_2_BITMAP_RESOURCE_ID;
				if (is32Bit())
					idOffset = TG_HOST_V2_0_6_BITMAP_RESOURCE_ID;

				frames[numFrames] = CelReference(record.data, readResourceField(record.data + idOffset));
				record.refCount++;
			}

			numFrames++;

			if (numFrames >= ((_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_MAX_FRAME_BATCH : TG_HOST_V1_2_MAX_FRAME_BATCH)) {
				if (!spriteLib()->spriteAppendBitmaps(spriteHandle, frames, numFrames))
					break;

				numFrames = 0;
			}

			if (isText) {
				if (!registerTextObjectSpriteUse(record.object, spriteHandle))
					break;
			}
		} else if (isMovie) {
			record.refCount++;
		} else if (isWave) {
			waveHandle = record.handle;
		} else if (isMidi) {
			midiHandle = record.handle;
		}

		index++;
	}

	if (index < count)
		return false;

	if (numFrames != 0) {
		if (!spriteLib()->spriteAppendBitmaps(spriteHandle, frames, numFrames))
			return false;
	}

	if (spriteHandle == _sceneSprite) {
		_sceneSpriteWave = waveHandle;

		if (_version >= kVersionV1_2_4)
			_sceneSpriteMidi = midiHandle;
	}

	return true;
}

bool TopgunEngine_v1_2::ensureWaveResourceLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureWaveResourceLoaded"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.handle == 0) {
		if (_cdAudioPlaying)
			_cdAudioPlaying = ((byte)audioLib()->audioStopCd() != 0);

		record.handle = resourceLib()->resCreateWaveEvent(_file, index);
	}

	return true;
}

bool TopgunEngine_v1_2::destroyResourceObjectByType(int32 id, uint16 type) {
	bool result = true;

	if (_version >= kVersionV2_0_7)
		static_cast<TopgunEngine_v1_2_4 *>(this)->notifyResourceUnloading(id, type);

	if (_version >= kVersionV1_2_3_1) {
		// The later numbering is the earlier one shifted by two from the wave on; the two numbers it leaves free are not types
		if (_version >= kVersionV2_0_1) {
			if (_version >= kVersionV2_0_3 && type == kResV2_0_3Data) {
				int32 index = operandValue(id);
				if (isRecordIndexValid(index, "destroyResourceObjectByType"))
					destroyDataResourceObject(index);

				return true;
			}

			if (type == kResV2_0_1Table) {
				static_cast<TopgunEngine_v1_2_4 *>(this)->destroyTableResourceObject(id);
				return true;
			}

			if (type == kResV2_0_1Tile) {
				static_cast<TopgunEngine_v1_2_4 *>(this)->destroyTileResourceObject(id);
				return true;
			}

			if (type >= kResV2_0_1Wave && type <= kResV2_0_1Text)
				type -= 5;
			else if (type == kResV2_0_1Midi)
				type = kResV1_2_4Midi;
			else if (type != kResV2_0_1Bitmap)
				type = 0;
		} else if (_version >= kVersionV1_2_12) {
			if (type == kResV1_2_12Table) {
				static_cast<TopgunEngine_v1_2_4 *>(this)->destroyTableResourceObject(id);
				return true;
			}

			if (type == kResV1_2_12Tile) {
				static_cast<TopgunEngine_v1_2_4 *>(this)->destroyTileResourceObject(id);
				return true;
			}

			if (type == kResV1_2_12Wave)
				type -= 2;
			else if (type >= kResV1_2_12Movie && type <= kResV1_2_12Text)
				type -= 3;
			else if (type > kResV1_2_4Midi)
				type = 0;
		} else if (_version >= kVersionV1_2_6) {
			if (type >= kResV1_2_6Wave)
				type -= 2;
			else if (type > kResV1_2_4Midi)
				type = 0;
		}

		switch (type) {
		case kResV1_2_4Bitmap:
			freeBitmapBlobIfUnreferenced(id);
			break;
		case kResV1_2_4Midi:
			destroyMidiResourceObject(id);
			break;
		case kResV1_2_4Wave:
			destroyWaveResourceObject(id);
			break;
		case kResV1_2_4Movie:
			destroyMovieResourceObject(id);
			break;
		case kResV1_2_4BitmapGroup:
			destroyBitmapGroupResourceObject(id);
			break;
		case kResV1_2_4MixedGroup:
			result = destroyGroupResourceObject(id);
			break;
		case kResV1_2_4Sprite:
			result = destroySpriteResourceObject(id);
			break;
		case kResV1_2_4Text:
			destroyTextObjectResource(id);
			break;
		default:
			break;
		}

		return result;
	}

	if (_version >= kVersionV1_2_3) {
		switch (type) {
		case kResV1_2_3Bitmap:
			freeBitmapBlobIfUnreferenced(id);
			break;
		case kResV1_2_3Midi:
			destroyMidiResourceObject(id);
			break;
		case kResV1_2_3Wave:
			destroyWaveResourceObject(id);
			break;
		case kResV1_2_3Movie:
			destroyMovieResourceObject(id);
			break;
		case kResV1_2_3BitmapGroup:
			destroyBitmapGroupResourceObject(id);
			break;
		case kResV1_2_3MixedGroup:
			result = destroyGroupResourceObject(id);
			break;
		case kResV1_2_3Sprite:
			result = destroySpriteResourceObject(id);
			break;
		case kResV1_2_3Text:
			destroyTextObjectResource(id);
			break;
		default:
			break;
		}

		return result;
	}

	if (_version >= kVersionV1_2_1) {
		switch (type) {
		case kResV1_2_1Bitmap:
			freeBitmapBlobIfUnreferenced(id);
			break;
		case kResV1_2_1Wave:
			destroyWaveResourceObject(id);
			break;
		case kResV1_2_1BitmapGroup:
			destroyBitmapGroupResourceObject(id);
			break;
		case kResV1_2_1MixedGroup:
			result = destroyGroupResourceObject(id);
			break;
		case kResV1_2_1Movie:
			destroyMovieResourceObject(id);
			break;
		case kResV1_2_1Sprite:
			result = destroySpriteResourceObject(id);
			break;
		case kResV1_2_1Text:
			destroyTextObjectResource(id);
			break;
		default:
			break;
		}

		return result;
	}

	switch (type) {
	case kResV1_2Bitmap:
		freeBitmapBlobIfUnreferenced(id);
		break;
	case kResV1_2Wave:
		destroyWaveResourceObject(id);
		break;
	case kResV1_2Movie:
		destroyMovieResourceObject(id);
		break;
	case kResV1_2Text:
		destroyTextObjectResource(id);
		break;
	case kResV1_2Group:
		result = destroyGroupResourceObject(id);
		break;
	case kResV1_2Sprite:
		result = destroySpriteResourceObject(id);
		break;
	default:
		break;
	}

	return result;
}

void TopgunEngine_v1_2::resetResourcesAndTransientState() {
	_freeingAll = true;

	uint16 literalBias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	for (int32 index = 0; index < _numResources; index++) {
		destroyResourceObjectByType(wrapValue(index - literalBias), resourceLib()->resGetType(_file, index));

		if (_version >= kVersionV1_2_3_2 && (uint32)index >= (uint32)static_cast<TopgunEngine_v1_2_4 *>(this)->_numFileResources)
			static_cast<ResourceLibrary_v1_2_4 *>(resourceLib())->resDeleteResource(_file, index);
	}

	_freeingAll = false;

	if (_version >= kVersionV1_2_1) {
		_numMovies = 0;
		_numCollisionPairs = 0;
	}

	if (_version < kVersionV1_2_3_2)
		_backgroundId = 0;

	_numClickRegions = 0;
	_numScheduledTimers = 0;
	_numResources = 0;

	delete[] _records;
	_records = nullptr;

	if (_resourceNamesTable)
		_resourceNamesTable = utilsLibrary()->tgFree(_resourceNamesTable);

	if (_resourceNameOffsets)
		_resourceNameOffsets = utilsLibrary()->tgFree(_resourceNameOffsets);
}

void TopgunEngine_v1_2::destroySceneMainObjects(bool release) {
	if (release && _sceneSprite != 0)
		spriteLib()->spriteDestroy(_sceneSprite, true, true);

	if (release && _sceneSpriteWave != 0)
		audioLib()->audioDestroyWave(_sceneSpriteWave);

	if (_version >= kVersionV1_2_4 && release && _sceneSpriteMidi != 0)
		static_cast<AudioLibrary_v1_2_4 *>(audioLib())->audioDestroyMidi(_sceneSpriteMidi);

	_sceneSprite = 0;
	_sceneSpriteWave = 0;
	_sceneSpriteMidi = 0;
	_releaseOnPalette = false;
}

bool TopgunEngine_v1_2::validateResourceType(int32 id, uint16 type) {
	if (resourceLib()->resGetType(_file, operandValue(id)) != type) {
		if (_version < kVersionV2_0_4)
			fatalError(108, "Invalid resource.");
		else if (static_cast<TopgunEngine_v1_2_4 *>(this)->_debugMode)
			fatalError(108, "Internal program error: Invalid resource.");
		else
			showFatalErrorCodeBox(1001);

		return false;
	}

	return true;
}

bool TopgunEngine_v1_2::validateAndGetResourceByType(int32 id, uint16 type) {
	if (_version >= kVersionV1_2_3_1) {
		if (!validateResourceType(id, type))
			return false;

		uint16 resourceType = type;
		bool result = false;
		bool loaded = false;

		if (_version >= kVersionV2_0_1) {
			if (_version >= kVersionV2_0_3 && type == kResV2_0_3Data) {
				result = loadOrGetResourceData(id);
				loaded = true;
			} else if (type == kResV2_0_1Table) {
				result = static_cast<TopgunEngine_v1_2_4 *>(this)->ensureTableResourceLoaded(id);
				loaded = true;
			} else if (type == kResV2_0_1Tile) {
				result = static_cast<TopgunEngine_v1_2_4 *>(this)->ensureTileResourceLoaded(id);
				loaded = true;
			} else if (type >= kResV2_0_1Wave && type <= kResV2_0_1Text) {
				type -= 5;
			} else if (type == kResV2_0_1Midi) {
				type = kResV1_2_4Midi;
			} else if (type != kResV2_0_1Bitmap) {
				type = 0;
			}
		} else if (_version >= kVersionV1_2_12) {
			if (type == kResV1_2_12Table) {
				result = static_cast<TopgunEngine_v1_2_4 *>(this)->ensureTableResourceLoaded(id);
				loaded = true;
			} else if (type == kResV1_2_12Tile) {
				result = static_cast<TopgunEngine_v1_2_4 *>(this)->ensureTileResourceLoaded(id);
				loaded = true;
			} else if (type == kResV1_2_12Wave) {
				type -= 2;
			} else if (type >= kResV1_2_12Movie && type <= kResV1_2_12Text) {
				type -= 3;
			} else if (type > kResV1_2_4Midi) {
				type = 0;
			}
		} else if (_version >= kVersionV1_2_6) {
			if (type >= kResV1_2_6Wave)
				type -= 2;
			else if (type > kResV1_2_4Midi)
				type = 0;
		}

		if (!loaded) {
			switch (type) {
			case kResV1_2_4Bitmap:
				result = ensureBitmapResourceLoaded(id);
				break;
			case kResV1_2_4Midi:
				result = ensureMidiResourceLoaded(id);
				break;
			case kResV1_2_4Wave:
				result = ensureWaveResourceLoaded(id);
				break;
			case kResV1_2_4Movie:
				result = ensureMovieResourceLoaded(id);
				break;
			case kResV1_2_4Palette:
				// The demo does not load palette resources
				if (_version >= kVersionV1_2_3_2)
					result = loadOrGetResourceData(id);

				break;
			case kResV1_2_4OpList:
			case kResV1_2_4SpriteQueueData:
			case kResV1_2_4Script:
				result = loadOrGetResourceData(id);
				break;
			case kResV1_2_4BitmapGroup:
				result = ensureBitmapGroupResourceLoaded(id);
				break;
			case kResV1_2_4MixedGroup:
				if (_version >= kVersionV2_0_2 && !is32Bit())
					result = static_cast<TopgunEngine_v2_0 *>(this)->preloadGroupResources(id);
				else
					result = ensureGroupResourceLoaded(id);

				break;
			case kResV1_2_4Sprite:
				if (_version >= kVersionV2_0_2 && !is32Bit())
					result = static_cast<TopgunEngine_v2_0 *>(this)->preloadSpriteResources(id);
				else
					result = ensureSpriteResourceLoaded(id);

				break;
			case kResV1_2_4Text:
				result = ensureTextObjectResourceLoaded(id);
				break;
			default:
				break;
			}
		}

		if (_version >= kVersionV2_0_7)
			static_cast<TopgunEngine_v1_2_4 *>(this)->notifyResourceLoaded(id, resourceType);

		return result;
	}

	if (_version >= kVersionV1_2_3) {
		if (!validateResourceType(id, type))
			return false;

		switch (type) {
		case kResV1_2_3Bitmap:
			return ensureBitmapResourceLoaded(id);
		case kResV1_2_3Midi:
			return ensureMidiResourceLoaded(id);
		case kResV1_2_3Wave:
			return ensureWaveResourceLoaded(id);
		case kResV1_2_3OpList:
		case kResV1_2_3SpriteQueueData:
		case kResV1_2_3Script:
			return loadOrGetResourceData(id);
		case kResV1_2_3BitmapGroup:
			return ensureBitmapGroupResourceLoaded(id);
		case kResV1_2_3MixedGroup:
			return ensureGroupResourceLoaded(id);
		case kResV1_2_3Movie:
			return ensureMovieResourceLoaded(id);
		case kResV1_2_3Palette:
			return loadTransPaletteResource(id);
		case kResV1_2_3Sprite:
			return ensureSpriteResourceLoaded(id);
		case kResV1_2_3Text:
			return ensureTextObjectResourceLoaded(id);
		default:
			return false;
		}
	}

	if (_version >= kVersionV1_2_1) {
		if (!validateResourceType(id, type))
			return false;

		switch (type) {
		case kResV1_2_1Bitmap:
			return ensureBitmapResourceLoaded(id);
		case kResV1_2_1Wave:
			return ensureWaveResourceLoaded(id);
		case kResV1_2_1OpList:
		case kResV1_2_1SpriteQueueData:
		case kResV1_2_1Script:
			return loadOrGetResourceData(id);
		case kResV1_2_1BitmapGroup:
			return ensureBitmapGroupResourceLoaded(id);
		case kResV1_2_1MixedGroup:
			return ensureGroupResourceLoaded(id);
		case kResV1_2_1Movie:
			return ensureMovieResourceLoaded(id);
		case kResV1_2_1Palette:
			return loadTransPaletteResource(id);
		case kResV1_2_1Sprite:
			return ensureSpriteResourceLoaded(id);
		case kResV1_2_1Text:
			return ensureTextObjectResourceLoaded(id);
		default:
			return false;
		}
	}

	if (resourceLib()->resGetType(_file, operandValue(id)) != type) {
		fatalError("Invalid resource.");
		return false;
	}

	switch (type) {
	case kResV1_2Bitmap:
		return ensureBitmapResourceLoaded(id);
	case kResV1_2Wave:
		return ensureWaveResourceLoaded(id);
	case kResV1_2SpriteQueue:
	case kResV1_2OpList:
	case kResV1_2Script:
		return loadOrGetResourceData(id);
	case kResV1_2Movie:
		return ensureMovieResourceLoaded(id);
	case kResV1_2Text:
		return ensureTextObjectResourceLoaded(id);
	case kResV1_2Group:
		return ensureGroupResourceLoaded(id);
	case kResV1_2TransPalette:
		return loadTransPaletteResource(id);
	case kResV1_2Sprite:
		return ensureSpriteResourceLoaded(id);
	default:
		return false;
	}
}

bool TopgunEngine_v1_2::isResourceObjectLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "isResourceObjectLoaded"))
		return false;

	const ResourceRecord &record = _records[index];

	if (_version >= kVersionV1_2_3) {
		switch (resourceLib()->resGetType(_file, index)) {
		case kResV1_2_3Bitmap:
		case kResV1_2_3Movie:
		case kResV1_2_3BitmapGroup:
		case kResV1_2_3OpList:
		case kResV1_2_3SpriteQueueData:
		case kResV1_2_3Script:
			return record.data;
		case kResV1_2_3Midi:
		case kResV1_2_3Wave:
		case kResV1_2_3Sprite:
			return record.handle != 0;
		case kResV1_2_3Text:
			return record.object != 0;
		default:
			return false;
		}
	}

	if (_version >= kVersionV1_2_1) {
		switch (resourceLib()->resGetType(_file, index)) {
		case kResV1_2_1Bitmap:
		case kResV1_2_1BitmapGroup:
		case kResV1_2_1Movie:
		case kResV1_2_1OpList:
		case kResV1_2_1SpriteQueueData:
		case kResV1_2_1Script:
			return record.data;
		case kResV1_2_1Wave:
		case kResV1_2_1Sprite:
			return record.handle != 0;
		case kResV1_2_1Text:
			return record.object != 0;
		default:
			return false;
		}
	}

	switch (resourceLib()->resGetType(_file, index)) {
	case kResV1_2Bitmap:
	case kResV1_2Movie:
	case kResV1_2SpriteQueue:
	case kResV1_2OpList:
	case kResV1_2Script:
		return record.data;
	case kResV1_2Wave:
	case kResV1_2Sprite:
		return record.handle != 0;
	case kResV1_2Text:
		return record.object != 0;
	default:
		return false;
	}
}

byte *TopgunEngine_v1_2::loadResourceWithProcessingPause(int32 id, uint32 *sizeOut) {
	int32 index = operandValue(id);
	uint16 type = resourceLib()->resGetType(_file, index);

	if (_version >= kVersionV2_0_1) {
		if (type >= kResV2_0_1Movie && type <= kResV2_0_1Tile)
			return resourceLib()->resLoadResource(_file, index, sizeOut);
	} else if (_version >= kVersionV1_2_12) {
		if (type >= kResV1_2_12Movie && type <= kResV1_2_12Tile)
			return resourceLib()->resLoadResource(_file, index, sizeOut);
	} else if (_version >= kVersionV1_2_6) {
		if (type >= kResV1_2_6Movie && type <= kResV1_2_6Text)
			return resourceLib()->resLoadResource(_file, index, sizeOut);
	} else if (_version >= kVersionV1_2_3_2) {
		if (type >= kResV1_2_4Movie && type <= kResV1_2_4Text)
			return resourceLib()->resLoadResource(_file, index, sizeOut);
	} else if (_version >= kVersionV1_2_3_1) {
		if (type >= kResV1_2_4OpList && type <= kResV1_2_4Text)
			return resourceLib()->resLoadResource(_file, index, sizeOut);
	} else if (_version >= kVersionV1_2_3) {
		if (type >= kResV1_2_3OpList && type <= kResV1_2_3Text)
			return resourceLib()->resLoadResource(_file, index, sizeOut);
	} else if (_version >= kVersionV1_2_1) {
		if (type >= kResV1_2_1OpList && type <= kResV1_2_1Text)
			return resourceLib()->resLoadResource(_file, index, sizeOut);
	} else if (type >= kResV1_2SpriteQueue && type <= kResV1_2Sprite) {
		return resourceLib()->resLoadResource(_file, index, sizeOut);
	}

	if (_cdAudioPlaying && _version >= kVersionV1_2_6 && _version < kVersionV2_0_1 && static_cast<TopgunEngine_v1_2_4 *>(this)->_debugMode) {
		fatalError(114, "Attempted load while cd was playing.");
		return nullptr;
	}

	if (_cdAudioPlaying && _version < kVersionV2_0_1)
		_cdAudioPlaying = ((byte)audioLib()->audioStopCd() != 0);

	uint16 previousSendMessages = spriteLib()->spriteSetSendMsg(0);
	resourceLoadProgressCallback();

	bool previousCallback = resourceLib()->resSetCallback(_file, true, TG_HOST_PROGRESS_INTERVAL);
	bool savedLoading = _loading;
	_loading = true;
	int32 savedId = _loadingResourceId;
	_loadingResourceId = id;

	byte *block = resourceLib()->resLoadResource(_file, index, sizeOut);

	spriteLib()->spriteSetSendMsg((_version >= kVersionV1_2_3_2) ? previousSendMessages : 1);
	_loading = savedLoading;
	_loadingResourceId = savedId;
	resourceLib()->resSetCallback(_file, previousCallback, TG_HOST_PROGRESS_INTERVAL);
	return block;
}

bool TopgunEngine_v1_2::ensureResourceDataLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureResourceDataLoaded"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.data)
		return true;

	uint32 size = 0;
	byte *data = loadResourceWithProcessingPause(id, &size);
	if (!data) {
		if (_version < kVersionV1_2_3_1)
			warning("TopgunEngine_v1_2::ensureResourceDataLoaded(): resource %d cannot be loaded", index);

		return false;
	}

	record.data = data;

	if (_version < kVersionV1_2_3_1)
		WRITE_LE_UINT16(data + TG_HOST_V1_2_SPRITE_DATA_MEMBER_COUNT, (uint16)((size - TG_HOST_V1_2_SPRITE_DATA_MEMBER_BASE) >> 1));

	return true;
}

void TopgunEngine_v1_2::destroyBitmapGroupResourceObject(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "destroyBitmapGroupResourceObject"))
		return;

	ResourceRecord &record = _records[index];

	if (!record.data || record.refCount != 0)
		return;

	if (record.object != 0) {
		int32 memberIndex = operandValue(record.object);
		if (isRecordIndexValid(memberIndex, "destroyBitmapGroupResourceObject"))
			_records[memberIndex].refCount--;

		freeBitmapBlobIfUnreferenced(record.object);
		record.object = 0;
	}

	utilsLibrary()->tgFree(record.data);
	record.data = nullptr;
}

void TopgunEngine_v1_2::destroyMidiResourceObject(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "destroyMidiResourceObject"))
		return;

	ResourceRecord &record = _records[index];

	if (_freeingAll && record.handle == _sceneSpriteMidi)
		return;

	if (record.handle != 0)
		audioLib()->audioDestroyMidi(record.handle);

	if (record.handle == _sceneSpriteMidi)
		_sceneSpriteMidi = 0;

	record.handle = 0;
}

bool TopgunEngine_v1_2::ensureBitmapOrGroupResourceLoaded(int32 id) {
	uint16 type = resourceLib()->resGetType(_file, operandValue(id));

	if (type == kResV1_2_4Bitmap)
		return ensureBitmapResourceLoaded(id);

	if (type == kResV1_2_4BitmapGroup)
		return ensureBitmapGroupResourceLoaded(id);

	fatalError(108, "Invalid resource.");
	return false;
}

bool TopgunEngine_v1_2::ensureBitmapGroupResourceLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureBitmapGroupResourceLoaded"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.data)
		return true;

	byte *list = loadResourceWithProcessingPause(id, nullptr);
	if (!list)
		return false;

	int32 member = readResourceField(list);

	if (!ensureBitmapResourceLoaded(member))
		return false;

	int32 memberIndex = operandValue(member);
	if (!isRecordIndexValid(memberIndex, "ensureBitmapGroupResourceLoaded"))
		return false;

	ResourceRecord &memberRecord = _records[memberIndex];
	const byte *bitmap = memberRecord.data;

	// The pixels are not reachable through a pointer stored in the header, so the object is a private copy of the whole bitmap
	uint16 flagsOffset = TG_RES_V1_2_3_1_BITMAP_FLAGS_BYTE_OFFSET;
	if (is32Bit())
		flagsOffset = TG_HOST_V2_0_6_BITMAP_FLAGS;
	else if (_version >= kVersionV1_2_6)
		flagsOffset = TG_RES_V1_2_6_BITMAP_FLAGS_BYTE_OFFSET;

	uint32 size;
	if (_version >= kVersionV1_2_3_1 && (bitmap[flagsOffset] & TG_RES_V1_2_3_1_BITMAP_COMPRESSED_MASK) != 0) {
		size = resourceLib()->resGetSize(_file, memberIndex);

		if (is32Bit())
			size += TG_RES_V2_0_6_BITMAP_HEADER_GROWTH;
		else if (_version >= kVersionV2_0_2)
			size += TG_RES_V2_0_2_BITMAP_HEADER_GROWTH;
	} else if (is32Bit()) {
		size = READ_LE_UINT32(bitmap) + READ_LE_UINT32(bitmap + TG_HOST_V2_0_6_BITMAP_PITCH) * READ_LE_UINT32(bitmap + TG_HOST_V2_0_6_BITMAP_HEIGHT);
	} else {
		size = READ_LE_UINT16(bitmap) + (uint32)READ_LE_UINT16(bitmap + TG_RES_V1_2_BITMAP_PITCH_OFFSET) * READ_LE_UINT16(bitmap + TG_RES_V1_2_BITMAP_HEIGHT_OFFSET);
	}

	uint32 headerSize = TG_HOST_V1_2_4_BITMAP_HEADER_SIZE;
	if (is32Bit())
		headerSize = TG_HOST_V2_0_6_BITMAP_HEADER_SIZE;

	if (size < headerSize) {
		warning("TopgunEngine_v1_2::ensureBitmapGroupResourceLoaded(): bitmap %d is smaller than its header", memberIndex);
		return false;
	}

	byte *object = utilsLibrary()->tgMalloc(size, 0);
	if (!object)
		return false;

	record.data = object;
	record.refCount = 0;
	record.object = member;
	memberRecord.refCount++;

	memcpy(object, bitmap, size);

	if (is32Bit()) {
		object[TG_HOST_V2_0_6_BITMAP_FLAGS] = (object[TG_HOST_V2_0_6_BITMAP_FLAGS] & TG_HOST_V1_2_12_BITMAP_FLAGS_KEPT_MASK) | (list[TG_HOST_V2_0_6_CELL_FLAGS] & TG_HOST_V1_2_12_CELL_FLAGS_MASK);
		WRITE_LE_UINT32(object + TG_HOST_V2_0_6_BITMAP_HOT_X, READ_LE_UINT32(list + TG_HOST_V2_0_6_CELL_X));
		WRITE_LE_UINT32(object + TG_HOST_V2_0_6_BITMAP_HOT_Y, READ_LE_UINT32(list + TG_HOST_V2_0_6_CELL_Y));
		WRITE_LE_UINT32(object + TG_HOST_V2_0_6_BITMAP_RESOURCE_ID, index);
		return true;
	}

	if (_version >= kVersionV1_2_12) {
		object[TG_RES_V1_2_6_BITMAP_FLAGS_BYTE_OFFSET] = (object[TG_RES_V1_2_6_BITMAP_FLAGS_BYTE_OFFSET] & TG_HOST_V1_2_12_BITMAP_FLAGS_KEPT_MASK) | (list[TG_HOST_V1_2_12_CELL_FLAGS] & TG_HOST_V1_2_12_CELL_FLAGS_MASK);
		WRITE_LE_UINT16(object + TG_HOST_V1_2_4_BITMAP_HOT_X, READ_LE_UINT16(list + TG_HOST_V1_2_12_CELL_X));
		WRITE_LE_UINT16(object + TG_HOST_V1_2_4_BITMAP_HOT_Y, READ_LE_UINT16(list + TG_HOST_V1_2_12_CELL_Y));
		uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
		if (_version >= kVersionV2_0)
			literalBias = 0;

		WRITE_LE_UINT16(object + TG_HOST_V1_2_4_BITMAP_RESOURCE_ID, (uint16)(index - literalBias));
		return true;
	}

	WRITE_LE_UINT16(object + TG_HOST_V1_2_4_BITMAP_HOT_X, READ_LE_UINT16(list + TG_HOST_V1_2_4_GROUP_X));
	WRITE_LE_UINT16(object + TG_HOST_V1_2_4_BITMAP_HOT_Y, READ_LE_UINT16(list + TG_HOST_V1_2_4_GROUP_Y));
	WRITE_LE_UINT16(object + TG_HOST_V1_2_4_BITMAP_RESOURCE_ID, id);
	return true;
}

bool TopgunEngine_v1_2::ensureMidiResourceLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureMidiResourceLoaded"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.handle == 0) {
		if (_cdAudioPlaying)
			_cdAudioPlaying = ((byte)audioLib()->audioStopCd() != 0);

		record.handle = resourceLib()->resCreateMidiEvent(_file, index);
	}

	return true;
}

void TopgunEngine_v1_2::applySpritePaletteExtension(const byte *header) {
	uint16 shift = 0;
	uint16 entriesShift = 0;

	if (_version >= kVersionV2_0_2) {
		shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;
		entriesShift = TG_HOST_V2_0_2_SPRITE_DATA_PALETTE_ENTRIES_SHIFT;
	} else if (_version >= kVersionV2_0) {
		shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;
		entriesShift = TG_HOST_V2_0_SPRITE_DATA_PALETTE_ENTRIES_SHIFT;
	} else if (_version >= kVersionV1_2_12) {
		shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;
		entriesShift = TG_HOST_V1_2_12_SPRITE_DATA_PALETTE_ENTRIES_SHIFT;
	} else if (_version >= kVersionV1_2_7_1) {
		shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;
		entriesShift = TG_HOST_V1_2_7_1_SPRITE_DATA_PALETTE_ENTRIES_SHIFT;
	}

	const byte *entries;
	uint16 paletteCountOffset = shift + TG_HOST_V1_2_4_SPRITE_DATA_PALETTE_COUNT;

	if (is32Bit()) {
		entries = header + TG_HOST_V2_0_6_SPRITE_DATA_PALETTE_ENTRIES + 4 * READ_LE_UINT32(header + TG_HOST_V2_0_6_SPRITE_DATA_MEMBER_COUNT);
		paletteCountOffset = TG_HOST_V2_0_6_SPRITE_DATA_PALETTE_COUNT;
	} else {
		entries = header + entriesShift + TG_HOST_V1_2_4_SPRITE_DATA_PALETTE_ENTRIES + 2 * READ_LE_UINT16(header + shift + TG_HOST_V1_2_4_SPRITE_DATA_MEMBER_COUNT);
	}

	destroySceneMainObjects(_releaseOnPalette);

	uint32 paletteCount = readResourceField(header + paletteCountOffset);
	if (paletteCount > 0xFFFF)
		return;

	// The entries sit just below the static colours, after the transparent ones of the file
	spriteLib()->spriteChangePalette(TG_HOST_V1_2_4_PALETTE_EXTENSION_END - _maxTransColors, paletteCount, entries, true, false);
}

bool TopgunEngine_v1_2_4::ensureTableResourceLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureTableResourceLoaded"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.data)
		return true;

	uint32 size = 0;
	byte *block = loadResourceWithProcessingPause(id, &size);
	if (!block)
		return false;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	uint16 idOffset = TG_HOST_V1_2_12_TABLE_RESOURCE_ID;
	if (is32Bit())
		idOffset = TG_HOST_V2_0_6_TABLE_RESOURCE_ID;

	writeResourceField(block + idOffset, wrapValue(index - literalBias));

	record.data = block;
	record.size = size;
	return true;
}

void TopgunEngine_v1_2_4::destroyTableResourceObject(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "destroyTableResourceObject"))
		return;

	ResourceRecord &record = _records[index];

	if (!record.data)
		return;

	uint16 ownedOffset = TG_RES_V1_2_12_TABLE_OWNED_OFFSET;
	if (is32Bit())
		ownedOffset = TG_RES_V2_0_6_TABLE_OWNED_OFFSET;

	if (readResourceField(record.data + ownedOffset) == 0)
		return;

	utilsLibrary()->tgFree(record.data);
	record.data = nullptr;
}

bool TopgunEngine_v1_2_4::loadBitmapListToPointers(int32 count, const byte *list, byte **cells) {
	uint32 entrySize = is32Bit() ? 4 : 2;
	int32 loaded = 0;

	while (loaded < count) {
		int32 id = readResourceField(list + entrySize * loaded);

		if (id != 0) {
			int32 index = operandValue(id);
			if (!isRecordIndexValid(index, "loadBitmapListToPointers"))
				break;

			uint16 cellType = kResV1_2_12Cell;
			if (_version >= kVersionV2_0_1)
				cellType = kResV2_0_1Cell;

			uint16 type = resourceLib()->resGetType(_file, index);
			if (type != kResV1_2_12Bitmap && type != cellType)
				break;

			if (!validateAndGetResourceByType(id, type))
				break;

			ResourceRecord &record = _records[index];
			record.refCount++;
			cells[loaded] = record.data;
		}

		loaded++;
	}

	return loaded >= count;
}

void TopgunEngine_v1_2_4::releaseTileResourceCells(int32 count, const byte *list) {
	uint32 entrySize = is32Bit() ? 4 : 2;

	for (int32 i = 0; i < count; i++) {
		int32 id = readResourceField(list + entrySize * i);
		if (id == 0)
			continue;

		int32 index = operandValue(id);
		if (!isRecordIndexValid(index, "releaseTileResourceCells"))
			continue;

		uint16 type = resourceLib()->resGetType(_file, index);
		ResourceRecord &record = _records[index];

		if (record.refCount != 0)
			record.refCount--;

		destroyResourceObjectByType(id, type);
	}
}

bool TopgunEngine_v1_2_4::ensureTileResourceLoaded(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "ensureTileResourceLoaded"))
		return false;

	ResourceRecord &record = _records[index];

	if (record.data)
		return true;

	uint32 size = 0;
	byte *data = loadResourceWithProcessingPause(id, &size);
	if (!data)
		return false;

	uint32 headerSize = TG_HOST_V1_2_12_TILE_HEADER_SIZE;
	uint16 heightOffset = TG_HOST_V1_2_12_TILE_HEIGHT;
	uint16 columnsOffset = TG_HOST_V1_2_12_TILE_COLUMNS;
	uint16 rowsOffset = TG_HOST_V1_2_12_TILE_ROWS;
	uint16 layoutOffset = TG_HOST_V1_2_12_TILE_LAYOUT;
	if (is32Bit()) {
		headerSize = TG_HOST_V2_0_6_TILE_HEADER_SIZE;
		heightOffset = TG_HOST_V2_0_6_TILE_HEIGHT;
		columnsOffset = TG_HOST_V2_0_6_TILE_COLUMNS;
		rowsOffset = TG_HOST_V2_0_6_TILE_ROWS;
		layoutOffset = TG_HOST_V2_0_6_TILE_LAYOUT;
	}

	if (size < headerSize) {
		warning("TopgunEngine_v1_2_4::ensureTileResourceLoaded(): resource %d is smaller than its header", index);
		return false;
	}

	record.data = data;

	int32 count = (uint16)((size - headerSize) >> 1);
	if (is32Bit())
		count = (int32)((size - headerSize) >> 2);

	TileBackground *tile = new TileBackground();
	tile->cells = reinterpret_cast<byte **>(utilsLibrary()->tgMalloc(count * sizeof(byte *), 1));
	if (!tile->cells) {
		delete tile;
		destroyTileResourceObject(id);
		return false;
	}

	tile->tileWidth = readResourceField(data + TG_HOST_V1_2_12_TILE_WIDTH);
	tile->tileHeight = readResourceField(data + heightOffset);
	tile->columns = readResourceField(data + columnsOffset);
	tile->rows = readResourceField(data + rowsOffset);
	tile->layout = READ_LE_UINT16(data + layoutOffset);
	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	tile->id = wrapValue(index - literalBias);
	tile->cellCount = count;

	_tileBackgrounds[index] = tile;

	if (!loadBitmapListToPointers(count, data + headerSize, tile->cells)) {
		destroyTileResourceObject(id);
		return false;
	}

	return true;
}

void TopgunEngine_v1_2_4::destroyTileResourceObject(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "destroyTileResourceObject"))
		return;

	ResourceRecord &record = _records[index];

	if (!record.data)
		return;

	TileBackground *tile = nullptr;
	if (_tileBackgrounds.contains(index))
		tile = _tileBackgrounds[index];

	int32 count = 0;
	if (tile)
		count = tile->cellCount;

	uint32 headerSize = TG_HOST_V1_2_12_TILE_HEADER_SIZE;
	if (is32Bit())
		headerSize = TG_HOST_V2_0_6_TILE_HEADER_SIZE;

	if (count != 0)
		releaseTileResourceCells(count, record.data + headerSize);

	if (tile == _tileMap) {
		static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteSetTileBackground(nullptr, nullptr);
		_tileMap = nullptr;
	}

	if (tile) {
		utilsLibrary()->tgFree(reinterpret_cast<byte *>(tile->cells));
		delete tile;
		_tileBackgrounds.erase(index);
	}

	record.data = nullptr;
}

bool TopgunEngine_v1_2::isResourceObjectLoaded(int32 id, uint16 type) {
	int32 index = operandValue(id);
	if (_version < kVersionV2_0_4 && !isRecordIndexValid(index, "isResourceObjectLoaded"))
		return false;

	if (!validateResourceType(id, type))
		return false;

	if (!isRecordIndexValid(index, "isResourceObjectLoaded"))
		return false;

	const ResourceRecord &record = _records[index];

	if (_version < kVersionV1_2_3)
		return isResourceObjectLoaded(id);

	if (_version < kVersionV1_2_3_1) {
		switch (type) {
		case kResV1_2_3Bitmap:
		case kResV1_2_3Movie:
		case kResV1_2_3BitmapGroup:
		case kResV1_2_3OpList:
		case kResV1_2_3SpriteQueueData:
		case kResV1_2_3Script:
			return record.data;
		case kResV1_2_3Midi:
		case kResV1_2_3Wave:
		case kResV1_2_3Sprite:
			return record.handle != 0;
		case kResV1_2_3Text:
			return record.object != 0;
		default:
			return false;
		}
	}

	if (_version >= kVersionV2_0_1) {
		if (type == kResV2_0_1Table || type == kResV2_0_1Tile)
			return record.data;

		if (type >= kResV2_0_1Wave && type <= kResV2_0_1Text)
			type -= 5;
		else if (type == kResV2_0_1Midi)
			type = kResV1_2_4Midi;
		else if (type != kResV2_0_1Bitmap)
			type = 0;
	} else if (_version >= kVersionV1_2_12) {
		if (type == kResV1_2_12Table || type == kResV1_2_12Tile)
			return record.data;

		if (type == kResV1_2_12Wave)
			type -= 2;
		else if (type >= kResV1_2_12Movie && type <= kResV1_2_12Text)
			type -= 3;
		else if (type > kResV1_2_4Midi)
			type = 0;
	} else if (_version >= kVersionV1_2_6) {
		if (type >= kResV1_2_6Wave)
			type -= 2;
		else if (type > kResV1_2_4Midi)
			type = 0;
	}

	switch (type) {
	case kResV1_2_4Palette:
		return _version >= kVersionV1_2_3_2 && record.data;
	case kResV1_2_4Bitmap:
	case kResV1_2_4Movie:
	case kResV1_2_4BitmapGroup:
	case kResV1_2_4OpList:
	case kResV1_2_4SpriteQueueData:
	case kResV1_2_4Script:
		return record.data;
	case kResV1_2_4Midi:
	case kResV1_2_4Wave:
	case kResV1_2_4Sprite:
		return record.handle != 0;
	case kResV1_2_4Text:
		return record.object != 0;
	default:
		return false;
	}
}

bool TopgunEngine_v2_0::collectPreloadResources(int32 id, uint16 type, Common::Array<int32> &ids) {
	if (type != kResV2_0_1Bitmap && type != kResV2_0_1Cell && type != kResV2_0_1Group && type != kResV2_0_1Sprite)
		return true;

	if (isResourceObjectLoaded(id, type))
		return true;

	if (type == kResV2_0_1Bitmap || type == kResV2_0_1Cell) {
		if (type == kResV2_0_1Cell) {
			const byte *cell = loadResourceWithProcessingPause(id, nullptr);
			if (!cell)
				return false;

			id = READ_LE_UINT16(cell);

			if (isResourceObjectLoaded(id, kResV2_0_1Bitmap))
				return true;
		}

		for (uint32 i = 0; i < ids.size(); i++) {
			if (ids[i] == id)
				return true;
		}

		ids.push_back(id);
		return true;
	}

	uint32 size = 0;
	const byte *list = loadResourceWithProcessingPause(id, &size);
	if (!list)
		return false;

	if (type == kResV2_0_1Sprite) {
		if (size < TG_HOST_V2_0_2_SPRITE_DATA_MEMBERS) {
			warning("TopgunEngine_v2_0::collectPreloadResources(): the sprite %d is too short", id);
			return false;
		}

		list += TG_HOST_V2_0_2_SPRITE_DATA_MEMBERS;
		size -= TG_HOST_V2_0_2_SPRITE_DATA_MEMBERS;
	}

	uint16 count = (uint16)(size >> 1);

	for (uint16 i = 0; i < count; i++) {
		int32 member = READ_LE_UINT16(list + 2 * i);
		if (!collectPreloadResources(member, resourceLib()->resGetType(_file, member), ids))
			return false;
	}

	return true;
}

bool TopgunEngine_v2_0::preloadGroupResources(int32 id) {
	Common::Array<int32> ids;

	if (collectPreloadResources(id, kResV2_0_1Group, ids) && ids.size() > 1)
		static_cast<ResourceLibrary_v1_2_4 *>(resourceLib())->resLoadResources(_file, ids.data(), wrapValue((int32)ids.size()));

	return ensureGroupResourceLoaded(id);
}

bool TopgunEngine_v2_0::preloadSpriteResources(int32 id) {
	Common::Array<int32> ids;

	if (collectPreloadResources(id, kResV2_0_1Sprite, ids) && ids.size() > 1)
		static_cast<ResourceLibrary_v1_2_4 *>(resourceLib())->resLoadResources(_file, ids.data(), wrapValue((int32)ids.size()));

	return ensureSpriteResourceLoaded(id);
}

void TopgunEngine_v2_0::resourceBatchLoadCallback(byte *bitmap, int32 id) {
	if (!isRecordIndexValid(id, "resourceBatchLoadCallback")) {
		utilsLibrary()->tgFree(bitmap);
		return;
	}

	ResourceRecord &record = _records[id];
	record.data = bitmap;
	record.refCount = 0;
}

} // End of namespace Topgun
