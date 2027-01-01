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
/*************************************
 *
 * The Xtra Physics, D11+: rigid bodies for the models of a shockwave3d member.
 *
 * Differences to Director:
 * - The vertices of #convexShape and #concaveShape have another order in the
 *   properties of a body, and each one is there only once.
 * - The bodies which rayCastAll() finds have another order.
 *
 * Not implemented:
 * - Springs and joints: ConstraintDesc(), createSpring(), createLinearJoint(),
 *   createAngularJoint(), createD6Joint(), their properties, and the methods to
 *   find and delete them.
 * - Terrains: createTerrainDesc(), createTerrain(), deleteTerrain().
 * - Cloth: createClothResource(), createCloth(), deleteCloth().
 * - Controllers: createController(), deleteController(),
 *   register/removeControllerHitCallback(), register/removeControllerRigidBodyHitCallback().
 * - Proxies: createProxyTemplate(), addProxyTemplate(),
 *   loadProxyTemplate(), createRigidBodyFromProxy().
 * - The axisAffinity and the collisionGroup of a body are only kept.
 *
 *************************************/

#include "common/system.h"

#include "director/director.h"
#include "director/lingo/xtras-cast/physicsvalues.h"
#include "director/lingo/xtras-cast/physicsxtra.h"
#include "director/lingo/xtras-cast/shockwave3dobject.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"
#include "director/w3d/w3dphysics.h"

namespace Director {

using namespace PhysicsValues;

typedef Math::Vector3d Vec;

// How long a body has to be slow until it sleeps, and the slowest turn which wakes it
static const float kSleepTime = 0.4f;
static const float kSleepAngularVelocity = 0.15f;

// The values which a body has from the world, until it gets its own
enum DynamicsValue {
	kValueFriction,
	kValueRestitution,
	kValueLinearDamping,
	kValueAngularDamping,
	kValueContactTolerance,
	kValueSleepThreshold,
	kValueSleepMode,	// 1 for #linearVelocity, otherwise #energy
	kValueCount
};

static const char *const valueNames[] = {
	"friction", "restitution", "linearDamping", "angularDamping", "contactTolerance", "sleepThreshold", "sleepMode", nullptr
};

namespace {

struct DynamicsBody : public PhysicsBody {
	float values[kValueCount];
	bool isOwnValue[kValueCount] = {};
	float sleepVelocity = 0.15f, sleepEnergy = 0;	// The threshold which was set last for each mode
	Vec impulse, angularImpulse, waitingForce, waitingTorque;	// Until the next simulate()
	bool isPushed = false, isMoved = false;	// Since the last simulate(), these wake it up
	bool isStopping = false;		// It sleeps then
	Datum userData, collisionGroup = Datum(0), axisAffinity = Datum(1);

	void setValue(int value, float number);
	void applyPending();
};

typedef Common::SharedPtr<DynamicsBody> DynamicsBodyPtr;

struct DynamicsReport {
	DynamicsBodyPtr bodies[2];
	Common::Array<Vec> points;
	Vec normal;
};

} // End of anonymous namespace

struct DynamicsWorld : public PhysicsSpace {
	DynamicsWorld() : PhysicsSpace(kPhysicsImplicit) {}

	Common::SharedPtr<W3DWorld> models;
	Vec scalingFactor;
	float values[kValueCount] = { 0, 0, 0, 0, 0.01f, 0, 0 };
	bool isPaused = false;
	double time = 0;
	Common::String callback;
	Datum callbackScript;

	// Pairs of bodies
	struct Pair {
		const PhysicsBody *bodies[2];
		Pair(const PhysicsBody *a, const PhysicsBody *b) : bodies{ a, b } {}
		bool operator==(const Pair &other) const {
			return (bodies[0] == other.bodies[0] && bodies[1] == other.bodies[1]) || (bodies[0] == other.bodies[1] && bodies[1] == other.bodies[0]);
		}
	};
	typedef Common::Array<Pair> PairList;
	PairList disabledPairs;	// They do not collide
	PairList reportedPairs;	// The handler is called for them

