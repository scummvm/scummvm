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
 */

#include "common/endian.h"
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Maps {

uint16 getEventStateOffset(byte index, byte &dirtyFlags) {
	if (index < 0x18) return 0x3f6 + index;
	switch (index) {
	case 0x23: return 0x3d8;
	case 0x2b: return 0x3e0;
	case 0x2c: return 0x3e1;
	case 0x32: return 0x3ea;
	case 0x33: return 0x3f1;
	case 0x84: return 0x3ca;
	default: break;
	}
	if (index >= 0x27 && index <= 0x2a) return 0x3b5 + index;
	if (index >= 0x3b && index <= 0x3e) return 0x3b7 + index;
	if (index >= 0x80 && index <= 0x83) return 0x36c + index;
	dirtyFlags |= 1;
	return 0;
}

static byte *getPartyRecord(CharacterScriptState &state, uint index) {
	if (!state.roster || !state.partySlots || index >= state.partySlotCount)
		return nullptr;
	const uint slot = state.partySlots[index];
	if (slot >= 48 || slot * 0x82 + 0x82 > state.rosterSize)
		return nullptr;
	return state.roster + slot * 0x82;
}

static bool resolveLibraryEvent(byte command, byte &mapId, byte &selector) {
	struct Range { byte first, last, map; };
	static const Range ranges[] = {
		{0x09, 0x10, 0x3c}, {0x11, 0x37, 0x3d}, {0x38, 0x4b, 0x3e},
		{0x4c, 0x54, 0x3f}, {0x56, 0x5b, 0x40}, {0x5c, 0x5e, 0x41},
		{0x65, 0x69, 0x42}, {0x6a, 0x7c, 0x43}, {0x97, 0x98, 0x44},
		{0xe3, 0xf3, 0x45}, {0xf4, 0xfb, 0x46}
	};
	for (const Range &range : ranges) {
		if (command >= range.first && command <= range.last) {
			mapId = range.map;
			selector = command - range.first + 1;
			return true;
		}
	}
	return false;
}

static ScriptStepResult processFieldArithmetic(CharacterScriptState &state, const byte *script,
		uint size, uint &cursor, bool subtract, byte *resident, uint residentSize) {
	if (!resident || residentSize <= 0x9ff3 || state.roster != resident + 0x7e20 || !state.partySlots)
		return kScriptStepUnsupported;
	if (size - cursor < 6)
		return kScriptStepInvalid;
	const byte rawMember = script[cursor];
	byte member = rawMember & 0x7f;
	const byte previousCondition = state.condition;
	if (member == 9)
		member = state.partyMemberSelector ? state.partyMemberSelector : previousCondition;
	const byte partyCount = state.partyCount;
	if (member > partyCount) {
		cursor += 6;
		state.condition = 1;
		return kScriptStepContinue;
	}
	const byte selector = script[cursor + 1];
	byte writeWidth = script[cursor + 2];
	if (writeWidth == 3)
		writeWidth = 4;
	if (writeWidth > 4 || selector >= 0x80 || state.partySlotCount < partyCount)
		return kScriptStepUnsupported;
	const uint first = member ? member - 1 : 0;
	const uint end = member ? member : partyCount;
	for (uint i = first; i < end; ++i) {
		const uint slot = state.partySlots[i];
		CharacterScriptField field;
		if (slot >= 48 || slot * 0x82 + 0x82 > state.rosterSize ||
				state.partySlots[i] != READ_LE_UINT16(resident + 0x416 + i * 2) ||
				!getCharacterScriptField(selector, field, slot) || (field.isScratch && writeWidth > 1))
			return kScriptStepUnsupported;
		const uint address = field.isScratch ? 0x9ff0 : 0x7e20 + slot * 0x82 + field.offset;
		if (address + writeWidth > residentSize)
			return kScriptStepUnsupported;
	}
	uint32 operand = (rawMember & 0x80) ? previousCondition : 0;
	if (!operand)
		operand = uint32(script[cursor + 3]) | (uint32(script[cursor + 4]) << 8) | (uint32(script[cursor + 5]) << 16);
	cursor += 6;
	state.condition = 1;
	state.selectedMember = member;
	state.fieldSelector = selector;
	resident[0x54c2] = member;
	resident[0x54bc] = selector;
	for (uint i = first; i < end; ++i) {
		CharacterScriptField field;
		if (!decodeCharacterField(resident, residentSize, state.partySlots[i], selector, field))
			return kScriptStepInvalid;
		const uint16 address = READ_LE_UINT16(resident + 0x9ff2);
		const uint32 current = field.width == 1 ? resident[0x9ff0] :
			field.width == 2 ? READ_LE_UINT16(resident + 0x9fee) : READ_LE_UINT32(resident + 0x9fea);
		const uint32 argument = field.width == 1 ? byte(operand) : field.width == 2 ? uint16(operand) : operand;
		uint32 value;
		if (subtract) {
			if (argument > current) {
				state.condition = 0;
				value = 0;
			} else {
				value = current - argument;
			}
		} else if (field.width == 1) {
			value = MIN<uint32>(current + argument, 0xff);
		} else if (field.width == 2) {
			value = current + argument;
			if (value > 0xffff)
				value = 0x10000;
		} else {
			const uint64 sum = uint64(current) + argument;
			value = sum > 0xffffffffULL ? 0xffffffffU : uint32(sum);
		}
		if (state.condition && writeWidth) {
			for (uint j = 0; j < writeWidth; ++j)
				resident[address + j] = byte(value >> (j * 8));
			WRITE_LE_UINT16(resident + 0x9ff2, address + writeWidth);
		}
	}
	return kScriptStepContinue;
}

bool skipEventScriptCommands(const byte *script, uint size, uint &cursor, byte count) {
	static const byte lengths[] = {
		0, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 3, 3, 2, 2, 1,
		2, 2, 13, 11, 1, 4, 3, 3, 5, 5, 3, 2, 2, 2, 2, 7,
		7, 4, 3, 3, 3, 2, 1, 1, 3, 1, 15, 2, 2, 3, 3, 1,
		11, 4, 2
	};
	if (!script || cursor > size)
		return false;
	while (count--) {
		if (cursor >= size || script[cursor] >= sizeof(lengths))
			return false;
		const uint length = lengths[script[cursor]];
		if (length > size - cursor)
			return false;
		cursor += length;
	}
	return true;
}

ScriptDelay::ScriptDelay(bool pollFirst, byte count) {
	const uint16 waits = pollFirst ? 2 * (7 * count + 1) + 1 : count;
	_stepsLeft = 2 * waits;
	_waitTicks = pollFirst ? 5 : 10;
	_action = !waits ? kDone : pollFirst ? kPoll : kWait;
	if (_action == kWait)
		_dueTick = _waitTicks;
}

void ScriptDelay::advance(bool gotKey) {
	assert(_action != kDone && (!gotKey || _action == kPoll));
	if (!--_stepsLeft || gotKey) {
		_action = kDone;
	} else {
		_action = _action == kWait ? kPoll : kWait;
		if (_action == kWait)
			_dueTick += _waitTicks;
	}
}

static ScriptStepResult acceptPromptKey(const ScriptPrompt &prompt, uint16 key, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	switch (prompt.kind) {
	case ScriptPrompt::kMember: {
		if (key == 0x1b) {
			resident[0x395] = 1;
			return services.redrawScriptRegions(resident, residentSize) ? kScriptStepStopped : kScriptStepInvalid;
		}
		const int16 selected = int16(uint16(key - '0'));
		if (selected < 1 || selected > int16(READ_LE_UINT16(resident + 0x426)))
			return kScriptStepWaiting;
		const uint index = selected - 1;
		if (index >= 8 || index >= state.partySlotCount || !state.partySlots || state.roster != resident + 0x7e20)
			return kScriptStepUnsupported;
		const uint slot = READ_LE_UINT16(resident + 0x416 + index * 2);
		if (slot >= 48 || (slot + 1) * 0x82 > state.rosterSize)
			return kScriptStepUnsupported;
		if (state.roster[slot * 0x82 + 0x26] > 0x80)
			return kScriptStepWaiting;
		resident[0x42f] = resident[0x54be] = resident[0x54c2] = byte(selected);
		state.partyMemberSelector = state.selectedMember = byte(selected);
		break;
	}
	case ScriptPrompt::kYesNo: {
		const uint16 classOffset = uint16(0x482b + key);
		if (classOffset >= residentSize)
			return kScriptStepInvalid;
		if (resident[classOffset] & 2)
			key -= 0x20;
		if (key != 'Y' && key != 'N')
			return kScriptStepWaiting;
		if (key == 'Y')
			++resident[0x42f];
		break;
	}
	case ScriptPrompt::kAnyKey:
		if (!key || key == 13 || (key >= 0xf0 && key <= 0xf3))
			return kScriptStepWaiting;
		services.drawPlayStatusSeparator();
		break;
	default:
		return kScriptStepInvalid;
	}
	return kScriptStepContinue;
}

static ScriptStepResult finishScriptText(byte *resident, uint length) {
	if (!length)
		return kScriptStepWaiting;
	if (length > 10)
		return kScriptStepInvalid;
	for (uint i = length; i < 10; ++i)
		resident[0x54c4 + i] = ' ';
	resident[0x54ce] = 0;
	return kScriptStepContinue;
}

static bool applyEncounterResult(byte *resident, uint residentSize) {
	resident[0x395] = 1;
	bool active;
	if (!Data::hasActivePartyMember(resident, residentSize, active))
		return false;
	if (active && (resident[0x509] || READ_LE_UINT16(resident + 0x6050)))
		resident[0x42e] = 1;
	return true;
}

ScriptStepResult executeEventScriptStep(CharacterScriptState &state, const byte *script,
		uint size, uint &cursor, byte *resident, uint residentSize, EventScriptServices *services,
		ScriptPrompt *pending) {
	if (!script || cursor >= size)
		return kScriptStepInvalid;
	const uint opcodeOffset = cursor;
	const byte opcode = script[cursor++];
	if (!opcode || opcode > 0x32)
		return kScriptStepStopped;
	switch (opcode) {
	case 0x01:
	case 0x02:
	case 0x03:
	case 0x04:
	case 0x05:
	case 0x06: {
		if (!resident || residentSize <= 0x6052 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		uint pointer = READ_LE_UINT16(resident + 0x42c);
		uint16 records = (int8)script[cursor];
		while (records--) {
			while (pointer < size && script[pointer] != 0xff)
				++pointer;
			if (pointer >= size)
				return kScriptStepInvalid;
			++pointer;
		}
		const uint start = pointer;
		uint length = 0;
		for (;;) {
			if (pointer >= size || pointer > 0xfffe)
				return kScriptStepInvalid;
			const byte encoded = script[pointer++];
			if (++length > 0x6052 - 0x54d0 || 0x54d0 + length > residentSize) {
				cursor = opcodeOffset;
				return kScriptStepUnsupported;
			}
			if (encoded == 0xff || !(encoded & 0x7f))
				break;
		}
		if (opcode == 0x05 && !resident[0x39e] && length > 256) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (opcode == 0x06 && length == 1) {
			uint suffix = 0x54d1;
			while (suffix < 0x6052 && suffix < residentSize && resident[suffix])
				++suffix;
			if (suffix >= 0x6052 || suffix >= residentSize) {
				cursor = opcodeOffset;
				return kScriptStepUnsupported;
			}
		}
		if (opcode == 0x01)
			resident[0x430] |= 1;
		else if (opcode == 0x02)
			resident[0x430] |= 2;
		else if (opcode == 0x03) {
			resident[0x430] |= 3;
			WRITE_LE_UINT16(resident + 0x42a, cursor);
			services->drawServiceJunctions();
			services->clearScreenRegion(2);
		}
		++cursor;
		for (uint i = 0; i < length; ++i) {
			const byte encoded = script[start + i];
			byte decoded = encoded == 0xff ? 0 : encoded & 0x7f;
			resident[0x54d0 + i] = decoded == 0x40 ? 10 : decoded;
		}
		WRITE_LE_UINT16(resident + 0x54c0, pointer);
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		if (opcode == 0x06) {
			uint position = 0x54d0;
			do {
				if (resident[position] == '-')
					resident[position] = '{';
				++position;
			} while (resident[position]);
		}
		const char *message = (const char *)(resident + 0x54d0);
		if (opcode == 0x01)
			services->drawCenteredMessage(message);
		else if (opcode == 0x02 || opcode == 0x03)
			services->drawMessageAtRow(opcode == 0x02 ? 0x13 : 0x11, message);
		else if (opcode == 0x04 && !resident[0x39e])
			services->drawOverlayMessage(message);
		else if (opcode == 0x05 && !resident[0x39e]) {
			byte position = 0, column = 0, lines = 0;
			while (resident[0x54d0 + position]) {
				++position;
				++column;
				if (resident[0x54d0 + position] == 10 || column == 20) {
					++lines;
					column = 0;
				}
			}
			services->drawMessageBox(message, lines);
		} else if (opcode == 0x06 && !resident[0x39e]) {
			services->drawFramedMessage(message);
		}
		cursor = READ_LE_UINT16(resident + 0x42a);
		state.condition = resident[0x42f];
		break;
	}
	case 0x10:
	case 0x11: {
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte count = script[cursor++];
		if ((opcode == 0x10 && state.condition) || (opcode == 0x11 && !state.condition)) {
			if (!skipEventScriptCommands(script, size, cursor, count))
				return kScriptStepInvalid;
		}
		break;
	}
	case 0x07:
	case 0x08:
	case 0x09:
	case 0x0a:
	case 0x26:
	case 0x27: {
		const bool member = opcode == 0x26 || opcode == 0x27;
		if (!resident || residentSize <= (member ? 0x9f84u : 0x50ffu) || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		ScriptPrompt prompt;
		prompt.kind = member ? ScriptPrompt::kMember :
			(opcode == 0x09 || opcode == 0x0a) ? ScriptPrompt::kYesNo : ScriptPrompt::kAnyKey;
		prompt.mode = (opcode == 0x08 || opcode == 0x0a || opcode == 0x27) ? kPromptAnimationStep :
			resident[0x39d] ? kPromptOutdoorPoll : kPromptIndoorAnimation;
		if (opcode == 0x08 || opcode == 0x0a)
			resident[0x50ff] = 0xfd;
		if (prompt.kind == ScriptPrompt::kYesNo)
			resident[0x42f] = 0;
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		if (prompt.kind == ScriptPrompt::kAnyKey)
			services->drawPressSpacePrompt();
		if (pending) {
			*pending = prompt;
			state.condition = resident[0x42f];
			return kScriptStepWaiting;
		}
		auto *input = dynamic_cast<ScriptInputServices *>(services);
		if (!input) return kScriptStepUnsupported;
		for (;;) {
			uint16 key;
			if (!input->readPromptInput(prompt.mode, key)) {
				cursor = READ_LE_UINT16(resident + 0x42a);
				state.condition = resident[0x42f];
				return kScriptStepUnsupported;
			}
			const ScriptStepResult answer = acceptPromptKey(prompt, key, state, resident, residentSize, *services);
			if (answer != kScriptStepWaiting && answer != kScriptStepContinue) {
				cursor = READ_LE_UINT16(resident + 0x42a);
				state.condition = resident[0x42f];
				return answer;
			}
			if (answer == kScriptStepContinue)
				break;
		}
		cursor = READ_LE_UINT16(resident + 0x42a);
		state.condition = resident[0x42f];
		break;
	}
	case 0x0b: {
		if (!resident || residentSize <= 0x9f84 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 2)
			return kScriptStepInvalid;
		byte image;
		if (!getResidentTerrainImage(resident, residentSize, script[cursor], image)) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		const byte frame = script[cursor + 1];
		cursor += 2;
		resident[0x9f84] = image;
		if (!services->drawScriptTerrainImage(image, frame))
			return kScriptStepUnsupported;
		resident[0x430] |= 4;
		break;
	}
	case 0x0c: {
		if (!resident || residentSize <= 0x9f84 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 2)
			return kScriptStepInvalid;
		byte mapId = script[cursor++];
		byte coordinates = script[cursor++];
		ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 randomValue;
		if (mapId & 0x40) {
			if (!rng.range(1, 20, randomValue))
				return kScriptStepInvalid;
			mapId = byte(randomValue + 5);
			if (mapId > 16)
				mapId += 16;
			mapId |= 0x80;
		}
		if (mapId & 0x80) {
			if (!rng.range(1, 0xff, randomValue))
				return kScriptStepInvalid;
			coordinates = byte(randomValue);
		}
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		resident[0x393] = coordinates & 0x0f;
		resident[0x394] = coordinates >> 4;
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		if (!transitionPlayMap(mapId & 0x3f, resident[0x393], resident[0x394], resident, residentSize, *services))
			return kScriptStepUnsupported;
		services->setDisplayPageZero();
		resident[0x395] = 1;
		if (!services->redrawScriptRegions(resident, residentSize))
			return kScriptStepInvalid;
		resident[0x42e] = 1;
		cursor = READ_LE_UINT16(resident + 0x42a);
		state.condition = resident[0x42f];
		return kScriptStepStopped;
	}
	case 0x2f: {
		if (!resident || residentSize <= 0x54ce || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		if (!services->writeScriptTextSpace())
			return kScriptStepUnsupported;
		if (pending) {
			pending->kind = ScriptPrompt::kText;
			state.condition = resident[0x42f];
			return kScriptStepWaiting;
		}
		auto *input = dynamic_cast<ScriptInputServices *>(services);
		if (!input) return kScriptStepUnsupported;
		for (;;) {
			uint length;
			if (!input->readScriptTextLine(resident + 0x54c4, 10, length))
				return kScriptStepUnsupported;
			const ScriptStepResult answer = finishScriptText(resident, length);
			if (answer == kScriptStepContinue)
				break;
			if (answer != kScriptStepWaiting)
				return answer;
		}
		cursor = READ_LE_UINT16(resident + 0x42a);
		state.condition = resident[0x42f];
		break;
	}
	case 0x0e: {
		if (!resident || residentSize <= 0x54c3 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + 0x43a, script[cursor] == 1 ? 1 : 2);
		if ((script[cursor] >= 1 && script[cursor] <= 8) || script[cursor] == 0x64 || script[cursor] == 0x7e || script[cursor] == 0x7f || script[cursor] == 0x80 ||
				(script[cursor] >= 0x81 && script[cursor] <= 0x83) ||
				(script[cursor] >= 0xc9 && script[cursor] <= 0xcf) || script[cursor] == 0xe2 || script[cursor] == 0xfd) {
			const byte command = script[cursor];
			++cursor;
			resident[0x395] = 1;
			WRITE_LE_UINT16(resident + 0x42a, cursor);
			if (pending) {
				pending->kind = ScriptPrompt::kOverlay;
				pending->overlay = command;
				state.condition = resident[0x42f];
				return kScriptStepWaiting;
			}
			if (!services->runScriptOverlay(command))
				return kScriptStepUnsupported;
			cursor = READ_LE_UINT16(resident + 0x42a);
			state.condition = resident[0x42f];
			return kScriptStepStopped;
		}
		byte mapId, selector;
		if (!resolveLibraryEvent(script[cursor], mapId, selector)) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		++cursor;
		resident[0x395] = 1;
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		const byte previousMap = resident[0x392];
		resident[0x392] = mapId;
		const bool loaded = services->eventBlocks().loadPlayEventBlock(mapId, resident[0x39d] != 0);
		resident[0x392] = previousMap;
		if (!loaded)
			return kScriptStepUnsupported;
		resident[0x54c3] = selector;
		state.condition = resident[0x42f];
		return kScriptStepStopped;
	}
	case 0x1d:
	case 0x1e: {
		if (!resident || residentSize <= 0x42f || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte count = script[cursor++];
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		ScriptDelay delay(opcode == 0x1d, count);
		if (pending && delay.action() != ScriptDelay::kDone) {
			pending->kind = ScriptPrompt::kDelay;
			pending->delay = delay;
			state.condition = resident[0x42f];
			return kScriptStepWaiting;
		}
		auto *input = dynamic_cast<ScriptInputServices *>(services);
		while (delay.action() != ScriptDelay::kDone) {
			uint16 key = 0;
			if (!input) return kScriptStepUnsupported;
			if (delay.action() == ScriptDelay::kPoll) {
				if (!input->pollScriptKeyboard(key))
					return kScriptStepUnsupported;
			} else if (!input->waitScriptTimerTicks(delay.waitTicks())) {
				return kScriptStepUnsupported;
			}
			delay.advance(key != 0);
		}
		cursor = READ_LE_UINT16(resident + 0x42a);
		state.condition = resident[0x42f];
		break;
	}
	case 0x0d: {
		if (!resident || residentSize <= 0x42f || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte effect = script[cursor++];
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		if (pending && effect < 10 && resident[effect ? 0x3d0 : 0x3d1]) {
			pending->sound.start(effect, resident[0x3d0], resident[0x3d1]);
			pending->kind = ScriptPrompt::kSound;
			state.condition = resident[0x42f];
			return kScriptStepWaiting;
		}
		if (!pending && effect < 10 && resident[effect ? 0x3d0 : 0x3d1]) {
			auto *input = dynamic_cast<ScriptInputServices *>(services);
			if (!input || !playSoundEffect(effect, resident[0x3d0], resident[0x3d1], *input))
				return kScriptStepInvalid;
		}
		cursor = READ_LE_UINT16(resident + 0x42a);
		state.condition = resident[0x42f];
		break;
	}
	case 0x0f:
	case 0x14: {
		if (!resident || residentSize <= 0x9f84 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		resident[0x395] = 1;
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		if (!services->redrawScriptRegions(resident, residentSize))
			return kScriptStepInvalid;
		if (opcode == 0x14) {
			const uint tileOffset = uint(resident[0x394]) * 16 + resident[0x393];
			if (0x5ad6 + tileOffset >= residentSize)
				return kScriptStepInvalid;
			resident[0x5ad6 + tileOffset] &= 0x7f;
			resident[0x59c8] &= 0x7f;
		}
		cursor = READ_LE_UINT16(resident + 0x42a);
		state.condition = resident[0x42f];
		return kScriptStepStopped;
	}
	case 0x12:
	case 0x13: {
		if (!resident || residentSize < 0x10000 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		const uint length = opcode == 0x12 ? 12 : 10;
		if (size - cursor < length)
			return kScriptStepInvalid;
		resident[0x415] = opcode == 0x12 ? 0x80 : 0;
		WRITE_LE_UINT16(resident + 0x6050, 0);
		for (uint i = 0; i < 10; ++i)
			resident[0x9680 + i] = script[cursor++];
		resident[0x968a] = opcode == 0x12 ? script[cursor++] : 0;
		resident[0x508] = opcode == 0x12 ? script[cursor++] : 0;
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		if (pending && services->yieldsEncounters()) {
			pending->kind = ScriptPrompt::kEncounter;
			return kScriptStepWaiting;
		}
		if (!services->startPlayEncounter())
			return kScriptStepUnsupported;
		if (!applyEncounterResult(resident, residentSize))
			return kScriptStepInvalid;
		cursor = READ_LE_UINT16(resident + 0x42a);
		state.condition = resident[0x42f];
		return kScriptStepStopped;
	}
	case 0x28: {
		if (size - cursor < 2)
			return kScriptStepInvalid;
		++cursor;
		const byte item = script[cursor++];
		state.condition = 0;
		for (uint i = 0; i < state.partyCount && (int16)state.partyCount > 0; ++i) {
			byte *record = getPartyRecord(state, i);
			if (!record)
				return kScriptStepInvalid;
			for (uint slot = 0; slot < 6; ++slot) {
				if (record[0x3a + slot] == item) {
					state.condition = 1;
					if (!Data::removeBackpackSlot(record, 0x82, slot))
						return kScriptStepInvalid;
					break;
				}
			}
			if (state.condition)
				break;
		}
		break;
	}
	case 0x24:
	case 0x25: {
		if (size - cursor < 2)
			return kScriptStepInvalid;
		bool paid;
		const uint16 cost = READ_LE_UINT16(script + cursor);
		if (!(opcode == 0x24 ? Data::deductPartyGold(resident, residentSize, cost, paid) :
				Data::deductPartyGems(resident, residentSize, cost, paid))) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		cursor += 2;
		state.condition = paid ? 1 : 0;
		break;
	}
	case 0x15:
	case 0x18:
		if (!processFieldMask(state, script, size, cursor, opcode == 0x18, resident, residentSize))
			return kScriptStepInvalid;
		break;
	case 0x16: {
		if (size - cursor < 2)
			return kScriptStepInvalid;
		cursor++;
		const byte item = script[cursor++];
		state.condition = 0;
		for (uint i = 0; i < state.partyCount && (int16)state.partyCount > 0; ++i) {
			byte *record = getPartyRecord(state, i);
			if (!record)
				return kScriptStepInvalid;
			for (uint slot = 0; slot < 6; ++slot) {
				if (record[0x3a + slot] == item || record[0x28 + slot] == item)
					++state.condition;
			}
			if (state.condition)
				break;
		}
		break;
	}
	case 0x17:
	case 0x1a: {
		if (!resident || residentSize <= 0x430) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 2)
			return kScriptStepInvalid;
		const byte index = script[cursor++];
		const byte value = script[cursor++];
		const uint16 offset = getEventStateOffset(index, resident[0x430]);
		if (offset >= residentSize)
			return kScriptStepInvalid;
		if (opcode == 0x17)
			state.condition = resident[offset];
		else
			resident[offset] = value;
		break;
	}
	case 0x19: {
		if (!resident || residentSize <= 0x6958) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 4)
			return kScriptStepInvalid;
		const byte selector = script[cursor++];
		byte item = script[cursor++];
		const byte charges = script[cursor++];
		const byte attributes = script[cursor++];
		if (selector & 0x80)
			item = state.condition;
		state.condition = 0;
		for (uint i = 0; i < state.partyCount && (int16)state.partyCount > 0; ++i) {
			byte *record = getPartyRecord(state, i);
			if (!record)
				return kScriptStepInvalid;
			for (uint slot = 0; slot < 6; ++slot) {
				if (!record[0x3a + slot]) {
					record[0x3a + slot] = item;
					record[0x40 + slot] = charges;
					record[0x46 + slot] = attributes;
					++state.condition;
					break;
				}
			}
			if (state.condition)
				break;
		}
		if (!state.condition) {
			uint slot = 0;
			while (slot < 2 && resident[0x6950 + slot])
				++slot;
			resident[0x6950 + slot] = item;
			resident[0x6953 + slot] = attributes;
			resident[0x6956 + slot] = charges;
			resident[0x434] = 0xff;
		}
		break;
	}
	case 0x1b:
		if (cursor >= size)
			return kScriptStepInvalid;
		if (state.condition < script[cursor])
			state.condition = 0;
		++cursor;
		break;
	case 0x1c: {
		if (!resident || residentSize <= 0x4a15) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte maximum = script[cursor++];
		ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 value;
		if (!rng.range(1, maximum, value))
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		state.condition = value;
		break;
	}
	case 0x1f:
	case 0x20: {
		const ScriptStepResult result = processFieldArithmetic(state, script, size, cursor,
			opcode == 0x20, resident, residentSize);
		if (result != kScriptStepContinue) {
			if (result == kScriptStepUnsupported)
				cursor = opcodeOffset;
			return result;
		}
		break;
	}
	case 0x21: {
		if (!resident || residentSize <= 0x5bd5) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 3)
			return kScriptStepInvalid;
		const byte tileIndex = script[cursor++];
		resident[0x59d6 + tileIndex] = script[cursor++];
		resident[0x5ad6 + tileIndex] = script[cursor++];
		resident[0x430] |= 4;
		break;
	}
	case 0x22:
	case 0x23: {
		if (!resident || residentSize <= 0x3cb) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 2)
			return kScriptStepInvalid;
		byte value = resident[0x3ca];
		if (opcode == 0x23) {
			const uint16 offset = 0x3a2 + uint16(READ_LE_UINT16(resident + 0x3ca) * 2);
			if (offset >= residentSize)
				return kScriptStepInvalid;
			value = resident[offset];
		}
		const byte minimum = script[cursor++];
		const byte maximum = script[cursor++];
		if (opcode == 0x23 && minimum == 0xb5)
			state.condition = value & 1;
		else if (opcode == 0x23 && minimum == 0xb6)
			state.condition = (value & 1) == 0;
		else
			state.condition = minimum <= value && value <= maximum;
		break;
	}
	case 0x29:
		return kScriptStepStopped;
	case 0x2a: {
		if (!resident || residentSize <= 0x695f) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 14)
			return kScriptStepInvalid;
		const uint32 amount = uint32(script[cursor]) | (uint32(script[cursor + 1]) << 8) |
			(uint32(script[cursor + 2]) << 16);
		WRITE_LE_UINT32(resident + 0x695c, amount);
		resident[0x695a] = script[cursor + 3];
		resident[0x695b] = script[cursor + 4];
		cursor += 5;
		for (uint i = 0; i < 3; ++i) {
			resident[0x6950 + i] = script[cursor++];
			resident[0x6956 + i] = script[cursor++];
			resident[0x6953 + i] = script[cursor++];
		}
		resident[0x434] = 0xff;
		break;
	}
	case 0x2b:
	case 0x2c: {
		const uint requiredOffset = opcode == 0x2b ? 0x509 : 0x430;
		if (!resident || residentSize <= requiredOffset) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte argument = script[cursor++];
		if (opcode == 0x2b) {
			if (resident[0x509] && !skipEventScriptCommands(script, size, cursor, argument))
				return kScriptStepInvalid;
		} else {
			WRITE_LE_UINT16(resident + 0x3c8, uint16(READ_LE_UINT16(resident + 0x3c8) + argument));
			resident[0x430] |= 1;
		}
		break;
	}
	case 0x2d: {
		if (size - cursor < 2)
			return kScriptStepInvalid;
		if ((int16)state.partyCount <= 0) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		const byte spec = script[cursor++];
		const byte other = script[cursor++];
		const byte first = spec & 0x0f;
		const byte second = (spec & 0xe0) ? first : other & 0x0f;
		const uint offset = (spec & 0x80) ? 0x0e : (spec & 0x40) ? 0x0c : 0x0f;
		const bool stopOnMatch = spec & 0x20;
		bool matched = false;
		for (uint i = 0; i < state.partyCount; ++i) {
			const byte *record = getPartyRecord(state, i);
			if (!record)
				return kScriptStepInvalid;
			matched = record[offset] == first || record[offset] == second;
			if (matched == stopOnMatch)
				break;
		}
		state.condition = matched;
		break;
	}
	case 0x2e: {
		if (size - cursor < 2)
			return kScriptStepInvalid;
		if ((int16)state.partyCount > 0 && (!resident || state.roster != resident + 0x7e20)) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		const byte selector = script[cursor++];
		const byte flags = script[cursor++];
		const byte firstClass = selector & 0x80 ? 3 : 4;
		const byte secondClass = selector & 0x80 ? 1 : 2;
		const byte offset = byte((selector & 0x7f) - 0x6e);
		for (uint i = 0; (int16)state.partyCount > 0 && i < state.partyCount; ++i) {
			byte *record = getPartyRecord(state, i);
			if (!record)
				return kScriptStepInvalid;
			if (record[0x0f] == firstClass || record[0x0f] == secondClass) {
				const uint address = 0x7e20 + state.partySlots[i] * 0x82 + 0x51 + offset;
				if (address >= residentSize)
					return kScriptStepInvalid;
				resident[address] |= flags;
			}
		}
		break;
	}
	case 0x30: {
		if (!resident || residentSize <= 0x54cd) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 10)
			return kScriptStepInvalid;
		bool matched = true;
		for (uint i = 0; i < 10; ++i) {
			int character = resident[0x54c4 + i];
			if (resident[0x482b + character] & 2)
				character -= 0x20;
			if (character != 0x11a - script[cursor + i])
				matched = false;
		}
		cursor += 10;
		state.condition = matched;
		break;
	}
	case 0x31: {
		if (!resident || residentSize < 0x10000 || state.roster != resident + 0x7e20 || !state.partySlots) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 3)
			return kScriptStepInvalid;
		byte member = script[cursor] & 0x7f;
		const uint16 damage = (script[cursor] & 0x80) ? state.condition : READ_LE_UINT16(script + cursor + 1);
		const byte partyCount = byte(state.partyCount);
		byte remaining = 1;
		if (!member) {
			remaining = partyCount;
		} else if (--member == 8) {
			member = state.partyMemberSelector ? state.partyMemberSelector : state.condition;
			if (member)
				--member;
		} else if (member >= partyCount) {
			member = 0;
		}
		for (uint i = 0; i < remaining; ++i) {
			const byte index = byte(member + i);
			if (index >= state.partySlotCount || !getPartyRecord(state, index) ||
					state.partySlots[index] != READ_LE_UINT16(resident + 0x416 + uint(index) * 2)) {
				cursor = opcodeOffset;
				return kScriptStepUnsupported;
			}
		}
		resident[0x430] |= 2;
		cursor += 3;
		byte flags = 0;
		for (uint i = 0; i < remaining; ++i) {
			const uint16 record = uint16(0x7e20 + state.partySlots[byte(member + i)] * 0x82);
			if (!Game::applyCharacterDamage(resident, residentSize, record, damage, flags, flags, flags))
				return kScriptStepInvalid;
		}
		bool active;
		if (!Data::hasActivePartyMember(resident, residentSize, active))
			return kScriptStepInvalid;
		if (!active)
			return kScriptStepStopped;
		break;
	}
	case 0x32: {
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte skill = script[cursor++];
		uint16 matches = 0;
		for (uint i = 0; i < state.partyCount && (int16)state.partyCount > 0; ++i) {
			const byte *record = getPartyRecord(state, i);
			if (!record)
				return kScriptStepInvalid;
			if (record[0x26] <= 0x80) {
				matches += (record[0x50] & 0x0f) == skill;
				matches += (record[0x50] >> 4) == skill;
			}
		}
		state.condition = (byte)matches;
		break;
	}
	default:
		cursor = opcodeOffset;
		return kScriptStepUnsupported;
	}
	if (cursor >= size)
		return kScriptStepInvalid;
	return script[cursor] == 0xff ? kScriptStepEnd : kScriptStepContinue;
}

static void finishUnmatchedTile(TileEventState &tile, byte *resident) {
	const uint currentTile = uint(resident[0x394]) * 16 + resident[0x393];
	if (tile.entryTile == currentTile) {
		resident[0x59c8] &= 0x7f;
		resident[uint16(0x5ad6 + currentTile)] &= 0x7f;
	} else {
		resident[0x42e] = 1;
	}
	tile.phase = TileEventState::kStart;
}

static ScriptStepResult finishTileScript(CharacterScriptState &state, byte *resident, uint residentSize,
		EventScriptServices &services, TileEventState &tile, bool allowYield) {
	bool inLibrary = tile.phase == TileEventState::kLibraryPrompt;
	if (!inLibrary && resident[0x54c3] != 0xff) {
		const byte *library;
		uint size;
		if (!services.eventBlocks().getPlayEventBlock(library, size))
			return kScriptStepUnsupported;
		if (!library || size < 2)
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + 0x42c, READ_LE_UINT16(library));
		WRITE_LE_UINT16(resident + 0x42a, 2);
		const ScriptStepResult result = runEventScript(state, library, size, resident[0x54c3],
			resident, residentSize, services, allowYield ? &tile.prompt : nullptr);
		if (result == kScriptStepWaiting)
			tile.phase = TileEventState::kLibraryPrompt;
		if (result != kScriptStepEnd && result != kScriptStepStopped)
			return result;
		inLibrary = true;
	}
	if (inLibrary) {
		if (!services.eventBlocks().loadPlayEventBlock(resident[0x392], resident[0x39d] != 0))
			return kScriptStepUnsupported;
		const byte *mapEvents;
		uint mapSize;
		EventScriptLocation location;
		if (!services.eventBlocks().getPlayEventBlock(mapEvents, mapSize) ||
				!locateEventScript(mapEvents, mapSize, 0, location))
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + 0x42c, location.end);
		WRITE_LE_UINT16(resident + 0x55bc, location.start);
	}
	tile.phase = TileEventState::kStart;
	if (!tile.matchingTiles) {
		for (uint i = 0; i < 11; ++i)
			resident[0x9680 + i] = 0;
		resident[0x508] = 0;
		resident[0x415] = 0;
		if (allowYield && services.yieldsEncounters()) {
			tile.phase = TileEventState::kTileEncounter;
			tile.prompt.kind = ScriptPrompt::kEncounter;
			return kScriptStepWaiting;
		}
		if (!services.startPlayEncounter())
			return kScriptStepUnsupported;
		finishUnmatchedTile(tile, resident);
	}
	return kScriptStepContinue;
}

