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
#include "common/events.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "topgun/display.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

void TopgunEngine_v1_2::o_setScriptTimer(const byte *record) {
	uint32 delay;
	bool wordDelay = (record[0x0A] != 0);
	uint16 repeatOffset = 0x0B;

	if (_version >= kVersionV2_0 && _version < kVersionV2_0_2)
		wordDelay = ((record[0x0A] & 1) != 0);

	if (_version >= kVersionV2_0_2)
		repeatOffset = 0x0D;

	if (is32Bit()) {
		repeatOffset = 0x11;
		delay = READ_LE_UINT32(record + 0x0A);
	} else if (wordDelay) {
		delay = operandValue(READ_LE_UINT16(record + 6));
	} else {
		delay = READ_LE_UINT32(record + 6);
	}

	int32 id = readResourceField(record + 2);
	uint16 index = 0;

	if (_numScheduledTimers != 0) {
		do {
			if (_scheduledTimers[index].id == id)
				break;

			index++;
		} while (index < _numScheduledTimers);
	}

	if (index >= TG_HOST_V1_2_MAX_SCHEDULED_TIMERS) {
		if (is32Bit()) {
			if (static_cast<TopgunEngine_v1_2_4 *>(this)->_debugMode) {
				warning("TopgunEngine_v1_2::o_setScriptTimer(): there is no room for the timer %d", id);
				fatalError(116, "Internal program error: Out of timers.");
			} else {
				showFatalErrorCodeBox(1003);
			}
		} else if (_version >= kVersionV1_2_6) {
			fatalError(116, "Out of timers.");
		}

		return;
	}

	if (_numScheduledTimers == index)
		_numScheduledTimers++;

	ScheduledTimer_v1_2 &timer = _scheduledTimers[index];

	timer.id = id;
	timer.delay = delay;
	timer.expiry = getEngineMillis() + delay;
	timer.script = readResourceField(record + 2 + scriptFieldSize());
	timer.repeat = record[repeatOffset];
}

void TopgunEngine_v1_2::o_cancelScriptTimer(const byte *record) {
	if (_version >= kVersionV1_2_3_1 && record[2 + scriptFieldSize()] != 0) {
		_numScheduledTimers = 0;
		return;
	}

	int32 id = readResourceField(record + 2);
	uint16 index = 0;

	if (_numScheduledTimers != 0) {
		do {
			if (_scheduledTimers[index].id == id)
				break;

			index++;
		} while (index < _numScheduledTimers);
	}

	if (_numScheduledTimers != index)
		removeScheduledTimer(index);
}

uint16 TopgunEngine_v1_2::removeScheduledTimer(uint16 index) {
	_numScheduledTimers--;

	for (uint16 i = index; i < _numScheduledTimers; i++)
		_scheduledTimers[i] = _scheduledTimers[i + 1];

	if (_version >= kVersionV1_2_3_2) {
		if ((int16)index <= _scheduledTimerIndex)
			_scheduledTimerIndex--;

		return index;
	}

	if (_numScheduledTimers > index)
		index--;

	return index;
}

void TopgunEngine_v1_2::serviceScheduledMsgTimerQueue() {
	uint16 index = 0;

	if (_version >= kVersionV1_2_3_2) {
		if (_timersPaused)
			return;

		_scheduledTimerIndex = 0;
	}

	if (_numScheduledTimers == 0)
		return;

	do {
		if (_version >= kVersionV1_2_3_2)
			index = (uint16)_scheduledTimerIndex;

		ScheduledTimer_v1_2 &timer = _scheduledTimers[index];

		if (timer.expiry <= getEngineMillis()) {
			int32 script = timer.script;

			if (timer.repeat != 0)
				timer.expiry = getEngineMillis() + timer.delay;
			else
				index = removeScheduledTimer(index);

			if (_version >= kVersionV1_2_3_1)
				runScriptResource(script);
			else
				postRunScript(script, 0, 0);
		}

		if (_version >= kVersionV1_2_3_2)
			_scheduledTimerIndex++;
		else
			index++;
	} while ((_version >= kVersionV1_2_3_2) ? ((uint16)_scheduledTimerIndex < _numScheduledTimers) : (index < _numScheduledTimers));
}