	DynamicsBodyPtr findBody(const Common::String &name) const;
	void removeBody(const DynamicsBodyPtr &body);
	void clear();
	void setPairs(PairList &list, const DynamicsBody *a, const DynamicsBody *b, bool isAdded) const;	// nullptr for all
	Common::Array<DynamicsReport> simulate(float duration, int count);

protected:
	bool canCollide(const PhysicsBody &a, const PhysicsBody &b) override;
	bool isResting(PhysicsBody &body, float step) override;
};

typedef Common::SharedPtr<DynamicsWorld> DynamicsWorldPtr;

static bool hasPair(const DynamicsWorld::PairList &list, const PhysicsBody &a, const PhysicsBody &b) {
	return Common::find(list.begin(), list.end(), DynamicsWorld::Pair(&a, &b)) != list.end();
}

void DynamicsBody::setValue(int value, float number) {
	values[value] = number;

	switch (value) {
	case kValueFriction:
		friction = number;
		break;
	case kValueRestitution:
		restitution = number;
		break;
	case kValueLinearDamping:
		linearDamping = number;
		break;
	case kValueAngularDamping:
		angularDamping = number;
		break;
	case kValueContactTolerance:
		tolerance = number;
		break;
	case kValueSleepThreshold:
		(values[kValueSleepMode] ? sleepVelocity : sleepEnergy) = number;
		break;
	default:
		break;
	}
}

void DynamicsBody::applyPending() {
	if (isStopping) {	// The forces wait until it is active again
		stop();
		isActive = isStopping = isPushed = isMoved = false;
		impulse = angularImpulse = Vec();
		return;
	}

	const bool isSleeping = !isActive && !isPushed;
	if (isMoved && !isPinned)
		activate();
	isPushed = isMoved = false;
	if (isSleeping)
		return;
	if (impulse == Vec() && angularImpulse == Vec() && waitingForce == Vec() && waitingTorque == Vec())
		return;

	if (!isPinned && !isFixed) {
		activate();
		force = waitingForce;
		torque = waitingTorque;
		applyImpulse(impulse);
		applyAngularImpulse(angularImpulse);
	}

	impulse = angularImpulse = waitingForce = waitingTorque = Vec();
}

DynamicsBodyPtr DynamicsWorld::findBody(const Common::String &name) const {
	for (auto &it : _bodies)
		if (it->name.equalsIgnoreCase(name))
			return it.staticCast<DynamicsBody>();
	return DynamicsBodyPtr();
}

void DynamicsWorld::removeBody(const DynamicsBodyPtr &body) {
	body->isRemoved = true;
	body->userData = Datum();
	for (int i = _bodies.size() - 1; i >= 0; i--)
		if (_bodies[i].get() == body.get())
			_bodies.remove_at(i);

	setPairs(disabledPairs, body.get(), nullptr, false);
	setPairs(reportedPairs, body.get(), nullptr, false);
	_contacts.clear();	// They may be of this body
}

void DynamicsWorld::clear() {
	while (!_bodies.empty())
		removeBody(_bodies.back().staticCast<DynamicsBody>());
	callback.clear();
	callbackScript = Datum();
}

void DynamicsWorld::setPairs(PairList &list, const DynamicsBody *a, const DynamicsBody *b, bool isAdded) const {
	for (int i = list.size() - 1; i >= 0; i--) {
		const Pair &it = list[i];
		if ((!a || it.bodies[0] == a || it.bodies[1] == a) && (!b || it.bodies[0] == b || it.bodies[1] == b))
			list.remove_at(i);
	}

	if (!isAdded)
		return;

	for (uint i = 0; i < _bodies.size(); i++) {
		for (uint j = i + 1; j < _bodies.size(); j++) {
			const PhysicsBody *first = _bodies[i].get(), *second = _bodies[j].get();
			if ((!a || first == a || second == a) && (!b || first == b || second == b))
				list.push_back(Pair(first, second));
		}
	}
}

bool DynamicsWorld::canCollide(const PhysicsBody &a, const PhysicsBody &b) {
	return !hasPair(disabledPairs, a, b);
}

bool DynamicsWorld::isResting(PhysicsBody &body, float step) {
	const DynamicsBody &it = static_cast<DynamicsBody &>(body);
	bool isSlow;
	if (it.values[kValueSleepMode])
		isSlow = body.linearVelocity.length() < it.sleepVelocity && body.angularVelocity.length() < kSleepAngularVelocity;
	else
		isSlow = (Vec::dotProduct(body.linearVelocity, body.linearVelocity) * body.mass + Vec::dotProduct(body.angularVelocity, body.getAngularMomentum())) * 0.5f <= it.sleepEnergy;

	body.restTime = isSlow ? body.restTime + step : 0;
	return body.restTime > kSleepTime + step * 0.5f;
}

// Lingo

static const char *const bodyProps[] = {
	"name", "model", "position", "orientation", "mass", "linearVelocity", "angularVelocity", "linearMomentum", "angularMomentum",
	"centerOfMass", "isPinned", "isSleeping", "properties", "shape", "type", "userData", "collisionGroup", "axisAffinity", nullptr
};
enum {
	kBodyName, kBodyModel, kBodyPosition, kBodyOrientation, kBodyMass, kBodyLinearVelocity, kBodyAngularVelocity, kBodyLinearMomentum, kBodyAngularMomentum,
	kBodyCenterOfMass, kBodyIsPinned, kBodyIsSleeping, kBodyProperties, kBodyShape, kBodyType, kBodyUserData, kBodyCollisionGroup, kBodyAxisAffinity
};

namespace {

// rigidBody("name"). Every access makes a new object, they are equal if they stand for the same body.
class DynamicsBodyObject : public ValueObject<DynamicsBodyObject> {
public:
	DynamicsBodyObject(const DynamicsWorldPtr &world, const DynamicsBodyPtr &body) : ValueObject("PhysicsRigidBody"), _world(world), _body(body) {}

	Common::String asString() override { return _body->isRemoved ? Common::String("<Void>") : Common::String::format("rigidBody(\"%s\")", _body->name.c_str()); }
	bool hasProp(const Common::String &propName) override { return !_body->isRemoved && (findName(bodyProps, propName) >= 0 || findName(valueNames, propName) >= 0); }
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	Symbol getMethod(const Common::String &methodName) override;
	bool equals(const AbstractObject *obj) const override {
		const DynamicsBodyObject *other = dynamic_cast<const DynamicsBodyObject *>(obj);
		return other && other->_body.get() == _body.get();
	}

	DynamicsWorldPtr _world;
	DynamicsBodyPtr _body;
};

// What the handler of registerCollisionCallback() gets a list of
class DynamicsReportObject : public ValueObject<DynamicsReportObject> {
public:
	DynamicsReportObject(const DynamicsWorldPtr &world, const DynamicsReport &report) : ValueObject("PhysicsCollisionReport"), _world(world), _report(report) {}

