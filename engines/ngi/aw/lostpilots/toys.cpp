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

// the event of a node: ExCommand_initFromXml (418BD0) when the member is there
static void loadEvent(GameVar *node, const char *member, Command *event) {
	GameVar *eventNode = Serializable_findMember(node, member);

	if (eventNode)
		ExCommand_initFromXml(event, eventNode);
}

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

	if (save)
		return 0;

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

	if (save)
		return 0;

	_relMass = (float)Serializable_getFloat(node, "m_fRelMass");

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

	if (save)
		return 0;

	_idMovementDestroy = Serializable_getInt(node, "m_nIdMovementDestroy");
	_brickFrict = (float)Serializable_getFloat(node, "m_fBrickFrict");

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
	CGameObject *button = Scene_findObjectInRowOfCells(getCurrentScene(), rect, "CAwButton", this, -1);

	if (button)
		static_cast<CPhysicalObject *>(button)->activate(0);
}

// ---- CPassiveEnemyBase ----

// CPassiveEnemyBase_ctor (470980)
CPassiveEnemyBase::CPassiveEnemyBase() {
	_categoryBits = 4;
	_collideBits = -7;
}

// QueryDlg_getRetVal (471330)
void CPassiveEnemyBase::trigger() {
	_delay = 1;
}

// ---- CLoc2Floating ----

// CLoc2Floating_vf5 (408A10)
int CLoc2Floating::serialize(GameVar *node, int save, int flag) {
	CFloatingPlatform::serialize(node, save, flag);

	if (save)
		return 0;

	_idPassiveEnemy = Serializable_getInt(node, "m_nIdPassiveEnemy");
	_idPathItem = Serializable_getInt(node, "m_nIdPathItem");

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

	if (save)
		return 0;

	_fixed = Serializable_getInt(node, "m_bFixed");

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
	if (!save) {
		_idDestroyMove = Serializable_getInt(node, "m_nIdDestroyMove");
		_idLinkedObject = Serializable_getInt(node, "m_nIdLinkedObject");
		_dstWithBullet = Serializable_getInt(node, "m_bDstWithBullet");
	}

	return CPhysicalObject::serialize(node, save, flag);
}

// DestructableObject_update (47F5B0)
int CDestructableObject::update(int ms) {
	CPhysicalObject::update(ms);

	if (_destroyed) {
		if (hasMovement()) {
			if (g_destructFrame != 0 && _curFrame >= g_destructFrame)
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
	if (flag && !save)
		Serializable_loadArray(node, "m_apBlocks", _blocks, flag);

	if (!save)
		_idSndDestroy = Serializable_getInt(node, "m_nIdSndDestroy");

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
	if (flag && !save)
		loadEvent(node, "m_Event", &_event);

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

	if (save)
		return 0;

	_firstObjId = Serializable_getInt(node, "m_nFirstObjId");
	_secondObjId = Serializable_getInt(node, "m_nSecondObjId");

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

	if (save)
		return 0;

	_firstObjId = Serializable_getInt(node, "m_nFirstObjId");
	_secondObjId = Serializable_getInt(node, "m_nSecondObjId");
	_vertical = Serializable_getInt(node, "m_bVertical");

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

	if (!save) {
		_attackHitpoints = Serializable_getInt(node, "m_nAttackHitpoints");
		_attackDelayMax = Serializable_getInt(node, "m_nAttackDelay");
		_attackType = Serializable_getInt(node, "m_nAttackType");
		_idCycledSnd = Serializable_getInt(node, "m_nIdCycledSnd");
	}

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

	if (_geom) {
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

	if (save)
		return 0;

	_workZoneHeight = Serializable_getInt(node, "m_nWorkZoneHeight");
	_desiredVel = (float)Serializable_getFloat(node, "m_fDesiredVel");
	_idSnd = Serializable_getInt(node, "m_nIdSnd");
	_active = Serializable_getInt(node, "m_bActive");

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

	if (_active && Scene_findObjectsInRect(getCurrentScene(), _zone, &eaterObjects(), nullptr, this)) {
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

	if (save)
		return 0;

	_force = Serializable_getFloat(node, "m_fForce");

	if (flag) {
		GameVar *rect = findSubVar(node, "RECT", "m_rcPut");

		// guard: the original reads the attributes of a missing node
		if (rect) {
			_put.left = rect->getAttrAsInt("left");
			_put.top = rect->getAttrAsInt("top");
			_put.right = rect->getAttrAsInt("right");
			_put.bottom = rect->getAttrAsInt("bottom");
		}
	}

	_idPlatform = Serializable_getInt(node, "m_nIdPlatform");
	_idCycledSnd = Serializable_getInt(node, "m_nIdCycledSnd");

	if (flag)
		Serializable_loadArray(node, "m_aRolls", _rolls, flag);

	_active = Serializable_getInt(node, "m_bActive");

	return _active;
}

// Transporter_updateBounds (481A40)
int CTransporter::afterMove(int ms) {
	CPhysicalObject::afterMove(ms);
	transporterObjects().clear();

	if (_active && Scene_findObjectsInRect(getCurrentScene(), _zone, &transporterObjects(), nullptr, this)) {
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

	if (save)
		return 0;

	_speed = Serializable_getFloat(node, "m_fSpeed");
	_idMovement = Serializable_getInt(node, "m_nIdMovement");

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

} // End of namespace Lostpilots

} // End of namespace NGI
