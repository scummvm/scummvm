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

// The "main" engine class. This is created by main() and handles
// init, running the game loop, shutdown, and some coordination between systems.
//
#ifndef GK3_ENGINE_GENGINE_H
#define GK3_ENGINE_GENGINE_H

#include "common/error.h"
#include "graphics/framelimiter.h"

#include "gk3/Engine/Util/Timers.h"

namespace GK3 {

class PersistState;

class GEngine {
public:
	static GEngine *Instance() { return sInstance; }

	GEngine();
	~GEngine();

	// On failure, the returned error is meant to be returned from the ScummVM engine's run().
	// Shutdown must still be called afterwards.
	Common::Error Initialize();
	void Shutdown();
	void Run();

	// Quits ScummVM (not only this game), like quitting from the original game's menus quits the application.
	void Quit();

	uint32_t GetFrameNumber() const { return mFrameNumber; }

	void SetTimeMultiplier(float multiplier) { mTimeMultiplier = multiplier; }
	float GetTimeMultiplier() const { return mTimeMultiplier; }

	void UpdateGameWorld(float deltaTime);

	// GK-specific stuff here
	void StartGame() const;
	bool IsDemoMode() const { return mDemoMode; }
	void SetAllowInteractDuringActions(bool allow) { mAllowInteractDuringActions = allow; }

	void OnPersist(PersistState &ps);

private:
	// Only one instance of GEngine can exist.
	static GEngine *sInstance;

	// What Initialize completed, so Shutdown only tears down that.
	bool mAssetsInitialized = false;
	bool mRendererInitialized = false;
	bool mAudioInitialized = false;
	bool mInitialized = false;

	// Tracks what frame the game is on. First full frame execution is frame 0.
	// Assuming 60FPS, it would take ~800 days for this value to wrap. Not too concerning.
	uint32_t mFrameNumber = 0;

	// Throttles the frame rate (unless vsync does it) and tells us how much time has passed each frame.
	Graphics::FrameLimiter mFrameLimiter;

	// A multiplier to affect how fast the game updates compared to realtime.
	// Less than 1 makes the game run slower than realtime, more than 1 makes it run faster than realtime.
	float mTimeMultiplier = 1.0f;

	// If true, the game runs as the "demo" version of the game.
	bool mDemoMode = false;

	// If true, interacting is allowed during actions.
	// Typically this isn't allowed, but it's overridden for the settings menu.
	bool mAllowInteractDuringActions = false;

	void InitReportStreams();
	Common::Error InitAssetManager();

	void ShowOpeningMovies();
	void ShowTitleScreen();

	void ProcessInput();
	void Update();
	void GenerateOutputs();
};

} // namespace GK3

#endif
