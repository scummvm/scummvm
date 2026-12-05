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
#include "ngi/objects.h"
#include "ngi/physics.h"
#include "ngi/scene.h"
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

// CPhysicalObject

static int findObjectId(const Common::String &name) {
	uint32 id = 0;
	if (!g_ngi->_gameProject->_objectIds.findId(name, id))
		warning("Unknown object id '%s'", name.c_str());
	return id;
}

PhysicalObject::PhysicalObject(Scene *scene) : _scene(scene) {
	_title = "empty";
	_params._categoryBits = g_ngi->physRegistrator().getCategory("catbits_default");
	_params._maskBits = g_ngi->physRegistrator().getCategory("catbits_all");
}

PhysicalObject::PhysicalObject(PhysicalObject *source) : GameObject(source), _scene(source->_scene), _locale(source->_locale),
		_params(source->_params), _gravityScale(source->_gravityScale) {
}

PhysicalObject::~PhysicalObject() {
	for (Geom *geom : _geoms)
		delete geom;
}

// CGameObject::Init, then the object's own attributes and its geometries
void PhysicalObject::init(const XmlNode &node) {
	_id = findObjectId(node.attrStr("id", ""));
	_objectFlags = node.attrInt("flags", 0);
	_title = node.attrStr("title", "empty");
	_locale = node.attrBool("locale", false);

	_params._physFlags = node.attrInt("physflags", 0);
	_params._categoryBits = node.attrInt("catbits", g_ngi->physRegistrator().getCategory("catbits_default"));
	_params._maskBits = node.attrInt("maskbits", g_ngi->physRegistrator().getCategory("catbits_all"));
	_params._x = node.attrFloat("x", 0.0f);
	_params._y = node.attrFloat("y", 0.0f);
	_params._material = g_ngi->physMaterials().getMaterial(node.attrStr("material", "DEFAULT"));

	for (uint i = 0; i < node.childCount(); i++) {
		const Common::String &name = node[i].name();
		Geom *geom = nullptr;
		if (name == "VELOCITY") {
			_params._velocityX = node[i].attrFloat("x", 0.0f);
			_params._velocityY = node[i].attrFloat("y", 0.0f);
		} else if (name == "FORCE") {
			_params._forceX = node[i].attrFloat("x", 0.0f);
			_params._forceY = node[i].attrFloat("y", 0.0f);
		} else if (name == "GEOMBOX") {
			geom = new GeomBox(this);
		} else if (name == "GEOMTRIANGLE") {
			geom = new GeomTriangle(this);
		} else if (name == "GEOMCIRCLE") {
			geom = new GeomCircle(this);
		} else if (name == "GEOMEDGE") {
			geom = new GeomEdge(this);
		}
		if (geom) {
			geom->init(node[i]);
			_geoms.push_back(geom);
		}
	}
}

int PhysicalObject::processMessage(Command *command) {
	return 0;
}

void PhysicalObject::removeThis() {
	for (Geom *geom : _geoms)
		delete geom;
	_geoms.clear();
	clearPhysics();
	getPhysListener()->removeObject(this);
	delete this; // CGameObject::RemoveThis
}

void PhysicalObject::init(const PhysObjParams &params) {
	_id = params._id;
	_params = params;
}

void PhysicalObject::initPhysics() {
	b2BodyDef def;
	def.type = (_params._physFlags & 2) ? b2_staticBody : b2_dynamicBody;
	def.position.Set(_params._x / 30.0f, _params._y / 30.0f);
	def.linearVelocity.Set(_params._velocityX, _params._velocityY);
	if (!(_params._physFlags & 4))
		def.fixedRotation = true;

	_body = getPhysListener()->getWorld()->CreateBody(&def);
	_body->SetUserData(this);
	_body->ApplyForceToCenter(b2Vec2(_params._forceX, _params._forceY));
	_body->SetLinearDamping(_params._linearDamping);
	_body->SetAngularDamping(_params._angularDamping);

	for (Geom *geom : _geoms) {
		geom->setPhysObject(this);
		geom->createGeom();
	}
}

void PhysicalObject::clearPhysics() {
	if (_body) {
		getPhysListener()->getWorld()->DestroyBody(_body);
		_body = nullptr;
	}
}

void PhysicalObject::update(uint32 elapsed) {
	for (Geom *geom : _geoms)
		geom->updateVis(getPhysListener()->_scale.x, getPhysListener()->_scale.y);
}

