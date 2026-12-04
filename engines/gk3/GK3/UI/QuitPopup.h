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

// This popup asks you if you're sure you want to quit the game.
//
#ifndef GK3_GK3_UI_QUITPOPUP_H
#define GK3_GK3_UI_QUITPOPUP_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/GK3/Layers/LayerManager.h"

namespace GK3 {

class UIButton;

class QuitPopup : public Actor
{
public:
    QuitPopup();

    void Show();
    void Hide();

protected:
    void OnUpdate(float deltaTime) override;

private:
    Layer mLayer;

    // The two possible button choices on this screen.
    UIButton* mYesButton = nullptr;
    UIButton* mNoButton = nullptr;
};

} // namespace GK3

#endif
