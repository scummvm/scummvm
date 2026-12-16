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

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/ngi32.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"

// The physics toys: beams, weights, bricks, destructables, joints

namespace NGI {

namespace Lostpilots {

// the scale of the physics world: 70 pixels per metre
static const double kPixelToMeter = 1.0 / 70.0;
static const double kHalfPixelToMeter = 1.0 / 140.0;

// flags of CGameObject (+12)
enum {
	kFlagSolid = 0x01,
	kFlagStatic = 0x08,
	kFlagFreeRotation = 0x200
};

// the message kind of the objects
enum {
	kMsgObject = 17
};

// dword_51682C: the frame of the destroy movement from which the object is not solid any more
static int g_destructFrame = 0;

// dMassSetZero and dMassSetParameters (mass, no centre, inertia 1 1 1) on the body
static void setUnitMass(PhysBody *body, double mass) {
	PhysMass m;

	odeMassSetZero(&m);
	odeMassSetParameters(&m, mass, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
	odeBodySetMass(body, &m);
}

// the body with the x velocity replaced
static void setBodyVelX(PhysBody *body, double x) {
	const double *v = odeBodyGetLinearVel(body);
	const double y = v[1];
	const double z = v[2];

	odeBodySetLinearVel(body, x, y, z);
}

// ---- CFixedBeam ----

// CFixedBeam_vf5 (406620)
int CFixedBeam::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	if (save) {
		Serializable_saveIntArray(node, "m_nObjectIds", _objectIds);

		return 0;
	}

	// guard: the original reads the child list of a missing node
	GameVar *ids = findSubVar(node, "INTARRAY", "m_nObjectIds");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_objectIds.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CFixedBeam_vf13 (4068B0)
int CFixedBeam::postLoad() {
	for (uint i = 0; i < _objectIds.size(); i++) {
		CScene *scene = getCurrentScene();
		CPhysicalObject *other = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _objectIds[i]));

		if (other) {
			PhysJoint *joint = odeJointCreateFixed(scene->_world, nullptr);

			odeJointAttach(joint, _body, other->_body);
			odeJointSetFixed(joint);
		}
	}

	return 1;
}

// ---- CAwWeight ----

// CAwWeight_ctor (473050)
CAwWeight::CAwWeight() {
	_categoryBits = 1;
	_collideBits = -129;
}

// CAwWeight_vf5 (4730B0)
int CAwWeight::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_float(node, save, "m_fRelMass", _relMass);

	return 0;
}

// CAwWeight_vf8 (4731C0)
int CAwWeight::update(int ms) {
	if (fabs(getForce().y) < 0.001) {
		double x = odeBodyGetLinearVel(_body)[0];

		if (fabs(x) >= 0.0)
			x = x * 0.7;
		else
			x = 0.0;

		setBodyVelX(_body, x);
	}

	return 0;
}

// CAwWeight_vf22 (473120)
int CAwWeight::attachBody(PhysWorld *world) {
	if (!CPhysicalObject::attachBody(world))
		return 0;

	setUnitMass(_body, (double)_relMass);

	return 1;
}

// ---- CLoc1Weight ----

// CLoc1Weight_ctor (4069E0)
CLoc1Weight::CLoc1Weight() {
	_collideBits = -3;
}

// CLoc1Weight_vf5 (406A30)
int CLoc1Weight::serialize(GameVar *node, int save, int flag) {
	return CAwWeight::serialize(node, save, flag);
}

// CAwBridge_vf6 (474A30)
int CLoc1Weight::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 105)
		return 0;

	activate(0);

	return 1;
}

// CLoc1Weight_vf21 (406A50)
int CLoc1Weight::activate(int invId) {
	_relMass = 10.0f;

	setUnitMass(_body, (double)_relMass);

	return 1;
}

// ---- CLoc2GravityBullet ----

// CLoc2GravityBullet_vf5 (407210)
int CLoc2GravityBullet::serialize(GameVar *node, int save, int flag) {
	return CBullet::serialize(node, save, flag);
}

// CLoc2GravityBullet_vf22 (407230)
int CLoc2GravityBullet::attachBody(PhysWorld *world) {
	int result = CPhysicalObject::attachBody(world);

	if (result) {
		PhysMass m;

		odeMassSetZero(&m);

		const WinRect rect = _region.getBoundsRect();

		odeMassSetBoxTotal(&m, 40.0, (double)(rect.right - rect.left), (double)(rect.bottom - rect.top), 0.0);
		odeBodySetMass(_body, &m);

		const double vx = (double)_bulletSpeedX;

		_curState._vel.z = 0.0;
		_gravityOff = 0;
		_curState._vel.x = vx * kPixelToMeter;
		_curState._vel.y = (double)_bulletSpeedY * kPixelToMeter;

		return 1;
	}

	return result;
}

// CLoc2GravityBullet_vf23 (407320)
int CLoc2GravityBullet::afterMove(int ms) {
	if (_state == 0) {
		const double target = (double)_bulletSpeedX * kPixelToMeter;
		const double bodyX = odeBodyGetLinearVel(_body)[0];

		odeBodyAddForce(_body, (target - bodyX) * 100.0, 0.0, 0.0);
	}

	return CPhysicalObject::afterMove(ms);
}

// ---- CLoc2Brick ----

// CLoc2Brick_ctor (408550)
CLoc2Brick::CLoc2Brick() {
	_categoryBits = 256;
	_collideBits = -5;
}

// CLoc2Brick_vf5 (4085D0)
int CLoc2Brick::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMovementDestroy", _idMovementDestroy);
	Serializable_float(node, save, "m_fBrickFrict", _brickFrict);

	return 0;
}

// CLoc2Brick_vf8 (408740)
int CLoc2Brick::update(int ms) {
	CPhysicalObject::update(ms);

	if (fabs(getForce().y) < 0.001) {
		double x = odeBodyGetLinearVel(_body)[0];

		if (fabs(x) >= 0.0)
			x = (double)_brickFrict * x;
		else
			x = 0.0;

		setBodyVelX(_body, x);
	}

	if (_brickFlags & 2)
		removeFromProject();

	// guard: the joint is made by attachBody
	if (_joint && odeJointGetBody(_joint, 0) == _body)
		odeJointAttach(_joint, nullptr, nullptr);

	return 0;
}

// CLoc2Brick_vf22 (408670)
int CLoc2Brick::attachBody(PhysWorld *world) {
	if (!CPhysicalObject::attachBody(world))
		return 0;

	_joint = odeJointCreateSlider(world, nullptr);

	return 1;
}

// CLoc2Brick_vf23 (4086B0)
int CLoc2Brick::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);

	const double vy = odeBodyGetLinearVel(_body)[1];

	if (vy <= 1.0 || (_brickFlags & 1)) {
		if (vy < 1.0 && (_brickFlags & 1)) {
			_brickFlags = (_brickFlags & ~3) | 2;
			pressButtonBelow();
			playMovement(_idMovementDestroy, 0);
		}
	} else {
		_brickFlags |= 1;
	}

	return 0;
}

// CLoc2Brick_vf24 (4088C0)
int CLoc2Brick::onContact(CCollision *info) {
	CPhysicalObject *other = static_cast<CPhysicalObject *>(info->_other);

	if (!(other->_flags & kFlagStatic) && !(other->_categoryBits & 2)) {
		odeJointAttach(_joint, _body, nullptr);
		odeJointSetSliderAxis(_joint, 0.0, 1.0, 0.0);
	}

	return 0;
}

// CLoc2Brick_pressButtonBelow (408860)
void CLoc2Brick::pressButtonBelow() {
	const WinRect rect = _region.getBoundsRect();
	CGameObject *button = getCurrentScene()->findObjectInRowOfCells(rect, "CAwButton", this, -1);

	if (button)
		static_cast<CPhysicalObject *>(button)->activate(0);
}

// ---- CLoc2Floating ----

// CLoc2Floating_vf5 (408A10)
int CLoc2Floating::serialize(GameVar *node, int save, int flag) {
	CFloatingPlatform::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdPassiveEnemy", _idPassiveEnemy);
	Serializable_int(node, save, "m_nIdPathItem", _idPathItem);

	return _idPathItem;
}

// CLoc2Floating_vf13 (408AE0)
int CLoc2Floating::postLoad() {
	_passiveEnemy = Scene_getChildById(getCurrentScene(), _idPassiveEnemy);

	return CFloatingPlatform::postLoad();
}

// CLoc2Floating_vf29 (408AB0)
int CLoc2Floating::nextItem() {
	CGameObject *item = CFloatingPlatform_getCurrentItem(this);

	// guard: the original reads the item and the enemy without a test
	if (item && StaticGameObject_getId(item) == _idPathItem && _passiveEnemy)
		static_cast<CPassiveEnemyBase *>(_passiveEnemy)->trigger();

	return CFloatingPlatform::nextItem();
}

// ---- CLoc4BlockDestructor ----

// CLoc4BlockDestructor_ctor (40EB60)
CLoc4BlockDestructor::CLoc4BlockDestructor() {
	_categoryBits = 4;
	_collideBits = -7;
}

// CLoc4BlockDestructor_vf5 (40EC50)
int CLoc4BlockDestructor::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_bFixed", _fixed);

	return _fixed;
}

// CLoc4BlockDestructor_vf13 (40EBD0)
int CLoc4BlockDestructor::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	_joint = odeJointCreateSlider(getCurrentScene()->_world, nullptr);

	if (_fixed)
		odeJointAttach(_joint, _body, nullptr);
	else
		odeJointAttach(_joint, nullptr, nullptr);

	odeJointSetSliderAxis(_joint, 0.0, 1.0, 0.0);

	return 1;
}

// CLoc4BlockDestructor_vf8 (40ECC0)
int CLoc4BlockDestructor::update(int ms) {
	if (_fixed == 0) {
		if (_body == odeJointGetBody(_joint, 0)) {
			odeJointAttach(_joint, nullptr, nullptr);
			odeBodySetLinearVel(_body, -0.7, 0.0, 0.0);

			return CPhysicalObject::update(ms);
		}

		if (fabs(_curState._vel.x) < 0.001) {
			_fixed = 1;
			odeJointAttach(_joint, _body, nullptr);
			odeJointSetSliderAxis(_joint, 0.0, 1.0, 0.0);
		}
	}

	return CPhysicalObject::update(ms);
}

// CLoc4BlockDestructor_vf24 (40ED90)
int CLoc4BlockDestructor::onContact(CCollision *info) {
	if (isKindOf(info->_other, "CBullet")) {
		_fixed = 0;
	} else if (isKindOf(info->_other, "CDestructableObject")) {
		static_cast<CDestructableObject *>(info->_other)->destroy();
		_collideBits &= ~1;
	}

	return 0;
}

// ---- CDestructableObject ----

// DestructableObject_ctorDefault (47F450)
CDestructableObject::CDestructableObject() {
	g_destructFrame = 4;
}

// DestructableObject_serialize (47F4C0)
int CDestructableObject::serialize(GameVar *node, int save, int flag) {
	Serializable_int(node, save, "m_nIdDestroyMove", _idDestroyMove);
	Serializable_int(node, save, "m_nIdLinkedObject", _idLinkedObject);
	Serializable_int(node, save, "m_bDstWithBullet", _dstWithBullet);

	return CPhysicalObject::serialize(node, save, flag);
}

// DestructableObject_update (47F5B0)
int CDestructableObject::update(int ms) {
	CPhysicalObject::update(ms);

	if (_destroyed) {
		if (hasMovement()) {
			// CDestructableObject_update (4921D0) reads the frame of the movement itself
			const int frame = g_ngi->_gameVersion >= 200605 ? getCurPhaseIndex() : _curFrame;

			if (g_destructFrame != 0 && frame >= g_destructFrame)
				_flags &= ~kFlagSolid;
		} else {
			removeFromProject();
		}
	}

	return 0;
}

// DestructableObject_destroy (47F600)
int CDestructableObject::destroy() {
	if (_destroyed == 1)
		return 1;

	_destroyed = 1;

	int result = playMovement(_idDestroyMove, 0);

	if (_idLinkedObject) {
		CGameObject *linked = Scene_getChildById(getCurrentScene(), _idLinkedObject);

		if (linked && isKindOf(linked, "CDestructableObject"))
			return static_cast<CDestructableObject *>(linked)->destroy();
	}

	return result;
}

// DestructableObject_onContact (47F660)
int CDestructableObject::onContact(CCollision *info) {
	if (_dstWithBullet) {
		CPhysicalObject *other = static_cast<CPhysicalObject *>(info->_other);

		if (!(other->_collideBits & 4) && (other->_categoryBits & 0x80))
			return destroy();
	}

	return _dstWithBullet;
}

// ---- CLoc4DestructableBase ----

// CLoc4DestructableBase_ctor (40FA80)
CLoc4DestructableBase::CLoc4DestructableBase() {
	g_destructFrame = 0;
}

// CLoc4DestructableBase_vf5 (40FBB0)
int CLoc4DestructableBase::serialize(GameVar *node, int save, int flag) {
	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_apBlocks", _blocks, flag);
		else
			Serializable_loadArray(node, "m_apBlocks", _blocks, flag);
	}

	Serializable_int(node, save, "m_nIdSndDestroy", _idSndDestroy);

	return CDestructableObject::serialize(node, save, flag);
}

// CLoc4DestructableBase_vf29 (40FEC0)
int CLoc4DestructableBase::destroy() {
	if (_destroyed == 1)
		return 0;

	for (uint i = 0; i < _blocks.size(); i++)
		static_cast<CAnimatedObject *>(_blocks[i])->playMovement(_idDestroyMove, 0);

	CDestructableObject::destroy();

	return startSound(_idSndDestroy, 0);
}

// CLoc4DestructableBase_vf16 (40FF20)
int CLoc4DestructableBase::load() {
	if (!CAnimatedObject::load())
		return 0;

	for (uint i = 0; i < _blocks.size(); i++)
		static_cast<CAnimatedObject *>(_blocks[i])->load();

	return 1;
}

