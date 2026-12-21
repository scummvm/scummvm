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
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/finaldialog.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"
#include "ngi/adv/anigames/ui/userform.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kShadowText = 16904,
	kShadow = 65303,
	kListColor = 16769471,
	kRows = 5
};

MapContext &map() {
	return *ui()->map();
}

Resources &resources() {
	return ui()->resources();
}

// HighScores_init (4516F0), HighScores_load (451A70)
void initHighScores() {
	IniFile ini;
	Common::String text;

	if (map()._host->readFile("score.ini", text))
		ini.setText(text);

	highScores() = HighScores();
	highScores().load(ini);
}

}

// Score_calc (44DC60)
int currentScore() {
	const MapContext &m = map();

	return calcScore(m._game->mode(), m._clock->totalDays(), m._leo->total(), m._leo->regionTotal(*m._grid), m._misc->_rate);
}

HighScores &highScores() {
	static HighScores scores;

	return scores;
}

// HighScores_save (451C10)
void saveHighScores() {
	const Common::String text = highScores().text();

	if (!map()._host->writeFile("score.ini", Common::Array<byte>((const byte *)text.c_str(), text.size())))
		warning("AniGames: the table of scores cannot be saved");
}

// ScoreRow_ctor (451E50)
ScoreRow::ScoreRow(Control *parent, int row) : Label(parent, nullptr) {
	_data = row;
	_font = resources().getFont(1);
}

// ScoreRow_paint (451F30)
void ScoreRow::paint() {
	Screen &screen = ui()->screen();
	const ScoreEntry &entry = highScores().entry(_data);
	const Common::String name = entry._busy ? entry._name : resources().getText("txt_score_empty");
	const int y = (_area._top + _area._bottom - _font->_info._height) / 2 + 2;

	_font->_info._color = 0;
	screen.text(_font, name.c_str(), _area._left + 8, y);

	if (entry._busy) {
		const Common::String score = formatGrouped(entry._score);
		const int x = _area._right - screen.textWidth(_font, score.c_str()) - 8;

		_font->_shadowColor = kShadow;
		_font->_info._color = kShadow;
		screen.text(_font, score.c_str(), x + _font->_shadowOffset, _font->_shadowOffset + y + 1);
		_font->_info._color = kShadowText;
		screen.text(_font, score.c_str(), x, y + 1);
	}

	Control::paint();
}

FinalDialog *FinalDialog::_instance = nullptr;

// FinalDialog_ctor (44D0D0)
FinalDialog::FinalDialog() : Dialog(Area(0, 0, 520, 390), "dt_final", kOk | kCancel | kFullScreen | kCenterFull | kHelp) {
	_helpText = "hlp_final";
	initHighScores();
}

// FinalDialog_dtor (44D2C0)
FinalDialog::~FinalDialog() {
	delete _picture;
	delete _member;
	delete _rate;
	delete _nameLabel;
	delete _input;
	delete _scoreLabel;
	delete _list;
}

// FinalDialog_show (44DB30)
void FinalDialog::show(int kind) {
	if (!_instance)
		_instance = new FinalDialog();

	_instance->_kind = kind;
	_instance->createButtons();
}

// FinalDialog_createButtons (44D380)
void FinalDialog::createButtons() {
	Dialog::createButtons();

	const int left = _area._left;
	const int top = _area._top;
	const int right = _area._right;

	_ok->setPicture(134, 26);
	_ok->setTooltipText(resources().getText("tt_fin_save"));

	_picture = new PictureBox(this, Area(left + 46, top + 30, 0, 0));
	_picture->setPictureByName("ratlog.dib", nullptr);

	_member = new Button(this, Area(left + 24, top + 146, left + 130, top + 252), "tt_be_member", nullptr);
	_member->setPicture(135, 106);

	_rate = new TextBox(this, Area(left + 140, top + 35, 0, 0), nullptr);
	_rate->setFont(resources().getFont(1));
	_rate->setTextColor(0);

	_nameLabel = new TextBox(this, Area(left + 140, top + 64, 0, 0), "txt_fin_name");
	_nameLabel->setFont(resources().getFont(1));
	_nameLabel->setTextColor(0);

	_input = new TextInput(this, Area(left + 140, top + 77, right - 30, 0), nullptr, nullptr);
	_input->setAlign(0);
	_input->setMaxLength(20);

	_scoreLabel = new TextBox(this, Area(left + 140, top + 133, 0, 0), "txt_fin_score");
	_scoreLabel->setFont(resources().getFont(1));
	_scoreLabel->setTextColor(0);

	_list = new ItemList(this, Area(left + 140, top + 145, right - 30, top + 305), nullptr);
	_list->setStriped(true);
	_list->setRowSize(30);
	_list->disable();
	_list->setBackground(true, kListColor);

	_rate->setText((resources().getText("txt_fin_rate") + " " + formatGrouped(currentScore())).c_str());

	if (_kind == 10) {
		_input->disable();
		_ok->disable();
	} else if (_kind == 11) {
		_input->disable();
	}

	for (int i = 0; i < kRows; i++)
		new ScoreRow(_list, i);
}

// FinalDialog_close (44D940)
void FinalDialog::onClose() {
	_instance = nullptr;
	delete this;
	ui()->app().state().set(StateMachine::kSystemMenu, 0);
}

// FinalDialog_onCommand (44D980)
void FinalDialog::onCommand(Control *child, int code) {
	if (child->index() == 4) {
		map()._host->openUrl(map()._ini->getString("urls", "be_member"));
	} else if (child->index() == 7) {
		if (!code)
			return;

		highScores().add(_input->text(), currentScore());
		saveHighScores();
		_input->disable();
		_list->setDirty(true);
		_list->clear();

		for (int i = 0; i < kRows; i++)
			new ScoreRow(_list, i);
	} else {
		Dialog::onCommand(child, code);
	}
}

// FinalDialog_showUserForm (44DB10)
void FinalDialog::onOk() {
	UserFormDialog::show();
}

} // End of namespace AniGames

} // End of namespace NGI
