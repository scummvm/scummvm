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
	kKeySpace = 32,
	kOwlMusicId = 484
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

const App::Layout kLayout = { 117, 123, 284, 285, 0, 120, Game::kStartStage, "Halge.gam" };

}

Game::Game() : App(kLayout), _help(new HelpManager(*this)), _frame(new ScreenFrame(*this)), _mainRoom(new MainRoom(*this)) {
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

// stageHandler (4FE5AC)
void Game::dispatch(Message *message) {
	if (_handler)
		_handler(*this, message);
}

void Game::resetHandler() {
	_handler = globalHandler;
}

// App_createWindowAndInit (40E480): the play area and the strip below it (clipped at 600)
void Game::openDisplay() {
	initDisplay(Common::Rect(0, 0, 800, 516), Common::Rect(0, 516, 800, 636));
}

const char *Game::cursorFile() const {
	return "Halge.exe";
}

// Stage_start (409FF0): the status bar and the inventory file
void Game::createStatusBar(const Common::String &inventory) {
	_statusBar.reset(new StatusBar(*this));
	_statusBar->_inventory->load(inventory);
}

// App_createWindowAndInit after Stage_start: the intro movie
bool Game::showIntro() {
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

	return result != 3;
}

// App_InitInstance (40ECD0): the switch -c
bool Game::parseSwitch(const Common::String &token) {
	if (!token.hasPrefix("-c"))
		return false;

	_cheatKey = true;

	return true;
}

// App_WndProc (40D520): the right button
void Game::rightButton(const Common::Event &event) {
	_mouse = event.mouse;

	if (_idleTimer)
		_idleTimer->start();

	sendWindowInput(111111, _mouse.x, _mouse.y);
}

// App_WndProc (40D520): the keys of the help and of the owl
void Game::keyDown(const Common::Event &event) {
	switch (event.kbd.keycode) {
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
}

// Movie_escapeCallback (440450): the waiting keys go and the movie ends
int Game::movieEscape() {
	int key = 0;

	while (peekKey(key) && !g_ngi->shouldQuit())
		removeKey();

	return 1;
}

// globalMessageHandler (47D240)
void Game::globalHandler(Game &game, Message *message) {
	Core::globalHandler(game, message);
}

// Game_tick (40CDB0)
void Game::tick() {
	refreshPalette();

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

		watchHero();

		if (_globals._nextStage || (_advancePending && (advance(-1), _globals._nextStage))) {
			if (_advancePending)
				advance(_globals._nextStage);
		}
	} else {
		post(new Message(0, 2001, 0, 0, 0, 1, 0, 0, 0));
	}
}

Game *activeGame() {
	return dynamic_cast<Game *>(Barmalei::activeCore());
}

} // End of namespace Halge

} // End of namespace NGI
