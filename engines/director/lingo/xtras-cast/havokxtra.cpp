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
 * The Xtra Havok, D8.5+: rigid bodies for the models of a shockwave3d member.
 *
 * The strength of the dashpots is from dirplayer-rs (GPLv3),
 * https://github.com/igorlira/dirplayer-rs
 *
 * Differences to Director:
 * - A body which overlaps another one from the start is moved out of it, there
 *   it is not stopped by the other one.
 * - Bodies with a concave shape which can move use their convex shape.
 * - The angular momentum follows the rotation at once, not with the next step.
 *
 * Not implemented:
 * - The bodies of a HKE file, which can be the data of the member.
 * - The corrector of a body: its properties are kept, but correctorMoveTo()
 *   moves the body at once or not at all.
 *
 *************************************/

#include "director/director.h"
#include "director/lingo/xtras-cast/havokxtra.h"
#include "director/lingo/xtras-cast/physicsvalues.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"
#include "director/w3d/w3dphysics.h"

namespace Director {

using namespace PhysicsValues;

typedef Math::Vector3d Vec;

namespace {

struct HavokCorrector {
	Datum values[6] = { Datum(0), Datum(0.1), Datum(5.0), Datum(2), Datum(6), Datum(1.0) };
};

struct HavokBody : public PhysicsBody {
	Vec restPosition;
	HavokCorrector corrector;
};

typedef Common::SharedPtr<HavokBody> HavokBodyPtr;

enum HavokActionType {
	kHavokSpring,
	kHavokLinearDashpot,
	kHavokAngularDashpot,
	kHavokActionCount
};

// Something which pulls a body to another one or to a point of the world
struct HavokAction {
	HavokActionType type;
	Common::String name;
	PhysicsBodyPtr bodies[2];	// The second one can be missing
	Vec points[2];				// In the space of the body
	Math::Quaternion rotation;	// Of a kHavokAngularDashpot
	float strength = 1;			// The elasticity of a spring
	float damping = 0.1f;
	float restLength = 1;
	bool onCompression = true, onExtension = true;
	bool isRemoved = false;

	Vec getPoint(int i) const { return bodies[i] ? bodies[i]->toWorld(points[i]) : points[i]; }
	Vec getPointVelocity(int i) const;
};

typedef Common::SharedPtr<HavokAction> HavokActionPtr;

// A handler which wants to know about collisions of a body
struct HavokInterest {
	Common::String name, other;	// The other one can be "all"
	float frequency, threshold;
	Common::String handler;
	Datum script;
	double nextTime = 0;
};

struct HavokCallback {
	Common::String handler;
	Datum script;
};

struct HavokCollision {
	Common::String names[2];
	Vec point, normal;
	float speed;
};

} // End of anonymous namespace

struct HavokWorld : public PhysicsSpace {
	HavokWorld() : PhysicsSpace(kPhysicsExplicit) {}

	Common::SharedPtr<W3DWorld> models;
	Common::Array<HavokActionPtr> actions;
	Common::Array<HavokInterest> interests;
	Common::Array<HavokCallback> stepCallbacks;
	Common::Array<HavokCollision> collisions;	// Of the last step() from Lingo
	struct Pair {
		const PhysicsBody *bodies[2];
		Pair(const PhysicsBody *a, const PhysicsBody *b) : bodies{ a, b } {}
	};
	Common::Array<Pair> disabledPairs;
	float drag[2] = { 0, 0 };
	float scale = 1;	// Lingo has all moments of a rotation multiplied with the square of it
	float deactivation = 0;
	double time = 0;

