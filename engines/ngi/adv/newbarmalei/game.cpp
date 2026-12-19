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
#include "ngi/adv/newbarmalei/menu.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/quiz.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {

namespace Newbarmalei {

// ShowCursor
void Game::showCursor(bool shown) {
	CursorMan.showMouse(shown);
}

// SetCursor
void Game::setCursor(int kind) {
	_cursors.set(kind);
}

Game::Game() : _sound(this), _parrot(*this), _flock(*this), _borrow(*this) {
}

// App_ExitInstance (464550): the progress is written to game.lvl
Game::~Game() {
	if (_play)
		saveProgress();

	// WM_DESTROY (461B20): Stage_unloadScene, then Game_shutdown (462A50)
	if (_scene)
		unloadScene();

	g_ngi->_globalMessageQueueList->compact();

	// GlobalMessageQueueList_dtor_ (46E120) does not delete the queues that are left
	g_ngi->_globalMessageQueueList->Common::Array<MessageQueue *>::clear();
}

// palette_fade (4799C0): the palette that the fades work on is the one of palette_set
void Game::fadePalette(int mode, int steps, int delta, bool tick) {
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

		if (!(step % 5)) {
			_sound.fadeOutStep(mode);

			if (tick)
				this->tick();
		}

		if (!determinismActive())
			g_system->delayMillis(5);
	}

	if (steps == 256 && delta == -1)
		_hasCurrent = false;
}

// palette_fadeIn (479C30): the colours without their darkest component
void fadeInLower(const byte *bgr0, byte *lower) {
	for (int e = 0; e < 256; e++) {
		const byte *target = bgr0 + 4 * e;
		const byte low = MIN(MIN(target[0], target[1]), target[2]);

		for (int c = 0; c < 3; c++)
			lower[4 * e + c] = target[c] - low;
	}
}

// palette_fadeIn (479C30): one step; level counts from 255 down, bright enough colours grow by one
void fadeInStepOf(const byte *bgr0, const byte *lower, byte *shown, int level) {
	for (int e = 0; e < 256; e++) {
		const byte *target = bgr0 + 4 * e;
		const byte *part = lower + 4 * e;
		byte *now = shown + 4 * e;

		if (MAX(MAX(target[0], target[1]), target[2]) < level)
			continue;

		bool changed = false;
		// the labels of the original: 21, 24 and 26
		int entry = 21;

		if (!part[0] && now[2] - now[1] == part[2] - part[1])
			entry = 26;

		if (entry == 21) {
			if (part[1] || now[2] - now[0] != part[2] - part[0])
				entry = 24;
			else
				entry = 26;
		}

		if (entry == 24) {
			if (!part[2] && now[1] - now[0] == part[1] - part[0]) {
				entry = 26;
			} else if (now[2] < part[2] || now[1] < part[1] || now[0] < part[0]) {
				if (part[2] <= part[1] || part[2] <= part[0]) {
					if (part[1] <= part[0])
						now[0]++;
					else
						now[1]++;
				} else {
					now[2]++;
				}

				changed = true;
			}
		}

		if (entry == 26) {
			if (now[2] < part[2]) {
				changed = true;
				now[2]++;
			}

			if (now[1] < part[1]) {
				changed = true;
				now[1]++;
			}

			if (now[0] < part[0]) {
				now[0]++;
				changed = true;
			}
		}

		if (!changed && now[2] < target[2]) {
			now[2]++;
			now[1]++;
			now[0]++;
		}
	}
}

// palette_fadeIn (479C30): every colour grows by one on a step, the brightest ones first
void Game::fadeInPalette(const byte *bgr0, int mode) {
	byte lower[1024] = {};
	byte shown[1024] = {};

	fadeInLower(bgr0, lower);

	for (int i = 255; i >= 0; i--) {
		fadeInStepOf(bgr0, lower, shown, i);
		setPalette(shown);
		show(_indexed.getBounds());
		_sound.fadeInStep(mode);

		if (!determinismActive())
			g_system->delayMillis(3);
	}

	setCurrentPalette(bgr0);
}

// Scene_setPalette (46B9C0)
void Game::setScenePalette(bool fade, bool render) {
	setScenePalette(_scene, fade, render);
}