void PhysicalObject::render(const Vector2 &scroll) {
	for (Geom *geom : _geoms) {
		if (geom->getVisObj())
			geom->getVisObj()->onRender(scroll.x, scroll.y);
	}
}

void PhysicalObject::setPos(Vector2 pos) {
	if (_body) {
		_body->SetTransform(b2Vec2(pos.x / 30.0f, pos.y / 30.0f), _body->GetAngle());
		_body->SetAwake(true);
	}
}

void PhysicalObject::setPos(float x, float y) {
	Vector2 pos;
	pos.x = x;
	pos.y = y;
	setPos(pos);
}

Vector4 PhysicalObject::getRect() const {
	return getBoundBox().getWorldRect();
}

PhysListener *PhysicalObject::getPhysListener() const {
	return _scene->_physListener.get();
}

void PhysicalObject::addForce(const Vector2 &force) {
	if (_body)
		_body->ApplyForceToCenter(b2Vec2(force.x, force.y));
}

void PhysicalObject::setVel(float x, float y) {
	if (_body)
		_body->SetLinearVelocity(b2Vec2(x, y));
}

Vector2 PhysicalObject::getVel() const {
	Vector2 vel = Vector2();
	if (_body) {
		vel.x = _body->GetLinearVelocity().x;
		vel.y = _body->GetLinearVelocity().y;
	}
	return vel;
}

float PhysicalObject::getRotation() const {
	return _body ? _body->GetAngle() : 0.0f;
}

void PhysicalObject::setRotation(float angle) {
	if (_body) {
		_body->SetTransform(_body->GetPosition(), angle);
		_body->SetAwake(true);
	}
}

void PhysicalObject::setGravityScale(float scale) {
	_gravityScale = scale;
	if (_body)
		_body->SetGravityScale(scale);
}

void PhysicalObject::setGravityMode(bool enable) {
	if (_body)
		_body->SetGravityScale(enable ? _gravityScale : 0.0f);
}

void PhysicalObject::physicalStop() {
	if (!_body)
		return;
	_body->SetLinearVelocity(b2Vec2_zero);
	_body->SetLinearDamping(0.0f);
	if (_body->GetType() != b2_staticBody)
		_body->SetAngularVelocity(0.0f);
	_body->SetAngularDamping(0.0f);
}

void PhysicalObject::setMass(float mass) {
	b2MassData data;
	data.mass = mass;
	data.center = _body->GetLocalCenter();
	data.I = _body->GetInertia();
	_body->SetMassData(&data);
}

float PhysicalObject::getMass() const {
	return _body->GetMass();
}

void PhysicalObject::scale(const Vector4 &rect) {
	for (Geom *geom : _geoms)
		geom->scale(rect);
}

void PhysicalObject::scale(float value) {
	for (Geom *geom : _geoms)
		geom->scale(value);
}

void PhysicalObject::setMaskBits(uint32 bits) {
	_params._maskBits = bits;
	for (Geom *geom : _geoms)
		geom->_params._maskBits = bits;
}

void PhysicalObject::setCategoryBits(uint32 bits) {
	_params._categoryBits = bits;
	for (Geom *geom : _geoms)
		geom->_params._categoryBits = bits;
}

void PhysicalObject::setSensor(bool sensor) {
	for (Geom *geom : _geoms)
		geom->_fixture->SetSensor(sensor);
}

void PhysicalObject::setRotatable(bool rotatable) {
	if (rotatable)
		_params._physFlags |= 4;
	else
		_params._physFlags &= ~4;
	_body->SetFixedRotation(!(_params._physFlags & 4));
}

int PhysicalObject::getRotatable() const {
	return (_params._physFlags & 4) ? -1 : 0;
}

Common::Array<Vector2> PhysicalObject::getVertexsAt(int index) {
	if (index < static_cast<int>(_geoms.size()))
		return _geoms[index]->getVertices();
	return Common::Array<Vector2>();
}

void PhysicalObject::removeGeom(Geom *geom) {
	for (uint i = 0; i < _geoms.size(); i++) {
		if (_geoms[i] == geom) {
			_body->DestroyFixture(geom->_fixture);
			_geoms.remove_at(i);
			return;
		}
	}
}

