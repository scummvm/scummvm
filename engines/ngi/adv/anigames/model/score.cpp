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

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/score.h"

namespace NGI {

namespace AniGames {

// HighScores_load (451A70)
void HighScores::load(const IniFile &ini) {
	for (int i = 0; i < kEntries; i++) {
		const Common::String section = Common::String::format("pos%02d", i + 1);

		if (!ini.getInt(section.c_str(), "busy"))
			continue;

		_entries[i]._busy = true;
		_entries[i]._name = ini.getString(section.c_str(), "name");
		_entries[i]._score = ini.getInt(section.c_str(), "rate");
	}
}

// HighScores_add (4518A0)
void HighScores::add(const Common::String &name, int score) {
	int pos = 0;

	while (pos < kEntries && _entries[pos]._score > score)
		pos++;

	if (pos == kEntries)
		return;

	for (int i = kEntries - 1; i > pos; i--)
		_entries[i] = _entries[i - 1];

	_entries[pos]._busy = true;
	_entries[pos]._name = name;
	_entries[pos]._score = score;
}

// HighScores_save (451C10): the file as WritePrivateProfileString makes it
Common::String HighScores::text() const {
	Common::String text;

	for (int i = 0; i < kEntries; i++) {
		const ScoreEntry &entry = _entries[i];

		text += Common::String::format("[pos%02d]\r\nbusy=%d\r\nname=%s\r\nrate=%d\r\n\r\n", i + 1, entry._busy ? 1 : 0, entry._busy ? entry._name.c_str() : "",
			entry._busy ? entry._score : 0);
	}

	return text;
}

} // End of namespace AniGames

} // End of namespace NGI