void Game::setScenePalette(Scene *scene, bool fade, bool render) {
	if (!scene)
		return;

	const byte *colors = scene->colors();

	if (!colors)
		return;

	if (fade) {
		if (_ctx && render)
			scene->render();

		fadePalette(-1, 256, -1, true);

		if (_ctx && render)
			flush(*_ctx);

		_sound.disc().volumeTick(1);
		fadeInPalette(colors, 1);
	} else {
		if (_ctx && render) {
			scene->render();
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
		fadePalette(0, 256, -1, true);
	else if (fadeToBlack)
		fadePalette(0, 256, -1, false);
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
		setScenePalette(waiting, false, false);
		_hasCurrent = false;
	}
}

// Game_drawStatusBar (460BE0)
void Game::drawStatusBar(bool clear) {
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

// Scene_playRandomAmbientMessage (44B1B0)
void Game::playRandomAmbientMessage() {
	// crash guard: a list without entries sends nothing
	if (!_ambientList || !_ambientCount || randomNumber() % 30)
		return;

	const int kind = _ambientList[randomNumber() % _ambientCount];
	Message *message = new Message(0, kind, 0, 0, 0, 1, 0, 0, 0);

	globalHandler(*this, message);
	delete message;
}

// FlagSet_mark (44B0A0)
void RandomPicker::mark(int number) {
	if (number < 0 || number >= _count)
		return;

	if (!_taken[number])
		_left--;

	_out[number] = 1;
	_taken[number] = 1;

	if (!_left)
		refill();
}

// FlagSet_reset (44B120)
void RandomPicker::reset() {
	for (int i = 0; i < _count; i++) {
		_out[i] = 0;
		_taken[i] = 0;
	}

	_left = _count;
}

// FlagSet_refill (44B160)
void RandomPicker::refill() {
	if (_left)
		return;

	_left = _count;

	for (int i = 0; i < _count; i++) {
		_taken[i] = _out[i];

		if (_taken[i])
			_left--;
	}
}

// array_hasDuplicateAt (464760)
bool hasDuplicateAt(const int *array, int index, int count) {
	for (int i = 0; i < count; i++) {
		if (i != index && array[i] == array[index])
			return true;
	}

	return false;
}

int randomNumber() {
	return g_ngi->_rnd.getRandomNumber(32767);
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

// sub_47D6A0
void TimedCommand::startAt(int counter) {
	if (counter != -1)
		_counter = counter;

	_running = true;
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

// staticANIObjectCallback (47C370): the frame goes back instead of forward
void staticAniCallback(int *frame) {
	--*frame;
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
			ani->_callback2 = message->_z ? staticAniCallback : nullptr;
		}

		return;

	case 1018:
		if (ani) {
			Ani::setStepMove(ani, 0, 0, message->_x, message->_y);

			if (ani->currMovement()) {
				Phase *phase = ani->currMovement()->getPhase(ani->currMovement()->_curFrame);

				if (phase)
					phase->_secondMessage = 0;
			}
		}

		return;

	case 17608:
		if (game._groups)
			game._groups->setFlag(message->_parentId & 0xFFFF, message->_z != 0);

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
				game._hintCountdown = 0;
				game._hintLine += texts[i]._text;
				break;
			}
		}
	}

	game._sound.onMessage(kind);
}

// the messages that the scene code posts to the window (WndProc 461B20)
void Game::postWindowMessage(int message, int value) {
	_posted.push_back(Common::Pair<int, int>(message, value));
}

bool Game::aniPosition(uint16 aniId, int &x, int &y) {
	AniObject *ani = _scene ? _scene->aniById(aniId, 0) : nullptr;

	if (!ani)
		return false;

	x = ani->pivotX();
	y = ani->pivotY();

	return true;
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

// WndProc (461B20): the keys, the mouse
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
			if (_menu)
				closeMenu();
			else
				openMenu(-1);

			break;

		case Common::KEYCODE_q:
			if (_menu) {
				_active = false;
				g_ngi->quitGame();
			}

			break;

		case Common::KEYCODE_F1:
			if (_menu)
				closeMenu();
			else if (_menuAllowed)
				openMenu(musicTrack());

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
			sendWindowInput(2004, 0, 0, 1);
			break;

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

// App_onIdle (464690): 1/24 s, 1/12 s in the scene 702; a recorded run ticks at every call
void Game::onIdle(uint32 now) {
	if (!_active || _paused || !_scene)
		return;

	const uint32 limit = _scene->_sceneId != 702 ? 41 : 83;

	if (!determinismActive() && _frameLimiter && now - _lastTick < limit)
		return;

	_lastTick = now;
	tick();
}

// Game_tick (461460)
void Game::tick() {
	if (_redrawCount && _active) {
		setScenePalette(false, true);
		_redrawCount--;
	}

	if (_menu && (_menu->_state == 2)) {
		tickMenu();

		return;
	}

	tickMenu();

	_frameCount++;

	if (_scene)
		_scene->render();

	drawStatusBar();
	drawHintText();
	updateFps();
	flush(*_play);

	const int sceneId = _scene ? _scene->_sceneId : 0;

	if (_menu && (_step == 0 || _step == 2 || _step == 9 || (_step >= 13 && _step <= 15) || (_step >= 17 && _step <= 19))) {
		_menu->drawShadow();

		return;
	}

	if (_scene && (!(_frameCount % 2) || sceneId == 9 || sceneId == 135 || _step == 19 || sceneId == 702)) {
		tickTimed(_idleTimer);
		post(new Message(0, 1008, 0, 0, 0, 1, 0, 0, 0));

		if (_scene)
			_scene->update(1);

		if (_hero && (_hero->_flags & 1) && _hero->currMovement()) {
			const int id = _hero->currMovement()->_id;

			if (id != 295 && id != 523 && _idleTimer)
				_idleTimer->start();
		}

		if (_advancePending)
			advance(-1);
	} else {
		if (_menu)
			_menu->drawShadow();

		post(new Message(0, 2001, 0, 0, 0, 1, 0, 0, 0));
	}
}

// TimedCommand_tick (47D6D0)
void Game::tickTimed(TimedCommand *command) {
	if (!command || !command->_running)
		return;

	command->_counter++;

	if (command->_counter < command->_limit)
		return;

	command->_running = false;
	post(command->_message, false);

	if (!command->_once) {
		if (command->_start != -1)
			command->_counter = command->_start;

		command->_running = true;
	}
}

} // End of namespace Newbarmalei

} // End of namespace NGI
