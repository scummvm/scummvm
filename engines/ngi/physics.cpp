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

#include "common/debug.h"
#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/physics.h"
#include "ngi/xmlnode.h"

namespace NGI {

static void stub(const char *name) {
	static Common::HashMap<Common::String, bool> reported;
	if (reported.contains(name))
		return;
	reported[name] = true;
	warning("STUB/untested: %s", name);
}

// CBoundBox (117140 ... 117354)
void BoundBox::setWorldRect(const Vector4 &rect) {
	_worldRect = rect;
}

Vector4 BoundBox::getWorldRect() const {
	return _worldRect;
}

Vector2 BoundBox::getCenter() const {
	const Vector4 rect = getWorldRect();
	Vector2 center;
	center.x = (rect.x + rect.z) * 0.5f;
	center.y = (rect.y + rect.w) * 0.5f;
	return center;
}

Vector4 BoundBox::getLocalRect() const {
	Vector4 rect;
	rect.x = (_worldRect.x - _worldRect.z) * 0.5f;
	rect.z = (_worldRect.z - _worldRect.x) * 0.5f;
	rect.y = (_worldRect.y - _worldRect.w) * 0.5f;
	rect.w = (_worldRect.w - _worldRect.y) * 0.5f;
	return rect;
}

void BoundBox::setAABB(const b2AABB &aabb) {
	_aabb = aabb;
}

const b2AABB &BoundBox::getAABB() const {
	return _aabb;
}

bool BoundBox::intersect(const b2AABB &aabb) const {
	bool result = aabb.Contains(_aabb);
	if (result)
		return true;
	result = _aabb.Contains(aabb);
	if (result)
		return true;

	// the corners of one box inside the other, the edges are not compared
	const float left = aabb.lowerBound.x;
	const float top = aabb.lowerBound.y;
	const float right = aabb.upperBound.x;
	const float bottom = aabb.upperBound.y;
	if (left > _aabb.lowerBound.x && left < _aabb.upperBound.x && top > _aabb.lowerBound.y && top < _aabb.upperBound.y)
		return true;
	if (right > _aabb.lowerBound.x && right < _aabb.upperBound.x && bottom > _aabb.lowerBound.y && bottom < _aabb.upperBound.y)
		return true;
	if (_aabb.lowerBound.x > left && _aabb.lowerBound.x < right && _aabb.lowerBound.y > top && _aabb.lowerBound.y < bottom)
		return true;
	if (_aabb.upperBound.x > left && _aabb.upperBound.x < right && _aabb.upperBound.y > top && _aabb.upperBound.y < bottom)
		return true;
	return false;
}

bool BoundBox::intersect(const BoundBox &box) const {
	return intersect(box.getAABB());
}

// CGeomRegion and the data structures

PhysRegistrator::PhysRegistrator() {
	_categories["catbits_default"] = 1;
	_categories["catbits_all"] = 0xFFFF;
	_nextBit = 2;
	registerCategory("catbits_hero");
	registerCategory("catbits_immovable");
	registerCategory("catbits_onesided");
}

uint32 PhysRegistrator::getCategory(const Common::String &name) const {
	const auto entry = _categories.find(name);
	if (entry == _categories.end())
		return 0;
	return entry->_value;
}

uint32 PhysRegistrator::registerCategory(const Common::String &name) {
	const uint32 bit = _nextBit;
	if (!_categories.contains(name))
		_categories[name] = bit;
	_nextBit *= 2;
	return bit;
}

PhysMaterials::PhysMaterials() {
	Material material;
	material._friction = 0.5f;
	material._density = 0.5f;
	material._restitution = 0.5f;
	material._ignitability = 0.5f;
	material._name = "DEFAULT";
	material._description = "DEFAULT";
	setMaterial("DEFAULT", material);

	material._friction = 0.6f;
	material._density = 0.8f;
	material._restitution = 0.01f;
	material._ignitability = 0.0f;
	material._name = "METAL";
	material._description = "METAL";
	setMaterial("METAL", material);

	material._friction = 0.8f;
	material._density = 0.6f;
	material._restitution = 0.0f;
	material._ignitability = 0.0f;
	material._name = "STONE";
	material._description = "STONE";
	setMaterial("STONE", material);

	material._friction = 0.7f;
	material._density = 0.08f;
	material._restitution = 0.02f;
	material._ignitability = 0.2f;
	material._name = "WOOD";
	material._description = "WOOD";
	setMaterial("WOOD", material);

	material._friction = 0.9f;
	material._density = 0.1f;
	material._restitution = 0.0f;
	material._ignitability = 0.2f;
	material._name = "TURF";
	material._description = "TURF";
	setMaterial("TURF", material);

	material._friction = 0.9f;
	material._density = 0.1f;
	material._restitution = 0.8f;
	material._ignitability = 0.5f;
	material._name = "ERASER";
	material._description = "ERASER";
	setMaterial("ERASER", material);
}

void PhysMaterials::setMaterial(const Common::String &name, const Material &material) {
	_materials[name] = material;
}

void PhysMaterials::setMaterials(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "MATERIAL")
			continue;
		const Common::String name = node[i].attrStr("name", "");
		if (name.empty())
			continue;

