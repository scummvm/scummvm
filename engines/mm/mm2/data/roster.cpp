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


#include "common/algorithm.h"
#include "common/util.h"
#include "common/endian.h"
#include "common/savefile.h"
#include "common/system.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/resources.h"

namespace MM {
namespace MM2 {

static const uint kResidentRecords = 0x7e20;
static const uint kResidentParty = 0x416;
static const uint kResidentPartyCount = 0x426;
static const uint kMaxParty = 8;
static const uint kSavedPartySlotsOffset = 40;
static const uint kSavedPartyCountOffset = 56;

static void writeWord(Common::Array<byte> &data, uint offset, uint16 value) {
	if (offset + 1 < data.size())
		WRITE_LE_UINT16(&data[offset], value);
}

const byte *Roster::record(uint slot) const {
	return slot < _data.size() / kRecordSize ? &_data[recordOffset(slot)] : nullptr;
}

bool Roster::isOccupied(uint slot) const {
	const byte *character = record(slot);
	return character && character[0x0b] != 0;
}

int Roster::findFreeSlot() const {
	for (uint slot = 0; slot < kSlotCount; ++slot) {
		if (!isOccupied(slot))
			return slot;
	}
	return -1;
}

Common::String Roster::name(uint slot) const {
	Common::String result = nameField(slot);
	result.trim();
	return result;
}

Common::String Roster::nameField(uint slot) const {
	return recordName(record(slot));
}

Common::String Roster::recordName(const byte *character) {
	Common::String result;
	if (character) {
		for (uint i = 0; i < 10; ++i)
			result += character[i] ? char(character[i]) : ' ';
	}
	return result;
}

byte Roster::location(uint slot) const {
	const byte *character = record(slot);
	return character ? character[0x0b] & 0x7f : 0;
}

bool Roster::isAtInn(uint slot, byte location) const {
	const byte *character = record(slot);
	return character && character[0x0b] == location;
}

bool Roster::renameCharacter(uint slot, const Common::String &name) {
	if (slot >= kSlotCount || !record(slot) || name.empty())
		return false;
	byte *character = &_data[recordOffset(slot)];
	for (uint i = 0; i < 10; ++i)
		character[i] = i < name.size() ? name[i] : ' ';
	character[10] = 0;
	return true;
}

bool Roster::deleteCharacter(uint slot) {
	if (slot >= kSlotCount || !record(slot))
		return false;
	_data[recordOffset(slot) + 0x0b] = 0;
	resetParty();
	return true;
}

bool Roster::hasMember(uint slot) const {
	return Common::find(_partySlots.begin(), _partySlots.end(), slot) != _partySlots.end();
}

uint Roster::countMembers(uint first, uint last) const {
	uint count = 0;
	for (uint slot : _partySlots)
		if (slot >= first && slot <= last)
			++count;
	return count;
}

bool Roster::addMember(uint slot) {
	if (!record(slot) || hasMember(slot) || _partySlots.size() >= kMaxParty ||
			(slot < kSlotCount && countMembers(0, kSlotCount - 1) >= 6))
		return false;
	_partySlots.push_back(slot);
	return true;
}

void Roster::removeMember(uint slot) {
	for (uint i = 0; i < _partySlots.size(); ++i) {
		if (_partySlots[i] == slot) {
			_partySlots.remove_at(i);
			return;
		}
	}
}

bool Roster::readParty(const Common::Array<byte> &resident) {
	if (resident.size() < kResidentPartyCount + 2)
		return false;
	const uint count = READ_LE_UINT16(&resident[kResidentPartyCount]);
	if (count > kMaxParty)
		return false;
	_partySlots.clear();
	for (uint i = 0; i < count; ++i)
		_partySlots.push_back(READ_LE_UINT16(&resident[kResidentParty + 2 * i]));
	return true;
}

bool Roster::transferPersistentState(byte *resident, uint residentSize, byte *stream,
		uint streamSize, bool load) {
	struct Block { uint16 offset, size; };
	static const Block blocks[] = {
		{0x3a2, 20}, {0x3b6, 20}, {0x416, 16}, {0x426, 2},
		{0x3ca, 2}, {0x3cc, 2}, {0x40e, 2}, {0x410, 2}, {0x412, 2},
		{0x968c, 1920}, {0x3ec, 10}, {0x3f6, 24}, {0x3dc, 4},
		{0x3ce, 1}, {0x3d0, 12}, {0x3e0, 11}, {0x414, 2}
	};
	if (!resident || !stream || streamSize < 0x804 || residentSize < 0x9e0c)
		return false;
	uint streamOffset = 0;
	for (const Block &block : blocks) {
		if (load)
			Common::copy(stream + streamOffset, stream + streamOffset + block.size, resident + block.offset);
		else
			Common::copy(resident + block.offset, resident + block.offset + block.size, stream + streamOffset);
		streamOffset += block.size;
	}
	return true;
}

bool Roster::readResident(Common::Array<byte> &resident, bool newSession) {
	if (resident.size() < 0x9e0c || !readParty(resident))
		return false;
	_persistentState.resize(kPersistentStateBytes);
	if (newSession)
		_persistentState.back() = 0;
	if (!transferPersistentState(resident.data(), resident.size(),
			_persistentState.data(), _persistentState.size(), false))
		return false;
	_data.resize(kRosterBytes);
	Common::copy(resident.begin() + kResidentRecords, resident.begin() + kResidentRecords + kRosterBytes, _data.begin());
	return true;
}

bool Roster::writeState(Common::Array<byte> &resident) {
	return transferPersistentState(resident.data(), resident.size(),
			_persistentState.data(), _persistentState.size(), true);
}

bool Roster::writeRecords(Common::Array<byte> &resident) const {
	if (_data.size() != kRosterBytes || resident.size() < kResidentRecords + kRosterBytes)
		return false;
	Common::copy(_data.begin(), _data.end(), &resident[kResidentRecords]);
	return true;
}

bool Roster::writeParty(Common::Array<byte> &resident) const {
	if (resident.size() < kResidentPartyCount + 2 || _partySlots.size() > kMaxParty)
		return false;
	for (uint i = 0; i < kMaxParty; ++i)
		WRITE_LE_UINT16(&resident[kResidentParty + 2 * i], i < _partySlots.size() ? _partySlots[i] : 0xffff);
	WRITE_LE_UINT16(&resident[kResidentPartyCount], _partySlots.size());
	return true;
}

void Roster::load(const Common::String &saveName) {
	_data.resize(kRosterBytes);
	Common::fill(_data.begin(), _data.end(), 0);
	_persistentState.resize(kPersistentStateBytes);
	Common::fill(_persistentState.begin(), _persistentState.end(), 0);
	for (uint i = 0; i < 16; ++i)
		_persistentState[kSavedPartySlotsOffset + i] = 0xff;

	Resources::readRoster(saveName, _data, _persistentState);

	_partySlots.clear();
	const uint count = READ_LE_UINT16(&_persistentState[kSavedPartyCountOffset]);
	for (uint i = 0; i < count && i < 8; ++i)
		_partySlots.push_back(READ_LE_UINT16(&_persistentState[kSavedPartySlotsOffset + i * 2]));
}

bool Roster::save(const Common::String &saveName, bool syncParty) {
	if (_data.size() < kRosterBytes || _persistentState.size() < kPersistentStateBytes)
		return false;

	if (syncParty) {
		for (uint i = 0; i < 8; ++i)
			writeWord(_persistentState, kSavedPartySlotsOffset + i * 2,
				i < _partySlots.size() ? _partySlots[i] : 0xffff);
		writeWord(_persistentState, kSavedPartyCountOffset, _partySlots.size());
	}

	Common::OutSaveFile *out = g_system->getSavefileManager()->openForSaving(saveName);
	if (!out)
		return false;

	out->write(_data.data(), kRosterBytes);
	out->write(_persistentState.data(), _persistentState.size());
	out->finalize();
	const bool err = out->err();
	delete out;
	return !err;
}

static const byte kMenu2RaceResistTables[8][5] = {
	{ 0, 0, 0, 35, 0 },
	{ 5, 0, 10, 0, 5 },
	{ 5, 0, 10, 0, 5 },
	{ 5, 0, 10, 0, 5 },
	{ 0, 0, 0, 0, 0 },
	{ 60, 30, 0, 0, 30 },
	{ 60, 5, 60, 0, 30 },
	{ 0, 0, 0, 0, 0 }
};

static const byte kMenu2ClassAc[] = {
	0, 0, 0, 0, 0, 30, 10, 0
};

static const uint16 kMenu2ClassHpBase[] = {
	9, 7, 7, 5, 3, 5, 5, 12
};

static const uint16 kMenu2EnduranceHpBonus[] = {
	5, 12, 0, 0, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 8, 8
};

static const uint16 kMenu2SpellStatBonus[] = {
	8, 8, 1, 1, 1, 1, 2, 2, 2, 3, 3, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 7, 8, 8
};

static const byte kMenu2SpeedAcBonus[] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 4, 5
};

static const byte kMenu2LuckStartingBackpackItems[9][8] = {
	{ 2, 3, 3, 4, 4, 4, 5, 5 },
	{ 0xa1, 0xa1, 0xa1, 0x43, 0x43, 0x42, 0x43, 0xa1 },
	{ 1, 1, 1, 1, 1, 1, 1, 1 },
	{ 2, 3, 2, 1, 1, 1, 4, 1 },
	{ 3, 4, 4, 3, 2, 2, 4, 3 },
	{ 6, 7, 6, 7, 4, 4, 6, 8 },
	{ 12, 10, 12, 9, 5, 5, 8, 9 },
	{ 15, 15, 15, 11, 10, 10, 13, 15 },
	{ 19, 18, 19, 14, 66, 16, 20, 66 }
};

static const byte kMenu2ImportedStatBonus[] = {
	253, 253, 253, 253, 254, 254, 255, 255, 0, 0, 0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 0
};

static const byte kMenu2ImportedClassHp[] = {
	7, 6, 5, 5, 4, 5
};

static const uint32 kMenu2ImportedBaseExperience[] = {
	0, 0, 1500, 3000, 6000, 12000, 24000, 48000
};

static const uint32 kMenu2ImportedAdvancedExperience[] = {
	0, 0, 2000, 4000, 8000, 16000, 32000, 64000
};

static const byte kMenu2ImportedCanCast[] = {
	0, 1, 1, 1, 1, 0
};

static const byte kMenu2ImportedDelayedCaster[] = {
	0, 1, 1, 0, 0, 0
};

static const byte kMenu2ImportedUseAdvancedExperience[] = {
	0, 1, 1, 0, 1, 0
};

static const byte kMenu2ImportedUseAdvancedSpells[] = {
	0, 0, 1, 0, 1, 0
};

static const byte kMenu2ImportedSpellStatSelector[] = {
	0, 2, 1, 2, 1, 0
};

static const byte kMenu2ImportedSpellBytes[2][4][6] = {
	{
		{ 0, 92, 220, 220, 220, 0 },
		{ 0, 0, 20, 148, 148, 0 },
		{ 0, 0, 0, 3, 83, 0 },
		{ 0, 0, 0, 0, 1, 0 }
	},
	{
		{ 0, 58, 58, 58, 58, 0 },
		{ 0, 0, 13, 141, 141, 0 },
		{ 0, 0, 0, 5, 133, 0 },
		{ 0, 0, 0, 0, 3, 100 }
	}
};

static void writeDword(Common::Array<byte> &data, uint offset, uint32 value) {
	if (offset + 3 < data.size())
		WRITE_LE_UINT32(&data[offset], value);
}

static byte importMenu2Index(byte value, byte count) {
	if (value == 0)
		return 0;

	--value;
	return value < count ? value : 0;
}

bool Roster::createCharacter(byte classId, byte race, byte alignment, byte sex, const Common::String &name,
		const byte stats[7]) {
	const int slot = findFreeSlot();
	if (slot < 0)
		return false;

	const uint dst = Roster::recordOffset(slot);
	if (dst + 0x81 >= _data.size())
		return false;

	Common::fill(&_data[dst], &_data[dst + 0x82], 0);
	for (uint i = 0; i < 10; ++i)
		_data[dst + i] = i < name.size() ? name[i] : ' ';

	_data[dst + 0x0b] = 1;
	_data[dst + 0x0c] = sex;
	_data[dst + 0x0d] = alignment;
	_data[dst + 0x0e] = race;
	_data[dst + 0x0f] = classId;
	_data[dst + 0x6a] = alignment;

	_data[dst + 0x10] = _data[dst + 0x6b] = stats[0];
	_data[dst + 0x11] = _data[dst + 0x6c] = stats[1];
	_data[dst + 0x12] = _data[dst + 0x6d] = stats[2];
	_data[dst + 0x27] = _data[dst + 0x73] = stats[3];
	_data[dst + 0x13] = _data[dst + 0x6e] = stats[4];
	_data[dst + 0x14] = _data[dst + 0x6f] = stats[5];
	_data[dst + 0x15] = _data[dst + 0x70] = stats[6];

	for (uint i = 0; i < ARRAYSIZE(kMenu2RaceResistTables); ++i)
		_data[dst + 0x16 + i] = kMenu2RaceResistTables[i][race];
	_data[dst + 0x1e] = kMenu2ClassAc[classId];
	_data[dst + 0x20] = 1;
	_data[dst + 0x71] = 1;
	_data[dst + 0x21] = 0x12;
	_data[dst + 0x24] = kMenu2SpeedAcBonus[stats[4]];
	_data[dst + 0x25] = 10;
	const uint luckBonus = kMenu2EnduranceHpBonus[stats[6]];
	_data[dst + 0x3a] = luckBonus ? kMenu2LuckStartingBackpackItems[luckBonus][classId] : 1;

	const uint16 hp = kMenu2EnduranceHpBonus[stats[3]] + kMenu2ClassHpBase[classId];
	writeWord(_data, dst + 0x5e, hp);
	writeWord(_data, dst + 0x60, hp);
	writeWord(_data, dst + 0x74, hp);

	if (classId == 3 || classId == 4) {
		_data[dst + 0x23] = 1;
		_data[dst + 0x72] = 1;
		const byte stat = classId == 3 ? stats[2] : stats[1];
		const uint16 sp = kMenu2SpellStatBonus[stat];
		writeWord(_data, dst + 0x58, sp);
		writeWord(_data, dst + 0x5a, sp);
		_data[dst + 0x51] = classId == 3 ? 0x5c : 0x3a;
	}

	return true;
}

bool Roster::importMm1Roster(const Common::Path &path) {
	Common::Array<byte> source, defaults;
	if (!Resources::readTransferRoster(path, source, defaults))
		return false;
	const bool hasSlots = source.size() == 0x900;

	_data.resize(0x1860);
	Common::fill(_data.begin(), _data.begin() + 0xc30, 0);
	if (!defaults.empty())
		Common::copy(defaults.begin(), defaults.end(), _data.begin());

	for (uint srcSlot = 0; hasSlots && srcSlot < 0x12; ++srcSlot) {
		if (!source[0x8ee + srcSlot])
			continue;

		const uint src = srcSlot * 0x7f;
		if (src + 0x7e >= source.size())
			break;

		const uint dstSlot = source[src + 0x7e];
		const uint dst = 0x30c + dstSlot * 0x82;
		if (dst + 0x81 >= _data.size())
			continue;

		Common::fill(&_data[dst], &_data[dst + 0x82], 0);
		_data[dst + 0x0b] = 1;

		byte previous = ' ';
		for (uint i = 0; i < 10; ++i) {
			byte ch = source[src + i];
			if (ch >= 'A' && ch <= 'Z')
				ch += 0x20;
			if (previous == ' ' && ch >= 'a' && ch <= 'z')
				ch -= 0x20;
			if (!ch)
				ch = ' ';
			previous = ch;
			_data[dst + i] = ch;
		}

		byte sex = source[src + 0x10];
		_data[dst + 0x0c] = sex && sex < 3 ? sex - 1 : 0;

		byte alignment = importMenu2Index(source[src + 0x11], 3);
		_data[dst + 0x0d] = alignment;
		_data[dst + 0x6a] = alignment;

		_data[dst + 0x0e] = importMenu2Index(source[src + 0x13], 5);

		_data[dst + 0x0f] = importMenu2Index(source[src + 0x14], 6);

		const byte might = MIN<byte>(source[src + 0x17], 0x14);
		const byte intellect = MIN<byte>(source[src + 0x15], 0x14);
		const byte personality = MIN<byte>(source[src + 0x19], 0x14);
		const byte speed = MIN<byte>(source[src + 0x1d], 0x14);
		const byte accuracy = MIN<byte>(source[src + 0x1f], 0x14);
		const byte luck = MIN<byte>(source[src + 0x21], 0x14);
		const byte endurance = MIN<byte>(source[src + 0x1b], 0x14);
		_data[dst + 0x10] = _data[dst + 0x6b] = might;
		_data[dst + 0x11] = _data[dst + 0x6c] = intellect;
		_data[dst + 0x12] = _data[dst + 0x6d] = personality;
		_data[dst + 0x13] = _data[dst + 0x6e] = speed;
		_data[dst + 0x14] = _data[dst + 0x6f] = accuracy;
		_data[dst + 0x15] = _data[dst + 0x70] = luck;
		_data[dst + 0x27] = _data[dst + 0x73] = endurance;

		static const int kSourceResistanceOffsets[8] = {
			0x58, 0x5a, 0x5c, 0x5e, -1, 0x66, 0x64, 0x60
		};
		for (uint i = 0; i < ARRAYSIZE(kSourceResistanceOffsets); ++i) {
			if (kSourceResistanceOffsets[i] >= 0)
				_data[dst + 0x16 + i] =
					MIN<byte>(source[src + kSourceResistanceOffsets[i]], 0x1e);
		}
		if (_data[dst + 0x0f] == 5)
			_data[dst + 0x1e] = MIN<byte>(source[src + 0x6c], 0x1e);

		byte level = source[src + 0x23];
		if (!level)
			level = 1;
		if (level > 6)
			level = source[src + 0x7d] < 0x80 ? 6 : 7;
		_data[dst + 0x20] = level;
		_data[dst + 0x71] = level;
		if (_data[dst + 0x0f] == 5)
			_data[dst + 0x1e] += level - 1;

		_data[dst + 0x21] = MIN<byte>(source[src + 0x25], 0x1e);
		_data[dst + 0x22] = 0;
		_data[dst + 0x25] = 0x28;
		_data[dst + 0x26] = 0;
		writeWord(_data, dst + 0x5c, 100);
		writeWord(_data, dst + 0x66, 1000);
		writeWord(_data, dst + 0x68, 0);
		if (_data[dst + 0x24] > 7)
			_data[dst + 0x1f] =
				kMenu2ImportedStatBonus[MIN<byte>(_data[dst + 0x24], 21)];

		const byte importedClass = MIN<byte>(_data[dst + 0x0f], 5);
		uint16 hp = 0;
		for (uint i = 0; i < level; ++i)
			hp += byte(kMenu2ImportedStatBonus[endurance] + kMenu2ImportedClassHp[importedClass]);
		writeWord(_data, dst + 0x5e, hp);
		writeWord(_data, dst + 0x60, hp);
		writeWord(_data, dst + 0x74, hp);

		if (kMenu2ImportedCanCast[importedClass]) {
			const byte delay = kMenu2ImportedDelayedCaster[importedClass] ? 6 : 0;
			byte spellLevel = (level + 1) - delay;
			if (spellLevel > 0x7f)
				spellLevel = 0;
			spellLevel >>= 1;
			_data[dst + 0x23] = spellLevel;
			_data[dst + 0x72] = spellLevel;

			const byte selector = kMenu2ImportedSpellStatSelector[importedClass];
			if (selector && spellLevel) {
				const byte spellStat = MIN<byte>(
					_data[dst + (selector == 2 ? 0x12 : 0x11)], 20);
				uint16 sp = 0;
				for (uint i = 0; i < level; ++i)
					sp += uint16(kMenu2ImportedStatBonus[spellStat]) + 3;
				writeWord(_data, dst + 0x58, sp);
				writeWord(_data, dst + 0x5a, sp);
			}

			if (spellLevel) {
				const byte tableIndex = kMenu2ImportedUseAdvancedSpells[importedClass] ? 1 : 0;
				const byte spellIndex = MIN<byte>(spellLevel, 5);
				for (uint i = 0; i < 4; ++i)
					_data[dst + 0x51 + i] =
						kMenu2ImportedSpellBytes[tableIndex][i][spellIndex];
			}
		}

		const uint32 *experienceTable = kMenu2ImportedUseAdvancedExperience[importedClass] ?
			kMenu2ImportedAdvancedExperience : kMenu2ImportedBaseExperience;
		const uint32 experience = experienceTable[MIN<byte>(level, 7)];
		writeDword(_data, dst + 0x62, experience);
	}

	return true;
}

static const uint kHirelingAvailabilityOffset = 1998;

bool Roster::isHirelingAvailable(uint index) const {
	return index < kSlotCount && _persistentState.size() > kHirelingAvailabilityOffset + index &&
		_persistentState[kHirelingAvailabilityOffset + index] != 0;
}

void Roster::resetImportedParty() {
	static const uint kExploredMapOffset = 68;
	static const uint kTownStateOffset = 2031;
	resetParty();
	Common::fill(_persistentState.begin() + kHirelingAvailabilityOffset,
		_persistentState.begin() + kHirelingAvailabilityOffset + 24, 0);
	Common::fill(_persistentState.begin() + kExploredMapOffset,
		_persistentState.begin() + kExploredMapOffset + 0x780, 0);
	_persistentState[kTownStateOffset] = 0;
}

} // namespace MM2
} // namespace MM
