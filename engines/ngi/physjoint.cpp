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

// The joints of the Android physics (IJoint, the joint definitions of the types and CJointBuilder)

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/physics.h"
#include "ngi/xmlnode.h"

namespace NGI {

static const float kScale = 30.0f;

static b2Vec2 scaled(const Vector2 &point) {
	return b2Vec2(point.x / kScale, point.y / kScale);
}

// the joint definitions of the types

b2Joint *JointDistanceDef::createJoint(Joint *joint) {
	const JointParams &params = joint->_params;
	b2DistanceJointDef def;
	def.bodyA = params._bodyA;
	def.bodyB = params._bodyB;
	def.collideConnected = params._collideConnected;
	def.localAnchorA = scaled(params._anchorA);
	def.localAnchorB = scaled(params._anchorB);
	def.length = params._length / kScale;
	def.frequencyHz = params._frequency;
	def.dampingRatio = params._damping;
	return joint->getWorld()->CreateJoint(&def);
}

b2Joint *JointRevoluteDef::createJoint(Joint *joint) {
	const JointParams &params = joint->_params;
	b2RevoluteJointDef def;
	def.bodyA = params._bodyA;
	def.bodyB = params._bodyB;
	def.collideConnected = params._collideConnected;
	def.localAnchorA = scaled(params._anchorA);
	def.localAnchorB = scaled(params._anchorB);
	def.referenceAngle = params._referenceAngle;
	def.enableLimit = params._enableLimit;
	def.lowerAngle = params._lowerAngle;
	def.upperAngle = params._upperAngle;
	def.enableMotor = params._enableMotor;
	def.motorSpeed = params._motorSpeed;
	def.maxMotorTorque = params._maxMotorTorque;
	return joint->getWorld()->CreateJoint(&def);
}

b2Joint *JointRopeDef::createJoint(Joint *joint) {
	const JointParams &params = joint->_params;
	b2RopeJointDef def;
	def.bodyA = params._bodyA;
	def.bodyB = params._bodyB;
	def.collideConnected = false;
	def.localAnchorA = scaled(params._anchorA);
	def.localAnchorB = scaled(params._anchorB);
	def.maxLength = params._length / kScale;
	return joint->getWorld()->CreateJoint(&def);
}

b2Joint *JointWeldDef::createJoint(Joint *joint) {
	const JointParams &params = joint->_params;
	b2WeldJointDef def;
	def.bodyA = params._bodyA;
	def.bodyB = params._bodyB;
	def.collideConnected = params._collideConnected;
	def.localAnchorA = scaled(params._anchorA);
	def.localAnchorB = scaled(params._anchorB);
	def.referenceAngle = 0.0f;
	def.frequencyHz = params._frequency;
	def.dampingRatio = params._damping;
	return joint->getWorld()->CreateJoint(&def);
}

b2Joint *JointWheelDef::createJoint(Joint *joint) {
	const JointParams &params = joint->_params;
	b2WheelJointDef def;
	def.bodyA = params._bodyA;
	def.bodyB = params._bodyB;
	def.collideConnected = params._collideConnected;
	def.localAnchorA = scaled(params._anchorA);
	def.localAnchorB = scaled(params._anchorB);
	def.localAxisA.Set(params._axis.x, params._axis.y);
	def.enableMotor = params._enableMotor;
	def.maxMotorTorque = params._maxMotorTorque;
	def.motorSpeed = params._motorSpeed;
	def.frequencyHz = params._frequency;
	def.dampingRatio = params._damping;
	return joint->getWorld()->CreateJoint(&def);
}

// IJoint

Joint::Joint(PhysListener *listener) : _listener(listener) {
}

Joint::~Joint() {
	delete _def;
}

b2World *Joint::getWorld() const {
	return _listener->getWorld();
}

// the parameters are taken when the type is set, then the definition of the type is made
void Joint::init(const JointParams &params) {
	if (params._type == kJointNone)
		return;

	_params = params;
	delete _def;
	_def = nullptr;
	switch (_params._type) {
	case kJointDistance:
		_def = new JointDistanceDef();
		break;
	case kJointWheel:
		_def = new JointWheelDef();
		break;
	case kJointRevolute:
		_def = new JointRevoluteDef();
		break;
	case kJointRope:
		_def = new JointRopeDef();
		break;
	case kJointWeld:
		_def = new JointWeldDef();
		break;
	default:
		break;
	}
}

void Joint::createJoint() {
	if (_def)
		_joint = _def->createJoint(this);
}

void Joint::createJoint(const JointParams &params) {
	init(params);
	createJoint();
}

void Joint::destroyJoint() {
	if (!_joint)
		return;

	for (b2Joint *joint = getWorld()->GetJointList(); joint; joint = joint->GetNext()) {
		if (joint == _joint) {
			getWorld()->DestroyJoint(_joint);
			_joint = nullptr;
			return;
		}
	}
}

void Joint::removeThis() {
	destroyJoint();
	delete this;
}

void Joint::setBodies(b2Body *bodyA, b2Body *bodyB) {
	_params._bodyA = bodyA;
	_params._bodyB = bodyB;
}

int Joint::getBody1Id() const {
	return _body1Id;
}

int Joint::getBody2Id() const {
	return _body2Id;
}

// CJointBuilder

JointBuilder::JointBuilder(PhysListener *listener) : _listener(listener) {
	_types["distance"] = kJointDistance;
	_types["wheel"] = kJointWheel;
	_types["revolute"] = kJointRevolute;
	_types["prismatic"] = kJointPrismatic;
}

Joint *JointBuilder::buildJoint(const XmlNode &node) {
	const Common::String type = node.attrStr("type", "");
	if (!_types.contains(type))
		return nullptr;

	Joint *joint = new Joint(_listener);
	JointParams params;
	params._type = _types[type];
	params._frequency = node.attrFloat("freq", 0.0f);
	params._damping = node.attrFloat("damp", 0.0f);
	params._length = node.attrFloat("length", 0.0f);
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "BODY1") {
			joint->_body1Id = node[i].attrInt("id", 0);
			params._anchorA.x = node[i].attrFloat("x", 0.0f);
			params._anchorA.y = node[i].attrFloat("y", 0.0f);
		} else if (node[i].name() == "BODY2") {
			joint->_body2Id = node[i].attrInt("id", 0);
			params._anchorB.x = node[i].attrFloat("x", 0.0f);
			params._anchorB.y = node[i].attrFloat("y", 0.0f);
		}
	}
	joint->init(params);
	return joint;
}

} // End of namespace NGI
