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

bool TopgunEngine_v2_0::o_callScript(const byte *record) {
	if (is32Bit()) {
		byte copy[TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE] = {};
		byte count = record[TG_SCRIPT_V2_0_6_CALL_COUNT];

		if (count > TG_SCRIPT_V2_0_6_CALL_MAX_ARGUMENTS) {
			warning("TopgunEngine_v2_0::o_callScript(): %d arguments do not fit in the record", count);
			count = TG_SCRIPT_V2_0_6_CALL_MAX_ARGUMENTS;
		}

		memcpy(copy, record, TG_SCRIPT_V2_0_6_CALL_HEADER_SIZE + 4 * count);
		copy[TG_SCRIPT_V2_0_6_CALL_COUNT] = count;

		resolveRecordOperand(copy + 2, copy[TG_SCRIPT_V2_0_6_CALL_SCRIPT_FLAG]);

		for (byte i = 0; i < count; i++) {
			if ((copy[TG_SCRIPT_V2_0_6_CALL_ARGUMENT_FLAGS] & (1 << i)) != 0)
				resolveRecordOperand(copy + TG_SCRIPT_V2_0_6_CALL_HEADER_SIZE + 4 * i, 1);
		}

		return callScriptWithArguments(copy);
	}

	byte copy[TG_SCRIPT_V2_0_CALL_HEADER_SIZE + 2 * TG_SCRIPT_V2_0_CALL_MAX_ARGUMENTS] = {};
	byte count = record[TG_SCRIPT_V2_0_CALL_COUNT];

	if (count > TG_SCRIPT_V2_0_CALL_MAX_ARGUMENTS) {
		warning("TopgunEngine_v2_0::o_callScript(): %d arguments do not fit in the record", count);
		count = TG_SCRIPT_V2_0_CALL_MAX_ARGUMENTS;
	}

	memcpy(copy, record, TG_SCRIPT_V2_0_CALL_HEADER_SIZE + 2 * count);
	copy[TG_SCRIPT_V2_0_CALL_COUNT] = count;

	byte scriptFlag = copy[TG_SCRIPT_V2_0_CALL_SCRIPT_FLAG] & 1;

	if (_version >= kVersionV2_0_2)
		scriptFlag = copy[TG_SCRIPT_V2_0_CALL_SCRIPT_FLAG];

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), scriptFlag));

	copy[TG_SCRIPT_V2_0_CALL_MASK_BIT] = 1;
	WRITE_LE_UINT16(copy + TG_SCRIPT_V2_0_CALL_CLEARED_WORD, 0);

	for (byte i = 0; i < count; i++) {
		byte *argument = copy + TG_SCRIPT_V2_0_CALL_HEADER_SIZE + 2 * i;

		if ((copy[TG_SCRIPT_V2_0_CALL_MASK_BIT] & copy[TG_SCRIPT_V2_0_CALL_ARGUMENT_FLAGS]) != 0)
			WRITE_LE_UINT16(argument, resolveScriptOperand(READ_LE_UINT16(argument), 1));

		copy[TG_SCRIPT_V2_0_CALL_MASK_BIT] <<= 1;
	}

	return callScriptWithArguments(copy);
}

void TopgunEngine_v2_0::o2_setActivationScript(const byte *record) {
	_activationScript = resolveScriptOperand(readResourceField(record + 2), record[is32Bit() ? 6 : 4]);
}

void TopgunEngine_v2_0::o2_getAngle(const byte *record) {
	if (is32Bit()) {
		byte copy[26];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 4; i++)
			resolveRecordOperand(copy + 6 + 4 * i, copy[22 + i]);

		o_getAngle(copy);
		return;
	}

	byte copy[16] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 16 : 14);

	for (uint16 i = 0; i < 4; i++) {
		byte flag = copy[12] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[12 + i];

		WRITE_LE_UINT16(copy + 4 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 4 + 2 * i), flag));
	}

	o_getAngle(copy);
}

void TopgunEngine_v2_0::o2_stopSprite(const byte *record) {
	if (is32Bit()) {
		byte copy[8];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[7]);

		o_stopSprite(copy);
		return;
	}

	byte copy[6];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[5]));

	o_stopSprite(copy);
}

void TopgunEngine_v2_0::o2_setHoverRegion(const byte *record) {
	if (is32Bit()) {
		byte copy[46];
		memcpy(copy, record, sizeof(copy));

		resolveScriptRect(copy + 2, copy[44]);
		resolveRecordOperand(copy + 18, copy[40]);
		resolveRecordOperand(copy + 26, copy[42]);
		resolveRecordOperand(copy + 22, copy[41]);
		resolveRecordOperand(copy + 30, copy[43]);

		o_setHoverRegion(copy);
		return;
	}

	byte copy[28] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 28 : 22);

	byte rectFlags = copy[21];
	byte enterFlag = copy[20] & 0x04;
	byte leaveFlag = copy[20] & 0x10;
	byte enterArgumentFlag = copy[20] & 0x08;
	byte leaveArgumentFlag = copy[20] & 0x20;

	if (_version >= kVersionV2_0_2) {
		rectFlags = copy[26];
		enterFlag = copy[22];
		leaveFlag = copy[24];
		enterArgumentFlag = copy[23];
		leaveArgumentFlag = copy[25];
	}

	resolveScriptRect(copy + 2, rectFlags);
	WRITE_LE_UINT16(copy + 10, resolveScriptOperand(READ_LE_UINT16(copy + 10), enterFlag));
	WRITE_LE_UINT16(copy + 14, resolveScriptOperand(READ_LE_UINT16(copy + 14), leaveFlag));
	WRITE_LE_UINT16(copy + 12, resolveScriptOperand(READ_LE_UINT16(copy + 12), enterArgumentFlag));
	WRITE_LE_UINT16(copy + 16, resolveScriptOperand(READ_LE_UINT16(copy + 16), leaveArgumentFlag));

	o_setHoverRegion(copy);
}

