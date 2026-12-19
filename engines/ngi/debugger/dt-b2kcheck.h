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

#ifndef NGI_DT_B2KCHECK_H
#define NGI_DT_B2KCHECK_H

#include "common/debug.h"
#include "common/events.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/determinism.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei/scenetools.h"
#include "ngi/adv/barmalei2000/game.h"
#include "ngi/adv/barmalei2000/stagetools.h"

namespace NGI {
namespace DT {
namespace B2k {

/** The counter of the checks of a stage test */
struct Check {
	const char *_name;
	uint _cases = 0;
	uint _failed = 0;

	explicit Check(const char *name) : _name(name) {
	}

	void expect(bool ok, const char *what, int a = 0, int b = 0) {
		_cases++;

		if (!ok) {
			_failed++;
			debug("DT %s FAILED %s %d %d", _name, what, a, b);
		}
	}

	void report() const {
		debug("DT %s checks %u failed %u", _name, _cases, _failed);
	}
};

/** A message that the code under test posted to the handler of the stage */
struct Posted {
	int _cmd;
	int _parent;
	int _x;
	int _y;
	int _z;
};

enum {
	kPostedMax = 64
};

extern Posted g_posted[kPostedMax];
extern uint g_postedCount;

/** A message goes to the handler of the stage, the messages that it posts are recorded */
void sendRecorded(Barmalei2000::Game &game, int parent, int kind, int x = 0, int y = 0, int z = 0, int param = 0);
/** A message goes to the handler of the stage and stays the caller's */
void send(Barmalei2000::Game &game, int parent, int kind, int x = 0, int y = 0, int z = 0, int param = 0);
/** The hero stands at the point and looks the way of the statics (77 right, 16461 left) */
void placeHero(AniObject *hero, int x, int y, int staticsId);
/** The queue of the global list that the hero runs, none without one */
MessageQueue *heroQueue(Barmalei2000::Game &game);
/** The queue of the global list that the object runs: the one with the number that it keeps */
MessageQueue *queueOfAni(AniObject *ani);
/** The timer of the game that sends the message 2102 of the object every limit ticks */
Barmalei::TimedCommand *findTimer(Barmalei2000::Game &game, int parent, int limit);
/** The newest queue of the global list with the id of the data */
MessageQueue *newestWithId(int id);
/** The number of the queues of the global list with the id */
int liveQueues(int id);
/** The commands of the queues are the same in the tail of the running one */
bool sameQueues(MessageQueue *running, MessageQueue *expected);
/** The input is on and the hero stands still at the point (the view at the left end) */
void calmHero(Barmalei2000::Game &game, int x, int y, int staticsId);
/** The first point of the view where the object with the id is hit, false for none */
bool findHit(Barmalei2000::Game &game, int id, int &px, int &py);
/** The same, with the view moved along the scene until the object is hit */
bool findHitInScene(Barmalei2000::Game &game, int id, int &px, int &py);
/** The view moves to where the object is hit in the range of x; px, py: its place in the view */
bool locateObject(Barmalei2000::Game &game, int id, int minX, int maxX, int &px, int &py);
/** The boy holds the picture of the item (from the scene 965 or the running scene) */
void holdItemPicture(Barmalei2000::Game &game, int id);
/** A click of the left button at the point of the view, with the mouse move before it */
void clickAt(Barmalei2000::Game &game, int x, int y);
/** A scripted click of a play: at the tick, at the point of the view */
struct PlayClick {
	int _tick;
	int _x;
	int _y;
};

/** The stage runs for ticks with the scripted clicks; a shot every 150 ticks, a line every 100 */
void runTicks(Barmalei2000::Game &game, int ticks, const char *name, const PlayClick *clicks = nullptr, uint clickCount = 0);

} // End of namespace B2k
} // End of namespace DT
} // End of namespace NGI

#endif
