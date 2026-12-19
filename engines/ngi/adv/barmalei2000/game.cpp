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
#include "common/file.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/tokenizer.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/movie.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/menu.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {

namespace Barmalei2000 {

namespace {

enum {
	kKeyEscape = 27,
	kKeySpace = 32,
	kIdleLimit = 36,
	kTickMs = 41,
	kTopBarScene = 1658,
	kHintWidth = 800,
	// the cursors of the exe: all but IDC_CURSOR_EXCL and IDC_CURSOR_QST
	kStageCursors = ((1 << kCursorCount) - 1) & ~((1 << kCursorExcl) | (1 << kCursorQst))
};

// the scenes go: what a scene took from another one is deleted by the scene that owns it
void forgetForeignAnis() {
	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!loader || !loader->_gameProject || !loader->_gameProject->_sceneTagList)
		return;

	SceneTagList *tags = loader->_gameProject->_sceneTagList.get();

	for (SceneTagList::iterator it = tags->begin(); it != tags->end(); ++it) {
		NGI::Scene *scene = it->_scene;

		for (uint i = scene ? scene->_aniObjects.size() : 0; i > 0; i--) {
			AniObject *ani = scene->_aniObjects[i - 1];

			if (ani->_sceneId != scene->_sceneId && !ani->_copyId)
				scene->removeAni(ani);
		}
	}
}

// what the movies ask of the game
class MovieBridge : public MovieHost {
public:
	explicit MovieBridge(Game &game) : _game(game) {}

	// Movie_play (411320): the menu object goes, the stage is forced
	void movieStart() override {
		_game.dropMenu();
		_game._forced = true;
	}

	bool setPaused(bool paused) override {
		const bool old = _game._paused;

		_game._paused = paused;

		return old;
	}

	// Movie_onFrame (411690)
	void sendCue(uint16 message) override {
		_game.post(new Message(0, message, 0, 0, 0, 1, 0, 0, 0));
		_game.drawSubtitles();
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

	// InterfaceMenu_run (40F6D0): the menu of the escape key in a movie
	int runMenu() override {
		return runInterfaceMenu(_game);
	}

private:
	Game &_game;
};

}

Game::Game() : _parrot(*this), _flock(*this), _borrow(*this) {
	for (int i = 0; i < kStages; i++)
		_stageInits[i] = nullptr;

	_handler = globalHandler;
	registerScenes();
}

// WM_DESTROY (Stage_unloadScene), App_shutdown (442A10) and App_exitInstance (444BD0)
Game::~Game() {
	// the scene gives back what it took from the library scene and the item in the hand
	if (_scene) {
		unloadScene();

		// the scene starts over before the project goes
		if (_scene)
			_scene->reset();
	}

	forgetForeignAnis();
	g_ngi->_globalMessageQueueList->compact();

	// GlobalMessageQueueList_dtor_ (46D1E0) does not delete the queues that are left
	g_ngi->_globalMessageQueueList->Common::Array<MessageQueue *>::clear();

	// game.lvl and inv.000 are written
	if (_play) {
		if (_statusBar)
			_statusBar->_inventory->save("inv.000");

		saveProgress();
	}
}

// App_createGame (4432D0) up to Game_start: the display, the sounds, the files of the folder
bool Game::init() {
	initDisplay();

	// rc.right = rc.left + 799, rc.bottom = rc.top + 479
	g_ngi->_sceneRect.right = g_ngi->_sceneRect.left + 799;
	g_ngi->_sceneRect.bottom = g_ngi->_sceneRect.top + 479;

	// the cursors are in the exe of the game (the demo has its own), all but IDC_CURSOR_EXCL and
	// IDC_CURSOR_QST
	_cursors.load(Common::File::exists(Common::Path("B2000.exe")) ? "B2000.exe" : "PLDEMO.EXE", kStageCursors);
	_texts.load();
	_heroes.load();
	_groups.reset(new HeroGroups(_heroes, _sound));
	_sound._musicVolume = -500;
	_sound.init(_soundWanted);
	_ctx = _play.get();

	return true;
}

// App_createGame (4432D0) after Game_start: the idle timer, the clocks, the intro movies, the
// palette
bool Game::begin() {
	_sound.disc().start();

	Message *idle = new Message(151, 2102, 0, 0, 0, 1, 0, 0, 0);

	_idleTimer = addTimedCommand(idle, kIdleLimit, 1008, false, 0);
	_idleTimer->startAt(-1);
	_fpsStart = g_system->getMillis();
	_lastKeyTime = g_system->getMillis();
	_menuAllowed = true;

	// the Polish demo (442FE0) plays the logo only; the stage starts without the message 2004
	if (_playIntro && g_ngi->isDemo()) {
		_menuAllowed = false;
		_stageLoaded = false;
		showCursor(false);
		_top->rectangle(kColorBlack, 0, 0, 800, 100);
		_bottom->rectangle(kColorBlack, 0, 0, 800, 100);
		playMovie("logo", true, false);
		fadePalette(0, 256, -1, false);
		_menuAllowed = true;
		_stageLoaded = true;
		showCursor(true);
	} else if (_playIntro) {
		_menuAllowed = false;
		_stageLoaded = false;
		showCursor(false);
		_top->rectangle(kColorBlack, 0, 0, 800, 100);
		_bottom->rectangle(kColorBlack, 0, 0, 800, 100);

		int result = playMovie("logo", true, false);

		if (!result) {
			int key = 0;

			fadePalette(0, 256, -1, false);

			if (!(peekKey(key) && key == kKeySpace))
				result = playMovie("a99", true, false);

			if (!result) {
				post(new Message(0, 2004, 0, 0, 0, 1, 0, 0, 0));
				_menuAllowed = false;
				showCursor(true);
			}

			_stageLoaded = true;
		}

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

	// App_parseCommandLine (444558) after App_createGame: the cursor is the hourglass
	_paused = false;
	_mouseEnabled = true;
	setWaitCursor();

	return true;
}

// App_parseCommandLine (444558): the switches of the command line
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
		else if (token.hasPrefix("-f"))
			_shadeRatio = static_cast<float>(atof(token.c_str() + 2));
		else
			_projectName = token;
	}
}

