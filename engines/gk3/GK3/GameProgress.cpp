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

#include "gk3/GK3/GameProgress.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Config.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/GK3/LocationManager.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/GK3/UI/Sidney/Sidney.h"
#include "gk3/GK3/UI/StatusOverlay.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/GK3/VideoHelper.h"

namespace GK3 {

GameProgress *gGameProgress = nullptr;

void GameProgress::Init() {
	// Parse valid score events (and score amount) into map of score events.
	TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("Scores.txt", AssetScope::Manual);
	IniReader parser(textFile->GetText(), textFile->GetTextLength());
	IniSection section;
	while (parser.ReadNextSection(section)) {
		for (auto &line : section.lines) {
			for (auto &entry : line.entries) {
				int score = entry.GetValueAsInt();
				mScoreEvents[entry.key] = score;
			}
		}
	}
	delete textFile;

	// Load max score from config file.
	Config *config = gAssetManager->LoadAsset<Config>("GAME.CFG");
	if (config != nullptr) {
		mMaxScore = config->GetInt("Logic", "Max Score", mMaxScore);
	}
}

void GameProgress::SetScore(int score) {
	mScore = CLIP(score, 0, mMaxScore);
}

void GameProgress::IncreaseScore(int points) {
	SetScore(mScore + points);
}

void GameProgress::ChangeScore(const Common::String &scoreName) {
	// Make sure it is a valid score name.
	auto validEventsIt = mScoreEvents.find(scoreName);
	if (validEventsIt == mScoreEvents.end()) {
		gReportManager->Log("Error", Common::String::format("Illegal score name (%s)", scoreName.c_str()));
		return;
	}

	// If we haven't already gotten this score event, we can now get it.
	auto achievedEventsIt = mScoreEventFlags.find(scoreName);
	if (achievedEventsIt == mScoreEventFlags.end()) {
		// Flag that we've achieved this one.
		mScoreEventFlags[scoreName] = true;

		// Give the points.
		IncreaseScore(validEventsIt->_value);

		// Refresh status overlay to show updated point count.
		Scene *scene = gSceneManager->GetScene();
		if (scene != nullptr) {
			StatusOverlay *statusOverlay = scene->GetStatusOverlay();
			if (statusOverlay != nullptr) {
				statusOverlay->Refresh();
			}
		}
	}
}

bool GameProgress::ObtainedScore(const Common::String &scoreName) {
	return mScoreEventFlags.find(scoreName) != mScoreEventFlags.end();
}

void GameProgress::SetTimeblock(const Timeblock &timeblock) {
	mLastTimeblock = mTimeblock;
	mTimeblock = timeblock;

	// Chat counts are reset on time block change.
	mChatCounts.clear();
}

Common::String GameProgress::GetTimeblockDisplayName() const {
	return GetTimeblockDisplayName(mTimeblock.ToString());
}

Common::String GameProgress::GetTimeblockDisplayName(const Common::String &timeblockStr) const {
	// Keys for timeblocks are in form "Day110A".
	return gLocalizer->GetText("Day" + timeblockStr);
}

void GameProgress::EndCurrentTimeblock(const Function<void()> &callback) {
	// Report that a timeblock change IS occurring (though it hasn't fully happened yet).
	mChangingTimeblock = true;

	// Unload the current scene.
	gSceneManager->UnloadScene([this, callback]() {
		// Play ending movie (if any) for the timeblock we are leaving.
		VideoHelper::PlayVideoWithCaptions(mTimeblock.ToString() + "end", [callback]() {
			// That's it - timeblock is over.
			if (callback != nullptr) {
				callback();
			}
		});
	});
}

void GameProgress::StartTimeblock(const Timeblock &timeblock, bool loadingSave, const Function<void()> &callback) {
	// Change time to new timeblock.
	SetTimeblock(timeblock);

	// Make sure video player is hidden.
	gGK3UI->GetVideoPlayer()->Hide();

	// Show timeblock screen.
	gGK3UI->ShowTimeblockScreen(timeblock, 0.0f, loadingSave, [this, timeblock, callback]() {
		// Show beginning movie (if any) for the new timeblock.
		VideoHelper::PlayVideoWithCaptions(timeblock.ToString() + "begin", [this, callback]() {
			// HACK: If Sidney is still up, make sure it is hidden at this point.
			// Just set active to false (don't call "Hide") because we don't want scene change behavior.
			// This is mainly done here to improve presentation when a timeblock ends while Sidney is up.
			// If we hide Sidney earlier, you often get an ugly single frame of the 3D scene before a video or UI displays.
			gGK3UI->GetSidney()->SetActive(false);

			// Reload our current location in the new timeblock.
			gSceneManager->LoadScene(gLocationManager->GetLocation());

			// Done changing timeblock.
			mChangingTimeblock = false;

			// Notify waitable 'cause we are done here.
			if (callback != nullptr) {
				callback();
			}
		});
	});
}

int GameProgress::GetGameVariable(const Common::String &varName) const {
	auto it = mGameVariables.find(varName);
	if (it != mGameVariables.end()) {
		return it->_value;
	}
	return 0;
}

void GameProgress::SetGameVariable(const Common::String &varName, int value) {
	mGameVariables[varName] = value;
}

void GameProgress::IncGameVariable(const Common::String &varName) {
	++mGameVariables[varName];
}

int GameProgress::GetChatCount(const Common::String &noun) const {
	auto it = mChatCounts.find(noun);
	if (it != mChatCounts.end()) {
		return it->_value;
	}
	return 0;
}

void GameProgress::SetChatCount(const Common::String &noun, int count) {
	mChatCounts[noun] = count;
}

void GameProgress::IncChatCount(const Common::String &noun) {
	++mChatCounts[noun];
}

int GameProgress::GetTopicCount(const Common::String &noun, const Common::String &topic) const {
	return GetTopicCount(Scene::GetEgoName(), noun, topic);
}

int GameProgress::GetTopicCount(const Common::String &actor, const Common::String &noun, const Common::String &topic) const {
	// Find and return, or return default.
	auto it = mTopicCounts.find(actor + noun + topic);
	if (it != mTopicCounts.end()) {
		return it->_value;
	}
	return 0;
}

void GameProgress::SetTopicCount(const Common::String &noun, const Common::String &topic, int count) {
	SetTopicCount(Scene::GetEgoName(), noun, topic, count);
}

void GameProgress::SetTopicCount(const Common::String &actor, const Common::String &noun, const Common::String &topic, int count) {
	mTopicCounts[actor + noun + topic] = count;
}

void GameProgress::IncTopicCount(const Common::String &noun, const Common::String &topic) {
	IncTopicCount(Scene::GetEgoName(), noun, topic);
}

void GameProgress::IncTopicCount(const Common::String &actor, const Common::String &noun, const Common::String &topic) {
	++mTopicCounts[actor + noun + topic];
}

int GameProgress::GetNounVerbCount(const Common::String &noun, const Common::String &verb) const {
	return GetNounVerbCount(Scene::GetEgoName(), noun, verb);
}

int GameProgress::GetNounVerbCount(const Common::String &actor, const Common::String &noun, const Common::String &verb) const {
	// Find and return, or return default.
	auto it = mNounVerbCounts.find(actor + noun + verb);
	if (it != mNounVerbCounts.end()) {
		return it->_value;
	}
	return 0;
}

void GameProgress::SetNounVerbCount(const Common::String &noun, const Common::String &verb, int count) {
	SetNounVerbCount(Scene::GetEgoName(), noun, verb, count);
}

void GameProgress::SetNounVerbCount(const Common::String &actor, const Common::String &noun, const Common::String &verb, int count) {
	mNounVerbCounts[actor + noun + verb] = count;
}

void GameProgress::IncNounVerbCount(const Common::String &noun, const Common::String &verb) {
	IncNounVerbCount(Scene::GetEgoName(), noun, verb);
}

void GameProgress::IncNounVerbCount(const Common::String &actor, const Common::String &noun, const Common::String &verb) {
	++mNounVerbCounts[actor + noun + verb];
}

void GameProgress::OnPersist(PersistState &ps) {
	ps.Xfer(mMaxScore);
	ps.Xfer(mScore);

	ps.Xfer(mScoreEventFlags);

	mTimeblock.OnPersist(ps);
	mLastTimeblock.OnPersist(ps);

	ps.Xfer(mChangingTimeblock);

	// Because I'm grabbing the flags from inside the FlagSet, auto-generating the variable name doesn't look right...
	// Maybe should just put OnPersist in FlagSet?
	ps.Xfer(mGameFlags.GetFlags());

	ps.Xfer(mChatCounts);
	ps.Xfer(mTopicCounts);
	ps.Xfer(mNounVerbCounts);
	ps.Xfer(mGameVariables);
}

} // namespace GK3
