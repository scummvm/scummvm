/*
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 */

#ifndef LINGODEC_NAMES_H
#define LINGODEC_NAMES_H

#include "common/array.h"
#include "common/stablemap.h"

namespace Common {
class SeekableReadStream;
class String;
}

namespace LingoDec {

/* StandardNames */

namespace StandardNames {
extern const char *const opcodeNamesS[];
extern const char *const opcodeNamesM[];
extern const char *const binaryOpNames[23];
extern const char *const chunkTypeNames[5];
extern const char *const putTypeNames[4];

extern const char *const moviePropertyNames[12];
extern const char *const whenEventNames[6];
extern const char *const menuPropertyNames[3];
extern const char *const menuItemPropertyNames[5];
extern const char *const soundPropertyNames[2];
extern const char *const spritePropertyNames[43];
extern const char *const animationPropertyNames[41];
extern const char *const animation2PropertyNames[6];
extern const char *const memberPropertyNames[20];

Common::String getOpcodeName(byte id);

template<uint N>
const char *getName(const char *const (&names)[N], uint id) {
	return id < N ? names[id] : "ERROR";
}
}

/* ScriptNames */

struct ScriptNames {
	int32 unknown0 = 0;
	int32 unknown1 = 0;
	uint32 len1 = 0;
	uint32 len2 = 0;
	uint16 namesOffset = 0;
	uint16 namesCount = 0;
	Common::Array<Common::String> names;

	unsigned int version;

	ScriptNames(unsigned int version_) : version(version_) {}
	void read(Common::SeekableReadStream &stream);
	bool validName(int id) const;
	Common::String getName(int id) const;
};

} // namespace LingoDec

#endif // LINGODEC_NAMES_H
