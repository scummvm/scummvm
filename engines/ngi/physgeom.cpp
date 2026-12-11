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

// The geometries of the Android physics (IGeom and its children, CVisForPhys, the query callbacks)

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/physics.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/xmlnode.h"

namespace NGI {

// the pixels of the game are 30 to the meter
static const float kScale = 30.0f;

// CIDList::FindId: a name that is not known gives 0
static int findObjectId(const Common::String &name) {
	uint32 id = 0;
	if (!g_ngi->_gameProject->_objectIds.findId(name, id))
		warning("Unknown object id '%s'", name.c_str());
	return id;
}

Vector2 GeomRegion::getSize() const {
	Vector2 size;
	size.x = _right - _left;
	size.y = _bottom - _top;
	return size;
}

Vector2 GeomRegion::getLocalCenter() const {
	Vector2 center;
	center.x = (_left + _right) * 0.5f;
	center.y = (_bottom + _top) * 0.5f;
	return center;
}

static GeomRegion rectRegion(const Vector4 &rect) {
	GeomRegion region;
	region._left = rect.x;
	region._top = rect.y;
	region._right = rect.z;
	region._bottom = rect.w;
	return region;
}

// CVisForPhys

VisForPhys::VisForPhys(const XmlNode &node, Geom *geom) {
	_dx = node.attrInt("dx", 0);
	_dy = node.attrInt("dy", 0);
	const bool dontScale = node.attrBool("dontScale", false);
	_geom = geom;
	_window._right = 1.0f;
	_window._bottom = 1.0f;
	_dontScale = dontScale;
	_stroke = node.attrBool("stroke", false);
	const float red = node.attrFloat("R", 0.0f);
	const float green = node.attrFloat("G", 0.0f);
	const float blue = node.attrFloat("B", 0.0f);
	const float alpha = node.attrFloat("A", 0.0f);
	_red = red / 255.0f;
	_green = green / 255.0f;
	_blue = blue / 255.0f;
	_alpha = alpha / 255.0f;
	_thickness = node.attrInt("thickness", 0);

	Scene *scene = _geom->getPhysObj()->_scene;
	VisibleObject *object = scene->findVisibleObject(findObjectId(node.attrStr("id", "")), 0);
	setVisibleObj(object, _dontScale);
}

VisForPhys::VisForPhys(const VisForPhys &source, Geom *geom) {
	_dx = source._dx;
	_dy = source._dy;
	_dontScale = source._dontScale;
	_window = source._window;
	_geom = geom;
	_red = source._red;
	_green = source._green;
	_blue = source._blue;
	_alpha = source._alpha;
	_thickness = source._thickness;
	_stroke = source._stroke;
	setVisibleObj(source._visObj, false);
}

VisForPhys::~VisForPhys() {
	removeVisObj();
}

// The original deletes it (CGameObject::RemoveThis). The scene owns it here: take it out first;
// an object the scene has freed already is not touched.
void VisForPhys::removeVisObj() {
	if (!_visObj)
		return;
	PhysicalObject *physObj = _geom ? _geom->getPhysObj() : nullptr;
	Scene *scene = physObj ? physObj->_scene : nullptr;
	if (scene) {
		if (_visObj->_objtype == kObjTypeStaticANIObject) {
			AniObject *ani = static_cast<AniObject *>(_visObj);
			for (uint i = 0; i < scene->_aniObjects.size(); i++) {
				if (scene->_aniObjects[i] == ani) {
					scene->removeAni(ani);
					delete ani;
					break;
				}
			}
		} else if (_visObj->_objtype == kObjTypePictureObject) {
			static_cast<PictureObject *>(_visObj)->removeThis();
		}
	}
	_visObj = nullptr;
}

void VisForPhys::setPos(float x, float y) {
	if (_visObj)
		_visObj->setCenterF(x + static_cast<float>(_dx), static_cast<float>(_dy) + y);
}

void VisForPhys::setZ(float z) {
	if (_visObj)
		_visObj->_z = z;
}

void VisForPhys::setRotate() {
	if (_visObj)
		_visObj->_rotation = _geom->getPhysObj()->_body->GetAngle();
}

static float truncated(float value) {
	return static_cast<float>(static_cast<int>(value * 10000.0f)) / 10000.0f;
}

void VisForPhys::recalcVisible() {
	const GeomRegion region = _geom->getRegion();
	bool loadedHere = false;
	bool loaded;
	if (_visObj->_objtype == kObjTypeStaticANIObject)
		loaded = static_cast<AniObject *>(_visObj)->isTextureLoaded();
	else
		loaded = static_cast<PictureObject *>(_visObj)->isTextureLoaded();
	if (!loaded) {
		if (_visObj->_objtype == kObjTypeStaticANIObject)
			static_cast<AniObject *>(_visObj)->load();
		else
			static_cast<PictureObject *>(_visObj)->load();
		loadedHere = true;
	}

	Vector2 fullSize;
	if (_visObj->_objtype == kObjTypeStaticANIObject) {
		fullSize = static_cast<AniObject *>(_visObj)->getFullSize();
	} else {
		fullSize = static_cast<PictureObject *>(_visObj)->getFullSizeF();
	}
	const Vector2 size = region.getSize();
	const float scaleX = size.x / fullSize.x;
	const float scaleY = size.y / fullSize.y;

	if (_dontScale) {
		if (truncated(_window._right - _window._left) != truncated(scaleX) || truncated(_window._bottom - _window._top) != truncated(scaleY)) {
			const float left = (1.0f - scaleX) * static_cast<float>(g_ngi->_rnd.getRandomNumber(0x7FFFFFFF)) * 4.656613e-10f;
			_window._left = left;
			_window._right = left + scaleX;
			const float top = (1.0f - scaleY) * static_cast<float>(g_ngi->_rnd.getRandomNumber(0x7FFFFFFF)) * 4.656613e-10f;
			_window._top = top;
			_window._bottom = top + scaleY;
		}
		_visObj->_windowLeft = _window._left;
		_visObj->_windowTop = _window._top;
		_visObj->_windowRight = _window._right;
		_visObj->_windowBottom = _window._bottom;
	} else {
		_visObj->_scaleX = scaleX;
		_visObj->_scaleY = scaleY;
	}

	if (loadedHere) {
		if (_visObj->_objtype == kObjTypeStaticANIObject)
			static_cast<AniObject *>(_visObj)->unload();
		else
			static_cast<PictureObject *>(_visObj)->unload();
	}
}

// CVisForPhys::SetVisibleObj (114AA8): the object is copied into the scene of the physics object
void VisForPhys::setVisibleObj(VisibleObject *object, bool dontScale) {
	removeVisObj();
	_dontScale = dontScale;
	if (!object)
		return;

	Scene *scene = _geom->getPhysObj()->_scene;
	if (object->_objtype == kObjTypeStaticANIObject) {
		AniObject *copy = new AniObject(static_cast<AniObject *>(object));
		_visObj = copy;
		scene->addGameObject(copy);
	} else if (object->_objtype == kObjTypePictureObject) {
		PictureObject *copy = new PictureObject(static_cast<PictureObject *>(object));
		_visObj = copy;
		scene->addGameObject(copy);
	} else {
		warning("STUB/untested: VisForPhys::setVisibleObj: object %d is neither a picture nor an animation", object->_id);
		return;
	}

	// the visible bit (+8 bit 0) is _objectFlags 1 and _flags 4 (D85)
	_visObj->_objectFlags |= 1;
	_visObj->_flags |= 4;
	recalcVisible();
}

void VisForPhys::onRender(float scrollX, float scrollY) {
	if (!_stroke)
		return;

	const Vector2 size = _geom->getRegion().getSize();
	const BoundBox box = _geom->getPhysObj()->getBoundBox();
	const float x = box.getWorldRect().x - scrollX;
	const float y = box.getWorldRect().y - scrollY;
	for (int i = 0; i < _thickness; i++) {
		const float offset = static_cast<float>(2 * i);
		physDrawEmptyQuad(_red, _green, _blue, _alpha, x - static_cast<float>(i), y - static_cast<float>(i), offset + size.x, offset + size.y);
	}
}

// IGeom

Geom::Geom() {
}

Geom::Geom(PhysicalObject *physObj) : _physObj(physObj) {
}

Geom::Geom(const Geom &source) {
	_region = source._region;
	_params = source._params;
	if (source._visObj)
		_visObj = new VisForPhys(*source._visObj, this);
}

Geom::~Geom() {
	delete _visObj;
}

void Geom::setPhysObject(PhysicalObject *physObj) {
	_physObj = physObj;
}

void Geom::setPos(float x, float y) {
	if (_visObj)
		_visObj->setPos(x, y);
}

PhysicalObject *Geom::getPhysObj() const {
	return _physObj;
}

VisForPhys *Geom::getVisObj() const {
	return _visObj;
}

void Geom::setVisObj(VisForPhys *visObj) {
	delete _visObj;
	_visObj = visObj;
}

Vector2 Geom::getWorldCenter() const {
	const b2AABB &aabb = _fixture->GetAABB(0);
	Vector2 center;
	center.x = ((aabb.lowerBound.x + aabb.upperBound.x) * 0.5f) * kScale;
	center.y = ((aabb.lowerBound.y + aabb.upperBound.y) * 0.5f) * kScale;
	return center;
}

void Geom::updateVis(float scaleX, float scaleY) {
	if (!_visObj)
		return;
	const Vector2 center = getWorldCenter();
	_visObj->setPos(center.x * scaleX, center.y * scaleY);
	_visObj->setRotate();
}

const GeomRegion &Geom::getRegion() const {
	return _region;
}

Vector4 Geom::getBoundingBox() const {
	const b2AABB &aabb = _fixture->GetAABB(0);
	Vector4 rect;
	rect.x = aabb.lowerBound.x * kScale;
	rect.y = aabb.lowerBound.y * kScale;
	rect.z = aabb.upperBound.x * kScale;
	rect.w = aabb.upperBound.y * kScale;
	return rect;
}

void Geom::scale(float value) {
}

Common::Array<Vector2> Geom::getVertices() {
	return Common::Array<Vector2>();
}

// The "catbits" attribute only decides whether the object's bits are taken, as in the original
void Geom::init(const XmlNode &node) {
	const int categoryBits = node.attrInt("catbits", 0);
	const int maskBits = node.attrInt("maskbits", 0);
	if (categoryBits == 0 && _physObj)
		_params._categoryBits = _physObj->_params._categoryBits;
	if (maskBits == 0 && _physObj)
		_params._maskBits = _physObj->_params._maskBits;

	const Common::String material = node.attrStr("material", "");
	if (!material.empty())
		_params._material = g_ngi->physMaterials().getMaterial(material);
	else if (_physObj)
		_params._material = _physObj->_params._material;

	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "VISOBJ") {
			delete _visObj;
			_visObj = nullptr;
			_visObj = new VisForPhys(node[i], this);
		}
	}
}

