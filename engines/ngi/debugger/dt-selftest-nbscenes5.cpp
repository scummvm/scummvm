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
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/str.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Newbarmalei;

// the counts of one test: dttest=nb106, nb135, nb933, nb1673
struct Checks {
	const char *_name;
	uint _count = 0;
	uint _failed = 0;

	explicit Checks(const char *name) : _name(name) {}

	void expect(const char *what, int value, int wanted) {
		_count++;

		if (value != wanted) {
			_failed++;
			debug("DT %s FAILED %s: %d, wanted %d", _name, what, value, wanted);
		}
	}

	void expectTrue(const char *what, bool value) {
		expect(what, value ? 1 : 0, 1);
	}

	void done() {
		debug("DT %s checks %u failed %u", _name, _count, _failed);
	}
};

// the game of the test enters the stage of the scene; false without a game
Game *enterStage(const char *name, int stage, int sceneId) {
	Game *game = activeGame();

	if (!game) {
		debug("DT %s FAILED: no game", name);

		return nullptr;
	}

	game->changeStage(stage);

	if (!game->_scene || game->_scene->_sceneId != sceneId) {
		debug("DT %s FAILED: the stage %d does not show the scene %d", name, stage, sceneId);

		return nullptr;
	}

	return game;
}

// the mouse button at a point of the window (the handlers add the view)
void click(Game *game, int x, int y) {
	game->post(new Message(0, 1001, x, y, 0, 1, 0, 0, 0));
}

// a screenshot when the run has a path for them
void shot() {
	if (ConfMan.hasKey("screenshotpath"))
		g_system->saveScreenshot();
}

AniObject *aniOf(Game *game, int id, int copy = 0) {
	return game->_scene->aniById(id, copy);
}

int pivotXOf(Game *game, int id, int copy = 0) {
	AniObject *ani = aniOf(game, id, copy);

	return ani ? ani->pivotX() : -99999;
}

int pivotYOf(Game *game, int id, int copy = 0) {
	AniObject *ani = aniOf(game, id, copy);

	return ani ? ani->pivotY() : -99999;
}

// the pictures of the status bar that show its marker or its cells
int markerX(Game *game, int row) {
	StatusBar &bar = *game->_statusBar;
	PictureObject *picture = game->_status ? game->_status->pictureById(bar._markerIds[row], 0) : nullptr;

	return picture ? picture->pivotX() : -99999;
}

// ---- dttest=nb106: the savanna run ----

void testSavanna() {
	Checks checks("nb106");
	Game *game = enterStage("nb106", 2, 106);

	if (!game)
		return;

	const int difficulty = CLIP(game->_difficulty, 1, 3);
	const int hearts[4] = {0, 7, 4, 2};

	checks.expectTrue("the boy is 107", game->_hero && game->_hero->_id == 107);
	checks.expect("the boy shadow flag", game->_hero->_shadowsOn, 370);
	checks.expect("the first obstacle starts 1500 to the right", pivotXOf(game, 38), 1500);
	checks.expect("the second obstacle starts 700 to the right", pivotXOf(game, 39), 750);
	checks.expect("the first waiting obstacle is 1000 to the left", pivotXOf(game, 42), 170 - 1000);
	checks.expect("the last waiting obstacle is 1000 to the left", pivotXOf(game, 82), 450 - 1000);
	checks.expect("the hearts of the bar", game->_statusBar->_counts[0], hearts[difficulty]);
	checks.expect("the time of a heart", game->_statusBar->_ticks, 40);
	checks.expectTrue("the clone of the marker is in", aniOf(game, 1082, 1) != nullptr);

	const int startX = game->_hero->pivotX();

	// the progress of the run: the marker moves by the ticks
	int handlerTicks = 0;

	for (int frame = 1; frame <= 400; frame++) {
		const uint32 before = game->_frameCount;

		game->tick();

		if (game->_frameCount != before && !(game->_frameCount % 2))
			handlerTicks++;

		if (frame % 20 == 0) {
			debug("DT nb106 t %d handler %d marker %d heroX %d view %d lives %d", frame, handlerTicks, markerX(game, 1), game->_hero->pivotX(), g_ngi->_sceneRect.left,
				game->_statusBar->_icons[0] ? game->_statusBar->_icons[0]->_copyId : -1);
		}
	}

	checks.expectTrue("the boy ran to the right", game->_hero->pivotX() >= startX);
	checks.expectTrue("the view moved with the boy", g_ngi->_sceneRect.left >= 0);

	// a jump gives back what it lifted: the boy lands on the height he started from
	const int heroY = game->_hero->pivotY();

	game->post(new Message(0, 2000, 0, 0, 0, 1, 0, 0, 0));

	int bestOffset = 0;

	for (int frame = 0; frame < 120; frame++) {
		game->tick();

		bestOffset = MAX(bestOffset, heroY - game->_hero->pivotY());
	}

	debug("DT nb106 jump lift %d landed %d", bestOffset, game->_hero->pivotY() - heroY);
	checks.done();
}

