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

#include "gk3/GK3/UI/SceneTransitioner.h"

#include "gk3/Engine/UI/UIUtil.h"

namespace GK3 {

SceneTransitioner::SceneTransitioner() : Actor(TransformType::RectTransform)
{
    // Draw scene transitioner above the normal scene.
    UI::AddCanvas(this, 12, Color32(0, 0, 0, 128));
}

void SceneTransitioner::Show()
{
    SetActive(true);
}

void SceneTransitioner::Hide()
{
    SetActive(false);
}

} // namespace GK3
