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
#include "common/util.h"
#include "mm/mm2/data/characters.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/game/damage.h"
#include "mm/mm2/maps/event_script.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Maps {

enum EventOpcode {
	kEventInlineMessage = 0x01,
	kEventStatusMessage = 0x02,
	kEventMainWindowMessage = 0x03,
	kEventCenteredMessage = 0x04,
	kEventMessageBox = 0x05,
	kEventFramedMessage = 0x06,
	kEventWaitForKey = 0x07,
	kEventWaitForAnimatedKey = 0x08,
	kEventAskYesNo = 0x09,
	kEventAskAnimatedYesNo = 0x0a,
	kEventShowTerrainImage = 0x0b,
	kEventTeleportParty = 0x0c,
	kEventPlaySound = 0x0d,
	kEventRunService = 0x0e,
	kEventStopAndRedraw = 0x0f,
	kEventSkipIfSet = 0x10,
	kEventSkipIfClear = 0x11,
	kEventStartFixedEncounter = 0x12,
	kEventStartEncounter = 0x13,
	kEventClearTileEvent = 0x14,
	kEventReadPartyFieldMask = 0x15,
	kEventFindPartyItem = 0x16,
	kEventReadWorldField = 0x17,
	kEventWritePartyFieldMask = 0x18,
	kEventGivePartyItem = 0x19,
	kEventWriteWorldField = 0x1a,
	kEventRequireMinimum = 0x1b,
	kEventRollRandom = 0x1c,
	kEventWaitTicks = 0x1d,
	kEventWaitForKeyOrDelay = 0x1e,
	kEventAddPartyField = 0x1f,
	kEventSubtractPartyField = 0x20,
	kEventSetTile = 0x21,
	kEventCheckCenturyRange = 0x22,
	kEventCheckDayRange = 0x23,
	kEventDeductGold = 0x24,
	kEventDeductGems = 0x25,
	kEventChooseMember = 0x26,
	kEventChooseMemberWithAnimation = 0x27,
	kEventRemoveBackpackItem = 0x28,
	kEventStop = 0x29,
	kEventSetTreasure = 0x2a,
	kEventSkipIfEncounterWon = 0x2b,
	kEventAdvanceYear = 0x2c,
	kEventCheckPartyTraits = 0x2d,
	kEventGrantSpellBits = 0x2e,
	kEventReadText = 0x2f,
	kEventCompareText = 0x30,
	kEventDamageParty = 0x31,
	kEventCountSkill = 0x32,
	kEventEnd = 0xff
};

struct LibraryEventRange {
	byte first, last, map;
};

static const LibraryEventRange kLibraryEventRanges[] = {
	{0x09, 0x10, 0x3c}, {0x11, 0x37, 0x3d}, {0x38, 0x4b, 0x3e},
	{0x4c, 0x54, 0x3f}, {0x56, 0x5b, 0x40}, {0x5c, 0x5e, 0x41},
	{0x65, 0x69, 0x42}, {0x6a, 0x7c, 0x43}, {0x97, 0x98, 0x44},
	{0xe3, 0xf3, 0x45}, {0xf4, 0xfb, 0x46}
};

static const byte kEventCommandLengths[] = {
	0, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 3, 3, 2, 2, 1,
	2, 2, 13, 11, 1, 4, 3, 3, 5, 5, 3, 2, 2, 2, 2, 7,
	7, 4, 3, 3, 3, 2, 1, 1, 3, 1, 15, 2, 2, 3, 3, 1,
	11, 4, 2
};

static const uint kMessageCapacity = 0x6052 - Data::kScriptMessage;

static byte messageCharacter(byte encoded) {
	const byte code = encoded == kEventEnd ? 0 : encoded & 0x7f;
	return code == '@' ? '\n' : code;
}

static bool findMessage(const byte *data, uint size, byte index, uint &offset) {
	uint16 records = (int8)index;
	while (records--) {
		while (offset < size && data[offset] != kEventEnd)
			++offset;
		if (offset >= size)
			return false;
		++offset;
	}
	return true;
}

bool locationMessage(const byte *events, uint size, const byte *resident, Common::String &message) {
	message.clear();
	if (resident[Data::kPlayViewDark] || resident[Data::kCurrentCellFlags] < 0x80)
		return false;
	const byte tile = (byte)(resident[Data::kPlayY] * 16 + resident[Data::kPlayX]);
	const byte shift = resident[Data::kFacingWallShift];
	if (shift >= 8)
		return false;
	const byte mask = resident[Data::kTileEventFacingMasks + shift];
	for (uint offset = 0; offset + 3 <= size; offset += 3) {
		const byte cell = events[offset], selector = events[offset + 1], directions = events[offset + 2];
		if (!(cell | selector | directions))
			break;
		if (cell != tile || !(directions & mask))
			continue;

		EventScriptLocation location;
		if (!locateEventScript(events, size, selector, location) || !location.hasOpcode ||
				location.cursor + 2 >= location.end || events[location.cursor] != kEventCenteredMessage ||
				events[location.cursor + 2] != kEventEnd)
			return false;

		uint pointer = location.end;
		if (!findMessage(events, size, events[location.cursor + 1], pointer))
			return false;
		while (pointer < size && message.size() < kMessageCapacity) {
			const byte c = messageCharacter(events[pointer++]);
			if (!c)
				return true;
			message += (char)c;
		}
		break;
	}
	return false;
}