void Geom::init(GeomParams &params) {
	_params = params;
}

static void setFixtureDef(b2FixtureDef &def, const Geom &geom, const b2Shape *shape) {
	def.shape = shape;
	def.friction = geom._params._material._friction;
	def.restitution = geom._params._material._restitution;
	def.density = geom._params._material._density;
	def.filter.categoryBits = geom._params._categoryBits;
	def.filter.maskBits = geom._params._maskBits;
}

static b2Fixture *createFixture(Geom &geom, b2FixtureDef &def) {
	b2Fixture *fixture = geom._physObj->_body->CreateFixture(&def);
	geom._fixture = fixture;
	fixture->SetUserData(&geom);
	return fixture;
}

static void setBoxShape(b2PolygonShape &shape, const GeomRegion &region) {
	const Vector2 size = region.getSize();
	const Vector2 center = region.getLocalCenter();
	shape.SetAsBox((size.x * 0.5f) / kScale, (size.y * 0.5f) / kScale, b2Vec2(center.x / kScale, center.y / kScale), 0.0f);
}

static b2PolygonShape *polygonShape(Geom &geom) {
	b2Shape *shape = geom._fixture->GetShape();
	if (!shape || shape->GetType() != b2Shape::e_polygon)
		return nullptr;
	return static_cast<b2PolygonShape *>(shape);
}

