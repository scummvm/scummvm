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

#include "ngi/adv/anigames/model/fpu.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/ui/dialogs.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

TextBox *makeBox(Control *parent, int x0, int y0, int x1, int y1, const char *textKey, FontData *font) {
	TextBox *box = new TextBox(parent, Area(x0, y0, x1, y1), textKey);

	box->setTextColor(0);

	if (font)
		box->setFont(font);

	return box;
}

// the numbers of the bars of a dialog: 0 to 100 and the text of it
Common::String percentText(double value) {
	return Common::String::format("%d", MIN<int>(roundToInt(value * 100.0 + 0.5), 100));
}

}

GreetDialog *GreetDialog::_instance = nullptr;
PauseDialog *PauseDialog::_instance = nullptr;
OptionsDialog *OptionsDialog::_instance = nullptr;
TerraDialog *TerraDialog::_instance = nullptr;
VillageDialog *VillageDialog::_instance = nullptr;

// GreetDialog_ctor (4230D0)
GreetDialog::GreetDialog() : Dialog(Area(0, 0, 700, 560), "dt_greet", kCancel | kCenterFull | kFullScreen) {
}

GreetDialog::~GreetDialog() {
	delete _text;
}

// the code at 412B40
void GreetDialog::show() {
	delete _instance;
	_instance = new GreetDialog();
	_instance->createButtons();
}

// GreetDialog_onShow (4231B0)
void GreetDialog::createButtons() {
	Dialog::createButtons();
	_text = new TextBox(this, Area(_area._left + 30, _area._top + 30, _area._right - 30, _area._bottom - 30), nullptr);
	_text->setMultiline(true);
	_text->setTextColor(0);
	_text->setFont(ui()->resources().getFont(3));
	_text->setText(ui()->resources().getText("greet_letter").c_str());
	ui()->resources().eraseText("greet_letter");
}

// GreetDialog_onClose (423380)
void GreetDialog::onClose() {
	_instance = nullptr;
	delete this;
	ui()->app().state().set(StateMachine::kSystemMenu, 0);
}

// PauseDialog_ctor (424400)
PauseDialog::PauseDialog() : Dialog(Area(0, 0, 400, 150), "dt_pause", kCancel | kCenterFull | kFullScreen) {
}

PauseDialog::~PauseDialog() {
	delete _text;
}

// PauseScreen_get (41D410)
void PauseDialog::show() {
	if (!_instance)
		_instance = new PauseDialog();

	_instance->createButtons();
}

// PauseDialog_onShow (4244E0)
void PauseDialog::createButtons() {
	Dialog::createButtons();
	_text = new TextBox(this, Area(_area._left, _area._top + 40, _area._right, _area._bottom - 40), nullptr);
	_text->setMultiline(true);
	_text->setLineGap(12);
	_text->setVCenter(true);
	_text->setAlign(2);
	_text->setTextColor(0);
	_text->setFont(ui()->resources().getFont(1));
	_text->setText(ui()->resources().getText("txt_pause").c_str());
}

// PauseDialog_release (424680)
void PauseDialog::onClose() {
	_instance = nullptr;
	delete this;
}

// OptionsDialog_ctor (423D70)
OptionsDialog::OptionsDialog() : Dialog(Area(0, 0, 400, 330), "dt_options", kCancel | kCenterFull | kFullScreen) {
}

OptionsDialog::~OptionsDialog() {
	delete _volumeText;
	delete _volume;
	delete _safeCursor;
	delete _smoothNav;
	delete _smoothLayers;
	delete _messages;
}

// OptionsScreen_get (41E140)
void OptionsDialog::show() {
	if (!_instance)
		_instance = new OptionsDialog();

	_instance->createButtons();
}

// OptionsDialog_onShow (423EC0)
void OptionsDialog::createButtons() {
	Dialog::createButtons();

	const int left = _area._left;
	const int top = _area._top;

	_volumeText = new TextBox(this, Area(left + 40, top + 55, 0, 0), "txt_vol");
	_volume = new HSlider(this, Area(left + 40, top + 60, left + 366, 0), nullptr);
	_safeCursor = new CheckBox(this, Area(left + 40, top + 150, 0, 0), nullptr, "txt_cur");
	_smoothNav = new CheckBox(this, Area(left + 40, top + 180, 0, 0), nullptr, "txt_nav");
	_smoothLayers = new CheckBox(this, Area(left + 40, top + 210, 0, 0), nullptr, "txt_lay");
	_messages = new CheckBox(this, Area(left + 40, top + 240, 0, 0), "tt_msg", "txt_msg");

	MapContext &map = *ui()->map();

	_volumeText->setShadow(true, 39882);
	_volume->setValue(ui()->app().host()->volume());
	_safeCursor->setState(map._game->_safeCursor);
	_smoothNav->setState(map._view->smoothNav());
	_smoothLayers->setState(map._view->smoothLayers());
	_messages->setState(map._game->_messages);

	// dword_482CDC: the slider is hidden when the sound is off
	if (!ui()->app().host()->volumeAvailable())
		_volume->disable();
}

