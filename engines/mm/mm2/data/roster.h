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

#ifndef MM_MM2_DATA_ROSTER_H
#define MM_MM2_DATA_ROSTER_H

#include "common/array.h"
#include "common/path.h"
#include "common/str.h"
#include "mm/mm2/data/characters.h"

namespace MM {
namespace MM2 {

class Roster {
	Common::Array<byte> _data;
	Common::Array<byte> _persistentState;
	Common::Array<uint> _partySlots;

	static uint recordOffset(uint slot) { return slot * kRecordSize; }

public:
	static const uint kSlotCount = 24;
	static const uint kDefaultSlotCount = 6;
	static const uint kTransferSlotCount = 18;
	static const uint kTransferRecordSize = 127;
	static const uint kTransferRosterBytes = kTransferSlotCount * (kTransferRecordSize + 1);
	static const uint kRecordSize = Data::kCharacterRecordSize;
	static const uint kRosterBytes = 0x1860;
	static const uint kPersistentStateBytes = 0x805;

	const byte *record(uint slot) const;
	static Common::String recordName(const byte *record);
	bool renameCharacter(uint slot, const Common::String &name);
	bool deleteCharacter(uint slot);
	bool isVisibleAtTown(uint slot, byte town) const;
	bool isAtInn(uint slot, byte location) const;
	bool hasMember(uint slot) const;
	uint countMembers(uint first, uint last) const;
	bool addMember(uint slot);
	void removeMember(uint slot);

	static bool transferPersistentState(byte *resident, uint residentSize, byte *stream,
			uint streamSize, bool load);
	bool readResident(Common::Array<byte> &resident, bool newSession = false);
	bool readParty(const Common::Array<byte> &resident);
	bool writeState(Common::Array<byte> &resident);
	bool writeRecords(Common::Array<byte> &resident) const;
	bool writeParty(Common::Array<byte> &resident) const;

	void load(const Common::String &saveName);
	bool save(const Common::String &saveName, bool syncParty = true);
	bool isOccupied(uint slot) const;
	bool isHirelingAvailable(uint index) const;
	void resetImportedParty();
	int findFreeSlot() const;
	Common::String name(uint slot) const;
	Common::String nameField(uint slot) const;
	byte location(uint slot) const;
	enum class InnChange { unchanged, changed, invalid };
	InnChange toggleInnMember(uint slot, byte town, Common::Array<byte> *resident);
	void resetParty(Common::Array<byte> *resident = nullptr);
	bool createCharacter(byte classId, byte race, byte alignment, byte sex, const Common::String &name,
		const byte stats[Data::kRollCount]);
	bool importMM1Roster(const Common::Path &path);
};

} // namespace MM2
} // namespace MM

#endif
