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
#include "common/tokenizer.h"

#include "graphics/cursorman.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/adv/barmalei/movie.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

using Barmalei::MoviePlayer;

namespace {

enum {
	kKeyEscape = 27,
	kKeySpace = 32,
	kIdleLimit = 60,
	kIntroPause = 4000
};

// what the movies ask of the game
class MovieBridge : public MovieHost {
public:
	explicit MovieBridge(Game &game) : _game(game) {}

	// Movie_play (4074C0): the menu object goes, the first stage flag is set
	void movieStart() override {
		_game.dropMenu();
		_game._firstStage = true;
	}

	bool setPaused(bool paused) override {
		const bool old = _game._paused;

		_game._paused = paused;

		return old;
	}

	// Movie_onFrame (407830)
	void sendCue(uint16 message) override {
		_game.post(new Message(0, message, 0, 0, 0, 1, 0, 0, 0));
		_game.drawHintText();
	}

	// the palette of a frame is the palette of the game (palette_set) and the one of the display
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

	int runMenu() override {
		return _game.runMenu();
	}

private:
	Game &_game;
};

}

// the virtual key of the first key message, 0 for the keys the movies do not know
static int virtualKey(const Common::Event &event) {
	return event.kbd.keycode;
}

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
			key = virtualKey(*it);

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

// App_InitInstance (463AE0): the switches that the original reads from the command line
void Game::parseSwitches(const Common::String &switches) {
	Common::StringTokenizer tokens(switches, " ");

	while (!tokens.empty()) {
		const Common::String token = tokens.nextToken();

		if (token == "-f")
			_showFps = true;
		else if (token == "t")
			_frameLimiter = false;
		else if (token == "-x")
			_useMmx = false;
		else if (token == "s")
			_soundWanted = false;
		else if (token == "i")
			_playIntro = !_playIntro;
		else if (token == "a")
			_fullGame = !_fullGame;
		else if (token.hasPrefix("sc"))
			_startStage = atoi(token.c_str() + 2);
		// -l (the files of the library, not its archive), m (the pictures of the movements are read at
		// the start of a scene), d (DirectDraw tuning), b (a log file), j, r (set and not used) and the
		// name of the project file do not change the game here
	}
}

// Stage_change (45AC20): the keys that were pressed while the scenes were read are dropped
void Game::dropKeys() {
	int key = 0;

	while (peekKey(key) && !g_ngi->shouldQuit())
		removeKey();
}

// Movie_play (4074C0)
int Game::playMovie(const Common::String &name, bool fadeIn, bool menuOnEscape, bool skipOnSpace) {
	MovieBridge bridge(*this);
	MoviePlayer player(bridge, *_play);

	return player.play(name, fadeIn, menuOnEscape, skipOnSpace);
}

// Stage_updateCursorVisibility (45AB80)
void Game::updateCursorVisibility() {
	switch (_step) {
	case 0:
	case 1:
	case 2:
	case 5:
	case 6:
	case 7:
	case 8:
	case 10:
	case 11:
	case 12:
	case 16:
	case 18:
	case 19:
	case 21:
		showCursor(false);
		break;

	default:
		showCursor(true);
		break;
	}
}

// Sound_getDurationMs (47BBE0) of the sound with the id, -1 for none
int Game::soundDurationMs(int soundId) {
	Sound *sound = _sound.findSound(soundId);

	return sound ? sound->durationTicks() : -1;
}

// Game_updateFps (460A20): the speed of the animation follows the frames a second
void Game::updateFps() {
	_fpsFrames++;

	const uint32 now = g_system->getMillis();

	// a recorded run keeps the speed of the start, its frame time is not the machine time
	if (!determinismActive() && now - _fpsStart >= 2000) {
		const int sceneId = _scene ? _scene->_sceneId : 0;

		_fps = static_cast<int>(static_cast<double>(_fpsFrames) * 1000.0 / (now - _fpsStart));
		_fpsStart = now;
		_fpsFrames = 0;
		_sound._ticksPerSecond = _fps + 1;

		if (sceneId != 9 && sceneId != 135 && _step != 19 && sceneId != 702)
			_sound._ticksPerSecond = (_fps + 1) / 2;
	}

	if (_showFps)
		drawFps();
}

// the switch -f: the frames a second and the queues of the global list show at the top
void Game::drawFps() {
	const int queues = g_ngi->_globalMessageQueueList->compact();
	const Common::String text = Common::String::format("%s %d queues %d", _useMmx ? "MMX present fps = " : "not using MMX fps = ", _fps, queues);

	_play->rectangle(0, 0, 0, 800, 50);
	_play->textOut(_font, text.c_str(), text.size(), 300, 10);
}

// Game_drawHintText (460D60): the text is cut into lines of 53 characters at a blank
void Game::drawHintText() {
	if (_hintCountdown > 0) {
		_hintCountdown--;

		return;
	}

	_hintLines[0].clear();
	_hintLines[1].clear();

	if (!_hintLine.empty()) {
		_hintShown = false;

		const Common::String source = _hintLine;
		bool keepRest = false;

		if (source.size() > 53) {
			uint start = 0;

			for (int line = 0; line < 2; line++) {
				const uint blank = source.findLastOf(' ');
				int length = (blank == Common::String::npos || blank < start) ? 53 : blank - start;

				while (length > 53) {
					length--;

					if (source[start + length] != ' ') {
						do {
							length--;
						} while (length > 0 && source[start + length] != ' ');
					}
				}

				_hintLines[line] = source.substr(start, length);

				if (start + length >= source.size() - 1)
					break;

				_hintLine = _hintLine.substr(length + 1);
				start += length + 1;
				keepRest = line == 1;
			}
		} else {
			_hintLines[0] = source;
		}

		if (!keepRest)
			_hintLine.clear();
	}

	if (_fade.count() > 0)
		_play->setFadeTable(nullptr);

	Scene *top = sceneById(1658);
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

// App_createWindowAndInit (462E70) after Game_start: the disc, idle timer, start movies
bool Game::begin() {
	_sound.disc().start();

	Message *idle = new Message(151, 2102, 0, 0, 0, 1, 0, 0, 0);

	_idleTimer = addTimedCommand(idle, kIdleLimit, 1008, false, 0);
	_idleTimer->startAt(-1);
	_fpsStart = g_system->getMillis();
	_hintLineAllowed = _hintsOn;
	_hintsOn = false;
	_ctx = _play.get();

	if (_sound.enabled()) {
		sceneById(1658);
		_sound._heroLists[0] = _sound.list(1658);
	}

	if (_playIntro) {
		showCursor(false);
		_menuAllowed = false;

		const bool sounds = _sound.enabled();
		Sound *saved = _sound._music;
		Sound *current = nullptr;
		int result = 0;

		if (sounds) {
			sceneById(429);
			SoundList *common = _sound.list(429);

			_sound._lists.push_back(common);
			current = common ? common->byId(1507) : nullptr;

			if (current)
				current->load();

			_sound._music = current;
		}

		fadePalette(0, 256, -1, false);
		result = playMovie("logo", true, false, true);

		if (!result) {
			int key = 0;

			fadePalette(0, 256, -1, false);

			if (sounds && current)
				current->play(1);

			if (!(peekKey(key) && key == kKeySpace)) {
				result = playMovie("zas1", true, true, true);

				if (!result && !(peekKey(key) && key == kKeySpace)) {
					const uint32 time = g_system->getMillis();

					if (sounds) {
						if (current && current->buffer()) {
							current->buffer()->stop();
							current->release();
						}

						sceneById(441);
						SoundList *list = _sound.list(441);

						current = list ? list->byId(1499) : nullptr;

						if (current)
							current->load();

						_sound._music = current;
					}

					const int32 wait = static_cast<int32>(time + kIntroPause - g_system->getMillis());

					if (wait > 0 && !determinismActive())
						g_system->delayMillis(wait);

					if (sounds && current && current->buffer()) {
						current->buffer()->setVolume(_sound._musicVolume);

						if (_sound._musicVolume > _sound._minVolume)
							current->play(1);
					}

					result = playMovie("e_intro", false, true, true);

					if (!result) {
						if (sounds) {
							_sound._lists.pop_back();
							_sound._music = saved;
						}

						_hintCountdown = 0;
					}
				}
			}

			// the sounds of the scene 1658 are released, the sound of the music that played goes
			Scene *waiting = sceneById(1658);
			SoundList *list = waiting ? _sound.list(1658) : nullptr;

			if (list)
				list->releaseAll();

			if (sounds && current)
				current->release();

			if ((!result || !_step) && sounds)
				_sound._music = saved;
		}

		if (result == 3)
			return false;

		updateCursorVisibility();
	}

	setScenePalette(false, true);
	_menuAllowed = true;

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

} // End of namespace Newbarmalei

} // End of namespace NGI
