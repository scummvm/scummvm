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
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/messages.h"
#include "ngi/render.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"

namespace NGI {

static void stub(const char *name) {
	static Common::HashMap<Common::String, bool> reported;
	if (reported.contains(name))
		return;
	reported[name] = true;
	warning("STUB/untested: %s", name);
}

// CSelection::CSelection (124508): the color is zero, the intensity 1
Selection::Selection(Scene *scene) : VisibleObject(scene) {
	_classIds.push_back(10);
	_params._color.r = 0.0f;
	_params._color.g = 0.0f;
	_params._color.b = 0.0f;
	_params._color.a = 0.0f;
}

// CSelection::CSelection (124580): the flags 3 (visible), the id and the parameters
Selection::Selection(Scene *scene, int id, const SelectionParams &params) : VisibleObject(scene) {
	_classIds.push_back(10);
	_objectFlags = 3;
	_flags |= 4;
	_id = id;
	_params = params;
}

// CSelection::~CSelection (1244C8)
Selection::~Selection() {
	unload();
	if (_texture && !_texture->isCached())
		delete _texture;
}

// CSelection::GetFullSize (1243CE)
Vector2 Selection::getFullSizeF() const {
	Vector2 size;
	size.x = 0.0f;
	size.y = 0.0f;
	if (_texture) {
		const Dims dims = _texture->getDimensions();
		size.x = static_cast<float>(dims.x) * _scaleX;
		size.y = static_cast<float>(dims.y) * _scaleY;
	}
	return size;
}

// CSelection::RemoveThis (124402)
void Selection::removeThis() {
	if (_scene)
		_scene->removeSelection(this);
	delete this;
}

// CSelection::Load (124418): only the size of the texture that RecreateTexture made
uint Selection::load() {
	return _texture ? _texture->getSizeInMemory() : 0;
}

// CSelection::SetParam (12444E)
void Selection::setParam(const SelectionParams &params) {
	_params = params;
}

// CSelection::SetRadius (124476)
void Selection::setRadius(int radius) {
	_params._radius = radius;
}

// CSelection::SetSigma (12447C)
void Selection::setSigma(float sigma) {
	_params._sigma = sigma;
}

// CSelection::SetColor (124482): empty
void Selection::setColor() {
}

// CSelection::Unload (1244B8)
uint Selection::unload() {
	return _texture ? _texture->unloadTexture() : 0;
}

// CSelection::BlurTexture (124810): the Gauss kernel and the blur are on the GPU there
void Selection::blurTexture() {
	warning("STUB/untested: CSelection::BlurTexture: PP_BlurTexture (radius %d, sigma %g)", _params._radius, _params._sigma);
}

// CSelection::RecreateTexture (12486E): the source on a bigger texture, then the blur
void Selection::recreateTexture() {
	unload();
	if (_texture && !_texture->isCached())
		delete _texture;
	_texture = nullptr;
	_source = _scene ? _scene->findVisibleObject(_params._parent, 0) : nullptr;
	if (_source) {
		Texture *source = _source->getTexture();
		bool loadedHere = false;
		if (!source) {
			_source->load();
			source = _source->getTexture();
			loadedHere = source != nullptr;
		}
		if (source) {
			const Dims size = source->getDimensions();
			_texture = new Texture();
			_texture->setDimensions(Dims(2 * _params._radius + size.x, 2 * _params._radius + size.y));
			warning("STUB/untested: CSelection::RecreateTexture: PP_RecreateTexture does not copy the source pixels");
		}
		if (loadedHere || !source)
			_source->unload();
	}
	blurTexture();
}

// CSelection::Init (124904)
void Selection::init(const XmlNode &node) {
	VisibleObject::init(node);
	_params._parent = static_cast<int16>(g_ngi->_gameProject->_objectIds.find(node.attrStr("parent", "")));
	_params._color = node.attrColor("color", 0.0f, 0.0f, 0.0f, 0.0f);
	_params._radius = node.attrInt("radius", 5);
	_params._sigma = node.attrFloat("sigma", 50.0f);
	_params._intensity = node.attrFloat("intensity", 1.0f);
}

// CSelection::Update (1249E0): follows the object it glows around
bool Selection::update(int counterdiff) {
	updateMoveTo(counterdiff);
	if (!_source)
		return false;
	const Vector2 center = _source->getCenterF();
	setCenterF(center.x, center.y);
	_z = _source->_z + 1.0f;
	_rotation = _source->_rotation;
	_scaleX = _source->_scaleX;
	_scaleY = _source->_scaleY;
	_windowLeft = _source->_windowLeft;
	_windowTop = _source->_windowTop;
	_windowRight = _source->_windowRight;
	_windowBottom = _source->_windowBottom;
	return false;
}

// CHitregionObject::CHitregionObject (104C44)
HitregionObject::HitregionObject(VisibleObject *owner) : _owner(owner) {
}

// CHitregionObject::CHitregionObject (104C78)
HitregionObject::HitregionObject(HitregionObject *src) : GObject(src) {
	if (src) {
		_owner = src->_owner;
		_left = src->_left;
		_top = src->_top;
		_right = src->_right;
		_bottom = src->_bottom;
		_rect = src->_rect;
	}
}

// CHitregionObject::SetXmlData (104B14)
void HitregionObject::setXmlData(const XmlNode &node) {
	_right = node.attrFloat("right", _right);
	_left = node.attrFloat("left", _left);
	_top = node.attrFloat("top", _top);
	_bottom = node.attrFloat("bottom", _bottom);
	_rect = node.attrInt("type", 0) == 1;
}

// CHitregionObject::GetXmlData (104B88)
void HitregionObject::getXmlData(Common::String &text) {
	xmlSerializeFloat(text, "right", _right);
	xmlSerializeFloat(text, "left", _left);
	xmlSerializeFloat(text, "top", _top);
	xmlSerializeFloat(text, "bottom", _bottom);
	xmlSerializeInt(text, "type", _rect ? 1 : 0);
}

Vector2 HitregionObject::calcPos() const {
	Vector2 pos;
	pos.x = 0;
	pos.y = 0;
	if (_owner && _rect) {
		const Vector2 topLeft = _owner->getPositionF();
		pos.x = topLeft.x + _left * _owner->_scaleX;
		pos.y = topLeft.y + _top * _owner->_scaleY;
	}
	return pos;
}

Vector2 HitregionObject::calcSize() const {
	Vector2 size;
	size.x = 0;
	size.y = 0;
	if (_owner && _rect) {
		const Vector2 ownerSize = _owner->getSizeF();
		size.x = ownerSize.x + (_right - _left) * _owner->_scaleX;
		size.y = ownerSize.y + (_bottom - _top) * _owner->_scaleY;
	}
	return size;
}

bool HitregionObject::hit(float x, float y) const {
	const Vector2 pos = calcPos();
	const Vector2 size = calcSize();
	const float dx = x - pos.x;
	const float dy = y - pos.y;
	return dx >= 0 && dy >= 0 && dx < size.x && dy < size.y;
}

Vector2 HitregionObject::getCenter() const {
	const Vector2 pos = calcPos();
	const Vector2 size = calcSize();
	Vector2 center;
	center.x = pos.x + size.x * 0.5f;
	center.y = pos.y + size.y * 0.5f;
	return center;
}

// CHitregionObject::RenderDbg (104E1C): the region in green, its object in red
void HitregionObject::renderDbg(float scrollX, float scrollY) {
	const Vector2 pos = calcPos();
	const Vector2 size = calcSize();
	const Vector2 ownerSize = _owner->getSizeF();
	g_ngi->_render.drawEmptyQuad(0.0f, 1.0f, 0.0f, 1.0f, pos.x - scrollX, pos.y - scrollY, size.x, size.y, 0.0f, 1.0f);
	g_ngi->_render.drawEmptyQuad(1.0f, 0.0f, 0.0f, 1.0f, _owner->_x - scrollX, _owner->_y - scrollY, ownerSize.x, ownerSize.y, 0.0f, 1.0f);
}

// CHitregionObject::Init (104EDC)
void HitregionObject::init(const XmlNode &node) {
	GObject::init(node);
	_right = node.attrFloat("right", 0.0f);
	_left = node.attrFloat("left", 0.0f);
	_top = node.attrFloat("top", 0.0f);
	_bottom = node.attrFloat("bottom", 0.0f);
	_rect = Common::String(node.attrStr("type", "")) == "rect";
}

// nothing in the original makes a CVisComposition (no constructor, no caller)
VisComposition::VisComposition() {
	stub("CVisComposition (never made by the original, the methods are not played)");
}

// CVisComposition::~CVisComposition (126490): the two vectors go, then CVisibleObject
VisComposition::~VisComposition() {
}

// a member scaled and placed for the frame of the composition (Hit, GetSizeCompos, GetPosCompos)
struct CompositionMember {
	VisibleObject *_object;
	float _scaleX;
	float _scaleY;
	float _x;
	float _y;
	float _z;