		Material material;
		material._name = name;
		material._description = node[i].attrStr("description", "");
		material._density = node[i].attrFloat("density", 0.0f);
		material._friction = node[i].attrFloat("friction", 0.0f);
		material._restitution = node[i].attrFloat("restitution", 0.0f);
		material._ignitability = node[i].attrFloat("ignitability", 0.0f);
		setMaterial(name, material);
	}
}

Material PhysMaterials::getMaterial(const Common::String &name) {
	const auto entry = _materials.find(name);
	if (entry != _materials.end())
		return entry->_value;
	return _materials["DEFAULT"];
}

GeomParams::GeomParams() {
	_material = g_ngi->physMaterials().getMaterial("DEFAULT");
	_categoryBits = g_ngi->physRegistrator().getCategory("catbits_default");
	_maskBits = g_ngi->physRegistrator().getCategory("catbits_all");
}

PhysObjParams::PhysObjParams() {
	_categoryBits = g_ngi->physRegistrator().getCategory("catbits_default");
	_maskBits = g_ngi->physRegistrator().getCategory("catbits_all");
	_material = g_ngi->physMaterials().getMaterial("DEFAULT");
}

PhysListener::PhysListener() {
	stub("PhysListener::PhysListener");
}

PhysListener::PhysListener(Scene *arg2) {
	stub("PhysListener::PhysListener");
}

int PhysListener::beginContact(int arg2) {
	stub("PhysListener::beginContact");
	return 0;
}

int PhysListener::endContact(int arg2) {
	stub("PhysListener::endContact");
	return 0;
}

int PhysListener::postSolve(uint32 *arg2, int arg3) {
	stub("PhysListener::postSolve");
	return 0;
}

int PhysListener::initWorld() {
	stub("PhysListener::initWorld");
	return 0;
}

int PhysListener::getWorld() {
	stub("PhysListener::getWorld");
	return 0;
}

int PhysListener::onShow() {
	stub("PhysListener::onShow");
	return 0;
}

void PhysListener::clearWorld() {
	stub("PhysListener::clearWorld");
}

void PhysListener::onHide() {
	stub("PhysListener::onHide");
}

void PhysListener::render() {
	stub("PhysListener::render");
}

int PhysListener::findPhysicalObject(uint32 arg2) {
	stub("PhysListener::findPhysicalObject");
	return 0;
}

int PhysListener::findPhysicalObject(float arg2, float arg3) {
	stub("PhysListener::findPhysicalObject");
	return 0;
}

float PhysListener::onMouseLDown(uint32 arg2, void *arg3) {
	stub("PhysListener::onMouseLDown");
	return 0.0f;
}

int PhysListener::onMouseLUp(void *arg2) {
	stub("PhysListener::onMouseLUp");
	return 0;
}

void PhysListener::onMouseMove(uint32 arg2, float arg3, float arg4) {
	stub("PhysListener::onMouseMove");
}

void PhysListener::fixtureDestroyed(int arg2) {
	stub("PhysListener::fixtureDestroyed");
}

void PhysListener::setScale(int arg2, int arg3) {
	stub("PhysListener::setScale");
}

void PhysListener::createGround(float arg2, float arg3, int arg4, float arg5) {
	stub("PhysListener::createGround");
}

PhysListener *PhysListener::getWorldRegion(int arg2) {
	stub("PhysListener::getWorldRegion");
	return nullptr;
}

int PhysListener::init(void *arg2) {
	stub("PhysListener::init");
	return 0;
}

int PhysListener::preSolve(uint32 *arg2, int arg3) {
	stub("PhysListener::preSolve");
	return 0;
}

