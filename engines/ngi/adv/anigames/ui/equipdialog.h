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

#ifndef NGI_ANIGAMES_UI_EQUIPDIALOG_H
#define NGI_ANIGAMES_UI_EQUIPDIALOG_H

#include "ngi/adv/anigames/model/equipment.h"
#include "ngi/adv/anigames/ui/bars.h"
#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/goalscreens.h"
#include "ngi/adv/anigames/ui/label.h"
#include "ngi/adv/anigames/ui/list.h"
#include "ngi/adv/anigames/ui/listmenu.h"

namespace NGI {

namespace AniGames {

struct Picture;

// The title and text of a shop item: the parts of equip_<name> (Equip_loadCod 433BA0)
void equipTexts(const EquipInfo &item, Common::String &title, Common::String &description);
// Format_period (415370): a number of months as months or years
Common::String formatPeriod(int months);

// A place of the equipment grid: the picture of its item and its life (EquipSlotButton_ctor 4328D0)
class EquipSlotButton : public FramedButton {
public:
	explicit EquipSlotButton(Control *parent);

	// slot 20, EquipSlotButton_draw (4329A0)
	void drawFace(int left, int top, int right, int bottom) override;
	// EquipShop_onBuy (432B50): the place of the item and what the player may do with it
	void onBuy(int item);

private:
	const EquipGrid::Slot *_slot = nullptr;
};

// A row of the shop: the item, the series it belongs to and its places (EquipItemRow_ctor 4331F0)
class EquipItemRow : public Label {
public:
	EquipItemRow(Control *parent, int item);

	// EquipItemRow_draw (433330)
	void paint() override;

private:
	Picture *_picture;
	int _frameHeight = 38;
	int _stripTop = 0;
};

// The text box of the figures of an item (EquipBox_ctor 432CE0)
class EquipBox : public TextBox {
public:
	EquipBox(Control *parent, const Area &area);

	// EquipBox_draw (432D50): the life, the price and the cost of the year at the right
	void paint() override;
};

// The efficiency of the patrol and what the changes do to it (EquipSummary_ctor 434160)
class EquipSummary : public Control {
public:
	EquipSummary(Control *parent, const Area &area);

	// EquipSummary_draw (434450)
	void paint() override;

private:
	Common::String _effect;
	Common::String _cost;
	FontData *_title;
};

// The menu that offers the items of a series (EquipListMenu_ctor 434B90, singleton 482EFC)
class EquipListMenu : public ListMenu {
public:
	EquipListMenu();
	~EquipListMenu() override;

	// EquipListMenu_layout (434C40)
	void paint() override;
	// EquipListMenu_reset (434C10), the release (434C20), EquipListMenu_onClick (434ED0)
	void populate() override;
	void release() override;
	void onSelect(int row) override;

	// EquipListMenu_addRow (434DB0): the menu opens above the button with a row for every item
	void addRows(const Control *button);

	static void show();
	static EquipListMenu *instance() { return _instance; }

private:
	Picture *_pointer = nullptr;

	static EquipListMenu *_instance;
};

// A row of the menu of a series (EquipRowWidget_ctor 434F10)
class EquipRowWidget : public AutoLabel {
public:
	EquipRowWidget(ListMenu *menu, int row);

	// EquipRowWidget_draw (4350A0)
	void paint() override;

private:
	Picture *_picture;
	int _frameHeight = 38;
	Picture *_stripAll;
	int _stripHeight = 29;
	int _stripTop = 0;
};

// The equipment of a patrol: the shop, the places, the costs (EquipDialog_ctor 431670, 482EF0)
class EquipDialog : public Dialog {
public:
	EquipDialog();
	~EquipDialog() override;

	// the getter of 430210 and Screen_show
	static void show();
	static EquipDialog *instance() { return _instance; }

	// EquipDialog_layout (431980)
	void createButtons() override;
	// EquipDialog_onEvent (4324D0)
	void onCommand(Control *child, int code) override;
	// the code at 4324B0
	void onClose() override;

	ScrollList *shop() const { return _list; }

private:
	// EquipDialog_loadPalette (432610): the item of the row shows in the boxes and on the places
	void showItem(int row);

	StripedList *_list = nullptr;
	VSlider *_slider = nullptr;
	AccountsScreen *_accounts = nullptr;
	ItemList *_places = nullptr;
	ImageButton *_all = nullptr;
	EquipSummary *_summary = nullptr;
	BevelBox *_bevel = nullptr;
	PictureBox *_picture = nullptr;
	TextBox *_head = nullptr;
	EquipBox *_figures = nullptr;
	TextBox *_title = nullptr;
	TextBox *_text = nullptr;
	PictureBox *_illustration = nullptr;

	static int _selected;
	static EquipDialog *_instance;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
