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
 */

#include "common/endian.h"
#include "mm/mm2/gfx/animation.h"
#include "mm/mm2/utils/random.h"

namespace MM {
namespace MM2 {
namespace Gfx {

static uint32 g_animationRandomDraws = 0;

static uint32 g_animationDepth = 0;

bool isAnimationActive() {
	return g_animationDepth != 0;
}

uint32 getAnimationRandomDraws() {
	return g_animationRandomDraws;
}

static bool waitPlayAnimation(byte *resident, uint16 &key, PlayAnimationServices &services) {
	while (resident[0x50f8]) {
		--resident[0x50f8];
		if (!services.waitAnimationTick(key)) return false;
		if (key) return true;
	}
	key = 0;
	return true;
}

static bool drawAnimationSequence(byte *resident, byte sequence, uint16 &ax, PlayAnimationServices &services) {
	uint16 cursor = READ_LE_UINT16(resident + 0x50fd);
	if (cursor == 0xffff) {
		if (!sequence) return false;
		cursor = 0x9e48;
		for (uint i = 0; i < sequence; ++i) {
			uint searched = 0;
			while (resident[cursor++] != 0xff) {
				if (++searched == 0x10000) return false;
			}
		}
	}
	for (;;) {
		const byte frame = resident[cursor++];
		if (frame == 0xff) {
			WRITE_LE_UINT16(resident + 0x50fd, 0xffff);
			ax = 0;
			return true;
		}
		const uint16 selected = int8(frame) >= int8(resident[0x9f76]) ? 0 : frame;
		if (!services.drawAnimationFrame(selected, READ_LE_UINT16(resident + 0x50f9), READ_LE_UINT16(resident + 0x50fb)))
			return false;
		resident[0x50f8] = resident[cursor++];
		if (!waitPlayAnimation(resident, ax, services)) return false;
		if (resident[0x50ff] == 0xff || ax) return true;
	}
}

bool processPlayAnimationStep(byte *resident, uint residentSize, uint16 &ax, PlayAnimationServices &services) {
	struct AnimationDepth {
		AnimationDepth() { ++g_animationDepth; }
		~AnimationDepth() { --g_animationDepth; }
	} animationDepth;
	if (!resident || residentSize < 0x10000) return false;
	WRITE_LE_UINT16(resident + 0x50f9, resident[0x3ce] == 2 ? 0x10 : 0x40);
	WRITE_LE_UINT16(resident + 0x50fb, resident[0x3ce] == 2 ? 0x0c : 0x20);
	if (READ_LE_UINT16(resident + 0x9f7c) == 0xffff) {
		resident[0x50f8] = 0;
		WRITE_LE_UINT16(resident + 0x50fd, 0xffff);
		WRITE_LE_UINT16(resident + 0x9f7c, 0);
	}
	if (resident[0x50f8]) {
		if (!waitPlayAnimation(resident, ax, services)) return false;
		if (ax) return true;
	}
	for (;;) {
		if (READ_LE_UINT16(resident + 0x50fd) == 0xffff) {
			uint16 cursor = READ_LE_UINT16(resident + 0x9f7c);
			byte sequence = resident[uint16(0x9e48 + cursor)];
			if (sequence == 0xff) {
				if (resident[0x50ff] != 0xfd) {
					ax = (ax & 0xff00) | 0xff;
					return true;
				}
				WRITE_LE_UINT16(resident + 0x9f7c, 0);
				sequence = resident[0x9e48];
			}
			ax = (ax & 0xff00) | sequence;
			if (sequence & 0x80) {
				++g_animationRandomDraws;
				if (!residentRandomRange(resident, 1, sequence & 0x7f, ax)) return false;
			}
		}
		if (!drawAnimationSequence(resident, byte(ax), ax, services)) return false;
		if (resident[0x50ff] != 0xfd) return true;
		uint16 cursor = READ_LE_UINT16(resident + 0x9f7c);
		++cursor;
		const byte delay = resident[uint16(0x9e48 + cursor)];
		WRITE_LE_UINT16(resident + 0x9f7c, uint16(cursor + 1));
		if (ax) return true;
		resident[0x50f8] = delay;
		if (!waitPlayAnimation(resident, ax, services)) return false;
		if (ax) return true;
	}
}

bool applyMonsterAnimation(const MonsterAnimationResource &animation, byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || !animation.frameCount())
		return false;
	for (uint i = 0; i < 300; ++i)
		resident[0x9e48 + i] = animation.metadata()[i];
	if (animation.pictureId() == 10) {
		for (uint i = 0; i < 36; ++i)
			resident[0x9e48 + i] = resident[0x4b92 + i];
	}
	resident[0x9f76] = byte(animation.frameCount());
	if (animation.format() == kImageFormatEGA16)
		WRITE_LE_UINT16(resident + 0x9f78, animation.metadataLength());
	WRITE_LE_UINT16(resident + 0x9f7c, 0xffff);
	resident[0x9f74] = 0xff;
	uint16 special = 0;
	for (uint i = 0; i < 24; ++i) {
		if (resident[0x4bb6 + i] == byte(animation.pictureId())) {
			special = 1;
			break;
		}
	}
	WRITE_LE_UINT16(resident + 0x9f7e, special);
	return true;
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
