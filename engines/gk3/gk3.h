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

#ifndef GK3_GK3_H
#define GK3_GK3_H

#include "common/language.h"
#include "engines/advancedDetector.h"
#include "engines/engine.h"

namespace GK3 {

class Console;
class GEngine;

/**
 * Gabriel Knight 3 engine, based on G-Engine (https://github.com/kromenak/gengine).
 */
class GK3Engine : public Engine {
public:
	GK3Engine(OSystem *syst, const ADGameDescription *gameDesc);
	~GK3Engine() override;

	void initializePath(const Common::FSNode &gamePath) override;
	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;
	void syncSoundSettings() override;
	void pauseEngineIntern(bool pause) override;

	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;
	Common::String getSaveStateName(int slot) const override;

	/** The debugger console. Owned by the base Engine. */
	Console *getConsole() const { return _console; }

	Common::Language getLanguage() const { return _gameDescription->language; }
	bool isDemo() const { return (_gameDescription->flags & ADGF_DEMO) != 0; }

private:
	const ADGameDescription *_gameDescription;
	GEngine *_gengine = nullptr;
	Console *_console = nullptr;
};

extern GK3Engine *g_engine;

} // End of namespace GK3

#endif
