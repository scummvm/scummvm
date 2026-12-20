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
	kKeySpace = 32,
	kTopBarScene = 1658,
	kHintWidth = 800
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

const App::Layout kLayout = { 965, 1658, 2316, 2454, 40, 80, 10, "b2000.gam" };

}

Game::Game() : App(kLayout), _parrot(*this), _flock(*this), _borrow(*this) {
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

// off_4E4070 (stageHandler)
void Game::dispatch(Message *message) {
	if (_handler)
		_handler(*this, message);
}

void Game::resetHandler() {
	_handler = globalHandler;
}

// App_createGame (4432D0) up to Game_start: the area above the scenes and the one below
void Game::openDisplay() {
	initDisplay();

	// rc.right = rc.left + 799, rc.bottom = rc.top + 479
	g_ngi->_sceneRect.right = g_ngi->_sceneRect.left + 799;
	g_ngi->_sceneRect.bottom = g_ngi->_sceneRect.top + 479;
}

// the cursors are in the exe of the game (the demo has its own)
const char *Game::cursorFile() const {
	return Common::File::exists(Common::Path("B2000.exe")) ? "B2000.exe" : "PLDEMO.EXE";
}

// Game_start (43B690): the status bar and the inventory file
void Game::createStatusBar(const Common::String &inventory) {
	_statusBar.reset(new StatusBar(*this));
	_statusBar->_inventory->load(inventory);
}

// Game_start (43B690)
void Game::loadTexts() {
	loadDialogTexts();
}

// App_createGame (4432D0) after Game_start: the intro movies
bool Game::showIntro() {
	// the Polish demo (442FE0) plays the logo only; the stage starts without the message 2004
	if (g_ngi->isDemo()) {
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

		return true;
	}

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

	return result != 3;
}

// App_parseCommandLine (444558) after App_createGame: the cursor is the hourglass
void Game::begun() {
	_paused = false;
	_mouseEnabled = true;
	setWaitCursor();
}

// App_windowProc (441050): the right button
void Game::rightButton(const Common::Event &event) {
	if (_idleTimer)
		_idleTimer->start();

	sendWindowInput(3340, 0, 0);
}

// App_windowProc (441050): the keys of the menu and of the help
void Game::keyDown(const Common::Event &event) {
	switch (event.kbd.keycode) {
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
}

// App_windowProc (441050) WM_CLOSE: the Polish demo shows its end screen first
void Game::windowClosing() {
	if (g_ngi->isDemo())
		showDemoEnd();
}

// Movie_play (411320): the menu object goes
void Game::movieStarted() {
	dropMenu();
}

// Movie_onFrame (411690)
void Game::movieCue() {
	drawSubtitles();
}

// InterfaceMenu_run (40F6D0): the menu of the escape key in a movie
int Game::movieEscape() {
	return runInterfaceMenu(*this);
}

// globalMessageHandler (47D240)
void Game::globalHandler(Game &game, Message *message) {
	Core::globalHandler(game, message);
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
	refreshPalette();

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

		watchHero();

		if (_advancePending)
			advance(-1);
	} else {
		if (_menu)
			_menu->updateFrame();

		post(new Message(0, 2001, 0, 0, 0, 1, 0, 0, 0));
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
