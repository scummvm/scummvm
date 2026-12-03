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

#include "common/array.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/rect.h"
#include "common/str.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "gui/message.h"

#include "topgun/display.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

uint16 TopgunEngine_v1_2::expressionStackSize() const {
	return is32Bit() ? TG_SCRIPT_V2_0_6_EXPRESSION_STACK_SIZE : TG_SCRIPT_V1_2_EXPRESSION_STACK_SIZE;
}

void TopgunEngine_v1_2::pushExpressionValue(int32 value) {
	if (_expressionStackPointer >= expressionStackSize()) {
		warning("TopgunEngine_v1_2::pushExpressionValue(): the expression stack is full");
		return;
	}

	_expressionStack[_expressionStackPointer] = value;
	_expressionStackPointer++;
}

void TopgunEngine_v1_2::copyStackWords(uint32 first, uint16 *words) const {
	for (uint32 i = 0; i < TG_SCRIPT_V1_2_EXPRESSION_STACK_SIZE; i++)
		words[i] = (first + i < TG_SCRIPT_V1_2_EXPRESSION_STACK_SIZE) ? (uint16)_expressionStack[first + i] : 0;
}

uint16 TopgunEngine_v1_2::expressionTokenOperands(byte code) const {
	if (code >= 17 && code <= 32)
		return 2;

	if (code >= 33 && code <= 38)
		return 1;

	switch (code) {
	case 3:
	case 6:
	case 8:
		return 2;

	case 14:
	case 15:
	case 16:
		return 1;

	case 5:
	case 39:
		return (_version >= kVersionV1_2_3_1) ? 1 : 0;

	case 40:
	case 41:
		return (_version >= kVersionV2_0_2) ? 2 : 0;

	default:
		return 0;
	}
}

int32 TopgunEngine_v1_2::evaluateExpression(const byte *expression) {
	uint16 base = _expressionStackPointer;
	const byte *token = expression;

	while (*token != 0) {
		byte code = *token;
		token++;

		// The later versions leave token 12 unassigned and number every following token one higher
		if (_version >= kVersionV1_2_7_3 && _version != kVersionV1_2_8) {
			if (code == 12)
				continue;

			if (code > 12)
				code--;
		}

		if (_expressionStackPointer < expressionTokenOperands(code)) {
			warning("TopgunEngine_v1_2::evaluateExpression(): the expression stack underflows at token %d", code);
			_expressionStackPointer = base;
			return 0;
		}

		switch (code) {
		case 1:
			pushExpressionValue(readResourceField(token));
			token += scriptFieldSize();
			break;

		case 2:
			pushExpressionValue(variableSlot(variableIndex(readResourceField(token))));
			token += scriptFieldSize();
			break;

		case 3:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = readAddress(wrapValue((int32)((uint32)_expressionStack[_expressionStackPointer - 1] + scriptFieldSize() * (uint32)_expressionStack[_expressionStackPointer])));
			break;

		case 4:
			pushExpressionValue(operandAddress(readResourceField(token)));
			token += scriptFieldSize();
			break;

		case 5:
			if (_version >= kVersionV1_2_3_1)
				_expressionStack[_expressionStackPointer - 1] = readAddress(_expressionStack[_expressionStackPointer - 1]);

			break;

		case 6:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)((uint32)_expressionStack[_expressionStackPointer] * scriptFieldSize() + (uint32)_expressionStack[_expressionStackPointer - 1]));
			break;

		case 8:
			_expressionStackPointer--;
			writeAddress(_expressionStack[_expressionStackPointer - 1], _expressionStack[_expressionStackPointer]);
			_expressionStack[_expressionStackPointer - 1] = _expressionStack[_expressionStackPointer];
			break;

		case 12:
			if (_version >= kVersionV1_2_3_1) {
				exprCallBuiltinFunction(token);
				token += 2 * scriptFieldSize();
			} else {
				if (READ_LE_UINT16(token) > TG_HOST_V1_2_VARIABLE_LAST_INDEX)
					exprCallScript(token);
				else if (READ_LE_UINT16(token + 4) > _expressionStackPointer)
					warning("TopgunEngine_v1_2::evaluateExpression(): the expression stack underflows in the call of built-in %d with %d arguments", READ_LE_UINT16(token), READ_LE_UINT16(token + 4));
				else
					evaluateBuiltinFunction(READ_LE_UINT16(token), READ_LE_UINT16(token + 4));

				token += 6;
			}

			break;

		case 13:
			if (_version >= kVersionV1_2_3_1) {
				exprCallScript(token);
				token += 2 * scriptFieldSize();
			}

			break;

		case 14:
			_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)(0 - (uint32)_expressionStack[_expressionStackPointer - 1]));
			break;

		case 15:
			_expressionStack[_expressionStackPointer - 1] = (_expressionStack[_expressionStackPointer - 1] == 0) ? 1 : 0;
			break;

		case 16:
			_expressionStack[_expressionStackPointer - 1] = wrapValue(~_expressionStack[_expressionStackPointer - 1]);
			break;

		case 17:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)((uint32)_expressionStack[_expressionStackPointer - 1] + (uint32)_expressionStack[_expressionStackPointer]));
			break;

		case 18:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)((uint32)_expressionStack[_expressionStackPointer - 1] - (uint32)_expressionStack[_expressionStackPointer]));
			break;

		case 19:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)((uint32)_expressionStack[_expressionStackPointer] * (uint32)_expressionStack[_expressionStackPointer - 1]));
			break;

		case 20: {
			_expressionStackPointer--;

			if (_expressionStack[_expressionStackPointer] == 0) {
				if (!is32Bit())
					fatalError(111, "A divide by zero was attempted.");
				else if (static_cast<TopgunEngine_v1_2_4 *>(this)->_debugMode)
					fatalError(111, "Internal program error: Divide by zero.");
				else
					showFatalErrorCodeBox(1000);

				return 0;
			}

			int32 dividend = signedValue(_expressionStack[_expressionStackPointer - 1]);
			int32 divisor = signedValue(_expressionStack[_expressionStackPointer]);

			if (divisor == -1 && dividend == (int32)0x80000000)
				warning("TopgunEngine_v1_2::evaluateExpression(): the quotient does not fit in 32 bits");

			_expressionStack[_expressionStackPointer - 1] = wrapValue(divideSigned32(dividend, divisor));
			break;
		}

		case 21: {
			_expressionStackPointer--;

			if (_expressionStack[_expressionStackPointer] == 0) {
				if (!is32Bit())
					fatalError(111, "A divide by zero was attempted.");
				else if (static_cast<TopgunEngine_v1_2_4 *>(this)->_debugMode)
					fatalError(111, "Internal program error: Divide by zero.");
				else
					showFatalErrorCodeBox(1000);

				return 0;
			}

			int32 dividend = signedValue(_expressionStack[_expressionStackPointer - 1]);
			int32 divisor = signedValue(_expressionStack[_expressionStackPointer]);

			if (divisor == -1 && dividend == (int32)0x80000000) {
				warning("TopgunEngine_v1_2::evaluateExpression(): the quotient does not fit in 32 bits");
				_expressionStack[_expressionStackPointer - 1] = 0;
				break;
			}

			_expressionStack[_expressionStackPointer - 1] = wrapValue(dividend % divisor);
			break;
		}

		case 22:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = (_expressionStack[_expressionStackPointer - 1] == _expressionStack[_expressionStackPointer]) ? 1 : 0;
			break;

		case 23:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = (signedValue(_expressionStack[_expressionStackPointer - 1]) <= signedValue(_expressionStack[_expressionStackPointer])) ? 1 : 0;
			break;

		case 24:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = (signedValue(_expressionStack[_expressionStackPointer - 1]) < signedValue(_expressionStack[_expressionStackPointer])) ? 1 : 0;
			break;

		case 25:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = (signedValue(_expressionStack[_expressionStackPointer - 1]) >= signedValue(_expressionStack[_expressionStackPointer])) ? 1 : 0;
			break;

		case 26:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = (signedValue(_expressionStack[_expressionStackPointer - 1]) > signedValue(_expressionStack[_expressionStackPointer])) ? 1 : 0;
			break;

		case 27:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = (_expressionStack[_expressionStackPointer - 1] != _expressionStack[_expressionStackPointer]) ? 1 : 0;
			break;

		case 28:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = (_expressionStack[_expressionStackPointer - 1] != 0 && _expressionStack[_expressionStackPointer] != 0) ? 1 : 0;
			break;

		case 29:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] = (_expressionStack[_expressionStackPointer - 1] != 0 || _expressionStack[_expressionStackPointer] != 0) ? 1 : 0;
			break;

		case 30:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] &= _expressionStack[_expressionStackPointer];
			break;

		case 31:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] |= _expressionStack[_expressionStackPointer];
			break;

		case 32:
			_expressionStackPointer--;
			_expressionStack[_expressionStackPointer - 1] ^= _expressionStack[_expressionStackPointer];
			break;

		case 33: {
			int32 address = _expressionStack[_expressionStackPointer - 1];

			writeAddress(address, wrapValue((int32)((uint32)readAddress(address) + 1)));
			_expressionStack[_expressionStackPointer - 1] = readAddress(address);
			break;
		}

		case 34: {
			int32 address = _expressionStack[_expressionStackPointer - 1];

			_expressionStack[_expressionStackPointer - 1] = readAddress(address);
			writeAddress(address, wrapValue((int32)((uint32)readAddress(address) + 1)));
			break;
		}

		case 35: {
			int32 address = _expressionStack[_expressionStackPointer - 1];

			writeAddress(address, wrapValue((int32)((uint32)readAddress(address) - 1)));
			_expressionStack[_expressionStackPointer - 1] = readAddress(address);
			break;
		}

		case 36: {
			int32 address = _expressionStack[_expressionStackPointer - 1];

			_expressionStack[_expressionStackPointer - 1] = readAddress(address);
			writeAddress(address, wrapValue((int32)((uint32)readAddress(address) - 1)));
			break;
		}

		case 37:
			if (_expressionStack[_expressionStackPointer - 1] == 0) {
				token += scriptFieldSize();
			} else {
				token += signedValue(readResourceField(token));
				pushExpressionValue(1);
			}
			break;

		case 38:
			if (_expressionStack[_expressionStackPointer - 1] != 0) {
				token += scriptFieldSize();
			} else {
				token += signedValue(readResourceField(token));
				pushExpressionValue(0);
			}
			break;

		case 39:
			if (_version >= kVersionV1_2_3_1)
				pushExpressionValue(readAddress(_expressionStack[_expressionStackPointer - 1]));

			break;

		case 40:
			if (_version >= kVersionV2_0_2) {
				_expressionStackPointer--;
				byte count = (byte)(_expressionStack[_expressionStackPointer] & TG_SCRIPT_V2_0_2_SHIFT_COUNT_MASK);
				_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)((uint32)_expressionStack[_expressionStackPointer - 1] << count));
			}

			break;

		case 41:
			if (_version >= kVersionV2_0_2) {
				_expressionStackPointer--;
				byte count = (byte)(_expressionStack[_expressionStackPointer] & TG_SCRIPT_V2_0_2_SHIFT_COUNT_MASK);
				_expressionStack[_expressionStackPointer - 1] = wrapValue(signedValue(_expressionStack[_expressionStackPointer - 1]) >> count);
			}

			break;

		default:
			break;
		}
	}

	_expressionStackPointer = base;

	if (base >= expressionStackSize()) {
		if (!is32Bit() && base == expressionStackSize())
			return _expressionStackPointer;

		warning("TopgunEngine_v1_2::evaluateExpression(): the result is outside the expression stack");
		return 0;
	}

	return wrapValue(_expressionStack[base]);
}

void TopgunEngine_v1_2::exprCallBuiltinFunction(const byte *token) {
	if (is32Bit()) {
		uint32 frameSlots = READ_LE_UINT32(token);
		uint32 argumentCount = READ_LE_UINT32(token + 4);

		if (_version == kVersionV2_0_2_1)
			frameSlots = 0;

		if (argumentCount >= _expressionStackPointer || frameSlots > _argumentFrame) {
			warning("TopgunEngine_v1_2::exprCallBuiltinFunction(): the call with %u arguments and %u frame slots is out of range", argumentCount, frameSlots);
			return;
		}

		uint32 function = _expressionStack[_expressionStackPointer - argumentCount - 1];

		_argumentFrame -= frameSlots;

		if (function <= _lastBuiltinCode)
			evaluateBuiltinFunction(function, argumentCount);
		else if (function - _lastBuiltinCode - 1 <= 0xFFFF)
			exprCallPluginFunction(function - _lastBuiltinCode - 1, argumentCount);
		else
			warning("TopgunEngine_v1_2::exprCallBuiltinFunction(): function %u does not exist", function);

		_argumentFrame += frameSlots;
		return;
	}

	uint16 count = READ_LE_UINT16(token + 2);

	if (count >= _expressionStackPointer) {
		warning("TopgunEngine_v1_2::exprCallBuiltinFunction(): the expression stack underflows in the call with %u arguments", count);
		return;
	}

	uint16 code = _expressionStack[_expressionStackPointer - count - 1];

	uint16 lastBuiltinCode = TG_SCRIPT_V1_2_4_LAST_BUILTIN_CODE;
	if (_version >= kVersionV2_0_3)
		lastBuiltinCode = TG_SCRIPT_V2_0_3_LAST_BUILTIN_CODE;
	else if (_version == kVersionV2_0_2)
		lastBuiltinCode = TG_SCRIPT_V2_0_2_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV2_0_1)
		lastBuiltinCode = TG_SCRIPT_V2_0_1_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV2_0)
		lastBuiltinCode = TG_SCRIPT_V2_0_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_12)
		lastBuiltinCode = TG_SCRIPT_V1_2_12_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_11)
		lastBuiltinCode = TG_SCRIPT_V1_2_11_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_10)
		lastBuiltinCode = TG_SCRIPT_V1_2_10_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_9)
		lastBuiltinCode = TG_SCRIPT_V1_2_9_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_7_3)
		lastBuiltinCode = TG_SCRIPT_V1_2_7_3_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_7_2)
		lastBuiltinCode = TG_SCRIPT_V1_2_7_2_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_7_1)
		lastBuiltinCode = TG_SCRIPT_V1_2_7_1_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_7)
		lastBuiltinCode = TG_SCRIPT_V1_2_7_LAST_BUILTIN_CODE;
	else if (_version >= kVersionV1_2_6)
		lastBuiltinCode = TG_SCRIPT_V1_2_6_LAST_BUILTIN_CODE;
	else if (_version == kVersionV1_2_3_1)
		lastBuiltinCode = TG_SCRIPT_V1_2_3_1_LAST_BUILTIN_CODE;
	else if (_version == kVersionV1_2_3_2)
		lastBuiltinCode = TG_SCRIPT_V1_2_3_2_LAST_BUILTIN_CODE;
	else if (_version == kVersionV1_2_3_3)
		lastBuiltinCode = TG_SCRIPT_V1_2_3_3_LAST_BUILTIN_CODE;
	else if (_version < kVersionV1_2_5)
		lastBuiltinCode--;

	if (code <= lastBuiltinCode)
		evaluateBuiltinFunction(code, count);
	else
		exprCallPluginFunction(code - lastBuiltinCode - 1, count);
}