static Common::Array<Vector2> polygonVertices(const Geom &geom) {
	Common::Array<Vector2> vertices;
	const b2Shape *shape = geom._fixture->GetShape();
	const b2PolygonShape *polygon = static_cast<const b2PolygonShape *>(shape);
	const b2Transform &xf = geom._fixture->GetBody()->GetTransform();
	const float sine = xf.q.s;
	const float cosine = xf.q.c;
	for (int i = 0; i < polygon->m_vertexCount; i++) {
		const b2Vec2 &vertex = polygon->m_vertices[i];
		Vector2 point;
		point.x = ((cosine * vertex.x - sine * vertex.y) + xf.p.x) * kScale;
		point.y = ((sine * vertex.x + cosine * vertex.y) + xf.p.y) * kScale;
		vertices.push_back(point);
	}
	return vertices;
}

// IGeomBox

GeomBox::GeomBox() {
}

GeomBox::GeomBox(PhysicalObject *physObj) : Geom(physObj) {
}

void GeomBox::init(const XmlNode &node) {
	_region._left = node.attrFloat("left", 0.0f);
	_region._right = node.attrFloat("right", 0.0f);
	_region._top = node.attrFloat("top", 0.0f);
	_region._bottom = node.attrFloat("bottom", 0.0f);
	Geom::init(node);
}

void GeomBox::init(GeomParams &params) {
	Geom::init(params);
	_region._left = _params._left;
	_region._right = _params._right;
	_region._top = _params._top;
	_region._bottom = _params._bottom;
}

