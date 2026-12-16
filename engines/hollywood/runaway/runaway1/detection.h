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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_DETECTION_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_DETECTION_H

#include "common/gui_options.h"
#include "common/language.h"
#include "common/util.h"

#define GAMEOPTION_ACHIEVEMENT_NOTIFICATIONS GUIO_GAMEOPTIONS3

namespace Hollywood {

struct RunawayIOSLanguage {
	Common::Language language;
	const char *name;
	const char *label;
};

// RESOURCE.CHT stores each set of artwork in this order.
static const RunawayIOSLanguage kRunawayIOSLanguages[] = {
	{Common::ES_ESP, "Español", "Idioma"},
	{Common::EN_ANY, "English", "Language"},
	{Common::FR_FRA, "Français", "Langue"},
	{Common::DE_DEU, "Deutsch", "Sprache"},
	{Common::IT_ITA, "Italiano", "Lingua"}
};

inline int runawayIOSLanguageIndex(Common::Language language) {
	for (uint i = 0; i < ARRAYSIZE(kRunawayIOSLanguages); ++i) {
		if (kRunawayIOSLanguages[i].language == language)
			return i;
	}
	return -1;
}

enum RunawayGameFlags {
	GF_RUNAWAY_MUSEUM_DEMO = 1 << 0
};

enum RunawayGameType {
	kRunawayCabinDemo,
	kRunawayMuseumDemo,
	kRunawayFullGame
};

} // End of namespace Hollywood

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_DETECTION_H
