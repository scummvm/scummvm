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

#ifndef NGI_FULLPIPE_HYPERTEXT_H
#define NGI_FULLPIPE_HYPERTEXT_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/font.h"

namespace NGI {

class Command;

namespace Fullpipe {


/** CHyperText (0x18 bytes): a text whose [command] words are links, printed with the red font */
class HyperText {
public:
	/** CHyperText::CHyperText (153894): the fonts by name, the text and its TEXT node */
	HyperText(const Common::String &font, const Common::String &redFont, const Common::String &text, const XmlNode *node);
	/** CHyperText::~CHyperText (153468) */
	~HyperText();

	/** CHyperText::Print (1534A8): also notes which link is under the pointer */
	void print(float x, float y, float width, float height, int align, int verticalAlign);
	/** CHyperText::OnMouseUp (15361C): runs the command of the link that the last print() found */
	void onMouseUp(float x, float y);

private:
	/** HyperTextItem (16 bytes): the characters start .. end - 1 of the text */
	struct Item {
		int start;
		int end;
		bool hit;
		Command *command; // null: plain text
	};

	/** CHyperText::Parse (153750) */
	void parse(const Common::String &text, const XmlNode *node);

	Common::Array<Item> _items; // +0
	Common::String _text; // +12: without the markers
	const BitmapFont *_font; // +16
	const BitmapFont *_redFont; // +20
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_HYPERTEXT_H
