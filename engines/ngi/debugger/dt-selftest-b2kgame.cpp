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
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/ngi32vrt.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei/scene.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;

struct Check {
	const char *_name;
	uint _failed = 0;
	uint _checks = 0;

	explicit Check(const char *name) : _name(name) {
	}

	void expect(bool condition, const char *what, int a = 0, int b = 0) {
		_checks++;

		if (!condition) {
			_failed++;
			debug("DT %s FAILED %s %d %d", _name, what, a, b);
		}
	}
};

// the messages that the code under test posts: kind, place and parent
struct Posted {
	int _cmd;
	int _x;
	int _y;
	int _z;
	int _parent;
};

Posted g_posted[64];
uint g_postedCount = 0;

void recordMessage(Game &game, Message *message) {
	if (g_postedCount < 64) {
		Posted posted = {message->_cmd, message->_x, message->_y, message->_z, message->_parentId};

		g_posted[g_postedCount++] = posted;
	}
}

Common::Event keyEvent(Common::EventType type, Common::KeyCode code) {
	Common::Event event;

	event.type = type;
	event.kbd.keycode = code;

	return event;
}

Common::Event mouseEvent(Common::EventType type, int x, int y) {
	Common::Event event;

	event.type = type;
	event.mouse = Common::Point(x, y);

	return event;
}

// the tables of the stages: independent expectations read from the data of the exe
void testTables(Check &check) {
	// next stage after the exit: stage 0 has the exit 1, stage 1 the exits 0, 1 and 2
	check.expect(Game::table(0)._next[1] == 1 && Game::table(0)._next[0] == -1, "exits of the stage 0");
	check.expect(Game::table(1)._next[0] == 0 && Game::table(1)._next[1] == 2 && Game::table(1)._next[2] == 5, "exits of the stage 1");
	check.expect(Game::table(4)._next[3] == 28, "exit 3 of the stage 4");
	check.expect(Game::table(22)._scenes[0] == 106 && Game::table(24)._scenes[1] == 3242, "scenes of the stages 22 and 24");
	check.expect(Game::table(28)._loadScreen == false && Game::table(29)._loadScreen == false && Game::table(27)._loadScreen, "loading screen flags");
	check.expect(Game::table(1)._keep[0] == 568 && Game::table(1)._keep[2] == 183, "keep list of the stage 1");
	check.expect(Game::table(99)._scenes[0] == 1673, "a stage outside the table asks for the first one");
}

// the switches of the command line (App_initInstance 4444F0)
void testSwitches(Check &check) {
	Game game;

	game.parseSwitches("-sc12 -i -a -f -t -x -s -m -d -inv5.inv -r37 -l -b -j other.gam");
	check.expect(game._startStage == 12, "switch sc");
	check.expect(!game._playIntro, "switch i toggles the intro");
	check.expect(!game._autoAdvance, "switch a toggles the advance");
	check.expect(game._showFps && !game._frameLimiter && !game._useMmx && !game._soundWanted && game._switchM && !game._tuneDirectDraw, "plain switches");
	check.expect(game._inventoryFile == "5.inv", "switch inv");
	check.expect(game._progressFlags == 37, "switch r");
	check.expect(game._projectName == "other.gam", "the project name");
}

