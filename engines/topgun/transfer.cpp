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

#include "topgun/topgun_v2_0.h"

namespace Topgun {

bool TopgunEngine_v1_2::transferSpriteContents(int32 sourceId, int32 destinationId, bool freeSource) {
	int32 sourceIndex = operandValue(sourceId);
	if (!isRecordIndexValid(sourceIndex, "transferSpriteContents"))
		return false;

	uint16 sourceSprite = _records[sourceIndex].handle;

	SpriteInfo_v1_2 sourceInfo;
	spriteLib()->spriteGetInfo(sourceSprite, sourceInfo);
	spriteLib()->spriteEmptyQueue(sourceSprite);
	spriteLib()->spriteClearUpdate(sourceSprite);

	if (freeSource)
		hideSourceSpriteAndAddFrameRefs(sourceInfo, sourceId);

	int32 destinationIndex = operandValue(destinationId);
	if (!isRecordIndexValid(destinationIndex, "transferSpriteContents"))
		return false;

	bool destinationExists = (_records[destinationIndex].handle != 0);

	if (!destinationExists) {
		uint16 spriteType = kResV1_2Sprite;
		if (_version >= kVersionV2_0_1)
			spriteType = kResV2_0_1Sprite;
		else if (_version >= kVersionV1_2_12)
			spriteType = kResV1_2_12Sprite;
		else if (_version >= kVersionV1_2_6)
			spriteType = kResV1_2_6Sprite;
		else if (_version >= kVersionV1_2_3_1)
			spriteType = kResV1_2_4Sprite;
		else if (_version >= kVersionV1_2_3)
			spriteType = kResV1_2_3Sprite;
		if (!validateAndGetResourceByType(destinationId, spriteType))
			return false;
	}

	uint16 destinationSprite = _records[destinationIndex].handle;

	SpriteInfo_v1_2 destinationInfo;
	spriteLib()->spriteGetInfo(destinationSprite, destinationInfo);

	bool appended = false;

	if (!destinationExists || destinationInfo.visible == 0) {
		if (appendQueueBitmapsToSprite(sourceInfo, destinationId)) {
			spriteLib()->spriteTransfer(sourceSprite, destinationSprite);
			appended = true;
		}
	}

	if (!appended && !freeSource)
		spriteLib()->spriteHide(sourceSprite, true);

	spriteLib()->spriteSwapOrder(sourceSprite, destinationSprite, true, false);

	if (freeSource)
		destroySourceSpriteAfterTransfer(sourceInfo, sourceId);

	return true;
}

void TopgunEngine_v1_2::hideSourceSpriteAndAddFrameRefs(const SpriteInfo_v1_2 &info, int32 sourceId) {
	int32 sourceIndex = operandValue(sourceId);
	if (!isRecordIndexValid(sourceIndex, "hideSourceSpriteAndAddFrameRefs"))
		return;

	spriteLib()->spriteEnable(_records[sourceIndex].handle, 0);

	for (uint16 i = 0; i < info.frameCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		if (!info.frames[i]) {
			warning("TopgunEngine_v1_2::hideSourceSpriteAndAddFrameRefs(): the frame %d is not loaded", i);
			continue;
		}

		uint16 idOffset = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_BITMAP_RESOURCE_ID : TG_HOST_V1_2_BITMAP_RESOURCE_ID;
		if (is32Bit())
			idOffset = TG_HOST_V2_0_6_BITMAP_RESOURCE_ID;

		int32 frameIndex = operandValue(readResourceField(info.frames[i] + idOffset));
		if (isRecordIndexValid(frameIndex, "hideSourceSpriteAndAddFrameRefs"))
			_records[frameIndex].refCount++;
	}

	const byte *data = _records[sourceIndex].data;
	if (!data)
		return;

	uint16 shift = 0;
	if (_version >= kVersionV1_2_7_1)
		shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;

	uint16 memberCountOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBER_COUNT : TG_HOST_V1_2_SPRITE_DATA_MEMBER_COUNT);
	uint16 membersOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBERS : TG_HOST_V1_2_SPRITE_DATA_MEMBERS);

	if (_version >= kVersionV2_0_2)
		membersOffset = TG_HOST_V2_0_2_SPRITE_DATA_MEMBERS;
	else if (_version >= kVersionV1_2_12)
		membersOffset = TG_HOST_V1_2_12_SPRITE_DATA_MEMBERS;

	if (is32Bit()) {
		memberCountOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBER_COUNT;
		membersOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBERS;
	}

	uint32 entrySize = is32Bit() ? 4 : 2;
	int32 count = readResourceField(data + memberCountOffset);
	bool deferBitmaps = (_version >= kVersionV1_2_3_1 && _version < kVersionV2_0 && data[shift + TG_HOST_V1_2_4_SPRITE_DATA_DEFER_FLAG] != 0);

	if (_version >= kVersionV1_2_1 && _version < kVersionV1_2_3_1)
		deferBitmaps = (data[TG_HOST_V1_2_SPRITE_DATA_DEFER_FLAG] != 0);

	for (int32 i = 0; (uint32)i < (uint32)count; i++) {
		int32 member = readResourceField(data + membersOffset + entrySize * i);
		uint16 type = resourceLib()->resGetType(_file, operandValue(member));
		bool referenceCounted;

		if (_version >= kVersionV2_0_1)
			referenceCounted = (type == kResV2_0_1Bitmap || type == kResV2_0_1Movie || type == kResV2_0_1Text || type == kResV2_0_1Cell);
		else if (_version >= kVersionV1_2_12)
			referenceCounted = (type == kResV1_2_12Bitmap || type == kResV1_2_12Movie || type == kResV1_2_12Text || type == kResV1_2_12Cell);
		else if (_version >= kVersionV1_2_6)
			referenceCounted = (type == kResV1_2_4Bitmap || type == kResV1_2_6Movie || type == kResV1_2_6Text || type == kResV1_2_6BitmapGroup);
		else if (_version >= kVersionV1_2_3_1)
			referenceCounted = (type == kResV1_2_4Bitmap || type == kResV1_2_4Movie || type == kResV1_2_4Text || type == kResV1_2_4BitmapGroup);
		else if (_version >= kVersionV1_2_3)
			referenceCounted = (type == kResV1_2_3Bitmap || type == kResV1_2_3Movie || type == kResV1_2_3Text || type == kResV1_2_3BitmapGroup);
		else if (_version >= kVersionV1_2_1)
			referenceCounted = (type == kResV1_2_1Bitmap || type == kResV1_2_1Movie || type == kResV1_2_1Text || type == kResV1_2_1BitmapGroup);
		else
			referenceCounted = (type == kResV1_2Bitmap || type == kResV1_2Movie || type == kResV1_2Text);

		if (!referenceCounted) {
			destroyResourceObjectByType(member, type);
			continue;
		}

		bool release = true;

		if (deferBitmaps) {
			for (int32 j = 0; j < i && release; j++) {
				if (readResourceField(data + membersOffset + entrySize * j) == member)
					release = false;
			}
		}

		if (release)
			decrementResourceRefCountAndMaybeDestroy(member);
	}
}

