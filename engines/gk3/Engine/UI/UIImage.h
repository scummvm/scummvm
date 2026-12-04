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

// A UI element that displays an image.
//
#ifndef GK3_ENGINE_UI_UIIMAGE_H
#define GK3_ENGINE_UI_UIIMAGE_H

#include "gk3/Engine/UI/UIWidget.h"

#include "gk3/Engine/Rendering/Material.h"

namespace GK3 {

class Color32;

class UIImage : public UIWidget
{
    TYPEINFO_SUB(UIImage, UIWidget);
public:
    enum class RenderMode
    {
        Normal,	// Stretches texture if image is bigger/smaller than texture.
        Tiled	// Keeps texture at normal size, but tiles it if image is bigger/smaller.
    };

    UIImage(Actor* actor);

    void Render() override;

    void SetColor(const Color32& color);
    void SetTransparentColor(const Color32& color);

    void SetTexture(Texture* texture, bool resizeImage = false);
    Texture* GetTexture() const { return mMaterial.GetDiffuseTexture(); }

    void SetRenderMode(RenderMode mode) { mRenderMode = mode; }

    void ResizeToTexture();
    void ResizeToFitPreserveAspect(const Vector2& area);

private:
    Material mMaterial;
    RenderMode mRenderMode = RenderMode::Normal;
};

} // namespace GK3

#endif
