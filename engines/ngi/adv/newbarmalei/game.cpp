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

#include "graphics/cursorman.h"

#include "ngi/determinism.h"
#include "ngi/ngi.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

// ShowCursor
void Game::showCursor(bool shown) {
	CursorMan.showMouse(shown);
}

// palette_fade (4799C0): the palette that the fades work on is the one of palette_set
void Game::fadePalette(int steps, int delta) {
	byte zero[1024] = {};

	if (!_hasCurrent) {
		setPalette(zero);

		return;
	}

	for (int step = 0; step < steps; step++) {
		for (int i = 0; i < 256; i++) {
			for (int c = 0; c < 3; c++) {
				if (_current[4 * i + c])
					_current[4 * i + c] += delta;
			}
		}

		setPalette(_current);
		show(_indexed.getBounds());
	}

	if (steps == 256 && delta == -1)
		_hasCurrent = false;
}

// palette_fadeIn (479C30): the colours light up from the brightest, one step per component
void Game::fadeInPalette(const byte *bgr0) {
	byte shown[1024] = {};

	for (int n = 0; n < 256; n++) {
		for (int i = 0; i < 256; i++) {
			const byte *target = bgr0 + 4 * i;
			const int brightest = MAX(MAX(target[0], target[1]), target[2]);
			const int level = n - (255 - brightest) + 1;

			for (int c = 0; c < 3; c++)
				shown[4 * i + c] = CLIP<int>(level, 0, target[c]);
		}

		setPalette(shown);
		show(_indexed.getBounds());
	}

	setCurrentPalette(bgr0);
}

// Scene_setPalette (46B9C0)
void Game::setScenePalette(bool fade, bool render) {
	if (!_scene)
		return;

	const byte *colors = _scene->colors();

	if (!colors)
		return;

	if (fade) {
		if (_ctx && render)
			_scene->render();

		fadePalette(256, -1);

		if (_ctx && render)
			flush(*_ctx);

		fadeInPalette(colors);
	} else {
		if (_ctx && render) {
			_scene->render();
			flush(*_ctx);
		}

		setPalette(colors);
	}

	setCurrentPalette(colors);
}

// Stage_drawLoadingScreen (459FF0)
void Game::drawLoadingScreen(bool fade, bool fadeToBlack) {
	byte zero[1024] = {};

	if (fade)
		fadePalette(256, -1);
	else if (fadeToBlack)
		fadePalette(256, -1);
	else
		setPalette(zero);

	_play->rectangle(0, 0, 0, 800, 600);
	_top->rectangle(0, 0, 0, 800, 40);
	_bottom->rectangle(0, 0, 0, 800, 600);
	flush(*_top);
	flush(*_bottom);

	Scene *waiting = sceneById(2316);

	if (waiting) {
		PictureObject *picture = waiting->pictureById(2454, 0);

		if (picture) {
			picture->_x = g_ngi->_sceneRect.left + 380;
			picture->_y = g_ngi->_sceneRect.top + 220;
			picture->_picture->_x = picture->_x;
			picture->_picture->_y = picture->_y;
			drawTexture(*this, picture->_picture, picture->_x, picture->_y, 0, 0);
		}

		flush(*_play);
		_hasCurrent = false;
		setScenePalette(false, false);
	}
}

// Game_drawStatusBar (460BE0)
void Game::drawStatusBar() {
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
	} else if (_bottom) {
		_bottom->rectangle(0, 0, 0, 800, 80);
		flush(*_bottom);
	}
}

// off_4E1D98
void Game::post(Message *message, bool owned) {
	if (_handler)
		_handler(*this, message);

	if (owned)
		delete message;
}

// RandomPicker_ctor (44AF20)
RandomPicker::RandomPicker(int count) : _count(count), _left(count), _taken(count), _out(count) {
	for (int i = 0; i < count; i++) {
		_taken[i] = 0;
		_out[i] = 0;
	}
}

void RandomPicker::keepOut(int number, bool out) {
	if (number >= 0 && number < _count)
		_out[number] = out;
}

