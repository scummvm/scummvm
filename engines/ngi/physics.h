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

#ifndef NGI_PHYSICS_H
#define NGI_PHYSICS_H

#include "ngi/box2d/Box2D.h"

#include "common/array.h"
#include "common/hashmap.h"
#include "common/str.h"

#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/vector2.h"

namespace NGI {

// Android physics (Box2D): the glue around the imported Box2D 2.2.1 (docs/android-physics.md).
// Classes not ported yet are stubs from scripts/ngi_gen_stubs.py (each warns "STUB/untested").

class XmlNode;

/** Android SMaterial (CPhysMaterials, XML MATERIAL) */
struct Material {
	float _friction = 0.0f; // +0
	float _density = 0.0f; // +4
	float _restitution = 0.0f; // +8
	float _ignitability = 0.0f; // +12
	Common::String _name; // +16
	Common::String _description; // +20
};

/** Android CBoundBox: the world rectangle of a body in pixels and its Box2D box in meters */
struct BoundBox {
	Vector4 _worldRect = Vector4(); // +0
	Vector4 _reserved = Vector4(); // +16, cleared by GetBoundBox, never read
	b2AABB _aabb = b2AABB(); // +32

	BoundBox() {}
	void setWorldRect(const Vector4 &rect); // 117140
	Vector4 getWorldRect() const; // 11715E
	Vector2 getCenter() const; // 11719A
	Vector4 getLocalRect() const; // 1171D2
	void setAABB(const b2AABB &aabb); // 11722C
	const b2AABB &getAABB() const; // 11724A
	bool intersect(const b2AABB &aabb) const; // 11724E
	bool intersect(const BoundBox &box) const; // 117354
};

/** Android SGeomParams: the parameters of a geometry (CPhysGround builds its edges from them) */
struct GeomParams {
	int _type = -1; // +0
	float _x = 0.0f; // +4
	float _y = 0.0f; // +8
	float _left = -10.0f; // +12, the defaults are as the constructor stores them (11525C)
	float _top = 10.0f; // +16
	float _right = -10.0f; // +20
	float _bottom = 10.0f; // +24
	float _radius = 10.0f; // +28
	Common::Array<Vector2> _points; // +32
	uint32 _categoryBits; // +44
	uint32 _maskBits; // +48
	Material _material; // +52

	GeomParams(); // 11525C
};

/** Android SPhysObjParams: the parameters of a physical object (XML PHYSOBJ) */
struct PhysObjParams {
	int _id = 0; // +0
	float _x = 0.0f; // +4
	float _y = 0.0f; // +8
	float _velocityX = 0.0f; // +12
	float _velocityY = 0.0f; // +16
	float _forceX = 0.0f; // +20
	float _forceY = 0.0f; // +24
	float _linearDamping = 0.0f; // +28
	float _angularDamping = 0.1f; // +32
	int _physFlags = 5; // +36: 2 static, 4 rotatable
	uint32 _categoryBits; // +40
	uint32 _maskBits; // +44
	Material _material; // +48

