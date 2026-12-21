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

#include "common/config-manager.h"
#include "common/system.h"

#include "common/events.h"

#include "ngi/ngi.h"
#include "ngi/adv/anigames/ambient.h"
#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/module.h"
#include "ngi/adv/anigames/ui/dialogs.h"
#include "ngi/adv/anigames/model/savegame.h"
#include "ngi/adv/anigames/resources.h"
#include "ngi/adv/anigames/ui/finaldialog.h"
#include "ngi/adv/anigames/ui/mainmenu.h"
#include "ngi/adv/anigames/ui/messagedialog.h"
#include "ngi/adv/anigames/ui/tooltip.h"
#include "ngi/adv/anigames/scene.h"
#include "ngi/adv/anigames/sound.h"
#include "ngi/adv/barmalei/data.h"
#include "ngi/debugger/dt-sounds-data.h"

namespace NGI {

namespace AniGames {

// What the application asks of the window, the screens and the game
class Module::Host : public AppHost, public LeoGame::Host, public MapHost {
public:
	explicit Host(Module *module) : _module(module) {}

	// Window_create (40FCA0): the title of the window
	void createWindow(const Common::String &title, bool exclusive) override {
		g_system->setWindowCaption(Common::U32String(title, Common::kWindows1251));
	}

	// Nas_init (411AE0)
	void initSound() override {
		_ambient.reset();
		_sounds.reset(new SoundBank(_module->_resources.get()));
		_sounds->init(_module->_ini);
	}

	void playSound(int id, bool restart) override {
		if (_sounds)
			_sounds->play(id, restart);
	}

	bool soundPlaying(int id) override {
		return _sounds && _sounds->isPlaying(id);
	}

	void stopSound(int id) override {
		if (_sounds)
			_sounds->stop(id);
	}

	int volume() const override {
		return _sounds ? _sounds->volume() : 0;
	}

	// dword_482CDC: the sound works
	bool volumeAvailable() const override {
		return _sounds != nullptr;
	}

	void setVolume(int volume) override {
		if (_sounds)
			_sounds->setVolume(volume);
	}

	// the virtual screen is bound by the engine (Display_init 416010 binds the 1024 x 768 screen)
	void initDisplay() override {
	}

	// FrameList_present (410600)
	void present() override {
		_module->_ui->tooltip()->tick();

		if (AmbientMusic *ambient = this->ambient())
			ambient->tick();

		_module->_ui->screen().present();
	}

	// Game_initNew (4211A0)
	void newGame() override {
		_module->_game.reset(new LeoGame(_module->_resources.get(), &_module->_app->timer(), this, _module->_ini));

		if (!_module->_game->initNew())
			warning("AniGames: the data of the game did not load");
	}

	// the objects behind the singletons that the screens reach, then StrategyScreen_ctor (41CF30)
	void createMainScreen() override {
		LeoGame &game = *_module->_game;
		MapContext &map = _module->_map;

		map._clock = game._clock.get();
		map._grid = &game._grid;
		map._leo = &game._leo;
		map._objects = game._objects.get();
		map._funds = &game._funds;
		map._year = game._year.get();
		map._state = &game._state;
		map._table = &game._table;
		map._misc = &game._misc;
		map._math = &game._math;
		map._flags = &game._flags;
		map._view = &game._view;
		map._selection = game._selection.get();
		map._status = &game._status;
		map._query = game._query.get();
		map._host = this;
		map._ini = &_module->_ini;
		map._game = &game;
		map._book = &game._book;
		_module->_ui->setMap(&map);
		_module->_main.reset(new StrategyScreen());
		_module->_ui->setMainScreen(_module->_main.get());
		_module->_ui->setGameClock(game._clock.get());
	}

	// sub_4107A0
	void showMainScreen() override {
		if (_module->_main)
			_module->_main->redraw();
	}

	void updateFrame() override {
		if (_module->_game)
			_module->_game->update();

		if (_module->_main)
			_module->_main->tick();
	}

	// StateMachine_set 1 (412980): the letter of the greeting
	void showMainMenu() override {
		GreetDialog::show();
	}

	// StateMachine_set 3 (412980) and the map screen
	void showSystemMenu() override {
		MapHost::showSystemMenu();
	}

	void startClient(int kind) override {
		_module->startClient(kind);
	}

	// FlushInput (45B6B0): the keys and the mouse that wait are dropped, the rest goes on
	void flushInput() override {
		Common::Event event;

		while (g_system->getEventManager()->pollEvent(event)) {
			if (_module->_events)
				_module->_events->flush(event);
		}
	}

	bool adviserActive(int adviser) override {
		return MessageDialog::adviserActive(adviser);
	}

	// the getter of 43E240 and Screen_show
	void showMessage(const Event &event, const EventInfo &info) override {
		MessageDialog::show(event);
	}

	// the getter of 43E2C0 and Screen_show
	void showScreen(const Event &event, const EventInfo &info) override {
		MessageDialog2::show(event);
	}

	void showScreen(int screen) override {
		MapHost::showScreen(screen);
	}

