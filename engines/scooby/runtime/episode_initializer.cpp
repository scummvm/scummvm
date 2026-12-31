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

#include "scooby/runtime/episode_initializer.h"

#include "common/scummsys.h"
#include "common/algorithm.h"

namespace Scooby {

void EpisodeInitializer::initialize(int episodeIndex) {
	int descriptorOffset =
		static_cast<int>(_rom.readUInt32(
			kDescriptorTableOffset + episodeIndex * static_cast<int>(sizeof(uint32))));

	Common::fill(_state.progressStateBytes.begin(), _state.progressStateBytes.end(), 0);

	int progressStartOffset = static_cast<int>(_rom.readUInt32(descriptorOffset));
	int progressEndOffset = static_cast<int>(_rom.readUInt32(descriptorOffset + static_cast<int>(sizeof(uint32))));
	Span<const uint8> progressBytes =
		_rom.readBytes(progressStartOffset, progressEndOffset - progressStartOffset);
	Common::copy(progressBytes.begin(), progressBytes.end(), _state.progressStateBytes.begin());

	int initialRoomOffset = static_cast<int>(_rom.readUInt32(descriptorOffset + kInitialRoomPointerOffset));
	_state.roomId = _rom.readInt16(initialRoomOffset);
}
} // namespace Scooby