bool TopgunEngine_v1_2::exprCallScript(const byte *token) {
	int32 script = 0;
	uint32 frameSlots;
	uint32 count;

	if (_version >= kVersionV1_2_3_1) {
		frameSlots = readResourceField(token);
		count = readResourceField(token + scriptFieldSize());
	} else {
		script = READ_LE_UINT16(token);
		frameSlots = READ_LE_UINT16(token + 2);
		count = READ_LE_UINT16(token + 4);
	}

	uint32 limit = _expressionStackPointer;
	if (_version < kVersionV1_2_3_1)
		limit++;

	if (count >= limit || (is32Bit() && frameSlots > _argumentFrame)) {
		warning("TopgunEngine_v1_2::exprCallScript(): the call with %u arguments and %u frame slots is out of range", count, frameSlots);
		return false;
	}

	for (uint32 slot = count; slot > 0; slot--) {
		int32 index = (int32)_argumentFrame - (int32)frameSlots - (int32)(slot - 1);

		_expressionStackPointer--;

		if (index < 0) {
			warning("TopgunEngine_v1_2::exprCallScript(): argument slot %u is out of range", slot - 1);
			continue;
		}

		setVariableSlot((uint16)index, _expressionStack[_expressionStackPointer]);
	}

	_argumentFrame -= frameSlots;

	int32 savedResult = _scriptResult;
	_scriptResult = 0;

	if (_version >= kVersionV1_2_3_1) {
		uint16 bias = (_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;
		if (_version >= kVersionV2_0)
			bias = 0;

		_expressionStackPointer--;
		script = wrapValue(_expressionStack[_expressionStackPointer] - bias);
	}

	bool result = runScriptResource(script);

	pushExpressionValue(_scriptResult);
	_scriptResult = savedResult;
	_argumentFrame += frameSlots;

	return result;
}

void TopgunEngine_v1_2::evaluateBuiltinFunction(uint16 code, uint16 argc) {
	switch (code) {
	case 27: {
		_expressionStackPointer -= argc;

		const char *format = getStringFromId(_expressionStack[_expressionStackPointer]);
		if (!format)
			break;

		uint16 count = (argc > 0) ? argc - 1 : 0;
		Common::Array<FormatArgument_v1_2> arguments;
		arguments.resize(count);

		for (uint16 i = 0; i < count; i++)
			arguments[i].value = _expressionStack[_expressionStackPointer + 1 + i];

		debugC(kDebugScript, "%s", formatWindowsString(format, count ? &arguments[0] : nullptr, count).c_str());

		if (_version >= kVersionV1_2_3_1)
			_expressionStackPointer--;

		break;
	}

	case 46: {
		_expressionStackPointer--;
		int16 minimum = (int16)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int16 maximum = (int16)_expressionStack[_expressionStackPointer];

		if (maximum < minimum) {
			int16 swap = maximum;
			maximum = minimum;
			minimum = swap;
		}

		uint16 random = getRandom15Bit();
		uint16 range = (uint16)(maximum - minimum + 1);
		uint16 pick;

		if (range == 0) {
			warning("TopgunEngine_v1_2::evaluateBuiltinFunction(): the range of built-in 46 holds every number");
			pick = random;
		} else {
			pick = random % range;
		}

		if (_version >= kVersionV1_2_3_1)
			_expressionStack[_expressionStackPointer - 1] = (uint16)(minimum + pick);
		else
			pushExpressionValue((uint16)(minimum + pick));

		break;
	}

	case 47: {
		uint16 key = _expressionStack[_expressionStackPointer - 1];

		_expressionStack[_expressionStackPointer - 1] = (key < TG_HOST_V1_2_KEY_STATE_SIZE && _keyStates[key]) ? 1 : 0;
		break;
	}

	case 49: {
		int16 deltaY = (int16)(_expressionStack[_expressionStackPointer - 1] - _expressionStack[_expressionStackPointer - 3]);

		if (_version >= kVersionV1_2_3_1) {
			int16 deltaX = (int16)(_expressionStack[_expressionStackPointer - 2] - _expressionStack[_expressionStackPointer - 4]);

			_expressionStackPointer -= 4;
			_expressionStack[_expressionStackPointer - 1] = (uint16)utilsLibrary()->getAngle(deltaX, deltaY);
			break;
		}

		// The original also runs the debug string case after pushing the angle, which pops the arguments a second time
		_expressionStackPointer -= 4;
		pushExpressionValue((uint16)utilsLibrary()->getAngle(0, deltaY));
		break;
	}

	case 57:
	case 58: {
		_expressionStackPointer--;
		const char *second = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *first = getStringFromId(_expressionStack[_expressionStackPointer]);

		if (!first || !second)
			break;

		uint16 result = (uint16)compareStringsCustom(first, second, code != 58);

		if (_version >= kVersionV1_2_3_1)
			_expressionStack[_expressionStackPointer - 1] = result;
		else
			pushExpressionValue(result);

		break;
	}

	case 65: {
		int16 angle = (int16)_expressionStack[_expressionStackPointer - 1];

		if (_version >= kVersionV1_2_3_1)
			_expressionStackPointer--;

		_expressionStack[_expressionStackPointer - 1] = (uint16)utilsLibrary()->cosine(angle);
		break;
	}

	case 66: {
		int16 angle = (int16)_expressionStack[_expressionStackPointer - 1];

		if (_version >= kVersionV1_2_3_1)
			_expressionStackPointer--;

		_expressionStack[_expressionStackPointer - 1] = (uint16)utilsLibrary()->sine(angle);
		break;
	}

	case 90: {
		_expressionStackPointer -= argc;
		uint16 sprite = _expressionStack[_expressionStackPointer];

		if (!validateAndGetResourceByType((uint16)(sprite - TG_HOST_V1_2_LITERAL_BIAS), (_version >= kVersionV1_2_3_1) ? (uint16)kResV1_2_4Sprite : (uint16)kResV1_2_3Sprite))
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		spriteLib()->spriteSendMessage(_records[sprite].handle, argc, &_expressionStack[_expressionStackPointer + 1]);

		if (_version >= kVersionV1_2_3_1)
			_expressionStackPointer--;

		break;
	}

	case 91: {
		if (_version < kVersionV1_2_3_1)
			break;

		_expressionStackPointer -= argc;
		uint16 sprite = _expressionStack[_expressionStackPointer];

		if (!validateAndGetResourceByType((uint16)(sprite - TG_HOST_V1_2_LITERAL_BIAS), kResV1_2_4Sprite))
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spritePostMessage(_records[sprite].handle, argc, &_expressionStack[_expressionStackPointer + 1]);
		_expressionStackPointer--;
		break;
	}

	default:
		break;
	}
}

static const uint16 kBuiltinCodesV2_0[] = {
	  0,   0,   0,  98,   0, 142, 121, 218, 219, 217, 220,  49, 118,  25,   0, 111,
	  0,   0, 124,   0,   0, 206, 125,   0, 134, 101,  65,  31,   0, 115,  27, 185,
	184, 188, 102,   0, 191, 233, 234, 196, 199, 126, 123,   0,   0, 227, 190, 187,
	177,   0, 235, 236, 195, 200,   0, 170, 171,  13,   0, 148,  10,  11,   0,  55,
	  0, 116,   0, 207, 161, 162, 139, 140,  62, 129, 163, 160, 144,  40, 133, 167,
	168, 202, 158,  70,   0, 157, 149, 164,   0,   0,   0,   0,   0, 224,   0, 107,
	  0,   0, 137,   0, 221,   0, 130, 110,   0, 105,  47,  12,   0,   0, 204, 150,
	  0,  28,   0, 114,  21,   2, 136, 135,   0, 122,   0, 210,  36, 189, 225, 226,
	180, 231, 232, 223, 183, 186, 194, 198, 201, 112,   0, 153, 108, 109,   9,   0,
	211,   0, 212, 213, 151,   0, 173, 104, 138,  46,   0, 174,   0, 155, 127,   0,
	181,   0,   0,   0,   0, 147, 152,   0, 175,   0, 179, 230, 117, 165,  95,   0,
	193,   0, 146,  97,  96, 192, 229,   0,  63,   5, 203, 178, 228, 166, 145, 169,
	  0, 159,   0,   0,   0, 205,   0, 182, 120,   0,  66, 197, 131,  91,  90, 132,
	222, 128,  14,  81,  15,  57,  58,  99, 100,   0,   0,   0,   0, 209,   0,   3,
	 50,  68, 154,   0,   0, 156,   0, 237, 238, 239, 240, 241, 242, 243, 244, 245,
	246,   0, 247, 248, 249, 155, 250, 156, 251, 251, 252, 251, 253, 254, 255, 256,
	257, 258, 259, 260, 261, 262, 263, 264, 265, 266, 267, 268, 269, 270, 271,
	272, 273, 274
};

void TopgunEngine_v1_2_4::evaluateBuiltinFunction(uint16 code, uint16 argc) {
	if (_version >= kVersionV2_0_7) {
		if (code == TG_SCRIPT_V2_0_7_NO_COMPOSE_BUILTIN)
			code = TG_SCRIPT_V2_0_7_FIRST_NEW_BUILTIN_CODE;
		else if (code >= TG_SCRIPT_V2_0_7_FIRST_SHIFTED_BUILTIN && code <= TG_SCRIPT_V2_0_7_LAST_SHIFTED_BUILTIN)
			code--;
	}

	uint16 libraryCode = code;

	if (_version >= kVersionV2_0) {
		uint16 numCodes = ARRAYSIZE(kBuiltinCodesV2_0);
		if (_version < kVersionV2_0_2)
			numCodes = TG_SCRIPT_V2_0_2_FIRST_NEW_BUILTIN_CODE;
		else if (_version < kVersionV2_0_3)
			numCodes = TG_SCRIPT_V2_0_2_LAST_BUILTIN_CODE;
		else if (_version < kVersionV2_0_4)
			numCodes = TG_SCRIPT_V2_0_6_FIRST_NEW_BUILTIN_CODE;
		else if (_version < kVersionV2_0_5)
			numCodes = TG_SCRIPT_V2_0_5_FIRST_NEW_BUILTIN_CODE;
		else if (_version < kVersionV2_0_7)
			numCodes = TG_SCRIPT_V2_0_7_FIRST_NEW_BUILTIN_CODE;

		if (code >= numCodes)
			return;

		if (_version >= kVersionV2_0_2 && code == 107)
			code = 105;

		if (_version >= kVersionV2_0_3) {
			if (code == 63)
				return;

			if (code == 241)
				code = 63;
		}

		code = kBuiltinCodesV2_0[code];
	}

	uint16 spriteType = kResV1_2_4Sprite;
	if (_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;

	uint16 tableType = kResV1_2_12Table;
	if (_version >= kVersionV2_0_1)
		tableType = kResV2_0_1Table;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	// The built-ins from 157 on exist only in the last version
	if (code > 156 && _version < kVersionV1_2_12)
		return;

	switch (code) {
	case 2:
	case 3: {
		if (_version < kVersionV1_2_10)
			break;

		_expressionStackPointer--;
		int32 id = wrapValue(_expressionStack[_expressionStackPointer]);
		bool result;

		if (code == 3 && is32Bit() && (uint32)id >= (uint32)_numFileResources) {
			result = (builtinDeleteResource(id) != 0);
		} else {
			uint16 type = resourceLib()->resGetType(_file, id);

			if (code == 2)
				result = validateAndGetResourceByType(wrapValue(id - literalBias), type);
			else
				result = destroyResourceObjectByType(wrapValue(id - literalBias), type);
		}

		_expressionStack[_expressionStackPointer - 1] = result ? 1 : 0;
		break;
	}

	case 5: {
		if (_version < kVersionV1_2_10)
			break;

		int32 flag = 0;

		if (argc > 2) {
			_expressionStackPointer--;
			flag = wrapValue(_expressionStack[_expressionStackPointer]);
		}

		_expressionStackPointer--;
		int32 data = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 sprite = _expressionStack[_expressionStackPointer];
		bool result = o_setSpriteQueue(wrapValue(sprite - literalBias), wrapValue(data - literalBias), flag != 0);

		_expressionStack[_expressionStackPointer - 1] = result ? 1 : 0;
		break;
	}

	case 9:
		if (_version < kVersionV1_2_12)
			break;

		_expressionStackPointer--;
		o_playCDTrack((byte)_expressionStack[_expressionStackPointer]);
		break;

	case 10:
	case 11: {
		if (_version < kVersionV1_2_10)
			break;

		byte record[6];
		uint16 operation = code;

		if (_version >= kVersionV2_0)
			operation = (code == 10) ? kOpV2_0FadeIn : kOpV2_0FadeOut;

		_expressionStackPointer--;
		WRITE_LE_UINT16(record, operation);
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		o_fadeInOut(record);
		break;
	}

	case 12: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[18];

		memset(record, 0, sizeof(record));
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		o_bindKeyScript(record);
		break;
	}

	case 13: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[2];
		uint16 operation = kOpV1_2_4Quit;

		if (_version >= kVersionV2_0)
			operation = kOpV2_0Quit;

		WRITE_LE_UINT16(record, operation);
		executeScriptOp(record, nullptr);
		break;
	}

	case 14:
		if (_version >= kVersionV1_2_12)
			o_stopCD();

		break;

	case 15: {
		if (_version < kVersionV1_2_12)
			break;

		byte block[4];

		_expressionStackPointer--;
		WRITE_LE_UINT32(block, (uint32)signedValue(_expressionStack[_expressionStackPointer]));
		_expressionStackPointer--;
		o_stopWave(wrapValue(_expressionStack[_expressionStackPointer] - literalBias), block);
		break;
	}

	case 21: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[8];
		uint16 operation = kOpV1_2_4SetSceneEndScript;

		if (_version >= kVersionV2_0)
			operation = kOpV2_0SetSceneEndScript;

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, operation);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		executeScriptOp(record, nullptr);
		break;
	}

	case 25: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[8];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4StopSprite);
		_expressionStackPointer--;
		record[2 + scriptFieldSize()] = (byte)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_stopSprite(record);
		break;
	}

	case 27: {
		_expressionStackPointer -= argc;

		const char *format = getStringFromId(_expressionStack[_expressionStackPointer]);
		if (!format)
			break;

		uint16 count = (argc > 0) ? argc - 1 : 0;
		Common::Array<FormatArgument_v1_2> arguments;
		arguments.resize(count);

		for (uint16 i = 0; i < count; i++)
			arguments[i].value = _expressionStack[_expressionStackPointer + 1 + i];

		Common::String text = formatWindowsString(format, count ? &arguments[0] : nullptr, count);

		_expressionStackPointer--;

		if (_debugMode || _version == kVersionV1_2_3_2)
			debugC(kDebugScript, "%s", text.c_str());

		break;
	}

	case 28: {
		if (_version < kVersionV1_2_12)
			break;

		_expressionStackPointer--;
		int32 level = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		o_setSpriteLevel(wrapValue(_expressionStack[_expressionStackPointer] - literalBias), level);
		break;
	}

	case 31: {
		if (_version < kVersionV1_2_12)
			break;

		_expressionStackPointer--;
		setCursorMode(wrapValue(_expressionStack[_expressionStackPointer]));
		break;
	}

	case 36: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[18];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4MoveSprite);
		_expressionStackPointer--;
		writeResourceField(record + 2 + 2 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_moveSprite(record);
		break;
	}

	case 40: {
		if (_version < kVersionV1_2_12)
			break;

		_expressionStackPointer--;
		int32 yAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 xAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!validateResourceType(wrapValue(sprite - literalBias), spriteType))
			break;

		if (is32Bit()) {
			if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
				break;

			int32 x = 0;
			int32 y = 0;

			if (_records[sprite].handle != 0)
				spriteLib()->spriteGetPosition(_records[sprite].handle, x, y);

			if (xAddress != 0)
				writeAddress(xAddress, x);

			if (yAddress != 0)
				writeAddress(yAddress, y);

			break;
		}

		// The results are stored through a null segment
		if (xAddress != 0 || yAddress != 0)
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 40 cannot store the position");

		break;
	}

	case 46: {
		_expressionStackPointer--;
		int32 minimum = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 maximum = signedValue(_expressionStack[_expressionStackPointer]);

		if (maximum < minimum) {
			int32 swap = maximum;
			maximum = minimum;
			minimum = swap;
		}

		uint32 random = getRandom15Bit();
		uint32 range = (uint32)wrapValue((int32)((uint32)maximum - (uint32)minimum + 1));
		uint32 pick;

		if (range == 0) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the range of built-in 46 holds every number");
			pick = random;
		} else {
			pick = random % range;
		}

		_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)((uint32)minimum + pick));
		break;
	}

	case 47: {
		int32 key = wrapValue(_expressionStack[_expressionStackPointer - 1]);

		if (is32Bit())
			_expressionStackPointer--;

		_expressionStack[_expressionStackPointer - 1] = builtinGetKeyState(key);
		break;
	}

	case 49: {
		int32 deltaY = wrapCoordinate((int32)((uint32)_expressionStack[_expressionStackPointer - 1] - (uint32)_expressionStack[_expressionStackPointer - 3]));
		int32 deltaX = wrapCoordinate((int32)((uint32)_expressionStack[_expressionStackPointer - 2] - (uint32)_expressionStack[_expressionStackPointer - 4]));

		_expressionStackPointer -= 4;
		_expressionStack[_expressionStackPointer - 1] = wrapValue(utilsLibrary()->getAngle(deltaX, deltaY));
		break;
	}

	case 50:
		if (_version < kVersionV1_2_12)
			break;

		if (is32Bit()) {
			builtinGetRayRectExitPoint();
			break;
		}

		// The two results are stored through a null segment
		_expressionStackPointer -= 9;
		warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 50 cannot store the exit point");
		break;

	case 55: {
		if (_version < kVersionV1_2_12)
			break;

		_expressionStackPointer -= 4;
		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!validateResourceType(wrapValue(sprite - literalBias), spriteType))
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		if (is32Bit()) {
			if (_records[sprite].handle != 0) {
				Common::Rect32 bounds;
				spriteLib()->spriteGetBounds(_records[sprite].handle, bounds);

				writeAddress(_expressionStack[_expressionStackPointer + 1], bounds.left);
				writeAddress(_expressionStack[_expressionStackPointer + 2], bounds.top);
				writeAddress(_expressionStack[_expressionStackPointer + 3], bounds.right);
				writeAddress(_expressionStack[_expressionStackPointer + 4], bounds.bottom);
			}

			break;
		}

		// The bounds are stored through a null segment
		if (_records[sprite].handle != 0)
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 55 cannot store the bounds");

		break;
	}

	case 57:
	case 58: {
		_expressionStackPointer--;
		const char *second = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *first = getStringFromId(_expressionStack[_expressionStackPointer]);

		if (!first || !second)
			break;

		_expressionStack[_expressionStackPointer - 1] = wrapValue(compareStringsCustom(first, second, code != 58));
		break;
	}

	case 62:
		if (_version < kVersionV1_2_12)
			break;

		if (is32Bit()) {
			builtinGetLineIntersection();
			break;
		}

		// The intersection is stored through a null segment
		_expressionStackPointer -= 10;
		warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 62 cannot store the intersection");
		break;

	case 63: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[18];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetSpritePosition);
		_expressionStackPointer--;
		writeResourceField(record + 2 + 2 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_setSpritePosition(record);
		break;
	}

	case 65:
		_expressionStackPointer--;
		_expressionStack[_expressionStackPointer - 1] = wrapValue(utilsLibrary()->cosine(signedValue(_expressionStack[_expressionStackPointer])));
		break;

	case 66:
		_expressionStackPointer--;
		_expressionStack[_expressionStackPointer - 1] = wrapValue(utilsLibrary()->sine(signedValue(_expressionStack[_expressionStackPointer])));
		break;

	case 68: {
		if (_version < kVersionV1_2_4)
			break;

		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);
		uint16 result = 0;

		if (isResourceObjectLoaded(wrapValue(sprite - literalBias), spriteType) && isRecordIndexValid(sprite, "evaluateBuiltinFunction")) {
			if (spriteLib()->spriteIsVisible(_records[sprite].handle) != 0)
				result = 1;
		}

		_expressionStack[_expressionStackPointer - 1] = result;
		break;
	}

	case 70:
		if (_version < kVersionV1_2_12)
			break;

		if (is32Bit()) {
			builtinGetTime();
			break;
		}

		// The time is stored through a null segment
		_expressionStackPointer -= 4;

		if (_expressionStack[_expressionStackPointer] != 0 || _expressionStack[_expressionStackPointer + 1] != 0 ||
				_expressionStack[_expressionStackPointer + 2] != 0 || _expressionStack[_expressionStackPointer + 3] != 0)
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 70 cannot store the time");

		break;

	case 81: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[6];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4StopMidi);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_stopMidi(record);
		break;
	}

	case 90: {
		_expressionStackPointer -= argc;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!validateAndGetResourceByType(wrapValue(sprite - literalBias), spriteType))
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		spriteLib()->spriteSendMessage(_records[sprite].handle, argc, &_expressionStack[_expressionStackPointer + 1]);
		_expressionStackPointer--;
		break;
	}

	case 91: {
		_expressionStackPointer -= argc;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!validateAndGetResourceByType(wrapValue(sprite - literalBias), spriteType))
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		spriteLib()->spritePostMessage(_records[sprite].handle, argc, &_expressionStack[_expressionStackPointer + 1]);
		_expressionStackPointer--;
		break;
	}

	case 95:
		_expressionStackPointer--;
		_expressionStack[_expressionStackPointer - 1] = builtinSetDraggedSpriteId(_expressionStack[_expressionStackPointer]);
		break;

	case 96: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[8];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4LoadPaletteResource);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_loadPaletteResource(record);
		break;
	}

	case 97: {
		if (_version < kVersionV1_2_12)
			break;

		byte record[18];
		uint16 entryOffset = TG_SCRIPT_V1_2_4_PALETTE_ENTRIES_OFFSET;
		if (_version >= kVersionV2_0_2)
			entryOffset = TG_SCRIPT_V2_0_2_PALETTE_ENTRIES_OFFSET;
		if (is32Bit())
			entryOffset = TG_SCRIPT_V2_0_6_PALETTE_ENTRIES_OFFSET;

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetPaletteEntries);
		_expressionStackPointer--;
		record[entryOffset + 2] = (byte)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		record[entryOffset + 1] = (byte)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		record[entryOffset] = (byte)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);

		if (!is32Bit() && READ_LE_UINT16(record + 4) > 1) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 97 holds one entry, not %d", READ_LE_UINT16(record + 4));
			WRITE_LE_UINT16(record + 4, 1);
		}

		o_setPaletteEntries(record);
		break;
	}

	case 98: {
		_expressionStackPointer--;
		int32 value = signedValue(_expressionStack[_expressionStackPointer]);

		_expressionStack[_expressionStackPointer - 1] = wrapValue((value < 0) ? (int32)(0 - (uint32)value) : value);
		break;
	}

	case 99: {
		_expressionStackPointer--;
		const char *text = getStringFromId(_expressionStack[_expressionStackPointer]);
		if (!text)
			break;

		_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)strlen(text));
		break;
	}

	case 100: {
		_expressionStackPointer--;
		int32 start = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *needle = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *text = getStringFromId(_expressionStack[_expressionStackPointer]);
		const char *found = nullptr;

		if (text && needle && (int)strlen(text) > start) {
			if (start < 0)
				warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the start of built-in 100 is negative");
			else
				found = strstr(text + start, needle);
		}

		if (found)
			_expressionStack[_expressionStackPointer - 1] = wrapValue((int32)(found - text));
		else
			_expressionStack[_expressionStackPointer - 1] = wrapValue(-1);

		break;
	}

	case 101: {
		_expressionStackPointer--;
		int32 copy = builtinCopyResource(wrapValue(_expressionStack[_expressionStackPointer]));

		_expressionStack[_expressionStackPointer - 1] = copy;

		if (copy == 0 && is32Bit() && _debugMode)
			fatalError(117, "Internal program error: Can't copy sprite.");

		break;
	}

	case 102: {
		_expressionStackPointer--;
		int32 id = wrapValue(_expressionStack[_expressionStackPointer]);

		if (is32Bit() && (uint32)id < (uint32)_numFileResources)
			_expressionStack[_expressionStackPointer - 1] = destroyResourceObjectByType(id, resourceLib()->resGetType(_file, id)) ? 1 : 0;
		else
			_expressionStack[_expressionStackPointer - 1] = builtinDeleteResource(id);

		break;
	}

	case 104: {
		int32 orientation = 0;

		if (_version >= kVersionV2_0_1 && argc > 1) {
			_expressionStackPointer--;
			orientation = wrapValue(_expressionStack[_expressionStackPointer]);
		}

		_expressionStackPointer--;
		uint16 result = builtinPrintBitmapResource(wrapValue(_expressionStack[_expressionStackPointer]), orientation);

		if (_version >= kVersionV1_2_4)
			_expressionStack[_expressionStackPointer - 1] = result;

		break;
	}

	case 105: {
		int32 previous = _keyHookScript;

		_expressionStackPointer--;
		builtinSetKeyHookScript(_expressionStack[_expressionStackPointer]);

		if (_version >= kVersionV1_2_4)
			_expressionStack[_expressionStackPointer - 1] = operandValue(previous);

		break;
	}

	case 107: {
		_expressionStackPointer--;
		uint16 key = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		uint16 kind = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		uint16 set = (byte)_expressionStack[_expressionStackPointer];

		builtinSetKeyboardSetKey(set, kind, key);
		break;
	}

	case 108: {
		_expressionStackPointer--;
		int32 value = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (sprite != 0 && !isResourceObjectLoaded(wrapValue(sprite - literalBias), spriteType))
			break;

		uint16 handle = 0;

		if (sprite != 0) {
			if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
				break;

			handle = _records[sprite].handle;
		}

		spriteLib()->spritePause(handle, (value != 0) ? 1 : 0);

		if (_version >= kVersionV1_2_9 && (_version < kVersionV2_0_3 || handle == 0))
			setMoviesPaused((byte)value != 0);

		break;
	}

	case 109:
		_expressionStackPointer--;
		builtinPauseTimers(_expressionStack[_expressionStackPointer]);
		break;

	case 110:
		_expressionStackPointer--;
		builtinSetJoystickDistanceMode(wrapValue(_expressionStack[_expressionStackPointer]));
		break;

	case 111: {
		int32 previous = _hoverSpriteScript;

		_expressionStackPointer--;
		builtinSetSpriteHoverScript(_expressionStack[_expressionStackPointer]);

		if (_version >= kVersionV1_2_4)
			_expressionStack[_expressionStackPointer - 1] = operandValue(previous);

		break;
	}

	case 112:
		_expressionStackPointer--;
		audioLib()->audioPause((wrapValue(_expressionStack[_expressionStackPointer]) != 0) ? 1 : 0);
		break;

	case 114: {
		_expressionStackPointer--;
		int32 y1 = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 x1 = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 y0 = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 x0 = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 total = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 step = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 yAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 xAddress = wrapValue(_expressionStack[_expressionStackPointer]);

		if (is32Bit() && total == 0) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the line of built-in 114 has no steps");
			break;
		}

		Common::Point32 point = spriteLib()->spriteLinePoint(step, total, x0, y0, x1, y1);

		writeAddress(xAddress, wrapValue(point.x));
		writeAddress(yAddress, wrapValue(point.y));
		break;
	}

	case 115: {
		_expressionStackPointer--;
		int32 endY = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 endX = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 viaY = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 viaX = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 y0 = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 x0 = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 steps = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 step = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 yAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 xAddress = wrapValue(_expressionStack[_expressionStackPointer]);

		if (is32Bit() && steps == 0) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the curve of built-in 115 has no steps");
			break;
		}

		Common::Point32 point = spriteLib()->spriteCurvePoint(step, steps, x0, y0, viaX, viaY, endX, endY);

		writeAddress(xAddress, wrapValue(point.x));
		writeAddress(yAddress, wrapValue(point.y));
		break;
	}

	case 116: {
		_expressionStackPointer--;
		int32 index = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *text = getStringFromId(_expressionStack[_expressionStackPointer]);
		int32 result = 0;

		if (text) {
			bool inRange = (strlen(text) >= (uint32)index);

			// The later version compares the length with the index as signed numbers
			if (_version >= kVersionV1_2_6) {
				inRange = (signedValue((int32)strlen(text)) >= signedValue(index));

				if (inRange && signedValue(index) < 0) {
					warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the string index %d is negative", signedValue(index));
					inRange = false;
				}
			}

			if (inRange)
				result = wrapValue((int8)text[index]);
		}

		_expressionStack[_expressionStackPointer - 1] = result;
		break;
	}

	case 117: {
		_expressionStackPointer--;
		uint16 character = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 index = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 id = _expressionStack[_expressionStackPointer];

		if (isConstantString(id))
			break;

		char *text = getStringFromId(id);
		if (!text)
			break;

		uint32 maximumIndex = TG_BUILTIN_V1_2_4_MAX_STRING_INDEX;
		if (_version >= kVersionV2_0_7)
			maximumIndex = TG_BUILTIN_V2_0_7_MAX_STRING_INDEX;
		else if (is32Bit())
			maximumIndex = TG_BUILTIN_V2_0_6_MAX_STRING_INDEX;

		if ((uint32)index >= maximumIndex)
			break;

		text[index] = (char)character;
		break;
	}

	case 118: {
		_expressionStackPointer--;
		const char *text = getStringFromId(_expressionStack[_expressionStackPointer]);
		int32 result = 0;

		if (text) {
			char copy[TG_HOST_V2_0_7_STRING_SLOT_SIZE];

			Common::strlcpy(copy, text, stringSlotSize());

			if (is32Bit())
				result = (int32)parseIniInteger(copy);
			else
				result = wrapValue(atoi(copy));
		}

		_expressionStack[_expressionStackPointer - 1] = result;
		break;
	}

	case 120: {
		if (_version < kVersionV1_2_4)
			break;

		_expressionStackPointer--;
		int32 deltaY = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 deltaX = wrapCoordinate(_expressionStack[_expressionStackPointer]);

		spriteLib()->spriteScreenShake(deltaX, deltaY);
		break;
	}

	case 121: {
		_expressionStackPointer--;
		int32 fractionAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 integerAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 addedFraction = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 addedInteger = signedValue(_expressionStack[_expressionStackPointer]);

		int32 integerSum = (int32)((uint32)addedInteger + (uint32)signedValue(readAddress(integerAddress)));
		int32 total = (int32)((uint32)TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE * (uint32)integerSum);
		total = (int32)((uint32)total + (uint32)signedValue(readAddress(fractionAddress)) + (uint32)addedFraction);

		writeAddress(integerAddress, wrapValue(total / TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE));
		writeAddress(fractionAddress, wrapValue(total % TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE));
		break;
	}

	case 122: {
		_expressionStackPointer--;
		int32 fractionAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 integerAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 factorFraction = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 factorInteger = signedValue(_expressionStack[_expressionStackPointer]);

		int32 first = (int32)((uint32)TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE * (uint32)signedValue(readAddress(integerAddress)) + (uint32)signedValue(readAddress(fractionAddress)));
		int32 second = (int32)((uint32)TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE * (uint32)factorInteger + (uint32)factorFraction);
		int32 product = (int32)((uint32)first * (uint32)second);

		writeAddress(integerAddress, wrapValue(product / TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE));
		writeAddress(fractionAddress, wrapValue(product % TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE));
		break;
	}

	case 123: {
		_expressionStackPointer--;
		int32 fractionAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 integerAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 divisorFraction = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 divisorInteger = signedValue(_expressionStack[_expressionStackPointer]);

		int32 divisor = (int32)((uint32)TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE * (uint32)divisorInteger + (uint32)divisorFraction);
		int32 dividend = (int32)((uint32)TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE * (uint32)signedValue(readAddress(integerAddress)) + (uint32)signedValue(readAddress(fractionAddress)));
		int32 quotient = 0;

		if (divisor == 0)
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 123 divides by zero");
		else if (divisor == -1 && dividend == (int32)0x80000000)
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the quotient of built-in 123 does not fit in 32 bits");
		else
			quotient = dividend / divisor;

		writeAddress(integerAddress, wrapValue(quotient / TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE));
		writeAddress(fractionAddress, wrapValue(quotient % TG_BUILTIN_V1_2_4_FIXED_POINT_SCALE));
		break;
	}

	case 124: {
		int32 addresses[4];
		int32 values[4];
		int32 *outputs[4];

		for (int i = 3; i >= 0; i--) {
			_expressionStackPointer--;
			addresses[i] = wrapValue(_expressionStack[_expressionStackPointer]);
		}

		_expressionStackPointer--;
		int32 y2 = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 x2 = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 y1 = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 x1 = signedValue(_expressionStack[_expressionStackPointer]);

		for (int i = 0; i < 4; i++) {
			values[i] = signedValue(readAddress(addresses[i]));
			outputs[i] = &values[i];

			for (int j = 0; j < i; j++) {
				if (is32Bit() && addresses[j] == addresses[i])
					outputs[i] = outputs[j];
			}
		}

		utilsLibrary()->collide(x1, y1, x2, y2, outputs[0], outputs[1], outputs[2], outputs[3]);

		for (int i = 0; i < 4; i++)
			writeAddress(addresses[i], wrapValue(*outputs[i]));

		break;
	}

	case 125:
	case 271: {
		int32 deltaY = 0;
		int32 deltaX = 0;

		if (_version >= kVersionV1_2_10) {
			if (argc == 4) {
				_expressionStackPointer--;
				deltaY = _expressionStack[_expressionStackPointer];
			}

			if (argc >= 3) {
				_expressionStackPointer--;
				deltaX = _expressionStack[_expressionStackPointer];
			}
		}

		_expressionStackPointer--;
		int32 second = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 first = wrapValue(_expressionStack[_expressionStackPointer]);

		_expressionStack[_expressionStackPointer - 1] = builtinBlitBitmapOverlap(first, second, wrapCoordinate(deltaX), wrapCoordinate(deltaY), code == 271);
		break;
	}

	case 126: {
		_expressionStackPointer--;
		int32 y2 = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 x2 = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 y1 = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 x1 = signedValue(_expressionStack[_expressionStackPointer]);

		_expressionStack[_expressionStackPointer - 1] = wrapValue(utilsLibrary()->distance(x1, y1, x2, y2));
		break;
	}

	case 127: {
		_expressionStackPointer--;
		int32 axis = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 angle = signedValue(_expressionStack[_expressionStackPointer]);

		_expressionStack[_expressionStackPointer - 1] = wrapValue(utilsLibrary()->reflectAngle(angle, axis));
		break;
	}

	case 128:
		_expressionStackPointer--;
		_expressionStack[_expressionStackPointer - 1] = wrapValue(utilsLibrary()->squareRoot(signedValue(_expressionStack[_expressionStackPointer])));
		break;

	case 129:
		_expressionStack[_expressionStackPointer - 1] = builtinGetMouseEventScript();
		break;

	case 130:
		_expressionStackPointer--;
		builtinSetJoystickButtonOffsetMode(_expressionStack[_expressionStackPointer]);
		break;

	case 131: {
		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!isResourceObjectLoaded(wrapValue(sprite - literalBias), spriteType)) {
			if (_version >= kVersionV2_0)
				_expressionStack[_expressionStackPointer - 1] = 0;

			break;
		}

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		_expressionStack[_expressionStackPointer - 1] = spriteLib()->spriteGetExtraId(_records[sprite].handle);
		break;
	}

	case 132: {
		_expressionStackPointer--;
		int32 value = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);
		bool available;

		if (_version >= kVersionV2_0)
			available = validateAndGetResourceByType(wrapValue(sprite - literalBias), spriteType);
		else
			available = isResourceObjectLoaded(wrapValue(sprite - literalBias), spriteType);

		if (!available)
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		spriteLib()->spriteSetExtraId(_records[sprite].handle, value);
		break;
	}

	case 133:
		_expressionStackPointer--;
		_expressionStack[_expressionStackPointer - 1] = wrapValue(utilsLibrary()->getQuadrant(signedValue(_expressionStack[_expressionStackPointer])));
		break;

	case 134: {
		_expressionStackPointer--;
		uint16 sameLevelOnly = (wrapValue(_expressionStack[_expressionStackPointer]) != 0) ? 1 : 0;
		_expressionStackPointer--;
		uint16 allowInvisibleSecond = (wrapValue(_expressionStack[_expressionStackPointer]) != 0) ? 1 : 0;
		_expressionStackPointer--;
		uint16 allowInvisibleFirst = (wrapValue(_expressionStack[_expressionStackPointer]) != 0) ? 1 : 0;
		_expressionStackPointer--;
		int32 second = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 first = wrapValue(_expressionStack[_expressionStackPointer]);
		uint16 result = 0;

		if (isResourceObjectLoaded(wrapValue(second - literalBias), spriteType) && isResourceObjectLoaded(wrapValue(first - literalBias), spriteType)) {
			if (isRecordIndexValid(first, "evaluateBuiltinFunction") && isRecordIndexValid(second, "evaluateBuiltinFunction")) {
				if (spriteLib()->spriteHitDetect(_records[first].handle, _records[second].handle, allowInvisibleFirst, allowInvisibleSecond, sameLevelOnly) != 0)
					result = 1;
			}
		}

		_expressionStack[_expressionStackPointer - 1] = result;
		break;
	}

	case 135: {
		_expressionStackPointer--;
		int32 second = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 first = signedValue(_expressionStack[_expressionStackPointer]);

		_expressionStack[_expressionStackPointer - 1] = wrapValue((first > second) ? second : first);
		break;
	}

	case 136: {
		_expressionStackPointer--;
		int32 second = signedValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 first = signedValue(_expressionStack[_expressionStackPointer]);

		_expressionStack[_expressionStackPointer - 1] = wrapValue((first < second) ? second : first);
		break;
	}

	case 137: {
		_expressionStackPointer--;
		int32 flag = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 group = wrapValue(_expressionStack[_expressionStackPointer]);

		builtinReattachDeviceGroup(group, flag);
		break;
	}

	case 138: {
		_expressionStackPointer--;
		int32 y = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 x = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!isResourceObjectLoaded(wrapValue(sprite - literalBias), spriteType))
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		_expressionStack[_expressionStackPointer - 1] = spriteLib()->spriteIsPicked(_records[sprite].handle, x, y);
		break;
	}

	case 139:
		if (is32Bit() && argc == 1) {
			_expressionStackPointer--;
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the drive type of a path is not supported");
			_expressionStack[_expressionStackPointer - 1] = 0;
			break;
		}

		_expressionStack[_expressionStackPointer - 1] = _driveType;
		break;

	case 140:
		_expressionStack[_expressionStackPointer - 1] = _freeMemoryHigh;
		break;

	case 141:
	case 142: {
		bool setsActivateScript = (_version >= kVersionV1_2_5);

		// The later version moves the function from 141 to 142 and leaves 141 empty
		if (_version >= kVersionV1_2_6)
			setsActivateScript = (code == 142);

		if (setsActivateScript) {
			int32 script = wrapValue(_expressionStack[_expressionStackPointer - 1]);

			_activateScript = script ? wrapValue(script - literalBias) : 0;
		}

		break;
	}

	case 144:
		if (_version == kVersionV2_0_2)
			_expressionStack[_expressionStackPointer - 1] = 0;
		else if (_version >= kVersionV1_2_7)
			_expressionStack[_expressionStackPointer - 1] = TG_SCRIPT_V1_2_7_WINDOWS_VERSION;

		break;

	case 145: {
		if (_version < kVersionV1_2_7_1)
			break;

		if (_version >= kVersionV1_2_12) {
			_expressionStackPointer--;
			int32 y = wrapCoordinate(_expressionStack[_expressionStackPointer]);
			_expressionStackPointer--;
			int32 x = wrapCoordinate(_expressionStack[_expressionStackPointer]);

			spriteLib()->spriteSetScrollPos(x, y);
			break;
		}

		uint16 script = _expressionStack[_expressionStackPointer - 1];

		_rubberBandScript = script ? (uint16)(script - TG_HOST_V1_2_4_LITERAL_BIAS) : 0;

		if (script == 0)
			cancelMouseCapture();

		break;
	}

	case 146: {
		if (_version < kVersionV1_2_7_2)
			break;

		_expressionStackPointer--;
		int32 speed = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 movieId = wrapValue(_expressionStack[_expressionStackPointer]);

		uint16 movieType = kResV1_2_6Movie;
		if (_version >= kVersionV2_0_1)
			movieType = kResV2_0_1Movie;
		else if (_version >= kVersionV1_2_12)
			movieType = kResV1_2_12Movie;

		if (!isResourceObjectLoaded(wrapValue(movieId - literalBias), movieType))
			break;

		if (!isRecordIndexValid(movieId, "evaluateBuiltinFunction"))
			break;

		Movie_v1_2 *movie = movieFromHandle(_records[movieId].object);
		if (movie)
			movie->speed = speed;

		break;
	}

	case 147: {
		if (_version < kVersionV1_2_7_2)
			break;

		_expressionStackPointer--;
		int32 seconds = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 script = wrapValue(_expressionStack[_expressionStackPointer]);

		_idleScript = script ? wrapValue(script - literalBias) : 0;

		if (_idleScript != 0) {
			if (is32Bit()) {
				_idleDelay = (uint32)seconds * TG_SCRIPT_V1_2_7_2_IDLE_SECONDS_TO_MS;
			} else {
				// The product is kept as a 16-bit number
				_idleDelay = (uint16)(seconds * TG_SCRIPT_V1_2_7_2_IDLE_SECONDS_TO_MS);
			}

			_idleDeadline = getEngineMillis() + _idleDelay;
		}

		break;
	}

	case 148:
		if (_version < kVersionV1_2_7_2)
			break;

		if (_version < kVersionV1_2_8) {
			_expressionStackPointer--;
			const char *program = getStringFromId(_expressionStack[_expressionStackPointer]);

			if (program)
				launchProgram(program);

			break;
		}

		_expressionStackPointer -= 3;
		warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): extracting an icon from a program file is not supported");
		_expressionStack[_expressionStackPointer - 1] = 0;
		break;

	case 149: {
		if (_version < kVersionV1_2_7_2)
			break;

		if (_version < kVersionV1_2_8) {
			_expressionStackPointer -= 3;
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): extracting an icon from a program file is not supported");
			_expressionStack[_expressionStackPointer - 1] = 0;
			break;
		}

		_expressionStackPointer--;
		int32 id = _expressionStack[_expressionStackPointer];

		if (isConstantString(id))
			break;

		char *text = getStringFromId(id);
		if (text)
			Common::strlcpy(text, "guest", TG_HOST_V1_2_STRING_SLOT_SIZE);

		break;
	}

	case 150: {
		if (_version < kVersionV1_2_7_2)
			break;

		if (_version < kVersionV1_2_8) {
			_expressionStackPointer--;
			break;
		}

		// A single argument is taken in version 1.2.8, whatever the count
		uint16 numArguments = 1;
		if (_version >= kVersionV1_2_9) {
			if (argc > 2)
				numArguments = 3;
			else if (argc > 1)
				numArguments = 2;
		}

		_expressionStackPointer -= numArguments;
		const char *file = getStringFromId(_expressionStack[_expressionStackPointer]);
		bool launched = false;

		if (file)
			launched = launchProgram(file);

		if (file && numArguments == 3 && !is32Bit() && wrapValue(_expressionStack[_expressionStackPointer + 2]) != 0)
			_expressionStack[_expressionStackPointer - 1] = 1;
		else
			_expressionStack[_expressionStackPointer - 1] = launched ? 1 : 0;

		break;
	}

	case 151:
		if (_version >= kVersionV1_2_9) {
			int32 script = wrapValue(_expressionStack[_expressionStackPointer - 1]);

			_waveStartedScript = script ? wrapValue(script - literalBias) : 0;
		} else if (_version == kVersionV1_2_8) {
			_expressionStackPointer--;

			if (_expressionStack[_expressionStackPointer] == 0)
				warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): hiding the main window is not supported");
		} else if (_version >= kVersionV1_2_7_3) {
			_expressionStackPointer--;
			int32 id = _expressionStack[_expressionStackPointer];

			if (isConstantString(id))
				break;

			char *text = getStringFromId(id);
			if (text)
				text[0] = '\0';
		}

		break;

	case 152: {
		if (_version < kVersionV1_2_7_3)
			break;

		if (_version == kVersionV1_2_8) {
			_expressionStackPointer -= argc;

			uint16 result = 0;
			if (argc > 0)
				result = (_expressionStack[_expressionStackPointer] == 0) ? 1 : 0;
			else
				warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 152 has no argument");

			_expressionStack[_expressionStackPointer - 1] = result;
			break;
		}

		_expressionStackPointer--;
		int32 deltaY = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 deltaX = wrapCoordinate(_expressionStack[_expressionStackPointer]);

		if (_version >= kVersionV1_2_12)
			spriteLib()->spriteScroll(deltaX, deltaY, true);
		else
			spriteLib()->spriteScrollScreen(deltaX, deltaY);

		break;
	}

	case 153:
		if (_version >= kVersionV1_2_9) {
			_expressionStackPointer--;
			audioLib()->audioPauseMidi((wrapValue(_expressionStack[_expressionStackPointer]) != 0) ? 1 : 0);
		}

		break;

	case 154:
		if (_version >= kVersionV1_2_9)
			_wallpaperSelectionEnabled = ((byte)_expressionStack[_expressionStackPointer - 1] != 0);

		break;

	case 155: {
		if (_version < kVersionV1_2_10)
			break;

		int32 obfuscation = 0;
		if (_version >= kVersionV2_0_2 && argc > 3) {
			_expressionStackPointer--;
			obfuscation = _expressionStack[_expressionStackPointer];
		}

		_expressionStackPointer -= 3;
		int32 id = _expressionStack[_expressionStackPointer + 2];

		if (is32Bit()) {
			const char *key = getStringFromId(_expressionStack[_expressionStackPointer]);
			const char *valueName = getStringFromId(_expressionStack[_expressionStackPointer + 1]);
			char *destination = nullptr;

			if (!isConstantString(id))
				destination = getStringFromId(id);

			registryReadString(TG_REGISTRY_V2_0_6_COMPANY_KEY, key, valueName, destination, obfuscation);
			break;
		}

		if (_version >= kVersionV2_0_3)
			break;

		// Constant strings are left alone
		if (isConstantString(id))
			break;

		char *text = getStringFromId(id);

		if (text)
			text[0] = '\0';

		break;
	}

	case 156: {
		int32 obfuscation = 0;
		if (_version >= kVersionV2_0_2 && argc > 3) {
			_expressionStackPointer--;
			obfuscation = _expressionStack[_expressionStackPointer];
		}

		if (_version >= kVersionV1_2_10)
			_expressionStackPointer -= 3;

		if (is32Bit()) {
			const char *key = getStringFromId(_expressionStack[_expressionStackPointer]);
			const char *valueName = getStringFromId(_expressionStack[_expressionStackPointer + 1]);
			const char *value = getStringFromId(_expressionStack[_expressionStackPointer + 2]);

			registryWriteString(TG_REGISTRY_V2_0_6_COMPANY_KEY, key, valueName, value, obfuscation);
		}

		break;
	}

	case 157:
		_expressionStackPointer--;
		warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): posting a global atom to the main window is not supported");
		break;

	case 158:
	case 159: {
		if (argc < ((code == 159) ? 2 : 1)) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the expression stack underflows in built-in %d with %d arguments", code, argc);
			_expressionStackPointer -= argc;
			_expressionStack[_expressionStackPointer - 1] = 0;
			break;
		}

		uint16 numIndices = (uint16)(argc - 1);
		int32 indices[TG_BUILTIN_V1_2_12_MAX_TABLE_DIMENSIONS] = {};
		int32 value = 0;
		bool tooManyIndices = false;

		if (code == 159)
			numIndices--;

		for (int16 i = (int16)numIndices - 1; i >= 0; i--) {
			_expressionStackPointer--;

			if (i < TG_BUILTIN_V1_2_12_MAX_TABLE_DIMENSIONS)
				indices[i] = wrapValue(_expressionStack[_expressionStackPointer]);
			else
				tooManyIndices = true;
		}

		if (code == 159) {
			_expressionStackPointer--;
			value = wrapValue(_expressionStack[_expressionStackPointer]);
		}

		_expressionStackPointer--;
		int32 table = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!validateAndGetResourceByType(wrapValue(table - literalBias), tableType))
			break;

		if (!isRecordIndexValid(table, "evaluateBuiltinFunction"))
			break;

		const byte *object = _records[table].data;
		uint32 size = _records[table].size;
		int32 result = 0;

		if (tooManyIndices) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the table access has too many indices");
		} else if (is32Bit()) {
			if (!object || size < TG_RES_V2_0_6_TABLE_HEADER_SIZE) {
				warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the table %d is too short", table);
			} else {
				bool inRange = (READ_LE_UINT32(object + TG_BUILTIN_V2_0_6_TABLE_DIMENSIONS) == numIndices);
				uint32 offset = 0;

				if (inRange) {
					for (uint16 i = 0; i < numIndices; i++)
						offset += (READ_LE_UINT32(object + TG_BUILTIN_V2_0_6_TABLE_STRIDES + 4 * i) * (uint32)indices[i]) << 2;

					inRange = (offset < READ_LE_UINT32(object + TG_BUILTIN_V2_0_6_TABLE_DATA_SIZE));
				}

				if (!inRange) {
					if (_debugMode)
						fatalError(115, "Internal program error: Script command failed.");
					else
						showFatalErrorCodeBox((code == 158) ? 1007 : 1006);
				} else if ((uint64)READ_LE_UINT32(object) + offset + 4 > size) {
					warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the element lies outside the table %d", table);
				} else {
					byte *element = _records[table].data + READ_LE_UINT32(object) + offset;

					if (code == 158) {
						result = (int32)READ_LE_UINT32(element);
					} else {
						WRITE_LE_UINT32(element, value);
						result = 1;
					}
				}
			}
		} else if (object && size >= TG_BUILTIN_V1_2_12_TABLE_HEADER_SIZE && READ_LE_UINT16(object + TG_BUILTIN_V1_2_12_TABLE_DIMENSIONS) == numIndices) {
			uint16 offset = 0;

			for (uint16 i = 0; i < numIndices; i++)
				offset = (uint16)(offset + (uint16)((uint16)(READ_LE_UINT16(object + TG_BUILTIN_V1_2_12_TABLE_STRIDES + 2 * i) * indices[i]) << 1));

			uint32 count = READ_LE_UINT16(object + TG_BUILTIN_V1_2_12_TABLE_COUNT);

			if (offset < 2 * count && TG_BUILTIN_V1_2_12_TABLE_HEADER_SIZE + (uint32)offset + 2 <= size) {
				byte *element = _records[table].data + TG_BUILTIN_V1_2_12_TABLE_HEADER_SIZE + offset;

				if (code == 158) {
					result = READ_LE_UINT16(element);
				} else {
					WRITE_LE_UINT16(element, (uint16)value);
					result = 1;
				}
			}
		}

		_expressionStack[_expressionStackPointer - 1] = result;
		break;
	}

	case 160:
	case 161:
	case 162: {
		int32 dimension = 0;

		if (code != 160) {
			_expressionStackPointer--;
			dimension = wrapValue(_expressionStack[_expressionStackPointer]);
		}

		_expressionStackPointer--;
		int32 table = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!validateAndGetResourceByType(wrapValue(table - literalBias), tableType))
			break;

		if (!isRecordIndexValid(table, "evaluateBuiltinFunction"))
			break;

		const byte *object = _records[table].data;
		uint32 size = _records[table].size;
		int32 result = 0;

		if (is32Bit()) {
			uint32 position = TG_BUILTIN_V2_0_6_TABLE_DIMENSIONS;
			if (code != 160)
				position = TG_BUILTIN_V2_0_6_TABLE_SIZES + 4 * (uint32)dimension;

			if (object && size >= 4 && position <= size - 4)
				result = (int32)READ_LE_UINT32(object + position);
			else
				warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the dimension %d of the table %d cannot be read", dimension, table);
		} else if (code == 160) {
			if (object && size >= TG_BUILTIN_V1_2_12_TABLE_HEADER_SIZE)
				result = READ_LE_UINT16(object + TG_BUILTIN_V1_2_12_TABLE_DIMENSIONS);
		} else if (object && TG_BUILTIN_V1_2_12_TABLE_SIZES + 2 * (uint32)dimension + 2 <= size) {
			result = READ_LE_UINT16(object + TG_BUILTIN_V1_2_12_TABLE_SIZES + 2 * dimension);
		}

		_expressionStack[_expressionStackPointer - 1] = result;
		break;
	}

	case 163: {
		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);
		int32 result = 0;

		if (validateAndGetResourceByType(wrapValue(sprite - literalBias), spriteType) && isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			result = wrapValue(spriteLib()->spriteGetNumCels(_records[sprite].handle));

		_expressionStack[_expressionStackPointer - 1] = result;
		break;
	}

	case 164: {
		_expressionStackPointer--;
		int32 wave = wrapValue(_expressionStack[_expressionStackPointer]);
		int32 result = 0;

		uint16 waveType = kResV1_2_12Wave;
		if (_version >= kVersionV2_0_1)
			waveType = kResV2_0_1Wave;

		if (validateAndGetResourceByType(wrapValue(wave - literalBias), waveType) && isRecordIndexValid(wave, "evaluateBuiltinFunction"))
			result = wrapValue((int32)audioLib()->audioGetWaveSoundTime(_records[wave].handle));

		_expressionStack[_expressionStackPointer - 1] = result;
		break;
	}

	case 165:
	case 166:
	case 169: {
		Common::Rect32 rect;

		_expressionStackPointer--;
		rect.bottom = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		rect.right = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		rect.top = wrapCoordinate(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		rect.left = wrapCoordinate(_expressionStack[_expressionStackPointer]);

		if (code == 166) {
			setScrollBox(rect);
			break;
		}

		if (code == 165) {
			spriteLib()->spriteSetClipBox(&rect);
			break;
		}

		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!validateAndGetResourceByType(wrapValue(sprite - literalBias), spriteType))
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		spriteLib()->spriteSetSpriteClipBox(_records[sprite].handle, &rect);
		break;
	}

	case 167: {
		_expressionStackPointer--;
		int32 bottomAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 rightAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 topAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 leftAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		Common::Rect32 box = spriteLib()->spriteGetScrollBox();

		writeAddress(leftAddress, wrapValue(box.left));
		writeAddress(topAddress, wrapValue(box.top));
		writeAddress(rightAddress, wrapValue(box.right));
		writeAddress(bottomAddress, wrapValue(box.bottom));
		break;
	}

	case 168: {
		_expressionStackPointer--;
		int32 yAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 xAddress = wrapValue(_expressionStack[_expressionStackPointer]);
		Common::Point32 position = spriteLib()->spriteGetScrollPos();

		writeAddress(xAddress, wrapValue(position.x));
		writeAddress(yAddress, wrapValue(position.y));
		break;
	}

	case 170:
	case 171: {
		byte record[TG_SCRIPT_V2_0_6_GOTO_RECORD_SIZE];
		uint16 releaseOffset = TG_SCRIPT_V1_2_6_GOTO_RELEASE_OFFSET;
		uint16 backOffset = TG_SCRIPT_V1_2_6_GOTO_BACK_OFFSET;
		uint16 nameSize = TG_HOST_V1_2_6_SCENE_NAME_SIZE;

		if (is32Bit()) {
			releaseOffset = TG_SCRIPT_V2_0_6_GOTO_RELEASE_OFFSET;
			backOffset = TG_SCRIPT_V2_0_6_GOTO_BACK_OFFSET;
			nameSize = TG_HOST_V2_0_6_SCENE_NAME_SIZE;
		}

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4GotoScene);
		_expressionStackPointer--;
		record[releaseOffset] = (byte)_expressionStack[_expressionStackPointer];

		if (code == 170) {
			_expressionStackPointer--;
			const char *name = getStringFromId(_expressionStack[_expressionStackPointer]);

			if (name) {
				if (strlen(name) >= nameSize)
					warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the scene name '%s' is too long", name);

				Common::strlcpy((char *)record + TG_SCRIPT_V1_2_4_GOTO_NAME_OFFSET, name, nameSize);
			}
		} else {
			record[backOffset] = 1;
		}

		o_gotoScene(record);
		break;
	}

	case 173: {
		_expressionStackPointer--;
		int32 argument2 = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 argument1 = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 script = _expressionStack[_expressionStackPointer];

		enqueuePostedScriptRun(script - literalBias, argument1 - literalBias, argument2 - literalBias);
		break;
	}

	case 174:
	case 175: {
		byte record[30];
		uint16 listFlag = 0x10;
		uint16 scripts = 4;

		if (_version >= kVersionV2_0) {
			listFlag = 4;
			scripts = 6;
		}

		memset(record, 0, sizeof(record));
		record[listFlag] = 1;
		_expressionStackPointer--;
		int32 list = _expressionStack[_expressionStackPointer];
		writeResourceField(record + scripts, list - literalBias);

		int32 entry = -1;

		for (uint32 i = 0; i < _scriptCursors.size() && entry < 0; i++) {
			if (_scriptCursors[i].id == list)
				entry = i;
		}

		if (code == 174) {
			WRITE_LE_UINT16(record, kOpV1_2_4RandomRunScript);

			if (entry >= 0)
				record[3] = (byte)_scriptCursors[entry].randomIndex;

			o_randomRunScript(record);
		} else {
			WRITE_LE_UINT16(record, kOpV1_2_4RoundRobinRunScript);

			if (entry >= 0)
				record[3] = (byte)_scriptCursors[entry].sequentialIndex;

			o_roundRobinRunScript(record);
		}

		entry = -1;

		for (uint32 i = 0; i < _scriptCursors.size() && entry < 0; i++) {
			if (_scriptCursors[i].id == list)
				entry = i;
		}

		if (entry < 0) {
			ScriptCursor_v1_2_12 cursor;

			cursor.id = list;
			_scriptCursors.push_back(cursor);
			entry = _scriptCursors.size() - 1;
		}

		if (code == 174)
			_scriptCursors[entry].randomIndex = record[3];
		else
			_scriptCursors[entry].sequentialIndex = record[3];

		break;
	}

	case 177: {
		byte record[16];
		uint16 typeOffset = 2 + 2 * scriptFieldSize();

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4DeviceGroupButtonState);
		_expressionStackPointer--;

		if (_expressionStack[_expressionStackPointer] != 0)
			record[typeOffset + 1] = 1;
		else
			record[typeOffset + 2] = 1;

		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		o_deviceGroupButtonState(record);
		break;
	}

	case 178:
	case 179:
	case 192:
	case 228:
	case 229:
	case 230: {
		byte record[30];
		uint16 effectOffset = 0x0A;
		uint16 colorOffset = 9;

		if (_version >= kVersionV2_0_2) {
			effectOffset = 0x0C;
			colorOffset = 0x0A;
		}

		if (is32Bit()) {
			effectOffset = 0x12;
			colorOffset = 0x10;
		}

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetBackground);

		if (code == 178 || code == 228 || code == 192 || code == 229)
			writeResourceField(record + 2, 1);

		// The last three arguments of the variants with a wipe describe the effect
		if (code == 228 || code == 229 || code == 230) {
			_expressionStackPointer--;
			writeResourceField(record + effectOffset + 2 * scriptFieldSize(), _expressionStack[_expressionStackPointer]);
			_expressionStackPointer--;
			writeResourceField(record + effectOffset + scriptFieldSize(), _expressionStack[_expressionStackPointer]);
			_expressionStackPointer--;
			writeResourceField(record + effectOffset, _expressionStack[_expressionStackPointer]);
		}

		if (code == 178 || code == 228) {
			_expressionStackPointer--;
			byte blue = (byte)_expressionStack[_expressionStackPointer];
			_expressionStackPointer--;
			byte green = (byte)_expressionStack[_expressionStackPointer];
			_expressionStackPointer--;
			byte red = (byte)_expressionStack[_expressionStackPointer];
			byte color[TG_DISPLAY_PALETTE_ENTRY_SIZE] = { red, green, blue, 1 };
			int16 colorIndex = -1;

			for (uint16 i = 0; i < _filePaletteEntryCount && colorIndex < 0; i++) {
				if (memcmp(_palette + (TG_SCRIPT_V1_2_4_FIRST_PALETTE_ENTRY + i) * TG_DISPLAY_PALETTE_ENTRY_SIZE, color, sizeof(color)) == 0)
					colorIndex = (int16)(TG_SCRIPT_V1_2_4_FIRST_PALETTE_ENTRY + i);
			}

			uint32 paletteRoom = TG_SCRIPT_V1_2_4_MAX_PALETTE_ENTRIES - _maxTransColors;
			if (!is32Bit())
				paletteRoom = (uint16)paletteRoom;

			if (colorIndex < 0 && paletteRoom > _filePaletteEntryCount) {
				colorIndex = (int16)(TG_SCRIPT_V1_2_4_FIRST_PALETTE_ENTRY + _filePaletteEntryCount);
				memcpy(_palette + colorIndex * TG_DISPLAY_PALETTE_ENTRY_SIZE, color, sizeof(color));
				_filePaletteEntryCount++;
			}

			if (colorIndex < 0) {
				uint16 nearest = TG_BUILTIN_V1_2_12_MAX_COLOR_DISTANCE;

				colorIndex = TG_BUILTIN_V1_2_12_NO_NEAREST_COLOR;

				for (uint16 i = 0; i < _filePaletteEntryCount; i++) {
					const byte *entry = _palette + (TG_SCRIPT_V1_2_4_FIRST_PALETTE_ENTRY + i) * TG_DISPLAY_PALETTE_ENTRY_SIZE;
					uint16 distance = (uint16)(ABS((int16)entry[2] - (int16)blue) + ABS((int16)entry[0] - (int16)red) + ABS((int16)entry[1] - (int16)green));

					if (distance < nearest) {
						nearest = distance;
						colorIndex = (int16)(TG_SCRIPT_V1_2_4_FIRST_PALETTE_ENTRY + i);
					}
				}
			}

			if (_version >= kVersionV2_0)
				record[colorOffset] = (byte)colorIndex;
			else
				WRITE_LE_UINT16(record + 8, (uint16)colorIndex);
		} else if (code == 192 || code == 229) {
			_expressionStackPointer--;

			if (_version >= kVersionV2_0)
				record[colorOffset] = (byte)_expressionStack[_expressionStackPointer];
			else
				WRITE_LE_UINT16(record + 8, _expressionStack[_expressionStackPointer]);
		} else {
			_expressionStackPointer--;
			writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
			writeResourceField(record + 2 + 2 * scriptFieldSize(), readResourceField(record + 2 + scriptFieldSize()));
		}

		o_setBackground(record);
		break;
	}

	case 180: {
		byte record[12];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetDeviceGroupScript);
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		int32 previous = o_setDeviceGroupScript(record);

		if (_version >= kVersionV2_0_2)
			_expressionStack[_expressionStackPointer - 1] = previous;

		break;
	}

	case 181: {
		byte record[18];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetPaletteEntries);
		record[2 + 2 * scriptFieldSize()] = 1;
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		o_setPaletteEntries(record);
		break;
	}

	case 182:
		_expressionStackPointer -= 3;
		warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): setting the wallpaper is not supported");
		break;

	case 183:
	case 184:
	case 185: {
		byte record[46];
		uint16 fieldSize = scriptFieldSize();

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetHoverRegion);

		if (code == 185) {
			record[2 + 9 * fieldSize] = 1;
		} else {
			if (code == 183) {
				_expressionStackPointer--;
				writeResourceField(record + 2 + 5 * fieldSize, _expressionStack[_expressionStackPointer] - literalBias);
				_expressionStackPointer--;
				writeResourceField(record + 2 + 4 * fieldSize, _expressionStack[_expressionStackPointer] - literalBias);

				if (_version >= kVersionV2_0_3) {
					writeResourceField(record + 2 + 6 * fieldSize, readResourceField(record + 2 + 4 * fieldSize));
					writeResourceField(record + 2 + 7 * fieldSize, readResourceField(record + 2 + 5 * fieldSize));
				}
			}

			_expressionStackPointer--;
			writeResourceField(record + 2 + 3 * fieldSize, _expressionStack[_expressionStackPointer] - literalBias);
			_expressionStackPointer--;
			writeResourceField(record + 2 + 2 * fieldSize, _expressionStack[_expressionStackPointer] - literalBias);
			_expressionStackPointer--;
			writeResourceField(record + 2 + fieldSize, _expressionStack[_expressionStackPointer] - literalBias);
			_expressionStackPointer--;
			writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		}

		o_setHoverRegion(record);
		break;
	}

	case 186:
	case 187:
	case 188: {
		byte record[38];
		uint16 rectOffset = 6;
		uint16 argumentOffset = 0x0E;
		uint16 globalOffset = 0x10;

		if (_version >= kVersionV2_0) {
			rectOffset = 8;
			argumentOffset = 6;
		}

		if (is32Bit()) {
			rectOffset = 0x0E;
			argumentOffset = 0x0A;
			globalOffset = 0x1E;
		}

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetClickScript);

		if (code == 186) {
			_expressionStackPointer--;
			writeResourceField(record + argumentOffset, _expressionStack[_expressionStackPointer] - literalBias);
			_expressionStackPointer--;
			writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		} else if (code == 187) {
			_expressionStackPointer--;
			bool enable = (_expressionStack[_expressionStackPointer] != 0);

			if (_version >= kVersionV2_0 && _version < kVersionV2_0_2)
				record[0x10] |= enable ? TG_SCRIPT_V2_0_CLICK_ENABLE : TG_SCRIPT_V2_0_CLICK_DISABLE;
			else if (enable)
				record[globalOffset + 1] = 1;
			else
				record[globalOffset + 2] = 1;
		}

		_expressionStackPointer--;
		writeResourceField(record + rectOffset + 3 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + rectOffset + 2 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + rectOffset + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + rectOffset, _expressionStack[_expressionStackPointer] - literalBias);
		o_setClickScript(record);
		break;
	}

	case 189:
	case 190:
	case 191: {
		byte record[38];
		uint16 globalOffset = 0x10;

		if (is32Bit())
			globalOffset = 0x1E;

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetClickScript);
		record[globalOffset] = 1;

		if (code == 189) {
			_expressionStackPointer--;
			writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		} else if (code == 190) {
			_expressionStackPointer--;
			bool enable = (_expressionStack[_expressionStackPointer] != 0);

			if (_version >= kVersionV2_0 && _version < kVersionV2_0_2)
				record[0x10] |= enable ? TG_SCRIPT_V2_0_CLICK_ENABLE : TG_SCRIPT_V2_0_CLICK_DISABLE;
			else if (enable)
				record[globalOffset + 1] = 1;
			else
				record[globalOffset + 2] = 1;
		}

		o_setClickScript(record);
		break;
	}

	case 193: {
		byte record[16];
		uint16 typeOffset = 2 + 2 * scriptFieldSize();

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4DeviceGroupButtonState);
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;

		if ((uint32)_expressionStack[_expressionStackPointer] > 5)
			record[typeOffset] = 2;
		else
			record[typeOffset] = (byte)_expressionStack[_expressionStackPointer];

		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		o_deviceGroupButtonState(record);
		break;
	}

	case 194:
	case 195:
	case 196: {
		byte record[38];
		uint16 argumentOffset = 0x0E;
		uint16 globalOffset = 0x10;

		if (_version >= kVersionV2_0)
			argumentOffset = 6;

		if (is32Bit()) {
			argumentOffset = 0x0A;
			globalOffset = 0x1E;
		}

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetClickScript);

		if (code == 194) {
			_expressionStackPointer--;
			writeResourceField(record + argumentOffset, _expressionStack[_expressionStackPointer] - literalBias);
			_expressionStackPointer--;
			writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		} else if (code == 195) {
			_expressionStackPointer--;
			bool enable = (_expressionStack[_expressionStackPointer] != 0);

			if (_version >= kVersionV2_0 && _version < kVersionV2_0_2)
				record[0x10] |= enable ? TG_SCRIPT_V2_0_CLICK_ENABLE : TG_SCRIPT_V2_0_CLICK_DISABLE;
			else if (enable)
				record[globalOffset + 1] = 1;
			else
				record[globalOffset + 2] = 1;
		}

		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_setClickScript(record);
		break;
	}

	case 197: {
		byte record[8];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SpriteCompositeToBackground);
		_expressionStackPointer--;
		record[2 + scriptFieldSize()] = (_expressionStack[_expressionStackPointer] != 0) ? 1 : 0;
		_expressionStackPointer--;

		if (_expressionStack[_expressionStackPointer] != 0)
			writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);

		o_spriteCompositeToBackground(record);
		break;
	}

	case 198: {
		byte record[32];
		uint16 sameLevelOffset = 0x10;
		uint16 repeatOffset = 0x0C;
		uint16 invisibleOffset = 0x0E;

		if (_version >= kVersionV2_0_2) {
			sameLevelOffset = 0x0F;
			repeatOffset = 0x10;
			invisibleOffset = 0x0D;
		}

		if (is32Bit()) {
			sameLevelOffset = 0x19;
			repeatOffset = 0x1A;
			invisibleOffset = 0x17;
		}

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4AddCollisionPair);
		_expressionStackPointer--;
		record[sameLevelOffset] = (byte)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		record[repeatOffset] = (byte)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		writeResourceField(record + 2 + 4 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2 + 3 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2 + 2 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		record[invisibleOffset + 1] = (byte)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		record[invisibleOffset] = (byte)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_addCollisionPair(record);
		break;
	}

	case 199: {
		byte record[32];
		uint16 clearOffset = 0x0D;
		if (_version >= kVersionV2_0_2)
			clearOffset = 0x0C;
		if (is32Bit())
			clearOffset = 0x16;

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4AddCollisionPair);
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);

		if (readResourceField(record + 2) == 0 && readResourceField(record + 2 + scriptFieldSize()) == 0)
			record[clearOffset] = 1;

		o_addCollisionPair(record);
		break;
	}

	case 200:
	case 201: {
		byte record[18];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetSpriteObjectProperties);

		if (code == 200) {
			_expressionStackPointer--;
			record[2 + 3 * scriptFieldSize()] = (byte)_expressionStack[_expressionStackPointer];
		} else {
			_expressionStackPointer--;
			writeResourceField(record + 2 + 2 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
			_expressionStackPointer--;
			writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		}

		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_setSpriteObjectProperties(record);
		break;
	}

	case 202: {
		_expressionStackPointer -= 4;
		_expressionStackPointer--;
		int32 sprite = wrapValue(_expressionStack[_expressionStackPointer]);

		if (!validateResourceType(wrapValue(sprite - literalBias), spriteType))
			break;

		if (is32Bit()) {
			const int32 *addresses = &_expressionStack[_expressionStackPointer + 1];

			for (uint16 i = 0; i < TG_BUILTIN_V2_0_6_NUM_ELEMENT_ADDRESSES; i++)
				writeAddress(addresses[i], 0);

			if (!isResourceObjectLoaded(sprite, spriteType) || !isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
				break;

			SpriteInfo_v1_2_4 info;
			spriteLib()->spriteGetInfo(_records[sprite].handle, info);

			uint16 count = info.frameCount;
			if (count > TG_BUILTIN_V2_0_6_NUM_ELEMENT_ADDRESSES) {
				warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the sprite %d has %d elements", sprite, count);
				count = TG_BUILTIN_V2_0_6_NUM_ELEMENT_ADDRESSES;
			}

			for (uint16 i = 0; i < count; i++) {
				if (info.frames[i])
					writeAddress(addresses[i], readResourceField(info.frames[i] + TG_HOST_V2_0_6_BITMAP_RESOURCE_ID));
			}

			break;
		}

		// The bitmap identifiers are stored through a null segment
		warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 202 cannot store the bitmap identifiers");
		break;
	}

	case 203:
	case 227: {
		int32 data = 0;
		bool flag = false;

		_expressionStackPointer--;

		if (code == 203) {
			if (_expressionStack[_expressionStackPointer] != 0)
				data = wrapValue(_expressionStack[_expressionStackPointer] - literalBias);
		} else {
			flag = (_expressionStack[_expressionStackPointer] != 0);
		}

		_expressionStackPointer--;
		bool result = o_setSpriteQueue(wrapValue(_expressionStack[_expressionStackPointer] - literalBias), data, flag);

		_expressionStack[_expressionStackPointer - 1] = result ? 1 : 0;
		break;
	}

	case 204: {
		byte record[8];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4CancelScriptTimer);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		record[2 + scriptFieldSize()] = (signedValue(_expressionStack[_expressionStackPointer]) == -1) ? 1 : 0;
		o_cancelScriptTimer(record);
		break;
	}

	case 205: {
		byte record[18];
		uint16 repeatOffset = 0x0B;
		uint16 delayOffset = 6;
		if (_version >= kVersionV2_0_2)
			repeatOffset = 0x0D;

		if (is32Bit()) {
			repeatOffset = 0x11;
			delayOffset = 0x0A;
		}

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetScriptTimer);
		_expressionStackPointer--;
		record[repeatOffset] = (_expressionStack[_expressionStackPointer] != 0) ? 1 : 0;
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;

		if (_version >= kVersionV2_0)
			WRITE_LE_UINT32(record + delayOffset, _expressionStack[_expressionStackPointer]);
		else
			WRITE_LE_UINT32(record + delayOffset, (uint32)(int32)(int16)_expressionStack[_expressionStackPointer]);

		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		o_setScriptTimer(record);
		break;
	}

	case 206: {
		_expressionStackPointer--;
		int32 deltaY = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 deltaX = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 second = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 first = wrapValue(_expressionStack[_expressionStackPointer]);

		_expressionStack[_expressionStackPointer - 1] = builtinBlitBitmapOverlap(first, second, wrapCoordinate(deltaX), wrapCoordinate(deltaY), false);
		break;
	}

	case 207:
		if (is32Bit()) {
			builtinGetDate();
			break;
		}

		// The date is stored through a null segment
		_expressionStackPointer -= 4;

		if (_expressionStack[_expressionStackPointer] != 0 || _expressionStack[_expressionStackPointer + 1] != 0 ||
				_expressionStack[_expressionStackPointer + 2] != 0 || _expressionStack[_expressionStackPointer + 3] != 0)
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 207 cannot store the date");

		break;

	case 209:
		audioLib()->audioMute(-1);
		break;

	case 210:
		_expressionStackPointer--;
		audioLib()->audioMute((_expressionStack[_expressionStackPointer] != 0) ? 1 : 0);
		break;

	case 211: {
		byte record[16];
		uint16 blockOffset = 4;

		if (_version >= kVersionV2_0)
			blockOffset = 6;

		if (is32Bit())
			blockOffset = 8;

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4PlayMidi);
		_expressionStackPointer--;
		WRITE_LE_UINT16(record + blockOffset, _expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		bool flag = (_expressionStack[_expressionStackPointer] != 0);
		_expressionStackPointer--;
		writeResourceField(record + blockOffset + 4, _expressionStack[_expressionStackPointer] - literalBias);

		if (!flag && readResourceField(record + blockOffset + 4) == 0)
			WRITE_LE_UINT16(record + blockOffset + 2, 0);
		else
			WRITE_LE_UINT16(record + blockOffset + 2, 1);

		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_playMidi(record);
		break;
	}

	case 212: {
		byte parameters[TG_AUDIO_V2_0_6_PLAY_PARAMS_SIZE];

		memset(parameters, 0, sizeof(parameters));
		_expressionStackPointer--;
		bool notify = (_expressionStack[_expressionStackPointer] != 0);

		if (is32Bit())
			parameters[TG_AUDIO_V2_0_6_PLAY_OFFSET_NOTIFY] = notify ? 1 : 0;
		else if (_version >= kVersionV2_0_2)
			parameters[TG_SCRIPT_V2_0_2_WAVE_NOTIFY] = notify ? 1 : 0;
		else if (_version < kVersionV2_0)
			parameters[3] = notify ? 1 : 0;
		else if (notify)
			parameters[2] = TG_SCRIPT_V2_0_WAVE_NOTIFY;

		_expressionStackPointer--;
		o_playWave(wrapValue(_expressionStack[_expressionStackPointer] - literalBias), parameters);
		break;
	}

	case 213: {
		byte parameters[TG_AUDIO_V2_0_6_PLAY_PARAMS_SIZE];
		uint16 loopsOffset = 0;
		uint16 volumeOffset = 5;
		uint16 fadeInOffset = 6;
		uint16 fadeOutOffset = 0x0A;
		uint16 minimumDelayOffset = 0x0E;
		uint16 maximumDelayOffset = 0x12;
		uint16 notifyScriptOffset = 0x16;
		uint16 hasVolumeOffset = TG_SCRIPT_V2_0_2_WAVE_HAS_VOLUME;
		uint16 noFlushOffset = TG_SCRIPT_V2_0_2_WAVE_NO_FLUSH;
		uint16 notifyOffset = TG_SCRIPT_V2_0_2_WAVE_NOTIFY;

		if (is32Bit()) {
			loopsOffset = TG_SCRIPT_V2_0_2_WAVE_LOOPS;
			volumeOffset = TG_AUDIO_V2_0_6_PLAY_OFFSET_VOLUME;
			fadeInOffset = 0;
			fadeOutOffset = TG_SCRIPT_V2_0_2_WAVE_FADE_OUT;
			minimumDelayOffset = TG_SCRIPT_V2_0_2_WAVE_MINIMUM_DELAY;
			maximumDelayOffset = TG_SCRIPT_V2_0_2_WAVE_MAXIMUM_DELAY;
			notifyScriptOffset = TG_AUDIO_V2_0_6_PLAY_OFFSET_NOTIFY_PARAM;
			hasVolumeOffset = TG_AUDIO_V2_0_6_PLAY_OFFSET_SET_VOLUME;
			noFlushOffset = TG_AUDIO_V2_0_6_PLAY_OFFSET_NO_FLUSH;
			notifyOffset = TG_AUDIO_V2_0_6_PLAY_OFFSET_NOTIFY;
		} else if (_version >= kVersionV2_0_2) {
			loopsOffset = TG_SCRIPT_V2_0_2_WAVE_LOOPS;
			volumeOffset = TG_SCRIPT_V2_0_2_WAVE_VOLUME;
			fadeInOffset = 0;
			fadeOutOffset = TG_SCRIPT_V2_0_2_WAVE_FADE_OUT;
			minimumDelayOffset = TG_SCRIPT_V2_0_2_WAVE_MINIMUM_DELAY;
			maximumDelayOffset = TG_SCRIPT_V2_0_2_WAVE_MAXIMUM_DELAY;
			notifyScriptOffset = TG_SCRIPT_V2_0_2_WAVE_NOTIFY_SCRIPT;
		} else if (_version >= kVersionV2_0) {
			volumeOffset = 3;
			fadeInOffset = 4;
			fadeOutOffset = 8;
			minimumDelayOffset = 0x0C;
			maximumDelayOffset = 0x10;
			notifyScriptOffset = 0x14;
		}

		memset(parameters, 0, sizeof(parameters));
		_expressionStackPointer--;
		int32 maximumDelay = signedValue(_expressionStack[_expressionStackPointer]);
		WRITE_LE_UINT32(parameters + maximumDelayOffset, (uint32)maximumDelay);
		_expressionStackPointer--;
		int32 minimumDelay = signedValue(_expressionStack[_expressionStackPointer]);
		WRITE_LE_UINT32(parameters + minimumDelayOffset, (uint32)minimumDelay);
		_expressionStackPointer--;
		int32 loops = wrapValue(_expressionStack[_expressionStackPointer]);

		if ((minimumDelay != 0 || maximumDelay != 0) && loops == 0)
			loops = -1;

		writeResourceField(parameters + loopsOffset, loops);
		_expressionStackPointer--;
		WRITE_LE_UINT32(parameters + fadeOutOffset, (uint32)signedValue(_expressionStack[_expressionStackPointer]));
		_expressionStackPointer--;
		WRITE_LE_UINT32(parameters + fadeInOffset, (uint32)signedValue(_expressionStack[_expressionStackPointer]));
		_expressionStackPointer--;
		parameters[volumeOffset] = (byte)_expressionStack[_expressionStackPointer];

		if (parameters[volumeOffset] > TG_BUILTIN_V1_2_12_MAX_WAVE_VOLUME)
			parameters[volumeOffset] = TG_BUILTIN_V1_2_12_MAX_WAVE_VOLUME;

		_expressionStackPointer--;

		if (_version >= kVersionV2_0_2)
			parameters[hasVolumeOffset] = (byte)_expressionStack[_expressionStackPointer];
		else if (_version < kVersionV2_0)
			parameters[2] = (byte)_expressionStack[_expressionStackPointer];
		else if ((_expressionStack[_expressionStackPointer] & 1) != 0)
			parameters[2] |= TG_SCRIPT_V2_0_WAVE_HAS_VOLUME;

		_expressionStackPointer--;
		bool noFlush = (_expressionStack[_expressionStackPointer] != 0);

		if (_version >= kVersionV2_0_2)
			parameters[noFlushOffset] = noFlush ? 1 : 0;
		else if (_version < kVersionV2_0)
			parameters[4] = noFlush ? 1 : 0;
		else if (noFlush)
			parameters[2] |= TG_SCRIPT_V2_0_WAVE_NO_FLUSH;

		_expressionStackPointer--;
		bool flag = (_expressionStack[_expressionStackPointer] != 0);
		_expressionStackPointer--;
		writeResourceField(parameters + notifyScriptOffset, _expressionStack[_expressionStackPointer] - literalBias);

		bool notify = (flag || readResourceField(parameters + notifyScriptOffset) != 0);

		if (_version >= kVersionV2_0_2)
			parameters[notifyOffset] = notify ? 1 : 0;
		else if (_version < kVersionV2_0)
			parameters[3] = notify ? 1 : 0;
		else if (notify)
			parameters[2] |= TG_SCRIPT_V2_0_WAVE_NOTIFY;

		_expressionStackPointer--;
		o_playWave(wrapValue(_expressionStack[_expressionStackPointer] - literalBias), parameters);
		break;
	}

	case 214: {
		byte record[14];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetMidiParams);
		record[5] = 1;
		_expressionStackPointer--;
		uint16 denominator = _expressionStack[_expressionStackPointer];

		if (denominator == 0)
			denominator = 1;

		denominator -= TG_HOST_V1_2_4_LITERAL_BIAS;
		_expressionStackPointer--;
		uint16 numerator = _expressionStack[_expressionStackPointer];

		if (numerator == 0)
			denominator = 1;

		numerator -= TG_HOST_V1_2_4_LITERAL_BIAS;
		WRITE_LE_UINT16(record + 0x0A, denominator);
		WRITE_LE_UINT16(record + 0x0C, numerator);
		_expressionStackPointer--;
		WRITE_LE_UINT16(record + 2, (uint16)(_expressionStack[_expressionStackPointer] - TG_HOST_V1_2_4_LITERAL_BIAS));
		o_setMidiParams(record);
		break;
	}

	case 215: {
		byte record[14];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetMidiParams);
		record[5] = 1;
		_expressionStackPointer--;
		WRITE_LE_UINT16(record + 2, (uint16)(_expressionStack[_expressionStackPointer] - TG_HOST_V1_2_4_LITERAL_BIAS));
		o_setMidiParams(record);
		break;
	}

	case 216: {
		byte record[16];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetMidiParams);
		record[4] = 1;
		_expressionStackPointer--;
		uint16 enable = (_expressionStack[_expressionStackPointer] != 0) ? 1 : 0;
		WRITE_LE_UINT16(record + 0x0E, enable);
		_expressionStackPointer--;
		uint16 channel = _expressionStack[_expressionStackPointer];

		if (channel > TG_BUILTIN_V1_2_12_MAX_MIDI_CHANNEL)
			channel = TG_BUILTIN_V1_2_12_MAX_MIDI_CHANNEL;

		if (channel != 0)
			channel--;

		_expressionStackPointer--;
		WRITE_LE_UINT16(record + 2, (uint16)(_expressionStack[_expressionStackPointer] - TG_HOST_V1_2_4_LITERAL_BIAS));
		WRITE_LE_UINT16(record + 6, (uint16)(1 << channel));
		WRITE_LE_UINT16(record + 8, (uint16)(enable << channel));
		o_setMidiParams(record);
		break;
	}

	case 217:
	case 218:
	case 219:
	case 220: {
		byte record[10];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetVolume);

		// The wave volume is reached only by the kind 3 that no built-in of the libraries before 2.0.6 selects
		if (code == 218)
			record[3] = 1;
		else if (code == 219)
			record[3] = 2;
		else if (code == 220 && _version >= kVersionV2_0_6)
			record[3] = 3;

		_expressionStackPointer--;
		record[2] = (signedValue(_expressionStack[_expressionStackPointer]) >= 0) ? 1 : 0;

		if (_version >= kVersionV2_0_2)
			record[2] = (signedValue(_expressionStack[_expressionStackPointer]) < 0) ? 1 : 0;

		o_setVolume(record);
		break;
	}

	case 221: {
		_expressionStackPointer--;
		int32 id = wrapValue(_expressionStack[_expressionStackPointer] - literalBias);
		uint16 type = resourceLib()->resGetType(_file, operandValue(id));

		_expressionStack[_expressionStackPointer - 1] = isResourceObjectLoaded(id, type) ? 1 : 0;
		break;
	}

	case 222: {
		byte record[18];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4TransferSprite);
		_expressionStackPointer--;

		if (is32Bit())
			record[2 + 3 * scriptFieldSize()] = (_expressionStack[_expressionStackPointer] == 0) ? 1 : 0;
		else if (_version >= kVersionV2_0)
			record[8] = (_expressionStack[_expressionStackPointer] != 0) ? 1 : 0;
		else
			record[0x0A] = (byte)_expressionStack[_expressionStackPointer];

		_expressionStackPointer--;
		writeResourceField(record + 2 + 2 * scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer] - literalBias);
		o_transferSprite(record);
		break;
	}

	case 223: {
		byte record[8];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4SetMouseEventScript);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		int32 previous = _mouseEventScript;

		o_setMouseEventScript(record);

		if (_version >= kVersionV2_0_2)
			_expressionStack[_expressionStackPointer - 1] = previous;

		break;
	}

	case 224: {
		if (is32Bit()) {
			byte record[18];

			memset(record, 0, sizeof(record));
			WRITE_LE_UINT16(record, kOpV1_2_4ListRunScript);
			_expressionStackPointer--;
			int32 failScript = _expressionStack[_expressionStackPointer];
			writeResourceField(record + 6, failScript);
			record[14] = (failScript != 0) ? 1 : 0;
			_expressionStackPointer--;
			record[15] = (_expressionStack[_expressionStackPointer] != 0) ? 1 : 0;
			_expressionStackPointer--;
			writeResourceField(record + 10, _expressionStack[_expressionStackPointer]);
			_expressionStackPointer--;
			writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);

			o_listRunScript(record);

			_expressionStack[_expressionStackPointer - 1] = readResourceField(record + 10);
			break;
		}

		byte record[10];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV1_2_4ListRunScript);
		_expressionStackPointer--;
		WRITE_LE_UINT16(record + 4, (uint16)(_expressionStack[_expressionStackPointer] - literalBias));
		record[8] = (READ_LE_UINT16(record + 4) == 0xFFFF) ? 1 : 0;

		if (_version >= kVersionV2_0_3)
			record[8] = (READ_LE_UINT16(record + 4) != 0) ? 1 : 0;

		if (_version < kVersionV2_0_2) {
			_expressionStackPointer--;
			WRITE_LE_UINT16(record + 2, (uint16)(_expressionStack[_expressionStackPointer] - literalBias));
		}

		_expressionStackPointer--;
		bool advance = (_expressionStack[_expressionStackPointer] != 0);

		if (_version < kVersionV2_0 || _version >= kVersionV2_0_2)
			record[9] = advance ? 1 : 0;
		else if (advance)
			record[8] |= TG_SCRIPT_V2_0_LIST_ADVANCE;

		_expressionStackPointer--;
		WRITE_LE_UINT16(record + 6, _expressionStack[_expressionStackPointer]);

		if (_version >= kVersionV2_0_2) {
			_expressionStackPointer--;
			WRITE_LE_UINT16(record + 2, (uint16)(_expressionStack[_expressionStackPointer] - literalBias));
		}

		o_listRunScript(record);

		if (_version >= kVersionV2_0_3)
			_expressionStack[_expressionStackPointer - 1] = READ_LE_UINT16(record + 6);

		break;
	}

	case 225: {
		_expressionStackPointer--;
		int32 script = wrapValue(_expressionStack[_expressionStackPointer] - literalBias);

		if (script == 0) {
			_numClickRegions = 0;
		} else {
			for (uint16 i = 0; i < _numClickRegions; i++) {
				_clickRegions[i].script = script;
				_clickRegions[i].disabled = 0;
			}
		}

		break;
	}

	case 226: {
		_expressionStackPointer--;
		int32 script = wrapValue(_expressionStack[_expressionStackPointer] - literalBias);

		if (!_records)
			break;

		for (int32 i = 0; i < _numResources; i++) {
			if (resourceLib()->resGetType(_file, i) == spriteType && _records[i].data)
				writeResourceField(_records[i].data + TG_INPUT_V1_2_4_OBJECT_CLICK_SCRIPT, script);
		}

		break;
	}

	case 231:
	case 232:
	case 233:
	case 234:
	case 235:
	case 236: {
		byte record[18];
		uint16 ctrlOffset = 6;
		uint16 shiftOffset = 7;
		uint16 enableOffset = 8;
		uint16 disableOffset = 9;

		if (_version >= kVersionV2_0_2) {
			ctrlOffset = 8;
			shiftOffset = 9;
			enableOffset = 0x0A;
			disableOffset = 0x0B;
		}

		if (is32Bit()) {
			ctrlOffset = 0x0C;
			shiftOffset = 0x0D;
			enableOffset = 0x0E;
			disableOffset = 0x0F;
		}

		memset(record, 0, sizeof(record));

		if (code == 231 || code == 232) {
			_expressionStackPointer--;
			writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer] - literalBias);
		}

		if (code == 235 || code == 236) {
			_expressionStackPointer--;
			bool enable = (_expressionStack[_expressionStackPointer] != 0);

			if (_version >= kVersionV2_0 && _version < kVersionV2_0_2)
				record[6] |= enable ? TG_SCRIPT_V2_0_KEY_ENABLE : TG_SCRIPT_V2_0_KEY_DISABLE;
			else if (enable)
				record[enableOffset] = 1;
			else
				record[disableOffset] = 1;
		}

		if (code == 232 || code == 234 || code == 236) {
			_expressionStackPointer--;

			if (_version < kVersionV2_0 || _version >= kVersionV2_0_2)
				record[ctrlOffset] = (byte)_expressionStack[_expressionStackPointer];
			else if ((_expressionStack[_expressionStackPointer] & 1) != 0)
				record[6] |= TG_SCRIPT_V2_0_KEY_CTRL;

			_expressionStackPointer--;

			if (_version < kVersionV2_0 || _version >= kVersionV2_0_2)
				record[shiftOffset] = (byte)_expressionStack[_expressionStackPointer];
			else if ((_expressionStack[_expressionStackPointer] & 1) != 0)
				record[6] |= TG_SCRIPT_V2_0_KEY_SHIFT;
		}

		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		o_bindKeyScript(record);
		break;
	}

	case 237:
		_expressionStackPointer--;
		_spriteSync = (byte)_expressionStack[_expressionStackPointer];
		spriteLib()->spriteSetSync(_spriteSync);
		break;

	case 238:
		if (_version < kVersionV2_0_1)
			break;

		if (_version >= kVersionV2_0_2)
			_expressionStackPointer--;

		_expressionStackPointer--;
		static_cast<ResourceLibrary_v1_2_4 *>(resourceLib())->resCacheSegment(_file, _expressionStack[_expressionStackPointer]);
		break;

	case 239:
		if (_version < kVersionV2_0_1)
			break;

		_expressionStackPointer--;
		_sceneCloseScript = _expressionStack[_expressionStackPointer];
		break;

	case 240:
		if (_version >= kVersionV2_0_1)
			discardOtherSceneEntries();

		break;

	case 241: {
		if (_version < kVersionV2_0_2)
			break;

		_expressionStackPointer -= 3;

		if (_version >= kVersionV2_0_7) {
			bool changed = setScreenResolution(_expressionStack[_expressionStackPointer], _expressionStack[_expressionStackPointer + 1], _expressionStack[_expressionStackPointer + 2], true);
			_expressionStack[_expressionStackPointer - 1] = changed ? 1 : 0;
			break;
		}

		_expressionStack[_expressionStackPointer - 1] = 0;
		break;
	}

	case 242:
		if (_version < kVersionV2_0_2)
			break;

		_expressionStackPointer--;
		_pauseScript = _expressionStack[_expressionStackPointer];
		break;

	case 243: {
		if (_version < kVersionV2_0_2)
			break;

		_expressionStackPointer--;
		const char *source = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 id = _expressionStack[_expressionStackPointer];
		char *destination = getStringFromId(id);

		if (!destination || !source)
			break;

		uint32 room = getStringRoom(id);
		uint32 length = strlen(destination);
		uint32 count = strlen(source);

		if (length >= room) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the string %d is not terminated", id);
			break;
		}

		if (count >= room - length) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in 243 writes past the end of the string %d", id);
			count = room - length - 1;
		}

		memmove(destination + length, source, count);
		destination[length + count] = '\0';
		break;
	}

	case 244:
	case 245: {
		if (_version < kVersionV2_0_2)
			break;

		uint32 limit = 0;

		if (code == 245) {
			_expressionStackPointer--;
			limit = wrapValue(_expressionStack[_expressionStackPointer]);
		}

		_expressionStackPointer--;
		const char *source = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		int32 id = _expressionStack[_expressionStackPointer];
		char *destination = getStringFromId(id);

		if (!destination || !source || (code == 245 && limit == 0))
			break;

		uint32 room = getStringRoom(id);
		uint32 count = strlen(source);

		if (code == 245 && count >= limit)
			count = limit - 1;

		if (count >= room) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): built-in %d writes past the end of the string %d", code, id);
			count = room - 1;
		}

		memmove(destination, source, count);
		destination[count] = '\0';
		break;
	}

	case 246: {
		if (_version < kVersionV2_0_2)
			break;

		_expressionStackPointer--;
		int32 id = _expressionStack[_expressionStackPointer];

		if (isConstantString(id))
			break;

		char *destination = getStringFromId(id);
		if (!destination)
			break;

		Common::String path = _resourcePath.appendComponent(_sceneEntries[0].name).toString('\\');
		uint32 room = getStringRoom(id);

		if (path.size() >= room)
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the path '%s' does not fit in the string %d", path.c_str(), id);

		Common::strlcpy(destination, path.c_str(), room);
		break;
	}

	case 247:
		if (_version < kVersionV2_0_2)
			break;

		_expressionStackPointer--;
		static_cast<ResourceLibrary_v1_2_4 *>(resourceLib())->resDeleteSegment(_file, _expressionStack[_expressionStackPointer]);
		break;

	case 248: {
		if (_version < kVersionV2_0_2)
			break;

		byte record[10];

		memset(record, 0, sizeof(record));
		WRITE_LE_UINT16(record, kOpV2_0SetCursorPosition);
		_expressionStackPointer--;
		writeResourceField(record + 2 + scriptFieldSize(), _expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		writeResourceField(record + 2, _expressionStack[_expressionStackPointer]);
		o_setCursorPosition(record);
		break;
	}

	case 249:
		if (_version == kVersionV2_0_2) {
			_expressionStackPointer -= 4;
		} else if (_version >= kVersionV2_0_3) {
			int32 obfuscation = 0;
			if (argc > 3) {
				_expressionStackPointer--;
				obfuscation = _expressionStack[_expressionStackPointer];
			}

			_expressionStackPointer -= 3;

			if (is32Bit()) {
				const char *key = getStringFromId(_expressionStack[_expressionStackPointer]);
				const char *valueName = getStringFromId(_expressionStack[_expressionStackPointer + 1]);
				int32 address = _expressionStack[_expressionStackPointer + 2];

				registryReadDword(TG_REGISTRY_V2_0_6_COMPANY_KEY, key, valueName, address, obfuscation);
			}
		}

		break;

	case 250:
		if (_version == kVersionV2_0_2) {
			_expressionStackPointer -= 5;
		} else if (_version >= kVersionV2_0_3) {
			int32 obfuscation = 0;
			if (argc > 4) {
				_expressionStackPointer--;
				obfuscation = _expressionStack[_expressionStackPointer];
			}

			int32 removeValue = 0;
			if (argc > 3) {
				_expressionStackPointer--;
				removeValue = _expressionStack[_expressionStackPointer];
			}

			_expressionStackPointer -= 3;

			if (is32Bit()) {
				const char *key = getStringFromId(_expressionStack[_expressionStackPointer]);
				const char *valueName = getStringFromId(_expressionStack[_expressionStackPointer + 1]);
				int32 value = _expressionStack[_expressionStackPointer + 2];

				registryWriteDword(TG_REGISTRY_V2_0_6_COMPANY_KEY, key, valueName, value, removeValue, obfuscation);
			}
		}

		break;

	case 251: {
		if (_version < kVersionV2_0_3)
			break;

		int32 obfuscation = 0;
		if (argc > 5) {
			_expressionStackPointer--;
			obfuscation = _expressionStack[_expressionStackPointer];
		}

		_expressionStackPointer -= 5;

		if (!is32Bit())
			break;

		const char *subKey = getStringFromId(_expressionStack[_expressionStackPointer + 1]);
		const char *key = getStringFromId(_expressionStack[_expressionStackPointer + 2]);
		const char *valueName = getStringFromId(_expressionStack[_expressionStackPointer + 3]);
		int32 data = _expressionStack[_expressionStackPointer + 4];

		if (libraryCode == TG_BUILTIN_V2_0_6_REGISTRY_NUMBER_CODE) {
			registryReadDword(subKey, key, valueName, data, obfuscation);
		} else if (libraryCode == TG_BUILTIN_V2_0_6_REGISTRY_STRING_CODE) {
			char *destination = nullptr;

			if (!isConstantString(data))
				destination = getStringFromId(data);

			registryReadString(subKey, key, valueName, destination, obfuscation);
		} else {
			registryWriteString(subKey, key, valueName, getStringFromId(data), obfuscation);
		}

		break;
	}

	case 252: {
		if (_version < kVersionV2_0_3)
			break;

		uint16 requiredArguments = 3;
		if (is32Bit())
			requiredArguments = 5;

		int32 obfuscation = 0;
		if (argc > requiredArguments + 1) {
			_expressionStackPointer--;
			obfuscation = _expressionStack[_expressionStackPointer];
		}

		int32 removeValue = 0;
		if (argc > requiredArguments) {
			_expressionStackPointer--;
			removeValue = _expressionStack[_expressionStackPointer];
		}

		_expressionStackPointer -= 5;

		if (is32Bit()) {
			const char *subKey = getStringFromId(_expressionStack[_expressionStackPointer + 1]);
			const char *key = getStringFromId(_expressionStack[_expressionStackPointer + 2]);
			const char *valueName = getStringFromId(_expressionStack[_expressionStackPointer + 3]);
			int32 value = _expressionStack[_expressionStackPointer + 4];

			registryWriteDword(subKey, key, valueName, value, removeValue, obfuscation);
		}

		break;
	}

	case 253:
	case 254:
	case 255:
	case 256: {
		if (_version < kVersionV2_0_3)
			break;

		_expressionStackPointer--;
		byte obfuscation = (_expressionStack[_expressionStackPointer] != 0) ? 1 : 0;
		_expressionStackPointer--;
		int32 value = wrapValue(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *key = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *section = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *file = getStringFromId(_expressionStack[_expressionStackPointer]);

		if (!file || !key)
			break;

		if (!section) {
			if (code == 255)
				warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): a string is read without a section name");

			break;
		}

		if (code == 253) {
			int32 number;

			if (value != 0 && iniReadInt(obfuscation, number, key, section))
				writeAddress(value, number);
		} else if (code == 254) {
			iniWriteInt(obfuscation, value, key, section);
		} else if (code == 255) {
			iniReadString(obfuscation, value, key, section);
		} else {
			iniWriteStringEncoded(obfuscation, value, key, section);
		}

		break;
	}

	case 257: {
		if (_version < kVersionV2_0_3)
			break;

		_expressionStackPointer--;
		int16 priority = (int16)_expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 wave = wrapValue(_expressionStack[_expressionStackPointer]);

		if (validateAndGetResourceByType(wave, kResV2_0_1Wave) && isRecordIndexValid(wave, "evaluateBuiltinFunction"))
			audioLib()->audioSetWaveSoundPriority(_records[wave].handle, priority);

		break;
	}

	case 258: {
		if (_version < kVersionV2_0_3)
			break;

		_expressionStackPointer--;
		const char *key = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;
		const char *section = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;

		if (section)
			writePrivateProfileString(section, key, nullptr);

		break;
	}

	case 259: {
		if (_version < kVersionV2_0_3)
			break;

		_expressionStackPointer--;
		const char *section = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;

		if (section)
			writePrivateProfileString(section, nullptr, nullptr);

		break;
	}

	case 260: {
		if (_version < kVersionV2_0_4)
			break;

		_expressionStackPointer--;
		int32 id = _expressionStack[_expressionStackPointer];
		const char *name = nullptr;

		if (!isConstantString(id))
			name = getStringFromId(id);

		bool found = (name && name[0] != '\0' && Common::File::exists(Common::Path(name, '\\')));

		_expressionStack[_expressionStackPointer - 1] = found ? 1 : 0;
		break;
	}

	case 261:
		if (_version >= kVersionV2_0_4)
			_expressionStack[_expressionStackPointer - 1] = 1;

		break;

	case 262: {
		if (_version < kVersionV2_0_4)
			break;

		_expressionStackPointer--;
		int32 other = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 sprite = _expressionStack[_expressionStackPointer];

		if (other != 0 && !validateAndGetResourceByType(other, spriteType))
			break;

		if (!validateAndGetResourceByType(sprite, spriteType) || !isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
			break;

		uint16 otherHandle = 0;
		if (other != 0) {
			if (!isRecordIndexValid(other, "evaluateBuiltinFunction"))
				break;

			otherHandle = _records[other].handle;
		}

		static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteCompToSprite(_records[sprite].handle, otherHandle);
		break;
	}

	case 263: {
		if (_version < kVersionV2_0_4)
			break;

		_expressionStackPointer--;
		const char *text = getStringFromId(_expressionStack[_expressionStackPointer]);
		_expressionStackPointer--;

		if (_expressionStack[_expressionStackPointer] != 0)
			break;

		Common::String message("Assertion failed: %s");
		if (text)
			message = Common::String::format("Assertion failed: %s", text);

		fatalError(118, message);
		break;
	}

	case 264: {
		if (_version < kVersionV2_0_4)
			break;

		_expressionStackPointer--;
		const char *text = getStringFromId(_expressionStack[_expressionStackPointer]);

		Common::String message("Studio7");
		if (text) {
			message += "\n\n";
			message += text;
		}

		GUI::MessageDialog dialog(Common::U32String(message.c_str(), Common::kWindows1252));
		dialog.runModal();
		break;
	}

	case 265: {
		if (_version < kVersionV2_0_4)
			break;

		_expressionStackPointer--;
		int32 heightAddress = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 widthAddress = _expressionStack[_expressionStackPointer];

		bool hasBackground = (_backgroundBitmap != nullptr);
		int32 width = display()->width();
		int32 height = display()->height();

		if (hasBackground) {
			width = readResourceField(_backgroundBitmap + TG_HOST_V2_0_6_BITMAP_WIDTH);
			height = readResourceField(_backgroundBitmap + TG_HOST_V2_0_6_BITMAP_HEIGHT);
		}

		if (widthAddress != 0)
			writeAddress(widthAddress, width);

		if (heightAddress != 0)
			writeAddress(heightAddress, height);

		_expressionStack[_expressionStackPointer - 1] = hasBackground ? 1 : 0;
		break;
	}

	case 266:
		if (_version < kVersionV2_0_4)
			break;

		_expressionStackPointer--;
		_spriteSync = (_expressionStack[_expressionStackPointer] == 0) ? 1 : 0;
		spriteLib()->spriteSetSync(_spriteSync);
		break;

	case 267: {
		if (_version < kVersionV2_0_4)
			break;

		_expressionStackPointer--;
		int32 above = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 other = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 sprite = _expressionStack[_expressionStackPointer];

		if (sprite != 0 && !validateAndGetResourceByType(sprite, spriteType))
			break;

		if (other != 0 && !validateAndGetResourceByType(other, spriteType))
			break;

		uint16 handle = 0;
		if (sprite != 0) {
			if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
				break;

			handle = _records[sprite].handle;
		}

		uint16 otherHandle = 0;
		if (other != 0) {
			if (!isRecordIndexValid(other, "evaluateBuiltinFunction"))
				break;

			otherHandle = _records[other].handle;
		}

		static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->moveSpriteInOrder(handle, otherHandle, above);
		break;
	}

	case 268: {
		if (_version < kVersionV2_0_4)
			break;

		_expressionStackPointer--;
		int32 sprite = _expressionStack[_expressionStackPointer];

		uint16 handle = 0;
		if (sprite != 0) {
			if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction"))
				break;

			handle = _records[sprite].handle;

			if (handle != 0 && resourceLib()->resGetType(_file, sprite) != spriteType)
				break;
		}

		spriteLib()->spriteSetTopMost(handle);
		break;
	}

	case 269:
		if (_version >= kVersionV2_0_5)
			_expressionStack[_expressionStackPointer - 1] = (getEngineMillis() - _lastInputTime) / TG_SCRIPT_V1_2_7_2_IDLE_SECONDS_TO_MS;

		break;

	case 270: {
		if (_version < kVersionV2_0_5)
			break;

		_expressionStackPointer--;
		uint32 seconds = _expressionStack[_expressionStackPointer];

		_lastInputTime = getEngineMillis() - seconds * TG_SCRIPT_V1_2_7_2_IDLE_SECONDS_TO_MS;

		if (_idleScript != 0)
			idleRearm();

		break;
	}

	case 272:
		if (_version < kVersionV2_0_7)
			break;

		_expressionStackPointer--;
		spriteLib()->spriteSetNoComposeBackground(_expressionStack[_expressionStackPointer] != 0);
		break;

	case 273: {
		if (_version < kVersionV2_0_7)
			break;

		_expressionStackPointer--;
		int32 source = _expressionStack[_expressionStackPointer];
		_expressionStackPointer--;
		int32 sprite = _expressionStack[_expressionStackPointer];
		uint16 sourceType = resourceLib()->resGetType(_file, source);

		if ((sourceType != kResV2_0_1Bitmap && sourceType != kResV2_0_1Text) || resourceLib()->resGetType(_file, sprite) != spriteType)
			break;

		if (!validateAndGetResourceByType(sprite, spriteType))
			break;

		if (!isRecordIndexValid(sprite, "evaluateBuiltinFunction") || !isRecordIndexValid(source, "evaluateBuiltinFunction"))
			break;

		if (sourceType == kResV2_0_1Text && _records[source].data == nullptr) {
			if (!validateAndGetResourceByType(source, kResV2_0_1Text))
				break;

			if (!refreshTextObjectBitmap(_records[source].object))
				break;
		}

		byte *bitmap = _records[source].data;
		if (!bitmap) {
			warning("TopgunEngine_v1_2_4::evaluateBuiltinFunction(): the resource %d has no bitmap to append", source);
			break;
		}

		_records[source].refCount++;

		CelReference cel(bitmap, readResourceField(bitmap + TG_HOST_V2_0_6_BITMAP_RESOURCE_ID));
		spriteLib()->spriteAppendBitmaps(_records[sprite].handle, &cel, 1);
		break;
	}

	case 274:
		if (_version >= kVersionV2_0_7)
			resourceLib()->resCloseSegments(_file);

		break;

	default:
		break;
	}
}