	void hideAmbient(bool stop) override {
		if (AmbientMusic *ambient = this->ambient())
			ambient->hide(stop);
	}

	void refreshAmbient() override {
		if (AmbientMusic *ambient = this->ambient())
			ambient->refresh();
	}

	// IniFile_writeInt (45A2E0): keys of the target; wave_vol is sfx_volume, the slider has set it
	void writeSetting(const char *key, int value) override {
		if (strcmp(key, "wave_vol"))
			AniGames::writeSetting(key, value != 0);
	}

	// EndCheck_onDay (44CF50): StateMachine_set (5, kind) starts the outro of the end
	void endGame(int kind) override {
		_module->_app->state().set(StateMachine::kMiniGame, kind);
	}

	void computeCosts(int deal) override {
		_module->_game->_goals->computeCosts(deal);
	}

	void applyDeal(int deal) override {
		_module->_game->_goals->apply(deal);
	}

	void selectDeal(int deal) override {
		selectGoal(deal);
	}

	// AmbientMusic_switch (413DF0)
	void switchEnvironment(int environment) override {
		if (AmbientMusic *ambient = this->ambient())
			ambient->switchTo(environment, false);
	}

	// StateMachine_set 6 (412980)
	void showOutro(int kind) override {
		FinalDialog::show(kind);
	}