	PhysObjParams(); // 117A18
};

class PhysListener;
class PhysicalObject;
class PhysGround;
class PhysMaterials;
class VisForPhys;
class JointBuilder;
class Geom;
class GeomBox;
class GeomCircle;
class GeomEdge;
class GeomPolygon;
class GeomTriangle;
class GeomRegion;
class Joint;
class JointDef;
class JointDistanceDef;
class JointRevoluteDef;
class JointRopeDef;
class JointWeldDef;
class JointWheelDef;
class PhysDebugDraw;
class PhysController;
class PhysRegistrator;
class QueryGeomsInRegion;

/** Android CPhysListener: the Box2D world of a scene (XML PHYSICS), b2ContactListener */
class PhysListener {
public:
	PhysListener();
	PhysListener(Scene *arg2);
	virtual ~PhysListener() {}
	int beginContact(int arg2); // 118910
	int endContact(int arg2); // 11896A
	int postSolve(uint32 *arg2, int arg3); // 1189C4
	int initWorld(); // 118BA4
	int getWorld(); // 118C28
	int onShow(); // 118C2C
	void clearWorld(); // 118C34
	void onHide(); // 118C6A
	void render(); // 118C72
	int findPhysicalObject(uint32 arg2); // 118C78
	int findPhysicalObject(float arg2, float arg3); // 118C98
	float onMouseLDown(uint32 arg2, void *arg3); // 118D38
	int onMouseLUp(void *arg2); // 118E42
	void onMouseMove(uint32 arg2, float arg3, float arg4); // 118E5C
	void fixtureDestroyed(int arg2); // 118EB0
	void setScale(int arg2, int arg3); // 118ED4
	void createGround(float arg2, float arg3, int arg4, float arg5); // 118F40
	PhysListener *getWorldRegion(int arg2); // 119098
	int init(void *arg2); // 119118
	int preSolve(uint32 *arg2, int arg3); // 119568
	PhysListener *removeObject(PhysicalObject *arg2, int arg3); // 1196FE
	void checkOutworldObjects(); // 1197CE
	void doStep(); // 119854
	int update(uint32 arg2); // 1199C8
	void findGeomsInRegion(int arg2, int arg3, int arg4, float arg5, Geom ***arg6); // 119AD4
	void findObjectsInRegion(int arg2, int arg3, int arg4, int arg5, int *arg6); // 119B60
};

/** Android CPhysicalObject (XML PHYSOBJ): a body with geometries */
class PhysicalObject : public GameObject {
public:
	PhysicalObject();
	PhysicalObject(Scene *arg2);
	PhysicalObject(char **arg2);
	~PhysicalObject() override {}
	int processMessage(Command *arg2); // 116DC4
	using GameObject::setPos;
	void setPos(uint32 arg2); // 116DD2
	void clearPhysics(); // 116DE8
	int removeThis(); // 116E06
	void render(uint32 arg2, uint32 arg3); // 116E40
	int init(uint32 *arg2); // 116E6A
	void setPos(float arg2, float arg3, float arg4); // 116FCC
	float initPhysics(); // 11703C
	PhysicalObject *getRect(int arg2); // 11716C
	int getPhysListener(); // 117368
	void update(); // 11736E
	void addForce(int arg2); // 117398
	int setVel(float arg2, float arg3, float arg4); // 1173B0
	void getVel(int arg2); // 1173D0
	int getRotation(); // 1173EA
	int setRotation(float arg2); // 1173FA
	PhysicalObject *getPos(int arg2); // 117418
	int setGravityScale(float arg2); // 117448
	int setGravityMode(int arg2); // 117458
	void physicalStop(); // 117474
	void calcB2AABB(int arg2); // 1174B0
	PhysicalObject *getBoundBox(int arg2); // 117548
	float setMass(float arg2); // 1175C4
	int getMass(); // 117612
	int scale(int arg2, int arg3, int arg4, int arg5); // 117618
	int scale(float arg2); // 11764A
	void setMaskBits(int arg2); // 117666
	void setCategoryBits(int arg2); // 11767A
	int setSensor(int arg2); // 11768E
	float setRotatable(int arg2); // 1176AA
	int getRotatable(); // 1176D8
	PhysicalObject *getVertexsAt(int arg2, int arg3); // 1176E0
	void removeGeom(Geom *arg2); // 117D4C
	void removeGeom(int arg2); // 117DD8
	uint32 init(void *arg2); // 117E88
	void addGeom(Geom *arg2); // 11813C
};

/** Android CPhysGround: XML PHYSGROUND: the static ground */
class PhysGround : public PhysicalObject {
public:
	PhysGround();
	PhysGround(Scene *arg2);
	~PhysGround() override {}
	PhysicalObject *initPhysics(); // 115A10
	void addPoint(uint32 arg2, uint32 arg3); // 115BA8
	uint32 init(void *arg2); // 115BD4
};

/** Android CPhysMaterials (CSingleton): the material table (built in ones and XML MATERIALS) */
class PhysMaterials {
public:
	PhysMaterials(); // 116814
	virtual ~PhysMaterials() {}
	void setMaterial(const Common::String &name, const Material &material); // 11678A
	void setMaterials(const XmlNode &node); // 116B9C
	Material getMaterial(const Common::String &name); // 116D10

private:
	Common::HashMap<Common::String, Material> _materials; // +8
};

/** Android CVisForPhys: the picture of a geometry */
class VisForPhys {
public:
	VisForPhys();
	VisForPhys(void *arg2, Geom *arg3);
	VisForPhys(VisForPhys *arg2, Geom *arg3);
	virtual ~VisForPhys() {}
	void setPos(float arg2, float arg3); // 1140E4
	int setZ(float arg2); // 114132
	int setRotate(); // 114830
	float recalcVisible(); // 114928
	void setVisibleObj(bool arg2); // 114AA8
	void onRender(float arg2, float arg3); // 114D40
};

/** Android CJointBuilder: builds the joints of a PHYSOBJ */
class JointBuilder {
public:
	JointBuilder();
	JointBuilder(PhysListener *arg2);
	virtual ~JointBuilder() {}
	void *buildJoint(void *arg2); // 116284
};

/** Android IGeom: a shape of a physical object */
class Geom {
public:
	Geom();
	Geom(PhysicalObject *arg2);
	Geom(VisForPhys **arg2);
	virtual ~Geom() {}
	void scale(); // 113C46
	void getVertices(); // 113C54
	int setPhysObject(int arg2); // 11468C
	void setPos(float arg2, float arg3); // 11481A
	int getPhysObj(); // 11482C
	int getVisObj(); // 11486E
	void setVisObj(VisForPhys *arg2); // 114872
	Geom *getWorldCenter(int arg2); // 114890
	int updateVis(float arg2, float arg3); // 1148D4
	void getRegion(int arg2); // 114918
	void getRegion(); // 114E58
	Geom *getBoundingBox(int arg2); // 114E5C
	void init(void *arg2); // 114EE4
	GeomParams *init(GeomParams *arg2); // 115760
};

/** Android IGeomBox */
class GeomBox : public Geom {
public:
	GeomBox();
	GeomBox(PhysicalObject *arg2);
	~GeomBox() override {}
	void *createGeom(); // 114414
	float scale(int arg2, int arg3, int arg4, int arg5); // 1144F4
	void init(void *arg2); // 1150BC
	GeomParams *init(GeomParams *arg2); // 11576A
	GeomBox *getVertices(int arg2); // 115838
};

/** Android IGeomCircle */
class GeomCircle : public Geom {
public:
	GeomCircle();
	GeomCircle(PhysicalObject *arg2);
	~GeomCircle() override {}
	void scale(); // 113D34
	void *createGeom(); // 113EFC
	void scale(float arg2, float arg3, int arg4); // 1142A4
	void init(void *arg2); // 115174
	GeomParams *init(GeomParams *arg2); // 11579E
};

/** Android IGeomEdge */
class GeomEdge : public Geom {
public:
	GeomEdge();
	GeomEdge(PhysicalObject *arg2);
	~GeomEdge() override {}
	void scale(int arg2, int arg3, int arg4, int arg5); // 113D80
	void *createGeom(); // 113F74
	void setPoints(int *arg2, int *arg3); // 114E9C
	void init(void *arg2); // 1151CC
	GeomParams *init(GeomParams *arg2); // 1157B8
};

/** Android IGeomPolygon */
class GeomPolygon : public Geom {
public:
	GeomPolygon();
	GeomPolygon(PhysicalObject *arg2);
	~GeomPolygon() override {}
	void getRect(int arg2, int arg3); // 113C80
	GeomPolygon *getVertices(int arg2); // 113E38
	void *createGeom(); // 11401C
	float scale(int arg2, int arg3, int arg4, int arg5); // 114348
	void init(void *arg2); // 115060
	void init(uint32 arg2, uint32 arg3); // 1157D2
};

/** Android IGeomTriangle */
class GeomTriangle : public Geom {
public:
	GeomTriangle();
	GeomTriangle(PhysicalObject *arg2);
	~GeomTriangle() override {}
	void *createGeom(); // 11416C
	float scale(int arg2, int arg3, int arg4, int arg5); // 1145C0
	void update(uint32 arg2); // 11484A
	void init(void *arg2); // 115118
	GeomParams *init(GeomParams *arg2); // 115784
	GeomTriangle *getVertices(int arg2); // 1158FC
};

/** Android CGeomRegion */
class GeomRegion {
public:
	GeomRegion();
	virtual ~GeomRegion() {}
	GeomRegion *getSize(float *arg2); // 11414A
	GeomRegion *getLocalCenter(float *arg2); // 114318
};

/** Android IJoint */
class Joint {
public:
	Joint();
	Joint(int arg2);
	virtual ~Joint() {}
	int getWorld(); // 115D68
	void init(); // 115D74
	int createJoint(); // 115E68
	int destroyJoint(); // 115E90
	void removeThis(); // 115ECC
	int setBodies(int arg2, int arg3); // 115EE6
	int getBody1Id(); // 115EEC
	int getBody2Id(); // 115EF0
};

/** Android IJointDef */
class JointDef {
public:
	JointDef();
	virtual ~JointDef() {}
};

/** Android CJointDistanceDef */
class JointDistanceDef : public JointDef {
public:
	JointDistanceDef();
	~JointDistanceDef() override {}
	void *createJoint(Joint *arg2); // 10C05C
};

/** Android CJointRevoluteDef */
class JointRevoluteDef : public JointDef {
public:
	JointRevoluteDef();
	~JointRevoluteDef() override {}
	void *createJoint(Joint *arg2); // 10BF48
};

/** Android CJointRopeDef */
class JointRopeDef : public JointDef {
public:
	JointRopeDef();
	~JointRopeDef() override {}
	void *createJoint(Joint *arg2); // 10C160
};

/** Android CJointWeldDef */
class JointWeldDef : public JointDef {
public:
	JointWeldDef();
	~JointWeldDef() override {}
	void *createJoint(Joint *arg2); // 10C0E8
};

/** Android CJointWheelDef */
class JointWheelDef : public JointDef {
public:
	JointWheelDef();
	~JointWheelDef() override {}
	void *createJoint(Joint *arg2); // 10BFD4
};

/** Android CPhysDebugDraw: b2Draw implementation (RenderDbg of the world) */
class PhysDebugDraw {
public:
	PhysDebugDraw();
	virtual ~PhysDebugDraw() {}
	int setScale(int arg2, int arg3); // 1181F8
	int setScroll(int arg2, int arg3); // 118202
	void drawString(int arg2, int arg3, char *arg4, int arg5); // 11820C
	void drawPolygon(float *arg2, int arg3, int *arg4); // 1182D0
	void drawSolidPolygon(float *arg2, int arg3, int *arg4); // 1183E6
	void drawCircle(float *arg2, float arg3, int *arg4); // 1184F8
	void drawSolidCircle(float *arg2, float arg3, int arg4, int *arg5); // 118576
	void drawSegment(float *arg2, float *arg3, int *arg4); // 1185F4
	void drawTransform(float *arg2); // 118684
	void drawPoint(float *arg2, int arg3, int *arg4); // 1187B8
	void drawAABB(float *arg2, int *arg3); // 11881C
};

/** Android IPhysController: base of the scene physics logic */
class PhysController {
public:
	PhysController();
	virtual ~PhysController() {}
};

/** Android CPhysRegistrator (CSingleton): category bits by name (1, 0xFFFF, 2, 4 ..) */
class PhysRegistrator {
public:
	PhysRegistrator(); // 1178B0
	virtual ~PhysRegistrator() {}
	uint32 getCategory(const Common::String &name) const; // 1170FC
	uint32 registerCategory(const Common::String &name); // 117804

private:
	Common::HashMap<Common::String, uint32> _categories; // +8
	uint32 _nextBit; // +32
};

/** Android QueryGeomsInRegion: b2QueryCallback */
class QueryGeomsInRegion {
public:
	QueryGeomsInRegion();
	virtual ~QueryGeomsInRegion() {}
	int reportFixture(Geom **arg2, Geom *arg3); // 1196AC
};

} // End of namespace NGI

#endif // NGI_PHYSICS_H
