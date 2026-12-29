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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_HAVOKFILE_H
#define DIRECTOR_LINGO_XTRAS_CAST_HAVOKFILE_H

#include "common/array.h"
#include "common/str.h"

#include "math/quat.h"
#include "math/vector3d.h"

namespace Director {

// The axis is taken as it is, also if its length is not 1
Math::Quaternion getHavokRotation(const Math::Vector3d &axis, float angle);

// What a HKE file has, the scene of a HAVOK world. All lengths are in meters.
struct HavokFile {
	struct Primitive {
		enum Type {
			kGeometry,
			kSphere,
			kPlane
		};
		Type type;
		float mass;
		Math::Quaternion rotation;
		Math::Vector3d translation;
		uint geometry;			// The index
		bool isConvex = true;	// Of the geometry
		float radius;
		Math::Vector3d normal;	// Of the plane, with its distance from the origin
		float distance;
		bool hasNoCollisions;
	};
	struct Body {
		Common::String name;
		float restitution, friction;
		Math::Quaternion rotation;
		Math::Vector3d translation, linearVelocity, angularVelocity;
		bool hasNoCollisions, isActive;
		uint collection;
		Math::Vector3d displacement;	// From the place of the model to the center of mass
		Common::Array<Primitive> primitives;
	};
	struct Action {
		enum Type {
			kSpring,
			kDashpot,
			kAngularDashpot,
			kDrag			// Of all bodies
		};
		Type type;
		uint collection = 0;
		Common::String name;
		Common::String bodies[2];		// The second one can be missing
		Math::Vector3d points[2];		// From the center of mass, or of the world if there is no body
		Math::Quaternion rotation;
		float strength, damping, restLength = 0;
		bool onCompression = true, onExtension = true;
	};
	struct Pair {
		Common::String names[2];
	};

	float scale = 1;	// The meters of a unit
	Math::Vector3d gravity;
	float tolerance = 0.1f;
	bool hasDrag = false;
	float drag[2] = { 0, 0 };	// Linear and angular
	struct Geometry {
		Common::Array<Math::Vector3d> points;
		Common::Array<uint> triangles;	// The indexes of three points for each
	};
	Common::Array<Geometry> geometries;
	Common::Array<Common::String> geometryNames;
	struct Collection {
		Common::String name;
		bool isRungeKutta = false;
	};
	Common::Array<Collection> collections;	// The bodies of each one are moved in the same way
	Common::Array<Body> bodies;
	Common::Array<Action> actions;
	Common::Array<Pair> disabledPairs;

	// Returns false if the file is damaged
	bool read(const Common::Array<byte> &data);
};

} // End of namespace Director

#endif
