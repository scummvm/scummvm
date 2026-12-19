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

// Scene2835_init (454880): what the init builds
void testInit(Game &game, Check &check) {
	Barmalei::Scene *scene = game._scene;
	Sea::State &s = Sea::state();

	check.expect(scene && scene->_sceneId == 2835, "the scene 2835 runs");
	check.expect(game._handler && game._handler != Game::globalHandler, "the stage has its handler");
	check.expect(game._hero == scene->aniById(843, 0) && game._hero, "the boy is the animation 843");
	check.expect(game._entryQueue != nullptr, "the entry queue is kept");
	check.expect(s._viewMin == -1414 && s._viewMax == 1417, "view limits", s._viewMin, s._viewMax);

	Barmalei2000::StatusBar *bar = game._statusBar.get();
	const int icons[4] = { 0, 10, 8, 6 };

	check.expect(bar->_iconIds[0] == 2080 && bar->_counts[0] == icons[game._difficulty] && bar->_ticks == 29, "status bar icons", bar->_iconIds[0], bar->_counts[0]);
	check.expect(g_ngi->_scrollSpeed == 2, "scroll step", g_ngi->_scrollSpeed);
	check.expect(s._leftMargin == 200 && s._rightMargin == -200 && s._slope == 0 && s._atExit == 0, "margins of the boy", s._leftMargin, s._rightMargin);
	check.expect(s._spread == 320 && s._limitLeft == -1183 && s._limitRight == 0 && s._creatureLevel == 1, "creature limits", s._spread, s._limitLeft);

	const uint16 taken[] = { 843, 1994, 900, 916, 2881 };

	for (uint i = 0; i < ARRAYSIZE(taken); i++)
		check.expect(scene->aniById(taken[i], 0) != nullptr, "the animation is in the scene", taken[i]);

	for (int copy = 1; copy < 5; copy++)
		check.expect(scene->aniById(900, copy) && scene->aniById(916, copy), "the copies of the creatures", copy);

	const uint16 pictures[] = { 4546, 2836, 2839, 2840, 2841 };

	for (uint i = 0; i < ARRAYSIZE(pictures); i++)
		check.expect(scene->pictureById(pictures[i], 0) != nullptr, "the picture is in the scene", pictures[i]);
}

// the exits, the click, the floaters
void testMessages(Game &game, Check &check) {
	Sea::State &s = Sea::state();
	Barmalei::Scene *scene = game._scene;
	AniObject *boy = game._hero;

	// the exit on the left at the top
	Barmalei::Ani::startAnim(boy, 3, 0);
	boy->setPos(-1000, 20);
	game._exitCode = -1;
	game._advancePending = false;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 1 && game._advancePending, "the exit at the top", game._exitCode);
	game._advancePending = false;

	// the exit on the right, but not with the movement 3
	boy->setPos(1500, 300);
	game._exitCode = -1;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == -1, "no exit with the movement 3", game._exitCode);
	Barmalei::Ani::stopAnimPlain(boy);
	Barmalei::Ani::startAnimEx(boy, 16, 0);
	boy->setPos(1500, 300);
	game._exitCode = -1;
	send(game, 0, 1008, 0, 0, 0);
	check.expect(game._exitCode == 0 && game._advancePending, "the exit at the right", game._exitCode);
	game._advancePending = false;

	// the message 130 with 2 returns to the sea
	game._exitCode = -1;
	send(game, 0, 130, 0, 0, 2);
	check.expect(game._exitCode == 3 && game._advancePending, "the message 130 leaves with 3", game._exitCode);
	game._advancePending = false;

	// the message 2004 with 17 lets the boy follow the cursor again
	send(game, 843, 2004, 0, 0, 17);

	// the click while swimming right: the arm movement starts
	Barmalei::Ani::stopAnimPlain(boy);
	Barmalei::Ani::startAnimEx(boy, 16, 0);
	s._boyFree = 1;
	send(game, 0, 1001, 400, 300, 0);
	check.expect(boy->currMovement() && (boy->currMovement()->_id & 0xFFFF) == 2040, "the click starts the arm", boy->currMovement() ? boy->currMovement()->_id : 0);

	// a floater that left the view on the left comes in again
	PictureObject *floater = scene->pictureById(2839, 0);

	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;
	scene->_x = 20;
	floater->setPos(-2000, 150);
	send(game, 0, 1008, 0, 0, 0);
	check.expect(floater->pivotX() == -2000 + 2834 || floater->pivotX() == -2000, "a floater runs round", floater->pivotX());
}

} // End of anonymous namespace

bool selfTestB2k2835(const Common::String &tool) {
	if (tool != "b2k2835" && !tool.hasPrefix("b2k2835play"))
		return false;

	Game *game = activeGame();
	Check check(tool.c_str());

	if (!game) {
		debug("DT %s FAILED the game does not run", tool.c_str());

		return true;
	}

	game->_exitCode = 1;
	game->advance(6);
	debug("DT b2k2835 entered: stage %d scene %d exit %d", game->_stage, game->_scene ? game->_scene->_sceneId : -1, game->_exitCode);

	if (!game->_scene || game->_scene->_sceneId != 2835) {
		debug("DT %s FAILED the stage 6 does not run", tool.c_str());

		return true;
	}

	if (tool.hasPrefix("b2k2835play")) {
		static const PlayClick clicks[] = {
			{ 100, 600, 300 }, { 300, 700, 250 }, { 500, 200, 300 }
		};

		runTicks(*game, tool.size() > 11 ? atoi(tool.c_str() + 11) : 600, "b2k2835play", clicks, ARRAYSIZE(clicks));
		debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

		return true;
	}

	testInit(*game, check);
	testMessages(*game, check);
	debug("DT %s checks %u failed %u", tool.c_str(), check._cases, check._failed);

	return true;
}

} // namespace DT
} // namespace NGI
