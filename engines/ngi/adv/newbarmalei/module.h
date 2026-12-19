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

#ifndef NGI_NEWBARMALEI_MODULE_H
#define NGI_NEWBARMALEI_MODULE_H

#include "common/ptr.h"

#include "ngi/gamemodule.h"
#include "ngi/ngi.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"

namespace NGI {

namespace Newbarmalei {

// New Barmaley (Novy Barmalei), 2000: a project of scenes in NL libraries
class Module : public GameModule {
public:
	explicit Module(NGIEngine *vm);
	~Module() override;

	bool doSetScene(const Entrance &entrance) override { return true; }
	bool canSaveGameState() override { return false; }
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &description, bool isAutosave) override;
	bool loadGameData(int scene) override;
	void restartGame() override {}
	void restartFromLoop() override {}
	void freeGameLoader() override;
	bool updateEvents() override;
	void updateCursorCommon() override {}
	void closeModalObject() override {}
	void messageQueueCallback1(MessageQueue *queue, int par) override {}
	void executeQueueCommand(MessageQueue *queue, Command *cmd) override;
	bool updateScreen(uint32 elapsed) override;
	bool updateDue(uint32 elapsed) override { return true; }
	uint32 frameMs() override { return 1; }
	uint32 passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) override { return 1; }
	bool hasOwnTiming() override { return true; }
	GameLoader *createGameLoader() override;
	NGI::Scene *createScene(int sceneId) override;
	Common::Point screenSize() override { return Common::Point(kScreenWidth, kScreenHeight); }
	CursorController *createInputController() override { return nullptr; }
	InteractionController *createInteractionController() override { return nullptr; }
	bool isArchiveName(const Common::String &lowerName) override;
	bool hasNgbMembers() override { return true; }
	NGI::Scene *runningScene() override;
	bool collectSceneSounds(Common::Array<DT::SceneSound> &rows) override;
	bool keepsLoadedScenes() override { return true; }
	bool readsSceneArchives() override { return true; }

	Game *game() { return _state.get(); }

private:
	Common::ScopedPtr<Game> _state;
};

GameModule *createModule(NGIEngine *vm);

/** The rows of the sound lists of the scenes of the project for the Sounds tool */
bool collectSoundRows(const SoundSystem &system, Common::Array<DT::SceneSound> &rows);

/** The game that runs, null when the module is not the one of New Barmaley */
Game *activeGame();

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
