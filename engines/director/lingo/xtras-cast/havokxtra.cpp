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
 * - Every member has its own bodies and its own scale, in Director there is only
 *   one world, and a second member which is initialized disturbs the first one.
 * - A body with a concave shape which can move has a convex one for other concave bodies.
 * - The angular momentum follows the rotation at once, not with the next step.
 * - It has no crashes: Director ends if the deactivationParameters or the
 *   dragParameters are set before initialize().
 *
 * The data of a member can be a HKE file, then initialize() makes its bodies. This was only
 * compared with Director for files made for the tests.
 *
 *************************************/

#include "director/director.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/lingo/xtras-cast/havokfile.h"
#include "director/lingo/xtras-cast/havokxtra.h"
#include "director/lingo/xtras-cast/physicsvalues.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"
#include "director/w3d/w3dphysics.h"

namespace Director {

using namespace PhysicsValues;

typedef Math::Vector3d Vec;

namespace {

// Moves a body to a place with its velocity
struct HavokCorrector {
	bool isEnabled = false;
	float threshold = 0, multiplier = 5, maxDistance = 0;
	int level = 2, maxTries = 6;
	bool hasTarget = false;
	Vec point;		// For the center of mass
	Math::Quaternion rotation;
};

struct HavokBody : public PhysicsBody {
	HavokCorrector corrector;

	// Where it was at the last tests whether it moves, for a short and a long time
	struct Rest {
		Vec position;
		Math::Quaternion rotation;
	};
	Rest rests[2];
	float reach = -1;	// The square of the half of its size, -1 before the first test
	int skippedTests = 0;
	bool isHidden = false;		// From a file, but there is no model for it
	bool hasNoCollisions = false;

	void wake();
	bool isResting(bool isShort, bool isLong, float scale);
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
	Common::String name, other;	// Without the other one it is for all
	float period, threshold;
	Common::String handler;		// Can be missing
	Datum script;
	double lastTime = 0;
};

struct HavokCollision {
	Common::String names[2];
	Vec point, normal;
	float speed;
};

} // End of anonymous namespace

struct HavokWorld : public PhysicsSpace {
	HavokWorld(HavokXtraCastMember *owner) : PhysicsSpace(kPhysicsExplicit), member(owner) {}

	HavokXtraCastMember *member;
	Common::SharedPtr<W3DWorld> models;
	Common::Array<HavokActionPtr> actions;
	Common::Array<HavokInterest> interests;
	Common::Array<HavokCollision> collisions;	// Of the last step() from Lingo
	struct Pair {
		const PhysicsBody *bodies[2];
		Pair(const PhysicsBody *a, const PhysicsBody *b) : bodies{ a, b } {}
	};
	Common::Array<Pair> disabledPairs;
	float time = 0;			// Its rounding decides when a body comes to rest
	double targetTime = 0;	// Where the last step() should have ended
	float lastTests[2] = { 0, 0 };		// For bodies at rest

