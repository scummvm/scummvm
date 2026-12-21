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


#ifndef NGI_ANIGAMES_UI_SAVELOAD_H
#define NGI_ANIGAMES_UI_SAVELOAD_H

#include "ngi/adv/anigames/model/savegame.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/list.h"

namespace NGI {

namespace AniGames {

struct Picture;

// One of the six places of the saved games (SaveSlot_ctor 429E80)
class SaveSlot {
public:
	// SaveSlot_refresh (42A040): the place is empty unless the saved game is there with its header
	void refresh(int row);
	bool empty() const { return _empty; }
	const SaveHeader &header() const { return _header; }

private:
	bool _empty = true;
	SaveHeader _header;
};

// The six places and the one that is chosen (SaveArchive_ctor 42A420, object 482CA8)
class SaveArchive {
public:
	enum {
		kSlots = 6
	};

	// SaveArchive_activate (42A5D0), SaveArchive_deactivate (42A600): the places are read again
	void activate();
	void deactivate();
	bool active() const { return _active; }
	SaveSlot &slot(int row) { return _slots[row]; }
	// SaveArchive_setCurrent (42A630), SaveArchive_getCurrent (42A640)
	int current() const { return _current; }
	void setCurrent(int row) { _current = row; }

private:
	SaveSlot _slots[kSlots];
	int _current = 0;
	bool _active = false;
};

// A row of the list: the leopards and the date of a saved game (SaveSlotRow_ctor 42A670)
class SaveSlotRow : public Label {
public:
	SaveSlotRow(Control *parent, int row);

	// SaveSlotRow_draw (42A7F0)
	void paint() override;

private:
	SaveSlot *_slot;
	Picture *_icon;
};

// The common part of the load and save windows (SaveLoadDialogBase_ctor 429670)
class SaveLoadDialog : public Dialog {
public:
	explicit SaveLoadDialog(const char *titleKey);
	// SaveLoadDialogBase_dtor (429760)
	~SaveLoadDialog() override;

	// SaveLoadDialogBase_onShow (429840), SaveLoadDialog_onCommand (4299E0)
	void createButtons() override;
	void onCommand(Control *child, int code) override;
	// slot 24: a row of the list is chosen
	virtual void onSelect(int row) = 0;

	ScrollList *list() const { return _list; }
	PictureBox *picture() const { return _picture; }

protected:
	StripedList *_list = nullptr;
	PictureBox *_picture = nullptr;
};

// The load window (LoadDialog_ctor 429A30, singleton 482E58)
class LoadDialog : public SaveLoadDialog {
public:
	LoadDialog();

	// Screen482E58_get (41D620) and Screen_show
	static void show();
	static LoadDialog *instance() { return _instance; }

	// LoadDialog_onShow (429A90), LoadDialog_release (429B60), LoadDialog_confirm (429B80)
	// LoadDialog_onSelect (429BD0)
	void createButtons() override;
	void onClose() override;
	void onAccepted() override;
	void onSelect(int row) override;

private:
	static LoadDialog *_instance;
};

// The save window (SaveDialog_ctor 429CC0, singleton 482E64)
class SaveDialog : public SaveLoadDialog {
public:
	SaveDialog();

	// Screen482E64_get (41D570) and Screen_show
	static void show();
	static SaveDialog *instance() { return _instance; }

	// SaveDialog_onShow (429D20), SaveDialog_release (429DF0), SaveDialog_confirm (429E10)
	// SaveDialog_onSelect (429E40)
	void createButtons() override;
	void onClose() override;
	void onAccepted() override;
	void onSelect(int row) override;

private:
	static SaveDialog *_instance;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