ScriptStepResult processTileEvent(CharacterScriptState &state, const byte *events, uint size,
		byte *resident, uint residentSize, EventScriptServices &services, TileEventState *progress) {
	if (!events || !resident || residentSize < 0x10000)
		return kScriptStepInvalid;
	if (progress && progress->phase != TileEventState::kStart)
		return kScriptStepInvalid;
	TileEventState local;
	TileEventState &tile = progress ? *progress : local;
	tile.entryTile = byte(resident[0x394] * 16 + resident[0x393]);
	tile.matchingTiles = 0;
	const byte mask = resident[uint16(0x16d2 + resident[0x59c7])];
	resident[0x54be] = 0;
	resident[0x54c3] = 0xff;
	if (READ_LE_UINT16(resident + 0x42c) == 0xffff) {
		EventScriptLocation location;
		if (!locateEventScript(events, size, 0, location))
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + 0x42c, location.end);
		WRITE_LE_UINT16(resident + 0x55bc, location.start);
	}
	WRITE_LE_UINT16(resident + 0x42a, READ_LE_UINT16(resident + 0x55bc));
	resident[0x430] = 0;
	resident[0x395] = 0;
	resident[0x9f84] = 0xff;
	uint offset = 0;
	for (;;) {
		if (offset > size || size - offset < 3)
			return kScriptStepInvalid;
		const byte eventTile = events[offset++];
		const byte selector = events[offset++];
		const byte directions = events[offset++];
		if (eventTile == tile.entryTile) {
			++tile.matchingTiles;
			if (mask & directions) {
				const ScriptStepResult result = runEventScript(state, events, size, selector, resident,
					residentSize, services, progress ? &progress->prompt : nullptr);
				if (result == kScriptStepWaiting && progress)
					progress->phase = TileEventState::kMapPrompt;
				if (result != kScriptStepEnd && result != kScriptStepStopped)
					return result;
				break;
			}
		}
		if (!(eventTile | selector | directions))
			break;
	}
	return finishTileScript(state, resident, residentSize, services, tile, progress != nullptr);
}

