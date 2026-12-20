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
#include "common/savefile.h"
#include "common/system.h"
#include "common/tokenizer.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/ngi32.h"
#include "ngi/adv/barmalei/app.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/movie.h"
#include "ngi/adv/barmalei/scene.h"

namespace NGI {

namespace Barmalei {

namespace {

enum {
	kKeyEscape = 27,
	kKeySpace = 32,
	kIdleLimit = 36,
	kTickMs = 41,
	kBarBlue = 65687,
	kBarGreen = 65776,
	// the cursors of the exe: all but IDC_CURSOR_EXCL and IDC_CURSOR_QST
	kStageCursors = ((1 << kCursorCount) - 1) & ~((1 << kCursorExcl) | (1 << kCursorQst))
};

bool isPlaying(Sound *music) {
	return music && music->buffer() && (music->buffer()->status() & SoundBuffer::kStatusPlaying);
}

// what the movies ask of the game
class MovieBridge : public MovieHost {
public:
	explicit MovieBridge(App &app) : _app(app) {}

	// Movie_play (B2000 411320, Halge 442810): the stage is forced
	void movieStart() override {
		_app.movieStarted();
		_app._forced = true;
	}

	bool setPaused(bool paused) override {
		const bool old = _app._paused;

		_app._paused = paused;

		return old;
	}

	// Movie_onFrame (B2000 411690)
	void sendCue(uint16 message) override {
		_app.post(new Message(0, message, 0, 0, 0, 1, 0, 0, 0));
		_app.movieCue();
	}

	void setPalette(const byte *bgr0) override {
		_app.setCurrentPalette(bgr0);
		_app.Core::setPalette(bgr0);
	}

	void fadeIn(const byte *bgr0) override {
		_app.fadeInPalette(bgr0, 0);
	}

	void flush() override {
		_app.flush(*_app._play);
	}

	bool peekKey(int &key) override {
		return _app.peekKey(key);
	}

	void removeKey() override {
		_app.removeKey();
	}

	int runMenu() override {
		return _app.movieEscape();
	}

private:
	App &_app;
};

}

App::App(const Layout &layout) : _layout(layout) {
	_projectName = layout._project;
	_startStage = layout._startStage;
}

// B2000 App_createGame (4432D0) up to Game_start, Halge App_createWindowAndInit (40E480) up to
// Stage_start: the display, the sounds, the cursors
bool App::init() {
	openDisplay();
	_cursors.load(cursorFile(), kStageCursors);
	_texts.load();
	_heroes.load();
	_groups.reset(new HeroGroups(_heroes, _sound));
	_sound._musicVolume = -500;
	_sound.init(_soundWanted);
	_ctx = _play.get();

	return true;
}

// B2000 App_createGame after Game_start, Halge App_createWindowAndInit after Stage_start: the
// idle timer, the clocks, the intro, the palette
bool App::begin() {
	_sound.disc().start();

	Message *idle = new Message(151, 2102, 0, 0, 0, 1, 0, 0, 0);

	_idleTimer = addTimedCommand(idle, kIdleLimit, 1008, false, 0);
	_idleTimer->startAt(-1);
	_fpsStart = g_system->getMillis();
	_lastKeyTime = g_system->getMillis();
	_menuAllowed = true;

	if (_playIntro && !showIntro())
		return false;

	setScenePalette(false, true);

	Sound *music = _sound._music;

	if (music && !music->buffer()) {
		if (_sound._musicVolume > _sound._minVolume)
			music->play(1);

		if (music->buffer())
			music->buffer()->setVolume(_sound._musicVolume);

		music->updatePanVolume();
	}

	begun();

	return true;
}

// B2000 App_parseCommandLine (444558), Halge App_InitInstance (40ECD0): the switches
void App::parseSwitches(const Common::String &switches) {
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
		else if (parseSwitch(token))
			continue;
		else if (token.hasPrefix("-f"))
			_shadeRatio = static_cast<float>(atof(token.c_str() + 2));
		else
			_projectName = token;
	}
}

// B2000 off_4E4070, Halge stageHandler (4FE5AC)
void App::post(Message *message, bool owned) {
	dispatch(message);

	if (owned)
		delete message;
}

// SetCursorPos: the place of the screen, the mouse of the game is the one of the play area
void App::setCursorPos(int x, int y) {
	_mouse = Common::Point(x, y - _layout._mouseTop);
	g_system->warpMouse(x, y);
}

// the messages that the scene code posts to the window (App_windowProc, Halge App_WndProc)
void App::postWindowMessage(int message, int value) {
	_posted.push_back(Common::Pair<int, int>(message, value));
}

// PostMessage(hwndCallback, WM_CLOSE, 0, 0) and windowActive = 0
void App::postClose() {
	_active = false;
	postWindowMessage(0x10, 0);
}

// WM_CLOSE
void App::closeWindow() {
	if (_closing)
		return;

	_closing = true;
	windowClosing();
	g_ngi->quitGame();
}

void App::pumpEvents() {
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
			g_system->warpMouse(_mouse.x, _mouse.y + _layout._mouseTop);

			if (_mouseEnabled)
				sendWindowInput(1006, _mouse.x, _mouse.y);

			break;

		case 0x4A9:
			_mouse.y = posted.second - _layout._mouseTop;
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
void App::sendWindowInput(int kind, int x, int y, int z) {
	post(new Message(0, kind, x, y, z, 1, 0, 0, 0));
}

// B2000 App_windowProc (441050), Halge App_WndProc (40D520): the keys, the mouse
void App::handleEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - _layout._mouseTop);

