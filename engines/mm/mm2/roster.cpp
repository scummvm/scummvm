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
#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "mm/mm2/roster.h"

namespace MM {
namespace MM2 {

static const uint kSavedPartySlotsOffset = 40;
static const uint kSavedPartyCountOffset = 56;

static void writeWord(Common::Array<byte> &data, uint offset, uint16 value) {
	if (offset + 1 < data.size())
		WRITE_LE_UINT16(&data[offset], value);
}

bool Roster::isOccupied(uint slot) const {
	const uint offset = recordOffset(slot) + 0x0b;
	return offset < _data.size() && _data[offset] != 0;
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
	const uint offset = recordOffset(slot);
	Common::String result;
	if (offset + 10 > _data.size())
		return result;
	for (uint i = 0; i < 10; ++i) {
		const char c = _data[offset + i];
		result += c ? c : ' ';
	}
	return result;
}

byte Roster::location(uint slot) const {
	const uint offset = recordOffset(slot) + 0x0b;
	return offset < _data.size() ? (_data[offset] & 0x7f) : 0;
}

void Roster::load(const Common::String &saveName) {
	_data.resize(kRosterBytes);
	Common::fill(_data.begin(), _data.end(), 0);
	_persistentState.resize(kPersistentStateBytes);
	Common::fill(_persistentState.begin(), _persistentState.end(), 0);
	for (uint i = 0; i < 16; ++i)
		_persistentState[kSavedPartySlotsOffset + i] = 0xff;

	Common::InSaveFile *save = g_system->getSavefileManager()->openForLoading(saveName);
	if (!save)
		save = g_system->getSavefileManager()->openForLoading("roster.dat");

	if (save) {
		const uint32 rosterRead = save->read(_data.data(), _data.size());
		const uint32 stateRead = save->read(_persistentState.data(), _persistentState.size());
		const bool failed = save->err() || rosterRead != _data.size() ||
				stateRead < _persistentState.size() - 1;
		delete save;
		if (failed)
			error("MM2: Could not read complete roster save");
	} else {
		Common::File file;
		if (file.open("roster.dat")) {
			const uint32 rosterRead = file.read(_data.data(), _data.size());
			const uint32 stateRead = file.read(_persistentState.data(), _persistentState.size());
			if (file.err() || rosterRead != _data.size() || stateRead < _persistentState.size() - 1)
				error("MM2: Could not read complete roster data");
		}
	}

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

void ItemNames::load() {
	if (!_names.empty())
		return;

	Common::File file;
	if (!file.open("items.dat"))
		return;

	const uint count = file.size() / 20;
	_names.resize(count);
	for (uint i = 0; i < count; ++i) {
		char record[21];
		file.read(record, 20);
		record[20] = '\0';
		_names[i] = record;
	}
}

} // namespace MM2
} // namespace MM