uint16 getEventStateOffset(byte index, byte &dirtyFlags) {
	if (index < 0x18)
		return Data::kHirelingAvailability + index;
	switch (index) {
	case 0x23:
		return Data::kLevitation;
	case 0x2b:
		return Data::kEagleEye;
	case 0x2c:
		return Data::kWizardEye;
	case 0x32:
		return Data::kYearBoundaryReset;
	case 0x33:
		return 0x3f1;
	case 0x84:
		return Data::kCalendarIndex;
	default:
		break;
	}
	if (index >= 0x27 && index <= 0x2a)
		return Data::kWaterTransmutation + (index - 0x27);
	if (index >= 0x3b && index <= 0x3e)
		return 0x3b7 + index;
	if (index >= 0x80 && index <= 0x83)
		return Data::kScriptWorldVariables + (index - 0x80);
	dirtyFlags |= 1;
	return 0;
}

static byte *getPartyRecord(CharacterScriptState &state, uint index) {
	if (!state.roster || !state.partySlots || index >= state.partySlotCount)
		return nullptr;
	const uint slot = state.partySlots[index];
	if (slot >= 48 || (slot + 1) * Data::kCharacterRecordSize > state.rosterSize)
		return nullptr;
	return state.roster + slot * Data::kCharacterRecordSize;
}

static bool resolveLibraryEvent(byte command, byte &mapId, byte &selector) {
	for (const LibraryEventRange &range : kLibraryEventRanges) {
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
	if (!resident || residentSize <= Data::kScriptFieldAddress + 1 || state.roster != resident + Data::kRoster || !state.partySlots)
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
		if (slot >= 48 || (slot + 1) * Data::kCharacterRecordSize > state.rosterSize ||
				state.partySlots[i] != READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2) ||
				!getCharacterScriptField(selector, field, slot) || (field.isScratch && writeWidth > 1))
			return kScriptStepUnsupported;
		const uint address = field.isScratch ? (uint)Data::kScriptFieldByte : Data::kRoster + slot * Data::kCharacterRecordSize + field.offset;
		if (address + writeWidth > residentSize)
			return kScriptStepUnsupported;
	}
	uint32 operand = (rawMember & 0x80) ? previousCondition : 0;
	if (!operand)
		operand = READ_LE_UINT24(script + cursor + 3);
	cursor += 6;
	state.condition = 1;
	state.selectedMember = member;
	state.fieldSelector = selector;
	resident[Data::kScriptMemberIndex] = member;
	resident[Data::kScriptFieldSelector] = selector;
	for (uint i = first; i < end; ++i) {
		CharacterScriptField field;
		if (!decodeCharacterField(resident, residentSize, state.partySlots[i], selector, field))
			return kScriptStepInvalid;
		const uint16 address = READ_LE_UINT16(resident + Data::kScriptFieldAddress);
		const uint32 current = field.width == 1 ? resident[Data::kScriptFieldByte] :
			field.width == 2 ? READ_LE_UINT16(resident + Data::kScriptFieldWord) : READ_LE_UINT32(resident + Data::kScriptFieldDword);
		const uint32 argument = field.width == 1 ? (byte)operand : field.width == 2 ? (uint16)operand : operand;
		uint32 value;
		if (subtract) {
			if (argument > current) {
				state.condition = 0;
				value = 0;
			} else {
				value = current - argument;
			}
		} else if (field.offset == Data::kGems && field.width == 2 && writeWidth) {
			value = MIN<uint32>(current + operand, 0xffff);
			writeWidth = field.width;
		} else if (field.width == 1) {
			value = MIN<uint32>(current + argument, 0xff);
		} else if (field.width == 2) {
			value = current + argument;
			if (value > 0xffff)
				value = 0x10000;
		} else {
			const uint64 sum = (uint64)current + argument;
			value = sum > 0xffffffffULL ? 0xffffffffU : (uint32)sum;
		}
		if (state.condition && writeWidth) {
			for (uint j = 0; j < writeWidth; ++j)
				resident[address + j] = (byte)(value >> (j * 8));
			WRITE_LE_UINT16(resident + Data::kScriptFieldAddress, address + writeWidth);
		}
	}
	return kScriptStepContinue;
}

bool skipEventScriptCommands(const byte *script, uint size, uint &cursor, byte count) {
	if (!script || cursor > size)
		return false;
	while (count--) {
		if (cursor >= size || script[cursor] >= sizeof(kEventCommandLengths))
			return false;
		const uint length = kEventCommandLengths[script[cursor]];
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
			resident[Data::kPlayExitState] = 1;
			return services.redrawScriptRegions(resident, residentSize) ? kScriptStepStopped : kScriptStepInvalid;
		}
		const int16 selected = (int16)(key - '0');
		if (selected < 1 || selected > Data::partyMemberCount(resident))
			return kScriptStepWaiting;
		const uint index = selected - 1;
		if (index >= 8 || index >= state.partySlotCount || !state.partySlots || state.roster != resident + Data::kRoster)
			return kScriptStepUnsupported;
		const uint slot = READ_LE_UINT16(resident + Data::kPartyRosterIndices + index * 2);
		if (slot >= 48 || (slot + 1) * Data::kCharacterRecordSize > state.rosterSize)
			return kScriptStepUnsupported;
		if (state.roster[slot * Data::kCharacterRecordSize + Data::kCondition] > Data::kTerminalCondition)
			return kScriptStepWaiting;
		resident[Data::kActionResult] = resident[Data::kSelectedScriptMember] = resident[Data::kScriptMemberIndex] = (byte)selected;
		state.partyMemberSelector = state.selectedMember = (byte)selected;
		break;
	}
	case ScriptPrompt::kYesNo: {
		const uint16 classOffset = (uint16)(Data::kCharacterClassification + key);
		if (classOffset >= residentSize)
			return kScriptStepInvalid;
		if (resident[classOffset] & 2)
			key -= 0x20;
		if (key != 'Y' && key != 'N')
			return kScriptStepWaiting;
		if (key == 'Y')
			++resident[Data::kActionResult];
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
		resident[Data::kScriptInput + i] = ' ';
	resident[Data::kScriptInput + 10] = 0;
	return kScriptStepContinue;
}