void TopgunEngine_v1_2_4::builtinGetRayRectExitPoint() {
	_expressionStackPointer -= 9;

	int32 *arguments = &_expressionStack[_expressionStackPointer];
	int32 xAddress = arguments[0];
	int32 yAddress = arguments[1];
	int32 x = arguments[2];
	int32 y = arguments[3];
	int32 angle = utilsLibrary()->normalizeAngle(arguments[4]);
	int32 left = arguments[5];
	int32 top = arguments[6];
	int32 right = arguments[7];
	int32 bottom = arguments[8];

	if (left > right)
		SWAP(left, right);

	if (top > bottom)
		SWAP(top, bottom);

	if (left > x)
		x = left;
	else if (right < x)
		x = right;

	if (top > y)
		y = top;
	else if (bottom < y)
		y = bottom;

	Common::Point32 point = computeRayRectIntersection(angle, x, y, left, top, right, bottom);

	if (left > point.x)
		point.x = left;
	else if (point.x > right)
		point.x = right;

	if (point.y < top)
		point.y = top;
	else if (point.y > bottom)
		point.y = bottom;

	writeAddress(xAddress, point.x);
	writeAddress(yAddress, point.y);
}

void TopgunEngine_v1_2_4::builtinGetLineIntersection() {
	_expressionStackPointer -= 10;

	const int32 *arguments = &_expressionStack[_expressionStackPointer];
	Common::Point32 intersection;

	if (utilsLibrary()->getIntersect(&intersection, arguments[2], arguments[3], arguments[4], arguments[5], arguments[6], arguments[7], arguments[8], arguments[9]) != 0) {
		writeAddress(arguments[0], intersection.x);
		writeAddress(arguments[1], intersection.y);
	}
}