	Common::String asString() override { return "(Contact Report)"; }
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;

private:
	DynamicsWorldPtr _world;
	DynamicsReport _report;
};

} // End of anonymous namespace

static Datum makeBody(const DynamicsWorldPtr &world, const PhysicsBodyPtr &body) {
	return Datum(new DynamicsBodyObject(world, body.staticCast<DynamicsBody>()));
}

static Datum makeSleepMode(float value) {
	return makeSymbol(value ? "linearVelocity" : "energy");
}

// Returns false if it is not a value for it
static bool getValue(int value, const Datum &datum, float &number) {
	if (value != kValueSleepMode) {
		number = datum.asFloat();
		return isNumber(datum);
	}
	const Common::String mode = datum.asString();
	number = mode.equalsIgnoreCase("linearVelocity") ? 1 : 0;
	return datum.type == SYMBOL && (number || mode.equalsIgnoreCase("energy"));
}

static void addProp(Datum &list, const char *name, const Datum &value) {
	list.u.parr->arr.push_back(PCell(makeSymbol(name), value));
}

static Datum makePropList() {
	Datum d;
	d.type = PARRAY;
	d.u.parr = new PArray;
	return d;
}

static Datum makeShapeProps(const PhysicsShape &shape) {
	Datum list = makePropList();
	switch (shape.type) {
	case PhysicsShape::kBox:
		addProp(list, "length", Datum(shape.size.z()));
		addProp(list, "width", Datum(shape.size.x()));
		addProp(list, "height", Datum(shape.size.y()));
		addProp(list, "center", makeVector(shape.center));
		break;

	case PhysicsShape::kSphere:
		addProp(list, "radius", Datum(shape.radius));
		addProp(list, "center", makeVector(shape.center));
		break;

	default: {
		Datum vertices = makeList(), faces = makeList();
		for (auto &it : shape.vertices)
			vertices.u.farr->arr.push_back(makeVector(it));

		for (auto &it : shape.faces) {
			for (uint i = 1; i + 1 < it.vertices.size(); i++) {
				Datum corners = makeList(), face = makePropList();
				corners.u.farr->arr.push_back(Datum((int)it.vertices[0] + 1));
				corners.u.farr->arr.push_back(Datum((int)it.vertices[i] + 1));
				corners.u.farr->arr.push_back(Datum((int)it.vertices[i + 1] + 1));
				addProp(face, "vertices", corners);
				faces.u.farr->arr.push_back(face);
			}
		}

		addProp(list, "numVertices", Datum((int)vertices.u.farr->arr.size()));
		addProp(list, "numFaces", Datum((int)faces.u.farr->arr.size()));
		addProp(list, "vertexList", vertices);
		addProp(list, "face", faces);
		break;
	}
	}

	return list;
}

Datum DynamicsBodyObject::getProp(const Common::String &propName) {
	static const char *const shapes[] = { "box", "sphere", "convex", "concave" };

	const DynamicsBody &body = *_body;
	switch (findName(bodyProps, propName)) {
	case kBodyName:
		return Datum(body.name);
	case kBodyModel:
		return Datum(new Shockwave3DObject(_world->models, Shockwave3DObject::kModel, body.model));
	case kBodyPosition:
		return makeVector(body.position);
	case kBodyOrientation:
		return makeRotation(body.rotation);
	case kBodyMass:
		return Datum(body.mass);
	case kBodyLinearVelocity:
		return makeVector(body.linearVelocity);
	case kBodyAngularVelocity:
		return makeVector(body.angularVelocity);
	case kBodyLinearMomentum:
		return makeVector(body.linearVelocity * body.mass);
	case kBodyAngularMomentum:
		return makeVector(body.getAngularMomentum());
	case kBodyCenterOfMass:
		return makeVector(body.centerOfMass);
	case kBodyIsPinned:
		return Datum(body.isPinned);
	case kBodyIsSleeping:
		return Datum(body.isFixed || !body.isActive);
	case kBodyProperties:
		return makeShapeProps(*body.shape);
	case kBodyShape:
		return makeSymbol(shapes[body.shape->type]);
	case kBodyType:
		return makeSymbol(body.isFixed ? "static" : "dynamic");
	case kBodyUserData:
		return body.userData;
	case kBodyCollisionGroup:
		return body.collisionGroup;
	case kBodyAxisAffinity:
		return body.axisAffinity;
	default: {
		const int value = findName(valueNames, propName);
		return value == kValueSleepMode ? makeSleepMode(body.values[value]) : Datum(body.values[value]);
	}
	}
}

void DynamicsBodyObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	DynamicsBody &body = *_body;
	Vec vector;
	const int prop = findName(bodyProps, propName);
	switch (prop) {
	case kBodyPosition:
	case kBodyOrientation:
		if (prop == kBodyPosition ? !getVector(value, body.position) : !getRotation(value, body.rotation))
			break;

		body.isMoved = true;
		body.updateModel(*_world->models);
		break;

	case kBodyMass:
		if (isNumber(value)) {
			// What is waiting acts on the mass of before
			const float factor = body.mass ? value.asFloat() / body.mass : 1;
			body.impulse *= factor;
			body.angularImpulse *= factor;
			body.waitingForce *= factor;
			body.waitingTorque *= factor;
			body.mass = value.asFloat();
		}
		break;

	case kBodyLinearVelocity:
	case kBodyLinearMomentum:
		if (!getVector(value, vector) || body.isFixed || body.isPinned || (prop == kBodyLinearMomentum && body.mass == 0))
			break;

		body.linearVelocity = prop == kBodyLinearVelocity ? vector : vector * (1 / body.mass);
		body.impulse = Vec();	// Not the forces
		if (body.linearVelocity.length() > body.sleepVelocity)
			body.activate();
		break;

	case kBodyAngularVelocity:
	case kBodyAngularMomentum:
		if (!getVector(value, vector) || body.isFixed || body.isPinned)
			break;

		if (prop == kBodyAngularVelocity)
			body.angularVelocity = vector;
		else
			body.setAngularMomentum(vector);

		body.angularImpulse = Vec();
		if (body.angularVelocity.length() > kSleepAngularVelocity)
			body.activate();
		break;

	case kBodyCenterOfMass:
		getVector(value, body.centerOfMass);
		body.isMoved = true;
		break;

	case kBodyIsPinned:
	case kBodyIsSleeping: {
		if (body.isFixed)
			break;

		const bool isStopped = value.asInt() != 0;
		if (prop == kBodyIsPinned) {
			body.isPinned = isStopped;
		} else {
			body.isStopping = isStopped;
			if (isStopped || body.isPinned)
				break;
		}

		if (isStopped) {
			body.stop();
			body.isActive = false;
		} else {
			body.activate();
		}
		break;
	}

	case kBodyUserData:
		body.userData = value;
		break;

	case kBodyCollisionGroup:
		body.collisionGroup = value;
		break;

	case kBodyAxisAffinity:
		body.axisAffinity = value;
		break;

	case -1: {
		const int index = findName(valueNames, propName);
		float number;
		if (index >= 0 && getValue(index, value, number)) {
			body.setValue(index, number);
			body.isOwnValue[index] = true;
		}
		break;
	}

	default:
		g_lingo->lingoError("Cannot set this property");
		break;
	}
}

