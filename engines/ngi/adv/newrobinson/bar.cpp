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

#include "common/textconsole.h"

#include "ngi/adv/newrobinson/newrobinson.h"

namespace NGI {

namespace Newrobinson {

static void readBox(const Common::String &args, IntBox &box) {
	box._a = argsGetInt(args, 0);
	box._b = argsGetInt(args, 1);
	box._c = argsGetInt(args, 2);
	box._d = argsGetInt(args, 3);
}

// Bar_parse (401740)
bool Bar::parse(Game &game, const Common::String &name) {
	if (_loaded || _started)
		return false;

	_lib.reset(new NlLibrary(game._barDir.join(name + ".dan")));

	Common::Array<byte> file;

	if (!_lib->isOpen() || !_lib->loadByName(name + ".bar", file)) {
		warning("Bar::parse: cannot find script \"%s.bar\"", name.c_str());

		return false;
	}

	TextBuffer text;
	Common::String keyword;
	Common::String args;
	Common::String section;
	Common::String value;

	text.reset(file);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "DrawBar") {
		dropLast(args);
		_drawBar = args != "0";
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "BarData") {
		_barData = args;
		dropLast(_barData);
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "BarLTWH")
		readBox(args, _barLTWH);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "CharacterBox")
		readBox(args, _characterBox);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "TextBox")
		readBox(args, _textBox);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "InventoryLTWH")
		readBox(args, _inventoryLTWH);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "InvMaskLT") {
		_invMaskLeft = argsGetInt(args, 0);
		_invMaskTop = argsGetInt(args, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "Items") {
		_items.resize(argsCountSections(args));

		for (uint i = 0; i < _items.size(); i++) {
			BarItem &item = _items[i];

			argsSection(args, i, section, 2000);

			if (argsCount(section) == 3)
				item._flag = 1;

			argsGet(section, 0, value, 2000);
			item._name = value;
			argsGet(section, 1, value, 2000);
			item._text = unquote(value);
		}
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "AdvancedItems") {
		_advancedItems.resize(argsCountSections(args));

		for (uint i = 0; i < _advancedItems.size(); i++)
			argsSection(args, i, _advancedItems[i]._name, 2000);
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "ItemWH") {
		_itemWidth = argsGetInt(args, 0);
		_itemHeight = argsGetInt(args, 1);
	}

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "ItemsDisplayed")
		_itemsDisplayed = argsGetInt(args, 0);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "LeftArrowBox")
		readBox(args, _leftArrowBox);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "RightArrowBox")
		readBox(args, _rightArrowBox);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "ScisorsBox")
		readBox(args, _scisorsBox);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "SaveBox")
		readBox(args, _saveBox);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "ScrollDescret")
		_scrollDescret = argsGetInt(args, 0);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "FontHeight")
		_fontHeight = argsGetInt(args, 0);

	if (!readStatement(text, keyword, kKeywordMax, args, 5000))
		return false;

	if (keyword == "TextDelay")
		_textDelay = argsGetInt(args, 0);

	game._otherChar = 2;
	_started = false;
	_loaded = true;

	return true;
}

} // End of namespace Newrobinson

} // End of namespace NGI