bool TopgunEngine_v2_0::o2_setClickScript(const byte *record) {
	if (is32Bit()) {
		byte copy[38];
		memcpy(copy, record, sizeof(copy));

		resolveScriptRect(copy + 14, copy[36]);
		resolveRecordOperand(copy + 2, copy[33]);
		resolveRecordOperand(copy + 6, copy[34]);
		resolveRecordOperand(copy + 10, copy[35]);

		return o_setClickScript(copy);
	}

	byte copy[24] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 24 : 18);

	byte rectFlags = copy[17];
	byte spriteFlag = copy[16] & 0x08;
	byte scriptFlag = copy[16] & 0x10;
	byte argumentFlag = copy[16] & 0x20;

	if (_version >= kVersionV2_0_2) {
		rectFlags = copy[22];
		spriteFlag = copy[19];
		scriptFlag = copy[20];
		argumentFlag = copy[21];
	}

	resolveScriptRect(copy + 8, rectFlags);
	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), spriteFlag));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), scriptFlag));
	WRITE_LE_UINT16(copy + 6, resolveScriptOperand(READ_LE_UINT16(copy + 6), argumentFlag));

	return o_setClickScript(copy);
}

void TopgunEngine_v2_0::o2_setSpriteRect(const byte *record) {
	if (is32Bit()) {
		byte copy[20];
		memcpy(copy, record, sizeof(copy));

		resolveScriptRect(copy + 2, copy[18]);

		o_setSpriteRect(copy);
		return;
	}

	byte copy[12];
	memcpy(copy, record, sizeof(copy));

	resolveScriptRect(copy + 2, copy[10]);

	o_setSpriteRect(copy);
}

void TopgunEngine_v2_0::o2_spriteCompositeToBackground(const byte *record) {
	if (is32Bit()) {
		byte copy[8];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[7]);

		o_spriteCompositeToBackground(copy);
		return;
	}

	byte copy[6];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[5]));

	o_spriteCompositeToBackground(copy);
}

bool TopgunEngine_v2_0::o2_addCollisionPair(const byte *record) {
	static const byte flagOffsets[5] = { 20, 21, 19, 17, 18 };
	static const byte flagOffsets32Bit[5] = { 30, 31, 29, 27, 28 };

	if (is32Bit()) {
		byte copy[32];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 5; i++)
			resolveRecordOperand(copy + 2 + 4 * i, copy[flagOffsets32Bit[i]]);

		return o_addCollisionPair(copy);
	}

	byte copy[22] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 22 : 18);

	for (uint16 i = 0; i < 5; i++) {
		byte flag = copy[17] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[flagOffsets[i]];

		WRITE_LE_UINT16(copy + 2 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 2 + 2 * i), flag));
	}

	return o_addCollisionPair(copy);
}

void TopgunEngine_v2_0::o2_sineCosine(const byte *record) {
	if (is32Bit()) {
		byte copy[12];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 6, copy[10]);

		o_sineCosine(copy);
		return;
	}

	byte copy[8];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[6]));

	o_sineCosine(copy);
}

void TopgunEngine_v2_0::o2_setCursorPosition(const byte *record) {
	if (is32Bit()) {
		byte copy[12];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[10]);
		writeVariable(TG_HOST_V1_2_4_VARIABLE_MOUSE_X, readResourceField(copy + 2));
		resolveRecordOperand(copy + 6, copy[11]);

		o_setCursorPosition(copy);
		return;
	}

	byte copy[8];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[6]));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[7]));

	o_setCursorPosition(copy);
}

void TopgunEngine_v2_0::o2_debugString(const byte *record) {
	if (is32Bit()) {
		byte copy[12];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[10]);

		o_debugString(copy);
		return;
	}

	byte copy[8];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[6]));

	o_debugString(copy);
}

bool TopgunEngine_v2_0::o2_setSpriteObjectProperties(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[15]);
		resolveRecordOperand(copy + 6, copy[16]);
		resolveRecordOperand(copy + 10, copy[17]);

		return o_setSpriteObjectProperties(copy);
	}

	byte copy[12] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 12 : 10);

	for (uint16 i = 0; i < 3; i++) {
		byte flag = copy[9] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[9 + i];

		WRITE_LE_UINT16(copy + 2 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 2 + 2 * i), flag));
	}

	return o_setSpriteObjectProperties(copy);
}