void TopgunEngine_v1_2_4::builtinGetDate() {
	TimeDate date;
	g_system->getTimeAndDate(date);

	_expressionStackPointer -= 4;

	const int32 *addresses = &_expressionStack[_expressionStackPointer];

	if (addresses[3] != 0)
		writeAddress(addresses[3], date.tm_year + 1900);

	if (addresses[2] != 0)
		writeAddress(addresses[2], date.tm_mday);

	if (addresses[1] != 0)
		writeAddress(addresses[1], date.tm_mon + 1);

	if (addresses[0] != 0)
		writeAddress(addresses[0], date.tm_wday);
}

void TopgunEngine_v1_2_4::builtinGetTime() {
	TimeDate time;
	g_system->getTimeAndDate(time);

	_expressionStackPointer -= 4;

	const int32 *addresses = &_expressionStack[_expressionStackPointer];

	if (addresses[0] != 0)
		writeAddress(addresses[0], time.tm_hour);

	if (addresses[1] != 0)
		writeAddress(addresses[1], time.tm_min);

	if (addresses[2] != 0)
		writeAddress(addresses[2], time.tm_sec);

	if (addresses[3] != 0)
		writeAddress(addresses[3], (g_system->getMillis() / 10) % 100);
}

uint16 TopgunEngine_v1_2_4::builtinBlitBitmapOverlap(int32 first, int32 second, int32 deltaX, int32 deltaY, bool erase) {
	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	if (!validateAndGetResourceByType(wrapValue(first - literalBias), kResV1_2_4Bitmap))
		return 0;

	uint16 textType = kResV1_2_4Text;
	if (_version >= kVersionV2_0_1)
		textType = kResV2_0_1Text;
	else if (_version >= kVersionV1_2_12)
		textType = kResV1_2_12Text;
	else if (_version >= kVersionV1_2_6)
		textType = kResV1_2_6Text;

	uint16 type = resourceLib()->resGetType(_file, second);
	if (type != kResV1_2_4Bitmap && type != textType)
		return 0;

	if (!validateAndGetResourceByType(wrapValue(second - literalBias), type))
		return 0;

	if (!isRecordIndexValid(first, "builtinBlitBitmapOverlap") || !isRecordIndexValid(second, "builtinBlitBitmapOverlap"))
		return 0;

	byte *firstBitmap = _records[first].data;
	byte *secondBitmap = _records[second].data;
	Common::Rect32 firstBox;
	Common::Rect32 secondBox;

	spriteLib()->spriteDibGetBox(firstBitmap, firstBox);
	spriteLib()->spriteDibGetBox(secondBitmap, secondBox);
	secondBox.left = wrapCoordinate(secondBox.left + deltaX);
	secondBox.top = wrapCoordinate(secondBox.top + deltaY);
	secondBox.right = wrapCoordinate(secondBox.right + deltaX);
	secondBox.bottom = wrapCoordinate(secondBox.bottom + deltaY);

	if (!firstBox.intersects(secondBox))
		return 0;

	Common::Rect32 overlap = firstBox.findIntersectingRect(secondBox);

	if (is32Bit() && overlap.isEmpty())
		return 0;

	int32 width = wrapSize(overlap.right - overlap.left);
	int32 height = wrapSize(overlap.bottom - overlap.top);
	int32 firstX = wrapCoordinate(overlap.left - firstBox.left);
	int32 firstY = wrapCoordinate(overlap.top - firstBox.top);
	int32 secondX = wrapCoordinate(overlap.left - secondBox.left);
	int32 secondY = wrapCoordinate(overlap.top - secondBox.top);

	if (erase)
		static_cast<SpriteLibrary_v1_2_4 *>(spriteLib())->spriteDibErase(firstBitmap, secondBitmap, width, height, firstX, firstY, secondX, secondY);
	else
		spriteLib()->spriteDibMerge(firstBitmap, secondBitmap, width, height, firstX, firstY, secondX, secondY);

	return 1;
}

