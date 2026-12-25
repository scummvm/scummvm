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

// GK3 is very data-driven, but it is not (unfortunately) 100% data-driven.
// There are times when Sheepscript calls to the engine via CallSceneFunction. Per "SHEEP ENGINE.DOC":
//     CallSceneFunction
//     This function will send parameter to the current scene, the effects of which (if it does anything) depends on the custom scene code.
//
// This implies to me that CallSceneFunction executes custom written code for the scene.
// This seems to handle stuff too complex for Sheepscript (like rotating objects).
//
// Additionally, this is a great way to execute any arbitrary code when a scene loads - can be used to patch tricky data-driven bugs.
//
#ifndef GK3_GK3_SCENE_SCENEFUNCTIONS_H
#define GK3_GK3_SCENE_SCENEFUNCTIONS_H

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class SceneFunctions {
public:
	static void Execute(const Common::String &functionName, const Function<void()> &callback = nullptr);

	// Forgets per-scene puzzle state (call after all actors have been deleted).
	static void ResetState();
};

} // namespace GK3

#endif
