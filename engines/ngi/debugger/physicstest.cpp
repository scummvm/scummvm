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

// The Android physics test (docs/android-physics.md): no game data has PHYSICS, so the world
// is made from XmlNode trees or an XML scene file (--start-movie=physics=prog or physics=xml:PATH).

#include "common/debug.h"

#include "ngi/debugger.h"
#include "ngi/font.h"
#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/physics.h"
#include "ngi/scene.h"
#include "ngi/scenecontroller.h"
#include "ngi/xmlnode.h"
#include "ngi/debugger/testmode.h"

namespace NGI {

namespace {

int g_failures = 0;

void check(bool ok, const Common::String &what) {
	if (!ok)
		g_failures++;
	warning("PHYSTEST %s: %s", ok ? "PASS" : "FAIL", what.c_str());
}

Common::String objectName(int id) {
	return g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(id));
}

XmlNode *add(XmlNode *parent, const char *name) {
	return parent->append(name);
}

void attr(XmlNode *node, const char *name, const Common::String &value) {
	node->appendAttr(name, value);
}

void attr(XmlNode *node, const char *name, int value) {
	node->appendAttr(name, Common::String::format("%d", value));
}

// the controller that CPhysListener::CheckOutworldObjects tells
class OutWorldProbe : public ISceneController {
public:
	explicit OutWorldProbe(int sceneId) : ISceneController(sceneId) {}
	void outWorldObjects(Common::Array<PhysicalObject *> &objects) override {
		_calls++;
		_objects = objects;
	}

