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

#ifndef MM_MM2_GFX_ANIMATION_H
#define MM_MM2_GFX_ANIMATION_H

#include "common/scummsys.h"
#include "mm/mm2/gfx/images.h"

namespace MM {
namespace MM2 {
namespace Gfx {

class PlayAnimationServices {
public:
	virtual ~PlayAnimationServices() {}
	virtual bool drawAnimationFrame(uint16 frame, uint16 x, uint16 y) = 0;
	virtual bool waitAnimationTick(uint16 &key) = 0;
};

enum AnimationResult { kAnimationInvalid, kAnimationWait, kAnimationDone };

class AnimationPlayback {
	enum Phase { kStart, kInitialDelay, kSelectSequence, kDrawFrame, kFrameDelay, kFinishSequence, kSequenceDelay };
	Phase _phase = kStart;
	uint16 _frameCursor = 0;

public:
	// On kAnimationWait the caller supplies the next timer wait's key (zero on timeout).
	AnimationResult advance(byte *resident, uint size, uint16 &key, PlayAnimationServices &services);
	bool isWaiting() const { return _phase != kStart; }
};

bool isAnimationActive();

uint32 getAnimationRandomDraws();

bool processPlayAnimationStep(byte *resident, uint residentSize, uint16 &ax, PlayAnimationServices &services);

bool applyMonsterAnimation(const MonsterAnimationResource &animation, byte *resident, uint residentSize);

} // namespace Gfx
} // namespace MM2
} // namespace MM

#endif