bool TopgunEngine_v1_2::o_addCollisionPair(const byte *record) {
	addCollisionPair(record);
	return true;
}

bool TopgunEngine_v1_2::appendCollisionPair() {
	uint16 maxPairs = TG_HOST_V1_2_MAX_COLLISION_PAIRS;

	if (_version >= kVersionV1_2_4)
		maxPairs = TG_INPUT_V1_2_4_MAX_COLLISION_PAIRS;
	else if (_version >= kVersionV1_2_1)
		maxPairs = TG_HOST_V1_2_1_MAX_COLLISION_PAIRS;

	if (is32Bit())
		maxPairs = TG_INPUT_V2_0_6_MAX_COLLISION_PAIRS;

	if (_numCollisionPairs >= maxPairs)
		return false;

	if (_numCollisionPairs < _collisionPairs.size())
		_collisionPairs[_numCollisionPairs] = CollisionPair_v1_2();
	else
		_collisionPairs.push_back(CollisionPair_v1_2());

	_numCollisionPairs++;
	return true;
}

bool TopgunEngine_v1_2::addCollisionPair(const byte *record) {
	uint16 literalBias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	uint16 clearOffset = 0x0D;
	uint16 repeatOffset = 0x0C;
	uint16 invisibleOffset = 0x0E;
	uint16 sameLevelOffset = 0x10;

	if (_version >= kVersionV2_0_2) {
		clearOffset = 0x0C;
		repeatOffset = 0x10;
		invisibleOffset = 0x0D;
		sameLevelOffset = 0x0F;
	}

	if (is32Bit()) {
		clearOffset = 0x16;
		repeatOffset = 0x1A;
		invisibleOffset = 0x17;
		sameLevelOffset = 0x19;
	}

	uint16 fieldSize = scriptFieldSize();

	if (_version >= kVersionV1_2_3_1 && record[clearOffset] != 0) {
		_numCollisionPairs = 0;
		return true;
	}

	if (_version >= kVersionV1_2_4) {
		TopgunEngine_v1_2_4 *newer = static_cast<TopgunEngine_v1_2_4 *>(this);

		uint16 spriteType = kResV1_2_4Sprite;
		if (_version >= kVersionV2_0_1)
			spriteType = kResV2_0_1Sprite;
		else if (_version >= kVersionV1_2_12)
			spriteType = kResV1_2_12Sprite;
		else if (_version >= kVersionV1_2_6)
			spriteType = kResV1_2_6Sprite;

		if (!newer->validateResourceType(readResourceField(record + 2), spriteType))
			return false;

		if (!newer->validateResourceType(readResourceField(record + 2 + fieldSize), spriteType))
			return false;
	}

	int32 first = wrapValue(operandValue(readResourceField(record + 2)) - literalBias);
	int32 second = wrapValue(operandValue(readResourceField(record + 2 + fieldSize)) - literalBias);
	byte allowInvisibleFirst = 0;
	byte allowInvisibleSecond = 0;

	if (_version >= kVersionV1_2_3_2) {
		allowInvisibleFirst = record[invisibleOffset];
		allowInvisibleSecond = record[invisibleOffset + 1];
	}

	if (_version >= kVersionV1_2_3_1 && (uint32)second < (uint32)first) {
		int32 swap = first;
		first = second;
		second = swap;

		byte swapFlag = allowInvisibleFirst;
		allowInvisibleFirst = allowInvisibleSecond;
		allowInvisibleSecond = swapFlag;
	}

	uint16 index = 0;

	if (_numCollisionPairs != 0) {
		do {
			if (_collisionPairs[index].first == first && _collisionPairs[index].second == second)
				break;

			index++;
		} while (index < _numCollisionPairs);
	}

	if (index >= _numCollisionPairs) {
		if (!appendCollisionPair())
			return false;

		index = _numCollisionPairs - 1;
	}

	int32 script = 0;
	if (readResourceField(record + 2 + 2 * fieldSize) != 0)
		script = operandValue(readResourceField(record + 2 + 2 * fieldSize));

	if (script == 0) {
		removeCollisionPair(index);
		return true;
	}

	CollisionPair_v1_2 &pair = _collisionPairs[index];

	pair.first = first;
	pair.second = second;
	pair.script = wrapValue(script - literalBias);

	if (readResourceField(record + 2 + 3 * fieldSize) != 0)
		pair.argument1 = wrapValue(operandValue(readResourceField(record + 2 + 3 * fieldSize)) - literalBias);
	else
		pair.argument1 = 0;

	if (readResourceField(record + 2 + 4 * fieldSize) != 0)
		pair.argument2 = wrapValue(operandValue(readResourceField(record + 2 + 4 * fieldSize)) - literalBias);
	else
		pair.argument2 = 0;

	pair.repeat = record[repeatOffset];

	if (_version >= kVersionV1_2_3_2) {
		pair.allowInvisibleFirst = allowInvisibleFirst;
		pair.allowInvisibleSecond = allowInvisibleSecond;

		if (_version >= kVersionV1_2_4)
			pair.sameLevelOnly = record[sameLevelOffset];
	}

	return true;
}

