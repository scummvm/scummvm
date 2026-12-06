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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "common/endian.h"
#include "common/random.h"
#include "common/savefile.h"
#include "mm/mm2/formats/resident_random.h"
#include "mm/mm2/internal.h"

namespace MM {
namespace MM2 {

static const uint kPersistentStateBytes = 0x805;

static const uint kSavedPartySlotsOffset = 40;

static const uint kSavedPartyCountOffset = 56;

Common::String MM2Engine::menu2RosterSaveName() const {
	return Common::String::format("%s-roster.dat", _targetName.c_str());
}

uint MM2Engine::menu2RosterOffset(uint slot) const {
	return slot * 0x82;
}

bool MM2Engine::isRosterSlotOccupied(uint slot) const {
	const uint offset = menu2RosterOffset(slot) + 0x0b;
	return offset < _menu2Roster.size() && _menu2Roster[offset] != 0;
}

int MM2Engine::findMenu2FreeRosterSlot() const {
	for (uint slot = 0; slot < 24; ++slot) {
		if (!isRosterSlotOccupied(slot))
			return slot;
	}

	return -1;
}

Common::String MM2Engine::menu2RosterName(uint slot) const {
	Common::String name = menu2RosterNameField(slot);
	name.trim();
	return name;
}

Common::String MM2Engine::menu2RosterNameField(uint slot) const {
	const uint offset = menu2RosterOffset(slot);
	Common::String name;

	if (offset + 10 > _menu2Roster.size())
		return name;

	for (uint i = 0; i < 10; ++i) {
		const char c = _menu2Roster[offset + i];
		name += c ? c : ' ';
	}
	return name;
}

byte MM2Engine::menu2RosterLocation(uint slot) const {
	const uint offset = menu2RosterOffset(slot) + 0x0b;
	return offset < _menu2Roster.size() ? (_menu2Roster[offset] & 0x7f) : 0;
}

void MM2Engine::loadMenu2ItemNames() {
	if (!_menu2ItemNames.empty())
		return;

	Common::File file;
	if (!file.open("items.dat") && !file.open("ITEMS.DAT"))
		return;

	const uint count = file.size() / 20;
	_menu2ItemNames.resize(count);
	for (uint i = 0; i < count; ++i) {
		char record[21];
		file.read(record, 20);
		record[20] = '\0';
		_menu2ItemNames[i] = record;
	}
}

void MM2Engine::loadMenu2Roster() {
	_menu2Roster.resize(0x1860);
	Common::fill(_menu2Roster.begin(), _menu2Roster.end(), 0);
	_menu2PersistentState.resize(kPersistentStateBytes);
	Common::fill(_menu2PersistentState.begin(), _menu2PersistentState.end(), 0);
	for (uint i = 0; i < 16; ++i)
		_menu2PersistentState[kSavedPartySlotsOffset + i] = 0xff;

	Common::InSaveFile *save = g_system->getSavefileManager()->openForLoading(
		menu2RosterSaveName());
	if (!save)
		save = g_system->getSavefileManager()->openForLoading("roster.dat");

	if (save) {
		const uint32 rosterRead = save->read(_menu2Roster.data(), _menu2Roster.size());
		const uint32 stateRead = save->read(_menu2PersistentState.data(), _menu2PersistentState.size());
		const bool failed = save->err() || rosterRead != _menu2Roster.size() ||
				stateRead < _menu2PersistentState.size() - 1;
		delete save;
		if (failed)
			error("MM2: Could not read complete roster save");
	} else {
		Common::File file;
		if (file.open("roster.dat") || file.open("ROSTER.DAT")) {
			const uint32 rosterRead = file.read(_menu2Roster.data(), _menu2Roster.size());
			const uint32 stateRead = file.read(_menu2PersistentState.data(), _menu2PersistentState.size());
			if (file.err() || rosterRead != _menu2Roster.size() || stateRead < _menu2PersistentState.size() - 1)
				error("MM2: Could not read complete roster data");
		}
	}

	_menu2PartySlots.clear();
	const uint count = READ_LE_UINT16(&_menu2PersistentState[kSavedPartyCountOffset]);
	for (uint i = 0; i < count && i < 8; ++i) {
		const uint slot = READ_LE_UINT16(&_menu2PersistentState[kSavedPartySlotsOffset + i * 2]);
		_menu2PartySlots.push_back(slot);
	}
}

bool MM2Engine::saveMenu2Roster(bool syncParty) {
	if (_menu2Roster.size() < 0x1860 || _menu2PersistentState.size() < kPersistentStateBytes)
		return false;

	if (syncParty) {
		for (uint i = 0; i < 8; ++i)
			writeMenu2Word(_menu2PersistentState, kSavedPartySlotsOffset + i * 2,
				i < _menu2PartySlots.size() ? _menu2PartySlots[i] : 0xffff);
		writeMenu2Word(_menu2PersistentState, kSavedPartyCountOffset, _menu2PartySlots.size());
	}

	Common::OutSaveFile *out = g_system->getSavefileManager()->openForSaving(
		menu2RosterSaveName());
	if (!out)
		return false;

	out->write(_menu2Roster.data(), 0x1860);
	out->write(_menu2PersistentState.data(), _menu2PersistentState.size());
	out->finalize();
	const bool err = out->err();
	delete out;
	return !err;
}

void MM2Engine::resetMenu2Party() {
	_menu2PartySlots.clear();
}

} // namespace MM2
} // namespace MM