bool TopgunEngine_v2_0::o2_beginTextEdit(const byte *record) {
	if (is32Bit()) {
		byte copy[24];
		memcpy(copy, record, sizeof(copy));

		uint16 flagsOffset = (_version >= kVersionV2_0_7) ? TG_TEXT_V2_0_7_EDIT_FLAGS : TG_TEXT_V2_0_6_EDIT_FLAGS;

		resolveRecordOperand(copy + 2, copy[flagsOffset]);
		resolveRecordOperand(copy + 6, copy[flagsOffset + 1]);
		resolveRecordOperand(copy + 10, copy[flagsOffset + 2]);

		return o_beginTextEdit(copy);
	}

	byte copy[TG_TEXT_V2_0_3_EDIT_RECORD_SIZE] = {};
	uint16 editSize = (_version >= kVersionV2_0_2) ? TG_TEXT_V2_0_2_EDIT_RECORD_SIZE : TG_TEXT_V1_2_4_EDIT_RECORD_SIZE;
	if (_version >= kVersionV2_0_3)
		editSize = TG_TEXT_V2_0_3_EDIT_RECORD_SIZE;

	memcpy(copy, record, editSize);

	byte textFlag = copy[11] & 0x02;
	byte scriptFlag = copy[11] & 0x04;

	if (_version >= kVersionV2_0_2) {
		textFlag = copy[12];
		scriptFlag = copy[13];
	}

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), textFlag));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), scriptFlag));

	if (_version >= kVersionV2_0_3)
		WRITE_LE_UINT16(copy + TG_TEXT_V2_0_EDIT_STRING, resolveScriptOperand(READ_LE_UINT16(copy + TG_TEXT_V2_0_EDIT_STRING), copy[14]));

	return o_beginTextEdit(copy);
}

void TopgunEngine_v2_0::o2_getSpriteRect(const byte *record) {
	if (is32Bit()) {
		byte copy[24];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[6]);

		o_getSpriteRect(copy);
		return;
	}

	byte copy[14];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[4]));

	o_getSpriteRect(copy);
}

void TopgunEngine_v2_0::o2_getSpriteElementIds(const byte *record) {
	if (is32Bit()) {
		byte copy[40];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[6]);

		o_getSpriteElementIds(copy);
		return;
	}

	byte copy[22];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[4]));

	o_getSpriteElementIds(copy);
}

void TopgunEngine_v2_0::o2_getIntersect(const byte *record) {
	if (is32Bit()) {
		byte copy[50];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 8; i++)
			resolveRecordOperand(copy + 10 + 4 * i, copy[42 + i]);

		o_getIntersect(copy);
		return;
	}

	byte copy[30] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 30 : 24);

	for (uint16 i = 0; i < 8; i++) {
		byte flag = copy[22] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[22 + i];

		WRITE_LE_UINT16(copy + 6 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 6 + 2 * i), flag));
	}

	o_getIntersect(copy);
}

void TopgunEngine_v2_0::o2_getSpritePosition(const byte *record) {
	if (is32Bit()) {
		byte copy[16];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[6]);

		o_getSpritePosition(copy);
		return;
	}

	byte copy[10];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[4]));

	o_getSpritePosition(copy);
}

bool TopgunEngine_v2_0::o2_conditionalRunScript(const byte *record, int32 &size) {
	if (is32Bit()) {
		byte copy[TG_SCRIPT_V2_0_6_CONDITIONAL_SIZE];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[11]);
		resolveRecordOperand(copy + 6, copy[12]);
		resolveRecordOperand(copy + 14, copy[23]);
		resolveRecordOperand(copy + 18, copy[24]);

		return o_conditionalRunScript(copy, size);
	}

	byte copy[TG_SCRIPT_V2_0_2_CONDITIONAL_SIZE] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? TG_SCRIPT_V2_0_2_CONDITIONAL_SIZE : TG_SCRIPT_V1_2_4_CONDITIONAL_SIZE);

	byte scriptFlag = copy[7] & 0x01;
	byte elseScriptFlag = copy[7] & 0x02;
	uint16 operands = 8;
	byte operandAFlag = copy[13] & 0x01;
	byte operandBFlag = copy[13] & 0x02;

	if (_version >= kVersionV2_0_2) {
		scriptFlag = copy[7];
		elseScriptFlag = copy[8];
		operands = 10;
		operandAFlag = copy[15];
		operandBFlag = copy[16];
	}

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), scriptFlag));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), elseScriptFlag));
	WRITE_LE_UINT16(copy + operands, resolveScriptOperand(READ_LE_UINT16(copy + operands), operandAFlag));
	WRITE_LE_UINT16(copy + operands + 2, resolveScriptOperand(READ_LE_UINT16(copy + operands + 2), operandBFlag));

	return o_conditionalRunScript(copy, size);
}

int32 TopgunEngine_v2_0::o2_conditionalSkip(const byte *record) {
	if (is32Bit()) {
		byte copy[TG_SCRIPT_V2_0_6_SKIP_TAKEN_SIZE];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 6, copy[15]);
		resolveRecordOperand(copy + 10, copy[16]);

		return o_conditionalSkip(copy);
	}

	byte copy[TG_SCRIPT_V2_0_2_SKIP_TAKEN_SIZE] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? TG_SCRIPT_V2_0_2_SKIP_TAKEN_SIZE : TG_SCRIPT_V1_2_4_SKIP_TAKEN_SIZE);

	byte operandAFlag = copy[9] & 0x01;
	byte operandBFlag = copy[9] & 0x02;

	if (_version >= kVersionV2_0_2) {
		operandAFlag = copy[9];
		operandBFlag = copy[10];
	}

	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), operandAFlag));
	WRITE_LE_UINT16(copy + 6, resolveScriptOperand(READ_LE_UINT16(copy + 6), operandBFlag));

	return o_conditionalSkip(copy);
}