PhysListener *PhysListener::removeObject(PhysicalObject *arg2, int arg3) {
	stub("PhysListener::removeObject");
	return nullptr;
}

void PhysListener::checkOutworldObjects() {
	stub("PhysListener::checkOutworldObjects");
}

void PhysListener::doStep() {
	stub("PhysListener::doStep");
}

int PhysListener::update(uint32 arg2) {
	stub("PhysListener::update");
	return 0;
}

void PhysListener::findGeomsInRegion(int arg2, int arg3, int arg4, float arg5, Geom ***arg6) {
	stub("PhysListener::findGeomsInRegion");
}

void PhysListener::findObjectsInRegion(int arg2, int arg3, int arg4, int arg5, int *arg6) {
	stub("PhysListener::findObjectsInRegion");
}

PhysicalObject::PhysicalObject() {
	stub("PhysicalObject::PhysicalObject");
}

PhysicalObject::PhysicalObject(Scene *arg2) {
	stub("PhysicalObject::PhysicalObject");
}

PhysicalObject::PhysicalObject(char **arg2) {
	stub("PhysicalObject::PhysicalObject");
}

int PhysicalObject::processMessage(Command *arg2) {
	stub("PhysicalObject::processMessage");
	return 0;
}

void PhysicalObject::setPos(uint32 arg2) {
	stub("PhysicalObject::setPos");
}

void PhysicalObject::clearPhysics() {
	stub("PhysicalObject::clearPhysics");
}

int PhysicalObject::removeThis() {
	stub("PhysicalObject::removeThis");
	return 0;
}

void PhysicalObject::render(uint32 arg2, uint32 arg3) {
	stub("PhysicalObject::render");
}

int PhysicalObject::init(uint32 *arg2) {
	stub("PhysicalObject::init");
	return 0;
}

void PhysicalObject::setPos(float arg2, float arg3, float arg4) {
	stub("PhysicalObject::setPos");
}

float PhysicalObject::initPhysics() {
	stub("PhysicalObject::initPhysics");
	return 0.0f;
}

PhysicalObject *PhysicalObject::getRect(int arg2) {
	stub("PhysicalObject::getRect");
	return nullptr;
}

int PhysicalObject::getPhysListener() {
	stub("PhysicalObject::getPhysListener");
	return 0;
}

void PhysicalObject::update() {
	stub("PhysicalObject::update");
}

void PhysicalObject::addForce(int arg2) {
	stub("PhysicalObject::addForce");
}

int PhysicalObject::setVel(float arg2, float arg3, float arg4) {
	stub("PhysicalObject::setVel");
	return 0;
}

void PhysicalObject::getVel(int arg2) {
	stub("PhysicalObject::getVel");
}

int PhysicalObject::getRotation() {
	stub("PhysicalObject::getRotation");
	return 0;
}

int PhysicalObject::setRotation(float arg2) {
	stub("PhysicalObject::setRotation");
	return 0;
}

PhysicalObject *PhysicalObject::getPos(int arg2) {
	stub("PhysicalObject::getPos");
	return nullptr;
}

int PhysicalObject::setGravityScale(float arg2) {
	stub("PhysicalObject::setGravityScale");
	return 0;
}

int PhysicalObject::setGravityMode(int arg2) {
	stub("PhysicalObject::setGravityMode");
	return 0;
}

void PhysicalObject::physicalStop() {
	stub("PhysicalObject::physicalStop");
}

void PhysicalObject::calcB2AABB(int arg2) {
	stub("PhysicalObject::calcB2AABB");
}

PhysicalObject *PhysicalObject::getBoundBox(int arg2) {
	stub("PhysicalObject::getBoundBox");
	return nullptr;
}

float PhysicalObject::setMass(float arg2) {
	stub("PhysicalObject::setMass");
	return 0.0f;
}

int PhysicalObject::getMass() {
	stub("PhysicalObject::getMass");
	return 0;
}

int PhysicalObject::scale(int arg2, int arg3, int arg4, int arg5) {
	stub("PhysicalObject::scale");
	return 0;
}

int PhysicalObject::scale(float arg2) {
	stub("PhysicalObject::scale");
	return 0;
}

void PhysicalObject::setMaskBits(int arg2) {
	stub("PhysicalObject::setMaskBits");
}

void PhysicalObject::setCategoryBits(int arg2) {
	stub("PhysicalObject::setCategoryBits");
}