	CompositionMember(const VisComposition &composition, uint index) : _object(composition._objects[index]) {
		_scaleX = _object->_scaleX;
		_scaleY = _object->_scaleY;
		_x = _object->_x;
		_y = _object->_y;
		_z = _object->_z;
		_object->_scaleX = _scaleX * composition._scaleX;
		_object->_scaleY = _scaleY * composition._scaleY;
		// CVisibleObject::SetPos (EEACC) with z -1001
		const Vector2 position = composition.getPositionF();
		_object->_x = position.x + composition._offsets[index].x * composition._scaleX;
		_object->_y = position.y + composition._offsets[index].y * composition._scaleY;
		_object->_z = -1001.0f;
	}

	// the virtual SetPos (slot 20) with the old x, y, z
	void restorePos() {
		_object->setTopLeftF(_x, _y);
		_object->_z = _z;
	}
};

// CVisComposition::Render (1263C0): at the position minus the scroll
void VisComposition::render(Common::Point scroll) {
	const Vector2 position = getPositionF();
	renderAtPos(position.x - scroll.x, position.y - scroll.y, _z);
}

// CVisComposition::RenderAtPos (1263F8), vtable slot 35: the members at their offsets
void VisComposition::renderAtPos(float x, float y, float z) {
	for (uint i = 0; i < _objects.size(); i++) {
		VisibleObject *object = _objects[i];
		const float scaleX = object->_scaleX;
		const float scaleY = object->_scaleY;
		object->_scaleX = scaleX * _scaleX;
		object->_scaleY = scaleY * _scaleY;
		// the float position as CRender::DrawTexQuad takes it; z only orders the GPU draw
		object->renderAtPos(static_cast<int>(ceilf(x + _offsets[i].x * _scaleX - 0.5f)), static_cast<int>(ceilf(y + _offsets[i].y * _scaleY - 0.5f)), false);
		object->_scaleX = scaleX;
		object->_scaleY = scaleY;
	}
}

// CVisComposition::Hit (1264E0), vtable slot 26: the first member that is hit
bool VisComposition::visibleHit(float x, float y) {
	for (uint i = 0; i < _objects.size(); i++) {
		CompositionMember member(*this, i);
		const bool hit = member._object->visibleHit(x, y);
		member._object->_scaleX = member._scaleX;
		member._object->_scaleY = member._scaleY;
		member.restorePos();
		if (hit)
			return true;
	}
	return false;
}

// CVisComposition::Remove (1265D8): the member and its offset go, the order of the others stays
void VisComposition::remove(VisibleObject *object) {
	for (uint i = 0; i < _objects.size(); i++) {
		if (_objects[i] == object) {
			_objects.remove_at(i);
			_offsets.remove_at(i);
			break;
		}
	}
}

// CVisComposition::GetSizeCompos (12664C): the size of the box of the members
Vector2 VisComposition::getSizeCompos() {
	float minX = 0.0f;
	float minY = 0.0f;
	float maxX = 0.0f;
	float maxY = 0.0f;
	for (uint i = 0; i < _objects.size(); i++) {
		CompositionMember member(*this, i);
		VisibleObject *object = member._object;
		const Vector2 position = object->getPositionF();
		if (i == 0 || minX > position.x)
			minX = position.x;
		if (i == 0 || minY > position.y)
			minY = position.y;
		const Vector2 size = object->getSizeF();
		if (i == 0 || maxX < position.x + size.x)
			maxX = position.x + size.x;
		if (i == 0 || maxY < position.y + size.y)
			maxY = position.y + size.y;
		object->_scaleX = member._scaleX;
		object->_scaleY = member._scaleY;
		member.restorePos();
	}
	return Vector2{ maxX - minX, maxY - minY };
}

// CVisComposition::GetPosCompos (12681C): the top left of the box of the members
Vector2 VisComposition::getPosCompos() {
	float minX = 0.0f;
	float minY = 0.0f;
	for (uint i = 0; i < _objects.size(); i++) {
		CompositionMember member(*this, i);
		VisibleObject *object = member._object;
		const Vector2 position = object->getPositionF();
		if (i == 0 || minX > position.x)
			minX = position.x;
		if (i == 0 || minY > position.y)
			minY = position.y;
		object->_scaleX = member._scaleX;
		object->_scaleY = member._scaleY;
		member.restorePos();
	}
	return Vector2{ minX, minY };
}

// CVisComposition::SortRenderables (12693C): bubble sort, the highest z first
void VisComposition::sortRenderables() {
	bool swapped;
	do {
		swapped = false;
		for (uint i = 1; i < _objects.size(); i++) {
			if (_objects[i - 1]->_z < _objects[i]->_z) {
				SWAP(_objects[i - 1], _objects[i]);
				SWAP(_offsets[i - 1], _offsets[i]);
				swapped = true;
			}
		}
	} while (swapped);
}

// CVisComposition::CheckId (1269B8)
bool VisComposition::checkId(int id) const {
	for (const VisibleObject *object : _objects) {
		if (static_cast<uint16>(object->_id) == id)
			return true;
	}
	return false;
}

// CVisComposition::Add (126A60)
void VisComposition::add(VisibleObject *object, float offsetX, float offsetY) {
	_objects.push_back(object);
	_offsets.push_back(Vector2{ offsetX, offsetY });
	sortRenderables();
}

// CVisComposition::Add (126AC4): the offset is the position of the object minus the own one
void VisComposition::add(VisibleObject *object) {
	const Vector2 position = object->getPositionF();
	const Vector2 own = getPositionF();
	add(object, position.x - own.x, position.y - own.y);
}

// CMoveAniObject::CMoveAniObject (1116B8)
MoveAniObject::MoveAniObject(MoveAniObject *src, uint32 id) : AniObject(src) {
	warning("STUB/untested: CMoveAniObject::CMoveAniObject(CMoveAniObject *)");
	_minY = src->_minY;
	_maxX = src->_maxX;
	_maxY = src->_maxY;
	_minX = src->_minX;
	_velocityX = src->_velocityX;
	_velocityY = src->_velocityY;
	_restX = src->_restX;
	_restY = src->_restY;
	_stepTime = src->_stepTime;
	_speed = src->_speed;
	_stepTimer = src->_stepTimer;
	_anchor = src->_anchor;
	if (id)
		_id = id;
	_title = "CMoveAniObject";
}

// CMoveAniObject::CMoveAniObject (112148)
MoveAniObject::MoveAniObject(Scene *scene) : AniObject(scene) {
	warning("STUB/untested: CMoveAniObject::CMoveAniObject");
	initFields();
	_title = "CMoveAniObject";
}

// CMoveAniObject::CMoveAniObject (1122D8)
MoveAniObject::MoveAniObject(AniObject *src, uint32 id) : AniObject(src) {
	warning("STUB/untested: CMoveAniObject::CMoveAniObject(CAniObject *)");
	initFields();
	_title = "CMoveAniObject";
	if (id)
		_id = id;
}

// the bounds are the screen (CRender +36, +40); the other fields have their initial values
void MoveAniObject::initFields() {
	_maxX = g_ngi->gameWidth();
	_maxY = g_ngi->_backgroundSurface.h;
}

// CMoveAniObject::Centr (1117B0); the table of the original is 2D4570
Vector2 MoveAniObject::centr() const {
	double anchorX = 0.0;
	double anchorY = 0.0;
	const uint index = static_cast<uint>(_anchor - 1);
	if (index <= 8) {
		anchorX = (static_cast<int>(index % 3) - 1) * 0.5;
		anchorY = (static_cast<int>(index / 3) - 1) * 0.5;
	}
	const Vector2 size = getSizeF();
	Vector2 result;
	result.x = static_cast<float>((anchorX + 0.5) * size.x);
	result.y = static_cast<float>((anchorY + 0.5) * size.y);
	return result;
}

// the rounding of CMoveAniObject::SetXY
static int roundHalfAway(double value) {
	return static_cast<int>(value + (value < 0.0 ? -0.5 : 0.5));
}

// CMoveAniObject::SetXY (111848): the fraction of the position is kept for the next call
void MoveAniObject::setXY(double x, double y, bool clamp) {
	warning("STUB/untested: CMoveAniObject::SetXY");
	const Vector2 center = centr();
	const double left = x - center.x;
	const double top = y - center.y;
	const double fractionX = left - static_cast<int>(left) + _restX;
	const double fractionY = top - static_cast<int>(top) + _restY;
	int newX = static_cast<int>(left) + roundHalfAway(fractionX);
	int newY = static_cast<int>(top) + roundHalfAway(fractionY);
	_restX = fractionX - roundHalfAway(fractionX);
	_restY = fractionY - roundHalfAway(fractionY);

	if (clamp) {
		if (newX < _minX)
			newX = _minX;
		const int width = roundHalfAway(getSizeF().x);
		if (newX + width > _maxX)
			newX = _maxX - width;
		if (newY < _minY)
			newY = _minY;
		const int height = roundHalfAway(getSizeF().y);
		if (newY + height > _maxY)
			newY = _maxY - height;
	}
	setPositionF(static_cast<float>(newX), static_cast<float>(newY));
}

// CMoveAniObject::GetXY (111C58)
Vector2 MoveAniObject::getXY() const {
	const Vector2 center = centr();
	Vector2 result;
	result.x = topLeftXF() + center.x;
	result.y = topLeftYF() + center.y;
	return result;
}

// CMoveAniObject::Move (111C80)
void MoveAniObject::move(uint32 elapsed) {
	const Vector2 position = getXY();
	const double newX = position.x + static_cast<double>(elapsed) * _velocityX / 1000.0;
	setXY(newX, getXY().y + static_cast<double>(elapsed) * _velocityY / 1000.0, true);
}

// CMoveAniObject::Init (1123F4)
void MoveAniObject::init(const XmlNode &node) {
	warning("STUB/untested: CMoveAniObject::Init");
	AniObject::init(node);
}

// CMoveAniObject::Update (112438): one Move per step time
bool MoveAniObject::update(int counterdiff) {
	const bool changed = AniObject::update(counterdiff);
	_stepTimer += counterdiff;
	while (_stepTimer > _stepTime) {
		_stepTimer -= _stepTime;
		move(_stepTime);
	}
	return changed;
}

// CMoveLineAniObject::CMoveLineAniObject (111F80)
MoveLineAniObject::MoveLineAniObject(MoveLineAniObject *src, uint32 id) : MoveAniObject(src, id) {
	warning("STUB/untested: CMoveLineAniObject::CMoveLineAniObject(CMoveLineAniObject *)");
	_start = getXY();
	_end = getXY();
	_directionX = 0.0;
	_directionY = 0.0;
	_title = "CMoveLineAniObject";
}

// CMoveLineAniObject::CMoveLineAniObject (1121F8)
MoveLineAniObject::MoveLineAniObject(Scene *scene) : MoveAniObject(scene) {
	warning("STUB/untested: CMoveLineAniObject::CMoveLineAniObject");
	_start = getXY();
	_end = getXY();
	_speed = 100.0;
	_directionX = 0.0;
	_directionY = 0.0;
	_title = "CMoveLineAniObject";
}

// CMoveLineAniObject::ChangeTraekt (1115D8): the same line the other way round
void MoveLineAniObject::changeTraekt() {
	changeLine(_end, _start, true);
}

// CMoveLineAniObject::ChangeLine (111B40)
void MoveLineAniObject::changeLine(Vector2 start, Vector2 end, bool atStart) {
	warning("STUB/untested: CMoveLineAniObject::ChangeLine");
	_start = start;
	_end = end;
	if (atStart) {
		setXY(static_cast<double>(_start.x), static_cast<double>(_start.y), true);
	} else {
		const float dy = _end.y - _start.y;
		const float dx = _end.x - _start.x;
		float numerator;
		float denominator;
		if (fabsf(dy) < fabsf(dx)) {
			numerator = topLeftXF() - _start.x;
			denominator = dx;
		} else {
			numerator = topLeftYF() - _start.y;
			denominator = dy;
		}
		const float fraction = numerator / denominator;
		const float stepX = dx * fraction;
		const float stepY = dy * fraction;
		setXY(static_cast<double>(_start.x + stepX), static_cast<double>(_start.y + stepY), true);
	}
	const double angle = static_cast<double>(atan2f(_end.y - _start.y, _end.x - _start.x));
	_directionX = cos(angle);
	_directionY = sin(angle);
}

// CMoveLineAniObject::Move (111D28)
void MoveLineAniObject::move(uint32 elapsed) {
	if (_speed == 0.0)
		return;
	_velocityX = _speed * _directionX;
	_velocityY = _speed * _directionY;
	MoveAniObject::move(elapsed);
	const Vector2 position = getXY();
	const float dx = position.x - _start.x;
	const float dy = position.y - _start.y;
	if (fabsf(dx) + fabsf(dy) > 20.0f) {
		const float dotX = (position.x - _end.x) * dx;
		const float dotY = (position.y - _end.y) * dy;
		if (dotX + dotY > 0.0f)
			changeTraekt();
	}
}

// CMoveLineAniObject::Init (1123FC)
void MoveLineAniObject::init(const XmlNode &node) {
	MoveAniObject::init(node);
}

// CMoveCircleAniObject::CMoveCircleAniObject (1120B4)
MoveCircleAniObject::MoveCircleAniObject(MoveCircleAniObject *src, uint32 id) : MoveAniObject(src, id) {
	warning("STUB/untested: CMoveCircleAniObject::CMoveCircleAniObject(CMoveCircleAniObject *)");
	_radius = src->getRadius();
	_angle = src->getAngle();
	_center = src->getCenterF();
	_title = "CMoveCircleAniObject";
	_stopped = false;
}

// CMoveCircleAniObject::CMoveCircleAniObject (1122A8): radius, angle and stop are set by Init
MoveCircleAniObject::MoveCircleAniObject(Scene *scene) : MoveAniObject(scene) {
	warning("STUB/untested: CMoveCircleAniObject::CMoveCircleAniObject");
	_center.x = 0.0f;
	_center.y = 0.0f;
}

// CMoveCircleAniObject::CMoveCircleAniObject (112398)
MoveCircleAniObject::MoveCircleAniObject(AniObject *src, uint32 id) : MoveAniObject(src, id) {
	warning("STUB/untested: CMoveCircleAniObject::CMoveCircleAniObject(CAniObject *)");
	_center.x = 0.0f;
	_center.y = 0.0f;
	_radius = 1.0f;
	_angle = 0.0f;
	_title = "CMoveCircleAniObject";
	_stopped = false;
}

// CMoveCircleAniObject::Move (111E18)
void MoveCircleAniObject::move(uint32 elapsed) {
	if (_stopped)
		return;
	if (_speed == 0.0) {
		const double x = static_cast<double>(getXY().x) + static_cast<double>(elapsed) * _velocityX / 1000.0;
		const double y = static_cast<double>(getXY().y) + static_cast<double>(elapsed) * _velocityY / 1000.0;
		setXY(x, y, false);
		return;
	}
	if (_radius == 0.0f || elapsed == 0)
		return;
	const float seconds = static_cast<float>(elapsed) / 1000.0f;
	const float step = static_cast<float>(_speed) * seconds;
	_angle = step + _angle;
	const float cosine = cosf(_angle);
	const float sine = sinf(_angle);
	const float x = _radius * cosine + _center.x;
	const float y = _radius * sine + _center.y;
	setXY(static_cast<double>(x), static_cast<double>(y), true);
}

// CMoveCircleAniObject::GetRadius (112020)
float MoveCircleAniObject::getRadius() const {
	return _radius;
}

// CMoveCircleAniObject::SetCenterCircle (112026)
float MoveCircleAniObject::setCenterCircle(Vector2 center) {
	_center = center;
	const double dx = static_cast<double>(topLeftXF() - _center.x);
	const double dy = static_cast<double>(topLeftYF() - _center.y);
	_radius = static_cast<float>(sqrt(dx * dx + dy * dy));
	return _radius;
}

// CMoveCircleAniObject::GetCenterCircle (112096)
Vector2 MoveCircleAniObject::getCenterCircle() const {
	return _center;
}

// CMoveCircleAniObject::SetAngle (1120A8)
void MoveCircleAniObject::setAngle(float angle) {
	_angle = angle;
}

// CMoveCircleAniObject::GetAngle (1120AE)
float MoveCircleAniObject::getAngle() const {
	return _angle;
}

// CMoveCircleAniObject::SetStop (112138)
void MoveCircleAniObject::setStop(bool stop) {
	_stopped = stop;
}

// CMoveCircleAniObject::IsStopped (11213E)
bool MoveCircleAniObject::isStopped() const {
	return _stopped;
}

// CMoveCircleAniObject::Init (112404): no builder makes the class
void MoveCircleAniObject::init(const XmlNode &node) {
	warning("STUB/untested: CMoveCircleAniObject::Init");
	MoveAniObject::init(node);
	_radius = 1.0f;
	_angle = 0.0f;
	_center.x = 0.0f;
	_center.y = 0.0f;
	_title = "CMoveCircleAniObject";
	_stopped = false;
}

// CBezierSpline::CBezierSpline (F4DCE)
BezierSpline::BezierSpline(Vector2 first, Vector2 control1, Vector2 control2, Vector2 last, int count)
	: _first(first), _control1(control1), _control2(control2), _last(last), _count(count) {
}

// CBezierSpline::SetParams (F4E02)
void BezierSpline::setParams(Vector2 first, Vector2 control1, Vector2 control2, Vector2 last, int count) {
	_first = first;
	_control1 = control1;
	_control2 = control2;
	_last = last;
	_count = count;
}

// CBezierSpline::CalculateBezierPoint (F4E30): float steps, one operation per statement
Vector2 BezierSpline::calculateBezierPoint(float t) const {
	const float u = 1.0f - t;
	const float tt = t * t;
	const float uu = u * u;
	const float uuu = uu * u;
	const float ttt = tt * t;
	const float uut = uu * 3.0f * t;
	const float utt = u * 3.0f * tt;

	float y = uuu * _first.y;
	y += uut * _control1.y;
	y += utt * _control2.y;
	y += ttt * _last.y;
	float x = uuu * _first.x;
	x += uut * _control1.x;
	x += utt * _control2.x;
	x += ttt * _last.x;
	Vector2 result;
	result.x = x;
	result.y = y;
	return result;
}

// CBezierSpline::GetPointFirst (F4F20)
Vector2 BezierSpline::getPointFirst() const {
	return _first;
}

// CBezierSpline::GetControlPoint1 (F4F2A)
Vector2 BezierSpline::getControlPoint1() const {
	return _control1;
}

// CBezierSpline::GetControlPoint2 (F4F34)
Vector2 BezierSpline::getControlPoint2() const {
	return _control2;
}

// CBezierSpline::GetPointLast (F4F3E)
Vector2 BezierSpline::getPointLast() const {
	return _last;
}

// CBezierSpline::CalcDrawPoints (F500C)
void BezierSpline::calcDrawPoints() {
	warning("STUB/untested: CBezierSpline::CalcDrawPoints");
	_drawPoints.clear();
	for (int i = 0; i <= _count; i++)
		_drawPoints.push_back(calculateBezierPoint(static_cast<float>(i) / static_cast<float>(_count)));
}

// CBezierSpline::RenderDbg (F5070)
void BezierSpline::renderDbg() {
	warning("STUB/untested: CBezierSpline::RenderDbg");
	calcDrawPoints();
	for (uint i = 1; i < _drawPoints.size(); i++)
		g_ngi->_render.drawLine(0.0f, 0.0f, 0.0f, 1.0f, _drawPoints[i - 1].x, _drawPoints[i - 1].y, _drawPoints[i].x, _drawPoints[i].y, 1.0f);
	g_ngi->_render.drawLine(0.0f, 1.0f, 0.0f, 1.0f, _first.x, _first.y, _control1.x, _control1.y, 1.0f);
	g_ngi->_render.drawLine(0.0f, 1.0f, 0.0f, 1.0f, _last.x, _last.y, _control2.x, _control2.y, 1.0f);
}

// CMotion8Controller::CMotion8Controller (11121C)
Motion8Controller::Motion8Controller(Scene *scene, const XmlNode &node) : _scene(scene) {
	stub("Motion8Controller::Motion8Controller");
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "GRID")
			_grid.reset(new Motion8Grid(_scene, node[i]));
	}
}

