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

// A helper class for showing/hiding various GK3 UIs.
//
#ifndef GK3_GK3_UI_GK3UI_H
#define GK3_GK3_UI_GK3UI_H

#include "gk3/Engine/Util/Function.h"
#include "common/str.h"

#include "gk3/Engine/Video/VideoPlayer.h"

namespace GK3 {

class BinocsOverlay;
class CaptionsOverlay;
class ConfirmPopup;
class DeathScreen;
class DrivingScreen;
class FingerprintScreen;
class GPSOverlay;
class HelpScreen;
class Layer;
class PauseScreen;
class ProgressBar;
class QuitPopup;
class SaveLoadScreen;
class SceneTransitioner;
class Sidney;
class Timeblock;
class TimeblockScreen;
class TitleScreen;
class VideoPlayer;

class GK3UI {
public:
	// Forgets all screens (call after all actors have been deleted).
	void Reset();

	void ShowTitleScreen();
	void HideTitleScreen();

	void ShowTimeblockScreen(const Timeblock &timeblock, float timer, bool loadingSave, const Function<void()> &callback);
	void ShowDeathScreen();
	void ShowFinishedScreen();

	void ShowSaveScreen();
	void ShowLoadScreen();

	ProgressBar *ShowGenericProgressBar();
	ProgressBar *ShowSaveProgressBar();
	ProgressBar *ShowLoadProgressBar();
	void SetProgressBarProgress(float fraction);
	void HideProgressBar();

	void ShowPauseScreen();
	void ShowHelpScreen();
	void ShowQuitPopup();
	void ShowConfirmPopup(const Common::String &message, const Function<void(bool)> &callback);

	void ShowSceneTransitioner();
	void HideSceneTransitioner();

	void AddCaption(const Common::String &caption, const Common::String &speaker = "NOTLISTED");
	void FinishCaption(float delay = 1.0f);
	void HideAllCaptions();

	void ShowDrivingScreen(int followState = 0);
	bool FollowingOnDrivingScreen();
	bool IsOnDrivingScreen();
	void FlashDrivingScreenLocation(const Common::String &locationCode);

	Sidney *GetSidney();
	void ShowSidney();

	void ShowFingerprintInterface(const Common::String &nounName);
	void ShowBinocsOverlay();

	void ShowGPSOverlay();
	void HideGPSOverlay();

	VideoPlayer *GetVideoPlayer();

	// Unlike GetVideoPlayer, never creates the player.
	VideoPlayer *GetExistingVideoPlayer() const { return mVideoPlayer; }

	bool IsAnyKeyPressedOutsideTextInput();
	bool CanExitScreen(const Layer &layer);

	bool IsOnExitableScreen() const;
	void ExitCurrentScreen();
	void HideAllScreens();

private:
	TitleScreen *mTitleScreen = nullptr;

	TimeblockScreen *mTimeblockScreen = nullptr;
	DeathScreen *mDeathScreen = nullptr;

	SaveLoadScreen *mSaveLoadScreen = nullptr;

	ProgressBar *mProgressBar = nullptr;

	PauseScreen *mPauseScreen = nullptr;
	HelpScreen *mHelpScreen = nullptr;
	QuitPopup *mQuitPopup = nullptr;
	ConfirmPopup *mConfirmPopup = nullptr;

	SceneTransitioner *mSceneTransitioner = nullptr;

	CaptionsOverlay *mCaptionsOverlay = nullptr;

	DrivingScreen *mDrivingScreen = nullptr;

	Sidney *mSidney = nullptr;

	FingerprintScreen *mFingerprintScreen = nullptr;
	BinocsOverlay *mBinocsOverlay = nullptr;
	GPSOverlay *mGPSOverlay = nullptr;

	VideoPlayer *mVideoPlayer = nullptr;
};

extern GK3UI *gGK3UI;

} // namespace GK3

#endif