static ScriptStepResult runEventOpcodes(CharacterScriptState &state, const byte *script, uint size,
		uint cursor, byte *resident, uint residentSize, EventScriptServices &services, ScriptPrompt *pending) {
	uint16 liveSlots[8];
	struct PartySlotsRestore {
		CharacterScriptState &state;
		const uint16 *slots;
		~PartySlotsRestore() { state.partySlots = slots; }
	} restore{state, state.partySlots};
	const bool residentParty = state.roster == resident + 0x7e20 && state.partySlots &&
		state.partySlotCount <= ARRAYSIZE(liveSlots);
	if (residentParty)
		state.partySlots = liveSlots;
	for (;;) {
		if (residentParty) {
			for (uint i = 0; i < state.partySlotCount; ++i)
				liveSlots[i] = READ_LE_UINT16(resident + 0x416 + i * 2);
		}
		state.partyCount = READ_LE_UINT16(resident + 0x426);
		state.partyMemberSelector = resident[0x54be];
		const byte opcode = script[cursor];
		switch (opcode) {
		case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: case 0x08: case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d: case 0x0e: case 0x0f: case 0x10: case 0x11: case 0x12: case 0x13: case 0x14: case 0x15: case 0x16: case 0x17: case 0x18: case 0x19: case 0x1a:
		case 0x1b: case 0x1c: case 0x1d: case 0x1e: case 0x1f: case 0x20: case 0x21: case 0x22: case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x28: case 0x29: case 0x2a:
		case 0x2b: case 0x2c: case 0x2d: case 0x2e: case 0x2f: case 0x30: case 0x31: case 0x32:
			break;
		default:
			if (opcode && opcode <= 0x32)
				return kScriptStepUnsupported;
			break;
		}
		if (opcode == 0x15 || opcode == 0x18 || opcode == 0x2d ||
				(opcode == 0x28 && (int16)state.partyCount > 0) ||
				(opcode == 0x2e && (int16)state.partyCount > 0)) {
			if (residentSize <= 0x9ff3 || state.roster != resident + 0x7e20 ||
					!state.partySlots || state.partySlotCount < (byte)state.partyCount)
				return kScriptStepUnsupported;
			for (uint i = 0; i < (byte)state.partyCount; ++i) {
				if (state.partySlots[i] != READ_LE_UINT16(resident + 0x416 + i * 2))
					return kScriptStepUnsupported;
			}
		}
		const ScriptStepResult result = executeEventScriptStep(state, script, size, cursor,
			resident, residentSize, &services, pending);
		WRITE_LE_UINT16(resident + 0x42a, cursor);
		resident[0x42f] = state.condition;
		if ((opcode == 0x15 || opcode == 0x18) && result != kScriptStepInvalid) {
			resident[0x54bc] = state.fieldSelector;
			resident[0x54bd] = state.writeMask;
			resident[0x54be] = state.partyMemberSelector;
			resident[0x54bf] = state.compareMask;
			resident[0x54c2] = state.selectedMember;
		}
		if (result == kScriptStepStopped) {
			if (opcode != 0x14)
				resident[0x395] = 1;
			return result;
		}
		if (result == kScriptStepEnd) {
			if (!services.redrawScriptRegions(resident, residentSize))
				return kScriptStepInvalid;
			return result;
		}
		if (result != kScriptStepContinue)
			return result;
	}
}

