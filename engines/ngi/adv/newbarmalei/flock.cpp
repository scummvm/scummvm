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
#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/cursor.h"
#include "ngi/adv/newbarmalei/flock.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

namespace {

// the library scene and its birds (flockAniIds, 4E0210); the even ones are the first five
const int kLibraryScene = 429;
const uint16 kBirdIds[10] = { 1165, 1166, 1167, 1168, 1169, 1170, 1171, 1172, 1228, 1479 };

// the movements: flying in a flock, standing at the start of the flight, and the two rests
const int kFly = 23;
const int kFlyBack = 562;
const int kStartRight = 4039;
const int kStartLeft = 4040;
const int kBackStatics = 16424;
const int kStatics = 40;
const int kBirdMessage = 2102;

// the queues of the library scene, one for each direction of the bird
const int kQueueLeft = 1827;
const int kQueueRight = 1845;

// the flock that runs, for the callback of the movement
Flock *s_flock = nullptr;

// rand of the exe
int randomValue() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// rand() % limit; the original divides by zero for a limit of 0
int randomBelow(int limit) {
	return limit > 0 ? randomValue() % limit : 0;
}

}

Flock::Flock(Game &game) : _game(game) {
	for (int i = 0; i < 10; i++)
		_taken[i] = false;

	s_flock = this;
}

Flock::~Flock() {
	if (s_flock == this)
		s_flock = nullptr;
}

AniObject *Flock::findBird(const Common::Array<AniObject *> &list, int id) const {
	for (uint i = 0; i < list.size(); i++) {
		if (static_cast<uint16>(list[i]->_id) == static_cast<uint16>(id))
			return list[i];
	}

	return nullptr;
}

// Flock_offsetAll (402860)
void Flock::offsetAll(int dx, int dy) {
	for (uint i = 0; i < _spawned.size(); i++)
		_spawned[i]->setPos(_spawned[i]->pivotX() - dx, _spawned[i]->pivotY() - dy);
}

// Flock_spawn (4028B0)
void Flock::spawn(int count, const Common::Point *points) {
	Scene *library = _game.sceneById(kLibraryScene);

	for (int n = 0; n < count && _game._scene && library; n++) {
		bool free = false;

		for (int i = 0; i < 5; i++)
			free |= !_taken[2 * i];

		// the original draws until it finds a free one
		if (!free)
			break;

		int pick = randomValue() % 5;

		while (_taken[2 * pick])
			pick = randomValue() % 5;

		_taken[2 * pick] = true;

		AniObject *ani = library->aniById(kBirdIds[2 * pick], 0);

		if (!ani)
			continue;

		_game._scene->addStaticAni(ani, true);
		Ani::setStaticsAt(ani, points[n].x, points[n].y, randomValue() % 2 ? kStartRight : kStartLeft, 0);
		ani->_z = 0;
		_spawned.push_back(ani);
		ani->_shadowsOn = 0;
		_game.post(new Message(ani->_id, kBirdMessage, 0, 0, 0, 1, 0, 0, 0));
	}
}

// Flock_spawnArea (402A70)
void Flock::spawnArea(int count, int left, int top, int right, int bottom, bool spread, int zLow, int zHigh) {
	Scene *library = _game.sceneById(kLibraryScene);

	if (count > 10)
		count = 10;

	for (int n = 0; n < count && _game._scene && library; n++) {
		bool free = false;

		for (int i = 0; i < 10; i++)
			free |= !_taken[i];

		if (!free)
			break;

		int pick = randomValue() % 10;

		while (_taken[pick])
			pick = randomValue() % 10;

		_taken[pick] = true;

		AniObject *ani = library->aniById(kBirdIds[pick], 0);

		if (!ani)
			continue;

		ani->_initialCounter = _game._scene->_sceneId == 135;
		_game._scene->addStaticAni(ani, true);

		const int x = spread ? left + randomBelow(right - left) : left - randomBelow((right - left) / 3);
		const int y = top + randomBelow(bottom - top);

		Ani::setStaticsAt(ani, x, y, kFly, 0);
		ani->_z = zHigh - (n + 1) * ((zHigh - zLow) / count);
		Ani::update(ani);
		Ani::startAnim(ani, kFly, 0);

		const int steps = randomValue() % 4;

		for (int i = 0; i < steps; i++)
			Ani::update(ani);

		ani->_shadowsOn = 0;
		_area.push_back(ani);
		ani->_callback1 = moveCallback;
	}

	_left = left;
	_top = top;
	_right = right;
	_bottom = bottom;
}

