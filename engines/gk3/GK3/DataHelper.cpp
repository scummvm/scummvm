/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "common/language.h"

#include "gk3/GK3/DataHelper.h"

#include "gk3/gk3.h"

namespace GK3 {

bool DataHelper::GetDataDirectoryToUse(DataDirectory &dataDirectory) {
	// The game's files are located by SearchMan, so there's no directory to probe for.
	// Instead, the locale comes from the language ScummVM detected for this game.
	dataDirectory.path.clear();

	// Official localizations that renamed the ESTRINGS.TXT-style assets use a letter prefix for them (e.g. ISTRINGS.TXT for Italian).
	// Other localizations (Portuguese, Russian, Polish) did not, so they just use the English prefix.
	// Polish is unique in that the Data folder is identical to the English version, but a special "pl.brn" provides the overrides.
	switch (g_engine->getLanguage()) {
	case Common::FR_FRA:
		dataDirectory.localeName = "fr";
		dataDirectory.localePrefix = 'F';
		break;
	case Common::IT_ITA:
		dataDirectory.localeName = "it";
		dataDirectory.localePrefix = 'I';
		break;
	case Common::DE_DEU:
		dataDirectory.localeName = "de";
		dataDirectory.localePrefix = 'G';
		break;
	case Common::ES_ESP:
		dataDirectory.localeName = "es";
		dataDirectory.localePrefix = 'S';
		break;
	case Common::PT_BRA:
	case Common::PT_PRT:
		dataDirectory.localeName = "pt";
		dataDirectory.localePrefix = 'E';
		break;
	case Common::RU_RUS:
		dataDirectory.localeName = "ru";
		dataDirectory.localePrefix = 'E';
		break;
	case Common::PL_POL:
		dataDirectory.localeName = "pl";
		dataDirectory.localePrefix = 'E';
		break;
	default:
		dataDirectory.localeName = "en";
		dataDirectory.localePrefix = 'E';
		break;
	}
	return true;
}

} // namespace GK3
