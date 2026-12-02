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

void SpriteLibrary_v1_2::spriteAnimate() {
	_tickNesting++;

	uint16 aborted = 0;
	if (_serviceProcSet)
		callServiceProc();

	bool resetCursor = true;
	if (_tickCursor < (int)_spriteCount) {
		bool processing = true;
		while (processing) {
			if (aborted != 0) {
				resetCursor = false;
				break;
			}

			SpriteObject_v1_2 *object = lookupSprite(currentTickSprite());
			if (object && object->queueCurrent && object->scriptActive != 0 && !object->paused) {
				bool again = true;
				while (again && aborted == 0) {
					bool finished = processSpriteAnimationStep(currentTickSprite());
					if (aborted == 0)
						aborted = callDebugProc(currentTickSprite());

					if (finished)
						finished = processSpriteQueueCommand(currentTickSprite());

					if (_serviceProcSet)
						callServiceProc();

					again = finished && _engine->_version < kVersionV1_2_6;
				}
			}

			_tickCursor++;
			if (_tickCursor >= (int)_spriteCount)
				processing = false;
		}
	}

	if (resetCursor)
		_tickCursor = 0;

	_tickNesting--;
}

uint16 SpriteLibrary_v1_2::queueFieldSize() const {
	return _engine->is32Bit() ? 4 : 2;
}

int32 SpriteLibrary_v1_2::readQueueField(const byte *field) const {
	if (_engine->is32Bit())
		return (int32)READ_LE_UINT32(field);

	return READ_LE_UINT16(field);
}

void SpriteLibrary_v1_2::writeQueueField(byte *field, int32 value) const {
	if (_engine->is32Bit())
		WRITE_LE_UINT32(field, (uint32)value);
	else
		WRITE_LE_UINT16(field, (uint16)value);
}

void SpriteLibrary_v1_2::addQueueField(byte *field, int32 delta) const {
	writeQueueField(field, (int32)((uint32)readQueueField(field) + (uint32)delta));
}

bool SpriteLibrary_v1_2::processSpriteQueueCommand(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "processSpriteQueueCommand");
	if (!object)
		return false;

	object->queueCurrent = nextQueueRecordWithLoops(sprite);
	byte *command = object->queueCurrent;
	if (!command) {
		spriteEmptyQueue(sprite);
		return false;
	}

	switch (READ_LE_UINT16(command)) {
	case kSprV1_2OpPlayRange: {
		uint16 start = READ_LE_UINT16(command + 2);
		uint16 first = READ_LE_UINT16(command + 2);
		uint16 last = READ_LE_UINT16(command + 4);

		if (_engine->_version >= kVersionV1_2_3) {
			start = decodeOperand(start);
			first = decodeOperand(first);
			last = decodeOperand(last);
		}

		WRITE_LE_UINT16(command + 6, spriteObjectSetCelRange(sprite, start, first, last));
		break;
	}

	case kSprV1_2OpMultiCel:
		command[0xC] = 0;
		break;

	case kSprV1_2OpQuadPath:
		WRITE_LE_INT16(command + 0x0D, (int16)object->x);
		WRITE_LE_INT16(command + 0x0F, (int16)object->y);
		WRITE_LE_UINT16(command + 0x11, decodeOperand(READ_LE_UINT16(command + 5)));
		WRITE_LE_UINT16(command + 0x13, decodeOperand(READ_LE_UINT16(command + 7)));
		WRITE_LE_UINT16(command + 0x15, decodeOperand(READ_LE_UINT16(command + 9)));
		WRITE_LE_UINT16(command + 0x17, decodeOperand(READ_LE_UINT16(command + 0x0B)));

		if (command[4] != 0) {
			WRITE_LE_UINT16(command + 0x11, (uint16)(READ_LE_UINT16(command + 0x11) + object->x));
			WRITE_LE_UINT16(command + 0x13, (uint16)(READ_LE_UINT16(command + 0x13) + object->y));
			WRITE_LE_UINT16(command + 0x15, (uint16)(READ_LE_UINT16(command + 0x15) + object->x));
			WRITE_LE_UINT16(command + 0x17, (uint16)(READ_LE_UINT16(command + 0x17) + object->y));
		}

		WRITE_LE_UINT16(command + 0x19, 0);
		WRITE_LE_UINT16(command + 0x1B, decodeOperand(READ_LE_UINT16(command + 2)));
		break;

	case kSprV1_2OpLinearMove:
		WRITE_LE_INT16(command + 0x0A, (int16)object->x);
		WRITE_LE_INT16(command + 0x0C, (int16)object->y);
		WRITE_LE_UINT16(command + 0x0E, decodeOperand(READ_LE_UINT16(command + 6)));
		WRITE_LE_UINT16(command + 0x10, decodeOperand(READ_LE_UINT16(command + 8)));

		if (command[5] != 0) {
			WRITE_LE_UINT16(command + 0x0E, (uint16)(READ_LE_UINT16(command + 0x0E) + object->x));
			WRITE_LE_UINT16(command + 0x10, (uint16)(READ_LE_UINT16(command + 0x10) + object->y));
		}

		WRITE_LE_UINT16(command + 0x12, 0);
		if (_engine->_version >= kVersionV1_2_3 || command[4] == 0)
			WRITE_LE_UINT16(command + 0x14, decodeOperand(READ_LE_UINT16(command + 2)));

		if (command[4] != 0)
			computeInterpolatedMoveSteps(command);

		break;

	case kSprV1_2OpWait:
		command[4] = 0;
		break;

	case kSprV1_2OpTimingMode:
		object->timingMode = command[2];
		object->moveDue = 0;
		object->frameDue = 0;
		processSpriteQueueCommand(sprite);
		return object->queueCurrent;

	case kSprV1_2OpFrameInterval:
		spriteSetMotion(sprite, decodeOperand(READ_LE_UINT16(command + 2)));
		processSpriteQueueCommand(sprite);
		return object->queueCurrent;

	case kSprV1_2OpSetRange: {
		uint16 start = READ_LE_UINT16(command + 2);
		uint16 first = READ_LE_UINT16(command + 4);
		uint16 last = READ_LE_UINT16(command + 6);

		if (_engine->_version >= kVersionV1_2_3) {
			start = decodeOperand(start);
			first = decodeOperand(first);
			last = decodeOperand(last);
		}

		spriteObjectSetCelRange(sprite, start, first, last);
		processSpriteQueueCommand(sprite);
		return object->queueCurrent;
	}

	case kSprV1_2OpMoveInterval:
		spriteSetSpeed(sprite, decodeOperand(READ_LE_UINT16(command + 2)));
		if (READ_LE_UINT16(command + 4) != 0)
			spriteSetMotion(sprite, decodeOperand(READ_LE_UINT16(command + 4)));

		processSpriteQueueCommand(sprite);
		return object->queueCurrent;

	default:
		break;
	}

	return false;
}

bool SpriteLibrary_v1_2::processSpriteAnimationStep(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "processSpriteAnimationStep");
	if (!object)
		return true;

	byte *command = object->queueCurrent;
	if (!command) {
		warning("SpriteLibrary_v1_2::processSpriteAnimationStep(): the sprite has no current command");
		return true;
	}

	uint16 recordOpcode = READ_LE_UINT16(command);
	uint16 opcode = recordOpcode;
	bool finished = true;

	if (_engine->_version == kVersionV1_2_2) {
		if (opcode == kSprV1_2_2OpSetAnchor) {
			tickSetAnchorRecord(sprite, command);
			return true;
		}

		if (opcode > kSprV1_2_2OpSetAnchor)
			opcode--;
	}

	switch (opcode) {
	case kSprV1_2OpPlayRange:
		finished = tickPlayRangeRecord(sprite);
		break;

	case kSprV1_2OpMultiCel:
		finished = tickMultiCelRecord(sprite);
		break;

	case kSprV1_2OpCompositeBackground:
		compositeSpriteIntoBackground(sprite);
		break;

	case kSprV1_2OpQuadPath:
		finished = tickQuadPathRecord(sprite);
		break;

	case kSprV1_2OpFlip:
		tickFlipRecord(sprite);
		break;

	case kSprV1_2OpHide:
		spriteHide(sprite, true);
		break;

	case kSprV1_2OpLinearMove:
		finished = tickLinearMoveRecord(sprite);
		break;

	case kSprV1_2OpDelayedMove:
		finished = tickDelayedMoveRecord(sprite);
		break;

	case kSprV1_2OpWait:
		finished = tickWaitRecord(sprite);
		break;

	case kSprV1_2OpSetPosition:
		tickSetPositionRecord(sprite, command);
		break;

	case kSprV1_2OpShowFrame:
		spriteShow(sprite, READ_LE_UINT16(command + 2), true);
		break;

	case kSprV1_2OpHostEvent:
		if (!_inHostCallback)
			fireSpriteQueueCallbackMsg(sprite, _queueCommandSizeTable[recordOpcode]);

		finished = false;
		break;

	case kSprV1_2OpHostEventPayload:
		finished = fireSpriteQueueCallbackMsg(sprite, READ_LE_UINT16(command + 2));
		break;

	case kSprV1_2OpMovieFrame:
		finished = tickMovieFrameRecord(sprite);
		break;

	default:
		break;
	}

	return finished;
}

