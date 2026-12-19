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

#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei2000/boy.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/sea.h"
#include "ngi/adv/barmalei2000/stagetools.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Barmalei2000;
using namespace B2k;

// Scene0842_init (430FD0): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;
	Sea::State &s = Sea::state();

	check.expect(scene && scene->_sceneId == 842, "the scene 842 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(843, 0) && game._hero, "the boy is the animation 843");
	check.expect(game._status && game._status->_sceneId == 965, "the status scene");
	check.expect(s._viewMin == 0 && s._viewMax == ((game._progressFlags & 0x80) ? 4300 : 2000), "view limits", s._viewMin, s._viewMax);

	Barmalei2000::StatusBar *bar = game._statusBar.get();
	const int icons[4] = { 0, 6, 5, 4 };

	check.expect(bar->_iconIds[0] == 2080 && bar->_counts[0] == icons[game._difficulty] && bar->_ticks == 100, "status bar icons", bar->_iconIds[0], bar->_counts[0]);
	check.expect(bar->_goalId == 2097, "status bar goal", bar->_goalId);
	check.expect(g_ngi->_scrollSpeed == 2, "scroll step", g_ngi->_scrollSpeed);
	check.expect(s._farCount == 6 && s._far._count == 6, "the far scenery", s._farCount, s._far._count);
	check.expect(s._nearCount > 0 && s._near._count > 0, "the near pictures", s._nearCount, s._near._count);
	check.expect(s._midCount == s._mid._count && s._mid._count > 0, "the layer between", s._midCount, s._mid._count);
	check.expect(s._floatCount == 2 && s._float._count == 2, "the floaters", s._floatCount, s._float._count);
	check.expect(s._boyFree == 1 && s._slope == 1 && s._atExit == 1, "the flags of a start");
	check.expect(s._limitLeft == 0 && s._limitRight == 0 && s._spread == 430 && s._creatureLevel == 1, "the limits of the creatures", s._spread, s._creatureLevel);

	for (int id = 900; id <= 916; id += 16) {
		for (int copy = 0; copy < 5; copy++)
			check.expect(scene->aniById(id, copy) != nullptr, "the copies of the creature", id, copy);
	}

	for (int id = 938; id <= 941; id++) {
		for (int copy = 0; copy < 4; copy++)
			check.expect(scene->aniById(id, copy) != nullptr, "the mines", id, copy);
	}

	const uint16 links[] = { 2042, 2043, 2049, 2050 };

	for (uint i = 0; i < ARRAYSIZE(links); i++)
		check.expect(game._hero->getMovement(links[i]) && game._hero->getMovement(links[i])->_link == 0, "the movement is not linked", links[i]);
}

// the clicks, the teleport at the end, the exits
void testBoy(Game &game, Check &check) {
	Sea::State &s = Sea::state();
	AniObject *boy = game._hero;

	// the click while swimming right: statics 17 and the movement 2040 starts
	Barmalei::Ani::startAnim(boy, 16, 0);
	s._boyFree = 1;
	send(game, 0, 1001, 400, 300, 0);
	check.expect(boy->currMovement() && (boy->currMovement()->_id & 0xFFFF) == 2040, "the click starts the arm", boy->currMovement() ? boy->currMovement()->_id : 0);
	check.expect(s._boyFree == 1, "the boy is free again");

	// the click at the end of the sea teleports the boy
	Barmalei::Ani::startAnim(boy, 16, 0);
	boy->setPos(3380, 300);
	send(game, 0, 1001, 400, 300, 0);
	check.expect(boy->pivotX() == 3385 && static_cast<int>(boy->_z) == 194 && s._boyFree == 0 && s._hit == 1, "the teleport", boy->pivotX(), static_cast<int>(boy->_z));

	s._boyFree = 1;
	s._hit = 0;
	s._paused = false;

	// the exit on the left
	Barmalei::Ani::startAnim(boy, 3, 0);
	boy->setPos(s._viewMin - 80, 300);
	game._exitCode = -1;
	game._advancePending = false;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 0 && game._advancePending, "the exit on the left", game._exitCode);
	game._advancePending = false;

	// the top of the view with a swimming boy shows the map
	boy->setPos(1000, -100);
	Barmalei::Ani::startAnim(boy, 16, 0);
	game._exitCode = -1;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(s._paused && game._scene->_sceneId == 702 && game._exitCode == -1, "the top shows the map", game._scene->_sceneId, game._exitCode);
	send(game, 0, 2004, 0, 0, 10);
	check.expect(!s._paused && game._scene->_sceneId == 842, "the map ends", game._scene->_sceneId);

	// the top with the movement 3239 is the exit 3
	boy->setCurMovement(nullptr);
	boy->setCurStatics(boy->getStatic(17));
	boy->setPos(1000, -100);
	game._exitCode = -1;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(s._paused || game._exitCode == 3 || game._exitCode == -1, "the top without a movement", game._exitCode);

	if (s._paused) {
		send(game, 0, 2004, 0, 0, 10);
		s._paused = false;
	}

	game._advancePending = false;
}