uint16 TopgunEngine_v1_2::removeCollisionPair(uint16 index) {
	if (_numCollisionPairs <= index)
		return 0;

	_numCollisionPairs--;

	for (uint16 i = index; i < _numCollisionPairs; i++)
		_collisionPairs[i] = _collisionPairs[i + 1];

	if (_numCollisionPairs > index)
		index--;

	return index;
}

void TopgunEngine_v1_2::serviceCollisionPairs() {
	uint16 index = 0;

	if (_numCollisionPairs == 0)
		return;

	do {
		const CollisionPair_v1_2 &pair = _collisionPairs[index];
		int32 firstIndex = operandValue(pair.first);
		int32 secondIndex = operandValue(pair.second);

		if (isRecordIndexValid(firstIndex, "serviceCollisionPairs") && isRecordIndexValid(secondIndex, "serviceCollisionPairs")) {
			uint16 firstSprite = _records[firstIndex].handle;
			uint16 secondSprite = _records[secondIndex].handle;
			bool hit = false;

			if (firstSprite != 0 && secondSprite != 0) {
				if (_version >= kVersionV1_2_3_1)
					hit = (static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteHitDetect(firstSprite, secondSprite, 0, 0, 0) != 0);
				else
					hit = (spriteLib()->spriteHitDetect(firstSprite, secondSprite) != 0);
			}

			if (hit) {
				int32 script = pair.script;
				int32 argument1 = pair.argument1;
				int32 argument2 = pair.argument2;

				if (pair.repeat == 0)
					index = removeCollisionPair(index);

				postRunScript(script, argument1, argument2);
			}
		}

		index++;
	} while (index < _numCollisionPairs);
}

uint16 TopgunEngine_v1_2::removeNativeTimer(uint16 index) {
	_numNativeTimers--;

	for (uint16 i = index; i < _numNativeTimers; i++)
		_nativeTimers[i] = _nativeTimers[i + 1];

	if (_numNativeTimers > index)
		index--;

	return index;
}

void TopgunEngine_v1_2::findNativeTimer(uint16 id) {
	uint16 index = 0;

	if (_numNativeTimers != 0) {
		do {
			if (_nativeTimers[index].id == id)
				break;

			index++;
		} while (index < _numNativeTimers);
	}

	if (_numNativeTimers != index)
		removeNativeTimer(index);
}

