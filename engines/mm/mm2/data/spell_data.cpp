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

#include "common/file.h"
#include "common/textconsole.h"
#include "mm/mm2/data/spell_data.h"

namespace MM {
namespace MM2 {

void SpellData::load() {
	Common::File spells;
	if (!spells.open("spells.dat"))
		error("MM2: Could not open spells.dat");
	_metadata.resize(0xc0);
	if (spells.read(_metadata.data(), _metadata.size()) != _metadata.size())
		error("MM2: Could not read spell metadata");
}

} // namespace MM2
} // namespace MM