int PhysicalObject::setSensor(int arg2) {
	stub("PhysicalObject::setSensor");
	return 0;
}

float PhysicalObject::setRotatable(int arg2) {
	stub("PhysicalObject::setRotatable");
	return 0.0f;
}

int PhysicalObject::getRotatable() {
	stub("PhysicalObject::getRotatable");
	return 0;
}

PhysicalObject *PhysicalObject::getVertexsAt(int arg2, int arg3) {
	stub("PhysicalObject::getVertexsAt");
	return nullptr;
}

void PhysicalObject::removeGeom(Geom *arg2) {
	stub("PhysicalObject::removeGeom");
}

void PhysicalObject::removeGeom(int arg2) {
	stub("PhysicalObject::removeGeom");
}

uint32 PhysicalObject::init(void *arg2) {
	stub("PhysicalObject::init");
	return 0;
}

void PhysicalObject::addGeom(Geom *arg2) {
	stub("PhysicalObject::addGeom");
}

PhysGround::PhysGround() {
	stub("PhysGround::PhysGround");
}

PhysGround::PhysGround(Scene *arg2) {
	stub("PhysGround::PhysGround");
}

PhysicalObject *PhysGround::initPhysics() {
	stub("PhysGround::initPhysics");
	return nullptr;
}

void PhysGround::addPoint(uint32 arg2, uint32 arg3) {
	stub("PhysGround::addPoint");
}

uint32 PhysGround::init(void *arg2) {
	stub("PhysGround::init");
	return 0;
}

VisForPhys::VisForPhys() {
	stub("VisForPhys::VisForPhys");
}

VisForPhys::VisForPhys(void *arg2, Geom *arg3) {
	stub("VisForPhys::VisForPhys");
}

VisForPhys::VisForPhys(VisForPhys *arg2, Geom *arg3) {
	stub("VisForPhys::VisForPhys");
}

void VisForPhys::setPos(float arg2, float arg3) {
	stub("VisForPhys::setPos");
}

int VisForPhys::setZ(float arg2) {
	stub("VisForPhys::setZ");
	return 0;
}

int VisForPhys::setRotate() {
	stub("VisForPhys::setRotate");
	return 0;
}

float VisForPhys::recalcVisible() {
	stub("VisForPhys::recalcVisible");
	return 0.0f;
}

void VisForPhys::setVisibleObj(bool arg2) {
	stub("VisForPhys::setVisibleObj");
}

void VisForPhys::onRender(float arg2, float arg3) {
	stub("VisForPhys::onRender");
}

JointBuilder::JointBuilder() {
	stub("JointBuilder::JointBuilder");
}

JointBuilder::JointBuilder(PhysListener *arg2) {
	stub("JointBuilder::JointBuilder");
}

void *JointBuilder::buildJoint(void *arg2) {
	stub("JointBuilder::buildJoint");
	return nullptr;
}

Geom::Geom() {
	stub("Geom::Geom");
}

Geom::Geom(PhysicalObject *arg2) {
	stub("Geom::Geom");
}

Geom::Geom(VisForPhys **arg2) {
	stub("Geom::Geom");
}

void Geom::scale() {
	stub("Geom::scale");
}

void Geom::getVertices() {
	stub("Geom::getVertices");
}

int Geom::setPhysObject(int arg2) {
	stub("Geom::setPhysObject");
	return 0;
}

void Geom::setPos(float arg2, float arg3) {
	stub("Geom::setPos");
}

int Geom::getPhysObj() {
	stub("Geom::getPhysObj");
	return 0;
}

int Geom::getVisObj() {
	stub("Geom::getVisObj");
	return 0;
}

void Geom::setVisObj(VisForPhys *arg2) {
	stub("Geom::setVisObj");
}

Geom *Geom::getWorldCenter(int arg2) {
	stub("Geom::getWorldCenter");
	return nullptr;
}

int Geom::updateVis(float arg2, float arg3) {
	stub("Geom::updateVis");
	return 0;
}

void Geom::getRegion(int arg2) {
	stub("Geom::getRegion");
}

void Geom::getRegion() {
	stub("Geom::getRegion");
}

Geom *Geom::getBoundingBox(int arg2) {
	stub("Geom::getBoundingBox");
	return nullptr;
}

void Geom::init(void *arg2) {
	stub("Geom::init");
}

GeomParams *Geom::init(GeomParams *arg2) {
	stub("Geom::init");
	return nullptr;
}

