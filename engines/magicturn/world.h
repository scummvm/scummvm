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

#ifndef MAGICTURN_WORLD_H
#define MAGICTURN_WORLD_H

#include "common/array.h"
#include "common/ptr.h"

#include "math/vector3d.h"

#include "magicturn/collision.h"
#include "magicturn/house.h"
#include "magicturn/model.h"
#include "magicturn/object.h"

namespace MagicTurn {

/** A line drawn in the world */
struct Line {
	Math::Vector3d start;
	Math::Vector3d end;
	uint32 color;
	int group; // -1 if the line is not in use

	Line() : color(0), group(-1) {}
};

/** The house and its contents */
class World {
public:
	enum {
		kPlayer = 0,
		kCamera = 1,
		kFirstObject = 2
	};

	enum CollisionMode {
		kCollideAll,
		kCollideObjects,
		kCollideWalls
	};

	World();
	void syncGame(Common::Serializer &s);

	const House &getHouse() const { return *_house; }
	const Model &getHouseModel() const { return *_houseModel; }

	/** Returns nullptr if the model does not exist */
	const Model *getModel(int number) const;

	uint getObjectCount() const { return _objects.size(); }

	/** Returns nullptr if the object does not exist */
	Object *getObject(int number) const;
	int createObject(int model);
	void deleteObject(int number);

	/** Get the character of an object, or its model if it is not a character. It is still available after the deletion of the object. */
	int getObjectKind(int number) const { return number >= 0 && (uint)number < _objectKinds.size() ? _objectKinds[number] : -1; }
	void setObjectKind(int number, int kind) { _objectKinds[number] = kind; }

	const Common::Array<Line> &getLines() const { return _lines; }

	/** Add a line to its group, or to a new one if the group is -1. Returns the group. */
	int createLine(const Line &line);
	void deleteLines(int group);

	/** Update the rooms of the camera and of the objects */
	void updateRooms();

	/** Check the collisions of an object with the house and with the other objects, after updating its room */
	Collision checkCollision(Object &object, float radius, CollisionMode mode) const;

private:
	void loadModels();

	Common::ScopedPtr<Model> _houseModel;
	Common::ScopedPtr<House> _house;
	Common::Array<Common::SharedPtr<Model> > _models;
	Common::Array<Common::SharedPtr<Object> > _objects;
	Common::Array<int> _objectKinds;
	Common::Array<Line> _lines;
	int _nextSerial;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_WORLD_H
