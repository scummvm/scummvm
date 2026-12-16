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

#include "common/config-manager.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// CPassage_ctor (45BA30)
CPassage::CPassage() : _idSrcScene(0), _idSrcHint(0), _idDestScene(0), _idDestHint(0) {
}

// CPassage_vf5 (45BA80)
int CPassage::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	if (save) {
		warning("CPassage::serialize: the save direction is the project writer, not part of the game");

		return 0;
	}

	_idSrcScene = node->getAttrAsInt("nIdSrcScene");
	_idSrcHint = node->getAttrAsInt("nIdSrcHint");
	_idDestScene = node->getAttrAsInt("nIdDestScene");
	_idDestHint = node->getAttrAsInt("nIdDestHint");

	return _idDestHint;
}

// CKeyToMessage_ctor (45C420)
CKeyToMessage::CKeyToMessage() : _key(0), _idMessage(0) {
}

// CKeyToMessage_copyCtor (45C4A0), CKeyToMessage_copyCtor_2 (45C510)
CKeyToMessage::CKeyToMessage(const CKeyToMessage &src) : CSerializable(), _key(src._key), _idMessage(src._idMessage), _name(src._name) {
}

// CKeyToMessage_vf5 (45C5E0)
int CKeyToMessage::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	if (save) {
		warning("CKeyToMessage::serialize: the save direction is the project writer, not part of the game");

		return 0;
	}

	const char *name = node->getAttrAsString("sName");

	_name = name ? name : "";
	_key = node->getAttrAsInt("nKey");
	_idMessage = node->getAttrAsInt("nIdMessage");

	return _idMessage;
}

// CInputController_ctor (45C720)
CInputController::CInputController() {
}

// CInputController_dtor (45C770)
CInputController::~CInputController() {
	clear();
}

// CInputController_vf5 (45C970)
int CInputController::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	if (!flag || save)
		return 0;

	// GameVar_findSubVarByAttrString (415C90)
	GameVar *array = node->getChildByAttrString("sName", "aKeyTable");

	if (!array)
		return 0;

	// the nodes of the table are created by their class name (KEYTOMESSAGE)
	for (GameVar *child = array->_subVars; child; child = child->_nextVarObj) {
		CSerializable *key = Serializable_createByName(child->_varName.c_str());

		if (!key)
			continue;

		key->serialize(child, 0, flag);
		_keys.push_back(static_cast<CKeyToMessage *>(key));
	}

	return 1;
}

// CInputController_onKey (45C7E0)
void CInputController::onKey(int msg, int key, int a4) {
	int index = findByKey(key);
	Command *cmd = nullptr;

	if (index < 0) {
		// a key without binding is a key down message without id
		if (msg != 256)
			return;

		cmd = new Command(0, 17, 36, 0, 0, 0, 1, 0, 0, 0);

		cmd->_auxParam = key;
		cmd->_param = 0;
	} else if (msg == 256) {
		cmd = new Command(0, 17, 36, 0, 0, 0, 1, 0, 0, 0);

		cmd->_auxParam = key;
		cmd->_param = _keys[index]->_idMessage;
	} else if (msg == 257) {
		cmd = new Command(0, 17, 37, 0, 0, 0, 1, 0, 0, 0);

		cmd->_param = _keys[index]->_idMessage;
	} else {
		return;
	}

	cmd->_excFlags |= 2;
	cmd->sendMessage();

	// 200605 (465F40, 4660D0): the keys that are held are kept
	if (index >= 0 && g_ngi->_gameVersion >= 200605) {
		if (msg == 256)
			addPressed(index);
		else
			removePressed(index);
	}
}

// CInputController_addPressed (465F40)
void CInputController::addPressed(int index) {
	for (uint i = 0; i < _pressed.size(); i++) {
		if (_pressed[i] == index)
			return;
	}

	_pressed.push_back(index);
}

// CInputController_removePressed (4660D0)
void CInputController::removePressed(int index) {
	for (uint i = 0; i < _pressed.size(); i++) {
		if (_pressed[i] == index) {
			_pressed.remove_at(i);

			return;
		}
	}
}

// CInputController_isPressed (466120): the key code of a held key, or its message id
bool CInputController::isPressed(int value, int byMessage) const {
	for (uint i = 0; i < _pressed.size(); i++) {
		// guard: the original reads the key of the index without a test
		if (_pressed[i] < 0 || _pressed[i] >= (int)_keys.size())
			continue;

		const CKeyToMessage *key = _keys[_pressed[i]];

		if (byMessage ? key->_idMessage == value : key->_key == value)
			return true;
	}

	return false;
}

