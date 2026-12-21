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
#include "ngi/adv/anigames/model/equipeditor.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/equipdialog.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kBackground = 15710079,
	kLabelColor = 16904,
	kShadow = 65303,
	kBar = 4210752,
	kBox = 15389611,
	kEmpty = 14869218,
	kExpired = 16711680,
	kRowFill = 16771271,
	kRowLight = 16773077,
	kRowLine = 15452323,
	kEdge = 8421504,
	kIdList = 2,
	kIdSlider = 3,
	kIdAccounts = 4,
	kIdPlaces = 5,
	kIdAll = 6
};

MapContext &map() {
	return *ui()->map();
}

EquipEditor &editor() {
	return *map()._game->_editor;
}

const EquipInfo &info(int item) {
	return map()._game->_equipment.get(item);
}

// the item that holds the places of the series
int baseItem(int item) {
	return info(item)._row ? info(item)._row : item;
}

}

EquipListMenu *EquipListMenu::_instance = nullptr;
EquipDialog *EquipDialog::_instance = nullptr;
int EquipDialog::_selected = 0;

// the parts of the text equip_<name>
void equipTexts(const EquipInfo &item, Common::String &title, Common::String &description) {
	TextLines parts;

	splitText(ui()->resources().getText(Common::String("equip_") + item._name), "|", parts);
	title = parts.size() > 0 ? parts[0] : Common::String();
	description = parts.size() > 1 ? parts[1] : Common::String();
}

// Format_period (415370)
Common::String formatPeriod(int months) {
	const char *key = "period_month";
	int number = months;

	if (months >= 12) {
		number = months / 12;

		if (number == 1)
			key = "period_years_1";
		else if (number >= 2 && number <= 4)
			key = "period_years_3";
		else
			key = "period_years_n";
	}

	return Common::String::format("%d %s", number, ui()->resources().getText(key).c_str());
}

// EquipSlotButton_ctor (4328D0)
EquipSlotButton::EquipSlotButton(Control *parent) : FramedButton(parent, Area(), nullptr, nullptr) {
	setPicture(104, 38);
	resize(64, 51);
}

// EquipSlotButton_draw (4329A0)
void EquipSlotButton::drawFace(int left, int top, int right, int bottom) {
	Screen &screen = ui()->screen();
	EquipGrid &grid = editor().grid();

	if (!_enabled) {
		screen.rectangle(16769471, left, top, right + 1, bottom + 1);
		return;
	}

	uint color = kEmpty;

	if (_slot->_item != -1 && grid.isExpired(*_slot))
		color = kExpired;

	screen.rectangle(color, left + 1, top + 1, right - 1, bottom - 1);

	if (_slot->_item == -1)
		return;

	_picture->setOriginX(left + 2);
	_stripTop = top + 1;
	screen.pushClipY(_stripTop, _frameHeight + _stripTop - 1);
	_picture->setOriginY(_stripTop - _slot->_item * _frameHeight);
	screen.putPicture(_picture);
	screen.popClipY();

	const int edge = right - 3;
	const int width = (int)(grid.remaining(*_slot) * (double)(right - left - 10) + 0.5);

	screen.line(0, left + 3, top + 41, edge, top + 41);
	screen.line(0, left + 3, top + 48, edge, top + 48);
	screen.line(0, left + 3, top + 41, left + 3, top + 48);
	screen.line(0, edge, top + 41, edge, top + 48);

	if (width > 0)
		screen.rectangle(0, left + 5, top + 43, width + left + 5, top + 46);
}

// EquipShop_onBuy (432B50)
void EquipSlotButton::onBuy(int item) {
	const int base = baseItem(item);
	EquipGrid &grid = editor().grid();

	_slot = &grid.slot(base, _data);

	const char *key = "tt_shop_ok";

	if (_slot->_item == -1)
		key = "tt_shop_empty";
	else if (grid.isExpired(*_slot))
		key = "tt_shop_failed";

	_tooltipText = ui()->resources().getText(key);

	if (_data < info(base)._max)
		enable();
	else
		disable();

	_dirty = true;
}

