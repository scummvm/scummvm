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

// Provides operations for editing a piece of text with a keyboard.
//
#ifndef GK3_ENGINE_INPUT_TEXTINPUT_H
#define GK3_ENGINE_INPUT_TEXTINPUT_H

#include "common/str.h"
#include "common/ustr.h"

namespace GK3 {

class TextInput {
public:
	void Insert(const Common::String &insertText);
	void Insert(const Common::U32String &insertText);

	void DeletePrev();
	void DeleteNext();

	void SetMaxLength(int maxLength) { mMaxLength = maxLength; }

	void SetCursorPos(int pos);
	int GetCursorPos() const { return mCursorPos; }
	void ClearCursorPos() { mCursorPos = -1; }

	void MoveCursorBack();
	void MoveCursorForward();
	void MoveCursorToStart();
	void MoveCursorToEnd();

	void SetExcludeCodePoint(int pos, uint32_t codePoint);

	void SetText(const Common::String &text);
	const Common::String &GetText() const { return mUtf8Text; }

private:
	// Keeps the UTF-8 copy returned by GetText in sync after an edit.
	void UpdateUtf8Text();

	// The text that's being edited, indexed by code point.
	Common::U32String mText;

	// The same text in UTF-8, for callers.
	Common::String mUtf8Text;

	// An optional limit on how much text can be entered. -1 means no limit.
	int mMaxLength = -1;

	// May want to exclude certain characters.
	// This approach is extremely simplistic, but it may have some speed advantages over like a set.
	// And we'll probably only ever need to exclude a couple chars in special situations.
	uint32_t mExcludeCodePoints[4]{0, 0, 0, 0};

	// If set, the cursor is positioned before the given index.
	// E.g. 0 = cursor is before first character.
	// -1 indicates default behavior - cursor is at end.
	int mCursorPos = -1;
};

} // namespace GK3

#endif