// CMotion8Controller::Update (11047C)
void Motion8Controller::update(uint32 elapsed) {
	if (_grid)
		_grid->update(elapsed);
}

// CMotion8Controller::ClearQueue (11048A)
void Motion8Controller::clearQueue() {
	if (_grid)
		_grid->clearQueue();
}

// CMotion8Controller::GetCursorType (110498)
int Motion8Controller::getCursorType(float x, float y) {
	return _grid ? _grid->getCursorType(x, y) : 0;
}

// CMotion8Controller::RenderDbg (1106E4)
void Motion8Controller::renderDbg() {
	if (_grid)
		_grid->renderDbg();
}

// CMotion8Controller::CalcPath (1115AE)
int Motion8Controller::calcPath(float startX, float startY, float endX, float endY) {
	if (!_grid)
		return 2;
	return _grid->calcPath(startX, startY, endX, endY);
}

// CMotion8Grid::CMotion8Grid (110CD8)
Motion8Grid::Motion8Grid(Scene *scene, const XmlNode &node) : _scene(scene) {
	stub("Motion8Grid::Motion8Grid");
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	_sizeX = node.attrFloat("sizeX", 0.0f);
	_sizeY = node.attrFloat("sizeY", 0.0f);
	_startX = node.attrFloat("startX", 0.0f);
	_startY = node.attrFloat("startY", 0.0f);
	_width = node.attrInt("width", 0);
	_hero = node.attrStr("hero", "");

	// FindAni(heroScene, hero, 0) when the grid names a scene
	Scene *heroScene = _scene;
	const Common::String heroSceneName = node.attrStr("heroScene", "");
	if (!heroSceneName.empty())
		heroScene = g_ngi->findScene(ids.find(heroSceneName.c_str()));
	AniObject *hero = heroScene ? heroScene->findAniObjectById(ids.find(_hero.c_str()), 0) : nullptr;

	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];

		if (child.name() == "CELL") {
			Motion8Cell cell;
			cell._pass = child.attrInt("pass", 2);
			_cells.push_back(cell);
		}

		if (child.name() == "MOVEITEM") {
			Move8Item item;
			item._static = child.attrStr("static", "");
			Statics *statics = hero ? hero->getStatic(ids.find(item._static.c_str())) : nullptr;
			if (!statics) {
				// the original uses the null pointer
				warning("STUB/untested: CMotion8Grid::CMotion8Grid: no statics %s for the MOVEITEM", item._static.c_str());
				continue;
			}
			// the size of the texture of the statics
			statics->loadTexture();
			item._halfWidth = statics->getDimensions().x * 0.5f;
			item._height = statics->getDimensions().y;
			statics->unloadTexture();
			const int dir = child.attrInt("dir", 0);
			item._id = child.attrStr("id", "");
			item._stepXName = child.attrStr("stepX", "");
			item._stepYName = child.attrStr("stepY", "");
			item._stepX = child.attrFloat("stepX", 0.0f);
			item._stepY = child.attrFloat("stepY", 0.0f);
			if (!_moveItems.contains(dir))
				_moveItems[dir] = item;
		}
	}

	if (_moveItems.size() != 8)
		debugC(1, kDebugXML, "CMotion8Grid init failed");
}