void TopgunEngine_v1_2::destroySourceSpriteAfterTransfer(const SpriteInfo_v1_2 &info, int32 sourceId) {
	int32 sourceIndex = operandValue(sourceId);
	if (!isRecordIndexValid(sourceIndex, "destroySourceSpriteAfterTransfer"))
		return;

	uint16 sprite = _records[sourceIndex].handle;

	if (_version >= kVersionV1_2_3_1 && sprite == _sceneSprite)
		_sceneSprite = 0;

	spriteLib()->spriteDestroy(sprite, true, false);
	_records[sourceIndex].object = 0;
	_records[sourceIndex].handle = 0;

	for (uint16 i = 0; i < info.frameCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		if (!info.frames[i]) {
			if (_version >= kVersionV1_2_3_1)
				warning("TopgunEngine_v1_2::destroySourceSpriteAfterTransfer(): the frame %d is not loaded", i);

			continue;
		}

		uint16 idOffset = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_BITMAP_RESOURCE_ID : TG_HOST_V1_2_BITMAP_RESOURCE_ID;
		if (is32Bit())
			idOffset = TG_HOST_V2_0_6_BITMAP_RESOURCE_ID;

		decrementResourceRefCountAndMaybeDestroy(readResourceField(info.frames[i] + idOffset));
	}

	if (_version >= kVersionV2_0_6) {
		TopgunEngine_v1_2_4 *newer = static_cast<TopgunEngine_v1_2_4 *>(this);

		if ((uint32)sourceId >= (uint32)newer->_numFileResources)
			newer->builtinDeleteResource(sourceId);
	}
}

void TopgunEngine_v1_2::decrementResourceRefCountAndMaybeDestroy(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "decrementResourceRefCountAndMaybeDestroy"))
		return;

	if (_version >= kVersionV1_2_1) {
		ResourceRecord &record = _records[index];

		if (record.data && record.refCount != 0) {
			record.refCount--;

			if (record.refCount == 0)
				destroyResourceObjectByType(id, resourceLib()->resGetType(_file, index));
		}

		return;
	}

	if (_records[index].refCount != 0)
		_records[index].refCount--;

	if (_records[index].refCount == 0)
		destroyResourceObjectByType(id, resourceLib()->resGetType(_file, index));
}