// RandomPicker_pick (44B010): rand() of the exe is the random generator of the engine
int RandomPicker::pick() {
	if (_count <= 0 || _left <= 0)
		return 0;

	int skip = g_ngi->_rnd.getRandomNumber(32767) % _left;
	int number = skip;

	for (int i = 0; i < _count; i++) {
		if (_taken[i])
			continue;

		if (!skip) {
			number = i;
			_taken[i] = 1;
			_left--;
			break;
		}

		skip--;
	}

	if (!_left) {
		_left = _count;

		for (int i = 0; i < _count; i++) {
			_taken[i] = _out[i];

			if (_taken[i])
				_left--;
		}
	}

	return number;
}

// TimedCommand_start (47D6C0)
void TimedCommand::start() {
	_running = true;
	_counter = _start;
}

// TimedCommand_stop (47D720)
void TimedCommand::stop() {
	_running = false;
}

// TimedCommand_ctor (47D5D0)
TimedCommand *Game::addTimedCommand(Message *message, int limit, int trigger, bool once, int start) {
	TimedCommand *command = new TimedCommand();

	command->_message = message;
	command->_limit = limit;
	command->_trigger = trigger;
	command->_once = once;
	command->_start = start;
	command->_counter = start;
	_timedCommands.push_back(command);

	return command;
}

namespace {

// staticANIObjectCallback (47C370): the frame goes back instead of forward
void backStep(int *frame) {
	--*frame;
}

}

// globalMessageHandler (47D240)
void Game::globalHandler(Game &game, Message *message) {
	const int kind = message->_cmd;
	Scene *scene = game._scene;
	AniObject *ani = nullptr;

	if (scene && (kind == 359 || kind == 1017 || kind == 1018))
		ani = scene->aniById(message->_parentId & 0xFFFF, message->_param);

	switch (kind) {
	case 359:
		// the priority of an object
		if (ani)
			ani->_z = message->_z;

		return;

	case 1017:
		// the object steps back by the frame, or not
		if (ani) {
			Ani::setFlags40(ani, message->_z != 0);
			ani->_callback2 = message->_z ? backStep : nullptr;
		}

		return;

	case 1018:
		if (ani)
			Ani::setStepMove(ani, 0, 0, message->_x, message->_y);

		return;

	case 17608:
		game.heroGroupSetFlag(message->_parentId & 0xFFFF, message->_z != 0);

		return;

	default:
		break;
	}

	for (uint i = 0; i < game._timedCommands.size(); i++) {
		TimedCommand *command = game._timedCommands[i];

		if (command->_trigger != kind || !command->_running)
			continue;

		command->_counter++;

		if (command->_counter < command->_limit)
			continue;

		command->_running = false;
		game.post(command->_message, false);

		if (!command->_once) {
			if (command->_start != -1)
				command->_counter = command->_start;

			command->_running = true;
		}
	}

	// the hint line gets the text of the message while the hints are on
	if (game._hintsOn) {
		const Common::Array<TextEntry> &texts = game._texts.entries();

		for (uint i = 0; i < game._texts.fixedCount() && i < texts.size(); i++) {
			if (texts[i]._id == (kind & 0xFFFF)) {
				game._hintLine += texts[i]._text;
				break;
			}
		}
	}
}

void Game::pumpEvents() {
	Common::Event event;
	Common::EventManager *manager = g_system->getEventManager();

	while (manager->pollEvent(event))
		handleEvent(event);
}

// the message of a key or of the mouse for the handler
static void sendInput(Game &game, int kind, int x, int y, int z) {
	game.post(new Message(0, kind, x, y, z, 1, 0, 0, 0));
}

// WndProc (461B20): the keys, the mouse
void Game::handleEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - 40);

		if (_mouseEnabled)
			sendInput(*this, 1006, _mouse.x, _mouse.y, 0);

		break;

	case Common::EVENT_LBUTTONDOWN:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - 40);

		if (_idleTimer)
			_idleTimer->start();

		sendInput(*this, 1001, _mouse.x, _mouse.y, 0);
		break;

	case Common::EVENT_LBUTTONUP:
		_mouse = Common::Point(event.mouse.x, event.mouse.y - 40);
		sendInput(*this, 1007, _mouse.x, _mouse.y, 0);
		break;

	case Common::EVENT_RBUTTONDOWN:
		if (_idleTimer)
			_idleTimer->start();

		sendInput(*this, 3340, 0, 0, 0);
		break;

	case Common::EVENT_KEYDOWN:
		if (_idleTimer)
			_idleTimer->start();

		switch (event.kbd.keycode) {
		case Common::KEYCODE_RETURN:
			sendInput(*this, 2000, 0, 0, 1);
			break;

		case Common::KEYCODE_SPACE:
			post(new Message(1717, 2004, 0, 0, 0, 1, 0, 0, 0));
			break;

		case Common::KEYCODE_LEFT:
			_lastKeyTime = g_system->getMillis();
			sendInput(*this, 1004, 0, 0, 0);
			break;

		case Common::KEYCODE_UP:
			_lastKeyTime = g_system->getMillis();
			sendInput(*this, 1002, 0, 0, 0);
			break;

		case Common::KEYCODE_RIGHT:
			_lastKeyTime = g_system->getMillis();
			sendInput(*this, 1005, 0, 0, 0);
			break;

		case Common::KEYCODE_DOWN:
			_lastKeyTime = g_system->getMillis();
			sendInput(*this, 1003, 0, 0, 0);
			break;

		case Common::KEYCODE_ESCAPE:
		case Common::KEYCODE_F12:
			warning("STUB/untested: the menu of the game (the key %d)", event.kbd.keycode);
			break;

		case Common::KEYCODE_F1:
			if (_menuAllowed)
				warning("STUB/untested: the menu of the game with the music (F1)");

			break;

		case Common::KEYCODE_F3:
			if (_hintLineAllowed)
				_hintsOn = !_hintsOn;

			break;

		default:
			break;
		}
		break;

	case Common::EVENT_KEYUP:
		switch (event.kbd.keycode) {
		case Common::KEYCODE_RETURN:
			sendInput(*this, 2004, 0, 0, 1);
			break;

		case Common::KEYCODE_UP:
			sendInput(*this, 3012, 0, 0, 0);
			break;

		case Common::KEYCODE_DOWN:
			sendInput(*this, 3013, 0, 0, 0);
			break;

		case Common::KEYCODE_LEFT:
			sendInput(*this, 3014, 0, 0, 0);
			break;

		case Common::KEYCODE_RIGHT:
			sendInput(*this, 3015, 0, 0, 0);
			break;

		default:
			break;
		}
		break;

	default:
		break;
	}
}

// App_onIdle (464690): 1/24 s, 1/12 s in the scene 702; a recorded run ticks at every call
void Game::onIdle(uint32 now) {
	if (_paused || !_scene)
		return;

	const uint32 limit = _scene->_sceneId != 702 ? 41 : 83;

	if (!determinismActive() && now - _lastTick < limit)
		return;

	_lastTick = now;
	tick();
}

// Game_tick (461460)
void Game::tick() {
	if (_redrawCount) {
		setScenePalette(false, true);
		_redrawCount--;
	}

	if (_menuState) {
		warning("STUB/untested: the menu of the game (state %d)", _menuState);
		_menuState = 0;
	}

	_frameCount++;
	_ctx = _play.get();

	if (_scene)
		_scene->render();

	drawStatusBar();
	flush(*_play);

	if (_scene && (!(_frameCount % 2) || _scene->_sceneId == 9 || _scene->_sceneId == 135 || _step == 19 || _scene->_sceneId == 702)) {
		post(new Message(0, 1008, 0, 0, 0, 1, 0, 0, 0));

		if (_scene)
			_scene->update(1);

		if (_advancePending)
			advance(-1);
	} else {
		post(new Message(0, 2001, 0, 0, 0, 1, 0, 0, 0));
	}
}

} // End of namespace Newbarmalei

} // End of namespace NGI
