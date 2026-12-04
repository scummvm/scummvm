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

#include "common/archive.h"
#include "common/fs.h"

#include "gk3/gk3.h"
#include "gk3/console.h"
#include "gk3/Engine/Audio/AudioManager.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/Engine/GlobalState.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/Engine/Video/VideoPlayer.h"
#include "gk3/GK3/UI/GK3UI.h"

namespace GK3 {

GK3Engine *g_engine = nullptr;

GK3Engine::GK3Engine(OSystem *syst, const ADGameDescription *gameDesc) : Engine(syst), _gameDescription(gameDesc) {
	g_engine = this;

	// The debugger is owned by the base Engine, which deletes it.
	_console = new Console();
	setDebugger(_console);
}

GK3Engine::~GK3Engine() {
	delete _gengine;
	g_engine = nullptr;
}

bool GK3Engine::hasFeature(EngineFeature f) const {
	return f == kSupportsArbitraryResolutions ||
		   f == kSupportsReturnToLauncher ||
		   f == kSupportsLoadingDuringRuntime ||
		   f == kSupportsSavingDuringRuntime ||
		   f == kSupportsChangingOptionsDuringRuntime;
}

void GK3Engine::initializePath(const Common::FSNode &gamePath) {
	Engine::initializePath(gamePath);

	// The original install keeps the game data (barns, movies) in a "Data" subdirectory.
	SearchMan.addSubDirectoryMatching(gamePath, "data");
}

Common::Error GK3Engine::run() {
	CreateGlobalState();
	_gengine = new GEngine();

	Common::Error error = _gengine->Initialize();
	if (error.getCode() == Common::kNoError)
		_gengine->Run();
	_gengine->Shutdown();
	delete _gengine;
	_gengine = nullptr;

	// Must run before the GL context goes away, so graphics objects can still be destroyed.
	DestroyGlobalState();
	return error;
}

void GK3Engine::syncSoundSettings() {
	gAudioManager->SyncSoundSettings();
}

void GK3Engine::pauseEngineIntern(bool pause) {
	if (pause) {
		gAudioManager->Pause();
	} else {
		gAudioManager->Resume();

		// The engine doesn't see events while paused (ScummVM dialogs, the debugger),
		// so a key released in the meantime would stay "held".
		if (gInputManager != nullptr)
			gInputManager->ReleaseAll();
	}
	if (VideoPlayer *player = gGK3UI->GetExistingVideoPlayer())
		player->Pause(pause);
}

} // End of namespace GK3
