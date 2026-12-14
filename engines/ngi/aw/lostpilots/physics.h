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

#ifndef NGI_LOSTPILOTS_PHYSICS_H
#define NGI_LOSTPILOTS_PHYSICS_H

#include "common/scummsys.h"

// The ODE 0.5 calls of lostpilots.exe (physics.cpp is the only file that includes the ODE headers).
// Names are the ODE names with the prefix ode (odeBodyAddForce is dBodyAddForce); the exe address
// of the ODE function is in the comment of the definition. Numbers are doubles, handles opaque.

namespace NGI {

namespace Lostpilots {

struct PhysWorld;
struct PhysSpace;
struct PhysBody;
struct PhysGeom;
struct PhysJoint;
struct PhysJointGroup;

// dMass: mass, c[4], I[12]
struct PhysMass {
	double _d[17];
};

// dJointFeedback: f1, t1, f2, t2 (dVector3 is four doubles)
struct PhysJointFeedback {
	double _f1[4];
	double _t1[4];
	double _f2[4];
	double _t2[4];
};

// the contact geoms that dCollide fills for the scene (two of them, skip is sizeof(dContactGeom))
struct PhysContactBuf {
	double _d[32];
};

// CFloatPoint and CFloatRect of the exe: doubles
struct LPPoint {
	double x;
	double y;
	double z;
};

struct LPRect {
	double left;
	double top;
	double right;
	double bottom;
};

// joint parameters (dParamLoStop ...)
enum PhysParam {
	kParamLoStop = 0,
	kParamHiStop = 1,
	kParamVel = 2,
	kParamFMax = 3,
	kParamFudgeFactor = 4,
	kParamBounce = 5,
	kParamCFM = 6,
	kParamStopERP = 7,
	kParamStopCFM = 8
};

// geom classes (dGeomGetClass)
enum PhysGeomClass {
	kGeomSphere = 0,
	kGeomBox = 1
};

// world (ode.cpp)
PhysWorld *odeWorldCreate();										// dWorldCreate (4BB8E0)
void odeWorldDestroy(PhysWorld *world);								// dWorldDestroy (4BB980)
void odeWorldSetGravity(PhysWorld *world, double x, double y, double z);			// dWorldSetGravity (4BBA20)
void odeWorldQuickStep(PhysWorld *world, double stepSize);					// dWorldQuickStep (4BBA70)
void odeWorldSetContactMaxCorrectingVel(PhysWorld *world, double vel);				// 4BBAE0
void odeWorldSetContactSurfaceLayer(PhysWorld *world, double depth);				// 4BBB30
PhysJointGroup *odeJointGroupCreate(int maxSize);						// 4BB580
void odeJointGroupDestroy(PhysJointGroup *group);						// 4BB5C0
void odeJointGroupEmpty(PhysJointGroup *group);							// 4BB620

// bodies
PhysBody *odeBodyCreate(PhysWorld *world);							// dBodyCreate (4BA8A0)
void odeBodyDestroy(PhysBody *body);								// 4BAA50
void odeBodySetPosition(PhysBody *body, double x, double y, double z);				// 4BAB60
void odeBodySetRotation(PhysBody *body, const double *r);					// 4BABE0 (dMatrix3: 12 doubles)
void odeBodySetQuaternion(PhysBody *body, const double *q);					// 4BACB0 (4 doubles)
const double *odeBodyGetQuaternion(PhysBody *body);						// 4BAE20
void odeBodySetLinearVel(PhysBody *body, double x, double y, double z);				// 4BAD60
void odeBodySetAngularVel(PhysBody *body, double x, double y, double z);			// 4BADC0
const double *odeBodyGetLinearVel(PhysBody *body);						// 4BAE50
const double *odeBodyGetAngularVel(PhysBody *body);						// 4BAE80
void odeBodySetMass(PhysBody *body, const PhysMass *mass);
void odeBodyGetMass(PhysBody *body, PhysMass *mass);						// 4BAF40
void odeBodyAddForce(PhysBody *body, double fx, double fy, double fz);				// 4BAF80
void odeBodyAddTorque(PhysBody *body, double fx, double fy, double fz);
const double *odeBodyGetForce(PhysBody *body);							// 4BB040
void odeBodySetForce(PhysBody *body, double x, double y, double z);				// 4BB070
int odeBodyGetNumJoints(PhysBody *body);							// 4BB0D0
PhysJoint *odeBodyGetJoint(PhysBody *body, int index);						// 4BB110
void odeBodyDisable(PhysBody *body);								// 4BB160
int odeBodyIsEnabled(PhysBody *body);								// 4BB190
void odeBodySetGravityMode(PhysBody *body, int mode);						// 4BB1C0
int odeBodyGetGravityMode(PhysBody *body);							// 4BB200

// masses (mass.cpp)
void odeMassSetZero(PhysMass *mass);								// 4BBBC0
void odeMassSetParameters(PhysMass *mass, double themass, double cgx, double cgy, double cgz,
		double i11,
		double i22,
		double i33,
		double i12,
		double i13,
		double i23);
void odeMassSetBoxTotal(PhysMass *mass, double totalMass, double lx, double ly, double lz);

// joints
PhysJoint *odeJointCreateHinge(PhysWorld *world, PhysJointGroup *group);
PhysJoint *odeJointCreateSlider(PhysWorld *world, PhysJointGroup *group);
PhysJoint *odeJointCreateFixed(PhysWorld *world, PhysJointGroup *group);
PhysJoint *odeJointCreatePlane2D(PhysWorld *world, PhysJointGroup *group);			// dJointCreatePlane2D (4BBB80)
void odeJointDestroy(PhysJoint *joint);								// 4BB510
void odeJointAttach(PhysJoint *joint, PhysBody *body1, PhysBody *body2);			// 4BB700
PhysBody *odeJointGetBody(PhysJoint *joint, int index);						// 4BB820
void odeJointSetFeedback(PhysJoint *joint, PhysJointFeedback *feedback);
PhysJointFeedback *odeJointGetFeedback(PhysJoint *joint);
void odeJointSetHingeAnchor(PhysJoint *joint, double x, double y, double z);
void odeJointSetHingeAxis(PhysJoint *joint, double x, double y, double z);
void odeJointSetSliderAxis(PhysJoint *joint, double x, double y, double z);
void odeJointGetSliderAxis(PhysJoint *joint, double *result);					// result: 4 doubles
void odeJointSetSliderParam(PhysJoint *joint, int param, double value);
double odeJointGetSliderParam(PhysJoint *joint, int param);
double odeJointGetSliderPosition(PhysJoint *joint);
void odeJointSetFixed(PhysJoint *joint);							// dJointSetFixed

// geoms (collision_kernel.cpp, collision_std.cpp)
PhysGeom *odeCreateBox(PhysSpace *space, double lx, double ly, double lz);			// 4C1050
PhysGeom *odeCreateCCylinder(PhysSpace *space, double radius, double length);			// 4C12D0
PhysGeom *odeCreateRay(PhysSpace *space, double length);
PhysGeom *odeCreateGeomTransform(PhysSpace *space);
void odeGeomBoxGetLengths(PhysGeom *box, double *result);					// 3 doubles (4C1140)
void odeGeomBoxSetLengths(PhysGeom *box, double lx, double ly, double lz);
double odeGeomSphereGetRadius(PhysGeom *sphere);
void odeGeomTransformSetGeom(PhysGeom *transform, PhysGeom *obj);
PhysGeom *odeGeomTransformGetGeom(PhysGeom *transform);
void odeGeomTransformSetCleanup(PhysGeom *transform, int mode);
void odeGeomSetBody(PhysGeom *geom, PhysBody *body);						// 4C5E00
PhysBody *odeGeomGetBody(PhysGeom *geom);
PhysGeom *odeGeomGetBodyNext(PhysGeom *geom);							// 4C5DC0
void odeGeomSetPosition(PhysGeom *geom, double x, double y, double z);				// 4C5F10
const double *odeGeomGetPosition(PhysGeom *geom);						// 4C6090
void odeGeomSetRotation(PhysGeom *geom, const double *r);					// 4C5FF0
const double *odeGeomGetRotation(PhysGeom *geom);
int odeGeomIsSpace(PhysGeom *geom);
int odeGeomGetClass(PhysGeom *geom);								// 4C6170
void odeGeomDestroy(PhysGeom *geom);								// 4C5DD0

// rotation.cpp
void odeRFromAxisAndAngle(double *r, double ax, double ay, double az, double angle);		// 4C6540

// The game's own geom class dxLine (ode_dxLine.cpp): a one way line against a box
PhysGeom *dxLine_create(PhysSpace *space, double width, double height, double z, double thickness);	// 48BBA0
void dxLine_get(PhysGeom *line, double *result);						// 48BC50 (3 doubles)
double dxLine_getThickness(PhysGeom *line);							// 48BCC0

// dCollide of the scene: both geoms, two contacts at most; returns the count (4C5880)
int odeCollide(PhysGeom *g1, PhysGeom *g2, PhysContactBuf *contacts);
// normal of contact i (x, y, z)
void odeContactNormal(const PhysContactBuf *contacts, int i, double *normal);
// dJointCreateContact for contact i of the buffer (mode 26, mu 0) between body1 and body2 (4BB480)
void odeContactJoint(PhysWorld *world, PhysJointGroup *group, const PhysContactBuf *contacts, int i, double erp, double cfm,
		PhysBody *body1,
		PhysBody *body2);

} // End of namespace Lostpilots

} // End of namespace NGI

#endif
