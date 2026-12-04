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

#include "gk3/Engine/Sheep/API/SheepAPI_LocTime.h"

#include "gk3/GK3/Actors/CharacterManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"

namespace GK3 {

using namespace std;

int GetEgoCurrentLocationCount()
{
    return GetEgoLocationCount(gLocationManager.GetLocation());
}
RegFunc0(GetEgoCurrentLocationCount, int, IMMEDIATE, REL_FUNC);

int GetEgoLocationCount(const std::string& locationName)
{
    // Make sure it's a valid location.
    if(!gLocationManager.IsValidLocation(locationName))
    {
        ExecError();
        return 0;
    }

    // Get it!
    return gLocationManager.GetLocationCountForCurrentTimeblock(Scene::GetEgoName(), locationName);
}
RegFunc1(GetEgoLocationCount, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetEgoLocationCount(const std::string& locationName, int count)
{
    // Make sure it's a valid location.
    if(!gLocationManager.IsValidLocation(locationName))
    {
        ExecError();
        return 0;
    }

    // Set it!
    gLocationManager.SetLocationCountForCurrentTimeblock(Scene::GetEgoName(), locationName, count);
    return 0;
}
RegFunc2(SetEgoLocationCount, void, string, int, IMMEDIATE, DEV_FUNC);

int WasEgoEverInLocation(const std::string& locationName)
{
    // Make sure it's a valid location.
    if(!gLocationManager.IsValidLocation(locationName))
    {
        gReportManager.Log("Error", "Error: '" + locationName + "' is not a valid location name. Call DumpLocations() to see valid locations.");
        ExecError();
        return 0;
    }

    // Returns if Ego was EVER in a location during ANY timeblock!
    const std::string& egoName = Scene::GetEgoName();
    int locationCount = gLocationManager.GetLocationCountAcrossAllTimeblocks(egoName, locationName);
    return locationCount > 0 ? 1 : 0;
}
RegFunc1(WasEgoEverInLocation, int, string, IMMEDIATE, REL_FUNC);

int IsActorAtLocation(const std::string& actorName, const std::string& locationName)
{
    // Validate actor name.
    if(!gCharacterManager.IsValidName(actorName))
    {
        ExecError();
        return 0;
    }

    // Validate location.
    bool locationValid = gLocationManager.IsValidLocation(locationName);
    if(!locationValid)
    {
        ExecError();
        return 0;
    }

    // See if actor location matches specified location.
    return gLocationManager.IsActorAtLocation(actorName, locationName) ? 1 : 0;
}
RegFunc2(IsActorAtLocation, int, string, string, IMMEDIATE, REL_FUNC);

int IsActorOffstage(const std::string& actorName)
{
    // Validate actor name.
    if(!gCharacterManager.IsValidName(actorName))
    {
        ExecError();
        return 0;
    }

    return gLocationManager.IsActorOffstage(actorName) ? 1 : 0;
}
RegFunc1(IsActorOffstage, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetActorLocation(const std::string& actorName, const std::string& locationName)
{
    // Validate actor name.
    if(!gCharacterManager.IsValidName(actorName))
    {
        ExecError();
        return 0;
    }

    // Validate location.
    if(!gLocationManager.IsValidLocation(locationName))
    {
        ExecError();
        return 0;
    }

    gLocationManager.SetActorLocation(actorName, locationName);
    return 0;
}
RegFunc2(SetActorLocation, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid SetActorOffstage(const std::string& actorName)
{
    // Validate actor name.
    if(!gCharacterManager.IsValidName(actorName))
    {
        ExecError();
        return 0;
    }

    gLocationManager.SetActorOffstage(actorName);
    return 0;
}
RegFunc1(SetActorOffstage, void, string, IMMEDIATE, REL_FUNC);

int IsCurrentLocation(const std::string& location)
{
    std::string currentLocation = gLocationManager.GetLocation();
    return StringUtil::EqualsIgnoreCase(currentLocation, location) ? 1 : 0;
}
RegFunc1(IsCurrentLocation, int, string, IMMEDIATE, REL_FUNC);

int WasLastLocation(const std::string& location)
{
    std::string lastLocation = gLocationManager.GetLastLocation();
    return StringUtil::EqualsIgnoreCase(lastLocation, location) ? 1 : 0;
}
RegFunc1(WasLastLocation, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetLocation(const std::string& location)
{
    gLocationManager.ChangeLocation(location, AddWait());
    return 0;
}
RegFunc1(SetLocation, void, string, WAITABLE, REL_FUNC);

int IsCurrentTime(const std::string& timeblock)
{
    std::string currentTimeblock = gGameProgress.GetTimeblock().ToString();
    return StringUtil::EqualsIgnoreCase(currentTimeblock, timeblock) ? 1 : 0;
}
RegFunc1(IsCurrentTime, int, string, IMMEDIATE, REL_FUNC);

int WasLastTime(const std::string& timeblock)
{
    std::string lastTimeblock = gGameProgress.GetLastTimeblock().ToString();
    return StringUtil::EqualsIgnoreCase(lastTimeblock, timeblock) ? 1 : 0;
}
RegFunc1(WasLastTime, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetTime(const std::string& timeblock)
{
    // If already in the desired timeblock, we do nothing.
    Timeblock oldTimeblock = gGameProgress.GetTimeblock();
    Timeblock newTimeblock(timeblock);
    if(oldTimeblock == newTimeblock)
    {
        return 0;
    }

    // End the current timeblock and start the next one.
    // This function waits until the next timeblock is fully started (which can take awhile - it waits for the user to hit "continue" on the UI).
    std::function<void()> waitable = AddWait();
    gGameProgress.EndCurrentTimeblock([newTimeblock, waitable](){
        gGameProgress.StartTimeblock(newTimeblock, false, waitable);
    });
    return 0;
}
RegFunc1(SetTime, void, string, WAITABLE, REL_FUNC);

shpvoid SetLocationTime(const std::string& location, const std::string& timeblock)
{
    // Set the location, but do not actually go to that scene yet.
    gLocationManager.SetLocation(location);

    // Set the time. This will show the timeblock screen and actually load the location.
    SetTime(timeblock);
    return 0;
}
RegFunc2(SetLocationTime, void, string, string, WAITABLE, REL_FUNC);

/*
shpvoid Warp(std::string locationAndTime)
{
    // Lots of input handling to figure out string and handle errors...
    // Wonder if this is ever used?
    return 0;
}
RegFunc1(Warp, void, string, WAITABLE, REL_FUNC);
*/

} // namespace GK3
