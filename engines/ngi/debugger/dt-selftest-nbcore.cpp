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
#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/newbarmalei/cursor.h"
#include "ngi/adv/newbarmalei/module.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"
#include "ngi/adv/newbarmalei/scroll.h"

namespace NGI {
namespace DT {

namespace {

using namespace Newbarmalei;

// ScrollLimits_getCursor (42B560) written out again from the original, for the points of the table
int expectedCursor(const Common::Rect &view, int left, int right, int x) {
	if (x > view.left + 150 || view.left < left) {
		if (x >= view.right - 150 && view.right <= right)
			return kCursorRight;

		return kCursorPointer;
	}

	return kCursorLeft;
}

void testScroll() {
	const Common::Rect saved = g_ngi->_sceneRect;
	uint failed = 0;
	uint cases = 0;
	const int lefts[3] = { 0, 50, -100 };
	const int rights[3] = { 800, 1100, 2000 };

	for (int l = 0; l < 3; l++) {
		for (int r = 0; r < 3; r++) {
			for (int viewLeft = -120; viewLeft <= 1300; viewLeft += 37) {
				for (int x = viewLeft - 20; x <= viewLeft + 820; x += 23) {
					ScrollLimits limits;

					limits._left = lefts[l];
					limits._right = rights[r];
					g_ngi->_sceneRect = Common::Rect(viewLeft, 0, viewLeft + 799, 479);

					const int want = expectedCursor(g_ngi->_sceneRect, lefts[l], rights[r], x);

					cases++;

					if (limits.cursorAt(x) != want)
						failed++;
				}
			}
		}
	}

	g_ngi->_sceneRect = saved;

	// the constructor: right 0, left 100
	ScrollLimits fresh;

	if (fresh._right != 0 || fresh._left != 100)
		failed++;

	debug("DT nbscroll cases %u failed %u", cases, failed);
}

Movement *makeMovement(int id, Movement *reversed) {
	Movement *movement = new Movement();

	movement->_id = id;
	movement->_currMovement = reversed;

	return movement;
}

Common::String ids(const AniObject &ani) {
	Common::String text;

	for (uint i = 0; i < ani._movements.size(); i++)
		text += Common::String::format("%d ", ani._movements[i]->_id);

	return text;
}

// 472B60 and 472C90 on a made list, then the borrow of 45BAF0 and its return
void testBorrow() {
	uint failed = 0;
	AniObject ani;
	Movement *a = makeMovement(1, nullptr);
	Movement *b = makeMovement(2, nullptr);
	Movement *ra = makeMovement(11, a);
	Movement *rb = makeMovement(12, b);
	Movement *c = makeMovement(3, nullptr);
	Movement *rc = makeMovement(13, c);

	// plain movements go before the reversed ones that end the list; a reversed one goes to the end
	Ani::addMovement(&ani, a);
	Ani::addMovement(&ani, ra);
	Ani::addMovement(&ani, b);
	Ani::addMovement(&ani, rb);
	Ani::addMovement(&ani, c);
	Ani::addMovement(&ani, rc);

	const Common::String order = ids(ani);

	debug("DT nbborrow order %s", order.c_str());

	if (order != "1 2 3 11 12 13 ")
		failed++;

	// a plain one takes its reversed one along, a reversed one does not
	Ani::removeMovement(&ani, b);

	if (ids(ani) != "1 3 11 13 ")
		failed++;

	Ani::removeMovement(&ani, ra);

	if (ids(ani) != "1 3 13 ")
		failed++;

	ani._movements.clear();
	delete a;
	delete b;
	delete ra;
	delete rb;
	delete c;
	delete rc;

	Game *game = activeGame();
	Newbarmalei::Scene *library = game ? game->sceneById(429) : nullptr;
	AniObject *source = library ? library->aniById(430, 0) : nullptr;
	// an object of its own, so that no id of its movements or statics is the one of a borrowed
	Common::ScopedPtr<AniObject> own(new AniObject());
	AniObject *target = own.get();

	if (!source || source->_movements.size() < 3 || source->_staticsList.size() < 2) {
		debug("DT nbborrow no library scene: failed %u", failed + 1);

		return;
	}

	uint16 statics[3] = { static_cast<uint16>(source->_staticsList[0]->_id), static_cast<uint16>(source->_staticsList[1]->_id), 0 };
	uint16 movements[4] = {};
	uint16 none[4] = {};

	for (int i = 0; i < 3; i++)
		movements[i] = static_cast<uint16>(source->_movements[i]->_id);

	const uint movementsBefore = target->_movements.size();
	const uint staticsBefore = target->_staticsList.size();
	const uint sourceMovements = source->_movements.size();
	const uint sourceStatics = source->_staticsList.size();
	AniObject *hero = game->_hero;

	game->_hero = target;
	game->_borrow.borrowMovements(statics, movements, none, none);

	const bool took = target->_movements.size() == movementsBefore + 3 && target->_staticsList.size() == staticsBefore + 2
		&& target->getMovement(movements[0]) == source->_movements[0];

	game->_borrow.restoreHero();

	const bool gave = target->_movements.size() == movementsBefore && target->_staticsList.size() == staticsBefore
		&& source->_movements.size() == sourceMovements && source->_staticsList.size() == sourceStatics && !game->_borrow.hero();

	game->_hero = hero;
	debug("DT nbborrow movements %u -> %u, statics %u -> %u, source %u %u", movementsBefore, target->_movements.size(), staticsBefore,
		target->_staticsList.size(), source->_movements.size(), source->_staticsList.size());
	debug("DT nbborrow took %s gave %s", took ? "yes" : "NO", gave ? "yes" : "NO");

	// what is left of the borrowed ones belongs to the library
	own->_movements.clear();
	own->_staticsList.clear();

	if (!took || !gave)
		failed++;

	debug("DT nbborrow failed %u", failed);
}

// the defaults of the parrot are the data at 4E1214, the setters 44AA50 to 44AF00 set one value
void testParrot() {
	uint failed = 0;
	Game *game = activeGame();

	if (!game) {
		debug("DT nbparrot no game: failed 1");

		return;
	}

	Parrot parrot(*game);

	// the values of the data at 4E1214
	const bool defaults = parrot.ceilingY() == 120 && parrot.fallLimitY() == 120 && parrot.perchX() == -1 && !parrot.mode() &&
		!parrot.activated() && !parrot.ani();

	parrot.setTopLimit(77);
	parrot.setPerch(300, 10);

	const bool setters = parrot.ceilingY() == 77 && parrot.perchX() == 300;
	const uint16 sounds[3] = { 1318, 1319, 1320 };
	const int gate[3] = { 1, 0, 1 };

	parrot.setSpeechList(3, sounds, gate);

	const bool speech = parrot.speechCount() == 3;

	// 44AC00 sets the flag before it looks for the animation; without one nothing else happens
	parrot.activate();
	parrot.release();

	const bool idle = parrot.activated() == 1 && !parrot.ani();

	// Flock_cursorHit (402D50) with no bird in flight
	const bool flock = game->_flock.cursorAt(1165) == kCursorPointer && game->_flock.cursorAt(1166) == kCursorPointer;

	debug("DT nbparrot defaults %d setters %d speech %d idle %d flock %d", defaults, setters, speech, idle, flock);
	failed = !defaults + !setters + !speech + !idle + !flock;
	debug("DT nbparrot failed %u", failed);
}

} // End of anonymous namespace

bool selfTestNbCore(const Common::String &tool) {
	if (tool == "nbscroll")
		testScroll();
	else if (tool == "nbborrow")
		testBorrow();
	else if (tool == "nbparrot")
		testParrot();
	else
		return false;

	return true;
}

} // namespace DT
} // namespace NGI