// EquipItemRow_ctor (4331F0)
EquipItemRow::EquipItemRow(Control *parent, int item) : Label(parent, nullptr) {
	_data = item;
	_font = ui()->resources().getFont(1);
	_picture = ui()->resources().getImage(104);
}

// EquipItemRow_draw (433330)
void EquipItemRow::paint() {
	Screen &screen = ui()->screen();
	const int top = _area._top + 3;
	const int left = _area._left + 7;
	const int bottom = _frameHeight + top - 2;
	const int width = _picture->width();
	const int right = left + width;

	screen.line(0, left - 1, top, right, top);
	screen.line(0, left - 1, bottom, right, bottom);
	screen.line(0, left - 1, top, left - 1, bottom);
	screen.line(0, right, top, right, bottom);
	screen.rectangle(kEmpty, left, top + 1, width + left - 1, _frameHeight + top - 3);

	_picture->setOriginX(left);
	_stripTop = top;
	screen.pushClipY(top, _frameHeight + top - 1);
	_picture->setOriginY(top - _data * _frameHeight);
	screen.putPicture(_picture);
	screen.popClipY();

	const int connector = width + left + 1;
	const int middle = top + _frameHeight / 2;

	switch (info(_data)._tier) {
	case 1:
		screen.line(0, connector, middle, connector + 12, middle);
		screen.line(0, connector + 12, middle, connector + 12, _area._bottom);
		break;

	case 2:
		screen.line(0, connector, middle, connector + 12, middle);
		screen.line(0, connector + 12, _area._top, connector + 12, _area._bottom);
		break;

	case 3:
		screen.line(0, connector, middle, connector + 12, middle);
		screen.line(0, connector + 12, middle, connector + 12, _area._top);
		break;

	default:
		break;
	}

	const int base = baseItem(_data);
	EquipGrid &grid = editor().grid();

	for (int column = 0; column < info(base)._max; column++) {
		const int x = _area._right - column * 11 - 13;
		const int y = _area._bottom - 11;

		screen.line(0, x, y, x + 8, y);
		screen.line(0, x, y + 8, x + 8, y + 8);
		screen.line(0, x, y, x, y + 8);
		screen.line(0, x + 8, y, x + 8, y + 8);

		const EquipGrid::Slot &slot = grid.slot(base, column);

		if (slot._item != -1 && slot._item == _data)
			screen.rectangle(grid.isExpired(slot) ? kExpired : 0, x + 1, y + 1, x + 7, y + 7);
	}

	Common::String title, description;

	equipTexts(info(_data), title, description);
	_font->_info._color = _color;
	screen.text(_font, title.c_str(), _area._right - screen.textWidth(_font, title.c_str()) - 8, _area._top + 8);
	Control::paint();
}

// EquipBox_ctor (432CE0)
EquipBox::EquipBox(Control *parent, const Area &area) : TextBox(parent, area, nullptr) {
}

// EquipBox_draw (432D50)
void EquipBox::paint() {
	Screen &screen = ui()->screen();
	const EquipInfo &item = info(_data);

	TextBox::paint();

	const Common::String values[3] = { formatPeriod(12 * item._lifeYears), formatGrouped(item._onceCost), formatGrouped(item._yearCost) };
	int y = _area._top + _padTop;

	for (int i = 0; i < 3; i++) {
		screen.text(_font, values[i].c_str(), _area._right - _padRight - screen.textWidth(_font, values[i].c_str()), y);
		y += _font->_info._height + _lineGap;
	}
}

// EquipSummary_ctor (434160)
EquipSummary::EquipSummary(Control *parent, const Area &area) : Control(parent, area) {
	resize(310, 85);
	_font = ui()->resources().getFont(1);
	_title = ui()->resources().getFont(0);
	_effect = ui()->resources().getText("poa_lbi_eff");
	_cost = ui()->resources().getText("poa_lbi_cost");
}

