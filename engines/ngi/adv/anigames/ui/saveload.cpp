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


#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/saveload.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

LoadDialog *LoadDialog::_instance = nullptr;
SaveDialog *SaveDialog::_instance = nullptr;

// SaveSlot_refresh (42A040)
void SaveSlot::refresh(int row) {
	_empty = !ui()->map()->_host->readSlotHeader(row, _header);
}

// SaveArchive_activate (42A5D0)
void SaveArchive::activate() {
	_active = true;

	for (int i = 0; i < kSlots; i++)
		_slots[i].refresh(i);
}

// SaveArchive_deactivate (42A600)
void SaveArchive::deactivate() {
	for (int i = 0; i < kSlots; i++)
		_slots[i].refresh(i);

	_active = false;
}

// SaveSlotRow_ctor (42A670)
SaveSlotRow::SaveSlotRow(Control *parent, int row) : Label(parent, nullptr), _slot(&ui()->saves().slot(row)) {
	_data = row;
	_font = ui()->resources().getFont(1);
	_icon = ui()->resources().getImage(69);
}

// SaveSlotRow_draw (42A7F0)
void SaveSlotRow::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int top = _area._top;

	if (_slot->empty()) {
		_font->_info._color = 0;
		screen.text(_font, ui()->resources().getText("txt_empty_slot").c_str(), left + _icon->width() + 6, top + 8);
	} else {
		const SaveHeader &header = _slot->header();

		_icon->setOrigin(left + 4, top + 8);
		screen.putPicture(_icon);

		_font->_info._color = 0;
		screen.text(_font, Common::String::format("%d", header._leopards).c_str(), left + _icon->width() + 6, top + 8);

		const Common::String date = ui()->map()->_clock->formatDate(header._month, header._year);

		_font->_info._color = 0;
		screen.text(_font, date.c_str(), left + _icon->width() + 31, _area._bottom - _font->_info._height - 4);
	}

	Control::paint();
}

// SaveLoadDialogBase_ctor (429670)
SaveLoadDialog::SaveLoadDialog(const char *titleKey) : Dialog(Area(0, 0, 595, 390), titleKey, kOk | kCancel | kFullScreen | kCenterFull) {
	ui()->saves().activate();
}

// SaveLoadDialogBase_dtor (429760)
SaveLoadDialog::~SaveLoadDialog() {
	ui()->saves().deactivate();
	delete _list;
	delete _picture;
}

// SaveLoadDialogBase_onShow (429840)
void SaveLoadDialog::createButtons() {
	Dialog::createButtons();

	_list = new StripedList(this, Area(_area._left + 32, _area._top + 48, _area._left + 314, _area._top + 290), nullptr);

	for (int i = 0; i < SaveArchive::kSlots; i++)
		new SaveSlotRow(_list, i);

	_list->setKeys(true);
	_list->setWheel(true);
	_list->setRowSize(40);
	_picture = new PictureBox(this, Area(_area._left + 330, _area._top + 40, 0, 0));
	_list->select(ui()->saves().current());
}

// SaveLoadDialog_onCommand (4299E0): the list is the third child
void SaveLoadDialog::onCommand(Control *child, int code) {
	if (child->index() == 2)
		onSelect(code);
	else
		Dialog::onCommand(child, code);
}

// LoadDialog_ctor (429A30)
LoadDialog::LoadDialog() : SaveLoadDialog("dt_load") {
}

// Screen482E58_get (41D620) and Screen_show
void LoadDialog::show() {
	if (!_instance)
		_instance = new LoadDialog();

	_instance->createButtons();
}

// LoadDialog_onShow (429A90)
void LoadDialog::createButtons() {
	SaveLoadDialog::createButtons();
	_picture->setPicture(51);
	_ok->setTooltipText(ui()->resources().getText("tt_ok_load"));
}

// LoadDialog_release (429B60)
void LoadDialog::onClose() {
	_instance = nullptr;
	delete this;
}

// LoadDialog_confirm (429B80)
void LoadDialog::onAccepted() {
	StateMachine &state = ui()->app().state();

	ui()->map()->_host->loadSlot(ui()->saves().current());
	state.set(StateMachine::kPlay, 0);
	state.setFlag(true);
}

// LoadDialog_onSelect (429BD0): there is nothing to load from an empty place
void LoadDialog::onSelect(int row) {
	ui()->saves().setCurrent(row);

	if (ui()->saves().slot(row).empty())
		_ok->disable();
	else
		_ok->enable();
}

// SaveDialog_ctor (429CC0)
SaveDialog::SaveDialog() : SaveLoadDialog("dt_save") {
}

// Screen482E64_get (41D570) and Screen_show
void SaveDialog::show() {
	if (!_instance)
		_instance = new SaveDialog();

	_instance->createButtons();
}

// SaveDialog_onShow (429D20)
void SaveDialog::createButtons() {
	SaveLoadDialog::createButtons();
	_picture->setPicture(50);
	_ok->setTooltipText(ui()->resources().getText("tt_ok_save"));
}

// SaveDialog_release (429DF0)
void SaveDialog::onClose() {
	_instance = nullptr;
	delete this;
}

// SaveDialog_confirm (429E10)
void SaveDialog::onAccepted() {
	ui()->map()->_host->saveSlot(ui()->saves().current());
	ui()->app().state().setFlag(true);
}

// SaveDialog_onSelect (429E40)
void SaveDialog::onSelect(int row) {
	ui()->saves().setCurrent(row);
}

} // End of namespace AniGames

} // End of namespace NGI
