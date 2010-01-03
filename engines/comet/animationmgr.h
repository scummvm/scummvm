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

#ifndef COMET_ANIMATIONMGR_H
#define COMET_ANIMATIONMGR_H

#include "common/scummsys.h"
#include "common/array.h"
#include "common/endian.h"
#include "common/stream.h"
#include "common/util.h"

#include "comet/comet.h"

namespace Comet {

const uint kAnimationSlotCount = 20;

enum {
	kAnimationTypeLocal = 0,
	kAnimationTypeHero  = 1,
	kAnimationTypeScene	= 2
};

#if 0
struct AnimationSlot {
	int16 animationType;
	int16 fileIndex;
	Animation *anim;
};
#endif

class AnimationManager {
public:
	AnimationManager(CometEngine *vm);
	~AnimationManager();
	Animation *loadAnimationResource(const char *pakFilename, int fileIndex);
	void purgeUnusedAnimationSlots();
	void purgeAnimationSlots();
	int getAnimationResource(int16 animationType, int16 fileIndex);
	void refreshAnimationSlots();
	void restoreAnimationSlots();
	AnimationSlot *getAnimationSlot(uint index) { return &_animationSlots[index]; }
	Animation *getAnimation(uint index) { return _animationSlots[index].anim; }
	void saveState(Common::WriteStream *out);
	void loadState(Common::ReadStream *in);
//protected: again temporary...
	CometEngine *_vm;
	AnimationSlot _animationSlots[kAnimationSlotCount];
	int findAnimationSlot(int16 animationType, int16 fileIndex);
	int findFreeAnimationSlot();
};

} // End of namespace Comet

#endif
