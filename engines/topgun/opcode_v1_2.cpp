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

#include "common/debug.h"
#include "common/endian.h"
#include "common/str.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "topgun/display.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

bool TopgunEngine_v1_2::o_callScript(const byte *record) {
	if (_version >= kVersionV1_2_3) {
		uint16 script = READ_LE_UINT16(record + 2);
		byte frameSlots = record[4];
		byte count = record[5];

		if (_version >= kVersionV1_2_3_2)
			script = (uint16)(operandValue(script) - TG_HOST_V1_2_4_LITERAL_BIAS);
		else if (_version >= kVersionV1_2_3_1)
			script = (uint16)(operandValue(script) - TG_HOST_V1_2_LITERAL_BIAS);

		if (count != 0) {
			int32 destination = (int32)_argumentFrame - frameSlots;

			for (byte i = 0; i < count; i++) {
				uint16 value = operandValue(READ_LE_UINT16(record + TG_SCRIPT_V1_2_3_CALL_HEADER_SIZE + 2 * i));

				if (destination - i < 0) {
					warning("TopgunEngine_v1_2::o_callScript(): argument slot %d is out of range", i);
					continue;
				}

				_variableTable.words[destination - i] = value;
			}
		}

		_argumentFrame -= frameSlots;
		bool result = runScriptResource(script);
		_argumentFrame += frameSlots;

		return result;
	}

	if (_version >= kVersionV1_2_1) {
		uint16 saved[TG_SCRIPT_V1_2_1_ARGUMENT_FRAME_SIZE];
		uint16 frame = TG_SCRIPT_V1_2_1_ARGUMENT_FRAME_VARIABLE;

		if (_version >= kVersionV1_2_2)
			frame = TG_SCRIPT_V1_2_2_ARGUMENT_FRAME_VARIABLE;

		memcpy(saved, &_variableTable.words[frame], sizeof(saved));

		for (uint16 i = 0; i < record[4]; i++)
			_variableTable.words[frame + i] = operandValue(READ_LE_UINT16(record + TG_SCRIPT_V1_2_CALL_HEADER_SIZE + 2 * i));

		bool result = runScriptResource(READ_LE_UINT16(record + 2));

		memcpy(&_variableTable.words[frame], saved, sizeof(saved));
		return result;
	}

	if (record[4] == 0)
		return runScriptResource(READ_LE_UINT16(record + 2));

	uint16 savedCount = _scriptArgCount;

	if (!pushScriptArguments(record[4], record + TG_SCRIPT_V1_2_CALL_HEADER_SIZE))
		return false;

	bool result = runScriptResource(READ_LE_UINT16(record + 2));

	_scriptArgCount = savedCount;
	if (savedCount != 0)
		popScriptArguments();

	return result;
}

bool TopgunEngine_v1_2::o_setSpriteQueue(int32 sprite, int32 data, bool flag) {
	sprite = wrapValue(sprite);
	data = wrapValue(data);

	uint16 spriteType = kResV1_2Sprite;
	uint16 queueType = kResV1_2SpriteQueue;

	if (_version >= kVersionV2_0_1) {
		spriteType = kResV2_0_1Sprite;
		queueType = kResV2_0_1SpriteQueueData;
	} else if (_version >= kVersionV1_2_12) {
		spriteType = kResV1_2_12Sprite;
		queueType = kResV1_2_12SpriteQueueData;
	} else if (_version >= kVersionV1_2_6) {
		spriteType = kResV1_2_6Sprite;
		queueType = kResV1_2_6SpriteQueueData;
	} else if (_version >= kVersionV1_2_3_1) {
		spriteType = kResV1_2_4Sprite;
		queueType = kResV1_2_4SpriteQueueData;
	} else if (_version >= kVersionV1_2_3) {
		spriteType = kResV1_2_3Sprite;
		queueType = kResV1_2_3SpriteQueueData;
	} else if (_version >= kVersionV1_2_1) {
		queueType = kResV1_2_1SpriteQueueData;
	}

	if (_version >= kVersionV2_0_3 && sprite == 0)
		return false;

	if (data == 0) {
		bool loaded;

		if (_version == kVersionV1_2_2 || _version >= kVersionV1_2_3_1)
			loaded = isResourceObjectLoaded(sprite, spriteType);
		else
			loaded = isResourceObjectLoaded(sprite);

		if (!loaded)
			return true;
	}

	if (!validateAndGetResourceByType(sprite, spriteType))
		return false;

	int32 index = operandValue(sprite);
	if (!isRecordIndexValid(index, "o_setSpriteQueue"))
		return false;

	uint16 handle = _records[index].handle;

	if (handle != 0 && flag)
		spriteLib()->spriteHide(handle, true);

	if (data == 0) {
		spriteLib()->spriteEmptyQueue(handle);
		return true;
	}

	if (!validateAndGetResourceByType(data, queueType))
		return false;

	int32 dataIndex = operandValue(data);
	if (!isRecordIndexValid(dataIndex, "o_setSpriteQueue"))
		return false;

	uint16 tag = 0;
	if (_version == kVersionV1_2_3_3)
		tag = (uint16)(dataIndex - TG_HOST_V1_2_4_LITERAL_BIAS);

	spriteLib()->spriteSetQueue(handle, _records[dataIndex].data, wrapValue(_records[dataIndex].size), tag);
	return true;
}

bool TopgunEngine_v1_2::o_playWave(int32 waveId, const byte *params) {
	uint16 waveType = kResV1_2Wave;
	if (_version >= kVersionV1_2_3_1)
		waveType = kResV1_2_4Wave;
	else if (_version >= kVersionV1_2_1)
		waveType = kResV1_2_1Wave;

	if (validateAndGetResourceByType(waveId, waveType)) {
		int32 index = operandValue(waveId);

		if (isRecordIndexValid(index, "o_playWave"))
			audioLib()->audioPlayWave(_records[index].handle, params);
	}

	return true;
}

void TopgunEngine_v1_2::o_playCDTrack(uint16 track) {
	_cdAudioPlaying = ((byte)audioLib()->audioPlayCdTrack((byte)track) != 0);
}

void TopgunEngine_v1_2::o_stopCD() {
	if (_cdAudioPlaying)
		_cdAudioPlaying = ((byte)audioLib()->audioStopCd() != 0);
}

void TopgunEngine_v1_2::o_stopWave(int32 waveId, const byte *block) {
	if (waveId == 0) {
		if (_version >= kVersionV1_2_3_1)
			audioLib()->audioStopWave(0, block);
		else
			audioLib()->audioStopAllWaves(block);

		return;
	}

	if (_version >= kVersionV1_2_3_1) {
		uint16 waveType = kResV1_2_4Wave;
		if (_version >= kVersionV2_0_1)
			waveType = kResV2_0_1Wave;
		else if (_version >= kVersionV1_2_6)
			waveType = kResV1_2_6Wave;

		if (!isResourceObjectLoaded(waveId, waveType))
			return;
	}

	int32 index = operandValue(waveId);
	if (!isRecordIndexValid(index, "o_stopWave"))
		return;

	uint16 handle = _records[index].handle;
	if (handle != 0)
		audioLib()->audioStopWave(handle, block);
}

