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

#include "common/array.h"
#include "common/debug.h"
#include "common/events.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei2000/demo.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/menu.h"
#include "ngi/adv/barmalei2000/scene2886.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;

struct Check {
	uint _done = 0;
	uint _failed = 0;

	void expect(bool condition, const char *what, int a = 0, int b = 0) {
		_done++;

		if (!condition) {
			_failed++;
			debug("DT b2kpl FAILED %s %d %d", what, a, b);
		}
	}
};

enum {
	kNoExit = -1
};

// the stages that the Polish demo plays and the exits of the table of the demo (dword_4CDB28)
const int kDemoStages[5] = { 5, 22, 23, 25, 26 };

void send(Game &game, int cmd, int x = 0, int y = 0, int parent = 0, int z = 0) {
	Message message(parent, cmd, x, y, 0, 1, 0, 0, 0);

	message._z = z;
	game._handler(game, &message);
}

void ticks(Game &game, int count) {
	for (int i = 0; i < count && game._active; i++)
		game.tick();
}

Common::Point middleOf(InterfaceMenu *menu, int index) {
	const Common::Rect rect = InterfaceMenu::rectOf(menu->_exitTables, index);
	const Common::Point top = menu->origin();

	return Common::Point(top.x - g_ngi->_sceneRect.left + (rect.left + rect.right) / 2, top.y - g_ngi->_sceneRect.top + (rect.top + rect.bottom) / 2);
}

void click(Game &game, const Common::Point &point) {
	send(game, 1001, point.x, point.y);
	send(game, 1007, point.x, point.y);
}

void push(Common::EventType type, int x = 0, int y = 0, int key = 0) {
	Common::Event event;

	event.type = type;
	event.mouse = Common::Point(x, y);
	event.kbd.keycode = static_cast<Common::KeyCode>(key);
	g_system->getEventManager()->pushEvent(event);
}

// the table of the exits: the demo has its own exits for the stages 5 and 26 and none for the
// stages it does not play; the full game has its table
void testTables(Check &check) {
	if (!g_ngi->isDemo()) {
		check.expect(Game::table(5)._next[2] == 1 && Game::table(26)._next[1] == 24 && Game::table(1)._next[0] == 0, "table of the full game");

		return;
	}

	check.expect(Game::table(5)._next[0] == kNoExit && Game::table(5)._next[1] == kNoExit && Game::table(5)._next[2] == 22 && Game::table(5)._next[3] == kNoExit && Game::table(5)._next[4] == kNoExit, "exits of the stage 5");
	check.expect(Game::table(22)._next[0] == kNoExit && Game::table(22)._next[1] == 23 && Game::table(22)._next[2] == kNoExit && Game::table(22)._next[3] == 22 && Game::table(22)._next[4] == kNoExit, "exits of the stage 22");
	check.expect(Game::table(23)._next[0] == kNoExit && Game::table(23)._next[1] == kNoExit && Game::table(23)._next[2] == 25 && Game::table(23)._next[3] == 26 && Game::table(23)._next[4] == kNoExit, "exits of the stage 23");
	check.expect(Game::table(26)._next[0] == kNoExit && Game::table(26)._next[1] == kNoExit && Game::table(26)._next[2] == 23 && Game::table(26)._next[3] == kNoExit && Game::table(26)._next[4] == kNoExit, "exits of the stage 26");

	int open = 0;

	for (int stage = 0; stage < Game::kStages; stage++) {
		bool plays = false;

		for (int i = 0; i < 5; i++)
			plays |= kDemoStages[i] == stage;

		for (int e = 0; e < StageTable::kExits && !plays; e++)
			open += Game::table(stage)._next[e] != kNoExit;
	}

	check.expect(open == 0, "no exit in the stages the demo does not play", open);

	// the scenes of the stages are those of the full game
	check.expect(Game::table(5)._scenes[0] == 2917 && Game::table(22)._scenes[0] == 106 && Game::table(23)._scenes[0] == 2805 && Game::table(25)._scenes[0] == 2887 && Game::table(26)._scenes[0] == 2886, "scenes of the demo stages");
}

