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

#include "gk3/Engine/UI/Cursor.h"

#include <memory> // std::unique_ptr

#include <SDL.h>
#include <stb_image_resize.h>

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/GKPrefs.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Platform/Platform.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UIUtil.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

TYPEINFO_INIT(Cursor, Asset, GENERATE_TYPE_ID)
{
    TYPEINFO_VAR(Cursor, VariableType::Bool, mAnimate);
    TYPEINFO_VAR(Cursor, VariableType::Int, mFramesPerSecond);
}

Cursor::~Cursor()
{
    FreeCursorFrames();
}

void Cursor::Load(AssetData& data)
{
    // Texture used is always the same as the name of the cursor.
    mTexture = gAssetManager.LoadAsset<Texture>(GetNameNoExtension(), GetScope());
    if(mTexture == nullptr)
    {
        LOG_ERROR("Create cursor %s failed: couldn't load texture.", mName.c_str());
        return;
    }

    // Parse data from ini format.
    bool hotspotIsPercent = false;
    IniReader parser(data.bytes.get(), data.length);
    parser.SetMultipleKeyValuePairsPerLine(false);
    while(parser.ReadLine())
    {
        while(parser.ReadKeyValuePair())
        {
            const IniKeyValue& keyValue = parser.GetKeyValue();
            if(StringUtil::EqualsIgnoreCase(keyValue.key, "hotspot"))
            {
                if(StringUtil::EqualsIgnoreCase(keyValue.value, "center"))
                {
                    mHotspot.x = 0.5f;
                    mHotspot.y = 0.5f;
                    hotspotIsPercent = true;
                }
                else
                {
                    mHotspot = keyValue.GetValueAsVector2();
                }
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "frame count"))
            {
                mFrameCount = Math::Max(keyValue.GetValueAsInt(), 1);
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "frame rate"))
            {
                mFramesPerSecond = static_cast<float>(keyValue.GetValueAsInt());
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "allow fading"))
            {
                //TODO
                //keyValue.GetValueAsBool();
            }
            // Function
            // Source Opacity
            // Destination Opacity
        }
    }

    // If hotspot was a percent, convert to pixel position.
    if(hotspotIsPercent)
    {
        uint32_t frameWidth = mTexture->GetWidth() / mFrameCount;
        uint32_t frameHeight = mTexture->GetHeight();
        mHotspot.x = frameWidth * mHotspot.x;
        mHotspot.y = frameHeight * mHotspot.y;
    }

    // Convert the texture data into individual SDL cursor frames.
    RecreateCursorFramesIfNeeded();
}

void Cursor::Activate(bool animate)
{
    // See if this cursor needs its frames recreated (due to scale factor change).
    RecreateCursorFramesIfNeeded();

    // Set to first frame.
    if(!mCursorFrames.empty())
    {
        SDL_SetCursor(mCursorFrames[0]);
    }
    mFrameIndex = 0.0f;

    // Save animation pref.
    mAnimate = animate;
}

void Cursor::Update(float deltaTime)
{
    // See if this cursor needs its frames recreated (due to scale factor change).
    if(RecreateCursorFramesIfNeeded())
    {
        SDL_SetCursor(mCursorFrames[static_cast<int>(mFrameIndex)]);
    }

    // Only need to update if there are multiple frames to animate.
    if(!mAnimate || mCursorFrames.size() < 2) { return; }

    // Increase timer, but keep in bounds.
    mFrameIndex += mFramesPerSecond * deltaTime;
    while(mFrameIndex >= mCursorFrames.size())
    {
        mFrameIndex -= mCursorFrames.size();
    }

    // Set frame.
    SDL_SetCursor(mCursorFrames[static_cast<int>(mFrameIndex)]);
}

bool Cursor::RecreateCursorFramesIfNeeded()
{
    float scaleFactor = UI::GetScaleFactor(Prefs::GetMinimumScaleUIHeight(), Prefs::UsePixelPerfectUIScaling(), Prefs::GetUIScalingBias());
    if(!Math::AreEqual(mScaleFactor, scaleFactor))
    {
        CreateCursorFrames(scaleFactor);
        return true;
    }
    return false;
}