// CLoc4DestructableBase_vf13 (40FF60)
int CLoc4DestructableBase::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	for (uint i = 0; i < _blocks.size(); i++)
		static_cast<CAnimatedObject *>(_blocks[i])->postLoad();

	return 1;
}

// CLoc4DestructableBase_vf18 (40FFA0)
int CLoc4DestructableBase::draw(void *screen, const WinPoint *offset) {
	CPhysicalObject::draw(screen, offset);

	for (uint i = 0; i < _blocks.size(); i++) {
		WinPoint pos;

		getPosition(&pos);

		WinPoint at;

		at.x = pos.x + offset->x;
		at.y = pos.y + offset->y;
		static_cast<CAnimatedObject *>(_blocks[i])->draw(screen, &at);
	}

	return 0;
}

// CLoc4DestructableBase_vf8 (410010)
int CLoc4DestructableBase::update(int ms) {
	for (uint i = 0; i < _blocks.size(); i++)
		static_cast<CAnimatedObject *>(_blocks[i])->update(ms);

	if (_destroyed) {
		bool finished = true;

		for (uint i = 0; i < _blocks.size(); i++) {
			if (static_cast<CAnimatedObject *>(_blocks[i])->hasMovement())
				finished = false;
		}

		if (finished) {
			removeFromProject();

			return 0;
		}
	}

	return CPhysicalObject::update(ms);
}

// ---- CLoc4Destructable ----

// CLoc4Destructable_vf5 (410200)
int CLoc4Destructable::serialize(GameVar *node, int save, int flag) {
	if (flag) {
		if (save)
			saveEvent(node, "m_Event", &_event);
		else
			loadEvent(node, "m_Event", &_event);
	}

	return CLoc4DestructableBase::serialize(node, save, flag);
}

// CLoc4Destructable_vf29 (4102C0)
int CLoc4Destructable::destroy() {
	if (_destroyed == 1)
		return 0;

	CLoc4DestructableBase::destroy();
	_event._excFlags &= ~2;
	_event.postMessage();

	return 0;
}

// ---- CFixedJoint ----

// FixedJoint_serialize (480DE0)
int CFixedJoint::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nFirstObjId", _firstObjId);
	Serializable_int(node, save, "m_nSecondObjId", _secondObjId);

	return _secondObjId;
}

// FixedJoint_postLoad (480E80)
int CFixedJoint::postLoad() {
	CScene *scene = getCurrentScene();
	CPhysicalObject *first = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _firstObjId));
	CPhysicalObject *second = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _secondObjId));

	if (!first || !second)
		return 0;

	PhysJoint *joint = odeJointCreateFixed(scene->_world, nullptr);

	odeJointAttach(joint, first->_body, second->_body);
	odeJointSetFixed(joint);

	return 1;
}

// ---- CSliderJoint ----

// SliderJoint_serialize (480FF0)
int CSliderJoint::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nFirstObjId", _firstObjId);
	Serializable_int(node, save, "m_nSecondObjId", _secondObjId);
	Serializable_int(node, save, "m_bVertical", _vertical);

	return _vertical;
}

// SliderJoint_postLoad (4810D0)
int CSliderJoint::postLoad() {
	CScene *scene = getCurrentScene();
	CPhysicalObject *first = nullptr;
	CPhysicalObject *second = nullptr;

	if (_firstObjId != 0)
		first = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _firstObjId));

	if (_secondObjId != 0)
		second = static_cast<CPhysicalObject *>(Scene_getChildById(scene, _secondObjId));

	if (!first && !second)
		return 0;

	PhysJoint *joint = odeJointCreateSlider(scene->_world, nullptr);

	if (first) {
		if (second)
			odeJointAttach(joint, first->_body, second->_body);
		else
			odeJointAttach(joint, first->_body, nullptr);
	} else {
		odeJointAttach(joint, second->_body, nullptr);
	}

	odeJointSetSliderAxis(joint, (double)(_vertical == 0), (double)(_vertical != 0), 0.0);

	return 1;
}

// ---- CAwContactKiller ----

// CAwContactKiller_ctor (472D70)
CAwContactKiller::CAwContactKiller() {
	_categoryBits = 8;
	_collideBits = 2;
}

// CAwContactKiller_vf5 (472DF0)
int CAwContactKiller::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nAttackHitpoints", _attackHitpoints);
	Serializable_int(node, save, "m_nAttackDelay", _attackDelayMax);
	Serializable_int(node, save, "m_nAttackType", _attackType);
	Serializable_int(node, save, "m_nIdCycledSnd", _idCycledSnd);

	if (_attackType == 0)
		_attackType = 2;

	return _attackType;
}

// CAwContactKiller_vf22 (472F10)
int CAwContactKiller::attachBody(PhysWorld *world) {
	int result = CPhysicalObject::attachBody(world);

	if (result)
		odeBodySetGravityMode(_body, 0);

	return result;
}

// CAwContactKiller_vf24 (472F40)
int CAwContactKiller::onContact(CCollision *info) {
	return static_cast<CPhysicalObject *>(info->_other)->takeDamage(_attackHitpoints, _attackType);
}

// CAwContactKiller_vf13 (472F70)
int CAwContactKiller::postLoad() {
	CPhysicalObject::postLoad();
	restartSound();
	_collideBits |= 4;

	return 1;
}

// CAwContactKiller_vf15 (472FA0)
int CAwContactKiller::restartSound() {
	if (_idCycledSnd) {
		runQueue();

		return startSound(_idCycledSnd, 1);
	}

	return 0;
}

// ---- CAwCylinderKiller ----

// CAwCylinderKiller_ctor (474B80)
CAwCylinderKiller::CAwCylinderKiller() {
	_attackType = 1;
}

// CAwCylinderKiller_vf22 (474BD0)
int CAwCylinderKiller::attachBody(PhysWorld *world) {
	releaseBody();
	_body = odeBodyCreate(world);

	if ((_flags & kFlagFreeRotation) == 0) {
		_plane = odeJointCreatePlane2D(world, nullptr);
		odeJointAttach(_plane, _body, nullptr);
	}

	// CAwCylinderKiller_attachBody (4871F0) does not look at the old geom again
	if (g_ngi->_gameVersion < 200605 && _geom) {
		odeGeomDestroy(_geom);
		_geom = nullptr;
	}

	LPRect r;

	Region_getWorldPointRect(&_region, &r);

	const double width = (r.right - r.left) * kPixelToMeter;
	const double height = (r.bottom - r.top) * kPixelToMeter;
	double diameter;

	if (height <= width)
		diameter = (r.bottom - r.top) * kPixelToMeter;
	else
		diameter = (r.right - r.left) * kPixelToMeter;

	// the diameter is kept as a float
	if (g_ngi->_gameVersion >= 200605)
		diameter = (float)diameter;

	_geom = odeCreateCCylinder(nullptr, diameter * 0.5, 1.0);
	odeGeomSetBody(_geom, _body);
	odeGeomSetPosition(_geom, (r.left + r.right) * kHalfPixelToMeter, (r.top + r.bottom) * kHalfPixelToMeter, 0.0);

	if (_flags & kFlagStatic)
		odeBodySetGravityMode(_body, 0);
	else
		odeBodySetGravityMode(_body, 1);

	return 1;
}

