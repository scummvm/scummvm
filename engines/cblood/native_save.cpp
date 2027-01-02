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
 */

#include "cblood/native_save.h"

namespace CBlood {
namespace NativeSave {

void prepare(byte *workspace, const byte *selected, const byte *packed, byte *runtime, const byte *clock) {
	memcpy(workspace + kSelectedOffset, selected, kSelectedSize);
	memcpy(workspace + kPackedOffset, packed, kPackedSize);
	memcpy(runtime + kClockOffset, clock, kClockSize);
	memcpy(workspace + kRuntimeOffset, runtime, kRuntimeSize);
}

LoadResult restore(
		const byte *workspace, uint32 readCount, bool readFailed, byte *selected, byte *packed, byte *runtime) {
	if (readFailed || readCount != kFileSize)
		return kInvalidRead;

	memcpy(selected, workspace + kSelectedOffset, kSelectedSize);
	memcpy(packed, workspace + kPackedOffset, kPackedSize);
	memcpy(runtime, workspace + kRuntimeOffset, kRuntimeSize);

	return kLoaded;
}

} // namespace NativeSave
} // namespace CBlood