// Forces and impulses have an effect with the next simulate(). The vector is
// one of the world, the point one of the body.
template<bool isImpulse, bool isAngular>
static void m_push(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	DynamicsBody &body = *static_cast<DynamicsBodyObject *>(g_lingo->_state->me.u.obj)->_body;
	Vec vector, point;
	if (checkVector(args.empty() ? Datum() : args[0], vector) && !body.isFixed) {
		body.isPushed = true;

		if (isAngular)
			(isImpulse ? body.angularImpulse : body.waitingTorque) += vector;
		else
			(isImpulse ? body.impulse : body.waitingForce) += vector;
		if (!isAngular && args.size() > 1 && checkVector(args[1], point))
			(isImpulse ? body.angularImpulse : body.waitingTorque) += Vec::crossProduct(body.toWorld(point) - body.getMassPoint(), vector);
	}

	g_lingo->pushVoid();
}

// Only moves it if there is nothing else, and returns whether it did
static void m_attemptMoveTo(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	DynamicsBodyObject *me = static_cast<DynamicsBodyObject *>(g_lingo->_state->me.u.obj);
	DynamicsBody &body = *me->_body;
	Vec position;
	bool isMoved = false;

	if (args.empty() || (args.size() > 1 && !isNumber(args[1]))) {
		g_lingo->push(Datum(0));
		return;
	}

	if (checkVector(args[0], position) && !body.isRemoved) {
		isMoved = !me->_world->isBlocked(body, position, body.rotation);

		if (isMoved) {
			body.position = position;
			body.updateModel(*me->_world->models);
			body.isMoved = true;
		}
	}

	g_lingo->push(Datum(isMoved));
}

static const MethodProto bodyMethods[] = {
	{ "applyAngularImpulse",	m_push<true, true>,		-1, 0, 1100 },
	{ "applyForce",				m_push<false, false>,	-1, 0, 1100 },
	{ "applyLinearImpulse",		m_push<true, false>,	-1, 0, 1100 },
	{ "applyTorque",			m_push<false, true>,	-1, 0, 1100 },
	{ "attemptMoveTo",			m_attemptMoveTo,		-1, 0, 1100 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol DynamicsBodyObject::getMethod(const Common::String &methodName) {
	return findMethod(bodyMethods, methodName, this);
}

static const char *const reportProps[] = { "objectA", "objectB", "contactPoints", "contactNormals", nullptr };

bool DynamicsReportObject::hasProp(const Common::String &propName) {
	return findName(reportProps, propName) >= 0;
}

Datum DynamicsReportObject::getProp(const Common::String &propName) {
	const int prop = findName(reportProps, propName);
	if (prop < 2)
		return makeBody(_world, _report.bodies[prop]);

	Datum list = makeList();
	if (prop == 3) {
		list.u.farr->arr.push_back(makeVector(_report.normal));
	} else {
		Datum points = makeList();
		for (auto &it : _report.points)
			points.u.farr->arr.push_back(makeVector(it));
		list.u.farr->arr.push_back(points);
	}

	return list;
}

// The pairs of bodies which are in the list, or the ones which are not
static Datum makePairs(const DynamicsWorldPtr &world, const DynamicsWorld::PairList &list, bool isInList) {
	Datum result = makeList();
	const Common::Array<PhysicsBodyPtr> &bodies = world->_bodies;
	for (uint i = 0; i < bodies.size(); i++) {
		for (uint j = i + 1; j < bodies.size(); j++) {
			if (hasPair(list, *bodies[i], *bodies[j]) != isInList)
				continue;

			Datum pair = makeList();
			pair.u.farr->arr.push_back(makeBody(world, bodies[i]));
			pair.u.farr->arr.push_back(makeBody(world, bodies[j]));
			result.u.farr->arr.push_back(pair);
		}
	}

	return result;
}

// The cast member

namespace PhysicsXtra {

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new PhysicsXtraCastMember(cast, castId, *xtra);
}

} // End of namespace PhysicsXtra

PhysicsXtraCastMember::PhysicsXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source) : XtraCastMember(cast, castId, source) {
}