	HavokBodyPtr findBody(const Common::String &name) const;
	int findAction(HavokActionType type, const Common::String &name) const;
	void removeBody(uint index);
	void removeAction(uint index);
	void clear();
	void setCollision(const PhysicsBody &a, const PhysicsBody &b, bool isEnabled);
	void addCollisions(Common::Array<HavokInterest> &called, Common::Array<HavokCollision> &details);

protected:
	bool canCollide(const PhysicsBody &a, const PhysicsBody &b) override;
	void applyActions(float step) override;
	void applyForces() override;
	bool isResting(PhysicsBody &body, float step) override;
};

typedef Common::SharedPtr<HavokWorld> HavokWorldPtr;

Vec HavokAction::getPointVelocity(int i) const {
	if (!bodies[i])
		return Vec();
	return bodies[i]->linearVelocity + Vec::crossProduct(bodies[i]->angularVelocity, getPoint(i) - bodies[i]->getMassPoint());
}

HavokBodyPtr HavokWorld::findBody(const Common::String &name) const {
	for (auto &it : _bodies)
		if (it->name.equalsIgnoreCase(name))
			return it.staticCast<HavokBody>();
	return HavokBodyPtr();
}

int HavokWorld::findAction(HavokActionType type, const Common::String &name) const {
	for (uint i = 0; i < actions.size(); i++)
		if (actions[i]->type == type && actions[i]->name.equalsIgnoreCase(name))
			return i;
	return -1;
}

void HavokWorld::removeAction(uint index) {
	actions[index]->isRemoved = true;
	actions.remove_at(index);
}

void HavokWorld::removeBody(uint index) {
	const PhysicsBodyPtr body = _bodies[index];
	body->isRemoved = true;
	_bodies.remove_at(index);
	for (int i = actions.size() - 1; i >= 0; i--)
		if (actions[i]->bodies[0] == body || actions[i]->bodies[1] == body)
			removeAction(i);
	for (int i = disabledPairs.size() - 1; i >= 0; i--)
		if (disabledPairs[i].bodies[0] == body.get() || disabledPairs[i].bodies[1] == body.get())
			disabledPairs.remove_at(i);
	_contacts.clear();	// They may be of this body
}

void HavokWorld::clear() {
	while (!_bodies.empty())
		removeBody(_bodies.size() - 1);
	interests.clear();
	stepCallbacks.clear();
	collisions.clear();
	time = 0;
}

void HavokWorld::setCollision(const PhysicsBody &a, const PhysicsBody &b, bool isEnabled) {
	for (int i = disabledPairs.size() - 1; i >= 0; i--)
		if ((disabledPairs[i].bodies[0] == &a && disabledPairs[i].bodies[1] == &b) || (disabledPairs[i].bodies[0] == &b && disabledPairs[i].bodies[1] == &a))
			disabledPairs.remove_at(i);
	if (!isEnabled)
		disabledPairs.push_back(Pair(&a, &b));
}

bool HavokWorld::canCollide(const PhysicsBody &a, const PhysicsBody &b) {
	for (auto &it : disabledPairs)
		if ((it.bodies[0] == &a && it.bodies[1] == &b) || (it.bodies[0] == &b && it.bodies[1] == &a))
			return false;
	return true;
}

static bool isMoving(const PhysicsBodyPtr &body) {
	return body && body->canMove() && body->isActive;
}

void HavokWorld::applyActions(float step) {
	applyForces();
	for (auto &it : actions) {
		const bool moves[2] = { isMoving(it->bodies[0]), isMoving(it->bodies[1]) };
		if (it->type == kHavokLinearDashpot) {
			const Vec distance = it->getPoint(0) - it->getPoint(1);
			const Vec velocity = (it->bodies[0]->linearVelocity) - (it->bodies[1] ? it->bodies[1]->linearVelocity : Vec());
			const Vec impulse = (distance * it->strength + velocity * it->damping) * (-151 * step);
			for (int i = 0; i < 2; i++) {
				if (moves[i]) {
					it->bodies[i]->applyImpulse(i ? -impulse : impulse, it->getPoint(i));
					it->bodies[i]->linearVelocity *= 0.999f;
					it->bodies[i]->angularVelocity *= 0.999f;
				}
			}
		} else if (it->type == kHavokAngularDashpot) {
			const Math::Quaternion target = it->bodies[1] ? Math::Quaternion(it->bodies[1]->rotation * it->rotation) : it->rotation;
			const Math::Quaternion missing = target * it->bodies[0]->rotation.inverse();
			Vec turn(missing.x(), missing.y(), missing.z());
			const float length = turn.length();
			float angle = 2 * atan2f(length, missing.w());
			if (angle > (float)M_PI)
				angle -= 2 * (float)M_PI;
			turn = length > 0 ? turn * (angle / length) : Vec();
			const Vec velocity = it->bodies[0]->angularVelocity - (it->bodies[1] ? it->bodies[1]->angularVelocity : Vec());
			const Vec impulse = (turn * it->strength - velocity * it->damping) * (200 * step / (scale * scale));
			for (int i = 0; i < 2; i++)
				if (moves[i])
					it->bodies[i]->applyAngularImpulse(i ? -impulse : impulse);
		}
	}
}

void HavokWorld::applyForces() {
	for (auto &body : _bodies) {
		if (!isMoving(body))
			continue;
		body->force -= body->linearVelocity * drag[0];
		body->torque -= body->angularVelocity * (drag[1] / (scale * scale));
	}
	for (auto &it : actions) {
		if (it->type != kHavokSpring)
			continue;
		const Vec offset = it->getPoint(1) - it->getPoint(0);
		const float length = offset.length();
		if (length == 0 || (length < it->restLength && !it->onCompression) || (length > it->restLength && !it->onExtension))
			continue;
		const Vec direction = offset * (1 / length);
		const float speed = Vec::dotProduct(it->getPointVelocity(0) - it->getPointVelocity(1), direction);
		const Vec force = direction * ((length - it->restLength) * it->strength - speed * it->damping);
		for (int i = 0; i < 2; i++) {
			if (isMoving(it->bodies[i])) {
				it->bodies[i]->force += i ? -force : force;
				it->bodies[i]->torque += Vec::crossProduct(it->getPoint(i) - it->bodies[i]->getMassPoint(), i ? -force : force);
			}
		}
	}
}

// shortcut: in Director the time varies, this is what it needs most of the time. It
// also depends a little on the second of the deactivationParameters.
bool HavokWorld::isResting(PhysicsBody &body, float step) {
	Vec &restPosition = static_cast<HavokBody &>(body).restPosition;
	if ((body.position - restPosition).length() > _tolerance * 0.01f || body.angularVelocity.length() > 0.05f) {
		restPosition = body.position;
		body.restTime = 0;
		return false;
	}
	body.restTime += step;
	return deactivation > 0 && body.restTime * deactivation > 7;
}

static bool isName(const Common::String &name, const Common::String &wanted) {
	return wanted.equalsIgnoreCase("all") || name.equalsIgnoreCase(wanted);
}

// What the handlers have to be told about the last step
void HavokWorld::addCollisions(Common::Array<HavokInterest> &called, Common::Array<HavokCollision> &details) {
	for (auto &contact : _contacts) {
		if (contact.impulse <= 0)
			continue;
		for (auto &it : interests) {
			const int first = contact.bodies[0]->name.equalsIgnoreCase(it.name) && isName(contact.bodies[1]->name, it.other) ? 0 : 1;
			if (first == 1 && !(contact.bodies[1]->name.equalsIgnoreCase(it.name) && isName(contact.bodies[0]->name, it.other)))
				continue;
			if (contact.speed >= it.threshold && time >= it.nextTime) {
				HavokCollision collision = { { contact.bodies[first]->name, contact.bodies[1 - first]->name }, contact.point,
						first ? -contact.normal : contact.normal, contact.speed };
				collisions.push_back(collision);
				called.push_back(it);
				details.push_back(collision);
				it.nextTime = it.frequency > 0 ? time + 1 / it.frequency : 0;
			}
			break;	// The first one decides
		}
	}
}

// Lingo

static const char *const havokBodyProps[] = {
	"name", "position", "rotation", "mass", "restitution", "friction", "active", "pinned", "linearVelocity", "angularVelocity",
	"linearMomentum", "angularMomentum", "force", "torque", "centerOfMass", "corrector", nullptr
};
enum {
	kHavokName, kHavokPosition, kHavokRotation, kHavokMass, kHavokRestitution, kHavokFriction, kHavokActive, kHavokPinned, kHavokLinearVelocity, kHavokAngularVelocity,
	kHavokLinearMomentum, kHavokAngularMomentum, kHavokForce, kHavokTorque, kHavokCenterOfMass, kHavokCorrectorProp
};

static const char *const havokCorrectorProps[] = { "enabled", "threshold", "multiplier", "level", "maxTries", "maxDistance", nullptr };

namespace {

// hkRigidBody("name"). Every access makes a new one, they are not equal.
class HavokBodyObject : public ValueObject<HavokBodyObject> {
public:
	HavokBodyObject(const HavokWorldPtr &world, const HavokBodyPtr &body, bool isCorrector = false)
			: ValueObject("rigidBody"), _world(world), _body(body), _isCorrector(isCorrector) {}