		if (_mouseEnabled)
			sendWindowInput(1006, _mouse.x, _mouse.y);

		break;

	case Common::EVENT_LBUTTONDOWN:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - _layout._mouseTop);

		if (_idleTimer)
			_idleTimer->start();

		sendWindowInput(1001, _mouse.x, _mouse.y);
		break;

	case Common::EVENT_LBUTTONUP:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - _layout._mouseTop);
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
		rightButton(event);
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

		default:
			keyDown(event);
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
bool App::peekKey(int &key) {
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

void App::removeKey() {
	for (Common::List<Common::Event>::iterator it = _events.begin(); it != _events.end(); ++it) {
		if (it->type == Common::EVENT_KEYDOWN || it->type == Common::EVENT_KEYUP) {
			_events.erase(it);

			return;
		}
	}
}

// the keys that were pressed while the scenes were read are dropped (Stage_start)
void App::dropKeys() {
	int key = 0;

	while (peekKey(key) && !g_ngi->shouldQuit())
		removeKey();
}

// Movie_play (B2000 411320, Halge 442810)
int App::playMovie(const Common::String &name, bool fadeIn, bool menuOnEscape) {
	MovieBridge bridge(*this);
	Barmalei::MoviePlayer player(bridge, *_play);

	setWaitCursor();

	return player.play(name, fadeIn, menuOnEscape, true);
}

// App_onIdle (B2000 444D60, Halge 40F4C0): 1/24 s, a recorded run ticks at every call
void App::onIdle(uint32 now) {
	if (!_active || _paused)
		return;

	if (!determinismActive() && _frameLimiter && now - _lastTick < kTickMs)
		return;

	_lastTick = now;
	tick();
}

// the first lines of Game_tick: the palette is set again after the window got the focus
void App::refreshPalette() {
	if (_redrawCount && _active) {
		setScenePalette(false, true);
		_redrawCount--;
	}
}

// Game_tick: the idle time starts again while the hero moves
void App::watchHero() {
	if (_hero && (_hero->_flags & 1) && _hero->currMovement()) {
		const int id = _hero->currMovement()->_id;

		if (id != 295 && id != 523 && _idleTimer)
			_idleTimer->start();
	}
}

// B2000 Status_renderPanel (43F870), Halge Game_drawStatusBar (40CA40): the status scene in its
// area, or the area is cleared
void App::renderStatusPanel(bool clear) {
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
		_bottom->rectangle(0, 0, 0, 800, _layout._clearHeight);
		flush(*_bottom);
	}
}

