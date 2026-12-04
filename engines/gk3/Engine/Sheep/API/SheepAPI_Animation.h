/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// Sheep SysFuncs related to controlling Animations.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_ANIMATION_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_ANIMATION_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

// ANIMATION SETTINGS
namespace GK3 {

shpvoid EnableInterpolation();  // DEV
shpvoid DisableInterpolation(); // DEV

shpvoid DumpAnimator(); // DEV

// ANIMATIONS
shpvoid StartAnimation(const Common::String &animationName); // WAIT
shpvoid LoopAnimation(const Common::String &animationName);
shpvoid StopAnimation(const Common::String &animationName);
shpvoid StopAllAnimations(); // DEV

shpvoid StartMoveAnimation(const Common::String &animName); // WAIT
shpvoid StartMom(const Common::String &momAnimationName);   // WAIT

shpvoid AnimEvent(const Common::String &eventType, const Common::String &eventData); // DEV (NOTE: Appears to never be used in final game?)

// MORPH ANIMATIONS
shpvoid StartMorphAnimation(const Common::String &animationName, int animStartFrame, int morphFrames); // WAIT
shpvoid StopMorphAnimation(const Common::String &animationName);
shpvoid StopAllMorphAnimations(); // DEV

} // namespace GK3

#endif