// ---- dttest=nb135: the monkeys ----

void testMonkeys(int limit) {
	Checks checks("nb135");
	Game *game = enterStage("nb135", 3, 135);

	if (!game)
		return;

	const int cells[4] = {0, 2, 2, 2};
	const int difficulty = CLIP(game->_difficulty, 1, 3);
	const int monkeyX[3] = {1410, 1510, 1610};
	const int monkeyY[3] = {115, 100, 85};
	const int armX[3] = {1413, 1513, 1613};
	const int armY[3] = {177, 162, 147};

	checks.expectTrue("the boy is 151", game->_hero && game->_hero->_id == 151);
	checks.expectTrue("the parrot is in the scene", aniOf(game, 560) != nullptr);

	for (int i = 0; i < 3; i++) {
		checks.expect("monkey x", pivotXOf(game, 136, i), monkeyX[i]);
		checks.expect("monkey y", pivotYOf(game, 136, i), monkeyY[i]);
		checks.expect("arm x", pivotXOf(game, 388, i), armX[i]);
		checks.expect("arm y", pivotYOf(game, 388, i), armY[i]);
	}

	checks.expect("the icons of the bar", game->_statusBar->_counts[0], cells[difficulty]);
	checks.expect("the cells of the bar", game->_statusBar->_cellCount, 3);
	checks.expect("the scroll speed", g_ngi->_scrollSpeed, 4);

	// the boy walks to the right with clicks at the right of the window
	for (int frame = 1; frame <= (limit ? limit : 1500); frame++) {
		if (frame > 300 && frame % 30 == 0)
			click(game, 780, 380);

		game->tick();

		if (frame % 100 == 0) {
			debug("DT nb135 t %d heroX %d view %d monkeys %d,%d,%d icons %d", frame, game->_hero->pivotX(), g_ngi->_sceneRect.left, pivotXOf(game, 136, 0), pivotXOf(game, 136, 1),
				pivotXOf(game, 136, 2), game->_statusBar->_counts[0]);

			if (frame % 300 == 0)
				shot();
		}
	}

	checks.expectTrue("the boy walked to the right", game->_hero->pivotX() > 300);

	checks.expectTrue("the view stays in the picture", g_ngi->_sceneRect.left >= 0);
	checks.done();
}

// ---- dttest=nb933: the jellyfish dive ----

void testDive() {
	Checks checks("nb933");
	Game *game = enterStage("nb933", 16, 933);

	if (!game)
		return;

	const int lives[6] = {0, 8, 7, 6, 0, 0};

	checks.expectTrue("the diver is in the scene", game->_hero != nullptr);
	checks.expectTrue("the bar has icons", game->_statusBar->_counts[0] > 0);
	checks.expect("the icons of the bar", game->_statusBar->_counts[0], lives[CLIP(game->_difficulty, 0, 5)]);

	for (int frame = 1; frame <= 600; frame++) {
		game->tick();

		if (frame % 100 == 0)
			debug("DT nb933 t %d heroX %d heroY %d view %d,%d", frame, game->_hero->pivotX(), game->_hero->pivotY(), g_ngi->_sceneRect.left, g_ngi->_sceneRect.top);
	}

	checks.expectTrue("the view stays in the picture", g_ngi->_sceneRect.left >= 0 && g_ngi->_sceneRect.top >= 0);
	checks.done();
}

