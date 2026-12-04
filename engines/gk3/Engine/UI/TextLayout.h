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

// Given some text and layout constraints, is able to pre-calculate
// how the text will be laid out.
//
// This is helpful to understand pre-memory alloc how much text can fit
// in a space, or whether it will result in word-wrap, etc.
//
// There are probably a ton of ways this could be improved; a few ideas:
// 1) If we know ahead of time how many lines of text we will display, line y-pos calculations can be a lot more efficient.
// 2) Instead of splitting text using \n, we can just detect it and go to a new line as we parse the text.
//
#ifndef GK3_ENGINE_UI_TEXTLAYOUT_H
#define GK3_ENGINE_UI_TEXTLAYOUT_H

#include <vector>

#include "gk3/Engine/Primitives/Rect.h"
#include "Vector2.h"

namespace GK3 {

class Font;
struct Glyph;

enum class HorizontalAlignment
{
    Left,
    Right,
    Center
};

enum class VerticalAlignment
{
    Bottom,
    Top,
    Center
};

enum class HorizontalOverflow
{
    Wrap,
    Overflow
};

enum class VerticalOverflow
{
    Truncate,
    Overflow
};

class TextLayout
{
public:
    struct CharInfo
    {
        CharInfo(Glyph& glyph, const Vector2& pos) : glyph(glyph), pos(pos) { }
        CharInfo(const CharInfo& other) = default;
        CharInfo& operator=(const CharInfo& other);

        // Glyph to use when rendering this text character.
        Glyph& glyph;

        // Position of the text character (bottom-left corner).
        Vector2 pos;
    };

    static float GetLineHeight(Font* font, int lineNumber);
    static float GetTotalLineHeight(Font* font, int lineCount);

    TextLayout() = default;
    TextLayout(const Rect& rect, Font* font,
               HorizontalAlignment ha, VerticalAlignment va,
               HorizontalOverflow ho, VerticalOverflow vo);

    TextLayout(TextLayout& other) = default;
    TextLayout(TextLayout&& other) = default;
    TextLayout& operator=(const TextLayout& other) = default;

    // Lines
    void AddLine(const std::string& line);
    int GetLineCount() const { return mLineCount; }

    // Chars
    int GetCharCount() const { return (int)mCharInfos.size(); }
    const CharInfo* GetChar(int index) const;
    const std::vector<CharInfo>& GetChars() const { return mCharInfos; }
    Vector2 GetNextCharPos() const { return mNextCharPos; }

private:
    // The rect in which the text will be laid out.
    Rect mRect;

    // The font that will be used.
    Font* mFont = nullptr;

    // Horizontal and vertical alignment requirements.
    HorizontalAlignment mHorizontalAlignment = HorizontalAlignment::Left;
    VerticalAlignment mVerticalAlignment = VerticalAlignment::Top;

    // Horizontal and vertical overflow requirements.
    HorizontalOverflow mHorizontalOverflow = HorizontalOverflow::Overflow;
    VerticalOverflow mVerticalOverflow = VerticalOverflow::Overflow;

    // The total number of lines.
    int mLineCount = 0;

    // Info about each char that will be rendered.
    std::vector<CharInfo> mCharInfos;

    // The position that the next char would go, if we had one.
    Vector2 mNextCharPos;
};

} // namespace GK3

#endif
