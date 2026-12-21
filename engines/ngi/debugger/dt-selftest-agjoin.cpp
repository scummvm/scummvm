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

#include "common/debug.h"
#include "common/events.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/determinism.h"
#include "ngi/adv/anigames/module.h"
#include "ngi/adv/anigames/client/client.h"
#include "ngi/adv/anigames/client/office.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/ui/dialogs.h"
#include "ngi/adv/anigames/ui/goalscreens.h"
#include "ngi/adv/anigames/ui/finaldialog.h"
#include "ngi/adv/anigames/ui/mainmenu.h"
#include "ngi/adv/anigames/ui/messagedialog.h"

namespace NGI {
namespace DT {

namespace {

using namespace AniGames;

// The whole program, driven from the host: events go in, frames come out
class Join {
public:
	Join() : _module(static_cast<Module *>(g_ngi->_game.get())) {
	}

	void check(bool ok, const char *what) {
		_done++;

		if (!ok) {
			_failed++;
			debug("DT agjoin FAILED %s", what);
		}
	}

	App &app() { return *_module->app(); }
	Server &server() { return *_module->server(); }
	LeoGame &game() { return *_module->game(); }

	// the clocks of the program and of the client are stepped by the test
	void manualClocks() {
		app().timer().setManual(true);
		app().timer().advanceManual(g_system->getMillis());
		app().timer().update();
		client().pulser().useClock(&_clock);
	}

	Client &client() { return *static_cast<Client *>(server().client()); }

	// frames of 83 ms (the pulse of the client): the events that were pushed, then the frame
	void frames(int count) {
		for (int i = 0; i < count; i++) {
			_clock += 83;
			app().timer().advanceManual(83);
			_module->updateEvents();
			_module->updateScreen(83);
		}
	}

	void shot(const char *name) {
		debug("DT agjoin shot %s state %d client %d", name, app().state().state(), server().running() ? client().processor().gameKind() : 0);
		g_system->updateScreen();
		testShotNow();
	}

	void push(Common::EventType type, int x, int y) {
		Common::Event event;

		event.type = type;
		event.mouse = Common::Point(x, y);
		g_system->getEventManager()->pushEvent(event);
	}

	void key(Common::KeyCode code) {
		Common::Event event;

		event.type = Common::EVENT_KEYDOWN;
		event.kbd.keycode = code;
		g_system->getEventManager()->pushEvent(event);
		frames(1);
		event.type = Common::EVENT_KEYUP;
		g_system->getEventManager()->pushEvent(event);
		frames(1);
	}

	void click(int x, int y) {
		push(Common::EVENT_MOUSEMOVE, x, y);
		frames(1);
		push(Common::EVENT_LBUTTONDOWN, x, y);
		frames(1);
		push(Common::EVENT_LBUTTONUP, x, y);
		frames(1);
	}

	// the dialogs of the map are closed with ESC
	void closeDialogs() {
		for (int i = 0; i < 8 && app().frames().modals(); i++) {
			key(Common::KEYCODE_ESCAPE);
			frames(2);
		}
	}

	// an event of the game queue that starts a game of the client
	bool startByEvent(int event, int kind) {
		game()._events.push(event);

		for (int i = 0; i < 30 && !server().running(); i++)
			frames(1);

		return server().running() && client().processor().gameKind() == kind;
	}

	int members() { return game()._funds.get(Funds::kMembers); }
	int common() { return game()._funds.get(Funds::kCommon); }