// ---- CEater ----

// the objects of the work zone (dword_5167F0)
static Common::Array<CGameObject *> &eaterObjects() {
	static Common::Array<CGameObject *> objects;

	return objects;
}

// Eater_ctorDefault (484320)
CEater::CEater() {
	_categoryBits = 8;
	_collideBits = -1;
	_attackType = 1;
}

// Eater_serialize (4843A0)
int CEater::serialize(GameVar *node, int save, int flag) {
	CAwContactKiller::serialize(node, save, flag);

	Serializable_int(node, save, "m_nWorkZoneHeight", _workZoneHeight);
	Serializable_float(node, save, "m_fDesiredVel", _desiredVel);
	Serializable_int(node, save, "m_nIdSnd", _idSnd);
	Serializable_int(node, save, "m_bActive", _active);

	return _active;
}

// the zone above the object: Eater_postLoad (4844B0), Eater_drawDebug (484630)
void CEater::calcZone() {
	_zone.top = _region.getBoundsRect().top - _workZoneHeight;
	_zone.left = _region.getBoundsRect().left;
	_zone.bottom = _region.getBoundsRect().top;
	_zone.right = _region.getBoundsRect().right;
}

// Eater_postLoad (4844B0)
int CEater::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	calcZone();

	return 1;
}

// Eater_updateBounds (484530)
int CEater::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);
	eaterObjects().clear();

	if (_active && getCurrentScene()->findObjectsInRect(_zone, &eaterObjects(), nullptr, this)) {
		for (uint i = 0; i < eaterObjects().size(); i++) {
			CGameObject *object = eaterObjects()[i];

			if ((object->_flags & kFlagStatic) == 0) {
				PhysBody *body = static_cast<CPhysicalObject *>(object)->_body;
				const double x = odeBodyGetLinearVel(body)[0];

				odeBodySetLinearVel(body, x, (double)_desiredVel * 70.0, 0.0);
				object->setFlags(object->_flags | 0x100);
			}
		}
	}

	return 0;
}

// Eater_drawDebug (484630)
int CEater::debugDraw(void *screen, WinPoint *offset) {
	calcZone();

	WinRect rc = _zone;

	rc.left += offset->x;
	rc.right += offset->x;
	rc.top += offset->y;
	rc.bottom += offset->y;

	vrtLine(0xDCA000, 0xFFFFFFFF, rc.left, rc.top, rc.right, rc.top);
	vrtLine(0xDCA000, 0xFFFFFFFF, rc.left, rc.top, rc.left, rc.bottom);
	vrtLine(0xDCA000, 0xFFFFFFFF, rc.left, rc.bottom, rc.right, rc.bottom);
	vrtLine(0xDCA000, 0xFFFFFFFF, rc.right, rc.bottom, rc.right, rc.top);

	return CPhysicalObject::debugDraw(screen, offset);
}

// Eater_onContact (484750)
int CEater::onContact(CCollision *info) {
	startSound(_idSnd, 0);

	return CAwContactKiller::onContact(info);
}

// Eater_onMessage (484780)
int CEater::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 100)
		return 0;

	_active = _active == 0;

	return 1;
}

// ---- CTransporter ----

// the objects of the belt zone (dword_516814)
static Common::Array<CGameObject *> &transporterObjects() {
	static Common::Array<CGameObject *> objects;

	return objects;
}

// Transporter_ctorDefault (4812A0)
CTransporter::CTransporter() {
	_categoryBits = 8;
	_collideBits = -9;
}

// Transporter_ctorCopy (4813C0); the rest stays at the values of the constructor
CTransporter::CTransporter(const CTransporter &src) : CPhysicalObject(src) {
	_force = src._force;
	_idPlatform = src._idPlatform;
	_idCycledSnd = src._idCycledSnd;
}

// Transporter_clone (481340)
CGameObject *CTransporter::clone() {
	return new CTransporter(*this);
}

// Transporter_serialize (481580)
int CTransporter::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_float(node, save, "m_fForce", _force);

	if (flag && save) {
		GameVar *rect = Popovich::GameVar_createInt("RECT", 0);

		rect->setAttrAsString("sName", Serializable_memberName("m_rcPut"));
		rect->setAttrAsInt("left", _put.left);
		rect->setAttrAsInt("top", _put.top);
		rect->setAttrAsInt("right", _put.right);
		rect->setAttrAsInt("bottom", _put.bottom);
		node->addSubVar(rect);
	} else if (flag) {
		GameVar *rect = findSubVar(node, "RECT", "m_rcPut");

		// guard: the original reads the attributes of a missing node
		if (rect) {
			_put.left = rect->getAttrAsInt("left");
			_put.top = rect->getAttrAsInt("top");
			_put.right = rect->getAttrAsInt("right");
			_put.bottom = rect->getAttrAsInt("bottom");
		}
	}

	Serializable_int(node, save, "m_nIdPlatform", _idPlatform);
	Serializable_int(node, save, "m_nIdCycledSnd", _idCycledSnd);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aRolls", _rolls, flag);
		else
			Serializable_loadArray(node, "m_aRolls", _rolls, flag);
	}

	Serializable_int(node, save, "m_bActive", _active);

	return _active;
}

// Transporter_updateBounds (481A40)
int CTransporter::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);
	transporterObjects().clear();

	if (_active && getCurrentScene()->findObjectsInRect(_zone, &transporterObjects(), nullptr, this)) {
		for (uint i = 0; i < transporterObjects().size(); i++) {
			CGameObject *object = transporterObjects()[i];

			if ((object->_flags & kFlagStatic) == 0) {
				const float speed = (float)_force;
				const float dir = (float)(_force * 0.3199999928474426);
				int dirBits;

				memcpy(&dirBits, &dir, sizeof(dirBits));
				static_cast<CPhysicalObject *>(object)->setSpeedX(speed, dirBits, (int)(intptr_t)_body);
			}
		}
	}

	return 0;
}

// Transporter_postLoad (481B00)
int CTransporter::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	_zone.left = _region.getBoundsRect().left;
	_zone.right = _region.getBoundsRect().right;
	_zone.top = _region.getBoundsRect().top - 3;
	_zone.bottom = _region.getBoundsRect().top;

	int x;

	if (_force <= 0.0)
		x = _put.right;
	else
		x = _put.left;

	const CFloatPoint speed(_force * 0.02199999988079071, 0.0);
	const int y = (_put.top + _put.bottom) / 2;
	const int count = (_put.right - _put.left) / 36 + 1;

	for (int i = 0; i < count; i++) {
		CMovingPicture *picture = new CMovingPicture(speed, Common::Point(x, y));

		_rollList.push_front(picture);
		picture->setIdVis(_idPlatform);
		picture->load();
		picture->setPosition(x, y);

		if (_force <= 0.0)
			x -= 36;
		else
			x += 36;
	}

	for (uint i = 0; i < _rolls.size(); i++)
		static_cast<CAnimatedObject *>(_rolls[i])->postLoad();

	if (_active)
		startSound(_idCycledSnd, 1);

	return 1;
}

