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

bool TopgunEngine_v2_0::executeScriptOp(byte *ip, int32 *advance) {
	bool result = true;
	int32 size = 0;

	switch (scriptOpcode(ip)) {
	case kOpV2_0CallScript:
		result = o_callScript(ip);
		size = (ip[TG_SCRIPT_V2_0_CALL_COUNT] + 4) * 2;

		if (is32Bit())
			size = 4 * ip[TG_SCRIPT_V2_0_6_CALL_COUNT] + TG_SCRIPT_V2_0_6_CALL_HEADER_SIZE;

		break;

	case kOpV2_0Nop:
		size = 2;
		break;

	case kOpV2_0SetActivationScript:
		o2_setActivationScript(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0GetAngle:
		o2_getAngle(ip);
		size = (_version >= kVersionV2_0_2) ? 16 : 14;

		if (is32Bit())
			size = 26;

		break;

	case kOpV2_0StopSprite:
		o2_stopSprite(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0SetHoverRegion:
		o2_setHoverRegion(ip);
		size = (_version >= kVersionV2_0_2) ? 28 : 22;

		if (is32Bit())
			size = 46;

		break;

	case kOpV2_0SetClickScript:
		result = o2_setClickScript(ip);
		size = (_version >= kVersionV2_0_2) ? 24 : 18;

		if (is32Bit())
			size = 38;

		break;

	case kOpV2_0SetSpriteClipBox:
		if (_version >= kVersionV2_0_1)
			o2_setSpriteRect(ip);
		else
			o_setSpriteRect(ip);

		size = is32Bit() ? 20 : 12;
		break;

	case kOpV2_0SpriteCompositeToBackground:
		o2_spriteCompositeToBackground(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0AddCollisionPair:
		result = o2_addCollisionPair(ip);
		size = (_version >= kVersionV2_0_2) ? 22 : 18;

		if (is32Bit())
			size = 32;

		break;

	case kOpV2_0Cosine:
	case kOpV2_0Sine:
		o2_sineCosine(ip);
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0CursorMode:
		o_setCursorMode(ip);
		size = 4;
		break;

	case kOpV2_0SetCursorPosition:
		o2_setCursorPosition(ip);
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0DebugString:
		if (_debugMode)
			o2_debugString(ip);

		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0FlushIni:
		o_flushIni(ip);
		size = is32Bit() ? 6 : 4;
		break;

	case kOpV2_0SetSpriteObjectProperties:
		result = o2_setSpriteObjectProperties(ip);
		size = (_version >= kVersionV2_0_2) ? 12 : 10;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0BeginTextEdit:
		result = o2_beginTextEdit(ip);
		size = (_version >= kVersionV2_0_2) ? 14 : 12;

		if (_version >= kVersionV2_0_3)
			size = TG_TEXT_V2_0_3_EDIT_RECORD_SIZE;

		if (is32Bit())
			size = 24;

		break;

	case kOpV2_0GotoScene:
		o_gotoScene(ip);
		size = is32Bit() ? TG_SCRIPT_V2_0_6_GOTO_RECORD_SIZE : TG_SCRIPT_V1_2_6_GOTO_RECORD_SIZE;
		break;

	case kOpV2_0Quit:
		if (_quitSceneName[0] != 0) {
			byte record[TG_SCRIPT_V2_0_6_GOTO_RECORD_SIZE];
			uint16 releaseOffset = TG_SCRIPT_V1_2_6_GOTO_RELEASE_OFFSET;
			uint16 nameSize = TG_HOST_V1_2_6_SCENE_NAME_SIZE;

			if (is32Bit()) {
				releaseOffset = TG_SCRIPT_V2_0_6_GOTO_RELEASE_OFFSET;
				nameSize = TG_HOST_V2_0_6_SCENE_NAME_SIZE;
			}

			memset(record, 0, sizeof(record));
			WRITE_LE_UINT16(record, kOpV2_0GotoScene);
			record[releaseOffset] = 1;
			Common::strlcpy((char *)record + TG_SCRIPT_V1_2_4_GOTO_NAME_OFFSET, _quitSceneName, nameSize);
			o_gotoScene(record);
		} else {
			postMessage(kMsgClose, 1, 0);
		}

		size = 2;
		break;

	case kOpV2_0SetQuitSceneName:
		if (is32Bit()) {
			Common::strlcpy(_quitSceneName, (const char *)ip + 2, TG_HOST_V2_0_6_SCENE_NAME_SIZE);
			size = TG_SCRIPT_V2_0_6_QUIT_SCENE_RECORD_SIZE;
		} else {
			Common::strlcpy(_quitSceneName, (const char *)ip + 2, TG_HOST_V1_2_6_SCENE_NAME_SIZE);
			size = TG_SCRIPT_V1_2_6_QUIT_SCENE_RECORD_SIZE;
		}

		break;

	case kOpV2_0FadeIn:
	case kOpV2_0FadeOut:
		o_fadeInOut(ip);
		size = is32Bit() ? 6 : 4;
		break;

	case kOpV2_0SetDebugScriptId:
		_debugScriptId = readResourceField(ip + 2);
		size = is32Bit() ? 6 : 4;
		break;

	case kOpV2_0GetSpriteRect:
		o2_getSpriteRect(ip);
		size = is32Bit() ? 24 : 14;
		break;

	case kOpV2_0GetSpriteElementIds:
		o2_getSpriteElementIds(ip);
		size = is32Bit() ? 40 : 22;
		break;

	case kOpV2_0GetDate:
		o_getDate(ip);
		size = is32Bit() ? 18 : 10;
		break;

	case kOpV2_0GetIntersect:
		o2_getIntersect(ip);
		size = (_version >= kVersionV2_0_2) ? 30 : 24;

		if (is32Bit())
			size = 50;

		break;

	case kOpV2_0GetSpritePosition:
		o2_getSpritePosition(ip);
		size = is32Bit() ? 16 : 10;
		break;

	case kOpV2_0GetTime:
		o_getTime(ip);
		size = is32Bit() ? 18 : 10;
		break;

	case kOpV2_0ConditionalRunScript:
		result = o2_conditionalRunScript(ip, size);
		break;

	case kOpV2_0ConditionalSkip:
		size = o2_conditionalSkip(ip);
		break;

	case kOpV2_0ConditionalJumpExpression:
		size = o_conditionalJumpExpr(ip);
		break;

	case kOpV2_0RunScriptIfLoaded:
		size = is32Bit() ? 12 : 8;

		if (!o2_runScriptIfLoaded(ip))
			size = 0;

		break;

	case kOpV2_0SetDeviceGroupBinding:
		o2_setDeviceGroupBinding(ip);
		size = (_version >= kVersionV2_0_2) ? 18 : 16;

		if (is32Bit())
			size = 28;

		break;

	case kOpV2_0DeviceGroupButtonState:
		o2_deviceGroupButtonState(ip);
		size = (_version >= kVersionV2_0_2) ? 12 : 10;

		if (is32Bit())
			size = 16;

		break;

	case kOpV2_0SetDeviceGroupScript:
		o2_setDeviceGroupScript(ip);
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0GetDeviceGroupState:
		o2_getDeviceGroupState(ip);
		size = is32Bit() ? 20 : 12;
		break;

	case kOpV2_0SetJoystickScript:
		o2_setJoystickScript(ip);
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0Jump:
		size = readResourceField(ip + 2);
		break;

	case kOpV2_0GetKeyState:
		o2_getKeyState(ip);
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0BindKeyScript:
		o2_bindKeyScript(ip);
		size = (_version >= kVersionV2_0_2) ? 14 : 8;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0CancelScriptTimer:
		o_cancelScriptTimer(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0SetSpriteLevel:
		o2_setSpriteLevel(ip);
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0SetReservedWord:
		_reservedScriptWord = readResourceField(ip + 2);
		size = 6;
		break;

	case kOpV2_0SetSceneEndScript:
		o2_setSceneEndScript(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0LoadResource:
	case kOpV2_0UnloadResource:
		result = o2_loadUnloadResource(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0SetMouseEventScript:
		o2_setMouseEventScript(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0SetMute:
		audioLib()->audioMute((int8)ip[2]);
		size = 4;
		break;

	case kOpV2_0MoveSprite:
		o2_moveSprite(ip);
		size = (_version >= kVersionV2_0_2) ? 12 : 10;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0SetPauseScript:
		o2_setPauseScript(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0PlayCDTrack:
		o_playCDTrack(ip[2]);
		size = 4;
		break;

	case kOpV2_0PlayMidi:
		o2_playMidi(ip);
		size = is32Bit() ? 16 : 12;
		break;

	case kOpV2_0PlayWave:
		result = o2_playWave(ip);
		size = (_version >= kVersionV2_0_2) ? 32 : 28;

		if (is32Bit())
			size = 38;

		break;

	case kOpV2_0PostScript:
		o2_postScript(ip);
		size = (_version >= kVersionV2_0_2) ? 12 : 10;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0Random:
		o2_random(ip);
		size = is32Bit() ? 16 : 10;
		break;

	case kOpV2_0RandomRunScript:
		result = o2_randomRunScript(ip);
		size = is32Bit() ? 30 : 18;
		break;

	case kOpV2_0IniRead:
	case kOpV2_0IniWrite:
		o_iniAccess(ip);
		size = is32Bit() ? 16 : 10;
		break;

	case kOpV2_0ReturnExpression:
		size = 0;
		_scriptResult = evaluateExpression(ip + 2 + scriptFieldSize());
		break;

	case kOpV2_0Stop:
		size = 0;
		break;

	case kOpV2_0BackupIni:
		o_backupIni();
		size = 2;
		break;

	case kOpV2_0SetBackground:
		o2_setBackground(ip);
		size = (_version >= kVersionV2_0_2) ? 18 : 16;

		if (is32Bit())
			size = 30;

		break;

	case kOpV2_0RoundRobinRunScript:
		result = o2_roundRobinRunScript(ip);
		size = is32Bit() ? 30 : 18;
		break;

	case kOpV2_0Arithmetic:
		o2_arithmetic(ip);
		size = is32Bit() ? 34 : 24;
		break;

	case kOpV2_0Expression:
		evaluateExpression(ip + 2 + scriptFieldSize());
		size = readResourceField(ip + 2);
		break;

	case kOpV2_0SetPaletteEntries:
		o2_setPaletteEntries(ip);
		size = (_version >= kVersionV2_0_2) ? 14 : 12;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0LoadPaletteResource:
		o2_loadPaletteResource(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0SetWallpaper:
		warning("o_setWallpaper UNIMPLEMENTED");
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0SetSpritePosition:
		result = o2_setSpritePosition(ip);
		size = (_version >= kVersionV2_0_2) ? 12 : 10;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0SetSpriteQueue:
		result = o2_setSpriteQueue(ip);
		size = (_version >= kVersionV2_0_2) ? 10 : 8;

		if (is32Bit())
			size = 14;

		break;

	case kOpV2_0FormatString:
		o2_formatString(ip);
		size = (_version >= kVersionV2_0_3) ? TG_SCRIPT_V2_0_3_FORMAT_STRING_SIZE : 32;

		if (is32Bit())
			size = 52;

		if (_version == kVersionV2_0_2_1)
			size = TG_SCRIPT_V2_0_2_1_FORMAT_STRING_SIZE;

		break;

	case kOpV2_0FormatTextObject:
		result = o2_formatTextObject(ip);
		size = (_version >= kVersionV2_0_3) ? 12 : 10;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0SetTextParam:
		o2_setTextParam(ip);
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0SetScriptTimer:
		o2_setScriptTimer(ip);
		size = (_version >= kVersionV2_0_2) ? 14 : 12;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0SetVolume:
		o_setVolume(ip);
		size = (_version >= kVersionV2_0_2) ? 7 : 4;

		if (_version >= kVersionV2_0_3)
			size = 8;

		if (is32Bit())
			size = 10;

		break;

	case kOpV2_0StopCD:
		o_stopCD();
		size = 4;
		break;

	case kOpV2_0StopMidi:
		o2_stopMidi(ip);
		size = is32Bit() ? 8 : 6;
		break;

	case kOpV2_0StopWave:
		o2_stopWave(ip);
		size = is32Bit() ? 12 : 10;
		break;

	case kOpV2_0CompareStrings:
	case kOpV2_0CompareStringsIgnoreCase:
		o_compareStrings(ip);
		size = is32Bit() ? 14 : 8;
		break;

	case kOpV2_0ListRunScript:
		o2_listRunScript(ip);
		size = (_version >= kVersionV2_0_2) ? 12 : 10;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0Switch:
		size = lookupSwitchOffset(ip);
		break;

	case kOpV2_0SwitchExpression:
		size = o_switchExpression(ip);
		break;

	case kOpV2_0TransferSprite:
		o2_transferSprite(ip);
		size = (_version >= kVersionV2_0_2) ? 12 : 10;

		if (is32Bit())
			size = 18;

		break;

	case kOpV2_0ClipLineToRect:
		o2_clipLineToRect(ip);
		size = (_version >= kVersionV2_0_2) ? 28 : 22;

		if (is32Bit())
			size = 46;

		break;

	case kOpV2_0IsSpriteBusy:
		o2_isSpriteBusy(ip);
		size = is32Bit() ? 12 : 8;
		break;

	case kOpV2_0ConditionalJumpExpressionCopy:
		size = o_conditionalJumpExprCopy(ip);
		break;

	case kOpV2_0SetDisplayZoom:
		o2_setDisplayZoom(ip);
		size = (_version >= kVersionV2_0_2) ? 12 : 10;

		if (is32Bit())
			size = 18;

		break;

	default:
		warning("TopgunEngine_v2_0::executeScriptOp(): unknown opcode %d", READ_LE_UINT16(ip));

		if (!is32Bit())
			fatalError(115, "Script command failed.");
		else if (_debugMode)
			fatalError(115, "Internal program error: Script command failed.");
		else
			showFatalErrorCodeBox(1005);

		result = false;
		size = 0;
		break;
	}

	if (advance)
		*advance = size;

	return result && _fatalCode == 0;
}

int32 TopgunEngine_v2_0::getScriptOpSize(const byte *ip) {
	if (is32Bit()) {
		switch (scriptOpcode(ip)) {
		case kOpV2_0CallScript:
			return 4 * ip[TG_SCRIPT_V2_0_6_CALL_COUNT] + TG_SCRIPT_V2_0_6_CALL_HEADER_SIZE;

		case kOpV2_0Nop:
		case kOpV2_0Quit:
		case kOpV2_0Stop:
		case kOpV2_0BackupIni:
			return 2;

		case kOpV2_0CursorMode:
		case kOpV2_0SetMute:
		case kOpV2_0PlayCDTrack:
		case kOpV2_0StopCD:
			return 4;

		case kOpV2_0FlushIni:
		case kOpV2_0FadeIn:
		case kOpV2_0FadeOut:
		case kOpV2_0SetDebugScriptId:
		case kOpV2_0Jump:
		case kOpV2_0SetReservedWord:
			return 6;

		case kOpV2_0SetActivationScript:
		case kOpV2_0StopSprite:
		case kOpV2_0SpriteCompositeToBackground:
		case kOpV2_0CancelScriptTimer:
		case kOpV2_0SetSceneEndScript:
		case kOpV2_0LoadResource:
		case kOpV2_0UnloadResource:
		case kOpV2_0SetMouseEventScript:
		case kOpV2_0SetPauseScript:
		case kOpV2_0LoadPaletteResource:
		case kOpV2_0StopMidi:
			return 8;

		case kOpV2_0SetVolume:
			return 10;

		case kOpV2_0Cosine:
		case kOpV2_0Sine:
		case kOpV2_0SetCursorPosition:
		case kOpV2_0DebugString:
		case kOpV2_0RunScriptIfLoaded:
		case kOpV2_0SetDeviceGroupScript:
		case kOpV2_0SetJoystickScript:
		case kOpV2_0GetKeyState:
		case kOpV2_0SetSpriteLevel:
		case kOpV2_0SetWallpaper:
		case kOpV2_0SetTextParam:
		case kOpV2_0StopWave:
		case kOpV2_0IsSpriteBusy:
			return 12;

		case kOpV2_0SetSpriteQueue:
		case kOpV2_0CompareStrings:
		case kOpV2_0CompareStringsIgnoreCase:
			return 14;

		case kOpV2_0GetSpritePosition:
		case kOpV2_0DeviceGroupButtonState:
		case kOpV2_0PlayMidi:
		case kOpV2_0Random:
		case kOpV2_0IniRead:
		case kOpV2_0IniWrite:
			return 16;

		case kOpV2_0SetSpriteObjectProperties:
		case kOpV2_0GetDate:
		case kOpV2_0GetTime:
		case kOpV2_0BindKeyScript:
		case kOpV2_0MoveSprite:
		case kOpV2_0PostScript:
		case kOpV2_0SetPaletteEntries:
		case kOpV2_0SetSpritePosition:
		case kOpV2_0FormatTextObject:
		case kOpV2_0SetScriptTimer:
		case kOpV2_0ListRunScript:
		case kOpV2_0TransferSprite:
		case kOpV2_0SetDisplayZoom:
			return 18;

		case kOpV2_0SetSpriteClipBox:
		case kOpV2_0GetDeviceGroupState:
			return 20;

		case kOpV2_0BeginTextEdit:
		case kOpV2_0GetSpriteRect:
			return 24;

		case kOpV2_0GetAngle:
		case kOpV2_0ConditionalRunScript:
			return 26;

		case kOpV2_0SetDeviceGroupBinding:
			return 28;

		case kOpV2_0RandomRunScript:
		case kOpV2_0SetBackground:
		case kOpV2_0RoundRobinRunScript:
			return 30;

		case kOpV2_0AddCollisionPair:
			return 32;

		case kOpV2_0Arithmetic:
			return 34;

		case kOpV2_0SetClickScript:
		case kOpV2_0PlayWave:
			return 38;

		case kOpV2_0GetSpriteElementIds:
			return 40;

		case kOpV2_0SetHoverRegion:
		case kOpV2_0ClipLineToRect:
			return 46;

		case kOpV2_0GetIntersect:
			return 50;

		case kOpV2_0FormatString:
			if (_version == kVersionV2_0_2_1)
				return TG_SCRIPT_V2_0_2_1_FORMAT_STRING_SIZE;

			return 52;

		case kOpV2_0SetQuitSceneName:
			return TG_SCRIPT_V2_0_6_QUIT_SCENE_RECORD_SIZE;

		case kOpV2_0GotoScene:
			return TG_SCRIPT_V2_0_6_GOTO_RECORD_SIZE;

		case kOpV2_0ConditionalJumpExpression:
			return READ_LE_UINT32(ip + 6);

		case kOpV2_0Expression:
			return READ_LE_UINT32(ip + 2);

		default:
			return 0;
		}
	}

	if (_version >= kVersionV2_0_3) {
		switch (READ_LE_UINT16(ip)) {
		case kOpV2_0SetVolume:
			return 8;

		case kOpV2_0FormatTextObject:
			return 12;

		case kOpV2_0BeginTextEdit:
			return TG_TEXT_V2_0_3_EDIT_RECORD_SIZE;

		case kOpV2_0FormatString:
			return TG_SCRIPT_V2_0_3_FORMAT_STRING_SIZE;

		default:
			break;
		}
	}

	if (_version >= kVersionV2_0_2) {
		switch (READ_LE_UINT16(ip)) {
		case kOpV2_0SetVolume:
			return 7;

		case kOpV2_0SetSpriteQueue:
			return 10;

		case kOpV2_0SetSpriteObjectProperties:
		case kOpV2_0DeviceGroupButtonState:
		case kOpV2_0MoveSprite:
		case kOpV2_0PostScript:
		case kOpV2_0SetSpritePosition:
		case kOpV2_0ListRunScript:
		case kOpV2_0TransferSprite:
		case kOpV2_0SetDisplayZoom:
			return 12;

		case kOpV2_0BeginTextEdit:
		case kOpV2_0BindKeyScript:
		case kOpV2_0SetPaletteEntries:
		case kOpV2_0SetScriptTimer:
			return 14;

		case kOpV2_0GetAngle:
			return 16;

		case kOpV2_0ConditionalRunScript:
		case kOpV2_0SetDeviceGroupBinding:
		case kOpV2_0SetBackground:
			return 18;

		case kOpV2_0AddCollisionPair:
			return 22;

		case kOpV2_0SetClickScript:
			return 24;

		case kOpV2_0SetHoverRegion:
		case kOpV2_0ClipLineToRect:
			return 28;

		case kOpV2_0GetIntersect:
			return 30;

		case kOpV2_0PlayWave:
			return 32;

		default:
			break;
		}
	}

	switch (READ_LE_UINT16(ip)) {
	case kOpV2_0CallScript:
		return (ip[TG_SCRIPT_V2_0_CALL_COUNT] + 4) * 2;

	case kOpV2_0Nop:
	case kOpV2_0Quit:
	case kOpV2_0Stop:
	case kOpV2_0BackupIni:
		return 2;

	case kOpV2_0CursorMode:
	case kOpV2_0FlushIni:
	case kOpV2_0FadeIn:
	case kOpV2_0FadeOut:
	case kOpV2_0SetDebugScriptId:
	case kOpV2_0Jump:
	case kOpV2_0SetMute:
	case kOpV2_0PlayCDTrack:
	case kOpV2_0SetVolume:
	case kOpV2_0StopCD:
		return 4;

	case kOpV2_0SetActivationScript:
	case kOpV2_0StopSprite:
	case kOpV2_0SpriteCompositeToBackground:
	case kOpV2_0CancelScriptTimer:
	case kOpV2_0SetReservedWord:
	case kOpV2_0SetSceneEndScript:
	case kOpV2_0LoadResource:
	case kOpV2_0SetMouseEventScript:
	case kOpV2_0SetPauseScript:
	case kOpV2_0LoadPaletteResource:
	case kOpV2_0StopMidi:
	case kOpV2_0UnloadResource:
		return 6;

	case kOpV2_0Cosine:
	case kOpV2_0SetCursorPosition:
	case kOpV2_0DebugString:
	case kOpV2_0RunScriptIfLoaded:
	case kOpV2_0SetDeviceGroupScript:
	case kOpV2_0SetJoystickScript:
	case kOpV2_0GetKeyState:
	case kOpV2_0BindKeyScript:
	case kOpV2_0SetSpriteLevel:
	case kOpV2_0SetWallpaper:
	case kOpV2_0SetSpriteQueue:
	case kOpV2_0SetTextParam:
	case kOpV2_0Sine:
	case kOpV2_0CompareStrings:
	case kOpV2_0CompareStringsIgnoreCase:
	case kOpV2_0IsSpriteBusy:
		return 8;

	case kOpV2_0SetSpriteObjectProperties:
	case kOpV2_0GetDate:
	case kOpV2_0GetSpritePosition:
	case kOpV2_0GetTime:
	case kOpV2_0DeviceGroupButtonState:
	case kOpV2_0MoveSprite:
	case kOpV2_0PostScript:
	case kOpV2_0Random:
	case kOpV2_0IniRead:
	case kOpV2_0SetSpritePosition:
	case kOpV2_0FormatTextObject:
	case kOpV2_0StopWave:
	case kOpV2_0ListRunScript:
	case kOpV2_0TransferSprite:
	case kOpV2_0IniWrite:
	case kOpV2_0SetDisplayZoom:
		return 10;

	case kOpV2_0SetSpriteClipBox:
	case kOpV2_0BeginTextEdit:
	case kOpV2_0GetDeviceGroupState:
	case kOpV2_0PlayMidi:
	case kOpV2_0SetPaletteEntries:
	case kOpV2_0SetScriptTimer:
		return 12;

	case kOpV2_0GetAngle:
	case kOpV2_0GetSpriteRect:
	case kOpV2_0ConditionalRunScript:
		return 14;

	case kOpV2_0SetDeviceGroupBinding:
	case kOpV2_0SetBackground:
		return 16;

	case kOpV2_0SetClickScript:
	case kOpV2_0AddCollisionPair:
	case kOpV2_0SetQuitSceneName:
	case kOpV2_0RandomRunScript:
	case kOpV2_0RoundRobinRunScript:
		return 18;

	case kOpV2_0GotoScene:
		return TG_SCRIPT_V1_2_6_GOTO_RECORD_SIZE;

	case kOpV2_0SetHoverRegion:
	case kOpV2_0GetSpriteElementIds:
	case kOpV2_0ClipLineToRect:
		return 22;

	case kOpV2_0GetIntersect:
	case kOpV2_0Arithmetic:
		return 24;

	case kOpV2_0PlayWave:
		return 28;

	case kOpV2_0FormatString:
		return 32;

	case kOpV2_0ConditionalJumpExpression:
		return READ_LE_UINT16(ip + 4);

	case kOpV2_0Expression:
		return READ_LE_UINT16(ip + 2);

	default:
		return 0;
	}
}

bool TopgunEngine_v2_0::callScriptWithArguments(const byte *record) {
	byte frameSlots = record[is32Bit() ? TG_SCRIPT_V2_0_6_CALL_FRAME_SLOTS : TG_SCRIPT_V2_0_CALL_FRAME_SLOTS];
	byte count = record[callCountOffset()];
	int32 destination = (int32)_argumentFrame - frameSlots;

	if (is32Bit() && count > TG_SCRIPT_V2_0_6_CALL_MAX_ARGUMENTS) {
		warning("TopgunEngine_v2_0::callScriptWithArguments(): %d arguments do not fit in the record", count);
		count = TG_SCRIPT_V2_0_6_CALL_MAX_ARGUMENTS;
	}

	for (byte i = 0; i < count; i++) {
		if (destination - i < 0) {
			warning("TopgunEngine_v2_0::callScriptWithArguments(): argument slot %d is out of range", i);
			break;
		}

		setVariableSlot((uint16)(destination - i), readResourceField(record + callHeaderSize() + scriptFieldSize() * i));
	}

	_argumentFrame -= frameSlots;
	bool result = runScriptResource(readResourceField(record + 2));
	_argumentFrame += frameSlots;

	return result;
}

int32 TopgunEngine_v2_0::resolveScriptOperand(int32 value, byte flag) const {
	if (flag == 0)
		return value;

	return readVariable(value);
}

void TopgunEngine_v2_0::resolveRecordOperand(byte *field, byte flag) const {
	writeResourceField(field, resolveScriptOperand(readResourceField(field), flag));
}

void TopgunEngine_v2_0::resolveScriptRect(byte *rect, byte flags) const {
	if (is32Bit()) {
		for (uint16 i = 0; i < 4; i++)
			resolveRecordOperand(rect + 4 * i, flags & (1 << i));

		int32 rectLeft = (int32)READ_LE_UINT32(rect);
		int32 rectTop = (int32)READ_LE_UINT32(rect + 4);
		int32 rectRight = (int32)READ_LE_UINT32(rect + 8);
		int32 rectBottom = (int32)READ_LE_UINT32(rect + 12);

		if (rectRight < rectLeft) {
			WRITE_LE_UINT32(rect, (uint32)rectRight);
			WRITE_LE_UINT32(rect + 8, (uint32)rectLeft);
		}

		if (rectBottom < rectTop) {
			WRITE_LE_UINT32(rect + 4, (uint32)rectBottom);
			WRITE_LE_UINT32(rect + 12, (uint32)rectTop);
		}

		return;
	}

	for (uint16 i = 0; i < 4; i++)
		WRITE_LE_UINT16(rect + 2 * i, resolveScriptOperand(READ_LE_UINT16(rect + 2 * i), flags & (1 << i)));

	int16 left = (int16)READ_LE_UINT16(rect);
	int16 top = (int16)READ_LE_UINT16(rect + 2);
	int16 right = (int16)READ_LE_UINT16(rect + 4);
	int16 bottom = (int16)READ_LE_UINT16(rect + 6);

	if (right < left) {
		WRITE_LE_UINT16(rect, (uint16)right);
		WRITE_LE_UINT16(rect + 4, (uint16)left);
	}

	if (top > bottom) {
		WRITE_LE_UINT16(rect + 2, (uint16)bottom);
		WRITE_LE_UINT16(rect + 6, (uint16)top);
	}
}

void TopgunEngine_v2_0::resolveRecordOperandWord2(byte *record) const {
	if (is32Bit()) {
		resolveRecordOperand(record + 2, record[TG_MOVIE_V2_0_6_COMMAND_RESOURCE_VARIABLE]);
		return;
	}

	WRITE_LE_UINT16(record + 2, resolveScriptOperand(READ_LE_UINT16(record + 2), record[7]));
}

} // End of namespace Topgun