// CMotion8Grid::~CMotion8Grid (11071E)
Motion8Grid::~Motion8Grid() {
	delete _queue;
}

// CMotion8Grid::Update (1102FE)
void Motion8Grid::update(uint32 elapsed) {
	if (_queue)
		_queue->update(elapsed);
}

// CMotion8Grid::GetCell (11030C)
Motion8Cell *Motion8Grid::getCell(int x, int y) {
	if (x < 0 || y < 0)
		return nullptr;
	if (_width > x && static_cast<int>(_cells.size()) / _width > y)
		return &_cells[y * _width + x];
	return nullptr;
}

// CMotion8Grid::GetCellCenter (110354)
Vector2 Motion8Grid::getCellCenter(int x, int y) const {
	Vector2 center;
	center.x = 0.0f;
	center.y = 0.0f;
	if (x >= 0 && y >= 0 && _width > x && static_cast<int>(_cells.size()) / _width > y) {
		center.x = _startX + (static_cast<float>(x) + 0.5f) * _sizeX;
		center.y = _startY + (static_cast<float>(y) + 0.5f) * _sizeY;
	}
	return center;
}

// CMotion8Grid::GetCell8State (1103C8)
int Motion8Grid::getCell8State(int x, int y) {
	Motion8Cell *cell = getCell(x, y);
	return cell ? cell->_pass : 0;
}