// Transporter_restartSound (481D80)
int CTransporter::restartSound() {
	if (_active) {
		runQueue();

		return startSound(_idCycledSnd, 1);
	}

	return 0;
}

// Transporter_drawDebug (481DB0)
int CTransporter::debugDraw(void *screen, WinPoint *offset) {
	CPhysicalObject::debugDraw(screen, offset);

	WinPoint pos;

	getPosition(&pos);

	const int x = offset->x + pos.x;
	const int y = offset->y + pos.y;

	vrtLine(0xDCDC, 0xFFFFFFFF, x, y, (int)(int64)(_force * 10.0 + (double)x), y);

	const int tip = (int)(int64)(_force * 10.0) + x;
	const double tipY = (double)y;
	const double tipX = (double)tip;

	vrtLine(0xDCDC, 0xFFFFFFFF, tip, y, (int)(int64)(tipX - _force), (int)(int64)(tipY - _force));
	vrtLine(0xDCDC, 0xFFFFFFFF, tip, y, (int)(int64)(tipX - _force), (int)(int64)(tipY + _force));

	return 0;
}

// Transporter_onMessage (481EB0)
int CTransporter::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != 100)
		return 0;

	if (_active)
		runQueue();
	else
		startSound(_idCycledSnd, 1);

	_active = _active == 0;

	return 1;
}

// Transporter_update (481F20)
int CTransporter::update(int ms) {
	if (_active) {
		CMovingPicture *head = _rollList.front();
		WinPoint headPos;

		head->getPosition(&headPos);

		if (!(headPos.x >= _put.left && headPos.x < _put.right && headPos.y >= _put.top && headPos.y < _put.bottom)) {
			WinPoint tailPos;

			_rollList.back()->getPosition(&tailPos);

			int x = tailPos.x;

			if (_force <= 0.0)
				x += 36;
			else
				x -= 36;

			head->setPosition(x, tailPos.y);
			_rollList.pop_front();
			_rollList.push_back(head);
		}

		for (Common::List<CMovingPicture *>::iterator it = _rollList.begin(); it != _rollList.end(); ++it)
			(*it)->update(ms);

		for (uint i = 0; i < _rolls.size(); i++)
			static_cast<CAnimatedObject *>(_rolls[i])->update(ms);
	}

	return CPhysicalObject::update(ms);
}

// Transporter_show (482070)
int CTransporter::load() {
	if (!CAnimatedObject::load())
		return 0;

	for (Common::List<CMovingPicture *>::iterator it = _rollList.begin(); it != _rollList.end(); ++it)
		(*it)->load();

	for (uint i = 0; i < _rolls.size(); i++)
		static_cast<CAnimatedObject *>(_rolls[i])->load();

	return 1;
}

// Transporter_hide (4820D0)
int CTransporter::unload() {
	for (Common::List<CMovingPicture *>::iterator it = _rollList.begin(); it != _rollList.end(); ++it)
		(*it)->unload();

	for (uint i = 0; i < _rolls.size(); i++)
		static_cast<CAnimatedObject *>(_rolls[i])->unload();

	return CVisibleObject::unload();
}

// Transporter_draw (482120)
int CTransporter::draw(void *screen, const WinPoint *offset) {
	for (uint i = 0; i < _rolls.size(); i++)
		static_cast<CAnimatedObject *>(_rolls[i])->draw(screen, offset);

	for (Common::List<CMovingPicture *>::iterator it = _rollList.begin(); it != _rollList.end(); ++it)
		(*it)->draw(screen, offset);

	return 0;
}

// ---- CBatut ----

// Batut_serialize (482310)
int CBatut::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_float(node, save, "m_fSpeed", _speed);
	Serializable_int(node, save, "m_nIdMovement", _idMovement);

	return _idMovement;
}

// Batut_clone (482240)
CGameObject *CBatut::clone() {
	return new CBatut(*this);
}

// Batut_onContact (4823B0)
int CBatut::onContact(CCollision *info) {
	CPhysicalObject *other = static_cast<CPhysicalObject *>(info->_other);
	PhysBody *body = other->_body;

	if (fabs(odeBodyGetLinearVel(body)[1]) > 1.0) {
		if (!hasMovement())
			playMovement(_idMovement, 0);

		WinPoint pos;

		other->getPosition(&pos);

		const int y = pos.y - CVisibleObject_getRect(other).bottom + _region.getBoundsRect().top;

		other->getPosition(&pos);
		other->moveBodyTo(pos.x, y);

		const double x = odeBodyGetLinearVel(body)[0];
		const double z = odeBodyGetLinearVel(body)[2];

		odeBodySetLinearVel(body, x, _speed, z);
	}

	return 0;
}

// ---- CPassiveEnemyBase ----

// the low word of the parent id of a message (WORD at +8)
static void setParentWord(Command *cmd, int id) {
	cmd->_parentId = (cmd->_parentId & ~0xFFFF) | (id & 0xFFFF);
}

// the message of an object: kind 17, the flags 3, the target in the low word of the parent
static void postObjectMessage(int messageNum, int target, int param) {
	Command *cmd = new Command(0, kMsgObject, messageNum, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = param;
	cmd->_excFlags |= 3;
	setParentWord(cmd, target);
	cmd->postMessage();
}

// CPassiveEnemyBase_ctor (470980)
CPassiveEnemyBase::CPassiveEnemyBase() {
	_categoryBits = 4;
	_collideBits = -7;
}

// QueryDlg_getRetVal (471330)
void CPassiveEnemyBase::trigger() {
	_delay = 1;
}

// CPassiveEnemyBase_clone (4709E0)
CGameObject *CPassiveEnemyBase::clone() {
	return new CPassiveEnemyBase(*this);
}

// CPassiveEnemyBase_vf5 (470AE0)
int CPassiveEnemyBase::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMoveShoot", _idMoveShoot);
	Serializable_int(node, save, "m_nAttackDelay", _attackDelayMax);
	Serializable_int(node, save, "m_nDelay", _delay);
	Serializable_int(node, save, "m_dwEnemyFlags", _enemyFlags);

	if (flag) {
		if (save) {
			Serializable_savePoint(node, "m_ptBullStart", _bullStartX, _bullStartY);
		} else {
			GameVar *point = findSubVar(node, "POINT", "m_ptBullStart");

			// guard: the original reads the attributes of a missing node
			if (point) {
				_bullStartX = point->getAttrAsInt("x");
				_bullStartY = point->getAttrAsInt("y");
			}
		}
	}

	return _enemyFlags;
}