	HavokBodyPtr findBody(const Common::String &name) const;
	Common::Array<HavokBodyPtr> getBodies() const;	// The ones Lingo knows
	int findAction(HavokActionType type, const Common::String &name) const;
	void addBody(const HavokBodyPtr &body);
	void addFile(const HavokFile &file);
	void removeBody(const PhysicsBodyPtr &body);
	void removeAction(uint index);
	void removeAll();
	void setCollision(const PhysicsBody &a, const PhysicsBody &b, bool isEnabled);
	void reportCollisions();
	void deactivate();

protected:
	bool canCollide(const PhysicsBody &a, const PhysicsBody &b) override;
	void applyActions(float step) override;
	void applyForces() override;
	void applyDrag();
	void applySpring(HavokAction &action);

private:
	void applyDashpot(HavokAction &action, float step);
	void applyCorrector(HavokBody &body);
	bool jump(HavokBody &body);
	void reportCollision(const Common::String *names, const Vec &point, const Vec &normal, float speed);
};

typedef Common::SharedPtr<HavokWorld> HavokWorldPtr;

Vec HavokAction::getPointVelocity(int i) const {
	if (!bodies[i])
		return Vec();
	return bodies[i]->linearVelocity + Vec::crossProduct(bodies[i]->angularVelocity, getPoint(i) - bodies[i]->getMassPoint());
}

HavokBodyPtr HavokWorld::findBody(const Common::String &name) const {
	for (auto &it : getBodies())
		if (it->name.equalsIgnoreCase(name))
			return it;
	return HavokBodyPtr();
}

Common::Array<HavokBodyPtr> HavokWorld::getBodies() const {
	Common::Array<HavokBodyPtr> result;
	for (auto &it : _bodies)
		if (!it.staticCast<HavokBody>()->isHidden)
			result.push_back(it.staticCast<HavokBody>());
	return result;
}

void HavokWorld::addBody(const HavokBodyPtr &body) {
	body->corrector.threshold = 0.1f / _scale;
	body->corrector.maxDistance = 1 / _scale;
	body->wake();
	_bodies.push_back(body);
}

static Vec rotated(const Math::Quaternion &rotation, Vec vector) {
	rotation.transform(vector);
	return vector;
}

static Common::SharedPtr<PhysicsShape> makeShape(const HavokFile &file, const HavokFile::Primitive &primitive, const Vec &offset) {
	const Vec center = primitive.translation * (1 / file.scale) + offset;
	Common::Array<Vec> points;
	if (primitive.type == HavokFile::Primitive::kSphere) {
		Common::SharedPtr<PhysicsShape> shape(new PhysicsShape(PhysicsShape::kSphere, points));
		shape->center = center;
		shape->radius = primitive.radius / file.scale;
		return shape;
	}

	if (primitive.type == HavokFile::Primitive::kPlane) {
		// shortcut: a box of 2 km, needs an own shape if a file has a larger world
		static const float kSize = 1000;
		const Vec normal = primitive.normal * (1 / primitive.normal.length());
		Vec x = Vec::crossProduct(normal, fabsf(normal.x()) < 0.7f ? Vec(1, 0, 0) : Vec(0, 1, 0));
		x.normalize();

		const Vec y = Vec::crossProduct(normal, x), middle = normal * primitive.distance;
		for (int i = 0; i < 8; i++)
			points.push_back(middle + (x * (i & 1 ? 1 : -1) + y * (i & 2 ? 1 : -1) - normal * (i & 4 ? 2 : 0)) * kSize);
	} else {
		const HavokFile::Geometry &geometry = file.geometries[primitive.geometry];
		for (uint index : geometry.triangles)
			points.push_back(geometry.points[index]);
	}

	for (auto &it : points)
		it = rotated(primitive.rotation, it) * (1 / file.scale) + center;

	return Common::SharedPtr<PhysicsShape>(new PhysicsShape(primitive.isConvex ? PhysicsShape::kConvex : PhysicsShape::kConcave, points));
}

// Points which show how far the shape reaches
static void addPoints(const PhysicsShape &shape, Common::Array<Vec> &points) {
	points.push_back(shape.vertices);
	if (shape.type == PhysicsShape::kSphere)
		for (int i = 0; i < 8; i++)
			points.push_back(shape.center + Vec(i & 1 ? 1 : -1, i & 2 ? 1 : -1, i & 4 ? 1 : -1) * shape.radius);
}

static void setShapes(HavokBody &body, const HavokFile &file, const HavokFile::Body &source) {
	Common::Array<Vec> centers;
	Common::Array<Math::Matrix3> inertias;
	Vec center;
	body.mass = 0;

	for (auto &it : source.primitives) {
		Vec partCenter;
		Math::Matrix3 inertia;
		makeShape(file, it, Vec())->getMassProperties(partCenter, inertia, true);

		centers.push_back(partCenter);
		inertias.push_back(inertia);
		center += partCenter * it.mass;
		body.mass += it.mass;
	}

	body.isFixed = body.mass <= 0;
	center = body.isFixed ? Vec() : center * (1 / body.mass);

	// The displacement moves the shape, not the center of mass
	const Vec displacement = source.displacement * (1 / file.scale), offset = displacement - center;
	Common::Array<Vec> points;
	Common::Array<Common::SharedPtr<PhysicsShape>> shapes;
	for (auto &it : source.primitives) {
		const Common::SharedPtr<PhysicsShape> shape = makeShape(file, it, offset);
		addPoints(*shape, points);
		if (!it.hasNoCollisions)
			shapes.push_back(shape);
	}

	body.hasNoCollisions = source.hasNoCollisions || shapes.empty();
	const bool isSimple = shapes.size() == 1 && source.primitives.size() == 1 && (body.isFixed || shapes[0]->type != PhysicsShape::kConcave);
	if (isSimple) {
		body.setShape(shapes[0]);
	} else {
		body.setShape(Common::SharedPtr<PhysicsShape>(new PhysicsShape(PhysicsShape::kConvex, points)));
		for (auto &it : shapes)
			body.addPart(it);
	}

	if (!body.isFixed) {
		Math::Matrix3 inertia;
		for (int i = 0; i < 3; i++) {
			for (int j = 0; j < 3; j++) {
				float sum = 0;
				for (uint k = 0; k < centers.size(); k++) {
					const Vec arm = centers[k] - center;
					const float share = source.primitives[k].mass / body.mass;
					sum += share * (inertias[k](i, j) + (i == j ? Vec::dotProduct(arm, arm) : 0) - arm.getValue(i) * arm.getValue(j));
				}

				inertia(i, j) = sum;
			}
		}

		body.setInertia(inertia);
	}

	body.centerOfMass = displacement;
	body.rotation = source.rotation;
	body.position = source.translation * (1 / file.scale) - rotated(body.rotation, offset);
}

void HavokWorld::addFile(const HavokFile &file) {
	_isRungeKutta = file.isRungeKutta;
	for (auto &it : file.bodies) {
		HavokBodyPtr body(new HavokBody());
		setShapes(*body, file, it);

		const int node = W3DWorld::find(models->_nodes, it.name);
		body->isHidden = node < 0 || models->_nodes[node]->type != kW3DNodeModel;
		if (!body->isHidden)
			body->model = models->_nodes[node];
		body->name = it.name;
		body->friction = it.friction;
		body->restitution = it.restitution;
		body->linearVelocity = it.linearVelocity * (1 / _scale);
		body->angularVelocity = it.angularVelocity;

		addBody(body);
		body->isActive = it.isActive && !body->isFixed;
		if (!body->isHidden && !body->isFixed)
			body->updateModel(*models);
	}

	auto find = [&](const Common::String &name) {
		for (auto &it : _bodies)
			if (it->name.equalsIgnoreCase(name))
				return it;

		return PhysicsBodyPtr();
	};

	for (auto &it : file.disabledPairs) {
		const PhysicsBodyPtr a = find(it.names[0]), b = find(it.names[1]);
		if (a && b)
			setCollision(*a, *b, false);
	}

	for (auto &it : file.actions) {
		static const HavokActionType types[] = { kHavokSpring, kHavokLinearDashpot, kHavokAngularDashpot };
		HavokActionPtr action(new HavokAction());
		action->type = types[it.type];
		action->name = it.name;

		for (int i = 0; i < 2; i++) {
			action->bodies[i] = find(it.bodies[i]);
			action->points[i] = it.points[i] * (1 / _scale);
			if (action->bodies[i])
				action->points[i] += action->bodies[i]->centerOfMass;
		}

		action->rotation = it.rotation;
		action->strength = it.strength;
		action->damping = it.damping;
		action->restLength = it.restLength / _scale;
		action->onCompression = it.onCompression;
		action->onExtension = it.onExtension;

		if (action->bodies[0])
			actions.push_back(action);
	}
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

void HavokWorld::removeBody(const PhysicsBodyPtr &body) {
	body->isRemoved = true;
	for (int i = _bodies.size() - 1; i >= 0; i--)
		if (_bodies[i] == body)
			_bodies.remove_at(i);
	for (auto &it : actions)
		for (int i = 0; i < 2; i++)
			if (it->bodies[i] == body)
				it->bodies[i].reset();
	for (int i = interests.size() - 1; i >= 0; i--)
		if (interests[i].name.equalsIgnoreCase(body->name) || interests[i].other.equalsIgnoreCase(body->name))
			interests.remove_at(i);
	for (int i = disabledPairs.size() - 1; i >= 0; i--)
		if (disabledPairs[i].bodies[0] == body.get() || disabledPairs[i].bodies[1] == body.get())
			disabledPairs.remove_at(i);

	removeContacts();	// They may be of this body
}

// Lingo may still have some of it
void HavokWorld::removeAll() {
	while (!actions.empty())
		removeAction(actions.size() - 1);
	while (!_bodies.empty())
		removeBody(PhysicsBodyPtr(_bodies.back()));
}

void HavokWorld::setCollision(const PhysicsBody &a, const PhysicsBody &b, bool isEnabled) {
	for (int i = disabledPairs.size() - 1; i >= 0; i--)
		if ((disabledPairs[i].bodies[0] == &a && disabledPairs[i].bodies[1] == &b) || (disabledPairs[i].bodies[0] == &b && disabledPairs[i].bodies[1] == &a))
			disabledPairs.remove_at(i);
	if (!isEnabled)
		disabledPairs.push_back(Pair(&a, &b));
}

bool HavokWorld::canCollide(const PhysicsBody &a, const PhysicsBody &b) {
	if (static_cast<const HavokBody &>(a).hasNoCollisions || static_cast<const HavokBody &>(b).hasNoCollisions)
		return false;
	for (auto &it : disabledPairs)
		if ((it.bodies[0] == &a && it.bodies[1] == &b) || (it.bodies[0] == &b && it.bodies[1] == &a))
			return false;
	return true;
}

// What Lingo does with a body
void HavokBody::wake() {
	if (isFixed)
		return;
	activate();
	skippedTests = 5;
}

static bool isMoving(const PhysicsBodyPtr &body) {
	return body && body->canMove() && body->isActive;
}

static double exactDot(const Vec &a, const Vec &b) {
	const double yz = (double)a.z() * b.z() + (double)a.y() * b.y();
	return yz + (double)a.x() * b.x();
}

// Neither a fixed nor a pinned one
static bool isFree(const PhysicsBodyPtr &body) {
	return body && !body->isFixed && !body->isPinned;
}

// The angle and the axis from a rotation to another one
static Vec getTurn(const Math::Quaternion &from, const Math::Quaternion &to) {
	const Math::Quaternion missing = to * from.inverse();
	const Vec turn(missing.x(), missing.y(), missing.z());
	const float length = turn.length();
	float angle = 2 * atan2f(length, missing.w());
	if (angle > (float)M_PI)
		angle -= 2 * (float)M_PI;
	return length > 0 ? turn * (angle / length) : Vec();
}

void HavokWorld::applyDashpot(HavokAction &action, float step) {
	const PhysicsBodyPtr &a = action.bodies[0], &b = action.bodies[1];
	const bool isLinear = action.type == kHavokLinearDashpot;

	// A point of the world keeps the body awake
	if (!a || action.strength == 0 || !(isMoving(a) || isMoving(b) || (isLinear && !b)))
		return;

	a->activate();
	if (b)
		b->activate();

	if (isLinear) {
		const Vec distance = action.getPoint(0) - action.getPoint(1);
		const Vec velocity = a->linearVelocity - (b ? b->linearVelocity : Vec());
		const Vec impulse = (distance * action.strength + velocity * action.damping) * (-151 * step);
		for (int i = 0; i < 2; i++) {
			if (isFree(action.bodies[i])) {
				action.bodies[i]->applyImpulse(i ? -impulse : impulse, action.getPoint(i));
				action.bodies[i]->linearVelocity *= 0.999f;
				action.bodies[i]->angularVelocity *= 0.999f;
			}
		}
	} else {
		const Vec turn = getTurn(a->rotation, b ? Math::Quaternion(b->rotation * action.rotation) : action.rotation);
		const Vec velocity = a->angularVelocity - (b ? b->angularVelocity : Vec());
		const Vec impulse = (turn * action.strength - velocity * action.damping) * (200 * step / (_scale * _scale));
		for (int i = 0; i < 2; i++)
			if (isFree(action.bodies[i]))
				action.bodies[i]->applyAngularImpulse(i ? -impulse : impulse);
	}
}

// If it is too far away, the body is put to the first free place on the way back
bool HavokWorld::jump(HavokBody &body) {
	const HavokCorrector &corrector = body.corrector;
	const Vec distance = corrector.point - body.getMassPoint();
	for (int i = 0; i < corrector.maxTries; i++) {
		// With more than two tries the rotation of the later ones goes too far back
		const Math::Quaternion rotation = i == 0 ? corrector.rotation : body.rotation.slerpQuat(corrector.rotation, 1 - i * (corrector.maxTries - 1));
		const Vec position = corrector.point - distance * ((float)i / corrector.maxTries) - rotated(rotation, body.centerOfMass);
		if (!isBlocked(body, position, rotation)) {
			body.position = position;
			body.rotation = rotation;
			return true;
		}
	}

	return false;
}

void HavokWorld::applyCorrector(HavokBody &body) {
	HavokCorrector &corrector = body.corrector;
	if (!corrector.isEnabled || !corrector.hasTarget)
		return;

	Vec distance = corrector.point - body.getMassPoint();
	if (distance.length() <= corrector.maxDistance) {
		distance *= corrector.multiplier;
		body.linearVelocity = distance;
		const Vec turn = getTurn(body.rotation, corrector.rotation);
		body.angularVelocity = turn.length() > 0.001f ? turn * corrector.multiplier : Vec();
	} else {
		jump(body);
	}

	// Here it is the new speed which is compared with the threshold, as in Director
	if (distance.length() < corrector.threshold && corrector.level != 0) {
		corrector.hasTarget = false;
		if (corrector.level == 2)
			body.linearVelocity = body.angularVelocity = Vec();
	}
}

static void callScript(const Common::String &handler, const Datum &script, const Datum &arg) {
	g_lingo->push(script);
	g_lingo->push(arg);
	g_lingo->executeHandler(handler, 2);
}

void HavokWorld::applyActions(float step) {
	applyDrag();

	// The handlers can do anything, also end this world
	const Common::Array<HavokCallback> callbacks = member->_stepCallbacks;
	for (auto &it : callbacks)
		if (!member->_isEnding)
			callScript(it.handler, it.script, Datum(time + step));

	for (uint i = 0; i < actions.size(); i++) {
		if (actions[i]->type == kHavokSpring)
			applySpring(*actions[i]);
		else
			applyDashpot(*actions[i], step);
	}

	for (auto &it : _bodies)
		applyCorrector(*it.staticCast<HavokBody>());
}

void HavokWorld::applyForces() {
	applyDrag();
	for (auto &it : actions)
		if (it->type == kHavokSpring)
			applySpring(*it);
}

void HavokWorld::applyDrag() {
	if (!member->_hasDrag)
		return;

	for (auto &body : _bodies) {
		if (!isMoving(body))
			continue;
		body->force -= body->linearVelocity * member->_drag[0];
		body->torque -= body->angularVelocity * (member->_drag[1] / (_scale * _scale));
	}
}

void HavokWorld::applySpring(HavokAction &action) {
	if (action.strength == 0 || !action.bodies[0])
		return;

	const Vec offset = action.getPoint(1) - action.getPoint(0);
	const float length = offset.length();
	if (length == 0 || (length < action.restLength && !action.onCompression) || (length > action.restLength && !action.onExtension))
		return;

	const Vec direction = offset * (1 / length);
	const float speed = Vec::dotProduct(action.getPointVelocity(0) - action.getPointVelocity(1), direction);
	const Vec force = direction * ((length - action.restLength) * action.strength - speed * action.damping);
	for (int i = 0; i < 2; i++) {
		if (!action.bodies[i] || action.bodies[i]->isFixed)
			continue;

		action.bodies[i]->activate();
		action.bodies[i]->force += i ? -force : force;
		action.bodies[i]->torque += Vec::crossProduct(action.getPoint(i) - action.bodies[i]->getMassPoint(), i ? -force : force);
	}
}

// Whether it has not moved since the last test. All limits are in meters.
bool HavokBody::isResting(bool isShort, bool isLong, float scale) {
	const Rest now = { position, rotation };
	if (reach < 0) {
		updateWorld();
		reach = (bounds.high - bounds.low).getSquareMagnitude() * 0.25f * scale * scale;
		rests[0] = rests[1] = now;
		return false;
	}

	if (skippedTests > 0) {
		skippedTests--;
		return false;
	}

	static const float limits[2] = { 0.0001f, 0.01f }, turnLimits[2] = { 0.000025f, 0.04f };
	for (int i = 0; i < 2; i++) {
		if (!(i ? isLong : isShort))
			continue;

		const Math::Quaternion turn = rests[i].rotation - rotation;
		if ((rests[i].position - position).getSquareMagnitude() * scale * scale < limits[i] && turn.dotProduct(turn) * reach < turnLimits[i])
			return true;

		rests[i] = now;
	}

	return false;
}

// Once for each step() from Lingo
void HavokWorld::deactivate() {
	bool isTime[2];
	for (int i = 0; i < 2; i++) {
		isTime[i] = member->_deactivation[i] > 0 && (double)time - lastTests[i] > 1 / member->_deactivation[i];
		if (isTime[i])
			lastTests[i] = time;
	}

	if (!isTime[0] && !isTime[1])
		return;
	for (auto &it : _bodies)
		if (!it->isFixed && it->isActive && it.staticCast<HavokBody>()->isResting(isTime[0], isTime[1], _scale))
			it->isActive = false;	// It keeps its velocity for the next time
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

// All interests in the two bodies are told about it
void HavokWorld::reportCollision(const Common::String *names, const Vec &point, const Vec &normal, float speed) {
	const Common::Array<HavokInterest> called = interests;
	float unit = 1;
	for (auto &it : called) {
		if (member->_isEnding)
			return;

		const bool isAll = it.other.empty();
		bool isWanted = false;
		for (int i = 0; i < 2; i++)
			isWanted |= it.name.equalsIgnoreCase(names[i]) && (isAll || it.other.equalsIgnoreCase(names[1 - i]));
		if (!isWanted)
			continue;

		// Director converts the same point again for each of them
		const HavokCollision collision = { { it.name, isAll ? names[1] : it.other }, point * unit, normal, speed };
		unit /= _scale;
		collisions.push_back(collision);
		if (!it.handler.empty())
			callScript(it.handler, it.script, makeCollision(collision));
	}
}

// Of the last part of a step
void HavokWorld::reportCollisions() {
	struct Event {
		Common::String names[2];
		Vec point, normal;
		float speed;
	};

	Common::Array<Event> events;
	for (auto &contact : _contacts) {
		const float speed = contact.speed * _scale;
		int first = -1;
		for (int i = 0; i < 2 && first < 0; i++) {
			const Common::String &name = contact.bodies[i]->name, &other = contact.bodies[1 - i]->name;
			for (auto &it : interests) {
				if (!it.name.equalsIgnoreCase(name) || !(it.other.empty() || it.other.equalsIgnoreCase(other)) || speed < it.threshold)
					continue;

				const double passed = targetTime - it.lastTime;
				if (i ? passed > it.period : passed >= it.period) {
					it.lastTime = targetTime;
					first = i;
					break;
				}
			}
		}

		if (first >= 0)
			events.push_back({ { contact.bodies[first]->name, contact.bodies[1 - first]->name }, contact.point, first ? -contact.normal : contact.normal, speed });
	}

	for (auto &it : events)
		reportCollision(it.names, it.point, it.normal, it.speed);
}

// Lingo

// The smallest mass, tolerance and so on
static const float kSmallestValue = 0.0001f;

static const char *const havokBodyProps[] = {
	"name", "position", "rotation", "mass", "restitution", "friction", "active", "pinned", "linearVelocity", "angularVelocity",
	"linearMomentum", "angularMomentum", "force", "torque", "centerOfMass", "corrector", nullptr
};
enum {
	kHavokName, kHavokPosition, kHavokRotation, kHavokMass, kHavokRestitution, kHavokFriction, kHavokActive, kHavokPinned, kHavokLinearVelocity, kHavokAngularVelocity,
	kHavokLinearMomentum, kHavokAngularMomentum, kHavokForce, kHavokTorque, kHavokCenterOfMass, kHavokCorrectorProp
};

static const char *const havokCorrectorProps[] = { "enabled", "threshold", "multiplier", "level", "maxTries", "maxDistance", nullptr };
enum {
	kCorrectorEnabled, kCorrectorThreshold, kCorrectorMultiplier, kCorrectorLevel, kCorrectorMaxTries, kCorrectorMaxDistance
};

// These report an error and return false for other types

static bool fail(const char *error) {
	g_lingo->lingoError("%s", error);
	return false;
}

static bool checkInt(const Datum &value, int &result) {
	if (!isNumber(value))
		return fail("Integer expected");
	result = value.type == INT ? value.u.i : (int)roundf(value.asFloat());
	return true;
}

template<class T>
static bool checkFloat(const Datum &value, T &result) {
	if (!isNumber(value))
		return fail("Floating point number expected");
	result = value.asFloat();
	return true;
}

static bool checkString(const Datum &value, Common::String &result) {
	if (value.type != STRING)
		return fail("String expected");
	result = value.asString();
	return true;
}

static bool checkSymbol(const Datum &value, Common::String &result) {
	if (value.type != SYMBOL)
		return fail("Symbol expected");
	result = *value.u.s;
	return true;
}

// A list with an axis, which does not have to be normalized, and an angle
// The angle is never more than 180 degrees
// Without a rotation there is no axis, which only the ones of bodies look for
static Datum makeTurn(const Math::Quaternion &rotation, bool isBody = true) {
	const double w = rotation.w();
	double angle = 2 * acos(fabs(w)) * 180.0 / (float)M_PI;
	Vec axis(1, 0, 0);
	if (isBody && angle <= 0.001f) {
		angle = 0;
	} else {
		const double scale = (w < 0 ? -1 : 1) / sqrt(1 - w * w);
		axis = Vec(scale * rotation.x(), scale * rotation.y(), scale * rotation.z());
		const double length = sqrt(exactDot(axis, axis));
		if (length > 0)
			axis = Vec(1 / length * axis.x(), 1 / length * axis.y(), 1 / length * axis.z());
	}

	Datum result = makeList();
	result.u.farr->arr.push_back(makeVector(axis));
	result.u.farr->arr.push_back(Datum(angle));

	return result;
}

static bool checkRotation(const Datum &value, Math::Quaternion &rotation) {
	if (value.type != ARRAY)
		return fail("Wrong type");

	const Common::Array<Datum> &list = value.u.farr->arr;
	Vec axis;
	double angle;

	if (list.empty())
		return fail("Value out of range");
	if (!checkVector(list[0], axis))
		return false;
	if (list.size() < 2)
		return fail("Value out of range");
	if (!checkFloat(list[1], angle))
		return false;

	rotation = getHavokRotation(axis, (double)(float)M_PI * (1 / 180.0f) * angle);

	return true;
}

// object.vector[1] is getProp(object, #vector, 1), and so on for the elements of a list
static void m_getElementOf(int nargs) {
	const int index = g_lingo->pop().asInt();
	const Common::String name = g_lingo->pop().asString();
	AbstractObject *me = g_lingo->_state->me.u.obj;
	Datum result;
	if (!me->hasProp(name)) {
		fail("Property not found");
	} else {
		const Datum value = me->getProp(name);
		if (const VectorObject *vector = LingoValues::toVector(value)) {
			if (index >= 1 && index <= 3)
				result = Datum(vector->_vector.getValue(index - 1));
			else
				fail("Index out of range");
		} else if (value.type == ARRAY && index >= 1 && index <= (int)value.u.farr->arr.size()) {
			result = value.u.farr->arr[index - 1];
		} else {
			fail("Index out of range");
		}
	}

	g_lingo->push(result);
}

static void m_setElementOf(int nargs) {
	const Datum element = g_lingo->pop();
	const int index = g_lingo->pop().asInt();
	const Common::String name = g_lingo->pop().asString();
	AbstractObject *me = g_lingo->_state->me.u.obj;
	const Datum value = me->hasProp(name) ? me->getProp(name) : Datum();
	Vec vector;
	float number;
	if (getVector(value, vector)) {
		if (index < 1 || index > 3) {
			fail("Index out of range");
		} else if (checkFloat(element, number)) {
			vector.setValue(index - 1, number);
			me->setProp(name, makeVector(vector));
		}
	} else if (value.type == ARRAY && index >= 1 && index <= (int)value.u.farr->arr.size()) {
		value.u.farr->arr[index - 1] = element;
		me->setProp(name, value);
	} else {
		fail("Index out of range");
	}

	g_lingo->pushVoid();
}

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
	const HavokBody &body = *_body;
	if (_isCorrector) {
		switch (findName(havokCorrectorProps, propName)) {
		case kCorrectorEnabled:
			return Datum(body.corrector.isEnabled);
		case kCorrectorThreshold:
			return Datum(body.corrector.threshold);
		case kCorrectorMultiplier:
			return Datum(body.corrector.multiplier);
		case kCorrectorLevel:
			return Datum(body.corrector.level);
		case kCorrectorMaxTries:
			return Datum(body.corrector.maxTries);
		default:
			return Datum(body.corrector.maxDistance);
		}
	}

	const float unit = _world->_scale * _world->_scale;
	switch (findName(havokBodyProps, propName)) {
	case kHavokName:
		return Datum(body.name);
	case kHavokPosition:
		return makeVector(body.position);
	case kHavokRotation:
		return makeTurn(body.rotation);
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
	HavokBody &body = *_body;
	Vec vector;
	float number;
	int integer;
	if (_isCorrector) {
		HavokCorrector &corrector = body.corrector;
		const int prop = findName(havokCorrectorProps, propName);
		if (prop == kCorrectorEnabled || prop == kCorrectorLevel || prop == kCorrectorMaxTries) {
			if (!checkInt(value, integer))
				return;

			if ((prop == kCorrectorLevel && (integer < 0 || integer > 3)) || (prop == kCorrectorMaxTries && integer < 1)) {
				fail("Value out of range");
			} else if (prop == kCorrectorEnabled) {
				if (integer == 0)
					corrector.hasTarget = false;
				if (integer == 0 || integer == 1)
					corrector.isEnabled = integer == 1;
			} else {
				(prop == kCorrectorLevel ? corrector.level : corrector.maxTries) = integer;
			}
		} else if (checkFloat(value, number)) {
			if (number < kSmallestValue)
				fail("Value out of range");
			else
				(prop == kCorrectorThreshold ? corrector.threshold : (prop == kCorrectorMultiplier ? corrector.multiplier : corrector.maxDistance)) = number;
		}

		return;
	}

	const int prop = findName(havokBodyProps, propName);
	switch (prop) {
	case kHavokPosition:
		if (checkVector(value, vector) && !body.isFixed)
			body.position = vector;
		break;

	case kHavokRotation: {
		Math::Quaternion rotation;
		if (value.type != ARRAY)
			fail("Value out of range");
		else if (checkRotation(value, rotation) && !body.isFixed)
			body.rotation = rotation;
		break;
	}

	case kHavokMass:
	case kHavokRestitution:
	case kHavokFriction:
		if (!checkFloat(value, number))
			return;

		if (number < 0 || (prop == kHavokMass && (number < kSmallestValue || body.isFixed)))
			fail("Value out of range");
		else
			(prop == kHavokMass ? body.mass : (prop == kHavokFriction ? body.friction : body.restitution)) = number;
		break;
	case kHavokActive:
		if (!checkInt(value, integer) || body.isFixed)
			return;

		if (integer == 1)
			body.wake();
		else
			body.isActive = false;	// It goes on with the same velocity later
		break;
	case kHavokPinned:
		// It moves again once it gets a velocity
		if (!checkInt(value, integer) || body.isFixed)
			return;

		body.stop();
		body.isPinned = integer == 1;
		if (body.isPinned)
			body.isActive = false;
		else
			body.wake();
		break;
	case kHavokLinearVelocity:
	case kHavokAngularVelocity:
	case kHavokLinearMomentum:
	case kHavokAngularMomentum:
		if (!checkVector(value, vector))
			return;

		if (prop == kHavokLinearVelocity)
			body.linearVelocity = vector;
		else if (prop == kHavokAngularVelocity)
			body.angularVelocity = vector;
		else if (prop == kHavokLinearMomentum && !body.isFixed)
			body.linearVelocity = vector * (1 / body.mass);
		else if (prop == kHavokAngularMomentum)
			body.setAngularMomentum(vector * (1 / (_world->_scale * _world->_scale)));

		body.wake();
		break;

	default:	// See shiftCenterOfMass() for the centerOfMass
		fail("Access not supported");
		break;
	}
}

static HavokBodyObject *getBodyObject() {
	return static_cast<HavokBodyObject *>(g_lingo->_state->me.u.obj);
}

// The vectors which all methods of a body start with. Reports an error, and returns nullptr, if they are missing.
static HavokBody *getBodyVectors(int nargs, int count, Common::Array<Datum> &args, Vec *vectors) {
	args = LingoValues::popArgs(nargs);
	if (nargs != count) {
		fail(count == 1 ? "One parameter expected" : "Two parameters expected");
		return nullptr;
	}
	for (int i = 0; i < count; i++)
		if (!checkVector(args[i], vectors[i]))
			return nullptr;
	HavokBody *body = getBodyObject()->_body.get();

	return body;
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
	const float scale = getBodyObject()->_world->_scale;

	if (body) {
		// A fixed body keeps the force, but an impulse stops it
		if (!body->isFixed)
			body->wake();
		else if (type == kPushAngularImpulse)
			body->angularVelocity = Vec();
		else if (type == kPushImpulse || type == kPushImpulseAtPoint)
			body->linearVelocity = Vec();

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
	HavokBody *body = getBodyVectors(nargs, 1, args, &offset);
	if (body && !body->isFixed)
		body->centerOfMass += offset;
	g_lingo->pushVoid();
}

// attemptMoveTo() returns whether there was nothing in the way, interpolatingMoveTo() how far it went
template<bool isInterpolating>
static void m_moveTo(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	HavokBody &body = *getBodyObject()->_body;
	PhysicsSpace &world = *getBodyObject()->_world;
	Vec position;
	Math::Quaternion rotation;

	if (nargs != 2)
		fail("Two parameters expected");
	if (nargs != 2 || (!body.isFixed && (!checkVector(args[0], position) || !checkRotation(args[1], rotation)))) {
		g_lingo->pushVoid();
		return;
	}

	const Vec from = body.position;
	const Math::Quaternion fromRotation = body.rotation;
	float part = 0;
	if (!body.isFixed) {
		if (!world.isBlocked(body, position, rotation)) {
			part = 1;
		} else if (isInterpolating) {
			float step = 0.5f;
			for (int i = 0; i < 9; i++, step *= 0.5f)
				if (!world.isBlocked(body, from + (position - from) * (part + step), fromRotation.slerpQuat(rotation, part + step)))
					part += step;
		}
	}

	// A pinned one only has the result
	if (part > 0 && !body.isPinned) {
		body.position = part == 1 ? position : from + (position - from) * part;
		body.rotation = part == 1 ? rotation : fromRotation.slerpQuat(rotation, part);
	}

	g_lingo->push(isInterpolating ? Datum(part) : Datum(part == 1));
}

// correctorMoveTo(position, rotation [, linearVelocity, angularVelocity [, ...]]). The step() moves
// it. Director does not use the velocities it should have at the end, and nothing else after them.
static void m_correctorMoveTo(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	HavokBody &body = *getBodyObject()->_body;
	Vec position, vector;
	Math::Quaternion rotation;
	if (!body.corrector.isEnabled) {
		g_lingo->push(Datum(0.0));
		return;
	}

	bool isValid = nargs == 2 || nargs == 4 || nargs == 6;
	if (!isValid)
		fail("Wrong number of parameters");

	isValid = isValid && checkVector(args[0], position) && checkRotation(args[1], rotation);
	for (int i = 2; i < nargs && isValid; i++)
		isValid = checkVector(args[i], vector);
	if (!isValid) {
		g_lingo->pushVoid();
		return;
	}

	body.corrector.point = position + rotated(rotation, body.centerOfMass);
	body.corrector.rotation = rotation;
	body.corrector.hasTarget = true;
	body.wake();
	g_lingo->push(Datum(1.0));
}

static const MethodProto havokBodyMethods[] = {
	{ "applyAngularImpulse",	m_push<kPushAngularImpulse>,		-1, 0, 850 },
	{ "applyForce",				m_push<kPushForce>,					-1, 0, 850 },
	{ "applyForceAtPoint",		m_push<kPushForceAtPoint>,			-1, 0, 850 },
	{ "applyImpulse",			m_push<kPushImpulse>,				-1, 0, 850 },
	{ "applyImpulseAtPoint",	m_push<kPushImpulseAtPoint>,		-1, 0, 850 },
	{ "applyTorque",			m_push<kPushTorque>,				-1, 0, 850 },
	{ "attemptMoveTo",			m_moveTo<false>,					-1, 0, 850 },
	{ "correctorMoveTo",		m_correctorMoveTo,					-1, 0, 850 },
	{ "getProp",				m_getElementOf,						2, 2, 850 },
	{ "getPropRef",				m_getElementOf,						2, 2, 850 },
	{ "interpolatingMoveTo",	m_moveTo<true>,						-1, 0, 850 },
	{ "setProp",				m_setElementOf,						3, 3, 850 },
	{ "shiftCenterOfMass",		m_shiftCenterOfMass,				-1, 0, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol HavokBodyObject::getMethod(const Common::String &methodName) {
	return _isCorrector || _body->isRemoved ? Symbol() : findMethod(havokBodyMethods, methodName, this);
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
		// For a spring Director adds the center of mass of the wrong body
		if (_action->type == kHavokSpring && _action->bodies[0] && _action->bodies[1])
			return makeVector(_action->points[1] + _action->bodies[0]->centerOfMass - _action->bodies[1]->centerOfMass);

		return makeVector(_action->points[1]);
	case kActionStrength:
	case kActionElasticity:
		return Datum(_action->strength);
	case kActionRotation:	// Director has no numbers in it as long as it was not set
		return makeTurn(_action->rotation, false);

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
	const int prop = findName(havokActionProps, propName);
	float number;
	int integer;

	switch (prop) {
	case kActionPointA:
	case kActionPointB:
		checkVector(value, _action->points[prop - kActionPointA]);
		break;

	case kActionRotation:
		checkRotation(value, _action->rotation);
		break;

	case kActionDamping:
	case kActionStrength:
	case kActionElasticity:
	case kActionRestLength:
		if (!checkFloat(value, number))
			return;

		if (prop == kActionRestLength && number < 0)
			fail("Value out of range");
		else
			(prop == kActionDamping ? _action->damping : (prop == kActionRestLength ? _action->restLength : _action->strength)) = number;
		break;
	case kActionOnCompression:
	case kActionOnExtension:
		if (checkInt(value, integer))
			(prop == kActionOnCompression ? _action->onCompression : _action->onExtension) = integer == 1;
		break;
	default:
		fail("Access not supported");
		break;
	}
}

// The name of the body, or #none
template<int index>
static void m_getRigidBody(int nargs) {
	g_lingo->dropStack(nargs);
	const HavokActionObject *me = static_cast<HavokActionObject *>(g_lingo->_state->me.u.obj);
	if (nargs != 0) {
		fail("One parameter expected");
		g_lingo->pushVoid();
	} else {
		g_lingo->push(me->_action->bodies[index] ? Datum(me->_action->bodies[index]->name) : makeSymbol("none"));
	}
}

template<int index>
static void m_setRigidBody(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	HavokActionObject *me = static_cast<HavokActionObject *>(g_lingo->_state->me.u.obj);
	Common::String name;
	if (nargs != 1) {
		fail("One parameter expected");
	} else if (index == 1 && args[0].type == SYMBOL) {
		if (args[0].u.s->equalsIgnoreCase("none"))
			me->_action->bodies[1].reset();
		else
			fail("Value out of range");
	} else if (checkString(args[0], name)) {
		if (const HavokBodyPtr body = me->_world->findBody(name))
			me->_action->bodies[index] = body;
		else
			fail("Value out of range");
	}

	g_lingo->pushVoid();
}

static const MethodProto havokActionMethods[] = {
	{ "getProp",		m_getElementOf,		2, 2, 850 },
	{ "getPropRef",		m_getElementOf,		2, 2, 850 },
	{ "getRigidBodyA",	m_getRigidBody<0>,	-1, 0, 850 },
	{ "getRigidBodyB",	m_getRigidBody<1>,	-1, 0, 850 },
	{ "setProp",		m_setElementOf,		3, 3, 850 },
	{ "setRigidBodyA",	m_setRigidBody<0>,	-1, 0, 850 },
	{ "setRigidBodyB",	m_setRigidBody<1>,	-1, 0, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol HavokActionObject::getMethod(const Common::String &methodName) {
	return _action->isRemoved ? Symbol() : findMethod(havokActionMethods, methodName, this);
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
}

// The data has the size of the file, and whether there is one
bool HavokXtraCastMember::hasFile() const {
	return _xtraData.size() >= 8 && READ_LE_UINT32(&_xtraData[0]) != 0;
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

	case kMemberDrag:
		return makePair(_drag);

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
			for (auto &it : _world->getBodies())
				list.u.farr->arr.push_back(Datum(new HavokBodyObject(_world, it)));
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

static void setPair(const Datum &value, float *values) {
	float numbers[2];
	if (value.type != ARRAY || value.u.farr->arr.size() < 2)
		fail("Value out of range");
	else if (checkFloat(value.u.farr->arr[0], numbers[0]) && checkFloat(value.u.farr->arr[1], numbers[1]))
		for (int i = 0; i < 2; i++)
			values[i] = numbers[i];
}

void HavokXtraCastMember::setProp(const Common::String &propName, const Datum &value, bool force) {
	Vec vector;
	switch (findName(havokMemberProps, propName)) {
	case -1:
		XtraCastMember::setProp(propName, value, force);
		break;
	case kMemberTimeStep:
		checkFloat(value, _timeStep);
		break;
	case kMemberSubSteps:
		checkInt(value, _subSteps);
		break;
	case kMemberGravity:
		if (checkVector(value, vector) && _world)
			_world->_gravity = vector;
		break;
	case kMemberDeactivation:
		setPair(value, _deactivation);
		break;
	case kMemberDrag:
		setPair(value, _drag);
		break;
	default:
		fail("Access not supported");
		break;
	}
}

void HavokXtraCastMember::initialize(const Common::SharedPtr<W3DWorld> &models, float tolerance, float scale) {
	shutdown();
	_tolerance = tolerance;
	_scale = scale;
	_world = HavokWorldPtr(new HavokWorld(this));
	_world->models = models;
	_world->_tolerance = tolerance;
	_world->_scale = scale;
	_world->_gravity = Vec(0, 0, -9.81f / scale);
}

bool HavokXtraCastMember::initialize(const Common::SharedPtr<W3DWorld> &models) {
	HavokFile file;
	bool isRead = false;
	for (auto &it : _children) {
		if (it.tag != MKTAG('X', 'M', 'E', 'D') || !_cast->getArchive()->hasResource(it.tag, it.index))
			continue;

		Common::ScopedPtr<Common::SeekableReadStreamEndian> stream(_cast->getArchive()->getResource(it.tag, it.index));
		Common::Array<byte> data(stream->size());
		stream->read(data.data(), data.size());
		isRead = file.read(data);
		break;
	}

	if (!isRead) {
		warning("HavokXtraCastMember::initialize(): The HKE file of cast member %d is missing or damaged", _castId);
		return false;
	}

	initialize(models, file.tolerance / file.scale, file.scale);
	_world->_gravity = file.gravity * (1 / file.scale);

	if (file.hasDrag) {
		_hasDrag = true;
		for (int i = 0; i < 2; i++)
			_drag[i] = file.drag[i];
	}

	_world->addFile(file);

	return true;
}

void HavokXtraCastMember::shutdown() {
	if (_isStepping) {
		_isEnding = true;
		return;
	}

	if (!_world)
		return;

	_world->removeAll();
	_world.reset();
	_stepCallbacks.clear();
	_drag[0] = 0;
	_hasDrag = false;
}

void HavokXtraCastMember::reset() {
	const Common::SharedPtr<W3DWorld> models = _world->models;
	shutdown();
	if (_isEnding)
		return;

	if (hasFile())
		initialize(models);
	else
		initialize(models, _tolerance, _scale);
}

void HavokXtraCastMember::step() {
	const HavokWorldPtr world = _world;	// It may be replaced by a handler
	world->collisions.clear();
	world->targetTime += _timeStep;
	const float time = _subSteps > 0 ? ((float)world->targetTime - world->time) / _subSteps : 0;
	_isStepping = true;

	for (int i = _subSteps; i > 0; i--) {
		const float goal = world->time + time;
		if (goal <= world->time)
			break;

		world->step(goal - world->time);
		world->time = goal;
		world->reportCollisions();
	}

	world->deactivate();
	_isStepping = false;

	if (_isEnding) {
		_isEnding = false;
		shutdown();
		return;
	}

	for (auto &it : world->getBodies())
		if (!it->isFixed)
			it->updateModel(*world->models);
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
	const bool hasFile = getMember()->hasFile();
	float tolerance = 1, scale = 1;		// The ones of the file are used
	if (hasFile && nargs != 1) {
		fail("Wrong number of parameters");
	} else if (!hasFile && nargs != 3) {
		fail("Three parameters expected");
	} else if (args[0].type != CASTREF) {
		fail("Cast member expected");
	} else if (hasFile || (checkFloat(args[1], tolerance) && checkFloat(args[2], scale))) {
		Shockwave3DXtraCastMember *models = Shockwave3DXtraCastMember::from(g_director->getCurrentMovie()->getCastMember(args[0].asMemberID()));
		if (tolerance < kSmallestValue || scale < kSmallestValue) {
			fail("Value out of range");
		} else if (!models) {
			fail("Invalid parameter");
		} else {
			models->load();

			if (!hasFile)
				getMember()->initialize(models->_world, tolerance, scale);
			else if (!getMember()->initialize(models->_world))
				fail("Invalid parameter");
		}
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
	if (getWorld())
		getMember()->reset();
	g_lingo->pushVoid();
}

// step([timeStep [, subSteps]])
static void m_step(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	HavokXtraCastMember *member = getMember();
	bool isValid = (bool)getWorld();
	if (isValid && nargs > 2)
		isValid = fail("Wrong number of parameters");

	isValid = isValid && (nargs < 2 || checkInt(args[1], member->_subSteps)) && (nargs < 1 || checkFloat(args[0], member->_timeStep));
	if (isValid && !member->_isStepping)
		member->step();
	g_lingo->pushVoid();
}

// makeMovableRigidBody(model, mass [, isConvex [, #box or #sphere]]), there is no mass for a fixed one
template<bool isFixed>
static void m_makeRigidBody(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const uint first = isFixed ? 1 : 2;
	Common::String name, form;
	float mass = 0;
	int isConvex = 1;
	HavokWorldPtr world;
	bool isValid = args.size() >= first && args.size() <= first + 2;
	if (!isValid)
		fail("Wrong number of parameters");

	isValid = isValid && (world = getWorld()) && checkString(args[0], name) && (isFixed || checkFloat(args[1], mass));
	if (isValid && !isFixed && mass < kSmallestValue)
		isValid = fail("Value out of range");

	isValid = isValid && (args.size() <= first || checkInt(args[first], isConvex));
	PhysicsShape::Type type = isConvex || !isFixed ? PhysicsShape::kConvex : PhysicsShape::kConcave;
	if (isValid && args.size() == first + 2) {
		if (!isConvex)
			isValid = fail("Wrong number of parameters");
		isValid = isValid && checkSymbol(args[first + 1], form);
		if (isValid && !form.equalsIgnoreCase("box") && !form.equalsIgnoreCase("sphere"))
			isValid = fail("Value out of range");
		type = form.equalsIgnoreCase("sphere") ? PhysicsShape::kSphere : PhysicsShape::kBox;
	}

	if (isValid && world->findBody(name))
		isValid = fail("Invalid parameter");
	const int node = isValid ? W3DWorld::find(world->models->_nodes, name) : -1;
	if (isValid && (node < 0 || world->models->_nodes[node]->type != kW3DNodeModel))
		isValid = fail("Object expected");

	Datum result;
	const W3DModelResource *resource = isValid ? world->models->getModelResource(*world->models->_nodes[node]) : nullptr;
	if (resource && resource->hasMeshDeform) {
		HavokBodyPtr body(new HavokBody());
		if (!body->setModel(*world->models, world->models->_nodes[node], type)) {
			// It has no meshes
		} else if (isConvex && type != PhysicsShape::kSphere && body->shape->isFlat) {
			fail("Invalid parameter");
		} else {
			PhysicsBody part;
			if (!isFixed && !isConvex && part.setModel(*world->models, world->models->_nodes[node], PhysicsShape::kConcave)) {
				Vec center;
				Math::Matrix3 inertia;
				body->addPart(part.shape);

				if (part.shape->getMassProperties(center, inertia, true)) {
					body->centerOfMass = center;
					body->setInertia(inertia);
				}
			}

			if (type == PhysicsShape::kSphere)
				body->setHavokShape(*world->models, 1);
			body->name = world->models->_nodes[node]->name;
			if (isFixed)
				body->centerOfMass = Vec();

			body->isFixed = isFixed;
			body->mass = mass;
			body->friction = 0.5f;
			body->restitution = 0.2f;

			world->addBody(body);
			result = Datum(new HavokBodyObject(world, body));
		}
	}
	g_lingo->push(result);
}

// The arguments are the name, the body, and another one or a point of the world
template<HavokActionType type>
static void m_makeAction(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	HavokActionPtr action(new HavokAction());
	Common::String names[2];
	HavokWorldPtr world;
	bool isValid = nargs == 3 || (nargs == 2 && type == kHavokAngularDashpot);
	if (!isValid)
		fail("Wrong number of parameters");

	isValid = isValid && (world = getWorld()) && checkString(args[0], action->name);
	if (isValid && world->findAction(type, action->name) >= 0)
		isValid = fail("Invalid parameter");
	isValid = isValid && checkString(args[1], names[0]);

	if (isValid && nargs == 3 && (type == kHavokAngularDashpot || args[2].type == STRING)) {
		isValid = checkString(args[2], names[1]);
		if (isValid && !(action->bodies[1] = world->findBody(names[1])))
			isValid = fail("Value out of range");
	} else if (isValid && nargs == 3) {
		isValid = checkVector(args[2], action->points[1]);
	}

	if (isValid && (!(action->bodies[0] = world->findBody(names[0])) || action->bodies[0].get() == action->bodies[1].get()))
		isValid = fail("Value out of range");

	Datum result;
	if (isValid) {
		action->type = type;
		if (type == kHavokSpring) {
			action->damping = 0.5f;
			action->restLength = 1 / world->_scale;
		}

		for (int i = 0; i < 2; i++)
			if (action->bodies[i])
				action->points[i] = action->bodies[i]->centerOfMass;

		world->actions.push_back(action);
		result = Datum(new HavokActionObject(world, action));
	}
	g_lingo->push(result);
}

static bool checkCount(const Common::Array<Datum> &args, uint count) {
	return args.size() == count || fail(count == 1 ? "One parameter expected" : "Wrong number of parameters");
}

// The one with this name or number
template<HavokActionType type>
static void m_deleteAction(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	if (world && checkCount(args, 1)) {
		int index = args[0].type == STRING ? world->findAction(type, args[0].asString()) : -1;
		if (args[0].type == INT) {
			int number = args[0].u.i;
			for (uint i = 0; i < world->actions.size() && number > 0; i++)
				if (world->actions[i]->type == type && --number == 0)
					index = i;
		}

		if (index < 0)
			fail("Value out of range");
		else
			world->removeAction(index);
	}
	g_lingo->pushVoid();
}

static void m_deleteRigidBody(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	if (world && checkCount(args, 1)) {
		const Common::Array<HavokBodyPtr> bodies = world->getBodies();
		HavokBodyPtr body;
		if (args[0].type == STRING)
			body = world->findBody(args[0].asString());
		else if (args[0].type == INT && args[0].u.i > 0 && args[0].u.i <= (int)bodies.size())
			body = bodies[args[0].u.i - 1];
		if (body)
			world->removeBody(body);
		else
			fail("Value out of range");
	}
	g_lingo->pushVoid();
}

// Gets the bodies with these names. Reports an error, and returns false, if there is none.
static bool getBodies(const HavokWorldPtr &world, const Common::Array<Datum> &args, HavokBodyPtr *bodies, uint count) {
	Common::String names[2];
	for (uint i = 0; i < count; i++)
		if (!checkString(args[i], names[i]))
			return false;

	for (uint i = 0; i < count; i++) {
		bodies[i] = world->findBody(names[i]);
		if (!bodies[i])
			return fail("Value out of range");
	}
	return true;
}

template<bool isEnabled>
static void m_setCollision(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	HavokWorldPtr world;
	HavokBodyPtr bodies[2];
	if (checkCount(args, 2) && (world = getWorld()) && getBodies(world, args, bodies, 2)) {
		if (bodies[0].get() == bodies[1].get())
			fail("Value out of range");
		else
			world->setCollision(*bodies[0], *bodies[1], isEnabled);
	}

	g_lingo->pushVoid();
}

template<bool isEnabled>
static void m_setAllCollisions(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	HavokWorldPtr world;
	HavokBodyPtr body;
	if (nargs != 1)
		fail("Wrong number of parameters");
	else if ((world = getWorld()) && getBodies(world, args, &body, 1))
		for (auto &it : world->_bodies)
			if (it.get() != body.get())
				world->setCollision(*body, *it, isEnabled);
	g_lingo->pushVoid();
}

// registerInterest(body, body or #all, frequency, threshold [, handler, script]). Without
// a handler it is only for the collisionList.
static void m_registerInterest(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	HavokInterest interest;
	HavokWorldPtr world;
	HavokBodyPtr bodies[2];
	float frequency = 0;
	bool isValid = nargs == 4 || nargs == 6;
	if (!isValid)
		fail("Wrong number of parameters");

	isValid = isValid && (world = getWorld());
	const bool isAll = isValid && args[1].type == SYMBOL;
	if (isAll && checkString(args[0], interest.name) && !args[1].u.s->equalsIgnoreCase("all"))
		isValid = fail("Value out of range");
	isValid = isValid && getBodies(world, args, bodies, isAll ? 1 : 2) && checkFloat(args[2], frequency) && checkFloat(args[3], interest.threshold) &&
			(nargs == 4 || checkSymbol(args[4], interest.handler));

	if (isValid) {
		interest.name = args[0].asString();
		if (!isAll)
			interest.other = args[1].asString();

		interest.period = frequency != 0 ? 1 / frequency : 0;
		if (nargs == 6)
			interest.script = args[5];
		world->interests.push_back(interest);
	}
	g_lingo->pushVoid();
}

static void m_removeInterest(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getWorld();
	Common::String name;
	if (world && checkCount(args, 1) && checkString(args[0], name))
		for (int i = world->interests.size() - 1; i >= 0; i--)
			if (world->interests[i].name.equalsIgnoreCase(name) || world->interests[i].other.equalsIgnoreCase(name))
				world->interests.remove_at(i);
	g_lingo->pushVoid();
}

// Who registers twice is also called twice
static void m_registerStepCallback(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Common::String handler;
	if (checkCount(args, 2) && checkSymbol(args[0], handler))
		getMember()->_stepCallbacks.push_back({ handler, args[1] });
	g_lingo->pushVoid();
}

static void m_removeStepCallback(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	Common::Array<HavokCallback> &callbacks = getMember()->_stepCallbacks;
	Common::String handler;
	if (checkCount(args, 2) && checkSymbol(args[0], handler)) {
		uint i = 0;
		while (i < callbacks.size() && !(callbacks[i].handler.equalsIgnoreCase(handler) && callbacks[i].script == args[1]))
			i++;
		if (i < callbacks.size())
			callbacks.remove_at(i);
		else
			fail("Value out of range");
	}
	g_lingo->pushVoid();
}

// member.rigidBody("name") and so on. The result is VOID if there is none.
template<int prop>
static void m_find(int nargs) {
	const Common::Array<Datum> args = LingoValues::popArgs(nargs);
	const HavokWorldPtr world = getMember()->_world;
	Common::String name;
	Datum result;
	if (checkCount(args, 1) && world && checkString(args[0], name)) {
		if (prop == kMemberBodies) {
			if (const HavokBodyPtr body = world->findBody(name))
				result = Datum(new HavokBodyObject(world, body));
		} else {
			const int index = world->findAction((HavokActionType)(prop - kMemberSprings), name);
			if (index >= 0)
				result = Datum(new HavokActionObject(world, world->actions[index]));
		}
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
	{ "angularDashpot",			m_find<kMemberAngularDashpots>,			-1, 0, 850 },
	{ "count",					m_count,								1, 1, 850 },
	{ "deleteAngularDashpot",	m_deleteAction<kHavokAngularDashpot>,	-1, 0, 850 },
	{ "deleteLinearDashpot",	m_deleteAction<kHavokLinearDashpot>,	-1, 0, 850 },
	{ "deleteRigidBody",		m_deleteRigidBody,						-1, 0, 850 },
	{ "deleteSpring",			m_deleteAction<kHavokSpring>,			-1, 0, 850 },
	{ "disableAllCollisions",	m_setAllCollisions<false>,				-1, 0, 850 },
	{ "disableCollision",		m_setCollision<false>,					-1, 0, 850 },
	{ "enableAllCollisions",	m_setAllCollisions<true>,				-1, 0, 850 },
	{ "enableCollision",		m_setCollision<true>,					-1, 0, 850 },
	{ "getProp",				m_getElement,							2, 2, 850 },
	{ "getPropRef",				m_getElement,							2, 2, 850 },
	{ "initialize",				m_initialize,							-1, 0, 850 },
	{ "linearDashpot",			m_find<kMemberLinearDashpots>,			-1, 0, 850 },
	{ "makeAngularDashpot",		m_makeAction<kHavokAngularDashpot>,		-1, 0, 850 },
	{ "makeFixedRigidBody",		m_makeRigidBody<true>,					-1, 0, 850 },
	{ "makeLinearDashpot",		m_makeAction<kHavokLinearDashpot>,		-1, 0, 850 },
	{ "makeMovableRigidBody",	m_makeRigidBody<false>,					-1, 0, 850 },
	{ "makeSpring",				m_makeAction<kHavokSpring>,				-1, 0, 850 },
	{ "registerInterest",		m_registerInterest,						-1, 0, 850 },
	{ "registerStepCallback",	m_registerStepCallback,					-1, 0, 850 },
	{ "removeInterest",			m_removeInterest,						-1, 0, 850 },
	{ "removeStepCallback",		m_removeStepCallback,					-1, 0, 850 },
	{ "reset",					m_reset,								-1, 0, 850 },
	{ "rigidBody",				m_find<kMemberBodies>,					-1, 0, 850 },
	{ "shutdown",				m_shutdown,								-1, 0, 850 },
	{ "spring",					m_find<kMemberSprings>,					-1, 0, 850 },
	{ "step",					m_step,									-1, 0, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

Symbol HavokXtraCastMember::getMethod(const Common::String &methodName) {
	const Symbol sym = findMethod(havokMemberMethods, methodName, this);
	return sym.type == VOIDSYM ? XtraCastMember::getMethod(methodName) : sym;
}

} // End of namespace Director
