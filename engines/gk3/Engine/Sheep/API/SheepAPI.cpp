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

#include "gk3/Engine/Sheep/API/SheepAPI.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Layers/LayerManager.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"

namespace GK3 {

shpvoid Call(const Common::String &functionName) {
	// Call desired function on current SheepScript.
	// Gotta grab the current SheepScript from current thread's context.
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	if (currentThread != nullptr && currentThread->mContext != nullptr) {
		SheepScript *sheep = currentThread->mContext->mSheepScript;
		if (sheep != nullptr) {
			// Call desired function on this SheepScript.
			if (!functionName.empty() && functionName.lastChar() != '$') {
				gSheepManager->Execute(sheep, functionName + "$", AddWait(), GetSheepTag());
			} else {
				gSheepManager->Execute(sheep, functionName, AddWait(), GetSheepTag());
			}
		}
	}
	return 0;
}
RegFunc1(Call, void, string, WAITABLE, REL_FUNC);

shpvoid CallDefaultSheep(const Common::String &fileName) {
	// Load script and just execute first function in that script.
	SheepScript *script = gAssetManager->LoadAsset<SheepScript>(fileName, AssetScope::Scene);
	if (script != nullptr) {
		// This new Sheep inherits the tag of the calling Sheep.
		gSheepManager->Execute(script, AddWait(), GetSheepTag());
	}
	return 0;
}
RegFunc1(CallDefaultSheep, void, string, WAITABLE, REL_FUNC);

shpvoid CallSheep(const Common::String &fileName, const Common::String &functionName) {
	SheepScript *script = gAssetManager->LoadAsset<SheepScript>(fileName, AssetScope::Scene);
	if (script == nullptr) {
		gReportManager->Log("Error", Common::String::format("Error: unable to find sheep file `%s`", fileName.c_str()));
		ExecError();
		return 0;
	}

	// Call desired function on desired SheepScript.
	if (!functionName.empty() && functionName.lastChar() != '$') {
		// Make sure function name has the '$' suffix.
		// Some GK3 data files do this, some don't!
		gSheepManager->Execute(script, functionName + "$", AddWait(), GetSheepTag());
	} else {
		gSheepManager->Execute(script, functionName, AddWait(), GetSheepTag());
	}
	return 0;
}
RegFunc2(CallSheep, void, string, string, WAITABLE, REL_FUNC);

shpvoid CallGlobal(const Common::String &functionName) {
	// Call desired function on current SheepScript.
	// Gotta grab the current SheepScript from current thread's context.
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	if (currentThread != nullptr && currentThread->mContext != nullptr) {
		SheepScript *sheep = currentThread->mContext->mSheepScript;
		if (sheep != nullptr) {
			// Call desired function on this SheepScript.
			if (!functionName.empty() && functionName.lastChar() != '$') {
				gSheepManager->Execute(sheep, functionName + "$", AddWait(), gLayerManager->GetBottomLayerName());
			} else {
				gSheepManager->Execute(sheep, functionName, AddWait(), gLayerManager->GetBottomLayerName());
			}
		}
	}
	return 0;
}
RegFunc1(CallGlobal, void, string, WAITABLE, REL_FUNC);

shpvoid CallGlobalSheep(const Common::String &sheepFileName, const Common::String &functionName) {
	SheepScript *script = gAssetManager->LoadAsset<SheepScript>(sheepFileName, AssetScope::Scene);
	if (script == nullptr) {
		ExecError();
		return 0;
	}

	// Call desired function on desired SheepScript.
	if (!functionName.empty() && functionName.lastChar() != '$') {
		// Make sure function name has the '$' suffix.
		// Some GK3 data files do this, some don't!
		gSheepManager->Execute(script, functionName + "$", AddWait(), gLayerManager->GetBottomLayerName());
	} else {
		gSheepManager->Execute(script, functionName, AddWait(), gLayerManager->GetBottomLayerName());
	}
	return 0;
}
RegFunc2(CallGlobalSheep, void, string, string, WAITABLE, REL_FUNC);

Common::String GetCurrentSheepFunction() {
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	return currentThread != nullptr ? currentThread->mFunctionName : "";
}
RegFunc0(GetCurrentSheepFunction, string, IMMEDIATE, REL_FUNC);

Common::String GetCurrentSheepName() {
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	if (currentThread != nullptr && currentThread->mContext != nullptr) {
		// Specifically, return name with no extension.
		return currentThread->mContext->mSheepScript->GetNameNoExtension();
	}
	return "";
}
RegFunc0(GetCurrentSheepName, string, IMMEDIATE, REL_FUNC);

shpvoid SetGlobalSheep() {
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	if (currentThread != nullptr) {
		// Attach current sheep to global layer.
		// Means sheep stays active even when adding new game layers or changing scenes.
		currentThread->mTag = gLayerManager->GetBottomLayerName();
	}
	return 0;
}
RegFunc0(SetGlobalSheep, void, IMMEDIATE, REL_FUNC);

shpvoid SetTopSheep() {
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	if (currentThread != nullptr) {
		// Attach current sheep to top layer.
		// Sheep will stop on scene change.
		currentThread->mTag = gLayerManager->GetTopLayerName();
	}
	return 0;
}
RegFunc0(SetTopSheep, void, IMMEDIATE, REL_FUNC);

// NukeAllSheep
// NukeSheep

shpvoid DumpSheepEngine() {
	// TODO;
	return 0;
}
RegFunc0(DumpSheepEngine, void, IMMEDIATE, DEV_FUNC);

void LinkSheepAPI_Actors();
void LinkSheepAPI_Animation();
void LinkSheepAPI_Assets();
void LinkSheepAPI_Camera();
void LinkSheepAPI_Debug();
void LinkSheepAPI_Dialogue();
void LinkSheepAPI_GK3();
void LinkSheepAPI_GameLogic();
void LinkSheepAPI_Inventory();
void LinkSheepAPI_LocTime();
void LinkSheepAPI_Rendering();
void LinkSheepAPI_Reports();
void LinkSheepAPI_Scene();
void LinkSheepAPI_Sound();

void LinkSheepAPI() {
	static bool linked = false;
	if (linked) {
		return;
	}
	linked = true;

	Call_Register();
	CallDefaultSheep_Register();
	CallSheep_Register();
	CallGlobal_Register();
	CallGlobalSheep_Register();
	GetCurrentSheepFunction_Register();
	GetCurrentSheepName_Register();
	SetGlobalSheep_Register();
	SetTopSheep_Register();
	DumpSheepEngine_Register();

	LinkSheepAPI_Actors();
	LinkSheepAPI_Animation();
	LinkSheepAPI_Assets();
	LinkSheepAPI_Camera();
	LinkSheepAPI_Debug();
	LinkSheepAPI_Dialogue();
	LinkSheepAPI_GK3();
	LinkSheepAPI_GameLogic();
	LinkSheepAPI_Inventory();
	LinkSheepAPI_LocTime();
	LinkSheepAPI_Rendering();
	LinkSheepAPI_Reports();
	LinkSheepAPI_Scene();
	LinkSheepAPI_Sound();
}

} // namespace GK3
