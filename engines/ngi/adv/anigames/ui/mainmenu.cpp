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


#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/listmenu.h"
#include "ngi/adv/anigames/ui/mainmenu.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/saveload.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kShadowColor = 16904,
	kShadowOffset = 2,
	kHeadingColor = 59196,
	kLineColor = 55085
};

}

MainMenu *MainMenu::_instance = nullptr;

// Credits_loadPages (457720)
void Credits::load(Resources &resources) {
	TextLines pages;

	splitText(resources.getText("authors"), "@", pages);

	for (uint i = 0; i < pages.size(); i++) {
		_pages.push_back(Page());
		parsePage(pages[i], _pages.back());
	}

	resources.eraseText("authors");
}

// CreditsPage_parse (4579C0)
void Credits::parsePage(const Common::String &text, Page &page) {
	TextLines lines;

	splitText(text, "\n", lines);

	for (uint i = 0; i < lines.size(); i++) {
		Line line;

		line._text = lines[i];

		if (line._text[0] == '>') {
			line._heading = true;
			line._text.deleteChar(0);
			page._headings++;
		}

		page._lines.push_back(line);
	}
}

// MainMenu_ctor (458370)
MainMenu::MainMenu() : Dialog(Area(0, 100, 330, 520), "dt_main", kFullScreen | kCenterFull) {
	for (int i = 0; i < kButtons; i++)
		_buttons[i] = nullptr;
}

// MainMenu_dtor (458480)
MainMenu::~MainMenu() {
	for (int i = 0; i < kButtons; i++)
		delete _buttons[i];

	delete _title;
	delete _wwf;
	delete _nikita;
}

// the code at 412AC0 and Screen_show (42BFA0)
void MainMenu::show() {
	if (!_instance)
		_instance = new MainMenu();

	_instance->createButtons();
}

// MainMenu_createButtons (4585C0)
void MainMenu::createButtons() {
	static const struct {
		const char *_tooltip;
		const char *_text;
		int _step;
	} kRows[kButtons] = {
		{ "tt_sys_cont", "bt_sys_cont", 60 },
		{ "tt_sys_new", "bt_sys_new", 40 },
		{ "tt_sys_load", "bt_sys_load", 40 },
		{ "tt_sys_save", "bt_sys_save", 40 },
		{ "tt_sys_gams", "bt_sys_gams", 60 },
		{ "tt_sys_cred", "bt_sys_cred", 60 },
		{ "tt_sys_exit", "bt_sys_exit", 0 }
	};

	Dialog::createButtons();

	Area area(_area._left + 63, _area._top + 45, _area._left + 273, 0);

	for (int i = 0; i < kButtons; i++) {
		_buttons[i] = new ImageButton(this, area, kRows[i]._tooltip, kRows[i]._text);
		area._top += kRows[i]._step;
		area._bottom += kRows[i]._step;
	}

	_title = new PictureBox(this, Area(325, 30, 0, 0));
	_title->setPictureByName("title.ngb", "title.pal");
	_wwf = new PictureBox(this, Area(14, 0, 0, 0));
	_wwf->setPictureByName("wlogo.ngb", "wlogo.pal");
	_nikita = new PictureBox(this, Area(10, 714, 0, 0));
	_nikita->setPictureByName("nlogo.ngb", "nlogo.pal");

	StateMachine &state = ui()->app().state();

	_state = state.state();
	showButtons();
	ui()->app().host()->hideAmbient(false);
	state.setFlag(false);
}

// MainMenu_showButtons (458A70)
void MainMenu::showButtons() {
	for (int i = 0; i < kButtons; i++)
		_buttons[i]->setEnabled(!_credits);

	if (_state != StateMachine::kPlay) {
		_active = false;
		_buttons[3]->disable();
		_buttons[0]->disable();
	}
}

// MainMenu_close (458B40)
void MainMenu::onClose() {
	ui()->app().host()->refreshAmbient();
	_instance = nullptr;
	delete this;
}

// MainMenu_onCommand (458B80)
void MainMenu::onCommand(Control *child, int code) {
	MapContext &map = *ui()->map();

	switch (child->index()) {
	case 0:
		close();
		break;

	case 1:
		DifficultyMenu::show(_buttons[1]->area());
		break;

	case 2:
		LoadDialog::show();
		break;

	case 3:
		SaveDialog::show();
		break;

	case 4:
		map._host->openUrl(map._ini->getString("urls", "leo_on_www"));
		break;

	case 5:
		_pages.load(ui()->resources());
		_credits = true;
		_page = 0;
		_stamp = ui()->app().timer().ticks();
		showButtons();
		ui()->app().redrawMain();
		break;

	case 6:
		close();
		ui()->app().quit();
		break;

	default:
		Dialog::onCommand(child, code);
		break;
	}
}

// MainMenu_onTimer (458D70)
void MainMenu::tick() {
	App &app = ui()->app();
	StateMachine &state = app.state();

	if (_state != StateMachine::kPlay && state.state() == StateMachine::kPlay) {
		close();
		return;
	}

	if (state.flag()) {
		state.setFlag(false);
		close();
	} else if (_credits) {
		if (app.timer().secondsSince(_stamp) >= _delay) {
			_page++;

			if (_page >= _pages.pages())
				_page = 0;

			_stamp = app.timer().ticks();
			app.redrawMain();
		}
	} else {
		Control::tick();
	}
}

// MainMenu_onKeyDown (458EA0)
bool MainMenu::onKeyDown(const KeyEvent &event) {
	if (!_credits)
		return Dialog::onKeyDown(event);

	endCredits();

	return true;
}

// MainMenu_onMouseDown (458EF0)
bool MainMenu::onLeftDown(const MouseEvent &event) {
	if (!_credits)
		return false;

	endCredits();

	return true;
}

// the end of the credits: the object goes, the buttons come back
void MainMenu::endCredits() {
	_pages.clear();
	_credits = false;
	showButtons();
	ui()->app().redrawMain();
}

// MainMenu_paintCredits (458F40)
void MainMenu::paint() {
	if (!_credits) {
		Dialog::paint();

		return;
	}

	Screen &screen = ui()->screen();

	screen.applyFx(0, 0, 0, 1023, 767);
	screen.applyFx(0, 0, 0, 1023, 767);
	_title->redraw();
	_wwf->redraw();
	_nikita->redraw();

	FontData *font = ui()->resources().getFont(0);
	const int height = font->_info._height;

	font->_shadowColor = kShadowColor;
	font->_shadowOffset = kShadowOffset;

	const Credits::Page &page = _pages.page(_page);
	const int count = page._lines.size();
	int total = (height + 4) * (count - 1) + height + 10;

	if (page._headings > 1)
		total += 14 * page._headings - 14;

	int y = (760 - total) / 2;

	for (int i = 0; i < count; i++) {
		const Credits::Line &line = page._lines[i];
		const int x = (1034 - screen.textWidth(font, line._text.c_str())) / 2;

		if (i > 0 && line._heading)
			y += 14;

		font->_info._color = font->_shadowColor;
		screen.text(font, line._text.c_str(), x + font->_shadowOffset, y + font->_shadowOffset);
		font->_info._color = line._heading ? kHeadingColor : kLineColor;
		screen.text(font, line._text.c_str(), x, y);
		y += (line._heading ? 14 : 4) + height;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