byte *SpriteLibrary_v1_2::nextQueueRecordWithLoops(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "nextQueueRecordWithLoops");
	if (!object)
		return nullptr;

	byte *record;
	if (!object->queueCurrent) {
		record = object->queueStart;
	} else {
		record = object->queueCurrent;
		uint16 opcode = READ_LE_UINT16(record);

		uint16 payloadOpcode = kSprV1_2OpHostEventPayload;
		uint16 lastOpcode = TG_SPR_V1_2_NUM_QUEUE_OPCODES - 1;
		if (_engine->_version >= kVersionV1_2_7) {
			payloadOpcode = kSprV1_2_7OpHostEventPayload;
			lastOpcode = TG_SPR_V1_2_7_LAST_QUEUE_OPCODE;
		} else if (_engine->_version >= kVersionV1_2_3_1) {
			lastOpcode = TG_SPR_V1_2_2_LAST_QUEUE_OPCODE;
		} else if (_engine->_version == kVersionV1_2_2) {
			payloadOpcode = kSprV1_2_2OpHostEventPayload;
			lastOpcode = TG_SPR_V1_2_2_LAST_QUEUE_OPCODE;
		}

		if (_engine->_version >= kVersionV2_0_4)
			lastOpcode = kSprV2_0_6OpSwapOrder;

		if (_engine->is32Bit() && (opcode == kSprV1_2OpMultiCel || opcode == payloadOpcode)) {
			uint32 size = READ_LE_UINT32(record + 2);
			if (opcode == kSprV1_2OpMultiCel)
				size = 0x2E - 4 * (8 - READ_LE_UINT32(record + 6));

			if (record >= object->queueEnd || size > (uint32)(object->queueEnd - record))
				record = object->queueEnd;
			else
				record += size;
		} else if (_engine->_version >= kVersionV1_2_7_1 && opcode == kSprV1_2OpMultiCel) {
			uint16 countOffset = (_engine->_version >= kVersionV2_0) ? 4 : 6;
			uint16 headerWords = (_engine->_version >= kVersionV2_0_2) ? 5 : 4;
			record += (READ_LE_UINT16(record + countOffset) + headerWords) * 2;
		} else if (opcode == payloadOpcode) {
			record += READ_LE_UINT16(record + 2);
		} else {
			if (opcode > lastOpcode) {
				warning("SpriteLibrary_v1_2::nextQueueRecordWithLoops(): queue opcode %d is out of range", opcode);
				return nullptr;
			}

			record += _queueCommandSizeTable[opcode];
		}
	}

	uint16 initialOffset = _engine->is32Bit() ? 6 : 4;
	uint16 targetOffset = _engine->is32Bit() ? 0x0A : 6;

	for (;;) {
		if (record >= object->queueEnd)
			return nullptr;

		for (;;) {
			if (READ_LE_UINT16(record) != kSprV1_2OpLoop)
				return record;

			if (!object->loopsDisabled && readQueueField(record + 2) != 1) {
				int32 remaining = readQueueField(record + 2);
				if (remaining != 0)
					addQueueField(record + 2, -1);

				uint32 target = readQueueField(record + targetOffset);
				if (target >= (uint32)(object->queueEnd - object->queueStart)) {
					warning("SpriteLibrary_v1_2::nextQueueRecordWithLoops(): loop target is beyond the end of the queue");
					return nullptr;
				}

				record = object->queueStart + target;
			} else {
				writeQueueField(record + 2, readQueueField(record + initialOffset));
				record += _queueCommandSizeTable[kSprV1_2OpLoop];
				break;
			}
		}
	}
}

void SpriteLibrary_v1_2::computeInterpolatedMoveSteps(byte *command) {
	uint16 shift = (_engine->_version >= kVersionV1_2_6 && _engine->_version < kVersionV2_0) ? 2 : 0;
	if (_engine->_version >= kVersionV2_0_2)
		shift = 4;

	uint16 pointsOffset = 0x0A + shift;
	uint16 totalOffset = 0x14 + shift;
	if (_engine->is32Bit()) {
		pointsOffset = 0x14;
		totalOffset = 0x28;
	}

	uint16 size = queueFieldSize();
	int32 startX = _engine->wrapCoordinate(readQueueField(command + pointsOffset));
	int32 startY = _engine->wrapCoordinate(readQueueField(command + pointsOffset + size));
	int32 endX = _engine->wrapCoordinate(readQueueField(command + pointsOffset + 2 * size));
	int32 endY = _engine->wrapCoordinate(readQueueField(command + pointsOffset + 3 * size));

	uint32 distanceX = _engine->wrapSize((startX < endX) ? endX - startX : startX - endX);
	uint32 distanceY = _engine->wrapSize((startY < endY) ? endY - startY : startY - endY);
	uint32 longest = (distanceY >= distanceX) ? distanceY : distanceX;

	uint32 speed;
	if (_engine->_version >= kVersionV1_2_3)
		speed = readQueueField(command + totalOffset);
	else
		speed = decodeOperand(readQueueField(command + 2));

	if (speed == 0)
		speed = 1;

	uint32 steps = longest / speed;
	if (longest % speed != 0)
		steps++;

	writeQueueField(command + totalOffset, steps);
}

bool SpriteLibrary_v1_2::fireSpriteQueueCallbackMsg(uint16 sprite, uint32 size) {
	if (!_messageProcSet)
		return true;

	if (_inHostCallback)
		return false;

	if (_hostEventsSuppressed)
		return false;

	SpriteObject_v1_2 *object = findSprite(sprite, "fireSpriteQueueCallbackMsg");
	if (!object || !object->queueCurrent)
		return false;

	_inHostCallback = true;

	uint32 copySize = size;
	if (copySize > TG_SPR_V1_2_EVENT_RECORD_SIZE) {
		warning("SpriteLibrary_v1_2::fireSpriteQueueCallbackMsg(): the host event record is larger than the %d byte buffer", TG_SPR_V1_2_EVENT_RECORD_SIZE);
		copySize = TG_SPR_V1_2_EVENT_RECORD_SIZE;
	}

	if (copySize > (uint32)(object->queueEnd - object->queueCurrent)) {
		warning("SpriteLibrary_v1_2::fireSpriteQueueCallbackMsg(): the host event record is beyond the end of the queue");
		copySize = (uint32)(object->queueEnd - object->queueCurrent);
	}

	memcpy(_eventRecord, object->queueCurrent, copySize);

	object->scriptActive = 0;
	object->inCallback = true;
	object->advancePending = true;

	engine()->spriteMessageServiceForSprite(_eventRecord, object->id);

	_inHostCallback = false;

	if (currentTickSprite() != sprite && findSpriteIndex(sprite) == -1)
		return false;

	object = lookupSprite(sprite);
	if (!object || !object->inCallback)
		return false;

	object->scriptActive = 1;
	object->inCallback = false;

	if (object->advancePending)
		processSpriteQueueCommand(sprite);

	object = lookupSprite(sprite);
	if (object)
		object->advancePending = false;

	return false;
}

