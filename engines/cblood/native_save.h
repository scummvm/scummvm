/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers. See the COPYRIGHT file.
 * Distributed under the GNU General Public License, version 3 or later.
 * See the COPYING file for details.
 */
#ifndef CBLOOD_NATIVE_SAVE_H
#define CBLOOD_NATIVE_SAVE_H

#include "common/scummsys.h"
#include <cstring>

namespace CBlood {
namespace NativeSave {

enum {
	kFileSize = 0x1000,
	kSelectedOffset = 0x18,
	kSelectedSize = 4,
	kPackedOffset = 0x1c,
	kPackedSize = 0x100,
	kRuntimeOffset = 0x11c,
	kRuntimeSize = 0x3ac,
	kClockOffset = 0x13,
	kClockSize = 6
};

enum LoadResult { kInvalidRead, kLoaded };

inline bool isSave(uint16 elapsed) {
	return elapsed > 499;
}

inline void prepare(byte *workspace, const byte *selected, const byte *packed,
		byte *runtime, const byte *clock) {
	memcpy(workspace + kSelectedOffset, selected, kSelectedSize);
	memcpy(workspace + kPackedOffset, packed, kPackedSize);
	memcpy(runtime + kClockOffset, clock, kClockSize);
	memcpy(workspace + kRuntimeOffset, runtime, kRuntimeSize);
}

inline LoadResult restore(const byte *workspace, uint32 readCount, bool readFailed,
		byte *selected, byte *packed, byte *runtime) {
	if (readFailed || readCount != kFileSize)
		return kInvalidRead;
	memcpy(selected, workspace + kSelectedOffset, kSelectedSize);
	memcpy(packed, workspace + kPackedOffset, kPackedSize);
	memcpy(runtime, workspace + kRuntimeOffset, kRuntimeSize);
	return kLoaded;
}

} // namespace NativeSave
} // namespace CBlood
#endif