bool TopgunEngine_v1_2::appendQueueBitmapsToSprite(const SpriteInfo_v1_2 &info, int32 destinationId) {
	trimSpriteQueueBitmaps(destinationId);

	if (info.frameCount == 0)
		return true;

	int32 index = operandValue(destinationId);
	if (!isRecordIndexValid(index, "appendQueueBitmapsToSprite"))
		return false;

	ResourceRecord &record = _records[index];
	byte *data = record.data;
	if (!data)
		return false;

	uint16 shift = 0;
	if (_version >= kVersionV1_2_7_1)
		shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;

	uint16 memberCountOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBER_COUNT : TG_HOST_V1_2_SPRITE_DATA_MEMBER_COUNT);
	uint16 membersOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBERS : TG_HOST_V1_2_SPRITE_DATA_MEMBERS);

	if (_version >= kVersionV2_0_2)
		membersOffset = TG_HOST_V2_0_2_SPRITE_DATA_MEMBERS;
	else if (_version >= kVersionV1_2_12)
		membersOffset = TG_HOST_V1_2_12_SPRITE_DATA_MEMBERS;

	uint16 bitmapResourceIdOffset = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_BITMAP_RESOURCE_ID : TG_HOST_V1_2_BITMAP_RESOURCE_ID;

	if (is32Bit()) {
		memberCountOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBER_COUNT;
		membersOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBERS;
		bitmapResourceIdOffset = TG_HOST_V2_0_6_BITMAP_RESOURCE_ID;
	}

	uint32 entrySize = is32Bit() ? 4 : 2;
	uint16 movieType = kResV1_2Movie;
	if (_version >= kVersionV2_0_1)
		movieType = kResV2_0_1Movie;
	else if (_version >= kVersionV1_2_12)
		movieType = kResV1_2_12Movie;
	else if (_version >= kVersionV1_2_6)
		movieType = kResV1_2_6Movie;
	else if (_version >= kVersionV1_2_3_1)
		movieType = kResV1_2_4Movie;
	else if (_version >= kVersionV1_2_3)
		movieType = kResV1_2_3Movie;
	else if (_version >= kVersionV1_2_1)
		movieType = kResV1_2_1Movie;

	int32 oldCount = readResourceField(data + memberCountOffset);
	int32 newCount = wrapValue(oldCount + info.frameCount);

	if (membersOffset + entrySize * (uint32)newCount > resourceLib()->resGetSize(_file, index)) {
		warning("TopgunEngine_v1_2::appendQueueBitmapsToSprite(): the member list of resource %d is too small for %d frames", index, info.frameCount);
		return false;
	}

	byte *slot = data + membersOffset + entrySize * oldCount;
	uint16 sprite = record.handle;

	for (uint16 i = 0; i < info.frameCount && i < TG_SPR_V1_2_NUM_SPRITE_PARTS; i++) {
		byte *frame = info.frames[i];
		if (!frame) {
			warning("TopgunEngine_v1_2::appendQueueBitmapsToSprite(): the frame %d is not loaded", i);
			return false;
		}

		int32 id = readResourceField(frame + bitmapResourceIdOffset);
		writeResourceField(slot, id);

		int32 frameIndex = operandValue(id);
		if (isRecordIndexValid(frameIndex, "appendQueueBitmapsToSprite")) {
			_records[frameIndex].refCount++;

			if (resourceLib()->resGetType(_file, frameIndex) == movieType)
				stopMovieByHandle(_records[frameIndex].object);
		}

		if (sprite == _sceneSprite) {
			if (!spriteLib()->spriteAppendBitmap(sprite, CelReference(frame, id)))
				return false;
		}

		slot += entrySize;
	}

	writeResourceField(data + memberCountOffset, newCount);

	if (_sceneSprite != sprite)
		spriteLib()->spriteCallback(sprite, true);

	return true;
}

