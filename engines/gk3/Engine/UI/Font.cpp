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

#include "gk3/Engine/UI/Font.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Rendering/Material.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Rendering/ShaderCache.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Util/TextEncoding/TextEncode.h"
#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

TYPEINFO_INIT(Font, Asset, GENERATE_TYPE_ID)
{
    TYPEINFO_VAR(Font, VariableType::String, mFontCharacters);
    TYPEINFO_VAR(Font, VariableType::Asset, mFontTexture);
    TYPEINFO_VAR(Font, VariableType::Int, mLineCount);
    TYPEINFO_VAR(Font, VariableType::Int, mExtraCharacterSpacing);
    TYPEINFO_VAR(Font, VariableType::Int, mExtraLineSpacing);
    TYPEINFO_VAR(Font, VariableType::Int, mGlyphHeight);
}

void Font::Load(AssetData& data)
{
    ParseFromData(data.bytes.get(), data.length);

    // After parsing, if we have no font texture, we can't do much more.
    if(mFontTexture == nullptr) { return; }

    // The top-left-most pixel of each glyph in the texture is a special color that signifies the start of a new glyph.
    // Very often, this is (1, 0). But not always! We need to iterate from top-left to find the first non-background-color pixel.
    Color32 fontBackgroundColor = mFontTexture->GetPixelColor(0, 0);
    fontBackgroundColor.a = 255;

    Color32 glyphStartColor;
    uint32_t currentX = 0;
    for(; currentX < mFontTexture->GetWidth(); ++currentX)
    {
        glyphStartColor = mFontTexture->GetPixelColor(currentX, 0);
        glyphStartColor.a = 255;
        if(glyphStartColor != fontBackgroundColor)
        {
            break;
        }
    }

    // The font texture may have the font glyphs in multiple vertical lines.
    // The height of each line can be calculated pretty easily.
    int lineHeight = mFontTexture->GetHeight() / mLineCount;

    // The glyph height is slightly smaller than the line height.
    // The top pixel of each line is a "glyph indicator", used to determine where each glyph starts (ignore it).
    mGlyphHeight = lineHeight - 1;

    // For each char, determine UV rect within the font texture for rendering the glyph.
    uint32_t currentY = 0;
    int currentLine = 1;
    auto it = mFontCharacters.begin();
    while(it != mFontCharacters.end())
    {
        uint32_t codePoint = utf8::next(it, mFontCharacters.end());

        Glyph glyph;
        glyph.codePoint = codePoint;
        glyph.width = 1; // all glyphs are at least 1 pixel wide
        glyph.height = mGlyphHeight;

        // The left X UV coord is just where we left off from the last glyph.
        float leftUvX = (float)currentX / mFontTexture->GetWidth();

        // To find the right X UV coord, we need to find the edge of the next glyph (or end of the texture).
        bool foundGlyphStartColor = false;
        uint32_t startCurrentX = currentX;
        for(currentX = currentX + 1; currentX < mFontTexture->GetWidth(); ++currentX)
        {
            Color32 color = mFontTexture->GetPixelColor(currentX, currentY);
            color.a = 255;

            // Amazingly, some fonts in certain languages (cough cough Russian) do not use a consistent glyph start color.
            // For example, most will be (255, 0, 0) but a few will be (246, 0, 0).
            // To work around this, we have to have some leeway and allow "close to" the expected color!
            int diff = Math::Abs(color.r - glyphStartColor.r) +
                Math::Abs(color.g - glyphStartColor.g) +
                Math::Abs(color.b - glyphStartColor.b);
            if(diff < 10)
            {
                foundGlyphStartColor = true;
                break;
            }

            // This pixel is black, so it is part of the glyph's width.
            ++glyph.width;
        }

        // There is a mild complication in GK3 fonts we need to account for.
        // If this is a SINGLE LINE font, and we get to end of texture WITHOUT finding "glyph start color", that's fine - use it.
        // But if this is a MULTI LINE font, we MUST find the "glyph start color". If not found, we go to next line.
        if(mLineCount > 1 && !foundGlyphStartColor)
        {
            // Frustratingly, some font textures do not put a glyph marker after the last glyph in the texture.
            // So...how the heck do you know how wide that glyph is!?
            // To work around this, we'll have to try to detect pixels of the font glyph and stop when we only see background color.
            bool lastGlyphWorkaroundWorked = false;
            if(it == mFontCharacters.end())
            {
                // Revert back to starting state for this glyph.
                glyph.width = 1;
                currentX = startCurrentX;

                // Move horizontally and check each column.
                for(currentX = currentX + 1; currentX < mFontTexture->GetWidth(); ++currentX)
                {
                    // See if this column has any non-background-color in it. If so, we'll assume there is glyph here.
                    // If nothing is found, assume the glyph has ended.
                    bool nothingInThisColumn = true;
                    int y = currentY;
                    for(y = y + 1; y < mFontTexture->GetHeight(); ++y)
                    {
                        Color32 color = mFontTexture->GetPixelColor(currentX, y);
                        color.a = 255;
                        if(color != fontBackgroundColor)
                        {
                            nothingInThisColumn = false;
                            break;
                        }
                    }

                    // If there was nothing in this column, we can break out - we found the end of the glyph.
                    if(nothingInThisColumn)
                    {
                        lastGlyphWorkaroundWorked = true;
                        break;
                    }

                    // There was something in this column - add to glyph width.
                    ++glyph.width;
                }
            }

            if(!lastGlyphWorkaroundWorked)
            {
                // Go to next line.
                ++currentLine;
                currentX = 1;
                currentY += lineHeight;

                // If we get past the bottom of the font texture, break out of loop - quit trying to find glyphs.
                // Can happen due to data errors - ex: SID_PDN_12 font lists more chars in .FON file than there are glyphs in the BMP asset!
                if(currentY >= mFontTexture->GetHeight())
                {
                    LOG_WARNING("Ran out of glyphs in font texture when processing font %s - some glyphs may not render correctly!", GetName().c_str());
                    break;
                }

                // We need to "redo" this glyph on the next line.
                utf8::prior(it, mFontCharacters.begin());
                continue;
            }
        }

        // We now know where the right UV coord is for this glyph.
        float rightUvX = (float)currentX / mFontTexture->GetWidth();

        // Calculate top/bottom UV values.
        // Top is +1 because the top pixel is discarded.
        float botUvY = (float)(currentY + lineHeight) / mFontTexture->GetHeight();
        float topUvY = (float)(currentY + 1.0f) / mFontTexture->GetHeight();

        // Save those UV coords.
        //TODO: Because this is a Rect, we're saving excess data here. Really only need 4 vals (min/max for x/y).
        glyph.bottomLeftUvCoord = Vector2(leftUvX, botUvY);
        glyph.topRightUvCoord = Vector2(rightUvX, topUvY);

        glyph.topLeftUvCoord = Vector2(leftUvX, topUvY);
        glyph.bottomRightUvCoord = Vector2(rightUvX, botUvY);

        // Save the glyph, mapped to its character.
        mFontGlyphs[glyph.codePoint] = glyph;

        // If we reached the end of the font texture, go to the next line, if possible.
        if(currentX >= mFontTexture->GetWidth() - 1 && currentLine < mLineCount)
        {
            ++currentLine;
            currentX = 1;
            currentY += lineHeight;
        }
    }

    // If font uses color replace logic, the pixel at (0, 1)
    // indicates what color should be replaced with the foreground color.
    if(mColorMode == ColorMode::ColorReplace)
    {
        mReplaceColor = mFontTexture->GetPixelColor(0, 1);
    }

    /*
    // Outputs glyphs for verification.
    std::cout << "Glyphs for font " << GetName() << std::endl;
    for(auto& glyph : mFontGlyphs)
    {
        std::cout << glyph.second.character << ": " << glyph.second.width <<
        ", " << glyph.second.height << std::endl;
    }
    */
}