bool TopgunEngine_v2_0::o2_runScriptIfLoaded(const byte *record) {
	uint16 flagsOffset = is32Bit() ? 10 : 6;
	int32 id = resolveScriptOperand(readResourceField(record + 2), record[flagsOffset]);
	int32 script = resolveScriptOperand(readResourceField(record + 2 + scriptFieldSize()), record[flagsOffset + 1]);

	if (isResourceObjectLoaded(id, resourceLib()->resGetType(_file, id))) {
		if (script == 0)
			return false;

		runScriptResource(script);
	}

	return true;
}

void TopgunEngine_v2_0::o2_setDeviceGroupBinding(const byte *record) {
	if (is32Bit()) {
		byte copy[28];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 3; i++)
			resolveRecordOperand(copy + 2 + 4 * i, copy[25 + i]);

		o_setDeviceGroupBinding(copy);
		return;
	}

	byte copy[18] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 18 : 16);

	for (uint16 i = 0; i < 3; i++) {
		byte flag = copy[15] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[15 + i];

		WRITE_LE_UINT16(copy + 2 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 2 + 2 * i), flag));
	}

	o_setDeviceGroupBinding(copy);
}

void TopgunEngine_v2_0::o2_deviceGroupButtonState(const byte *record) {
	if (is32Bit()) {
		byte copy[16];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[13]);
		resolveRecordOperand(copy + 6, copy[14]);

		o_deviceGroupButtonState(copy);
		return;
	}

	byte copy[12] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 12 : 10);

	byte groupFlag = copy[9] & 0x01;
	byte deviceFlag = copy[9] & 0x02;

	if (_version >= kVersionV2_0_2) {
		groupFlag = copy[9];
		deviceFlag = copy[10];
	}

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), groupFlag));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), deviceFlag));

	o_deviceGroupButtonState(copy);
}

void TopgunEngine_v2_0::o2_setDeviceGroupScript(const byte *record) {
	if (is32Bit()) {
		byte copy[12];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[10]);
		resolveRecordOperand(copy + 6, copy[11]);

		o_setDeviceGroupScript(copy);
		return;
	}

	byte copy[8];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[6]));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[7]));

	o_setDeviceGroupScript(copy);
}

void TopgunEngine_v2_0::o2_getDeviceGroupState(const byte *record) {
	if (is32Bit()) {
		byte copy[20];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[18]);

		o_getDeviceGroupState(copy);
		return;
	}

	byte copy[12];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[10]));

	o_getDeviceGroupState(copy);
}

void TopgunEngine_v2_0::o2_setJoystickScript(const byte *record) {
	if (is32Bit()) {
		byte copy[12];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 6, copy[10]);

		o_setJoystickScript(copy);
		return;
	}

	byte copy[8];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[6]));

	o_setJoystickScript(copy);
}

void TopgunEngine_v2_0::o2_getKeyState(const byte *record) {
	if (is32Bit()) {
		byte copy[12];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 6, copy[10]);

		o_getKeyState(copy);
		return;
	}

	byte copy[8];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[6]));

	o_getKeyState(copy);
}

void TopgunEngine_v2_0::o2_bindKeyScript(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[11]);
		resolveRecordOperand(copy + 6, copy[10]);

		o_bindKeyScript(copy);
		return;
	}

	byte copy[14] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 14 : 8);

	byte keyFlag = copy[6] & 0x02;
	byte scriptFlag = copy[6] & 0x01;

	if (_version >= kVersionV2_0_2) {
		keyFlag = copy[7];
		scriptFlag = copy[6];
	}

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), keyFlag));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), scriptFlag));

	o_bindKeyScript(copy);
}

void TopgunEngine_v2_0::o2_setSpriteLevel(const byte *record) {
	uint16 flagsOffset = is32Bit() ? 10 : 6;
	int32 sprite = resolveScriptOperand(readResourceField(record + 2), record[flagsOffset]);
	int32 level = resolveScriptOperand(readResourceField(record + 2 + scriptFieldSize()), record[flagsOffset + 1]);

	o_setSpriteLevel(sprite, level);
}

void TopgunEngine_v2_0::o2_setSceneEndScript(const byte *record) {
	if (_postSceneEndEnabled)
		postMessage(kMsgV1_2SceneEnd, 0, 0);

	_sceneEndScript = resolveScriptOperand(readResourceField(record + 2), record[is32Bit() ? 6 : 4]);
}

bool TopgunEngine_v2_0::o2_loadUnloadResource(const byte *record) {
	int32 id = resolveScriptOperand(readResourceField(record + 2), record[is32Bit() ? 6 : 4]);
	uint16 type = resourceLib()->resGetType(_file, id);

	if (READ_LE_UINT16(record) == kOpV2_0LoadResource)
		return validateAndGetResourceByType(id, type);

	return destroyResourceObjectByType(id, type);
}

