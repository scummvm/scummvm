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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 *
 * This file is dual-licensed.
 * In addition to the GPLv3 license mentioned above, this code is also
 * licensed under LGPL 2.1. See LICENSES/COPYING.LGPL file for the
 * full text of the license.
 *
 */

#ifndef GOB_PREGOB_ONCEUPON_CHECKPOINT_H
#define GOB_PREGOB_ONCEUPON_CHECKPOINT_H

#include "common/error.h"

#include "gob/pregob/onceupon/scene.h"

namespace Common {
class SeekableReadStream;
class WriteStream;
}

namespace Gob {

namespace OnceUpon {

// A committed entry, independent of the live scene's partial progress.
struct Checkpoint {
	Progress progress;
	uint32 randomSeed;
	byte room, energy;
	bool valid;
	Checkpoint() : randomSeed(0), room(0), energy(0), valid(false) {}
	bool intro() const { return valid && progress.section == 0; }
	bool forest() const {
		return progress.section == 4 || progress.section == 8 || progress.section == 12;
	}

	bool isValid() const;
	Common::ErrorCode write(Common::WriteStream &stream, byte title, uint32 platform,
		byte language, int16 maximumSection) const;
	Common::ErrorCode read(Common::SeekableReadStream &stream, byte title, uint32 platform, byte language);
};

} // End of namespace OnceUpon

} // End of namespace Gob

#endif // GOB_PREGOB_ONCEUPON_CHECKPOINT_H
