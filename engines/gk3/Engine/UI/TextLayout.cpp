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

#include "gk3/Engine/UI/TextLayout.h"

#include "gk3/Engine/UI/Font.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Util/TextEncoding/TextEncode.h"

namespace GK3 {

TextLayout::CharInfo& TextLayout::CharInfo::operator=(const TextLayout::CharInfo& other)
{
    glyph = other.glyph;
    pos = other.pos;
    return *this;
}

/*static*/ float TextLayout::GetLineHeight(Font* font, int lineNumber)
{
    // The first line's height is just the glyph height.
    // Second and on lines have one extra pixel for spacing.
    return lineNumber <= 1 ? font->GetGlyphHeight() : font->GetGlyphHeight() + 1;
}

/*static*/ float TextLayout::GetTotalLineHeight(Font* font, int lineCount)
{
    // Height is based on number of lines, with first line slightly shorter than the rest.
    float height = 0.0f;
    if(lineCount > 0)
    {
        height += GetLineHeight(font, 1);
    }
    if(lineCount > 1)
    {
        height += (lineCount - 1) * GetLineHeight(font, 2);
    }
    return height;
}

TextLayout::TextLayout(const Rect& rect, Font* font,
    HorizontalAlignment ha, VerticalAlignment va,
    HorizontalOverflow ho, VerticalOverflow vo) :
    mRect(rect),
    mFont(font),
    mHorizontalAlignment(ha),
    mVerticalAlignment(va),
    mHorizontalOverflow(ho),
    mVerticalOverflow(vo)
{

}

void TextLayout::AddLine(const std::string& line)
{
    // Handle receiving text that has line breaks in it by...splitting and calling recursively!
    if(line.find('\n') != std::string::npos)
    {
        std::vector<std::string> lines = StringUtil::Split(line, '\n');
        for(auto& childLine : lines)
        {
            AddLine(childLine);
        }
        return;
    }

    // OK, we have a line of text that has no line breaks in it.
    // We will be adding at least one line as a result.
    ++mLineCount;

    // Get the length of the line in characters (not bytes).
    int initialLineCharacterLength = utf8::distance(line.begin(), line.end());

    // Iterate the line to determine how many characters will be on this line and how wide the line will be in pixels.
    // This logic is complicated by the fact that we may wrap (i.e. split this line into more than one line) if it's too long for the display area.
    int finalLineCharacterLength = initialLineCharacterLength;
    int lineWrapAtCharacterIndex = -1;
    int lineWidth = 0;
    {
        // Whenever we see a space, remember its character index, byte index, and what the line width was at that spot.
        int lastSpaceCharacterIndex = -1;
        int lineWidthAtLastSpace = -1;

        // Go character by character and calculate lengths/widths as we go.
        int characterIndex = 0;
        auto it = line.begin();
        while(it != line.end())
        {
            // Get the glyph for this character.
            uint32_t codePoint = utf8::next(it, line.end());
            Glyph& glyph = mFont->GetGlyph(codePoint);

            // If wrapping, check for when adding a glyph causes the line width to exceed the rect width.
            // In that case, we will need to wrap to another line.
            if(mHorizontalOverflow == HorizontalOverflow::Wrap)
            {
                // In this case, we are now using too much space, so we need to wrap.
                int newWidth = lineWidth + glyph.width;
                if(newWidth > mRect.width)
                {
                    // Try to wrap the text on a space to keep full words on one line.
                    // Worst case, if no space was present, just wrap on the current character.
                    if(lastSpaceCharacterIndex >= 0)
                    {
                        finalLineCharacterLength = lastSpaceCharacterIndex + 1;
                        lineWrapAtCharacterIndex = lastSpaceCharacterIndex + 1;
                        lineWidth = lineWidthAtLastSpace;
                    }
                    else
                    {
                        finalLineCharacterLength = characterIndex;
                        lineWrapAtCharacterIndex = characterIndex;
                    }
                    break;
                }

                // From here: no need to wrap yet. Update line width to new bigger value.
                lineWidth = newWidth;

                // Track whenever we see a space, as that may be where we need to "backtrack" to perform a line wrap.
                if(codePoint == ' ')
                {
                    lastSpaceCharacterIndex = characterIndex;
                    lineWidthAtLastSpace = lineWidth;
                }
            }
            else
            {
                // No line wrap needed? Easy mode - just keep making the line longer.
                lineWidth += glyph.width;
            }
            ++characterIndex;
        }
    }

    // If the line's character length is less than initially calculated, its because we will split this line due to text wrapping settings.
    // For this line before the wrap, trim any extra spaces from the end (so they don't mess up text positioning).
    if(finalLineCharacterLength < initialLineCharacterLength)
    {
        Glyph& glyph = mFont->GetGlyph(' ');
        while(finalLineCharacterLength > 0 && line[finalLineCharacterLength - 1] == ' ')
        {
            --finalLineCharacterLength;
            lineWidth -= glyph.width;
        }
    }

    // Get height of the line based on font and number of lines.
    int lineHeight = GetLineHeight(mFont, mLineCount);

    // Determine initial left x-pos of this line, depending on alignment.
    float xPos = 0.0f;
    switch(mHorizontalAlignment)
    {
    case HorizontalAlignment::Left:
        // Left: just use min.x.
        xPos = mRect.GetMin().x;
        break;
    case HorizontalAlignment::Right:
        // Right: start at max.x and subtract total line width.
        xPos = mRect.GetMax().x - lineWidth;
        break;
    case HorizontalAlignment::Center:
        // Center: start at rect center and subtract half line width.
        xPos = mRect.GetMin().x + (mRect.GetSize().x / 2) - (lineWidth / 2);
        break;
    }

    // Determine bottom y-pos of this line, depending on alignment.
    float yPos = 0.0f;
    switch(mVerticalAlignment)
    {
    case VerticalAlignment::Bottom:
        // Bottom: just use min.y
        yPos = mRect.GetMin().y;

        // If we add a new line with bottom alignment,
        // all previous characters must be moved up by one line!
        for(auto& charInfo : mCharInfos)
        {
            charInfo.pos.y = charInfo.pos.y + lineHeight;
        }
        break;
    case VerticalAlignment::Top:
        // Top: max.y is top-y, but we need bottom-y.
        // So, we must subtract line height, and also deal with how many previous lines already exist.
        yPos = mRect.GetMax().y - (lineHeight * mLineCount);
        break;
    case VerticalAlignment::Center:
        // Center: a bit tricky; each new line pushes all other lines up/down to maintain centered-ness.

        // First, get vertical center-point of the rect. But subtract half line height because we need bottom-y.
        // This is the bottom-y we'd use if there was just a single line.
        float singleLineYPos = mRect.GetMin().y + (mRect.GetSize().y / 2) - (lineHeight / 2);

        // Calculate the bottom-y of the topmost line.
        // The idea is that each line after the first one results in a half-line height increase for the top line.
        float topLineYPos = singleLineYPos + ((lineHeight / 2) * (mLineCount - 1));

        // We need to iterate through all the previously added glyphs and update their height for this new line.
        // Start from the new top line y-pos and work our way down...
        float currentLinePos = topLineYPos;
        if(!mCharInfos.empty())
        {
            float prevLineYPos = mCharInfos.front().pos.y;
            for(auto& charInfo : mCharInfos)
            {
                // If the y-pos of this char differs from the previous, we detected that we're on a new line.
                // Move the line pos down for the new line.
                if(!Math::AreEqual(prevLineYPos, charInfo.pos.y))
                {
                    currentLinePos -= lineHeight;
                    prevLineYPos = charInfo.pos.y;
                }

                // Update y-pos of this char to the newly calculated value.
                charInfo.pos.y = currentLinePos;
            }

            // Decrease once more for the final line (the one we are about to add).
            currentLinePos -= lineHeight;
        }

        // The y-pos of this new line is whatever's left in this variable.
        yPos = currentLinePos;
        break;
    }

    // Let's assume that we want pixel-perfect text rendering, so we should align x/y pos to a whole number.
    // If we ever didn't want this, we could pass in a "pixel perfect" flag?
    // Also, we're currently just truncating, but we could use round/floor/ceil if there was a need?
    xPos = Math::Truncate(xPos);
    yPos = Math::Truncate(yPos);

    // OK, we know x/y to start the line at.
    // Determine CharInfo for each text character: the glyph and position of the glyph for rendering.
    auto it = line.begin();
    for(size_t i = 0; i < finalLineCharacterLength; ++i)
    {
        uint32_t codePoint = utf8::next(it, line.end());
        Glyph& glyph = mFont->GetGlyph(codePoint);

        //float leftX = xPos;
        //float rightX = xPos + glyph.width;

        // Calc bottom and top.
        float bottomY = yPos;
        float topY = yPos + glyph.height;

        // If this char will extend outside the vertical bounds of the rect, and we don't want overflow, stop!
        if(mVerticalOverflow == VerticalOverflow::Truncate &&
           (bottomY < mRect.GetMin().y || topY > mRect.GetMax().y))
        {
            break;
        }

        // OK, we will render this character - put it on.
        mCharInfos.emplace_back(glyph, Vector2(xPos, yPos));

        // Move forward x-pos by the glyph's width.
        xPos += glyph.width;
    }

    // Save whatever the next glyph pos would be.
    mNextCharPos = Vector2(xPos, yPos);

    // If we have an artificial wrap, do the next line with the substring after what we've already processed.
    if(lineWrapAtCharacterIndex >= 0)
    {
        AddLine(Utf8::Substring(line, lineWrapAtCharacterIndex));
    }
}

const TextLayout::CharInfo* TextLayout::GetChar(int index) const
{
    if(index >= 0 && index < static_cast<int>(mCharInfos.size()))
    {
        return &mCharInfos[index];
    }
    return nullptr;
}

/*
// Old code for calculating y-pos for a line IF you already know how many lines there will be.
// Probably a useful optimization if number of lines is known ahead of time.

float xPos = 0.0f;
switch(mHorizontalAlignment)
{
    case HorizontalAlignment::Left:
        xPos = rect.GetMin().x;
        break;
    case HorizontalAlignment::Right:
        xPos = rect.GetMax().x - lineWidths[lIndex];
        break;
    //case HorizontalAlignment::Center:
    //	break;
}

float yPos = 0.0f;
switch(mVerticalAlignment)
{
    case VerticalAlignment::Bottom:
        yPos = rect.GetMin().y + ((lineHeight + mLineSpacing) * (lines.size() - 1 - lIndex));
        break;
    case VerticalAlignment::Top:
        yPos = rect.GetMax().y - ((lineHeight + mLineSpacing) * (lIndex + 1));
        break;
    //case VerticalAlignment::Center:
    //	break;
}

// Calculate desired pixel height from points.
//float desiredHeight = (mFontSizePt / 72.0f) * 96.0f;
//float desiredWidth = (desiredPixelHeight / glyph.height) * glyph.width;
*/

} // namespace GK3
