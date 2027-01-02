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

static const byte kScriptOpSizes[] = {
	0, 0, 4, 4, 18, 8, 14, 10, 28, 4,
	4, 4, 12, 2, 4, 8, 24, 14, 18, 12,
	6, 4, 18, 18, 12, 6, 6, 6, 6, 4,
	8, 4, 6, 18, 10, 4, 8, 4, 0, 8,
	8, 8, 10, 0, 2, 2, 8, 6, 10, 12,
	20, 0, 8, 4, 12, 12, 32, 8, 8, 10,
	10, 16, 22, 8, 4, 6, 6, 4, 6, 2,
	10, 6, 6, 6, 0, 12, 0, 0, 0, 0,
	10, 4, 16, 10, 6, 8, 16, 6, 10, 0,
	0, 0, 14, 4, 6, 0, 4, 12, 0, 0,
	0, 0, 0, 0, 0, 0, 4, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 16
};

bool TopgunEngine_v1_2_4::executeScriptOp(byte *ip, int32 *advance) {
	bool result = true;
	int32 size = 0;
	uint16 opcode = READ_LE_UINT16(ip);

	if (_version == kVersionV1_2_3_2 && opcode > TG_SCRIPT_V1_2_3_2_LAST_OPCODE)
		opcode = 0;

	switch (opcode) {
	case kOpV1_2_4CallScript:
		result = o_callScript(ip);
		size = (ip[5] + 3) * 2;
		break;

	case kOpV1_2_4LoadResource: {
		uint16 id = READ_LE_UINT16(ip + 2);

		result = validateAndGetResourceByType(id, resourceLib()->resGetType(_file, operandValue(id)));
		size = 4;
		break;
	}

	case kOpV1_2_4UnloadResource: {
		uint16 id = READ_LE_UINT16(ip + 2);

		result = destroyResourceObjectByType(id, resourceLib()->resGetType(_file, operandValue(id)));
		size = 4;
		break;
	}

	case kOpV1_2_4SetClickScript:
		result = o_setClickScript(ip);
		size = 18;

		if (_version >= kVersionV1_2_7_1)
			size = TG_SCRIPT_V1_2_7_1_SET_CLICK_SCRIPT_SIZE;

		break;

	case kOpV1_2_4SetSpriteQueue:
		result = o_setSpriteQueue(READ_LE_UINT16(ip + 2), READ_LE_UINT16(ip + 4), ip[6] != 0);
		size = 8;
		break;

	case kOpV1_2_4SetBackground:
		o_setBackground(ip);
		size = 14;

		if (_version >= kVersionV1_2_7)
			size = TG_SCRIPT_V1_2_7_SET_BACKGROUND_SIZE;

		break;

	case kOpV1_2_4SetSpriteObjectProperties:
		result = o_setSpriteObjectProperties(ip);
		size = 10;
		break;

	case kOpV1_2_4PlayWave:
		result = o_playWave(READ_LE_UINT16(ip + 2), ip + 4);
		size = 28;
		break;

	case kOpV1_2_4PlayCDTrack:
		o_playCDTrack(ip[2]);
		size = 4;
		break;

	case kOpV1_2_4FadeIn:
	case kOpV1_2_4FadeOut:
		o_fadeInOut(ip);
		size = 4;
		break;

	case kOpV1_2_4BindKeyScript:
		o_bindKeyScript(ip);
		size = 12;
		break;

	case kOpV1_2_4Quit:
		if (_quitSceneName[0] != 0) {
			byte record[TG_SCRIPT_V1_2_6_GOTO_RECORD_SIZE];
			uint16 recordSize = TG_SCRIPT_V1_2_4_GOTO_RECORD_SIZE;
			uint16 releaseOffset = TG_SCRIPT_V1_2_4_GOTO_RELEASE_OFFSET;
			uint16 nameSize = TG_HOST_V1_2_4_SCENE_NAME_SIZE;

			if (_version >= kVersionV1_2_6) {
				recordSize = TG_SCRIPT_V1_2_6_GOTO_RECORD_SIZE;
				releaseOffset = TG_SCRIPT_V1_2_6_GOTO_RELEASE_OFFSET;
				nameSize = TG_HOST_V1_2_6_SCENE_NAME_SIZE;
			}

			memset(record, 0, recordSize);
			WRITE_LE_UINT16(record, kOpV1_2_4GotoScene);
			record[releaseOffset] = 1;
			Common::strlcpy((char *)record + TG_SCRIPT_V1_2_4_GOTO_NAME_OFFSET, _quitSceneName, nameSize);
			o_gotoScene(record);
		} else {
			postMessage(kMsgClose, 1, 0);
		}

		size = 2;
		break;

	case kOpV1_2_4StopCD:
		o_stopCD();
		size = 4;
		break;

	case kOpV1_2_4StopWave:
		o_stopWave(READ_LE_UINT16(ip + 2), ip + 4);
		size = 8;
		break;

	case kOpV1_2_4Arithmetic:
		o_arithmetic(ip);
		size = 24;

		if (_version < kVersionV1_2_3_3)
			size = TG_SCRIPT_V1_2_3_2_ARITHMETIC_SIZE;

		break;

	case kOpV1_2_4ConditionalRunScript:
		result = o_conditionalRunScript(ip, size);
		break;

	case kOpV1_2_4GotoScene:
		o_gotoScene(ip);
		size = TG_SCRIPT_V1_2_4_GOTO_RECORD_SIZE;

		if (_version >= kVersionV1_2_6)
			size = TG_SCRIPT_V1_2_6_GOTO_RECORD_SIZE;

		break;

	case kOpV1_2_4SetScriptTimer:
		o_setScriptTimer(ip);
		size = 12;
		break;

	case kOpV1_2_4CancelScriptTimer:
		o_cancelScriptTimer(ip);
		size = 6;
		break;

	case kOpV1_2_4SetSceneEndScript:
		if (_postSceneEndEnabled)
			postMessage(kMsgV1_2SceneEnd, 0, 0);

		_sceneEndScript = READ_LE_UINT16(ip + 2);
		size = 4;
		break;

	case kOpV1_2_4RandomRunScript:
		result = o_randomRunScript(ip);
		size = 18;
		break;

	case kOpV1_2_4RoundRobinRunScript:
		result = o_roundRobinRunScript(ip);
		size = 18;
		break;

	case kOpV1_2_4TransferSprite:
		o_transferSprite(ip);
		size = 12;
		break;

	case kOpV1_2_4StopSprite:
		o_stopSprite(ip);
		size = 6;

		if (_version < kVersionV1_2_4)
			size = TG_SCRIPT_V1_2_3_2_STOP_SPRITE_SIZE;

		break;

	case kOpV1_2_4SetSpriteQueueIfLoaded: {
		uint16 index = operandValue(READ_LE_UINT16(ip + 2));

		size = 6;

		if (isRecordIndexValid(index, "executeScriptOp") && _records[index].handle != 0)
			result = o_setSpriteQueue(index, operandValue(READ_LE_UINT16(ip + 4)), false);

		break;
	}

	case kOpV1_2_4DebugString:
		if (_debugMode || _version == kVersionV1_2_3_2)
			o_debugString(ip);

		size = 6;
		break;

	case kOpV1_2_4SetSpriteLevel:
		o_setSpriteLevel(READ_LE_UINT16(ip + 2), READ_LE_UINT16(ip + 4));
		size = 6;
		break;

	case kOpV1_2_4SetActivationScript:
		_activationScript = READ_LE_UINT16(ip + 2);
		size = 4;
		break;

	case kOpV1_2_4PostScript:
		enqueuePostedScriptRun((uint16)(operandValue(READ_LE_UINT16(ip + 2)) - TG_HOST_V1_2_4_LITERAL_BIAS),
			(uint16)(operandValue(READ_LE_UINT16(ip + 4)) - TG_HOST_V1_2_4_LITERAL_BIAS),
			(uint16)(operandValue(READ_LE_UINT16(ip + 6)) - TG_HOST_V1_2_4_LITERAL_BIAS));
		size = 8;
		break;

	case kOpV1_2_4CursorMode:
		o_setCursorMode(ip);
		size = 4;
		break;

	case kOpV1_2_4RunScriptIfLoaded: {
		uint16 id = READ_LE_UINT16(ip + 2);

		size = 6;

		if (isResourceObjectLoaded(id, resourceLib()->resGetType(_file, operandValue(id)))) {
			if (READ_LE_UINT16(ip + 4) == 0)
				size = 0;
			else
				runScriptResource(READ_LE_UINT16(ip + 4));
		}

		break;
	}

	case kOpV1_2_4AddCollisionPair:
		result = o_addCollisionPair(ip);
		size = 18;

		if (_version < kVersionV1_2_4)
			size = TG_SCRIPT_V1_2_3_2_COLLISION_PAIR_SIZE;

		break;

	case kOpV1_2_4ListRunScript:
		o_listRunScript(ip);
		size = 10;
		break;

	case kOpV1_2_4SetPauseScript:
		_pauseScript = READ_LE_UINT16(ip + 2);
		size = 4;
		break;

	case kOpV1_2_4MoveSprite:
		o_moveSprite(ip);
		size = 8;
		break;

	case kOpV1_2_4Jump:
		size = READ_LE_UINT16(ip + 2);
		break;

	case kOpV1_2_4ConditionalSkip:
		size = o_conditionalSkip(ip);
		break;

	case kOpV1_2_4SetDisplayZoom:
		o_setDisplayZoom(ip);
		size = 8;
		break;

	case kOpV1_2_4GetSpritePosition:
		o_getSpritePosition(ip);
		size = 8;
		break;

	case kOpV1_2_4FormatTextObject:
		result = o_formatTextObject(ip);
		size = 8;
		break;

	case kOpV1_2_4SetSpriteClipBox:
		o_setSpriteRect(ip);
		size = 10;
		break;

	case kOpV1_2_4Switch:
		size = lookupSwitchOffset(ip);
		break;

	case kOpV1_2_4Stop:
		size = 0;
		break;

	case kOpV1_2_4Nop:
		size = 2;
		break;

	case kOpV1_2_4Random:
		o_random(ip);
		size = 8;
		break;

	case kOpV1_2_4GetKeyState:
		o_getKeyState(ip);
		size = 6;
		break;

	case kOpV1_2_4GetDate:
		o_getDate(ip);
		size = 10;
		break;

	case kOpV1_2_4GetAngle:
		o_getAngle(ip);
		size = 12;
		break;

	case kOpV1_2_4ClipLineToRect:
		o_clipLineToRect(ip);
		size = 20;
		break;

	case kOpV1_2_4SetWallpaper:
		warning("o_setWallpaper UNIMPLEMENTED");
		size = 8;
		break;

	case kOpV1_2_4SetMute:
		audioLib()->audioMute((int8)ip[2]);
		size = 4;
		break;

	case kOpV1_2_4BeginTextEdit:
		result = o_beginTextEdit(ip);
		size = 12;
		break;

	case kOpV1_2_4GetSpriteRect:
		o_getSpriteRect(ip);
		size = 12;
		break;

	case kOpV1_2_4FormatString:
		o_formatString(ip);
		size = 32;
		break;

	case kOpV1_2_4CompareStrings:
	case kOpV1_2_4CompareStringsIgnoreCase:
		o_compareStrings(ip);
		size = 8;
		break;

	case kOpV1_2_4IniRead:
	case kOpV1_2_4IniWrite:
		o_iniAccess(ip);
		size = 10;
		break;

	case kOpV1_2_4SetHoverRegion:
		o_setHoverRegion(ip);
		size = 16;

		if (_version >= kVersionV1_2_9)
			size = TG_SCRIPT_V1_2_9_SET_HOVER_REGION_SIZE;
		else if (_version >= kVersionV1_2_7_1)
			size = TG_SCRIPT_V1_2_7_1_SET_HOVER_REGION_SIZE;

		break;

	case kOpV1_2_4GetIntersect:
		o_getIntersect(ip);
		size = 22;
		break;

	case kOpV1_2_4SetSpritePosition:
		result = o_setSpritePosition(ip);
		size = 8;
		break;

	case kOpV1_2_4SetMouseEventScript:
		o_setMouseEventScript(ip);
		size = 4;
		break;

	case kOpV1_2_4Cosine:
	case kOpV1_2_4Sine:
		o_sineCosine(ip);
		size = 6;
		break;

	case kOpV1_2_4FlushIni:
		o_flushIni(ip);
		size = 4;
		break;

	case kOpV1_2_4IsSpriteBusy:
		o_isSpriteBusy(ip);
		size = 6;
		break;

	case kOpV1_2_4BackupIni:
		o_backupIni();
		size = 2;
		break;

	case kOpV1_2_4GetTime:
		o_getTime(ip);
		size = 10;
		break;

	case kOpV1_2_4SpriteCompositeToBackground:
		o_spriteCompositeToBackground(ip);
		size = 6;
		break;

	case kOpV1_2_4SetJoystickScript:
		o_setJoystickScript(ip);
		size = 6;
		break;

	case kOpV1_2_4SetCursorPosition:
		o_setCursorPosition(ip);
		size = 6;
		break;

	case kOpV1_2_4GetSpriteElementIds:
		o_getSpriteElementIds(ip);
		size = 12;

		if (_version >= kVersionV1_2_7_1)
			size = TG_SCRIPT_V1_2_7_1_GET_ELEMENT_IDS_SIZE;

		break;

	case kOpV1_2_4Expression:
		evaluateExpression(ip + 4);
		size = READ_LE_UINT16(ip + 2);
		break;

	case kOpV1_2_4ConditionalJumpExpression:
		size = o_conditionalJumpExpr(ip);
		break;

	case kOpV1_2_4SwitchExpression:
		size = o_switchExpression(ip);
		break;

	case kOpV1_2_4ConditionalJumpExpressionCopy:
		size = o_conditionalJumpExprCopy(ip);
		break;

	case kOpV1_2_4PlayMidi:
		o_playMidi(ip);
		size = 10;
		break;

	case kOpV1_2_4StopMidi:
		o_stopMidi(ip);
		size = 4;
		break;

	case kOpV1_2_4SetDeviceGroupBinding:
		o_setDeviceGroupBinding(ip);
		size = 16;
		break;

	case kOpV1_2_4DeviceGroupButtonState:
		o_deviceGroupButtonState(ip);
		size = 10;

		if (_version < kVersionV1_2_4)
			size = TG_SCRIPT_V1_2_3_2_DEVICE_STATE_SIZE;

		break;

	case kOpV1_2_4SetDeviceGroupScript:
		o_setDeviceGroupScript(ip);
		size = 6;
		break;

	case kOpV1_2_4DeviceGroupLatch:
		o_deviceGroupLatch(ip);
		size = 8;
		break;

	case kOpV1_2_4SetDeviceGroupBindingB:
		o_setDeviceGroupBindingB(ip);
		size = 16;
		break;

	case kOpV1_2_4SetDeviceGroupFlag:
		o_setDeviceGroupFlag(ip);
		size = 6;
		break;

	case kOpV1_2_4GetDeviceGroupState:
		o_getDeviceGroupState(ip);
		size = 10;
		break;

	case kOpV1_2_4ReturnExpression:
		size = 0;
		_scriptResult = evaluateExpression(ip + 4);
		break;

	case kOpV1_2_4SetMidiParams:
		o_setMidiParams(ip);
		size = 14;
		break;

	case kOpV1_2_4SetVolume:
		o_setVolume(ip);
		size = 4;
		break;

	case kOpV1_2_4SetTextParam:
		o_setTextParam(ip);
		size = 6;
		break;

	case kOpV1_2_4LoadPaletteResource:
		o_loadPaletteResource(ip);
		size = 4;
		break;

	case kOpV1_2_4SetPaletteEntries:
		o_setPaletteEntries(ip);
		size = 12;
		break;

	case kOpV1_2_4SetDebugScriptId:
		_debugScriptId = READ_LE_UINT16(ip + 2);
		size = 4;
		break;

	case kOpV1_2_4SetQuitSceneName:
		if (_version >= kVersionV1_2_6) {
			Common::strlcpy(_quitSceneName, (const char *)ip + 2, TG_HOST_V1_2_6_SCENE_NAME_SIZE);
			size = TG_SCRIPT_V1_2_6_QUIT_SCENE_RECORD_SIZE;
		} else {
			Common::strlcpy(_quitSceneName, (const char *)ip + 2, TG_HOST_V1_2_4_SCENE_NAME_SIZE);
			size = 16;
		}

		break;

	default:
		if (_version == kVersionV1_2_3_3 && opcode == kOpV1_2_3_3SetQueueDoneScript) {
			o_setQueueDoneScript(ip);
			size = TG_SCRIPT_V1_2_3_3_QUEUE_DONE_SIZE;
		} else if (_version >= kVersionV1_2_6 && READ_LE_UINT16(ip) == kOpV1_2_6SetReservedWord) {
			_reservedScriptWord = READ_LE_UINT16(ip + 2);
			size = TG_SCRIPT_V1_2_6_RESERVED_RECORD_SIZE;
		} else if (_version >= kVersionV1_2_6 && READ_LE_UINT16(ip) == kOpV1_2_6Reserved) {
			size = TG_SCRIPT_V1_2_6_RESERVED_RECORD_SIZE;
		} else {
			warning("TopgunEngine_v1_2_4::executeScriptOp(): unknown opcode %d", READ_LE_UINT16(ip));

			if (_version >= kVersionV1_2_6)
				fatalError(115, "Script command failed.");

			result = false;
			size = 0;
		}

		break;
	}

	if (advance)
		*advance = size;

	return result && _fatalCode == 0;
}

