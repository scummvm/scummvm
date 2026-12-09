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

#include "ngi/gobject.h"
#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/vector2.h"

namespace NGI {

// Android physics (Box2D): the glue around the imported Box2D 2.2.1 (docs/android-physics.md)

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

/** Android ContactPoint: a point of a contact (kept by CPhysListener::PreSolve) */
struct ContactPoint {
	b2Fixture *_fixtureA = nullptr; // +0
	b2Fixture *_fixtureB = nullptr; // +4
	b2Vec2 _normal = b2Vec2(0.0f, 0.0f); // +8
	b2Vec2 _position = b2Vec2(0.0f, 0.0f); // +16
	b2PointState _state = b2_nullState; // +24
};

/** Android _COLLISION_INFO: what a physical object is told about a contact */
struct CollisionInfo {
	PhysicalObject *_other = nullptr; // +0: the object on the other side
	Geom *_otherGeom = nullptr; // +4: its geometry (Begin and EndContact)
	ContactPoint _point; // +8 (PreSolve)
	const b2ContactImpulse *_impulse = nullptr; // +36 (PostSolve)
	b2Contact *_contact = nullptr; // +40
};

/** Android CPhysicalObject (XML PHYSOBJ): a body with geometries */
class PhysicalObject : public GameObject {
public:
	explicit PhysicalObject(Scene *scene); // 117B30
	explicit PhysicalObject(PhysicalObject *source); // 117C60
	~PhysicalObject() override; // 116F08
	using GameObject::setPos;

	void init(const XmlNode &node) override; // 117E88
	int processMessage(Command *command) override; // 116DC4
	void removeThis() override; // 116E06
	virtual void init(const PhysObjParams &params); // 116E6A
	virtual void initPhysics(); // 11703C
	virtual void clearPhysics(); // 116DE8
	virtual void update(uint32 elapsed); // 11736E
	virtual void render(const Vector2 &scroll); // 116E40
	virtual void onCollide(CollisionInfo &info) {} // 116DC8
	virtual void beginContact(CollisionInfo &info) {} // 116DCA
	virtual void endContact(CollisionInfo &info) {} // 116DCC
	virtual void preSolve(CollisionInfo &info) {} // 116DCE
	virtual void postSolve(CollisionInfo &info) {} // 116DD0
	virtual void setPos(Vector2 pos); // 116FCC
	virtual void setPos(float x, float y); // 116DD2
	virtual BoundBox getBoundBox() const; // 117548
	virtual Vector4 getRect() const; // 11716C

	PhysListener *getPhysListener() const; // 117368
	void addForce(const Vector2 &force); // 117398
	void setVel(float x, float y); // 1173B0
	Vector2 getVel() const; // 1173D0
	float getRotation() const; // 1173EA
	void setRotation(float angle); // 1173FA
	Vector2 getPos() const; // 117418
	void setGravityScale(float scale); // 117448
	void setGravityMode(bool enable); // 117458
	void physicalStop(); // 117474
	b2AABB calcB2AABB() const; // 1174B0
	void setMass(float mass); // 1175C4
	float getMass() const; // 117612
	void scale(const Vector4 &rect); // 117618
	void scale(float value); // 11764A
	void setMaskBits(uint32 bits); // 117666
	void setCategoryBits(uint32 bits); // 11767A
	void setSensor(bool sensor); // 11768E
	void setRotatable(bool rotatable); // 1176AA
	int getRotatable() const; // 1176D8
	Common::Array<Vector2> getVertexsAt(int index); // 1176E0
	void removeGeom(Geom *geom); // 117D4C
	void removeGeom(int type); // 117DD8
	void addGeom(Geom *geom); // 11813C

	PhysObjParams _params; // +40
	b2Body *_body = nullptr; // +112
	float _gravityScale = 1.0f; // +116
	Common::Array<Geom *> _geoms; // +120
};

/** Android CPhysGround: XML PHYSGROUND: the static ground, a chain of edges */
class PhysGround : public PhysicalObject {
public:
	explicit PhysGround(Scene *scene); // 115B40
	void init(const XmlNode &node) override; // 115BD4
	void initPhysics() override; // 115A10
	void addPoint(float x, float y); // 115BA8