	int _calls = 0;
	Common::Array<PhysicalObject *> _objects;
};

// one frame of the scene: CScene::Update gives the physics the milliseconds of the frame
void run(Scene &scene, int frames) {
	for (int i = 0; i < frames; i++)
		scene._physListener->update(42);
}

// the scene has pictures with these ids, so the objects get a copy id: find them by id only
PhysicalObject *find(Scene &scene, const Common::String &name) {
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId(name, id);
	for (PhysicalObject *object : scene._physListener->_objects) {
		if (object->_id == static_cast<int16>(id))
			return object;
	}
	return nullptr;
}

// the ball falls on the ground, a box and a triangle too: where they rest, and that they sleep
void checkResting(Scene &scene, PhysicalObject *ball, PhysicalObject *box, PhysicalObject *triangle, PhysicalObject *polygon) {
	Vector2 ballPos = ball->getPos();
	Vector2 boxPos = box->getPos();
	Vector2 trianglePos = triangle->getPos();
	Vector2 polygonPos = polygon->getPos();
	warning("PHYSTEST positions ball %.1f,%.1f box %.1f,%.1f triangle %.1f,%.1f polygon %.1f,%.1f", ballPos.x, ballPos.y, boxPos.x, boxPos.y,
		trianglePos.x, trianglePos.y, polygonPos.x, polygonPos.y);
	// ground y 600 (20 m), radius 30 px, half height of the box 20 px, of the polygon 25 px
	check(ballPos.y > 568.0f && ballPos.y < 572.0f, Common::String::format("ball rests at y %.1f (570 expected)", ballPos.y));
	check(boxPos.y > 577.5f && boxPos.y < 581.5f, Common::String::format("box rests at y %.1f (579.5 expected)", boxPos.y));
	check(polygonPos.y > 572.0f && polygonPos.y < 576.0f, Common::String::format("polygon rests at y %.1f (574.5 expected)", polygonPos.y));
	check(ballPos.x > 399.0f && ballPos.x < 401.0f, Common::String::format("ball fell straight, x %.1f", ballPos.x));
	check(!ball->_body->IsAwake() && !box->_body->IsAwake(), "ball and box sleep");
	check(triangle->_body != nullptr, "triangle has a body");
}

void checkQueries(Scene &scene, PhysicalObject *ball) {
	PhysListener &listener = *scene._physListener;
	Vector4 region;
	region.x = 0.0f;
	region.y = 0.0f;
	region.z = 1200.0f;
	region.w = 700.0f;
	const Common::Array<Geom *> geoms = listener.findGeomsInRegion(region);
	check(geoms.size() == 5, Common::String::format("region query finds %u dynamic geometries (5 expected)", geoms.size()));
	Common::Array<PhysicalObject *> objects;
	listener.findObjectsInRegion(region, objects);
	check(objects.size() == 5, Common::String::format("region query finds %u objects (5 expected)", objects.size()));
	Vector2 pos = ball->getPos();
	check(listener.findPhysicalObject(pos.x, pos.y) == ball, "the point at the ball finds the ball");
	check(listener.findPhysicalObject(2000.0f, 100.0f) == nullptr, "an empty point finds nothing");
	check(listener.findPhysicalObject(static_cast<uint32>(static_cast<uint16>(ball->_id)) | (static_cast<uint32>(ball->_copyId) << 16)) == ball,
		"found by id and copy id");
	check(scene.findPhysicalObject(static_cast<uint16>(ball->_id), ball->_copyId) == ball, "CScene::FindPhysicalObject");
}

// a mouse joint drags the ball to the right
void checkMouse(Scene &scene, PhysicalObject *ball) {
	PhysListener &listener = *scene._physListener;
	listener._mouseEnabled = true;
	listener.createGround(-1000.0f, 700.0f, 3000.0f, 700.0f);
	Vector2 start = ball->getPos();
	listener.onMouseLDown(0, start);
	check(listener._mouseJoint != nullptr, "mouse down on the ball makes the mouse joint");
	listener.onMouseMove(0, start.x + 250.0f, start.y);
	run(scene, 120);
	Vector2 end = ball->getPos();
	warning("PHYSTEST mouse: ball from %.1f,%.1f to %.1f,%.1f", start.x, start.y, end.x, end.y);
	check(end.x > start.x + 100.0f, "the ball follows the mouse joint");
	listener.onMouseLUp(start);
	check(listener._mouseJoint == nullptr, "mouse up destroys the joint");
}

// a distance joint from the static anchor holds the other ball at the same distance
void checkJoint(Scene &scene, PhysicalObject *anchor, PhysicalObject *swing) {
	PhysListener &listener = *scene._physListener;
	XmlNode doc;
	XmlNode *joint = add(&doc, "JOINT");
	attr(joint, "type", "distance");
	attr(joint, "freq", "0");
	attr(joint, "damp", "0");
	attr(joint, "length", "100");
	XmlNode *body1 = add(joint, "BODY1");
	attr(body1, "id", anchor->_id);
	attr(body1, "x", "0");
	attr(body1, "y", "0");
	XmlNode *body2 = add(joint, "BODY2");
	attr(body2, "id", swing->_id);
	attr(body2, "x", "0");
	attr(body2, "y", "0");

	Joint *built = listener._jointBuilder->buildJoint(doc.first());
	check(built != nullptr, "the joint builder makes a distance joint");
	if (!built)
		return;
	check(built->getBody1Id() == anchor->_id && built->getBody2Id() == swing->_id, "body ids of the joint");
	// the swinging ball has fallen to the ground by now: back to its place, 100 px from the anchor
	swing->setPos(1200.0f, 200.0f);
	built->setBodies(anchor->_body, swing->_body);
	built->createJoint();
	check(built->_joint != nullptr, "the Box2D joint exists");
	swing->setVel(0.0f, 0.0f);
	swing->_body->SetAwake(true);
	float minimum = 1000.0f;
	float maximum = 0.0f;
	for (int i = 0; i < 300; i++) {
		run(scene, 1);
		Vector2 a = anchor->getPos();
		Vector2 b = swing->getPos();
		const float distance = sqrtf((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y));
		minimum = MIN(minimum, distance);
		maximum = MAX(maximum, distance);
	}
	warning("PHYSTEST joint distance %.2f .. %.2f", minimum, maximum);
	check(minimum > 98.0f && maximum < 102.0f, "the joined balls stay 100 px apart");
	built->removeThis();
}

// the objects of a PHYSICS node: a ground, a ball, a box, a triangle, an anchor and a swinging ball
void buildPhysics(XmlNode *physics, bool visible, const Common::String &visibleId) {
	XmlNode *materials = add(physics, "MATERIALS");
	XmlNode *material = add(materials, "MATERIAL");
	attr(material, "name", "BALL");
	attr(material, "description", "a rubber ball");
	attr(material, "density", "1.0");
	attr(material, "friction", "0.3");
	attr(material, "restitution", "0.1");
	attr(material, "ignitability", "0");

	XmlNode *ground = add(physics, "PHYSGROUND");
	attr(ground, "id", "PIC_SC1_UTRUBA");
	attr(ground, "x", "0");
	attr(ground, "y", "0");
	XmlNode *point = add(ground, "POINT");
	attr(point, "x", "-200");
	attr(point, "y", "600");
	point = add(ground, "POINT");
	attr(point, "x", "600");
	attr(point, "y", "600");
	point = add(ground, "POINT");
	attr(point, "x", "1400");
	attr(point, "y", "600");

	XmlNode *ball = add(physics, "PHYSOBJ");
	attr(ball, "id", "PIC_SC1_UTRUBA2");
	attr(ball, "x", "400");
	attr(ball, "y", "100");
	attr(ball, "physflags", "5");
	attr(ball, "material", "BALL");
	XmlNode *circle = add(ball, "GEOMCIRCLE");
	attr(circle, "x", "0");
	attr(circle, "y", "0");
	attr(circle, "radius", "30");
	if (visible) {
		XmlNode *vis = add(circle, "VISOBJ");
		attr(vis, "id", visibleId);
		attr(vis, "dx", "0");
		attr(vis, "dy", "0");
	}

	XmlNode *box = add(physics, "PHYSOBJ");
	attr(box, "id", "PIC_SC1_PRIMUS");
	attr(box, "x", "700");
	attr(box, "y", "200");
	attr(box, "physflags", "5");
	attr(box, "material", "WOOD");
	XmlNode *boxGeom = add(box, "GEOMBOX");
	attr(boxGeom, "left", "-20");
	attr(boxGeom, "right", "20");
	attr(boxGeom, "top", "-20");
	attr(boxGeom, "bottom", "20");

	XmlNode *triangle = add(physics, "PHYSOBJ");
	attr(triangle, "id", "PIC_SC1_KUCHKA");
	attr(triangle, "x", "900");
	attr(triangle, "y", "300");
	attr(triangle, "physflags", "5");
	XmlNode *triangleGeom = add(triangle, "GEOMTRIANGLE");
	attr(triangleGeom, "left", "-25");
	attr(triangleGeom, "right", "25");
	attr(triangleGeom, "top", "-25");
	attr(triangleGeom, "bottom", "25");

	XmlNode *anchor = add(physics, "PHYSOBJ");
	attr(anchor, "id", "PIC_SC1_OSK");
	attr(anchor, "x", "1100");
	attr(anchor, "y", "200");
	attr(anchor, "physflags", "2");
	XmlNode *anchorGeom = add(anchor, "GEOMCIRCLE");
	attr(anchorGeom, "radius", "10");

	XmlNode *swing = add(physics, "PHYSOBJ");
	attr(swing, "id", "PIC_SC1_OSK2");
	attr(swing, "x", "1200");
	attr(swing, "y", "200");
	attr(swing, "physflags", "5");
	XmlNode *swingGeom = add(swing, "GEOMCIRCLE");
	attr(swingGeom, "radius", "10");
}

// the polygon has no XML tag in the original, it is made from the parameters
PhysicalObject *addPolygon(Scene &scene) {
	PhysicalObject *polygon = new PhysicalObject(&scene);
	PhysObjParams params;
	uint32 id = 0;
	g_ngi->_gameProject->_objectIds.findId("PIC_SC1_LADDER", id);
	params._id = id;
	params._x = 300.0f;
	params._y = 100.0f;
	params._physFlags = 5;
	polygon->init(params);
	polygon->_title = "polygon";
	GeomPolygon *geom = new GeomPolygon(polygon);
	GeomParams geomParams;
	Vector2 hexagon[6] = { { 25.0f, 0.0f }, { 12.0f, 25.0f }, { -12.0f, 25.0f }, { -25.0f, 0.0f }, { -12.0f, -25.0f }, { 12.0f, -25.0f } };
	for (int i = 0; i < 6; i++)
		geomParams._points.push_back(hexagon[i]);
	geom->init(geomParams);
	polygon->addGeom(geom);
	scene.addPhysicalObject(polygon);
	return polygon;
}

// CheckOutworldObjects: an object outside the world region goes to the controller
void checkOutWorld(Scene &scene, PhysicalObject *box) {
	// the constructor makes the probe the controller of the scene: take the real one out first
	ISceneController *real = scene._controller.release();
	OutWorldProbe *probe = new OutWorldProbe(scene._sceneId);
	run(scene, 3);
	bool found = false;
	for (PhysicalObject *object : probe->_objects)
		found |= object == box;
	check(!found, "the box is inside the world region");
	probe->_objects.clear();
	box->setPos(6000.0f, 300.0f);
	run(scene, 3);
	for (PhysicalObject *object : probe->_objects)
		found |= object == box;
	check(probe->_calls > 0 && found, "an object outside the region goes to outWorldObjects");
	scene._controller.release();
	delete probe;
	if (real)
		scene.setController(real);
	box->setPos(700.0f, 300.0f);
	run(scene, 3);
}

uint32 checksum(const Graphics::ManagedSurface &surface, const Common::Rect &area) {
	uint32 sum = 0;
	for (int y = area.top; y < area.bottom; y++) {
		const byte *row = static_cast<const byte *>(surface.getBasePtr(area.left, y));
		for (int i = 0; i < area.width() * surface.format.bytesPerPixel; i++)
			sum = sum * 31 + row[i];
	}
	return sum;
}

// CPhysDebugDraw::DrawString: white text in the debug font, the point in meters (30 px)
void checkDrawString(PhysListener &listener) {
	const BitmapFont *font = g_ngi->debugger().getFont();
	if (!font || !listener._debugDraw) {
		warning("PHYSTEST SKIP: no debug font, DrawString not checked");
		return;
	}
	Graphics::ManagedSurface &surface = g_ngi->_backgroundSurface;
	const Common::Rect area(0, 0, 500, 100);
	surface.fillRect(area, surface.format.RGBToColor(0, 0, 0));
	const uint32 before = checksum(surface, area);
	listener._debugDraw->drawString(2, 1, "PHYSTEST %d", 42);
	const uint32 after = checksum(surface, area);
	check(before != after, "DrawString draws text");
}

void runProgrammatic() {
	Scene &scene = *g_ngi->_currentScene;
	check(scene._physListener == nullptr, Common::String::format("scene %d has no physics of its own", scene._sceneId));
	const uint pictures = scene._pictureObjects.size();
	const Common::String visibleId = scene._pictureObjects.empty() ? Common::String() : objectName(scene._pictureObjects[0]->_id);

	scene._physListener.reset(new PhysListener(&scene));
	XmlNode doc;
	XmlNode *physics = add(&doc, "PHYSICS");
	buildPhysics(physics, !visibleId.empty(), visibleId);
	PhysListener &listener = *scene._physListener;
	listener.init(*physics);
	listener.createObjects(*physics);
	check(listener.getMaterial("BALL")._density == 1.0f && listener.getMaterial("BALL")._friction == 0.3f, "the XML material BALL is known");
	check(listener.getMaterial("WOOD")._friction == 0.7f, "the built in material WOOD is known");
	PhysicalObject *polygon = addPolygon(scene);
	check(listener._objects.size() == 7, Common::String::format("PHYSICS made %u objects (7 with the polygon)", listener._objects.size()));
	check(listener.getWorld() == nullptr, "no world before OnShow");

	scene.onShow();
	check(listener.getWorld() != nullptr, "OnShow makes the world");

	PhysicalObject *ball = find(scene, "PIC_SC1_UTRUBA2");
	PhysicalObject *box = find(scene, "PIC_SC1_PRIMUS");
	PhysicalObject *triangle = find(scene, "PIC_SC1_KUCHKA");
	PhysicalObject *anchor = find(scene, "PIC_SC1_OSK");
	PhysicalObject *swing = find(scene, "PIC_SC1_OSK2");
	check(ball && box && triangle && anchor && swing, "the objects are found by id");
	if (!(ball && box && triangle && anchor && swing)) {
		scene._physListener.reset();
		return;
	}
	check(ball->_body && ball->_body->GetType() == b2_dynamicBody, "ball is a dynamic body");
	check(anchor->_body && anchor->_body->GetType() == b2_staticBody, "anchor is a static body");
	check(ball->_geoms.size() == 1 && ball->_geoms[0]->_fixture != nullptr, "ball has a circle fixture");

	run(scene, 600);
	checkResting(scene, ball, box, triangle, polygon);
	checkQueries(scene, ball);

	if (!visibleId.empty()) {
		check(scene._pictureObjects.size() == pictures + 1, "VISOBJ made a copy of the picture in the scene");
		GameObject *copy = ball->_geoms[0]->getVisObj() ? ball->_geoms[0]->getVisObj()->_visObj : nullptr;
		if (copy) {
			const Vector2 center = copy->getCenterF();
			Vector2 pos = ball->getPos();
			warning("PHYSTEST visible copy at %.1f,%.1f, ball at %.1f,%.1f", center.x, center.y, pos.x, pos.y);
			check(fabsf(center.x - pos.x) <= 2.0f && fabsf(center.y - pos.y) <= 2.0f, "the copy follows the ball");
			check(fabsf(center.x - pos.x) < 0.01f && fabsf(center.y - pos.y) < 0.01f, "the copy is placed with the float centre (CVisForPhys::SetPos)");
			const float fraction = pos.y - floorf(pos.y);
			check(fraction < 0.05f || fraction > 0.95f || fabsf(center.y - roundf(center.y)) > 0.01f, "the copy keeps the fraction of the position");
		}
	}

	// the rest of the checks changes the bodies
	ball->setVel(0.0f, 0.0f);
	checkMouse(scene, ball);
	checkJoint(scene, anchor, swing);

	// the other calls of the object
	box->setGravityMode(false);
	box->setVel(0.0f, 0.0f);
	run(scene, 30);
	const float lifted = box->getPos().y;
	box->setGravityMode(true);
	run(scene, 30);
	check(box->getPos().y > lifted - 0.5f, "gravity mode off and on");
	box->setPos(700.0f, 300.0f);
	check(box->getPos().y > 299.0f && box->getPos().y < 301.0f, "SetPos moves the body");
	box->physicalStop();
	box->setRotation(0.5f);
	check(box->getRotation() > 0.49f && box->getRotation() < 0.51f, "SetRotation");
	check(box->getBoundBox().getWorldRect().z > box->getBoundBox().getWorldRect().x, "the bound box has a width");

	checkOutWorld(scene, box);
	checkDrawString(listener);

	scene.onHide();
	check(listener.getWorld() == nullptr && ball->_body == nullptr, "OnHide clears the world and the bodies");
	scene.onShow();
	check(listener.getWorld() != nullptr && ball->_body != nullptr, "OnShow makes the world again");
	scene.onHide();

	scene._physListener.reset();
	check(scene._pictureObjects.size() == pictures, "deleting the listener removes the picture copy again");
}

void runXml(const Common::String &path) {
	Scene scene;
	uint32 sceneId = 0;
	g_ngi->_gameProject->_objectIds.findId("SC_1", sceneId);
	scene._sceneId = static_cast<int16>(sceneId);
	const bool loaded = loadSceneXmlFile(*g_ngi->_gameProject, scene, path);
	check(loaded, "the scene XML file " + path + " loads");
	check(scene._physListener != nullptr, "the PHYSICS node made the listener");
	if (!scene._physListener)
		return;

	PhysListener &listener = *scene._physListener;
	check(listener._objects.size() == 3, Common::String::format("the XML made %u objects (3 expected)", listener._objects.size()));
	check(listener.getMaterial("BALL")._restitution == 0.2f, "the MATERIALS of the XML are read");
	scene.onShow();
	PhysicalObject *ball = find(scene, "PIC_SC1_UTRUBA2");
	PhysicalObject *box = find(scene, "PIC_SC1_PRIMUS");
	check(ball && box, "ball and box are found");
	if (ball && box) {
		run(scene, 600);
		warning("PHYSTEST xml positions ball %.1f,%.1f box %.1f,%.1f", ball->getPos().x, ball->getPos().y, box->getPos().x, box->getPos().y);
		check(ball->getPos().y > 568.0f && ball->getPos().y < 572.0f, "the XML ball rests on the XML ground");
		check(box->getPos().y > 577.5f && box->getPos().y < 581.5f, "the XML box rests on the XML ground");
	}
	scene.onHide();
}

} // End of anonymous namespace

void runPhysicsTest(const Common::String &what) {
	g_failures = 0;
	if (what == "prog") {
		runProgrammatic();
	} else if (what.hasPrefix("xml:")) {
		runXml(what.substr(4));
	} else {
		warning("PHYSTEST unknown test %s", what.c_str());
		return;
	}
	warning("PHYSTEST %s: %s", g_failures ? "FAILED" : "ALL PASSED", what.c_str());
}

} // End of namespace NGI