// CMotion8Grid::CheckCell (1103D6)
void Motion8Grid::checkCell(int x, int y, int dx, int dy, int dir, Common::List<Path8Item> &search) {
	Motion8Cell *cell = getCell(x + dx, y + dy);
	if (cell && !cell->_flag && cell->_pass == 2) {
		cell->_flag = true;
		cell->_field0 = x;
		cell->_field1 = y;
		cell->_field2 = dir;
		search.push_back(Path8Item(x + dx, y + dy, dir));
	}
}

// CMotion8Grid::ClearQueue (110426)
void Motion8Grid::clearQueue() {
	if (_queue) {
		delete _queue;
		_queue = nullptr;
	}
}

// CMotion8Grid::GetCursorType (11043C)
int Motion8Grid::getCursorType(float x, float y) {
	return 8 * (getCell8State(static_cast<int>((x - _startX) / _sizeX), static_cast<int>((y - _startY) / _sizeY)) == 2);
}

// CMotion8Grid::RenderDbg (1104A8)
void Motion8Grid::renderDbg() {
	Render &render = g_ngi->_render;
	for (uint i = 0; i < _cells.size(); i++) {
		float red = 0.176471f;
		float green = 0.470588f;
		float blue = 0.254902f;
		float alpha = 0.392157f;
		if (_cells[i]._pass == 1) {
			alpha = 0.0784314f;
		} else if (_cells[i]._pass == 0) {
			red = 0.568627f;
			green = 0.0784314f;
			blue = 0.156863f;
		}
		const float x = static_cast<float>(static_cast<int>(i) % _width) * _sizeX + _startX;
		const float y = static_cast<float>(static_cast<int>(i) / _width) * _sizeY + _startY;
		render.drawQuad(red, green, blue, alpha, x, y, _sizeX, _sizeY, 0.0f, false);
		render.drawEmptyQuad(0.0f, 0.0f, 0.0f, 1.0f, x, y, _sizeX, _sizeY, 0.0f, 1.0f);
	}
	for (uint i = 1; i < _path.size(); i++) {
		render.drawLine(1.0f, 1.0f, 1.0f, 1.0f,
			_startX + (static_cast<float>(_path[i - 1]._x) + 0.5f) * _sizeX, _startY + (static_cast<float>(_path[i - 1]._y) + 0.5f) * _sizeY,
			_startX + (static_cast<float>(_path[i]._x) + 0.5f) * _sizeX, _startY + (static_cast<float>(_path[i]._y) + 0.5f) * _sizeY, 1.0f);
	}
}

