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


#ifndef DIRECTOR_W3D_W3DCONTACTS_H
#define DIRECTOR_W3D_W3DCONTACTS_H

#include "director/w3d/w3dphysics.h"

namespace Director {

// Finds where the bodies of Havok touch. Only the closest points of two shapes are looked for,
// the ones of the steps before are kept as long as they are close enough. The order of everything
// here decides about the order of the contacts, and with it about the movement.
class ContactFinder {
public:
	ContactFinder(PhysicsSpace &space) : _space(space) {}

	// Moves bodies which overlap back to where they touch
	void find(Common::Array<PhysicsContact> &contacts);
	void remove(const PhysicsBody &body);
	// Has to be called when bodies fell asleep, before the contacts change
	void updateActivity();
	// The ones the search looks at
	PhysicsBody::Bounds getBounds(const PhysicsBody &body) const;

private:
	// The triangles of a kConcave, always divided at the mean of their centers. The order in which
	// they are found decides about the order of the contacts.
	struct Tree {
		struct Node {
			int children[2] = { -1, -1 };
			uint triangle = 0;	// If there are no children
			double size = 0;	// The volume of the box around the triangles, along their main axes
			Math::Vector3d center;	// Of a sphere around them, in the space of the body
			float reach = 0;
		};
		Common::Array<Node> nodes;

		// Returns the index of the node. The centers can be anywhere, the points are of the body.
		int add(const PhysicsShape &shape, const Common::Array<Math::Vector3d> &centers, const Common::Array<uint> &triangles, bool isWorld);
		void find(const Math::Vector3d &center, float reach, Common::Array<uint> &triangles, int node = 0) const;
	};
	// A shape of a body
	struct Primitive {
		PhysicsBody *body;
		PhysicsBody *part;	// Has the shape
		uint id;
		Math::Vector3d center;	// Of the smallest sphere around it, in the space of the body
		float reach;
		PhysicsBody::Bounds bounds;
		bool hasBounds = false;
		Math::Vector3d boundsCenter, boundsMiddle;	// The first one is in the space of the body
		Tree tree, worldTree;	// The second one is only there if the body is fixed

		int getRank() const;
		void setBounds(float tolerance);
		void updateBounds(float tolerance);
	};
	typedef Common::Array<Primitive *> PrimitiveList;
	struct Pair {
		Primitive *a, *b;
	};
	struct BodyPair {
		PhysicsBody *a, *b;

		bool operator==(const BodyPair &other) const { return (a == other.a && b == other.b) || (a == other.b && b == other.a); }
		bool has(const PhysicsBody *body) const { return a == body || b == body; }
	};
	typedef Common::Array<BodyPair> BodyPairs;
	struct Kept {
		Math::Vector3d points[2];	// In the spaces of the bodies
	};
	struct Cache {
		Pair pair;
		Common::Array<Kept> contacts;
	};
	// What is known about the closest points of two shapes
	struct Closest {
		Math::Vector3d points[2], normal, middle;	// The points are in the spaces of the bodies
		float gap;
		bool isOverlapped, isCorner;
		Common::Array<uint> corners;	// Of the second shape, the ones the point is between
	};

	void addPrimitives(PhysicsBody &body);
	static void addTrees(Primitive &primitive);
	void wake(PhysicsBody &body);
	void sleep(PhysicsBody &body);
	void sortLists(bool isAwoken, bool isAsleep);
	void updateBounds(PhysicsBody &body);

	void addPair(Common::Array<Pair> &pairs, Primitive *a, Primitive *b);
	void findPairs(const Common::Array<PhysicsBody *> *bodies);
	void testPairs(const Common::Array<Pair> &pairs, BodyPairs &overlapped, Common::Array<PhysicsContact> &contacts);

	// The search starts with the given corner of the first shape, and changes it to the last one
	Closest findClosest(const PhysicsBody &a, const PhysicsShape &shapeA, uint &first, const PhysicsBody &b, const PhysicsShape &shapeB) const;
	Common::Array<Kept> &getKept(const Pair &pair);
	// Returns false if they overlap
	bool collide(const Pair &pair, Common::Array<PhysicsContact> &contacts);
	bool collideMesh(const Pair &pair, Common::Array<PhysicsContact> &contacts);
	bool collideMeshes(const Pair &pair, Common::Array<PhysicsContact> &contacts);
	void findTriangles(const Primitive &a, int nodeA, const Primitive &b, int nodeB, Common::Array<uint> &triangles) const;
	// Triangles next to the one of the contact can hide it. A corner or an edge only counts if
	// all of them lead away from the other shape.
	bool isHidden(const Primitive &mesh, const Common::Array<uint> &triangles, uint triangle, const Closest &closest) const;
	bool areTooClose(const PhysicsContact &contact) const;
	bool isOverlapped(const BodyPair &pair, Common::Array<PhysicsContact> &contacts);
	void goBack(BodyPairs &overlapped, Common::Array<PhysicsContact> &contacts);
	void goBack(const BodyPair &pair);

	PhysicsSpace &_space;
	Common::Array<Common::SharedPtr<Primitive>> _primitives;
	PrimitiveList _active, _inactive, _fixed;
	PrimitiveList _searched;	// The active ones of this step, by their place
	Common::Array<PhysicsBody *> _fellAsleep;	// Since the last search
	uint _nextId = 0;
	Common::Array<Pair> _pairs;
	Common::Array<Cache> _caches;	// The last one was used last
	BodyPairs _asleep;		// Which touched when they fell asleep
	BodyPairs _ignored;		// There is no place where they do not overlap
	BodyPairs _overlapping;	// The ones of them which still do
};

} // End of namespace Director

#endif
