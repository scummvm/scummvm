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

#include "ngi/debugger/dt-b2kcheck.h"
#include "ngi/adv/barmalei2000/inventory.h"
#include "ngi/adv/barmalei2000/statusbar.h"

namespace NGI {
namespace DT {
namespace B2k {

using namespace Barmalei2000;

Posted g_posted[kPostedMax];
uint g_postedCount = 0;

namespace {

// the timers post their own message 2102 on the ticks
void recorder(Game &game, Message *message) {
	if (message->_cmd != 2102 && g_postedCount < kPostedMax) {
		Posted posted = { message->_cmd, message->_parentId & 0xFFFF, message->_x, message->_y, message->_z };

		g_posted[g_postedCount++] = posted;
	}
}

bool sameCommand(Command *a, Command *b) {
	const bool same = a->_cmd == b->_cmd && a->_messageNum == b->_messageNum && a->_x == b->_x && a->_y == b->_y && a->_z == b->_z;

	return same && a->_parentId == b->_parentId && a->_wait == b->_wait;
}

} // End of anonymous namespace

void sendRecorded(Game &game, int parent, int kind, int x, int y, int z, int param) {
	Message message(parent, kind, x, y, z, 1, 0, 0, 0);
	Barmalei2000::MessageHandler handler = game._handler;

	message._param = param;
	g_postedCount = 0;
	game._handler = recorder;
	handler(game, &message);
	game._handler = handler;
}

void send(Game &game, int parent, int kind, int x, int y, int z, int param) {
	Message message(parent, kind, x, y, z, 1, 0, 0, 0);

	message._param = param;
	game.post(&message, false);
}

void placeHero(AniObject *hero, int x, int y, int staticsId) {
	hero->setCurMovement(nullptr);
	hero->setCurStatics(hero->getStatic(staticsId));
	hero->setPos(x, y);
	hero->_flags &= ~(1 | 2 | 8);
	hero->_messageQueueId = 0;
}

MessageQueue *heroQueue(Game &game) {
	return queueOfAni(game._hero);
}

MessageQueue *queueOfAni(AniObject *ani) {
	const int id = ani->_messageQueueId;

	for (uint i = 0; id && i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i]->_listId == id)
			return (*g_ngi->_globalMessageQueueList)[i];
	}

	return nullptr;
}

Barmalei::TimedCommand *findTimer(Game &game, int parent, int limit) {
	for (uint i = 0; i < game._timedCommands.size(); i++) {
		Barmalei::TimedCommand *timer = game._timedCommands[i];

		if (timer->_message && timer->_message->_cmd == 2102 && timer->_trigger == 1008 && (timer->_message->_parentId & 0xFFFF) == parent && timer->_limit == limit)
			return timer;
	}

	return nullptr;
}

MessageQueue *newestWithId(int id) {
	for (uint i = g_ngi->_globalMessageQueueList->size(); i > 0; i--) {
		if ((*g_ngi->_globalMessageQueueList)[i - 1]->_id == id)
			return (*g_ngi->_globalMessageQueueList)[i - 1];
	}

	return nullptr;
}

int liveQueues(int id) {
	int count = 0;

	for (uint i = 0; i < g_ngi->_globalMessageQueueList->size(); i++) {
		if ((*g_ngi->_globalMessageQueueList)[i]->_id == id)
			count++;
	}

	return count;
}

bool sameQueues(MessageQueue *running, MessageQueue *expected) {
	if (!running || !expected || running->getCount() > expected->getCount() || running->getCount() < 1)
		return false;

	const uint skip = expected->getCount() - running->getCount();

	for (uint i = 0; i < running->getCount(); i++) {
		if (!sameCommand(running->getCommandByIndex(i), expected->getCommandByIndex(i + skip)))
			return false;
	}

	return true;
}

void calmHero(Game &game, int x, int y, int staticsId) {
	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;
	game._scene->_x = 0;
	Barmalei::Ani::queueMessageQueue(game._hero, nullptr);
	placeHero(game._hero, x, y, staticsId);
	send(game, 0, 2100, 0, 0, 1);
}

bool findHit(Game &game, int id, int &px, int &py) {
	for (int y = 0; y < 480; y += 3) {
		for (int x = 0; x < 800; x += 3) {
			if (static_cast<uint16>(game._scene->hitTest(x + g_ngi->_sceneRect.left, y + g_ngi->_sceneRect.top, nullptr)) == id) {
				px = x;
				py = y;

				return true;
			}
		}
	}

	return false;
}

bool findHitInScene(Game &game, int id, int &px, int &py) {
	const int width = Barmalei::backgroundWidth(game._scene);

	for (int left = 0; left + 800 <= width; left += 200) {
		g_ngi->_sceneRect.left = left;
		g_ngi->_sceneRect.right = left + 799;

		if (findHit(game, id, px, py))
			return true;
	}

	g_ngi->_sceneRect.left = 0;
	g_ngi->_sceneRect.right = 799;

	return false;
}

bool locateObject(Game &game, int id, int minX, int maxX, int &px, int &py) {
	Common::Rect &view = g_ngi->_sceneRect;
	const int width = Barmalei::backgroundWidth(game._scene);

	for (int y = 0; y < 480; y += 3) {
		for (int x = minX; x < maxX; x += 3) {
			if (static_cast<uint16>(game._scene->hitTest(x, y + view.top, nullptr)) != id)
				continue;

			const int left = CLIP(x - 400, 0, width - view.width());

			view.moveTo(Common::Point(left, view.top));
			px = x - left;
			py = y;

			return true;
		}
	}

	return false;
}

void holdItemPicture(Game &game, int id) {
	Barmalei2000::Inventory *inventory = game._statusBar->_inventory.get();
	PictureObject *source = game.sceneById(965)->pictureById(id, 0);

	if (!source)
		source = game._scene->pictureById(id, 0);

	inventory->dropHeld(false);

	if (source) {
		inventory->_held = new PictureObject(source);
		game._scene->addPicture(inventory->_held);
	}
}

void clickAt(Game &game, int x, int y) {
	Common::Event event;

	event.mouse = Common::Point(x, y + 40);
	event.type = Common::EVENT_MOUSEMOVE;
	game.handleEvent(event);
	event.type = Common::EVENT_LBUTTONDOWN;
	game.handleEvent(event);
	event.type = Common::EVENT_LBUTTONUP;
	game.handleEvent(event);
}

void runTicks(Game &game, int ticks, const char *name, const PlayClick *clicks, uint clickCount) {
	uint next = 0;

	for (int tick = 0; tick < ticks; tick++) {
		if (next < clickCount && clicks[next]._tick == tick) {
			clickAt(game, clicks[next]._x, clicks[next]._y);
			next++;
		}

		game.tick();

		if (tick == ticks - 1 || (tick % 150 == 149 && ticks > 300)) {
			g_system->updateScreen();
			testShotNow();
		}

		if (tick % 100 == 0)
			debug("DT %s tick %d: scene %d hero (%d, %d) view %d exit %d", name, tick, game._scene ? game._scene->_sceneId : -1, game._hero ? game._hero->pivotX() : -1, game._hero ? game._hero->pivotY() : -1, g_ngi->_sceneRect.left, game._exitCode);
	}
}

} // End of namespace B2k
} // End of namespace DT
} // End of namespace NGI