// OptionsDialog_onClose (424230): IniFile_writeInt of [AppName] keys
void OptionsDialog::onClose() {
	AppHost *host = ui()->app().host();

	host->writeSetting("wave_vol", _volume->value());
	host->writeSetting("safe_cur", _safeCursor->on());
	host->writeSetting("smooth_nav", _smoothNav->on());
	host->writeSetting("smooth_lay", _smoothLayers->on());
	host->writeSetting("messages", _messages->on());
	_instance = nullptr;
	delete this;
}

// OptionsDialog_onCommand (424320)
void OptionsDialog::onCommand(Control *child, int code) {
	MapContext &map = *ui()->map();

	switch (child->index()) {
	case 2:
		ui()->app().host()->setVolume(_volume->value());
		ui()->playSound(0, false);
		break;

	case 3:
		map._game->_safeCursor = _safeCursor->on();
		break;

	case 4:
		map._view->setSmoothNav(_smoothNav->on());
		break;

	case 5:
		map._view->setSmoothLayers(_smoothLayers->on());
		break;

	case 6:
		map._game->setMessages(_messages->on());
		break;

	default:
		Dialog::onCommand(child, code);
		break;
	}
}

// TerraDialog_ctor (4246C0)
TerraDialog::TerraDialog() : Dialog(Area(0, 0, 550, 400), "dt_terra", kCancel | kCenter | kHelp) {
	_helpText = "hlp_terra_info";

	for (int i = 0; i < kAnimals; i++) {
		_animalLabels[i] = nullptr;
		_animalToggles[i] = nullptr;
		_animalValues[i] = nullptr;
	}

	for (int i = 0; i < kFactors; i++) {
		_factorLabels[i] = nullptr;
		_factorBars[i] = nullptr;
	}
}

TerraDialog::~TerraDialog() {
	delete _areaText;
	delete _quantity;
	delete _levels;

	for (int i = 0; i < kAnimals; i++) {
		delete _animalLabels[i];
		delete _animalToggles[i];
		delete _animalValues[i];
	}

	for (int i = 0; i < kFactors; i++) {
		delete _factorLabels[i];
		delete _factorBars[i];
	}
}

// ObjectScreen482E54_get (41C1C0)
void TerraDialog::show() {
	if (!_instance)
		_instance = new TerraDialog();

	_instance->createButtons();
}

// TerraDialog_onShow (424910)
void TerraDialog::createButtons() {
	Dialog::createButtons();

	FontData *font = ui()->resources().getFont(1);
	const int left = _area._left;
	const int top = _area._top;

	_areaText = makeBox(this, left + 30, top + 30, 0, 30, nullptr, font);
	_quantity = makeBox(this, left + 30, top + 60, 0, 60, "txt_ter_qty", font);
	addAnimalRow(0, left + 45, top + 90, 15, 90, "desc_anm_leo", 59);
	addAnimalRow(1, left + 45, top + 139, 15, 139, "desc_anm_mus", 60);
	addAnimalRow(2, left + 45, top + 188, 15, 188, "desc_anm_roe", 61);
	addAnimalRow(3, left + 45, top + 237, 15, 237, "desc_anm_der", 62);
	_levels = makeBox(this, left + 245, top + 60, 215, 60, "txt_ter_lev", font);

	static const char *const kFactorKeys[kFactors] = { "txt_ter_fod", "txt_ter_prd", "txt_ter_poa", "txt_ter_apo", "txt_ter_fir" };

	for (int i = 0; i < kFactors; i++)
		addFactorRow(i, left + 260, top + 90 + 49 * i, 230, 90 + 49 * i, kFactorKeys[i]);

	refresh();
}

// TerraDialog_addAnimalRow (4252A0)
void TerraDialog::addAnimalRow(int index, int x0, int y0, int x1, int y1, const char *textKey, int picture) {
	FontData *font = ui()->resources().getFont(1);

	_animalLabels[index] = makeBox(this, x0, y0, x1, y1, textKey, font);

	const int step = font->_info._height + 4;

	y0 += step;
	y1 += step;
	_animalToggles[index] = new ToggleButton(this, Area(x0, y0, x1, y1), nullptr, nullptr);
	_animalToggles[index]->setPicture(picture, 21);
	_animalToggles[index]->setState(true);
	x0 += 25;
	_animalValues[index] = new TextBox(this, Area(x0, y0, x0 + 64, y0 + 21), nullptr);
	_animalValues[index]->setFont(font);
	_animalValues[index]->setVCenter(true);
	_animalValues[index]->setAlign(2);
	_animalValues[index]->setBackground(true, 15710079);
	_animalValues[index]->setTextColor(16904);
}

