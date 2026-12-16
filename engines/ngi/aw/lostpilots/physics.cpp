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

#define FORBIDDEN_SYMBOL_ALLOW_ALL

#include "engines/ngi/physics/ode/include/ode/ode.h"
#include "engines/ngi/physics/ode/src/joint.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/physics.h"

// The only file of lostpilots that includes ODE
// joint.cpp defines these with the joint type (no extern "C" in the vendored tree): declare them so
namespace NGI {
namespace ODE {
void dJointSetHingeAnchor(dxJointHinge *joint, dReal x, dReal y, dReal z);
void dJointSetHingeAxis(dxJointHinge *joint, dReal x, dReal y, dReal z);
dReal dJointGetSliderPosition(dxJointSlider *joint);
void dJointSetSliderAxis(dxJointSlider *joint, dReal x, dReal y, dReal z);
void dJointGetSliderAxis(dxJointSlider *joint, dVector3 result);
void dJointSetSliderParam(dxJointSlider *joint, int parameter, dReal value);
dReal dJointGetSliderParam(dxJointSlider *joint, int parameter);
void dJointSetFixed(dxJointFixed *joint);
} // End of namespace ODE
} // End of namespace NGI

namespace NGI {

namespace Lostpilots {

using namespace NGI::ODE;

static_assert(sizeof(dMass) == sizeof(PhysMass), "dMass");
static_assert(sizeof(dJointFeedback) == sizeof(PhysJointFeedback), "dJointFeedback");
static_assert(2 * sizeof(dContactGeom) <= sizeof(PhysContactBuf), "contact buffer");
static_assert(sizeof(dReal) == sizeof(double), "dReal is double");
static_assert((int)dParamLoStop == (int)kParamLoStop && (int)dParamHiStop == (int)kParamHiStop && (int)dParamVel == (int)kParamVel &&
		(int)dParamFMax == (int)kParamFMax && (int)dParamFudgeFactor == (int)kParamFudgeFactor && (int)dParamBounce == (int)kParamBounce &&
		(int)dParamCFM == (int)kParamCFM && (int)dParamStopERP == (int)kParamStopERP && (int)dParamStopCFM == (int)kParamStopCFM, "dParam");
static_assert((int)dSphereClass == (int)kGeomSphere && (int)dBoxClass == (int)kGeomBox, "geom classes");

#define W(x) reinterpret_cast<dWorldID>(x)
#define B(x) reinterpret_cast<dBodyID>(x)
#define G(x) reinterpret_cast<dGeomID>(x)
#define J(x) reinterpret_cast<dJointID>(x)
#define JG(x) reinterpret_cast<dJointGroupID>(x)
#define S(x) reinterpret_cast<dSpaceID>(x)
// the joint functions of ODE take their own joint type (the vendored tree has no extern "C")
#define JH(x) static_cast<dxJointHinge *>(J(x))
#define JS(x) static_cast<dxJointSlider *>(J(x))
#define JF(x) static_cast<dxJointFixed *>(J(x))

PhysWorld *odeWorldCreate() {
	return reinterpret_cast<PhysWorld *>(dWorldCreate());
}

void odeWorldDestroy(PhysWorld *world) {
	dWorldDestroy(W(world));
}

void odeWorldSetGravity(PhysWorld *world, double x, double y, double z) {
	dWorldSetGravity(W(world), x, y, z);
}

void odeWorldQuickStep(PhysWorld *world, double stepSize) {
	dWorldQuickStep(W(world), stepSize);
}

void odeWorldSetContactMaxCorrectingVel(PhysWorld *world, double vel) {
	dWorldSetContactMaxCorrectingVel(W(world), vel);
}

void odeWorldSetContactSurfaceLayer(PhysWorld *world, double depth) {
	dWorldSetContactSurfaceLayer(W(world), depth);
}

PhysJointGroup *odeJointGroupCreate(int maxSize) {
	return reinterpret_cast<PhysJointGroup *>(dJointGroupCreate(maxSize));
}

void odeJointGroupDestroy(PhysJointGroup *group) {
	dJointGroupDestroy(JG(group));
}

void odeJointGroupEmpty(PhysJointGroup *group) {
	dJointGroupEmpty(JG(group));
}

PhysBody *odeBodyCreate(PhysWorld *world) {
	return reinterpret_cast<PhysBody *>(dBodyCreate(W(world)));
}

void odeBodyDestroy(PhysBody *body) {
	dBodyDestroy(B(body));
}

void odeBodySetPosition(PhysBody *body, double x, double y, double z) {
	dBodySetPosition(B(body), x, y, z);
}

void odeBodySetRotation(PhysBody *body, const double *r) {
	dBodySetRotation(B(body), r);
}

void odeBodySetQuaternion(PhysBody *body, const double *q) {
	dBodySetQuaternion(B(body), q);
}

const double *odeBodyGetQuaternion(PhysBody *body) {
	return dBodyGetQuaternion(B(body));
}

void odeBodySetLinearVel(PhysBody *body, double x, double y, double z) {
	dBodySetLinearVel(B(body), x, y, z);
}

void odeBodySetAngularVel(PhysBody *body, double x, double y, double z) {
	dBodySetAngularVel(B(body), x, y, z);
}

const double *odeBodyGetLinearVel(PhysBody *body) {
	return dBodyGetLinearVel(B(body));
}

const double *odeBodyGetAngularVel(PhysBody *body) {
	return dBodyGetAngularVel(B(body));
}

void odeBodySetMass(PhysBody *body, const PhysMass *mass) {
	dBodySetMass(B(body), reinterpret_cast<const dMass *>(mass));
}

void odeBodyGetMass(PhysBody *body, PhysMass *mass) {
	dBodyGetMass(B(body), reinterpret_cast<dMass *>(mass));
}

void odeBodyAddForce(PhysBody *body, double fx, double fy, double fz) {
	dBodyAddForce(B(body), fx, fy, fz);
}

void odeBodyAddTorque(PhysBody *body, double fx, double fy, double fz) {
	dBodyAddTorque(B(body), fx, fy, fz);
}

const double *odeBodyGetForce(PhysBody *body) {
	return dBodyGetForce(B(body));
}

void odeBodySetForce(PhysBody *body, double x, double y, double z) {
	dBodySetForce(B(body), x, y, z);
}

int odeBodyGetNumJoints(PhysBody *body) {
	return dBodyGetNumJoints(B(body));
}

PhysJoint *odeBodyGetJoint(PhysBody *body, int index) {
	return reinterpret_cast<PhysJoint *>(dBodyGetJoint(B(body), index));
}

void odeBodyDisable(PhysBody *body) {
	dBodyDisable(B(body));
}

int odeBodyIsEnabled(PhysBody *body) {
	return dBodyIsEnabled(B(body));
}

void odeBodySetGravityMode(PhysBody *body, int mode) {
	dBodySetGravityMode(B(body), mode);
}

int odeBodyGetGravityMode(PhysBody *body) {
	return dBodyGetGravityMode(B(body));
}

void odeMassSetZero(PhysMass *mass) {
	dMassSetZero(reinterpret_cast<dMass *>(mass));
}

void odeMassSetParameters(PhysMass *mass, double themass, double cgx, double cgy, double cgz,
		double i11,
		double i22,
		double i33,
		double i12,
		double i13,
		double i23) {
	dMassSetParameters(reinterpret_cast<dMass *>(mass), themass, cgx, cgy, cgz, i11, i22, i33, i12, i13, i23);
}

void odeMassSetBoxTotal(PhysMass *mass, double totalMass, double lx, double ly, double lz) {
	dMassSetBoxTotal(reinterpret_cast<dMass *>(mass), totalMass, lx, ly, lz);
}

PhysJoint *odeJointCreateHinge(PhysWorld *world, PhysJointGroup *group) {
	return reinterpret_cast<PhysJoint *>(dJointCreateHinge(W(world), JG(group)));
}

PhysJoint *odeJointCreateSlider(PhysWorld *world, PhysJointGroup *group) {
	return reinterpret_cast<PhysJoint *>(dJointCreateSlider(W(world), JG(group)));
}

PhysJoint *odeJointCreateFixed(PhysWorld *world, PhysJointGroup *group) {
	return reinterpret_cast<PhysJoint *>(dJointCreateFixed(W(world), JG(group)));
}

PhysJoint *odeJointCreatePlane2D(PhysWorld *world, PhysJointGroup *group) {
	return reinterpret_cast<PhysJoint *>(dJointCreatePlane2D(W(world), JG(group)));
}

void odeJointDestroy(PhysJoint *joint) {
	dJointDestroy(J(joint));
}

void odeJointAttach(PhysJoint *joint, PhysBody *body1, PhysBody *body2) {
	dJointAttach(J(joint), B(body1), B(body2));
}

PhysBody *odeJointGetBody(PhysJoint *joint, int index) {
	return reinterpret_cast<PhysBody *>(dJointGetBody(J(joint), index));
}

void odeJointSetFeedback(PhysJoint *joint, PhysJointFeedback *feedback) {
	dJointSetFeedback(J(joint), reinterpret_cast<dJointFeedback *>(feedback));
}

PhysJointFeedback *odeJointGetFeedback(PhysJoint *joint) {
	return reinterpret_cast<PhysJointFeedback *>(dJointGetFeedback(J(joint)));
}

void odeJointSetHingeAnchor(PhysJoint *joint, double x, double y, double z) {
	dJointSetHingeAnchor(JH(joint), x, y, z);
}

void odeJointSetHingeAxis(PhysJoint *joint, double x, double y, double z) {
	dJointSetHingeAxis(JH(joint), x, y, z);
}

void odeJointSetSliderAxis(PhysJoint *joint, double x, double y, double z) {
	dJointSetSliderAxis(JS(joint), x, y, z);
}

void odeJointGetSliderAxis(PhysJoint *joint, double *result) {
	dJointGetSliderAxis(JS(joint), result);
}

void odeJointSetSliderParam(PhysJoint *joint, int param, double value) {
	dJointSetSliderParam(JS(joint), param, value);
}

double odeJointGetSliderParam(PhysJoint *joint, int param) {
	return dJointGetSliderParam(JS(joint), param);
}

double odeJointGetSliderPosition(PhysJoint *joint) {
	return dJointGetSliderPosition(JS(joint));
}

void odeJointSetFixed(PhysJoint *joint) {
	dJointSetFixed(JF(joint));
}

PhysGeom *odeCreateBox(PhysSpace *space, double lx, double ly, double lz) {
	return reinterpret_cast<PhysGeom *>(dCreateBox(S(space), lx, ly, lz));
}

PhysGeom *odeCreateCCylinder(PhysSpace *space, double radius, double length) {
	return reinterpret_cast<PhysGeom *>(dCreateCCylinder(S(space), radius, length));
}

PhysGeom *odeCreateRay(PhysSpace *space, double length) {
	return reinterpret_cast<PhysGeom *>(dCreateRay(S(space), length));
}

PhysGeom *odeCreateGeomTransform(PhysSpace *space) {
	return reinterpret_cast<PhysGeom *>(dCreateGeomTransform(S(space)));
}

void odeGeomBoxGetLengths(PhysGeom *box, double *result) {
	dGeomBoxGetLengths(G(box), result);
}

void odeGeomBoxSetLengths(PhysGeom *box, double lx, double ly, double lz) {
	dGeomBoxSetLengths(G(box), lx, ly, lz);
}

double odeGeomSphereGetRadius(PhysGeom *sphere) {
	return dGeomSphereGetRadius(G(sphere));
}

void odeGeomTransformSetGeom(PhysGeom *transform, PhysGeom *obj) {
	dGeomTransformSetGeom(G(transform), G(obj));
}

PhysGeom *odeGeomTransformGetGeom(PhysGeom *transform) {
	return reinterpret_cast<PhysGeom *>(dGeomTransformGetGeom(G(transform)));
}

void odeGeomTransformSetCleanup(PhysGeom *transform, int mode) {
	dGeomTransformSetCleanup(G(transform), mode);
}

void odeGeomSetBody(PhysGeom *geom, PhysBody *body) {
	dGeomSetBody(G(geom), B(body));
}

PhysBody *odeGeomGetBody(PhysGeom *geom) {
	return reinterpret_cast<PhysBody *>(dGeomGetBody(G(geom)));
}

PhysGeom *odeGeomGetBodyNext(PhysGeom *geom) {
	return reinterpret_cast<PhysGeom *>(dGeomGetBodyNext(G(geom)));
}

void odeGeomSetPosition(PhysGeom *geom, double x, double y, double z) {
	dGeomSetPosition(G(geom), x, y, z);
}

const double *odeGeomGetPosition(PhysGeom *geom) {
	return dGeomGetPosition(G(geom));
}

void odeGeomSetRotation(PhysGeom *geom, const double *r) {
	dGeomSetRotation(G(geom), r);
}

const double *odeGeomGetRotation(PhysGeom *geom) {
	return dGeomGetRotation(G(geom));
}

int odeGeomIsSpace(PhysGeom *geom) {
	return dGeomIsSpace(G(geom));
}

int odeGeomGetClass(PhysGeom *geom) {
	return dGeomGetClass(G(geom));
}

void odeGeomDestroy(PhysGeom *geom) {
	dGeomDestroy(G(geom));
}

void odeRFromAxisAndAngle(double *r, double ax, double ay, double az, double angle) {
	dRFromAxisAndAngle(r, ax, ay, az, angle);
}

// The geom class dxLine of ode_dxLine.cpp: 40 bytes of class data in the exe, five doubles
// width, height, z, unused, thickness
struct DxLineData {
	double _width;
	double _height;
	double _z;
	double _unused;
	double _thickness;
};

static int g_lineClass = -1;

// dxLine_getCollider (48C090)
static int dxLine_collide(dGeomID o1, dGeomID o2, int flags, dContactGeom *contact, int skip);

static int dxLine_collideCCylinder(dGeomID o1, dGeomID o2, int flags, dContactGeom *contact, int skip);

static dColliderFn *dxLine_getCollider(int num) {
	// dxLine_getColliderFunc (4A47C0): vladimir also collides with a capsule
	if (g_ngi->_gameVersion >= 200605 && num == dCCylinderClass)
		return dxLine_collideCCylinder;

	return num == dBoxClass ? dxLine_collide : nullptr;
}

// contactInit (4BE3B0) is the aabb function of the class: it does nothing
static void dxLine_aabb(dGeomID, dReal[6]) {
}

// dxLine_create (48BBA0)
PhysGeom *dxLine_create(PhysSpace *space, double width, double height, double z, double thickness) {
	if (g_lineClass == -1) {
		dGeomClass c;
		c.bytes = sizeof(DxLineData);
		c.collider = dxLine_getCollider;
		c.aabb = dxLine_aabb;
		c.aabb_test = nullptr;
		c.dtor = nullptr;
		g_lineClass = dCreateGeomClass(&c);
	}
	dGeomID geom = dCreateGeom(g_lineClass);
	if (space)
		dSpaceAdd(S(space), geom);
	DxLineData *data = static_cast<DxLineData *>(dGeomGetClassData(geom));
	data->_width = width;
	data->_height = height;
	data->_z = z;
	data->_thickness = thickness;
	return reinterpret_cast<PhysGeom *>(geom);
}

static void checkLine(dGeomID line) {
	if (!line || dGeomGetClass(line) != g_lineClass)
		dDebug(2, "argument not a line (%s:%d)", "D:\\Work\\arcadeworks\\src\\main\\ode_dxLine.cpp", 0);
}

// dxLine_get (48BC50)
void dxLine_get(PhysGeom *line, double *result) {
	checkLine(G(line));
	const DxLineData *data = static_cast<const DxLineData *>(dGeomGetClassData(G(line)));
	result[0] = data->_width;
	result[1] = data->_height;
	result[2] = data->_z;
}

// dxLine_getThickness (48BCC0)
double dxLine_getThickness(PhysGeom *line) {
	checkLine(G(line));
	return static_cast<const DxLineData *>(dGeomGetClassData(G(line)))->_thickness;
}

// dxLine_collide (48BD00)
static int dxLine_collide(dGeomID o1, dGeomID o2, int flags, dContactGeom *contact, int skip) {
	if (skip < (int)sizeof(dContactGeom))
		dDebug(1, "assertion \"skip >= (int)sizeof(dContactGeom)\" failed in %s:%d", "D:\\Work\\arcadeworks\\src\\main\\ode_dxLine.cpp", 0);

	dContactGeom *c2 = reinterpret_cast<dContactGeom *>(reinterpret_cast<char *>(contact) + skip);
	contact->g1 = o1;
	c2->g1 = o1;
	contact->g2 = o2;
	c2->g2 = o2;

	const dReal *pos = dGeomGetPosition(o1);
	const dReal *boxPos = dGeomGetPosition(o2);
	dVector3 half;
	dGeomBoxGetLengths(o2, half);
	half[0] = half[0] * 0.5;
	half[1] = half[1] * 0.5;
	half[2] = half[2] * 0.5;
	double thickness = dxLine_getThickness(reinterpret_cast<PhysGeom *>(o1));
	double line[3];
	dxLine_get(reinterpret_cast<PhysGeom *>(o1), line);

	for (int i = 0; i < 3; i++) {
		contact->normal[i] = 0;
		c2->normal[i] = 0;
	}

	// 4A4390: the sides touch too, and an end of the line inside the box counts as well
	const bool wide = g_ngi->_gameVersion >= 200605;

	if (line[1] == 0.0) {
		if (boxPos[1] - half[1] < pos[1] && half[1] + boxPos[1] > pos[1]) {
			double v = boxPos[0] - half[0];
			if (v - pos[0] < 0.0)
				v = half[0] + boxPos[0];

			bool hit = wide ? (v - line[0] - pos[0] <= 0.0 && v - pos[0] >= 0.0) : (v - line[0] - pos[0] < 0.0 && v - pos[0] > 0.0);

			if (wide && !hit) {
				v = pos[0];
				if (v - boxPos[0] + half[0] < 0.0)
					v = line[0] + pos[0];

				const double rel = v - boxPos[0];

				hit = rel - half[0] <= 0.0 && rel + half[0] >= 0.0;
			}

			if (hit) {
				contact->pos[0] = v;
				c2->pos[0] = v;
				contact->pos[1] = pos[1];
				c2->pos[1] = pos[1];
				contact->pos[2] = pos[2];
				c2->pos[2] = pos[2];
				double d = pos[1] - boxPos[1];
				if (d > 0.0) {
					double depth = half[1] - d;
					if (depth <= thickness) {
						contact->normal[1] = 1.0;
						c2->normal[1] = 1.0;
						contact->depth = depth;
						c2->depth = depth;
						return 2;
					}
				}
				if (d < 0.0 && -half[1] - d >= thickness) {
					double depth = d + half[1];
					contact->normal[1] = -1.0;
					c2->normal[1] = -1.0;
					contact->depth = depth;
					c2->depth = depth;
					return 2;
				}
			}
		}
	} else if (line[0] == 0.0 && boxPos[0] - half[0] < pos[0] && half[0] + boxPos[0] > pos[0]) {
		double v = boxPos[1] - half[1];
		if (v - pos[1] < 0.0)
			v = half[1] + boxPos[1];

		bool hit = wide ? (v - line[1] - pos[1] <= 0.0 && v - pos[1] >= 0.0) : (v - line[1] - pos[1] < 0.0 && v - pos[1] > 0.0);

		if (wide && !hit) {
			v = pos[1];
			if (v - boxPos[1] + half[1] < 0.0)
				v = line[1] + pos[1];

			const double rel = v - boxPos[1];

			hit = rel - half[1] <= 0.0 && rel + half[1] >= 0.0;
		}

		if (hit) {
			contact->pos[0] = pos[0];
			c2->pos[0] = pos[0];
			contact->pos[1] = v;
			c2->pos[1] = v;
			contact->pos[2] = pos[2];
			c2->pos[2] = pos[2];
			double d = pos[0] - boxPos[0];
			if (d > 0.0) {
				double depth = half[0] - d;
				if (depth <= thickness) {
					contact->normal[0] = 1.0;
					c2->normal[0] = 1.0;
					contact->depth = depth;
					c2->depth = depth;
					return 2;
				}
			}
			if (d < 0.0 && -half[0] - d >= thickness) {
				double depth = d + half[0];
				contact->normal[0] = -1.0;
				c2->normal[0] = -1.0;
				contact->depth = depth;
				c2->depth = depth;
				return 2;
			}
		}
	}
	return 0;
}

// dxLine_collideCCylinder (4A4180): a horizontal line against a capsule, only on the vladimir
static int dxLine_collideCCylinder(dGeomID o1, dGeomID o2, int flags, dContactGeom *contact, int skip) {
	if (skip < (int)sizeof(dContactGeom))
		dDebug(1, "assertion \"skip >= (int)sizeof(dContactGeom)\" failed in %s:%d", "D:\\Work\\arcadeworks\\src\\main\\ode_dxLine.cpp", 0);

	dContactGeom *c2 = reinterpret_cast<dContactGeom *>(reinterpret_cast<char *>(contact) + skip);
	contact->g1 = o1;
	c2->g1 = o1;
	contact->g2 = o2;
	c2->g2 = o2;

	for (int i = 0; i < 3; i++) {
		contact->normal[i] = 0;
		c2->normal[i] = 0;
	}

	const dReal *pos = dGeomGetPosition(o1);
	const dReal *capsulePos = dGeomGetPosition(o2);
	dReal radius = 0.0;
	dReal length = 0.0;

	dGeomCCylinderGetParams(o2, &radius, &length);

	const double thickness = dxLine_getThickness(reinterpret_cast<PhysGeom *>(o1));
	double line[3];

	dxLine_get(reinterpret_cast<PhysGeom *>(o1), line);

	if (line[1] != 0.0)
		return 0;

	if (capsulePos[1] - radius >= pos[1])
		return 0;

	if (radius + capsulePos[1] <= pos[1])
		return 0;

	const double x = capsulePos[0];

	if (x - line[0] - pos[0] >= 0.0 || x - pos[0] <= 0.0)
		return 0;

	contact->pos[0] = x;
	c2->pos[0] = x;
	contact->pos[1] = pos[1];
	c2->pos[1] = pos[1];
	contact->pos[2] = pos[2];
	c2->pos[2] = pos[2];

	const double d = pos[1] - capsulePos[1];

	if (d > 0.0) {
		const double depth = radius - d;

		if (depth <= thickness) {
			contact->normal[1] = 1.0;
			c2->normal[1] = 1.0;
			contact->depth = depth;
			c2->depth = depth;

			return 2;
		}
	}

	if (d >= 0.0 || -radius - d < thickness)
		return 0;

	const double depth = d + radius;

	contact->normal[1] = -1.0;
	c2->normal[1] = -1.0;
	contact->depth = depth;
	c2->depth = depth;

	return 2;
}

// dCollide (4C5880)
int odeCollide(PhysGeom *g1, PhysGeom *g2, PhysContactBuf *contacts) {
	return dCollide(G(g1), G(g2), 2, reinterpret_cast<dContactGeom *>(contacts), sizeof(dContactGeom));
}

void odeContactNormal(const PhysContactBuf *contacts, int i, double *normal) {
	const dContactGeom *c = reinterpret_cast<const dContactGeom *>(reinterpret_cast<const char *>(contacts) + i * sizeof(dContactGeom));
	normal[0] = c->normal[0];
	normal[1] = c->normal[1];
	normal[2] = c->normal[2];
}

// the dContact of Scene_sortAndCollide (44CBB0), Scene_updateObjects (44C8F0): mode 26, mu 0
void odeContactJoint(PhysWorld *world, PhysJointGroup *group, const PhysContactBuf *contacts, int i, double erp, double cfm,
		PhysBody *body1,
		PhysBody *body2) {
	dContact contact;
	memset(&contact, 0, sizeof(contact));
	contact.surface.mode = dContactFDir1 | dContactSoftERP | dContactSoftCFM;
	contact.surface.mu = 0;
	contact.surface.soft_erp = erp;
	contact.surface.soft_cfm = cfm;
	contact.geom = *reinterpret_cast<const dContactGeom *>(reinterpret_cast<const char *>(contacts) + i * sizeof(dContactGeom));
	dJointID joint = dJointCreateContact(W(world), JG(group), &contact);
	dJointAttach(joint, B(body1), B(body2));
}

} // End of namespace Lostpilots

} // End of namespace NGI
