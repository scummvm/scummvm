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

#include "gk3/GK3/LocationManager.h"

#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/GK3/Timeblock.h"

namespace GK3 {

LocationManager *gLocationManager = nullptr;

void LocationManager::Init() {
	// Parse as INI file.
	TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("Locations.txt", AssetScope::Manual);
	IniReader parser(textFile->GetText(), textFile->GetTextLength());
	parser.ReadAll();

	IniSection locations = parser.GetSection("LOCATIONS");
	for (auto &line : locations.lines) {
		IniKeyValue &entry = line.entries.front();
		mLocCodeShortToLocCodeLong[entry.key] = entry.value;
	}
	delete textFile;

	// TEMP: Kind of handy to read in all BSPs at once - to test unknown values and such.
	/*
	Common::Array<Common::String> allBsp = {
		"ARM_A.BSP",
		"ARM_B.BSP",
		"B21.BSP",
		"B23.BSP",
		"B25.BSP",
		"B27.BSP",
		"B29.BSP",
		"B31.BSP",
		"BEC.BSP",
		"BET.BSP",
		"BMB.BSP",
		"CD1.BSP",
		"CDB.BSP",
		"CDB_E_N.BSP",
		"CEM.BSP",
		"CEM_A_E.BSP",
		"CEM_B_E.BSP",
		"CEM_C_E.BSP",
		"CEM_D_E.BSP",
		"CHU.BSP",
		"CLO.BSP",
		"CS2.BSP",
		"CS3.BSP",
		"CS5.BSP",
		"CS6.BSP",
		"CS8.BSP",
		"CSD.BSP",
		"CSE.BSP",
		"CSE_A.BSP",
		"CSE_B.BSP",
		//"DEFAULT.BSP",
		"DIN.BSP",
		"DIN_106P(AANDB)_205P(A).BSP",
		"DIN_106P(C)_207A-202P_205P(B).BSP",
		"DIN_106P_207A-202P_205P(B).BSP",
		"DIN_110A_112P(A).BSP",
		"DIN_112P(B)_102P_104P.BSP",
		"DIN_205P(C)_307A-312P_306P.BSP",
		"DIN_302A.BSP",
		"DIN_303P.BSP",
		"DU1.BSP",
		"DU2.BSP",
		"GRI.BSP",
		"HAL.BSP",
		"KIT.BSP",
		"LBY.BSP",
		"LER.BSP",
		"LHE.BSP",
		"LHI.BSP",
		"LHM.BSP",
		"LHM_A.BSP",
		"LHM_B.BSP",
		"LHM_C.BSP",
		"LMB.BSP",
		"MA1.BSP",
		"MA3.BSP",
		"MAG.BSP",
		"MCB.BSP",
		"MCF.BSP",
		"MOP.BSP",
		//"MOP_102P_WITHOUTVES01.BSP",
		//"MOP_102P_WITHVES01.BSP",
		//"MOP_110A.BSP",
		//"MOP_112P.BSP",
		"MS2.BSP",
		"MS3.BSP",
		"OFF.BSP",
		"PHO.BSP",
		"PL1_A.BSP",
		"PL1_B.BSP",
		"PL2_A.BSP",
		"PL2_B.BSP",
		"PL3.BSP",
		"PL4.BSP",
		"PL5.BSP",
		"PL6.BSP",
		"PL6_A_A.BSP",
		"PLO.BSP",
		"POU.BSP",
		"R21.BSP",
		"R23.BSP",
		"R25.BSP",
		"R27.BSP",
		"R29.BSP",
		"R31.BSP",
		"R33.BSP",
		"R33_N.BSP",
		"RC1_A.BSP",
		"RC1_B.BSP",
		"RC2.BSP",
		"RC3.BSP",
		"RC4_A.BSP",
		"RC4_B.BSP",
		"RL1.BSP",
		"RL2.BSP",
		"ROQ.BSP",
		"TE1.BSP",
		"TE3.BSP",
		"TE4A.BSP",
		"TE4TEST.BSP",
		"TE5.BSP",
		"TE6.BSP",
		"TE6_B4.BSP",
		"TR1.BSP",
		"TR2.BSP",
		"VG1.BSP",
		"VGR.BSP",
		"VGR_A_A.BSP",
		"WDB.BSP",
		"WOD.BSP",
	};
	for(auto& name : allBsp)
	{
		gAssetManager->LoadBSP(name);
	}
	*/
}

void LocationManager::Update() {
	// If a location change is pending, make it happen.
	if (!mChangeLocationTo.empty()) {
		ChangeLocationInternal(mChangeLocationTo, mChangeLocationCallback);

		mChangeLocationTo.clear();
		mChangeLocationCallback = nullptr;
	}
}

bool LocationManager::IsValidLocation(const Common::String &locationCode) const {
	// All location codes are 3 characters exactly.
	if (locationCode.size() != 3) {
		return false;
	}

	bool isValid = mLocCodeShortToLocCodeLong.find(locationCode) != mLocCodeShortToLocCodeLong.end();
	if (!isValid) {
		gReportManager->Log("Error", "Error: '" + locationCode + "' is not a valid location name. Call DumpLocations() to see valid locations.");
	}
	return isValid;
}

void LocationManager::DumpLocations() const {
	// TODO
}

void LocationManager::ChangeLocation(const Common::String &location, Function<void()> callback) {
	// Record that we want to change location. This change request will be processed on next Update call.
	// We don't just change location right away b/c this function might be called at any time, but we want location change to happen at a known time in code.
	mChangeLocationTo = location;
	mChangeLocationCallback = callback;
}

void LocationManager::SetLocation(const Common::String &location) {
	if (!mLocation.equalsIgnoreCase(location)) {
		mLastLocation = mLocation;
		mLocation = location;
	}
}

Common::String LocationManager::GetLocationDisplayName() const {
	return GetLocationDisplayName(mLocation);
}

Common::String LocationManager::GetLocationDisplayName(const Common::String &location) const {
	// Keys for timeblocks are in form "loc_r25".
	return gLocalizer->GetText("loc_" + location);
}

int LocationManager::GetLocationCountAcrossAllTimeblocks(const Common::String &actorName, const Common::String &location) {
	return mActorLocationCounts[actorName + location];
}

int LocationManager::GetCurrentLocationCountForCurrentTimeblock(const Common::String &actorName) const {
	return GetLocationCount(actorName, mLocation, gGameProgress->GetTimeblock());
}

int LocationManager::GetLocationCountForCurrentTimeblock(const Common::String &actorName, const Common::String &location) const {
	return GetLocationCount(actorName, location, gGameProgress->GetTimeblock());
}

int LocationManager::GetLocationCount(const Common::String &actorName, const Common::String &location, const Timeblock &timeblock) const {
	return GetLocationCount(actorName, location, timeblock.ToString());
}

int LocationManager::GetLocationCount(const Common::String &actorName, const Common::String &location, const Common::String &timeblock) const {
	// Either return stored value, or 0 by default.
	auto it = mActorLocationTimeblockCounts.find(actorName + location + timeblock);
	if (it != mActorLocationTimeblockCounts.end()) {
		return it->_value;
	}
	return 0;
}

void LocationManager::IncCurrentLocationCountForCurrentTimeblock(const Common::String &actorName) {
	IncLocationCount(actorName, mLocation, gGameProgress->GetTimeblock());
}

void LocationManager::IncLocationCountForCurrentTimeblock(const Common::String &actorName, const Common::String &location) {
	IncLocationCount(actorName, mLocation, gGameProgress->GetTimeblock());
}

void LocationManager::IncLocationCount(const Common::String &actorName, const Common::String &location, const Timeblock &timeblock) {
	IncLocationCount(actorName, location, timeblock.ToString());
}

void LocationManager::IncLocationCount(const Common::String &actorName, const Common::String &location, const Common::String &timeblock) {
	// Increment global location count. Lowercase for consistency.
	++mActorLocationCounts[actorName + location];

	// Increment timeblock-specific location count. Lowercase for consistency.
	++mActorLocationTimeblockCounts[actorName + location + timeblock];
}

void LocationManager::SetLocationCountForCurrentTimeblock(const Common::String &actorName, const Common::String &location, int count) {
	// Get current timeblock as string.
	Common::String timeblock = gGameProgress->GetTimeblock().ToString();

	// Increment timeblock-specific location count. This version should NOT change the global one!
	mActorLocationTimeblockCounts[actorName + location + timeblock] = count;
}

void LocationManager::SetActorLocation(const Common::String &actorName, const Common::String &location) {
	if (location.empty()) {
		SetActorOffstage(actorName);
	} else {
		mActorLocations[actorName] = location;
	}
}

Common::String LocationManager::GetActorLocation(const Common::String &actorName) const {
	auto it = mActorLocations.find(actorName);
	if (it != mActorLocations.end()) {
		return it->_value;
	}
	return "";
}

bool LocationManager::IsActorAtLocation(const Common::String &actorName, const Common::String &location) const {
	auto it = mActorLocations.find(actorName);
	if (it != mActorLocations.end()) {
		return it->_value.equalsIgnoreCase(location);
	}
	return false;
}

void LocationManager::SetActorOffstage(const Common::String &actorName) {
	auto it = mActorLocations.find(actorName);
	if (it != mActorLocations.end()) {
		mActorLocations.erase(it);
	}
}

bool LocationManager::IsActorOffstage(const Common::String &actorName) const {
	auto it = mActorLocations.find(actorName);
	return it == mActorLocations.end();
}

void LocationManager::OnPersist(PersistState &ps) {
	ps.Xfer(mLocation);
	ps.Xfer(mLastLocation);

	ps.Xfer(mActorLocationCounts);
	ps.Xfer(mActorLocationTimeblockCounts);
	ps.Xfer(mActorLocations);
}

void LocationManager::ChangeLocationInternal(const Common::String &location, const Function<void()> &callback) {
	// Show scene transitioner (except when transitioning from the Map screen).
	if (!mLocation.equalsIgnoreCase("map")) {
		gGK3UI->ShowSceneTransitioner();
	}

	// If the action bar is up, it should close on a scene change.
	gActionManager->HideActionBar(false);

	// Set new location.
	// This is important to do BEFORE checking for timeblock completion, as that logic looks for locations sometimes.
	bool sameLocation = mLocation.equalsIgnoreCase(location);
	SetLocation(location);

	// HACK: Don't check timeblock completion if following someone on driving screen.
	// HACK: Fixes premature timeblock completion in 102P if last action performed is follow.
	if (gGK3UI->FollowingOnDrivingScreen()) {
		LoadScene(location, callback);
		return;
	}

	// Check for timeblock completion.
	gSheepManager->Execute(gAssetManager->LoadAsset<SheepScript>("Timeblocks.shp"), "CheckTimeblockComplete$", [this, location, callback, sameLocation]() {
		// See whether a timeblock change is occurring.
		// If so, we should early out - the timeblock change logic handles any location and time change.
		if (gGameProgress->IsChangingTimeblock()) {
			// Usually, GK3 doesn't allow location & last location to be the same place.
			// But at the beginning of Day 3 12PM, the initial position logic for Grace DEPENDS ON mLastLocation and mLocation being the same.
			// There may be a more elegant generalized way to handle this (e.g. on new timeblock, if switching ego, set last location to actor's location in mActorLocations).
			// But for now, this targeted HACK does the trick!
			if (gGameProgress->GetTimeblock() == Timeblock(2, 14) || gGameProgress->GetTimeblock() == Timeblock(3, 10)) {
				mLastLocation = location;
			}

			// Early out and let timeblock code handle this.
			gGK3UI->HideSceneTransitioner();
			if (callback != nullptr) {
				callback();
			}
			return;
		}

		// No need to change if we're already there.
		if (sameLocation) {
			gGK3UI->HideSceneTransitioner();
			if (callback != nullptr) {
				callback();
			}
		} else {
			LoadScene(location, callback);
		}
	});
}

void LocationManager::LoadScene(const Common::String &location, const Function<void()> &callback) {
	gSceneManager->LoadScene(location, [callback]() {
		gGK3UI->HideSceneTransitioner();

		// Sometimes, the game plays a video with "autoclose" set to false. But then how/when does the video player close itself?
		// One of the events that will close the video player is a scene change.
		if (gGK3UI->GetVideoPlayer()->IsActive()) {
			gGK3UI->GetVideoPlayer()->Hide();
		}

		if (callback != nullptr) {
			callback();
		}
	});
}

} // namespace GK3
