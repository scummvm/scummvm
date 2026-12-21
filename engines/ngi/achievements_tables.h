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

#ifndef NGI_ACHIEVEMENTS_TABLES_H
#define NGI_ACHIEVEMENTS_TABLES_H

#include "engines/achievements.h"

namespace NGI {

// Android Full Pipe: the Google Play key stands for the game (the tables know Steam and GOG only).
// No titles in achievements.dat yet, an unlocked achievement shows its id.
static const Common::AchievementDescriptionList achievementDescriptionList[] = {
	{"fullpipe", Common::UNK_ACHIEVEMENTS, "CgkI-MbEjr0C"},

	ACHIEVEMENT_DESC_TABLE_END_MARKER
};

} // End of namespace NGI

#endif
