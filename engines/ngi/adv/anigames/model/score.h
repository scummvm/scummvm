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

#ifndef NGI_ADV_ANIGAMES_MODEL_SCORE_H
#define NGI_ADV_ANIGAMES_MODEL_SCORE_H

#include "common/str.h"

namespace NGI {

namespace AniGames {

class IniFile;

// A line of the table of the best players (ScoreEntry 4520B0)
struct ScoreEntry {
	Common::String _name;
	int _score = 0;
	// the line holds a score, the table shows it
	bool _busy = false;
};

// The five best scores of save/score.ini (HighScores 483DB4, ctor 4514B0)
class HighScores {
public:
	enum {
		kEntries = 5
	};

	// HighScores_init (4516F0), HighScores_load (451A70): the sections pos01 to pos05
	void load(const IniFile &ini);
	// HighScores_add (4518A0): the score goes before the first one that is not higher
	void add(const Common::String &name, int score);
	// HighScores_save (451C10): the text of the file
	Common::String text() const;

	const ScoreEntry &entry(int index) const { return _entries[index]; }

private:
	ScoreEntry _entries[kEntries];
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
