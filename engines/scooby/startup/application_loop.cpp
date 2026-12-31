/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#include "scooby/startup/application_loop.h"

#include "graphics/framelimiter.h"
#include "scooby/runtime/save_game_data.h"
#include "scooby/runtime/session_controller.h"
#include "scooby/scooby.h"
#include "scooby/sound/gems_audio.h"
#include "scooby/startup/intro_sequence.h"

namespace Scooby {

void ApplicationLoop::run() {
	while (!g_engine->shouldQuit()) {
		 _state = RuntimeState{};
		DeterministicRandom random;
		initializeRuntimeState(_state, random);
		gemsInit();
		_state.resumeAudioCommand = 0x2F;
		gemsStartSong(_state.resumeAudioCommand);
		Graphics::FrameLimiter limiter(g_system, kFramesPerSecond); // NTSC - 60Hz
		if (!_state._saveGameData.shouldLoadGameData) {
			IntroSequence intro(_rom, _scene);
			// Managed-only mouse support: no pointer during the title intro (mouse.h, Mode::Intro).
			MouseModeScope mouseMode(_input.mouse(), MouseInput::Mode::Intro);
			while (!g_engine->shouldQuit() && !intro.isComplete()) {
				limiter.delayBeforeSwap();
				if (_input.isIntroSkipPressed()) {
					intro.skipCurrentStep();
				} else {
					intro.advanceFrame();
				}

				_scene.render(_frame);
				_frame.present();
				limiter.startFrame();
			}
		}

		if (g_engine->shouldQuit()) {
			return;
		}

		SessionController session(_rom, _scene, _frame, _input, limiter, _state, random);
		_scene.setInterfaceScroll(0);
		if (session.runGame() == SessionExit::HostClosed) {
			return;
		}
	}
}

Common::Error ApplicationLoop::syncGame(Common::Serializer &s) {
	// Managed-only save games: the complete persistent world (runtime/save_game_data.h).
	if (s.isLoading()) {
		SaveGameData loaded;
		if (!loaded.sync(s)) {
			return Common::Error(Common::kReadingFailed, "Incompatible or damaged Scooby-Doo Mystery save");
		}

		// The running session sees the flag and restarts; initializeRuntimeState then hands the data over.
		_loadGameData = loaded;
		_loadGameData.shouldLoadGameData = true;
		_state._saveGameData.shouldLoadGameData = true;
		debug(1, "Scooby: loaded save for episode %d, room %d", _loadGameData.episodeIdx, _loadGameData.roomId);
	} else {
		SaveGameData snapshot;
		snapshot.capture(_state);
		if (!snapshot.sync(s)) {
			return Common::Error(Common::kWritingFailed);
		}

		debug(1, "Scooby: saved episode %d, room %d", snapshot.episodeIdx, snapshot.roomId);
	}

	return Common::kNoError;
}

void ApplicationLoop::initializeRuntimeState(RuntimeState &state,
											 DeterministicRandom &random) {
	state.episodeIndex = 0;
	random.initializeStartupSeed();

	(void)random.scaleNextRandomValue(0);

	state.initializationFlags = 0;

	// Native control then falls through to the separately recovered ResetRuntimeState entry at
	// 0x0000A27A.
	state.resetRuntimeState(_rom);

	if (_loadGameData.shouldLoadGameData) {
		state._saveGameData = _loadGameData;
		_loadGameData.shouldLoadGameData = false;
	}
}
} // namespace Scooby
