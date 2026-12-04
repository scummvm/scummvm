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

// Tracks game progress/logic variables and the state of the player
// throughout the game. Keeps track of thinks like current/last location/time,
// flag states, game logic variable states, noun/verb counts, etc.
//
#ifndef GK3_GK3_GAMEPROGRESS_H
#define GK3_GK3_GAMEPROGRESS_H

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"

#include "gk3/Engine/Util/FlagSet.h"
#include "gk3/Engine/Persistence/PersistState.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/GK3/Timeblock.h"

namespace GK3 {

class GameProgress {
public:
	void Init();

	// Score Tracking
	int GetMaxScore() const { return mMaxScore; }
	int GetScore() const { return mScore; }
	void SetScore(int score);
	void IncreaseScore(int points);
	void ChangeScore(const Common::String &scoreName);
	bool ObtainedScore(const Common::String &scoreName);

	// Timeblock
	const Timeblock &GetTimeblock() const { return mTimeblock; }
	void SetTimeblock(const Timeblock &timeblock);

	const Timeblock &GetLastTimeblock() const { return mLastTimeblock; }
	Common::String GetTimeblockDisplayName() const;
	Common::String GetTimeblockDisplayName(const Common::String &timeblockStr) const;

	void EndCurrentTimeblock(const Function<void()> &callback);
	void StartTimeblock(const Timeblock &timeblock, bool loadingSave, const Function<void()> &callback);
	bool IsChangingTimeblock() const { return mChangingTimeblock; }

	// Flags
	bool GetFlag(const Common::String &flagName) const { return mGameFlags.Get(flagName); }
	void SetFlag(const Common::String &flagName) { mGameFlags.Set(flagName); }
	void ClearFlag(const Common::String &flagName) { mGameFlags.Clear(flagName); }
	void DumpFlags() const { mGameFlags.Dump("game"); }

	// Game Variables
	int GetGameVariable(const Common::String &varName) const;
	void SetGameVariable(const Common::String &varName, int value);
	void IncGameVariable(const Common::String &varName);

	// Chat Counts
	int GetChatCount(const Common::String &noun) const;
	void SetChatCount(const Common::String &, int count);
	void IncChatCount(const Common::String &noun);

	// Topic Counts
	int GetTopicCount(const Common::String &noun, const Common::String &topic) const;
	int GetTopicCount(const Common::String &actor, const Common::String &noun, const Common::String &topic) const;
	void SetTopicCount(const Common::String &noun, const Common::String &topic, int count);
	void SetTopicCount(const Common::String &actor, const Common::String &noun, const Common::String &topic, int count);
	void IncTopicCount(const Common::String &noun, const Common::String &topic);
	void IncTopicCount(const Common::String &actor, const Common::String &noun, const Common::String &topic);

	// Noun/Verb Counts
	int GetNounVerbCount(const Common::String &noun, const Common::String &verb) const;
	int GetNounVerbCount(const Common::String &actor, const Common::String &noun, const Common::String &verb) const;
	void SetNounVerbCount(const Common::String &noun, const Common::String &verb, int count);
	void SetNounVerbCount(const Common::String &actor, const Common::String &noun, const Common::String &verb, int count);
	void IncNounVerbCount(const Common::String &noun, const Common::String &verb);
	void IncNounVerbCount(const Common::String &actor, const Common::String &noun, const Common::String &verb);

	void OnPersist(PersistState &ps);

private:
	// Score tracking.
	int mMaxScore = 965;
	int mScore = 0;

	// Maps a score change label (e.g. e_110a_r25_tape) to the number of points gained.
	string_map_ci<int> mScoreEvents;

	// Tracks which score events the player has already triggered.
	string_map_ci<bool> mScoreEventFlags;

	// Current and last time blocks.
	Timeblock mTimeblock;
	Timeblock mLastTimeblock;

	// If true, we are currently changing timeblocks.
	bool mChangingTimeblock = false;

	// General-use true/false flags for game logic.
	FlagSet mGameFlags;

	// Tracks the number of times the player has chatted with a noun.
	string_map_ci<int> mChatCounts;

	// Maps noun/topic combos to a count value.
	// Tracks the number of times we've talked to a noun about a topic.
	string_map_ci<int> mTopicCounts;

	// Maps noun/verb to a count value.
	// Tracks the number of times we've triggered a verb on a noun.
	string_map_ci<int> mNounVerbCounts;

	// Maps a variable name to an integer value.
	// For general game logic variables.
	string_map_ci<int> mGameVariables;
};

extern GameProgress *gGameProgress;

} // namespace GK3

#endif
