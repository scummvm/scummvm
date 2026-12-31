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

#ifndef MM_MM2_SAVEGAME_H
#define MM_MM2_SAVEGAME_H

#include "common/array.h"
#include "common/endian.h"

namespace MM {
namespace MM2 {

/**
 * ScummVM save data held until the play view can restore it.
 * This is separate from the original roster file. The structure is not written as native bytes.
 */
struct SavePayload {
	/**
	 * Layout of the engine payload, excluding the ScummVM extended save header.
	 */
	enum : uint32 {
		kMagic = MKTAG('M', 'M', '2', 'S'), ///< Signature identifying an MM2 save.
		kVersion = 2,                       ///< Version that includes the display pages.
		kResidentSize = 0x10000,            ///< Size of the resident block in bytes.
		kWidth = 320,                       ///< Pixels per row.
		kHeight = 200,                      ///< Rows per page.
		kPageSize = kWidth * kHeight        ///< Bytes per indexed page.
	};
	Common::Array<byte> resident; ///< Saved resident game state, exactly 64 KiB.
	Common::Array<byte> pages;    ///< Two indexed display pages in version 2; empty for older saves.
	byte frame = 0;               ///< Animation frame to resume, 1 to 3.
	byte renderMode = 0;          ///< Page encoding: 0 for EGA, 1 for CGA. A mode change requires a redraw.
};

} // namespace MM2
} // namespace MM

#endif
