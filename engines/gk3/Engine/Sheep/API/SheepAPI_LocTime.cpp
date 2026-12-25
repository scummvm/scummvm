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

int GetEgoCurrentLocationCount() {
	return GetEgoLocationCount(gLocationManager->GetLocation());
}
RegFunc0(GetEgoCurrentLocationCount, int, IMMEDIATE, REL_FUNC);

int GetEgoLocationCount(const Common::String &locationName) {
	// Make sure it's a valid location.
	if (!gLocationManager->IsValidLocation(locationName)) {
		ExecError();
		return 0;
	}

	// Get it!
	return gLocationManager->GetLocationCountForCurrentTimeblock(Scene::GetEgoName(), locationName);
}
RegFunc1(GetEgoLocationCount, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetEgoLocationCount(const Common::String &locationName, int count) {
	// Make sure it's a valid location.
	if (!gLocationManager->IsValidLocation(locationName)) {
		ExecError();
		return 0;
	}

	// Set it!
	gLocationManager->SetLocationCountForCurrentTimeblock(Scene::GetEgoName(), locationName, count);
	return 0;
}
RegFunc2(SetEgoLocationCount, void, string, int, IMMEDIATE, DEV_FUNC);

int WasEgoEverInLocation(const Common::String &locationName) {
	// Make sure it's a valid location.
	if (!gLocationManager->IsValidLocation(locationName)) {
		gReportManager->Log("Error", "Error: '" + locationName + "' is not a valid location name. Call DumpLocations() to see valid locations.");
		ExecError();
		return 0;
	}

	// Returns if Ego was EVER in a location during ANY timeblock!
	const Common::String &egoName = Scene::GetEgoName();
	int locationCount = gLocationManager->GetLocationCountAcrossAllTimeblocks(egoName, locationName);
	return locationCount > 0 ? 1 : 0;
}
RegFunc1(WasEgoEverInLocation, int, string, IMMEDIATE, REL_FUNC);

int IsActorAtLocation(const Common::String &actorName, const Common::String &locationName) {
	// Validate actor name.
	if (!gCharacterManager->IsValidName(actorName)) {
		ExecError();
		return 0;
	}

	// Validate location.
	bool locationValid = gLocationManager->IsValidLocation(locationName);
	if (!locationValid) {
		ExecError();
		return 0;
	}

	// See if actor location matches specified location.
	return gLocationManager->IsActorAtLocation(actorName, locationName) ? 1 : 0;
}
RegFunc2(IsActorAtLocation, int, string, string, IMMEDIATE, REL_FUNC);

int IsActorOffstage(const Common::String &actorName) {
	// Validate actor name.
	if (!gCharacterManager->IsValidName(actorName)) {
		ExecError();
		return 0;
	}

	return gLocationManager->IsActorOffstage(actorName) ? 1 : 0;
}
RegFunc1(IsActorOffstage, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetActorLocation(const Common::String &actorName, const Common::String &locationName) {
	// Validate actor name.
	if (!gCharacterManager->IsValidName(actorName)) {
		ExecError();
		return 0;
	}

	// Validate location.
	if (!gLocationManager->IsValidLocation(locationName)) {
		ExecError();
		return 0;
	}

	gLocationManager->SetActorLocation(actorName, locationName);
	return 0;
}
RegFunc2(SetActorLocation, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid SetActorOffstage(const Common::String &actorName) {
	// Validate actor name.
	if (!gCharacterManager->IsValidName(actorName)) {
		ExecError();
		return 0;
	}

	gLocationManager->SetActorOffstage(actorName);
	return 0;
}
RegFunc1(SetActorOffstage, void, string, IMMEDIATE, REL_FUNC);

int IsCurrentLocation(const Common::String &location) {
	Common::String currentLocation = gLocationManager->GetLocation();
	return currentLocation.equalsIgnoreCase(location) ? 1 : 0;
}
RegFunc1(IsCurrentLocation, int, string, IMMEDIATE, REL_FUNC);

int WasLastLocation(const Common::String &location) {
	Common::String lastLocation = gLocationManager->GetLastLocation();
	return lastLocation.equalsIgnoreCase(location) ? 1 : 0;
}
RegFunc1(WasLastLocation, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetLocation(const Common::String &location) {
	gLocationManager->ChangeLocation(location, AddWait());
	return 0;
}
RegFunc1(SetLocation, void, string, WAITABLE, REL_FUNC);

int IsCurrentTime(const Common::String &timeblock) {
	Common::String currentTimeblock = gGameProgress->GetTimeblock().ToString();
	return currentTimeblock.equalsIgnoreCase(timeblock) ? 1 : 0;
}
RegFunc1(IsCurrentTime, int, string, IMMEDIATE, REL_FUNC);

int WasLastTime(const Common::String &timeblock) {
	Common::String lastTimeblock = gGameProgress->GetLastTimeblock().ToString();
	return lastTimeblock.equalsIgnoreCase(timeblock) ? 1 : 0;
}
RegFunc1(WasLastTime, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetTime(const Common::String &timeblock) {
	// If already in the desired timeblock, we do nothing.
	Timeblock oldTimeblock = gGameProgress->GetTimeblock();
	Timeblock newTimeblock(timeblock);
	if (oldTimeblock == newTimeblock) {
		return 0;
	}

	// End the current timeblock and start the next one.
	// This function waits until the next timeblock is fully started (which can take awhile - it waits for the user to hit "continue" on the UI).
	Function<void()> waitable = AddWait();
	gGameProgress->EndCurrentTimeblock([newTimeblock, waitable]() {
		gGameProgress->StartTimeblock(newTimeblock, false, waitable);
	});
	return 0;
}
RegFunc1(SetTime, void, string, WAITABLE, REL_FUNC);

shpvoid SetLocationTime(const Common::String &location, const Common::String &timeblock) {
	// Set the location, but do not actually go to that scene yet.
	gLocationManager->SetLocation(location);

	// Set the time. This will show the timeblock screen and actually load the location.
	SetTime(timeblock);
	return 0;
}
RegFunc2(SetLocationTime, void, string, string, WAITABLE, REL_FUNC);

/*
shpvoid Warp(Common::String locationAndTime)
{
	// Lots of input handling to figure out string and handle errors...
	// Wonder if this is ever used?
	return 0;
}
RegFunc1(Warp, void, string, WAITABLE, REL_FUNC);
*/

void LinkSheepAPI_LocTime() {
	GetEgoCurrentLocationCount_Register();
	GetEgoLocationCount_Register();
	SetEgoLocationCount_Register();
	WasEgoEverInLocation_Register();
	IsActorAtLocation_Register();
	IsActorOffstage_Register();
	SetActorLocation_Register();
	SetActorOffstage_Register();
	IsCurrentLocation_Register();
	WasLastLocation_Register();
	SetLocation_Register();
	IsCurrentTime_Register();
	WasLastTime_Register();
	SetTime_Register();
	SetLocationTime_Register();
}

} // namespace GK3