GeomBox::GeomBox() {
	stub("GeomBox::GeomBox");
}

GeomBox::GeomBox(PhysicalObject *arg2) {
	stub("GeomBox::GeomBox");
}

void *GeomBox::createGeom() {
	stub("GeomBox::createGeom");
	return nullptr;
}

float GeomBox::scale(int arg2, int arg3, int arg4, int arg5) {
	stub("GeomBox::scale");
	return 0.0f;
}

void GeomBox::init(void *arg2) {
	stub("GeomBox::init");
}

GeomParams *GeomBox::init(GeomParams *arg2) {
	stub("GeomBox::init");
	return nullptr;
}

GeomBox *GeomBox::getVertices(int arg2) {
	stub("GeomBox::getVertices");
	return nullptr;
}

GeomCircle::GeomCircle() {
	stub("GeomCircle::GeomCircle");
}

GeomCircle::GeomCircle(PhysicalObject *arg2) {
	stub("GeomCircle::GeomCircle");
}

void GeomCircle::scale() {
	stub("GeomCircle::scale");
}

void *GeomCircle::createGeom() {
	stub("GeomCircle::createGeom");
	return nullptr;
}

void GeomCircle::scale(float arg2, float arg3, int arg4) {
	stub("GeomCircle::scale");
}

void GeomCircle::init(void *arg2) {
	stub("GeomCircle::init");
}

GeomParams *GeomCircle::init(GeomParams *arg2) {
	stub("GeomCircle::init");
	return nullptr;
}

GeomEdge::GeomEdge() {
	stub("GeomEdge::GeomEdge");
}

GeomEdge::GeomEdge(PhysicalObject *arg2) {
	stub("GeomEdge::GeomEdge");
}

void GeomEdge::scale(int arg2, int arg3, int arg4, int arg5) {
	stub("GeomEdge::scale");
}

void *GeomEdge::createGeom() {
	stub("GeomEdge::createGeom");
	return nullptr;
}

void GeomEdge::setPoints(int *arg2, int *arg3) {
	stub("GeomEdge::setPoints");
}

void GeomEdge::init(void *arg2) {
	stub("GeomEdge::init");
}

GeomParams *GeomEdge::init(GeomParams *arg2) {
	stub("GeomEdge::init");
	return nullptr;
}

GeomPolygon::GeomPolygon() {
	stub("GeomPolygon::GeomPolygon");
}

GeomPolygon::GeomPolygon(PhysicalObject *arg2) {
	stub("GeomPolygon::GeomPolygon");
}

void GeomPolygon::getRect(int arg2, int arg3) {
	stub("GeomPolygon::getRect");
}

GeomPolygon *GeomPolygon::getVertices(int arg2) {
	stub("GeomPolygon::getVertices");
	return nullptr;
}

void *GeomPolygon::createGeom() {
	stub("GeomPolygon::createGeom");
	return nullptr;
}

float GeomPolygon::scale(int arg2, int arg3, int arg4, int arg5) {
	stub("GeomPolygon::scale");
	return 0.0f;
}

void GeomPolygon::init(void *arg2) {
	stub("GeomPolygon::init");
}

void GeomPolygon::init(uint32 arg2, uint32 arg3) {
	stub("GeomPolygon::init");
}

GeomTriangle::GeomTriangle() {
	stub("GeomTriangle::GeomTriangle");
}

GeomTriangle::GeomTriangle(PhysicalObject *arg2) {
	stub("GeomTriangle::GeomTriangle");
}

void *GeomTriangle::createGeom() {
	stub("GeomTriangle::createGeom");
	return nullptr;
}

float GeomTriangle::scale(int arg2, int arg3, int arg4, int arg5) {
	stub("GeomTriangle::scale");
	return 0.0f;
}

void GeomTriangle::update(uint32 arg2) {
	stub("GeomTriangle::update");
}

void GeomTriangle::init(void *arg2) {
	stub("GeomTriangle::init");
}

GeomParams *GeomTriangle::init(GeomParams *arg2) {
	stub("GeomTriangle::init");
	return nullptr;
}

GeomTriangle *GeomTriangle::getVertices(int arg2) {
	stub("GeomTriangle::getVertices");
	return nullptr;
}

GeomRegion::GeomRegion() {
	stub("GeomRegion::GeomRegion");
}

GeomRegion *GeomRegion::getSize(float *arg2) {
	stub("GeomRegion::getSize");
	return nullptr;
}

