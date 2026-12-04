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

// UI that displays status (location, day, time, score) at top of screen during gameplay.
//
#ifndef GK3_GK3_UI_STATUSOVERLAY_H
#define GK3_GK3_UI_STATUSOVERLAY_H

#include "gk3/Engine/ObjectModel/Actor.h"

namespace GK3 {

class UILabel;

class StatusOverlay : public Actor
{
public:
    StatusOverlay();

    void Refresh();

protected:
    void OnUpdate(float deltaTime) override;

private:
    // Label containing status text.
    UILabel* mStatusLabel = nullptr;

    // Status text will show for kShowTime seconds, with
    // fade out beginning kStartFadeTime seconds before the show time ends.
    const float kShowTime = 3.0f;
    const float kStartFadeTime = 1.0f;

    // Timer for showing/fading text.
    // This is reset when the label is hovered/activated in code.
    // It counts down in update and causes the text to fade out.
    float mShowTimer = kShowTime;
};

} // namespace GK3

#endif