// the end screen: what waits is dropped, a key or the press of the left button ends it
void testEndScreen(Game &game, Check &check) {
	Common::List<Common::Event> saved = game._events;

	game._events.clear();

	Common::Event event;

	event.type = Common::EVENT_KEYDOWN;
	game._events.push_back(event);
	event.type = Common::EVENT_MOUSEMOVE;
	game._events.push_back(event);
	event.type = Common::EVENT_LBUTTONUP;
	game._events.push_back(event);
	event.type = Common::EVENT_RBUTTONDOWN;
	game._events.push_back(event);
	event.type = Common::EVENT_WHEELUP;
	game._events.push_back(event);
	event.type = Common::EVENT_FOCUS_LOST;
	game._events.push_back(event);
	dropInput(game);
	check.expect(game._events.size() == 1 && game._events.front().type == Common::EVENT_FOCUS_LOST, "the key and mouse events are dropped", game._events.size());
	game._events.clear();

	// the left press ends it; the moves and the other buttons before it are taken, what follows stays
	push(Common::EVENT_MOUSEMOVE, 10, 10);
	push(Common::EVENT_RBUTTONDOWN, 10, 10);
	push(Common::EVENT_LBUTTONUP, 10, 10);
	push(Common::EVENT_LBUTTONDOWN, 10, 10);
	push(Common::EVENT_MOUSEMOVE, 20, 20);
	check.expect(waitForEnd(game) == 'd', "the left press is what ended it");
	check.expect(game._events.size() == 1 && game._events.front().type == Common::EVENT_MOUSEMOVE, "the press of the left button ends the wait", game._events.size());
	game._events.clear();

	// a key message ends it, the release of a key too
	push(Common::EVENT_MOUSEMOVE, 10, 10);
	push(Common::EVENT_KEYUP, 0, 0, Common::KEYCODE_a);
	waitForEnd(game);
	check.expect(game._events.size() == 1 && game._events.front().type == Common::EVENT_MOUSEMOVE, "a key release ends the wait", game._events.size());
	game._events.clear();

	push(Common::EVENT_KEYDOWN, 0, 0, Common::KEYCODE_SPACE);
	waitForEnd(game);
	check.expect(game._events.empty(), "a key press ends the wait", game._events.size());

	// every string of one to four events with a key or a left press: the wait ends as in the model
	Common::String decisions;
	int cases = 0;

	for (int length = 1; length <= 4; length++) {
		int total = 1;

		for (int i = 0; i < length; i++)
			total *= 6;

		for (int number = 0; number < total; number++) {
			static const char kLetters[] = "mdurkK";
			char letters[5] = { 0, 0, 0, 0, 0 };
			int rest = number;
			bool ends = false;

			// the first letter is the most significant one
			for (int i = length - 1; i >= 0; i--) {
				letters[i] = kLetters[rest % 6];
				rest /= 6;
				ends |= letters[i] == 'k' || letters[i] == 'K' || letters[i] == 'd';
			}

			if (!ends)
				continue;

			game._events.clear();

			for (int i = 0; i < length; i++) {
				switch (letters[i]) {
				case 'm':
					push(Common::EVENT_MOUSEMOVE, 5, 5);
					break;

				case 'd':
					push(Common::EVENT_LBUTTONDOWN, 5, 5);
					break;

				case 'u':
					push(Common::EVENT_LBUTTONUP, 5, 5);
					break;

				case 'r':
					push(Common::EVENT_RBUTTONDOWN, 5, 5);
					break;

				case 'k':
					push(Common::EVENT_KEYDOWN, 0, 0, Common::KEYCODE_a);
					break;

				default:
					push(Common::EVENT_KEYUP, 0, 0, Common::KEYCODE_a);
					break;
				}
			}

			decisions += waitForEnd(game);
			cases++;
		}
	}

	debug("DT b2kpl decisions %d %s", cases, decisions.c_str());
	check.expect(cases == 1434, "cases of the wait", cases);
	game._events = saved;
}

// the close message: the game asks for it at the end of a stage without an exit; a second is void
void testClose(Game &game, Check &check) {
	const bool active = game._active;
	const int stage = game._stage;
	const int exitCode = game._exitCode;

	game._posted.clear();
	game.postClose();
	check.expect(game._posted.size() == 1 && game._posted[0].first == 0x10 && !game._active, "postClose posts WM_CLOSE and stops the ticks", game._posted.size());
	game._posted.clear();
	game._active = true;

	// a stage with no next stage: Stage_advance closes the window
	if (game.table(stage)._next[0] == kNoExit) {
		game._exitCode = 0;
		game.advance(-1);
		check.expect(game._posted.size() == 1 && game._posted[0].first == 0x10 && !game._active && game._stage == stage, "no next stage closes the window", game._posted.size(), game._stage);
		game._posted.clear();
		game._active = true;
	}

	// the demo has the exit 2 of the stage 5 and exits 2 and 3 of 23 only; the full game has more
	game._closing = true;
	game.closeWindow();
	check.expect(game._closing, "a second close message is not carried out");
	game._closing = false;
	game._exitCode = exitCode;
	game._active = active;
}

// the stage 26: the demo ends where the full game goes to the scene 3944
void testStage26(Game &game, Check &check) {
	TreasureState &room = treasureState();

	if (game._stage != 26)
		return;

	check.expect(game._scene && game._scene->_sceneId == 2886, "stage 26 runs", game._scene ? game._scene->_sceneId : -1);

	game._posted.clear();
	room._switchPending = false;
	send(game, 130, 0, 0, 0, 1);
	check.expect(room._switchPending, "the message 130 with 1 asks for the end");

	// the message of the tick of the stage (1008)
	send(game, 1008);

	if (g_ngi->isDemo()) {
		check.expect(game._posted.size() == 1 && game._posted[0].first == 0x10, "the demo posts WM_CLOSE", game._posted.size());
		check.expect(!game._active, "the ticks stop with the close message");
		check.expect(game._scene && game._scene->_sceneId == 2886, "the scene 3944 does not start", game._scene ? game._scene->_sceneId : -1);
		game._posted.clear();
		game._active = true;
		room._switchPending = false;
	} else {
		check.expect(game._posted.empty() && game._scene && game._scene->_sceneId == 3944, "the full game goes to the scene 3944", game._scene ? game._scene->_sceneId : -1);
	}
}

