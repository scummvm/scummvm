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

#include "common/file.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/adv/halge/inventory.h"

namespace NGI {

namespace Halge {

Inventory::Inventory() {
	for (int i = 0; i < kItems; i++)
		_state[i] = 0;
}

// Inventory_load (4087E0)
void Inventory::load(const Common::String &file) {
	Common::File stream;

	if (!stream.open(Common::Path(file)))
		return;

	for (int i = 0; i < kItems; i++) {
		const int value = stream.readSint32LE();

		_state[i] = value;

		if (value == 1)
			warning("STUB/untested: Inventory::load: the item %d is added to the strip", i);
	}
}

// Inventory_save (4088E0)
void Inventory::save(const Common::String &file) const {
	Common::ScopedPtr<Common::OutSaveFile> stream(g_system->getSavefileManager()->openForSaving(file));

	if (!stream)
		return;

	for (int i = 0; i < kItems; i++)
		stream->writeSint32LE(_state[i]);
}

// Inventory_dropHeld (407E90)
void Inventory::dropHeld(bool use) {
	// nothing is held while the strip is not ported
}

} // End of namespace Halge

} // End of namespace NGI