// EquipSummary_draw (434450)
void EquipSummary::paint() {
	Screen &screen = ui()->screen();
	EquipEditor &edit = editor();

	screen.rectangle(kBackground, _area._left, _area._top, _area._right, _area._bottom);
	_title->_info._color = 0;
	screen.text(_title, edit.object()->_name.c_str(), _area._left + 8, _area._top + 16);

	const int height = 2 * _font->_info._height;
	const int bottom = _area._bottom - height - 13;
	const int top = _area._bottom - height - 21;
	const int right = _area._right - 8;
	const int left = right - 164;
	const int effect = (int)(edit.object()->efficiency() * 160.0 + 0.5) + left + 2;

	screen.line(kBar, left, top, right, top);
	screen.line(kBar, left, bottom, right, bottom);
	screen.line(kBar, left, top, left, bottom);
	screen.line(kBar, right, top, right, bottom);
	screen.rectangle(kBar, left + 2, top + 2, effect, bottom - 2);

	const double change = edit.poacherEffect();

	if (change != 0.0) {
		const int width = (int)(change * 160.0 + 0.5);

		if (width) {
			if (width <= 0)
				screen.rectangle(kExpired, width + effect + 1, top + 2, effect, bottom - 2);
			else
				screen.rectangle(65280, effect + 1, top + 2, effect + width, bottom - 2);
		}
	}

	const Common::String cost = formatGrouped(edit.object()->_equip->yearCost());
	const int x = _area._right - 8 - screen.textWidth(_font, cost.c_str());
	const int y = _area._bottom - _font->_info._height - 13;

	_font->_shadowColor = kShadow;
	_font->_info._color = kLabelColor;

	const uint color = _font->_info._color;

	_font->_info._color = _font->_shadowColor;
	screen.text(_font, cost.c_str(), x + _font->_shadowOffset, y + _font->_shadowOffset);
	_font->_info._color = color;
	screen.text(_font, cost.c_str(), x, y);
	_font->_info._color = kLabelColor;
	screen.text(_font, _effect.c_str(), _area._left + 8, y - _font->_info._height - 5);
	screen.text(_font, _cost.c_str(), _area._left + 8, y);
	Control::paint();
}

// EquipListMenu_ctor (434B90)
EquipListMenu::EquipListMenu() : ListMenu(Area()) {
}

EquipListMenu::~EquipListMenu() {
}

// the getter of 4326D0 and Screen_show
void EquipListMenu::show() {
	if (!_instance)
		_instance = new EquipListMenu();

	_instance->populate();
}

// EquipListMenu_reset (434C10)
void EquipListMenu::populate() {
	_rowHeight = 76;
	_dirty = true;
}

// the code at 434C20
void EquipListMenu::release() {
	delete _instance;
	_instance = nullptr;
}

// EquipListMenu_onClick (434ED0)
void EquipListMenu::onSelect(int row) {
	editor().buy(row);
	close();
}

// EquipListMenu_layout (434C40)
void EquipListMenu::paint() {
	Screen &screen = ui()->screen();
	const int left = _area._left;
	const int right = _area._right;
	const int bottom = _area._bottom;

	ListMenu::paint();
	screen.rectangle(kRowFill, left, bottom, left + 12, bottom + 78);
	screen.rectangle(kRowFill, right - 11, bottom, right, bottom + 78);
	screen.rectangle(kRowFill, left, bottom + 69, right, bottom + 78);
	screen.rectangle(kRowFill, left, bottom + 2, right, bottom + 17);
	screen.line(kRowLine, left + 2, bottom, right - 2, bottom);
	screen.line(kRowLight, left + 2, bottom + 1, right - 2, bottom + 1);
	screen.line(0, left - 1, bottom, left - 1, bottom + 78);
	screen.line(0, right + 1, bottom, right + 1, bottom + 78);
	screen.line(0, left - 1, bottom + 78, right + 1, bottom + 78);
	screen.line(kEdge, left, bottom, left, bottom + 77);
	screen.line(kEdge, right, bottom, right, bottom + 77);
	_pointer->setOrigin(left + 33, bottom + 3);
	screen.putPicture(_pointer);
}

