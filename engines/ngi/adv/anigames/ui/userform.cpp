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


#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/report.h"
#include "ngi/adv/anigames/ui/ui.h"
#include "ngi/adv/anigames/ui/userform.h"

namespace NGI {

namespace AniGames {

namespace {

// the table at 471928: a line of the form for every key of the report
struct FieldRow {
	const char *_key;
	int _maxLength;
	bool _numeric;
	bool _sex;
	// the field that Enter goes to
	int _next;
	// the field takes one half of the line, the right one or the left one
	bool _half;
	bool _right;
	// the next field is on a line of its own
	bool _newLine;
};

const FieldRow kFieldRows[UserFormData::kFields] = {
	{ "name1", 40, false, false, 1, false, false, true },
	{ "name2", 40, false, false, 2, false, false, true },
	{ "name3", 40, false, false, 4, false, false, true },
	{ "sex", 0, false, true, -1, false, false, false },
	{ "birthyear", 4, true, false, 5, true, true, true },
	{ "country", 20, false, false, 6, true, false, false },
	{ "index", 20, true, false, 7, true, true, true },
	{ "region", 40, false, false, 8, false, false, true },
	{ "city", 40, false, false, 9, false, false, true },
	{ "address", 40, false, false, 10, false, false, true },
	{ "phone", 30, false, false, 11, true, false, false },
	{ "email", 30, false, false, -1, true, true, false }
};

enum {
	kMale = 10,
	kFemale = 11
};

Resources &resources() {
	return ui()->resources();
}

// String_trim (45AC50): the blanks at both ends
Common::String trimBlanks(const Common::String &text) {
	uint first = 0;
	uint last = text.size();

	while (first < last && text[first] == ' ')
		first++;

	while (last > first && text[last - 1] == ' ')
		last--;

	return text.substr(first, last - first);
}

}

const char *UserFormData::key(int field) {
	return kFieldRows[field]._key;
}

// UserFormData_access (451250), UserFormData_create (4511E0)
UserFormData &UserFormData::instance() {
	static UserFormData data;

	return data;
}

// UserFormData_clear (4523A0)
void UserFormData::clear() {
	for (int i = 0; i < kFields; i++)
		_values[kFieldRows[i]._key] = Common::String();
}

Common::String UserFormData::get(const char *key) const {
	return _values.getValOrDefault(key, Common::String());
}

UserFormDialog *UserFormDialog::_instance = nullptr;

// UserFormDialog_ctor (453A50)
UserFormDialog::UserFormDialog() : Dialog(Area(0, 0, 560, 600), "dt_userform", kOk | kCancel | kCenterFull | kHelp) {
	_helpText = "hlp_userform";

	for (int i = 0; i < UserFormData::kFields; i++) {
		_labels[i] = nullptr;
		_inputs[i] = nullptr;
	}

	UserFormData::instance().clear();
}

UserFormDialog::~UserFormDialog() {
	for (int i = 0; i < UserFormData::kFields; i++) {
		delete _labels[i];
		delete _inputs[i];
	}

	delete _male;
	delete _female;
}

// the getter at 4511E0 and Screen_show
void UserFormDialog::show() {
	if (!_instance)
		_instance = new UserFormDialog();

	_instance->createButtons();
}

// UserFormDialog_createButtons (453CC0)
void UserFormDialog::createButtons() {
	Dialog::createButtons();

	_ok->setPicture(134, 26);
	_ok->setTooltipText(resources().getText("tt_fin_save"));

	int top = _area._top + 30;

	for (int i = 0; i < UserFormData::kFields; i++) {
		createField(i, top);

		if (kFieldRows[i]._newLine)
			top += 56;
	}
}

// UserFormDialog_createField (454220)
void UserFormDialog::createField(int field, int top) {
	const FieldRow &row = kFieldRows[field];
	int left = _area._left + 30;
	int right = _area._right - 30;

	if (row._half) {
		const int middle = (left + right) / 2;

		if (row._right)
			left = middle + 15;
		else
			right = middle - 15;
	}

	_labels[field] = new TextBox(this, Area(left, top, 0, 0), (Common::String("txt_uf_") + row._key).c_str());
	_labels[field]->setFont(resources().getFont(1));
	_labels[field]->setTextColor(0);

	if (row._sex) {
		_male = new CheckBox(this, Area(left, top + 13, 0, 0), nullptr, "txt_uf_sex_m");
		_female = new CheckBox(this, Area(left + 60, top + 13, 0, 0), nullptr, "txt_uf_sex_f");
		_female->setState(false);
		UserFormData::instance().set("sex", "1");

		if (!_male->on() && !_female->on())
			_male->setState(true);
	} else {
		_inputs[field] = new TextInput(this, Area(left, top + 13, right, 0), nullptr, nullptr);
		_inputs[field]->setAlign(0);
		_inputs[field]->setMaxLength(row._maxLength);
		_inputs[field]->setData(field);
		_inputs[field]->setNumeric(row._numeric);
	}
}

// UserFormDialog_closeInstance (453DD0)
void UserFormDialog::onClose() {
	_instance = nullptr;
	delete this;
}

// UserFormDialog_onCommand (453DF0)
void UserFormDialog::onCommand(Control *child, int code) {
	switch (child->index()) {
	case 4:
	case 6:
	case 8:
	case 13:
	case 15:
	case 17:
	case 19:
	case 21:
	case 23:
	case 25:
	case 27:
		commitField(child->data(), code != 0);
		break;

	case kMale:
	case kFemale: {
		const bool male = child->index() == kMale;

		(male ? _female : _male)->setState(false);
		UserFormData::instance().set("sex", male ? "1" : "0");

		if (!_male->on() && !_female->on())
			(male ? _male : _female)->setState(true);

		break;
	}

	default:
		Dialog::onCommand(child, code);
		break;
	}
}

// UserFormDialog_commitField (453EF0)
void UserFormDialog::commitField(int field, bool enter) {
	UserFormData::instance().set(kFieldRows[field]._key, trimBlanks(_inputs[field]->text()));

	if (enter && kFieldRows[field]._next != -1)
		_inputs[kFieldRows[field]._next]->beginEdit();
}

// Report_send (454070)
void UserFormDialog::onOk() {
	Report::send();
}

} // End of namespace AniGames

} // End of namespace NGI