void Cursor::CreateCursorFrames(float scaleFactor)
{
    // Make sure any previously allocated cursor frames are freed.
    FreeCursorFrames();

    // Generate RGB masks (taken straight from SDL docs).
    unsigned int rmask, gmask, bmask, amask;
    #if SDL_BYTEORDER == SDL_BIG_ENDIAN
    int shift = 0;
    rmask = 0xff000000 >> shift;
    gmask = 0x00ff0000 >> shift;
    bmask = 0x0000ff00 >> shift;
    amask = 0x000000ff >> shift;
    #else // little endian, like x86
    rmask = 0x000000ff;
    gmask = 0x0000ff00;
    bmask = 0x00ff0000;
    amask = 0xff000000;
    #endif

    // Get cursor texture info.
    uint32_t texBytesPerPixel = mTexture->GetBytesPerPixel();
    uint32_t texWidth = mTexture->GetWidth();
    uint32_t texHeight = mTexture->GetHeight();
    uint8_t* texPixels = mTexture->GetPixelData();

    // Figure out hotspot pixel.
    int hotspotX = static_cast<int>(mHotspot.x);
    int hotspotY = static_cast<int>(mHotspot.y);

    // If scaling the texture, we need to duplicate the texture pixels and resize.
    std::unique_ptr<uint8_t[]> allocatedPixelData = nullptr;
    if(!Math::AreEqual(scaleFactor, 1.0f))
    {
        // Width and height are increased by scale factor.
        texWidth *= scaleFactor;
        texHeight *= scaleFactor;

        // On Windows, in exclusive fullscreen mode, there appears to be a max cursor size of 256x256.
        // That's based on experimentation - cursor disappears if either width or height is greater. I'm not sure if this limitation exists on other platforms.
        // To contend with this, the easiest thing is to just clamp the max size of the cursor in that case by decreasing the scale factor.
        // TODO: I'm pretty sure this isn't a problem on Mac, but it might be a problem on Linux.
        #if defined(PLATFORM_WINDOWS) || defined(PLATFORM_LINUX)
        if(Window::GetFullscreenMode() == Window::Mode::FullscreenExclusive)
        {
            const uint32_t kMaxCursorSize = 256;
            while(scaleFactor > 1.0f && ((texWidth / mFrameCount) > kMaxCursorSize || texHeight > kMaxCursorSize))
            {
                scaleFactor -= 1.0f;
                texWidth = mTexture->GetWidth() * scaleFactor;
                texHeight = mTexture->GetHeight() * scaleFactor;
            }
        }
        #endif

        // Make a new set of pixels at the desired size.
        allocatedPixelData = std::make_unique<uint8_t[]>(texWidth * texHeight * texBytesPerPixel);
        texPixels = allocatedPixelData.get();

        // Resize original pixels into new pixel buffer.
        // Using FILTER_BOX avoids color interpolation - needed for color key transparency to work correctly.
        stbir_resize_uint8_generic(mTexture->GetPixelData(), mTexture->GetWidth(), mTexture->GetHeight(), 0,
                                   texPixels, texWidth, texHeight, 0, texBytesPerPixel, -1, 0,
                                   STBIR_EDGE_CLAMP, STBIR_FILTER_BOX, STBIR_COLORSPACE_LINEAR, nullptr);

        // Hotspot also adjusts by scale factor.
        hotspotX *= scaleFactor;
        hotspotY *= scaleFactor;

        /*
        stbir_resize_uint8(mTexture->GetPixelData(), mTexture->GetWidth(), mTexture->GetHeight(), 0,
                           texPixels, texWidth, texHeight, 0, texBytesPerPixel);
        */
    }
    // BELOW HERE: DO NOT USE mTexture! Use local vars only (texPixels, texWidth, texHeight, etc).

    // Create a surface from the texture pixels.
    Uint32 textureBitsPerPixel = texBytesPerPixel * 8;
    Uint32 texturePitch = texBytesPerPixel * texWidth;
    SDL_Surface* srcSurface = SDL_CreateRGBSurfaceFrom(texPixels, texWidth, texHeight,
                                                       textureBitsPerPixel,
                                                       texturePitch,
                                                       rmask, gmask, bmask, amask);
    if(srcSurface == nullptr)
    {
        LOG_ERROR("Create cursor %s failed: couldn't create surface from texture (%s).", mName.c_str(), SDL_GetError());
        return;
    }

    // If texture is 3BPP, it won't have an alpha channel. But such textures CAN still have transparent pixels.
    // In this case, when the source surface is blitted to the destination surface, magenta will be treated as transparent.
    if(texBytesPerPixel < 4)
    {
        Uint32 key = SDL_MapRGB(srcSurface->format, 255, 0, 255); // Magenta
        SDL_SetColorKey(srcSurface, SDL_TRUE, key);
    }

    // Create cursors for each frame.
    int frameWidth = texWidth / mFrameCount;
    int frameHeight = texHeight;
    for(int i = 0; i < mFrameCount; ++i)
    {
        // Cursor frames are all in a single horizontal row.
        // So x varies by frame index, y is always 0. Width/height are also constant.
        SDL_Rect srcRect { };
        srcRect.x = i * frameWidth;
        srcRect.y = 0;
        srcRect.w = frameWidth;
        srcRect.h = frameHeight;

        // Copy frame from source surface into a destination surface.
        // This destination surface should always be 32-bit (RGBA) so it can have transparent pixels.
        SDL_Surface* dstSurface = SDL_CreateRGBSurface(0, frameWidth, frameHeight, 32, rmask, gmask, bmask, amask);
        if(dstSurface == nullptr)
        {
            LOG_ERROR("Create cursor %s failed: couldn't create dest surface for frame %i (%s).", mName.c_str(), i, SDL_GetError());
        }
        int result = SDL_BlitSurface(srcSurface, &srcRect, dstSurface, nullptr);
        if(result != 0)
        {
            LOG_ERROR("Create cursor %s failed: couldn't blit to dest surface for frame %i (%s).", mName.c_str(), i, SDL_GetError());
        }

        // Use destination surface to create cursor. This duplicates the surface pixel data.
        SDL_Cursor* cursor = SDL_CreateColorCursor(dstSurface, hotspotX, hotspotY);
        if(cursor == nullptr)
        {
            LOG_ERROR("Create cursor %s failed: couldn't create cursor frame %i (%s).", mName.c_str(), i, SDL_GetError());
        }
        mCursorFrames.push_back(cursor);

        // Once the cursor is created, the destination surface is no longer needed.
        SDL_FreeSurface(dstSurface);
    }

    // The source surface is only needed to blit the individual cursor frames. We can free it when done with that.
    SDL_FreeSurface(srcSurface);

    // Save the used scale factor.
    mScaleFactor = scaleFactor;
}

void Cursor::FreeCursorFrames()
{
    for(auto& frame : mCursorFrames)
    {
        SDL_FreeCursor(frame);
    }
    mCursorFrames.clear();
}

} // namespace GK3
