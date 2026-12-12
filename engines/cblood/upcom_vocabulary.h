/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#ifndef CBLOOD_UPCOM_VOCABULARY_H
#define CBLOOD_UPCOM_VOCABULARY_H

#include "common/endian.h"

namespace CBlood {
namespace UpcomVocabulary {

inline bool unpack(const byte *ikon, uint size, const byte *flags, byte *work, uint workSize) {
	if (size < 0x1280 || workSize < 0x1400 || size > workSize - 0x80) return false;
	memcpy(work + 0x80, ikon, size);
	int source = 0x1300, destination = 0x1400, header = 0xfe;
	for (int i = 0; i < 128; ++i) {
		source -= 36; destination -= 36;
		memmove(work + destination, work + source, 36);
		destination -= 2;
		work[destination] = work[--header];
		work[destination + 1] = 0;
	}
	for (int i = 0x79; i >= 0; --i) work[work[header + i]] = byte(i);
	for (int i = 0; i < 111; ++i) work[0x101 + i * 38] = flags[i];
	return true;
}

struct Script {
	uint32 start, companion;
};

inline bool lookup(const byte *dik, uint size, uint16 race, Script &script) {
	if (race >= 16 || size < 0x1a30) return false;
	const uint32 descriptor = 0x1830 + uint32(race) * 32;
	const uint64 start = uint64(0x1a30) + READ_BE_UINT32(dik + 0xf24) + READ_BE_UINT32(dik + descriptor + 16);
	const uint64 companion = uint64(0x1a30) + READ_BE_UINT32(dik + descriptor + 20);
	if (start >= size || companion >= size) return false;
	script.start = uint32(start); script.companion = uint32(companion);
	return true;
}

inline bool reveal(byte *dik, uint size, byte *icons, uint iconSize, const Script &script) {
	if (iconSize < 0x1180 || script.start >= size) return false;
	for (int i = 0; i < 111; ++i) icons[0x101 + i * 38] |= 1;
	uint32 cursor = script.start;
	for (;;) {
		if (cursor + 2 > size) return false;
		const byte header = dik[cursor];
		const uint32 length = header & 0x1f;
		const uint32 payload = cursor + 2;
		if (length > size - payload || payload + length >= size) return false;
		if (!(header & 0xe0) && length) {
			dik[cursor + 1] &= 0x7f;
			for (uint32 p = payload; p < payload + length;) {
				const byte token = dik[p++];
				const uint32 status = 0x101 + uint32(icons[token]) * 38;
				if (status >= iconSize) return false;
				icons[status] &= 0xfe;
				if (token < 4) {
					if (p + 2 > payload + length) return false;
					p += 2;
				}
			}
		}
		cursor = payload + length;
		if (dik[cursor] == 0xff) return true;
	}
}

inline bool select(byte *dik, uint size, uint16 race, byte *icons, uint iconSize, Script &script) {
	return lookup(dik, size, race, script) && reveal(dik, size, icons, iconSize, script);
}

} // namespace UpcomVocabulary
} // namespace CBlood
#endif