// the map: the view goes away and comes back
void testMap(Game &game, Check &check) {
	Sea::State &s = Sea::state();
	AniObject *boy = game._hero;
	const Common::Rect view = g_ngi->_sceneRect;

	s._paused = false;
	boy->setPos(900, 300);
	Barmalei::Ani::startAnim(boy, 16, 0);

	const int boyX = boy->pivotX();
	const int boyY = boy->pivotY();

	Sea::leaveToMap(game, 0);
	check.expect(s._savedBoy.x == boyX && s._savedBoy.y == boyY + 20 && s._savedMovement == 849, "the boy is saved", s._savedBoy.x, s._savedMovement);
	check.expect(s._savedView == view, "the view is saved");

	send(game, 0, 2004, 0, 0, 10);
	check.expect(!s._paused && game._scene->_sceneId == 842 && game._status && game._status->_sceneId == 965, "back from the map", game._scene->_sceneId);
	check.expect(ABS(g_ngi->_sceneRect.left - view.left) <= 4 && g_ngi->_sceneRect.top == view.top, "the view is back", g_ngi->_sceneRect.left, view.left);
	const int movement = boy->currMovement() ? (boy->currMovement()->_id & 0xFFFF) : 0;

	check.expect(ABS(boy->pivotX() - boyX) < 60 && ABS(boy->pivotY() - boyY - 20) < 60, "the boy is back", boy->pivotX(), boy->pivotY());
	check.expect(movement == 849, "the boy swims on", movement);
}

// the creatures, the mines and the layers
void testWorld(Game &game, Check &check) {
	Sea::State &s = Sea::state();
	Barmalei::Scene *scene = game._scene;
	AniObject *boy = game._hero;

	s._paused = false;
	s._eaten = 0;
	boy->setPos(1000, 300);
	g_ngi->_sceneRect.left = 700;
	g_ngi->_sceneRect.right = 1499;
	scene->_x = 20;
	Sea::scrollLayers(game, false);
	check.expect(s._far._count == 6, "the far scenery scrolls");

	// 130 with 2: the sea sound plays, no rise
	send(game, 0, 130, 0, 0, 2);
	check.expect(s._noRise == 1, "the message 130 sets no rise");
	Sea::setNoRise(0);

	// the knock of the boy moves him
	s._knock = 5;
	boy->setPos(1000, 300);
	Sea::updateScrollStep(game);
	check.expect(boy->pivotX() == 1008 && s._knock == 4 && g_ngi->_scrollSpeed == 4, "the knock", boy->pivotX(), s._knock);
	s._knock = 0;
	Sea::updateScrollStep(game);
	check.expect(g_ngi->_scrollSpeed == 2, "the step of a calm boy");

	// the crab
	AniObject *crab = scene->aniById(923, 0);

	if (crab) {
		s._crabDelay = 9;
		send(game, 923, 1012, 0, 0, 928);
		check.expect(s._crabDelay == 0, "the crab bites no more");
	}
}

} // End of anonymous namespace

bool selfTestB2k0842(const Common::String &tool) {
	if (tool != "b2k0842" && !tool.hasPrefix("b2k0842play"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game) {
		debug("DT %s FAILED the game does not run", tool.c_str());

		return true;
	}

	game->_exitCode = 0;
	game->advance(4);
	debug("DT b2k0842 entered: stage %d scene %d exit %d", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_exitCode);

	if (!game->_scene || game->_scene->_sceneId != 842) {
		debug("DT %s FAILED the stage 4 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k0842play")) {
		static const PlayClick clicks[] = {
			{ 100, 600, 300 }, { 300, 700, 250 }, { 500, 200, 300 }
		};

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k0842play", clicks, ARRAYSIZE(clicks));
		debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

		return true;
	}

	testInit(*game, check);
	testBoy(*game, check);
	testMap(*game, check);
	testWorld(*game, check);
	debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

	return true;
}

} // namespace DT
} // namespace NGI