// off_4E4070 (stageHandler)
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
	_mouse = Common::Point(x, y - 40);
	g_system->warpMouse(x, y);
}

// the messages that the scene code posts to the window (App_windowProc 441050)
void Game::postWindowMessage(int message, int value) {
	_posted.push_back(Common::Pair<int, int>(message, value));
}

// PostMessage(hwndCallback, WM_CLOSE, 0, 0) and windowActive = 0
void Game::postClose() {
	_active = false;
	postWindowMessage(0x10, 0);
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
			g_system->warpMouse(_mouse.x, _mouse.y + 40);

			if (_mouseEnabled)
				sendWindowInput(1006, _mouse.x, _mouse.y);

			break;

		case 0x4A9:
			_mouse.y = posted.second - 40;
			g_system->warpMouse(_mouse.x, posted.second);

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

// App_windowProc (441050): the keys, the mouse
void Game::handleEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - 40);

		if (_mouseEnabled)
			sendWindowInput(1006, _mouse.x, _mouse.y);

		break;

	case Common::EVENT_LBUTTONDOWN:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - 40);

		if (_idleTimer)
			_idleTimer->start();

		sendWindowInput(1001, _mouse.x, _mouse.y);
		break;

	case Common::EVENT_LBUTTONUP:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - 40);
		sendWindowInput(1007, _mouse.x, _mouse.y);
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

	case Common::EVENT_RBUTTONDOWN:
		if (_idleTimer)
			_idleTimer->start();

		sendWindowInput(3340, 0, 0);
		break;

	case Common::EVENT_KEYDOWN:
		if (_idleTimer)
			_idleTimer->start();

		switch (event.kbd.keycode) {
		case Common::KEYCODE_RETURN:
			sendWindowInput(2000, 0, 0, 1);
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

		case Common::KEYCODE_ESCAPE:
		case Common::KEYCODE_F12:
			// the menu is there: it closes, else it opens
			if (_menu) {
				closeMenu();
			} else if (_stageLoaded) {
				openMenu(-1);
				_statusBar->_inventory->dropHeld(false);
			}

			break;

		case Common::KEYCODE_q:
			if (_menu)
				postClose();

			break;

		case Common::KEYCODE_F1:
			if (_menu) {
				closeMenu();
			} else if (_menuAllowed) {
				openMenu(helpTopic());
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

// the keys that were pressed while the scenes were read are dropped (Stage_start)
void Game::dropKeys() {
	int key = 0;

	while (peekKey(key) && !g_ngi->shouldQuit())
		removeKey();
}

// Movie_play (411320)
int Game::playMovie(const Common::String &name, bool fadeIn, bool menuOnEscape) {
	MovieBridge bridge(*this);
	Barmalei::MoviePlayer player(bridge, *_play);

	setWaitCursor();

	return player.play(name, fadeIn, menuOnEscape, true);
}

// App_onIdle (444D60): 1/24 s, a recorded run ticks at every call
void Game::onIdle(uint32 now) {
	if (!_active || _paused)
		return;

	if (!determinismActive() && _frameLimiter && now - _lastTick < kTickMs)
		return;

	_lastTick = now;
	tick();
}

// InterfaceMenu_ctor (40E8C0)
InterfaceMenu *Game::createMenu(int type, int topic) {
	return new InterfaceMenu(*this, type, topic);
}

void Game::openMenu(int topic) {
	_menu.reset(createMenu(menuType(), topic));
}

// InterfaceMenu_closeAnimation (40F010)
void Game::closeMenu() {
	if (_menu)
		_menu->closeAnimation();
}

// InterfaceMenu_dtor and delete
void Game::dropMenu() {
	_menu.reset();
}

// Game_tick (440630)
void Game::tick() {
	if (_redrawCount && _active) {
		setScenePalette(false, true);
		_redrawCount--;
	}

	if (_menu) {
		switch (_menu->_state) {
		case InterfaceMenu::kClosed:
			_menu.reset();
			break;

		case InterfaceMenu::kQuit:
			_menu.reset();
			showCursor(false);
			wipeScreen();
			postClose();

			return;

		case InterfaceMenu::kHelp:
			_menu.reset();

			if (_menuAllowed)
				_menu.reset(createMenu(menuType(), helpTopic()));

			break;

		case InterfaceMenu::kMenu:
			_menu.reset();
			_menu.reset(createMenu(menuType(), 160));
			break;

		default:
			break;
		}
	}

	_frameCount++;

	if (_scene)
		_scene->render();

	renderStatusPanel();
	drawSubtitles();

	if (_menu)
		_menu->drawText();

	drawFps();
	flush(*_play);

	const int sceneId = _scene ? _scene->_sceneId : 0;

	if (_menu && (_stage == 22 || _stage == 24)) {
		_menu->updateFrame();
	} else if (_scene && (!(_frameCount % 2) || (_stage == 24 && sceneId == 106))) {
		tickTimed(_idleTimer);
		_scene->update(1);
		post(new Message(0, 1008, 0, 0, 0, 1, 0, 0, 0));

		if (_hero && (_hero->_flags & 1) && _hero->currMovement()) {
			const int id = _hero->currMovement()->_id;

			if (id != 295 && id != 523 && _idleTimer)
				_idleTimer->start();
		}

		if (_advancePending)
			advance(-1);
	} else {
		if (_menu)
			_menu->updateFrame();

		post(new Message(0, 2001, 0, 0, 0, 1, 0, 0, 0));
	}
}

// Status_renderPanel (43F870): the status bar in its area, or the area is cleared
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
		_bottom->rectangle(0, 0, 0, 800, 80);
		flush(*_bottom);
	}
}