	Common::Array<Vector2> _points; // +132
};

/** Android CPhysDebugDraw: b2Draw implementation, the outlines of the world (scaled, scrolled) */
class PhysDebugDraw : public b2Draw {
public:
	PhysDebugDraw(); // 1181CC
	void setScale(float x, float y); // 1181F8
	void setScroll(float x, float y); // 118202
	void drawString(int x, int y, const char *format, ...); // 11820C
	void DrawPolygon(const b2Vec2 *vertices, int32 vertexCount, const b2Color &color) override; // 1182D0
	void DrawSolidPolygon(const b2Vec2 *vertices, int32 vertexCount, const b2Color &color) override; // 1183E6
	void DrawCircle(const b2Vec2 &center, float32 radius, const b2Color &color) override; // 1184F8
	void DrawSolidCircle(const b2Vec2 &center, float32 radius, const b2Vec2 &axis, const b2Color &color) override; // 118576
	void DrawSegment(const b2Vec2 &p1, const b2Vec2 &p2, const b2Color &color) override; // 1185F4
	void DrawTransform(const b2Transform &xf) override; // 118684
	void drawPoint(const b2Vec2 &point, float size, const b2Color &color); // 1187B8
	void drawAABB(const b2AABB &aabb, const b2Color &color); // 11881C

	float _scaleX = 0.0f; // +8
	float _scaleY = 0.0f; // +12
	float _scrollX = 0.0f; // +16
	float _scrollY = 0.0f; // +20
};

/** Android IPhysController: base of the scene controllers, called by CPhysListener */
class PhysController : public GObject {
public:
	~PhysController() override {}
	virtual void jointDestroyed(b2Joint *joint) {}
	virtual void geomDestroyed(Geom *geom) {}
	virtual void beginContact(b2Contact *contact) {}
	virtual void endContact(b2Contact *contact) {}
	virtual void preSolve(b2Contact *contact, const b2Manifold *oldManifold) {}
	virtual void postSolve(b2Contact *contact, const b2ContactImpulse *impulse) {}
	virtual void onUpdatePhysics(uint32 elapsed) {}
	virtual void onPostSolvePhysics(uint32 elapsed) {}
	virtual void onInitPhysics() {}
	virtual void outWorldObjects(Common::Array<PhysicalObject *> &objects) {}
};

/** Android CDestructionListener: tells the physics listener about fixtures and joints that go */
class DestructionListener : public b2DestructionListener {
public:
	explicit DestructionListener(PhysListener *listener) : _listener(listener) {}
	void SayGoodbye(b2Joint *joint) override; // 118E96
	void SayGoodbye(b2Fixture *fixture) override; // 118EC8

	PhysListener *_listener; // +4
};

/** Android CPhysListener: the Box2D world of a scene (XML PHYSICS), b2ContactListener */
class PhysListener : public b2ContactListener {
public:
	explicit PhysListener(Scene *scene); // 119248
	~PhysListener() override; // 119358
	void BeginContact(b2Contact *contact) override; // 118910
	void EndContact(b2Contact *contact) override; // 11896A
	void PreSolve(b2Contact *contact, const b2Manifold *oldManifold) override; // 119568
	void PostSolve(b2Contact *contact, const b2ContactImpulse *impulse) override; // 1189C4

	void init(const XmlNode &node); // 119118
	/** CScene::CreateObjects for the PHYSOBJ and PHYSGROUND children of the node */
	void createObjects(const XmlNode &node);
	PhysicalObject *createObject(const XmlNode &node);
	void initWorld(); // 118BA4
	b2World *getWorld() const; // 118C28
	void onShow(); // 118C2C
	void clearWorld(); // 118C34
	void onHide(); // 118C6A
	void render(); // 118C72
	PhysicalObject *findPhysicalObject(uint32 id) const; // 118C78
	PhysicalObject *findPhysicalObject(float x, float y); // 118C98
	void onMouseLDown(uint32 id, const Vector2 &pos); // 118D38
	void onMouseRDown(uint32 id, const Vector2 &pos) {} // 118E40
	void onMouseLUp(const Vector2 &pos); // 118E42
	void onMouseRUp(uint32 id, const Vector2 &pos) {} // 118E5A
	void onMouseMove(uint32 id, float x, float y); // 118E5C
	void jointDestroyed(b2Joint *joint) {} // 118E94
	void fixtureDestroyed(b2Fixture *fixture); // 118EB0
	void setScale(const Vector2 &scale); // 118ED4
	Material getMaterial(const Common::String &name); // 118F0C
	void createGround(float x0, float y0, float x1, float y1); // 118F40
	Vector4 getWorldRegion() const; // 119098
	void removeObject(PhysicalObject *object); // 1196FE
	void addObject(PhysicalObject *object); // 1197C0
	void checkOutworldObjects(); // 1197CE
	void doStep(); // 119854
	void update(uint32 elapsed); // 1199C8
	Common::Array<Geom *> findGeomsInRegion(const Vector4 &region); // 119AD4
	void findObjectsInRegion(const Vector4 &region, Common::Array<PhysicalObject *> &objects); // 119B60