// CMotion8Grid::CreateQueue (11097C)
MessageQueue *Motion8Grid::createQueue() {
	MessageQueue *queue = new MessageQueue(_scene, false, 1);
	int dir = -1;
	int i = 0;
	while (i < static_cast<int>(_path.size()) - 1) {
		Vector2 center = getCellCenter(_path[i]._x, _path[i]._y);
		const Move8Item &first = _moveItems.getVal(_path[i]._dir);
		const float x = center.x - first._halfWidth;
		const float y = center.y - first._height;

		Command *show = new Command(kCmdShow, false);
		show->setParamString("ani", _hero);
		show->setParamString("static", _moveItems.getVal(_path[0]._dir)._static);
		show->setParamFloat("x", x);
		show->setParamFloat("y", y);
		show->setParamFloat("z", -1.0f);
		queue->addCommandToEnd(show);

		dir = _path[i]._dir;
		while (i + 1 < static_cast<int>(_path.size()) - 1 && dir == _path[i + 1]._dir)
			i++;
		i++;

		center = getCellCenter(_path[i]._x, _path[i]._y);
		const Move8Item &last = _moveItems.getVal(_path[i - 1]._dir);
		const float endX = center.x - last._halfWidth;
		const float endY = center.y - last._height;

		const Move8Item &run = _moveItems.getVal(dir);
		Command *slide = new Command(kCmdStartSliding, true);
		slide->setParamString("ani", _hero);
		slide->setParamString("mov", run._id);
		slide->setParamBool("cycled", true);
		slide->setParamFloat("stepX", run._stepX);
		slide->setParamFloat("stepY", run._stepY);
		slide->setParamFloat("endX", endX);
		slide->setParamFloat("endY", endY);
		queue->addCommandToEnd(slide);
	}
	queue->run(4);
	return queue;
}