static const char *const worldProps[] = {
	"isInitialized", "gravity", "scalingFactor", "timeStep", "timeStepMode", "subSteps", nullptr
};
enum {
	kWorldIsInitialized, kWorldGravity, kWorldScalingFactor, kWorldTimeStep, kWorldTimeStepMode, kWorldSubSteps
};

bool PhysicsXtraCastMember::hasProp(const Common::String &propName) {
	return findName(worldProps, propName) >= 0 || findName(valueNames, propName) >= 0 || XtraCastMember::hasProp(propName);
}

Datum PhysicsXtraCastMember::getProp(const Common::String &propName) {
	switch (findName(worldProps, propName)) {
	case kWorldIsInitialized:
		return Datum(_world ? 1 : 0);

	case kWorldGravity:
		return makeVector(_world ? _world->_gravity : Vec());

	case kWorldScalingFactor:
		return makeVector(_world ? _world->scalingFactor : Vec());

	case kWorldTimeStep:
		return Datum(_timeStep);

	case kWorldTimeStepMode:
		return makeSymbol(_isAutomatic ? "automatic" : "equal");

	case kWorldSubSteps:
		return Datum(_subSteps);

	default: {
		const int index = findName(valueNames, propName);
		if (index < 0)
			return XtraCastMember::getProp(propName);

		const float value = _world ? _world->values[index] : (index == kValueContactTolerance ? 0.01f : 0);
		return index == kValueSleepMode ? makeSleepMode(value) : Datum(value);
	}
	}
}

// Returns false if it is none
static bool getTimeStepMode(const Datum &value, bool &isAutomatic) {
	isAutomatic = value.asString().equalsIgnoreCase("automatic");
	return value.type == SYMBOL && (isAutomatic || value.asString().equalsIgnoreCase("equal"));
}

void PhysicsXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	bool isAutomatic;
	switch (findName(worldProps, propName)) {
	case kWorldGravity:
		if (_world)
			getVector(value, _world->_gravity);
		break;

	case kWorldTimeStep:
		if (isNumber(value))
			_timeStep = value.asFloat();
		break;

	case kWorldTimeStepMode:
		if (getTimeStepMode(value, isAutomatic))
			_isAutomatic = isAutomatic;
		break;

	case kWorldSubSteps:
		if (isNumber(value))
			_subSteps = value.asInt();
		break;

	case -1: {
		const int index = findName(valueNames, propName);
		float number;
		if (index < 0) {
			XtraCastMember::setProp(propName, value, force);
		} else if (_world && getValue(index, value, number)) {
			_world->values[index] = number;
			for (auto &it : _world->_bodies)
				if (!it.staticCast<DynamicsBody>()->isOwnValue[index])
					it.staticCast<DynamicsBody>()->setValue(index, number);
		}
		break;
	}

	default:
		g_lingo->lingoError("Cannot set this property");
		break;
	}
}

void PhysicsXtraCastMember::init(const Common::SharedPtr<W3DWorld> &models, const Vec &scalingFactor, bool isAutomatic, float timeStep, int subSteps) {
	destroy();
	_world = DynamicsWorldPtr(new DynamicsWorld());
	_world->models = models;
	_world->scalingFactor = scalingFactor;
	_isAutomatic = isAutomatic;
	_timeStep = timeStep;
	_subSteps = subSteps;

	_lastTime = g_system->getMillis();
	if (!(scalingFactor == Vec(1, 1, 1)))
		warning("STUB: PhysicsXtraCastMember::init(): The scalingFactor has no effect");
}

void PhysicsXtraCastMember::destroy() {
	if (_world)
		_world->clear();
	_world.reset();
}

static PhysicsXtraCastMember *getMember() {
	return static_cast<PhysicsXtraCastMember *>(g_lingo->_state->me.u.obj);
}

static void reportError(const char *error) {
	g_lingo->lingoError("%s", error);
	g_lingo->pushVoid();
}

// init(3D member, scalingFactor, #equal or #automatic, timeStep, subSteps)
static void m_init(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (args.size() != 5) {
		reportError("Wrong number of parameters");
		return;
	}

	Shockwave3DXtraCastMember *models = getWorldMember(args[0]);
	Vec scale;
	if (!models || !checkVector(args[1], scale)) {
		g_lingo->pushVoid();
		return;
	}

	bool isAutomatic;
	const bool isValid = getTimeStepMode(args[2], isAutomatic);
	if (isValid)
		getMember()->init(models->_world, scale, isAutomatic, args[3].asFloat(), args[4].asInt());
	g_lingo->push(Datum(isValid));
}