void SpriteLibrary_v1_2::notifySpriteFrameChange(uint16 sprite) {
	if (!_messageProcSet)
		return;

	SpriteObject_v1_2 *object = findSprite(sprite, "notifySpriteFrameChange");
	if (!object)
		return;

	byte message[TG_SPR_V1_2_NOTIFICATION_RECORD_SIZE];
	memset(message, 0, sizeof(message));
	WRITE_LE_UINT16(message, (_engine->_version == kVersionV1_2_2 || _engine->_version >= kVersionV1_2_7) ? TG_SPR_V1_2_2_FRAME_NOTIFICATION : TG_SPR_V1_2_FRAME_NOTIFICATION);
	writeQueueField(message + 2, object->id);

	object->scriptActive = 0;
	object->notifyOnFrame = false;
	object->inCallback = true;

	engine()->spriteMessageServiceForSprite(message, object->id);

	if (currentTickSprite() != sprite && findSpriteIndex(sprite) == -1)
		return;

	object = lookupSprite(sprite);
	if (object && object->inCallback) {
		object->scriptActive = 1;
		object->inCallback = false;
	}
}

uint16 SpriteLibrary_v1_2::callMovieProc(uint16 sprite) {
	if (!_movieProcSet)
		return 1;

	SpriteObject_v1_2 *object = findSprite(sprite, "callMovieProc");
	if (!object || !object->queueCurrent)
		return 0;

	object->scriptActive = 0;
	object->inCallback = true;

	byte *frame = object->movieFrame;
	uint16 finished = (engine()->spriteMovieService(sprite, object->queueCurrent, &frame) == 0) ? 1 : 0;

	if (currentTickSprite() != sprite && findSpriteIndex(sprite) == -1)
		return 0;

	object = lookupSprite(sprite);
	if (!object)
		return 0;

	object->movieFrame = frame;

	if (!object->inCallback)
		return 0;

	object->scriptActive = 1;
	object->inCallback = false;
	return finished;
}

bool SpriteLibrary_v1_2::tickMovieFrameRecord(uint16 sprite) {
	if (callMovieProc(sprite) != 0)
		return true;

	SpriteObject_v1_2 *object = findSprite(sprite, "tickMovieFrameRecord");
	if (!object || !object->queueCurrent)
		return false;

	if (_engine->is32Bit()) {
		if (object->queueCurrent[0x0A] == 0)
			return false;
	} else if (_engine->_version >= kVersionV2_0) {
		if (object->queueCurrent[6] == 0)
			return false;
	} else if (_engine->_version >= kVersionV1_2_6) {
		if (READ_LE_UINT16(object->queueCurrent + 6) == 0)
			return false;
	} else if (object->queueCurrent[0x0A] == 0) {
		return false;
	}

	byte *frame = object->movieFrame;
	if (!frame)
		return false;

	object->currentFrame = frame;

	int32 width = _engine->wrapCoordinate(bitmapWidth(frame));
	int32 height = _engine->wrapCoordinate(bitmapHeight(frame));
	int32 widthMinusOne = _engine->wrapCoordinate(width - 1);
	int32 heightMinusOne = _engine->wrapCoordinate(height - 1);

	Common::Rect32 oldBox = object->boundingBox;

	object->boundingBox.left = _engine->wrapCoordinate(object->x + bitmapHotX(frame) - widthMinusOne / 2);
	object->boundingBox.right = _engine->wrapCoordinate(width + object->boundingBox.left);
	object->boundingBox.top = _engine->wrapCoordinate(object->y + bitmapHotY(frame) - heightMinusOne / 2);
	object->boundingBox.bottom = _engine->wrapCoordinate(height + object->boundingBox.top);

	if (_engine->_version >= kVersionV1_2_12 && object->scrollable)
		translateRect(object->boundingBox, _scrollPosX, _scrollPosY);

	object->useUnionRefresh = intersectRectLocal(oldBox, object->boundingBox, oldBox);
	object->framePending = false;
	object->visible = true;

	if (object->notifyOnFrame)
		notifySpriteFrameChange(sprite);

	renderSpriteToSurface(sprite);
	return false;
}

bool SpriteLibrary_v1_2::tickPlayRangeRecord(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickPlayRangeRecord");
	if (!object)
		return false;

	uint32 now = engine()->getEngineMillis();
	if (now < object->frameDue)
		return false;

	byte *command = object->queueCurrent;
	uint16 remainingOffset = _engine->is32Bit() ? 0x0A : 6;
	int32 remaining = readQueueField(command + remainingOffset);
	if (remaining == 0)
		return true;

	int32 interval = readQueueField(command + (_engine->is32Bit() ? 0x0E : 8));
	if (interval != (_engine->is32Bit() ? TG_SPR_V2_0_6_INTERVAL_KEEP : TG_SPR_V1_2_INTERVAL_KEEP)) {
		byte intervalVariable = 0;
		if (_engine->is32Bit())
			intervalVariable = command[0x14];
		else if (_engine->_version >= kVersionV2_0_2)
			intervalVariable = command[0x0C];
		else if (_engine->_version >= kVersionV2_0)
			intervalVariable = command[0x0A] & 0x04;

		object->frameInterval = (_engine->_version >= kVersionV1_2_4) ? decodeOperand(interval, intervalVariable) : interval;
	}

	if (object->timingMode == 0 || object->frameDue == 0)
		object->frameDue = now;

	object->frameDue += object->frameInterval;

	if (_engine->_version >= kVersionV1_2_3_1)
		object->multipartValid = false;

	object->framePending = true;
	object->visible = true;
	renderSpriteToSurface(sprite);

	remaining--;

	object = lookupSprite(sprite);
	if (!object)
		return false;

	if (object->queueCurrent == command)
		writeQueueField(command + remainingOffset, remaining);

	if (remaining != 0)
		return false;

	return object->frameInterval == 0;
}

bool SpriteLibrary_v1_2::tickMultiCelRecord(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickMultiCelRecord");
	if (!object)
		return false;

	uint32 now = engine()->getEngineMillis();
	if (now < object->frameDue)
		return false;

	byte *command = object->queueCurrent;
	if (command[0x0C] != 0)
		return true;

	uint16 interval = READ_LE_UINT16(command + 0x0A);
	if (interval != TG_SPR_V1_2_INTERVAL_KEEP)
		object->frameInterval = interval;

	if (object->timingMode == 0 || object->frameDue == 0)
		object->frameDue = now;

	object->frameDue += object->frameInterval;

	Common::Rect32 oldBox = object->boundingBox;
	if (!object->parts)
		object->parts = SpritePartBlockPtr(new SpritePartBlock());

	uint16 count = command[0x0D];
	if (count > TG_SPR_V1_2_NUM_SPRITE_PARTS) {
		warning("SpriteLibrary_v1_2::tickMultiCelRecord(): %d parts do not fit in the part block", count);
		count = TG_SPR_V1_2_NUM_SPRITE_PARTS;
	}

	byte *newFrames[TG_SPR_V1_2_NUM_SPRITE_PARTS];

	for (uint16 i = 0; i < count; i++) {
		uint16 index = READ_LE_UINT16(command + 2 + 2 * i);
		if (object->frames.size() <= index)
			return true;

		byte *frame = object->frames[index];
		if (!frame) {
			frame = getCelBitmap(object->frameIds[index], sprite);

			object = findSprite(sprite, "tickMultiCelRecord");
			if (!object)
				return false;
		}

		if (!frame)
			return true;

		if (_engine->_version >= kVersionV1_2_1)
			newFrames[i] = frame;
		else
			object->parts->parts[i].frame = frame;
	}

	if (_engine->_version >= kVersionV1_2_1) {
		for (uint16 i = 0; i < count; i++)
			object->parts->parts[i].frame = newFrames[i];
	}

	object->partCount = (byte)count;
	recomputeCelBoxArray(sprite);
	object->useUnionRefresh = intersectRectLocal(oldBox, object->boundingBox, oldBox);
	object->visible = true;
	command[0x0C] = 1;
	object->framePending = false;

	if (object->notifyOnFrame)
		notifySpriteFrameChange(sprite);

	renderSpriteToSurface(sprite);

	object = lookupSprite(sprite);
	return !object || object->frameInterval == 0;
}