// the mapping of the window messages (App_windowProc 441050)
void testInput(Game &game, Check &check) {
	Barmalei2000::MessageHandler saved = game._handler;

	game._handler = recordMessage;
	g_postedCount = 0;

	game.handleEvent(keyEvent(Common::EVENT_KEYDOWN, Common::KEYCODE_RETURN));
	game.handleEvent(keyEvent(Common::EVENT_KEYDOWN, Common::KEYCODE_SPACE));
	game.handleEvent(keyEvent(Common::EVENT_KEYDOWN, Common::KEYCODE_LEFT));
	game.handleEvent(keyEvent(Common::EVENT_KEYDOWN, Common::KEYCODE_UP));
	game.handleEvent(keyEvent(Common::EVENT_KEYDOWN, Common::KEYCODE_RIGHT));
	game.handleEvent(keyEvent(Common::EVENT_KEYDOWN, Common::KEYCODE_DOWN));
	game.handleEvent(keyEvent(Common::EVENT_KEYUP, Common::KEYCODE_LEFT));
	game.handleEvent(keyEvent(Common::EVENT_KEYUP, Common::KEYCODE_UP));
	game.handleEvent(keyEvent(Common::EVENT_KEYUP, Common::KEYCODE_RIGHT));
	game.handleEvent(keyEvent(Common::EVENT_KEYUP, Common::KEYCODE_DOWN));
	game.handleEvent(keyEvent(Common::EVENT_KEYUP, Common::KEYCODE_RETURN));
	game.handleEvent(mouseEvent(Common::EVENT_LBUTTONDOWN, 100, 240));
	game.handleEvent(mouseEvent(Common::EVENT_LBUTTONUP, 100, 240));
	game.handleEvent(mouseEvent(Common::EVENT_MOUSEMOVE, 300, 340));
	game.handleEvent(mouseEvent(Common::EVENT_RBUTTONDOWN, 5, 5));

	const int expected[][2] = {
		{2000, 1}, {2004, 0}, {1004, 0}, {1002, 0}, {1005, 0}, {1003, 0}, {3014, 0}, {3012, 0}, {3015, 0}, {3013, 0},
		{1001, 0}, {1007, 0}, {1006, 0}, {3340, 0}
	};

	check.expect(g_postedCount == 14, "messages posted by the keys and the mouse", g_postedCount);

	for (uint i = 0; i < g_postedCount && i < 14; i++) {
		check.expect(g_posted[i]._cmd == expected[i][0], "message kind", i, g_posted[i]._cmd);
		check.expect(g_posted[i]._z == expected[i][1], "message z", i, g_posted[i]._z);
	}

	check.expect(g_posted[1]._parent == 1717, "space has the parent 1717");
	// the mouse is shown in the play area: the top bar of 40 lines is taken off
	check.expect(g_posted[10]._x == 100 && g_posted[10]._y == 200, "click place", g_posted[10]._x, g_posted[10]._y);
	check.expect(g_posted[12]._x == 300 && g_posted[12]._y == 300, "move place", g_posted[12]._x, g_posted[12]._y);
	game._handler = saved;
}

// Help_getTopicId (43A220) and Menu_getTypeForScene (440E00)
void testTopics(Game &game, Check &check) {
	const int stage = game._stage;
	const int flags = game._progressFlags;

	game._stage = 14;
	game._progressFlags = 0;
	check.expect(game.helpTopic() == 14, "topic without the flag");
	game._progressFlags = 1;
	check.expect(game.helpTopic() == 54, "topic with the bit 0 of the stage 14");
	game._stage = 3;
	game._progressFlags = 0x80;
	check.expect(game.helpTopic() == 43, "topic with the bit 7 of the stage 3");
	game._progressFlags = flags;
	game._stage = stage;
}

// the loading screen, the fade tables and the palette
void testDisplay(Game &game, Check &check) {
	check.expect(game._play && game._play->area().width() == 800 && game._play->area().height() == 480, "play area 800 x 480");
	check.expect(game._top && game._top->area().height() == 40, "top area");
	check.expect(game._bottom && game._bottom->area().top == 520 && game._bottom->area().height() == 80, "panel area");
	check.expect(g_ngi->_sceneRect.right == 799 && g_ngi->_sceneRect.bottom == 479, "rc ends at 799, 479", g_ngi->_sceneRect.right, g_ngi->_sceneRect.bottom);
	game.loadFadeTables("fade.nl", true);
	check.expect(game._fade.count() == 16, "fade.nl has 16 tables", game._fade.count());
	game.loadFadeTables("fadel.nl", true);
	check.expect(game._fade.count() == 16, "fadel.nl has 16 tables", game._fade.count());
	game.loadFadeTables(Common::String(), true);
	check.expect(game._fade.count() == 0, "no name drops the tables");
	game.loadFadeTables("fade.nl", true);
}

// the sound lists of the stage scene: its own, 429 and 1658 (Stage_loadScenes 43A4B0)
void testSoundStack(Game &game, Check &check) {
	if (!game._scene || !game._sound.enabled())
		return;

	const int id = game._scene->_sceneId;
	const uint size = game._sound._lists.size();

	check.expect(size >= 2, "sound lists", size);

	if (size >= 2) {
		check.expect(game._sound._lists[size - 1] == game._sound.list(1658), "the last list is the one of the scene 1658");

		if (id == 1673)
			check.expect(game._sound._lists[0] == game._sound.list(1673) && game._sound._lists[1] == game._sound.list(429), "lists of the scene 1673");
	}
}

