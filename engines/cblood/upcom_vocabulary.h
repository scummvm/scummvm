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

#ifndef CBLOOD_UPCOM_VOCABULARY_H
#define CBLOOD_UPCOM_VOCABULARY_H

#include "common/scummsys.h"

namespace CBlood {
namespace UpcomVocabulary {

enum {
	kIconRows = 18,
	kBitmapBytes = kIconRows * 2,
	kHeaderSize = 2,
	kIconSize = kHeaderSize + kBitmapBytes,
	kIconCount = 128,
	kSavedWords = 111,
	kMappingSize = 0x7e,
	kMappedWords = 122,
	kIconBase = 0x100,
	kSourceStart = 0x80,
	kBitmapEnd = kIconBase + kIconCount * kBitmapBytes,
	kWorkspaceSize = kIconBase + kIconCount * kIconSize,
	kStatusEnd = kIconBase + (kSavedWords - 1) * kIconSize + kHeaderSize,
	kRevealSize = 0x1180,
	kHidden = 1,
	kBlank = 4
};

inline uint32 iconOffset(uint16 symbol) {
	return kIconBase + (uint32)symbol * kIconSize;
}

bool readHeader(const byte *icons, uint size, uint16 symbol, uint16 &header);

void restoreStatus(byte *icons, const byte *flags);

bool unpack(const byte *ikon, uint size, const byte *flags, byte *work, uint workSize);

struct Script {
	uint32 start, companion;
};

bool lookup(const byte *dik, uint size, uint16 race, Script &script);

bool reveal(byte *dik, uint size, byte *icons, uint iconSize, const Script &script);

bool select(byte *dik, uint size, uint16 race, byte *icons, uint iconSize, Script &script);

} // namespace UpcomVocabulary
} // namespace CBlood

#endif