bool SpriteLibrary_v1_2::tickQuadPathRecord(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickQuadPathRecord");
	if (!object)
		return false;

	bool finished = false;
	uint32 now = engine()->getEngineMillis();

	if (now >= object->moveDue) {
		if (object->timingMode == 0 || object->moveDue == 0)
			object->moveDue = now;

		object->moveDue += object->moveInterval;
		if (object->animates && now >= object->frameDue) {
			object->framePending = true;
			if (object->timingMode == 0 || object->frameDue == 0)
				object->frameDue = now;

			object->frameDue += object->frameInterval;
		}

		finished = stepQuadPath(sprite);
	} else if (object->animates && now >= object->frameDue) {
		object->framePending = true;
		if (object->timingMode == 0 || object->frameDue == 0)
			object->frameDue = now;

		object->frameDue += object->frameInterval;
		object->useUnionRefresh = true;
		renderSpriteToSurface(sprite);
	}

	return finished;
}

bool SpriteLibrary_v1_2::tickLinearMoveRecord(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickLinearMoveRecord");
	if (!object)
		return false;

	bool finished = false;
	uint32 now = engine()->getEngineMillis();

	if (now >= object->moveDue) {
		if (object->timingMode == 0 || object->moveDue == 0)
			object->moveDue = now;

		object->moveDue += object->moveInterval;
		if (object->animates && now >= object->frameDue) {
			object->framePending = true;
			if (object->timingMode == 0 || object->frameDue == 0)
				object->frameDue = now;

			object->frameDue += object->frameInterval;
		}

		finished = stepLinearMove(sprite);
	} else if (object->animates && now >= object->frameDue) {
		object->framePending = true;
		if (object->timingMode == 0 || object->frameDue == 0)
			object->frameDue = now;

		object->frameDue += object->frameInterval;
		object->useUnionRefresh = true;
		renderSpriteToSurface(sprite);
	}

	return finished;
}

bool SpriteLibrary_v1_2::tickDelayedMoveRecord(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickDelayedMoveRecord");
	if (!object)
		return false;

	bool finished = false;
	bool frameChanged = false;
	uint32 now = engine()->getEngineMillis();

	if (object->animates && now >= object->frameDue) {
		object->framePending = true;
		if (object->timingMode == 0 || object->frameDue == 0)
			object->frameDue = now;

		object->frameDue += object->frameInterval;
		frameChanged = true;
	}

	if (now >= object->moveDue) {
		if (object->timingMode == 0 || object->moveDue == 0)
			object->moveDue = now;

		object->moveDue += object->moveInterval;

		byte *command = object->queueCurrent;
		if (_engine->_version >= kVersionV2_0) {
			uint16 xOffset = 4;
			byte xVariable = command[3] & 0x01;
			byte yVariable = command[3] & 0x02;
			if (_engine->_version >= kVersionV2_0_2) {
				xOffset = 6;
				xVariable = command[3];
				yVariable = command[4];
			}

			int32 x = _engine->wrapCoordinate(decodeOperand(readQueueField(command + xOffset), xVariable));
			int32 y = _engine->wrapCoordinate(decodeOperand(readQueueField(command + xOffset + queueFieldSize()), yVariable));
			updateSpritePosition(sprite, x, y, command[2], true);
		} else if (_engine->_version >= kVersionV1_2_3_1) {
			int32 x = _engine->wrapCoordinate(decodeOperand(READ_LE_UINT16(command + 4)));
			int32 y = _engine->wrapCoordinate(decodeOperand(READ_LE_UINT16(command + 6)));
			updateSpritePosition(sprite, x, y, READ_LE_UINT16(command + 2), true);
		} else {
			int32 x = _engine->wrapCoordinate(decodeOperand(READ_LE_UINT16(command + 3)));
			int32 y = _engine->wrapCoordinate(decodeOperand(READ_LE_UINT16(command + 5)));
			updateSpritePosition(sprite, x, y, command[2]);
		}

		finished = true;
	} else if (frameChanged) {
		renderSpriteToSurface(sprite);
	}

	return finished;
}

bool SpriteLibrary_v1_2::tickWaitRecord(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickWaitRecord");
	if (!object)
		return false;

	uint32 now = engine()->getEngineMillis();
	byte *command = object->queueCurrent;
	uint16 startedOffset = _engine->is32Bit() ? 6 : 4;
	if (command[startedOffset] != 0)
		return now >= object->frameDue;

	command[startedOffset] = 1;
	if (object->timingMode == 0 || object->frameDue == 0)
		object->frameDue = now;

	byte flags = 0;
	if (_engine->_version >= kVersionV2_0)
		flags = command[startedOffset + 1];

	object->frameDue += decodeOperand(readQueueField(command + 2), flags);
	return false;
}

void SpriteLibrary_v1_2::tickFlipRecord(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickFlipRecord");
	if (!object)
		return;

	bool *mirrorFlag = &object->mirrorX;
	bool *flipFlag = &object->flipY;
	if (_engine->_version >= kVersionV1_2_7 && !object->active) {
		mirrorFlag = &object->shadowMirrorX;
		flipFlag = &object->shadowFlipY;
	}

	uint16 previous = (uint16)((*mirrorFlag ? 1 : 0) | (*flipFlag ? 0x100 : 0));
	byte *command = object->queueCurrent;

	byte deltaXVariable = 0;
	byte deltaYVariable = 0;
	byte mirrorVariable = 0;
	byte flipVariable = 0;
	if (_engine->is32Bit()) {
		deltaXVariable = command[0x0A];
		deltaYVariable = command[0x0B];
		mirrorVariable = command[0x0C];
		flipVariable = command[0x0D];
	} else if (_engine->_version >= kVersionV2_0_2) {
		deltaXVariable = command[6];
		deltaYVariable = command[7];
		mirrorVariable = command[8];
		flipVariable = command[9];
	} else if (_engine->_version >= kVersionV2_0) {
		deltaXVariable = command[6] & 0x01;
		deltaYVariable = command[6] & 0x02;
		mirrorVariable = command[6] & 0x04;
		flipVariable = command[6] & 0x08;
	}

	*mirrorFlag = (decodeOperand(readQueueField(command + 2), mirrorVariable) != 0);
	*flipFlag = (decodeOperand(readQueueField(command + 2 + queueFieldSize()), flipVariable) != 0);
	uint16 current = (uint16)((*mirrorFlag ? 1 : 0) | (*flipFlag ? 0x100 : 0));

	if (_engine->_version == kVersionV1_2_3) {
		object->pivotX = _engine->wrapCoordinate(decodeOperand(READ_LE_UINT16(command + 6)) * 2);
		object->pivotY = _engine->wrapCoordinate(decodeOperand(READ_LE_UINT16(command + 8)) * 2);
		object->anchorX = (command[0x0A] != 0);
		object->anchorY = (command[0x0B] != 0);

		if (object->partCount != 0)
			recomputeCelBoxArray(sprite);

		renderSpriteToSurface(sprite);
		return;
	}

	if (_engine->_version < kVersionV1_2_4) {
		if (current != previous || _engine->_version == kVersionV1_2_3_1) {
			if (_engine->_version >= kVersionV1_2_1 && object->partCount != 0)
				recomputeCelBoxArray(sprite);

			renderSpriteToSurface(sprite);
		}

		return;
	}

	uint16 deltaOffset = (_engine->_version >= kVersionV2_0) ? 8 : 6;
	if (_engine->_version >= kVersionV2_0_2)
		deltaOffset = 0x0A;

	if (_engine->is32Bit())
		deltaOffset = 0x0E;

	int32 deltaX = _engine->wrapCoordinate(decodeOperand(readQueueField(command + deltaOffset), deltaXVariable));
	int32 deltaY = _engine->wrapCoordinate(decodeOperand(readQueueField(command + deltaOffset + queueFieldSize()), deltaYVariable));

	if (deltaX == 0 && deltaY == 0) {
		if (current == previous)
			return;
	} else {
		updateSpritePosition(sprite, deltaX, deltaY, 1, false);

		object = findSprite(sprite, "tickFlipRecord");
		if (!object)
			return;
	}

	if (object->partCount != 0)
		recomputeCelBoxArray(sprite);

	if (_engine->_version >= kVersionV2_0_6)
		object->multipartValid = false;

	object->renderPending = true;
}

