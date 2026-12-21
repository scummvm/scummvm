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

#ifndef NGI_LUNTIK_SETTINGS_H
#define NGI_LUNTIK_SETTINGS_H

#include "common/scummsys.h"

namespace NGI {

namespace Luntik {

// The settings of the registry key Software\PIPE studio\Luntik\Settings, kept in the ConfMan keys
// of the target; the six profiles have a level mask each

enum {
	kPlayerCount = 6
};

// 487968: the finished levels of the current player, bit k is the level of levelIndexForScene
extern uint32 g_levelFlags;
// 48796C: the current player, 0 to 5
extern int g_currentPlayer;
// 484F40: the music volume that the game set last (musSetVolume)
extern int g_musicVolume;

// settings_loadFromRegistry (406340)
void settings_loadFromRegistry();
// settings_storeToRegistry (406690)
void settings_storeToRegistry();
// settings_getLevelsValueName (406A00): the key of the mask of the current player
const char *settings_getLevelsValueName();
// settings_storeLevelFlags (406A60), settings_loadLevelFlags (406B40)
void settings_storeLevelFlags();
void settings_loadLevelFlags();
// settings_saveLevelFlags (406C30), settings_reloadLevelFlags (406C60)
void settings_saveLevelFlags();
void settings_reloadLevelFlags();

// musSetVolume (408B30): a1 is kept, the channels get 2 * a1 (Squall rejects above 100)
bool musSetVolume(int volume);
// musGetVolume (408B70)
int musGetVolume();

} // End of namespace Luntik

} // End of namespace NGI

#endif