// CInputController_clear (45CF50)
void CInputController::clear() {
	for (uint i = 0; i < _keys.size(); i++)
		delete _keys[i];

	_keys.clear();
}

// CInputController_copyFrom (45CFA0)
void CInputController::copyFrom(const CInputController &src) {
	for (uint i = 0; i < src._keys.size(); i++) {
		if (i >= _keys.size()) {
			_keys.push_back(new CKeyToMessage(*src._keys[i]));
		} else {
			delete _keys[i];
			_keys[i] = new CKeyToMessage(*src._keys[i]);
		}
	}
}

// CInputController_setUpperBound (45D1E0)
void CInputController::setUpperBound(int index) {
	for (uint i = 0; i < _keys.size(); i++) {
		if ((int)i > index) {
			delete _keys[i];
			_keys[i] = nullptr;
		}
	}

	_keys.resize(index + 1);
}

// CInputController_registryIO (45CBF0), read: keyNNNN is the key of the message id NNNN
void CInputController::loadSettings() {
	for (uint i = 0; i < _keys.size() && i < 12; i++) {
		const Common::String name = Common::String::format("key%04d", _keys[i]->_idMessage);

		if (!ConfMan.hasKey(name))
			continue;

		CKeyToMessage *key = new CKeyToMessage();

		key->_key = ConfMan.getInt(name);
		key->_idMessage = _keys[i]->_idMessage;

		delete _keys[i];
		_keys[i] = key;
	}
}

// CInputController_registryIO (45CBF0), write
void CInputController::saveSettings() const {
	for (uint i = 0; i < _keys.size(); i++)
		ConfMan.setInt(Common::String::format("key%04d", _keys[i]->_idMessage), _keys[i]->_key);
}

// the names of the keys that GetKeyNameTextA would give (English layout)
static const char *virtualKeyName(int key) {
	switch (key) {
	case 8:
		return "BACKSPACE";
	case 9:
		return "TAB";
	case 13:
		return "ENTER";
	case 16:
		return "SHIFT";
	case 17:
		return "CTRL";
	case 18:
		return "ALT";
	case 19:
		return "PAUSE";
	case 20:
		return "CAPS LOCK";
	case 27:
		return "ESC";
	case 32:
		return "SPACE";
	case 106:
		return "NUM *";
	case 107:
		return "NUM +";
	case 109:
		return "NUM -";
	case 110:
		return "NUM DEL";
	case 111:
		return "NUM /";
	case 144:
		return "NUM LOCK";
	case 145:
		return "SCROLL LOCK";
	default:
		return nullptr;
	}
}

// CInputController_getKeyName (45D340)
Common::String CInputController::getKeyName(int index) const {
	Common::String name;

	if (index < 0 || index >= (int)_keys.size())
		return name;

	const int key = _keys[index]->_key;

	switch (key) {
	case 33:
		return "PAGEUP";
	case 34:
		return "PAGEDN";
	case 35:
		return "END";
	case 36:
		return "HOME";
	case 37:
		return "LEFT";
	case 38:
		return "UP";
	case 39:
		return "RIGHT";
	case 40:
		return "DOWN";
	case 45:
		return "INSERT";
	case 46:
		return "DELETE";
	default:
		break;
	}

	// MapVirtualKeyA and GetKeyNameTextA
	if (virtualKeyName(key)) {
		name = virtualKeyName(key);
	} else if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'Z')) {
		name = Common::String(1, (char)key);
	} else if (key >= 96 && key <= 105) {
		name = Common::String::format("NUM %d", key - 96);
	} else if (key >= 112 && key <= 135) {
		name = Common::String::format("F%d", key - 111);
	}

	return name;
}

// CInputController_findByMessage (45D4C0)
int CInputController::findByMessage(int idMessage) const {
	for (uint i = 0; i < _keys.size(); i++) {
		if (_keys[i]->_idMessage == idMessage)
			return i;
	}

	return -1;
}

// CInputController_findByKey (45D4F0)
int CInputController::findByKey(int key) const {
	for (uint i = 0; i < _keys.size(); i++) {
		if (_keys[i]->_key == key)
			return i;
	}

	return -1;
}

} // End of namespace Lostpilots

} // End of namespace NGI
