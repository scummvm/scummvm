/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#ifndef MAGICTURN_TEXTMANAGER_H
#define MAGICTURN_TEXTMANAGER_H

#include "common/array.h"
#include "common/str.h"
#include "common/str-array.h"

#include "magicturn/font.h"

namespace Common {
class Serializer;
}

namespace MagicTurn {

/** Holds the texts of the game (bee_t.mbc), and the labels that show them on the screen */
class TextManager {
public:
	/** The progress of the animation of the titles, which fade in before kEffectShown and fade out after it */
	enum Effect {
		kEffectNone = 0,
		kEffectShown = 256
	};

	enum Mode {
		kModeTopLeft = 0,
		kModeCentered = 1,
		kModeWrapped = 2, // Top left, on two lines if the text is too long for one
		kModeCenteredTitle = 3
	};

	struct Text {
		byte speaker;
		uint32 color;
		int8 sound;
		Common::StringArray lines;

		Text() : speaker(0), color(0), sound(0) {}
	};

	struct Label {
		struct Line {
			Common::String text;
			int x;
			int y;
		};

		Common::Array<Line> lines; // Empty if the label is not in use
		uint32 color;
		bool isTitle;

		Label() : color(0), isTitle(false) {}
	};

	TextManager();
	void syncGame(Common::Serializer &s);

	const Font &getFont() const { return _font; }
	const Text &getText(int number) const;
	const Common::Array<Label> &getLabels() const { return _labels; }

	/** Returns the number of the new label */
	int createLabel(const Common::StringArray &lines, uint32 color, int x, int y, Mode mode);
	void deleteLabel(int number);
	void setLabelColor(int number, uint32 color) { getLabel(number).color = color; }

	/** Get the character count of the last label, including line ends. It is negative if the text had to be wrapped. */
	int getLastLength() const { return _lastLength; }

private:
	Label &getLabel(int number);
	int getMaxWidth(const Common::StringArray &lines) const;
	bool wrapText(Common::StringArray &lines) const;

	Font _font;
	Common::Array<Text> _texts;
	Common::Array<Label> _labels;
	int _lastLength;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_TEXTMANAGER_H