ScriptStepResult runEventScript(CharacterScriptState &state, const byte *script, uint size,
		byte skipCount, byte *resident, uint residentSize, EventScriptServices &services,
		ScriptPrompt *pending) {
	if (!script || !resident || residentSize <= 0x9f84)
		return kScriptStepInvalid;
	resident[0x395] = 0;
	uint cursor = READ_LE_UINT16(resident + 0x42a);
	uint16 remaining = (int8)skipCount;
	while (remaining--) {
		while (cursor < size && script[cursor] != 0xff)
			++cursor;
		if (cursor >= size)
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + 0x42a, ++cursor);
	}
	if ((int16)cursor >= (int16)READ_LE_UINT16(resident + 0x42c))
		return kScriptStepEnd;
	if (cursor >= size)
		return kScriptStepInvalid;
	services.setDisplayPageZero();
	if (script[cursor] != 0x22 && resident[0x3ca] != resident[0x5995])
		return kScriptStepEnd;
	state.condition = resident[0x42f];
	return runEventOpcodes(state, script, size, cursor, resident, residentSize, services, pending);
}

static ScriptStepResult continueTileScript(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	const byte *script;
	uint size;
	if (!services.eventBlocks().getPlayEventBlock(script, size))
		return kScriptStepUnsupported;
	const uint cursor = READ_LE_UINT16(resident + 0x42a);
	if (!script || cursor >= size)
		return kScriptStepInvalid;
	state.condition = resident[0x42f];
	if (script[cursor] == 0xff) {
		if (!services.redrawScriptRegions(resident, residentSize))
			return kScriptStepInvalid;
	} else {
		const ScriptStepResult result = runEventOpcodes(state, script, size, cursor, resident, residentSize,
			services, &progress.prompt);
		if (result != kScriptStepEnd && result != kScriptStepStopped)
			return result;
	}
	return finishTileScript(state, resident, residentSize, services, progress, true);
}