void TopgunEngine_v1_2::o_arithmetic(const byte *record) {
	uint16 destination = READ_LE_UINT16(record + 2);
	int32 accumulator = (int16)operandValue(destination);
	uint16 count = READ_LE_UINT16(record + 4);

	for (uint16 i = 0; i < count; i++)
		accumulator = applyArithmeticOperand(accumulator, record + TG_SCRIPT_V1_2_ARITHMETIC_OPERANDS_OFFSET + i * TG_SCRIPT_V1_2_ARITHMETIC_OPERAND_SIZE);

	writeVariable(destination, (uint16)accumulator);
}

bool TopgunEngine_v1_2::o_conditionalRunScript(const byte *record, int32 &size) {
	uint16 operandA = operandValue(READ_LE_UINT16(record + 7));
	uint16 operandB = operandValue(READ_LE_UINT16(record + 9));
	bool hit = evaluateCondition(record[0x0B], operandA, operandB);
	uint16 script;

	size = TG_SCRIPT_V1_2_CONDITIONAL_SIZE;

	if (hit) {
		script = READ_LE_UINT16(record + 2);
	} else {
		if (record[6] == 0)
			return true;

		script = READ_LE_UINT16(record + 4);
	}

	if (script == 0) {
		size = 0;
		return true;
	}

	return runScriptResource(script);
}

int32 TopgunEngine_v1_2::o_conditionalSkip(const byte *record) {
	uint16 operandA = operandValue(READ_LE_UINT16(record + 4));
	uint16 operandB = operandValue(READ_LE_UINT16(record + 6));

	if (evaluateCondition(record[8], operandA, operandB))
		return TG_SCRIPT_V1_2_SKIP_TAKEN_SIZE;

	return READ_LE_UINT16(record + 2);
}

void TopgunEngine_v1_2::o_gotoScene(const byte *record) {
	if (record[0x10] != 0 && _previousSceneIndex == _currentSceneIndex) {
		postMessage(kMsgClose, 1, 0);
		return;
	}

	_postSceneEndEnabled = (record[0x0F] != 0);

	_gotoRecord.opcode = READ_LE_UINT16(record);
	memcpy(_gotoRecord.name, record + 2, sizeof(_gotoRecord.name));
	_gotoRecord.releaseSceneSprite = record[0x0F];

	if (record[0x10] != 0) {
		if (_previousSceneIndex < _sceneEntries.size())
			memcpy(_gotoRecord.name, _sceneEntries[_previousSceneIndex].name, sizeof(_gotoRecord.name));
		else
			warning("TopgunEngine_v1_2::o_gotoScene(): scene index %d is out of range", _previousSceneIndex);
	}

	if (record[0x0F] != 0)
		destroySceneMainObjects(_releaseOnPalette);

	audioLib()->audioClearNotifications();
	postMessage(kMsgV1_2GotoScene, 0, 0);

	for (uint16 i = 0; i < TG_HOST_V1_2_KEY_TABLE_SIZE; i++)
		_keyTable[i] = KeyEntry_v1_2();

	_dragSpriteId = 0;
}

bool TopgunEngine_v1_2::o_randomRunScript(byte *record) {
	if (record[0x10] != 0) {
		uint16 listId = READ_LE_UINT16(record + 4);
		uint16 count = countScriptListEntries(listId);
		if (count == 0)
			return false;

		uint16 pick = getRandom15Bit() % count;

		if (record[3] == pick) {
			pick++;

			if (pick >= count)
				pick = 0;
		}

		record[3] = (byte)pick;
		return runScriptListEntry(listId, (int16)pick);
	}

	uint16 count = record[2];
	if (count == 0) {
		warning("TopgunEngine_v1_2::o_randomRunScript(): the record has no scripts");
		return true;
	}

	uint16 pick = getRandom15Bit() % count;

	if (record[3] == pick) {
		pick++;

		if (pick >= count)
			pick = 0;
	}

	record[3] = (byte)pick;

	if (pick >= TG_SCRIPT_V1_2_NUM_SCRIPT_CHOICES) {
		warning("TopgunEngine_v1_2::o_randomRunScript(): script index %d is out of range", pick);
		return true;
	}

	return runScriptResource(READ_LE_UINT16(record + 4 + 2 * pick));
}

bool TopgunEngine_v1_2::o_roundRobinRunScript(byte *record) {
	if (record[0x10] != 0) {
		uint16 listId = READ_LE_UINT16(record + 4);
		uint16 count = countScriptListEntries(listId);
		if (count == 0)
			return false;

		uint16 current = record[3];

		record[3]++;
		if (record[3] >= count)
			record[3] = 0;

		return runScriptListEntry(listId, (int16)current);
	}

	if (record[2] <= record[3])
		record[3] = 0;

	if (record[3] >= TG_SCRIPT_V1_2_NUM_SCRIPT_CHOICES) {
		warning("TopgunEngine_v1_2::o_roundRobinRunScript(): script index %d is out of range", record[3]);
		return false;
	}

	uint16 id = READ_LE_UINT16(record + 4 + 2 * record[3]);

	uint16 scriptType = kResV1_2Script;
	if (_version >= kVersionV1_2_3_1)
		scriptType = kResV1_2_4Script;
	else if (_version >= kVersionV1_2_3)
		scriptType = kResV1_2_3Script;

	if (!validateAndGetResourceByType(id, scriptType))
		return false;

	uint16 index = operandValue(id);
	if (!isRecordIndexValid(index, "o_roundRobinRunScript"))
		return false;

	const byte *nested = _records[index].data;

	if (READ_LE_UINT16(nested) != TG_SCRIPT_V1_2_ROUND_ROBIN_NESTED_OPCODE || nested[2] == nested[3])
		record[3]++;

	return runScriptResource(id);
}

void TopgunEngine_v1_2::o_stopSprite(const byte *record) {
	int32 index = operandValue(readResourceField(record + 2));
	if (!isRecordIndexValid(index, "o_stopSprite"))
		return;

	uint16 sprite = _records[index].handle;
	if (sprite == 0)
		return;

	if (_version >= kVersionV1_2_4)
		static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteBreakLoops(sprite, record[2 + scriptFieldSize()]);
	else
		spriteLib()->spriteBreakLoops(sprite);
}

void TopgunEngine_v1_2::o_debugString(const byte *record) {
	const char *text = getStringFromId(readResourceField(record + 2 + scriptFieldSize()));
	if (!text)
		return;

	FormatArgument_v1_2 argument;
	argument.value = operandValue(readResourceField(record + 2));

	debugC(kDebugScript, "%s", formatWindowsString(text, &argument, 1).c_str());
}