	Module *_module;
	uint32 _clock = 0;
	uint _done = 0;
	uint _failed = 0;
};

void boot(Join &j) {
	j.check(j.app().state().state() == StateMachine::kIntro, "the program starts in the intro");
	j.check(j.server().running(), "the client runs in the intro");
	j.check(j.client().processor().gameKind() == 8, "the intro is the kind 8");
	j.manualClocks();
	j.frames(4);
	debug("DT agjoin boot state %d kind %d scene %d frames %u", j.app().state().state(), j.client().processor().gameKind(), j.client().processor().activeScene() ? j.client().processor().activeScene()->dataScene() : -1, j.client().frames());
	j.shot("intro_start");
	j.frames(60);
	j.shot("intro_later");
}

// ESC ends the intro: the greeting letter, then the main menu
void menu(Join &j) {
	j.key(Common::KEYCODE_ESCAPE);
	j.frames(3);
	debug("DT agjoin intro escape state %d running %d", j.app().state().state(), j.server().running());
	j.check(!j.server().running(), "the client is over after ESC");
	j.check(j.app().state().state() == StateMachine::kMainMenu, "the main menu state follows the intro");
	j.shot("greeting");
	j.key(Common::KEYCODE_ESCAPE);
	j.frames(3);
	debug("DT agjoin greeting closed state %d menu %d", j.app().state().state(), MainMenu::instance() ? 1 : 0);
	j.check(j.app().state().state() == StateMachine::kSystemMenu && MainMenu::instance(), "the system menu follows the letter");
	j.shot("main_menu");
}

// the new game of the menu
void newGame(Join &j) {
	j.click(515, 394);
	j.frames(3);
	j.shot("difficulty");
	j.click(735, 424);
	j.frames(5);
	debug("DT agjoin new game state %d running %d clients %d year %d", j.app().state().state(), j.server().running(), 0, j.game()._clock->year());
	j.check(j.app().state().state() == StateMachine::kPlay, "the new game is on the map");
	j.shot("map");
}

// the office of the leopard programme from its button on the map
void office(Join &j) {
	j.click(37, 288);
	j.frames(8);
	debug("DT agjoin office state %d running %d kind %d scene %d", j.app().state().state(), j.server().running(), j.client().processor().gameKind(), j.client().processor().activeScene() ? j.client().processor().activeScene()->dataScene() : -1);
	j.check(j.server().running() && j.client().processor().gameKind() == 1, "the office button starts the kind 1");
	j.shot("office");

	// the advisers work as advisers: the employees tell the problems they have solutions for
	for (int i = 0; i < 8; i++)
		j.server().adviser(i)->setMode(2);

	AniGames::Office *scene = static_cast<AniGames::Office *>(j.client().processor().activeScene());
	AniGames::Employee *employee = scene->current(2);
	int x = 0;
	int y = 0;
	bool found = false;

	for (y = 0; y < 680 && !found; y += 2) {
		for (x = 0; x < 1024 && !found; x += 2)
			found = j.client().gameSystem().objectAtPoint(x, y) == employee->ani()->_id;
	}

	j.check(found, "the employee of the third place is on the screen");
	j.click(x, y);

	for (int i = 0; i < 80 && !scene->window()->isShown(); i++)
		j.frames(1);

	debug("DT agjoin office adviser %d window shown %d variants %u", employee->adviserIndex(), scene->window()->isShown(), scene->window()->variantCount());
	j.check(scene->window()->isShown() && scene->window()->variantCount() > 0, "the adviser offers the answers he has");
	j.shot("office_window");

	// the first answer: the result goes to the server, the deal opens on the map
	const uint modals = j.app().frames().modals();
	const Common::Rect rect = scene->window()->variantRect(0);

	j.push(Common::EVENT_MOUSEMOVE, rect.left + rect.width() / 2, rect.top + rect.height() / 2);
	j.frames(1);
	j.click(rect.left + rect.width() / 2, rect.top + rect.height() / 2);
	j.frames(3);
	debug("DT agjoin office answer state %d running %d modals %u -> %u", j.app().state().state(), j.server().running(), modals, j.app().frames().modals());
	j.check(!j.server().running() && j.app().state().state() == StateMachine::kPlay, "the answer ends the office");
	j.check(j.app().frames().modals() > 0, "the deal of the answer is open");
	j.check(ScenarioDialog::instance(14) != nullptr, "the deal of the answer is the one of the adviser");
	j.shot("office_deal");
	j.closeDialogs();
	j.check(!j.app().frames().modals() && j.app().state().state() == StateMachine::kPlay, "the deal closes");

	// the office of the funds from its button, left by ESC: the result is -1 and nothing opens
	j.click(37, 348);
	j.frames(8);
	j.check(j.server().running() && j.client().processor().gameKind() == 2, "the second office button starts the kind 2");
	j.shot("office_funds");
	j.key(Common::KEYCODE_ESCAPE);
	j.frames(3);
	j.check(!j.server().running() && !j.app().frames().modals(), "ESC leaves the office without a deal");
}

// a game that an event starts, left with ESC, then the message of the result
void game(Join &j, int event, int kind, int message, const char *name) {
	const int common = j.common();
	const int members = j.members();

	j.check(j.startByEvent(event, kind), name);
	j.frames(40);
	debug("DT agjoin %s kind %d scene %d state %d modals %u passDelay %u", name, kind, j.client().processor().activeScene() ? j.client().processor().activeScene()->dataScene() : -1, j.app().state().state(),
	      j.app().frames().modals(), j._module->passDelay(0, false, false));
	j.check(j._module->passDelay(0, false, false) == 20, "the client game runs at the pace of its tick");
	j.check(j.app().frames().modals() == 1 && j.app().dispatcher().capture() == &j.server() && j.app().timer().isPaused(), "the client has the input, the tick and the clock");
	j.shot(name);
	for (int i = 0; i < 6 && j.server().running(); i++) {
		j.key(Common::KEYCODE_ESCAPE);
		j.frames(10);
	}

	debug("DT agjoin %s escape running %d state %d modals %u", name, j.server().running(), j.app().state().state(), j.app().frames().modals());
	j.check(!j.server().running() && j.app().state().state() == StateMachine::kPlay, "ESC ends the game and the map comes back");
	j.check(!j.app().timer().isPaused() && !j.app().dispatcher().capture(), "the clock and the input are given back");
	j.check(j.common() == common && j.members() == members, "no prize for a game that was left");
	j.check(j.app().frames().modals() == 1, "the message of the result is open");
	j.shot(message == 27 ? "photo_message" : "message");
	j.closeDialogs();
}

void miniGames(Join &j) {
	j.closeDialogs();
	game(j, 40, 3, 27, "photo");
	game(j, 41, 4, 30, "sea");
	game(j, 42, 5, 33, "talk_billy");
	game(j, 43, 6, 36, "talk_berezovsky");
	game(j, 44, 7, 39, "talk_madonna");
}

// the results of the games that are won, given at the end of a game that runs
void results(Join &j) {
	const ScenarioParams &params = j.game()._scenario->params();
	int members = j.members();
	int common = j.common();

	j.check(j.startByEvent(40, 3), "the photo hunt again");
	j.frames(10);
	j.client().processor().endGame();
	j.server().finish(3, params._photoGoal);
	j.frames(3);
	debug("DT agjoin photo result %d goal %d members %d -> %d modals %u", params._photoGoal, params._photoGoal, members, j.members(), j.app().frames().modals());
	j.check(j.members() == members + params._photoMembers && j.app().frames().modals() == 1, "the photos of the goal give the members and the message");
	j.shot("photo_success");
	j.closeDialogs();

	const double leopards = j.game()._leo.total();

	j.check(j.startByEvent(41, 4), "the boat raid again");
	j.frames(10);
	j.client().processor().endGame();
	j.server().finish(4, 0);
	j.frames(3);
	debug("DT agjoin sea lost leopards %.2f -> %.2f", leopards, j.game()._leo.total());
	j.check(j.game()._leo.total() < leopards && j.app().frames().modals() == 1, "the raid that failed costs a leopard and shows the message");
	j.closeDialogs();

	common = j.common();
	j.check(j.startByEvent(42, 5), "the talk again");
	j.frames(10);
	j.client().processor().endGame();
	j.server().finish(5, 1);
	j.frames(3);
	debug("DT agjoin talk prize %d common %d -> %d", params._prize[0], common, j.common());
	j.check(j.common() == common + params._prize[0] && j.app().frames().modals() == 1, "the talk that is won gives the prize and the message");
	j.shot("talk_success");
	j.closeDialogs();
}

// the saved game: the load restores the state, also during a game of the client
void saves(Join &j) {
	const int common = j.common();
	const Common::Error saved = j._module->saveGameState(1, "agjoin", false);

	j.check(saved.getCode() == Common::kNoError, "the game is saved");
	j.game()._funds.add(Funds::kCommon, 1234);
	j.check(j.common() == common + 1234, "the funds changed after the save");
	j.check(j.startByEvent(40, 3), "the photo hunt before the load");

	const Common::Error loaded = j._module->loadGameState(1);

	debug("DT agjoin load code %d common %d (saved %d) running %d state %d", loaded.getCode(), j.common(), common, j.server().running(), j.app().state().state());
	j.check(loaded.getCode() == Common::kNoError && j.common() == common, "the load restores the funds");
	j.check(!j.server().running() && j.app().state().state() == StateMachine::kPlay && !j.app().timer().isPaused(), "the load leaves the client game first");
	j.frames(5);
	j.shot("loaded");
}

// the end of the game: the leopards are saved, the outro runs, the final dialog follows
void ending(Join &j) {
	j.closeDialogs();
	j.game()._leo.add(2000);
	j.game()._clock->setSpeed(4);

	for (int i = 0; i < 600 && !j.server().running(); i++) {
		j._clock += 500;
		j.app().timer().advanceManual(500);
		j._module->updateEvents();
		j._module->updateScreen(500);
	}

	debug("DT agjoin end state %d running %d kind %d year %d", j.app().state().state(), j.server().running(), j.server().running() ? j.client().processor().gameKind() : 0, j.game()._clock->year());
	j.check(j.server().running() && j.client().processor().gameKind() == 9, "the end check starts the outro of the saved leopards");
	j.frames(30);
	j.shot("outro");
	j.key(Common::KEYCODE_ESCAPE);
	j.frames(10);
	debug("DT agjoin outro escape state %d running %d final %d", j.app().state().state(), j.server().running(), FinalDialog::instance() ? 1 : 0);
	j.check(!j.server().running() && j.app().state().state() == StateMachine::kOutro && FinalDialog::instance(), "the final dialog follows the outro");
	j.shot("final");
}

} // End of anonymous namespace

bool selfTestAnigamesJoin(const Common::String &what) {
	if (what != "agjoin")
		return false;

	Join j;

	boot(j);
	menu(j);
	newGame(j);
	office(j);
	miniGames(j);
	results(j);
	saves(j);
	ending(j);
	debug("DT agjoin checks %u failed %u", j._done, j._failed);

	return true;
}

} // namespace DT
} // namespace NGI
