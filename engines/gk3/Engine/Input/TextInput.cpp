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

#include "gk3/Engine/Input/TextInput.h"

#include "gk3/Engine/Util/TextEncoding/TextEncode.h"

namespace GK3 {

void TextInput::UpdateUtf8Text() {
	mUtf8Text = mText.encode(Common::kUtf8);
}

void TextInput::Insert(const Common::String &insertText) {
	Insert(Common::U32String(Utf8::ReplaceInvalid(insertText), Common::kUtf8));
}

void TextInput::Insert(const Common::U32String &insertText) {
	int insertTextLength = (int)insertText.size();

	// If this is exactly one character (so, likely typed rather than copy/paste) and its an exclude character, ignore it!
	if (insertTextLength == 1) {
		for (uint32_t excludeCodePoint : mExcludeCodePoints) {
			if (insertText[0] == excludeCodePoint) {
				return;
			}
		}
	}

	// Figure out how many characters from the passed in string to insert.
	// Only truncate if there's a max length and everything doesn't fit in the remaining space.
	int charactersToInsert = insertTextLength;
	if (mMaxLength >= 0) {
		// The text may already be longer than the maximum, so there may be no room at all.
		charactersToInsert = MIN(insertTextLength, MAX(0, mMaxLength - (int)mText.size()));
	}
	Common::U32String toInsert = charactersToInsert < insertTextLength ? insertText.substr(0, charactersToInsert) : insertText;

	// If cursor is at end of text, just append inserted text to the end.
	if (mCursorPos < 0) {
		mText += toInsert;
	} else {
		// Insert text at cursor position.
		mText.insertString(toInsert, mCursorPos);
		mCursorPos += charactersToInsert;
	}
	UpdateUtf8Text();
}

void TextInput::DeletePrev() {
	// This is like pressing "backspace" on your keyboard.

	// Can only delete if there's any text.
	if (!mText.empty()) {
		// Out-of-range cursor pos means just delete from end.
		// Otherwise, delete one before the cursor pos.
		// If cursor pos is 0, this does nothing!
		int textLength = (int)mText.size();
		if (mCursorPos < 0 || mCursorPos >= textLength) {
			mText.deleteLastChar();
		} else if (mCursorPos != 0) {
			mText.deleteChar(mCursorPos - 1);

			// Cursor pos just decreased by one!
			--mCursorPos;
		}
		UpdateUtf8Text();
	}
}

void TextInput::DeleteNext() {
	// This is like pressing "delete" on your keyboard.

	// Can only delete if there's any text.
	if (!mText.empty()) {
		// For a cursor at the end of the text, this would do nothing.
		// Otherwise, it deletes the current character.
		// Cursor pos does not change!
		int textLength = (int)mText.size();
		if (mCursorPos >= 0 && mCursorPos < textLength) {
			mText.deleteChar(mCursorPos);
			UpdateUtf8Text();

			// If cursor is now at end of the text, set cursor pos to -1 to signify this.
			if (mCursorPos == textLength - 1) {
				mCursorPos = -1;
			}
		}
	}
}

void TextInput::SetCursorPos(int pos) {
	if (pos < 0 || pos >= (int)mText.size()) {
		mCursorPos = -1;
	} else {
		mCursorPos = pos;
	}
}

void TextInput::MoveCursorForward() {
	// Move cursor forward if in range.
	int textLength = (int)mText.size();
	if (mCursorPos >= 0 && mCursorPos < textLength) {
		++mCursorPos;
	}

	// If cursor went out-of-bounds, just reset to -1 (means 'end of text').
	if (mCursorPos >= textLength) {
		mCursorPos = -1;
	}
}

void TextInput::MoveCursorBack() {
	// If cursor is out-of-bounds (meaning 'end of text'), just move back one.
	int textLength = (int)mText.size();
	if (mCursorPos < 0 || mCursorPos >= textLength) {
		mCursorPos = textLength - 1;
	} else if (mCursorPos > 0) {
		--mCursorPos;
	}
}

void TextInput::MoveCursorToStart() {
	mCursorPos = 0;
}

void TextInput::MoveCursorToEnd() {
	mCursorPos = -1;
}

void TextInput::SetExcludeCodePoint(int pos, uint32_t codePoint) {
	if (pos < 0 || pos >= 4) {
		return;
	}
	mExcludeCodePoints[pos] = codePoint;
}

void TextInput::SetText(const Common::String &text) {
	mText = Common::U32String(Utf8::ReplaceInvalid(text), Common::kUtf8);
	UpdateUtf8Text();

	// Reset cursor pos if it's now too large.
	if (mCursorPos >= (int)mText.size()) {
		mCursorPos = -1;
	}
}

} // namespace GK3