static bool applyEncounterResult(byte *resident, uint residentSize) {
	resident[Data::kPlayExitState] = 1;
	bool active;
	if (!Data::hasActivePartyMember(resident, residentSize, active))
		return false;
	if (active && (resident[Data::kEncounterSucceeded] || READ_LE_UINT16(resident + 0x6050)))
		resident[Data::kCheckTileEvent] = 1;
	return true;
}

ScriptStepResult executeEventScriptStep(CharacterScriptState &state, const byte *script,
		uint size, uint &cursor, byte *resident, uint residentSize, EventScriptServices *services,
		ScriptPrompt *pending) {
	if (!script || cursor >= size)
		return kScriptStepInvalid;
	const uint opcodeOffset = cursor;
	const byte opcode = script[cursor++];
	if (!opcode || opcode > kEventCountSkill)
		return kScriptStepStopped;
	switch (opcode) {
	case kEventInlineMessage:
	case kEventStatusMessage:
	case kEventMainWindowMessage:
	case kEventCenteredMessage:
	case kEventMessageBox:
	case kEventFramedMessage: {
		if (!resident || residentSize <= 0x6052 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		uint pointer = READ_LE_UINT16(resident + Data::kEventBlockEnd);
		if (!findMessage(script, size, script[cursor], pointer))
			return kScriptStepInvalid;
		const uint start = pointer;
		uint length = 0;
		for (;;) {
			if (pointer >= size || pointer > 0xfffe)
				return kScriptStepInvalid;
			const byte encoded = script[pointer++];
			if (++length > kMessageCapacity || Data::kScriptMessage + length > residentSize) {
				cursor = opcodeOffset;
				return kScriptStepUnsupported;
			}
			if (encoded == 0xff || !(encoded & 0x7f))
				break;
		}
		if (opcode == kEventMessageBox && !resident[Data::kPlayViewDark] && length > 256) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (opcode == kEventFramedMessage && length == 1) {
			uint suffix = 0x54d1;
			while (suffix < 0x6052 && suffix < residentSize && resident[suffix])
				++suffix;
			if (suffix >= 0x6052 || suffix >= residentSize) {
				cursor = opcodeOffset;
				return kScriptStepUnsupported;
			}
		}
		if (opcode == kEventInlineMessage)
			resident[Data::kDirtyRegions] |= Data::kRedrawStatus;
		else if (opcode == kEventStatusMessage)
			resident[Data::kDirtyRegions] |= Data::kRedrawParty;
		else if (opcode == kEventMainWindowMessage) {
			resident[Data::kDirtyRegions] |= (Data::kRedrawStatus | Data::kRedrawParty);
			WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
			services->drawServiceJunctions();
			services->clearScreenRegion(2);
		}
		++cursor;
		for (uint i = 0; i < length; ++i)
			resident[Data::kScriptMessage + i] = messageCharacter(script[start + i]);
		WRITE_LE_UINT16(resident + 0x54c0, pointer);
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		if (opcode == kEventFramedMessage) {
			uint position = Data::kScriptMessage;
			do {
				if (resident[position] == '-')
					resident[position] = '{';
				++position;
			} while (resident[position]);
		}
		const char *message = (const char *)(resident + Data::kScriptMessage);
		if (opcode == kEventInlineMessage)
			services->drawCenteredMessage(message);
		else if (opcode == kEventStatusMessage || opcode == kEventMainWindowMessage)
			services->drawMessageAtRow(opcode == kEventStatusMessage ? 0x13 : 0x11, message);
		else if (opcode == kEventCenteredMessage && !resident[Data::kPlayViewDark])
			services->drawOverlayMessage(message);
		else if (opcode == kEventMessageBox && !resident[Data::kPlayViewDark]) {
			byte position = 0, column = 0, lines = 0;
			while (resident[Data::kScriptMessage + position]) {
				++position;
				++column;
				if (resident[Data::kScriptMessage + position] == 10 || column == 20) {
					++lines;
					column = 0;
				}
			}
			services->drawMessageBox(message, lines);
		} else if (opcode == kEventFramedMessage && !resident[Data::kPlayViewDark]) {
			services->drawFramedMessage(message);
		}
		cursor = READ_LE_UINT16(resident + Data::kEventCursor);
		state.condition = resident[Data::kActionResult];
		break;
	}
	case kEventSkipIfSet:
	case kEventSkipIfClear: {
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte count = script[cursor++];
		if ((opcode == kEventSkipIfSet && state.condition) || (opcode == kEventSkipIfClear && !state.condition)) {
			if (!skipEventScriptCommands(script, size, cursor, count))
				return kScriptStepInvalid;
		}
		break;
	}
	case kEventWaitForKey:
	case kEventWaitForAnimatedKey:
	case kEventAskYesNo:
	case kEventAskAnimatedYesNo:
	case kEventChooseMember:
	case kEventChooseMemberWithAnimation: {
		const bool member = opcode == kEventChooseMember || opcode == kEventChooseMemberWithAnimation;
		if (!resident || residentSize <= (member ? Data::kDisplayedMonsterPicture : Data::kAnimationFrameCommand) || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		ScriptPrompt prompt;
		prompt.kind = member ? ScriptPrompt::kMember :
			(opcode == kEventAskYesNo || opcode == kEventAskAnimatedYesNo) ? ScriptPrompt::kYesNo : ScriptPrompt::kAnyKey;
		prompt.mode = (opcode == kEventWaitForAnimatedKey || opcode == kEventAskAnimatedYesNo || opcode == kEventChooseMemberWithAnimation) ? kPromptAnimationStep :
			resident[Data::kOutdoors] ? kPromptOutdoorPoll : kPromptIndoorAnimation;
		if (opcode == kEventWaitForAnimatedKey || opcode == kEventAskAnimatedYesNo)
			resident[Data::kAnimationFrameCommand] = Data::kLoopAnimation;
		if (prompt.kind == ScriptPrompt::kYesNo)
			resident[Data::kActionResult] = 0;
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		if (prompt.kind == ScriptPrompt::kAnyKey)
			services->drawPressSpacePrompt();
		if (pending) {
			*pending = prompt;
			state.condition = resident[Data::kActionResult];
			return kScriptStepWaiting;
		}
		auto *input = dynamic_cast<ScriptInputServices *>(services);
		if (!input)
			return kScriptStepUnsupported;
		for (;;) {
			uint16 key;
			if (!input->readPromptInput(prompt.mode, key)) {
				cursor = READ_LE_UINT16(resident + Data::kEventCursor);
				state.condition = resident[Data::kActionResult];
				return kScriptStepUnsupported;
			}
			const ScriptStepResult answer = acceptPromptKey(prompt, key, state, resident, residentSize, *services);
			if (answer != kScriptStepWaiting && answer != kScriptStepContinue) {
				cursor = READ_LE_UINT16(resident + Data::kEventCursor);
				state.condition = resident[Data::kActionResult];
				return answer;
			}
			if (answer == kScriptStepContinue)
				break;
		}
		cursor = READ_LE_UINT16(resident + Data::kEventCursor);
		state.condition = resident[Data::kActionResult];
		break;
	}
	case kEventShowTerrainImage: {
		if (!resident || residentSize <= Data::kDisplayedMonsterPicture || !services) {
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
		resident[Data::kDisplayedMonsterPicture] = image;
		if (!services->drawScriptTerrainImage(image, frame))
			return kScriptStepUnsupported;
		resident[Data::kDirtyRegions] |= Data::kRedrawMap;
		break;
	}
	case kEventTeleportParty: {
		if (!resident || residentSize <= Data::kDisplayedMonsterPicture || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 2)
			return kScriptStepInvalid;
		byte mapId = script[cursor++];
		byte coordinates = script[cursor++];
		ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
		uint16 randomValue;
		if (mapId & 0x40) {
			if (!rng.range(1, 20, randomValue))
				return kScriptStepInvalid;
			mapId = (byte)(randomValue + 5);
			if (mapId > 16)
				mapId += 16;
			mapId |= 0x80;
		}
		if (mapId & 0x80) {
			if (!rng.range(1, 0xff, randomValue))
				return kScriptStepInvalid;
			coordinates = (byte)randomValue;
		}
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		resident[Data::kPlayX] = coordinates & 0x0f;
		resident[Data::kPlayY] = coordinates >> 4;
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		if (!services->transitionPlayMap(mapId & 0x3f, resident[Data::kPlayX], resident[Data::kPlayY], resident, residentSize))
			return kScriptStepUnsupported;
		services->setDisplayPageZero();
		resident[Data::kPlayExitState] = 1;
		if (!services->redrawScriptRegions(resident, residentSize))
			return kScriptStepInvalid;
		resident[Data::kCheckTileEvent] = 1;
		cursor = READ_LE_UINT16(resident + Data::kEventCursor);
		state.condition = resident[Data::kActionResult];
		return kScriptStepStopped;
	}
	case kEventReadText: {
		if (!resident || residentSize <= Data::kScriptInput + 10 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		if (!services->writeScriptTextSpace())
			return kScriptStepUnsupported;
		if (pending) {
			pending->kind = ScriptPrompt::kText;
			state.condition = resident[Data::kActionResult];
			return kScriptStepWaiting;
		}
		auto *input = dynamic_cast<ScriptInputServices *>(services);
		if (!input)
			return kScriptStepUnsupported;
		for (;;) {
			uint length;
			if (!input->readScriptTextLine(resident + Data::kScriptInput, 10, length))
				return kScriptStepUnsupported;
			const ScriptStepResult answer = finishScriptText(resident, length);
			if (answer == kScriptStepContinue)
				break;
			if (answer != kScriptStepWaiting)
				return answer;
		}
		cursor = READ_LE_UINT16(resident + Data::kEventCursor);
		state.condition = resident[Data::kActionResult];
		break;
	}
	case kEventRunService: {
		if (!resident || residentSize <= Data::kLibraryEventSelector || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte command = script[cursor];
		if ((command >= kServiceInn && command <= kServiceArena) ||
				command == kServiceCircus || (command >= kServiceTeleport && command <= kServiceLastRack) ||
				(command >= kServiceHoardall && command <= kServiceWayback) ||
				command == kServiceJoke || command == kServiceControlRoom) {
			++cursor;
			resident[Data::kPlayExitState] = 1;
			WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
			if (pending) {
				pending->kind = ScriptPrompt::kOverlay;
				pending->overlay = static_cast<ScriptService>(command);
				state.condition = resident[Data::kActionResult];
				return kScriptStepWaiting;
			}
			if (!services->runScriptOverlay(command))
				return kScriptStepUnsupported;
			cursor = READ_LE_UINT16(resident + Data::kEventCursor);
			state.condition = resident[Data::kActionResult];
			return kScriptStepStopped;
		}
		byte mapId, selector;
		if (!resolveLibraryEvent(script[cursor], mapId, selector)) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		++cursor;
		resident[Data::kPlayExitState] = 1;
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		const byte previousMap = resident[Data::kCurrentMapId];
		resident[Data::kCurrentMapId] = mapId;
		const bool loaded = services->eventBlocks().loadPlayEventBlock(mapId, resident[Data::kOutdoors] != 0);
		resident[Data::kCurrentMapId] = previousMap;
		if (!loaded)
			return kScriptStepUnsupported;
		resident[Data::kLibraryEventSelector] = selector;
		state.condition = resident[Data::kActionResult];
		return kScriptStepStopped;
	}
	case kEventWaitTicks:
	case kEventWaitForKeyOrDelay: {
		if (!resident || residentSize <= Data::kActionResult || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte count = script[cursor++];
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		ScriptDelay delay(opcode == kEventWaitTicks, count);
		if (pending && delay.action() != ScriptDelay::kDone) {
			pending->kind = ScriptPrompt::kDelay;
			pending->delay = delay;
			state.condition = resident[Data::kActionResult];
			return kScriptStepWaiting;
		}
		auto *input = dynamic_cast<ScriptInputServices *>(services);
		while (delay.action() != ScriptDelay::kDone) {
			uint16 key = 0;
			if (!input)
				return kScriptStepUnsupported;
			if (delay.action() == ScriptDelay::kPoll) {
				if (!input->pollScriptKeyboard(key))
					return kScriptStepUnsupported;
			} else if (!input->waitScriptTimerTicks(delay.waitTicks())) {
				return kScriptStepUnsupported;
			}
			delay.advance(key != 0);
		}
		cursor = READ_LE_UINT16(resident + Data::kEventCursor);
		state.condition = resident[Data::kActionResult];
		break;
	}
	case kEventPlaySound: {
		if (!resident || residentSize <= Data::kActionResult || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte effect = script[cursor++];
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		if (pending && effect < 10 && resident[effect ? Data::kSoundEnabled : Data::kWalkBeepEnabled]) {
			pending->sound.start(effect, resident[Data::kSoundEnabled], resident[Data::kWalkBeepEnabled]);
			pending->kind = ScriptPrompt::kSound;
			state.condition = resident[Data::kActionResult];
			return kScriptStepWaiting;
		}
		if (!pending && effect < 10 && resident[effect ? Data::kSoundEnabled : Data::kWalkBeepEnabled]) {
			auto *input = dynamic_cast<ScriptInputServices *>(services);
			if (!input || !playSoundEffect(effect, resident[Data::kSoundEnabled], resident[Data::kWalkBeepEnabled], *input))
				return kScriptStepInvalid;
		}
		cursor = READ_LE_UINT16(resident + Data::kEventCursor);
		state.condition = resident[Data::kActionResult];
		break;
	}
	case kEventStopAndRedraw:
	case kEventClearTileEvent: {
		if (!resident || residentSize <= Data::kDisplayedMonsterPicture || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		resident[Data::kPlayExitState] = 1;
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		if (!services->redrawScriptRegions(resident, residentSize))
			return kScriptStepInvalid;
		if (opcode == kEventClearTileEvent) {
			const uint tileOffset = (uint)resident[Data::kPlayY] * 16 + resident[Data::kPlayX];
			if (Data::kMapTileFlags + tileOffset >= residentSize)
				return kScriptStepInvalid;
			resident[Data::kMapTileFlags + tileOffset] &= 0x7f;
			resident[Data::kCurrentCellFlags] &= 0x7f;
		}
		cursor = READ_LE_UINT16(resident + Data::kEventCursor);
		state.condition = resident[Data::kActionResult];
		return kScriptStepStopped;
	}
	case kEventStartFixedEncounter:
	case kEventStartEncounter: {
		if (!resident || residentSize < 0x10000 || !services) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		const uint length = opcode == kEventStartFixedEncounter ? 12 : 10;
		if (size - cursor < length)
			return kScriptStepInvalid;
		resident[Data::kEncounterMode] = opcode == kEventStartFixedEncounter ? Data::kFixedEncounter : 0;
		WRITE_LE_UINT16(resident + 0x6050, 0);
		for (uint i = 0; i < 10; ++i)
			resident[Data::kEncounterMonsterIds + i] = script[cursor++];
		resident[Data::kReserveMonsterId] = opcode == kEventStartFixedEncounter ? script[cursor++] : 0;
		resident[Data::kEncounterMonsterCount] = opcode == kEventStartFixedEncounter ? script[cursor++] : 0;
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		if (pending && services->yieldsEncounters()) {
			pending->kind = ScriptPrompt::kEncounter;
			return kScriptStepWaiting;
		}
		if (!services->startPlayEncounter())
			return kScriptStepUnsupported;
		if (!applyEncounterResult(resident, residentSize))
			return kScriptStepInvalid;
		cursor = READ_LE_UINT16(resident + Data::kEventCursor);
		state.condition = resident[Data::kActionResult];
		return kScriptStepStopped;
	}
	case kEventRemoveBackpackItem: {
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
				if (record[Data::kBackpackItems + slot] == item) {
					state.condition = 1;
					if (!Data::removeBackpackSlot(record, Data::kCharacterRecordSize, slot))
						return kScriptStepInvalid;
					break;
				}
			}
			if (state.condition)
				break;
		}
		break;
	}
	case kEventDeductGold:
	case kEventDeductGems: {
		if (size - cursor < 2)
			return kScriptStepInvalid;
		bool paid;
		const uint16 cost = READ_LE_UINT16(script + cursor);
		if (!(opcode == kEventDeductGold ? Data::deductPartyGold(resident, residentSize, cost, paid) :
				Data::deductPartyGems(resident, residentSize, cost, paid))) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		cursor += 2;
		state.condition = paid ? 1 : 0;
		break;
	}
	case kEventReadPartyFieldMask:
	case kEventWritePartyFieldMask:
		if (!processFieldMask(state, script, size, cursor, opcode == kEventWritePartyFieldMask, resident, residentSize))
			return kScriptStepInvalid;
		break;
	case kEventFindPartyItem: {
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
				if (record[Data::kBackpackItems + slot] == item || record[Data::kEquippedItemIds + slot] == item)
					++state.condition;
			}
			if (state.condition)
				break;
		}
		break;
	}
	case kEventReadWorldField:
	case kEventWriteWorldField: {
		if (!resident || residentSize <= Data::kDirtyRegions) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 2)
			return kScriptStepInvalid;
		const byte index = script[cursor++];
		const byte value = script[cursor++];
		const uint16 offset = getEventStateOffset(index, resident[Data::kDirtyRegions]);
		if (offset >= residentSize)
			return kScriptStepInvalid;
		if (opcode == kEventReadWorldField)
			state.condition = resident[offset];
		else
			resident[offset] = value;
		break;
	}
	case kEventGivePartyItem: {
		if (!resident || residentSize <= Data::kPendingItemCharges + 2) {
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
				if (!record[Data::kBackpackItems + slot]) {
					record[Data::kBackpackItems + slot] = item;
					record[Data::kBackpackCharges + slot] = charges;
					record[Data::kBackpackAttributes + slot] = attributes;
					++state.condition;
					break;
				}
			}
			if (state.condition)
				break;
		}
		if (!state.condition) {
			uint slot = 0;
			while (slot < 2 && resident[Data::kPendingItems + slot])
				++slot;
			resident[Data::kPendingItems + slot] = item;
			resident[Data::kPendingItemAttributes + slot] = attributes;
			resident[Data::kPendingItemCharges + slot] = charges;
			resident[Data::kPendingTreasure] = 0xff;
		}
		break;
	}
	case kEventRequireMinimum:
		if (cursor >= size)
			return kScriptStepInvalid;
		if (state.condition < script[cursor])
			state.condition = 0;
		++cursor;
		break;
	case kEventRollRandom: {
		if (!resident || residentSize <= 0x4a15) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte maximum = script[cursor++];
		ResidentRandom rng(READ_LE_UINT16(resident + Data::kRandomSeed));
		uint16 value;
		if (!rng.range(1, maximum, value))
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + Data::kRandomSeed, rng.seed());
		state.condition = value;
		break;
	}
	case kEventAddPartyField:
	case kEventSubtractPartyField: {
		const ScriptStepResult result = processFieldArithmetic(state, script, size, cursor,
			opcode == kEventSubtractPartyField, resident, residentSize);
		if (result != kScriptStepContinue) {
			if (result == kScriptStepUnsupported)
				cursor = opcodeOffset;
			return result;
		}
		break;
	}
	case kEventSetTile: {
		if (!resident || residentSize <= 0x5bd5) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 3)
			return kScriptStepInvalid;
		const byte tileIndex = script[cursor++];
		resident[Data::kMapWalls + tileIndex] = script[cursor++];
		resident[Data::kMapTileFlags + tileIndex] = script[cursor++];
		resident[Data::kDirtyRegions] |= Data::kRedrawMap;
		break;
	}
	case kEventCheckCenturyRange:
	case kEventCheckDayRange: {
		if (!resident || residentSize <= 0x3cb) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 2)
			return kScriptStepInvalid;
		byte value = resident[Data::kCalendarIndex];
		if (opcode == kEventCheckDayRange) {
			const uint16 offset = Data::kCalendarDays + (uint16)(READ_LE_UINT16(resident + Data::kCalendarIndex) * 2);
			if (offset >= residentSize)
				return kScriptStepInvalid;
			value = resident[offset];
		}
		const byte minimum = script[cursor++];
		const byte maximum = script[cursor++];
		if (opcode == kEventCheckDayRange && minimum == 0xb5)
			state.condition = value & 1;
		else if (opcode == kEventCheckDayRange && minimum == 0xb6)
			state.condition = (value & 1) == 0;
		else
			state.condition = minimum <= value && value <= maximum;
		break;
	}
	case kEventStop:
		return kScriptStepStopped;
	case kEventSetTreasure: {
		if (!resident || residentSize <= Data::kPendingGold + 3) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 14)
			return kScriptStepInvalid;
		const uint32 amount = READ_LE_UINT24(script + cursor);
		WRITE_LE_UINT32(resident + Data::kPendingGold, amount);
		resident[Data::kPendingGems] = script[cursor + 3];
		resident[Data::kPendingGems + 1] = script[cursor + 4];
		cursor += 5;
		for (uint i = 0; i < 3; ++i) {
			resident[Data::kPendingItems + i] = script[cursor++];
			resident[Data::kPendingItemCharges + i] = script[cursor++];
			resident[Data::kPendingItemAttributes + i] = script[cursor++];
		}
		resident[Data::kPendingTreasure] = 0xff;
		break;
	}
	case kEventSkipIfEncounterWon:
	case kEventAdvanceYear: {
		const uint requiredOffset = opcode == kEventSkipIfEncounterWon ? Data::kEncounterSucceeded : Data::kDirtyRegions;
		if (!resident || residentSize <= requiredOffset) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte argument = script[cursor++];
		if (opcode == kEventSkipIfEncounterWon) {
			if (resident[Data::kEncounterSucceeded] && !skipEventScriptCommands(script, size, cursor, argument))
				return kScriptStepInvalid;
		} else {
			WRITE_LE_UINT16(resident + Data::kCalendarYears + 9 * sizeof(uint16), (uint16)(READ_LE_UINT16(resident + Data::kCalendarYears + 9 * sizeof(uint16)) + argument));
			resident[Data::kDirtyRegions] |= Data::kRedrawStatus;
		}
		break;
	}
	case kEventCheckPartyTraits: {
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
		const uint offset = (spec & 0x80) ? Data::kRace : (spec & 0x40) ? Data::kSex : Data::kClass;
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
	case kEventGrantSpellBits: {
		if (size - cursor < 2)
			return kScriptStepInvalid;
		if ((int16)state.partyCount > 0 && (!resident || state.roster != resident + Data::kRoster)) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		const byte selector = script[cursor++];
		const byte flags = script[cursor++];
		const byte firstClass = selector & 0x80 ? Data::kCleric : Data::kSorcerer;
		const byte secondClass = selector & 0x80 ? Data::kPaladin : Data::kArcher;
		const byte offset = (byte)((selector & 0x7f) - 0x6e);
		for (uint i = 0; (int16)state.partyCount > 0 && i < state.partyCount; ++i) {
			byte *record = getPartyRecord(state, i);
			if (!record)
				return kScriptStepInvalid;
			if (record[Data::kClass] == firstClass || record[Data::kClass] == secondClass) {
				const uint address = Data::kRoster + state.partySlots[i] * Data::kCharacterRecordSize + Data::kKnownSpells + offset;
				if (address >= residentSize)
					return kScriptStepInvalid;
				resident[address] |= flags;
			}
		}
		break;
	}
	case kEventCompareText: {
		if (!resident || residentSize <= 0x54cd) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 10)
			return kScriptStepInvalid;
		bool matched = true;
		for (uint i = 0; i < 10; ++i) {
			int character = resident[Data::kScriptInput + i];
			if (resident[Data::kCharacterClassification + character] & 2)
				character -= 0x20;
			if (character != 0x11a - script[cursor + i])
				matched = false;
		}
		cursor += 10;
		state.condition = matched;
		break;
	}
	case kEventDamageParty: {
		if (!resident || residentSize < 0x10000 || state.roster != resident + Data::kRoster || !state.partySlots) {
			cursor = opcodeOffset;
			return kScriptStepUnsupported;
		}
		if (size - cursor < 3)
			return kScriptStepInvalid;
		byte member = script[cursor] & 0x7f;
		const uint16 damage = (script[cursor] & 0x80) ? state.condition : READ_LE_UINT16(script + cursor + 1);
		const byte partyCount = (byte)state.partyCount;
		byte remaining = 1;
		if (!member) {
			remaining = partyCount;
		} else if (--member == 8) {
			member = state.partyMemberSelector ? state.partyMemberSelector : state.condition;
			if (member)
				--member;
			// The Sandsobar ankle trap rolls 1..8 even for smaller parties.
			if (member >= partyCount)
				remaining = 0;
		} else if (member >= partyCount) {
			member = 0;
		}
		for (uint i = 0; i < remaining; ++i) {
			const byte index = (byte)(member + i);
			if (index >= state.partySlotCount || !getPartyRecord(state, index) ||
					state.partySlots[index] != READ_LE_UINT16(resident + Data::kPartyRosterIndices + (uint)index * 2)) {
				cursor = opcodeOffset;
				return kScriptStepUnsupported;
			}
		}
		resident[Data::kDirtyRegions] |= Data::kRedrawParty;
		cursor += 3;
		byte flags = 0;
		for (uint i = 0; i < remaining; ++i) {
			const uint16 record = (uint16)(Data::kRoster + state.partySlots[(byte)(member + i)] * Data::kCharacterRecordSize);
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
	case kEventCountSkill: {
		if (cursor >= size)
			return kScriptStepInvalid;
		const byte skill = script[cursor++];
		uint16 matches = 0;
		for (uint i = 0; i < state.partyCount && (int16)state.partyCount > 0; ++i) {
			const byte *record = getPartyRecord(state, i);
			if (!record)
				return kScriptStepInvalid;
			if (record[Data::kCondition] <= Data::kTerminalCondition) {
				matches += (record[Data::kSecondarySkillsPacked] & 0x0f) == skill;
				matches += (record[Data::kSecondarySkillsPacked] >> 4) == skill;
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
	return script[cursor] == kEventEnd ? kScriptStepEnd : kScriptStepContinue;
}

static void finishUnmatchedTile(TileEventState &tile, byte *resident) {
	const uint currentTile = (uint)resident[Data::kPlayY] * 16 + resident[Data::kPlayX];
	if (tile.entryTile == currentTile) {
		resident[Data::kCurrentCellFlags] &= 0x7f;
		resident[(uint16)(Data::kMapTileFlags + currentTile)] &= 0x7f;
	} else {
		resident[Data::kCheckTileEvent] = 1;
	}
	tile.phase = TileEventState::kStart;
}

static ScriptStepResult finishTileScript(CharacterScriptState &state, byte *resident, uint residentSize,
		EventScriptServices &services, TileEventState &tile, bool allowYield) {
	bool inLibrary = tile.phase == TileEventState::kLibraryPrompt;
	if (!inLibrary && resident[Data::kLibraryEventSelector] != 0xff) {
		const byte *library;
		uint size;
		if (!services.eventBlocks().getPlayEventBlock(library, size))
			return kScriptStepUnsupported;
		if (!library || size < 2)
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + Data::kEventBlockEnd, READ_LE_UINT16(library));
		WRITE_LE_UINT16(resident + Data::kEventCursor, 2);
		const ScriptStepResult result = runEventScript(state, library, size, resident[Data::kLibraryEventSelector],
			resident, residentSize, services, allowYield ? &tile.prompt : nullptr);
		if (result == kScriptStepWaiting)
			tile.phase = TileEventState::kLibraryPrompt;
		if (result != kScriptStepEnd && result != kScriptStepStopped)
			return result;
		inLibrary = true;
	}
	if (inLibrary) {
		if (!services.eventBlocks().loadPlayEventBlock(resident[Data::kCurrentMapId], resident[Data::kOutdoors] != 0))
			return kScriptStepUnsupported;
		const byte *mapEvents;
		uint mapSize;
		EventScriptLocation location;
		if (!services.eventBlocks().getPlayEventBlock(mapEvents, mapSize) ||
				!locateEventScript(mapEvents, mapSize, 0, location))
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + Data::kEventBlockEnd, location.end);
		WRITE_LE_UINT16(resident + 0x55bc, location.start);
	}
	tile.phase = TileEventState::kStart;
	if (!tile.matchingTiles) {
		for (uint i = 0; i < 11; ++i)
			resident[Data::kEncounterMonsterIds + i] = 0;
		resident[Data::kEncounterMonsterCount] = 0;
		resident[Data::kEncounterMode] = 0;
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
	tile.entryTile = (byte)(resident[Data::kPlayY] * 16 + resident[Data::kPlayX]);
	tile.matchingTiles = 0;
	const byte mask = resident[(uint16)(Data::kTileEventFacingMasks + resident[Data::kFacingWallShift])];
	resident[Data::kSelectedScriptMember] = 0;
	resident[Data::kLibraryEventSelector] = 0xff;
	if (READ_LE_UINT16(resident + Data::kEventBlockEnd) == 0xffff) {
		EventScriptLocation location;
		if (!locateEventScript(events, size, 0, location))
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + Data::kEventBlockEnd, location.end);
		WRITE_LE_UINT16(resident + 0x55bc, location.start);
	}
	WRITE_LE_UINT16(resident + Data::kEventCursor, READ_LE_UINT16(resident + 0x55bc));
	resident[Data::kDirtyRegions] = 0;
	resident[Data::kPlayExitState] = 0;
	resident[Data::kDisplayedMonsterPicture] = 0xff;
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
	const bool residentParty = state.roster == resident + Data::kRoster && state.partySlots &&
		state.partySlotCount <= ARRAYSIZE(liveSlots);
	if (residentParty)
		state.partySlots = liveSlots;
	for (;;) {
		if (residentParty) {
			for (uint i = 0; i < state.partySlotCount; ++i)
				liveSlots[i] = READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2);
		}
		state.partyCount = READ_LE_UINT16(resident + Data::kPartyCount);
		state.partyMemberSelector = resident[Data::kSelectedScriptMember];
		const byte opcode = script[cursor];
		if (opcode == kEventReadPartyFieldMask || opcode == kEventWritePartyFieldMask || opcode == kEventCheckPartyTraits ||
				(opcode == kEventRemoveBackpackItem && (int16)state.partyCount > 0) ||
				(opcode == kEventGrantSpellBits && (int16)state.partyCount > 0)) {
			if (residentSize <= Data::kScriptFieldAddress + 1 || state.roster != resident + Data::kRoster ||
					!state.partySlots || state.partySlotCount < (byte)state.partyCount)
				return kScriptStepUnsupported;
			for (uint i = 0; i < (byte)state.partyCount; ++i) {
				if (state.partySlots[i] != READ_LE_UINT16(resident + Data::kPartyRosterIndices + i * 2))
					return kScriptStepUnsupported;
			}
		}
		const ScriptStepResult result = executeEventScriptStep(state, script, size, cursor,
			resident, residentSize, &services, pending);
		WRITE_LE_UINT16(resident + Data::kEventCursor, cursor);
		resident[Data::kActionResult] = state.condition;
		if ((opcode == kEventReadPartyFieldMask || opcode == kEventWritePartyFieldMask) && result != kScriptStepInvalid) {
			resident[Data::kScriptFieldSelector] = state.fieldSelector;
			resident[Data::kScriptWriteMask] = state.writeMask;
			resident[Data::kSelectedScriptMember] = state.partyMemberSelector;
			resident[Data::kScriptCompareMask] = state.compareMask;
			resident[Data::kScriptMemberIndex] = state.selectedMember;
		}
		if (result == kScriptStepStopped) {
			if (opcode != 0x14)
				resident[Data::kPlayExitState] = 1;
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
	if (!script || !resident || residentSize <= Data::kDisplayedMonsterPicture)
		return kScriptStepInvalid;
	resident[Data::kPlayExitState] = 0;
	uint cursor = READ_LE_UINT16(resident + Data::kEventCursor);
	uint16 remaining = (int8)skipCount;
	while (remaining--) {
		while (cursor < size && script[cursor] != kEventEnd)
			++cursor;
		if (cursor >= size)
			return kScriptStepInvalid;
		WRITE_LE_UINT16(resident + Data::kEventCursor, ++cursor);
	}
	if ((int16)cursor >= READ_LE_INT16(resident + Data::kEventBlockEnd))
		return kScriptStepEnd;
	if (cursor >= size)
		return kScriptStepInvalid;
	services.setDisplayPageZero();
	if (script[cursor] != kEventCheckCenturyRange && resident[Data::kCalendarIndex] != resident[Data::kMapCentury])
		return kScriptStepEnd;
	state.condition = resident[Data::kActionResult];
	return runEventOpcodes(state, script, size, cursor, resident, residentSize, services, pending);
}

static ScriptStepResult continueTileScript(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	const byte *script;
	uint size;
	if (!services.eventBlocks().getPlayEventBlock(script, size))
		return kScriptStepUnsupported;
	const uint cursor = READ_LE_UINT16(resident + Data::kEventCursor);
	if (!script || cursor >= size)
		return kScriptStepInvalid;
	state.condition = resident[Data::kActionResult];
	if (script[cursor] == kEventEnd) {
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
		state.condition = resident[Data::kActionResult];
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
	state.condition = resident[Data::kActionResult];
	return finishTileScript(state, resident, residentSize, services, progress, true);
}

ScriptStepResult finishTownVisit(TileEventState &progress, CharacterScriptState &state,
		byte *resident, uint residentSize, EventScriptServices &services) {
	if (!resident || residentSize < 0x10000 || progress.phase == TileEventState::kStart ||
			progress.prompt.kind != ScriptPrompt::kOverlay)
		return kScriptStepInvalid;
	resident[Data::kPlayExitState] = 1;
	state.condition = resident[Data::kActionResult];
	return finishTileScript(state, resident, residentSize, services, progress, true);
}

} // namespace Maps
} // namespace MM2
} // namespace MM
