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

namespace GK3 {

// LOCATION
int GetEgoCurrentLocationCount();
int GetEgoLocationCount(const std::string &locationName);
shpvoid SetEgoLocationCount(const std::string &locationName, int count); // DEV
int WasEgoEverInLocation(const std::string &locationName);

int IsActorAtLocation(const std::string &actorName, const std::string &locationName);
int IsActorOffstage(const std::string &actorName);

shpvoid SetActorLocation(const std::string &actorName, const std::string &locationName);
shpvoid SetActorOffstage(const std::string &actorName);

int IsCurrentLocation(const std::string &location);
int WasLastLocation(const std::string &location);
shpvoid SetLocation(const std::string &location); // WAIT

shpvoid DumpLocations(); // DEV

// TIME
int IsCurrentTime(const std::string &timeblock);
int WasLastTime(const std::string &timeblock);
shpvoid SetTime(const std::string &timeblock); // WAIT

shpvoid DumpTimes(); // DEV

// LOCATION & TIME
shpvoid SetLocationTime(const std::string &location, const std::string &timeblock); // WAIT
shpvoid Warp(const std::string &locationAndTime);                                   // WAIT

} // namespace GK3

#endif
