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

#ifndef HOLLYWOOD_TNBT_DIALOGUE_H
#define HOLLYWOOD_TNBT_DIALOGUE_H

#include "common/array.h"
#include "common/rect.h"
#include "common/ustr.h"

namespace Graphics {
class ManagedSurface;
}

namespace Hollywood {
namespace NextBigThing {

class Font;

// A dialogue is made of menus. Each option is a line of the player, with its answer and the menu that comes next.
class Dialogue {
public:
	enum { kMenuCount = 20, kOptionCount = 20, kEnd = 255 };

	struct Option {
		bool visible = false;
		byte nextMenu = 0;
		// What the player says and the answer, if there is one.
		byte row = 0, variant = 0, answerRow = 0, answerVariant = 0;
		// It goes away once it has been chosen.
		bool once = false;
		// The player does not say it.
		bool silent = false;
		// What the scene has to do, some quarters of a second after the choice.
		byte delay = 0, event = 0;
	};

	void clear();
	void setOption(uint menu, uint option, bool visible, byte nextMenu, byte row, byte variant, byte answerRow = 0,
		byte answerVariant = 0, bool once = true, bool silent = false, byte delay = 0, byte event = 0);
	void showOption(uint menu, uint option) { _menus[menu][option].visible = true; }
	void hideOption(uint menu, uint option) { _menus[menu][option].visible = false; }
	bool isVisible(uint menu, uint option) const { return _menus[menu][option].visible; }
	// Show some options, by chance, among the first ones of a menu.
	template<class Random>
	void showOptions(uint menu, uint count, uint among, Random &random) {
		while (count) {
			Option &option = _menus[menu][random.getRandomNumber(among - 1)];
			count -= !option.visible;
			option.visible = true;
		}
	}

	// Or among some other ones.
	template<uint kCount, class Random>
	void showOptions(uint menu, uint count, const byte (&among)[kCount], Random &random) {
		while (count) {
			Option &option = _menus[menu][among[random.getRandomNumber(kCount - 1)]];
			count -= !option.visible;
			option.visible = true;
		}
	}

	uint menu() const { return _menu; }
	const Option &option(uint number) const { return _menus[_menu][number]; }
	Common::Array<byte> visibleOptions() const;
	void choose(uint number);
	// Go on to the next menu. It is false at the end of the dialogue.
	bool advance();

private:
	Option _menus[kMenuCount][kOptionCount];
	byte _menu = 0, _chosen = 0;
	bool _lastOption = false;
};

// The options of a menu on the screen.
class DialogueChoices {
public:
	void set(const Font &font, const Common::Array<Common::U32String> &texts);
	bool empty() const { return _choices.empty(); }
	int choiceAt(Common::Point mouse) const;
	void draw(Graphics::ManagedSurface &screen, const Font &font, Common::Point mouse, uint32 color, uint32 chosenColor) const;

private:
	struct Choice {
		Common::Rect rect;
		Common::Array<Common::U32String> lines;
	};
	Common::Array<Choice> _choices;
	Common::Rect _box;
	int _marker = 0;
};

// The words go on a dark rectangle with round corners, at the bottom of the screen. Return where they start.
Common::Rect textBox(const Font &font, int width, int height);
void drawTextBox(Graphics::ManagedSurface &screen, const Common::Rect &box);
void drawSubtitle(Graphics::ManagedSurface &screen, const Font &font, const Common::U32String &text, uint32 color);

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
