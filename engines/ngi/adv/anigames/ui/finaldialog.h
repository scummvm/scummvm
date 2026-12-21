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


#ifndef NGI_ANIGAMES_UI_FINALDIALOG_H
#define NGI_ANIGAMES_UI_FINALDIALOG_H

#include "ngi/adv/anigames/model/score.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/list.h"
#include "ngi/adv/anigames/ui/textinput.h"

namespace NGI {

namespace AniGames {

// Score_calc (44DC60) of the game that is going
int currentScore();
// HighScores (483DB4): the table of save/score.ini
HighScores &highScores();
// HighScores_save (451C10): the table goes to its file
void saveHighScores();

// A line of the table of the best players (ScoreRow_ctor 451E50, vtable 4718E0)
class ScoreRow : public Label {
public:
	ScoreRow(Control *parent, int row);

	// ScoreRow_paint (451F30)
	void paint() override;
};

// The end of the game: score, name, table of the best (FinalDialog_ctor 44D0D0, singleton 482D0C)
class FinalDialog : public Dialog {
public:
	FinalDialog();
	// FinalDialog_dtor (44D2C0)
	~FinalDialog() override;

	// FinalDialog_show (44DB30): kind 9 the leopards are saved, 10 lost, 11 the years are over
	static void show(int kind);
	static FinalDialog *instance() { return _instance; }

	// FinalDialog_createButtons (44D380), FinalDialog_close (44D940), FinalDialog_onCommand (44D980)
	void createButtons() override;
	void onClose() override;
	void onCommand(Control *child, int code) override;
	// FinalDialog_showUserForm (44DB10)
	void onOk() override;

	TextInput *input() const { return _input; }
	ScrollList *list() const { return _list; }
	TextBox *rate() const { return _rate; }

private:
	PictureBox *_picture = nullptr;
	Button *_member = nullptr;
	TextBox *_rate = nullptr;
	TextBox *_nameLabel = nullptr;
	TextInput *_input = nullptr;
	TextBox *_scoreLabel = nullptr;
	ItemList *_list = nullptr;
	int _kind = 9;

	static FinalDialog *_instance;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
