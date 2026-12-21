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

#ifndef NGI_ANIGAMES_MODULE_H
#define NGI_ANIGAMES_MODULE_H

#include "common/ptr.h"

#include "ngi/gamemodule.h"
#include "ngi/ngi.h"
#include "ngi/adv/anigames/app.h"
#include "ngi/adv/anigames/core.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/leogame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/server.h"
#include "ngi/adv/anigames/ui/mapscreen.h"
#include "ngi/adv/anigames/ui/ui.h"
#include "ngi/adv/anigames/winevents.h"

namespace NGI {

namespace AniGames {

class AmbientMusic;

// AniGames (2002): the strategy program Leo.exe and the client AniGames.dll behind one interface
class Module : public GameModule {
public:
	explicit Module(NGIEngine *vm);
	~Module() override;

	bool doSetScene(const Entrance &entrance) override { return true; }
	bool canSaveGameState() override;
	bool canLoadGameState() override;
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
	bool updateScreen(uint32 elapsed) override;
	bool updateDue(uint32 elapsed) override { return true; }
	uint32 frameMs() override { return 1; }
	uint32 passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) override;
	bool hasOwnTiming() override { return true; }
	GameLoader *createGameLoader() override;
	NGI::Scene *createScene(int sceneId) override;
	void executeQueueCommand(MessageQueue *queue, Command *cmd) override;
	Common::Point screenSize() override { return Common::Point(1024, 768); }
	Graphics::PixelFormat screenFormat(const Graphics::PixelFormat &host) override;
	CursorController *createInputController() override { return nullptr; }
	InteractionController *createInteractionController() override { return nullptr; }
	NGI::Scene *runningScene() override;
	Common::Point playOrigin() override { return Common::Point(0, 0); }
	int archiveFolderDepth() override { return 1; }
	bool isArchiveName(const Common::String &lowerName) override;
	bool describeArchive(const Common::String &lowerPath, Common::String &group, int &sceneId) override;
	Common::String picturePalette(const Common::String &member) override;
	bool hasNgbMembers() override { return true; }
	bool keepsLoadedScenes() override { return true; }
	bool readsSceneArchives() override { return true; }
	bool collectSceneSounds(Common::Array<DT::SceneSound> &rows) override;
	Barmalei::Core *activeGame() override { return _core.get(); }

	// the parts of the program that is running, for the self tests
	App *app() const { return _app.get(); }
	Server *server() const { return _server.get(); }
	LeoGame *game() const { return _game.get(); }
	AmbientMusic *ambient() const;

private:
	class Host;

	// the game runs on the map: the saved games of the engine need this
	bool playing() const;
	// the application starts when the data of the game are loaded (WinMain 410D90)
	bool startApp();
	// GameServer_startClient (412D20): the server is made at the first game of the client
	void startClient(int kind);

	Common::ScopedPtr<Core> _core;
	Common::ScopedPtr<Resources> _resources;
	Common::ScopedPtr<Host> _host;
	Common::ScopedPtr<App> _app;
	Common::ScopedPtr<Server> _server;
	Common::ScopedPtr<Screen> _screen;
	Common::ScopedPtr<Ui> _ui;
	Common::ScopedPtr<WindowEvents> _events;
	IniFile _ini;
	Common::ScopedPtr<LeoGame> _game;
	MapContext _map;
	Common::ScopedPtr<StrategyScreen> _main;
	bool _shown = false;
};

GameModule *createModule(NGIEngine *vm);

} // End of namespace AniGames

} // End of namespace NGI

#endif