void TopgunEngine_v1_2::trimSpriteQueueBitmaps(int32 id) {
	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "trimSpriteQueueBitmaps"))
		return;

	byte *data = _records[index].data;
	if (!data)
		return;

	uint16 shift = 0;
	if (_version >= kVersionV1_2_7_1)
		shift = TG_HOST_V1_2_7_1_SPRITE_DATA_SHIFT;

	uint16 memberCountOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBER_COUNT : TG_HOST_V1_2_SPRITE_DATA_MEMBER_COUNT);
	uint16 membersOffset = shift + ((_version >= kVersionV1_2_3_1) ? TG_HOST_V1_2_4_SPRITE_DATA_MEMBERS : TG_HOST_V1_2_SPRITE_DATA_MEMBERS);

	if (_version >= kVersionV2_0_2)
		membersOffset = TG_HOST_V2_0_2_SPRITE_DATA_MEMBERS;
	else if (_version >= kVersionV1_2_12)
		membersOffset = TG_HOST_V1_2_12_SPRITE_DATA_MEMBERS;

	uint16 originalCountOffset = shift + TG_HOST_V1_2_4_SPRITE_DATA_ORIGINAL_COUNT;

	if (is32Bit()) {
		memberCountOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBER_COUNT;
		membersOffset = TG_HOST_V2_0_6_SPRITE_DATA_MEMBERS;
		originalCountOffset = TG_HOST_V2_0_6_SPRITE_DATA_ORIGINAL_COUNT;
	}

	uint32 entrySize = is32Bit() ? 4 : 2;
	int32 capacity;

	if (_version >= kVersionV1_2_3_1)
		capacity = readResourceField(data + originalCountOffset);
	else
		capacity = (uint16)((resourceLib()->resGetSize(_file, index) - TG_HOST_V1_2_SPRITE_DATA_MEMBER_BASE) >> 1);

	int32 count = readResourceField(data + memberCountOffset);

	if ((uint32)count > (uint32)capacity) {
		for (int32 i = capacity; (uint32)i < (uint32)count; i++)
			decrementResourceRefCountAndMaybeDestroy(readResourceField(data + membersOffset + entrySize * i));

		writeResourceField(data + memberCountOffset, capacity);
	}
}

bool TopgunEngine_v1_2::o_transferSprite(const byte *record) {
	int32 sourceId = readResourceField(record + 2);
	int32 destinationId = readResourceField(record + 2 + scriptFieldSize());
	int32 dataId = readResourceField(record + 2 + 2 * scriptFieldSize());
	int32 script = readResourceField(record + 2 + 3 * scriptFieldSize());
	bool freeSource = (record[0x0A] != 0);
	bool flag = (record[0x0B] != 0);

	if (_version >= kVersionV2_0) {
		script = 0;
		freeSource = (record[2 + 3 * scriptFieldSize()] != 0);
		flag = false;
	}

	if (_version >= kVersionV1_2_1) {
		uint16 spriteType = kResV1_2_1Sprite;
		if (_version >= kVersionV2_0_1)
			spriteType = kResV2_0_1Sprite;
		else if (_version >= kVersionV1_2_12)
			spriteType = kResV1_2_12Sprite;
		else if (_version >= kVersionV1_2_6)
			spriteType = kResV1_2_6Sprite;
		else if (_version >= kVersionV1_2_3_1)
			spriteType = kResV1_2_4Sprite;
		else if (_version >= kVersionV1_2_3)
			spriteType = kResV1_2_3Sprite;

		if (!validateResourceType(sourceId, spriteType))
			return false;

		if (!validateResourceType(destinationId, spriteType))
			return false;
	}

	int32 sourceIndex = operandValue(sourceId);
	if (!isRecordIndexValid(sourceIndex, "o_transferSprite"))
		return true;

	if (_records[sourceIndex].handle == 0)
		return true;

	bool transferred = true;

	if (_version < kVersionV1_2_1 || operandValue(destinationId) != sourceIndex) {
		transferred = transferSpriteContents(sourceId, destinationId, freeSource);

		if (freeSource && _records[sourceIndex].handle != 0) {
			uint16 sourceType = kResV1_2Sprite;
			if (_version >= kVersionV2_0_1)
				sourceType = kResV2_0_1Sprite;
			else if (_version >= kVersionV1_2_12)
				sourceType = kResV1_2_12Sprite;
			else if (_version >= kVersionV1_2_6)
				sourceType = kResV1_2_6Sprite;
			else if (_version >= kVersionV1_2_3_1)
				sourceType = kResV1_2_4Sprite;
			else if (_version >= kVersionV1_2_3)
				sourceType = kResV1_2_3Sprite;

			if (_version >= kVersionV2_0_6 && (uint32)sourceId >= (uint32)static_cast<TopgunEngine_v1_2_4 *>(this)->_numFileResources)
				static_cast<TopgunEngine_v1_2_4 *>(this)->builtinDeleteResource(sourceId);
			else
				destroyResourceObjectByType(sourceId, sourceType);
		}
	}

	if (!transferred)
		return false;

	if (!o_setSpriteQueue(destinationId, dataId, flag))
		return false;

	if (script != 0 && !runScriptResource(script))
		return false;

	return true;
}

} // End of namespace Topgun
