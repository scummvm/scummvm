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
		kConcave,	// The triangles themselves, for bodies which do not move or as a part of them
		kPlane		// Without an end, only Havok has it. For rays it is a large box.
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
	bool isFlat = false;		// All points are in a plane
	Common::Array<Math::Vector3d> vertices;
	Common::Array<Face> faces;
	Common::Array<Edge> edges;	// Not for kConcave
	uint directionCount = 0;
	Common::Array<bool> hasEdges;	// Of kConcave: whether a face has an edge something can hit
	Math::Vector3d planeNormal;	// Of kPlane, with its distance from the origin
	float planeDistance = 0;

	// What Havok looks for the closest points with. If some are equally far away, their order
	// decides which one is found.
	struct Support {
		Math::Vector3d point;
		Common::Array<uint> neighbors;
	};
	Common::Array<Support> supports;
	uint firstSupport = 0;		// The first corner of the first triangle
	Common::Array<uint> supportTriangles;	// Three supports for each one
	Math::Vector3d searchOrigin;	// The search starts from the direction between those of both shapes

	// Three points for each triangle
	PhysicsShape(Type type, const Common::Array<Math::Vector3d> &triangles);
	// A sphere around the origin which reaches as far as the points do from their mean
	void setSphere(const Common::Array<Math::Vector3d> &points, const Math::Vector3d &mean);
	// With the indexes of three points for each triangle
	void setSupports(const Common::Array<Math::Vector3d> &points, const Common::Array<uint> &triangles);
	void setSupports();	// From the faces
	// From the points of a model in meters, as Havok does it
	void setHavokSupports(const Common::Array<Math::Vector3d> &points);
	// The smallest one around the vertices
	void getSphere(Math::Vector3d &middle, float &reach) const;

	// For a mass of 1, around the center of mass. Returns false for a kConcave, see setHavokMass().
	bool getMassProperties(Math::Vector3d &centerOfMass, Math::Matrix3 &inertia) const;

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
	// If there are some, their shapes collide instead of the one of the body. They have the same space.
	Common::Array<Common::SharedPtr<PhysicsBody>> parts;
	bool isFixed = false;
	bool isPinned = false;
	bool isActive = true;
	bool isRemoved = false;		// Lingo may still have it
	uint collection = 0;		// Only for Havok

	Math::Vector3d position;	// Of the model, not of the center of mass
	Math::Quaternion rotation;
	Math::Vector3d linearVelocity, angularVelocity;
	Math::Vector3d force, torque;
	Math::Vector3d centerOfMass;	// In the space of the model
	// Havok: the shapes have their own space, this is its origin seen from the center of mass
	bool isHavok = false;
	bool isPlaced = false;				// A part whose shape has a place of its own in the body
	Math::Matrix3 shapeAxes;
	Math::Vector3d shapeOrigin;
	Math::Matrix3 inertia;			// The same, for a mass of 1
	float mass = 0;
	float friction = 0, restitution = 0;
	float linearDamping = 0, angularDamping = 0;	// Only used by kPhysicsImplicit
	float tolerance = 0;							// The same
	float restTime = 0;								// The same

	// The movement of the last step where the body was awake, only used by kPhysicsExplicit
	Math::Vector3d fromPosition, fromMassPoint, fromLinearVelocity, fromAngularVelocity;
	Math::Quaternion fromRotation;
	float duration = 0;
	float moved = 1;		// The part of it which is done
	bool isKnown = false, wasActive = true;	// By the ContactFinder
	bool isMoving = false;	// Was active when the step began

	void setShape(const Common::SharedPtr<PhysicsShape> &newShape);
	void setInertia(const Math::Matrix3 &newInertia);
	// The mass and what belongs to it from solid shapes in the space of the body, for Havok
	void setHavokMass(const Common::Array<Common::SharedPtr<PhysicsShape>> &shapes, const Common::Array<float> &masses);
	void shiftCenterOfMass(const Math::Vector3d &offset);	// Only for Havok
	void addPart(const Common::SharedPtr<PhysicsShape> &partShape);
	void addPart(const Common::SharedPtr<PhysicsShape> &partShape, const Math::Quaternion &partRotation, const Math::Vector3d &partPosition);
	// The body starts where the model is, its size is multiplied with the scale. Returns false if the
	// model has no meshes.
	bool setModel(const W3DWorld &world, const Common::SharedPtr<W3DNode> &node, PhysicsShape::Type type, bool isFlipped = false, double scale = 1);
	// Havok has its own sphere for the model, and searches the points of other shapes in its own order
	void setHavokShape(const W3DWorld &world, double scale);
	// Moves the model to the body
	void updateModel(const W3DWorld &world, double scale = 1) const;
	// One which is pinned can be moved by Lingo, if it becomes active
	bool canMove() const { return !isFixed && (!isPinned || isActive); }
	void keepStart();
	void moveTo(float part);
	void placeMassPoint(const Math::Vector3d &point);
	void place(const Math::Vector3d &newPosition, const Math::Quaternion &newRotation);	// Only for Havok
	void follow(const PhysicsBody &whole);	// For a part
	// One step with these velocities
	void turn(const Math::Vector3d &linear, const Math::Vector3d &angular, float time);
	// Without the rotation of the body
	Math::Vector3d applyLocalInertia(const Math::Vector3d &vector) const;
	Math::Vector3d applyLocalInverseInertia(const Math::Vector3d &vector) const;
	// The center of mass, the rotation and both momentums, and how fast they change
	enum { kStateSize = 13 };
	void getState(float *state) const;
	void getStateChange(float *change) const;
	void setState(const float *state);
	// The other ones are for the shapes
	Math::Vector3d toWorld(const Math::Vector3d &point) const { return turnToWorld(point) + getFrame().origin; }
	Math::Vector3d toLocal(const Math::Vector3d &point) const { return turnToLocal(point) + getFrame().inverseOrigin; }
	Math::Vector3d turnToWorld(const Math::Vector3d &vector) const;
	Math::Vector3d turnToLocal(const Math::Vector3d &vector) const;
	Math::Vector3d massToWorld(const Math::Vector3d &arm) const { return turnToWorld(arm) + getMassPoint(); }
	Math::Vector3d getMassPoint() const { return getFrame().massPoint; }
	Math::Vector3d getAngularMomentum() const;
	void setAngularMomentum(const Math::Vector3d &momentum);
	Math::Vector3d applyInertia(const Math::Vector3d &vector, bool isInverse) const;
	const Math::Matrix3 &getInverseInertia() const { return getFrame().inverseInertia; }	// In the world
	void applyForce(const Math::Vector3d &push, const Math::Vector3d &point);	// In the world
	void applyImpulse(const Math::Vector3d &impulse);
	void applyImpulse(const Math::Vector3d &impulse, const Math::Vector3d &point);	// In the world
	// Havok does not round the last number in between for some of them
	void applyUnroundedImpulse(const Math::Vector3d &impulse, const Math::Vector3d &point);
	Math::Vector3d getVelocity(const Math::Vector3d &point) const;	// Of a point in the world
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
	// What belongs to the position and rotation. Havok's search for contacts depends on the rounding
	// of these numbers if two sides are parallel.
	struct Frame {
		Math::Vector3d position;
		Math::Quaternion rotation;
		float mass;
		Math::Vector3d massPoint, origin, inverseOrigin;
		Math::Matrix3 axes, localInertia, localInverseInertia, inverseInertia;
	};
	mutable Frame _frame;
	mutable bool _hasFrame = false;
	mutable bool _hasInertia = false;	// The local one of the frame
	const Frame &getFrame() const;
	void updateFrame(const Math::Vector3d *massPoint) const;
	void turn(const Math::Vector3d &point, const Math::Quaternion &from, const Math::Vector3d &angular, float time);

	Math::Vector3d _worldPosition;
	Math::Quaternion _worldRotation;
	bool _hasWorld = false;
};

