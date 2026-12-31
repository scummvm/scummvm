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

/**
 * Reads and writes the original roster format, separately from ScummVM game saves.
 */
class Roster {
public:
	static const uint kSlotCount = 24;                                                       ///< Number of adventurer slots, excluding the equally sized hireling bank.
	static const uint kDefaultSlotCount = 6;                                                 ///< Initial adventurer slots preceding the imported characters.
	static const uint kTransferSlotCount = 18;                                               ///< Maximum number of characters read from a first-game roster.
	static const uint kTransferRecordSize = 127;                                             ///< Bytes in one first-game character record.
	static const uint kTransferRosterBytes = kTransferSlotCount * (kTransferRecordSize + 1); ///< Size of the first-game roster variant with slot information.
	static const uint kRecordSize = Data::kCharacterRecordSize;                              ///< Bytes in one packed MM2 character record.
	static const uint kRosterBytes = 0x1860;                                                 ///< Total bytes for adventurers and hirelings.
	static const uint kPersistentStateBytes = 0x805;                                         ///< Size of the additional state saved alongside the character records.

	/**
	 * Append an existing slot to the menu selection unless already selected or over the inn limits.
	 */
	bool addMember(uint slot);

	/**
	 * Count selected roster IDs in the inclusive range from first to last.
	 */
	uint countMembers(uint first, uint last) const;

	/**
	 * Mark a regular adventurer's slot free and clear the current party selection. Refuse hireling
	 * or missing records.
	 */
	bool deleteCharacter(uint slot);

	/**
	 * Check whether the menu party selection includes the roster slot.
	 */
	bool hasMember(uint slot) const;

	/**
	 * Compare the full town and flags byte with the inn location, without masking the high bit.
	 */
	bool isAtInn(uint slot, byte location) const;

	/**
	 * Check town and hireling availability for the roster list. Town zero includes all occupied towns.
	 */
	bool isVisibleAtTown(uint slot, byte town) const;

	/**
	 * Borrow the packed record for a slot, or return null if it falls outside the loaded data.
	 */
	const byte *record(uint slot) const;

	/**
	 * Read a fixed-width display name, replacing null bytes with spaces. A null record yields an
	 * empty string.
	 */
	static Common::String recordName(const byte *record);

	/**
	 * Remove the first occurrence of a roster slot from the menu party selection.
	 */
	void removeMember(uint slot);

	/**
	 * Replace a regular adventurer's name, truncating or padding to the field width. Reject
	 * missing slots, hirelings and empty names.
	 */
	bool renameCharacter(uint slot, const Common::String &name);

	/**
	 * Replace the menu selection with the resident party order. Reject a short buffer or more than
	 * eight members.
	 */
	bool readParty(const Common::Array<byte> &resident);

	/**
	 * Read party order, persistent state and character records from play. A new session also
	 * clears the trailing persistent byte. Return false on invalid data.
	 */
	bool readResident(Common::Array<byte> &resident, bool newSession = false);

	/**
	 * Copy the saved blocks from the packed stream to resident memory when loading, or pack them
	 * in the reverse direction. Reject undersized buffers.
	 */
	static bool transferPersistentState(byte *resident, uint residentSize, byte *stream,
			uint streamSize, bool load);

	/**
	 * Write party order and count to resident memory, filling unused positions with 0xffff. Return
	 * false if the selection or destination does not fit.
	 */
	bool writeParty(Common::Array<byte> &resident) const;

	/**
	 * Copy both character banks to resident memory, checking source and destination sizes.
	 */
	bool writeRecords(Common::Array<byte> &resident) const;

	/**
	 * Unpack saved world and party state into the resident buffer, returning whether the blocks fit.
	 */
	bool writeState(Common::Array<byte> &resident);

	/**
	 * Return the first free regular adventurer slot, or -1 if all are occupied.
	 */
	int findFreeSlot() const;

	/**
	 * Test the saved availability flag using a zero-based hireling index rather than a roster ID.
	 */
	bool isHirelingAvailable(uint index) const;

	/**
	 * Test whether the record exists and its town and flags byte is nonzero.
	 */
	bool isOccupied(uint slot) const;

	/**
	 * Initialize empty records and state, read the named roster and rebuild the selection from up
	 * to eight saved slots.
	 */
	void load(const Common::String &saveName);

	/**
	 * Return the town code without the high flag bit, or zero for a missing record.
	 */
	byte location(uint slot) const;

	/**
	 * Return the character name with surrounding whitespace removed.
	 */
	Common::String name(uint slot) const;

	/**
	 * Return the slot's fixed-width name including padding, or an empty string for a missing record.
	 */
	Common::String nameField(uint slot) const;

	/**
	 * Clear the party selection, hireling availability, explored tiles and return map after transfer.
	 */
	void resetImportedParty();

	/**
	 * Write the original roster layout to the save manager. Optionally replace the stored party
	 * order and count with the current selection. Report write or finalization failure.
	 */
	bool save(const Common::String &saveName, bool syncParty = true);

	/**
	 * Distinguishes an invalid inn operation from a valid choice that left the roster untouched.
	 */
	enum class InnChange {
		unchanged, ///< Leave the current selection intact.
		changed,   ///< The chosen party has changed.
		invalid    ///< The requested change could not be processed.
	};

	/**
	 * Initialize the first free regular slot at the starting inn using the selected identity and
	 * rolled stats. Return false if no record is available.
	 */
	bool createCharacter(byte classId, byte race, byte alignment, byte sex, const Common::String &name,
		const byte stats[Data::kRollCount]);

	/**
	 * Rebuild the adventurer bank from defaults and occupied MM1 transfer slots. Skip out-of-range
	 * destinations and return false if the transfer data cannot be read.
	 */
	bool importMM1Roster(const Common::Path &path);

	/**
	 * Clear the menu party selection and, when supplied, the resident slot list as well.
	 */
	void resetParty(Common::Array<byte> *resident = nullptr);

	/**
	 * Toggle a character at the selected inn in the supplied resident party or, without one, in
	 * the menu selection. Report whether the selection changed or the operation failed.
	 */
	InnChange toggleInnMember(uint slot, byte town, Common::Array<byte> *resident);

private:
	Common::Array<byte> _data;            ///< Packed adventurer records followed by hireling records.
	Common::Array<byte> _persistentState; ///< Original roster state, including hireling availability and the saved party.
	Common::Array<uint> _partySlots;      ///< Zero-based roster slots in the order selected for play.

	/**
	 * Return the byte offset of a slot relative to the start of the roster records.
	 */
	static uint recordOffset(uint slot) { return slot * kRecordSize; }
};

} // namespace MM2
} // namespace MM

#endif