void SpriteLibrary_v1_2::tickSetPositionRecord(uint16 sprite, const byte *command) {
	byte xVariable = 0;
	byte yVariable = 0;
	if (_engine->is32Bit()) {
		xVariable = command[0x0B];
		yVariable = command[0x0C];
	} else if (_engine->_version >= kVersionV2_0_2) {
		xVariable = command[7];
		yVariable = command[8];
	} else if (_engine->_version >= kVersionV2_0) {
		xVariable = command[7] & 0x01;
		yVariable = command[7] & 0x02;
	}

	int32 x = _engine->wrapCoordinate(decodeOperand(readQueueField(command + 2), xVariable));
	int32 y = _engine->wrapCoordinate(decodeOperand(readQueueField(command + 2 + queueFieldSize()), yVariable));

	if (_engine->_version >= kVersionV1_2_4) {
		uint16 relative = (_engine->_version >= kVersionV1_2_6 && _engine->_version < kVersionV2_0) ? READ_LE_UINT16(command + 6) : command[_engine->is32Bit() ? 0x0A : 6];
		updateSpritePosition(sprite, x, y, relative, false);

		SpriteObject_v1_2 *object = findSprite(sprite, "tickSetPositionRecord");
		if (object)
			object->renderPending = true;
	} else {
		updateSpritePosition(sprite, x, y, command[6]);
	}
}

void SpriteLibrary_v1_2::tickSetAnchorRecord(uint16 sprite, const byte *command) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickSetAnchorRecord");
	if (!object)
		return;

	object->anchorX = (command[6] != 0);
	object->anchorY = (command[7] != 0);
	object->pivotX = _engine->wrapCoordinate(decodeOperand(READ_LE_UINT16(command + 2)) * 2);
	object->pivotY = _engine->wrapCoordinate(decodeOperand(READ_LE_UINT16(command + 4)) * 2);

	if (object->partCount != 0)
		recomputeCelBoxArray(sprite);

	renderSpriteToSurface(sprite);
}

bool SpriteLibrary_v1_2::stepQuadPath(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "stepQuadPath");
	if (!object)
		return false;

	byte *command = object->queueCurrent;
	uint16 shift = (_engine->_version >= kVersionV1_2_3_1) ? 1 : 0;
	if (_engine->_version >= kVersionV2_0_2)
		shift = 5;

	uint16 pointsOffset = 0x0D + shift;
	uint16 stepOffset = 0x19 + shift;
	uint16 stepsOffset = 0x1B + shift;
	if (_engine->is32Bit()) {
		pointsOffset = 0x1C;
		stepOffset = 0x34;
		stepsOffset = 0x38;
	}

	uint32 step = _engine->wrapSize(readQueueField(command + stepOffset) + 1);
	writeQueueField(command + stepOffset, step);
	uint32 steps = readQueueField(command + stepsOffset);

	if (step <= steps) {
		uint16 size = queueFieldSize();
		int32 points[6];
		for (int i = 0; i < 6; i++)
			points[i] = _engine->wrapCoordinate(readQueueField(command + pointsOffset + i * size));

		Common::Point32 point = computeQuadCurvePoint(step, steps, points[0], points[1], points[2], points[3], points[4], points[5]);
		updateSpritePosition(sprite, point.x, point.y, 0);
	}

	return step >= steps;
}

bool SpriteLibrary_v1_2::stepLinearMove(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "stepLinearMove");
	if (!object)
		return false;

	byte *command = object->queueCurrent;
	uint16 shift = (_engine->_version >= kVersionV1_2_6 && _engine->_version < kVersionV2_0) ? 2 : 0;
	if (_engine->_version >= kVersionV2_0_2)
		shift = 4;

	uint16 pointsOffset = 0x0A + shift;
	uint16 stepOffset = 0x12 + shift;
	uint16 totalOffset = 0x14 + shift;
	if (_engine->is32Bit()) {
		pointsOffset = 0x14;
		stepOffset = 0x24;
		totalOffset = 0x28;
	}

	uint32 step = _engine->wrapSize(readQueueField(command + stepOffset) + 1);
	writeQueueField(command + stepOffset, step);
	uint32 total = readQueueField(command + totalOffset);

	if (step <= total) {
		uint16 size = queueFieldSize();
		int32 points[4];
		for (int i = 0; i < 4; i++)
			points[i] = _engine->wrapCoordinate(readQueueField(command + pointsOffset + i * size));

		Common::Point32 point = computeLinePoint(step, total, points[0], points[1], points[2], points[3]);
		updateSpritePosition(sprite, point.x, point.y, 0);
	}

	return step >= total;
}

void SpriteLibrary_v1_2::applyFrameChange(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "applyFrameChange");
	if (!object)
		return;

	if (object->notifyOnFrame) {
		notifySpriteFrameChange(sprite);

		object = findSprite(sprite, "applyFrameChange");
		if (!object)
			return;
	}

	object->partCount = 0;
	object->currentFrameIndex = object->nextFrameIndex;
	if (object->forward) {
		object->nextFrameIndex++;
		if (object->nextFrameIndex > object->rangeEnd)
			object->nextFrameIndex = object->rangeStart;
	} else {
		object->nextFrameIndex--;
		if ((int16)object->nextFrameIndex < (int16)object->rangeEnd)
			object->nextFrameIndex = object->rangeStart;
	}

	if (object->currentFrameIndex >= object->frames.size()) {
		warning("SpriteLibrary_v1_2::applyFrameChange(): frame index %d is out of range", object->currentFrameIndex);
		return;
	}

	byte *frame = object->frames[object->currentFrameIndex];
	if (!frame) {
		frame = getCelBitmap(object->frameIds[object->currentFrameIndex], sprite);

		object = findSprite(sprite, "applyFrameChange");
		if (!object)
			return;
	}

	if (!frame)
		return;

	object->currentFrame = frame;

	if (_engine->_version >= kVersionV1_2_2 && _engine->_version != kVersionV1_2_3_1) {
		recomputeSpriteBoundingBox(sprite);
		object->framePending = false;
		return;
	}

	int32 width = (int16)READ_LE_UINT16(frame + TG_SPR_BITMAP_WIDTH_OFFSET);
	int32 height = (int16)READ_LE_UINT16(frame + TG_SPR_BITMAP_HEIGHT_OFFSET);
	int32 widthMinusOne = _engine->wrapCoordinate(width - 1);
	int32 heightMinusOne = _engine->wrapCoordinate(height - 1);
	int32 hotX = READ_LE_INT16(frame + TG_SPR_BITMAP_HOT_X_OFFSET);
	int32 hotY = READ_LE_INT16(frame + TG_SPR_BITMAP_HOT_Y_OFFSET);

	if (_engine->_version == kVersionV1_2_3_1) {
		if (object->mirrorX)
			hotX = _engine->wrapCoordinate(-hotX);

		if (object->flipY)
			hotY = _engine->wrapCoordinate(-hotY);
	}

	Common::Rect32 oldBox = object->boundingBox;

	object->boundingBox.left = _engine->wrapCoordinate(object->x + hotX - widthMinusOne / 2);
	object->boundingBox.right = _engine->wrapCoordinate(width + object->boundingBox.left);
	object->boundingBox.top = _engine->wrapCoordinate(object->y + hotY - heightMinusOne / 2);
	object->boundingBox.bottom = _engine->wrapCoordinate(height + object->boundingBox.top);

	object->useUnionRefresh = intersectRectLocal(oldBox, object->boundingBox, oldBox);
	object->framePending = false;
}

void SpriteLibrary_v1_2_4::tickSwapOrderRecord(uint16 sprite, const byte *command) {
	int32 id = decodeOperand(readQueueField(command + 2), command[0x0A]);
	uint16 other = 0;
	if (id != 0)
		other = findSpriteById(id);

	moveSpriteInOrder(sprite, other, decodeOperand(readQueueField(command + 6), command[0x0B]));
}