void TopgunEngine_v2_0::o2_setMouseEventScript(const byte *record) {
	if (is32Bit()) {
		byte copy[8];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[6]);

		o_setMouseEventScript(copy);
		return;
	}

	byte copy[6];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[4]));

	o_setMouseEventScript(copy);
}

void TopgunEngine_v2_0::o2_moveSprite(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 3; i++)
			resolveRecordOperand(copy + 2 + 4 * i, copy[14 + i]);

		o_moveSprite(copy);
		return;
	}

	byte copy[12] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 12 : 10);

	for (uint16 i = 0; i < 3; i++) {
		byte flag = copy[8] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[8 + i];

		WRITE_LE_UINT16(copy + 2 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 2 + 2 * i), flag));
	}

	o_moveSprite(copy);
}

void TopgunEngine_v2_0::o2_setPauseScript(const byte *record) {
	_pauseScript = resolveScriptOperand(readResourceField(record + 2), record[is32Bit() ? 6 : 4]);
}

void TopgunEngine_v2_0::o2_playMidi(const byte *record) {
	if (is32Bit()) {
		byte copy[16];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[6]);
		resolveRecordOperand(copy + 12, copy[11]);

		o_playMidi(copy);
		return;
	}

	byte copy[12];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[4]));
	WRITE_LE_UINT16(copy + 10, resolveScriptOperand(READ_LE_UINT16(copy + 10), copy[9]));

	o_playMidi(copy);
}

bool TopgunEngine_v2_0::o2_playWave(const byte *record) {
	if (is32Bit()) {
		byte copy[38];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[6]);
		resolveRecordOperand(copy + 28, copy[35]);

		return o_playWave(READ_LE_UINT32(copy + 2), copy + 8);
	}

	byte copy[32] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 32 : 28);

	uint16 notifyScript = 26;
	byte notifyScriptFlag = copy[8] & 0x08;

	if (_version >= kVersionV2_0_2) {
		notifyScript = 24;
		notifyScriptFlag = copy[29];
	}

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[4]));
	WRITE_LE_UINT16(copy + notifyScript, resolveScriptOperand(READ_LE_UINT16(copy + notifyScript), notifyScriptFlag));

	return o_playWave(READ_LE_UINT16(copy + 2), copy + 6);
}

void TopgunEngine_v2_0::o2_postScript(const byte *record) {
	if (is32Bit()) {
		int32 postedScript = resolveScriptOperand(READ_LE_UINT32(record + 2), record[14]);
		int32 postedArgument1 = resolveScriptOperand(READ_LE_UINT32(record + 6), record[15]);
		int32 postedArgument2 = resolveScriptOperand(READ_LE_UINT32(record + 10), record[16]);

		enqueuePostedScriptRun(postedScript, postedArgument1, postedArgument2);
		return;
	}

	byte scriptFlag = record[8] & 0x01;
	byte argument1Flag = record[8] & 0x02;
	byte argument2Flag = record[8] & 0x04;

	if (_version >= kVersionV2_0_2) {
		scriptFlag = record[8];
		argument1Flag = record[9];
		argument2Flag = record[10];
	}

	uint16 script = resolveScriptOperand(READ_LE_UINT16(record + 2), scriptFlag);
	uint16 argument1 = resolveScriptOperand(READ_LE_UINT16(record + 4), argument1Flag);
	uint16 argument2 = resolveScriptOperand(READ_LE_UINT16(record + 6), argument2Flag);

	enqueuePostedScriptRun(script, argument1, argument2);
}

void TopgunEngine_v2_0::o2_random(const byte *record) {
	if (is32Bit()) {
		byte copy[16];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 6, copy[14]);
		resolveRecordOperand(copy + 10, copy[15]);

		o_random(copy);
		return;
	}

	byte copy[10];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[8]));
	WRITE_LE_UINT16(copy + 6, resolveScriptOperand(READ_LE_UINT16(copy + 6), copy[9]));

	o_random(copy);
}

bool TopgunEngine_v2_0::o2_randomRunScript(byte *record) {
	if (is32Bit()) {
		byte copy[30];
		memcpy(copy, record, sizeof(copy));

		if (copy[4] != 0) {
			resolveRecordOperand(copy + 6, copy[5]);
		} else {
			for (uint16 i = 0; i < TG_SCRIPT_V1_2_4_NUM_SCRIPT_CHOICES; i++)
				resolveRecordOperand(copy + 6 + 4 * i, copy[5] & (1 << i));
		}

		bool ran = o_randomRunScript(copy);

		record[3] = copy[3];

		return ran;
	}

	byte copy[18];
	memcpy(copy, record, sizeof(copy));

	if (copy[4] != 0) {
		WRITE_LE_UINT16(copy + 6, resolveScriptOperand(READ_LE_UINT16(copy + 6), copy[5]));
	} else {
		for (uint16 i = 0; i < TG_SCRIPT_V1_2_4_NUM_SCRIPT_CHOICES; i++)
			WRITE_LE_UINT16(copy + 6 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 6 + 2 * i), copy[5] & (1 << i)));
	}

	bool result = o_randomRunScript(copy);

	record[3] = copy[3];

	return result;
}