	// AmbientMusic_instance (410980): made at the first use, none while the sound does not work
	AmbientMusic *ambient() {
		if (!_ambient && _sounds)
			_ambient.reset(new AmbientMusic(_sounds.get(), &_module->_app->timer()));

		return _ambient.get();
	}

private:
	Module *_module;
	Common::ScopedPtr<SoundBank> _sounds;
	Common::ScopedPtr<AmbientMusic> _ambient;
};

Module::Module(NGIEngine *vm) : GameModule(vm) {
}

Module::~Module() {
}

AmbientMusic *Module::ambient() const {
	return _host ? _host->ambient() : nullptr;
}

bool Module::playing() const {
	return _app && _game && _ui && _app->state().state() == StateMachine::kPlay && !_app->frames().modals();
}

bool Module::canSaveGameState() {
	return playing();
}

bool Module::canLoadGameState() {
	return playing();
}

// Game_saveLoad (4217F0) of a load: the game stands as after the load screen
Common::Error Module::loadGameState(int slot) {
	if (!_app || !_game)
		return Common::kReadingFailed;

	// the launcher loads while the intro or a game of the client runs: it is left first
	if (_server)
		_server->leave();

	if (!loadFromSlot(*_game, slot))
		return Common::kReadingFailed;

	_app->state().reset();
	_app->state().set(StateMachine::kPlay, 0);
	_game->_status.set(_resources->getText("txt_loaded"));
	_app->redrawMain();

	return Common::kNoError;
}

// Game_saveLoad (4217F0) of a save
Common::Error Module::saveGameState(int slot, const Common::String &description, bool isAutosave) {
	if (!_game || !saveToSlot(*_game, slot, description, isAutosave))
		return Common::kWritingFailed;

	if (!isAutosave)
		_game->_status.set(_resources->getText("txt_saved"));

	return Common::kNoError;
}

GameLoader *Module::createGameLoader() {
	return new Barmalei::Loader();
}

NGI::Scene *Module::createScene(int sceneId) {
	return new Scene();
}

// ExCommand_handle (1002CAC0)
void Module::executeQueueCommand(MessageQueue *queue, Command *cmd) {
	if (_core)
		_core->handleCommand(cmd, queue);
}

// the scene that was started last
NGI::Scene *Module::runningScene() {
	return _core ? _core->_scene : nullptr;
}

// the scenes are AniGames/NNNN.nl, the libraries of pictures, fonts and sounds the .pak of data/
bool Module::isArchiveName(const Common::String &lowerName) {
	return lowerName.hasSuffix(".nl") || lowerName.hasSuffix(".pak");
}

bool Module::describeArchive(const Common::String &lowerPath, Common::String &group, int &sceneId) {
	const Common::String file = lowerPath.substr(lowerPath.findLastOf('/') + 1);

	if (lowerPath.hasPrefix("anigames/") && file.size() == 7 && file.hasSuffix(".nl")) {
		group = "Scene archives (AniGames/NNNN.nl)";
		sceneId = atoi(file.c_str());
	} else if (lowerPath.hasPrefix("data/") && file.hasSuffix(".pak")) {
		group = "Libraries (data/*.pak)";
	} else {
		return false;
	}

	return true;
}

// the .pal of a picture of gfx.pak (image table 46C2B0; five groups by file name)
struct PicturePalette {
	const char *_prefix;
	const char *_palette;
};

static const PicturePalette kPicturePalettes[] = {
	{ "lpan", "lpan.pal" }, { "yearx", "lpan.pal" }, { "rpan", "rpan.pal" }, { "tsb", "tsbtn.pal" },
	{ "lpbtn", "lpbtn.pal" }, { "rpbtn", "rpbtn.pal" }, { "dlg", "dlg.pal" }, { "sld", "dlg.pal" },
	{ "scrl", "dlg.pal" }, { "tab_", "dlg.pal" }, { "leg_sc", "dlg.pal" }, { "msg", "msg.pal" },
	{ "rsvstat", "msg.pal" }, { "funstat", "msg.pal" }, { "apt", "apt.pal" }, { "acc_mon", "apt.pal" },
	{ "acc_stp", "apt.pal" }, { "x1_", "xx_tiles.pal" }, { "x3_", "xx_tiles.pal" }, { "e_", "equip.pal" },
	{ "title", "title.pal" }, { "pan0", "panda.pal" }, { "wlogo", "wlogo.pal" }, { "nlogo", "nlogo.pal" }
};

// a picture of a scene archive has the .col of its animation (AniObject_loadPalette 1002F500)
Common::String Module::picturePalette(const Common::String &member) {
	Common::String name = member;

	name.toLowercase();

	if (name.size() > 9 && name[8] == '.') {
		bool digits = true;

		for (uint i = 0; i < 8; i++)
			digits = digits && name[i] >= '0' && name[i] <= '9';

		if (digits)
			return Palettes::fileName(atoi(name.substr(0, 4).c_str()));
	}

	for (uint i = 0; i < ARRAYSIZE(kPicturePalettes); i++) {
		if (name.hasPrefix(kPicturePalettes[i]._prefix))
			return kPicturePalettes[i]._palette;
	}

	return Common::String();
}

// the sound table of Leo.exe (46C960): the id of a sound, its wave in snd.pak, looped or not
bool Module::collectSceneSounds(Common::Array<DT::SceneSound> &rows) {
	for (uint i = 0; i < kSoundTableSize; i++) {
		DT::SceneSound row;

		row._id = kSoundTable[i]._id;
		row._name = kSoundTable[i]._name;
		row._file = kSoundTable[i]._name;
		row._inLibrary = true;
		row._type = "wave";
		row._looped = kSoundTable[i]._loop;

		rows.push_back(row);
	}

	return true;
}

// ngiTuneDirectDraw 0x2004 of Leo.exe: the virtual screen is RGB565 whatever the host has
Graphics::PixelFormat Module::screenFormat(const Graphics::PixelFormat &host) {
	return Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0);
}

bool Module::loadGameData(int scene) {
	_vm->_gameLoader.reset(createGameLoader());

	// view_reset (1002D900)
	_vm->_sceneRect = Common::Rect(0, 0, 1023, 767);
	_core.reset(new Core());

	if (!_vm->_gameLoader->loadFile(_vm->getGameFile()))
		return false;

	// -sc N (boot_param): the scene that the debug tools show, the id is the one of the project
	if (ConfMan.hasKey("boot_param") && ConfMan.getInt("boot_param"))
		_core->_scene = _core->sceneById(ConfMan.getInt("boot_param"));

	return startApp();
}

void Module::startClient(int kind) {
	if (!_server)
		_server.reset(new Server(_app.get(), _game.get()));

	_server->startClient(kind);
}

// the Sleep (20) of GameClient_tick
uint32 Module::passDelay(uint32 sinceUpdate, bool fastUpdates, bool timedUpdates) {
	return _server && _server->running() ? 20 : 1;
}

// WinMain (410D90): the application, its ini file and the start (App_start 410130)
bool Module::startApp() {
	if (!_ini.load("Leo.ini")) {
		warning("AniGames: Leo.ini is not there");

		return false;
	}

	_resources.reset(new Resources());
	_host.reset(new Host(this));
	_app.reset(new App(_resources.get(), _host.get()));
	_events.reset(new WindowEvents(_app.get()));
	_screen.reset(new Screen(&_vm->_backgroundSurface));
	_ui.reset(new Ui(_app.get(), _resources.get(), _screen.get()));
	setUi(_ui.get());

	// WM_ACTIVATEAPP arrives before the start
	_app->setActive(true);
	_app->start(_ini);

	return true;
}

void Module::freeGameLoader() {
	_server.reset();
	_main.reset();
	_game.reset();
	_ui.reset();
	setUi(nullptr);
	_screen.reset();
	_events.reset();
	_app.reset();
	_host.reset();
	_resources.reset();
	_core.reset();
	_vm->_gameLoader.reset();
}

// the messages of the window procedure (WndProc 40FE00)
bool Module::updateEvents() {
	Common::Event event;

	while (g_system->getEventManager()->pollEvent(event)) {
		if (_events)
			_events->handle(event);
	}

	return false;
}

// the idle branch of the message loop (App_run 40FA90): a frame while the window is active
bool Module::updateScreen(uint32 elapsed) {
	if (!_shown) {
		_shown = true;
		_vm->_backgroundSurface.clear();
		_vm->presentRect(0, 0, _vm->_backgroundSurface.w, _vm->_backgroundSurface.h);
		g_system->updateScreen();
	}

	if (_app && _app->isActive())
		_app->frame();

	// the exit of the system menu
	if (_app && !_app->isRunning())
		_vm->quitGame();

	return true;
}

GameModule *createModule(NGIEngine *vm) {
	return new Module(vm);
}

} // End of namespace AniGames

} // End of namespace NGI