int32 TopgunEngine_v1_2_4::getScriptOpSize(const byte *ip) {
	uint16 opcode = READ_LE_UINT16(ip);
	uint16 lastOpcode = TG_SCRIPT_V1_2_4_LAST_OPCODE;

	if (_version >= kVersionV1_2_6)
		lastOpcode = TG_SCRIPT_V1_2_6_LAST_OPCODE;
	else if (_version == kVersionV1_2_3_2)
		lastOpcode = TG_SCRIPT_V1_2_3_2_LAST_OPCODE;
	else if (_version == kVersionV1_2_3_3)
		lastOpcode = TG_SCRIPT_V1_2_3_3_LAST_OPCODE;

	if ((uint16)(opcode - 1) > lastOpcode - 1)
		return 0;

	if (opcode == kOpV1_2_4CallScript)
		return (ip[5] + 3) * 2;

	if (opcode == kOpV1_2_4Expression)
		return READ_LE_UINT16(ip + 2);

	if (opcode == kOpV1_2_4ConditionalJumpExpression)
		return READ_LE_UINT16(ip + 4);

	if (_version >= kVersionV1_2_6) {
		if (opcode == kOpV1_2_4GotoScene)
			return TG_SCRIPT_V1_2_6_GOTO_RECORD_SIZE;

		if (opcode == kOpV1_2_4SetQuitSceneName)
			return TG_SCRIPT_V1_2_6_QUIT_SCENE_RECORD_SIZE;

		if (opcode == kOpV1_2_6SetReservedWord || opcode == kOpV1_2_6Reserved)
			return TG_SCRIPT_V1_2_6_RESERVED_RECORD_SIZE;

		if (opcode > TG_SCRIPT_V1_2_4_LAST_OPCODE)
			return 0;
	}

	if (_version < kVersionV1_2_4) {
		if (opcode == kOpV1_2_4StopSprite)
			return TG_SCRIPT_V1_2_3_2_STOP_SPRITE_SIZE;

		if (opcode == kOpV1_2_4AddCollisionPair)
			return TG_SCRIPT_V1_2_3_2_COLLISION_PAIR_SIZE;

		if (opcode == kOpV1_2_4DeviceGroupButtonState)
			return TG_SCRIPT_V1_2_3_2_DEVICE_STATE_SIZE;

		if (opcode == kOpV1_2_4Arithmetic && _version < kVersionV1_2_3_3)
			return TG_SCRIPT_V1_2_3_2_ARITHMETIC_SIZE;

		if (opcode == kOpV1_2_3_3SetQueueDoneScript)
			return TG_SCRIPT_V1_2_3_3_QUEUE_DONE_SIZE;
	}

	if (_version >= kVersionV1_2_7 && opcode == kOpV1_2_4SetBackground)
		return TG_SCRIPT_V1_2_7_SET_BACKGROUND_SIZE;

	if (_version >= kVersionV1_2_7_1) {
		if (opcode == kOpV1_2_4SetClickScript)
			return TG_SCRIPT_V1_2_7_1_SET_CLICK_SCRIPT_SIZE;

		if (opcode == kOpV1_2_4SetHoverRegion) {
			if (_version >= kVersionV1_2_9)
				return TG_SCRIPT_V1_2_9_SET_HOVER_REGION_SIZE;

			return TG_SCRIPT_V1_2_7_1_SET_HOVER_REGION_SIZE;
		}

		if (opcode == kOpV1_2_4GetSpriteElementIds)
			return TG_SCRIPT_V1_2_7_1_GET_ELEMENT_IDS_SIZE;
	}

	return kScriptOpSizes[opcode];
}