// CPassiveEnemyBase_vf9 (470C90)
int CPassiveEnemyBase::debugDraw(void *screen, WinPoint *offset) {
	CPhysicalObject::debugDraw(screen, offset);

	const Common::String text = Common::String::format("m_nDelay=%i", _delay);
	const WinRect rect = _region.getBoundsRect();

	drawText(text.c_str(), rect.left + offset->x, rect.top + offset->y - 10);

	return 0;
}

// CPassiveEnemyBase_vf8 (470D10)
int CPassiveEnemyBase::update(int ms) {
	if (_enemyFlags & 4) {
		if (_delay > 0) {
			_delay -= ms;
		} else if (_shooting != 1) {
			_shooting = 1;
			playMovement(_idMoveShoot, 0);
		}

		if (_shooting != 0) {
			if (hasMovement()) {
				// StaticPhase_getCommand (419330) of the current phase of the movement
				Movement *movement = _ani->currMovement();
				Command *cmd = movement->_curPhase->getCommand();

				if (cmd && cmd->_cmd == kMsgObject && cmd->_messageNum == 106)
					_delay = _attackDelayMax;
			} else {
				_delay = _attackDelayMax;
			}

			if (_delay == _attackDelayMax) {
				_shooting = 0;

				if ((_enemyFlags & 2) == 0)
					_enemyFlags &= ~4;

				WinRect rect = CVisibleObject_getRect(this);
				WinRect inter;

				if ((_enemyFlags & 8) || (_enemyFlags & 1) || intersectRect(Scene_getViewport(getCurrentScene()), rect, &inter))
					fire();
			}
		}
	}

	return CPhysicalObject::update(ms);
}

// CPassiveEnemyBase_vf6 (470E50)
int CPassiveEnemyBase::handleMessage(Command *msg, int parId) {
	if ((_enemyFlags & 1) == 0 || msg->_cmd != kMsgObject || msg->_messageNum != 100)
		return 0;

	activate(msg->_invId);

	return 1;
}

// CPassiveEnemyBase_vf21 (470E90)
int CPassiveEnemyBase::activate(int invId) {
	if (_enemyFlags & 2) {
		_enemyFlags &= ~2;

		if ((_enemyFlags & 4) && _delay > 500) {
			_enemyFlags &= ~4;
			_delay = _attackDelayMax;

			return 1;
		}
	} else if (invId == 0) {
		_enemyFlags |= 6;
		_delay = 500;
	} else {
		_enemyFlags |= 6;
		_delay = invId;
	}

	return 1;
}

// nullsub_2 (403E10)
int CPassiveEnemyBase::fire() {
	return 0;
}

// ---- CPassiveEnemy ----

// CPassiveEnemy_ctor (470FA0)
CPassiveEnemy::CPassiveEnemy() {
	_bullet._categoryBits = 128;
	_bullet._collideBits = -133;
}

// CPassiveEnemy_copyCtor (471090)
CPassiveEnemy::CPassiveEnemy(const CPassiveEnemy &src) : CPassiveEnemyBase(src) {
	_bullet.assign(const_cast<CBullet *>(&src._bullet));
}

// CPassiveEnemy_clone (471010)
CGameObject *CPassiveEnemy::clone() {
	return new CPassiveEnemy(*this);
}

// CPassiveEnemy_vf5 (471160)
int CPassiveEnemy::serialize(GameVar *node, int save, int flag) {
	CPassiveEnemyBase::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Bullet", &_bullet, flag);
		else
			Serializable_loadMember(node, "m_Bullet", &_bullet, flag);
	}

	return 0;
}

// the shot: a copy of the template at the muzzle, in the world of the scene
static void fireBullet(CPhysicalObject *source, CBullet *bullet, int offsetX, int offsetY) {
	WinPoint pos;

	source->getPosition(&pos);
	bullet->setPosition(pos.x + offsetX, pos.y + offsetY);
	bullet->getPosition(&pos);
	bullet->_startX = pos.x;
	bullet->_startY = pos.y;
	bullet->getPosition(&pos);
	bullet->_region.setPos(pos.x, pos.y);
	bullet->attachBody(getCurrentScene()->_world);
	Scene_addChild(getCurrentScene(), bullet);
}

// CPassiveEnemy_vf29 (471230)
int CPassiveEnemy::fire() {
	fireBullet(this, new CBullet(_bullet), _bullStartX, _bullStartY);

	if ((_enemyFlags & 4) == 0)
		postShotMessage();

	return _enemyFlags & 4;
}

// CPassiveEnemy_postShotMessage (471340)
void CPassiveEnemy::postShotMessage() {
	postObjectMessage(113, StaticGameObject_getId(this), StaticGameObject_getId(this));
}

// ---- CBouncingBullet ----

// BouncingBullet_serialize (4825E0)
int CBouncingBullet::serialize(GameVar *node, int save, int flag) {
	CBullet::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMoveReverse", _idMoveReverse);
	Serializable_int(node, save, "m_bCollided", _collided);
	Serializable_int(node, save, "m_nIdLauncher", _idLauncher);

	return _idLauncher;
}

// BouncingBullet_postLoad (4826C0)
int CBouncingBullet::postLoad() {
	if (CPhysicalObject::postLoad()) {
		PhysJoint *joint = odeJointCreateSlider(getCurrentScene()->_world, nullptr);

		odeJointAttach(joint, _body, nullptr);
		odeJointSetSliderAxis(joint, 0.0, 1.0, 0.0);

		return 1;
	}

	_collideBits &= ~4;

	return 0;
}

// BouncingBullet_onContact (482730)
int CBouncingBullet::onContact(CCollision *info) {
	CGameObject *other = info->_other;

	if ((other->_flags & kFlagSolid) && _state != 1 && _collided != 1) {
		Command cmd;

		cmd._cmd = kMsgObject;
		cmd._messageNum = 103;
		cmd._param = StaticGameObject_getId(this);
		cmd._auxParam = _attackHitpoints;
		cmd._excFlags = 0;
		cmd._invId = 1;

		const WinRect me = CVisibleObject_getRect(this);
		const WinRect they = CVisibleObject_getRect(static_cast<CVisibleObject *>(other));

		if (me.bottom - they.top > 2) {
			if (they.bottom - me.top > 2) {
				WinPoint theirPos;
				WinPoint myPos;

				cmd._sceneClickY = 0;
				other->getPosition(&theirPos);
				getPosition(&myPos);
				cmd._sceneClickX = theirPos.x - myPos.x;
			} else {
				cmd._sceneClickY = -1;
				cmd._sceneClickX = 0;
			}
		} else {
			cmd._sceneClickX = 0;
			cmd._sceneClickY = 1;
		}

		if (other->handleMessage(&cmd, 0)) {
			_state = 1;
			odeBodyAddForce(_body, 0.0, 0.0, 0.0);
			odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
			resetToStatics();
			playMovement(_idMoveExplode, 0);
			postObjectMessage(100, _idLauncher, StaticGameObject_getId(this));
		} else {
			WinPoint pos;

			_collided = 1;
			getPosition(&pos);
			_startX = pos.x;
			_startY = pos.y;
			_bulletSpeedY = -_bulletSpeedY;
			resetToStatics();
			startMovement(_idMoveReverse);

			const int moveId = _idMoveReverse;

			_idMoveReverse = _idMoveFly;
			_idMoveFly = moveId;
		}
	}

	return 1;
}

