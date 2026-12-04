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

// Multiple tools need to render arbitrary lists of object properties using general "inspector" behavior.
// For example, the Hierarchy Tool shows a list of Actor properties, the Assets Tool shows a list of Asset properties.
//
// This util has shared code for rendering a list of properties based on a Type and an instance of that type.
//
#ifndef GK3_ENGINE_TOOLS_INSPECTORUTIL_H
#define GK3_ENGINE_TOOLS_INSPECTORUTIL_H

namespace GK3 {

class GTypeInfo;

namespace InspectorUtil
{
    void RenderVariables(GTypeInfo* typeInfo, void* instance);
}

} // namespace GK3

#endif
