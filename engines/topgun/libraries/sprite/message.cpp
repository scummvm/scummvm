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

#include "topgun/libraries/sprite/sprite_v1_2_4.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v1_2_4.h"

namespace Topgun {

bool SpriteLibrary_v1_2::spriteSendMessage(uint16 sprite, uint16 count, const int32 *words) {
	if (!words) {
		warning("SpriteLibrary_v1_2::spriteSendMessage(): the message has no words");
		return false;
	}

	spriteEmptyQueue(sprite);

	const int32 *params = words + 1;
	bool result = true;

	switch (words[0]) {
	case kSprV1_2OpPlayRange:
		result = buildPlayRangeMessage(1, params, sprite);
		break;

	case kSprV1_2OpCompositeBackground:
		compositeSpriteIntoBackground(sprite);
		break;

	case kSprV1_2OpQuadPath:
		result = buildQuadPathMessage(1, params, sprite);
		break;

	case kSprV1_2OpHide:
		spriteHide(sprite, true);
		break;

	case kSprV1_2OpLinearMove:
		result = buildLinearMoveMessage(1, params, sprite);
		break;

	case kSprV1_2OpSetPosition:
		updateSpritePosition(sprite, _engine->wrapCoordinate(params[0]), _engine->wrapCoordinate(params[1]), params[2]);
		break;

	case kSprV1_2OpTimingMode: {
		SpriteObject_v1_2 *object = findSprite(sprite, "spriteSendMessage");
		if (!object)
			return false;

		object->timingMode = (byte)params[0];
		object->moveDue = 0;
		object->frameDue = 0;
		break;
	}

	case kSprV1_2OpFrameInterval:
		spriteSetMotion(sprite, params[0]);
		break;

	case kSprV1_2OpMoveInterval:
		spriteSetSpeed(sprite, params[0]);
		break;

	default:
		result = false;
		break;
	}

	return result;
}

bool SpriteLibrary_v1_2_4::spritePostMessage(uint16 sprite, uint16 count, const int32 *words) {
	return dispatchSpriteMessage(0, count, words, sprite);
}

bool SpriteLibrary_v1_2_4::spriteSendMessage(uint16 sprite, uint16 count, const int32 *words) {
	return dispatchSpriteMessage(1, count, words, sprite);
}

bool SpriteLibrary_v1_2_4::dispatchSpriteMessage(uint16 mode, uint16 count, const int32 *words, uint16 sprite) {
	if (!words) {
		warning("SpriteLibrary_v1_2_4::dispatchSpriteMessage(): the message has no words");
		return false;
	}

	const int32 *params = words + 1;
	int32 message = words[0];

	if (_engine->_version >= kVersionV2_0_6 && message == kSprV2_0_6MsgSwapOrder)
		return buildSwapOrderMessage(mode, params, sprite);

	if (_engine->_version >= kVersionV1_2_12) {
		if (message == kSprV1_2_12MsgMarkLoopStart)
			return markQueueLoopStart(mode, sprite);

		if (message == kSprV1_2_12MsgLoopJump)
			return buildQueueLoopJumpMessage(mode, count, params, sprite);
	}

	if (_engine->_version >= kVersionV1_2_7) {
		if (message == kSprV1_2_7MsgDelayedMove)
			return buildDelayedMoveMessage(mode, count, params, sprite);

		if (message == kSprV1_2_7MsgSetActive)
			return buildSetActiveMessage(mode, params, sprite);

		if (message >= kSprV1_2_7MsgFrameInterval && message <= kSprV1_2_7MsgShowFrame)
			message--;
		else if (message == kSprV1_2_7MsgHostEvent)
			message = kSprV1_2_4MsgHostEvent;
		else if (message > kSprV1_2_7MsgSetActive)
			return false;
	}

	switch (message) {
	case kSprV1_2_4MsgPlayRange:
		return buildPlayRangeMessage(mode, params, sprite);

	case kSprV1_2_4MsgMultiCel:
		if (_engine->_version == kVersionV1_2_3_1)
			return false;

		return buildMultiCelMessage(mode, count, params, sprite);

	case kSprV1_2_4MsgComposite:
		return buildCompositeMessage(mode, sprite);

	case kSprV1_2_4MsgQuadPath:
		return buildQuadPathMessage(mode, params, sprite);

	case kSprV1_2_4MsgFlip:
		return buildFlipMessage(mode, params, sprite);

	case kSprV1_2_4MsgHide:
		if (_engine->_version >= kVersionV2_0_6) {
			buildHideMessage(mode, sprite);
			return true;
		}

		return buildHideMessage(mode, sprite);

	case kSprV1_2_4MsgLinearMove:
		return buildLinearMoveMessage(mode, params, sprite);

	case kSprV1_2_4MsgWait:
		return buildWaitMessage(mode, params, sprite);

	case kSprV1_2_4MsgSetPosition:
		return buildSetPositionMessage(mode, count, params, sprite);

	case kSprV1_2_4MsgTimingMode:
		return buildTimingModeMessage(mode, params, sprite);

	case kSprV1_2_4MsgFrameInterval:
		return buildFrameIntervalMessage(mode, params, sprite);

	case kSprV1_2_4MsgSetRange:
		return buildSetRangeMessage(mode, params, sprite);

	case kSprV1_2_4MsgMoveInterval:
		return buildMoveIntervalMessage(mode, count, params, sprite);

	case kSprV1_2_4MsgShowFrame:
		return buildShowFrameMessage(mode, count, params, sprite);

	case kSprV1_2_4MsgHostEvent:
		return buildHostEventMessage(mode, count, params, sprite);

	default:
		return false;
	}
}

byte *SpriteLibrary_v1_2::allocQueueRecord(uint16 explicitSize, uint16 opcode, uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "allocQueueRecord");
	if (!object)
		return nullptr;

