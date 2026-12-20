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

#include "common/system.h"
#include "common/textconsole.h"
#include "common/tokenizer.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/movie.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/halge/game.h"
#include "ngi/adv/halge/help.h"
#include "ngi/adv/halge/mainroom.h"
#include "ngi/adv/halge/statusbar.h"
#include "ngi/adv/halge/towertools.h"

namespace NGI {

namespace Halge {

namespace {

enum {
	kKeyEscape = 27,
	kKeySpace = 32,
	kIdleLimit = 36,
	kTickMs = 41,
	// the cursors of the exe: all but IDC_CURSOR_EXCL and IDC_CURSOR_QST
	kStageCursors = ((1 << kCursorCount) - 1) & ~((1 << kCursorExcl) | (1 << kCursorQst)),
	kOwlMusicId = 484
};

// what the movies ask of the game
class MovieBridge : public MovieHost {
public:
	explicit MovieBridge(Game &game) : _game(game) {}

	// Movie_play (442810): the stage is forced
	void movieStart() override {
		_game._forced = true;
	}

	bool setPaused(bool paused) override {
		const bool old = _game._paused;

		_game._paused = paused;

		return old;
	}

	// Movie_onFrame
	void sendCue(uint16 message) override {
		_game.post(new Message(0, message, 0, 0, 0, 1, 0, 0, 0));
	}

	void setPalette(const byte *bgr0) override {
		_game.setCurrentPalette(bgr0);
		_game.Game::setPalette(bgr0);
	}

	void fadeIn(const byte *bgr0) override {
		_game.fadeInPalette(bgr0, 0);
	}

	void flush() override {
		_game.flush(*_game._play);
	}

	bool peekKey(int &key) override {
		return _game.peekKey(key);
	}

	void removeKey() override {
		_game.removeKey();
	}

