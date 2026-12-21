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

#include "mm/mm2/data/resident.h"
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

AnimationResult AnimationPlayback::advance(byte *resident, uint size, uint16 &key,
		const std::function<bool(uint16, uint16, uint16)> &drawFrame) {
	if (!resident || size < 0x10000)
		return kAnimationInvalid;
	for (;;) {
		switch (_phase) {
		case kStart:
			WRITE_LE_UINT16(resident + Data::kAnimationDrawX, resident[Data::kPanelMode] == Data::kCombatPanel ? 0x10 : 0x40);
			WRITE_LE_UINT16(resident + Data::kAnimationDrawY, resident[Data::kPanelMode] == Data::kCombatPanel ? 0x0c : 0x20);
			if (READ_LE_UINT16(resident + Data::kMonsterAnimationCursor) == 0xffff) {
				resident[Data::kAnimationPlaybackState] = 0;
				WRITE_LE_UINT16(resident + 0x50fd, 0xffff);
				WRITE_LE_UINT16(resident + Data::kMonsterAnimationCursor, 0);
			}
			if (resident[Data::kAnimationPlaybackState]) {
				--resident[Data::kAnimationPlaybackState];
				_phase = kInitialDelay;
				return kAnimationWait;
			}
			_phase = kSelectSequence;
			break;
		case kInitialDelay:
		case kFrameDelay:
		case kSequenceDelay:
			if (!key && resident[Data::kAnimationPlaybackState]) {
				--resident[Data::kAnimationPlaybackState];
				return kAnimationWait;
			}
			if (_phase == kFrameDelay)
				_phase = key || resident[Data::kAnimationFrameCommand] == Data::kStopAnimation ? kFinishSequence : kDrawFrame;
			else if (key) {
				_phase = kStart;
				return kAnimationDone;
			} else {
				_phase = kSelectSequence;
			}
			break;
		case kSelectSequence:
			_frameCursor = READ_LE_UINT16(resident + 0x50fd);
			if (_frameCursor == 0xffff) {
				const uint16 cursor = READ_LE_UINT16(resident + Data::kMonsterAnimationCursor);
				byte sequence = resident[(uint16)(Data::kResourceScratchPrefix + cursor)];
				if (sequence == 0xff) {
					if (resident[Data::kAnimationFrameCommand] != Data::kLoopAnimation) {
						key = (key & 0xff00) | 0xff;
						_phase = kStart;
						return kAnimationDone;
					}
					WRITE_LE_UINT16(resident + Data::kMonsterAnimationCursor, 0);
					sequence = resident[Data::kResourceScratchPrefix];
				}
				key = (key & 0xff00) | sequence;
				if (sequence & 0x80) {
					++g_animationRandomDraws;
					if (!residentRandomRange(resident, 1, sequence & 0x7f, key))
						return kAnimationInvalid;
				}
				if (!(byte)key)
					return kAnimationInvalid;
				_frameCursor = Data::kResourceScratchPrefix;
				for (uint i = 0; i < (byte)key; ++i) {
					uint searched = 0;
					while (resident[_frameCursor++] != 0xff)
						if (++searched == 0x10000)
							return kAnimationInvalid;
				}
			}
			_phase = kDrawFrame;
			break;
		case kDrawFrame: {
			const byte frame = resident[_frameCursor++];
			key = 0;
			if (frame == 0xff) {
				WRITE_LE_UINT16(resident + 0x50fd, 0xffff);
				_phase = kFinishSequence;
				break;
			}
			const uint16 selected = (int8)frame >= (int8)resident[Data::kMonsterFrameCount] ? 0 : frame;
			if (!drawFrame(selected, READ_LE_UINT16(resident + Data::kAnimationDrawX),
					READ_LE_UINT16(resident + Data::kAnimationDrawY)))
				return kAnimationInvalid;
			resident[Data::kAnimationPlaybackState] = resident[_frameCursor++];
			_phase = kFrameDelay;
			if (resident[Data::kAnimationPlaybackState]) {
				--resident[Data::kAnimationPlaybackState];
				return kAnimationWait;
			}
			break;
		}
		case kFinishSequence: {
			if (resident[Data::kAnimationFrameCommand] != Data::kLoopAnimation) {
				_phase = kStart;
				return kAnimationDone;
			}
			const uint16 cursor = READ_LE_UINT16(resident + Data::kMonsterAnimationCursor) + 1;
			const byte delay = resident[(uint16)(Data::kResourceScratchPrefix + cursor)];
			WRITE_LE_UINT16(resident + Data::kMonsterAnimationCursor, (uint16)(cursor + 1));
			if (key) {
				_phase = kStart;
				return kAnimationDone;
			}
			resident[Data::kAnimationPlaybackState] = delay;
			_phase = kSequenceDelay;
			if (resident[Data::kAnimationPlaybackState]) {
				--resident[Data::kAnimationPlaybackState];
				return kAnimationWait;
			}
			break;
		}
		}
	}
}

bool processPlayAnimationStep(byte *resident, uint residentSize, uint16 &key, BlockingAnimationServices &services) {
	struct AnimationDepth {
		AnimationDepth() { ++g_animationDepth; }
		~AnimationDepth() { --g_animationDepth; }
	} depth;
	AnimationPlayback playback;
	for (;;) {
		const AnimationResult result = playback.advance(resident, residentSize, key,
			[&services](uint16 frame, uint16 x, uint16 y) { return services.drawAnimationFrame(frame, x, y); });
		if (result != kAnimationWait)
			return result == kAnimationDone;
		if (!services.waitAnimationTick(key))
			return false;
	}
}

bool applyMonsterAnimation(const MonsterAnimationResource &animation, byte *resident, uint residentSize) {
	if (!resident || residentSize < 0x10000 || !animation.frameCount())
		return false;
	for (uint i = 0; i < 300; ++i)
		resident[Data::kResourceScratchPrefix + i] = animation.metadata()[i];
	if (animation.pictureId() == 10) {
		for (uint i = 0; i < 36; ++i)
			resident[Data::kResourceScratchPrefix + i] = resident[Data::kMonsterFrameOverride + i];
	}
	resident[Data::kMonsterFrameCount] = (byte)(animation.frameCount());
	if (animation.format() == kImageFormatEGA16)
		WRITE_LE_UINT16(resident + Data::kMonsterAnimationDataSize, animation.metadataLength());
	WRITE_LE_UINT16(resident + Data::kMonsterAnimationCursor, 0xffff);
	resident[Data::kMonsterAnimationTerminator] = 0xff;
	uint16 special = 0;
	for (uint i = 0; i < 24; ++i) {
		if (resident[Data::kSpecialMonsterPictures + i] == (byte)(animation.pictureId())) {
			special = 1;
			break;
		}
	}
	WRITE_LE_UINT16(resident + Data::kSpecialMonsterAnimation, special);
	return true;
}

} // namespace Gfx
} // namespace MM2
} // namespace MM