	if (object->queueStart)
		return growQueueForRecord(explicitSize, opcode, sprite);

	uint16 size = _queueCommandSizeTable[opcode];
	if (explicitSize != 0)
		size = explicitSize;

	uint16 slack = TG_SPR_V1_2_QUEUE_BLOCK_SLACK;
	uint32 rounding = TG_SPR_V1_2_QUEUE_BLOCK_ROUNDING;
	if (_engine->_version >= kVersionV2_0_6) {
		slack = TG_SPR_V2_0_6_QUEUE_BLOCK_SLACK;
		rounding = TG_SPR_V2_0_6_QUEUE_BLOCK_ROUNDING;
	} else if (_engine->_version >= kVersionV2_0_1) {
		slack = TG_SPR_V2_0_1_QUEUE_BLOCK_SLACK;
		rounding = TG_SPR_V2_0_1_QUEUE_BLOCK_ROUNDING;
	} else if (_engine->_version >= kVersionV2_0) {
		slack = TG_SPR_V2_0_QUEUE_BLOCK_SLACK;
		rounding = TG_SPR_V2_0_QUEUE_BLOCK_ROUNDING;
	} else if (_engine->_version >= kVersionV1_2_12) {
		slack = TG_SPR_V1_2_12_QUEUE_BLOCK_SLACK;
		rounding = TG_SPR_V1_2_12_QUEUE_BLOCK_ROUNDING;
	}

	uint32 capacity = _engine->wrapSize(size + slack) & rounding;

	// Below kVersionV1_2_12 the original leaves the bytes of a new block uninitialized
	byte *block = engine()->utilsLibrary()->tgMalloc(capacity, 1);
	if (!block)
		return nullptr;

	object->queueStart = block;
	object->queueCurrent = (_engine->_version >= kVersionV1_2_3_1) ? nullptr : block;
	object->queueEnd = block + size;
	object->queueCapacityStart = block;
	object->queueCapacity = capacity;

	WRITE_LE_UINT16(block, opcode);
	return block;
}

byte *SpriteLibrary_v1_2::growQueueForRecord(uint16 explicitSize, uint16 opcode, uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "growQueueForRecord");
	if (!object)
		return nullptr;

	uint16 size = _queueCommandSizeTable[opcode];
	if (explicitSize != 0)
		size = explicitSize;

	uint32 used = (uint32)(object->queueEnd - object->queueStart);
	uint32 needed = used + size;
	uint32 capacity = used;
	if (object->queueCapacityStart == object->queueStart)
		capacity = object->queueCapacity;

	if (needed > capacity) {
		uint16 slack = TG_SPR_V1_2_QUEUE_BLOCK_SLACK;
		uint32 rounding = TG_SPR_V1_2_QUEUE_BLOCK_ROUNDING;
		if (_engine->_version >= kVersionV2_0_6) {
			slack = TG_SPR_V2_0_6_QUEUE_BLOCK_SLACK;
			rounding = TG_SPR_V2_0_6_QUEUE_BLOCK_ROUNDING;
		} else if (_engine->_version >= kVersionV2_0_1) {
			slack = TG_SPR_V2_0_1_QUEUE_BLOCK_SLACK;
			rounding = TG_SPR_V2_0_1_QUEUE_BLOCK_ROUNDING;
		} else if (_engine->_version >= kVersionV2_0) {
			slack = TG_SPR_V2_0_QUEUE_BLOCK_SLACK;
			rounding = TG_SPR_V2_0_QUEUE_BLOCK_ROUNDING;
		} else if (_engine->_version >= kVersionV1_2_12) {
			slack = TG_SPR_V1_2_12_QUEUE_BLOCK_SLACK;
			rounding = TG_SPR_V1_2_12_QUEUE_BLOCK_ROUNDING;
		}

		uint32 newCapacity = _engine->wrapSize(needed + slack) & rounding;

		int32 currentOffset = -1;
		if (object->queueCurrent)
			currentOffset = (int32)(object->queueCurrent - object->queueStart);

		byte *block = engine()->utilsLibrary()->tgRealloc(object->queueStart, newCapacity, 1);
		if (!block)
			return nullptr;

		if (currentOffset >= 0)
			object->queueCurrent = block + currentOffset;

		object->queueStart = block;
		object->queueEnd = block + used;
		object->queueCapacityStart = block;
		object->queueCapacity = newCapacity;
	}

	byte *record = object->queueEnd;
	WRITE_LE_UINT16(record, opcode);
	object->queueEnd = object->queueStart + needed;
	return record;
}