// Subtitle_draw (43FA70): two lines below 800 pixels, the rest waits for the next round
void testSubtitles(Game &game, Check &check) {
	check.expect(!game._font.empty(), "small.nft is loaded", game._font.size());

	Common::String text;

	for (int i = 0; i < 80; i++)
		text += Common::String::format("word%d ", i);

	text.deleteLastChar();
	game._hintCountdown = 0;
	game._hintLine = text;
	game.drawSubtitles();

	const int width0 = ngiStrLength(game._font, game._hintLines[0].c_str(), game._hintLines[0].size());
	const int width1 = ngiStrLength(game._font, game._hintLines[1].c_str(), game._hintLines[1].size());

	check.expect(width0 < 800 && width1 < 800 && width0 > 700, "line widths", width0, width1);
	check.expect(text.hasPrefix(game._hintLines[0] + " " + game._hintLines[1] + " "), "the two lines are the start of the text");
	check.expect(game._hintCountdown == 100 && game._hintShown, "the lines show for 100 ticks and a rest waits", game._hintCountdown);
	check.expect(!game._hintLine.empty() && (text + " ").hasSuffix(game._hintLine), "the rest is kept");

	game._hintCountdown = 0;
	game._hintLine.clear();
	game.drawSubtitles();
	check.expect(game._hintLines[0].empty() && game._hintCountdown == 0, "no text: empty lines");
}

// Screen_wipe (4401A0): the picture is wiped to black in 12 rows
void testWipe(Game &game, Check &check) {
	game.wipeScreen();

	const Graphics::ManagedSurface &play = game._play->surface();
	int black = 0;

	for (int y = 0; y < 440; y += 40) {
		for (int x = 0; x < 800; x += 40)
			black += *static_cast<const byte *>(play.getBasePtr(x, y)) == 0;
	}

	check.expect(black == 11 * 20, "the area above the last row is black", black);
}

// Stage_advance (43E420): the exit code of the scene takes the next stage of the table
void testAdvance(Game &game, Check &check) {
	if (game._stage != 0 || game.table(0)._next[1] != 1)
		return;

	game._exitCode = 1;
	game.sceneEnd();
	check.expect(game._advancePending, "Scene_end asks for the advance");

	for (int i = 0; i < 4 && game._stage == 0; i++)
		game.tick();

	check.expect(game._stage == 1 && game._prevStage == 1, "the stage 1 follows the exit 1 of the stage 0", game._stage, game._prevStage);
	check.expect(game._scene && game._scene->_sceneId == 568, "the scene of the stage 1");
	check.expect(!game._advancePending && game._stageLoaded && !game._forced && !game._loadingPicture, "the state after the switch");
	check.expect(game._sound._lists.size() >= 2, "sound lists of the new stage", game._sound._lists.size());

	// a forced switch to the stage 2 shows the loading screen as well
	game.advance(2);
	check.expect(game._stage == 2 && game._scene && game._scene->_sceneId == 135, "forced switch to the stage 2", game._stage);
	game.advance(0);
	check.expect(game._stage == 0 && game._scene && game._scene->_sceneId == 1673, "forced switch back to the stage 0", game._stage);
	game._exitCode = -1;
}

} // namespace

bool selfTestB2kGame(const Common::String &tool) {
	if (tool != "b2kgame")
		return false;

	Barmalei2000::Game *game = Barmalei2000::activeGame();
	Check check("b2kgame");

	testTables(check);
	testSwitches(check);

	if (!game) {
		debug("DT b2kgame FAILED no game");

		return true;
	}

	check.expect(game->_scene != nullptr, "a scene runs");
	check.expect(game->_status && game->_status->_sceneId == 965, "the status scene is 965");
	// the Polish demo has five stages only
	if (g_ngi->isDemo()) {
		const int stage = game->_stage;

		check.expect(stage == 5 || stage == 22 || stage == 23 || stage == 25 || stage == 26, "the demo stage", stage);
	}

	check.expect(game->_stage == game->_prevStage, "previous stage is the stage after the start");
	testDisplay(*game, check);
	testSoundStack(*game, check);
	testInput(*game, check);
	testTopics(*game, check);
	testSubtitles(*game, check);
	testWipe(*game, check);

	const uint32 frames = game->_frameCount;

	for (int i = 0; i < 40; i++)
		game->tick();

	check.expect(game->_frameCount == frames + 40, "ticks", game->_frameCount);
	testAdvance(*game, check);
	debug("DT b2kgame stage %d scene %d frames %u", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_frameCount);
	debug("DT b2kgame checks %u failed %u", check._checks, check._failed);

	return true;
}

} // namespace DT
} // namespace NGI
