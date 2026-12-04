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

// Handles location-related tracking and logic.
// Knows what are considered valid locations, where different actors are,
// and how often they've been at those locations throughout the game.
//
#ifndef GK3_GK3_LOCATIONMANAGER_H
#define GK3_GK3_LOCATIONMANAGER_H

#include <functional>
#include <string>

#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class Timeblock;

class LocationManager
{
public:
    void Init();
    void Update();

    bool IsValidLocation(const std::string& locationCode) const;
    void DumpLocations() const;

    void ChangeLocation(const std::string& location, std::function<void()> callback = nullptr);

    const std::string& GetLocation() const { return mLocation; }
    const std::string& GetLastLocation() const { return mLastLocation; }
    void SetLocation(const std::string& location);

    std::string GetLocationDisplayName() const;
    std::string GetLocationDisplayName(const std::string& location) const;

    int GetLocationCountAcrossAllTimeblocks(const std::string& actorName, const std::string& location);
    int GetCurrentLocationCountForCurrentTimeblock(const std::string& actorName) const;
    int GetLocationCountForCurrentTimeblock(const std::string& actorName, const std::string& location) const;
    int GetLocationCount(const std::string& actorName, const std::string& location, const Timeblock& timeblock) const;
    int GetLocationCount(const std::string& actorName, const std::string& location, const std::string& timeblock) const;

    void IncCurrentLocationCountForCurrentTimeblock(const std::string& actorName);
    void IncLocationCountForCurrentTimeblock(const std::string& actorName, const std::string& location);
    void IncLocationCount(const std::string& actorName, const std::string& location, const Timeblock& timeblock);
    void IncLocationCount(const std::string& actorName, const std::string& location, const std::string& timeblock);

    void SetLocationCountForCurrentTimeblock(const std::string& actorName, const std::string& location, int count);

    void SetActorLocation(const std::string& actorName, const std::string& location);
    std::string GetActorLocation(const std::string& actorName) const;
    bool IsActorAtLocation(const std::string& actorName, const std::string& location) const;

    void SetActorOffstage(const std::string& actorName);
    bool IsActorOffstage(const std::string& actorName) const;

    void OnPersist(PersistState& ps);

private:
    // Maps a 3-letter "short" location code (e.g. din) to a "long" location code (e.g. Hotel_Dining_Room).
    // It's unclear what the "long" location code is for, but it is printed when you call DumpLocations().
    // This can be used to determine whether a loc code is valid (if it exists).
    std::string_map_ci<std::string> mLocCodeShortToLocCodeLong;

    // Current and last location.
    std::string mLocation = "non";
    std::string mLastLocation = "non";

    // Location counts for actors. We track lifetime times an actor visits a location AND per-timeblock counts.
    // Key is actorName+location (e.g. gabrielr25) or actorName+locationId+timeblockCode (e.g. gabrielr25110a).
    // Value is number of times the actor has been at that location during that timeblock.
    std::string_map_ci<int> mActorLocationCounts;
    std::string_map_ci<int> mActorLocationTimeblockCounts;

    // A mapping of actor to location. If not present, the actor is "offstage".
    std::string_map_ci<std::string> mActorLocations;

    // A location we want to change to, along with a callback to call once we change to it.
    std::string mChangeLocationTo;
    std::function<void()> mChangeLocationCallback;

    void ChangeLocationInternal(const std::string& location, const std::function<void()>& callback);
    void LoadScene(const std::string& location, const std::function<void()>& callback);
};

extern LocationManager gLocationManager;

} // namespace GK3

#endif