void TopgunEngine_v2_0::o2_setBackground(const byte *record) {
	if (is32Bit()) {
		byte copy[30];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 6, copy[14]);
		resolveRecordOperand(copy + 10, copy[15]);

		o_setBackground(copy);
		return;
	}

	byte copy[18] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 18 : TG_SCRIPT_V1_2_7_SET_BACKGROUND_SIZE);

	byte bitmapFlag = copy[8] & 0x01;
	byte alternativeFlag = copy[8] & 0x02;

	if (_version >= kVersionV2_0_2) {
		bitmapFlag = copy[8];
		alternativeFlag = copy[9];
	}

	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), bitmapFlag));
	WRITE_LE_UINT16(copy + 6, resolveScriptOperand(READ_LE_UINT16(copy + 6), alternativeFlag));

	o_setBackground(copy);
}

bool TopgunEngine_v2_0::o2_roundRobinRunScript(byte *record) {
	if (is32Bit()) {
		byte copy[30];
		memcpy(copy, record, sizeof(copy));

		if (copy[4] != 0) {
			resolveRecordOperand(copy + 6, copy[5]);
		} else {
			for (uint16 i = 0; i < TG_SCRIPT_V1_2_4_NUM_SCRIPT_CHOICES; i++)
				resolveRecordOperand(copy + 6 + 4 * i, copy[5] & (1 << i));
		}

		bool ran = o_roundRobinRunScript(copy);

		record[3] = copy[3];

		return ran;
	}

	byte copy[18];
	memcpy(copy, record, sizeof(copy));

	if (copy[4] != 0) {
		WRITE_LE_UINT16(copy + 6, resolveScriptOperand(READ_LE_UINT16(copy + 6), copy[5]));
	} else {
		for (uint16 i = 0; i < TG_SCRIPT_V1_2_4_NUM_SCRIPT_CHOICES; i++)
			WRITE_LE_UINT16(copy + 6 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 6 + 2 * i), copy[5] & (1 << i)));
	}

	bool result = o_roundRobinRunScript(copy);

	record[3] = copy[3];

	return result;
}

void TopgunEngine_v2_0::o2_arithmetic(const byte *record) {
	if (is32Bit()) {
		byte copy[34];
		memcpy(copy, record, sizeof(copy));

		uint32 operandCount = READ_LE_UINT32(copy + 6);

		if (operandCount > TG_SCRIPT_V2_0_ARITHMETIC_MAX_OPERANDS) {
			warning("TopgunEngine_v2_0::o2_arithmetic(): %u operands do not fit in the operation", operandCount);
			operandCount = TG_SCRIPT_V2_0_ARITHMETIC_MAX_OPERANDS;
			WRITE_LE_UINT32(copy + 6, operandCount);
		}

		for (uint32 i = 0; i < operandCount; i++) {
			byte *operand = copy + TG_SCRIPT_V2_0_6_ARITHMETIC_OPERANDS_OFFSET + i * TG_SCRIPT_V2_0_6_ARITHMETIC_OPERAND_SIZE;

			resolveRecordOperand(operand, operand[TG_SCRIPT_V2_0_6_ARITHMETIC_VARIABLE]);
		}

		o_arithmetic(copy);
		return;
	}

	byte copy[24];
	memcpy(copy, record, sizeof(copy));

	uint16 count = READ_LE_UINT16(copy + 4);

	if (count > TG_SCRIPT_V2_0_ARITHMETIC_MAX_OPERANDS) {
		warning("TopgunEngine_v2_0::o2_arithmetic(): %d operands do not fit in the operation", count);
		count = TG_SCRIPT_V2_0_ARITHMETIC_MAX_OPERANDS;
		WRITE_LE_UINT16(copy + 4, count);
	}

	for (uint16 i = 0; i < count; i++) {
		byte *operand = copy + TG_SCRIPT_V1_2_4_ARITHMETIC_OPERANDS_OFFSET + i * TG_SCRIPT_V1_2_4_ARITHMETIC_OPERAND_SIZE;

		WRITE_LE_UINT16(operand, resolveScriptOperand(READ_LE_UINT16(operand), operand[TG_SCRIPT_V2_0_ARITHMETIC_VARIABLE]));
	}

	o_arithmetic(copy);
}

void TopgunEngine_v2_0::o2_setPaletteEntries(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[11]);
		resolveRecordOperand(copy + 6, copy[12]);

		o_setPaletteEntries(copy);
		return;
	}

	byte copy[14] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 14 : 12);

	byte firstFlag = copy[7] & 0x01;
	byte countFlag = copy[7] & 0x02;

	if (_version >= kVersionV2_0_2) {
		firstFlag = copy[7];
		countFlag = copy[8];
	}

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), firstFlag));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), countFlag));

	if (copy[6] == 0 && READ_LE_UINT16(copy + 4) > 1) {
		warning("TopgunEngine_v2_0::o2_setPaletteEntries(): the operation holds one entry, not %d", READ_LE_UINT16(copy + 4));
		WRITE_LE_UINT16(copy + 4, 1);
	}

	o_setPaletteEntries(copy);
}