// Flock_moveCallback (402CD0)
void Flock::moveCallback(int frame, Common::Point *point, int x, int y) {
	if (!s_flock)
		return;

	if (y >= s_flock->_top) {
		if (y <= s_flock->_bottom)
			point->y += randomValue() % 41 - 20;
		else
			point->y -= 30;
	} else {
		point->y += 30;
	}

	point->x -= randomValue() % 20;
}

// Flock_cursorHit (402D50)
int Flock::cursorAt(int aniId) const {
	switch (static_cast<int16>(aniId)) {
	case 1165:
	case 1167:
	case 1169:
	case 1171:
	case 1228:
		if (findBird(_spawned, aniId))
			return kCursorHand;

		break;

	default:
		break;
	}

	return kCursorPointer;
}

// Flock_clear (402E60)
void Flock::clear() {
	for (uint i = 0; i < _area.size(); i++) {
		if (_game._scene)
			_game._scene->removeAni(_area[i]);

		Ani::reset(_area[i]);
		_area[i]->_callback1 = nullptr;
		_area[i]->_initialCounter = 0;
	}

	_area.clear();

	for (uint i = 0; i < _spawned.size(); i++) {
		if (_game._scene)
			_game._scene->removeAni(_spawned[i]);

		Ani::reset(_spawned[i]);
	}

	_spawned.clear();

	for (int i = 0; i < 10; i++)
		_taken[i] = false;
}

// Flock_rebounce (402F20)
bool Flock::rebounce(const Message *message) {
	if (_busy)
		return false;

	_busy = true;

	AniObject *ani = findBird(_area, message->_parentId);

	if (!ani) {
		_busy = false;

		return false;
	}

	if (message->_z == kFly) {
		if (ani->pivotX() < _left)
			Ani::startAnim(ani, kFlyBack, 0);
		else
			Ani::startAnim(ani, kFly, 0);
	} else if (message->_z == kFlyBack) {
		if (ani->pivotX() <= _right)
			Ani::startAnim(ani, kFlyBack, 0);
		else
			Ani::startAnim(ani, kFly, 0);
	}

	_busy = false;

	return true;
}

// Flock_goStatics (403030)
void Flock::goStatics(const Message *message) {
	AniObject *ani = findBird(_spawned, message->_parentId);

	if (!ani)
		return;

	Ani::queueMessageQueue(ani, nullptr);

	if (ani->_flags & 8) {
		Ani::setStatic(ani, kBackStatics);
		Ani::startAnim(ani, kFlyBack, 0);
	} else {
		Ani::setStatic(ani, kStatics);
		Ani::startAnim(ani, kFly, 0);
	}

	for (uint i = 0; i < _spawned.size(); i++) {
		if (_spawned[i] == ani) {
			_spawned.remove_at(i);
			break;
		}
	}

	_area.push_back(ani);
	ani->_callback1 = moveCallback;
}

// Flock_startQueue (4030F0)
void Flock::startQueue(const Message *message) {
	AniObject *ani = findBird(_spawned, message->_parentId);
	Scene *library = _game.sceneById(kLibraryScene);

	if (!ani || !library)
		return;

	const int queueId = (ani->_flags & 8) ? kQueueRight - (randomValue() & 1) : kQueueLeft - (randomValue() & 1);
	MessageQueue *source = library->queueById(queueId);

	if (!source)
		return;

	MessageQueue *queue = new MessageQueue(source, 0, 1);

	for (uint i = 0; i < queue->getCount(); i++) {
		queue->getCommandByIndex(i)->_parentId = message->_parentId;
		queue->getCommandByIndex(i)->_param = 0;
	}

	queue->getCommandByIndex(1)->_messageNum = randomValue() % 34 + 2;

	switch (queueId) {
	case 1826:
	case 1844:
		queue->getCommandByIndex(3)->_messageNum = randomValue() % 24 + 12;
		break;

	case 1827:
	case 1845:
		queue->getCommandByIndex(9)->_messageNum = randomValue() % 24 + 12;
		queue->getCommandByIndex(3)->_messageNum = randomValue() % 14 + 4;
		queue->getCommandByIndex(5)->_messageNum = randomValue() % 14 + 4;
		queue->getCommandByIndex(7)->_messageNum = randomValue() % 14 + 4;

		for (int i = 2 * (randomValue() % 3); i > 0; i--)
			queue->removeCommand(2, true);

		break;

	default:
		break;
	}

	Ani::queueMessageQueue(ani, queue);
}

} // End of namespace Newbarmalei

} // End of namespace NGI
