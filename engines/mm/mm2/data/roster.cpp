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
#include "common/endian.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/util.h"
#include "mm/mm2/data/party.h"
#include "mm/mm2/data/resident.h"
#include "mm/mm2/data/roster.h"
#include "mm/mm2/resources.h"

namespace MM {
namespace MM2 {

static const uint kMaxParty = 8;
static const uint kVisitedMapBytes = 1920;
static const uint kSavedPartySlotsOffset = 40;
static const uint kSavedPartyCountOffset = 56;
static const uint kSavedVisitedTilesOffset = 68;
static const uint kSavedHirelingsOffset = 1998;
static const uint kSavedReturnMapOffset = 2031;
static const uint kNameLength = 10;

namespace MM1Record {

enum Field {
	kSex = 0x10,
	kInitialAlignment = 0x11,
	kRace = 0x13,
	kClass = 0x14,
	kIntelligence = 0x15,
	kMight = 0x17,
	kPersonality = 0x19,
	kEndurance = 0x1b,
	kSpeed = 0x1d,
	kAccuracy = 0x1f,
	kLuck = 0x21,
	kLevel = 0x23,
	kAge = 0x25,
	kMagicResistance = 0x58,
	kFireResistance = 0x5a,
	kColdResistance = 0x5c,
	kElectricResistance = 0x5e,
	kAcidResistance = 0x60,
	kPoisonResistance = 0x64,
	kPsychicResistance = 0x66,
	kTrapCounter = 0x6c,
	kQuestFlags = 0x7d,
	kTransferSlot = 0x7e
};

static const byte kGameWon = 0x80;
static const int kSourceResistanceOffsets[] = {
	kMagicResistance, kFireResistance, kColdResistance, kElectricResistance,
	-1, kPsychicResistance, kPoisonResistance, kAcidResistance
};

} // namespace MM1Record

struct RosterSaveBlock {
	uint16 offset;
	uint16 size;
};

static const RosterSaveBlock kRosterSaveBlocks[] = {
	{Data::kCalendarDays, 20}, {Data::kCalendarYears, 20}, {Data::kPartyRosterIndices, 16},
	{Data::kPartyCount, 2}, {Data::kCalendarIndex, 2}, {Data::kSubdayTicks, 2},
	{Data::kPartyDeathCount, 2}, {Data::kBattlesWon, 2}, {Data::kBattleRetreatCount, 2},
	{Data::kVisitedMapTiles, kVisitedMapBytes}, {Data::kScriptWorldVariables, 10},
	{Data::kHirelingAvailability, 24}, {Data::kWaterTransmutation, 4}, {Data::kPanelMode, 1},
	{Data::kSoundEnabled, 12}, {Data::kEagleEye, 11}, {Data::kShelter, 2}
};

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

static const byte kStartingThieveryByClass[] = {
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

static void writeWord(Common::Array<byte> &data, uint offset, uint16 value) {
	if (offset + 1 < data.size())
		WRITE_LE_UINT16(&data[offset], value);
}

const byte *Roster::record(uint slot) const {
	return slot < _data.size() / kRecordSize ? &_data[recordOffset(slot)] : nullptr;
}

int Roster::findFreeSlot() const {
	for (uint slot = 0; slot < kSlotCount; ++slot) {
		if (!isOccupied(slot))
			return slot;
	}
	return -1;
}

bool Roster::isOccupied(uint slot) const {
	const byte *character = record(slot);
	return character && character[Data::kInnTownAndFlags] != 0;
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
		for (uint i = 0; i < kNameLength; ++i)
			result += character[i] ? (char)character[i] : ' ';
	}
	return result;
}

byte Roster::location(uint slot) const {
	const byte *character = record(slot);
	return character ? character[Data::kInnTownAndFlags] & 0x7f : 0;
}

uint Roster::countMembers(uint first, uint last) const {
	uint count = 0;
	for (uint slot : _partySlots) {
		if (slot >= first && slot <= last)
			++count;
	}
	return count;
}

bool Roster::deleteCharacter(uint slot) {
	if (slot >= kSlotCount || !record(slot))
		return false;
	_data[recordOffset(slot) + Data::kInnTownAndFlags] = 0;
	resetParty();
	return true;
}

bool Roster::hasMember(uint slot) const {
	return Common::find(_partySlots.begin(), _partySlots.end(), slot) != _partySlots.end();
}

bool Roster::isAtInn(uint slot, byte location) const {
	const byte *character = record(slot);
	return character && character[Data::kInnTownAndFlags] == location;
}

bool Roster::isVisibleAtTown(uint slot, byte town) const {
	const byte currentTown = location(slot);
	return slot < 2 * kSlotCount && currentTown && (!town || currentTown == town) &&
		(slot < kSlotCount || isHirelingAvailable(slot - kSlotCount));
}

bool Roster::renameCharacter(uint slot, const Common::String &name) {
	if (slot >= kSlotCount || !record(slot) || name.empty())
		return false;
	byte *character = &_data[recordOffset(slot)];
	for (uint i = 0; i < kNameLength; ++i)
		character[i] = i < name.size() ? name[i] : ' ';
	character[kNameLength] = 0;
	return true;
}

void Roster::resetParty(Common::Array<byte> *resident) {
	_partySlots.clear();
	if (resident)
		Data::clearPartySlots(resident->data());
}

Roster::InnChange Roster::toggleInnMember(uint slot, byte town, Common::Array<byte> *resident) {
	if (!isAtInn(slot, town) || (slot >= kSlotCount && !isHirelingAvailable(slot - kSlotCount)))
		return InnChange::unchanged;
	if (resident) {
		byte *state = resident->data();
		if (Data::partyHasSlot(state, slot))
			return Data::removePartyRosterSlot(state, resident->size(), slot) ? InnChange::changed : InnChange::invalid;
		const uint regulars = Data::countPartyBank(state, false);
		if (!Data::canAddInnMember(slot, regulars, regulars + Data::countPartyBank(state, true)))
			return InnChange::unchanged;
		return Data::appendPartySlot(state, slot) ? InnChange::changed : InnChange::invalid;
	}
	if (hasMember(slot)) {
		removeMember(slot);
		return InnChange::changed;
	}
	return addMember(slot) ? InnChange::changed : InnChange::unchanged;
}

bool Roster::addMember(uint slot) {
	if (!record(slot) || hasMember(slot) || !Data::canAddInnMember(slot, countMembers(0, kSlotCount - 1), _partySlots.size()))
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
	if (resident.size() < Data::kPartyCount + 2)
		return false;
	const uint count = READ_LE_UINT16(&resident[Data::kPartyCount]);
	if (count > kMaxParty)
		return false;
	_partySlots.clear();
	for (uint i = 0; i < count; ++i)
		_partySlots.push_back(READ_LE_UINT16(&resident[Data::kPartyRosterIndices + 2 * i]));
	return true;
}

bool Roster::readResident(Common::Array<byte> &resident, bool newSession) {
	if (resident.size() < Data::kVisitedMapTiles + kVisitedMapBytes || !readParty(resident))
		return false;
	_persistentState.resize(kPersistentStateBytes);
	if (newSession)
		_persistentState.back() = 0;
	if (!transferPersistentState(resident.data(), resident.size(),
			_persistentState.data(), _persistentState.size(), false))
		return false;
	_data.resize(kRosterBytes);
	Common::copy(resident.begin() + Data::kRoster, resident.begin() + Data::kRoster + kRosterBytes, _data.begin());
	return true;
}

bool Roster::transferPersistentState(byte *resident, uint residentSize, byte *stream,
		uint streamSize, bool load) {
	if (!resident || !stream || streamSize < kPersistentStateBytes - 1 || residentSize < Data::kVisitedMapTiles + kVisitedMapBytes)
		return false;
	uint streamOffset = 0;
	for (const RosterSaveBlock &block : kRosterSaveBlocks) {
		if (load)
			Common::copy(stream + streamOffset, stream + streamOffset + block.size, resident + block.offset);
		else
			Common::copy(resident + block.offset, resident + block.offset + block.size, stream + streamOffset);
		streamOffset += block.size;
	}
	return true;
}

bool Roster::writeParty(Common::Array<byte> &resident) const {
	if (resident.size() < Data::kPartyCount + 2 || _partySlots.size() > kMaxParty)
		return false;
	for (uint i = 0; i < kMaxParty; ++i)
		WRITE_LE_UINT16(&resident[Data::kPartyRosterIndices + 2 * i], i < _partySlots.size() ? _partySlots[i] : 0xffff);
	WRITE_LE_UINT16(&resident[Data::kPartyCount], _partySlots.size());
	return true;
}

bool Roster::writeRecords(Common::Array<byte> &resident) const {
	if (_data.size() != kRosterBytes || resident.size() < Data::kRoster + kRosterBytes)
		return false;
	Common::copy(_data.begin(), _data.end(), &resident[Data::kRoster]);
	return true;
}

bool Roster::writeState(Common::Array<byte> &resident) {
	return transferPersistentState(resident.data(), resident.size(),
			_persistentState.data(), _persistentState.size(), true);
}

void Roster::load(const Common::String &saveName) {
	_data.resize(kRosterBytes);
	Common::fill(_data.begin(), _data.end(), 0);
	_persistentState.resize(kPersistentStateBytes);
	Common::fill(_persistentState.begin(), _persistentState.end(), 0);
	for (uint i = 0; i < kMaxParty * 2; ++i)
		_persistentState[kSavedPartySlotsOffset + i] = 0xff;

	Resources::readRoster(saveName, _data, _persistentState);

	_partySlots.clear();
	const uint count = READ_LE_UINT16(&_persistentState[kSavedPartyCountOffset]);
	for (uint i = 0; i < count && i < kMaxParty; ++i)
		_partySlots.push_back(READ_LE_UINT16(&_persistentState[kSavedPartySlotsOffset + i * 2]));
}

bool Roster::save(const Common::String &saveName, bool syncParty) {
	if (_data.size() < kRosterBytes || _persistentState.size() < kPersistentStateBytes)
		return false;

	if (syncParty) {
		for (uint i = 0; i < kMaxParty; ++i)
			writeWord(_persistentState, kSavedPartySlotsOffset + i * 2,
				i < _partySlots.size() ? _partySlots[i] : 0xffff);
		writeWord(_persistentState, kSavedPartyCountOffset, _partySlots.size());
	}

	Common::OutSaveFile *out = g_system->getSavefileManager()->openForSaving(saveName);
	if (!out)
		return false;

	const bool complete = out->write(_data.data(), kRosterBytes) == kRosterBytes &&
		out->write(_persistentState.data(), _persistentState.size()) == _persistentState.size();
	out->finalize();
	const bool err = !complete || out->err();
	delete out;
	return !err;
}

static byte importMenu2Index(byte value, byte count) {
	if (value == 0)
		return 0;

	--value;
	return value < count ? value : 0;
}

bool Roster::createCharacter(byte classId, byte race, byte alignment, byte sex, const Common::String &name,
		const byte stats[Data::kRollCount]) {
	const int slot = findFreeSlot();
	if (slot < 0)
		return false;

	const uint offset = recordOffset(slot);
	if (offset + kRecordSize > _data.size())
		return false;

	byte *character = _data.data() + offset;
	Common::fill(character, character + kRecordSize, 0);
	for (uint i = 0; i < kNameLength; ++i)
		character[i] = i < name.size() ? name[i] : ' ';

	character[Data::kInnTownAndFlags] = 1;
	character[Data::kSex] = sex;
	character[Data::kBaseAlignment] = alignment;
	character[Data::kRace] = race;
	character[Data::kClass] = classId;
	character[Data::kCurrentAlignment] = alignment;

	character[Data::kBaseMight] = character[Data::kCurrentMight] = stats[Data::kRollMight];
	character[Data::kBaseIntelligence] = character[Data::kCurrentIntelligence] = stats[Data::kRollIntellect];
	character[Data::kBasePersonality] = character[Data::kCurrentPersonality] = stats[Data::kRollPersonality];
	character[Data::kBaseEndurance] = character[Data::kCurrentEndurance] = stats[Data::kRollEndurance];
	character[Data::kBaseSpeed] = character[Data::kCurrentSpeed] = stats[Data::kRollSpeed];
	character[Data::kBaseAccuracy] = character[Data::kCurrentAccuracy] = stats[Data::kRollAccuracy];
	character[Data::kBaseLuck] = character[Data::kCurrentLuck] = stats[Data::kRollLuck];

	for (uint i = 0; i < ARRAYSIZE(kMenu2RaceResistTables); ++i)
		character[Data::kMagicResistance + i] = kMenu2RaceResistTables[i][race];
	character[Data::kThievery] = kStartingThieveryByClass[classId];
	character[Data::kBaseLevel] = 1;
	character[Data::kCurrentLevel] = 1;
	character[Data::kAgeYears] = 18;
	character[Data::kArmorClass] = kMenu2SpeedAcBonus[stats[Data::kRollSpeed]];
	character[Data::kFood] = 10;
	const uint luckBonus = kMenu2EnduranceHpBonus[stats[Data::kRollLuck]];
	character[Data::kBackpackItems] = luckBonus ? kMenu2LuckStartingBackpackItems[luckBonus][classId] : 1;

	const uint16 hp = kMenu2EnduranceHpBonus[stats[Data::kRollEndurance]] + kMenu2ClassHpBase[classId];
	WRITE_LE_UINT16(character + Data::kHitPoints, hp);
	WRITE_LE_UINT16(character + Data::kBaseMaxHitPoints, hp);
	WRITE_LE_UINT16(character + Data::kCurrentMaxHitPoints, hp);

	if (classId == Data::kCleric || classId == Data::kSorcerer) {
		character[Data::kBaseSpellLevel] = 1;
		character[Data::kCurrentSpellLevel] = 1;
		const byte stat = classId == Data::kCleric ? stats[Data::kRollPersonality] : stats[Data::kRollIntellect];
		const uint16 sp = kMenu2SpellStatBonus[stat];
		WRITE_LE_UINT16(character + Data::kSpellPoints, sp);
		WRITE_LE_UINT16(character + Data::kMaxSpellPoints, sp);
		character[Data::kKnownSpells] = classId == Data::kCleric ? 0x5c : 0x3a;
	}

	return true;
}

bool Roster::importMM1Roster(const Common::Path &path) {
	Common::Array<byte> source, defaults;
	if (!Resources::readTransferRoster(path, source, defaults) || source.size() != kTransferRosterBytes)
		return false;

	_data.resize(kRosterBytes);
	Common::fill(_data.begin(), _data.begin() + recordOffset(kSlotCount), 0);
	if (!defaults.empty())
		Common::copy(defaults.begin(), defaults.end(), _data.begin());

	for (uint srcSlot = 0; srcSlot < kTransferSlotCount; ++srcSlot) {
		if (!source[kTransferSlotCount * kTransferRecordSize + srcSlot])
			continue;

		const byte *imported = source.data() + srcSlot * kTransferRecordSize;

		const uint dstSlot = imported[MM1Record::kTransferSlot];
		const uint offset = recordOffset(kDefaultSlotCount + dstSlot);
		if (offset + kRecordSize > _data.size())
			continue;

		byte *character = _data.data() + offset;
		Common::fill(character, character + kRecordSize, 0);
		character[Data::kInnTownAndFlags] = 1;

		Common::fill(character, character + kNameLength, ' ');
		byte previous = ' ';
		for (uint i = 0; i < kNameLength && imported[i]; ++i) {
			byte ch = imported[i];
			if (ch >= 'A' && ch <= 'Z')
				ch += 'a' - 'A';
			if (previous == ' ' && ch >= 'a' && ch <= 'z')
				ch -= 'a' - 'A';
			previous = ch;
			character[i] = ch;
		}

		byte sex = imported[MM1Record::kSex];
		character[Data::kSex] = sex && sex < 3 ? sex - 1 : 0;

		byte alignment = importMenu2Index(imported[MM1Record::kInitialAlignment], 3);
		character[Data::kBaseAlignment] = alignment;
		character[Data::kCurrentAlignment] = alignment;

		character[Data::kRace] = importMenu2Index(imported[MM1Record::kRace], 5);

		character[Data::kClass] = importMenu2Index(imported[MM1Record::kClass], 6);

		const byte might = MIN<byte>(imported[MM1Record::kMight], 20);
		const byte intellect = MIN<byte>(imported[MM1Record::kIntelligence], 20);
		const byte personality = MIN<byte>(imported[MM1Record::kPersonality], 20);
		const byte speed = MIN<byte>(imported[MM1Record::kSpeed], 20);
		const byte accuracy = MIN<byte>(imported[MM1Record::kAccuracy], 20);
		const byte luck = MIN<byte>(imported[MM1Record::kLuck], 20);
		const byte endurance = MIN<byte>(imported[MM1Record::kEndurance], 20);
		character[Data::kBaseMight] = character[Data::kCurrentMight] = might;
		character[Data::kBaseIntelligence] = character[Data::kCurrentIntelligence] = intellect;
		character[Data::kBasePersonality] = character[Data::kCurrentPersonality] = personality;
		character[Data::kBaseSpeed] = character[Data::kCurrentSpeed] = speed;
		character[Data::kBaseAccuracy] = character[Data::kCurrentAccuracy] = accuracy;
		character[Data::kBaseLuck] = character[Data::kCurrentLuck] = luck;
		character[Data::kBaseEndurance] = character[Data::kCurrentEndurance] = endurance;

		for (uint i = 0; i < ARRAYSIZE(MM1Record::kSourceResistanceOffsets); ++i) {
			if (MM1Record::kSourceResistanceOffsets[i] >= 0)
				character[Data::kMagicResistance + i] =
					MIN<byte>(imported[MM1Record::kSourceResistanceOffsets[i]], 30);
		}
		if (character[Data::kClass] == Data::kRobber)
			character[Data::kThievery] = MIN<byte>(imported[MM1Record::kTrapCounter], 30);

		byte level = imported[MM1Record::kLevel];
		if (!level)
			level = 1;
		if (level > 6)
			level = (imported[MM1Record::kQuestFlags] & MM1Record::kGameWon) ? 7 : 6;
		character[Data::kBaseLevel] = level;
		character[Data::kCurrentLevel] = level;
		if (character[Data::kClass] == Data::kRobber)
			character[Data::kThievery] += level - 1;

		character[Data::kAgeYears] = MIN<byte>(imported[MM1Record::kAge], 30);
		character[Data::kAgeDays] = 0;
		character[Data::kFood] = 40;
		character[Data::kCondition] = 0;
		WRITE_LE_UINT16(character + Data::kGems, 100);
		WRITE_LE_UINT32(character + Data::kGold, 1000);
		if (character[Data::kArmorClass] > 7)
			character[Data::kEquipmentArmorClass] =
				kMenu2ImportedStatBonus[MIN<byte>(character[Data::kArmorClass], 21)];

		const byte importedClass = MIN<byte>(character[Data::kClass], Data::kRobber);
		uint16 hp = 0;
		for (uint i = 0; i < level; ++i)
			hp += (byte)(kMenu2ImportedStatBonus[endurance] + kMenu2ImportedClassHp[importedClass]);
		WRITE_LE_UINT16(character + Data::kHitPoints, hp);
		WRITE_LE_UINT16(character + Data::kBaseMaxHitPoints, hp);
		WRITE_LE_UINT16(character + Data::kCurrentMaxHitPoints, hp);

		if (kMenu2ImportedCanCast[importedClass]) {
			const byte delay = kMenu2ImportedDelayedCaster[importedClass] ? 6 : 0;
			byte spellLevel = (level + 1) - delay;
			if (spellLevel > 0x7f)
				spellLevel = 0;
			spellLevel >>= 1;
			character[Data::kBaseSpellLevel] = spellLevel;
			character[Data::kCurrentSpellLevel] = spellLevel;

			const byte selector = kMenu2ImportedSpellStatSelector[importedClass];
			if (selector && spellLevel) {
				const byte spellStat = MIN<byte>(
					character[selector == 2 ? Data::kBasePersonality : Data::kBaseIntelligence], 20);
				uint16 sp = 0;
				for (uint i = 0; i < level; ++i)
					sp += (uint16)kMenu2ImportedStatBonus[spellStat] + 3;
				WRITE_LE_UINT16(character + Data::kSpellPoints, sp);
				WRITE_LE_UINT16(character + Data::kMaxSpellPoints, sp);
			}

			if (spellLevel) {
				const byte tableIndex = kMenu2ImportedUseAdvancedSpells[importedClass] ? 1 : 0;
				const byte spellIndex = MIN<byte>(spellLevel, 5);
				for (uint i = 0; i < 4; ++i)
					character[Data::kKnownSpells + i] =
						kMenu2ImportedSpellBytes[tableIndex][i][spellIndex];
			}
		}

		const uint32 *experienceTable = kMenu2ImportedUseAdvancedExperience[importedClass] ?
			kMenu2ImportedAdvancedExperience : kMenu2ImportedBaseExperience;
		const uint32 experience = experienceTable[MIN<byte>(level, 7)];
		WRITE_LE_UINT32(character + Data::kExperience, experience);
	}

	return true;
}

bool Roster::isHirelingAvailable(uint index) const {
	return index < kSlotCount && _persistentState.size() > kSavedHirelingsOffset + index &&
		_persistentState[kSavedHirelingsOffset + index] != 0;
}

void Roster::resetImportedParty() {
	resetParty();
	Common::fill(_persistentState.begin() + kSavedHirelingsOffset,
		_persistentState.begin() + kSavedHirelingsOffset + kSlotCount, 0);
	Common::fill(_persistentState.begin() + kSavedVisitedTilesOffset,
		_persistentState.begin() + kSavedVisitedTilesOffset + kVisitedMapBytes, 0);
	_persistentState[kSavedReturnMapOffset] = 0;
}

} // namespace MM2
} // namespace MM