ScriptStepResult resumeTilePrompt(TileEventState &progress, uint16 key, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	if (!resident || residentSize < 0x10000 || progress.phase == TileEventState::kStart)
		return kScriptStepInvalid;
	const ScriptStepResult answer = acceptPromptKey(progress.prompt, key, state, resident, residentSize, services);
	if (answer == kScriptStepStopped) {
		state.condition = resident[0x42f];
		return finishTileScript(state, resident, residentSize, services, progress, true);
	}
	if (answer != kScriptStepContinue)
		return answer;
	return continueTileScript(progress, state, resident, residentSize, services);
}

ScriptStepResult submitTileText(TileEventState &progress, uint length, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	if (!resident || residentSize < 0x10000 || progress.phase == TileEventState::kStart ||
			progress.prompt.kind != ScriptPrompt::kText)
		return kScriptStepInvalid;
	const ScriptStepResult answer = finishScriptText(resident, length);
	if (answer != kScriptStepContinue)
		return answer;
	return continueTileScript(progress, state, resident, residentSize, services);
}

ScriptStepResult finishTileDelay(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	if (!resident || residentSize < 0x10000 || progress.phase == TileEventState::kStart ||
			progress.prompt.kind != ScriptPrompt::kDelay || progress.prompt.delay.action() != ScriptDelay::kDone)
		return kScriptStepInvalid;
	return continueTileScript(progress, state, resident, residentSize, services);
}