void SpriteLibrary_v1_2::resetQueueForImmediate(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "resetQueueForImmediate");
	if (!object)
		return;

	object->queueEnd = object->queueStart;
	object->queueCurrent = object->queueStart;
	object->advancePending = false;
	object->loopsDisabled = false;
}

void SpriteLibrary_v1_2::runImmediateRecord(byte *record, uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "runImmediateRecord");
	if (!object)
		return;

	object->queueCurrent = record;
	if (processSpriteAnimationStep(sprite))
		spriteEmptyQueue(sprite);
}

bool SpriteLibrary_v1_2::buildPlayRangeMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0 && _engine->_version >= kVersionV1_2_3_1)
		resetQueueForImmediate(sprite);

	byte *record = allocQueueRecord(0, kSprV1_2OpPlayRange, sprite);
	if (!record)
		return false;

	uint16 lastOffset = 4;
	uint16 remainingOffset = 6;
	uint16 intervalOffset = 8;
	if (_engine->is32Bit()) {
		lastOffset = 6;
		remainingOffset = 0x0A;
		intervalOffset = 0x0E;
	}

	writeQueueField(record + 2, params[0]);
	writeQueueField(record + lastOffset, params[1]);
	writeQueueField(record + intervalOffset, params[2]);

	if (mode != 0) {
		int32 remaining = spriteObjectSetCelRange(sprite, readQueueField(record + 2), readQueueField(record + 2), readQueueField(record + lastOffset));
		writeQueueField(record + remainingOffset, remaining);
		runImmediateRecord(record, sprite);
	} else {
		addQueueField(record + 2, -_literalBias);
		addQueueField(record + lastOffset, -_literalBias);
		if (_engine->_version >= kVersionV1_2_4)
			addQueueField(record + intervalOffset, -_literalBias);

		SpriteObject_v1_2 *object = findSprite(sprite, "buildPlayRangeMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildMultiCelMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite) {
	uint16 paramCount = (uint16)(count - 2);
	uint16 maxParamCount = (_engine->_version >= kVersionV1_2_7_1) ? 11 : 5;
	if (_engine->_version >= kVersionV2_0)
		maxParamCount = 9;

	if (_engine->_version == kVersionV1_2_3_2) {
		if (count < 2)
			return false;
	} else if (paramCount < 3 || paramCount > maxParamCount) {
		return false;
	}

	if (mode != 0)
		resetQueueForImmediate(sprite);

	uint16 explicitSize = 0;
	uint16 celsOffset = 2;
	if (_engine->_version >= kVersionV1_2_7_1) {
		explicitSize = (uint16)((paramCount + 3) * 2);
		celsOffset = 8;
	}

	if (_engine->_version >= kVersionV2_0_2) {
		explicitSize = (uint16)((paramCount + 4) * 2);
		celsOffset = 0x0A;
	}

	if (_engine->is32Bit()) {
		explicitSize = (uint16)(0x0E + 4 * (paramCount - 1));
		celsOffset = 0x0E;
	}

	byte *record = allocQueueRecord(explicitSize, kSprV1_2_4OpMultiCel, sprite);
	if (!record)
		return false;

	uint16 frames = (uint16)(paramCount - 1);

	// Bug in the original: this count reads past the end of the parameters
	if (_engine->_version == kVersionV1_2_3_2) {
		frames = (uint16)(count - 1);
		if (frames > TG_SPR_V1_2_3_2_MAX_MULTI_CEL_FRAMES) {
			warning("SpriteLibrary_v1_2_4::buildMultiCelMessage(): %d cels do not fit in the record", frames);
			frames = TG_SPR_V1_2_3_2_MAX_MULTI_CEL_FRAMES;
		}
	}

	for (uint16 i = 0; i < frames; i++) {
		int32 cel = params[i];
		if (_engine->_version != kVersionV1_2_3_2)
			cel = _engine->wrapSize(cel - _literalBias);

		writeQueueField(record + celsOffset + queueFieldSize() * i, cel);
	}

	if (_engine->is32Bit()) {
		writeQueueField(record + 2, params[frames]);
		writeQueueField(record + 6, frames);
		record[0x0A] = 0;
	} else if (_engine->_version >= kVersionV2_0) {
		WRITE_LE_UINT16(record + 2, params[frames]);
		WRITE_LE_UINT16(record + 4, frames);
		if (_engine->_version >= kVersionV2_0_2)
			record[6] = 0;
		else
			record[6] &= 0xFE;
	} else if (_engine->_version >= kVersionV1_2_7_1) {
		WRITE_LE_UINT16(record + 2, (uint16)(params[frames] - _literalBias));
		WRITE_LE_UINT16(record + 6, frames);
		WRITE_LE_UINT16(record + 4, 0);
	} else if (_engine->_version >= kVersionV1_2_6) {
		WRITE_LE_UINT16(record + 0x0A, (uint16)(params[frames] - _literalBias));
		WRITE_LE_UINT16(record + 0x0E, frames);
		WRITE_LE_UINT16(record + 0x0C, 0);
	} else {
		WRITE_LE_UINT16(record + 0x0A, params[frames]);
		record[0x0D] = (byte)frames;
		record[0x0C] = 0;
	}

	if (mode != 0) {
		runImmediateRecord(record, sprite);
	} else {
		if (_engine->_version >= kVersionV1_2_4 && _engine->_version < kVersionV1_2_6)
			WRITE_LE_UINT16(record + 0x0A, (uint16)(READ_LE_UINT16(record + 0x0A) - _literalBias));

		SpriteObject_v1_2 *object = findSprite(sprite, "buildMultiCelMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::markQueueLoopStart(uint16 mode, uint16 sprite) {
	if (mode != 0)
		return true;

	SpriteObject_v1_2 *object = findSprite(sprite, "markQueueLoopStart");
	if (!object)
		return false;

	object->queueLoopStart = _engine->wrapSize((int32)(object->queueEnd - object->queueStart));
	return true;
}

bool SpriteLibrary_v1_2_4::buildQueueLoopJumpMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite) {
	if (mode != 0)
		return true;

	byte *record = allocQueueRecord(0, kSprV1_2OpLoop, sprite);
	if (!record)
		return false;

	if (count != 0)
		writeQueueField(record + 2, params[0]);
	else
		writeQueueField(record + 2, 0);

	writeQueueField(record + (_engine->is32Bit() ? 6 : 4), readQueueField(record + 2));

	SpriteObject_v1_2 *object = findSprite(sprite, "buildQueueLoopJumpMessage");
	if (!object)
		return false;

	writeQueueField(record + (_engine->is32Bit() ? 0x0A : 6), object->queueLoopStart);

	if (!object->queueCurrent)
		processSpriteQueueCommand(sprite);

	return true;
}

bool SpriteLibrary_v1_2_4::buildCompositeMessage(uint16 mode, uint16 sprite) {
	if (mode != 0) {
		compositeSpriteIntoBackground(sprite, 0);
		return true;
	}

	byte *record = allocQueueRecord(0, kSprV1_2_4OpCompositeBackground, sprite);
	if (!record)
		return false;

	if (_engine->_version >= kVersionV1_2_6) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildCompositeMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2::buildQuadPathMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0 && _engine->_version >= kVersionV1_2_3_1)
		resetQueueForImmediate(sprite);

	byte *record = allocQueueRecord(0, kSprV1_2OpQuadPath, sprite);
	if (!record)
		return false;

	SpriteObject_v1_2 *object = findSprite(sprite, "buildQuadPathMessage");
	if (!object)
		return false;

	uint16 size = queueFieldSize();

	if (mode != 0) {
		uint16 shift = (_engine->_version >= kVersionV1_2_3_1) ? 1 : 0;
		if (_engine->_version >= kVersionV2_0_2)
			shift = 5;

		uint16 startOffset = 0x0D + shift;
		uint16 pointsOffset = 0x11 + shift;
		uint16 stepOffset = 0x19 + shift;
		uint16 stepsOffset = 0x1B + shift;
		if (_engine->is32Bit()) {
			startOffset = 0x1C;
			pointsOffset = 0x24;
			stepOffset = 0x34;
			stepsOffset = 0x38;
		}

		writeQueueField(record + startOffset, object->x);
		writeQueueField(record + startOffset + size, object->y);
		writeQueueField(record + pointsOffset, params[0]);
		writeQueueField(record + pointsOffset + size, params[1]);
		writeQueueField(record + pointsOffset + 2 * size, params[2]);
		writeQueueField(record + pointsOffset + 3 * size, params[3]);
		writeQueueField(record + stepsOffset, params[4]);

		if (params[5] != 0) {
			addQueueField(record + pointsOffset, object->x);
			addQueueField(record + pointsOffset + size, object->y);
			addQueueField(record + pointsOffset + 2 * size, object->x);
			addQueueField(record + pointsOffset + 3 * size, object->y);
		}

		writeQueueField(record + stepOffset, 0);
		runImmediateRecord(record, sprite);
	} else {
		uint16 inputOffset = (_engine->_version >= kVersionV2_0_2) ? 0x0A : 6;
		if (_engine->is32Bit())
			inputOffset = 0x0C;

		writeQueueField(record + inputOffset, params[0] - _literalBias);
		writeQueueField(record + inputOffset + size, params[1] - _literalBias);
		writeQueueField(record + inputOffset + 2 * size, params[2] - _literalBias);
		writeQueueField(record + inputOffset + 3 * size, params[3] - _literalBias);
		writeQueueField(record + 2, params[4] - _literalBias);
		if (_engine->_version >= kVersionV1_2_6 && _engine->_version < kVersionV2_0)
			WRITE_LE_UINT16(record + 4, (params[5] != 0) ? 1 : 0);
		else
			record[_engine->is32Bit() ? 6 : 4] = (params[5] != 0) ? 1 : 0;

		if (!object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildFlipMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0 && _engine->_version >= kVersionV1_2_4) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildFlipMessage");
		if (!object)
			return false;

		uint16 previous = flipFlags(object);
		bool mirrorX = (params[0] != 0);
		bool flipY = (params[1] != 0);
		uint16 current = (uint16)((mirrorX ? 1 : 0) | (flipY ? 0x100 : 0));

		if (_engine->_version >= kVersionV1_2_7 && !object->active) {
			object->shadowMirrorX = mirrorX;
			object->shadowFlipY = flipY;
		} else {
			object->mirrorX = mirrorX;
			object->flipY = flipY;
		}

		if (current != previous) {
			if (object->partCount != 0)
				recomputeCelBoxArray(sprite);

			renderSpriteToSurface(sprite);
		}

		return true;
	}

	if (mode != 0)
		resetQueueForImmediate(sprite);

	byte *record = allocQueueRecord(0, kSprV1_2_4OpFlip, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, ((params[0] != 0) ? 1 : 0) - _literalBias);
	writeQueueField(record + 2 + queueFieldSize(), ((params[1] != 0) ? 1 : 0) - _literalBias);
	if (_engine->is32Bit()) {
		WRITE_LE_UINT32(record + 0x12, 0);
		WRITE_LE_UINT32(record + 0x0E, 0);
	} else if (_engine->_version >= kVersionV2_0_2) {
		WRITE_LE_UINT16(record + 0x0C, 0);
		WRITE_LE_UINT16(record + 0x0A, 0);
	} else if (_engine->_version >= kVersionV2_0) {
		WRITE_LE_UINT16(record + 0x0A, 0);
		WRITE_LE_UINT16(record + 8, 0);
	} else {
		WRITE_LE_UINT16(record + 8, (uint16)(0 - _literalBias));
		WRITE_LE_UINT16(record + 6, (uint16)(0 - _literalBias));
	}

	if (mode != 0) {
		runImmediateRecord(record, sprite);
	} else if (_engine->_version < kVersionV1_2_4 || _engine->_version >= kVersionV1_2_6) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildFlipMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildHideMessage(uint16 mode, uint16 sprite) {
	if (mode != 0) {
		spriteHide(sprite, true);
		return true;
	}

	byte *record = allocQueueRecord(0, kSprV1_2_4OpHide, sprite);
	if (!record)
		return false;

	if (_engine->_version >= kVersionV1_2_6) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildHideMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2::buildLinearMoveMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0 && _engine->_version >= kVersionV1_2_3_1)
		resetQueueForImmediate(sprite);

	byte *record = allocQueueRecord(0, kSprV1_2OpLinearMove, sprite);
	if (!record)
		return false;

	SpriteObject_v1_2 *object = findSprite(sprite, "buildLinearMoveMessage");
	if (!object)
		return false;

	uint16 shift = (_engine->_version >= kVersionV1_2_6 && _engine->_version < kVersionV2_0) ? 2 : 0;
	if (_engine->_version >= kVersionV2_0_2)
		shift = 4;

	uint16 size = queueFieldSize();

	if (mode != 0) {
		uint16 startOffset = 0x0A + shift;
		uint16 endOffset = 0x0E + shift;
		uint16 stepOffset = 0x12 + shift;
		uint16 totalOffset = 0x14 + shift;
		if (_engine->is32Bit()) {
			startOffset = 0x14;
			endOffset = 0x1C;
			stepOffset = 0x24;
			totalOffset = 0x28;
		}

		writeQueueField(record + startOffset, object->x);
		writeQueueField(record + startOffset + size, object->y);
		writeQueueField(record + endOffset, params[0]);
		writeQueueField(record + endOffset + size, params[1]);
		writeQueueField(record + totalOffset, params[2]);

		if (params[4] != 0) {
			addQueueField(record + endOffset, object->x);
			addQueueField(record + endOffset + size, object->y);
		}

		if (params[3] != 0)
			computeInterpolatedMoveSteps(record);

		writeQueueField(record + stepOffset, 0);
		runImmediateRecord(record, sprite);
	} else {
		uint16 inputOffset = _engine->is32Bit() ? 0x0C : 6 + shift;

		writeQueueField(record + inputOffset, params[0] - _literalBias);
		writeQueueField(record + inputOffset + size, params[1] - _literalBias);
		writeQueueField(record + 2, params[2] - _literalBias);

		if (_engine->is32Bit()) {
			record[7] = (params[3] != 0) ? 1 : 0;
			record[6] = (params[4] != 0) ? 1 : 0;
		} else if (_engine->_version >= kVersionV2_0_2) {
			record[5] = (params[3] != 0) ? 1 : 0;
			record[4] = (params[4] != 0) ? 1 : 0;
		} else if (_engine->_version >= kVersionV2_0) {
			record[5] = (byte)((record[5] & 0xFE) | ((params[3] != 0) ? 1 : 0));
			record[4] = (params[4] != 0) ? 1 : 0;
		} else if (_engine->_version >= kVersionV1_2_6) {
			WRITE_LE_UINT16(record + 4, (params[3] != 0) ? 1 : 0);
			WRITE_LE_UINT16(record + 6, (params[4] != 0) ? 1 : 0);
		} else {
			record[4] = (params[3] != 0) ? 1 : 0;
			record[5] = (params[4] != 0) ? 1 : 0;
		}

		if (!object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildHostEventMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite) {
	if (_engine->_version < kVersionV1_2_3_3) {
		uint16 maxCount = TG_SPR_V1_2_3_2_MAX_HOST_EVENT_COUNT;
		if (_engine->_version == kVersionV1_2_3_1)
			maxCount = TG_SPR_V1_2_3_1_MAX_HOST_EVENT_COUNT;

		if (count == 0 || count > maxCount)
			return false;
	} else if (count < 3 || count > 9) {
		return false;
	}

	if (mode != 0)
		resetQueueForImmediate(sprite);

	uint16 opcode = kSprV1_2_4OpHostEventFixed;
	if (_engine->_version >= kVersionV1_2_7)
		opcode = kSprV1_2_7OpHostEventFixed;

	byte *record = allocQueueRecord(0, opcode, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, params[0] - _literalBias);

	uint16 extraWords = (uint16)(count - 3);
	// Bug in the original: this count reads past the end of the parameters
	if (_engine->_version < kVersionV1_2_3_3)
		extraWords = count;

	uint16 maxExtraWords = (_engine->_version >= kVersionV1_2_6) ? TG_SPR_V1_2_6_MAX_HOST_EVENT_WORDS : TG_SPR_V1_2_3_1_MAX_HOST_EVENT_WORDS;
	uint16 copiedWords = extraWords;
	if (copiedWords > maxExtraWords) {
		warning("SpriteLibrary_v1_2_4::buildHostEventMessage(): %d extra words do not fit in the record", copiedWords);
		copiedWords = maxExtraWords;
	}

	uint16 wordsOffset = _engine->is32Bit() ? 0x0A : 6;
	uint16 countOffset = _engine->is32Bit() ? 6 : 4;

	for (uint16 i = 0; i < copiedWords; i++)
		writeQueueField(record + wordsOffset + queueFieldSize() * i, params[1 + i] - _literalBias);

	if (_engine->_version < kVersionV1_2_3_3) {
		WRITE_LE_UINT16(record + countOffset, extraWords);
		return true;
	}

	writeQueueField(record + countOffset, copiedWords);

	SpriteObject_v1_2 *object = findSprite(sprite, "buildHostEventMessage");
	if (object && !object->queueCurrent)
		processSpriteQueueCommand(sprite);

	return true;
}

bool SpriteLibrary_v1_2_4::buildWaitMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0)
		return true;

	byte *record = allocQueueRecord(0, kSprV1_2_4OpWait, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, params[0] - _literalBias);
	if (_engine->is32Bit())
		record[6] = 0;
	else if (_engine->_version >= kVersionV2_0)
		record[4] = 0;
	else
		WRITE_LE_UINT16(record + 4, 0);

	SpriteObject_v1_2 *object = findSprite(sprite, "buildWaitMessage");
	if (object && !object->queueCurrent)
		processSpriteQueueCommand(sprite);

	return true;
}

bool SpriteLibrary_v1_2_4::buildDelayedMoveMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite) {
	if (count != 5)
		return false;

	if (mode != 0)
		resetQueueForImmediate(sprite);

	byte *record = allocQueueRecord(0, kSprV1_2_4OpDelayedMove, sprite);
	if (!record)
		return false;

	uint16 xOffset = (_engine->_version >= kVersionV2_0_2) ? 6 : 4;
	uint16 yOffset = xOffset + queueFieldSize();

	if (mode != 0) {
		writeQueueField(record + xOffset, params[0]);
		writeQueueField(record + yOffset, params[1]);
		if (_engine->_version >= kVersionV2_0)
			record[2] = (params[2] != 0) ? 1 : 0;
		else
			WRITE_LE_UINT16(record + 2, (params[2] != 0) ? 1 : 0);

		runImmediateRecord(record, sprite);
	} else {
		writeQueueField(record + xOffset, params[0] - _literalBias);
		writeQueueField(record + yOffset, params[1] - _literalBias);
		if (_engine->_version >= kVersionV2_0)
			record[2] = (params[2] != 0) ? 1 : 0;
		else
			WRITE_LE_UINT16(record + 2, (params[2] != 0) ? 1 : 0);

		SpriteObject_v1_2 *object = findSprite(sprite, "buildDelayedMoveMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildSetActiveMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0) {
		setSpriteActive(sprite, params[0], true);
		return true;
	}

	byte *record = allocQueueRecord(0, kSprV1_2_7OpSetActive, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, (params[0] != 0) ? 1 : 0);

	SpriteObject_v1_2 *object = findSprite(sprite, "buildSetActiveMessage");
	if (object && !object->queueCurrent)
		processSpriteQueueCommand(sprite);

	return true;
}

bool SpriteLibrary_v1_2_4::buildSetPositionMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite) {
	uint16 paramCount = (uint16)(count - 2);
	if (_engine->_version >= kVersionV1_2_4 && paramCount < 2)
		return false;

	int32 x = _engine->wrapCoordinate(params[0]);
	int32 y = _engine->wrapCoordinate(params[1]);
	int32 relativeWord = (_engine->_version < kVersionV1_2_4 || paramCount > 2) ? params[2] : 0;
	if (_engine->is32Bit())
		relativeWord = (relativeWord != 0) ? 1 : 0;

	uint16 relative = relativeWord;

	if (mode != 0) {
		updateSpritePosition(sprite, x, y, relative, true);
		return true;
	}

	byte *record = allocQueueRecord(0, kSprV1_2_4OpSetPosition, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, params[0] - _literalBias);
	writeQueueField(record + 2 + queueFieldSize(), params[1] - _literalBias);
	if (_engine->_version >= kVersionV1_2_6) {
		if (_engine->is32Bit())
			record[0x0A] = (relative != 0) ? 1 : 0;
		else if (_engine->_version >= kVersionV2_0)
			record[6] = (relative != 0) ? 1 : 0;
		else
			WRITE_LE_UINT16(record + 6, (relative != 0) ? 1 : 0);

		SpriteObject_v1_2 *object = findSprite(sprite, "buildSetPositionMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	} else {
		record[6] = (relative != 0) ? 1 : 0;
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildTimingModeMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildTimingModeMessage");
		if (!object)
			return false;

		object->timingMode = (params[0] != 0) ? 1 : 0;
		object->moveDue = 0;
		object->frameDue = 0;
		return true;
	}

	byte *record = allocQueueRecord(0, kSprV1_2_4OpTimingMode, sprite);
	if (!record)
		return false;

	if (_engine->_version >= kVersionV1_2_6) {
		writeQueueField(record + 2, (params[0] != 0) ? 1 : 0);

		SpriteObject_v1_2 *object = findSprite(sprite, "buildTimingModeMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	} else {
		record[2] = (params[0] != 0) ? 1 : 0;
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildSetRangeMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0) {
		spriteObjectSetCelRange(sprite, params[0], params[1], params[2]);
		return true;
	}

	uint16 opcode = kSprV1_2_4OpSetRange;
	if (_engine->_version >= kVersionV1_2_7)
		opcode = kSprV1_2_7OpSetRange;

	byte *record = allocQueueRecord(0, opcode, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, params[0] - _literalBias);
	writeQueueField(record + 2 + queueFieldSize(), params[1] - _literalBias);
	writeQueueField(record + 2 + 2 * queueFieldSize(), params[2] - _literalBias);

	if (_engine->_version >= kVersionV1_2_6) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildSetRangeMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildFrameIntervalMessage(uint16 mode, const int32 *params, uint16 sprite) {
	if (mode != 0) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildFrameIntervalMessage");
		if (!object)
			return false;

		uint32 interval = params[0];
		if (_engine->_version >= kVersionV1_2_6)
			interval = (uint32)_engine->wrapCoordinate(params[0]);

		if (object->queueStart) {
			object->frameDue -= object->frameInterval;
			object->frameInterval = interval;
			object->frameDue += object->frameInterval;
		} else {
			spriteSetMotion(sprite, interval);
		}

		return true;
	}

	uint16 opcode = kSprV1_2_4OpFrameInterval;
	if (_engine->_version >= kVersionV1_2_7)
		opcode = kSprV1_2_7OpFrameInterval;

	byte *record = allocQueueRecord(0, opcode, sprite);
	if (!record)
		return false;

	int32 value = params[0];
	if (_engine->_version >= kVersionV1_2_4)
		value -= _literalBias;

	writeQueueField(record + 2, value);

	if (_engine->_version >= kVersionV1_2_6) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildFrameIntervalMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildMoveIntervalMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite) {
	if (mode != 0) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildMoveIntervalMessage");
		if (!object)
			return false;

		uint32 interval = params[0];
		if (_engine->_version >= kVersionV1_2_6)
			interval = (uint32)_engine->wrapCoordinate(params[0]);

		if (object->queueStart) {
			object->moveDue -= object->moveInterval;
			object->moveInterval = interval;
			object->moveDue += object->moveInterval;
		} else {
			spriteSetSpeed(sprite, interval);
		}

		if (count > 1)
			buildFrameIntervalMessage(mode, params + 1, sprite);

		return true;
	}

	uint16 opcode = kSprV1_2_4OpMoveInterval;
	if (_engine->_version >= kVersionV1_2_7)
		opcode = kSprV1_2_7OpMoveInterval;

	byte *record = allocQueueRecord(0, opcode, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, params[0] - _literalBias);
	if (count > 1)
		writeQueueField(record + 2 + queueFieldSize(), params[1] - _literalBias);

	if (_engine->_version >= kVersionV1_2_6) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildMoveIntervalMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildShowFrameMessage(uint16 mode, uint16 count, const int32 *params, uint16 sprite) {
	int32 frame = (count != 0 || _engine->_version == kVersionV1_2_3_1) ? params[0] : _engine->wrapSize(-1);

	if (mode != 0) {
		spriteShow(sprite, frame, true);
		return true;
	}

	uint16 opcode = kSprV1_2_4OpShowFrame;
	if (_engine->_version >= kVersionV1_2_7)
		opcode = kSprV1_2_7OpShowFrame;

	byte *record = allocQueueRecord(0, opcode, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, frame);

	if (_engine->_version >= kVersionV1_2_6) {
		SpriteObject_v1_2 *object = findSprite(sprite, "buildShowFrameMessage");
		if (object && !object->queueCurrent)
			processSpriteQueueCommand(sprite);
	}

	return true;
}

bool SpriteLibrary_v1_2_4::buildSwapOrderMessage(uint16 mode, const int32 *params, uint16 sprite) {
	int32 id = params[0];
	int32 above = params[1];

	if (mode != 0) {
		uint16 other = 0;
		if (id != 0)
			other = findSpriteById(id);

		moveSpriteInOrder(sprite, other, above);
		return true;
	}

	byte *record = allocQueueRecord(0, kSprV2_0_6OpSwapOrder, sprite);
	if (!record)
		return false;

	writeQueueField(record + 2, id);
	writeQueueField(record + 6, above);

	SpriteObject_v1_2 *object = findSprite(sprite, "buildSwapOrderMessage");
	if (object && !object->queueCurrent)
		processSpriteQueueCommand(sprite);

	return true;
}

} // End of namespace Topgun