// EquipListMenu_addRow (434DB0)
void EquipListMenu::addRows(const Control *button) {
	EquipEditor &edit = editor();
	const int width = button->area()._right - button->area()._left + 25;
	const int height = _rowHeight * edit._count;

	move(button->area()._left - 12, button->area()._top - height - 17);
	resize(width, height);

	for (int i = 0; i < edit._count; i++)
		new EquipRowWidget(this, i);

	_pointer = ui()->resources().getImage(108 + (edit._found ? 1 : 0));
}

// EquipRowWidget_ctor (434F10)
EquipRowWidget::EquipRowWidget(ListMenu *menu, int row) : AutoLabel(menu, nullptr, menu) {
	_data = row;
	_font = ui()->resources().getFont(1);
	_picture = ui()->resources().getImage(104);
	_stripAll = ui()->resources().getImage(111);
}

// EquipRowWidget_draw (4350A0)
void EquipRowWidget::paint() {
	Screen &screen = ui()->screen();
	EquipEditor &edit = editor();
	Picture *picture = _stripAll;
	int height = _stripHeight;
	int frame = 0;

	if (!edit._found) {
		picture = _picture;
		height = _frameHeight;
		frame = edit._chain[_data];
	}

	picture->setOriginX((_area._right + _area._left - picture->width()) / 2);

	const int span = _area._bottom + _area._top - height;

	_stripTop = span / 2;
	screen.pushClipY(span / 2, span / 2 + height - 1);
	picture->setOriginY(_stripTop - frame * height);
	screen.putPicture(picture);
	screen.popClipY();
	Control::paint();
}

// EquipDialog_ctor (431670)
EquipDialog::EquipDialog() : Dialog(Area(0, 0, 912, 671), "dt_poa_equip", kHelp | kCenterFull | kFullScreen | kCancel) {
	_helpText = "hlp_poa_equip";
}

// EquipDialog_dtor (4317B0)
EquipDialog::~EquipDialog() {
	delete _list;
	delete _slider;
	delete _accounts;
	delete _places;
	delete _all;
	delete _summary;
	delete _picture;
	delete _head;
	delete _figures;
	delete _title;
	delete _text;
	delete _bevel;
	delete _illustration;
	editor().apply();
}

// the getter of 430210 and Screen_show
void EquipDialog::show() {
	if (!_instance)
		_instance = new EquipDialog();

	_instance->createButtons();
}

// the code at 4324B0
void EquipDialog::onClose() {
	_instance = nullptr;
	delete this;
}