b2Fixture *GeomBox::createGeom() {
	b2PolygonShape shape;
	setBoxShape(shape, _region);
	b2FixtureDef def;
	setFixtureDef(def, *this, &shape);
	return createFixture(*this, def);
}

void GeomBox::scale(const Vector4 &rect) {
	_region = rectRegion(rect);
	b2PolygonShape *shape = polygonShape(*this);
	if (shape)
		setBoxShape(*shape, _region);
}

Common::Array<Vector2> GeomBox::getVertices() {
	return polygonVertices(*this);
}

// IGeomCircle

GeomCircle::GeomCircle() {
}

GeomCircle::GeomCircle(PhysicalObject *physObj) : Geom(physObj) {
}

void GeomCircle::init(const XmlNode &node) {
	_params._x = node.attrFloat("x", 0.0f);
	_params._y = node.attrFloat("y", 0.0f);
	const float radius = node.attrFloat("radius", 0.0f);
	_params._radius = radius;
	_region._right = radius;
	_region._bottom = radius;
	_region._left = -radius;
	_region._top = -radius;
	Geom::init(node);
}

void GeomCircle::init(GeomParams &params) {
	Geom::init(params);
	const float radius = _params._radius;
	_region._left = -radius;
	_region._right = radius;
	_region._top = -radius;
	_region._bottom = radius;
}

b2Fixture *GeomCircle::createGeom() {
	b2CircleShape shape;
	shape.m_radius = _params._radius / kScale;
	shape.m_p.Set(_params._x / kScale, _params._y / kScale);
	b2FixtureDef def;
	setFixtureDef(def, *this, &shape);
	return createFixture(*this, def);
}

static b2CircleShape *circleShape(Geom &geom) {
	b2Shape *shape = geom._fixture->GetShape();
	if (!shape || shape->GetType() != b2Shape::e_circle)
		return nullptr;
	return static_cast<b2CircleShape *>(shape);
}

void GeomCircle::scale(const Vector4 &rect) {
	_region = rectRegion(rect);
	b2CircleShape *shape = circleShape(*this);
	if (shape)
		shape->m_radius = (_region.getSize().x * 0.5f) / kScale;
}

// the original only moves the left side of the region
void GeomCircle::scale(float value) {
	_region._left = -value;
	b2CircleShape *shape = circleShape(*this);
	if (shape)
		shape->m_radius = value / kScale;
}

// IGeomEdge

GeomEdge::GeomEdge() {
}

GeomEdge::GeomEdge(PhysicalObject *physObj) : Geom(physObj) {
}

void GeomEdge::init(const XmlNode &node) {
	_region._left = node.attrFloat("left", 0.0f);
	_region._right = node.attrFloat("right", 0.0f);
	_region._top = node.attrFloat("top", 0.0f);
	_region._bottom = node.attrFloat("bottom", 0.0f);
	Geom::init(node);
}

void GeomEdge::init(GeomParams &params) {
	Geom::init(params);
	_region._left = _params._left;
	_region._right = _params._right;
	_region._top = _params._top;
	_region._bottom = _params._bottom;
}

b2Fixture *GeomEdge::createGeom() {
	b2EdgeShape shape;
	shape.Set(b2Vec2(_region._left / kScale, _region._top / kScale), b2Vec2(_region._right / kScale, _region._bottom / kScale));
	// no restitution, as the original
	b2FixtureDef def;
	setFixtureDef(def, *this, &shape);
	def.restitution = 0.0f;
	return createFixture(*this, def);
}

void GeomEdge::scale(const Vector4 &rect) {
	_region = rectRegion(rect);
	b2Shape *shape = _fixture->GetShape();
	if (shape && shape->GetType() == b2Shape::e_edge) {
		static_cast<b2EdgeShape *>(shape)->Set(b2Vec2(_region._left / kScale, _region._top / kScale),
			b2Vec2(_region._right / kScale, _region._bottom / kScale));
	}
}

void GeomEdge::setPoints(const Vector2 &first, const Vector2 &second) {
	_region._left = first.x;
	_region._bottom = second.y;
	_region._top = first.y;
	_region._right = second.x;
}

// IGeomPolygon

GeomPolygon::GeomPolygon() {
}

GeomPolygon::GeomPolygon(PhysicalObject *physObj) : Geom(physObj) {
}

void GeomPolygon::init(const XmlNode &node) {
	_region._left = node.attrFloat("left", 0.0f);
	_region._right = node.attrFloat("right", 0.0f);
	_region._top = node.attrFloat("top", 0.0f);
	_region._bottom = node.attrFloat("bottom", 0.0f);
	Geom::init(node);
}

