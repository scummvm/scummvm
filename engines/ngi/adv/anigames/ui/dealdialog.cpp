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

#include "ngi/adv/anigames/model/dealtable.h"
#include "ngi/adv/anigames/model/goals.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/dealdialog.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kBackground = 15710079,
	kLabelColor = 16904,
	kGray = 8421504,
	kIdAccounts = 2,
	kIdInput = 9,
	kIdApply = 0,
	kIdStop = 1
};

DealDialog *g_corp = nullptr;
DealDialog *g_priv = nullptr;

MapContext &map() {
	return *ui()->map();
}

}

int DealDialogCorp::_saved = 0;
int DealDialogPriv::_saved = 0;

// DealDialog_ctor (44B930)
DealDialog::DealDialog(int kind) : Dialog(Area(0, 0, 560, 480), nullptr, kCancel | kCenter | kHelp), _kind(kind) {
	_deal = map()._game->_deals->find(kind);
	_helpText = Common::String("hlp_") + _deal->_name;
}

// DealDialog_dtor (44BA80)
DealDialog::~DealDialog() {
	delete _accounts;
	delete _tip;
	delete _short;
	delete _input;
	delete _inputLabel;
	delete _funds;
	delete _fundsLabel;
	delete _count;
	delete _countLabel;
	map()._state->end();
}

// the getters of 42E880 and 42E900 with Screen_show
void DealDialog::show(int kind) {
	DealDialog *&dialog = kind == Deals::kCorporate ? g_corp : g_priv;

	if (!dialog)
		dialog = kind == Deals::kCorporate ? static_cast<DealDialog *>(new DealDialogCorp()) : static_cast<DealDialog *>(new DealDialogPriv());

	dialog->createButtons();
}

DealDialog *DealDialog::instance(int kind) {
	return kind == Deals::kCorporate ? g_corp : g_priv;
}

// DealDialog_createButtons (44BC00)
void DealDialog::createButtons() {
	Dialog::createButtons();

	Resources &res = ui()->resources();
	ScenarioState &state = *map()._state;

	if (state._running)
		setSavedValue(state._value36);
	else
		state.begin(_kind);

	const int left = _area._left;
	const int top = _area._top;

	_accounts = new AccountsScreen(this, Area(left + 30, top + 24, 0, 0));
	_accounts->setMode(map()._table->find(_kind)->_account);

	const Area &help = _help->area();

	_tip = new TextBox(this, Area(left + 30, help._top + 1, help._left - 16, help._bottom - 1), nullptr);
	_tip->setVCenter(true);
	_tip->setBackground(true, kBackground);
	_tip->setTextColor(kLabelColor);
	_tip->setFont(res.getFont(1));
	_tip->setPadding(8, 0, 0, 0);

	_short = new TextBox(this, Area(left + 30, top + 180, _area._right - 30, top + 260), nullptr);
	_short->setMultiline(true);
	_short->setFont(res.getFont(3));
	_short->setTextColor(0);
	_short->setText(res.getText(Common::String("short_") + _deal->_name).c_str());

	_funds = new TextBox(this, Area(left + 30, top + 290, left + 128, top + 318), nullptr);
	_funds->setFont(res.getFont(1));
	_funds->setTextColor(0);
	_funds->setBackground(true, kGray);
	_funds->setAlign(2);
	_funds->setVCenter(true);
	_funds->setText(formatGrouped(map()._funds->get(_deal->_account, 0)).c_str());

	_fundsLabel = new TextBox(this, Area(left + 138, top + 299, 0, 0), "txt_mem_txt");
	_fundsLabel->setFont(res.getFont(1));
	_fundsLabel->setTextColor(0);

	_count = new TextBox(this, Area(left + 30, top + 320, left + 128, top + 348), nullptr);
	_count->setFont(res.getFont(1));
	_count->setTextColor(0);
	_count->setBackground(true, kGray);
	_count->setAlign(2);
	_count->setVCenter(true);
	_count->setText(formatGrouped(_deal->_count).c_str());

	_countLabel = new TextBox(this, Area(left + 138, top + 329, 0, 0), "txt_add_txt");
	_countLabel->setFont(res.getFont(1));
	_countLabel->setTextColor(0);

	_input = new TextInput(this, Area(left + 30, top + 350, left + 130, 0), nullptr, nullptr);
	_input->setAlign(2);
	_input->setNumeric(true);
	_input->setMaxLength(6);

	_inputLabel = new TextBox(this, Area(left + 138, top + 360, 0, 0), "txt_mem_edit");
	_inputLabel->setFont(res.getFont(1));
	_inputLabel->setTextColor(0);

	setText(res.getText(Common::String("desc_") + _deal->_name).c_str());
	_tip->setText(map()._game->_goals->tipText(_kind).c_str());
	_input->setText(Common::String::format("%d", savedValue()).c_str());
	map()._game->_goals->computeCosts(_kind);
	ui()->app().redrawMain();
}

// DealDialog_onCommand (44C4D0)
void DealDialog::onCommand(Control *child, int code) {
	Goals &goals = *map()._game->_goals;

	if (child->index() == kIdAccounts) {
		if (code == kIdApply)
			goals.apply(_kind);
		else if (code == kIdStop)
			goals.cancel(_kind);

		setSavedValue(0);
		_count->setText(formatGrouped(_deal->_count).c_str());
		_input->setText(Common::String::format("%d", savedValue()).c_str());
		_accounts->refresh();
		map()._state->_value36 = 0;
		goals.computeCosts(_kind);
		ui()->app().redrawMain();
	} else if (child->index() == kIdInput) {
		if (code) {
			int value = atoi(_input->text().c_str());

			if (value > _deal->_yearLimit)
				value = _deal->_yearLimit;

			setSavedValue(value);
			_input->setText(Common::String::format("%d", savedValue()).c_str());
			map()._state->_value36 = value;
			goals.computeCosts(_kind);
		} else {
			_input->setText(Common::String::format("%d", savedValue()).c_str());
		}
	} else {
		Dialog::onCommand(child, code);
	}
}

// DealDialogCorp_ctor (44C660)
DealDialogCorp::DealDialogCorp() : DealDialog(Deals::kCorporate) {
}

// DealDialogCorp_closeInstance (44C6C0)
void DealDialogCorp::onClose() {
	g_corp = nullptr;
	delete this;
}

// DealDialogPriv_ctor (44C720)
DealDialogPriv::DealDialogPriv() : DealDialog(Deals::kPrivate) {
}

// DealDialogPriv_closeInstance (44C780)
void DealDialogPriv::onClose() {
	g_priv = nullptr;
	delete this;
}

} // End of namespace AniGames

} // End of namespace NGI