	// Movie_escapeCallback (440450): the waiting keys go and the movie ends
	int runMenu() override {
		int key = 0;

		while (_game.peekKey(key) && !g_ngi->shouldQuit())
			_game.removeKey();

		return 1;
	}

private:
	Game &_game;
};

// App_WndProc (40D520): the message that the key a, b, c, n or y sends to the stage
int helpAnswerOf(Common::KeyCode key) {
	switch (key) {
	case Common::KEYCODE_a:
		return 111118;

	case Common::KEYCODE_b:
		return 111119;

	case Common::KEYCODE_c:
		return 111120;

	case Common::KEYCODE_n:
		return 111123;

	default:
		return 111122;
	}
}

}

Game::Game() : _help(new HelpManager(*this)), _frame(new ScreenFrame(*this)), _mainRoom(new MainRoom(*this)) {
	for (int i = 0; i < kStages; i++)
		_stageInits[i] = nullptr;

	_handler = globalHandler;
	registerScenes();
}

// WM_DESTROY (Stage_unload, Game_shutdown) and App_ExitInstance (40F3C0)
Game::~Game() {
	_shuffler.reset();
	_mainRoom.reset();
	_frame.reset();
	_help.reset();

	// the scene gives back what it took
	if (_scene) {
		unloadScene();

		// the scene starts over before the project goes
		if (_scene)
			_scene->reset();
	}

	g_ngi->_globalMessageQueueList->compact();

	// GlobalMessageQueueList_dtor_ does not delete the queues that are left
	g_ngi->_globalMessageQueueList->Common::Array<MessageQueue *>::clear();

	// game.lvl is written
	if (_play)
		saveProgress();
}

// App_createWindowAndInit (40E480) up to Stage_start: the display, the sounds, the cursors
bool Game::init() {
	// the play area and the strip below it (the strip is clipped at 600)
	initDisplay(Common::Rect(0, 0, 800, 516), Common::Rect(0, 516, 800, 636));

	// the cursors are in the exe of the game, all but IDC_CURSOR_EXCL and IDC_CURSOR_QST
	_cursors.load("Halge.exe", kStageCursors);
	_texts.load();
	_heroes.load();
	_groups.reset(new HeroGroups(_heroes, _sound));
	_sound._musicVolume = -500;
	_sound.init(_soundWanted);
	_ctx = _play.get();

	return true;
}

// App_createWindowAndInit after Stage_start: the idle timer, the intro movie, the palette
bool Game::begin() {
	_sound.disc().start();

	Message *idle = new Message(151, 2102, 0, 0, 0, 1, 0, 0, 0);

	_idleTimer = addTimedCommand(idle, kIdleLimit, 1008, false, 0);
	_idleTimer->startAt(-1);
	_fpsStart = g_system->getMillis();
	_lastKeyTime = g_system->getMillis();
	_menuAllowed = true;

	if (_playIntro) {
		int result = 0;
		int key = 0;

		_menuAllowed = false;
		_stageLoaded = false;
		showCursor(false);
		_bottom->rectangle(kColorBlack, 0, 0, 800, 100);
		fadePalette(0, 256, -1, false);

		if (!(peekKey(key) && key == kKeySpace)) {
			result = playMovie("intro_1", true, true);
			fadePalette(0, 256, -1, false);
			showCursor(true);

			// the sound of the owl menu does not go on behind the movie
			SoundList *list = _scene ? _sound.list(_scene->_sceneId) : nullptr;
			Sound *owl = list ? list->byId(kOwlMusicId) : nullptr;

			if (owl)
				owl->release();
		}

		if (!result) {
			post(new Message(0, 2004, 0, 0, 0, 1, 0, 0, 0));
			_menuAllowed = false;
			showCursor(true);
		}

		_stageLoaded = true;

		if (result == 3)
			return false;
	}

	setScenePalette(false, true);

	Sound *music = _sound._music;

	if (music && !music->buffer()) {
		if (_sound._musicVolume > _sound._minVolume)
			music->play(1);

		if (music->buffer())
			music->buffer()->setVolume(_sound._musicVolume);

		music->updatePanVolume();
	}

	return true;
}

// App_InitInstance (40ECD0): the switches of the command line
void Game::parseSwitches(const Common::String &switches) {
	Common::StringTokenizer tokens(switches, " ");

	while (!tokens.empty()) {
		const Common::String token = tokens.nextToken();

		if (token == "-l")
			continue;
		else if (token == "-m")
			_switchM = true;
		else if (token == "-f")
			_showFps = true;
		else if (token == "-t")
			_frameLimiter = false;
		else if (token == "-x")
			_useMmx = false;
		else if (token == "-d")
			_tuneDirectDraw = false;
		else if (token == "-b")
			continue;
		else if (token == "-s")
			_soundWanted = false;
		else if (token == "-i")
			_playIntro = !_playIntro;
		else if (token == "-j")
			continue;
		else if (token == "-a")
			_autoAdvance = !_autoAdvance;
		else if (token.hasPrefix("-inv"))
			_inventoryFile = token.substr(4);
		else if (token.hasPrefix("-sc"))
			_startStage = atoi(token.c_str() + 3);
		else if (token.hasPrefix("-r"))
			_progressFlags = atoi(token.c_str() + 2);
		else if (token.hasPrefix("-c"))
			_cheatKey = true;
		else if (token.hasPrefix("-f"))
			_shadeRatio = static_cast<float>(atof(token.c_str() + 2));
		else
			_projectName = token;
	}
}

// stageHandler (4FE5AC)
void Game::post(Message *message, bool owned) {
	if (_handler)
		_handler(*this, message);

	if (owned)
		delete message;
}

// globalMessageHandler (47D240)
void Game::globalHandler(Game &game, Message *message) {
	Core::globalHandler(game, message);
}

// SetCursorPos: the place of the screen, the mouse of the game is the one of the play area
void Game::setCursorPos(int x, int y) {
	_mouse = Common::Point(x, y);
	g_system->warpMouse(x, y);
}

// the messages that the scene code posts to the window (App_WndProc 40D520)
void Game::postWindowMessage(int message, int value) {
	_posted.push_back(Common::Pair<int, int>(message, value));
}

// PostMessage(hWnd, WM_CLOSE, 0, 0) and windowActive = 0
void Game::postClose() {
	_active = false;
	postWindowMessage(0x10, 0);
}

// WM_CLOSE
void Game::closeWindow() {
	if (_closing)
		return;

	_closing = true;
	g_ngi->quitGame();
}

void Game::pumpEvents() {
	Common::Event event;
	Common::EventManager *manager = g_system->getEventManager();

	while (manager->pollEvent(event))
		_events.push_back(event);

	while (!_posted.empty()) {
		const Common::Pair<int, int> posted = _posted.front();

		_posted.remove_at(0);

		switch (posted.first) {
		case 0x464:
			sendWindowInput(1001, _mouse.x, _mouse.y);
			break;

		case 0x484:
			sendWindowInput(1007, _mouse.x, _mouse.y);
			break;

		case 0x4A8:
			_mouse.x = posted.second;
			g_system->warpMouse(_mouse.x, _mouse.y);

			if (_mouseEnabled)
				sendWindowInput(1006, _mouse.x, _mouse.y);

			break;

		case 0x4A9:
			_mouse.y = posted.second;
			g_system->warpMouse(_mouse.x, _mouse.y);

			if (_mouseEnabled)
				sendWindowInput(1006, _mouse.x, _mouse.y);

			break;

		case 0x10:
			closeWindow();
			break;

		default:
			break;
		}
	}

	while (!_events.empty()) {
		event = _events.front();
		_events.pop_front();
		handleEvent(event);
	}
}

// the message of a key or of the mouse for the handler
void Game::sendWindowInput(int kind, int x, int y, int z) {
	post(new Message(0, kind, x, y, z, 1, 0, 0, 0));
}

// App_WndProc (40D520): the keys, the mouse
void Game::handleEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		_mouse = event.mouse;

		if (_mouseEnabled)
			sendWindowInput(1006, _mouse.x, _mouse.y);

		break;

	case Common::EVENT_LBUTTONDOWN:
		_mouse = event.mouse;

		if (_idleTimer)
			_idleTimer->start();

		sendWindowInput(1001, _mouse.x, _mouse.y);
		break;

	case Common::EVENT_LBUTTONUP:
		_mouse = event.mouse;
		sendWindowInput(1007, _mouse.x, _mouse.y);
		break;

	case Common::EVENT_RBUTTONDOWN:
		_mouse = event.mouse;

		if (_idleTimer)
			_idleTimer->start();

		sendWindowInput(111111, _mouse.x, _mouse.y);
		break;

	// WM_ACTIVATEAPP (28) and WM_PALETTECHANGED (0x311)
	case Common::EVENT_FOCUS_GAINED:
		_active = true;
		_redrawCount += 5;
		break;

	case Common::EVENT_FOCUS_LOST:
		_active = false;
		break;

	case Common::EVENT_SCREEN_CHANGED:
		_redrawCount += 5;
		break;

	case Common::EVENT_KEYDOWN:
		if (_idleTimer)
			_idleTimer->start();

		switch (event.kbd.keycode) {
		case Common::KEYCODE_RETURN:
			sendWindowInput(2000, 0, 0, 1);
			break;

		case Common::KEYCODE_ESCAPE:
			if (!_stageLoaded)
				break;

			if (_stage == 55)
				sendWindowInput(111124, 0, 0);

			if (!_stageLoaded || _stage == 54 || _stage == 55)
				break;

			if (_ticksOn)
				openHelp();
			else
				sendWindowInput(111127, 0, 0);

			break;

		case Common::KEYCODE_SPACE:
			post(new Message(1717, 2004, 0, 0, 0, 1, 0, 0, 0));
			break;

		case Common::KEYCODE_LEFT:
			_lastKeyTime = g_system->getMillis();
			sendWindowInput(1004, 0, 0);
			break;

		case Common::KEYCODE_UP:
			_lastKeyTime = g_system->getMillis();
			sendWindowInput(1002, 0, 0);
			break;

		case Common::KEYCODE_RIGHT:
			_lastKeyTime = g_system->getMillis();
			sendWindowInput(1005, 0, 0);
			break;

		case Common::KEYCODE_DOWN:
			_lastKeyTime = g_system->getMillis();
			sendWindowInput(1003, 0, 0);
			break;

		// HelpManager_closeWithMessage (433490): the answer keys of a help page
		case Common::KEYCODE_a:
		case Common::KEYCODE_b:
		case Common::KEYCODE_c:
		case Common::KEYCODE_n:
		case Common::KEYCODE_y:
			_help->closeWithMessage(helpAnswerOf(event.kbd.keycode));
			break;

		case Common::KEYCODE_F1:
			sendWindowInput(111126, 0, 0);
			break;

		case Common::KEYCODE_F2:
		case Common::KEYCODE_BACKQUOTE:
			// the switch -c: the way back to the map
			if (_stageLoaded && _cheatKey) {
				if (_handler)
					sendWindowInput(111112, 0, 0);

				if (_stage == 32)
					postClose();

				_globals._nextStage = 32;
				sceneEnd();

				if (_statusBar)
					_statusBar->_inventory->dropHeld(false);
			}

			break;

		default:
			break;
		}
		break;

	// the message of the key Enter is made and not sent
	case Common::EVENT_KEYUP:
		switch (event.kbd.keycode) {
		case Common::KEYCODE_UP:
			sendWindowInput(3012, 0, 0);
			break;

		case Common::KEYCODE_DOWN:
			sendWindowInput(3013, 0, 0);
			break;

		case Common::KEYCODE_LEFT:
			sendWindowInput(3014, 0, 0);
			break;

		case Common::KEYCODE_RIGHT:
			sendWindowInput(3015, 0, 0);
			break;

		default:
			break;
		}
		break;