void TopgunEngine_v1_2::o_setSpriteLevel(int32 spriteId, int32 level) {
	spriteId = wrapValue(spriteId);
	level = wrapValue(level);

	if (_version >= kVersionV1_2_1) {
		bool loaded;

		if (_version >= kVersionV1_2_3_1) {
			uint16 spriteType = kResV1_2_4Sprite;
			if (_version >= kVersionV2_0_1)
				spriteType = kResV2_0_1Sprite;
			else if (_version >= kVersionV1_2_12)
				spriteType = kResV1_2_12Sprite;
			else if (_version >= kVersionV1_2_6)
				spriteType = kResV1_2_6Sprite;

			loaded = isResourceObjectLoaded(spriteId, spriteType);
		} else if (_version == kVersionV1_2_2) {
			loaded = isResourceObjectLoaded(spriteId, kResV1_2_1Sprite);
		} else {
			loaded = isResourceObjectLoaded(spriteId);
		}

		if (!loaded)
			return;

		int32 loadedIndex = operandValue(spriteId);
		if (!isRecordIndexValid(loadedIndex, "o_setSpriteLevel"))
			return;

		if (_version >= kVersionV1_2_3_1)
			level = operandValue(level);

		spriteLib()->spriteSetLevel(_records[loadedIndex].handle, signedValue(level));
		return;
	}

	if (!validateAndGetResourceByType(spriteId, kResV1_2Sprite))
		return;

	uint16 index = operandValue(spriteId);
	if (!isRecordIndexValid(index, "o_setSpriteLevel"))
		return;

	spriteLib()->spriteSetTopMost(_records[index].handle);
}

bool TopgunEngine_v1_2::o_listRunScript(const byte *record) {
	uint16 listId = READ_LE_UINT16(record + 2);
	uint16 count = countScriptListEntries(listId);
	if (count == 0)
		return false;

	uint16 indexVariable = READ_LE_UINT16(record + 6);
	uint16 index = readVariable(indexVariable);
	bool result;

	if (index >= count) {
		if (record[8] != 0)
			result = runScriptResource(READ_LE_UINT16(record + 4));
		else
			result = true;
	} else {
		result = runScriptListEntry(listId, (int16)index);
	}

	if (record[9] != 0) {
		index++;

		if (index >= count)
			index = 0;

		writeVariable(indexVariable, index);
	}

	return result;
}

void TopgunEngine_v1_2::o_moveSprite(const byte *record) {
	bool loaded;

	if (_version >= kVersionV1_2_3_1) {
		uint16 spriteType = kResV1_2_4Sprite;
		if (_version >= kVersionV2_0_1)
			spriteType = kResV2_0_1Sprite;
		else if (_version >= kVersionV1_2_12)
			spriteType = kResV1_2_12Sprite;
		else if (_version >= kVersionV1_2_6)
			spriteType = kResV1_2_6Sprite;

		loaded = isResourceObjectLoaded(readResourceField(record + 2), spriteType);
	} else if (_version == kVersionV1_2_2) {
		loaded = isResourceObjectLoaded(READ_LE_UINT16(record + 2), kResV1_2_1Sprite);
	} else {
		loaded = isResourceObjectLoaded(READ_LE_UINT16(record + 2));
	}

	if (!loaded)
		return;

	int32 deltaX = signedValue(operandValue(readResourceField(record + 2 + scriptFieldSize())));
	int32 deltaY = signedValue(operandValue(readResourceField(record + 2 + 2 * scriptFieldSize())));
	int32 index = operandValue(readResourceField(record + 2));
	if (!isRecordIndexValid(index, "o_moveSprite"))
		return;

	spriteLib()->spriteOffset(_records[index].handle, deltaX, deltaY);
}

void TopgunEngine_v1_2::o_setDisplayZoom(const byte *record) {
	_displayZoomMode = operandValue(readResourceField(record + 2));

	if (signedValue(_displayZoomMode) < 0 || signedValue(_displayZoomMode) > TG_SCRIPT_V1_2_MAX_ZOOM_MODE)
		_displayZoomMode = 0;

	_displayZoomX = operandValue(readResourceField(record + 2 + scriptFieldSize()));
	_displayZoomY = operandValue(readResourceField(record + 2 + 2 * scriptFieldSize()));

	_displayZoomActive = (_displayZoomMode != 0 && !(_displayZoomMode == 1 && _displayZoomX == 0 && _displayZoomY == 0));

	if (spriteLib()->spriteSetZoom(_displayZoomMode, signedValue(_displayZoomX), signedValue(_displayZoomY))) {
		if (_screenBox)
			fillBackground();

		spriteLib()->spritePaint(0);
	}
}

void TopgunEngine_v1_2::o_getSpriteInfo(const byte *record) {
	uint16 index = operandValue(READ_LE_UINT16(record + 2));
	uint16 sprite = 0;

	if (isRecordIndexValid(index, "o_getSpriteInfo"))
		sprite = _records[index].handle;

	int32 x = 0;
	int32 y = 0;

	if (sprite != 0)
		spriteLib()->spriteGetPosition(sprite, x, y);

	writeVariable(READ_LE_UINT16(record + 4), wrapValue(x));
	writeVariable(READ_LE_UINT16(record + 6), wrapValue(y));
}

void TopgunEngine_v1_2::o_setSpriteRect(const byte *record) {
	Common::Rect32 rect;

	rect.left = signedValue(operandValue(readResourceField(record + 2)));
	rect.top = signedValue(operandValue(readResourceField(record + 2 + scriptFieldSize())));
	rect.right = signedValue(operandValue(readResourceField(record + 2 + 2 * scriptFieldSize())));
	rect.bottom = signedValue(operandValue(readResourceField(record + 2 + 3 * scriptFieldSize())));

	spriteLib()->spriteSetClipBox(&rect);
}

void TopgunEngine_v1_2::o_random(const byte *record) {
	if (is32Bit()) {
		int32 first = operandValue(READ_LE_UINT32(record + 6));
		int32 second = operandValue(READ_LE_UINT32(record + 10));

		if (second < first)
			SWAP(first, second);

		uint32 numbers = (uint32)second - (uint32)first + 1;

		if (numbers == 0) {
			warning("TopgunEngine_v1_2::o_random(): the range holds every number");
			return;
		}

		uint32 choice = getRandom15Bit() % numbers;

		if (choice == _lastRandom)
			choice = (choice + 1) % numbers;

		_lastRandom = (uint16)choice;
		writeVariable(READ_LE_UINT32(record + 2), (int32)((uint32)first + choice));
		return;
	}

	int16 low = (int16)operandValue(READ_LE_UINT16(record + 4));
	int16 high = (int16)operandValue(READ_LE_UINT16(record + 6));

	if (high < low) {
		int16 swap = low;
		low = high;
		high = swap;
	}

	uint16 random = getRandom15Bit();
	uint16 range = (uint16)(high - low + 1);
	uint16 pick;

	if (range == 0) {
		warning("TopgunEngine_v1_2::o_random(): the range holds every number");
		pick = random;
	} else {
		pick = random % range;

		if (_lastRandom == pick)
			pick = (uint16)(pick + 1) % range;
	}

	_lastRandom = pick;
	writeVariable(READ_LE_UINT16(record + 2), (uint16)(pick + low));
}

