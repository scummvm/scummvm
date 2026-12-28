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

#ifndef DIRECTOR_W3D_W3DPHYSICS_H
#define DIRECTOR_W3D_W3DPHYSICS_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"

#include "math/matrix3.h"

#include "director/w3d/w3d.h"

namespace Director {

// The form of a rigid body, in its own space
struct PhysicsShape {
	enum Type {
		kBox,
		kSphere,
		kConvex,
		kConcave	// The triangles themselves, only for bodies which do not move
	};
	struct Face {
		Math::Vector3d normal;		// To the outside
		Common::Array<uint> vertices;	// Around the face
	};
	struct Edge {
		uint vertices[2];
		uint direction;		// Parallel edges have the same one
	};

	Type type = kBox;
	Math::Vector3d center;		// Of a box or sphere
	Math::Vector3d size;		// Of a box
	float radius = 0;			// Of a sphere
	Common::Array<Math::Vector3d> vertices;
	Common::Array<Face> faces;
	Common::Array<Edge> edges;	// Not for kConcave
	uint directionCount = 0;
	Common::Array<bool> hasEdges;	// Of kConcave: whether a face has an edge something can hit

	// Three points for each triangle
	PhysicsShape(Type type, const Common::Array<Math::Vector3d> &triangles);

	// For a mass of 1, around the center of mass
	void getMassProperties(Math::Vector3d &centerOfMass, Math::Matrix3 &inertia) const;

private:
	void setBox(const Math::Vector3d &low, const Math::Vector3d &high);
	bool setHull(const Common::Array<Math::Vector3d> &points);
	void setMesh(const Common::Array<Math::Vector3d> &triangles);
	void addEdges();
};

struct PhysicsBody {
	Common::String name;
	Common::SharedPtr<W3DNode> model;
	Common::SharedPtr<PhysicsShape> shape;
	bool isFixed = false;
	bool isPinned = false;
	bool isActive = true;
	bool isRemoved = false;		// Lingo may still have it

	Math::Vector3d position;	// Of the model, not of the center of mass
	Math::Quaternion rotation;
	Math::Vector3d linearVelocity, angularVelocity;
	Math::Vector3d force, torque;
	Math::Vector3d centerOfMass;	// In the space of the body
	Math::Matrix3 inertia;			// The same, for a mass of 1
	float mass = 0;
	float friction = 0, restitution = 0;
	float linearDamping = 0, angularDamping = 0;	// Only used by kPhysicsImplicit
	float tolerance = 0;							// The same
	float restTime = 0;
	Math::Vector3d restPosition;

	void setShape(const Common::SharedPtr<PhysicsShape> &newShape);
	// The body starts where the model is. Returns false if the model has no meshes.
	bool setModel(const W3DWorld &world, const Common::SharedPtr<W3DNode> &node, PhysicsShape::Type type, bool isFlipped = false);
	// Moves the model to the body
	void updateModel(const W3DWorld &world) const;
	// One which is pinned can be moved by Lingo, if it becomes active
	bool canMove() const { return !isFixed && (!isPinned || isActive); }
	Math::Vector3d toWorld(Math::Vector3d point) const;
	Math::Vector3d getMassPoint() const { return toWorld(centerOfMass); }
	Math::Vector3d getAngularMomentum() const;
	void setAngularMomentum(const Math::Vector3d &momentum);
	Math::Vector3d applyInertia(Math::Vector3d vector, bool isInverse) const;
	void applyImpulse(const Math::Vector3d &impulse);
	void applyImpulse(const Math::Vector3d &impulse, const Math::Vector3d &point);	// In the world
	void activate();
	void applyAngularImpulse(const Math::Vector3d &impulse) { angularVelocity += applyInertia(impulse, true); }
	void stop();

	// What the collisions need, in the world
	struct Bounds {
		Math::Vector3d low, high;
	};
	Common::Array<Math::Vector3d> vertices, normals, directions;
	Common::Array<Bounds> faceBounds;	// Only of kConcave
	Bounds bounds;
	Math::Vector3d center;				// Of a sphere, or of the bounds
	void updateWorld();

private:
	Math::Matrix3 _inverseInertia;
	Math::Vector3d _worldPosition;
	Math::Quaternion _worldRotation;
	bool _hasWorld = false;
};

typedef Common::SharedPtr<PhysicsBody> PhysicsBodyPtr;

// Where two bodies touch, or are about to
struct PhysicsContact {
	PhysicsBody *bodies[2];
	Math::Vector3d point;
	Math::Vector3d normal;	// Towards the first body
	float gap;				// Negative if they overlap
	float speed;			// With which they came together
	float impulse = 0;
	Math::Vector3d frictionImpulse;
	float friction = 0;
	float target = 0;		// The speed along the normal which it leads to
};

struct PhysicsHit {
	PhysicsBodyPtr body;
	Math::Vector3d point, normal;
	float distance;
};

// The two physics Xtras do not calculate a movement in the same way
enum PhysicsMethod {
	kPhysicsExplicit,	// Havok: the bodies keep a distance of the tolerance
	kPhysicsImplicit	// Physics: they overlap by the tolerances of both
};

class PhysicsSpace {
public:
	PhysicsSpace(PhysicsMethod method) : _method(method) {}
	virtual ~PhysicsSpace() {}

	Common::Array<PhysicsBodyPtr> _bodies;
	Math::Vector3d _gravity;
	float _tolerance = 0;	// Only used by kPhysicsExplicit
	Common::Array<PhysicsContact> _contacts;	// Of the last step

	void step(float time);
	// Whether the body would touch another one there
	bool isBlocked(const PhysicsBody &body, const Math::Vector3d &position, const Math::Quaternion &rotation);
	// All hits in no special order, or only the closest one
	Common::Array<PhysicsHit> castRay(const Math::Vector3d &origin, Math::Vector3d direction, bool isClosest);

protected:
	virtual bool canCollide(const PhysicsBody &a, const PhysicsBody &b) { return true; }
	// Changes the velocities
	virtual void applyDashpots(float time) {}
	// Adds to the forces of the next step
	virtual void applyForces() {}
	virtual bool isResting(PhysicsBody &body, float time) { return false; }

private:
	bool isInFront(const PhysicsBody &body, uint face, const Math::Vector3d &point) const;
	// The first body is the sphere
	void collideSphere(PhysicsBody &a, PhysicsBody &b, float margin, Common::Array<PhysicsContact> &contacts) const;
	void collide(PhysicsBody &a, PhysicsBody &b, float margin, Common::Array<PhysicsContact> &contacts) const;
	void solve(float time);
	void separate();

	const PhysicsMethod _method;
};

} // End of namespace Director

#endif