static void m_destroy(int nargs) {
	g_lingo->dropStack(nargs);
	getMember()->destroy();
	g_lingo->pushVoid();
}

// Returns what the handler has to be told
Common::Array<DynamicsReport> DynamicsWorld::simulate(float duration, int count) {
	for (auto &it : _bodies)
		it.staticCast<DynamicsBody>()->applyPending();

	Common::Array<DynamicsReport> reports;
	for (int step = 0; step < count; step++) {
		PhysicsSpace::step(duration / count);
		if (callback.empty())
			continue;

		for (uint i = 0; i < _contacts.size();) {
			PhysicsBody *const *bodies = _contacts[i].bodies;
			DynamicsReport report;
			report.normal = _contacts[i].normal;

			const uint first = i;
			for (; i < _contacts.size() && _contacts[i].bodies[0] == bodies[0] && _contacts[i].bodies[1] == bodies[1]; i++)
				report.points.push_back(_contacts[i].point);
			if (!hasPair(reportedPairs, *_contacts[first].bodies[0], *_contacts[first].bodies[1]))
				continue;

			for (auto &it : _bodies)
				for (int j = 0; j < 2; j++)
					if (it.get() == _contacts[first].bodies[j])
						report.bodies[j] = it.staticCast<DynamicsBody>();

			reports.push_back(report);
		}
	}

	time += duration;

	for (auto &it : _bodies) {
		it->force = it->torque = Vec();
		if (!it->isFixed)
			it->updateModel(*models);
	}
	return reports;
}

static void m_simulate(int nargs) {
	g_lingo->dropStack(nargs);
	PhysicsXtraCastMember *member = getMember();
	const DynamicsWorldPtr world = member->_world;
	g_lingo->push(Datum(world ? 1 : 0));
	if (!world)
		return;

	const uint32 now = g_system->getMillis();
	const float duration = member->_isAutomatic ? (now - member->_lastTime) * 0.001f : member->_timeStep;
	member->_lastTime = now;
	if (world->isPaused || duration <= 0 || member->_subSteps <= 0)
		return;

	const Common::Array<DynamicsReport> reports = world->simulate(duration, member->_subSteps);
	if (reports.empty())
		return;

	Datum list = makeList();
	for (auto &it : reports)
		list.u.farr->arr.push_back(Datum(new DynamicsReportObject(world, it)));
	const bool hasScript = world->callbackScript.type == OBJECT;
	if (hasScript)
		g_lingo->push(world->callbackScript);
	g_lingo->push(list);
	g_lingo->executeHandler(world->callback, hasScript ? 2 : 1);
}

template<bool isPaused>
static void m_setPaused(int nargs) {
	g_lingo->dropStack(nargs);
	if (getMember()->_world)
		getMember()->_world->isPaused = isPaused;
	g_lingo->pushVoid();
}

static void m_getSimulationTime(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(Datum(getMember()->_world ? getMember()->_world->time : 0.0));
}

// createRigidBody(name, model, shape, #static or #dynamic [, #flipNormals])
static void m_createRigidBody(int nargs) {
	static const char *const shapes[] = { "box", "sphere", "convexShape", "concaveShape", nullptr };

	Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const DynamicsWorldPtr world = getMember()->_world;
	if (!world) {
		reportError("Error");
		return;
	}

	while (args.size() < 4)
		args.push_back(Datum());
	const int shape = args[2].type == SYMBOL ? findName(shapes, args[2].asString()) : -1;
	const bool isStatic = args[3].asString().equalsIgnoreCase("static");
	if (shape < 0 || args[3].type != SYMBOL || (!isStatic && !args[3].asString().equalsIgnoreCase("dynamic"))) {
		reportError("Symbol expected");
		return;
	}

	const PhysicsShape::Type type = (PhysicsShape::Type)shape;
	if (args.size() > 4 && (type == PhysicsShape::kBox || type == PhysicsShape::kSphere)) {
		reportError("Four parameters expected");
		return;
	}

	const Common::String name = args[0].asString();
	const int node = W3DWorld::find(world->models->_nodes, args[1].asString());
	DynamicsBodyPtr body(new DynamicsBody());
	if (node < 0 || world->models->_nodes[node]->type != kW3DNodeModel || !world->models->getModelResource(*world->models->_nodes[node]) || !world->models->getModelResource(*world->models->_nodes[node])->hasMeshDeform || world->findBody(name) ||
			(type == PhysicsShape::kConcave && !isStatic) || !body->setModel(*world->models, world->models->_nodes[node], type, args.size() > 4)) {
		reportError("Error");
		return;
	}

	body->name = name;
	body->isFixed = isStatic;
	body->values[kValueSleepMode] = world->values[kValueSleepMode];
	for (int i = 0; i < kValueCount; i++)
		body->setValue(i, world->values[i]);
	world->_bodies.push_back(body);
	g_lingo->push(makeBody(world, body));
}

// A body can be given by its name or itself. Returns nullptr if there is none.
static DynamicsBodyPtr getBody(const DynamicsWorldPtr &world, const Datum &value) {
	if (value.type != OBJECT)
		return world->findBody(value.asString());
	const DynamicsBodyObject *object = dynamic_cast<DynamicsBodyObject *>(value.u.obj);
	return object && !object->_body->isRemoved && object->_world.get() == world.get() ? object->_body : DynamicsBodyPtr();
}