// Subtitle_draw (43FA70): the text of the hint line in two lines above the scene
void Game::drawSubtitles() {
	if (_hintCountdown > 0) {
		_hintCountdown--;
	} else {
		_hintLines[0].clear();
		_hintLines[1].clear();

		if (!_hintLine.empty()) {
			_hintShown = false;

			Common::String text = _hintLine;

			if (text.lastChar() != ' ')
				text += ' ';

			uint start = 0;

			for (int line = 0; line < 2; line++) {
				// the line takes words while it is narrower than the screen
				uint end = text.find(' ', start);
				uint last = end;
				int width = ngiStrLength(_font, text.c_str() + start, end - start);

				while (width < kHintWidth && end - start < text.size() - start - 1) {
					last = end;
					end = text.find(' ', end + 1);

					if (end == Common::String::npos) {
						end = text.size();
						width = kHintWidth;
						break;
					}

					width = ngiStrLength(_font, text.c_str() + start, end - start);
				}

				uint count = end - start;

				if (width >= kHintWidth)
					count = last - start;

				_hintLines[line] = text.substr(start, count);

				if (count >= text.size() - start - 1) {
					_hintLine.clear();
					text.clear();

					break;
				}

				start = last + 1;
				_hintLine = text.substr(start);
			}
		}

		if (_fade.count() > 0)
			_play->setFadeTable(nullptr);

		Scene *top = sceneById(kTopBarScene);
		Common::Rect &view = g_ngi->_sceneRect;
		const Common::Rect saved = view;

		_ctx = _top.get();
		view.translate(-view.left, -view.top);

		if (top)
			top->render();

		_ctx = _play.get();
		view = saved;

		if (_fade.count() > 0)
			_play->setFadeTable(&_fade);

		for (int i = 0; i < 2; i++)
			_top->textOut(_font, _hintLines[i].c_str(), _hintLines[i].size(), 0, 16 * i);

		flush(*_top);
		_hintCountdown = _hintLines[0].empty() ? 0 : 100;
		_hintShown = !_hintLine.empty();
	}

	if (_showCredits) {
		for (uint i = 0; i < _creditLines.size(); i++)
			_play->textOut(_font, _creditLines[i].c_str(), _creditLines[i].size(), 70, 16 * i + 70);
	}
}