bool SpriteLibrary_v1_2_4::processSpriteQueueCommand(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "processSpriteQueueCommand");
	if (!object)
		return false;

	object->queueCurrent = nextQueueRecordWithLoops(sprite);
	byte *command = object->queueCurrent;
	if (!command) {
		// Bug in the original: emptying the queue here drops any queue the host procedure sets
		if (_queueDoneProcSet)
			engine()->spriteQueueDoneService(object->id, object->queueTag);

		spriteEmptyQueue(sprite);
		return false;
	}

	uint16 opcode = READ_LE_UINT16(command);
	if (_engine->_version >= kVersionV1_2_7) {
		if (opcode == kSprV1_2_7OpSetActive)
			return true;

		if (opcode > kSprV1_2_7OpSetActive)
			opcode--;
	}

	if (_engine->_version >= kVersionV1_2_6 && (opcode == kSprV1_2_4OpFlip || opcode == kSprV1_2_4OpSetPosition || opcode == kSprV1_2_4OpTimingMode ||
	                                            opcode == kSprV1_2_4OpFrameInterval || opcode == kSprV1_2_4OpSetRange || opcode == kSprV1_2_4OpMoveInterval))
		return true;

	switch (opcode) {
	case kSprV1_2_4OpPlayRange: {
		byte startVariable = 0;
		byte lastVariable = 0;
		uint16 resultOffset = 6;
		if (_engine->is32Bit()) {
			startVariable = command[0x12];
			lastVariable = command[0x13];
			resultOffset = 0x0A;
		} else if (_engine->_version >= kVersionV2_0_2) {
			startVariable = command[0x0A];
			lastVariable = command[0x0B];
		} else if (_engine->_version >= kVersionV2_0) {
			startVariable = command[0x0A] & 0x01;
			lastVariable = command[0x0A] & 0x02;
		}

		int32 start = decodeOperand(readQueueField(command + 2), startVariable);
		int32 first = decodeOperand(readQueueField(command + 2), startVariable);
		int32 last = decodeOperand(readQueueField(command + 2 + queueFieldSize()), lastVariable);
		writeQueueField(command + resultOffset, spriteObjectSetCelRange(sprite, start, first, last));
		object->renderPending = false;
		break;
	}

	case kSprV1_2_4OpMultiCel:
		object->renderPending = false;
		if (_engine->is32Bit())
			command[0x0A] = 0;
		else if (_engine->_version >= kVersionV2_0_2)
			command[6] = 0;
		else if (_engine->_version >= kVersionV2_0)
			command[6] &= 0xFE;
		else if (_engine->_version >= kVersionV1_2_7_1)
			WRITE_LE_UINT16(command + 4, 0);
		else if (_engine->_version >= kVersionV1_2_6)
			WRITE_LE_UINT16(command + 0x0C, 0);
		else
			command[0x0C] = 0;

		break;

	case kSprV1_2_4OpQuadPath: {
		uint16 shift = 0;
		byte viaXVariable = 0;
		byte viaYVariable = 0;
		byte endXVariable = 0;
		byte endYVariable = 0;
		byte stepsVariable = 0;
		if (_engine->is32Bit()) {
			viaXVariable = command[7];
			viaYVariable = command[8];
			endXVariable = command[9];
			endYVariable = command[0x0A];
			stepsVariable = command[0x0B];
		} else if (_engine->_version >= kVersionV2_0_2) {
			shift = 4;
			viaXVariable = command[5];
			viaYVariable = command[6];
			endXVariable = command[7];
			endYVariable = command[8];
			stepsVariable = command[9];
		} else if (_engine->_version >= kVersionV2_0) {
			viaXVariable = command[5] & 0x01;
			viaYVariable = command[5] & 0x02;
			endXVariable = command[5] & 0x04;
			endYVariable = command[5] & 0x08;
			stepsVariable = command[5] & 0x10;
		}

		uint16 inputOffset = 6 + shift;
		uint16 startOffset = 0x0E + shift;
		uint16 pointsOffset = 0x12 + shift;
		uint16 stepOffset = 0x1A + shift;
		uint16 stepsOffset = 0x1C + shift;
		if (_engine->is32Bit()) {
			inputOffset = 0x0C;
			startOffset = 0x1C;
			pointsOffset = 0x24;
			stepOffset = 0x34;
			stepsOffset = 0x38;
		}

		uint16 size = queueFieldSize();
		writeQueueField(command + startOffset, object->x);
		writeQueueField(command + startOffset + size, object->y);
		writeQueueField(command + pointsOffset, decodeOperand(readQueueField(command + inputOffset), viaXVariable));
		writeQueueField(command + pointsOffset + size, decodeOperand(readQueueField(command + inputOffset + size), viaYVariable));
		writeQueueField(command + pointsOffset + 2 * size, decodeOperand(readQueueField(command + inputOffset + 2 * size), endXVariable));
		writeQueueField(command + pointsOffset + 3 * size, decodeOperand(readQueueField(command + inputOffset + 3 * size), endYVariable));

		bool relative;
		if (_engine->is32Bit())
			relative = (command[6] != 0);
		else if (_engine->_version >= kVersionV1_2_6 && _engine->_version < kVersionV2_0)
			relative = (READ_LE_UINT16(command + 4) != 0);
		else
			relative = (command[4] != 0);

		if (relative) {
			addQueueField(command + pointsOffset, object->x);
			addQueueField(command + pointsOffset + size, object->y);
			addQueueField(command + pointsOffset + 2 * size, object->x);
			addQueueField(command + pointsOffset + 3 * size, object->y);
		}

		writeQueueField(command + stepOffset, 0);
		writeQueueField(command + stepsOffset, decodeOperand(readQueueField(command + 2), stepsVariable));
		break;
	}

	case kSprV1_2_4OpFlip:
	case kSprV1_2_4OpSetPosition:
		if (_engine->_version < kVersionV1_2_4)
			break;

		if (READ_LE_UINT16(command) == kSprV1_2_4OpFlip)
			tickFlipRecord(sprite);
		else
			tickSetPositionRecord(sprite, command);

		processSpriteQueueCommand(sprite);

		object = findSprite(sprite, "processSpriteQueueCommand");
		if (!object)
			return false;

		if (object->renderPending) {
			renderSpriteToSurface(sprite);
		} else if (object->queueCurrent) {
			object->frameDue = 0;
			processSpriteAnimationStep(sprite);
		}

		object = findSprite(sprite, "processSpriteQueueCommand");
		return object && object->queueCurrent;

	case kSprV1_2_4OpLinearMove: {
		uint16 shift = (_engine->_version >= kVersionV1_2_6 && _engine->_version < kVersionV2_0) ? 2 : 0;

		byte xVariable = 0;
		byte yVariable = 0;
		byte stepsVariable = 0;
		bool relative;
		bool interpolate;
		if (_engine->is32Bit()) {
			xVariable = command[8];
			yVariable = command[9];
			stepsVariable = command[0x0A];
			relative = (command[6] != 0);
			interpolate = (command[7] != 0);
		} else if (_engine->_version >= kVersionV2_0_2) {
			shift = 4;
			xVariable = command[6];
			yVariable = command[7];
			stepsVariable = command[8];
			relative = (command[4] != 0);
			interpolate = (command[5] != 0);
		} else if (_engine->_version >= kVersionV2_0) {
			xVariable = command[5] & 0x02;
			yVariable = command[5] & 0x04;
			stepsVariable = command[5] & 0x08;
			relative = (command[4] != 0);
			interpolate = ((command[5] & 0x01) != 0);
		} else if (_engine->_version >= kVersionV1_2_6) {
			relative = (READ_LE_UINT16(command + 6) != 0);
			interpolate = (READ_LE_UINT16(command + 4) != 0);
		} else {
			relative = (command[5] != 0);
			interpolate = (command[4] != 0);
		}

		uint16 inputOffset = 6 + shift;
		uint16 startOffset = 0x0A + shift;
		uint16 endOffset = 0x0E + shift;
		uint16 stepOffset = 0x12 + shift;
		uint16 totalOffset = 0x14 + shift;
		if (_engine->is32Bit()) {
			inputOffset = 0x0C;
			startOffset = 0x14;
			endOffset = 0x1C;
			stepOffset = 0x24;
			totalOffset = 0x28;
		}

		uint16 size = queueFieldSize();
		writeQueueField(command + startOffset, object->x);
		writeQueueField(command + startOffset + size, object->y);
		writeQueueField(command + endOffset, decodeOperand(readQueueField(command + inputOffset), xVariable));
		writeQueueField(command + endOffset + size, decodeOperand(readQueueField(command + inputOffset + size), yVariable));

		if (relative) {
			addQueueField(command + endOffset, object->x);
			addQueueField(command + endOffset + size, object->y);
		}

		writeQueueField(command + stepOffset, 0);
		writeQueueField(command + totalOffset, decodeOperand(readQueueField(command + 2), stepsVariable));
		if (interpolate)
			computeInterpolatedMoveSteps(command);

		break;
	}

	case kSprV1_2_4OpWait:
		if (_engine->is32Bit())
			command[6] = 0;
		else if (_engine->_version >= kVersionV2_0)
			command[4] = 0;
		else
			WRITE_LE_UINT16(command + 4, 0);

		break;

	case kSprV1_2_4OpMovieFrame:
		if (_engine->is32Bit())
			WRITE_LE_UINT32(command + 6, 0);
		else if (_engine->_version >= kVersionV1_2_7_1)
			WRITE_LE_UINT16(command + 4, 0);

		break;

	case kSprV1_2_4OpTimingMode:
		object->timingMode = command[2];
		object->moveDue = 0;
		object->frameDue = 0;
		processSpriteQueueCommand(sprite);

		object = findSprite(sprite, "processSpriteQueueCommand");
		return object && object->queueCurrent;

	case kSprV1_2_4OpFrameInterval:
		spriteSetMotion(sprite, decodeOperand(READ_LE_UINT16(command + 2)));
		processSpriteQueueCommand(sprite);

		object = findSprite(sprite, "processSpriteQueueCommand");
		return object && object->queueCurrent;

	case kSprV1_2_4OpSetRange: {
		uint16 start = decodeOperand(READ_LE_UINT16(command + 2));
		uint16 first = decodeOperand(READ_LE_UINT16(command + 4));
		uint16 last = decodeOperand(READ_LE_UINT16(command + 6));
		spriteObjectSetCelRange(sprite, start, first, last);
		processSpriteQueueCommand(sprite);

		object = findSprite(sprite, "processSpriteQueueCommand");
		return object && object->queueCurrent;
	}

	case kSprV1_2_4OpMoveInterval:
		spriteSetSpeed(sprite, decodeOperand(READ_LE_UINT16(command + 2)));
		if (READ_LE_UINT16(command + 4) != 0)
			spriteSetMotion(sprite, decodeOperand(READ_LE_UINT16(command + 4)));

		processSpriteQueueCommand(sprite);

		object = findSprite(sprite, "processSpriteQueueCommand");
		return object && object->queueCurrent;

	default:
		break;
	}

	return _engine->_version >= kVersionV1_2_6;
}

