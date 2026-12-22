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

#include "cblood/upcom_data.h"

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

inline bool readHeader(const byte *icons, uint size, uint16 symbol, uint16 &header) {
	const uint offset = iconOffset(symbol);
	if (offset + kHeaderSize > size)
		return false;

	header = READ_BE_UINT16(icons + offset);
	return true;
}

inline void restoreStatus(byte *icons, const byte *flags) {
	for (uint i = 0; i < kSavedWords; ++i)
		icons[iconOffset(i) + 1] = flags[i];
}

inline bool unpack(const byte *ikon, uint size, const byte *flags, byte *work, uint workSize) {
	if (size < kBitmapEnd - kSourceStart || workSize < kWorkspaceSize || size > workSize - kSourceStart)
		return false;

	memcpy(work + kSourceStart, ikon, size);
	int source = kBitmapEnd, destination = kWorkspaceSize, header = kMappingSize + kIconCount;

	for (int i = 0; i < kIconCount; ++i) {
		source -= kBitmapBytes;
		destination -= kBitmapBytes;
		memmove(work + destination, work + source, kBitmapBytes);
		destination -= kHeaderSize;
		work[destination] = work[--header];
		work[destination + 1] = 0;
	}

	for (int i = kMappedWords - 1; i >= 0; --i)
		work[work[header + i]] = (byte)i;

	restoreStatus(work, flags);

	return true;
}

struct Script {
	uint32 start, companion;
};

inline bool lookup(const byte *dik, uint size, uint16 race, Script &script) {
	if (race >= Alien::kRaces || size < Dialogue::kScripts)
		return false;

	const uint kScriptBase = 0xf24;
	const uint kSentenceOffset = 16;
	const uint kMaskOffset = 20;
	const byte *descriptor = dik + Dialogue::kRaceTable + (uint)race * Dialogue::kRaceStride;
	const uint64 scriptBase = (uint64)Dialogue::kScripts + READ_BE_UINT32(dik + kScriptBase);
	const uint64 start = scriptBase + READ_BE_UINT32(descriptor + kSentenceOffset);
	const uint64 companion = (uint64)Dialogue::kScripts + READ_BE_UINT32(descriptor + kMaskOffset);

	if (start >= size || companion >= size)
		return false;

	script.start = (uint32)start;
	script.companion = (uint32)companion;
	return true;
}

inline bool reveal(byte *dik, uint size, byte *icons, uint iconSize, const Script &script) {
	if (iconSize < kRevealSize || script.start >= size)
		return false;

	for (uint i = 0; i < kSavedWords; ++i)
		icons[iconOffset(i) + 1] |= kHidden;

	uint32 cursor = script.start;

	for (;;) {
		if (cursor >= size)
			return false;

		const Dialogue::Record record(dik[cursor]);
		if (!record.fits(cursor, size) || record.next(cursor) >= size)
			return false;

		const uint32 end = record.next(cursor);
		if (record.kind == Dialogue::kSentence && record.length) {
			dik[cursor + 1] &= ~Dialogue::kVisited;
			for (uint32 p = cursor + Dialogue::kRecordHeader; p < end;) {
				const byte token = dik[p];
				const uint32 status = iconOffset(icons[token]) + 1;

				if (status >= iconSize)
					return false;

				icons[status] &= ~kHidden;

				const uint bytes = Dialogue::tokenLength(token);
				if (bytes > end - p)
					return false;

				p += bytes;
			}
		}

		cursor = end;

		if (dik[cursor] == Dialogue::kEnd)
			return true;
	}
}

inline bool select(byte *dik, uint size, uint16 race, byte *icons, uint iconSize, Script &script) {
	return lookup(dik, size, race, script) && reveal(dik, size, icons, iconSize, script);
}

} // namespace UpcomVocabulary
} // namespace CBlood

#endif