	Vector2 _gravity = Vector2(); // +20
	float _fps = 60.0f; // +28
	int _velocityIterations = 8; // +32
	int _positionIterations = 3; // +36
	int _drawShapes = 1; // +40
	int _drawJoints = 1; // +44
	int _drawAABBs = 0; // +48
	int _drawPairs = 0; // +52
	int _drawCentersOfMass = 0; // +72
	int _warmStarting = 1; // +84
	int _continuousPhysics = 1; // +88
	int _subStepping = 0; // +92
	bool _mouseEnabled = false; // +104
	bool _paused = false; // +105
	Vector4 _worldRegion = Vector4(); // +4
	Scene *_scene; // +108
	b2World *_world = nullptr; // +112
	b2Body *_ground = nullptr; // +116
	b2AABB _worldAABB = b2AABB(); // +120
	DestructionListener _destructionListener; // +136
	b2MouseJoint *_mouseJoint = nullptr; // +144
	b2Vec2 _mouseTarget = b2Vec2(0.0f, 0.0f); // +148
	PhysDebugDraw *_debugDraw = nullptr; // +156
	Common::Array<ContactPoint> _contacts; // +160
	uint _maxContacts = 2048; // +172
	float _accumulator = 0.0f; // +184
	bool _field188 = false; // +188
	Vector2 _scale = Vector2(); // +192
	Common::Array<PhysicalObject *> _objects; // +200
	JointBuilder *_jointBuilder = nullptr; // +212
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

/** Android CGeomRegion: the local rectangle of a geometry in pixels */
struct GeomRegion {
	float _left = 0.0f; // +0
	float _top = 0.0f; // +4
	float _right = 0.0f; // +8
	float _bottom = 0.0f; // +12

	Vector2 getSize() const; // 11414A
	Vector2 getLocalCenter() const; // 114318
};

/** Android CVisForPhys: a copy of a scene object that follows a geometry (XML VISOBJ) */
class VisForPhys {
public:
	VisForPhys(const XmlNode &node, Geom *geom); // 114B70
	VisForPhys(const VisForPhys &source, Geom *geom); // 114CE4
	virtual ~VisForPhys(); // 1140D0
	void setPos(float x, float y); // 1140E4
	void setZ(float z); // 114132
	void setRotate(); // 114830
	void recalcVisible(); // 114928
	void setVisibleObj(GameObject *object, bool dontScale); // 114AA8
	void onRender(float scrollX, float scrollY); // 114D40

	int _dx = 0; // +0
	int _dy = 0; // +4
	bool _dontScale = false; // +8
	GeomRegion _window; // +12: the window of the texture for dontScale
	bool _stroke = false; // +28
	float _red = 0.0f; // +32
	float _green = 0.0f; // +36
	float _blue = 0.0f; // +40
	float _alpha = 0.0f; // +44
	int _thickness = 0; // +48
	GameObject *_visObj = nullptr; // +52
	Geom *_geom; // +56

private:
	void removeVisObj();
};

/** Android IGeom: a shape of a physical object (a fixture of its body) */
class Geom {
public:
	Geom(); // 11535C
	explicit Geom(PhysicalObject *physObj); // 115474
	Geom(const Geom &source); // 1156C0
	virtual ~Geom(); // 1146A4
	virtual void init(const XmlNode &node); // 114EE4
	virtual void init(GeomParams &params); // 115760
	virtual b2Fixture *createGeom() = 0;
	virtual void updateVis(float scaleX, float scaleY); // 1148D4
	virtual void scale(const Vector4 &rect) = 0;
	virtual void scale(float value); // 113C46
	virtual Common::Array<Vector2> getVertices(); // 113C54