int32 TopgunEngine_v1_2_4::builtinCopyResource(int32 id) {
	uint16 spriteType = kResV1_2_4Sprite;
	if (_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;

	uint16 tableType = kResV1_2_12Table;
	if (_version >= kVersionV2_0_1)
		tableType = kResV2_0_1Table;

	uint16 type = resourceLib()->resGetType(_file, id);
	if (type != spriteType && (_version < kVersionV1_2_12 || type != tableType))
		return 0;

	if (_version >= kVersionV2_0 && (_version < kVersionV2_0_1 || type == spriteType) && !validateAndGetResourceByType(id, type))
		return 0;

	int32 copy = wrapValue(resourceLib()->resCopyResource(_file, id));

	if (copy != 0 && _version >= kVersionV1_2_4 && _version < kVersionV2_0)
		validateAndGetResourceByType(wrapValue(copy - TG_HOST_V1_2_4_LITERAL_BIAS), type);

	return copy;
}

uint16 TopgunEngine_v1_2_4::builtinDeleteResource(int32 id) {
	id = wrapValue(id);

	uint16 spriteType = kResV1_2_4Sprite;
	if (_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;

	uint16 tableType = kResV1_2_12Table;
	if (_version >= kVersionV2_0_1)
		tableType = kResV2_0_1Table;

	uint16 type = resourceLib()->resGetType(_file, id);
	if (type != spriteType && (_version < kVersionV1_2_12 || type != tableType))
		return 0;

	uint16 literalBias = TG_HOST_V1_2_4_LITERAL_BIAS;
	if (_version >= kVersionV2_0)
		literalBias = 0;

	if (!destroyResourceObjectByType(wrapValue(id - literalBias), type))
		return 0;

	if (!resourceLib()->resDeleteResource(_file, id))
		return 0;

	if (!isRecordIndexValid(id, "builtinDeleteResource"))
		return 0;

	_records[id].data = nullptr;
	return 1;
}

} // End of namespace Topgun