void TopgunEngine_v1_2::o_getKeyState(const byte *record) {
	uint16 key = READ_LE_UINT16(record + 4);
	bool down = (key < TG_HOST_V1_2_KEY_STATE_SIZE && _keyStates[key]);

	writeVariable(READ_LE_UINT16(record + 2), down ? 1 : 0);
}

void TopgunEngine_v1_2::o_getDate(const byte *record) {
	TimeDate date;
	g_system->getTimeAndDate(date);

	uint16 fieldSize = scriptFieldSize();
	int32 variables[4];

	for (uint16 i = 0; i < 4; i++)
		variables[i] = readResourceField(record + 2 + i * fieldSize);

	if (variables[3] != 0)
		writeVariable(variables[3], (uint16)(date.tm_year + 1900));

	if (variables[2] != 0)
		writeVariable(variables[2], (uint16)date.tm_mday);

	if (variables[1] != 0)
		writeVariable(variables[1], (uint16)(date.tm_mon + 1));

	if (variables[0] != 0)
		writeVariable(variables[0], (uint16)date.tm_wday);
}

bool TopgunEngine_v1_2::o_beginTextEdit(const byte *record) {
	int32 id = readResourceField(record + 2);

	if (_version >= kVersionV1_2_1) {
		uint16 type = kResV1_2_1Text;
		if (_version >= kVersionV2_0_1)
			type = kResV2_0_1Text;
		else if (_version >= kVersionV1_2_12)
			type = kResV1_2_12Text;
		else if (_version >= kVersionV1_2_6)
			type = kResV1_2_6Text;
		else if (_version >= kVersionV1_2_3_1)
			type = kResV1_2_4Text;
		else if (_version >= kVersionV1_2_3)
			type = TG_TEXT_V1_2_3_RESOURCE_TYPE;

		// An id of zero only ends the edit that is active
		if (id != 0 && !validateAndGetResourceByType(id, type))
			return false;

		if (_textEditObjectId != 0)
			commitTextEdit(0);

		if (id != 0) {
			if (!beginTextEdit(record))
				return false;

			refreshTextObjectBitmap(getTextObjectFromId(_textEditObjectId));
		}

		return true;
	}

	if (!validateAndGetResourceByType(id, kResV1_2Text))
		return false;

	if (_textEditObjectId != 0)
		commitTextEdit(_textEditObjectId);

	return beginTextEdit(record);
}

void TopgunEngine_v1_2::o_getSpriteRect(const byte *record) {
	if (_version >= kVersionV2_0_1) {
		if (!validateResourceType(readResourceField(record + 2), kResV2_0_1Sprite))
			return;
	} else if (_version >= kVersionV1_2_12) {
		if (!validateResourceType(READ_LE_UINT16(record + 2), kResV1_2_12Sprite))
			return;
	} else if (_version >= kVersionV1_2_6 && !validateResourceType(READ_LE_UINT16(record + 2), kResV1_2_6Sprite)) {
		return;
	}

	int32 index = operandValue(readResourceField(record + 2));
	if (!isRecordIndexValid(index, "o_getSpriteRect"))
		return;

	uint16 sprite = _records[index].handle;
	if (sprite == 0)
		return;

	Common::Rect32 bounds;
	spriteLib()->spriteGetBounds(sprite, bounds);

	uint16 destinations = 4;
	if (_version >= kVersionV2_0)
		destinations = 6;
	if (is32Bit())
		destinations = 8;

	writeVariable(readResourceField(record + destinations), wrapValue(bounds.left));
	writeVariable(readResourceField(record + destinations + scriptFieldSize()), wrapValue(bounds.top));
	writeVariable(readResourceField(record + destinations + 2 * scriptFieldSize()), wrapValue(bounds.right));
	writeVariable(readResourceField(record + destinations + 3 * scriptFieldSize()), wrapValue(bounds.bottom));
}

void TopgunEngine_v1_2::o_formatString(const byte *record) {
	if (isConstantString(readResourceField(record + 2)))
		return;

	uint16 formatOffset = 2 + scriptFieldSize();

	char *destination = getStringFromId(readResourceField(record + 2));
	char *format = getStringFromId(readResourceField(record + formatOffset));
	if (!destination || !format)
		return;

	uint16 countOffset = 6;
	uint16 argumentsOffset = TG_SCRIPT_V1_2_FORMAT_ARGUMENTS_OFFSET;
	uint16 copySize = TG_SCRIPT_V1_2_STRING_COPY_SIZE;

	if (_version >= kVersionV2_0_3) {
		countOffset = TG_SCRIPT_V2_0_3_FORMAT_COUNT;
		argumentsOffset = TG_SCRIPT_V2_0_3_FORMAT_ARGUMENTS_OFFSET;
	}

	if (is32Bit()) {
		countOffset = TG_SCRIPT_V2_0_6_FORMAT_COUNT;
		argumentsOffset = TG_SCRIPT_V2_0_6_FORMAT_ARGUMENTS_OFFSET;
		copySize = TG_SCRIPT_V2_0_6_STRING_COPY_SIZE;
	}

	if (_version == kVersionV2_0_2_1) {
		countOffset = TG_SCRIPT_V2_0_2_1_FORMAT_COUNT;
		argumentsOffset = TG_SCRIPT_V2_0_2_1_FORMAT_ARGUMENTS_OFFSET;
	}

	if (_version >= kVersionV2_0_7)
		copySize = TG_SCRIPT_V2_0_7_STRING_COPY_SIZE;

	uint32 count = readResourceField(record + countOffset);

	if (count == 0) {
		Common::strlcpy(destination, format, copySize);
		return;
	}

	if (_version >= kVersionV2_0_3 && isConstantString(readResourceField(record + formatOffset))) {
		uint16 specifiers = countFormatSpecifiers(format);

		if ((uint32)specifiers != count || specifiers == 0xFFFF) {
			if (!is32Bit()) {
				fatalError(115, "Script command failed.");
				return;
			}

			if (static_cast<TopgunEngine_v1_2_4 *>(this)->_debugMode) {
				fatalError(115, "Internal program error: Script command failed.");
			} else {
				showFatalErrorCodeBox(1008);
				return;
			}
		}
	}

	if (count > TG_SCRIPT_V1_2_FORMAT_MAX_ARGUMENTS) {
		warning("TopgunEngine_v1_2::o_formatString(): %u arguments do not fit in the operation", count);
		count = TG_SCRIPT_V1_2_FORMAT_MAX_ARGUMENTS;
	}

	FormatArgument_v1_2 arguments[TG_SCRIPT_V1_2_FORMAT_MAX_ARGUMENTS];

	for (uint32 i = 0; i < count; i++) {
		uint16 argumentSize = (_version >= kVersionV1_2_3_2) ? TG_STRING_V1_2_4_FORMAT_ARGUMENT_SIZE : TG_SCRIPT_V1_2_FORMAT_ARGUMENT_SIZE;
		if (is32Bit())
			argumentSize = TG_SCRIPT_V2_0_6_FORMAT_ARGUMENT_SIZE;

		const byte *entry = record + argumentsOffset + argumentSize * i;
		int32 word = readResourceField(entry);

		if (entry[scriptFieldSize()] != 0) {
			arguments[i].value = operandValue(word);
		} else {
			arguments[i].text = getStringFromId(word);

			if (!arguments[i].text)
				arguments[i].text = "<NULL>";
		}
	}

	Common::String text = formatWindowsString(format, arguments, count);
	Common::strlcpy(destination, text.c_str(), copySize);
}