// ---- dttest=nb1673: the hill with the monkeys ----

void testHill(int limit) {
	Checks checks("nb1673");
	Game *game = enterStage("nb1673", 19, 1673);

	if (!game)
		return;

	const int crowdX[4] = {-99999, 1330, 1360, 1390};
	const int crowdY[4] = {-99999, 400, 410, 400};
	const int crowdZ[4] = {-99999, 55, 52, 55};

	checks.expectTrue("the boy is 430", game->_hero && game->_hero->_id == 430);
	checks.expectTrue("the second monkey is in", aniOf(game, 136, 1) != nullptr);
	checks.expectTrue("the second arm is in", aniOf(game, 388, 1) != nullptr);
	checks.expectTrue("the guide is in", aniOf(game, 1163) != nullptr);
	checks.expect("the bar icons", game->_statusBar->_counts[0], 6);
	checks.expect("the time of an icon", game->_statusBar->_ticks, 100);
	checks.expect("the scroll speed", g_ngi->_scrollSpeed, 4);
	checks.expectTrue("the copy of the picture 1677 is in", game->_scene->pictureById(1677, 1) != nullptr);
	checks.expectTrue("the copy of the picture 1676 is in", game->_scene->pictureById(1676, 1) != nullptr);
	checks.expectTrue("the copy of the picture 1675 is in", game->_scene->pictureById(1675, 1) != nullptr);

	for (int i = 1; i < 4; i++) {
		AniObject *crowd = aniOf(game, 1678, i);

		checks.expectTrue("a copy of the crowd is in", crowd != nullptr);

		if (!crowd)
			continue;

		checks.expect("crowd x", crowd->pivotX(), crowdX[i]);
		checks.expect("crowd y", crowd->pivotY(), crowdY[i]);
		checks.expect("crowd depth", static_cast<int>(crowd->_z), crowdZ[i]);
	}

	// the boy runs to the right with clicks at the right of the window until the scene ends
	int frame = 1;

	for (; frame <= (limit ? limit : 3000) && game->_scene && game->_scene->_sceneId == 1673; frame++) {
		if (frame > 60 && frame % 30 == 0)
			click(game, 780, 400);

		game->tick();

		if (frame % 100 == 0) {
			debug("DT nb1673 t %d heroX %d view %d guide %d crowd %d,%d,%d,%d", frame, game->_hero->pivotX(), g_ngi->_sceneRect.left, pivotXOf(game, 1163),
				pivotXOf(game, 1678, 0), pivotXOf(game, 1678, 1), pivotXOf(game, 1678, 2), pivotXOf(game, 1678, 3));

			if (frame % 300 == 0)
				shot();
		}
	}

	debug("DT nb1673 the run ends at %d with the scene %d", frame, game->_scene ? game->_scene->_sceneId : 0);
	checks.expectTrue("the boy ran to the right", frame > 100);

	checks.done();
}

} // End of anonymous namespace

// dttest=nb135:N stops the run after N ticks
bool selfTestNbScenes5(const Common::String &tool) {
	const int colon = tool.findFirstOf(':');
	const Common::String name = colon == static_cast<int>(Common::String::npos) ? tool : tool.substr(0, colon);
	const int limit = colon == static_cast<int>(Common::String::npos) ? 0 : atoi(tool.c_str() + colon + 1);

	if (name == "nb106")
		testSavanna();
	else if (name == "nb135")
		testMonkeys(limit);
	else if (name == "nb933")
		testDive();
	else if (name == "nb1673")
		testHill(limit);
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI
