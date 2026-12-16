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
#include "ngi/adv/popovich/framework.h"
#include "ngi/aw/lostpilots/framework.h"

// CPhysObjState, CPhysicalObject, CCursorFollower, CLine, CScrollBinder, CComposite

namespace NGI {

namespace Lostpilots {

// the scale of the physics world: 70 pixels per metre
static const double kPixelToMeter = 1.0 / 70.0;
static const double kHalfPixelToMeter = 1.0 / 140.0;
// CScrollBinder: 1/2000 and half of it
static const double kBinderScale = 0.0005;
static const double kBinderHalfScale = 0.00025;
static const double kBinderToPixel = 2000.0;
static const double kMeterToPixel = 70.0;

// flags of CGameObject (+12)
enum {
	kFlagStatic = 0x08,
	kFlagFreeRotation = 0x200,
	kFlagSpeedLock = 0x1000
};

// FloatPoint_toIntPoint (4529B0): rounds half away from zero
static int roundToInt(double v) {
	return (int)(int64)(v + (v < 0.0 ? -0.5 : 0.5));
}

static LPRect worldRect(CGameObject *obj) {
	LPRect r;
	Region_getWorldPointRect(CGameObject_getRegion(obj), &r);
	return r;
}

// the three members of a CFloatPoint node (FloatPoint_serialize 4525C0)
static void loadPoint(GameVar *node, const char *member, LPPoint *point) {
	GameVar *sub = Serializable_findMember(node, member);

	if (!sub)
		return;

	point->x = Serializable_getFloat(sub, "x");
	point->y = Serializable_getFloat(sub, "y");
	point->z = Serializable_getFloat(sub, "z");
}

// the save direction of loadPoint: a FLOATPOINT node of the member
static void savePoint(GameVar *node, const char *member, const LPPoint *point) {
	GameVar *sub = Popovich::GameVar_createInt(Serializable_className("CFloatPoint"), 0);

	sub->setAttrAsString("sName", Serializable_memberName(member));
	Serializable_setFloat(sub, "x", point->x);
	Serializable_setFloat(sub, "y", point->y);
	Serializable_setFloat(sub, "z", point->z);
	node->addSubVar(sub);
}

// CPhysObjState_ctorDefault (452F50)
CPhysObjState::CPhysObjState() : _pos(), _vel(), _force(), _speedX(0.0f), _speedDir(0), _speedOwner(0) {
}

// PhysicalObject_ctorDefault (453420)
CPhysicalObject::CPhysicalObject() : _categoryBits(1), _collideBits(-1), _plane(nullptr), _body(nullptr), _geom(nullptr),
		_gravityOff(0) {
}

// PhysObjState_assign (453310)
void CPhysObjState::assign(const CPhysObjState &src) {
	_pos = src._pos;
	_vel = src._vel;
	_force = src._force;
	_speedX = src._speedX;
	_speedDir = src._speedDir;
}

// PhysObjState_serialize (453130)
int CPhysObjState::serialize(GameVar *node, int save, int flag) {
	const int result = CSerializable::serialize(node, save, flag);

	if (!flag)
		return result;

	if (save) {
		savePoint(node, "m_Pos", &_pos);
		savePoint(node, "m_Vel", &_vel);
		savePoint(node, "m_Force", &_force);

		return result;
	}

	loadPoint(node, "m_Pos", &_pos);
	loadPoint(node, "m_Vel", &_vel);
	loadPoint(node, "m_Force", &_force);

	return result;
}

// PhysicalObject_ctorCopy (4534C0): the state is assigned, the body handles are copied
CPhysicalObject::CPhysicalObject(const CPhysicalObject &src) : CAnimatedObject(src), _categoryBits(src._categoryBits),
		_collideBits(src._collideBits), _plane(src._plane), _body(src._body), _geom(src._geom), _gravityOff(src._gravityOff) {
	_curState.assign(src._curState);
}

// PhysicalObject_serialize (453640)
int CPhysicalObject::serialize(GameVar *node, int save, int flag) {
	CAnimatedObject::serialize(node, save, flag);

	if (flag) {
		if (save) {
			savePoint(node, "m_CurState.m_Vel", &_curState._vel);
			savePoint(node, "m_CurState.m_Force", &_curState._force);
		} else {
			loadPoint(node, "m_CurState.m_Vel", &_curState._vel);
			loadPoint(node, "m_CurState.m_Force", &_curState._force);
		}
	}

	Serializable_int(node, save, "m_bGravityOff", _gravityOff);

	const int category = _categoryBits;
	const int collide = _collideBits;

	Serializable_int(node, save, "m_dwCategoryBits", _categoryBits);
	Serializable_int(node, save, "m_dwCollideBits", _collideBits);

	if (!_categoryBits)
		_categoryBits = category;

	if (!_collideBits)
		_collideBits = collide;

	if (CGameObject_getFlags(this) & kFlagStatic)
		_categoryBits = 8;

	if (save)
		return 0;

	LPPoint origin;

	Region_getOrigin(CGameObject_getRegion(this), &origin);
	_curState._pos = origin;

	return 0;
}

// MotionController_defReturn0_b (4545F0)
int CPhysicalObject::activate(int invId) {
	return 0;
}

// common_returnFalse (451FC0)
int CPhysicalObject::takeDamage(int damage, int type) {
	return 0;
}

// PhysicalObject_updateFromBody (4539A0)
int CPhysicalObject::update(int ms) {
	int flags = CGameObject_getFlags(this) & 0xFFFFEF0F;
	CGameObject_setFlags(this, flags);
	// guard: an object whose attachBody is not ported has no body
	if ((flags & kFlagStatic) == 0 && _body) {
		_gravityOff = odeBodyGetGravityMode(_body) == 0;
		const double *v = odeBodyGetLinearVel(_body);
		_curState._vel.x = v[0];
		_curState._vel.y = v[1];
		_curState._vel.z = v[2];
	}
	return CAnimatedObject::update(ms);
}

// PhysicalObject_draw (453950)
int CPhysicalObject::draw(void *screen, const WinPoint *offset) {
	CGameObject::setPosition(roundToInt(_curState._pos.x), roundToInt(_curState._pos.y));
	return CAnimatedObject::draw(screen, offset);
}

// PhysicalObject_getPosInt (453EC0)
void *CPhysicalObject::getPosition(void *outPtr) {
	int *out = static_cast<int *>(outPtr);
	out[0] = roundToInt(_curState._pos.x);
	out[1] = roundToInt(_curState._pos.y);
	return outPtr;
}

// PhysicalObject_getRect (453EF0)
void *CPhysicalObject::getGridRect(void *outPtr) {
	WinRect r;
	CVisibleObject_getRect(this, &r);
	int *out = static_cast<int *>(outPtr);
	out[0] = r.left;
	out[1] = r.top;
	out[2] = r.right;
	out[3] = r.bottom;
	return outPtr;
}

// PhysicalObject_updateBounds (453A20)
int CPhysicalObject::afterMove(int ms) {
	CRegion *region = CGameObject_getRegion(this);
	LPPoint origin;
	Region_getOrigin(region, &origin);
	LPRect r = worldRect(this);
	const double *p = odeGeomGetPosition(_geom);

	LPPoint pos;
	pos.y = p[1] * kMeterToPixel + origin.y - (r.bottom + r.top) * 0.5;
	pos.x = p[0] * kMeterToPixel + origin.x - (r.right + r.left) * 0.5;
	pos.z = origin.z;
	_curState._pos = pos;

	if (_curState._speedOwner && (CGameObject_getFlags(this) & kFlagSpeedLock) == 0) {
		_curState._speedOwner = 0;
		_curState._speedDir = 0;
		_curState._speedX = 0;
	}
	Region_setOrigin(region, _curState._pos);
	odeBodyAddForce(_body, _curState._force.x, _curState._force.y, _curState._force.z);
	return 0;
}

// PhysicalObject_setPos (453E20)
int CPhysicalObject::setPosition(int x, int y) {
	_curState._pos.x = (double)x;
	_curState._pos.y = (double)y;
	_curState._pos.z = 0.0;
	Region_setPos(CGameObject_getRegion(this), x, y);
	if (_geom) {
		const double *p = odeGeomGetPosition(_geom);
		odeGeomSetPosition(_geom, (double)x * kPixelToMeter, (double)y * kPixelToMeter, p[2]);
	}
	return 0;
}

// PhysicalObject_setPosVel (453D00)
void CPhysicalObject::setPositionExact(const LPPoint &pos) {
	_curState._pos = pos;
	Region_setOrigin(CGameObject_getRegion(this), pos);
	if (_geom)
		odeGeomSetPosition(_geom, pos.x * kPixelToMeter, pos.y * kPixelToMeter, pos.z);
}

// PhysicalObject_setPos3 (454630)
void CPhysicalObject::moveBodyTo(int x, int y) {
	setPosition(x, y);
	CRegion *region = CGameObject_getRegion(this);
	LPPoint origin;
	Region_getOrigin(region, &origin);
	origin.x = (double)x;
	origin.y = (double)y;
	Region_setOrigin(region, origin);

	LPRect r = worldRect(this);
	odeGeomSetPosition(_geom, (r.left + r.right) * kHalfPixelToMeter, (r.top + r.bottom) * kHalfPixelToMeter, 0.0);
}

// PhysicalObject_getVel (453CD0)
LPPoint CPhysicalObject::getPos() const {
	return _curState._pos;
}

// PhysicalObject_setPrevPos (453DC0)
void CPhysicalObject::setVelState(const LPPoint &v) {
	_curState._vel = v;
}

// PhysicalObject_setVel (454260)
void CPhysicalObject::setForce(const LPPoint &f) {
	_curState._force = f;
}

// PhysicalObject_getVelCopy (454290)
LPPoint CPhysicalObject::getForce() const {
	return _curState._force;
}

// PhysicalObject_getVelocity (45D460)
LPPoint CPhysicalObject::getVelocity() const {
	return _curState._vel;
}

// CPhysicalObject_dampHorizontalSpeed (45DAD0)
void CPhysicalObject::dampHorizontalSpeed(float limit, float factor) {
	if (!(fabs(getForce().x) < 0.001))
		return;

	// the speed of the walk is a float kept in the speedDir slot of the state
	float walk;

	memcpy(&walk, &_curState._speedDir, sizeof(float));

	const double vx = odeBodyGetLinearVel(_body)[0];
	double speed;

	if (CGameObject_getFlags(this) & 0x1000) {
		if (limit <= fabs(fabs(vx) - fabs(walk)))
			speed = factor * vx + walk;
		else
			speed = walk;
	} else {
		speed = limit <= fabs(vx) ? factor * vx : 0.0;
	}

	const double vy = odeBodyGetLinearVel(_body)[1];
	const double vz = odeBodyGetLinearVel(_body)[2];

	odeBodySetLinearVel(_body, speed, vy, vz);
}

// PhysicalObject_applyState (4541F0)
int CPhysicalObject::postLoad() {
	CAnimatedObject::postLoad();
	odeBodySetLinearVel(_body, _curState._vel.x, _curState._vel.y, _curState._vel.z);
	if ((CGameObject_getFlags(this) & kFlagStatic) == 0)
		odeBodySetGravityMode(_body, _gravityOff == 0);
	return 1;
}

// PhysicalObject_stop (4542C0)
void CPhysicalObject::stop() {
	_curState._force = LPPoint();
	_curState._vel = LPPoint();
	odeBodySetForce(_body, 0.0, 0.0, 0.0);
	odeBodySetLinearVel(_body, 0.0, 0.0, 0.0);
}

// PhysicalObject_setSpeedX (454790)
int CPhysicalObject::setSpeedX(float speed, int dir, int owner) {
	int flags = CGameObject_getFlags(this);
	if (((flags & kFlagSpeedLock) == 0 && _curState._speedOwner == 0) || _curState._speedOwner == owner) {
		PhysMass mass;
		odeMassSetZero(&mass);
		odeBodyGetMass(_body, &mass);
		odeBodyAddForce(_body, speed * mass._d[0], 0.0, 0.0);
		flags = CGameObject_getFlags(this) | kFlagSpeedLock;
		_curState._speedX = speed;
		_curState._speedDir = dir;
		CGameObject_setFlags(this, flags);
		_curState._speedOwner = owner;
	}
	return flags;
}

// PhysicalObject_releaseBody (454A40)
void CPhysicalObject::releaseBody() {
	if (_plane) {
		odeJointDestroy(_plane);
		_plane = nullptr;
	}
	if (_geom) {
		// GeomChain_destroy (454600): the geoms of the body, the last one first
		Common::Array<PhysGeom *> chain;
		for (PhysGeom *g = _geom; g; g = odeGeomGetBodyNext(g))
			chain.push_back(g);
		for (int i = (int)chain.size() - 1; i >= 0; i--)
			odeGeomDestroy(chain[i]);
		_geom = nullptr;
	}
	if (_body) {
		while (odeBodyGetNumJoints(_body) > 0)
			odeJointDestroy(odeBodyGetJoint(_body, 0));
		odeBodyDestroy(_body);
		_body = nullptr;
	}
}

// PhysicalObject_setBodyEnabled (454AE0)
void CPhysicalObject::setGravityMode(int mode) {
	odeBodySetGravityMode(_body, mode);
}

// PhysicalObject_attachBody (453F30)
int CPhysicalObject::attachBody(PhysWorld *world) {
	releaseBody();
	_body = odeBodyCreate(world);
	if ((CGameObject_getFlags(this) & kFlagFreeRotation) == 0) {
		_plane = odeJointCreatePlane2D(world, nullptr);
		odeJointAttach(_plane, _body, nullptr);
	}
	if (_geom) {
		odeGeomDestroy(_geom);
		_geom = nullptr;
	}
	LPRect r = worldRect(this);
	_geom = odeCreateBox(nullptr, (r.right - r.left) * kPixelToMeter, (r.bottom - r.top) * kPixelToMeter, 1.0);
	odeGeomSetBody(_geom, _body);
	odeGeomSetPosition(_geom, (r.left + r.right) * kHalfPixelToMeter, (r.top + r.bottom) * kHalfPixelToMeter, 0.0);
	if (CGameObject_getFlags(this) & kFlagStatic) {
		odeBodySetGravityMode(_body, 0);
		odeBodyDisable(_body);
	} else {
		odeBodySetGravityMode(_body, 1);
	}
	return 1;
}

// PhysicalObject_draw2 (454340): the force and velocity lines and the ODE state text
int CPhysicalObject::debugDraw(void *screen, WinPoint *offset) {
	const double *vel = odeBodyGetLinearVel(_body);
	int pos[2];

	getPosition(pos);
	const LPPoint force = getForce();
	const int forceY = (int)(int64)((double)pos[1] + force.y + (double)offset->y + 5.0);

	getPosition(pos);
	const int forceX = (int)(int64)((double)pos[0] + force.x + (double)offset->x);

	getPosition(pos);
	const int forceY0 = pos[1] + offset->y + 5;

	getPosition(pos);
	vrtLine(14474240, 0xFFFFFFFF, offset->x + pos[0], forceY0, forceX, forceY);

	getPosition(pos);
	const int velY = (int)(int64)((double)pos[1] + vel[1] * 10.0 - 5.0 + (double)offset->y);

	getPosition(pos);
	const int velX = (int)(int64)((double)pos[0] + vel[0] * 10.0 + (double)offset->x);

	getPosition(pos);
	const int velY0 = pos[1] + offset->y - 5;

	getPosition(pos);
	vrtLine(56540, 0xFFFFFFFF, offset->x + pos[0], velY0, velX, velY);

	const WinRect bounds = CGameObject_getRegion(this)->getBoundsRect();

	drawText(odeBodyIsEnabled(_body) ? "ode:ENABLED" : "ode:DISABLED", offset->x + bounds.left, bounds.bottom + offset->y - 10);

	return CAnimatedObject::debugDraw(screen, offset);
}

// CCursorFollower_ctorDefault (4548D0)
CCursorFollower::CCursorFollower() : _attractParam(0.0), _frictParam(0.0) {
}

// CursorFollower_serialize (454930)
int CCursorFollower::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_float(node, save, "m_fAttractParam", _attractParam);
	Serializable_float(node, save, "m_fFrictParam", _frictParam);

	return 0;
}

// CursorFollower_update (4549D0)
int CCursorFollower::update(int ms) {
	int cx;
	int cy;
	getCursorPos(&cx, &cy);
	double fy = ((double)cy - _curState._pos.y) * _attractParam;
	odeBodyAddForce(_body, ((double)cx - _curState._pos.x) * _attractParam, fy, 0.0);
	return CPhysicalObject::update(ms);
}

// Line_ctorDefault (454D00)
CLine::CLine() : _contactDepth(0) {
}

// Line_ctorCopy (454D40)
CLine::CLine(const CLine &src) : CPhysicalObject(src), _contactDepth(src._contactDepth) {
}

// CLine_clone (402430)
CGameObject *CLine::clone() {
	return new CLine(*this);
}

// Line_serialize (454D80)
int CLine::serialize(GameVar *node, int save, int flag) {
	Serializable_int(node, save, "m_nContactDepth", _contactDepth);

	CPhysicalObject::serialize(node, save, flag);

	_categoryBits |= 0x10;

	return _categoryBits;
}

// CBullet_vf18 (4704E0)
int CLine::draw(void *screen, const WinPoint *offset) {
	return CPhysicalObject::draw(screen, offset);
}

// Line_vfn8 (455100)
int CLine::update(int ms) {
	return CPhysicalObject::update(ms);
}

// Line_attachBody (454E00)
int CLine::attachBody(PhysWorld *world) {
	releaseBody();
	_body = odeBodyCreate(world);
	_plane = odeJointCreatePlane2D(world, nullptr);
	odeJointAttach(_plane, _body, nullptr);
	if (_geom) {
		odeGeomDestroy(_geom);
		_geom = nullptr;
	}
	float depth = 0.0f;
	LPRect r = worldRect(this);
	if (r.left == r.right || r.top == r.bottom)
		depth = (float)((double)_contactDepth * kPixelToMeter);
	_geom = dxLine_create(nullptr, (r.right - r.left) * kPixelToMeter, (r.bottom - r.top) * kPixelToMeter, 0.0, (double)depth);
	odeGeomSetBody(_geom, _body);
	odeGeomSetPosition(_geom, r.left * kPixelToMeter, r.top * kPixelToMeter, 0.0);
	odeBodySetGravityMode(_body, 0);
	return 1;
}

// Line_updateBounds (455110)
int CLine::afterMove(int ms) {
	LPRect r;
	CRegion_getRcData(this, &r);
	const double *p = odeGeomGetPosition(_geom);
	LPPoint pos;
	pos.y = p[1] * kMeterToPixel - r.top;
	pos.x = p[0] * kMeterToPixel - r.left;
	pos.z = 0.0;
	_curState._pos = pos;
	Region_setOrigin(CGameObject_getRegion(this), _curState._pos);
	odeBodyAddForce(_body, _curState._force.x, _curState._force.y, _curState._force.z);
	return 0;
}

// Line_setPos3 (455270)
void CLine::moveBodyTo(int x, int y) {
	CPhysicalObject::setPosition(x, y);
	CRegion *region = CGameObject_getRegion(this);
	LPPoint origin;
	Region_getOrigin(region, &origin);
	origin.x = (double)x;
	origin.y = (double)y;
	Region_setOrigin(region, origin);
	LPRect r = worldRect(this);
	odeGeomSetPosition(_geom, r.left * kPixelToMeter, r.top * kPixelToMeter, 0.0);
}

// CScrollBinder_ctorDefault (4553F0)
CScrollBinder::CScrollBinder() : _body(nullptr), _geom(nullptr), _plane(nullptr), _angle(0.0f) {
}

// ScrollBinder_serialize (455520)
int CScrollBinder::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_float(node, save, "m_fAngle", _angle);

	if (save)
		return 0;

	LPPoint origin;

	Region_getOrigin(&_region, &origin);
	_curState._pos = origin;

	return 0;
}

// ScrollBinder_drawDebug (455BD0): the rectangle, turned when the flag 0x200 is set
int CScrollBinder::debugDraw(void *screen, WinPoint *offset) {
	WinRect rc = _region.getBoundsRect();

	rc.left += offset->x;
	rc.right += offset->x;
	rc.top += offset->y;
	rc.bottom += offset->y;

	if (CGameObject_getFlags(this) & kFlagFreeRotation) {
		const int cy = (rc.top + rc.bottom) / 2;
		const int cx = (rc.right + rc.left) / 2;
		const double radius = sqrt((double)((rc.right - cx) * (rc.right - cx) + (rc.top - cy) * (rc.top - cy)));
		const double base = atan2((double)(cy - rc.top) / (double)(rc.right - cx), 1.0);
		int px[4];
		int py[4];

		const double a0 = base + _angle;
		px[0] = (int)(int64)(cos(a0) * radius);
		py[0] = (int)(int64)(sin(a0) * radius);

		const double a1v = 3.1415925 - base + _angle;
		px[1] = (int)(int64)(cos(a1v) * radius);
		py[1] = (int)(int64)(sin(a1v) * radius);

		const double a2v = a0 + 3.1415925;
		px[2] = (int)(int64)(cos(a2v) * radius);
		py[2] = (int)(int64)(sin(a2v) * radius);

		const double a3v = 6.283185 - base + _angle;
		px[3] = (int)(int64)(cos(a3v) * radius);
		py[3] = (int)(int64)(sin(a3v) * radius);

		for (int i = 0; i < 4; i++) {
			px[i] += cx;
			py[i] += cy;
		}

		vrtLine(7895240, 0xFFFFFFFF, px[0], py[0], px[1], py[1]);
		vrtLine(7895240, 0xFFFFFFFF, px[1], py[1], px[2], py[2]);
		vrtLine(7895240, 0xFFFFFFFF, px[2], py[2], px[3], py[3]);
		vrtLine(7895240, 0xFFFFFFFF, px[3], py[3], px[0], py[0]);
	} else {
		vrtLine(7895240, 0xFFFFFFFF, rc.left, rc.top, rc.right, rc.top);
		vrtLine(7895240, 0xFFFFFFFF, rc.left, rc.top, rc.left, rc.bottom);
		vrtLine(7895240, 0xFFFFFFFF, rc.left, rc.bottom, rc.right, rc.bottom);
		vrtLine(7895240, 0xFFFFFFFF, rc.right, rc.bottom, rc.right, rc.top);
	}

	drawText(_name.c_str(), rc.left, rc.bottom);

	return 0;
}

// ScrollBinder_releaseBody (455920)
void CScrollBinder::releaseBody() {
	if (_plane) {
		odeJointDestroy(_plane);
		_plane = nullptr;
	}
	if (_body) {
		odeBodyDestroy(_body);
		_body = nullptr;
	}
	if (_geom) {
		odeGeomDestroy(_geom);
		_geom = nullptr;
	}
}

// ScrollBinder_attachBody (455600)
int CScrollBinder::attachBody(PhysWorld *world) {
	releaseBody();
	_body = odeBodyCreate(world);
	if ((CGameObject_getFlags(this) & kFlagFreeRotation) == 0) {
		_plane = odeJointCreatePlane2D(world, nullptr);
		odeJointAttach(_plane, _body, nullptr);
	}
	if (_geom) {
		odeGeomDestroy(_geom);
		_geom = nullptr;
	}
	LPRect r = worldRect(this);
	_geom = odeCreateBox(nullptr, (r.right - r.left) * kBinderScale, (r.bottom - r.top) * kBinderScale, 1.0);
	odeGeomSetBody(_geom, _body);
	float x = (float)((r.left + r.right) * kBinderHalfScale);
	float y = (float)((r.top + r.bottom) * kBinderHalfScale);
	odeBodySetPosition(_body, (double)x, (double)y, 0.0);
	odeGeomSetPosition(_geom, (double)x, (double)y, 0.0);
	if (CGameObject_getFlags(this) & kFlagStatic)
		odeBodyDisable(_body);
	if (CGameObject_getFlags(this) & kFlagFreeRotation) {
		double rot[12];
		odeRFromAxisAndAngle(rot, 0.0, 0.0, 1.0, (double)_angle);
		odeBodySetRotation(_body, rot);
		odeGeomSetRotation(_geom, rot);
	}
	odeBodySetGravityMode(_body, 0);
	return 1;
}

// ScrollBinder_update (455980)
int CScrollBinder::afterMove(int ms) {
	CRegion *region = CGameObject_getRegion(this);
	LPPoint origin;
	Region_getOrigin(region, &origin);
	LPRect r = worldRect(this);
	const double *p = odeGeomGetPosition(_geom);
	LPPoint pos;
	pos.y = p[1] * kBinderToPixel + origin.y - (r.bottom + r.top) * 0.5;
	pos.x = p[0] * kBinderToPixel + origin.x - (r.right + r.left) * 0.5;
	pos.z = origin.z;
	_curState._pos = pos;
	Region_setOrigin(region, _curState._pos);
	return 0;
}

// ScrollBinder_setPos (455E70)
int CScrollBinder::setPosition(int x, int y) {
	_curState._pos.x = (double)x;
	_curState._pos.y = (double)y;
	_curState._pos.z = 0.0;
	Region_setPos(CGameObject_getRegion(this), x, y);
	if (_geom) {
		const double *p = odeGeomGetPosition(_geom);
		odeGeomSetPosition(_geom, (double)x * kBinderScale, (double)y * kBinderScale, p[2]);
	}
	return 0;
}

// ScrollBinder_setPos3 (455F10)
void CScrollBinder::moveBodyTo(int x, int y) {
	CScrollBinder::setPosition(x, y);
	CRegion *region = CGameObject_getRegion(this);
	LPPoint origin;
	Region_getOrigin(region, &origin);
	origin.x = (double)x;
	origin.y = (double)y;
	Region_setOrigin(region, origin);
	LPRect r = worldRect(this);
	odeGeomSetPosition(_geom, (r.left + r.right) * kBinderHalfScale, (r.top + r.bottom) * kBinderHalfScale, 0.0);
}

// Composite_ctorDefault (456100)
CComposite::CComposite() {
}

// Composite_attachBody (4564D0)
int CComposite::attachBody(PhysWorld *world) {
	if (!CPhysicalObject::attachBody(world))
		return 0;
	for (uint i = 0; i < _geoms.size(); i++) {
		LPRect r;
		Region_getWorldPointRect(_geoms[i], &r);
		PhysGeom *box = odeCreateBox(nullptr, (r.right - r.left) * kPixelToMeter, (r.bottom - r.top) * kPixelToMeter, 1.0);
		odeGeomSetBody(box, _body);
		_geom = box;
	}
	LPRect r = worldRect(this);
	odeGeomSetPosition(_geom, (r.left + r.right) * kHalfPixelToMeter, (r.top + r.bottom) * kHalfPixelToMeter, 0.0);
	return 1;
}

// Composite_updateBounds (456760): the rectangle of the region grows to hold the geoms
int CComposite::postLoad() {
	CFloatRect bounds = _region._data;

	for (uint i = 0; i < _geoms.size(); i++) {
		const CFloatRect &rect = _geoms[i]->_data;

		if (bounds._left > rect._left)
			bounds._left = rect._left;

		if (bounds._right < rect._right)
			bounds._right = rect._right;

		if (bounds._top > rect._top)
			bounds._top = rect._top;

		if (bounds._bottom < rect._bottom)
			bounds._bottom = rect._bottom;
	}

	_region._data = bounds;

	return 1;
}

// Composite_serialize (456210)
int CComposite::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	if (!flag)
		return 0;

	if (save) {
		Serializable_saveArray(node, "m_aGeoms", _geoms, flag);

		return 0;
	}

	GameVar *array = Serializable_findMember(node, "m_aGeoms");

	if (!array)
		return 0;

	for (GameVar *child = array->_subVars; child; child = child->_nextVarObj) {
		CSerializable *object = Serializable_createByName(child->_varName.c_str());

		if (!object)
			continue;

		object->serialize(child, 0, flag);
		_geoms.push_back(static_cast<CRegion *>(object));
	}

	return 0;
}

} // End of namespace Lostpilots

} // End of namespace NGI