// EquipDialog_layout (431980)
void EquipDialog::createButtons() {
	Dialog::createButtons();

	Resources &res = ui()->resources();
	const int left = _area._left;
	const int top = _area._top;

	_list = new StripedList(this, Area(left + 39, top + 126, left + 331, top + 528), nullptr);

	for (int i = 0; i < Equipment::kItems; i++) {
		if (info(i)._shop)
			new EquipItemRow(_list, i);
	}

	_list->setRowSize(40);
	_list->setKeys(true);
	_list->setWheel(true);
	_slider = new VSlider(this, Area(left + 330, top + 127, left, top + 529), nullptr);
	_slider->setRange(0, MAX(_list->childCount() - _list->visibleCount(), 0));
	_slider->setValue(_list->top());
	_accounts = new AccountsScreen(this, Area(left + 372, top + 37, 0, 0));
	_accounts->setMode(2);
	_accounts->setRow(2);
	_places = new ItemList(this, Area(left + 39, top + 552, left + 770, 605), nullptr);
	_places->setVertical(false);
	_places->setRowSize(73);
	_places->setStretch(false);

	for (int i = 0; i < 10; i++)
		new EquipSlotButton(_places);

	for (int i = 0; i < 10; i++)
		_places->child(i)->setData(9 - i);

	_all = new ImageButton(this, Area(left + 784, top + 552, left + 846, top + 603), "tt_poa_all", nullptr);
	_all->setPicture(110, 47);
	_summary = new EquipSummary(this, Area(left + 39, top + 37, 0, 0));
	_bevel = new BevelBox(this, Area(left + 371, top + 170, left + 873, top + 528));
	_picture = new PictureBox(this, Area(left + 385, top + 184, left + 575, top + 330));
	_picture->setBackground(true, 16769471);
	_head = new TextBox(this, Area(left + 591, top + 184, left + 859, top + 211), nullptr);
	_figures = new EquipBox(this, Area(left + 591, top + 212, left + 859, top + 329));
	_head->setBackground(true, kBackground);
	_head->setAlign(2);
	_head->setVCenter(true);
	_head->setTextColor(0);
	_head->setFont(res.getFont(1));
	_head->setText(res.getText("poa_info_head").c_str());
	_figures->setMultiline(true);
	_figures->setLineGap(9);
	_figures->setPadding(16, 16, 16, 16);
	_figures->setBackground(true, kBox);
	_figures->setTextColor(0);
	_figures->setFont(res.getFont(3));
	_figures->addLine(res.getText("poa_info_text1"));
	_figures->addLine(res.getText("poa_info_text2"));
	_figures->addLine(res.getText("poa_info_text3"));
	_title = new TextBox(this, Area(left + 385, top + 347, left + 859, top + 374), nullptr);
	_text = new TextBox(this, Area(left + 385, top + 375, left + 859, top + 513), nullptr);
	_title->setBackground(true, kBackground);
	_title->setAlign(2);
	_title->setVCenter(true);
	_title->setTextColor(0);
	_title->setFont(res.getFont(1));
	_text->setMultiline(true);
	_text->setPadding(8, 8, 2, 0);
	_text->setBackground(true, kBox);
	_text->setTextColor(0);
	_text->setFont(res.getFont(3));
	_illustration = new PictureBox(this, Area(left + 765, top + 557, 0, 0));
	_illustration->setPicture(107);
	_list->select(_selected);
}

// EquipDialog_loadPalette (432610)
void EquipDialog::showItem(int row) {
	_selected = row;
	_slider->setValue(_list->top());

	const Control *picked = _list->child(_list->selected());

	// crash guard: no row is selected
	if (!picked)
		return;

	const int item = picked->data();
	Common::String title, description;

	_figures->setData(item);
	_figures->setDirty(true);
	equipTexts(info(item), title, description);
	_title->setText(title.c_str());
	_text->setText(description.c_str());
	_picture->setPictureByName((Common::String("e_") + info(item)._name + ".ngb").c_str(), "equip.pal");

	for (int i = 0; i < 10; i++)
		static_cast<EquipSlotButton *>(_places->child(i))->onBuy(item);
}

// EquipDialog_onEvent (4324D0)
void EquipDialog::onCommand(Control *child, int code) {
	const Control *picked = nullptr;

	switch (child->index()) {
	case kIdList:
		showItem(code);
		break;

	case kIdSlider:
		_list->setTop(code);
		break;

	case kIdAccounts:
		editor().commit();
		ui()->app().redrawMain();
		break;

	case kIdPlaces:
		picked = _list->child(_list->selected());

		if (picked && editor().canBuy(picked->data(), child->child(code)->data())) {
			EquipListMenu::show();
			EquipListMenu::instance()->addRows(child->child(code));
		}

		break;

	case kIdAll:
		picked = _list->child(_list->selected());

		if (picked && editor().canBuy(picked->data(), -1)) {
			EquipListMenu::show();
			EquipListMenu::instance()->addRows(_all);
		}

		break;

	default:
		Dialog::onCommand(child, code);
		break;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