	Common::String asString() override { return Common::String::format("hkRigidBody(\"%s\")", _body->name.c_str()); }
	bool hasProp(const Common::String &propName) override { return !_body->isRemoved && findName(_isCorrector ? havokCorrectorProps : havokBodyProps, propName) >= 0; }
	Datum getProp(const Common::String &propName) override;
	Datum getPropRef(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	Symbol getMethod(const Common::String &methodName) override;

	HavokWorldPtr _world;
	HavokBodyPtr _body;

private:
	bool _isCorrector;
};

static const char *const havokActionProps[] = {
	"name", "damping", "pointA", "pointB", "strength", "rotation", "elasticity", "restLength", "onCompression", "onExtension", nullptr
};
enum {
	kActionName, kActionDamping, kActionPointA, kActionPointB, kActionStrength, kActionRotation, kActionElasticity, kActionRestLength, kActionOnCompression, kActionOnExtension
};

struct HavokActionProto {
	const char *symbol, *list, *text;
	uint props;	// The ones of the list above
};

static const HavokActionProto havokActions[kHavokActionCount] = {
	{ "spring", "spring", "hkSpring",
		1 << kActionName | 1 << kActionDamping | 1 << kActionPointA | 1 << kActionPointB | 1 << kActionElasticity | 1 << kActionRestLength | 1 << kActionOnCompression | 1 << kActionOnExtension },
	{ "linearDashpot", "linearDashpot", "hkLinearDashpot",
		1 << kActionName | 1 << kActionDamping | 1 << kActionPointA | 1 << kActionPointB | 1 << kActionStrength },
	{ "angularDashpot", "angularDashpot", "hkAngularDashpot",
		1 << kActionName | 1 << kActionDamping | 1 << kActionStrength | 1 << kActionRotation }
};

class HavokActionObject : public ValueObject<HavokActionObject> {
public:
	HavokActionObject(const HavokWorldPtr &world, const HavokActionPtr &action)
			: ValueObject(havokActions[action->type].symbol), _world(world), _action(action) {}

	Common::String asString() override { return Common::String::format("%s(\"%s\")", havokActions[_action->type].text, _action->name.c_str()); }
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	Symbol getMethod(const Common::String &methodName) override;

	HavokWorldPtr _world;
	HavokActionPtr _action;
};

} // End of anonymous namespace

Datum HavokBodyObject::getProp(const Common::String &propName) {
	if (_isCorrector)
		return _body->corrector.values[findName(havokCorrectorProps, propName)];

	const HavokBody &body = *_body;
	const float unit = _world->scale * _world->scale;
	switch (findName(havokBodyProps, propName)) {
	case kHavokName:
		return Datum(body.name);
	case kHavokPosition:
		return makeVector(body.position);
	case kHavokRotation:
		return makeRotation(body.rotation);
	case kHavokMass:
		return Datum(body.mass);
	case kHavokRestitution:
		return Datum(body.restitution);
	case kHavokFriction:
		return Datum(body.friction);
	case kHavokActive:
		return Datum(body.isActive && !body.isFixed);
	case kHavokPinned:
		return Datum(body.isPinned || body.isFixed);
	case kHavokLinearVelocity:
		return makeVector(body.linearVelocity);
	case kHavokAngularVelocity:
		return makeVector(body.angularVelocity);
	case kHavokLinearMomentum:
		return makeVector(body.linearVelocity * body.mass);
	case kHavokAngularMomentum:
		return makeVector(body.getAngularMomentum() * unit);
	case kHavokForce:
		return makeVector(body.force);
	case kHavokTorque:
		return makeVector(body.torque * unit);
	case kHavokCenterOfMass:
		return makeVector(body.centerOfMass);
	case kHavokCorrectorProp:
		g_lingo->lingoError("Access not supported");
		return Datum();
	default:
		return Datum();
	}
}

Datum HavokBodyObject::getPropRef(const Common::String &propName) {
	if (!_isCorrector && propName.equalsIgnoreCase("corrector"))
		return Datum(new HavokBodyObject(_world, _body, true));
	return getProp(propName);
}

void HavokBodyObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (_isCorrector) {
		_body->corrector.values[findName(havokCorrectorProps, propName)] = value;
		return;
	}

