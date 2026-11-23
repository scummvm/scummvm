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

#ifndef SNATCHER_H
#define SNATCHER_H

#include "common/rect.h"
#include "engines/engine.h"
#include "snatcher/detection.h"
#include "snatcher/info.h"

class SnatcherMetaEngine;

namespace Snatcher {

class ActionSequenceHandler;
class CmdQueue;
class FanTranslationHandler;
class FIO;
class GraphicsEngine;
class InputHandler;
class MemAccessHandler;
class ResourcePointer;
class SaveLoadManager;
class ScriptEngine;
class SoundEngine;
class SceneModule;
class UI;

struct GameState;
struct Script;

class SnatcherEngine : public Engine {
friend class CmdQueue;
friend class SaveLoadManager;
public:
	SnatcherEngine(OSystem *system, GameDescription &dsc);
	~SnatcherEngine() override;

	SoundEngine *sound() const { return _snd; }
	GraphicsEngine *gfx() const { return _gfx; }

private:
	// Startup
	Common::Error run() override;
	bool initResource();
	bool initGfx(Common::Platform platform, bool use8BitColorMode);
	bool initSaveLoad();
	bool initSound(Audio::Mixer *mixer, Common::Platform platform, int soundOptions);
	bool initUserInterface(Common::Platform platform);
	bool initScriptEngine();
	void reset();
	void playBootLogoAnimation(GameState &state);

	// Main loop
	bool start();
	void delayUntil(uint32 end);
	void updateMainState(GameState &state);
	void updateModuleState(GameState &state);

	const uint32 _frameLen = (100000 << 14) / (6000000 / 1001);
	uint16 _reset = 0;

	// ConfigManager sync
	void syncSoundSettings() override;
	void applyGameSettings() override;

	bool _updateGameSettings = false;

	// GMM, Save, Load
	void pauseEngineIntern(bool pause) override;
	bool canLoadGameStateCurrently(Common::U32String*) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;

	SaveLoadManager *_saveMan = nullptr;

	// MetaEngine
	bool hasFeature(EngineFeature f) const override;
	GameDescription _game;

	// Resource
	FIO *_fio = nullptr;
	SceneModule *_module = nullptr;
	ResourcePointer *_scd = nullptr;

	// Graphics
	GraphicsEngine *_gfx = nullptr;
	VMInfo _gfxInfo;

	// Interface
	ActionSequenceHandler *_aseq = nullptr;
	UI *_ui = nullptr;

	// Sound
	SoundEngine *_snd = nullptr;

	// Script
	CmdQueue *_cmdQueue = nullptr;
	MemAccessHandler *_memHandler = nullptr;
	ScriptEngine *_scriptEngine = nullptr;

	// Fan Translations
	FanTranslationHandler *_translator = nullptr;

public:
	// Input
	void calibrateLightGun(GameState &state);
	void enableLightGun(bool enable);

private:
	InputHandler *_input = nullptr;
	bool _lightGunEnabled = false;
	bool _keyRepeat = false;
};

} // End of namespace Snatcher

#endif // SNATCHER_H