// BouncingBullet_update (4829C0)
int CBouncingBullet::update(int ms) {
	if (_collided == 1 && (_flags & 0xF0) == 0)
		_collided = 0;

	return CBullet::update(ms);
}

// BouncingBullet_returnFalse (4829F0)
int CBouncingBullet::isOutOfRange() {
	return 0;
}

// ---- CBouncingLauncher ----

// BouncingLauncher_ctorDefault (482A90)
CBouncingLauncher::CBouncingLauncher() {
	_bullet._categoryBits = 128;
	_bullet._collideBits = -133;
}

// BouncingLauncher_serialize (482B80)
int CBouncingLauncher::serialize(GameVar *node, int save, int flag) {
	CPassiveEnemyBase::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Bullet", &_bullet, flag);
		else
			Serializable_loadMember(node, "m_Bullet", &_bullet, flag);
	}

	if (save)
		return 0;

	_enemyFlags |= 9;
	_bullet._idLauncher = StaticGameObject_getId(this);

	return _bullet._idLauncher;
}

// BouncingLauncher_fire (482C60)
int CBouncingLauncher::fire() {
	fireBullet(this, new CBouncingBullet(_bullet), _bullStartX, _bullStartY);
	_enemyFlags &= ~6;

	return _enemyFlags;
}

// BouncingLauncher_start (482D60)
int CBouncingLauncher::activate(int invId) {
	_delay = _attackDelayMax;
	_enemyFlags |= 6;

	return 1;
}

// ---- CMassiveBullet ----

// MassiveBullet_serialize (482EB0)
int CMassiveBullet::serialize(GameVar *node, int save, int flag) {
	CBullet::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwBulletFlags", _bulletFlags);
	Serializable_int(node, save, "m_bSndPlays", _sndPlays);

	return _sndPlays;
}

// MassiveBullet_postLoad (482F50)
int CMassiveBullet::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	_categoryBits |= 0x800;

	return 1;
}

// MassiveBullet_attachBody (482F80)
int CMassiveBullet::attachBody(PhysWorld *world) {
	int result = CPhysicalObject::attachBody(world);

	if (result) {
		setUnitMass(_body, 10.0);
		odeBodySetGravityMode(_body, 1);
		_gravityOff = 0;

		return 1;
	}

	return result;
}

// MassiveBullet_onContact (483030)
int CMassiveBullet::onContact(CCollision *info) {
	CPhysicalObject *other = static_cast<CPhysicalObject *>(info->_other);

	if (other->_flags & kFlagSolid) {
		LPRect theirs;
		LPRect mine;

		Region_getWorldPointRect(&other->_region, &theirs);
		Region_getWorldPointRect(&_region, &mine);

		if (abs((int)(int64)(theirs.top - mine.bottom)) < 5) {
			if (_sndPlays == 0) {
				startSound(_idExplodeSnd, 0);
				_sndPlays = 1;
			}

			if (((other->_categoryBits & 2) && isKindOf(other, "CHero") && !(static_cast<CHeroBase *>(other)->_heroFlags & 0x10)) || (other->_flags & 0x10)) {
				Command cmd;

				cmd._param = StaticGameObject_getId(this);
				cmd._sceneClickX = _bulletSpeedX;
				cmd._sceneClickY = _bulletSpeedY;
				cmd._auxParam = _attackHitpoints;
				cmd._excFlags = 0;
				cmd._cmd = kMsgObject;
				cmd._messageNum = 103;
				cmd._invId = 8;

				if (other->handleMessage(&cmd, 0))
					dropJointsTo(other->_body);
			} else {
				const double y = odeBodyGetLinearVel(_body)[1];
				const double x = odeBodyGetLinearVel(other->_body)[0];

				odeBodySetLinearVel(other->_body, x, y, 0.0);
				dropJointsTo(other->_body);
			}
		}

		if ((_bulletFlags & 1) && !(_flags & kFlagStatic) && (isKindOf(other, "CMassiveBullet") || (other->_flags & kFlagStatic)))
			_bulletFlags |= 2;
	} else {
		dropJointsTo(other->_body);
	}

	return 0;
}

// MassiveBullet_updateBounds (483290)
int CMassiveBullet::afterMove(int ms) {
	if (_bulletFlags & 4) {
		if (odeBodyGetLinearVel(_body)[1] > 4.5 && _gravityOff != 1) {
			odeBodySetGravityMode(_body, 0);
			odeBodySetForce(_body, 0.0, 0.0, 0.0);
			_curState._force = LPPoint();

			return CPhysicalObject::afterMove(ms);
		}

		if (odeBodyGetLinearVel(_body)[1] <= 0.0 && _gravityOff != 0)
			odeBodySetGravityMode(_body, 1);
	}

	return CPhysicalObject::afterMove(ms);
}

// MassiveBullet_onMessage (483380)
int CMassiveBullet::handleMessage(Command *msg, int parId) {
	return msg->_cmd == kMsgObject && msg->_messageNum == 103;
}

// MassiveBullet_update (4833B0)
int CMassiveBullet::update(int ms) {
	if ((_flags & 0x1000) == 0) {
		double x = odeBodyGetLinearVel(_body)[0];

		if (fabs(x) >= 0.1)
			x = x * 0.22;
		else
			x = 0.0;

		setBodyVelX(_body, x);
	}

	if (_sndPlays == 1 && (_flags & 0x10) == 0)
		_sndPlays = 0;

	CBullet::update(ms);

	if ((_flags & kFlagStatic) == 0 && (_bulletFlags & 2)) {
		releaseBody();

		CPhysicalObject *block = new CPhysicalObject(*this);

		block->setFlags(block->_flags | kFlagStatic);
		Scene_addChild(getCurrentScene(), block);

		// guard: the copy has no body after releaseBody
		if (block->_body) {
			odeBodySetGravityMode(block->_body, 0);
			odeBodySetLinearVel(block->_body, 0.0, 0.0, 0.0);
		}

		removeFromProject();
	}

	return 0;
}

// MassiveBullet_hit (483550)
int CMassiveBullet::takeDamage(int damage, int type) {
	_state = 1;
	playMovement(_idMoveExplode, 0);

	return 1;
}

// ---- CMassiveSource ----

// MassiveSource_ctorDefault (483680)
CMassiveSource::CMassiveSource() {
	_bullet._categoryBits = 128;
	_bullet._collideBits = -133;
}

// MassiveSource_serialize (483780)
int CMassiveSource::serialize(GameVar *node, int save, int flag) {
	CPassiveEnemyBase::serialize(node, save, flag);

	Serializable_int(node, save, "m_nMaxBulletsNum", _maxBulletsNum);
	Serializable_int(node, save, "m_nCurBulletsNum", _curBulletsNum);
	Serializable_int(node, save, "m_nIdSnd", _idSnd);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Bullet", &_bullet, flag);
		else
			Serializable_loadMember(node, "m_Bullet", &_bullet, flag);
	}

	if (save)
		return 0;

	_enemyFlags |= 9;

	return _enemyFlags;
}

