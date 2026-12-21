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


#ifndef NGI_ANIGAMES_UI_USERFORM_H
#define NGI_ANIGAMES_UI_USERFORM_H

#include "common/hashmap.h"
#include "common/str.h"

#include "ngi/adv/anigames/ui/box.h"
#include "ngi/adv/anigames/ui/button.h"
#include "ngi/adv/anigames/ui/dialog.h"
#include "ngi/adv/anigames/ui/textinput.h"

namespace NGI {

namespace AniGames {

// What the player wrote in the form of the report (UserFormData 483EC0, ctor 4511E0)
class UserFormData {
public:
	enum {
		kFields = 12
	};

	// the keys of the fields in the order of the form (the table at 471928)
	static const char *key(int field);

	// UserFormData_access (451250): the object is made when it is first used
	static UserFormData &instance();

	// UserFormData_clear (4523A0): the twelve keys with an empty value
	void clear();
	// UserFormData_set (452C80), _get (452BD0), _has (452B10): a value that is not empty is there
	void set(const char *key, const Common::String &value) { _values[key] = value; }
	Common::String get(const char *key) const;
	bool has(const char *key) const { return !get(key).empty(); }

private:
	Common::HashMap<Common::String, Common::String> _values;
};

// The form of the data of the player for the report (UserFormDialog_ctor 453A50, singleton 483DB8)
class UserFormDialog : public Dialog {
public:
	UserFormDialog();
	~UserFormDialog() override;

	// the getter at 4511E0 and Screen_show
	static void show();
	static UserFormDialog *instance() { return _instance; }

	// UserFormDialog_createButtons (453CC0), _closeInstance (453DD0), _onCommand (453DF0)
	void createButtons() override;
	void onClose() override;
	void onCommand(Control *child, int code) override;
	// Report_send (454070)
	void onOk() override;

	TextInput *input(int field) const { return _inputs[field]; }
	CheckBox *male() const { return _male; }
	CheckBox *female() const { return _female; }

private:
	// UserFormDialog_createField (454220): the label and the input of a field at the height top
	void createField(int field, int top);
	// UserFormDialog_commitField (453EF0): the text goes to the data, Enter to the next field
	void commitField(int field, bool enter);

	TextBox *_labels[UserFormData::kFields];
	TextInput *_inputs[UserFormData::kFields];
	CheckBox *_male = nullptr;
	CheckBox *_female = nullptr;

	static UserFormDialog *_instance;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