bool SpriteLibrary_v1_2_4::processSpriteAnimationStep(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "processSpriteAnimationStep");
	if (!object)
		return true;

	byte *command = object->queueCurrent;
	if (!command) {
		warning("SpriteLibrary_v1_2_4::processSpriteAnimationStep(): the sprite has no current command");
		return true;
	}

	uint16 recordOpcode = READ_LE_UINT16(command);
	uint16 opcode = recordOpcode;
	bool finished = true;

	if (_engine->_version >= kVersionV2_0_4 && opcode == kSprV2_0_6OpSwapOrder) {
		tickSwapOrderRecord(sprite, command);

		if (!processSpriteQueueCommand(sprite))
			return true;

		return processSpriteAnimationStep(sprite);
	}

	if (_engine->_version >= kVersionV1_2_7) {
		if (opcode == kSprV1_2_7OpSetActive) {
			setSpriteActive(sprite, readQueueField(command + 2), true);
			return true;
		}

		if (opcode > kSprV1_2_7OpSetActive)
			opcode--;
	}

	switch (opcode) {
	case kSprV1_2_4OpPlayRange:
		if (_engine->_version >= kVersionV1_2_7)
			setSpriteActive(sprite, 1, false);

		finished = tickPlayRangeRecord(sprite);
		break;

	case kSprV1_2_4OpMultiCel:
		if (_engine->_version >= kVersionV1_2_12 && !object->active)
			object->multipartValid = false;

		if (_engine->_version >= kVersionV1_2_7)
			setSpriteActive(sprite, 1, false);

		if (_engine->_version == kVersionV1_2_3_1)
			finished = SpriteLibrary_v1_2::tickMultiCelRecord(sprite);
		else
			finished = tickMultiCelRecord(sprite);

		break;

	case kSprV1_2_4OpCompositeBackground:
		compositeSpriteIntoBackground(sprite, 0);
		break;

	case kSprV1_2_4OpQuadPath:
		if (_engine->_version >= kVersionV1_2_7)
			setSpriteActive(sprite, 1, false);

		finished = tickQuadPathRecord(sprite);
		break;

	case kSprV1_2_4OpFlip:
	case kSprV1_2_4OpSetPosition:
		if (opcode == kSprV1_2_4OpFlip)
			tickFlipRecord(sprite);
		else
			tickSetPositionRecord(sprite, command);

		if (_engine->_version >= kVersionV1_2_6) {
			processSpriteQueueCommand(sprite);

			object = findSprite(sprite, "processSpriteAnimationStep");
			if (!object)
				return false;

			if (object->renderPending) {
				renderSpriteToSurface(sprite);
				return false;
			}

			if (!object->queueCurrent)
				return false;

			object->frameDue = 0;
			return processSpriteAnimationStep(sprite);
		}

		object = findSprite(sprite, "processSpriteAnimationStep");
		if (object && object->renderPending)
			renderSpriteToSurface(sprite);

		break;

	case kSprV1_2_4OpTimingMode:
	case kSprV1_2_4OpFrameInterval:
	case kSprV1_2_4OpSetRange:
	case kSprV1_2_4OpMoveInterval:
		if (_engine->_version < kVersionV1_2_6)
			break;

		if (opcode == kSprV1_2_4OpTimingMode) {
			if (_engine->is32Bit()) {
				object->timingMode = (readQueueField(command + 2) != 0) ? 1 : 0;
			} else {
				object->timingMode = (byte)READ_LE_UINT16(command + 2);
				if (_engine->_version >= kVersionV1_2_12)
					object->timingMode &= 1;
			}

			object->moveDue = 0;
			object->frameDue = 0;
		} else if (opcode == kSprV1_2_4OpFrameInterval) {
			byte flags = 0;
			if (_engine->is32Bit())
				flags = command[6];
			else if (_engine->_version >= kVersionV2_0)
				flags = command[4];

			spriteSetMotion(sprite, decodeOperand(readQueueField(command + 2), flags));
		} else if (opcode == kSprV1_2_4OpSetRange) {
			byte startVariable = 0;
			byte firstVariable = 0;
			byte lastVariable = 0;
			if (_engine->is32Bit()) {
				startVariable = command[0x0E];
				firstVariable = command[0x0F];
				lastVariable = command[0x10];
			} else if (_engine->_version >= kVersionV2_0_2) {
				startVariable = command[8];
				firstVariable = command[9];
				lastVariable = command[0x0A];
			} else if (_engine->_version >= kVersionV2_0) {
				startVariable = command[8] & 0x01;
				firstVariable = command[8] & 0x02;
				lastVariable = command[8] & 0x04;
			}

			uint16 size = queueFieldSize();
			int32 start = decodeOperand(readQueueField(command + 2), startVariable);
			int32 first = decodeOperand(readQueueField(command + 2 + size), firstVariable);
			int32 last = decodeOperand(readQueueField(command + 2 + 2 * size), lastVariable);
			spriteObjectSetCelRange(sprite, start, first, last);
		} else {
			byte speedFlag = 0;
			byte motionFlag = 0;
			if (_engine->is32Bit()) {
				speedFlag = command[0x0A];
				motionFlag = command[0x0B];
			} else if (_engine->_version >= kVersionV2_0) {
				speedFlag = command[6];
				motionFlag = command[7];
			}

			uint16 motionOffset = 2 + queueFieldSize();
			spriteSetSpeed(sprite, decodeOperand(readQueueField(command + 2), speedFlag));
			if (readQueueField(command + motionOffset) != 0)
				spriteSetMotion(sprite, decodeOperand(readQueueField(command + motionOffset), motionFlag));
		}

		if (!processSpriteQueueCommand(sprite))
			return true;

		return processSpriteAnimationStep(sprite);

	case kSprV1_2_4OpHide:
		spriteHide(sprite, true);
		break;

	case kSprV1_2_4OpLinearMove:
		if (_engine->_version >= kVersionV1_2_7)
			setSpriteActive(sprite, 1, false);

		finished = tickLinearMoveRecord(sprite);
		break;

	case kSprV1_2_4OpDelayedMove:
		if (_engine->_version >= kVersionV1_2_7)
			setSpriteActive(sprite, 1, false);

		finished = tickDelayedMoveRecord(sprite);
		break;

	case kSprV1_2_4OpWait:
		finished = tickWaitRecord(sprite);
		break;

	case kSprV1_2_4OpShowFrame:
		spriteShow(sprite, readQueueField(command + 2), true);
		break;

	case kSprV1_2_4OpHostEvent:
	case kSprV1_2_4OpHostEventFixed:
		if (!_inHostCallback)
			fireSpriteQueueCallbackMsg(sprite, _queueCommandSizeTable[recordOpcode]);

		finished = false;
		break;

	case kSprV1_2_4OpHostEventPayload:
		finished = fireSpriteQueueCallbackMsg(sprite, readQueueField(command + 2));
		break;

	case kSprV1_2_4OpMovieFrame:
		if (_engine->_version >= kVersionV1_2_7)
			setSpriteActive(sprite, 1, false);

		finished = tickMovieFrameRecord(sprite);
		break;

	default:
		break;
	}

	return finished;
}