// MassiveSource_onMessage (483910)
int CMassiveSource::handleMessage(Command *msg, int parId) {
	if (msg->_cmd == kMsgObject && msg->_messageNum == 105)
		return activate(msg->_invId);

	return CPassiveEnemyBase::handleMessage(msg, parId);
}

// MassiveSource_start (483940)
int CMassiveSource::activate(int invId) {
	if (_enemyFlags & 1) {
		if (_enemyFlags & 2)
			_enemyFlags &= ~6;
		else
			_enemyFlags |= 6;

		_idNotify = invId;
	}

	return 1;
}

// MassiveSource_fire (483980)
int CMassiveSource::fire() {
	fireBullet(this, new CMassiveBullet(_bullet), _bullStartX, _bullStartY);
	startSound(_idSnd, 0);

	if (_maxBulletsNum != -1) {
		_curBulletsNum++;

		if (_curBulletsNum >= _maxBulletsNum)
			_enemyFlags &= ~7;
	}

	if (_idNotify != 0) {
		Command *cmd = new Command();

		cmd->_cmd = kMsgObject;
		setParentWord(cmd, _idNotify);
		cmd->_messageNum = 106;
		cmd->_excFlags |= 2;
		_idNotify = 0;
		cmd->postMessage();
	}

	return 0;
}

// ---- CVolumeBullet ----

// g_volumeObjects: the scratch array of Scene_moveObject (dword_5167D8)
static Common::Array<CGameObject *> &volumeObjects() {
	static Common::Array<CGameObject *> objects;

	return objects;
}

// VolumeBullet_serialize (484980)
int CVolumeBullet::serialize(GameVar *node, int save, int flag) {
	CBullet::serialize(node, save, flag);

	Serializable_int(node, save, "m_nMaxAttackHitpoints", _maxAttackHitpoints);
	Serializable_int(node, save, "m_nAttackRad", _attackRad);

	return _attackRad;
}

// VolumeBullet_copyFrom (484930)
int CVolumeBullet::assign(void *src) {
	CBullet::assign(src);

	CSerializable *source = static_cast<CSerializable *>(src);

	if (isKindOf(source, "CVolumeBullet")) {
		CVolumeBullet *bullet = static_cast<CVolumeBullet *>(source);

		_attackRad = bullet->_attackRad;
		_maxAttackHitpoints = bullet->_maxAttackHitpoints;

		return 1;
	}

	return 0;
}

// VolumeBullet_calcAttackRect (484C90)
void CVolumeBullet::calcAttackRect() {
	_attack.left = _region.getBoundsRect().left;
	_attack.top = (_region.getBoundsRect().top + _region.getBoundsRect().bottom) / 2 - _attackRad;
	_attack.right = _region.getBoundsRect().right;
	_attack.bottom = (_region.getBoundsRect().top + _region.getBoundsRect().bottom) / 2 + _attackRad;
}

// VolumeBullet_postLoad (484C70)
int CVolumeBullet::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	calcAttackRect();

	return 1;
}

// VolumeBullet_onContact (484A20)
int CVolumeBullet::onContact(CCollision *info) {
	if ((info->_other->_flags & kFlagSolid) && _state != 1) {
		calcAttackRect();

		// CVolumeBullet_onContact (497580): the result of the explosion
		const int result = explode(info->_other);

		return g_ngi->_gameVersion >= 200605 ? result : 0;
	}

	// 497580: a solid object of an exploded bullet gives 1
	if (g_ngi->_gameVersion >= 200605)
		return info->_other->_flags & kFlagSolid ? 1 : 0;

	return 0;
}

// VolumeBullet_explode (484A60)
int CVolumeBullet::explode(CGameObject *victim) {
	if (!victim)
		victim = getCurrentScene()->findObjectInRowOfCells(CVisibleObject_getRect(this), "CHero", nullptr, -1);

	if (victim) {
		Command cmd;

		cmd._sceneClickX = _bulletSpeedX;
		cmd._sceneClickY = _bulletSpeedY;
		cmd._param = StaticGameObject_getId(this);
		cmd._auxParam = _maxAttackHitpoints;
		cmd._excFlags = 0;
		cmd._cmd = kMsgObject;
		cmd._messageNum = 103;
		cmd._invId = 1;
		victim->handleMessage(&cmd, 0);
	}

	const WinRect rect = CVisibleObject_getRect(this);
	const int centerX = (rect.left + rect.right) / 2;
	const int centerY = (rect.top + rect.bottom) / 2;
	WinRect area;

	area.left = centerX - _attackRad;
	area.top = centerY - _attackRad;
	area.right = _attackRad + centerX;
	area.bottom = centerY + _attackRad;
	Scene_moveObject(getCurrentScene(), area, &volumeObjects(), this, _attackHitpoints, 1, -1);

	_state = 1;
	odeBodyAddForce(_body, 0.0, 0.0, 0.0);
	odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
	resetToStatics();

	return playMovement(_idMoveExplode, 0);
}

// VolumeBullet_update (484D20)
int CVolumeBullet::update(int ms) {
	if (_state != 1) {
		calcAttackRect();

		if (getCurrentScene()->findObjectInRowOfCells(_attack, "CHero", nullptr, -1))
			explode(nullptr);
	}

	return CBullet::update(ms);
}

// the four sides of a rectangle
static void drawRectSides(uint32 color, const WinRect &rc) {
	vrtLine(color, 0xFFFFFFFF, rc.left, rc.top, rc.right, rc.top);
	vrtLine(color, 0xFFFFFFFF, rc.left, rc.top, rc.left, rc.bottom);
	vrtLine(color, 0xFFFFFFFF, rc.left, rc.bottom, rc.right, rc.bottom);
	vrtLine(color, 0xFFFFFFFF, rc.right, rc.bottom, rc.right, rc.top);
}

// VolumeBullet_drawDebug (484D90)
int CVolumeBullet::debugDraw(void *screen, WinPoint *offset) {
	calcAttackRect();

	WinRect rc = _attack;

	rc.left += offset->x;
	rc.right += offset->x;
	rc.top += offset->y;
	rc.bottom += offset->y;
	drawRectSides(0xDCA000, rc);

	const WinRect rect = CVisibleObject_getRect(this);
	const int centerX = (rect.left + rect.right) / 2;
	const int centerY = (rect.top + rect.bottom) / 2;

	rc.left = centerX - _attackRad + offset->x;
	rc.top = centerY - _attackRad + offset->y;
	rc.right = _attackRad + centerX + offset->x;
	rc.bottom = centerY + _attackRad + offset->y;
	drawRectSides(0xDC0000, rc);

	return CPhysicalObject::debugDraw(screen, offset);
}

} // End of namespace Lostpilots

} // End of namespace NGI