uint16 TopgunEngine_v1_2::countFormatSpecifiers(const char *format) {
	uint16 length = (uint16)strlen(format);
	uint16 count = 0;

	for (uint16 i = 0; i < length; i++) {
		if (format[i] != '%')
			continue;

		if (i == length - 1)
			return 0xFFFF;

		if (format[i + 1] == '%')
			i++;
		else
			count++;
	}

	return count;
}

void TopgunEngine_v1_2::o_compareStrings(const byte *record) {
	const char *first = getStringFromId(readResourceField(record + 2 + scriptFieldSize()));
	const char *second = getStringFromId(readResourceField(record + 2 + 2 * scriptFieldSize()));
	if (!first || !second)
		return;

	uint16 ignoreCaseOpcode = kOpV1_2CompareStringsIgnoreCase;
	if (_version >= kVersionV2_0)
		ignoreCaseOpcode = kOpV2_0CompareStringsIgnoreCase;

	bool caseSensitive = (scriptOpcode(record) != ignoreCaseOpcode);

	writeVariable(readResourceField(record + 2), wrapValue(compareStringsCustom(first, second, caseSensitive)));
}

// Unlike strcmp(), which compares byte values, this compares characters by a custom weight: accented letters come after
// punctuation but before digits and plain letters, and the two cases of a letter weigh the same. When caseSensitive is
// set, case only decides between strings which are otherwise equal, with upper case first.
int16 TopgunEngine_v1_2::compareStringsCustom(const char *first, const char *second, bool caseSensitive) {
	byte firstDifference = 0;
	byte secondDifference = 0;

	while (true) {
		byte firstCharacter = (byte)*first++;
		byte secondCharacter = (byte)*second++;

		if (firstCharacter == 0 || secondCharacter == 0) {
			if (firstCharacter != 0)
				return 1;

			if (secondCharacter != 0)
				return -1;

			break;
		}

		if (firstCharacter == secondCharacter)
			continue;

		byte firstCaseWeight = 0;
		byte secondCaseWeight = 0;
		uint16 firstWeight = getCustomCharacterWeight(firstCharacter, firstCaseWeight);
		uint16 secondWeight = getCustomCharacterWeight(secondCharacter, secondCaseWeight);

		if (firstWeight > secondWeight)
			return 1;

		if (firstWeight < secondWeight)
			return -1;

		if (caseSensitive && firstCaseWeight != secondCaseWeight && (firstDifference | secondDifference) == 0) {
			firstDifference = firstCaseWeight;
			secondDifference = secondCaseWeight;
		}
	}

	if (firstDifference > secondDifference)
		return 1;

	if (firstDifference < secondDifference)
		return -1;

	return 0;
}

uint16 TopgunEngine_v1_2::getCustomCharacterWeight(byte character, byte &caseWeight) {
	// First and last character of each range, weight offset and case weight
	static const byte ranges[][4] = {
		{ '0', '9', 0xD0, 0 },
		{ 'A', 'Z', 0xD0, 0 },
		{ 'a', 'z', 0xB0, 1 },
		{ 0xC0, 0xD6, 0x20, 0 },
		{ 0xD8, 0xDE, 0x20, 0 },
		{ 0xE0, 0xF6, 0x00, 1 },
		{ 0xF8, 0xFE, 0x00, 1 }
	};

	for (int i = 0; i < ARRAYSIZE(ranges); i++) {
		if (character < ranges[i][0])
			break;

		if (character <= ranges[i][1]) {
			caseWeight = ranges[i][3];
			return (uint16)(character + ranges[i][2]);
		}
	}

	return character;
}

bool TopgunEngine_v1_2::o_setSpritePosition(const byte *record) {
	int32 id = readResourceField(record + 2);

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

	if (!validateAndGetResourceByType(id, spriteType))
		return false;

	int32 index = operandValue(id);
	if (!isRecordIndexValid(index, "o_setSpritePosition"))
		return false;

	uint16 sprite = _records[index].handle;

	if (sprite != 0) {
		int32 x = signedValue(operandValue(readResourceField(record + 2 + scriptFieldSize())));
		int32 y = signedValue(operandValue(readResourceField(record + 2 + 2 * scriptFieldSize())));

		spriteLib()->spriteSetPosition(sprite, x, y, 0);
	}

	return true;
}