// the geometry is found by its type, as the original compares the first field of the parameters
void PhysicalObject::removeGeom(int type) {
	for (uint i = 0; i < _geoms.size(); i++) {
		if (_geoms[i]->_params._type == type) {
			_geoms.remove_at(i);
			return;
		}
	}
}

void PhysicalObject::addGeom(Geom *geom) {
	_geoms.push_back(geom);
	geom->setPhysObject(this);
}

b2AABB PhysicalObject::calcB2AABB() const {
	b2AABB result = b2AABB();
	if (_geoms.empty())
		return result;

	result = _geoms[0]->_fixture->GetAABB(0);
	for (uint i = 1; i < _geoms.size(); i++) {
		const b2AABB &aabb = _geoms[i]->_fixture->GetAABB(0);
		result.lowerBound.x = MIN(result.lowerBound.x, aabb.lowerBound.x);
		result.lowerBound.y = MIN(result.lowerBound.y, aabb.lowerBound.y);
		result.upperBound.x = MAX(result.upperBound.x, aabb.upperBound.x);
		result.upperBound.y = MAX(result.upperBound.y, aabb.upperBound.y);
	}
	return result;
}

BoundBox PhysicalObject::getBoundBox() const {
	const b2AABB aabb = calcB2AABB();
	BoundBox box;
	box.setAABB(aabb);
	Vector4 rect;
	rect.x = aabb.lowerBound.x * 30.0f;
	rect.y = aabb.lowerBound.y * 30.0f;
	rect.z = aabb.upperBound.x * 30.0f;
	rect.w = aabb.upperBound.y * 30.0f;
	box.setWorldRect(rect);
	return box;
}

Vector2 PhysicalObject::getPos() const {
	Vector2 pos = Vector2();
	if (_body) {
		pos.x = _body->GetPosition().x * 30.0f;
		pos.y = _body->GetPosition().y * 30.0f;
	}
	return pos;
}

// CPhysGround

PhysGround::PhysGround(Scene *scene) : PhysicalObject(scene) {
}

void PhysGround::addPoint(float x, float y) {
	Vector2 point;
	point.x = x;
	point.y = y;
	_points.push_back(point);
}

void PhysGround::init(const XmlNode &node) {
	_id = findObjectId(node.attrStr("id", ""));
	_objectFlags = node.attrInt("flags", 0);
	_title = node.attrStr("title", "empty");
	_locale = node.attrBool("locale", false);

	_params._physFlags = 3;
	_params._categoryBits = node.attrInt("catbits", g_ngi->physRegistrator().getCategory("catbits_default"));
	_params._maskBits = node.attrInt("maskbits", g_ngi->physRegistrator().getCategory("catbits_all"));
	_params._x = node.attrFloat("x", 0.0f);
	_params._y = node.attrFloat("y", 0.0f);
	_params._material._density = 0.0f;
	_params._material._friction = 0.6f;

	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "POINT")
			addPoint(node[i].attrFloat("x", 0.0f), node[i].attrFloat("y", 0.0f));
	}
}

// The edges are added every time, also when the world is made again (as the original)
void PhysGround::initPhysics() {
	if (_points.size() < 2)
		return;

	b2BodyDef def;
	def.type = b2_staticBody;
	def.position.Set(_points[0].x / 30.0f, _points[0].y / 30.0f);
	_body = getPhysListener()->getWorld()->CreateBody(&def);
	_body->SetUserData(this);

	Vector2 previous = _points[0];
	for (uint i = 1; i < _points.size(); i++) {
		GeomParams params;
		params._material._friction = _params._material._friction;
		params._material._density = _params._material._density;
		GeomEdge *edge = new GeomEdge();
		edge->init(params);
		edge->setPoints(previous, _points[i]);
		addGeom(edge);
		edge->createGeom();
		previous = _points[i];
	}
	_params._physFlags |= 2;
	setPos(_params._x, _params._y);
}

PhysListener::PhysListener() {
	stub("PhysListener::PhysListener");
}

PhysListener::PhysListener(Scene *arg2) {
	stub("PhysListener::PhysListener");
	_scene = arg2;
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

b2World *PhysListener::getWorld() const {
	return _world;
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

void PhysListener::removeObject(PhysicalObject *object) {
	for (uint i = 0; i < _objects.size(); i++) {
		if (_objects[i] == object) {
			_objects.remove_at(i);
			break;
		}
	}
}

void PhysListener::addObject(PhysicalObject *object) {
	_objects.push_back(object);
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

} // End of namespace NGI