void GeomPolygon::init(GeomParams &params) {
	_vertices = params._points;
	const Vector4 rect = getRect(params);
	params._left = rect.x;
	params._top = rect.y;
	params._right = rect.z;
	params._bottom = rect.w;
	Geom::init(params);
	_region._left = _params._left;
	_region._right = _params._right;
	_region._top = _params._top;
	_region._bottom = _params._bottom;
}

Vector4 GeomPolygon::getRect(const GeomParams &params) {
	Vector4 rect = Vector4();
	if (params._points.empty())
		return rect;

	rect.x = params._points[0].x;
	rect.z = params._points[0].x;
	rect.y = params._points[0].y;
	rect.w = params._points[0].y;
	for (uint i = 1; i < params._points.size(); i++) {
		const float x = params._points[i].x;
		const float y = params._points[i].y;
		rect.x = MIN(x, rect.x);
		rect.y = MIN(y, rect.y);
		rect.z = MAX(x, rect.z);
		rect.w = MAX(y, rect.w);
	}
	return rect;
}

Common::Array<Vector2> GeomPolygon::getVertices() {
	return _vertices;
}

b2Fixture *GeomPolygon::createGeom() {
	b2Vec2 points[b2_maxPolygonVertices];
	const int count = MIN<int>(_vertices.size(), b2_maxPolygonVertices);
	for (int i = 0; i < count; i++)
		points[i].Set(_vertices[i].x / kScale, _vertices[i].y / kScale);
	b2PolygonShape shape;
	shape.Set(points, count);
	b2FixtureDef def;
	setFixtureDef(def, *this, &shape);
	return createFixture(*this, def);
}

// the original makes a box of the polygon
void GeomPolygon::scale(const Vector4 &rect) {
	_region = rectRegion(rect);
	b2PolygonShape *shape = polygonShape(*this);
	if (shape)
		setBoxShape(*shape, _region);
}

// IGeomTriangle

GeomTriangle::GeomTriangle() {
}

GeomTriangle::GeomTriangle(PhysicalObject *physObj) : Geom(physObj) {
}

void GeomTriangle::init(const XmlNode &node) {
	_region._left = node.attrFloat("left", 0.0f);
	_region._right = node.attrFloat("right", 0.0f);
	_region._top = node.attrFloat("top", 0.0f);
	_region._bottom = node.attrFloat("bottom", 0.0f);
	Geom::init(node);
}

void GeomTriangle::init(GeomParams &params) {
	Geom::init(params);
	_region._left = _params._left;
	_region._right = _params._right;
	_region._top = _params._top;
	_region._bottom = _params._bottom;
}

b2Fixture *GeomTriangle::createGeom() {
	const Vector2 size = _region.getSize();
	b2Vec2 points[3];
	points[0].Set((-size.x * 0.5f) / kScale, (-size.y * 0.5f) / kScale);
	points[1].Set((size.x * 0.5f) / kScale, (size.y * 0.5f) / kScale);
	points[2].Set((-size.x * 0.5f) / kScale, (size.y * 0.5f) / kScale);
	b2PolygonShape shape;
	shape.Set(points, _vertexCount);
	b2FixtureDef def;
	setFixtureDef(def, *this, &shape);
	return createFixture(*this, def);
}

// the original makes a box of the triangle
void GeomTriangle::scale(const Vector4 &rect) {
	_region = rectRegion(rect);
	b2PolygonShape *shape = polygonShape(*this);
	if (shape)
		setBoxShape(*shape, _region);
}

Common::Array<Vector2> GeomTriangle::getVertices() {
	return polygonVertices(*this);
}

void GeomTriangle::update(uint32 elapsed) {
	if (!_visObj)
		return;
	const Vector2 pos = _physObj->getPos();
	_visObj->setPos(pos.x, pos.y);
	_visObj->setRotate();
}

// QueryCallback, QueryGeomsInRegion

QueryCallback::QueryCallback() {
}

bool QueryCallback::ReportFixture(b2Fixture *fixture) {
	b2Body *body = fixture->GetBody();
	if (body->GetType() == b2_dynamicBody && fixture->GetShape()->TestPoint(body->GetTransform(), _point)) {
		_fixture = fixture;
		return false;
	}
	return true;
}

bool QueryGeomsInRegion::ReportFixture(b2Fixture *fixture) {
	if (fixture->GetBody()->GetType() == b2_dynamicBody) {
		Geom *geom = static_cast<Geom *>(fixture->GetUserData());
		if (geom)
			_geoms.push_back(geom);
	}
	return true;
}

} // End of namespace NGI