bool TopgunEngine_v1_2_4::enqueuePostedScriptRun(int32 script, int32 argument1, int32 argument2) {
	script = wrapValue(script);
	argument1 = wrapValue(argument1);
	argument2 = wrapValue(argument2);

	uint16 maxRuns = TG_SCRIPT_V1_2_4_MAX_POSTED_RUNS;
	if (_version < kVersionV1_2_3_3)
		maxRuns = TG_SCRIPT_V1_2_3_2_MAX_POSTED_RUNS;

	if (_numPostedScriptRuns >= maxRuns) {
		if (!is32Bit())
			return fatalError(112, "Too many 'run' messages attempted.");

		if (_debugMode)
			return fatalError(112, "Internal program error: Too many run messages.");

		return showFatalErrorCodeBox(1004);
	}

	uint16 recordSize = TG_SCRIPT_V1_2_4_POSTED_RUN_SIZE;
	if (is32Bit())
		recordSize = TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE;
	else if (_version >= kVersionV2_0)
		recordSize = TG_SCRIPT_V2_0_POSTED_RUN_SIZE;

	byte *record = _postedRuns + recordSize * _numPostedScriptRuns;

	memset(record, 0, recordSize);
	writeResourceField(record + 2, script);

	if (_version >= kVersionV2_0) {
		record[callCountOffset()] = 2;
		writeResourceField(record + callHeaderSize(), argument1);
		writeResourceField(record + callHeaderSize() + scriptFieldSize(), argument2);
	} else {
		WRITE_LE_UINT16(record + 6, argument1);

		if (argument1 != 0)
			record[5]++;

		WRITE_LE_UINT16(record + 8, argument2);

		if (argument2 != 0)
			record[5]++;
	}

	_numPostedScriptRuns++;
	return true;
}

