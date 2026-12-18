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

// Sheep SysFuncs related to manipulating location and time.
//
#ifndef GK3_ENGINE_SHEEP_API_SHEEPAPI_LOCTIME_H
#define GK3_ENGINE_SHEEP_API_SHEEPAPI_LOCTIME_H

#include "gk3/Engine/Sheep/Machine/SheepSysFunc.h"

// LOCATION
namespace GK3 {

int GetEgoCurrentLocationCount();
int GetEgoLocationCount(const Common::String &locationName);
shpvoid SetEgoLocationCount(const Common::String &locationName, int count); // DEV
int WasEgoEverInLocation(const Common::String &locationName);

int IsActorAtLocation(const Common::String &actorName, const Common::String &locationName);
int IsActorOffstage(const Common::String &actorName);

shpvoid SetActorLocation(const Common::String &actorName, const Common::String &locationName);
shpvoid SetActorOffstage(const Common::String &actorName);

int IsCurrentLocation(const Common::String &location);
int WasLastLocation(const Common::String &location);
shpvoid SetLocation(const Common::String &location); // WAIT

shpvoid DumpLocations(); // DEV

// TIME
int IsCurrentTime(const Common::String &timeblock);
int WasLastTime(const Common::String &timeblock);
shpvoid SetTime(const Common::String &timeblock); // WAIT

shpvoid DumpTimes(); // DEV

// LOCATION & TIME
shpvoid SetLocationTime(const Common::String &location, const Common::String &timeblock); // WAIT
shpvoid Warp(const Common::String &locationAndTime);                                      // WAIT

} // namespace GK3

#endif
