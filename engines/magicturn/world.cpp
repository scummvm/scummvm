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

#include "common/file.h"
#include "common/textconsole.h"

#include "magicturn/serializer.h"
#include "magicturn/world.h"

namespace MagicTurn {

World::World() : _houseModel(new Model("house")), _house(new House(*_houseModel)), _nextSerial(0) {
	loadModels();
	for (int i = 0; i < kFirstObject; i++) {
		_objects.push_back(Common::SharedPtr<Object>(new Object()));
		_objectKinds.push_back(0);
	}
}

void World::loadModels() {
	const int kMaxModelCount = 1000;
	Common::File file;
	if (!file.open("models.aaa"))
		error("Could not open models.aaa");

	// Each line has the number and the name of a model, for example "#10 aristo"
	while (!file.eos()) {
		const Common::String line = file.readLine();
		int number;
		char name[32];
		if (sscanf(line.c_str(), " # %d %31s", &number, name) != 2)
			continue;
		if (number < 0 || number >= kMaxModelCount)
			error("Invalid model number %d in models.aaa", number);
		if ((uint)number >= _models.size())
			_models.resize(number + 1);
		_models[number].reset(new Model(name));
	}
}

static void syncLine(Common::Serializer &s, Line &line) {
	syncVector(s, line.start);
	syncVector(s, line.end);
	s.syncAsUint32LE(line.color);
	s.syncAsSint32LE(line.group);
}

void World::syncGame(Common::Serializer &s) {
	syncArray(s, _objectKinds, Common::Serializer::Sint32LE);
	_objects.resize(_objectKinds.size());
	for (uint i = 0; i < _objects.size(); i++) {
		bool exists = _objects[i].get() != nullptr;
		s.syncAsByte(exists);
		if (s.isLoading())
			_objects[i].reset(exists ? new Object() : nullptr);
		if (exists)
			_objects[i]->syncGame(s);
	}
	s.syncAsSint32LE(_nextSerial);
	syncArray(s, _lines, syncLine);
}

const Model *World::getModel(int number) const {
	return number >= 0 && (uint)number < _models.size() ? _models[number].get() : nullptr;
}

Object *World::getObject(int number) const {
	return number >= 0 && (uint)number < _objects.size() ? _objects[number].get() : nullptr;
}

int World::createObject(int model) {
	if (!getModel(model))
		error("Invalid model %d", model);
	uint number = kFirstObject;
	while (number < _objects.size() && _objects[number])
		number++;
	if (number == _objects.size()) {
		_objects.push_back(Common::SharedPtr<Object>());
		_objectKinds.push_back(0);
	}
	_objects[number].reset(new Object());
	_objects[number]->serial = _nextSerial++;
	_objects[number]->model = model;
	_objectKinds[number] = model;
	return number;
}

void World::deleteObject(int number) {
	Object *object = getObject(number);
	if (!object || number < kFirstObject)
		error("Invalid object %d", number);
	if (Object *holder = getObject(object->holder))
		holder->held = holder->heldNode = -1;
	if (Object *held = getObject(object->held))
		held->holder = -1;
	_objects[number].reset();
}

int World::createLine(const Line &line) {
	uint index = 0;
	while (index < _lines.size() && _lines[index].group >= 0)
		index++;
	if (index == _lines.size())
		_lines.push_back(Line());
	_lines[index] = line;
	if (line.group < 0)
		_lines[index].group = index;
	return _lines[index].group;
}

void World::deleteLines(int group) {
	for (Line &line : _lines) {
		if (line.group == group)
			line.group = -1;
	}
}

void World::updateRooms() {
	for (uint i = kCamera; i < _objects.size(); i++) {
		if (_objects[i])
			_objects[i]->room = _house->findRoom(_objects[i]->position, _objects[i]->room);
	}
}

Collision World::checkCollision(Object &object, float radius, CollisionMode mode) const {
	Collision collision;
	object.room = _house->findRoom(object.position, object.room);
	if (object.room == _house->getGarden())
		return collision;

	if (mode != kCollideObjects && _house->checkCollision(object.room, object.position, radius, collision.normal)) {
		collision.type = Collision::kWall;
		return collision;
	}
	if (mode == kCollideWalls)
		return collision;

	for (uint i = kFirstObject; i < _objects.size(); i++) {
		const Object *other = _objects[i].get();
		if (!other || other == &object || other->room != object.room || !other->visible || !other->solid)
			continue;
		const Model &model = *_models[other->model];
		Math::Vector3d center = model.getCenter(other->animationStart + other->frame);
		other->getMatrix().transform(&center, true);
		if (center.getDistanceTo(object.position) <= model.getRadius() + radius) {
			collision.type = Collision::kObject;
			collision.center = center;
			collision.radius = model.getRadius();
			return collision;
		}
	}
	return collision;
}

} // End of namespace MagicTurn