// Debug_drawFps (43F6B0): the frames a second and the queues of the global list show at the top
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

// Screen_wipe (4401A0): the picture of the scene goes away in blocks
void Game::wipeScreen() {
	if (!_scene || !_play)
		return;

	showCursor(false);
	_scene->render();

	AniObject *ani = _scene->aniById(593, 0);

	if (ani)
		ani->setPos(g_ngi->_sceneRect.left + 200, g_ngi->_sceneRect.top + 200);

	post(new Message(0, 4229, 0, 0, 0, 1, 0, 0, 0));
	flush(*_play);

	Common::Array<byte> frame;
	Ngb screen;

	_play->getCmp(frame);

	if (!screen.load(frame.data(), frame.size()))
		return;

	_top->rectangle(0, 0, 0, 800, 40);
	_bottom->rectangle(0, 0, 0, 800, 600);
	flush(*_top);
	flush(*_bottom);
	screen.shiftOrigin(0, -40);

	for (int row = 0; row < 12; row += 2) {
		for (int right = 48; right <= 800; right += 48) {
			_play->putNgb(screen);
			_play->rectangle(0, 0, 0, 800, 40 * row);
			_play->rectangle(0, 0, 40 * row, right, 40 * (row + 1));
			flush(*_play);
		}

		for (int left = 752; left >= 0; left -= 48) {
			_play->putNgb(screen);
			_play->rectangle(0, 0, 0, 800, 40 * (row + 1));
			_play->rectangle(0, left, 40 * (row + 1), 800, 40 * (row + 2));
			flush(*_play);
		}
	}
}

// InterfaceTexts_loadDlgSt (40BFB0): five lines, then the number of lines of the credits and the
// lines
void Game::loadDialogTexts() {
	Common::File file;

	// aExitGame, aYes, aNo, aLoadGame, aSaveGame: the texts that the exe has
	static const char *const kDefaults[5] = { "Exit game?", "Yes", "No", "                        Load game", "                        Save game" };

	for (int i = 0; i < 5; i++)
		_dialogTexts[i] = kDefaults[i];

	if (!file.open(Common::Path("dlg.st")))
		return;

	Common::String line;

	for (int i = 0; i < 5; i++) {
		if (!readLine(file, line))
			return;

		_dialogTexts[i] = line;
	}

	if (!readLine(file, line))
		return;

	const int count = MIN(atoi(line.c_str()), 25);

	_creditLines.clear();

	for (int i = 0; i < count; i++) {
		if (!readLine(file, line))
			break;

		_creditLines.push_back(line);
	}
}

Game *activeGame() {
	return dynamic_cast<Game *>(Barmalei::activeCore());
}

} // End of namespace Barmalei2000

} // End of namespace NGI