	default:
		break;
	}
}

// the virtual key of the first key message
bool Game::peekKey(int &key) {
	Common::Event event;
	Common::EventManager *manager = g_system->getEventManager();

	while (manager->pollEvent(event))
		_events.push_back(event);

	if (g_ngi->shouldQuit()) {
		key = kKeyEscape;

		return true;
	}

	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end(); ++it) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP) {
			key = it->kbd.keycode;

			return true;
		}
	}

	return false;
}

void Game::removeKey() {
	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end(); ++it) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP) {
			_events.erase(it);

			return;
		}
	}
}

// the keys that were pressed while the scenes were read are dropped (Stage_change)
void Game::dropKeys() {
	int key = 0;

	while (peekKey(key) && !g_ngi->shouldQuit())
		removeKey();
}

// Movie_play (442810)
int Game::playMovie(const Common::String &name, bool fadeIn, bool menuOnEscape) {
	MovieBridge bridge(*this);
	Barmalei::MoviePlayer player(bridge, *_play);

	setWaitCursor();

	return player.play(name, fadeIn, menuOnEscape, true);
}

// App_onIdle (40F4C0): 1/24 s, a recorded run ticks at every call
void Game::onIdle(uint32 now) {
	if (!_active || _paused)
		return;

	if (!determinismActive() && _frameLimiter && now - _lastTick < kTickMs)
		return;

	_lastTick = now;
	tick();
}

// Game_tick (40CDB0)
void Game::tick() {
	if (_redrawCount && _active) {
		setScenePalette(false, true);
		_redrawCount--;
	}

	_frameCount++;

	if (_scene) {
		post(new Message(0, 111113, 0, 0, 0, 1, 0, 0, 0));
		_scene->render();
	}

	renderStatusPanel();
	drawFps();
	post(new Message(0, 111117, 0, 0, 0, 1, 0, 0, 0));
	_help->update();
	flush(*_play);

	if (_scene && !(_frameCount % 2)) {
		tickTimed(_idleTimer);

		if (_ticksOn) {
			_scene->update(1);
			post(new Message(0, 1008, 0, 0, 0, 1, 0, 0, 0));
		}

		if (_hero && (_hero->_flags & 1) && _hero->currMovement()) {
			const int id = _hero->currMovement()->_id;

			if (id != 295 && id != 523 && _idleTimer)
				_idleTimer->start();
		}

		if (_globals._nextStage || (_advancePending && (advance(-1), _globals._nextStage))) {
			if (_advancePending)
				advance(_globals._nextStage);
		}
	} else {
		post(new Message(0, 2001, 0, 0, 0, 1, 0, 0, 0));
	}
}

// Game_drawStatusBar (40CA40): the status scene in its area, or the area is cleared
void Game::renderStatusPanel(bool clear) {
	if (_status && _play && _bottom) {
		const bool tables = _fade.count() > 0;

		if (tables)
			_play->setFadeTable(nullptr);

		_ctx = _bottom.get();

		const Common::Rect saved = g_ngi->_sceneRect;

		g_ngi->_sceneRect = Common::Rect(0, 0, saved.width() - 1, 59);
		_status->render();
		flush(*_bottom);
		_ctx = _play.get();
		g_ngi->_sceneRect = saved;

		if (tables)
			_play->setFadeTable(&_fade);
	} else if (clear && _bottom) {
		_bottom->rectangle(0, 0, 0, 800, 120);
		flush(*_bottom);
	}
}

// the fps overlay of Game_tick: the frames a second and the global queues
void Game::drawFps() {
	if (!_showFps)
		return;

	_fpsFrames++;

	const uint32 now = g_system->getMillis();

	if (!determinismActive() && now - _fpsStart >= 1000) {
		_fps = static_cast<int>(static_cast<double>(_fpsFrames) * 1000.0 / (now - _fpsStart));
		_fpsStart = now;
		_fpsFrames = 0;
	}

	const int queues = g_ngi->_globalMessageQueueList->compact();
	const Common::String text = Common::String::format("%s %d queues %d", _useMmx ? "MMX present fps = " : "not using MMX fps = ", _fps, queues);

	_play->rectangle(0, 0, 0, 800, 50);
	_play->textOut(_font, text.c_str(), text.size(), 300, 10);
}

Game *activeGame() {
	return dynamic_cast<Game *>(Barmalei::activeCore());
}

} // End of namespace Halge

} // End of namespace NGI