ScriptStepResult finishTileSound(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	if (!resident || residentSize < 0x10000 || progress.phase == TileEventState::kStart ||
			progress.prompt.kind != ScriptPrompt::kSound)
		return kScriptStepInvalid;
	return continueTileScript(progress, state, resident, residentSize, services);
}

ScriptStepResult finishTileEncounter(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	if (!resident || residentSize < 0x10000 || progress.phase == TileEventState::kStart ||
			progress.prompt.kind != ScriptPrompt::kEncounter)
		return kScriptStepInvalid;
	if (progress.phase == TileEventState::kTileEncounter) {
		finishUnmatchedTile(progress, resident);
		return kScriptStepContinue;
	}
	if (!applyEncounterResult(resident, residentSize))
		return kScriptStepInvalid;
	state.condition = resident[0x42f];
	return finishTileScript(state, resident, residentSize, services, progress, true);
}

ScriptStepResult finishTownVisit(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	if (!resident || residentSize < 0x10000 || progress.phase == TileEventState::kStart ||
			progress.prompt.kind != ScriptPrompt::kOverlay)
		return kScriptStepInvalid;
	resident[0x395] = 1;
	state.condition = resident[0x42f];
	return finishTileScript(state, resident, residentSize, services, progress, true);
}

} // namespace Maps
} // namespace MM2
} // namespace MM
