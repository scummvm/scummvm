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

// Sheep SysFuncs related audio and sound effects.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_SOUND_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_SOUND_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

namespace GK3 {

shpvoid EnableSound(const std::string &soundType);  // DEV
shpvoid DisableSound(const std::string &soundType); // DEV

int GetVolume(const std::string &soundType);                 // DEV
shpvoid SetVolume(const std::string &soundType, int volume); // DEV

shpvoid PlaySound(const std::string &soundName); // WAIT
shpvoid StopSound(const std::string &soundName);
shpvoid StopAllSounds();

shpvoid PlaySoundTrack(const std::string &soundtrackName); // WAIT
shpvoid StopSoundTrack(const std::string &soundtrackName); // WAIT
shpvoid StopAllSoundTracks();

} // namespace GK3

#endif