void TopgunEngine_v1_2::o_isSpriteBusy(const byte *record) {
	int32 id = readResourceField(record + 2 + scriptFieldSize());
	int32 index = operandValue(id);
	uint16 busy = 0;

	uint16 spriteType = kResV1_2_12Sprite;
	if (_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;

	bool loaded = true;
	if (_version >= kVersionV2_0)
		loaded = isResourceObjectLoaded(id, spriteType);

	if (loaded && isRecordIndexValid(index, "o_isSpriteBusy") && _records[index].handle != 0 && spriteLib()->spriteIsVisible(_records[index].handle) != 0)
		busy = 1;

	writeVariable(readResourceField(record + 2), busy);
}

void TopgunEngine_v1_2::o_getSpriteElementIds(const byte *record) {
	uint16 variables = 4;
	if (_version >= kVersionV2_0)
		variables = 6;
	if (is32Bit())
		variables = 8;

	int32 firstVariable = readResourceField(record + variables);
	uint16 spriteType = kResV1_2_3Sprite;
	if (_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;
	else if (_version >= kVersionV1_2_3_1)
		spriteType = kResV1_2_4Sprite;

	uint16 bias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		bias = 0;

	if (_version >= kVersionV1_2_6 && !validateResourceType(readResourceField(record + 2), spriteType))
		return;

	if ((uint32)firstVariable >= TG_HOST_V1_2_TABLE_SIZE)
		warning("TopgunEngine_v1_2::o_getSpriteElementIds(): variable %d is out of range", firstVariable);
	else
		setVariableSlot((uint16)firstVariable, 0);

	if (!isResourceObjectLoaded(readResourceField(record + 2), spriteType))
		return;

	int32 index = operandValue(readResourceField(record + 2));
	if (!isRecordIndexValid(index, "o_getSpriteElementIds"))
		return;

	SpriteInfo_v1_2 info;
	spriteLib()->spriteGetInfo(_records[index].handle, info);

	uint16 count = info.frameCount;
	uint16 maxCount = TG_SCRIPT_V1_2_NUM_ELEMENT_VARIABLES;
	if (_version >= kVersionV1_2_7_1)
		maxCount = TG_SCRIPT_V1_2_7_1_NUM_ELEMENT_VARIABLES;
	if (_version >= kVersionV2_0)
		maxCount = TG_SCRIPT_V2_0_NUM_ELEMENT_VARIABLES;

	if (count > maxCount) {
		warning("TopgunEngine_v1_2::o_getSpriteElementIds(): the sprite has %d elements", count);
		count = maxCount;
	}

	uint16 idOffset = TG_HOST_V1_2_BITMAP_RESOURCE_ID;
	if (is32Bit())
		idOffset = TG_HOST_V2_0_6_BITMAP_RESOURCE_ID;

	for (uint16 i = 0; i < count; i++) {
		int32 variable = readResourceField(record + variables + i * scriptFieldSize());

		if (variable != 0 && info.frames[i])
			writeVariable(variable, wrapValue(readResourceField(info.frames[i] + idOffset) + bias));
	}
}

void TopgunEngine_v1_2::o_playMidi(const byte *record) {
	uint16 midiType = kResV1_2_3Midi;
	if (_version >= kVersionV2_0_1)
		midiType = kResV2_0_1Midi;
	else if (_version >= kVersionV1_2_3_1)
		midiType = kResV1_2_4Midi;

	if (!validateAndGetResourceByType(readResourceField(record + 2), midiType))
		return;

	byte parameters[TG_AUDIO_V1_2_3_1_MIDI_PLAY_PARAMS_SIZE] = {};
	uint16 parametersSize = TG_AUDIO_V1_2_3_1_MIDI_PLAY_RECORD_SIZE;
	uint16 blockOffset = 4;
	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;

	if (_version >= kVersionV2_0) {
		blockOffset = 6;
		literalBias = 0;
	}

	if (is32Bit()) {
		parametersSize = TG_AUDIO_V1_2_3_1_MIDI_PLAY_PARAMS_SIZE;
		blockOffset = 8;
	}

	if (_version >= kVersionV1_2_3_1)
		memcpy(parameters, record + blockOffset, parametersSize);

	if (_version >= kVersionV1_2_4 && !is32Bit()) {
		uint16 notifyValue = operandValue(READ_LE_UINT16(record + blockOffset + TG_AUDIO_V1_2_3_1_MIDI_PLAY_OFFSET_PARAM));
		uint16 notifyScript = 0;

		if (notifyValue != 0)
			notifyScript = (uint16)(notifyValue - literalBias);

		WRITE_LE_UINT16(parameters + TG_AUDIO_V1_2_3_1_MIDI_PLAY_OFFSET_PARAM, notifyScript);
	}

	int32 index = operandValue(readResourceField(record + 2));
	if (!isRecordIndexValid(index, "o_playMidi"))
		return;

	audioLib()->audioPlayMidi(_records[index].handle, (_version >= kVersionV1_2_3_1) ? parameters : nullptr);
}

void TopgunEngine_v1_2::o_stopMidi(const byte *record) {
	uint16 handle = 0;

	if (_version >= kVersionV1_2_3_1) {
		if (readResourceField(record + 2) != 0) {
			int32 index = operandValue(readResourceField(record + 2));
			if (!isRecordIndexValid(index, "o_stopMidi"))
				return;

			handle = _records[index].handle;
		}

		audioLib()->audioStopMidi(handle);
		return;
	}

	int32 index = operandValue(readResourceField(record + 2));
	if (!isRecordIndexValid(index, "o_stopMidi"))
		return;

	handle = _records[index].handle;
	if (handle != 0)
		audioLib()->audioStopMidi(handle);
}

void TopgunEngine_v1_2::o_setMidiParams(const byte *record) {
	if (!validateAndGetResourceByType(READ_LE_UINT16(record + 2), kResV1_2_4Midi))
		return;

	byte parameters[TG_SCRIPT_V1_2_3_1_MIDI_PARAMETERS_SIZE];
	memcpy(parameters, record + 4, sizeof(parameters));

	WRITE_LE_UINT16(parameters + TG_AUDIO_V1_2_3_1_MIDI_SET_OFFSET_NUMERATOR, operandValue(READ_LE_UINT16(parameters + TG_AUDIO_V1_2_3_1_MIDI_SET_OFFSET_NUMERATOR)));
	WRITE_LE_UINT16(parameters + TG_AUDIO_V1_2_3_1_MIDI_SET_OFFSET_DENOMINATOR, operandValue(READ_LE_UINT16(parameters + TG_AUDIO_V1_2_3_1_MIDI_SET_OFFSET_DENOMINATOR)));

	uint16 index = operandValue(READ_LE_UINT16(record + 2));
	if (!isRecordIndexValid(index, "o_setMidiParams"))
		return;

	audioLib()->audioSetMidi(_records[index].handle, parameters);
}

void TopgunEngine_v1_2::o_setVolume(const byte *record) {
	bool up = (record[2] != 0);
	bool set = false;
	uint16 volume = 0;

	if (_version >= kVersionV2_0_2) {
		up = (record[2] == 0);
		set = (record[2] == TG_SCRIPT_V2_0_2_VOLUME_SET);

		if (set) {
			uint16 valueOffset = (_version >= kVersionV2_0_3) ? 6 : 5;

			uint32 level = wrapValue(static_cast<TopgunEngine_v2_0 *>(this)->resolveScriptOperand(readResourceField(record + valueOffset), record[4]));

			if (level > TG_SCRIPT_V2_0_2_MAX_VOLUME)
				level = TG_SCRIPT_V2_0_2_MAX_VOLUME;

			volume = level << TG_SCRIPT_V2_0_2_VOLUME_SHIFT;
		}
	}

	if (record[3] == 0 || record[3] == 1)
		audioLib()->audioSetCdVolume(set ? volume : stepVolumeLevels5Bit(audioLib()->audioGetCdVolume(), up));

	if (record[3] == 0 || record[3] == 2)
		audioLib()->audioSetMidiVolume(set ? volume : stepVolumeLevels5Bit(audioLib()->audioGetMidiVolume(), up));

	if (record[3] == 0 || record[3] == 3)
		audioLib()->audioSetWaveVolume(set ? volume : stepVolumeLevels5Bit(audioLib()->audioGetWaveVolume(), up));
}

Common::String TopgunEngine_v1_2::formatWindowsString(const char *format, const FormatArgument_v1_2 *arguments, uint16 count) const {
	Common::String result;
	FormatArgument_v1_2 missing;
	uint16 next = 0;
	const char *c = format;

	while (*c != '\0' && result.size() < TG_SCRIPT_V1_2_FORMAT_BUFFER_SIZE - 1) {
		if (*c != '%') {
			result += *c;
			c++;
			continue;
		}

		c++;
		if (*c == '\0')
			break;

		bool leftAlign = false;
		bool zeroPad = false;
		bool prefix = false;

		if (is32Bit()) {
			if (*c == '-') {
				leftAlign = true;
				c++;
			}

			if (*c == '#') {
				prefix = true;
				c++;
			}

			if (*c == '0') {
				zeroPad = true;
				c++;
			}
		}

		while (!is32Bit() && (*c == '-' || *c == '0' || *c == '#')) {
			if (*c == '-')
				leftAlign = true;
			else if (*c == '0')
				zeroPad = true;
			else
				prefix = true;

			c++;
		}

		int width = 0;

		if (*c == '*' && !is32Bit()) {
			const FormatArgument_v1_2 &argument = (next < count) ? arguments[next] : missing;

			next++;
			width = (int16)argument.value;
			c++;

			if (width < 0) {
				leftAlign = true;
				width = -width;
			}
		} else {
			while (*c >= '0' && *c <= '9') {
				width = width * 10 + (*c - '0');
				c++;
			}
		}

		int precision = -1;

		if (*c == '.') {
			c++;
			precision = 0;

			if (*c == '*' && !is32Bit()) {
				const FormatArgument_v1_2 &argument = (next < count) ? arguments[next] : missing;

				next++;
				precision = (int16)argument.value;
				c++;
			} else {
				while (*c >= '0' && *c <= '9') {
					precision = precision * 10 + (*c - '0');
					c++;
				}
			}
		}

		bool isLong = false;
		bool isShort = false;

		if (*c == 'l' || (*c == 'L' && !is32Bit())) {
			isLong = true;
			c++;
		} else if (*c == 'h') {
			isShort = true;
			c++;
		}

		char type = *c;
		if (type == '\0')
			break;

		c++;

		Common::String body;
		Common::String sign;

		if (type == 'd' || type == 'i' || type == 'u' || type == 'x' || type == 'X') {
			const FormatArgument_v1_2 &first = (next < count) ? arguments[next] : missing;
			uint32 number = first.value;

			next++;

			if (isLong && !is32Bit()) {
				const FormatArgument_v1_2 &second = (next < count) ? arguments[next] : missing;

				number |= (uint32)second.value << 16;
				next++;
			}

			if (type == 'd' || type == 'i') {
				bool wholeNumber = is32Bit() ? !isShort : isLong;
				int32 signedNumber = wholeNumber ? (int32)number : (int16)number;

				if (signedNumber < 0) {
					sign = "-";
					number = (uint32)0 - (uint32)signedNumber;
				} else {
					number = (uint32)signedNumber;
				}
			}

			if (type == 'x')
				body = Common::String::format("%x", number);
			else if (type == 'X')
				body = Common::String::format("%X", number);
			else
				body = Common::String::format("%u", number);

			if (prefix && (type == 'x' || type == 'X') && (number != 0 || is32Bit())) {
				sign = (type == 'x') ? "0x" : "0X";

				if (is32Bit())
					width += 2;
			}

			while (precision >= 0 && (int)body.size() < precision)
				body = "0" + body;
		} else if (type == 'c') {
			const FormatArgument_v1_2 &argument = (next < count) ? arguments[next] : missing;

			next++;
			body = Common::String((char)argument.value);
		} else if (type == 's') {
			const FormatArgument_v1_2 &argument = (next < count) ? arguments[next] : missing;

			next++;
			body = argument.text ? argument.text : "";

			if (precision >= 0 && (int)body.size() > precision)
				body = Common::String(body.c_str(), precision);
		} else {
			body = Common::String(type);

			if (is32Bit())
				width = 0;
		}

		int length = (int)(sign.size() + body.size());

		if (length < width) {
			int padding = width - length;
			char fill = ' ';

			if (is32Bit() && zeroPad && (type == 's' || type == 'c'))
				fill = '0';

			if (leftAlign) {
				result += sign + body + Common::String((size_t)padding, fill);
			} else if (zeroPad && precision < 0 && type != 's' && type != 'c') {
				result += sign + Common::String((size_t)padding, '0') + body;
			} else {
				result += Common::String((size_t)padding, fill) + sign + body;
			}
		} else {
			result += sign + body;
		}
	}

	return result;
}

int32 TopgunEngine_v1_2::roundedDivideBy10000(int32 value) {
	if (value > 0)
		return divideSigned32((int32)((uint32)value + TG_SCRIPT_V1_2_ANGLE_ROUNDING), TG_SCRIPT_V1_2_ANGLE_RESULT_SCALE);

	return divideSigned32((int32)((uint32)value - TG_SCRIPT_V1_2_ANGLE_ROUNDING), TG_SCRIPT_V1_2_ANGLE_RESULT_SCALE);
}

Common::Point32 TopgunEngine_v1_2::computeRayRectIntersection(int32 angle, int32 x, int32 y, int32 left, int32 top, int32 right, int32 bottom) {
	angle = wrapCoordinate(angle);
	x = wrapCoordinate(x);
	y = wrapCoordinate(y);
	left = wrapCoordinate(left);
	top = wrapCoordinate(top);
	right = wrapCoordinate(right);
	bottom = wrapCoordinate(bottom);

	if (angle == 0)
		return Common::Point32(x, bottom);

	if (angle == TG_UTILS_ANGLE_QUARTER_TURN)
		return Common::Point32(right, y);

	if (angle == TG_UTILS_ANGLE_HALF_TURN)
		return Common::Point32(x, top);

	if (angle == TG_UTILS_ANGLE_THREE_QUARTER_TURN)
		return Common::Point32(left, y);

	int32 quadrant = utilsLibrary()->getQuadrant(angle);
	int32 edgeX = (quadrant > 1) ? left : right;
	int32 edgeY = (quadrant == 1 || quadrant == 2) ? top : bottom;
	int32 deltaY = wrapCoordinate((int32)((uint32)edgeY - (uint32)y));
	int32 deltaX = wrapCoordinate((int32)((uint32)edgeX - (uint32)x));

	if (deltaX == 0 && deltaY == 0)
		return Common::Point32(x, y);

	int32 cornerAngle = utilsLibrary()->getAngle(deltaX, deltaY);

	if (cornerAngle == angle)
		return Common::Point32(edgeX, edgeY);

	bool verticalEdge = (cornerAngle < angle);
	int32 reducedAngle = angle % TG_UTILS_ANGLE_QUARTER_TURN;
	int32 remainder = reducedAngle;

	if (quadrant == 1 || quadrant == 3) {
		verticalEdge = !verticalEdge;

		if (!verticalEdge)
			reducedAngle = TG_UTILS_ANGLE_QUARTER_TURN - remainder;

		deltaY = wrapCoordinate((int32)((uint32)0 - (uint32)deltaY));
		deltaX = wrapCoordinate((int32)((uint32)0 - (uint32)deltaX));
	} else if (verticalEdge) {
		reducedAngle = TG_UTILS_ANGLE_QUARTER_TURN - remainder;
	}

	int32 tangent = utilsLibrary()->tangent(reducedAngle);

	if (verticalEdge) {
		int32 offset = roundedDivideBy10000((int32)((uint32)deltaX * (uint32)tangent));

		return Common::Point32(edgeX, wrapCoordinate((int32)((uint32)offset + (uint32)y)));
	}

	int32 offset = roundedDivideBy10000((int32)((uint32)deltaY * (uint32)tangent));

	return Common::Point32(wrapCoordinate((int32)((uint32)offset + (uint32)x)), edgeY);
}

void TopgunEngine_v1_2::o_getAngle(const byte *record) {
	uint16 fieldSize = scriptFieldSize();
	const byte *operands = record + 2 + fieldSize;
	int32 firstX = signedValue(operandValue(readResourceField(operands)));
	int32 firstY = signedValue(operandValue(readResourceField(operands + fieldSize)));
	int32 secondX = signedValue(operandValue(readResourceField(operands + 2 * fieldSize)));
	int32 secondY = signedValue(operandValue(readResourceField(operands + 3 * fieldSize)));
	int32 angle = utilsLibrary()->getAngle((int32)((uint32)secondX - (uint32)firstX), (int32)((uint32)secondY - (uint32)firstY));

	writeVariable(readResourceField(record + 2), wrapValue(angle));
}

void TopgunEngine_v1_2::o_clipLineToRect(const byte *record) {
	uint16 fieldSize = scriptFieldSize();
	const byte *operands = record + 2 + 2 * fieldSize;
	int32 left = signedValue(operandValue(readResourceField(operands + 3 * fieldSize)));
	int32 right = signedValue(operandValue(readResourceField(operands + 5 * fieldSize)));

	if (right < left)
		SWAP(left, right);

	int32 top = signedValue(operandValue(readResourceField(operands + 4 * fieldSize)));
	int32 bottom = signedValue(operandValue(readResourceField(operands + 6 * fieldSize)));

	if (bottom < top)
		SWAP(top, bottom);

	int32 x = signedValue(operandValue(readResourceField(operands)));
	if (x < left)
		x = left;
	else if (x > right)
		x = right;

	int32 y = signedValue(operandValue(readResourceField(operands + fieldSize)));
	if (y < top)
		y = top;
	else if (y > bottom)
		y = bottom;

	int32 angle = utilsLibrary()->normalizeAngle(signedValue(operandValue(readResourceField(operands + 2 * fieldSize))));
	Common::Point32 end = computeRayRectIntersection(angle, x, y, left, top, right, bottom);

	if (end.x < left)
		end.x = left;
	else if (end.x > right)
		end.x = right;

	if (end.y < top)
		end.y = top;
	else if (end.y > bottom)
		end.y = bottom;

	writeVariable(readResourceField(record + 2), wrapValue(end.x));
	writeVariable(readResourceField(record + 2 + fieldSize), wrapValue(end.y));
}

void TopgunEngine_v1_2::o_getIntersect(const byte *record) {
	uint16 fieldSize = scriptFieldSize();
	int32 coordinates[8];
	Common::Point32 intersection;

	for (uint16 i = 0; i < 8; i++)
		coordinates[i] = signedValue(operandValue(readResourceField(record + 2 + (2 + i) * fieldSize)));

	if (utilsLibrary()->getIntersect(&intersection, coordinates[0], coordinates[1], coordinates[2], coordinates[3], coordinates[4], coordinates[5], coordinates[6], coordinates[7]) != 0) {
		writeVariable(readResourceField(record + 2), wrapValue(intersection.x));
		writeVariable(readResourceField(record + 2 + fieldSize), wrapValue(intersection.y));
	}
}

void TopgunEngine_v1_2::o_sineCosine(const byte *record) {
	int32 angle = signedValue(operandValue(readResourceField(record + 2 + scriptFieldSize())));
	int32 result;

	uint16 sineOpcode = kOpV1_2Sine;
	if (_version >= kVersionV2_0)
		sineOpcode = kOpV2_0Sine;

	if (scriptOpcode(record) == sineOpcode)
		result = utilsLibrary()->sine(angle);
	else
		result = utilsLibrary()->cosine(angle);

	writeVariable(readResourceField(record + 2), wrapValue(result));
}

void TopgunEngine_v1_2::o_getTime(const byte *record) {
	TimeDate time;
	g_system->getTimeAndDate(time);

	uint16 fieldSize = scriptFieldSize();
	int32 variables[4];

	for (uint16 i = 0; i < 4; i++)
		variables[i] = readResourceField(record + 2 + i * fieldSize);

	if (variables[0] != 0)
		writeVariable(variables[0], (uint16)time.tm_hour);

	if (variables[1] != 0)
		writeVariable(variables[1], (uint16)time.tm_min);

	if (variables[2] != 0)
		writeVariable(variables[2], (uint16)time.tm_sec);

	// TimeDate has no sub-second field: the hundredths come from the millisecond counter
	if (variables[3] != 0)
		writeVariable(variables[3], (uint16)((g_system->getMillis() / 10) % 100));
}

void TopgunEngine_v1_2::o_spriteCompositeToBackground(const byte *record) {
	uint16 sprite = 0;

	if (readResourceField(record + 2) != 0) {
		int32 index = operandValue(readResourceField(record + 2));
		if (!isRecordIndexValid(index, "o_spriteCompositeToBackground"))
			return;

		sprite = _records[index].handle;
		if (sprite == 0)
			return;
	}

	spriteLib()->spriteCompToBackground(sprite, (_version >= kVersionV1_2_3_2) ? record[2 + scriptFieldSize()] : 0);
}

void TopgunEngine_v1_2::o_setCursorPosition(const byte *record) {
	int32 x = operandValue(readResourceField(record + 2));
	int32 y = operandValue(readResourceField(record + 2 + scriptFieldSize()));

	if (_version >= kVersionV1_2_3_2) {
		writeVariable(TG_HOST_V1_2_4_VARIABLE_MOUSE_X, x);
		writeVariable(TG_HOST_V1_2_4_VARIABLE_MOUSE_Y, y);
	} else if (_version >= kVersionV1_2_3_1) {
		writeVariable(TG_HOST_V1_2_3_VARIABLE_MOUSE_X, x);
		writeVariable(TG_HOST_V1_2_3_VARIABLE_MOUSE_Y, y);
	}

	g_system->warpMouse(display()->viewportOrigin().x + signedValue(x), display()->viewportOrigin().y + signedValue(y));
}

} // End of namespace Topgun