// CMotion8Grid::CalcPath (1112C0): a search by width, the path goes back by the cells
int Motion8Grid::calcPath(int startX, int startY, int endX, int endY) {
	int result = 2;
	if (getCell8State(startX, startY) != 2)
		return result;
	result = 3;
	if (getCell8State(endX, endY) == 0)
		return result;

	for (uint i = 0; i < _cells.size(); i++) {
		_cells[i]._flag = false;
		_cells[i]._field0 = -1;
		_cells[i]._field1 = -1;
		_cells[i]._field2 = -1;
	}
	_path.clear();

	Common::List<Path8Item> search;
	Common::List<Path8Item> back;
	search.push_back(Path8Item(startX, startY, 5));
	getCell(startX, startY)->_flag = true;
	Path8Item current;
	for (;;) {
		if (search.empty())
			return 1;
		current = search.front();
		search.pop_front();
		if (current._x == endX && current._y == endY)
			break;
		checkCell(current._x, current._y, 0, -1, 8, search);
		checkCell(current._x, current._y, 1, 0, 6, search);
		checkCell(current._x, current._y, 0, 1, 2, search);
		checkCell(current._x, current._y, -1, 0, 4, search);
		checkCell(current._x, current._y, -1, -1, 7, search);
		checkCell(current._x, current._y, 1, -1, 9, search);
		checkCell(current._x, current._y, 1, 1, 3, search);
		checkCell(current._x, current._y, -1, 1, 1, search);
	}

	for (;;) {
		back.push_back(current);
		if (current._x == startX && current._y == startY)
			break;
		const Motion8Cell *cell = getCell(current._x, current._y);
		current = Path8Item(cell->_field0, cell->_field1, cell->_field2);
	}
	while (!back.empty()) {
		_path.push_back(back.back());
		back.pop_back();
	}

	delete _queue;
	_queue = createQueue();
	return 0;
}

// CMotion8Grid::CalcPath (11152C)
int Motion8Grid::calcPath(float startX, float startY, float endX, float endY) {
	return calcPath(static_cast<int>((startX - _startX) / _sizeX), static_cast<int>((startY - _startY) / _sizeY),
		static_cast<int>((endX - _startX) / _sizeX), static_cast<int>((endY - _startY) / _sizeY));
}

} // End of namespace NGI