void TopgunEngine_v1_2::addNativeTimer(uint16 id, uint32 interval, uint16 proc, byte repeat) {
	uint16 index = 0;

	if (_numNativeTimers != 0) {
		do {
			if (_nativeTimers[index].id == id)
				break;

			index++;
		} while (index < _numNativeTimers);
	}

	if (index >= TG_INPUT_V1_2_3_MAX_NATIVE_TIMERS) {
		if (is32Bit()) {
			if (static_cast<TopgunEngine_v1_2_4 *>(this)->_debugMode) {
				warning("TopgunEngine_v1_2::addNativeTimer(): there is no room for the timer %d", id);
				fatalError(116, "Internal program error: Out of timers.");
			} else {
				showFatalErrorCodeBox(1003);
			}
		} else if (_version >= kVersionV1_2_6) {
			fatalError(116, "Out of timers.");
		}

		return;
	}

	if (_numNativeTimers == index)
		_numNativeTimers++;

	NativeTimer_v1_2_4 &timer = _nativeTimers[index];

	timer.id = id;
	timer.interval = interval;
	timer.expiry = getEngineMillis() + interval;
	timer.proc = proc;
	timer.repeat = repeat;
}

void TopgunEngine_v1_2::serviceNativeTimerQueue() {
	if (_timersPaused)
		return;

	uint16 index = 0;

	if (_numNativeTimers == 0)
		return;

	do {
		NativeTimer_v1_2_4 &timer = _nativeTimers[index];

		if (timer.expiry <= getEngineMillis()) {
			uint16 proc = timer.proc;
			uint16 id = timer.id;

			if (timer.repeat != 0)
				timer.expiry = getEngineMillis() + timer.interval;
			else
				index = removeNativeTimer(index);

			// Bug in the original: the callback and its argument are read after the removal, from the entry at the new index
			if (_version < kVersionV1_2_3_1) {
				if (index < TG_INPUT_V1_2_3_MAX_NATIVE_TIMERS) {
					proc = _nativeTimers[index].proc;
					id = _nativeTimers[index].id;
				} else {
					warning("TopgunEngine_v1_2::serviceNativeTimerQueue(): the original reads the callback before the first timer");
					proc = 0;
				}
			}

			if (proc == kNativeTimerV1_2_4ComboHistory)
				comboHistoryTimeoutCallback((byte)id);
			else if (proc == kNativeTimerV1_2_4KeyRelease)
				keyReleaseDelayTimerCallback((byte)id);
		}

		index++;
	} while (index < _numNativeTimers);
}

uint16 TopgunEngine_v1_2_4::builtinPauseTimers(uint16 flag) {
	uint32 now = getEngineMillis();

	_timersPaused = ((byte)flag != 0);

	if (_timersPaused) {
		_timersPausedAt = now;
		return 109;
	}

	uint32 elapsed = now - _timersPausedAt;

	for (uint16 i = 0; i < _numScheduledTimers; i++)
		_scheduledTimers[i].expiry += elapsed;

	for (uint16 i = 0; i < _numNativeTimers; i++)
		_nativeTimers[i].expiry += elapsed;

	return 109;
}

void TopgunEngine_v1_2_4::serviceCollisionPairs() {
	uint16 index = 0;
	uint16 pairIndex = 0;

	if (_numCollisionPairs == 0)
		return;

	do {
		// Bug in the original: after a removal, a pair is either read twice or skipped
		if (_version < kVersionV1_2_4)
			pairIndex = index;

		if (pairIndex < _numCollisionPairs) {
			const CollisionPair_v1_2 &pair = _collisionPairs[pairIndex];
			int32 firstIndex = operandValue(pair.first);
			int32 secondIndex = operandValue(pair.second);

			if (isRecordIndexValid(firstIndex, "serviceCollisionPairs") && isRecordIndexValid(secondIndex, "serviceCollisionPairs")) {
				uint16 firstSprite = _records[firstIndex].handle;
				uint16 secondSprite = _records[secondIndex].handle;

				if (firstSprite != 0 && secondSprite != 0 && spriteLib()->spriteHitDetect(firstSprite, secondSprite, pair.allowInvisibleFirst, pair.allowInvisibleSecond, pair.sameLevelOnly) != 0) {
					int32 script = pair.script;
					int32 argument1 = pair.argument1;
					int32 argument2 = pair.argument2;

					if (pair.repeat == 0)
						index = removeCollisionPair(index);

					if (!enqueuePostedScriptRun(script, argument1, argument2))
						return;
				}
			}
		}

		pairIndex++;
		index++;
	} while (index < _numCollisionPairs);
}

} // End of namespace Topgun
