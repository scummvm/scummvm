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


#ifndef NGI_ANIGAMES_UI_MAINMENU_H
#define NGI_ANIGAMES_UI_MAINMENU_H

#include "common/array.h"
#include "common/ptr.h"

#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/dialog.h"

namespace NGI {

namespace AniGames {

class Resources;

// The pages of the credits: the text "authors" cut at the @ (Credits_loadPages 457720)
class Credits {
public:
	struct Line {
		// a line that starts with > is a heading
		bool _heading = false;
		Common::String _text;
	};

	struct Page {
		Common::Array<Line> _lines;
		int _headings = 0;
	};

	// Credits_loadPages (457720)
	void load(Resources &resources);
	uint pages() const { return _pages.size(); }
	const Page &page(uint index) const { return _pages[index]; }
	void clear() { _pages.clear(); }

	// CreditsPage_parse (4579C0): the lines of a page
	static void parsePage(const Common::String &text, Page &page);

private:
	Common::Array<Page> _pages;
};

// The system menu with the credits (MainMenu_ctor 458370, singleton 482D14)
class MainMenu : public Dialog {
public:
	MainMenu();
	// MainMenu_dtor (458480)
	~MainMenu() override;

	// the code at 412AC0 and Screen_show (42BFA0): the menu is made once and shown
	static void show();
	static MainMenu *instance() { return _instance; }

	// MainMenu_onTimer (458D70): slot 0
	void tick() override;
	// MainMenu_paintCredits (458F40)
	void paint() override;
	// MainMenu_createButtons (4585C0), MainMenu_close (458B40), MainMenu_onCommand (458B80)
	void createButtons() override;
	void onClose() override;
	void onCommand(Control *child, int code) override;
	// MainMenu_onKeyDown (458EA0), MainMenu_onMouseDown (458EF0)
	bool onKeyDown(const KeyEvent &event) override;
	bool onLeftDown(const MouseEvent &event) override;

	// MainMenu_showButtons (458A70)
	void showButtons();

	// the state of the game when the menu was made: the menu of a game that runs can go on and save
	int state() const { return _state; }
	bool credits() const { return _credits; }
	uint page() const { return _page; }
	uint pageCount() const { return _pages.pages(); }
	Button *button(int index) const { return _buttons[index]; }

	enum {
		kButtons = 7,
		// the seconds of a page of the credits
		kPageSeconds = 6
	};

private:
	void endCredits();

	static MainMenu *_instance;

	ImageButton *_buttons[kButtons];
	PictureBox *_title = nullptr;
	PictureBox *_wwf = nullptr;
	PictureBox *_nikita = nullptr;
	int _state = 0;
	bool _credits = false;
	uint _page = 0;
	uint64 _stamp = 0;
	float _delay = kPageSeconds;
	Credits _pages;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