Glyph& Font::GetGlyph(uint32_t codePoint)
{
    auto it = mFontGlyphs.find(codePoint);
    if(it != mFontGlyphs.end())
    {
        return it->second;
    }
    else
    {
        return mFontGlyphs[mDefaultChar];
    }
}

Shader* Font::GetShader() const
{
    if(mColorMode == ColorMode::ColorReplace)
    {
        return ShaderCache::GetShader("TextColorReplace");
    }
    return Material::sDefaultShader;
}

void Font::ParseFromData(uint8_t* data, uint32_t dataLength)
{
    // Font is in INI format, but only one key per line.
    IniReader parser(data, dataLength);
    parser.SetMultipleKeyValuePairsPerLine(false);

    // Read each line, and each key/pair, one at a time.
    Texture* alphaTexture = nullptr;
    while(parser.ReadLine())
    {
        while(parser.ReadKeyValuePair())
        {
            const IniKeyValue& keyValue = parser.GetKeyValue();
            if(StringUtil::EqualsIgnoreCase(keyValue.key, "font"))
            {
                // The font characters list often has one invalid entry (0x9D) that I think was meant to be an invalid character.
                // This isn't valid UTF-8 though, so replace any invalid entry with code point for white box.
                mFontCharacters = utf8::replace_invalid(keyValue.value, Utf8::kWhiteSquareCodePoint);
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "bitmap name"))
            {
                mFontTexture = gAssetManager.LoadAsset<Texture>(keyValue.value, GetScope());
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "alpha channel"))
            {
                alphaTexture = gAssetManager.LoadAsset<Texture>(keyValue.value, GetScope());
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "line count"))
            {
                mLineCount = keyValue.GetValueAsInt();
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "char extra"))
            {
                mExtraCharacterSpacing = keyValue.GetValueAsInt();
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "line extra"))
            {
                mExtraLineSpacing = keyValue.GetValueAsInt();
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "default char"))
            {
                // Default char is often an invalid text value (0x9D).
                // If that's the case, try to redirect to using the white box code point.
                if(keyValue.value.empty())
                {
                    mDefaultChar = Utf8::kWhiteSquareCodePoint;
                }
                else
                {
                    mDefaultChar = Utf8::Utf8ToCodePoint(utf8::replace_invalid(keyValue.value, Utf8::kWhiteSquareCodePoint));
                }
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "type"))
            {
                // Default is "alpha blend," but it can still be specified explicitly.
                if(StringUtil::EqualsIgnoreCase(keyValue.value, "alpha blend"))
                {
                    mColorMode = ColorMode::AlphaBlend;
                }
                else if(StringUtil::EqualsIgnoreCase(keyValue.value, "color replacement"))
                {
                    mColorMode = ColorMode::ColorReplace;
                }
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "color"))
            {
                // Defined when type is "Color Replacement".
                // The value is sometimes empty, which means we should just use the default.
                if(!keyValue.value.empty())
                {
                    mColor = keyValue.GetValueAsColor32();
                }
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "foreground color"))
            {
                // Defined when type is "Alpha Blend".
                // The value is sometimes empty, which means we should just use the default.
                if(!keyValue.value.empty())
                {
                    mColor = keyValue.GetValueAsColor32();
                }
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "background color"))
            {
                // Defined when type is "Alpha Blend".
                // The value is sometimes empty, which means we should just use the default.
                if(!keyValue.value.empty())
                {
                    mBackgroundColor = keyValue.GetValueAsColor32();
                }
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "source opacity"))
            {
                // The original game included opacity values in the font for the fading status bar text.
                // For this new engine, the value isn't needed, so silently ignore it.
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "destination opacity"))
            {
                // Same comment as above.
            }
            else if(StringUtil::EqualsIgnoreCase(keyValue.key, "function"))
            {
                //TODO: The only function used is ADD. Unsure if need to add any support in new engine. Things seem to work fine?
            }
            else
            {
                LOG_WARNING("In font %s, Unknown font property: %s", mName.c_str(), keyValue.key.c_str());
            }
        }
    }

    // After parsing, if font texture is null, we'll fall back on using
    // a font texture with the same name as the font itself.
    if(mFontTexture == nullptr)
    {
        mFontTexture = gAssetManager.LoadAsset<Texture>(GetNameNoExtension(), GetScope());
    }

    // If we have an alpha channel apply it to the font texture.
    if(mFontTexture != nullptr && alphaTexture != nullptr)
    {
        mFontTexture->ApplyAlphaChannel(*alphaTexture);
    }
}

} // namespace GK3