static void m_deleteRigidBody(int nargs) {
	const Datum value = g_lingo->pop();
	const DynamicsWorldPtr world = getMember()->_world;
	if (value.type != STRING && !(value.type == OBJECT && dynamic_cast<DynamicsBodyObject *>(value.u.obj))) {
		reportError("Wrong type");
		return;
	}

	const DynamicsBodyPtr body = world ? getBody(world, value) : DynamicsBodyPtr();
	if (body)
		world->removeBody(body);
	g_lingo->push(Datum(body ? 1 : 0));
}

static void m_getRigidBody(int nargs) {
	const Datum name = g_lingo->pop();
	const DynamicsWorldPtr world = getMember()->_world;
	if (name.type != STRING) {
		reportError("String expected");
		return;
	}

	const DynamicsBodyPtr body = world ? world->findBody(name.asString()) : DynamicsBodyPtr();
	g_lingo->push(body ? makeBody(world, body) : Datum());
}

template<bool isSleeping>
static void m_getRigidBodies(int nargs) {
	g_lingo->dropStack(nargs);
	const DynamicsWorldPtr world = getMember()->_world;
	Datum list = makeList();
	if (world)
		for (auto &it : world->_bodies)
			if (!isSleeping || it->isFixed || !it->isActive)
				list.u.farr->arr.push_back(makeBody(world, it));

	g_lingo->push(list);
}

static Datum makeHit(const DynamicsWorldPtr &world, const PhysicsHit &hit) {
	Datum list = makeList();
	list.u.farr->arr.push_back(makeBody(world, hit.body));
	list.u.farr->arr.push_back(makeVector(hit.point));
	list.u.farr->arr.push_back(makeVector(hit.normal));
	list.u.farr->arr.push_back(Datum(hit.distance));
	return list;
}

// Returns [body, point, normal, distance], or a list of these
template<bool isClosest>
static void m_rayCast(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const DynamicsWorldPtr world = getMember()->_world;
	Vec origin, direction;
	if (args.size() != 2) {
		reportError("Wrong number of parameters");
		return;
	}

	if (!checkVector(args[0], origin) || !checkVector(args[1], direction)) {
		g_lingo->pushVoid();
		return;
	}

	Datum list = makeList();
	if (world) {
		for (auto &it : world->castRay(origin, direction, isClosest)) {
			if (isClosest)
				list = makeHit(world, it);
			else
				list.u.farr->arr.push_back(makeHit(world, it));
		}
	}

	g_lingo->push(list);
}

static void m_registerCollisionCallback(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (const DynamicsWorldPtr world = getMember()->_world) {
		world->callback = args[0].asString();
		world->callbackScript = args.size() > 1 ? args[1] : Datum();
	}
	g_lingo->pushVoid();
}

static void m_removeCollisionCallback(int nargs) {
	g_lingo->dropStack(nargs);
	if (const DynamicsWorldPtr world = getMember()->_world) {
		world->callback.clear();
		world->callbackScript = Datum();
	}
	g_lingo->pushVoid();
}

// Without a body it is for all pairs, with one for all pairs with it
template<DynamicsWorld::PairList DynamicsWorld::*pairs, bool isAdded>
static void m_setPairs(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (const DynamicsWorldPtr world = getMember()->_world) {
		DynamicsBodyPtr bodies[2];
		for (uint i = 0; i < args.size(); i++) {
			bodies[i] = getBody(world, args[i]);
			if (!bodies[i]) {
				reportError("Error");
				return;
			}
		}

		world->setPairs((*world).*pairs, bodies[0].get(), bodies[1].get(), isAdded);
	}

	g_lingo->pushVoid();
}

template<DynamicsWorld::PairList DynamicsWorld::*pairs, bool isInList>
static void m_getPairs(int nargs) {
	g_lingo->dropStack(nargs);
	const DynamicsWorldPtr world = getMember()->_world;
	g_lingo->push(world ? makePairs(world, (*world).*pairs, isInList) : makeList());
}

// There are none of the things which can not be made
static void m_getNoList(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->push(makeList());
}