// TerraDialog_addFactorRow (4254B0)
void TerraDialog::addFactorRow(int index, int x0, int y0, int x1, int y1, const char *textKey) {
	FontData *font = ui()->resources().getFont(1);

	_factorLabels[index] = makeBox(this, x0, y0, x1, y1, textKey, font);
	y0 += font->_info._height + 4;
	_factorBars[index] = new ProgressBar(this, Area(x0, y0, x0 + 130, y0 + 21), nullptr);
	_factorBars[index]->setColors(15710079, 14801569, 0);
}

// TerraDialog_refresh (424CE0)
void TerraDialog::refresh() {
	MapContext &map = *ui()->map();
	Resources &res = ui()->resources();
	GridStats stats;

	map._grid->statistics(stats, map._objects->find(MapObject::kFireTeam, MapObject::kRunning, 0) != nullptr, map._leo->base());

	const Common::String none = res.getText("txt_ter_non");

	_areaText->setText(Common::String::format(res.getText("txt_ter_area").c_str(), roundToInt((double)stats._area + 0.5)).c_str());

	const float counts[kAnimals] = { stats._leopards, stats._musk, stats._roe, stats._deer };
	const bool has[kAnimals] = { stats._hasLeopards, stats._hasMusk, stats._hasRoe, stats._hasDeer };

	for (int i = 0; i < kAnimals; i++)
		_animalValues[i]->setText(has[i] ? Common::String::format("%.2f", (double)counts[i]).c_str() : none.c_str());

	const float factors[kFactors] = { stats._food, stats._predators, stats._poaching, stats._protection, stats._fire };
	const bool prey = stats._hasMusk || stats._hasRoe || stats._hasDeer;

	for (int i = 0; i < kFactors; i++) {
		Common::String text = percentText(factors[i]);

		if (i == 0 && !prey)
			text = none;
		else if (i == 1 && !(stats._hasLeopards && prey))
			text = none;

		_factorBars[i]->setText(text.c_str());
		_factorBars[i]->setRange(0.0f, 1.0f);
		_factorBars[i]->setValue(factors[i]);
	}
}

// TerraDialog_release (424CC0)
void TerraDialog::onClose() {
	_instance = nullptr;
	delete this;
}

// VillageDialog_ctor (425680)
VillageDialog::VillageDialog() : Dialog(Area(0, 0, 350, 260), "dt_village", kCancel | kCenter | kHelp) {
	_helpText = "hlp_vil_info";
}

VillageDialog::~VillageDialog() {
	delete _houses;
	delete _educationLabel;
	delete _education;
	delete _employmentLabel;
	delete _employment;
}

// ObjectScreen482E50_get (41C270), VillageDialog_showFor (425EA0)
void VillageDialog::show(MapObject *village) {
	if (!_instance)
		_instance = new VillageDialog();

	_instance->_village = village;
	_instance->createButtons();
}

// VillageDialog_onShow (425890)
void VillageDialog::createButtons() {
	Dialog::createButtons();

	Resources &res = ui()->resources();
	FontData *font = res.getFont(1);
	const int x0 = _area._left + 30;
	const int step = font->_info._height + 4;
	int y0 = _area._top + 30;

	_houses = makeBox(this, x0, y0, 0, 0, nullptr, font);
	_houses->setText(Common::String::format(res.getText("txt_hom_qty").c_str(), _village->_name.c_str(), _village->_houses).c_str());

	y0 += 50;
	_educationLabel = makeBox(this, x0, y0, 0, 50, "txt_lev_edu", font);
	_education = new ProgressBar(this, Area(x0, y0 + step, x0 + 200, y0 + step + 21), nullptr);
	_education->setColors(15710079, 14801569, 0);
	_education->setRange(0.0f, 1.0f);

	y0 += 50;
	_employmentLabel = makeBox(this, x0, y0, 0, 100, "txt_lev_emp", font);
	_employment = new ProgressBar(this, Area(x0, y0 + step, x0 + 200, y0 + step + 21), nullptr);
	_employment->setColors(15710079, 14801569, 0);
	_employment->setRange(0.0f, 1.0f);

	const uint32 flags = _village->_flags;
	int count = (flags & 0x100000) != 0;

	count += (flags & 0x200000) != 0;
	count += (flags & 0x400000) != 0;
	count += (flags & 0x800000) != 0;
	count += (flags & 0x1000000) != 0;

	const double education = (double)count * 0.2;

	_education->setText(percentText(education).c_str());
	_education->setValue((float)education);

	count = (flags & 0x2000000) != 0;
	count += (flags & 0x4000000) != 0;
	count += (flags & 0x8000000) != 0;

	if (flags & 0x20000)
		count = 3;

	const double employment = (double)count * 0.33333334;

	_employment->setText(percentText(employment).c_str());
	_employment->setValue((float)employment);
}

// VillageDialog_release (425E80)
void VillageDialog::onClose() {
	_instance = nullptr;
	delete this;
}

} // End of namespace AniGames

} // End of namespace NGI