bool TopgunEngine_v1_2_4::enqueuePostedRecord(const byte *record) {
	if (_numPostedScriptRuns >= TG_SCRIPT_V1_2_4_MAX_POSTED_RUNS) {
		if (_debugMode)
			return fatalError(112, "Internal program error: Too many run messages.");

		return showFatalErrorCodeBox(1004);
	}

	memcpy(_postedRuns + TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE * _numPostedScriptRuns, record, TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE);
	_numPostedScriptRuns++;

	return true;
}

void TopgunEngine_v1_2_4::servicePostedRunQueue() {
	uint16 index = 0;

	// The runs posted while the queue is being drained wait for the next service
	if (_version >= kVersionV1_2_12) {
		uint16 count = _numPostedScriptRuns;
		uint16 recordSize = TG_SCRIPT_V1_2_4_POSTED_RUN_SIZE;
		if (is32Bit())
			recordSize = TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE;
		else if (_version >= kVersionV2_0)
			recordSize = TG_SCRIPT_V2_0_POSTED_RUN_SIZE;

		while (index < count) {
			if (_version >= kVersionV2_0)
				static_cast<TopgunEngine_v2_0 *>(this)->callScriptWithArguments(_postedRuns + recordSize * index);
			else
				o_callScript(_postedRuns + recordSize * index);

			index++;
		}

		if (_numPostedScriptRuns < count) {
			warning("TopgunEngine_v1_2_4::servicePostedRunQueue(): the queue was cleared while being drained");
			_numPostedScriptRuns = 0;
			return;
		}

		_numPostedScriptRuns -= count;

		if (_numPostedScriptRuns != 0)
			memmove(_postedRuns, _postedRuns + recordSize * count, recordSize * _numPostedScriptRuns);

		return;
	}

	if (_numPostedScriptRuns != 0) {
		do {
			o_callScript(_postedRuns + TG_SCRIPT_V1_2_4_POSTED_RUN_SIZE * index);
			index++;
		} while (index < _numPostedScriptRuns);
	}

	_numPostedScriptRuns = 0;
}

