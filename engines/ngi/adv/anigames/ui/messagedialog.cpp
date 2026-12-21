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
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/mapcontext.h"
#include "ngi/adv/anigames/ui/messagedialog.h"
#include "ngi/adv/anigames/ui/text.h"
#include "ngi/adv/anigames/ui/ui.h"

namespace NGI {

namespace AniGames {

namespace {

enum {
	kTitleBar = 14801569,
	kBody = 15657417,
	kTitleColor = 41730
};

MapContext &map() {
	return *ui()->map();
}

void replaceFirst(Common::String &text, const char *tag, const Common::String &value) {
	const char *found = strstr(text.c_str(), tag);

	if (!found)
		return;

	const uint pos = found - text.c_str();

	text = text.substr(0, pos) + value + text.substr(pos + strlen(tag));
}

}

MessageDialog *MessageDialog::_instance = nullptr;
MessageDialog2 *MessageDialog2::_instance = nullptr;

// Message_replaceTag (43EB40), Text_replacePlaceholders (415500)
Common::String replaceMessageTags(const Event &event, const Common::String &text) {
	Common::String result = text;
	Common::String deal;

	if (event._deal) {
		deal = ui()->resources().getText(Common::String("desc_") + map()._table->find(event._deal)->_name);

		if (!event._name.empty())
			deal += " (" + event._name + ")";
	}

	replaceFirst(result, "<count>", Common::String::format("%d", event._count));
	replaceFirst(result, "<deal>", deal);
	replaceFirst(result, "<goal>", Common::String::format("%d", event._goal));
	replaceFirst(result, "<members>", Common::String::format("%d", event._members));
	replaceFirst(result, "<mems>", formatGrouped(event._mems));
	replaceFirst(result, "<name>", event._name);
	replaceFirst(result, "<price>", formatGrouped(event._price));
	replaceFirst(result, "<prize>", formatGrouped(event._prize));

	return result;
}

// MessageDialog_ctor (43D680)
MessageDialog::MessageDialog(const Event &event) : Dialog(Area(408, 74, 897, 127), nullptr, kCancel), _event(event), _info(EventQueue::findInfo(event._id)) {
	Resources &res = ui()->resources();

	_header = res.getImage(52);
	_side = res.getImage(56);
	_portrait = res.getImage(58);
	_portrait->setOriginX(824);
	_font = res.getFont(0);

	if (_event._answer)
		_style |= kOk;

	if (_info && _info->_help) {
		_style |= kHelp;
		_helpText = _info->_help;
	}
}

// MessageDialog_dtor (43D8E0)
MessageDialog::~MessageDialog() {
	delete _box;
}

// the test of 43E0B0
bool MessageDialog::adviserActive(int adviser) {
	// auto-accepted: crash guard, the original reads the office behind its table
	if (adviser < 0 || adviser >= AdviserOffice::kAdvisers)
		return false;

	return map()._game->_office->adviser(adviser)->mode() != AdviserState::kIdle;
}

// the getter of 43E240 and Screen_show
void MessageDialog::show(const Event &event) {
	delete _instance;
	_instance = new MessageDialog(event);
	_instance->createButtons();
}

// the code at 43DA90
void MessageDialog::onClose() {
	_instance = nullptr;
	delete this;
}

// MessageDialog_answerYes (43DE00)
void MessageDialog::onAccepted() {
	if (_event._answer)
		*_event._answer = 1;
}

// MessageDialog_answerNo (43DE20)
void MessageDialog::onCanceled() {
	if (_event._answer)
		*_event._answer = 0;
}

// MessageDialog_layout (43D950)
void MessageDialog::createButtons() {
	Dialog::createButtons();

	_box = new TextBox(this, Area(_area._left + 12, _area._top + 41, _area._right - 8, _area._bottom - 47), nullptr);
	_box->setMultiline(true);
	_box->setVCenter(true);
	_box->setAlign(2);
	_box->setTextColor(0);
	_box->setFont(ui()->resources().getFont(3));
	setText();
	ui()->playSound(19, true);
}

// MessageDialog_setText (43DC30)
void MessageDialog::setText() {
	Resources &res = ui()->resources();
	const Adviser *adviser = map()._game->_office->adviser(_event._param);

	Dialog::setText(res.getText(Common::String("desc_") + adviser->name()).c_str());
	_frame = adviser->slot();

	if (_info && _info->_sound) {
		_box->setText(replaceMessageTags(_event, res.getText(_info->_sound)).c_str());
		res.eraseText(_info->_sound);
	}

	_area._bottom = MAX(_box->textHeight(), 10) + 162;
	layoutButtons(10, 10);
}

// MessageDialog_draw (43DAB0)
void MessageDialog::paint() {
	Screen &screen = ui()->screen();

	screen.line(0, 437, 74, 868, 74);
	screen.line(0, 408, _area._bottom, 897, _area._bottom);
	screen.line(0, 408, 103, 408, _area._bottom - 1);
	screen.line(0, 897, 103, 897, _area._bottom - 1);
	screen.line(0, 437, 102, 868, 102);
	screen.rectangle(kTitleBar, 437, 75, 868, 101);
	screen.rectangle(kBody, 409, 103, 896, _area._bottom - 1);
	_header->setOrigin(408, 74);
	screen.putPicture(_header);
	_side->setOrigin(806, 13);
	screen.putPicture(_side);
	screen.pushClipY(_portraitTop, _portraitHeight + _portraitTop - 1);
	_portrait->setOriginY(_portraitTop - _frame * _portraitHeight);
	screen.putPicture(_portrait);
	screen.popClipY();
	_font->_info._color = kTitleColor;
	screen.text(_font, _text.c_str(), 426, (177 - _font->_info._height) / 2 + 1);
	Control::paint();
}

// MessageDialog2_ctor (43E3E0)
MessageDialog2::MessageDialog2(const Event &event) : Dialog(Area(658, 74, 897, 274), nullptr, 0) {
	Resources &res = ui()->resources();
	const EventInfo *info = EventQueue::findInfo(event._id);

	_pictures[0] = res.loadPictureByName("pan01.ngb", "panda.pal");
	_pictures[1] = res.loadPictureByName("pan02.ngb", "panda.pal");
	_sound = info ? info->_param : 0;
	_font = res.getFont(1);
}

// MessageDialog2_dtor (43E650)
MessageDialog2::~MessageDialog2() {
	delete _pictures[0];
	delete _pictures[1];
}

// the getter of 43E2C0 and Screen_show
void MessageDialog2::show(const Event &event) {
	delete _instance;
	_instance = new MessageDialog2(event);
	_instance->createButtons();
}

// MessageDialog2_open (43E6E0)
void MessageDialog2::createButtons() {
	Dialog::createButtons();
	ui()->playSound(_sound, true);
	_dirty = true;
}

// MessageDialog2_close (43E710)
void MessageDialog2::onClose() {
	if (ui()->soundPlaying(_sound))
		ui()->stopSound(_sound);

	_instance = nullptr;
	delete this;
}

// MessageDialog2_play (43E7D0)
void MessageDialog2::tick() {
	HiResTimer &timer = ui()->app().timer();

	if (timer.secondsSince(_stamp) < 0.3f) {
		Dialog::tick();
		return;
	}

	if (!ui()->soundPlaying(_sound)) {
		close();
		return;
	}

	_frame++;

	if (_frame > 1)
		_frame = 0;

	_dirty = true;
	_stamp = timer.ticks();
	Dialog::tick();
}

// MessageDialog2_hasSound (43E750)
void MessageDialog2::paint() {
	Picture *picture = _pictures[_frame];

	picture->setOrigin((1555 - picture->width()) / 2, (348 - picture->height()) / 2);
	ui()->screen().putPicture(picture);
	Control::paint();
}

// MessageDialog2_setSound (43E7C0)
bool MessageDialog2::onLeftDown(const MouseEvent &event) {
	close();

	return true;
}

bool MessageDialog2::onRightDown(const MouseEvent &event) {
	close();

	return true;
}

} // End of namespace AniGames

} // End of namespace NGI
