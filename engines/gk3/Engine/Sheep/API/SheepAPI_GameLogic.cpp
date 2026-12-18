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

#include "gk3/Engine/Sheep/API/SheepAPI_GameLogic.h"

#include "gk3/GK3/Actions/ActionBar.h"
#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/GameTimers.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/Engine/Math/Random.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Util/Timers.h"
#include "gk3/GK3/Actions/VerbManager.h"

namespace GK3 {

int GetScore() {
	return gGameProgress->GetScore();
}
RegFunc0(GetScore, int, IMMEDIATE, REL_FUNC);

shpvoid IncreaseScore(int value) {
	gGameProgress->IncreaseScore(value);
	return 0;
}
RegFunc1(IncreaseScore, void, int, IMMEDIATE, REL_FUNC);

shpvoid SetScore(int score) {
	gGameProgress->SetScore(score);
	return 0;
}
RegFunc1(SetScore, void, int, IMMEDIATE, DEV_FUNC);

shpvoid ChangeScore(const Common::String &scoreValue) {
	gGameProgress->ChangeScore(scoreValue);
	return 0;
}
RegFunc1(ChangeScore, void, string, IMMEDIATE, REL_FUNC);

int GetFlag(const Common::String &flagName) {
	return gGameProgress->GetFlag(flagName);
}
RegFunc1(GetFlag, int, string, IMMEDIATE, REL_FUNC);

/*
int GetFlagInt(int flagEnum)
{
	// This function gets a flag, not by name, but by internal integer value.
	// I'm a bit unclear how any Sheep caller would know this value, and how this value would be persistant across runs of the game...
	return 0;
}
RegFunc1(GetFlagInt, int, int, IMMEDIATE, REL_FUNC);
*/

shpvoid SetFlag(const Common::String &flagName) {
	gGameProgress->SetFlag(flagName);
	return 0;
}
RegFunc1(SetFlag, void, string, IMMEDIATE, REL_FUNC);

shpvoid ClearFlag(const Common::String &flagName) {
	gGameProgress->ClearFlag(flagName);
	return 0;
}
RegFunc1(ClearFlag, void, string, IMMEDIATE, REL_FUNC);

shpvoid DumpFlags() {
	gGameProgress->DumpFlags();
	return 0;
}
RegFunc0(DumpFlags, void, IMMEDIATE, DEV_FUNC);

int GetGameVariableInt(const Common::String &varName) {
	return gGameProgress->GetGameVariable(varName);
}
RegFunc1(GetGameVariableInt, int, string, IMMEDIATE, REL_FUNC);

shpvoid IncGameVariableInt(const Common::String &varName) {
	gGameProgress->IncGameVariable(varName);
	return 0;
}
RegFunc1(IncGameVariableInt, void, string, IMMEDIATE, REL_FUNC);

shpvoid SetGameVariableInt(const Common::String &varName, int value) {
	gGameProgress->SetGameVariable(varName, value);
	return 0;
}
RegFunc2(SetGameVariableInt, void, string, int, IMMEDIATE, REL_FUNC);

int GetNounVerbCount(const Common::String &noun, const Common::String &verb) {
	return gGameProgress->GetNounVerbCount(noun, verb);
}
RegFunc2(GetNounVerbCount, int, string, string, IMMEDIATE, REL_FUNC);

int GetNounVerbCountInt(int nounEnum, int verbEnum) {
	return GetNounVerbCount(gActionManager->GetNoun(nounEnum),
							gActionManager->GetVerb(verbEnum));
}
RegFunc2(GetNounVerbCountInt, int, int, int, IMMEDIATE, REL_FUNC);

shpvoid IncNounVerbCount(const Common::String &noun, const Common::String &verb) {
	// TODO: Throw an error if the given noun corresponds to a "Topic".
	gGameProgress->IncNounVerbCount(noun, verb);
	return 0;
}
RegFunc2(IncNounVerbCount, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid IncNounVerbCountBoth(const Common::String &noun, const Common::String &verb) {
	// TODO: Throw an error if the given noun corresponds to a "Topic".
	gGameProgress->IncNounVerbCount("Gabriel", noun, verb);
	gGameProgress->IncNounVerbCount("Grace", noun, verb);
	return 0;
}
RegFunc2(IncNounVerbCountBoth, void, string, string, IMMEDIATE, REL_FUNC);

shpvoid SetNounVerbCount(const Common::String &noun, const Common::String &verb, int count) {
	// TODO: Throw an error if the given noun corresponds to a "Topic".
	gGameProgress->SetNounVerbCount(noun, verb, count);
	return 0;
}
RegFunc3(SetNounVerbCount, void, string, string, int, IMMEDIATE, REL_FUNC);

shpvoid SetNounVerbCountBoth(const Common::String &noun, const Common::String &verb, int count) {
	// TODO: Throw an error if the given noun corresponds to a "Topic".
	gGameProgress->SetNounVerbCount("Gabriel", noun, verb, count);
	gGameProgress->SetNounVerbCount("Grace", noun, verb, count);
	return 0;
}
RegFunc3(SetNounVerbCountBoth, void, string, string, int, IMMEDIATE, REL_FUNC);

shpvoid TriggerNounVerb(const Common::String &noun, const Common::String &verb) {
	// TODO: Validate noun or throw error.
	// TODO: Validate verb or throw error.
	bool success = gActionManager->ExecuteAction(noun, verb);
	if (!success) {
		gReportManager->Log("Error", "Error: unable to trigger noun-verb combination " + noun + ":" + verb);
	}
	return 0;
}
RegFunc2(TriggerNounVerb, void, string, string, IMMEDIATE, DEV_FUNC);

int GetTopicCount(const Common::String &noun, const Common::String &verb) {
	// TODO: Validate noun. Must be a valid noun. Seems to include any scene nouns, inventory nouns, actor nouns.
	if (!gVerbManager->IsTopic(verb)) {
		gReportManager->Log("Error", "Error: '" + verb + " is not a valid verb name.");
		return 0;
	}
	return gGameProgress->GetTopicCount(noun, verb);
}
RegFunc2(GetTopicCount, int, string, string, IMMEDIATE, REL_FUNC);

int GetTopicCountInt(int nounEnum, int verbEnum) {
	Common::String noun = gActionManager->GetNoun(nounEnum);
	Common::String verb = gActionManager->GetVerb(verbEnum);
	return GetTopicCount(noun, verb);
}
RegFunc2(GetTopicCountInt, int, int, int, IMMEDIATE, REL_FUNC);

int HasTopicsLeft(const Common::String &noun) {
	// TODO: Validate noun.
	bool hasTopics = gActionManager->HasTopicsLeft(noun);
	return hasTopics ? 1 : 0;
}
RegFunc1(HasTopicsLeft, int, string, IMMEDIATE, REL_FUNC);

shpvoid SetTopicCount(Common::String noun, Common::String verb, int count) {
	// TODO: Validate noun or report error.
	// TODO: Validate verb or report error.
	gGameProgress->SetTopicCount(noun, verb, count);
	return 0;
}
RegFunc3(SetTopicCount, void, string, string, int, IMMEDIATE, DEV_FUNC);

int GetChatCount(const Common::String &noun) {
	return gGameProgress->GetChatCount(noun);
}
RegFunc1(GetChatCount, int, string, IMMEDIATE, REL_FUNC);

int GetChatCountInt(int nounEnum) {
	return GetChatCount(gActionManager->GetNoun(nounEnum));
}
RegFunc1(GetChatCountInt, int, int, IMMEDIATE, REL_FUNC);

shpvoid SetChatCount(Common::String noun, int count) {
	gGameProgress->SetChatCount(noun, count);
	return 0;
}
RegFunc2(SetChatCount, void, string, int, IMMEDIATE, DEV_FUNC);

shpvoid SetVerbModal(int modalState) {
	gActionManager->GetActionBar()->SetAllowDismiss(modalState == 0);
	return 0;
}
RegFunc1(SetVerbModal, void, int, IMMEDIATE, REL_FUNC);

shpvoid StartVerbCancel() {
	gActionManager->GetActionBar()->SetAllowCancel(true);
	return 0;
}
RegFunc0(StartVerbCancel, void, IMMEDIATE, REL_FUNC);

shpvoid StopVerbCancel() {
	gActionManager->GetActionBar()->SetAllowCancel(false);
	return 0;
}
RegFunc0(StopVerbCancel, void, IMMEDIATE, REL_FUNC);

shpvoid SetGameTimer(const Common::String &noun, const Common::String &verb, int milliseconds) {
	GameTimers::Set(noun, verb, milliseconds * 0.001f);
	return 0;
}
RegFunc3(SetGameTimer, void, string, string, int, IMMEDIATE, REL_FUNC);

shpvoid SetTimerMs(int milliseconds) {
	// Should throw error if not waited upon!
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	if (!currentThread->mInWaitBlock) {
		gReportManager->Log("Warning", "No point setting a timer if you don't wait for it to finish. " +
										   Common::String::format("%d", milliseconds) + " millisecond timer request ignored.");
		ExecError();
	} else {
		Timers::AddTimerMilliseconds(static_cast<unsigned int>(milliseconds), currentThread->AddWait());
	}
	return 0;
}
RegFunc1(SetTimerMs, void, int, WAITABLE, REL_FUNC);

shpvoid SetTimerSeconds(float seconds) {
	// Should throw error if not waited upon!
	SheepThread *currentThread = gSheepManager->GetCurrentThread();
	if (!currentThread->mInWaitBlock) {
		gReportManager->Log("Warning", "No point setting a timer if you don't wait for it to finish. " +
										   Common::String::format("%f", seconds) + " second timer request ignored.");
		ExecError();
	} else {
		Timers::AddTimerSeconds(seconds, currentThread->AddWait());
	}
	return 0;
}
RegFunc1(SetTimerSeconds, void, float, WAITABLE, REL_FUNC);

float GetTimeMultiplier() {
	return GEngine::Instance()->GetTimeMultiplier();
}
RegFunc0(GetTimeMultiplier, float, IMMEDIATE, REL_FUNC);

shpvoid SetTimeMultiplier(float multiplier) {
	GEngine::Instance()->SetTimeMultiplier(multiplier);
	return 0;
}
RegFunc1(SetTimeMultiplier, void, float, IMMEDIATE, REL_FUNC);

float GetRandomFloat(float lower, float upper) {
	return Random::Range(lower, upper);
}
RegFunc2(GetRandomFloat, float, float, float, IMMEDIATE, REL_FUNC);

int GetRandomInt(int lower, int upper) {
	// Both upper and lower are inclusive, according to docs.
	// So, add one to upper since our range function is upper-exclusive.
	return Random::Range(lower, upper + 1);
}
RegFunc2(GetRandomInt, int, int, int, IMMEDIATE, REL_FUNC);

void LinkSheepAPI_GameLogic() {
	GetScore_Register();
	IncreaseScore_Register();
	SetScore_Register();
	ChangeScore_Register();
	GetFlag_Register();
	SetFlag_Register();
	ClearFlag_Register();
	DumpFlags_Register();
	GetGameVariableInt_Register();
	IncGameVariableInt_Register();
	SetGameVariableInt_Register();
	GetNounVerbCount_Register();
	GetNounVerbCountInt_Register();
	IncNounVerbCount_Register();
	IncNounVerbCountBoth_Register();
	SetNounVerbCount_Register();
	SetNounVerbCountBoth_Register();
	TriggerNounVerb_Register();
	GetTopicCount_Register();
	GetTopicCountInt_Register();
	HasTopicsLeft_Register();
	SetTopicCount_Register();
	GetChatCount_Register();
	GetChatCountInt_Register();
	SetChatCount_Register();
	SetVerbModal_Register();
	StartVerbCancel_Register();
	StopVerbCancel_Register();
	SetGameTimer_Register();
	SetTimerMs_Register();
	SetTimerSeconds_Register();
	GetTimeMultiplier_Register();
	SetTimeMultiplier_Register();
	GetRandomFloat_Register();
	GetRandomInt_Register();
}

} // namespace GK3