void TopgunEngine_v2_0::o2_loadPaletteResource(const byte *record) {
	if (is32Bit()) {
		byte copy[8];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[6]);

		o_loadPaletteResource(copy);
		return;
	}

	byte copy[6];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[4]));

	o_loadPaletteResource(copy);
}

bool TopgunEngine_v2_0::o2_setSpritePosition(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 3; i++)
			resolveRecordOperand(copy + 2 + 4 * i, copy[14 + i]);

		return o_setSpritePosition(copy);
	}

	byte copy[12] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 12 : 10);

	for (uint16 i = 0; i < 3; i++) {
		byte flag = copy[8] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[8 + i];

		WRITE_LE_UINT16(copy + 2 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 2 + 2 * i), flag));
	}

	return o_setSpritePosition(copy);
}

bool TopgunEngine_v2_0::o2_setSpriteQueue(const byte *record) {
	if (is32Bit()) {
		int32 spriteId = resolveScriptOperand(READ_LE_UINT32(record + 2), record[11]);
		int32 queueId = resolveScriptOperand(READ_LE_UINT32(record + 6), record[12]);

		return o_setSpriteQueue(spriteId, queueId, record[10] != 0);
	}

	byte spriteFlag = record[7] & 0x01;
	byte queueFlag = record[7] & 0x02;

	if (_version >= kVersionV2_0_2) {
		spriteFlag = record[7];
		queueFlag = record[8];
	}

	uint16 sprite = resolveScriptOperand(READ_LE_UINT16(record + 2), spriteFlag);
	uint16 queue = resolveScriptOperand(READ_LE_UINT16(record + 4), queueFlag);

	return o_setSpriteQueue(sprite, queue, record[6] != 0);
}

void TopgunEngine_v2_0::o2_formatString(const byte *record) {
	if (is32Bit()) {
		byte copy[52] = {};
		uint32 formatSize = sizeof(copy);
		uint32 formatCount = TG_SCRIPT_V2_0_6_FORMAT_COUNT;
		uint32 formatArguments = TG_SCRIPT_V2_0_6_FORMAT_ARGUMENTS_OFFSET;

		if (_version == kVersionV2_0_2_1) {
			formatSize = TG_SCRIPT_V2_0_2_1_FORMAT_STRING_SIZE;
			formatCount = TG_SCRIPT_V2_0_2_1_FORMAT_COUNT;
			formatArguments = TG_SCRIPT_V2_0_2_1_FORMAT_ARGUMENTS_OFFSET;
		}

		memcpy(copy, record, formatSize);

		if (_version != kVersionV2_0_2_1)
			resolveRecordOperand(copy + 6, copy[11]);

		uint32 argumentCount = READ_LE_UINT32(copy + formatCount);

		for (uint32 i = 0; i < argumentCount && i < TG_SCRIPT_V1_2_FORMAT_MAX_ARGUMENTS; i++) {
			byte *argument = copy + formatArguments + TG_SCRIPT_V2_0_6_FORMAT_ARGUMENT_SIZE * i;

			if (argument[4] != 0)
				resolveRecordOperand(argument, argument[5]);
		}

		o_formatString(copy);
		return;
	}

	byte copy[TG_SCRIPT_V2_0_3_FORMAT_STRING_SIZE] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_3) ? TG_SCRIPT_V2_0_3_FORMAT_STRING_SIZE : 32);

	uint16 countOffset = 6;
	uint16 argumentsOffset = TG_SCRIPT_V1_2_FORMAT_ARGUMENTS_OFFSET;

	if (_version >= kVersionV2_0_3) {
		countOffset = TG_SCRIPT_V2_0_3_FORMAT_COUNT;
		argumentsOffset = TG_SCRIPT_V2_0_3_FORMAT_ARGUMENTS_OFFSET;
		WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[TG_SCRIPT_V2_0_3_FORMAT_FLAG]));
	}

	uint16 count = READ_LE_UINT16(copy + countOffset);

	for (uint16 i = 0; i < count && i < TG_SCRIPT_V1_2_FORMAT_MAX_ARGUMENTS; i++) {
		byte *argument = copy + argumentsOffset + TG_STRING_V1_2_4_FORMAT_ARGUMENT_SIZE * i;

		if (argument[2] != 0)
			WRITE_LE_UINT16(argument, resolveScriptOperand(READ_LE_UINT16(argument), argument[3]));
	}

	o_formatString(copy);
}

bool TopgunEngine_v2_0::o2_formatTextObject(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[14]);
		resolveRecordOperand(copy + 6, copy[15]);
		resolveRecordOperand(copy + 10, copy[16]);

		return o_formatTextObject(copy);
	}

	byte copy[12] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_3) ? 12 : 10);

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[8]));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[9]));

	if (_version >= kVersionV2_0_3)
		WRITE_LE_UINT16(copy + 6, resolveScriptOperand(READ_LE_UINT16(copy + 6), copy[10]));

	return o_formatTextObject(copy);
}

void TopgunEngine_v2_0::o2_setTextParam(const byte *record) {
	if (is32Bit()) {
		byte copy[12];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[10]);
		resolveRecordOperand(copy + 6, copy[11]);

		o_setTextParam(copy);
		return;
	}

	byte copy[8];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[6]));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[7]));

	o_setTextParam(copy);
}

