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

#ifndef SCOOBY_FLAG_UTILS_H
#define SCOOBY_FLAG_UTILS_H

// Readable bit-flag helpers. flagIsSet is true when any bit of bitMask is set in flags; flagIsClear is true when
// none of them are. Use an explicit comparison when every bit of a multi-bit mask must be set. setFlag and
// clearFlag set or clear every bit of bitMask in flags, leaving the other bits unchanged.

namespace Scooby {

template<typename Flags, typename Mask>
inline bool flagIsSet(Flags flags, Mask bitMask) {
	return (flags & bitMask) != 0;
}

template<typename Flags, typename Mask>
inline bool flagIsClear(Flags flags, Mask bitMask) {
	return (flags & bitMask) == 0;
}

template<typename Flags, typename Mask>
inline void setFlag(Flags &flags, Mask bitMask) {
	flags = static_cast<Flags>(flags | bitMask);
}

template<typename Flags, typename Mask>
inline void clearFlag(Flags &flags, Mask bitMask) {
	flags = static_cast<Flags>(flags & ~bitMask);
}
} // namespace Scooby

#endif // SCOOBY_FLAG_UTILS_H
