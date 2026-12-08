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

#include "mm/mm1/views_enh/bestiary.h"
#include "mm/mm1/data/text.h"
#include "mm/mm1/globals.h"
#include "mm/mm1/metaengine.h"

namespace MM {
namespace MM1 {
namespace ViewsEnh {

constexpr int BESTIARY_PAGE_SIZE = 12;
constexpr int BESTIARY_COLUMN_WIDTH = 94;

static const char *UNKNOWN_MONSTER = "????????????";

Bestiary::Bestiary() : ScrollView("Bestiary") {
	setBounds(Common::Rect(0, 0, 320, 200));
	addButton(&g_globals->_escSprites, Common::Point(134, 170), 0, KEYBIND_ESCAPE, true);
	addButton(Common::Rect(8, 168, 76, 183), KEYBIND_BESTIARY_PAGEUP);
	addButton(Common::Rect(244, 168, 304, 183), KEYBIND_BESTIARY_PAGEDOWN);
}

void Bestiary::buildOrder() {
	if (!_monsterIds.empty())
		return;

	// Insertion sort of the display IDs by monster name
	for (int id = 1; id <= MONSTERS_COUNT; ++id) {
		_monsterIds.push_back(id);

		int pos = id - 1;
		while (pos > 0 && (*g_globals->_monsters)[id]._name.compareToIgnoreCase(
				(*g_globals->_monsters)[_monsterIds[pos - 1]]._name) < 0) {
			_monsterIds[pos] = _monsterIds[pos - 1];
			--pos;
		}

		_monsterIds[pos] = id;
	}
}

bool Bestiary::msgFocus(const FocusMessage &msg) {
	buildOrder();
	ScrollView::msgFocus(msg);
	MetaEngine::setKeybindingMode(KBMODE_BESTIARY);
	return true;
}

void Bestiary::draw() {
	ScrollView::draw();
	setTextColor(0);
	setReduced(false);
	writeLine(0, "Bestiary", ALIGN_MIDDLE);

	setReduced(true);
	writeString(0, 17, Common::String::format("Discovered: %u/%u",
		g_globals->_monsters->bestiaryCount(), (uint)MONSTERS_COUNT), ALIGN_MIDDLE);

	for (int row = 0; row < BESTIARY_PAGE_SIZE; ++row) {
		const int index = _topIndex + row;
		if (index >= MONSTERS_COUNT)
			break;

		const int id = _monsterIds[index];
		if (index == _selectedIndex) {
			setTextColor(15);
			writeString(28, 33 + row * 9, ">");
		}

		const bool seen = g_globals->_monsters->bestiarySeen(id) > 0;
		setTextColor(seen ? 37 : 1);
		writeString(44, 33 + row * 9, Common::String::format("%03d  %s",
			index + 1,
			seen ? (*g_globals->_monsters)[id]._name.c_str() : UNKNOWN_MONSTER));
	}

	setTextColor(0);
	writeString(0, 145, Common::String::format("%d-%d of %d",
		_topIndex + 1, _topIndex + BESTIARY_PAGE_SIZE, MONSTERS_COUNT), ALIGN_MIDDLE);
	writeString(0, 155, "Up/Down: select  Enter: details", ALIGN_MIDDLE);

	setTextColor(_topIndex > 0 ? 37 : 1);
	writeString(8, 172, "Previous");
	setTextColor(_topIndex < MONSTERS_COUNT - BESTIARY_PAGE_SIZE ? 37 : 1);
	writeString(262, 172, "Next");

	setTextColor(0);
	writeString(152, 172, "Go back");
}

void Bestiary::select(int index) {
	_selectedIndex = CLIP(index, 0, MONSTERS_COUNT - 1);

	if (_selectedIndex < _topIndex)
		_topIndex = _selectedIndex;
	else if (_selectedIndex >= _topIndex + BESTIARY_PAGE_SIZE)
		_topIndex = _selectedIndex - BESTIARY_PAGE_SIZE + 1;

	_topIndex = CLIP(_topIndex, 0, MONSTERS_COUNT - BESTIARY_PAGE_SIZE);
	redraw();
}

void Bestiary::scroll(int delta) {
	const int oldTop = _topIndex;
	_topIndex = CLIP(_topIndex + delta, 0, MONSTERS_COUNT - BESTIARY_PAGE_SIZE);
	_selectedIndex = CLIP(_selectedIndex + _topIndex - oldTop,
		_topIndex, _topIndex + BESTIARY_PAGE_SIZE - 1);
	redraw();
}

void Bestiary::openImage() {
	g_events->send("BestiaryImage", GameMessage("MONSTER", _monsterIds[_selectedIndex]));
	addView("BestiaryImage");
}

bool Bestiary::msgAction(const ActionMessage &msg) {
	switch (msg._action) {
	case KEYBIND_ESCAPE:
	case KEYBIND_BESTIARY:
		close();
		break;
	case KEYBIND_SELECT:
		openImage();
		break;
	case KEYBIND_BESTIARY_UP:
		select(_selectedIndex - 1);
		break;
	case KEYBIND_BESTIARY_DOWN:
		select(_selectedIndex + 1);
		break;
	case KEYBIND_BESTIARY_PAGEUP:
		scroll(-BESTIARY_PAGE_SIZE);
		break;
	case KEYBIND_BESTIARY_PAGEDOWN:
		scroll(BESTIARY_PAGE_SIZE);
		break;
	case KEYBIND_BESTIARY_HOME:
		select(0);
		break;
	case KEYBIND_BESTIARY_END:
		select(MONSTERS_COUNT - 1);
		break;
	default:
		return false;
	}

	return true;
}

bool Bestiary::msgKeypress(const KeypressMessage &msg) {
	// Some keyboard paths report the navigation-labelled numpad keys as
	// KP#. Numeric keypad input is preserved while Num Lock is on
	if (!(msg.flags & Common::KBD_NUM)) {
		switch (msg.keycode) {
		case Common::KEYCODE_KP9:
			scroll(-BESTIARY_PAGE_SIZE);
			return true;
		case Common::KEYCODE_KP3:
			scroll(BESTIARY_PAGE_SIZE);
			return true;
		case Common::KEYCODE_KP8:
			select(_selectedIndex - 1);
			return true;
		case Common::KEYCODE_KP2:
			select(_selectedIndex + 1);
			return true;
		case Common::KEYCODE_KP7:
			select(0);
			return true;
		case Common::KEYCODE_KP1:
			select(MONSTERS_COUNT - 1);
			return true;
		default:
			break;
		}
	}

	switch (msg.keycode) {
	case Common::KEYCODE_UP:
		select(_selectedIndex - 1);
		break;
	case Common::KEYCODE_DOWN:
		select(_selectedIndex + 1);
		break;
	case Common::KEYCODE_PAGEUP:
		scroll(-BESTIARY_PAGE_SIZE);
		break;
	case Common::KEYCODE_PAGEDOWN:
		scroll(BESTIARY_PAGE_SIZE);
		break;
	case Common::KEYCODE_HOME:
		select(0);
		break;
	case Common::KEYCODE_END:
		select(MONSTERS_COUNT - 1);
		break;
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
		openImage();
		break;
	case Common::KEYCODE_n:
	case Common::KEYCODE_ESCAPE:
		close();
		break;
	default:
		break;
	}

	return true;
}

bool Bestiary::msgMouseUp(const MouseUpMessage &msg) {
	if (ScrollView::msgMouseUp(msg))
		return true;

	const int y = msg._pos.y - _innerBounds.top;
	if (msg._button == MouseMessage::MB_LEFT && _innerBounds.contains(msg._pos) &&
			y >= 33 && y < 33 + BESTIARY_PAGE_SIZE * 9) {
		select(_topIndex + (y - 33) / 9);
		return true;
	}

	return false;
}

BestiaryImage::BestiaryImage() : ScrollView("BestiaryImage") {
	setBounds(Common::Rect(0, 0, 320, 200));
	addButton(&g_globals->_escSprites, Common::Point(134, 170), 0, KEYBIND_ESCAPE, true);
	addButton(Common::Rect(148, 168, 220, 183), KEYBIND_ESCAPE);
	addButton(Common::Rect(8, 168, 76, 183), KEYBIND_BESTIARY_PAGEUP);
	addButton(Common::Rect(240, 168, 304, 183), KEYBIND_BESTIARY_PAGEDOWN);
}

bool BestiaryImage::msgGame(const GameMessage &msg) {
	if (msg._name != "MONSTER" || msg._value < 1 || msg._value > MONSTERS_COUNT)
		return false;

	_monsterId = msg._value;
	_statsPage = 0;

	const Monster &monster = (*g_globals->_monsters)[_monsterId];
	_image = g_globals->_monsters->getMonsterImage(monster._imgNum);
	return true;
}

bool BestiaryImage::msgFocus(const FocusMessage &msg) {
	ScrollView::msgFocus(msg);
	MetaEngine::setKeybindingMode(KBMODE_BESTIARY);
	return true;
}

void BestiaryImage::writeStats(int x, int y, const Monster &m) {
	int cur_y = y;
	int orig_y = y;
	const Common::String unk = "\x02""01" "???" "\x02""00"; // gray color
	const Common::String yes = "\x02""38" "Yes" "\x02""00"; // green color
	const Common::String no = "\x02""32" "No" "\x02""00"; // red color

	Common::String touch = unk;
	if (m._seen & SEEN_OFFENSE) {
		if (m._bonusOnTouch & 0x80u) {
			touch = "None";
		} else {
			touch = m._bonusOnTouch < ARRAYSIZE(MONSTER_TOUCH_NAMES) ?
					MONSTER_TOUCH_NAMES[m._bonusOnTouch] : "Unknown";
		}
	}

	Common::String special = unk;
	Common::String specialAddKey = "";
	Common::String specialAddValue = "";
	if (m._seen & SEEN_SPECIAL) {
		if (m._specialAbility & HAS_RANGED_ATTACK) {
			special = "Ranged attack";
			specialAddKey = "Max damage:";
			specialAddValue = Common::String::format("%u",
					(uint)(m._specialAbility & ATTACK_VALUE));
		} else {
			special = m._specialAbility < ARRAYSIZE(MONSTER_SPELL_NAMES) ?
				MONSTER_SPELL_NAMES[m._specialAbility] : "Unknown";
		}
	}

	Common::StringArray keys = {
		"Base HP:",
		"Armor class:",
		"Speed:",
		"Attacks:",
		"Max dmg/hit:",
		"XP:",
		"Magic resist:",
		"Undead:",
		"Advances:",
		"Regenerates:",
		"Touch:",
		"",			// skip
		"Ability:",
		"",			// skip
		specialAddKey,
	};

	Common::StringArray values = {
		m._seen & SEEN_DEFENSE ?
			Common::String::format("%u", (uint)m._defaultHP) : unk,
		m._seen & SEEN_DEFENSE ?
			Common::String::format("%u", (uint)m._defaultAC) : unk,
		m._seen & SEEN_OFFENSE ?
			Common::String::format("%u", (uint)m._speed) : unk,
		m._seen & SEEN_OFFENSE ?
			Common::String::format("%u", (uint)m._numberOfAttacks) : unk,
		m._seen & SEEN_OFFENSE ?
			Common::String::format("%u", (uint)m._maxDamage) : unk,
		m._seen & SEEN_DEFENSE ?
			Common::String::format("%u", (uint)m._experience) : unk,
		m._seen & SEEN_DEFENSE ?
			Common::String::format("%u", (uint)(m._resistUndead & MAGIC_RESISTANCE)) : unk,
		m._seen & SEEN_NAME ?
			(m._resistUndead & IS_UNDEAD ? yes : no) : unk,
		m._seen & SEEN_OFFENSE ?
			(m._counterFlags & COUNTER_ADVANCES ? yes : no) : unk,
		m._seen & SEEN_DEFENSE ?
			(m._counterFlags & COUNTER_REGENERATE ? yes : no) : unk,
		"",
		touch,
		"",
		special,
		specialAddValue,
	};

	setTextColor(0);
	for (auto const &key : keys) {
		writeString(x, cur_y, key);
		cur_y += 9;
	}

	cur_y = orig_y;
	for (auto const &value : values) {
		writeString(x + BESTIARY_COLUMN_WIDTH, cur_y, value, ALIGN_RIGHT);
		cur_y += 9;
	}
}

void BestiaryImage::writeResists(int x, int y, const Monster &m) {
	int cur_y = y;

	const Common::String unk = "\x02""01" "???" "\x02""00"; // gray color
	const Common::String yes = "\x02""38" "Yes" "\x02""00"; // green color
	const Common::String no = "\x02""32" "No" "\x02""00"; // red color

	setTextColor(0);
	writeString(x , y, "Resists to:");
	cur_y += 9;
	int orig_y = cur_y;

	Common::StringArray keys = {
		"Sleep:",
		"Fear:",
		"Paralysis:",
		"Energy:",
		"Cold:",
		"Electricity:",
		"Fire:",
		"Normal wpns:"
	};
	Common::StringArray values = {
		m._knownResistances & MONRES_ASLEEP ?
			(m._resistances & MONRES_ASLEEP ? yes : no) : unk,
		m._knownResistances & MONRES_FEAR ?
			(m._resistances & MONRES_FEAR ? yes : no) : unk,
		m._knownResistances & MONRES_PARALYSIS ?
			(m._resistances & MONRES_PARALYSIS ? yes : no) : unk,
		m._knownResistances & MONRES_ENERGY ?
			(m._resistances & MONRES_ENERGY ? yes : no) : unk,
		m._knownResistances & MONRES_COLD ?
			(m._resistances & MONRES_COLD ? yes : no) : unk,
		m._knownResistances & MONRES_ELECTRICITY ?
			(m._resistances & MONRES_ELECTRICITY ? yes : no) : unk,
		m._knownResistances & MONRES_FIRE ?
			(m._resistances & MONRES_FIRE ? yes : no) : unk,
		m._knownResistances & MONRES_PHYSICAL_ATTACK ?
			(m._resistances & MONRES_PHYSICAL_ATTACK ? yes : no) : unk,
	};

	setTextColor(0);
	for (auto const &key : keys) {
		writeString(x, cur_y, key);
		cur_y += 9;
	}

	cur_y = orig_y;
	for (auto const &value : values) {
		writeString(x + BESTIARY_COLUMN_WIDTH, cur_y, value, ALIGN_RIGHT);
		cur_y += 9;
	}
}

void BestiaryImage::draw() {
	ScrollView::draw();
	setReduced(false);
	setTextColor(0);

	const Monster &monster = (*g_globals->_monsters)[_monsterId];
	const byte seen = g_globals->_monsters->bestiarySeen(_monsterId);

	writeLine(0, (seen & SEEN_NAME) ? monster._name : UNKNOWN_MONSTER, ALIGN_MIDDLE);

	setReduced(true);
	setTextColor(seen ? 37 : 1);
	writeString(0, 16, !(seen & SEEN_NAME) ? "Undiscovered" : "Discovered - Stats and Resists", ALIGN_MIDDLE);

	if (seen == SEEN_NONE) {
		writeString(0, 151, "Stats unlock after an encounter.", ALIGN_MIDDLE);
	} else {
		if (seen & SEEN_NAME) {
			// Keep the original 104x96 sprite centered between two 94-pixel columns
			getSurface().blitFrom(_image, Common::Point((_bounds.width() - _image.w) / 2, 40));
		}
		setTextColor(0);

		writeStats(0, 32, monster);
		writeResists(210, 32, monster);
	}

	setTextColor(0);
	writeString(152, 172, "Back to list");
}

bool BestiaryImage::msgAction(const ActionMessage &msg) {
	switch (msg._action) {
	case KEYBIND_ESCAPE:
	case KEYBIND_SELECT:
	case KEYBIND_BESTIARY:
		close();
		break;
	default:
		return false;
	}

	return true;
}

bool BestiaryImage::msgKeypress(const KeypressMessage &msg) {
	switch (msg.keycode) {
	case Common::KEYCODE_ESCAPE:
	case Common::KEYCODE_RETURN:
	case Common::KEYCODE_KP_ENTER:
	case Common::KEYCODE_n:
		close();
		break;
	default:
		break;
	}

	return true;
}

} // namespace ViewsEnh
} // namespace MM1
} // namespace MM