bool SpriteLibrary_v1_2_4::tickMultiCelRecord(uint16 sprite) {
	SpriteObject_v1_2 *object = findSprite(sprite, "tickMultiCelRecord");
	if (!object)
		return false;

	uint32 now = engine()->getEngineMillis();
	if (now < object->frameDue)
		return false;

	byte *command = object->queueCurrent;

	uint16 intervalOffset = 0x0A;
	uint16 doneOffset = 0x0C;
	uint16 countOffset = 0x0E;
	uint16 celsOffset = 2;
	if (_engine->_version >= kVersionV2_0) {
		intervalOffset = 2;
		doneOffset = 6;
		countOffset = 4;
		celsOffset = (_engine->_version >= kVersionV2_0_2) ? 0x0A : 8;
	} else if (_engine->_version >= kVersionV1_2_7_1) {
		intervalOffset = 2;
		doneOffset = 4;
		countOffset = 6;
		celsOffset = 8;
	}

	if (_engine->is32Bit()) {
		doneOffset = 0x0A;
		countOffset = 6;
		celsOffset = 0x0E;
	}

	bool done;
	if (_engine->_version >= kVersionV2_0_2)
		done = (command[doneOffset] != 0);
	else if (_engine->_version >= kVersionV2_0)
		done = ((command[doneOffset] & 0x01) != 0);
	else if (_engine->_version >= kVersionV1_2_6)
		done = (READ_LE_UINT16(command + doneOffset) != 0);
	else
		done = (command[doneOffset] != 0);

	if (done)
		return true;

	int32 interval = readQueueField(command + intervalOffset);
	if (interval != (_engine->is32Bit() ? TG_SPR_V2_0_6_INTERVAL_KEEP : TG_SPR_V1_2_INTERVAL_KEEP)) {
		byte intervalVariable = 0;
		if (_engine->is32Bit())
			intervalVariable = command[0x0B];
		else if (_engine->_version >= kVersionV2_0_2)
			intervalVariable = command[7];
		else if (_engine->_version >= kVersionV2_0)
			intervalVariable = command[doneOffset] & 0x02;

		object->frameInterval = (_engine->_version >= kVersionV1_2_4) ? decodeOperand(interval, intervalVariable) : interval;
	}

	if (object->timingMode == 0 || object->frameDue == 0)
		object->frameDue = now;

	object->frameDue += object->frameInterval;

	Common::Rect32 refreshBox = object->boundingBox;
	if (!object->parts)
		object->parts = SpritePartBlockPtr(new SpritePartBlock());

	uint32 count;
	if (_engine->_version >= kVersionV1_2_6)
		count = readQueueField(command + countOffset);
	else
		count = command[0x0D];

	byte variableMask = 0;
	if (_engine->_version >= kVersionV2_0) {
		if (_engine->is32Bit())
			variableMask = command[0x0D];
		else
			variableMask = (_engine->_version >= kVersionV2_0_2) ? command[9] : command[7];

		int32 room = (int32)((object->queueEnd - command - celsOffset) / queueFieldSize());
		if (_engine->is32Bit() && room < 0)
			room = 0;

		uint32 available = _engine->wrapSize(room);
		if (count > available) {
			warning("SpriteLibrary_v1_2_4::tickMultiCelRecord(): %u cels are beyond the end of the queue", count);
			count = available;
		}
	} else if (count > TG_SPR_V1_2_NUM_SPRITE_PARTS) {
		warning("SpriteLibrary_v1_2_4::tickMultiCelRecord(): %u parts do not fit in the part block", count);
		count = TG_SPR_V1_2_NUM_SPRITE_PARTS;
	}

	byte *newFrames[TG_SPR_V1_2_NUM_SPRITE_PARTS];
	uint16 newCount = 0;

	for (uint32 i = 0; i < count; i++) {
		int32 value = readQueueField(command + celsOffset + queueFieldSize() * i);
		if (_engine->_version != kVersionV1_2_3_2)
			value = decodeOperand(value, variableMask & 0x01);

		variableMask >>= 1;

		uint32 index = _engine->wrapSize(value);
		if (_engine->_version >= kVersionV1_2_4 && index == (uint32)_engine->wrapSize(-1))
			continue;

		if (object->frames.size() <= index)
			return true;

		byte *frame = object->frames[index];
		if (!frame) {
			frame = getCelBitmap(object->frameIds[index], sprite);

			object = findSprite(sprite, "tickMultiCelRecord");
			if (!object)
				return false;
		}

		if (!frame)
			return true;

		if (_engine->_version >= kVersionV2_0 && newCount >= TG_SPR_V2_0_NUM_SPRITE_PARTS) {
			warning("SpriteLibrary_v1_2_4::tickMultiCelRecord(): the cels do not fit in the %d parts of the part block", TG_SPR_V2_0_NUM_SPRITE_PARTS);
			break;
		}

		newFrames[newCount] = frame;
		newCount++;
	}

	bool layoutValid = (object->multipartValid && object->partCount == newCount);
	uint16 unchanged = 0;

	if (layoutValid) {
		for (uint16 i = 0; i < newCount; i++)
			_oldPartBoxes[i] = object->parts->parts[i].box;
	}

	for (uint16 i = 0; i < newCount; i++) {
		if (layoutValid && object->parts->parts[i].frame == newFrames[i]) {
			unchanged++;
			continue;
		}

		object->parts->parts[i].frame = newFrames[i];
		layoutValid = false;
	}

	if (object->partCount != newCount)
		object->partCount = (byte)newCount;
	else
		layoutValid = (unchanged != 0);

	recomputeCelBoxArray(sprite);

	uint16 changedParts = 1;
	if (!layoutValid) {
		object->useUnionRefresh = intersectRectLocal(refreshBox, object->boundingBox, refreshBox);
	} else {
		changedParts = (uint16)(newCount - unchanged);
		for (uint16 i = unchanged; i < newCount; i++) {
			if (i == unchanged)
				refreshBox = _oldPartBoxes[i];
			else
				unionRectLocal(refreshBox, _oldPartBoxes[i], refreshBox);

			unionRectLocal(refreshBox, object->parts->parts[i].box, refreshBox);
		}
	}

	object->multipartValid = true;
	object->visible = true;
	if (_engine->_version >= kVersionV2_0_2)
		command[doneOffset] = 1;
	else if (_engine->_version >= kVersionV2_0)
		command[doneOffset] |= 0x01;
	else if (_engine->_version >= kVersionV1_2_6)
		WRITE_LE_UINT16(command + doneOffset, 1);
	else
		command[doneOffset] = 1;

	object->framePending = false;

	if (object->notifyOnFrame)
		notifySpriteFrameChange(sprite);

	if (layoutValid) {
		renderRect(refreshBox);

		object = lookupSprite(sprite);
		if (object) {
			object->previousBox = object->boundingBox;
			object->previousValid = true;
		}
	} else if (changedParts != 0) {
		renderSpriteToSurface(sprite);
	}

	object = lookupSprite(sprite);
	return !object || object->frameInterval == 0;
}

} // End of namespace Topgun
