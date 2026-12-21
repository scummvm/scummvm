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

#ifndef NGI_ANIGAMES_UI_DEALDIALOG_H
#define NGI_ANIGAMES_UI_DEALDIALOG_H

#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/goalscreens.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/textinput.h"

namespace NGI {

namespace AniGames {

// The campaign of members: the members, what they pay and the costs (DealDialog_ctor 44B930)
class DealDialog : public Dialog {
public:
	explicit DealDialog(int kind);
	// DealDialog_dtor (44BA80): the goal ends with the dialog
	~DealDialog() override;

	// DealDialog_createButtons (44BC00)
	void createButtons() override;
	// DealDialog_onCommand (44C4D0)
	void onCommand(Control *child, int code) override;

	// the getters of 42E880 and 42E900 with Screen_show
	static void show(int kind);
	static DealDialog *instance(int kind);

	TextInput *input() const { return _input; }
	AccountsScreen *accounts() const { return _accounts; }

protected:
	// the number of members that the last dialog of the kind took
	virtual void setSavedValue(int value) = 0;
	virtual int savedValue() const = 0;

	int _kind;
	Deal *_deal;
	AccountsScreen *_accounts = nullptr;
	TextBox *_tip = nullptr;
	TextBox *_short = nullptr;
	TextInput *_input = nullptr;
	TextBox *_inputLabel = nullptr;
	TextBox *_funds = nullptr;
	TextBox *_fundsLabel = nullptr;
	TextBox *_count = nullptr;
	TextBox *_countLabel = nullptr;
};

// DealDialogCorp_ctor (44C660), singleton 482E9C
class DealDialogCorp : public DealDialog {
public:
	DealDialogCorp();

	// DealDialogCorp_closeInstance (44C6C0)
	void onClose() override;

protected:
	void setSavedValue(int value) override { _saved = value; }
	int savedValue() const override { return _saved; }

private:
	static int _saved;
};

// DealDialogPriv_ctor (44C720), singleton 482EA0
class DealDialogPriv : public DealDialog {
public:
	DealDialogPriv();

	// DealDialogPriv_closeInstance (44C780)
	void onClose() override;

protected:
	void setSavedValue(int value) override { _saved = value; }
	int savedValue() const override { return _saved; }

private:
	static int _saved;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