	void setPhysObject(PhysicalObject *physObj); // 11468C
	void setPos(float x, float y); // 11481A
	PhysicalObject *getPhysObj() const; // 11482C
	VisForPhys *getVisObj() const; // 11486E
	void setVisObj(VisForPhys *visObj); // 114872
	Vector2 getWorldCenter() const; // 114890
	const GeomRegion &getRegion() const; // 114918, 114E58
	Vector4 getBoundingBox() const; // 114E5C

	GeomParams _params; // +4
	PhysicalObject *_physObj = nullptr; // +80
	VisForPhys *_visObj = nullptr; // +84
	GeomRegion _region; // +88
	b2Fixture *_fixture = nullptr; // +104
};

/** Android IGeomBox */
class GeomBox : public Geom {
public:
	GeomBox(); // 1153AC
	explicit GeomBox(PhysicalObject *physObj); // 1154C8
	void init(const XmlNode &node) override; // 1150BC
	void init(GeomParams &params) override; // 11576A
	b2Fixture *createGeom() override; // 114414
	void scale(const Vector4 &rect) override; // 1144F4
	Common::Array<Vector2> getVertices() override; // 115838
};

/** Android IGeomCircle */
class GeomCircle : public Geom {
public:
	GeomCircle(); // 1153FC
	explicit GeomCircle(PhysicalObject *physObj); // 115518
	void init(const XmlNode &node) override; // 115174
	void init(GeomParams &params) override; // 11579E
	b2Fixture *createGeom() override; // 113EFC
	void scale(const Vector4 &rect) override; // 1142A4
	void scale(float value) override; // 113D34
};

/** Android IGeomEdge */
class GeomEdge : public Geom {
public:
	GeomEdge(); // 115420
	explicit GeomEdge(PhysicalObject *physObj); // 11553C
	void init(const XmlNode &node) override; // 1151CC
	void init(GeomParams &params) override; // 1157B8
	b2Fixture *createGeom() override; // 113F74
	void scale(const Vector4 &rect) override; // 113D80
	void setPoints(const Vector2 &first, const Vector2 &second); // 114E9C
};

/** Android IGeomPolygon */
class GeomPolygon : public Geom {
public:
	GeomPolygon(); // 115444
	explicit GeomPolygon(PhysicalObject *physObj); // 115560
	void init(const XmlNode &node) override; // 115060
	void init(GeomParams &params) override; // 1157D2
	b2Fixture *createGeom() override; // 11401C
	void scale(const Vector4 &rect) override; // 114348
	Common::Array<Vector2> getVertices() override; // 113E38
	virtual Vector4 getRect(const GeomParams &params); // 113C80

	Common::Array<Vector2> _vertices; // +140
};

/** Android IGeomTriangle (the vertex count is at +140, where the polygon has its vertices) */
class GeomTriangle : public Geom {
public:
	GeomTriangle(); // 1153D0
	explicit GeomTriangle(PhysicalObject *physObj); // 1154EC
	void init(const XmlNode &node) override; // 115118
	void init(GeomParams &params) override; // 115784
	b2Fixture *createGeom() override; // 11416C
	void scale(const Vector4 &rect) override; // 1145C0
	Common::Array<Vector2> getVertices() override; // 1158FC
	virtual void update(uint32 elapsed); // 11484A

	int _vertexCount = 3; // +140
};

/** Android IJoint::JOINT_TYPE (the ids that CJointBuilder and IJoint::Init use) */
enum JointType {
	kJointNone = 0,
	kJointDistance = 1,
	kJointWheel = 2,
	kJointRevolute = 3,
	kJointPrismatic = 4,
	kJointRope = 5,
	kJointWeld = 6
};

/** The parameters of a joint: the first 80 bytes of Android IJoint (pixels) */
struct JointParams {
	bool _collideConnected = false; // +0
	float _frequency = 0.0f; // +4
	float _damping = 0.0f; // +8
	b2Body *_bodyA = nullptr; // +12
	b2Body *_bodyB = nullptr; // +16
	Vector2 _anchorA = Vector2(); // +20
	Vector2 _anchorB = Vector2(); // +28
	int _type = kJointNone; // +36
	float _length = 0.0f; // +40
	Vector2 _axis = Vector2(); // +44
	bool _enableMotor = false; // +52
	float _maxMotorTorque = 0.0f; // +56
	float _motorSpeed = 0.0f; // +60
	bool _enableLimit = false; // +64
	float _referenceAngle = 0.0f; // +68
	float _lowerAngle = 0.0f; // +72
	float _upperAngle = 0.0f; // +76
};

/** Android IJointDef: makes the Box2D joint of one type from the parameters of a Joint */
class JointDef {
public:
	virtual ~JointDef() {}
	virtual b2Joint *createJoint(Joint *joint) = 0;
};

/** Android CJointDistanceDef */
class JointDistanceDef : public JointDef {
public:
	b2Joint *createJoint(Joint *joint) override; // 10C05C
};

/** Android CJointRevoluteDef */
class JointRevoluteDef : public JointDef {
public:
	b2Joint *createJoint(Joint *joint) override; // 10BF48
};

/** Android CJointRopeDef */
class JointRopeDef : public JointDef {
public:
	b2Joint *createJoint(Joint *joint) override; // 10C160
};

/** Android CJointWeldDef */
class JointWeldDef : public JointDef {
public:
	b2Joint *createJoint(Joint *joint) override; // 10C0E8
};

/** Android CJointWheelDef */
class JointWheelDef : public JointDef {
public:
	b2Joint *createJoint(Joint *joint) override; // 10BFD4
};

/** Android IJoint: a joint of the world of a physics listener */
class Joint {
public:
	explicit Joint(PhysListener *listener); // 115D1C
	virtual ~Joint(); // 115D54
	b2World *getWorld() const; // 115D68
	void init(const JointParams &params); // 115D74
	void createJoint(); // 115E68
	void createJoint(const JointParams &params); // 115E7E
	void destroyJoint(); // 115E90
	void removeThis(); // 115ECC
	void setBodies(b2Body *bodyA, b2Body *bodyB); // 115EE6
	int getBody1Id() const; // 115EEC
	int getBody2Id() const; // 115EF0

	JointParams _params; // +0
	int _body1Id = 0; // +80
	int _body2Id = 0; // +84
	JointDef *_def = nullptr; // +88
	PhysListener *_listener; // +92
	b2Joint *_joint = nullptr; // +96
};

/** Android CJointBuilder: builds the joints of an XML node (JOINT, with BODY1 and BODY2) */
class JointBuilder {
public:
	explicit JointBuilder(PhysListener *listener); // 116188
	virtual ~JointBuilder() {}
	Joint *buildJoint(const XmlNode &node); // 116284

	PhysListener *_listener; // +0
	Common::HashMap<Common::String, int> _types; // +4
};

/** Android CPhysRegistrator (CSingleton): category bits by name (1, 0xFFFF, 2, 4 ..) */
class PhysRegistrator : public GObject {
public:
	PhysRegistrator(); // 1178B0
	~PhysRegistrator() override {} // 117744
	uint32 getCategory(const Common::String &name) const; // 1170FC
	uint32 registerCategory(const Common::String &name); // 117804

private:
	Common::HashMap<Common::String, uint32> _categories; // +8
	uint32 _nextBit; // +32
};

/** Android QueryCallback: finds the dynamic fixture that contains a point */
class QueryCallback : public b2QueryCallback {
public:
	QueryCallback(); // 118B30
	bool ReportFixture(b2Fixture *fixture) override;

	b2Vec2 _point = b2Vec2(0.0f, 0.0f); // +4
	b2Fixture *_fixture = nullptr; // +12
};

/** Android QueryGeomsInRegion: collects the geometries of the dynamic fixtures in an AABB */
class QueryGeomsInRegion : public b2QueryCallback {
public:
	bool ReportFixture(b2Fixture *fixture) override; // 1196AC

	Common::Array<Geom *> _geoms; // +4
};

/** CRender::DrawLine, DrawEmptyQuad, DrawCircle: the debug drawing of the physics (physdraw.cpp) */
void physDrawLine(float red, float green, float blue, float alpha, float x0, float y0, float x1, float y1);
void physDrawEmptyQuad(float red, float green, float blue, float alpha, float x, float y, float width, float height);
void physDrawCircle(float red, float green, float blue, float alpha, float x, float y, float radius);

} // End of namespace NGI

#endif // NGI_PHYSICS_H