	HavokBody &body = *_body;
	Vec vector;
	const int prop = findName(havokBodyProps, propName);
	switch (prop) {
	case kHavokPosition:
		if (getVector(value, vector))
			body.position = vector;
		break;
	case kHavokRotation:
		getRotation(value, body.rotation);
		break;
	case kHavokMass:
	case kHavokRestitution:
	case kHavokFriction: {
		const float number = value.asFloat();
		if (number < 0 || (number == 0 && prop == kHavokMass)) {
			g_lingo->lingoError("Value out of range");
			return;
		}
		(prop == kHavokMass ? body.mass : (prop == kHavokFriction ? body.friction : body.restitution)) = number;
		break;
	}
	case kHavokActive:
		if (value.asInt()) {
			body.activate();
		} else if (!body.isFixed) {
			body.isActive = false;
			body.force = body.torque = Vec();
		}
		break;
	case kHavokPinned:
		// It moves again once it gets a velocity
		if (body.isFixed)
			break;
		body.stop();
		body.isPinned = value.asInt() != 0;
		body.isActive = !body.isPinned;
		break;
	case kHavokLinearVelocity:
	case kHavokAngularVelocity:
	case kHavokLinearMomentum:
	case kHavokAngularMomentum:
		if (!getVector(value, vector))
			break;
		if (prop == kHavokLinearVelocity)
			body.linearVelocity = vector;
		else if (prop == kHavokAngularVelocity)
			body.angularVelocity = vector;
		else if (prop == kHavokLinearMomentum && !body.isFixed)
			body.linearVelocity = vector * (1 / body.mass);
		else if (prop == kHavokAngularMomentum)
			body.setAngularMomentum(vector * (1 / (_world->scale * _world->scale)));
		body.activate();
		break;
	default:	// Setting the centerOfMass has no effect, see shiftCenterOfMass()
		break;
	}
}

static HavokBodyObject *getBodyObject() {
	return static_cast<HavokBodyObject *>(g_lingo->_state->me.u.obj);
}

// The vectors which all methods of a body start with. Reports an error, and returns nullptr, if they are missing.
static HavokBody *getBodyVectors(int nargs, int count, Common::Array<Datum> &args, Vec *vectors) {
	args = LingoValues::popArgs(nargs);
	if (nargs < count) {
		g_lingo->lingoError(count == 1 ? "One parameter expected" : "Two parameters expected");
		return nullptr;
	}
	for (int i = 0; i < count; i++)
		if (!checkVector(args[i], vectors[i]))
			return nullptr;
	HavokBody *body = getBodyObject()->_body.get();
	return body->isRemoved ? nullptr : body;
}

enum HavokPush {
	kPushForce,
	kPushForceAtPoint,
	kPushTorque,
	kPushImpulse,
	kPushImpulseAtPoint,
	kPushAngularImpulse
};

// The vector is one of the world, the point one of the body
template<HavokPush type>
static void m_push(int nargs) {
	Common::Array<Datum> args;
	Vec vectors[2];
	HavokBody *body = getBodyVectors(nargs, type == kPushForceAtPoint || type == kPushImpulseAtPoint ? 2 : 1, args, vectors);
	const float scale = getBodyObject()->_world->scale;
	if (body && !body->isFixed) {
		body->activate();
		switch (type) {
		case kPushForceAtPoint:
			body->torque += Vec::crossProduct(body->toWorld(vectors[1]) - body->getMassPoint(), vectors[0]);
			// fall through
		case kPushForce:
			body->force += vectors[0];
			break;
		case kPushTorque:
			body->torque += vectors[0] * (1 / (scale * scale));
			break;
		case kPushImpulse:
			body->applyImpulse(vectors[0]);
			break;
		case kPushImpulseAtPoint:
			body->applyImpulse(vectors[0], body->toWorld(vectors[1]));
			break;
		default:
			body->applyAngularImpulse(vectors[0] * (1 / (scale * scale)));
			break;
		}
	}
	g_lingo->pushVoid();
}

static void m_shiftCenterOfMass(int nargs) {
	Common::Array<Datum> args;
	Vec offset;
	if (HavokBody *body = getBodyVectors(nargs, 1, args, &offset))
		body->centerOfMass += offset;
	g_lingo->pushVoid();
}

enum HavokMove {
	kMoveAttempt,		// Only if there is nothing, returns whether it was moved
	kMoveInterpolating,	// As far as it goes, returns this part of the way
	kMoveCorrector
};

template<HavokMove type>
static void m_moveTo(int nargs) {
	Common::Array<Datum> args;
	Vec position;
	HavokBody *body = getBodyVectors(nargs, 1, args, &position);
	if (!body) {
		g_lingo->pushVoid();
		return;
	}
	Math::Quaternion rotation = body->rotation;
	if (args.size() > 1 && !PhysicsValues::getRotation(args[1], rotation)) {
		g_lingo->lingoError("Invalid parameter");
		g_lingo->pushVoid();
		return;
	}

	PhysicsSpace &world = *getBodyObject()->_world;
	const Vec from = body->position;
	const Math::Quaternion fromRotation = body->rotation;
	if (type == kMoveInterpolating) {
		static const int kSteps = 64;
		float good = 0, bad = 0;
		for (int i = 1; i <= kSteps && bad == 0; i++) {
			const float amount = (float)i / kSteps;
			(world.isBlocked(*body, from + (position - from) * amount, fromRotation.slerpQuat(rotation, amount)) ? bad : good) = amount;
		}
		for (int i = 0; i < 12 && bad > 0; i++) {
			const float amount = (good + bad) * 0.5f;
			(world.isBlocked(*body, from + (position - from) * amount, fromRotation.slerpQuat(rotation, amount)) ? bad : good) = amount;
		}
		body->position = from + (position - from) * good;
		body->rotation = fromRotation.slerpQuat(rotation, good);
		body->activate();
		g_lingo->push(Datum(good));
		return;
	}

	bool isMoved = !world.isBlocked(*body, position, rotation);
	if (type == kMoveCorrector) {
		isMoved = isMoved && body->corrector.values[0].asInt() != 0;
		if (body->corrector.values[0].asInt() != 0)
			warning("STUB: Havok: correctorMoveTo() moves '%s' at once", body->name.c_str());
	}
	if (isMoved) {
		body->position = position;
		body->rotation = rotation;
		body->activate();
		if (type == kMoveCorrector)
			body->stop();
	}
	g_lingo->push(type == kMoveCorrector ? Datum(isMoved ? 1.0 : 0.0) : Datum(isMoved));
}

static const MethodProto havokBodyMethods[] = {
	{ "applyAngularImpulse",	m_push<kPushAngularImpulse>,		-1, 0, 850 },
	{ "applyForce",				m_push<kPushForce>,					-1, 0, 850 },
	{ "applyForceAtPoint",		m_push<kPushForceAtPoint>,			-1, 0, 850 },
	{ "applyImpulse",			m_push<kPushImpulse>,				-1, 0, 850 },
	{ "applyImpulseAtPoint",	m_push<kPushImpulseAtPoint>,		-1, 0, 850 },
	{ "applyTorque",			m_push<kPushTorque>,				-1, 0, 850 },
	{ "attemptMoveTo",			m_moveTo<kMoveAttempt>,				-1, 0, 850 },
	{ "correctorMoveTo",		m_moveTo<kMoveCorrector>,			-1, 0, 850 },
	{ "interpolatingMoveTo",	m_moveTo<kMoveInterpolating>,		-1, 0, 850 },
	{ "shiftCenterOfMass",		m_shiftCenterOfMass,				-1, 0, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol HavokBodyObject::getMethod(const Common::String &methodName) {
	return _isCorrector ? Symbol() : findMethod(havokBodyMethods, methodName, this);
}

bool HavokActionObject::hasProp(const Common::String &propName) {
	const int prop = findName(havokActionProps, propName);
	return !_action->isRemoved && prop >= 0 && (havokActions[_action->type].props & (1 << prop));
}

Datum HavokActionObject::getProp(const Common::String &propName) {
	switch (findName(havokActionProps, propName)) {
	case kActionName:
		return Datum(_action->name);
	case kActionDamping:
		return Datum(_action->damping);
	case kActionPointA:
		return makeVector(_action->points[0]);
	case kActionPointB:
		return makeVector(_action->points[1]);
	case kActionStrength:
	case kActionElasticity:
		return Datum(_action->strength);
	case kActionRotation:	// Director has no numbers in it as long as it was not set
		return makeRotation(_action->rotation);
	case kActionRestLength:
		return Datum(_action->restLength);
	case kActionOnCompression:
		return Datum(_action->onCompression);
	case kActionOnExtension:
		return Datum(_action->onExtension);
	default:
		return Datum();
	}
}

void HavokActionObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	switch (findName(havokActionProps, propName)) {
	case kActionDamping:
		_action->damping = value.asFloat();
		break;
	case kActionPointA:
		getVector(value, _action->points[0]);
		break;
	case kActionPointB:
		getVector(value, _action->points[1]);
		break;
	case kActionStrength:
	case kActionElasticity:
		_action->strength = value.asFloat();
		break;
	case kActionRotation:
		getRotation(value, _action->rotation);
		break;
	case kActionRestLength:
		_action->restLength = value.asFloat();
		break;
	case kActionOnCompression:
		_action->onCompression = value.asInt() != 0;
		break;
	case kActionOnExtension:
		_action->onExtension = value.asInt() != 0;
		break;
	default:
		break;
	}
}

// The name of the body, or "none"
template<int index>
static void m_getRigidBody(int nargs) {
	g_lingo->dropStack(nargs);
	const HavokActionObject *me = static_cast<HavokActionObject *>(g_lingo->_state->me.u.obj);
	g_lingo->push(me->_action->bodies[index] ? me->_action->bodies[index]->name : Common::String("none"));
}

template<int index>
static void m_setRigidBody(int nargs) {
	HavokActionObject *me = static_cast<HavokActionObject *>(g_lingo->_state->me.u.obj);
	const Datum name = g_lingo->pop();
	const HavokBodyPtr body = me->_world->findBody(name.asString());
	if (!body && (index == 0 || !name.asString().equalsIgnoreCase("none")))
		g_lingo->lingoError("Value out of range");
	else
		me->_action->bodies[index] = body;
	g_lingo->pushVoid();
}

static const MethodProto havokActionMethods[] = {
	{ "getRigidBodyA",	m_getRigidBody<0>,	-1, 0, 850 },
	{ "getRigidBodyB",	m_getRigidBody<1>,	-1, 0, 850 },
	{ "setRigidBodyA",	m_setRigidBody<0>,	1, 1, 850 },
	{ "setRigidBodyB",	m_setRigidBody<1>,	1, 1, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol HavokActionObject::getMethod(const Common::String &methodName) {
	return findMethod(havokActionMethods, methodName, this);
}

// The cast member

namespace HavokXtra {

const XlibFileDesc fileNames[] = {
	{ "Havok",	nullptr },
	{ nullptr,	nullptr },
};

void open(ObjectType type, const Common::Path &path) {}
void close(ObjectType type) {}

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra) {
	return new HavokXtraCastMember(cast, castId, *xtra);
}

} // End of namespace HavokXtra

HavokXtraCastMember::HavokXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source) : XtraCastMember(cast, castId, source) {
	if (!_xtraData.empty())
		warning("STUB: HavokXtraCastMember: The %d bytes of the HKE file of cast member %d are not used", _xtraData.size(), castId);
}

static const char *const havokMemberProps[] = {
	"initialized", "tolerance", "scale", "timeStep", "subSteps", "simTime", "gravity", "deactivationParameters", "dragParameters",
	"collisionList", "rigidBody", "spring", "linearDashpot", "angularDashpot", nullptr
};
enum {
	kMemberInitialized, kMemberTolerance, kMemberScale, kMemberTimeStep, kMemberSubSteps, kMemberSimTime, kMemberGravity, kMemberDeactivation, kMemberDrag,
	kMemberCollisions, kMemberBodies, kMemberSprings, kMemberLinearDashpots, kMemberAngularDashpots
};

bool HavokXtraCastMember::hasProp(const Common::String &propName) {
	return findName(havokMemberProps, propName) >= 0 || XtraCastMember::hasProp(propName);
}

static Datum makePair(const float *values) {
	Datum list = makeList();
	list.u.farr->arr.push_back(Datum(values[0]));
	list.u.farr->arr.push_back(Datum(values[1]));
	return list;
}

static Datum makeCollision(const HavokCollision &collision) {
	Datum list = makeList();
	list.u.farr->arr.push_back(Datum(collision.names[0]));
	list.u.farr->arr.push_back(Datum(collision.names[1]));
	list.u.farr->arr.push_back(makeVector(collision.point));
	list.u.farr->arr.push_back(makeVector(collision.normal));
	list.u.farr->arr.push_back(Datum(collision.speed));
	return list;
}

Datum HavokXtraCastMember::getProp(const Common::String &propName) {
	const int prop = findName(havokMemberProps, propName);
	switch (prop) {
	case kMemberInitialized:
		return Datum(_world ? 1 : 0);
	case kMemberTolerance:
		return Datum(_tolerance);
	case kMemberScale:
		return Datum(_scale);
	case kMemberTimeStep:
		return Datum(_timeStep);
	case kMemberSubSteps:
		return Datum(_subSteps);
	case kMemberSimTime:
		return Datum(_world ? _world->time : 0.0);
	case kMemberGravity:
		return makeVector(_world ? _world->_gravity : Vec());
	case kMemberDeactivation:
		return makePair(_deactivation);
	case kMemberDrag: {
		const float none[2] = { 0, 0 };
		return makePair(_world ? _world->drag : none);
	}
	case kMemberCollisions:
	case kMemberBodies:
	case kMemberSprings:
	case kMemberLinearDashpots:
	case kMemberAngularDashpots: {
		Datum list = makeList();
		if (!_world)
			return list;
		if (prop == kMemberCollisions) {
			for (auto &it : _world->collisions)
				list.u.farr->arr.push_back(makeCollision(it));
		} else if (prop == kMemberBodies) {
			for (auto &it : _world->_bodies)
				list.u.farr->arr.push_back(Datum(new HavokBodyObject(_world, it.staticCast<HavokBody>())));
		} else {
			for (auto &it : _world->actions)
				if (it->type == prop - kMemberSprings)
					list.u.farr->arr.push_back(Datum(new HavokActionObject(_world, it)));
		}
		return list;
	}
	default:
		return XtraCastMember::getProp(propName);
	}
}

static bool getPair(const Datum &value, float *values) {
	if (value.type != ARRAY || value.u.farr->arr.size() != 2)
		return false;
	values[0] = value.u.farr->arr[0].asFloat();
	values[1] = value.u.farr->arr[1].asFloat();
	return true;
}

void HavokXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	switch (findName(havokMemberProps, propName)) {
	case -1:
		XtraCastMember::setProp(propName, value, force);
		break;
	case kMemberTimeStep:
		_timeStep = value.asFloat();
		break;
	case kMemberSubSteps:
		_subSteps = value.asInt();
		break;
	case kMemberGravity:
		if (_world)
			getVector(value, _world->_gravity);
		break;
	case kMemberDeactivation:
		if (getPair(value, _deactivation) && _world)
			_world->deactivation = _deactivation[0];
		break;
	case kMemberDrag:
		if (_world)
			getPair(value, _world->drag);
		break;
	default:
		g_lingo->lingoError("Cannot set this property");
		break;
	}
}

void HavokXtraCastMember::initialize(const Common::SharedPtr<W3DWorld> &models, float tolerance, float scale) {
	shutdown();
	_tolerance = tolerance;
	_scale = scale;
	_world = HavokWorldPtr(new HavokWorld());
	_world->models = models;
	_world->_tolerance = tolerance;
	_world->deactivation = _deactivation[0];
	if (scale != 0) {
		_world->scale = scale;
		_world->_gravity = Vec(0, 0, -9.81f / scale);
	}
}

void HavokXtraCastMember::shutdown() {
	if (_world)
		_world->clear();
	_world.reset();
}

static HavokXtraCastMember *getMember() {
	return static_cast<HavokXtraCastMember *>(g_lingo->_state->me.u.obj);
}

// Reports an error, and returns nullptr, if the member is not initialized
static HavokWorldPtr getWorld() {
	if (!getMember()->_world)
		g_lingo->lingoError("Invalid parameter");
	return getMember()->_world;
}

static void m_initialize(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	if (nargs < 3) {
		g_lingo->lingoError("Three parameters expected");
	} else if (Shockwave3DXtraCastMember *models = getWorldMember(args[0])) {
		if (isNumber(args[1]) && isNumber(args[2]))
			getMember()->initialize(models->_world, args[1].asFloat(), args[2].asFloat());
		else
			g_lingo->lingoError("Floating point number expected");
	}
	g_lingo->pushVoid();
}

static void m_shutdown(int nargs) {
	g_lingo->dropStack(nargs);
	getMember()->shutdown();
	g_lingo->pushVoid();
}

static void m_reset(int nargs) {
	g_lingo->dropStack(nargs);
	if (const HavokWorldPtr world = getWorld())
		world->clear();
	g_lingo->pushVoid();
}

static void callScript(const Common::String &handler, const Datum &script, const Datum &arg) {
	g_lingo->push(script);
	g_lingo->push(arg);
	g_lingo->executeHandler(handler, 2);
}

static void m_step(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	g_lingo->pushVoid();
	if (!world)
		return;
	for (auto &it : args) {
		if (!isNumber(it)) {
			g_lingo->lingoError("Floating point number expected");
			return;
		}
	}
	HavokXtraCastMember *member = getMember();
	if (args.size() > 0)
		member->_timeStep = args[0].asFloat();
	if (args.size() > 1)
		member->_subSteps = args[1].asInt();

	const int count = member->_subSteps;
	const float time = member->_timeStep;
	if (count <= 0 || time <= 0)
		return;
	world->collisions.clear();
	Common::Array<HavokInterest> called;
	Common::Array<HavokCollision> details;
	for (int i = 0; i < count; i++) {
		world->step(time / count);
		world->time += time / count;
		world->addCollisions(called, details);
		// The handlers can do anything, also end this world
		const Common::Array<HavokCallback> callbacks = world->stepCallbacks;
		for (auto &it : callbacks)
			callScript(it.handler, it.script, Datum(world->time));
	}
	for (auto &it : world->_bodies)
		if (!it->isFixed)
			it->updateModel(*world->models);
	for (uint i = 0; i < called.size(); i++)
		callScript(called[i].handler, called[i].script, makeCollision(details[i]));
}

// makeMovableRigidBody(model [, mass] [, isConvex [, #box or #sphere]]), there is no mass for a fixed one
template<bool isFixed>
static void m_makeRigidBody(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const uint first = isFixed ? 1 : 2;
	Datum result;
	const HavokWorldPtr world = getWorld();
	if (!world) {
		g_lingo->pushVoid();
		return;
	}

	const Common::String name = args.empty() ? Common::String() : args[0].asString();
	const int node = W3DWorld::find(world->models->_nodes, name);
	const char *error = nullptr;
	if (args.size() < first)
		error = "Wrong number of parameters";
	else if (node < 0 || world->models->_nodes[node]->type != kW3DNodeModel)
		error = "Object expected";
	else if (world->findBody(name))
		error = "Invalid parameter";
	else if (!isFixed && args[1].asFloat() <= 0)
		error = "Value out of range";
	if (error) {
		g_lingo->lingoError("%s", error);
	} else if (world->models->getModelResource(*world->models->_nodes[node]) && world->models->getModelResource(*world->models->_nodes[node])->hasMeshDeform) {
		const bool isConvex = args.size() <= first || args[first].asInt() != 0;
		PhysicsShape::Type type = isConvex || !isFixed ? PhysicsShape::kConvex : PhysicsShape::kConcave;
		if (args.size() > first + 1)
			type = args[first + 1].asString().equalsIgnoreCase("sphere") ? PhysicsShape::kSphere : PhysicsShape::kBox;
		HavokBodyPtr body(new HavokBody());
		if (body->setModel(*world->models, world->models->_nodes[node], type)) {
			body->name = world->models->_nodes[node]->name;
			body->centerOfMass = Vec();	// Also if the shape is somewhere else
			body->isFixed = isFixed;
			body->mass = isFixed ? 0 : args[1].asFloat();
			body->friction = 0.5f;
			body->restitution = 0.2f;
			world->_bodies.push_back(body);
			result = Datum(new HavokBodyObject(world, body));
		}
	}
	g_lingo->push(result);
}

// The arguments are the name, the body, and another one or a point of the world
template<HavokActionType type>
static void m_makeAction(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	Datum result;
	if (!world) {
		g_lingo->pushVoid();
		return;
	}
	if (args.size() < (type == kHavokAngularDashpot ? 2u : 3u)) {
		g_lingo->lingoError("Wrong number of parameters");
		g_lingo->pushVoid();
		return;
	}

	HavokActionPtr action(new HavokAction());
	action->type = type;
	action->name = args[0].asString();
	action->bodies[0] = world->findBody(args[1].asString());
	bool isValid = action->bodies[0] && world->findAction(type, action->name) < 0;
	if (type == kHavokSpring)
		action->damping = 0.5f;
	if (args.size() > 2 && !getVector(args[2], action->points[1])) {
		action->bodies[1] = world->findBody(args[2].asString());
		isValid = isValid && action->bodies[1];
	}
	if (isValid) {
		world->actions.push_back(action);
		result = Datum(new HavokActionObject(world, action));
	} else {
		g_lingo->lingoError("Value out of range");
	}
	g_lingo->push(result);
}

template<HavokActionType type>
static void m_deleteAction(int nargs) {
	const Datum name = g_lingo->pop();
	if (const HavokWorldPtr world = getWorld()) {
		const int index = world->findAction(type, name.asString());
		if (index < 0)
			g_lingo->lingoError("Value out of range");
		else
			world->removeAction(index);
	}
	g_lingo->pushVoid();
}

static void m_deleteRigidBody(int nargs) {
	const Datum name = g_lingo->pop();
	if (const HavokWorldPtr world = getWorld()) {
		const HavokBodyPtr body = world->findBody(name.asString());
		if (!body)
			g_lingo->lingoError("Value out of range");
		for (uint i = 0; i < world->_bodies.size(); i++) {
			if (body && world->_bodies[i].get() == body.get()) {
				world->removeBody(i);
				break;
			}
		}
	}
	g_lingo->pushVoid();
}

static bool checkCount(const Common::Array<Datum> &args, uint count) {
	if (args.size() == count)
		return true;
	g_lingo->lingoError("Wrong number of parameters");
	return false;
}

// Gets the bodies with these names. Reports an error, and returns false, if there is none.
static bool getBodies(const HavokWorldPtr &world, const Common::Array<Datum> &args, HavokBodyPtr *bodies, uint count) {
	for (uint i = 0; i < count; i++) {
		bodies[i] = world->findBody(args[i].asString());
		if (!bodies[i]) {
			g_lingo->lingoError("Value out of range");
			return false;
		}
	}
	return true;
}

template<bool isEnabled>
static void m_setCollision(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	HavokBodyPtr bodies[2];
	if (world && getBodies(world, args, bodies, 2))
		world->setCollision(*bodies[0], *bodies[1], isEnabled);
	g_lingo->pushVoid();
}

template<bool isEnabled>
static void m_setAllCollisions(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	HavokBodyPtr body;
	if (world && getBodies(world, args, &body, 1))
		for (auto &it : world->_bodies)
			if (it.get() != body.get())
				world->setCollision(*body, *it, isEnabled);
	g_lingo->pushVoid();
}

// registerInterest(body, body or #all, frequency, threshold, handler, script)
static void m_registerInterest(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	HavokBodyPtr bodies[2];
	if (world && checkCount(args, 6) && getBodies(world, args, bodies, args[1].asString().equalsIgnoreCase("all") ? 1 : 2)) {
		HavokInterest interest;
		interest.name = args[0].asString();
		interest.other = args[1].asString();
		interest.frequency = args[2].asFloat();
		interest.threshold = args[3].asFloat();
		interest.handler = args[4].asString();
		interest.script = args[5];
		world->interests.push_back(interest);
	}
	g_lingo->pushVoid();
}

static void m_removeInterest(int nargs) {
	const Common::String name = g_lingo->pop().asString();
	if (const HavokWorldPtr world = getWorld())
		for (int i = world->interests.size() - 1; i >= 0; i--)
			if (world->interests[i].name.equalsIgnoreCase(name))
				world->interests.remove_at(i);
	g_lingo->pushVoid();
}

template<bool isRemoved>
static void m_setStepCallback(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	if (world && checkCount(args, 2)) {
		for (int i = world->stepCallbacks.size() - 1; i >= 0; i--)
			if (world->stepCallbacks[i].handler.equalsIgnoreCase(args[0].asString()) && world->stepCallbacks[i].script == args[1])
				world->stepCallbacks.remove_at(i);
		if (!isRemoved)
			world->stepCallbacks.push_back({ args[0].asString(), args[1] });
	}
	g_lingo->pushVoid();
}

// member.rigidBody("name") and so on. The result is VOID if there is none.
template<int prop>
static void m_find(int nargs) {
	const Datum name = g_lingo->pop();
	const HavokWorldPtr world = getMember()->_world;
	Datum result;
	if (!world) {
		// Nothing exists yet
	} else if (name.type != STRING) {
		g_lingo->lingoError("String expected");
	} else if (prop == kMemberBodies) {
		if (const HavokBodyPtr body = world->findBody(name.asString()))
			result = Datum(new HavokBodyObject(world, body));
	} else {
		const int index = world->findAction((HavokActionType)(prop - kMemberSprings), name.asString());
		if (index >= 0)
			result = Datum(new HavokActionObject(world, world->actions[index]));
	}
	g_lingo->push(result);
}

// member.rigidBody.count is count(member, #rigidBody)
static void m_count(int nargs) {
	const Datum list = getMember()->getProp(g_lingo->pop().asString());
	g_lingo->push(Datum(list.type == ARRAY ? (int)list.u.farr->arr.size() : 0));
}

// member.rigidBody[1] is getPropRef(member, #rigidBody, 1)
static void m_getElement(int nargs) {
	const int index = g_lingo->pop().asInt();
	const Datum list = getMember()->getProp(g_lingo->pop().asString());
	if (list.type == ARRAY && index >= 1 && index <= (int)list.u.farr->arr.size()) {
		g_lingo->push(list.u.farr->arr[index - 1]);
	} else {
		g_lingo->lingoError("Index out of range");
		g_lingo->pushVoid();
	}
}

static const MethodProto havokMemberMethods[] = {
	{ "angularDashpot",			m_find<kMemberAngularDashpots>,			1, 1, 850 },
	{ "count",					m_count,								1, 1, 850 },
	{ "deleteAngularDashpot",	m_deleteAction<kHavokAngularDashpot>,	1, 1, 850 },
	{ "deleteLinearDashpot",	m_deleteAction<kHavokLinearDashpot>,	1, 1, 850 },
	{ "deleteRigidBody",		m_deleteRigidBody,						1, 1, 850 },
	{ "deleteSpring",			m_deleteAction<kHavokSpring>,			1, 1, 850 },
	{ "disableAllCollisions",	m_setAllCollisions<false>,				1, 1, 850 },
	{ "disableCollision",		m_setCollision<false>,					2, 2, 850 },
	{ "enableAllCollisions",	m_setAllCollisions<true>,				1, 1, 850 },
	{ "enableCollision",		m_setCollision<true>,					2, 2, 850 },
	{ "getProp",				m_getElement,							2, 2, 850 },
	{ "getPropRef",				m_getElement,							2, 2, 850 },
	{ "initialize",				m_initialize,							-1, 0, 850 },
	{ "linearDashpot",			m_find<kMemberLinearDashpots>,			1, 1, 850 },
	{ "makeAngularDashpot",		m_makeAction<kHavokAngularDashpot>,		-1, 0, 850 },
	{ "makeFixedRigidBody",		m_makeRigidBody<true>,					-1, 0, 850 },
	{ "makeLinearDashpot",		m_makeAction<kHavokLinearDashpot>,		-1, 0, 850 },
	{ "makeMovableRigidBody",	m_makeRigidBody<false>,					-1, 0, 850 },
	{ "makeSpring",				m_makeAction<kHavokSpring>,				-1, 0, 850 },
	{ "registerInterest",		m_registerInterest,						-1, 0, 850 },
	{ "registerStepCallback",	m_setStepCallback<false>,				-1, 0, 850 },
	{ "removeInterest",			m_removeInterest,						1, 1, 850 },
	{ "removeStepCallback",		m_setStepCallback<true>,				-1, 0, 850 },
	{ "reset",					m_reset,								-1, 0, 850 },
	{ "rigidBody",				m_find<kMemberBodies>,					1, 1, 850 },
	{ "shutdown",				m_shutdown,								-1, 0, 850 },
	{ "spring",					m_find<kMemberSprings>,					1, 1, 850 },
	{ "step",					m_step,									0, 2, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol HavokXtraCastMember::getMethod(const Common::String &methodName) {
	const Symbol sym = findMethod(havokMemberMethods, methodName, this);
	return sym.type == VOIDSYM ? XtraCastMember::getMethod(methodName) : sym;
}

} // End of namespace Director