// Debug_drawFps (B2000 43F6B0), in Game_tick of Halge (40CDB0): the frames a second and the queues
void App::drawFps() {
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

// B2000 Game_start (43B690), Halge Stage_start (409FF0): the files of the game folder, the
// inventory, the first stage
bool App::start(int stage) {
	_sound._music = nullptr;
	_volumeSaved = _sound._musicVolume;

	loadDifficulty();
	stage = firstStage(stage);

	// the inventory of the stage is the file "<stage>.inv" when the folder has it
	Common::String file = _inventoryFile;

	if (file == "0000.inv") {
		const Common::String own = Common::String::format("%d.inv", stage);

		if (Common::File::exists(Common::Path(own)))
			file = own;
	}

	createStatusBar(file);
	_picker.reset(new RandomPicker(9));

	_status = sceneById(_layout._statusScene);

	if (_status)
		_status->reset();

	loadFont();
	_stage = stage;
	loadTexts();
	startStage();

	return true;
}

// the font of the texts: small.nft of the library of the font scene
void App::loadFont() {
	Scene *fontScene = sceneById(_layout._fontScene);

	_font.clear();

	if (!fontScene || !fontScene->_libHandle)
		return;

	Common::ScopedPtr<Common::SeekableReadStream> stream(fontScene->_libHandle->createReadStreamForMember(Common::Path("small.nft")));

	if (stream) {
		_font.resize(stream->size());
		stream->read(_font.data(), _font.size());
	}
}

// B2000 Stage_loadScenes (43A4B0), Halge Stage_loadSceneThread (409290): the scenes of the stage,
// the sound lists, the code of the stage
void App::loadStageScenes() {
	if (_scene)
		unloadScene();

	if (!_sceneOfStage)
		_sceneOfStage = stageTable(_stage)._scenes[0];

	selectScene();

	if (!_scene)
		return;

	_scene->reset();

	if (_sound.enabled())
		buildSoundStack();

	if (_switchM)
		initStaticScene();

	_status = sceneById(_layout._statusScene);
	runStageInit();

	if (_sound.directSound()) {
		if (_sound._music && !isPlaying(_sound._music))
			_sound._music->load();

		if (_music2)
			_music2->load();
	}

	_sound._ticksPerSecond = 12;
}

// B2000 Stage_start (43AD00), Halge Stage_change (409830)
void App::startStage() {
	_sound._minVolume = -3000;
	_sceneOfStage = mainSceneOf(_stage);

	bool loadingScreen = false;
	Sound *kept = nullptr;

	if (_keepMusic) {
		kept = _sound._music;
		_sound._music = nullptr;
	}

	if (_scene && _loadScreen) {
		showCursor(false);
		drawLoadingScreen(!_forced, true);
		loadingScreen = true;
	}

	_loadingActive = loadingScreen;

	// the loader of the original is a thread: here it runs to its end and the bar is drawn once
	loadStageScenes();

	if (loadingScreen && _loadingPicture)
		drawLoadingBar(790);

	dropKeys();

	// crash guard: the original restores the music even when its scene went with the unload
	if (_keepMusic && (!kept || _sound.owns(kept)))
		_sound._music = kept;

	Sound *music = _sound._music;

	if (loadingScreen) {
		if (music) {
			music->load();
			musicLoaded(music);
		}

		if (_music2) {
			_music2->load();

			if (_music2->buffer()) {
				_music2->buffer()->setVolume(_sound._musicVolume);

				if (_sound._musicVolume > _sound._minVolume && !isPlaying(_music2))
					_music2->play(1);
			}
		}

		music = _sound._music;

		if (music && _sound._musicVolume > _sound._minVolume && !isPlaying(music))
			music->play(1);

		setScenePalette(_scene, true, true);
		renderStatusPanel();
		setWaitCursor();
	} else {
		if (_sound.directSound()) {
			if (music) {
				if (isPlaying(music)) {
					music->buffer()->setVolume(_sound._musicVolume);
				} else {
					music->load();

					if (music->buffer()) {
						music->buffer()->setVolume(_sound._musicVolume);

						if (_sound._musicVolume > _sound._minVolume)
							music->play(1);
					}
				}
			}

			if (_music2) {
				_music2->load();

				if (_music2->buffer()) {
					_music2->buffer()->setVolume(_sound._musicVolume);

					if (_sound._musicVolume > _sound._minVolume)
						_music2->play(1);
				}
			}
		}

		setScenePalette(_scene, false, true);
		renderStatusPanel();
	}

	updateCursorVisibility();
	_hintCountdown = 0;
	_forced = false;
	_loadingPicture = nullptr;
	_prevStage = _stage;
	_menuAllowed = _stage < 121;
	_stageLoaded = true;
	_keepMusic = false;
	stageEntered();
}

// the bar of the loading screen: the frame, the bar up to the position, the picture on it
void App::drawLoadingBar(int position) {
	_play->rectangle(kColorBlack, 0, 0, 800, 600);
	_play->rectangle(kBarBlue, 7, 463, 793, 479);
	_play->rectangle(kColorBlack, 8, 464, 792, 478);
	_play->rectangle(kBarGreen, 10, 466, position, 476);

	if (_loadingPicture)
		drawTexture(*this, _loadingPicture->_picture, _loadingPicture->_x, _loadingPicture->_y, 0, 0);

	flush(*_play);
}

// B2000 Stage_drawLoadingScreen (43A300), Halge (409160)
void App::drawLoadingScreen(bool fade, bool fadeToBlack) {
	byte zero[1024] = {};

	if (fade)
		fadePalette(0, 256, -1, true);
	else if (fadeToBlack)
		fadePalette(0, 256, -1, false);
	else
		setPalette(zero);

	_play->rectangle(kColorBlack, 0, 0, 800, 600);

	if (_top)
		_top->rectangle(kColorBlack, 0, 0, 800, 40);

	_bottom->rectangle(kColorBlack, 0, 0, 800, 600);

	if (_top)
		flush(*_top);

	flush(*_bottom);

	Scene *waiting = sceneById(_layout._loadingScene);
	PictureObject *picture = waiting ? waiting->pictureById(_layout._loadingPicture, 0) : nullptr;

	// crash guard: the original takes the picture without a test
	if (picture) {
		picture->setPos(g_ngi->_sceneRect.left + 380, g_ngi->_sceneRect.top + 220);
		drawTexture(*this, picture->_picture, picture->_x, picture->_y, 0, 0);
	}

	flush(*_play);

	if (waiting)
		setScenePalette(waiting, false, false);

	_loadingPicture = picture;
}

// Cursor_setWait: IDC_CURSOR_TIME
void App::setWaitCursor() {
	setCursor(kCursorTime);
}

// B2000 Stage_advance (43E420), Halge (40AFA0)
void App::advance(int stage) {
	_advancePending = false;

	const int next = (_exitCode > -1) ? stageTable(_stage)._next[_exitCode] : -1;

	if ((_autoAdvance && next > -1) || stage > -1) {
		changeStage(stage, next);
		startStage();

		if (_stage == 113 || _stage == 121)
			_status = nullptr;
	} else {
		if (_autoAdvance)
			fadePalette(0, 256, -1, false);

		postClose();
	}
}

// B2000 Scene_end (43E3B0), Halge (40AF50)
void App::sceneEnd() {
	_advancePending = true;
}

// game.lvl is written when the application ends
void App::saveProgress() {
	Common::ScopedPtr<Common::OutSaveFile> file(g_system->getSavefileManager()->openForSaving("game.lvl"));

	if (!file)
		return;

	const Common::String text = Common::String::format("%d\n\n", _difficulty);

	file->write(text.c_str(), text.size());
}

// the first line of game.lvl: 1 to 3 (B2000 Game_start, Halge Stage_start)
void App::loadDifficulty() {
	Common::ScopedPtr<Common::SeekableReadStream> saved(g_system->getSavefileManager()->openForLoading("game.lvl"));
	Common::File file;
	Common::SeekableReadStream *stream = saved.get();
	Common::String line;

	if (!stream && file.open(Common::Path("game.lvl")))
		stream = &file;

	if (stream && readLine(*stream, line))
		_difficulty = CLIP(atoi(line.c_str()), 1, 3);
}

} // End of namespace Barmalei

} // End of namespace NGI