// the menu of the demo: the save button closes it, the load screen loads nothing
void testMenu(Game &game, Check &check) {
	if (!g_ngi->isDemo() || !game._scene)
		return;

	const int stage = game._stage;

	game.openMenu(-1);
	ticks(game, 60);

	InterfaceMenu *menu = game._menu.get();

	check.expect(menu && menu->_state == InterfaceMenu::kActive, "the menu is open", menu ? menu->_state : -9);

	if (!menu)
		return;

	// the save button: no save screen, the menu closes
	click(game, middleOf(menu, 1));
	menu = game._menu.get();
	check.expect(menu && menu->_state == InterfaceMenu::kClosed && game._stage == stage, "the save button closes the menu", menu ? menu->_state : -9);
	ticks(game, 2);
	check.expect(!game._menu, "the closed menu goes");

	// the load screen: a click on the slots screen (a press and a release) closes it; no game loads
	game.openMenu(-1);
	ticks(game, 60);
	menu = game._menu.get();

	if (!menu) {
		check.expect(false, "the menu opens again");

		return;
	}

	const Common::Point load = middleOf(menu, 0);

	push(Common::EVENT_MOUSEMOVE, 400, 300);
	push(Common::EVENT_LBUTTONDOWN, 400, 300);
	push(Common::EVENT_LBUTTONUP, 400, 300);
	click(game, load);
	menu = game._menu.get();
	check.expect(menu && menu->_state == InterfaceMenu::kClosed && game._stage == stage, "the load screen closes with a click", menu ? menu->_state : -9);
	ticks(game, 2);
	check.expect(!game._menu, "the menu went");

	// ESC closes the load screen too
	game.openMenu(-1);
	ticks(game, 60);
	menu = game._menu.get();

	if (menu) {
		const Common::Point again = middleOf(menu, 0);

		push(Common::EVENT_KEYDOWN, 0, 0, Common::KEYCODE_ESCAPE);
		click(game, again);
		menu = game._menu.get();
		check.expect(menu && menu->_state == InterfaceMenu::kClosed && game._stage == stage, "ESC closes the load screen", menu ? menu->_state : -9);
	}

	game._menu.reset();
	game._events.clear();
}

// the stages of the demo in the order of its exits: every one starts and runs on the demo data
void testChain(Game &game, Check &check) {
	if (!g_ngi->isDemo() || game._stage != 5)
		return;

	// the exit that leaves the stage and the stage and scene that it leads to
	static const int kSteps[6][3] = {
		{ 2, 22, 106 },
		{ 1, 23, 2805 },
		{ 3, 26, 2886 },
		{ 2, 23, 2805 },
		{ 2, 25, 2887 },
		{ 1, 25, 2887 }
	};

	game._statusBar->_inventory->setItemState(7, 1);
	game._statusBar->_inventory->setItemState(1, 1);

	for (int i = 0; i < 6; i++) {
		const int before = game._stage;

		ticks(game, 600);
		game._exitCode = kSteps[i][0];
		game.advance(-1);

		if (i == 5) {
			// the exit 1 of the stage 25 is not there: the stage stays, the window closes
			check.expect(game._stage == before && game._posted.size() == 1 && game._posted[0].first == 0x10, "no exit from the stage 25", game._stage, static_cast<int>(game._posted.size()));
			game._posted.clear();
			game._active = true;
			break;
		}

		check.expect(game._stage == kSteps[i][1], "stage switch", before, game._stage);
		check.expect(game._scene && game._scene->_sceneId == kSteps[i][2], "scene of the stage", kSteps[i][1], game._scene ? game._scene->_sceneId : -1);

		// the two items are spent at every switch of the demo (43DFA0)
		check.expect(game._statusBar->_inventory->itemState(7) == 2 && game._statusBar->_inventory->itemState(1) == 2, "items 7 and 1 spent", game._statusBar->_inventory->itemState(7), game._statusBar->_inventory->itemState(1));
		game._statusBar->_inventory->setItemState(7, 1);
		game._statusBar->_inventory->setItemState(1, 1);
	}

	ticks(game, 600);
}

} // End of anonymous namespace

void selfTestB2kPl() {
	Game *game = activeGame();
	Check check;

	if (!game || !game->_statusBar || !game->_status) {
		debug("DT b2kpl FAILED: no game");

		return;
	}

	debug("DT b2kpl demo %d stage %d", g_ngi->isDemo(), game->_stage);
	check.expect(!g_ngi->isDemo() || game->_stage == 5 || game->_stage == 22 || game->_stage == 23 || game->_stage == 25 || game->_stage == 26, "the demo starts a stage it plays", game->_stage);
	testTables(check);
	testEndScreen(*game, check);
	testClose(*game, check);
	testStage26(*game, check);
	testMenu(*game, check);
	testChain(*game, check);
	debug("DT b2kpl checks %u failed %u", check._done, check._failed);
}

} // namespace DT
} // namespace NGI
