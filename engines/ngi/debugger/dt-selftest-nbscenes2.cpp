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
 */

#include "common/array.h"
#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scene0842.h"
#include "ngi/adv/newbarmalei/statusbar.h"

namespace NGI {
namespace DT {

namespace {

using namespace Newbarmalei;
using Newbarmalei::Scene;

struct Checks {
	const char *_test;
	uint _checks = 0;
	uint _failed = 0;

	explicit Checks(const char *test) : _test(test) {}

	void check(bool ok, const char *what, int id) {
		_checks++;

		if (!ok) {
			_failed++;
			debug("DT %s missing %s %d", _test, what, id);
		}
	}
};

void needAnis(Checks &checks, Scene *scene, const int *ids, uint count) {
	for (uint i = 0; i < count; i++)
		checks.check(scene->aniById(ids[i], 0) != nullptr, "ani", ids[i]);
}

void needPictures(Checks &checks, Scene *scene, const int *ids, uint count) {
	for (uint i = 0; i < count; i++)
		checks.check(scene->pictureById(ids[i], 0) != nullptr, "picture", ids[i]);
}

void needQueue(Checks &checks, Scene *scene, int id, uint commands) {
	MessageQueue *queue = scene->queueById(id);

	checks.check(queue && queue->getCount() >= commands, "queue", id);
}

// The objects of the scenes that the code of the sea reads without a test
void testSeaData(Game &game) {
	Checks checks("nb842");
	Scene *sea = game.sceneById(842);
	Scene *map = game.sceneById(702);
	Scene *parrot = game.sceneById(429);

	static const int kSeaAnis[] = {
		843, 14, 1994, 923, 900, 916, 863, 1943, 1949, 1941, 1947, 1953, 864, 1944, 1950, 865, 1945, 1951,
		1892, 1946, 1952, 1942, 1948, 1954
	};
	static const int kSeaPictures[] = {918, 919, 920, 24, 25, 26, 1956, 1957};
	static const int kLayersA[] = {
		884, 885, 886, 887, 894, 875, 882, 883, 888, 897, 889, 877, 878, 879, 914, 890, 892, 893, 876, 898,
		891, 880, 881, 896, 895, 899
	};
	static const int kLayersB[] = {
		1915, 1917, 1925, 1930, 1931, 915, 1903, 1924, 1904, 1912, 1932, 1919, 1920, 1905, 1906, 1907, 1908,
		1926, 1935, 1933, 1914, 1916, 1921, 1910, 1936, 1937, 1923, 1927, 1909, 1939, 1938, 1911, 1913, 1918, 1922, 1928, 1929, 1940, 1934
	};
	static const int kQueues[] = {874, 15, 929, 901, 921, 905, 922, 910, 911};

	needAnis(checks, sea, kSeaAnis, ARRAYSIZE(kSeaAnis));
	needPictures(checks, sea, kSeaPictures, ARRAYSIZE(kSeaPictures));
	needPictures(checks, sea, kLayersA, ARRAYSIZE(kLayersA));
	needPictures(checks, sea, kLayersB, ARRAYSIZE(kLayersB));

	for (uint i = 0; i < ARRAYSIZE(kQueues); i++)
		needQueue(checks, sea, kQueues[i], 1);

	needQueue(checks, sea, 874, 5);
	needQueue(checks, sea, 1999, 3);
	needQueue(checks, map, 1977, 1);
	needQueue(checks, map, 2747, 2);
	needQueue(checks, map, 2140, 1);
	needQueue(checks, map, 2141, 1);
	needQueue(checks, map, 2208, 1);
	needQueue(checks, map, 2209, 1);
	checks.check(map->pictureById(774, 0) != nullptr, "picture", 774);
	checks.check(parrot->aniById(560, 0) != nullptr, "ani", 560);

	AniObject *hero = sea->aniById(843, 0);

	if (hero) {
		static const int kMovements[] = {2042, 2043, 2049, 2050, 849, 21, 3, 16, 859, 860, 861, 862, 2040, 2046, 2052, 2053};

		for (uint i = 0; i < ARRAYSIZE(kMovements); i++)
			checks.check(hero->getMovement(kMovements[i]) != nullptr, "movement", kMovements[i]);
	}

	debug("DT nb842 data checks %u failed %u", checks._checks, checks._failed);
}

// Scene0842_updateScroll and Scene0842_applyScrollToHero on a boy without a movement
void testSeaScroll(Game &game) {
	Scene *sea = game.sceneById(842);
	AniObject *hero = sea->aniById(843, 0);

	if (!hero) {
		debug("DT nb842 scroll FAILED: no boy");

		return;
	}

	Sea::State &s = Sea::state();
	Scene *savedScene = game._scene;
	AniObject *savedHero = game._hero;
	const Common::Rect savedView = g_ngi->_sceneRect;
	const int savedSpeed = g_ngi->_scrollSpeed;
	const int savedMin = s._scrollMin;
	const int savedMax = s._scrollMax;
	static const int kLimits[3][2] = {{-4000, 800}, {0, 3000}, {-16000, 16000}};
	static const int kLefts[] = {-4100, -4000, -3990, -1000, -40, 0, 5, 700, 2300, 2400, 2500, 15900};
	static const int kSteps[] = {2, 4};

	game._scene = sea;
	game._hero = hero;

	for (int flipped = 0; flipped < 2; flipped++) {
		for (int l = 0; l < 3; l++) {
			for (int st = 0; st < 2; st++) {
				for (uint li = 0; li < ARRAYSIZE(kLefts); li++) {
					const int left = kLefts[li];
					const int offsets[] = {-4200 - left, 50, 100, 101, 400, 699, 700, 760, 900};

					for (uint hi = 0; hi < ARRAYSIZE(offsets); hi++) {
						const int heroX = hi == 0 ? -4200 : left + offsets[hi];

						for (int heroY = 0; heroY < 4; heroY++) {
							static const int kYs[] = {-100, 150, 200, 201};

							s._scrollMin = kLimits[l][0];
							s._scrollMax = kLimits[l][1];
							g_ngi->_scrollSpeed = kSteps[st];
							g_ngi->_sceneRect = Common::Rect(left, 0, left + 799, 479);
							hero->setPos(heroX, kYs[heroY]);
							sea->_x = 0;
							sea->_y = 0;
							hero->_flags = flipped ? (hero->_flags | 8) : (hero->_flags & ~8);
							Sea::updateScroll(game, flipped);
							Sea::applyScrollToHero(game);
							debug("DT nb842 scroll f=%d min=%d max=%d step=%d left=%d hx=%d hy=%d -> x=%d y=%d left=%d right=%d hero=%d", flipped,
								kLimits[l][0], kLimits[l][1], kSteps[st], left, heroX, kYs[heroY], (int)sea->_x, (int)sea->_y, g_ngi->_sceneRect.left,
								g_ngi->_sceneRect.right, hero->pivotX());
						}
					}
				}
			}
		}
	}

	game._scene = savedScene;
	game._hero = savedHero;
	g_ngi->_sceneRect = savedView;
	g_ngi->_scrollSpeed = savedSpeed;
	s._scrollMin = savedMin;
	s._scrollMax = savedMax;
}

// The objects of the scene 470 that its init and handler read without a test
void testShipData(Game &game) {
	Checks checks("nb470");
	Scene *ship = game.sceneById(470);
	Scene *tower = game.sceneById(933);
	Scene *sea = game.sceneById(842);
	Scene *map = game.sceneById(702);

	static const int kShipAnis[] = {471, 472, 473, 474, 588};

	needAnis(checks, ship, kShipAnis, ARRAYSIZE(kShipAnis));
	needQueue(checks, ship, 821, 1);
	needQueue(checks, ship, 2171, 1);
	needQueue(checks, tower, 2213, 1);
	needQueue(checks, map, 1977, 1);
	checks.check(map->pictureById(774, 0) != nullptr, "picture", 774);
	checks.check(sea->aniById(843, 0) != nullptr, "ani", 843);

	AniObject *source = tower->aniById(932, 0);

	checks.check(source != nullptr, "ani", 932);
	checks.check(tower->aniById(2212, 0) != nullptr, "ani", 2212);

	if (source) {
		static const int kMovements[] = {799, 693, 944, 946, 950};
		static const int kStatics[] = {945, 17329};

		for (uint i = 0; i < ARRAYSIZE(kMovements); i++)
			checks.check(source->getMovement(kMovements[i]) != nullptr, "movement", kMovements[i]);

		for (uint i = 0; i < ARRAYSIZE(kStatics); i++)
			checks.check(source->getStatic(kStatics[i]) != nullptr, "statics", kStatics[i]);
	}

	debug("DT nb470 data checks %u failed %u", checks._checks, checks._failed);
}

// The stage runs 1200 ticks with the mouse on the four sides of the view in turn
void playStage(Game &game, int stage, const char *name) {
	const Common::Point places[4] = {Common::Point(700, 300), Common::Point(100, 300), Common::Point(400, 80), Common::Point(400, 430)};
	uint failed = 0;
	int overs = 0;

	game.changeStage(stage);

	for (int frame = 0; frame < 1200; frame++) {
		game._mouse = places[(frame / 150) % 4];
		game.tick();

		if (!game._scene || !game._hero) {
			failed++;

			break;
		}

		if (game._stage != stage) {
			debug("DT %s play frame %d the stage ended: stage %d exit side %d", name, frame + 1, game._stage, game._progressState._exitSide);

			break;
		}

		if (Sea::state()._levelOver)
			overs++;

		if (frame % 100 == 99 || (stage == 4 && frame > 700 && frame < 800 && frame % 4 == 0)) {
			const Common::Rect &view = g_ngi->_sceneRect;
			const int movement = game._hero->currMovement() ? game._hero->currMovement()->_id : 0;

			debug("DT %s play frame %d stage %d scene %d hero %d,%d movement %d view %d,%d over %d drift %d", name, frame + 1, game._stage,
				game._scene->_sceneId, game._hero->pivotX(), game._hero->pivotY(), movement, view.left, view.top, Sea::state()._levelOver,
				Sea::state()._drift);
		}
	}

	debug("DT %s play stage %d ticks done failed %u over %d", name, stage, failed, overs);
}

void selfTestNb842() {
	Game *game = activeGame();

	if (!game) {
		debug("DT nb842 FAILED: no game");

		return;
	}

	testSeaData(*game);
	testSeaScroll(*game);
	debug("DT nb842 done");
}

void selfTestNb842Play(int stage) {
	Game *game = activeGame();

	if (!game) {
		debug("DT nb842play FAILED: no game");

		return;
	}

	playStage(*game, stage, "nb842");
}

// The swim goes on after the status bar has no clock left (the handler reads the clocks of the bar)
void selfTestNb842Clocks() {
	Game *game = activeGame();

	if (!game) {
		debug("DT nb842clocks FAILED: no game");

		return;
	}

	game->changeStage(15);

	for (int frame = 0; frame < 100; frame++)
		game->tick();

	StatusBar *bar = game->_statusBar.get();

	for (int i = 0; i < 40 && bar && bar->_icons[0]; i++)
		bar->stepIcon(100, 0);

	debug("DT nb842clocks clocks left %d", bar && bar->_icons[0] ? 1 : 0);

	for (int frame = 0; frame < 600; frame++)
		game->tick();

	debug("DT nb842clocks done stage %d scene %d", game->_stage, game->_scene ? game->_scene->_sceneId : 0);
}

void selfTestNb470() {
	Game *game = activeGame();

	if (!game) {
		debug("DT nb470 FAILED: no game");

		return;
	}

	testShipData(*game);
	debug("DT nb470 done");
}

} // End of anonymous namespace

bool selfTestNbScenes2(const Common::String &tool) {
	if (tool == "nb842")
		selfTestNb842();
	else if (tool == "nb842play15")
		selfTestNb842Play(15);
	else if (tool == "nb842clocks")
		selfTestNb842Clocks();
	else if (tool == "nb842play4")
		selfTestNb842Play(4);
	else if (tool == "nb470play")
		selfTestNb842Play(17);
	else if (tool == "nb470")
		selfTestNb470();
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI
