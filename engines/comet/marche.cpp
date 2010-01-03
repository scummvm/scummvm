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

#include "comet/comet.h"
#include "comet/pak.h"

#include "comet/animation.h"
#include "comet/animationmgr.h"

namespace Comet {

bool CometEngine::isAnimationSlotUsed(int16 animationSlot) {
	for (int i = 0; i < 11; i++) {
		if (_sceneObjects[i].animationSlot == animationSlot && _sceneObjects[i].life != 0)
			return true;
	}
	return false;
}

void CometEngine::clearMarcheByIndex(int16 animationSlot) {
	for (int i = 1; i < 11; i++) {
		if (_sceneObjects[i].animationSlot == animationSlot) {
			_sceneObjects[i].animationSlot = -1;
			_sceneObjects[i].life = 0;
		}
	}
}

Animation *CometEngine::getGlobalAnimationResource(int16 animationType) {
	switch (animationType) {
	case 1:
		return _heroSprite;
	case 2:
		return _sceneObjectsSprite;
	//case 3: //TODO??? returns NULL var (maybe used in Eternam?)
	default:
		warning("CometEngine::getGlobalAnimationResource() Invalid animationType (%d)", animationType);
		return NULL;
	}
}

void CometEngine::unloadSceneObjectSprite(SceneObject *sceneObject) {
	if (sceneObject->animationSlot != -1) {
		AnimationSlot *animationSlot = _animationMan->getAnimationSlot(sceneObject->animationSlot);
		if (animationSlot->anim && animationSlot->animationType == 0 && !isAnimationSlotUsed(sceneObject->animationSlot)) {
			clearMarcheByIndex(sceneObject->animationSlot);
			delete animationSlot->anim;
			animationSlot->anim = NULL;
		}
	}
}

} // End of namespace Comet