static void m_getNothing(int nargs) {
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

#define PHYSICS_STUB(name) \
	static void m_##name(int nargs) { \
		warning("STUB: Physics: " #name "()"); \
		g_lingo->dropStack(nargs); \
		g_lingo->pushVoid(); \
	}

PHYSICS_STUB(addProxyTemplate)
PHYSICS_STUB(createAngularJoint)
PHYSICS_STUB(createCloth)
PHYSICS_STUB(createClothResource)
PHYSICS_STUB(createController)
PHYSICS_STUB(createD6Joint)
PHYSICS_STUB(createLinearJoint)
PHYSICS_STUB(createProxyTemplate)
PHYSICS_STUB(createRigidBodyFromProxy)
PHYSICS_STUB(createSpring)
PHYSICS_STUB(createTerrain)
PHYSICS_STUB(createTerrainDesc)
PHYSICS_STUB(deleteCloth)
PHYSICS_STUB(deleteConstraint)
PHYSICS_STUB(deleteController)
PHYSICS_STUB(deleteSpring)
PHYSICS_STUB(deleteTerrain)
PHYSICS_STUB(loadProxyTemplate)
PHYSICS_STUB(registerControllerHitCallback)
PHYSICS_STUB(registerControllerRigidBodyHitCallback)
PHYSICS_STUB(removeControllerHitCallback)
PHYSICS_STUB(removeControllerRigidBodyHitCallback)

static const MethodProto worldMethods[] = {
	{ "addProxyTemplate",			m_addProxyTemplate,							-1, 0, 1100 },
	{ "createAngularJoint",			m_createAngularJoint,						-1, 0, 1100 },
	{ "createCloth",				m_createCloth,								-1, 0, 1100 },
	{ "createClothResource",		m_createClothResource,						-1, 0, 1100 },
	{ "createController",			m_createController,							-1, 0, 1100 },
	{ "createD6Joint",				m_createD6Joint,							-1, 0, 1100 },
	{ "createLinearJoint",			m_createLinearJoint,						-1, 0, 1100 },
	{ "createProxyTemplate",		m_createProxyTemplate,						-1, 0, 1100 },
	{ "createRigidBody",			m_createRigidBody,							-1, 0, 1100 },
	{ "createRigidBodyFromProxy",	m_createRigidBodyFromProxy,					-1, 0, 1100 },
	{ "createSpring",				m_createSpring,								-1, 0, 1100 },
	{ "createTerrain",				m_createTerrain,							-1, 0, 1100 },
	{ "createTerrainDesc",			m_createTerrainDesc,						-1, 0, 1100 },
	{ "deleteCloth",				m_deleteCloth,								-1, 0, 1100 },
	{ "deleteConstraint",			m_deleteConstraint,							-1, 0, 1100 },
	{ "deleteController",			m_deleteController,							-1, 0, 1100 },
	{ "deleteRigidBody",			m_deleteRigidBody,							1, 1, 1100 },
	{ "deleteSpring",				m_deleteSpring,								-1, 0, 1100 },
	{ "deleteTerrain",				m_deleteTerrain,							-1, 0, 1100 },
	{ "destroy",					m_destroy,									-1, 0, 1100 },
	{ "disableCollision",			m_setPairs<&DynamicsWorld::disabledPairs, true>,	0, 2, 1100 },
	{ "disableCollisionCallback",	m_setPairs<&DynamicsWorld::reportedPairs, false>,	0, 2, 1100 },
	{ "enableCollision",			m_setPairs<&DynamicsWorld::disabledPairs, false>,	0, 2, 1100 },
	{ "enableCollisionCallback",	m_setPairs<&DynamicsWorld::reportedPairs, true>,	0, 2, 1100 },
	{ "getCloth",					m_getNothing,								-1, 0, 1100 },
	{ "getCloths",					m_getNoList,								-1, 0, 1100 },
	{ "getCollisionCallbackDisabledPairs",	m_getPairs<&DynamicsWorld::reportedPairs, false>,	0, 0, 1100 },
	{ "getCollisionDisabledPairs",	m_getPairs<&DynamicsWorld::disabledPairs, true>,	0, 0, 1100 },
	{ "getConstraint",				m_getNothing,								-1, 0, 1100 },
	{ "getConstraints",				m_getNoList,								-1, 0, 1100 },
	{ "getController",				m_getNothing,								-1, 0, 1100 },
	{ "getControllers",				m_getNoList,								-1, 0, 1100 },
	{ "getRigidBodies",				m_getRigidBodies<false>,					0, 0, 1100 },
	{ "getRigidBody",				m_getRigidBody,								1, 1, 1100 },
	{ "getSimulationTime",			m_getSimulationTime,						0, 0, 1100 },
	{ "getSleepingBodies",			m_getRigidBodies<true>,						0, 0, 1100 },
	{ "getSpring",					m_getNothing,								-1, 0, 1100 },
	{ "getSprings",					m_getNoList,								-1, 0, 1100 },
	{ "getTerrain",					m_getNothing,								-1, 0, 1100 },
	{ "getTerrains",				m_getNoList,								-1, 0, 1100 },
	{ "init",						m_init,										-1, 0, 1100 },
	{ "loadProxyTemplate",			m_loadProxyTemplate,						-1, 0, 1100 },
	{ "pauseSimulation",			m_setPaused<true>,							0, 0, 1100 },
	{ "rayCastAll",					m_rayCast<false>,							-1, 0, 1100 },
	{ "rayCastClosest",				m_rayCast<true>,							-1, 0, 1100 },
	{ "registerCollisionCallback",	m_registerCollisionCallback,				1, 2, 1100 },
	{ "registerControllerHitCallback",			m_registerControllerHitCallback,			-1, 0, 1100 },
	{ "registerControllerRigidBodyHitCallback",	m_registerControllerRigidBodyHitCallback,	-1, 0, 1100 },
	{ "removeCollisionCallback",	m_removeCollisionCallback,					0, 0, 1100 },
	{ "removeControllerHitCallback",			m_removeControllerHitCallback,				-1, 0, 1100 },
	{ "removeControllerRigidBodyHitCallback",	m_removeControllerRigidBodyHitCallback,		-1, 0, 1100 },
	{ "resumeSimulation",			m_setPaused<false>,							0, 0, 1100 },
	{ "simulate",					m_simulate,									0, 0, 1100 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol PhysicsXtraCastMember::getMethod(const Common::String &methodName) {
	const Symbol sym = findMethod(worldMethods, methodName, this);
	return sym.type == VOIDSYM ? XtraCastMember::getMethod(methodName) : sym;
}

void PhysicsXtra::b_constraintDesc(int nargs) {
	warning("STUB: Physics: ConstraintDesc()");
	g_lingo->dropStack(nargs);
	g_lingo->pushVoid();
}

} // End of namespace Director
