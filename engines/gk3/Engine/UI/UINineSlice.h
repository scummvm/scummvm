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

// A set of UI images that resize to create a flexible bordered area.
//
// Called "nine-slice" because it's a single image sliced into 9 parts.
// And some of the parts resize dynamically to fill the space.
//
#ifndef GK3_ENGINE_UI_UININESLICE_H
#define GK3_ENGINE_UI_UININESLICE_H

#include "gk3/Engine/UI/UIWidget.h"

#include "gk3/Engine/Rendering/Color32.h"

namespace GK3 {

class Texture;
class UIImage;

// A way to define a "preset" for all the textures/colors to use for a nine-slice config.
struct UINineSliceParams
{
    Texture* centerTexture = nullptr;
    Color32  centerColor = Color32::White;

    Texture* topLeftTexture = nullptr;
    Color32  topLeftColor = Color32::White;

    Texture* topRightTexture = nullptr;
    Color32  topRightColor = Color32::White;

    Texture* bottomRightTexture = nullptr;
    Color32  bottomRightColor = Color32::White;

    Texture* bottomLeftTexture = nullptr;
    Color32  bottomLeftColor = Color32::White;

    Texture* leftTexture = nullptr;
    Color32  leftColor = Color32::White;

    Texture* rightTexture = nullptr;
    Color32  rightColor = Color32::White;

    Texture* bottomTexture = nullptr;
    Color32  bottomColor = Color32::White;

    Texture* topTexture = nullptr;
    Color32  topColor = Color32::White;

    int borderWidth = 0;

    void SetAllBorderColors(const Color32& color)
    {
        leftColor = topColor = topLeftColor = rightColor = bottomColor = topRightColor = bottomRightColor = bottomLeftColor = color;
    }
};

class UINineSlice : public UIWidget
{
    TYPEINFO_SUB(UINineSlice, UIWidget);
public:
    UINineSlice(Actor* actor);
    UINineSlice(Actor* actor, const UINineSliceParams& params);

    void SetTexturesAndColors(const UINineSliceParams& params, bool resizeTextures);

private:
    // All nine of the images that make up the nine-slice.
    UIImage* mCenterImage = nullptr;

    UIImage* mTopLeftImage = nullptr;
    UIImage* mTopRightImage = nullptr;
    UIImage* mBottomRightImage = nullptr;
    UIImage* mBottomLeftImage = nullptr;

    UIImage* mLeftImage = nullptr;
    UIImage* mRightImage = nullptr;

    UIImage* mBottomImage = nullptr;
    UIImage* mTopImage = nullptr;
};

} // namespace GK3

#endif
