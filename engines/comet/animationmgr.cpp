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

#include "graphics/primitives.h"

#include "comet/comet.h"
#include "comet/pak.h"
#include "comet/screen.h"

#include "comet/animationmgr.h"
#include "comet/animation.h"
#include "common/memstream.h"

namespace Comet {

AnimationManager::AnimationManager(CometEngine *vm) : _vm(vm) {
	for (uint i = 0; i < kAnimationSlotCount; i++) {
		_animationSlots[i].animationType = -1;
		_animationSlots[i].fileIndex = -1;
		_animationSlots[i].anim = NULL;
	}
}

AnimationManager::~AnimationManager() {
}

void AnimationManager::saveState(Common::WriteStream *out) {
}

void AnimationManager::loadState(Common::ReadStream *in) {
}

Animation *AnimationManager::loadAnimationResource(const char *pakFilename, int fileIndex) {
	debug(0, "AnimationManager::loadAnimationResource([%s], %d)", pakFilename, fileIndex);
	Animation *animation = new Animation();
	byte *buffer = loadFromPak(pakFilename, fileIndex);
	int size = getPakSize(pakFilename, fileIndex);
	Common::MemoryReadStream *stream = new Common::MemoryReadStream(buffer, size);
	animation->load(*stream, size);
	delete stream;
	free(buffer);
	debug(0, "AnimationManager::loadAnimationResource([%s], %d) ok", pakFilename, fileIndex);
	return animation;
}

void AnimationManager::purgeUnusedAnimationSlots() {
	for (int i = 0; i < 20; i++) {
		if (_animationSlots[i].anim && _animationSlots[i].animationType == 0 && !_vm->isAnimationSlotUsed(i)) {
			_vm->clearMarcheByIndex(i);
			delete _animationSlots[i].anim;
			_animationSlots[i].anim = NULL;
		}
	}
}

void AnimationManager::purgeAnimationSlots() {
	for (int i = 0; i < 20; i++) {
		if (_animationSlots[i].anim && _animationSlots[i].animationType == 0 && _vm->_sceneObjects[0].animationSlot != i) {
			_vm->clearMarcheByIndex(i);
			delete _animationSlots[i].anim;
			_animationSlots[i].anim = NULL;
		}
	}
}

int AnimationManager::getAnimationResource(int16 animationType, int16 fileIndex) {

	int16 animationSlot = findAnimationSlot(animationType, fileIndex);

	if (animationSlot == -1) {
		animationSlot = findFreeAnimationSlot();
		if (animationSlot == -1) {
			purgeUnusedAnimationSlots();
			animationSlot = findFreeAnimationSlot();
		}
	}

	_animationSlots[animationSlot].animationType = animationType;
	_animationSlots[animationSlot].fileIndex = fileIndex;

	if (animationType != 0) {
		_animationSlots[animationSlot].anim = _vm->getGlobalAnimationResource(animationType);
	} else if (!_animationSlots[animationSlot].anim) {
		_animationSlots[animationSlot].anim = loadAnimationResource(_vm->AName, fileIndex);
	}

	return animationSlot;

}

void AnimationManager::refreshAnimationSlots() {
	for (int i = 0; i < 20; i++) {
		if (_animationSlots[i].anim && _animationSlots[i].animationType == 0) {
			delete _animationSlots[i].anim;
			_animationSlots[i].anim = NULL;
		}
	}
	restoreAnimationSlots();
}

void AnimationManager::restoreAnimationSlots() {
	for (int i = 0; i < 20; i++) {
		if (_animationSlots[i].fileIndex != -1) {
			if (_animationSlots[i].animationType == 0) {
				delete _animationSlots[i].anim;
				_animationSlots[i].anim = loadAnimationResource(_vm->AName, _animationSlots[i].fileIndex);
			} else {
				_animationSlots[i].anim = _vm->getGlobalAnimationResource(_animationSlots[i].animationType);
			}
		} else {
			_animationSlots[i].anim = NULL;
		}
	}
}

int AnimationManager::findAnimationSlot(int16 animationType, int16 fileIndex) {
	for (int i = 0; i < 20; i++) {
		if (_animationSlots[i].animationType == animationType && _animationSlots[i].fileIndex == fileIndex) {
			return i;
		}
	}
	return -1;
}

int AnimationManager::findFreeAnimationSlot() {
	for (int i = 0; i < 20; i++) {
		if (_animationSlots[i].anim == NULL) {
			return i;
		}
	}
	return -1;
}

} // End of namespace Comet