void TopgunEngine_v2_0::o2_setScriptTimer(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		if (copy[14] != 0)
			resolveRecordOperand(copy + 10, copy[16]);

		resolveRecordOperand(copy + 6, copy[15]);

		o_setScriptTimer(copy);
		return;
	}

	byte copy[14] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 14 : 12);

	byte wordDelay = copy[10] & 0x01;
	byte delayFlag = copy[10] & 0x04;
	byte scriptFlag = copy[10] & 0x02;

	if (_version >= kVersionV2_0_2) {
		wordDelay = copy[10];
		delayFlag = copy[12];
		scriptFlag = copy[11];
	}

	if (wordDelay != 0)
		WRITE_LE_UINT16(copy + 6, resolveScriptOperand(READ_LE_UINT16(copy + 6), delayFlag));

	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), scriptFlag));

	o_setScriptTimer(copy);
}

void TopgunEngine_v2_0::o2_stopMidi(const byte *record) {
	if (is32Bit()) {
		byte copy[8];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[6]);

		o_stopMidi(copy);
		return;
	}

	byte copy[6];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), copy[4]));

	o_stopMidi(copy);
}

void TopgunEngine_v2_0::o2_stopWave(const byte *record) {
	o_stopWave(resolveScriptOperand(readResourceField(record + 2), record[is32Bit() ? 6 : 4]), record + (is32Bit() ? 8 : 6));
}

void TopgunEngine_v2_0::o2_listRunScript(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 2, copy[16]);
		resolveRecordOperand(copy + 6, copy[17]);

		int32 counterVariable = (int32)READ_LE_UINT32(copy + 10);

		WRITE_LE_UINT32(copy + 10, readVariable(counterVariable));
		o_listRunScript(copy);
		writeVariable(counterVariable, (int32)READ_LE_UINT32(copy + 10));
		return;
	}

	byte copy[12] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 12 : 10);

	byte listFlag = copy[8] & 0x04;
	byte failScriptFlag = copy[8] & 0x08;

	if (_version >= kVersionV2_0_2) {
		listFlag = copy[10];
		failScriptFlag = copy[11];
	}

	WRITE_LE_UINT16(copy + 2, resolveScriptOperand(READ_LE_UINT16(copy + 2), listFlag));
	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), failScriptFlag));

	if (_version >= kVersionV2_0_3) {
		uint16 indexVariable = READ_LE_UINT16(copy + 6);

		WRITE_LE_UINT16(copy + 6, readVariable(indexVariable));
		o_listRunScript(copy);
		writeVariable(indexVariable, READ_LE_UINT16(copy + 6));
		return;
	}

	o_listRunScript(copy);
}

void TopgunEngine_v2_0::o2_transferSprite(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 3; i++)
			resolveRecordOperand(copy + 2 + 4 * i, copy[15 + i]);

		o_transferSprite(copy);
		return;
	}

	byte copy[12] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 12 : 10);

	for (uint16 i = 0; i < 3; i++) {
		byte flag = copy[9] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[9 + i];

		WRITE_LE_UINT16(copy + 2 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 2 + 2 * i), flag));
	}

	o_transferSprite(copy);
}

void TopgunEngine_v2_0::o2_clipLineToRect(const byte *record) {
	if (is32Bit()) {
		byte copy[46];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 7; i++)
			resolveRecordOperand(copy + 10 + 4 * i, copy[38 + i]);

		o_clipLineToRect(copy);
		return;
	}

	byte copy[28] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 28 : 22);

	for (uint16 i = 0; i < 7; i++) {
		byte flag = copy[20] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[20 + i];

		WRITE_LE_UINT16(copy + 6 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 6 + 2 * i), flag));
	}

	o_clipLineToRect(copy);
}

void TopgunEngine_v2_0::o2_isSpriteBusy(const byte *record) {
	if (is32Bit()) {
		byte copy[12];
		memcpy(copy, record, sizeof(copy));

		resolveRecordOperand(copy + 6, copy[10]);

		o_isSpriteBusy(copy);
		return;
	}

	byte copy[8];
	memcpy(copy, record, sizeof(copy));

	WRITE_LE_UINT16(copy + 4, resolveScriptOperand(READ_LE_UINT16(copy + 4), copy[6]));

	o_isSpriteBusy(copy);
}

void TopgunEngine_v2_0::o2_setDisplayZoom(const byte *record) {
	if (is32Bit()) {
		byte copy[18];
		memcpy(copy, record, sizeof(copy));

		for (uint16 i = 0; i < 3; i++)
			resolveRecordOperand(copy + 2 + 4 * i, copy[14 + i]);

		o_setDisplayZoom(copy);
		return;
	}

	byte copy[12] = {};
	memcpy(copy, record, (_version >= kVersionV2_0_2) ? 12 : 10);

	for (uint16 i = 0; i < 3; i++) {
		byte flag = copy[8] & (1 << i);

		if (_version >= kVersionV2_0_2)
			flag = copy[8 + i];

		WRITE_LE_UINT16(copy + 2 + 2 * i, resolveScriptOperand(READ_LE_UINT16(copy + 2 + 2 * i), flag));
	}

	o_setDisplayZoom(copy);
}

} // End of namespace Topgun
