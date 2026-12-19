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

#include "common/debug.h"
#include "common/endian.h"
#include "common/textconsole.h"
#include "common/util.h"

#include "tesoro/core/collision.h"
#include "tesoro/core/level.h"
#include "tesoro/core/screen.h"
#include "tesoro/core/streamutil.h"
#include "tesoro/debug.h"
#include "tesoro/kinds/cameraframe.h"
#include "tesoro/kinds/cursor.h"
#include "tesoro/kinds/menuitem.h"
#include "tesoro/kinds/pathobject.h"
#include "tesoro/kinds/spriteobject.h"
#include "tesoro/kinds/walkfloor.h"

namespace Tesoro {

static const uint32 kHeaderSize = 0xc;
static const uint32 kRoomRecordSize = 0x28;
static const uint32 kObjectRecordSize = 0x20;
static const uint32 kMaxCount = 100000;
static const uint32 kMaxExtra = 0x1000;

Level::~Level() {
	for (uint i = 0; i < _owned.size(); ++i)
		delete _owned[i];
}

bool Level::load(Common::SeekableReadStream &dat, uint32 entryOffset, int mode, int32 now) {
	_loadTime = now;
	initPlain();
	_camera.reset();

	if (!dat.seek(entryOffset + 4, SEEK_SET))
		return false;

	byte head[kHeaderSize];
	if (!readExactly(dat, head, sizeof(head)))
		return false;
	const uint32 roomCount = READ_LE_UINT32(head);
	const uint32 bankCount = READ_LE_UINT32(head + 4);
	if (roomCount > kMaxCount || bankCount > kMaxCount) {
		warning("implausible counts (%u rooms, %u levelPlayers)", roomCount, bankCount);
		return false;
	}

	_objects.clear();
	_movedObjects.clear();

	// The banks follow the header one after the other; back to back
	_levelPlayers.resize(bankCount);
	for (uint32 i = 0; i < bankCount; ++i) {
		if (!_levelPlayers[i].load(dat, (uint32)dat.pos(), mode))
			return false;
	}

	_rooms.resize(roomCount);
	int32 sortOffset = 0;
	for (uint32 r = 0; r < roomCount; ++r) {
		// read each room record
		byte rec[kRoomRecordSize];
		if (!readExactly(dat, rec, sizeof(rec)))
			return false;
		const uint16 objectCount = READ_LE_UINT16(rec + 0x20);
		const uint16 extent = READ_LE_UINT16(rec + 0x22);
		_rooms[r].init(r, READ_LE_INT32(rec + 0x24), (int16)sortOffset);
		sortOffset += extent;

		for (uint16 o = 0; o < objectCount; ++o) {
			// read each object record
			byte orec[kObjectRecordSize];
			if (!readExactly(dat, orec, sizeof(orec)))
				return false;

			ObjectRecord record;
			record.x = READ_LE_INT32(orec);
			record.y = READ_LE_INT32(orec + 4);
			record.sortOffset = (int16)READ_LE_UINT16(orec + 8);
			memcpy(record.name, orec + 0xc, 12);
			record.name[12] = 0;
			record.kind = READ_LE_UINT32(orec + 0x18);

			// Kind specific data, then the indices of the object's banks.
			const uint32 extraSize = READ_LE_UINT32(orec + 0x1c);
			if (extraSize > kMaxExtra) {
				warning("object record with %u bytes of data", extraSize);
				return false;
			}
			record.extra.resize(extraSize);
			record.banks.resize(orec[0xb]);
			if (!readExactly(dat, extraSize ? &record.extra[0] : nullptr, extraSize) ||
					!readExactly(dat, record.banks.empty() ? nullptr : &record.banks[0], record.banks.size()))
				return false;

			Object *object = createObject(record, _rooms[r]);
			if (record.kind == kKindCameraFrame)
				_cameraFrame = static_cast<CameraFrame *>(object);
			if (object) {
				object->setKindId((byte)record.kind);
				object->setRoom(&_rooms[r]);
				_owned.push_back(object);
				_objects.push_back(object);
			}
		}
	}
	// default camera bouinds
	_camera.setBounds(-kScreenHalfWidth, kScreenHalfHeight - 1, kScreenHalfWidth - 1, -kScreenHalfHeight);
	_deferredReloaded = false;
	return true;
}

Object *Level::createObject(const ObjectRecord &record, Room &room) {
	if (record.kind == kKindPlain) {
		Object *object = new Object();
		object->initAnimated(record, room.sortOffset(), _levelPlayers, 0);
		return object;
	}

	if (record.kind == kKindCameraFrame) {
		CameraFrame *object = new CameraFrame();
		object->init(record, room.sortOffset(), _levelPlayers);
		return object;
	}

	if (record.kind == kKindSprite) {
		SpriteObject *object = new SpriteObject();
		object->init(record, room.sortOffset(), _levelPlayers, _loadTime);
		return object;
	}
	// kind 4 is unused
	if (record.kind == kKindWalkFloor) {
		WalkFloor *object = new WalkFloor();
		object->init(record, room.sortOffset(), _levelPlayers, _loadTime);
		return object;
	}

	if (record.kind == kKindPath) {
		PathObject *object = new PathObject();
		object->init(record, room.sortOffset(), _levelPlayers, _loadTime);
		return object;
	}

	if (record.kind == kKindCursor) {
		Cursor *object = new Cursor();
		object->initMain(record, room.sortOffset(), _levelPlayers, _loadTime);
		return object;
	}

	if (record.kind == kKindMenuItem) {
		MenuItem *object = new MenuItem();
		object->init(record, room.sortOffset(), _levelPlayers, _loadTime);
		return object;
	}

	debugC(kDebugLoad, "object '%s' has the unknown kind %u, skipped", record.name, record.kind);
	return nullptr;
}

void Level::attachObjects() {
	for (uint i = 0; i < _objects.size(); ++i)
		_objects[i]->attachToLevel(this);
}

void Level::objectMoved(Object *object) {
	if (!(object->flags() & kCollidable))
		return;

	for (uint i = 0; i < _movedObjects.size(); ++i) {
		if (_movedObjects[i] == object)
			return;
	}
	_movedObjects.push_back(object);
}

void Level::collisionPass(int32 now) {
	_touches.clear();

	// The objects that moved get their bounds worked out first.
	for (uint i = 0; i < _movedObjects.size(); ++i) {
		Object *object = _movedObjects[i];
		object->updateBounds(now);
		object->setFlags(object->flags() | kProcessed);
	}

	// So do the collidable objects sharing a room with them.
	for (uint i = 0; i < _movedObjects.size(); ++i) {
		ObjectList &room = _movedObjects[i]->room()->objects();
		for (uint j = 0; j < room.size(); ++j) {
			Object *other = room[j];
			const uint32 flags = other->flags();
			if ((flags & kCollidable) && (flags & kActive) && !(flags & kProcessed))
				other->updateBounds(now);
		}
	}

	for (uint i = 0; i < _movedObjects.size(); ++i)
		_movedObjects[i]->setFlags(_movedObjects[i]->flags() & ~kProcessed);

	// Every moved collidable object against everything collidable and active in its room.
	for (uint i = 0; i < _movedObjects.size(); ++i) {
		Object *object = _movedObjects[i];
		if (!(object->flags() & kCollidable))
			continue;

		ObjectList &room = object->room()->objects();
		for (uint j = 0; j < room.size(); ++j) {
			Object *other = room[j];
			if (other == object || !(other->flags() & kCollidable) || !(other->flags() & kActive))
				continue;

			if (object->isHitter(other))
				resolveOverlap(object, other);
			else if (other->isHitter(object))
				resolveOverlap(other, object);
		}
	}

	for (uint i = 0; i < _touches.size(); ++i) {
		const Touch touch = _touches[i];
		touch.hitter->onTouched(touch.other, touch.time);
	}
	_touches.clear();

	// The moved objects go back to where they were before the move.
	for (uint i = 0; i < _movedObjects.size(); ++i) {
		Object *object = _movedObjects[i];
		object->setPosition(object->previousX(), object->previousY());
	}

	_movedObjects.clear();
	_loadTime = now;
}

const AnimStep *Level::shapeOf(Object *object) {
	AnimPlayer *player = object->currentPlayer();
	return player ? &player->bank()->step(player->current()) : nullptr;
}

static Outline outlineOf(const AnimStep &step) {
	Outline outline;
	outline.count = (uint16)step.entries.size();
	outline.split = step.firstDescent;
	outline.points = step.entries.begin();
	return outline;
}

int32 Level::shapedContactTime(Object *a, Object *b, const AnimStep *aShape, const AnimStep *bShape, int32 time, int32 dx, int32 dy) {
	const Outline ao = outlineOf(*aShape), bo = outlineOf(*bShape);
	const ObjectRect &am = a->movedArea(), &bm = b->movedArea();
	const ObjectRect &ah = a->hitRect(), &bh = b->hitRect();

	if (ao.count < 2 || bo.count < 2) {
		// One side is a single point: it must start outside the other outline, or finish outside it, to touch.
		if (ao.count == 1) {
			if (dx == 0 && dy == 0)
				return -1;
			if (!bo.contains(am.x1 - b->x(), am.y1 - b->y()))
				return 0;
			return bo.contains(am.x2 - b->x(), am.y2 - b->y()) ? -1 : 0;
		}
		if (dx == 0 && dy == 0)
			return 1;
		if (!ao.contains(bm.x1 - a->x(), bm.y1 - a->y()))
			return 0;
		return ao.contains(bm.x2 - a->x(), bm.y2 - a->y()) ? -1 : 0;
	}

	// Walk the movement in steps of one pixel along its longer axis, from the step the rectangle sweep reached,
	// and test the two outlines against each other at each.
	int32 steps = 0, stepX = 0, stepY = 0;
	int32 posX = (int32)((uint32)bm.x1 << 16), posY = (int32)((uint32)bm.y1 << 16);
	if (dx != 0 || dy != 0) {
		const int32 absX = ABS(dx), absY = ABS(dy);
		if (absX < absY) {
			steps = absY;
			stepX = (int32)((uint32)dx * 0xffff0000u) / steps;
			stepY = dy >= 0 ? -0x10000 : 0x10000;
			posX += 0x8000;
		} else {
			steps = absX;
			stepX = dx >= 0 ? -0x10000 : 0x10000;
			stepY = (int32)((uint32)dy * 0xffff0000u) / steps;
			posY += 0x8000;
		}
	}
	int32 start = (int32)(((int64)steps * time) >> 16);
	posX += start * stepX;
	posY += start * stepY;

	Common::Array<uint32> buffer(ao.count + bo.count + 8);
	int32 left = steps - start;
	for (;; --left) {
		const int32 offsetX = am.x1 - (posX >> 16), offsetY = am.y1 - (posY >> 16);
		const int32 x1 = ah.x1 + offsetX, x2 = ah.x2 + offsetX;
		if (x1 <= bh.x2 && bh.x1 <= x2) {
			Outline clipped;
			bo.clipColumns(bh.x1, bh.x2, x1, x2, clipped, buffer.begin());
			for (uint i = 0; i < clipped.count; ++i) {
				const uint32 p = buffer[i];
				buffer[i] = (uint32)(uint16)((int16)(p & 0xffff) - (int16)offsetX) | ((uint32)(uint16)((int16)(p >> 16) - (int16)offsetY) << 16);
			}
			if (ao.overlaps(clipped) || clipped.overlaps(ao))
				break;
		}
		if (left == 0)
			return -1;
		posY += stepY;
		posX += stepX;
	}
	if ((dx != 0 || dy != 0) && steps != left)
		return (int32)(((int64)(steps - left - 1) * 0x10000) / steps);
	return -1;
}

void Level::resolveOverlap(Object *a, Object *b) {
	const ObjectRect &am = a->movedArea(), &bm = b->movedArea();
	const ObjectRect &ah = a->hitRect(), &bh = b->hitRect();

	// How far a moves relative to b, and a's hit rectangle where it stood when b was last drawn.
	const int32 dx = (am.x2 - am.x1) - (bm.x2 - bm.x1);
	const int32 dy = (am.y2 - bm.y2) - am.y1 + bm.y1;
	const int32 offsetX = am.x1 - bm.x1;
	const int32 offsetY = am.y1 - bm.y1;
	const int32 time = sweepRects(ah.x1 + offsetX, ah.y1 + offsetY, ah.x2 + offsetX, ah.y2 + offsetY,
	                              bh.x1, bh.y1, bh.x2, bh.y2, dx, dy);
	if (time < 0)
		return;

	// Objects with an outline refine the rectangle result; the touch is dropped when this gives -1.
	const AnimStep *aShape = shapeOf(a), *bShape = shapeOf(b);
	int32 touchTime = time;
	if (aShape && bShape && !aShape->entries.empty() && !bShape->entries.empty())
		touchTime = shapedContactTime(a, b, aShape, bShape, time, dx, dy);
	if (touchTime == -1)
		return;

	const uint16 depth = MAX<uint16>((uint16)a->sortValue(), (uint16)b->sortValue());

	// Touches are ordered by time, then by depth, a later one going behind an equal one.
	uint at = 0;
	while (at < _touches.size() && !(touchTime < _touches[at].time || (touchTime == _touches[at].time && (int)depth < (int)_touches[at].depth)))
		++at;

	Touch touch;
	touch.hitter = a;
	touch.other = b;
	touch.time = touchTime;
	touch.depth = (int16)depth;
	_touches.insert_at(at, touch);
}

int Level::picturesReloaded() {
	return update();
}

int Level::update() {
	if (_deferredReloaded) {
		_deferredReloaded = false;
		// after deferred reload, run the picturesReloaded step
		return picturesReloaded();
	}

	collisionPass(_frameTime);
	return kUpdateDone;
}

void Level::cameraMoveTo(int32 x, int32 y, int32 duration, int32 now) {
	_camera.moveTo(x, y, duration, now);
}

WalkFloor *Level::floor() const {
	Object *target = _cameraFrame ? _cameraFrame->target() : nullptr;
	return target && target->kindId() == kKindWalkFloor ? static_cast<WalkFloor *>(target) : nullptr;
}

Object *Level::findObject(uint64 key) {
	for (uint i = 0; i < _objects.size(); ++i) {
		if (_objects[i]->nameKey() == key)
			return _objects[i];
	}
	return nullptr;
}

static void syncRecord(Common::Serializer &s, Object &object) {
	uint32 flags = object.flags();
	s.syncAsUint32LE(flags);
	object.setFlags(flags);
	object.syncState(s);
}

bool Level::syncRecords(SaveSerializer &s, const Object *skip) {
	uint64 key = 0;
	if (s.isSaving()) {
		for (uint i = 0; i < _objects.size(); ++i) {
			Object *object = _objects[i];
			if (object == skip)
				continue;
			key = object->nameKey();
			s.syncAsUint64LE(key);
			syncRecord(s, *object);
		}
		key = 0;
		s.syncAsUint64LE(key);
		return true;
	}

	for (;;) {
		s.syncAsUint64LE(key);
		if (s.pastEnd())
			return false;
		if (key == 0)
			return true;

		Object *object = findObject(key);
		if (!object) {
			debugC(kDebugSave, "the saved game names an object this level does not have");
			return false;
		}
		syncRecord(s, *object);
	}
}

void Level::drawRooms(int32 now, Display &display) {
	for (uint r = 0; r < _rooms.size(); ++r) {
		Room &room = _rooms[r];
		_camera.updateToward(room.cameraDivisor(), now);

		ObjectList &list = room.objects();
		for (uint i = 0; i < list.size(); ++i) {
			Object *object = list[i];
			const uint32 flags = object->flags();
			if (!(flags & kProcessed) && (flags & kVisible) && (flags & kActive)) {
				object->updateBounds(now);
				object->draw(_camera, display);
			}
		}
	}
}

bool Level::reloadDeferredAnims(Common::SeekableReadStream &dat) {
	bool ok = true;
	for (uint i = 0; i < _levelPlayers.size(); ++i) {
		if (_levelPlayers[i].bank() && !_levelPlayers[i].bank()->loadDeferredImages(dat))
			ok = false;
	}
	_deferredReloaded = true;
	return ok;
}

} // End of namespace Tesoro