void TopgunEngine_v1_2_4::o_setBackground(const byte *record) {
	uint16 wipeOffset = 0x0A;
	if (_version >= kVersionV2_0_2)
		wipeOffset = 0x0C;
	if (is32Bit())
		wipeOffset = 0x12;

	if (readResourceField(record + wipeOffset) != 0) {
		if (setBackgroundWithWipeEffect(record))
			return;
	}

	setBackgroundByMode(record);
}

void TopgunEngine_v1_2_4::o_gotoScene(const byte *record) {
	uint16 releaseOffset = TG_SCRIPT_V1_2_4_GOTO_RELEASE_OFFSET;
	uint16 backOffset = TG_SCRIPT_V1_2_4_GOTO_BACK_OFFSET;
	uint16 nameSize = TG_HOST_V1_2_4_SCENE_NAME_SIZE;

	if (_version >= kVersionV1_2_6) {
		releaseOffset = TG_SCRIPT_V1_2_6_GOTO_RELEASE_OFFSET;
		backOffset = TG_SCRIPT_V1_2_6_GOTO_BACK_OFFSET;
		nameSize = TG_HOST_V1_2_6_SCENE_NAME_SIZE;
	}

	if (is32Bit()) {
		releaseOffset = TG_SCRIPT_V2_0_6_GOTO_RELEASE_OFFSET;
		backOffset = TG_SCRIPT_V2_0_6_GOTO_BACK_OFFSET;
		nameSize = TG_HOST_V2_0_6_SCENE_NAME_SIZE;
	}

	if (record[backOffset] != 0 && _previousSceneIndex == _currentSceneIndex) {
		postMessage(kMsgClose, 1, 0);
		return;
	}

	_postSceneEndEnabled = (record[releaseOffset] != 0);

	memcpy(_gotoSceneName, record + TG_SCRIPT_V1_2_4_GOTO_NAME_OFFSET, nameSize);

	if (record[backOffset] != 0) {
		if (_previousSceneIndex < _sceneEntries.size())
			memcpy(_gotoSceneName, _sceneEntries[_previousSceneIndex].name, nameSize);
		else
			warning("TopgunEngine_v1_2_4::o_gotoScene(): scene index %d is out of range", _previousSceneIndex);
	}

	if (record[releaseOffset] != 0)
		destroySceneMainObjects(_releaseOnPalette);

	audioLib()->audioClearNotifications();
	postMessage(kMsgV1_2GotoScene, 0, 0);

	for (uint16 i = 0; i < TG_INPUT_V1_2_4_KEY_TABLE_SIZE; i++)
		_keyTable[i] = KeyEntry_v1_2();

	if (_version >= kVersionV1_2_7_2)
		_activationScript = 0;

	if (_version >= kVersionV2_0_4)
		_activateScript = 0;

	_dragSpriteId = 0;
}

} // End of namespace Topgun