typedef Common::SharedPtr<PhysicsBody> PhysicsBodyPtr;

// Where two bodies touch, or are about to
struct PhysicsContact {
	PhysicsBody *bodies[2];
	const PhysicsShape *shapes[2];	// The ones which touch, of the bodies or their parts
	int triangle = -1;		// Of the shape which is a kConcave
	Math::Vector3d point;
	Math::Vector3d normal;	// Towards the first body
	float gap;				// Negative if they overlap
	float speed;			// With which they came together, for kPhysicsExplicit the one afterwards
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

class ContactFinder;

// The two physics Xtras do not calculate a movement in the same way
enum PhysicsMethod {
	kPhysicsExplicit,	// Havok: the bodies keep a distance of the tolerance
	kPhysicsImplicit	// Physics: they overlap by the tolerances of both
};

class PhysicsSpace {
public:
	PhysicsSpace(PhysicsMethod method);
	virtual ~PhysicsSpace();

	Common::Array<PhysicsBodyPtr> _bodies;
	Math::Vector3d _gravity;
	float _tolerance = 0;	// Only used by kPhysicsExplicit
	// The same: which collections of bodies are moved in the more exact way
	Common::Array<bool> _areRungeKutta;
	Common::Array<PhysicsContact> _contacts;	// Of the last step

	void step(float time);
	void removeContacts(const PhysicsBody &body);	// If it is removed
	void updateActivity();	// If bodies fell asleep, only used by kPhysicsExplicit
	PhysicsBody::Bounds getBounds(const PhysicsBody &body) const;	// The same
	// Whether the body would touch another one there
	bool isBlocked(const PhysicsBody &body, const Math::Vector3d &position, const Math::Quaternion &rotation);
	// All hits in no special order, or only the closest one
	Common::Array<PhysicsHit> castRay(const Math::Vector3d &origin, Math::Vector3d direction, bool isClosest);

protected:
	virtual bool canCollide(const PhysicsBody &a, const PhysicsBody &b) { return true; }
	// Changes the velocities and the forces of the next step when the bodies are where they
	// want to go, only used by kPhysicsExplicit
	virtual void applyActions(uint collection, float time) {}
	// Adds to the forces of the next step, this and the next one are only used by kPhysicsImplicit
	virtual void applyForces(float step) {}
	virtual bool isResting(PhysicsBody &body, float time) { return false; }

private:
	bool isInFront(const PhysicsBody &body, uint face, const Math::Vector3d &point) const;
	// The first body is the sphere
	void collideSphere(PhysicsBody &a, PhysicsBody &b, float margin, Common::Array<PhysicsContact> &contacts) const;
	void collide(PhysicsBody &a, PhysicsBody &b, float margin, Common::Array<PhysicsContact> &contacts) const;
	void collideShapes(PhysicsBody &a, PhysicsBody &b, float margin, Common::Array<PhysicsContact> &contacts) const;
	void solve(float time);
	void separate();

	// Of kPhysicsExplicit
	void stepExplicit(float time);
	void moveBodies(uint collection, float time);
	void moveBodiesExactly(uint collection, float time);
	void addForces(uint collection, float time);
	void bounce();

	const PhysicsMethod _method;
	Common::ScopedPtr<ContactFinder> _finder;	// Only of kPhysicsExplicit
	friend class ContactFinder;
};

} // End of namespace Director

#endif