GeomRegion *GeomRegion::getLocalCenter(float *arg2) {
	stub("GeomRegion::getLocalCenter");
	return nullptr;
}

Joint::Joint() {
	stub("Joint::Joint");
}

Joint::Joint(int arg2) {
	stub("Joint::Joint");
}

int Joint::getWorld() {
	stub("Joint::getWorld");
	return 0;
}

void Joint::init() {
	stub("Joint::init");
}

int Joint::createJoint() {
	stub("Joint::createJoint");
	return 0;
}

int Joint::destroyJoint() {
	stub("Joint::destroyJoint");
	return 0;
}

void Joint::removeThis() {
	stub("Joint::removeThis");
}

int Joint::setBodies(int arg2, int arg3) {
	stub("Joint::setBodies");
	return 0;
}

int Joint::getBody1Id() {
	stub("Joint::getBody1Id");
	return 0;
}

int Joint::getBody2Id() {
	stub("Joint::getBody2Id");
	return 0;
}

JointDef::JointDef() {
	stub("JointDef::JointDef");
}

JointDistanceDef::JointDistanceDef() {
	stub("JointDistanceDef::JointDistanceDef");
}

void *JointDistanceDef::createJoint(Joint *arg2) {
	stub("JointDistanceDef::createJoint");
	return nullptr;
}

JointRevoluteDef::JointRevoluteDef() {
	stub("JointRevoluteDef::JointRevoluteDef");
}

void *JointRevoluteDef::createJoint(Joint *arg2) {
	stub("JointRevoluteDef::createJoint");
	return nullptr;
}

JointRopeDef::JointRopeDef() {
	stub("JointRopeDef::JointRopeDef");
}

void *JointRopeDef::createJoint(Joint *arg2) {
	stub("JointRopeDef::createJoint");
	return nullptr;
}

JointWeldDef::JointWeldDef() {
	stub("JointWeldDef::JointWeldDef");
}

void *JointWeldDef::createJoint(Joint *arg2) {
	stub("JointWeldDef::createJoint");
	return nullptr;
}

JointWheelDef::JointWheelDef() {
	stub("JointWheelDef::JointWheelDef");
}

void *JointWheelDef::createJoint(Joint *arg2) {
	stub("JointWheelDef::createJoint");
	return nullptr;
}

PhysDebugDraw::PhysDebugDraw() {
	stub("PhysDebugDraw::PhysDebugDraw");
}

int PhysDebugDraw::setScale(int arg2, int arg3) {
	stub("PhysDebugDraw::setScale");
	return 0;
}

int PhysDebugDraw::setScroll(int arg2, int arg3) {
	stub("PhysDebugDraw::setScroll");
	return 0;
}

void PhysDebugDraw::drawString(int arg2, int arg3, char *arg4, int arg5) {
	stub("PhysDebugDraw::drawString");
}

void PhysDebugDraw::drawPolygon(float *arg2, int arg3, int *arg4) {
	stub("PhysDebugDraw::drawPolygon");
}

void PhysDebugDraw::drawSolidPolygon(float *arg2, int arg3, int *arg4) {
	stub("PhysDebugDraw::drawSolidPolygon");
}

void PhysDebugDraw::drawCircle(float *arg2, float arg3, int *arg4) {
	stub("PhysDebugDraw::drawCircle");
}

void PhysDebugDraw::drawSolidCircle(float *arg2, float arg3, int arg4, int *arg5) {
	stub("PhysDebugDraw::drawSolidCircle");
}

void PhysDebugDraw::drawSegment(float *arg2, float *arg3, int *arg4) {
	stub("PhysDebugDraw::drawSegment");
}

void PhysDebugDraw::drawTransform(float *arg2) {
	stub("PhysDebugDraw::drawTransform");
}

void PhysDebugDraw::drawPoint(float *arg2, int arg3, int *arg4) {
	stub("PhysDebugDraw::drawPoint");
}

void PhysDebugDraw::drawAABB(float *arg2, int *arg3) {
	stub("PhysDebugDraw::drawAABB");
}

PhysController::PhysController() {
}

QueryGeomsInRegion::QueryGeomsInRegion() {
	stub("QueryGeomsInRegion::QueryGeomsInRegion");
}

int QueryGeomsInRegion::reportFixture(Geom **arg2, Geom *arg3) {
	stub("QueryGeomsInRegion::reportFixture");
	return 0;
}

} // End of namespace NGI
