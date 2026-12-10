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

Selection::Selection() {
	stub("Selection::Selection");
}

// CSelection::CSelection (124508): the color is zero, the intensity 1
Selection::Selection(Scene *scene) : GameObject(scene) {
	_classIds.push_back(10);
	_params._color.r = 0.0f;
	_params._color.g = 0.0f;
	_params._color.b = 0.0f;
	_params._color.a = 0.0f;
}

Selection::Selection(Scene *arg2, int arg3, uint32 *arg4) {
	stub("Selection::Selection");
}

// CSelection::GetFullSize (1243CE)
Vector2 Selection::getFullSize() const {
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

int Selection::removeThis(int arg2, int arg3) {
	stub("Selection::removeThis");
	return 0;
}

// CSelection::Load (124418): only the size of the texture that RecreateTexture made
uint Selection::loadTexture() {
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
uint Selection::unloadTexture() {
	if (!_texture) {
		warning("STUB/untested: CSelection::Unload without the texture of RecreateTexture");
		return 0;
	}
	return _texture->unloadTexture();
}

void Selection::blurTexture() {
	stub("Selection::blurTexture");
}

void Selection::recreateTexture() {
	stub("Selection::recreateTexture");
}

// CSelection::Init (124904)
void Selection::init(const XmlNode &node) {
	initVisible(node);
	_params._parent = static_cast<int16>(g_ngi->_gameProject->_objectIds.find(node.attrStr("parent", "")));
	_params._color = node.attrColor("color", 0.0f, 0.0f, 0.0f, 0.0f);
	_params._radius = node.attrInt("radius", 5);
	_params._sigma = node.attrFloat("sigma", 50.0f);
	_params._intensity = node.attrFloat("intensity", 1.0f);
}

void Selection::getXmlData(Common::String &text) {
	stub("Selection::getXmlData");
}

void Selection::setXmlData(const XmlNode &node) {
	setXmlDataVisible(node);
}

// CSelection::Update (1249E0): follows the object it glows around
void Selection::update(uint32 elapsed) {
	updateMoveTo(elapsed);
	if (!_source)
		return;
	const Vector2 center = _source->getCenterF();
	// the original SetCenter takes the size of the selection texture, which is not made yet
	warning("STUB/untested: CSelection::Update centers without the selection texture");
	setCenterF(center.x, center.y);
	_z = _source->_z + 1.0f;
	_rotation = _source->_rotation;
	_scaleX = _source->_scaleX;
	_scaleY = _source->_scaleY;
	_windowLeft = _source->_windowLeft;
	_windowTop = _source->_windowTop;
	_windowRight = _source->_windowRight;
	_windowBottom = _source->_windowBottom;
}

// CHitregionObject::CHitregionObject (104C44)
HitregionObject::HitregionObject(GameObject *owner) : _owner(owner) {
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
		Vector2 topLeft;
		if (g_ngi->_gameVersion >= 201509) {
			topLeft.x = _owner->_x;
			topLeft.y = _owner->_y;
		} else {
			const Common::Point point = _owner->getPosition();
			topLeft.x = point.x;
			topLeft.y = point.y;
		}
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

void HitregionObject::renderDbg(float arg2, float arg3) {
	stub("HitregionObject::renderDbg");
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

VisComposition::VisComposition() {
	stub("VisComposition::VisComposition");
}

void VisComposition::render(float arg2, uint32 arg3) {
	stub("VisComposition::render");
}

int VisComposition::renderAtPos(float arg2, float arg3, float arg4) {
	stub("VisComposition::renderAtPos");
	return 0;
}

int VisComposition::hit(int arg2, int arg3, int arg4) {
	stub("VisComposition::hit");
	return 0;
}

void VisComposition::remove() {
	stub("VisComposition::remove");
}

VisComposition *VisComposition::getSizeCompos(int arg2) {
	stub("VisComposition::getSizeCompos");
	return nullptr;
}

VisComposition *VisComposition::getPosCompos(int arg2) {
	stub("VisComposition::getPosCompos");
	return nullptr;
}

void VisComposition::sortRenderables() {
	stub("VisComposition::sortRenderables");
}

int VisComposition::checkId(int arg2) {
	stub("VisComposition::checkId");
	return 0;
}

void VisComposition::add(int arg2, int arg3, int arg4) {
	stub("VisComposition::add");
}

void VisComposition::add(GameObject *arg2) {
	stub("VisComposition::add");
}

MoveAniObject::MoveAniObject() {
	stub("MoveAniObject::MoveAniObject");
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
	_stepTimer = src->_stepTimer;
	_anchor = src->_anchor;
	if (id)
		_id = id;
}

// CMoveAniObject::CMoveAniObject (112148)
MoveAniObject::MoveAniObject(Scene *scene) : AniObject(scene) {
	warning("STUB/untested: CMoveAniObject::CMoveAniObject");
	initFields();
}

// CMoveAniObject::CMoveAniObject (1122D8)
MoveAniObject::MoveAniObject(AniObject *src, uint32 id) : AniObject(src) {
	warning("STUB/untested: CMoveAniObject::CMoveAniObject(CAniObject *)");
	initFields();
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

MoveLineAniObject::MoveLineAniObject() {
	stub("MoveLineAniObject::MoveLineAniObject");
}

// CMoveLineAniObject::CMoveLineAniObject (1121F8)
MoveLineAniObject::MoveLineAniObject(Scene *scene) : MoveAniObject(scene) {
	stub("MoveLineAniObject::MoveLineAniObject");
}

void MoveLineAniObject::changeTraekt() {
	stub("MoveLineAniObject::changeTraekt");
}

int MoveLineAniObject::changeLine(int arg2, int arg3, int arg4, int arg5, char arg6) {
	stub("MoveLineAniObject::changeLine");
	return 0;
}

void MoveLineAniObject::move(uint32 elapsed) {
	stub("MoveLineAniObject::move");
}

// CMoveLineAniObject::Init (1123FC)
void MoveLineAniObject::init(const XmlNode &node) {
	stub("MoveLineAniObject::init");
	MoveAniObject::init(node);
}

MoveCircleAniObject::MoveCircleAniObject() {
	stub("MoveCircleAniObject::MoveCircleAniObject");
}

MoveCircleAniObject::MoveCircleAniObject(Scene *arg2) {
	stub("MoveCircleAniObject::MoveCircleAniObject");
}

MoveCircleAniObject::MoveCircleAniObject(AniObject *arg2, uint32 arg3) {
	stub("MoveCircleAniObject::MoveCircleAniObject");
}

void MoveCircleAniObject::move(uint32 elapsed) {
	stub("MoveCircleAniObject::move");
}

int MoveCircleAniObject::getRadius() {
	stub("MoveCircleAniObject::getRadius");
	return 0;
}

float MoveCircleAniObject::setCenterCircle(int arg2, int arg3) {
	stub("MoveCircleAniObject::setCenterCircle");
	return 0.0f;
}

void MoveCircleAniObject::getCenterCircle(int arg2) {
	stub("MoveCircleAniObject::getCenterCircle");
}

void MoveCircleAniObject::setAngle(float arg2) {
	stub("MoveCircleAniObject::setAngle");
}

int MoveCircleAniObject::getAngle() {
	stub("MoveCircleAniObject::getAngle");
	return 0;
}

void MoveCircleAniObject::setStop(char arg2) {
	stub("MoveCircleAniObject::setStop");
}

int MoveCircleAniObject::isStopped() {
	stub("MoveCircleAniObject::isStopped");
	return 0;
}

// CMoveCircleAniObject::Init (112404): no builder makes the class
void MoveCircleAniObject::init(const XmlNode &node) {
	stub("MoveCircleAniObject::init");
	MoveAniObject::init(node);
}

BezierSpline::BezierSpline() {
	stub("BezierSpline::BezierSpline");
}

BezierSpline *BezierSpline::calculateBezierPoint(float *arg2, float arg3) {
	stub("BezierSpline::calculateBezierPoint");
	return nullptr;
}

void BezierSpline::getDrawPoints() {
	stub("BezierSpline::getDrawPoints");
}

void BezierSpline::getPointFirst(int *arg2) {
	stub("BezierSpline::getPointFirst");
}

void BezierSpline::getControlPoint1(int arg2) {
	stub("BezierSpline::getControlPoint1");
}

void BezierSpline::getControlPoint2(int arg2) {
	stub("BezierSpline::getControlPoint2");
}

void BezierSpline::getPointLast(int arg2) {
	stub("BezierSpline::getPointLast");
}

void BezierSpline::calcDrawPoints() {
	stub("BezierSpline::calcDrawPoints");
}

void BezierSpline::renderDbg() {
	stub("BezierSpline::renderDbg");
}

// CMotion8Controller::CMotion8Controller (11121C)
Motion8Controller::Motion8Controller(Scene *scene, const XmlNode &node) : _scene(scene) {
	stub("Motion8Controller::Motion8Controller");
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() == "GRID")
			_grid.reset(new Motion8Grid(_scene, node[i]));
	}
}

MessageQueue *Motion8Controller::update(uint32 arg2) {
	stub("Motion8Controller::update");
	return nullptr;
}

Motion8Grid *Motion8Controller::clearQueue() {
	stub("Motion8Controller::clearQueue");
	return nullptr;
}

Motion8Grid *Motion8Controller::getCursorType(float arg2, float arg3) {
	stub("Motion8Controller::getCursorType");
	return nullptr;
}

void Motion8Controller::renderDbg(uint32 arg2, uint32 arg3) {
	stub("Motion8Controller::renderDbg");
}

int Motion8Controller::calcPath(float arg2, float arg3, int arg4, float arg5) {
	stub("Motion8Controller::calcPath");
	return 0;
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

MessageQueue *Motion8Grid::update(uint32 arg2) {
	stub("Motion8Grid::update");
	return nullptr;
}

int Motion8Grid::getCell(uint32 arg2, uint32 arg3) {
	stub("Motion8Grid::getCell");
	return 0;
}

void Motion8Grid::getCellCenter(int arg2, uint32 arg3, int arg4) {
	stub("Motion8Grid::getCellCenter");
}

int Motion8Grid::getCell8State(uint32 arg2, uint32 arg3) {
	stub("Motion8Grid::getCell8State");
	return 0;
}

void Motion8Grid::checkCell(int arg2, int arg3, int arg4, int arg5, int arg6, int arg7) {
	stub("Motion8Grid::checkCell");
}

int Motion8Grid::clearQueue() {
	stub("Motion8Grid::clearQueue");
	return 0;
}

int Motion8Grid::getCursorType(float arg2, float arg3) {
	stub("Motion8Grid::getCursorType");
	return 0;
}

void Motion8Grid::renderDbg() {
	stub("Motion8Grid::renderDbg");
}

MessageQueue *Motion8Grid::createQueue() {
	stub("Motion8Grid::createQueue");
	return nullptr;
}

int Motion8Grid::calcPath(float arg2, float arg3, int arg4, float arg5) {
	stub("Motion8Grid::calcPath");
	return 0;
}

} // End of namespace NGI
