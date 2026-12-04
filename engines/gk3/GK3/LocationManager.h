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

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"

#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class Timeblock;

class LocationManager {
public:
	void Init();
	void Update();

	bool IsValidLocation(const Common::String &locationCode) const;
	void DumpLocations() const;

	void ChangeLocation(const Common::String &location, Function<void()> callback = nullptr);

	const Common::String &GetLocation() const { return mLocation; }
	const Common::String &GetLastLocation() const { return mLastLocation; }
	void SetLocation(const Common::String &location);

	Common::String GetLocationDisplayName() const;
	Common::String GetLocationDisplayName(const Common::String &location) const;

	int GetLocationCountAcrossAllTimeblocks(const Common::String &actorName, const Common::String &location);
	int GetCurrentLocationCountForCurrentTimeblock(const Common::String &actorName) const;
	int GetLocationCountForCurrentTimeblock(const Common::String &actorName, const Common::String &location) const;
	int GetLocationCount(const Common::String &actorName, const Common::String &location, const Timeblock &timeblock) const;
	int GetLocationCount(const Common::String &actorName, const Common::String &location, const Common::String &timeblock) const;

	void IncCurrentLocationCountForCurrentTimeblock(const Common::String &actorName);
	void IncLocationCountForCurrentTimeblock(const Common::String &actorName, const Common::String &location);
	void IncLocationCount(const Common::String &actorName, const Common::String &location, const Timeblock &timeblock);
	void IncLocationCount(const Common::String &actorName, const Common::String &location, const Common::String &timeblock);

	void SetLocationCountForCurrentTimeblock(const Common::String &actorName, const Common::String &location, int count);

	void SetActorLocation(const Common::String &actorName, const Common::String &location);
	Common::String GetActorLocation(const Common::String &actorName) const;
	bool IsActorAtLocation(const Common::String &actorName, const Common::String &location) const;

	void SetActorOffstage(const Common::String &actorName);
	bool IsActorOffstage(const Common::String &actorName) const;

	void OnPersist(PersistState &ps);

private:
	// Maps a 3-letter "short" location code (e.g. din) to a "long" location code (e.g. Hotel_Dining_Room).
	// It's unclear what the "long" location code is for, but it is printed when you call DumpLocations().
	// This can be used to determine whether a loc code is valid (if it exists).
	string_map_ci<Common::String> mLocCodeShortToLocCodeLong;

	// Current and last location.
	Common::String mLocation = "non";
	Common::String mLastLocation = "non";

	// Location counts for actors. We track lifetime times an actor visits a location AND per-timeblock counts.
	// Key is actorName+location (e.g. gabrielr25) or actorName+locationId+timeblockCode (e.g. gabrielr25110a).
	// Value is number of times the actor has been at that location during that timeblock.
	string_map_ci<int> mActorLocationCounts;
	string_map_ci<int> mActorLocationTimeblockCounts;

	// A mapping of actor to location. If not present, the actor is "offstage".
	string_map_ci<Common::String> mActorLocations;

	// A location we want to change to, along with a callback to call once we change to it.
	Common::String mChangeLocationTo;
	Function<void()> mChangeLocationCallback;

	void ChangeLocationInternal(const Common::String &location, const Function<void()> &callback);
	void LoadScene(const Common::String &location, const Function<void()> &callback);
};

extern LocationManager *gLocationManager;

} // namespace GK3

#endif
