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

#include "ngi/ngi.h"

#include "ngi/objects.h"
#include "ngi/gfx.h"
#include "ngi/modal.h"
#include "ngi/movetoinfo.h"
#include "ngi/statics.h"
#include "ngi/scene.h"
#include "ngi/sceneobjects.h"
#include "ngi/interaction.h"
#include "ngi/gameloader.h"
#include "ngi/pathmanager.h"
#include "ngi/ngi32.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"

#include "common/file.h"
#include "common/tokenizer.h"
#include "math/utils.h"
#include "common/memstream.h"
#include "graphics/managed_surface.h"

#include "image/png.h"
#include "graphics/transform_struct.h"

namespace NGI {

Background::Background(Scene *scene) : GameObject(scene) {
	_messageQueueId = 0;
}

Background::~Background() {
	Common::for_each(_pictureObjects.begin(), _pictureObjects.end(), Common::DefaultDeleter<PictureObject>());
	Common::for_each(_bigPictureArray.begin(), _bigPictureArray.end(), Common::DefaultDeleter<BigPicture>());
}

bool Background::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Background::load()");
	_bgname = file.readPascalString();

	int count = file.readUint16LE();

	for (int i = 0; i < count; i++) {
		PictureObject *pct = new PictureObject();

		pct->load(file, i == 0);
		addPicture(pct);
	}

	if (g_ngi->_gameProjectVersion < 5)
		return true;

	_bigPictureXDim = file.readUint32LE();
	_bigPictureYDim = file.readUint32LE();

	debugC(6, kDebugLoading, "bigPictureArray[%d][%d]", _bigPictureXDim, _bigPictureYDim);

	for (uint i = 0; i < _bigPictureXDim * _bigPictureYDim; ++i) {
		_bigPictureArray.push_back(new BigPicture());
		_bigPictureArray[i]->load(file);
	}

	return true;
}

void Background::addPicture(PictureObject *pct) {
	if (pct->_copyId)
		pct->assignCopyId(&_pictureObjects);

	bool inserted = false;
	for (uint i = 1; i < _pictureObjects.size(); i++) {
		if (_pictureObjects[i]->_z <= pct->_z) {
			_pictureObjects.insert_at(i, pct);
			inserted = true;
			break;
		}
	}

	if (!inserted) {
		_pictureObjects.push_back(pct);
	}

	renderableAdded(pct);
}

PictureObject::PictureObject() {
	_x = 0;
	_y = 0;
	_ox2 = 0;
	_oy2 = 0;
	_objtype = kObjTypePictureObject;
	_picture = nullptr;
}

// CPictureObject::CPictureObject (119E64)
PictureObject::PictureObject(Scene *scene) : VisibleObject(scene) {
	_classIds.push_back(3);
	_ox2 = 0;
	_oy2 = 0;
	_objtype = kObjTypePictureObject;
	_picture = nullptr;
}

// CPictureObject::Init (11A0E4)
void PictureObject::init(const XmlNode &node) {
	VisibleObject::init(node);
	_picture = createTexture(PathManager::makePicturePath(_scene->_sceneId, _id, _locale));
}

// CGridObject::CGridObject (FF738): a CVisibleObject with the class id 5, not a picture
GridObject::GridObject(Scene *scene) : VisibleObject(scene) {
	_classIds.push_back(5);
}

// CGridObject::Init (FF798)
void GridObject::init(const XmlNode &node) {
	VisibleObject::init(node);
	_rectX = _x;
	_rectY = _y;
	_width = static_cast<float>(node.attrInt("width", 0));
	_height = static_cast<float>(node.attrInt("height", 0));
}

// CGridObject::Hit (FF5D8): the whole grid
bool GridObject::visibleHit(float x, float y) {
	const float dx = x - _x;
	const float dy = y - _y;
	return dx >= 0.0f && dy >= 0.0f && dx < _width && dy < _height;
}

// CGridObject::GetFullSize (FF654)
Vector2 GridObject::getFullSizeF() const {
	return Vector2{ _width, _height };
}

// CGridObject::GetRealRect (FF630)
Vector4 GridObject::getRealRect() const {
	return Vector4{ _rectX, _rectY, _rectX + _width, _rectY + _height };
}

// CPictureObject::CPictureObject (119C3C): the texture of the path of the source
PictureObject::PictureObject(PictureObject *src) : VisibleObject(src) {
	_picture = src->_picture && src->_picture->isCached() ? createTexture(src->_picture->getFileName()) : src->_picture;
	_ownsTexture = false;
	_ox2 = _x;
	_oy2 = _y;
	_pictureObject2List = src->_pictureObject2List;
	_objtype = kObjTypePictureObject;
}

// CPictureObject::Copy (119C8C)
PictureObject *PictureObject::copy() {
	return new PictureObject(this);
}

// CPictureObject::RemoveThis (119C24)
void PictureObject::removeThis() {
	if (_scene)
		_scene->removePicture(this);
	delete this;
}

// CPictureObject::~CPictureObject (119CCC)
PictureObject::~PictureObject() {
	if (_picture && _picture->isCached())
		unload();
	else if (_ownsTexture)
		delete _picture;
}

bool PictureObject::load(MfcArchive &file, bool bigPicture) {
	debugC(5, kDebugLoading, "PictureObject::load()");
	VisibleObject::load(file);

	if (bigPicture)
		_picture = new BigPicture();
	else
		_picture = new Texture();

	_picture->load(file);

	int count = file.readUint16LE();

	for (int i = 0; i < count; i++) {
		_pictureObject2List.push_back(VisibleObject());
		_pictureObject2List.back().load(file);
	}

	_ox2 = _x;
	_oy2 = _y;

#if 0
	_picture->displayPicture();
#endif

	return true;
}

// CPictureObject::GetFullSize (119BF0)
Vector2 PictureObject::getFullSizeF() const {
	Vector2 size;
	size.x = 0.0f;
	size.y = 0.0f;
	if (_picture) {
		const Dims dims = _picture->getDimensions();
		size.x = static_cast<float>(static_cast<uint>(dims.x)) * _scaleX;
		size.y = static_cast<float>(static_cast<uint>(dims.y)) * _scaleY;
	}
	return size;
}

// CPictureObject::Load (119CAC) and Unload (119CBC)
uint PictureObject::load() {
	return _picture->loadTexture();
}

uint PictureObject::unload() {
	return _picture->unloadTexture();
}

// CPictureObject::SetTexture (119E46)
void PictureObject::setTexture(Texture *texture, bool unloadOld) {
	if (_picture && unloadOld)
		unload();
	_picture = texture;
}

// CPictureObject::IsTextureLoaded (119BE6): the texture pointer is set, not the pixels
bool PictureObject::isTextureLoaded() const {
	if (g_ngi->_gameVersion >= 201501)
		return _picture != nullptr;
	return _picture && _picture->isTextureLoaded();
}

// CVisibleObject::Render (126FCC)
void VisibleObject::render(Common::Point scroll) {
	Texture *texture = getTexture();
	if (!texture)
		return;
	texture->loadIfNeeded();
	texture->blitTo(g_ngi->_backgroundSurface, Common::Point(_x, _y) - scroll, getRenderParams((_flags & 8) != 0));
}

void PictureObject::render(Common::Point scroll) {
	if (g_ngi->_gameVersion >= 201501) {
		VisibleObject::render(scroll);
		return;
	}

	if (_flags & 1)
		_picture->render(_x, _y, 2, 0);
	else
		_picture->render(_x, _y, 0, 0);
}

// CVisibleObject::Render with a fractional scroll (CGuiProgressBar::Render)
void PictureObject::renderScrolled(float scrollX, float scrollY) {
	if (!_picture)
		return;
	_picture->loadIfNeeded();
	const Common::Point pos(static_cast<int>(ceilf(_x - scrollX - 0.5f)), static_cast<int>(ceilf(_y - scrollY - 0.5f)));
	_picture->blitTo(g_ngi->_backgroundSurface, pos, getRenderParams((_flags & 8) != 0));
}

// CVisibleObject::RenderAtPos (1270B8): the texture at the position, scale, window, rotation
void VisibleObject::renderAtPos(int x, int y, bool unscaled) {
	Texture *texture = getTexture();
	if (!texture)
		return;
	texture->loadIfNeeded();
	RenderParams params = getRenderParams((_flags & 8) != 0);
	if (unscaled) {
		params.scaleX = 1.0f;
		params.scaleY = 1.0f;
	}
	texture->blitTo(g_ngi->_backgroundSurface, Common::Point(x, y), params);
}

void PictureObject::renderAtPos(int x, int y, bool unscaled) {
	if (g_ngi->_gameVersion >= 201501) {
		VisibleObject::renderAtPos(x, y, unscaled);
		return;
	}
	if (x == -1)
		x = _x;
	if (y == -1)
		y = _y;

	_picture->_x = x;
	_picture->_y = y;

	if (_flags & 1)
		_picture->render(x, y, 2, 0);
	else
		_picture->render(x, y, 0, 0);
}

bool PictureObject::setPicAniInfo(const PicAniInfo &picAniInfo) {
	if (!(picAniInfo.type & 2) || (picAniInfo.type & 1)) {
		error("PictureObject::setPicAniInfo(): Wrong type: %d", picAniInfo.type);
	}

	if (picAniInfo.type & 2) {
		setPos(picAniInfo.ox, picAniInfo.oy);
		_z = picAniInfo.priority;
		_copyId = picAniInfo.copyId;
		setFlags(picAniInfo.flags);
		_objectFlags = picAniInfo.objectFlags;

		return true;
	}

	return false;
}

bool PictureObject::isPointInside(int x, int y) {
	bool res;
	int oldx = _picture->_x;
	int oldy = _picture->_y;

	_picture->_x = _x;
	_picture->_y = _y;

	res = _picture->isPointInside(x, y);

	_picture->_x = oldx;
	_picture->_y = oldy;

	return res;
}

bool PictureObject::hit(int x, int y) {
	if (g_ngi->_gameVersion >= 201501)
		return visibleHit(x, y);
	if (_hitregion && _hitregion->_rect)
		return _hitregion->hit(x, y);
	int oldx = _picture->_x;
	int oldy = _picture->_y;

	_picture->_x = _x;
	_picture->_y = _y;
	bool res = _picture->hit(x, y, g_ngi->usesXMLProject() ? _hitAlpha : 0);
	_picture->_x = oldx;
	_picture->_y = oldy;

	return res;
}

void PictureObject::setOXY2() {
	_ox2 = _x;
	_oy2 = _y;
}

uint32 GameObject::_lastSerial = 0;

GameObject::GameObject() {
	_copyId = 0;
	_flags = 0;
	_id = 0;
	_field_20 = 0;
	_objectFlags = 0;
}

GameObject::GameObject(Scene *scene) {
	_copyId = 0;
	_flags = 0;
	_id = 0;
	_field_20 = 0;
	_objectFlags = 0;
	_scene = scene;
	_title = "empty";
	_classIds.push_back(1);
}

GameObject::GameObject(GameObject *src) : GObject(src) {
	// CGameObject::CGameObject (F2604): the next free copy number of the scene that made the source
	_copyId = g_ngi->_gameVersion >= 201501 && src->_scene ? src->_scene->getObjectsAmount(src->_id) : 1;
	// the flags (+8, visible bit) and the mirror byte (+64) of the source are copied (F2604, 127A28)
	_flags = g_ngi->_gameVersion >= 201501 ? src->_flags & (4 | 8) : 0;
	_id = src->_id;

	_title = src->_title;

	_field_20 = 1;
	_classIds = src->_classIds;
	_objectFlags = src->_objectFlags;
	_scene = src->_scene;
	_locale = src->_locale;
}

VisibleObject::VisibleObject() {
}

// CVisibleObject::CVisibleObject (12795C): scale and window are zero until Init
VisibleObject::VisibleObject(Scene *scene) : GameObject(scene) {
	_classIds.push_back(2);
	_scaleX = 0.0f;
	_scaleY = 0.0f;
	_windowLeft = 0.0f;
	_windowTop = 0.0f;
	_windowRight = 0.0f;
	_windowBottom = 0.0f;
}

// CVisibleObject::CVisibleObject (127A28)
VisibleObject::VisibleObject(VisibleObject *src) : GameObject(src) {
	_x = src->_x;
	_y = src->_y;
	_z = src->_z;

	_rotation = src->_rotation;
	_scaleX = src->_scaleX;
	_scaleY = src->_scaleY;
	_windowLeft = src->_windowLeft;
	_windowTop = src->_windowTop;
	_windowRight = src->_windowRight;
	_windowBottom = src->_windowBottom;
	_hitAlpha = src->_hitAlpha;
	_filter = src->_filter;
	if (src->_hitregion) {
		_hitregion = new HitregionObject(src->_hitregion);
		_hitregion->_owner = this;
	}
}

// CGObject::Init (FE930), CGameObject::Init (EF26C)
void GameObject::init(const XmlNode &node) {
	GObject::init(node);
	_id = g_ngi->_gameProject->_objectIds.find(node.attrStr("id", ""));
	_objectFlags = node.attrInt("flags", 0);
	// XML bit 0 and NGI runtime bit 2 both mean visible (D62)
	_flags = (_objectFlags & 1) ? 4 : 0;
	_title = node.attrStr("title", "empty");
	_locale = node.attrBool("locale", false);
}

// CGameObject::GetName (149164)
Common::String GameObject::getName() {
	if (g_ngi->_gameVersion >= 201501)
		return g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(_id));
	return _title;
}

// CVisibleObject::Init (127218)
void VisibleObject::init(const XmlNode &node) {
	GameObject::init(node);
	float x = node.attrFloat("x", 0.0f);
	float y = node.attrFloat("y", 0.0f);
	const float z = node.attrFloat("z", 0.0f);
	Common::StringTokenizer fitTo(node.attrStr("fitTo", ""), " ");
	while (!fitTo.empty()) {
		const Common::String side = fitTo.nextToken();
		if (side == "left")
			x -= g_ngi->_render._marginX;
		if (side == "right")
			x += g_ngi->_render._marginX;
		if (side == "top")
			y -= g_ngi->_render._marginY;
		if (side == "bottom")
			y += g_ngi->_render._marginY;
	}
	_x = x;
	_y = y;
	_z = z;
	if (node.attrBool("mirror", false))
		_flags |= 8;
	_scaleX = 1.0f;
	_scaleY = 1.0f;
	_rotation = node.attrFloat("rot", 0.0f);
	_hitAlpha = node.attrInt("hitAlpha", 128);
	_windowLeft = 0.0f;
	_windowTop = 0.0f;
	_windowRight = 1.0f;
	_windowBottom = 1.0f;
	_filter = node.attrInt("filter", 0);
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "HITREGION")
			continue;
		delete _hitregion;
		_hitregion = new HitregionObject(this);
		_hitregion->init(node[i]);
	}
}

// CGameObject::SetXmlData (EEB3C)
void GameObject::setXmlData(const XmlNode &node) {
	// bit 0 of the flags (+8) is the visible bit 4 of _flags (D62)
	const int current = (_objectFlags & ~1) | ((_flags & 4) ? 1 : 0);

	_objectFlags = node.attrInt("flags", current);
	if (_objectFlags & 1)
		_flags |= 4;
	else
		_flags &= ~4;
}

// CVisibleObject::SetXmlData (126B48)
void VisibleObject::setXmlData(const XmlNode &node) {
	GameObject::setXmlData(node);
	_x = node.attrFloat("x", _x);
	_y = node.attrFloat("y", _y);
	_z = node.attrFloat("z", _z);
	_rotation = node.attrFloat("rot", 0.0f);
	const XmlVector2 scale = node.attrVector2("scale", 1.0f, 1.0f);
	_scaleX = scale.x;
	_scaleY = scale.y;
	const XmlVector4 partial = node.attrVector4("partial", 0.0f, 0.0f, 1.0f, 1.0f);
	_windowLeft = partial.x;
	_windowTop = partial.y;
	_windowRight = partial.z;
	_windowBottom = partial.w;
	if (node.attrBool("mirror", false))
		_flags |= 8;
	else
		_flags &= ~8;
}

// CGameObject::GetXmlData (EF2E4); the visible bit of the flags is bit 4 of _flags (D62)
void GameObject::getXmlData(Common::String &text) {
	xmlSerializeString(text, "id", g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(_id)));
	xmlSerializeInt(text, "copy", static_cast<uint16>(_copyId));
	xmlSerializeU32(text, "flags", (_objectFlags & ~1) | ((_flags & 4) ? 1 : 0));
}

// CVisibleObject::GetXmlData (126EC0)
void VisibleObject::getXmlData(Common::String &text) {
	GameObject::getXmlData(text);
	xmlSerializeFloat(text, "x", _x);
	xmlSerializeFloat(text, "y", _y);
	xmlSerializeFloat(text, "z", _z);
	xmlSerializeFloat(text, "rot", _rotation);
	Vector2 scale;
	scale.x = _scaleX;
	scale.y = _scaleY;
	xmlSerializeVector2(text, "scale", scale);
	Vector4 partial;
	partial.x = _windowLeft;
	partial.y = _windowTop;
	partial.z = _windowRight;
	partial.w = _windowBottom;
	xmlSerializeVector4(text, "partial", partial);
	xmlSerializeInt(text, "mirror", (_flags & 8) ? 1 : 0);
}

// CGameObject::Copy (F2694)
GameObject *GameObject::copy() {
	return new GameObject(this);
}

// CVisibleObject::Copy (FF65E)
VisibleObject *VisibleObject::copy() {
	return new VisibleObject(this);
}

// CGameObject::IsClassId (105844)
bool GameObject::isClassId(int id) const {
	for (uint i = 0; i < _classIds.size(); i++) {
		if (_classIds[i] == id)
			return true;
	}
	return false;
}

GameObject::~GameObject() {
}

VisibleObject::~VisibleObject() {
	stopMoveTo();
	delete _hitregion;
}

// CVisibleObject::MoveTo (127BC0)
void VisibleObject::moveTo(MoveToInfo *info) {
	if (info->verifyItems(this)) {
		_moveTo.push_back(info);
		_objectFlags |= 6;
	} else {
		delete info;
	}
}

// CVisibleObject::Update (127AFE)
void VisibleObject::updateMoveTo(uint elapsed) {
	if (!(_objectFlags & 4))
		return;
	if (_moveTo.empty()) {
		_objectFlags &= ~4;
	} else if (!_moveTo.front()->update(elapsed, this)) {
		delete _moveTo.front();
		_moveTo.remove_at(0);
	}
}

// CVisibleObject::Update (127AFE), CPictureObject::Update (11A15C)
bool VisibleObject::update(int counterdiff) {
	updateMoveTo(counterdiff);
	return false;
}

// CVisibleObject::StopMoveTo (126D0E)
void VisibleObject::stopMoveTo() {
	for (uint i = 0; i < _moveTo.size(); i++)
		delete _moveTo[i];
	_moveTo.clear();
}

// CVisibleObject::OnHide (126B1A)
void VisibleObject::onHide() {
	stopMoveTo();
}

// Top left and size of the texture of a picture or the current animation phase, as in
// PictureObject::render and AniObject::render; false when there is nothing to draw
static bool textureQuad(const VisibleObject *object, Common::Point &topLeft, Dims &size, Common::Point &anchor) {
	anchor = Common::Point();
	if (object->_objtype == kObjTypePictureObject) {
		const PictureObject *picture = static_cast<const PictureObject *>(object);
		if (!picture->_picture)
			return false;
		topLeft = Common::Point(picture->_x, picture->_y);
		size = picture->getFullSize();
		return true;
	}
	if (object->_objtype != kObjTypeStaticANIObject)
		return false;
	const AniObject *ani = static_cast<const AniObject *>(object);
	const Phase *phase = ani->currMovement() ? ani->currMovement()->_curPhase : ani->currStatics();
	if (!phase)
		return false;
	size = phase->getDimensions();
	anchor = ani->pivotAnchor();
	topLeft = ani->topLeft();
	return true;
}

Vector2 VisibleObject::getFullSizeF() const {
	Vector2 size;
	size.x = 0.0f;
	size.y = 0.0f;
	return size;
}

// CVisibleObject::GetSize (126E3C) in floats
Vector2 VisibleObject::getSizeF() const {
	if (g_ngi->_gameVersion >= 201501) {
		Vector2 size = getFullSizeF();
		size.x *= _windowRight - _windowLeft;
		size.y *= _windowBottom - _windowTop;
		return size;
	}
	Common::Point topLeft;
	Common::Point anchor;
	Dims size;
	Vector2 result;
	result.x = 0;
	result.y = 0;
	if (!textureQuad(this, topLeft, size, anchor))
		return result;
	// CPictureObject::GetFullSize: the size of the texture is multiplied by the scale of the object
	result.x = size.x * _scaleX * (_windowRight - _windowLeft);
	result.y = size.y * _scaleY * (_windowBottom - _windowTop);
	return result;
}

Common::Rect VisibleObject::getBounds() const {
	Common::Point topLeft;
	Common::Point anchor;
	Dims size;
	if (!textureQuad(this, topLeft, size, anchor))
		return Common::Rect(_x, _y, _x, _y);
	return Common::Rect(topLeft.x, topLeft.y, topLeft.x + static_cast<int>(size.x * _scaleX), topLeft.y + static_cast<int>(size.y * _scaleY));
}

// CVisibleObject::Hit (1277B6)
bool VisibleObject::visibleHit(float x, float y) {
	if (_hitregion)
		return _hitregion->hit(x, y);
	return hitTextureRect(x, y);
}

// CVisibleObject::Hit (1277B6) without a hit region: the rectangle of the texture, no alpha test
bool VisibleObject::hitTextureRect(float x, float y) const {
	Common::Point topLeft;
	Common::Point anchor;
	Dims size;
	if (!textureQuad(this, topLeft, size, anchor))
		return false;
	const bool floats = g_ngi->_gameVersion >= 201501;
	const float left = floats ? _x : topLeft.x;
	const float top = floats ? _y : topLeft.y;
	// CRender::CalcRotatePoints (11CFD0): the point is turned back about the middle of the window
	const float centerX = left + size.x * _scaleX * (_windowLeft + _windowRight) * 0.5f;
	const float centerY = top + size.y * _scaleY * (_windowTop + _windowBottom) * 0.5f;
	const float c = cosf(-_rotation);
	const float sn = sinf(-_rotation);
	const float turnedX = (x - centerX) * c - (y - centerY) * sn + centerX;
	const float turnedY = (x - centerX) * sn + (y - centerY) * c + centerY;
	const float u = (turnedX - left) / _scaleX;
	const float v = (turnedY - top) / _scaleY;
	return u >= 0.0f && v >= 0.0f && u < size.x && v < size.y;
}

// CVisibleObject::GetX / GetY
Vector2 VisibleObject::getPositionF() const {
	Common::Point topLeft;
	Common::Point anchor;
	Dims size;
	Vector2 position;
	if (g_ngi->_gameVersion >= 201501 || !textureQuad(this, topLeft, size, anchor)) {
		position.x = _x;
		position.y = _y;
	} else {
		position.x = topLeft.x;
		position.y = topLeft.y;
	}
	return position;
}

void VisibleObject::setTopLeft(Common::Point topLeft) {
	Common::Point current;
	Common::Point anchor;
	Dims size;
	if (!textureQuad(this, current, size, anchor))
		setPos(topLeft.x, topLeft.y);
	else
		setPos(topLeft.x + anchor.x, topLeft.y + anchor.y);
}

// CVisibleObject::SetPos(vector3) (EEACC)
void VisibleObject::setPositionF(float x, float y) {
	setTopLeftF(x, y);
}

Common::Point VisibleObject::getCenter() const {
	Common::Point topLeft;
	Common::Point anchor;
	Dims size;
	if (!textureQuad(this, topLeft, size, anchor))
		return Common::Point(_x, _y);
	return topLeft + Common::Point(static_cast<int>(size.x * _scaleX * (_windowLeft + (_windowRight - _windowLeft) * 0.5f)),
		static_cast<int>(size.y * _scaleY * (_windowTop + (_windowBottom - _windowTop) * 0.5f)));
}

// visible part of the scene in scene coordinates (CRender +8, +12, +24, +28, +36, +40)
static void visibleScreenPart(const Scene *scene, float &left, float &top, float &right, float &bottom) {
	const Render &render = g_ngi->_render;
	const float marginX = render._marginX + render._offsetX;
	const float marginY = render._marginY + render._offsetY;
	left = (float)scene->_x - marginX;
	top = (float)scene->_y - marginY;
	right = marginX + ((float)static_cast<uint>(render._width) + (float)scene->_x);
	bottom = marginY + ((float)static_cast<uint>(render._height) + (float)scene->_y);
}

// CVisibleObject::GetRect (127458), CRender::CalcRotatePoints (11CE28, 11CFD0)
Vector4 VisibleObject::getRect() const {
	if (g_ngi->_gameVersion < 201501) {
		const Common::Rect bounds = getBounds();
		return Vector4{ (float)bounds.left, (float)bounds.top, (float)bounds.right, (float)bounds.bottom };
	}
	const Vector2 size = getFullSizeF();
	const Vector2 position = getPositionF();
	Common::Array<Vector2> turned;
	g_ngi->_render.calcRotatePoints(Common::Array<Vector2>(), turned, position.x, position.y, size.x, size.y, _rotation,
		Vector4{ _windowLeft, _windowTop, _windowRight, _windowBottom });

	Vector4 rect{ turned[0].x, turned[0].y, turned[0].x, turned[0].y };
	for (uint i = 1; i < turned.size(); i++) {
		rect.x = MIN(rect.x, turned[i].x);
		rect.y = MIN(rect.y, turned[i].y);
		rect.z = MAX(rect.z, turned[i].x);
		rect.w = MAX(rect.w, turned[i].y);
	}
	return rect;
}

// CVisibleObject::IsOnScreenEntirely (127682)
bool VisibleObject::isOnScreenEntirely(const Scene *scene) const {
	float left;
	float top;
	float right;
	float bottom;
	visibleScreenPart(scene, left, top, right, bottom);
	const Vector4 rect = getRect();
	if (rect.x <= left || rect.x >= right)
		return false;
	if (rect.y <= top || rect.y >= bottom)
		return false;
	if (rect.z <= left || rect.z >= right)
		return false;
	return rect.w > top && rect.w < bottom;
}

// CVisibleObject::IsOnScreen (12755E): the rects overlap (the vertical test first)
bool VisibleObject::isOnScreen(const Scene *scene) const {
	float left;
	float top;
	float right;
	float bottom;
	visibleScreenPart(scene, left, top, right, bottom);
	const Vector4 rect = getRect();
	const bool vertical = (top <= rect.y && bottom >= rect.y) || (top >= rect.y && top <= rect.w);
	if (!vertical)
		return false;
	return (left <= rect.x && right >= rect.x) || (left >= rect.x && left <= rect.z);
}

void VisibleObject::setCenter(Common::Point center) {
	Common::Point topLeft;
	Common::Point anchor;
	Dims size;
	if (!textureQuad(this, topLeft, size, anchor)) {
		setPos(center.x, center.y);
		return;
	}
	const Common::Point offset(static_cast<int>(size.x * _scaleX * (_windowLeft + (_windowRight - _windowLeft) * 0.5f)),
		static_cast<int>(size.y * _scaleY * (_windowTop + (_windowBottom - _windowTop) * 0.5f)));
	setPos(center.x - offset.x + anchor.x, center.y - offset.y + anchor.y);
}

// CVisibleObject::GetCenter (126D3C)
Vector2 VisibleObject::getCenterF() const {
	Vector2 center;
	if (g_ngi->_gameVersion < 201501) {
		const Common::Point point = getCenter();
		center.x = point.x;
		center.y = point.y;
		return center;
	}
	const Vector2 size = getFullSizeF();
	center.x = _x + (_windowLeft + (_windowRight - _windowLeft) * 0.5f) * size.x;
	center.y = _y + (_windowTop + (_windowBottom - _windowTop) * 0.5f) * size.y;
	return center;
}

// CVisibleObject::SetCenter (126DBC)
void VisibleObject::setCenterF(float x, float y) {
	if (g_ngi->_gameVersion < 201501) {
		setCenter(Common::Point(static_cast<int>(x), static_cast<int>(y)));
		return;
	}
	const Vector2 size = getFullSizeF();
	setTopLeftF(x - (_windowLeft + (_windowRight - _windowLeft) * 0.5f) * size.x, y - (_windowTop + (_windowBottom - _windowTop) * 0.5f) * size.y);
}

void VisibleObject::setTopLeftF(float x, float y) {
	_x = x;
	_y = y;
}

RenderParams VisibleObject::getRenderParams(bool mirror) const {
	RenderParams params;
	params.mirror = mirror;
	params.rotation = _rotation;
	params.scaleX = _scaleX;
	params.scaleY = _scaleY;
	params.left = _windowLeft;
	params.top = _windowTop;
	params.right = _windowRight;
	params.bottom = _windowBottom;
	return params;
}

Common::String GameObject::toXML() {
	return Common::String::format("id=\"%s\" name=\"%s\" f8=%d", g_ngi->gameIdToStr(_id).c_str(), transCyrillic(_title), _objectFlags);
}

// the Windows archive: the id and the title
void GameObject::loadHead(MfcArchive &file) {
	_copyId = 0;
	_flags = 0;
	_field_20 = 0;

	_id = file.readSint16LE();

	_title = file.readPascalString();
}

void GameObject::loadFlags(MfcArchive &file) {
	if (g_ngi->_gameProjectVersion >= 11) {
		_objectFlags = file.readUint32LE();
	}
}

Common::String VisibleObject::toXML() {
	return Common::String::format("id=\"%s\" name=\"%s\" x=%g y=%g priority=%g f8=%d",
		g_ngi->gameIdToStr(_id).c_str(), transCyrillic(_title), _x, _y, _z, _objectFlags);
}

bool VisibleObject::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "GameObject::load()");
	loadHead(file);
	_x = file.readSint32LE();
	_y = file.readSint32LE();
	_z = file.readUint16LE();
	loadFlags(file);

	return true;
}

void VisibleObject::setPos(int x, int y) {
	_x = x;
	_y = y;
}

void GameObject::assignCopyId(Common::Array<AniObject *> *lst) {
	int *buf = (int *)calloc(lst->size() + 2, sizeof(int));

	for (uint i = 0; i < lst->size(); i++) {
		if (_id == (*lst)[i]->_id)
			buf[(*lst)[i]->_copyId] = 1;
	}

	if (buf[_copyId]) {
		uint count;
		for (count = 1; buf[count] && count < lst->size() + 2; count++)
			;
		_copyId = count;
	}

	free(buf);
}

void GameObject::assignCopyId(Common::Array<PictureObject *> *lst) {
	int *buf = (int *)calloc(lst->size() + 2, sizeof(int));

	for (uint i = 0; i < lst->size(); i++) {
		if (_id == (*lst)[i]->_id)
			buf[(*lst)[i]->_copyId] = 1;
	}

	if (buf[_copyId]) {
		uint count;
		for (count = 1; buf[count] && count < lst->size() + 2; count++)
			;
		_copyId = count;
	}

	free(buf);
}

bool VisibleObject::getPicAniInfo(PicAniInfo &info) {
	if (_objtype == kObjTypePictureObject) {
		info.type = 2;
		info.objectId = _id;
		info.sceneId = 0;
		info.copyId = _copyId;
		info.flags = _flags;
		info.objectFlags = _objectFlags;
		info.ox = _x;
		info.oy = _y;
		info.priority = _z;

		return true;
	}

	if (_objtype == kObjTypeStaticANIObject) {
		AniObject *ani = static_cast<AniObject *>(this);

		info.type = (ani->_messageQueueId << 16) | 1;
		info.objectId = ani->_id;
		info.copyId = ani->_copyId;
		info.sceneId = ani->_sceneId;
		info.flags = ani->_flags;
		info.objectFlags = ani->_objectFlags;
		if (ani->currMovement()) {
			info.ox = ani->currMovement()->_x;
			info.oy = ani->currMovement()->_y;
		} else {
			info.ox = ani->pivotX();
			info.oy = ani->pivotY();
		}
		info.priority = ani->_z;

		if (ani->currStatics())
			info.staticsId = ani->currStatics()->_id;

		if (ani->currMovement()) {
			info.movementId = ani->currMovement()->_id;
			info.curFrame = ani->currMovement()->_curFrame;
		}

		info.targetFrame = ani->_targetFrame;

		return true;
	}

	return false;
}

bool VisibleObject::setPicAniInfo(const PicAniInfo &picAniInfo) {
	if (!(picAniInfo.type & 3)) {
		warning("AniObject::setPicAniInfo(): Wrong type: %d", picAniInfo.type);

		return false;
	}

	if (picAniInfo.type & 2) {
		setPos(picAniInfo.ox, picAniInfo.oy);
		_z = picAniInfo.priority;
		_copyId = picAniInfo.copyId;
		setFlags(picAniInfo.flags);
		_objectFlags = picAniInfo.objectFlags;

		return true;
	}

	if (picAniInfo.type & 1 && _objtype == kObjTypeStaticANIObject) {
		AniObject *ani = static_cast<AniObject *>(this);

		ani->_messageQueueId = (picAniInfo.type >> 16) & 0xffff;
		ani->_copyId = picAniInfo.copyId;
		ani->setFlags(picAniInfo.flags);
		ani->_objectFlags = picAniInfo.objectFlags;

		if (picAniInfo.staticsId) {
			ani->setCurStatics(ani->getStatic(picAniInfo.staticsId));
		} else {
			ani->setCurStatics(nullptr);
		}

		if (picAniInfo.movementId) {
			ani->setCurMovement(ani->getMovement(picAniInfo.movementId));
			if (ani->currMovement())
				ani->currMovement()->setCurFrame(picAniInfo.curFrame);
		} else {
			ani->setCurMovement(nullptr);
		}

		ani->setPos(picAniInfo.ox, picAniInfo.oy);
		ani->_z = picAniInfo.priority;

		ani->setTargetFrame(picAniInfo.targetFrame);

		return true;
	}

	return false;
}

Texture::Texture() :
	_x(0),
	_y(0),
	_z(0),
	_hasMirroredBitmap(0),
	_alpha(-1),
	_width(0),
	_height(0) {}

Texture::~Texture() {
	freePicture();
}

void Texture::loadPNG(const Common::Path &path, const Dims &sizeHint) {
	freePicture();
	_width = sizeHint.x;
	_height = sizeHint.y;
	Common::File file;
	Image::PNGDecoder png;
	if (!file.open(path) || !png.loadStream(file)) {
		warning("Could not load scene texture %s (%d x %d)", transCyrillic(path.toString()), _width, _height);
		_fileMissing = true;
		return;
	}

	const Graphics::Surface &source = *png.getSurface();
	_width = source.w;
	_height = source.h;
	_bitmap.reset(new Bitmap());
	_bitmap->_width = _width;
	_bitmap->_height = _height;
	_bitmap->_surface = new Graphics::ManagedSurface();
	_bitmap->_surface->copyFrom(source);
	const Graphics::Palette &palette = png.getPalette();
	if (!palette.empty())
		_bitmap->_surface->setPalette(palette.data(), 0, palette.size());
	if (png.hasTransparentColor())
		_bitmap->_surface->setTransparentColor(png.getTransparentColor());
	debugC(2, kDebugLoading, "Loaded scene texture %s (%d x %d)", transCyrillic(path.toString()), _width, _height);
}

void Texture::setPNG(const Common::Path &path, const Dims &size) {
	_memfilename = path;
	_width = size.x;
	_height = size.y;
	_fileMissing = false;
}

void Texture::relocate(const Common::Path &path, const Dims &size) {
	const bool loaded = isTextureLoaded();
	freePicture();
	setPNG(path, size);
	if (loaded)
		loadPNG(path, size);
}

// CRenderResources::LoadTexture
uint Texture::loadTexture() {
	if (!_bitmap && !_fileMissing && !_memfilename.empty())
		loadPNG(_memfilename, getDimensions());
	if (++_loadCount == 1)
		return getSizeInMemory();
	return 0;
}

// CRenderResources::UnloadTexture
uint Texture::unloadTexture() {
	if (!_bitmap)
		return 0;
	if (--_loadCount != 0)
		return 0;
	const uint size = getSizeInMemory();
	freePicture();
	return size;
}

// CRender::CreateTexture (11BE80): the pixels are made empty at once, the load count stays 0
Texture *Texture::createSized(int width, int height) {
	Texture *texture = new Texture();
	texture->_width = width;
	texture->_height = height;
	texture->_bitmap.reset(new Bitmap());
	texture->_bitmap->_width = width;
	texture->_bitmap->_height = height;
	texture->_bitmap->_surface = new Graphics::ManagedSurface(width, height, Graphics::PixelFormat::createFormatRGBA32());
	texture->_bitmap->_surface->clear(0);
	if (width > 2048 || height > 590)
		texture->_hitFlag = false;
	return texture;
}

RenderResources::~RenderResources() {
	clear();
}

// CRenderResources::CreateTexture (11DA38); no size in tex_data: load and unload
Texture *RenderResources::createTexture(const Common::Path &path) {
	Texture *known = _textures.getValOrDefault(path, nullptr);
	if (known) {
		if (known->_loadCount != 0)
			known->_loadCount++;
		return known;
	}
	Texture *texture = new Texture();
	texture->_cached = true;
	const GameProject *project = g_ngi->_gameProject;
	if (project->_textureSizes.contains(path)) {
		texture->setPNG(path, project->_textureSizes.getVal(path));
	} else {
		texture->setPNG(path, Dims());
		texture->loadTexture();
		texture->unloadTexture();
	}
	_textures[path] = texture;
	return texture;
}

void RenderResources::relocalize(const Common::String &from, const Common::String &to) {
	const Common::String prefix = "data/res_" + from + "/";
	Common::Array<Common::Path> paths;
	for (const auto &entry : _textures) {
		if (entry._key.toString('/').hasPrefix(prefix))
			paths.push_back(entry._key);
	}

	for (const Common::Path &path : paths) {
		Texture *texture = _textures.getVal(path);
		const Common::Path target(Common::String("data/res_") + to + "/" + path.toString('/').substr(prefix.size()), '/');
		_textures.erase(path);
		texture->relocate(target, g_ngi->_gameProject->_textureSizes.getValOrDefault(target, texture->getDimensions()));
		_textures[target] = texture;
	}
}

// CRenderResources::GetResourcesCount (11D878)
uint RenderResources::getResourcesCount() const {
	uint count = 0;
	for (const auto &entry : _textures)
		count += entry._value->isTextureLoaded() ? 1 : 0;
	return count;
}

// CRenderResources::GetResourcesSize (11D8AA)
uint RenderResources::getResourcesSize() const {
	uint size = 0;
	for (const auto &entry : _textures) {
		if (entry._value->isTextureLoaded())
			size += entry._value->getSizeInMemory();
	}
	return size;
}

// CRenderResources::UnloadAll (11D8E4)
void RenderResources::unloadAll() {
	for (auto &entry : _textures) {
		entry._value->_loadCount = 0;
		entry._value->freePicture();
	}
}

// CRenderResources::Clear (11D91C)
void RenderResources::clear() {
	for (auto &entry : _textures)
		delete entry._value;
	_textures.clear();
}

// CVisibleObject::Render, RenderAtPos: LoadTexture when the texture is not there
void Texture::loadIfNeeded() {
	if (!_bitmap && !_fileMissing)
		loadTexture();
}

// the game is drawn shifted by the widescreen margin (CRender::DrawTexQuad adds the CRender offset)
static Common::Point screenPosition(const Graphics::ManagedSurface &target, const Common::Point &position) {
	return &target == &g_ngi->_backgroundSurface ? position + Common::Point(g_ngi->_wideOfs, 0) : position;
}

void Texture::blitTo(Graphics::ManagedSurface &target, const Common::Point &position, bool mirror, int angle) const {
	if (!_bitmap || !_bitmap->_surface)
		return;
	const Common::Point origin = screenPosition(target, position);
	if (angle) {
		const Graphics::ManagedSurface &surface = *_bitmap->_surface;
		Graphics::TransformStruct transform;
		transform._angle = angle;
		transform._hotspot = Common::Point(surface.w / 2, surface.h / 2);
		Common::ScopedPtr<Graphics::ManagedSurface> rotated(surface.rotoscale(transform));
		target.blitFrom(*rotated, origin + transform._hotspot - Common::Point(rotated->w / 2, rotated->h / 2));
	} else if (mirror)
		target.simpleBlitFrom(*_bitmap->_surface, origin, Graphics::FLIP_H, true);
	else
		target.blitFrom(*_bitmap->_surface, origin);
}

// Opaque and clear pixels are drawn here, the rest by blitFrom: same result, cheaper
static bool blitRgbaFast(Graphics::ManagedSurface &target, const Graphics::ManagedSurface &src, const Common::Rect &srcRect, const Common::Point &destPos) {
	const Graphics::PixelFormat &sf = src.format;
	const Graphics::PixelFormat &df = target.format;
	if (src.hasTransparentColor() || sf.bytesPerPixel != 4 || sf.aBits() != 8 || sf.rBits() != 8 || sf.gBits() != 8 || sf.bBits() != 8)
		return false;
	if (df.bytesPerPixel != 2 && df.bytesPerPixel != 4)
		return false;

	struct Tables {
		Graphics::PixelFormat format;
		uint32 red[256];
		uint32 green[256];
		uint32 blue[256];
		uint32 alpha;
	};
	static Tables tables;
	if (!(tables.format == df)) {
		tables.format = df;
		for (uint i = 0; i < 256; i++) {
			tables.red[i] = df.ARGBToColor(0, i, 0, 0);
			tables.green[i] = df.ARGBToColor(0, 0, i, 0);
			tables.blue[i] = df.ARGBToColor(0, 0, 0, i);
		}
		tables.alpha = df.ARGBToColor(255, 0, 0, 0);
	}

	const Common::Rect destRect(destPos.x, destPos.y, destPos.x + srcRect.width(), destPos.y + srcRect.height());
	Common::Rect visible = destRect;
	visible.clip(Common::Rect(target.w, target.h));
	if (visible.isEmpty())
		return true;

	const int shiftA = sf.aShift;
	const int shiftR = sf.rShift;
	const int shiftG = sf.gShift;
	const int shiftB = sf.bShift;
	const bool wide = df.bytesPerPixel == 4;
	for (int y = visible.top; y < visible.bottom; y++) {
		const int srcY = srcRect.top + y - destRect.top;
		const int srcX = srcRect.left + visible.left - destRect.left;
		const uint32 *srcP = static_cast<const uint32 *>(src.getBasePtr(srcX, srcY));
		byte *destP = static_cast<byte *>(target.getBasePtr(visible.left, y));
		int x = visible.left;
		while (x < visible.right) {
			const uint32 col = *srcP;
			const uint32 alpha = (col >> shiftA) & 0xff;
			if (alpha == 0xff) {
				const uint32 value = tables.red[(col >> shiftR) & 0xff] | tables.green[(col >> shiftG) & 0xff] |
					tables.blue[(col >> shiftB) & 0xff] | tables.alpha;
				if (wide)
					*reinterpret_cast<uint32 *>(destP) = value;
				else
					*reinterpret_cast<uint16 *>(destP) = static_cast<uint16>(value);
			} else if (alpha != 0) {
				int count = 1;
				while (x + count < visible.right) {
					const uint32 next = (srcP[count] >> shiftA) & 0xff;
					if (next == 0 || next == 0xff)
						break;
					count++;
				}
				target.blitFrom(src, Common::Rect(srcX + x - visible.left, srcY, srcX + x - visible.left + count, srcY + 1), Common::Point(x, y));
				srcP += count;
				destP += count * df.bytesPerPixel;
				x += count;
				continue;
			}
			srcP++;
			destP += df.bytesPerPixel;
			x++;
		}
	}
	target.addDirtyRect(destRect);
	return true;
}

// CTexture::Render (no rotation) and RenderRotate: texture size times the scale at the top left,
// rotation about the center; the window (u0, v0, u1, v1) picks the drawn part of the texture
void Texture::blitTo(Graphics::ManagedSurface &target, const Common::Point &position, const RenderParams &params) const {
	if (!_bitmap || !_bitmap->_surface)
		return;
	const Common::Point screenPos = screenPosition(target, position);
	if (params.isDefault()) {
		const Graphics::ManagedSurface &surface = *_bitmap->_surface;
		if (!blitRgbaFast(target, surface, Common::Rect(surface.w, surface.h), screenPos))
			target.blitFrom(surface, screenPos);
		return;
	}

	const Graphics::ManagedSurface &full = *_bitmap->_surface;
	Common::Rect window(static_cast<int>(params.left * full.w), static_cast<int>(params.top * full.h),
		static_cast<int>(params.right * full.w), static_cast<int>(params.bottom * full.h));
	window.clip(Common::Rect(full.w, full.h));
	if (window.isEmpty())
		return;

	Common::Point origin = screenPos;
	// the window starts at its own texture coordinates, so the quad is shifted by them
	origin.x += static_cast<int>(window.left * params.scaleX);
	origin.y += static_cast<int>(window.top * params.scaleY);

	if (full.format.isCLUT8() && !full.hasPalette()) {
		// a texture that could not be loaded is an empty 8 bit surface
		warning("Texture::blitTo: the 8 bit texture %s has no palette and is not drawn", transCyrillic(_memfilename.toString()));
		return;
	}

	Graphics::ManagedSurface part(const_cast<Graphics::ManagedSurface &>(full), window);
	const bool scaled = params.scaleX != 1.0f || params.scaleY != 1.0f;
	// a window of an 8 bit texture does not have the palette of the texture
	const Graphics::Palette *palette = full.format.isCLUT8() && full.hasPalette() ? full.grabPalette() : nullptr;
	if (palette && !scaled && params.rotation == 0.0f && !params.mirror) {
		target.blitFrom(part.rawSurface(), origin, palette);
		return;
	}
	if (!scaled && params.rotation == 0.0f) {
		if (params.mirror)
			target.simpleBlitFrom(part, origin, Graphics::FLIP_H, true);
		else if (!blitRgbaFast(target, full, window, origin))
			target.blitFrom(part, origin);
		return;
	}

	// a rotation of less than a degree is none (rotoscale() asserts on the angle 0)
	const int angle = static_cast<int>(Math::rad2deg(params.rotation));
	if (angle == 0) {
		// only the scale: the quad is the size of the window times the scale, from the top left corner
		const int width = MAX(1, static_cast<int>(part.w * params.scaleX));
		const int height = MAX(1, static_cast<int>(part.h * params.scaleY));
		Common::ScopedPtr<Graphics::Surface> scaledPart(part.rawSurface().scale(width, height, part.format.bytesPerPixel > 1));
		if (!scaledPart)
			return;
		Graphics::ManagedSurface result(width, height, part.format);
		if (part.hasTransparentColor())
			result.setTransparentColor(part.getTransparentColor());
		result.copyFrom(*scaledPart);
		if (part.format.isCLUT8()) {
			// (copyFrom drops the palette: it is set after it)
			if (!palette) {
				warning("Texture::blitTo: an 8 bit texture without a palette is not drawn scaled");
				return;
			}
			byte colors[256 * 3];
			full.grabPalette(colors, 0, 256);
			result.setPalette(colors, 0, 256);
		}
		if (params.mirror)
			target.simpleBlitFrom(result, origin, Graphics::FLIP_H, true);
		else
			target.blitFrom(result, origin);
		return;
	}

	Graphics::TransformStruct transform(static_cast<int32>(params.scaleX * 100.0f), static_cast<int32>(params.scaleY * 100.0f),
		static_cast<uint32>(static_cast<int32>(Math::rad2deg(params.rotation))), part.w / 2, part.h / 2);
	if (params.mirror)
		transform._flip = Graphics::FLIP_H;
	Common::ScopedPtr<Graphics::ManagedSurface> result(part.rotoscale(transform));
	if (!result)
		return;
	const Common::Point center(static_cast<int>(part.w * params.scaleX) / 2, static_cast<int>(part.h * params.scaleY) / 2);
	target.blitFrom(*result, origin + center - Common::Point(result->w / 2, result->h / 2));
}

void Texture::freePicture() {
	debugC(5, kDebugMemory, "Texture::freePicture(): file: %s", transCyrillic(_memfilename.toString()));

	if (_bitmap) {
		if (testFlags() && !_hasMirroredBitmap) {
			freeData();
		}
		_bitmap.reset();
		_data = nullptr;
	}

	_convertedBitmap.reset();
}

void Texture::unload() {
	freePicture();
	freeData();
}

// Texture_makeOwnPixelData (4A1630)
void Texture::makeOwnPixelData() {
	const Bitmap *source = getPixelData();

	// guard: the original copies the pixel data without a test
	if (!source)
		return;

	Bitmap *copy = new Bitmap(*source);

	unload();

	_bitmap.reset(copy);
	setFlag1(true);
}

bool Texture::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Texture::load()");
	MemoryObject::load(file);

	_x = file.readSint32LE();
	_y = file.readSint32LE();
	_z = file.readUint16LE();

	// Texture_load (40BD10, 199705): the size is the one of the picture, read with it
	if (g_ngi->_gameProjectVersion >= 2) {
		_width = file.readUint32LE();
		_height = file.readUint32LE();
	}

	debug(7, "Texture::load: x: %d y: %d, w: %d, h: %d", _x, _y, _width, _height);

	_mflags |= 1;

	// Texture_load (42CDE0, 200404): the second picture is named without the id of the animation
	const uint16 ownerId = g_ngi->_loadOwnerId;

	g_ngi->_loadOwnerId = 0;

	_memoryObject2.reset(new MemoryObject2);
	_memoryObject2->load(file);

	g_ngi->_loadOwnerId = ownerId;

	if (_memoryObject2->_data && g_ngi->_gameProjectVersion >= 2)
		setAOIDs();

	if (g_ngi->_gameProjectVersion >= 12) {
		_alpha = file.readUint32LE() & 0xff;

		int havePal = file.readUint32LE();

		if (havePal > 0) {
			for (int i = 0; i < 256; ++i) {
				_paletteData.pal[i] = file.readUint32LE();
			}
			_paletteData.size = 256;
		}
	}

	// the 1997 pictures are read when they are first drawn
	if (!g_ngi->usesEngine1997())
		getData();

	debugC(5, kDebugLoading, "Texture::load: loaded memobject=\"%s\" x=%d y=%d f44=%d width=%d height=%d alpha=%d memobject2=\"%s\"", transCyrillic(_memfilename.toString()),
				_x, _y, _z, _width, _height, _alpha, transCyrillic(_memoryObject2->_memfilename.toString()));

	return true;
}

// the count of the cells of the grid of a picture side
int Texture::gridCells(int size) {
	// Texture_getPixelAtPosEx (40C460, 199705) rounds
	if (g_ngi->usesEngine1997())
		return (g_ngi->_pictureScale / 2 + size) / g_ngi->_pictureScale;

	return (g_ngi->_pictureScale + size - 1) / g_ngi->_pictureScale;
}

void Texture::setAOIDs() {
	int w = gridCells(_width);
	int h = gridCells(_height);

	_memoryObject2->_rows = (byte **)malloc(w * sizeof(int *));

	int pitch = 2 * h;
	byte *ptr = _memoryObject2->getData();
	for (int i = 0; i < w; i++) {
		_memoryObject2->_rows[i] = ptr;
		ptr += pitch;
	}
}

void Texture::blitTo(Graphics::ManagedSurface &target, const Common::Rect &source, const Common::Point &position) const {
	if (_bitmap && _bitmap->_surface)
		target.blitFrom(*_bitmap->_surface, source, screenPosition(target, position));
}

void Texture::init() {
	debugC(5, kDebugLoading, "Texture::init(), %s", transCyrillic(_memfilename.toString()));

	MemoryObject::getData();

	_bitmap.reset(new Bitmap());

	getDibInfo();

	// the picture of the 8 bit screen keeps the key of its own header (vrtPutDib 10007AE0)
	if (!g_ngi->usesScreen8() && !g_ngi->usesEngine2000())
		_bitmap->_flags |= 0x1000000;

	// Texture_init (42AD20, 200502): the size of the picture
	if (g_ngi->usesEngine2005() || g_ngi->usesEngine1997()) {
		_width = _bitmap->_width;
		_height = _bitmap->_height;
	}

	// the grid of the 1997 files is made when the size is known
	if (g_ngi->usesEngine1997() && _memoryObject2 && _memoryObject2->_data && !_memoryObject2->_rows)
		setAOIDs();
}

void Texture::getDibInfo() {
	// the header of the 1997 pictures is at the very end of the file
	int off = (g_ngi->usesEngine1997() || g_ngi->usesEngine2000()) ? _dataSize : _dataSize & ~0xf;

	debugC(9, kDebugLoading, "Texture::getDibInfo: _dataSize: %d", _dataSize);

	if (!_dataSize) {
		warning("Texture::getDibInfo(): Empty data size");
		return;
	}

	if (_dataSize != off) {
		warning("Uneven data size: 0x%x", _dataSize);
	}

	if (!_data) {
		warning("Texture::getDibInfo: data is empty <%s>", transCyrillic(_memfilename.toString()));

		MemoryObject::load();

		if (!_data)
			error("Texture::getDibInfo: error loading object #%d", _cnum);
	}

	Common::MemoryReadStream *s = new Common::MemoryReadStream(_data + off - 32, 32);
	_bitmap->load(s);
	delete s;

	// the pictures of the 8 bit screen are copied from the file data
	if (!g_ngi->usesScreen8() && !g_ngi->usesEngine2000())
		_bitmap->decode(_data, _paletteData.size ? _paletteData : *g_ngi->_globalPalette);

	// FlipVerticalRle (418080) goes by biSizeImage: the padding before the header is left out
	int size = off - 32;

	if ((g_ngi->usesScreen8() || g_ngi->usesEngine2000()) && _bitmap->_dataSize > 0 && _bitmap->_dataSize < size)
		size = _bitmap->_dataSize;

	if (g_ngi->usesScreen16() || g_ngi->usesScreen8() || g_ngi->usesEngine2000())
		_bitmap->setDib(_data, size);
}

const Bitmap *Texture::getPixelData() {
	if (!_bitmap)
		init();

	return _bitmap.get();
}

void Texture::render(int x, int y, int style, int angle) {
	// Texture_render (43EBF0): the own position stands in for -1
	int x1 = g_ngi->_gameVersion < 201501 ? _x : x;
	int y1 = g_ngi->_gameVersion < 201501 ? _y : y;

	debugC(7, kDebugDrawing, "Texture::render(%d, %d, %d, %d) (%s)", x, y, style, angle, transCyrillic(_memfilename.toString()));

	if (x != -1)
		x1 = x;

	if (y != -1)
		y1 = y;

	if (!_bitmap)
		init();

	if (!_bitmap)
		return;

	if ((_alpha & 0xff) < 0xff) {
		debugC(7, kDebugDrawing, "Texture:draw: alpha = %0x", _alpha);
	}

	const Palette *pal;
	if (_paletteData.size) {
		pal = &_paletteData;
	} else {
		//warning("Texture:draw: using global palette");
		pal = g_ngi->_globalPalette;
	}

	// Texture_render (439040) of pilot7 knows the style 1 only
	if (style == 2 && g_ngi->usesScreen16())
		style = 0;

	switch (style) {
	case 1: {
		// Texture_render (42AA20, 422C20): the flipped copy is made and dropped, nothing is drawn
		if (g_ngi->usesEngine2005())
			break;

		//flip
		const Dims dims = getDimensions();
		Bitmap *flipped = _bitmap->flipVertical();

		// Texture_draw (40C290, 199705): the turned over picture is not shaded
		if (g_ngi->usesEngine1997())
			flipped->putDib(x1, y1 + 20 + dims.y, *pal, _alpha);
		else
			flipped->drawShaded(1, x1, y1 + 30 + dims.y, *pal, _alpha);

		delete flipped;
		break;
	}
	case 2:
		//vrtSetFadeRatio(g_vrtDrawHandle, 0.34999999);
		//vrtSetFadeTable(g_vrtDrawHandle, &unk_477F88, 1.0, 1000.0, 0, 0);
		_bitmap->drawShaded(2, x1, y1, *pal, _alpha);
		//vrtSetFadeRatio(g_vrtDrawHandle, 0.0);
		//vrtSetFadeTable(g_vrtDrawHandle, &unk_477F90, 1.0, 1000.0, 0, 0);
		break;
	default:
		if (angle)
			renderRotate(x1, y1, angle);
		else {
			_bitmap->putDib(x1, y1, *pal, _alpha);
		}
	}

	if (g_ngi->usesScreen16() && _overlayAlpha)
		drawOverlay(x1, y1, false);
}

// Texture_render (439040): the second picture, made when first drawn, in blend mode 1
void Texture::drawOverlay(int x, int y, bool mirrored) {
	if (!_convertedBitmap)
		_convertedBitmap.reset(getPixelData()->convertTo16Bit565(_overlayColor));

	if (!_convertedBitmap)
		return;

	Common::ScopedPtr<Bitmap> reversed(_convertedBitmap->reverseImage(mirrored));

	reversed->putDib16(x, y, _paletteData, _overlayAlpha & 0xFF, true);
}

// the angle is never set: Windows only, AniObject::_encodedRotation stays 0
void Texture::renderRotate(int, int, int) {
}

void Texture::displayPicture() {
	if (g_ngi->shouldQuit())
		return;

	getData();
	init();

	if (!_dataSize)
		return;

	g_ngi->_backgroundSurface.fillRect(Common::Rect(0, 0, 800, 600), 0);
	g_ngi->presentRect(0, 0, 800, 600);

	render(0, 0, 0, 0);

	g_ngi->updateEvents();
	g_ngi->_system->delayMillis(10);
	g_ngi->_system->updateScreen();

	while (!g_ngi->shouldQuit()) {
		g_ngi->updateEvents();
		g_ngi->_system->delayMillis(10);
		g_ngi->_system->updateScreen();

		if (g_ngi->_keyState == ' ') {
			g_ngi->_keyState = Common::KEYCODE_INVALID;
			break;
		}
	}
}

void Texture::setPaletteData(const Palette &pal) {
	if (pal.size) {
		_paletteData.copy(pal);
	} else {
		_paletteData.size = 0;
	}
}

void Texture::copyMemoryObject2(Texture &src) {
	if (_width == src._width && _height == src._height) {
		// the default Texture of the exe (43E2B0) owns a MemoryObject2 already
		if (!_memoryObject2 && src._memoryObject2 && g_ngi->_gameVersion < 200408)
			_memoryObject2.reset(new MemoryObject2);

		if (src._memoryObject2 && src._memoryObject2->_rows && _memoryObject2) {
			// Texture_copyMemoryObject2 (442E60): the data of the source
			byte *data = src._memoryObject2->loadData();
			_memoryObject2->copyData(data, src._memoryObject2->_dataSize);
			setAOIDs();
		}
	}
}

bool Texture::isPointInside(int x, int y) {
	if (x >= _x) {
		if (y >= _y && x < _x + _width && y < _y + _height)
			return true;
	}
	return false;
}

// CTexture::GetColor (11B456)
uint32 Texture::getColor(uint x, uint y) const {
	if (!_hitFlag || x >= static_cast<uint>(_width) || y >= static_cast<uint>(_height) || !_bitmap || !_bitmap->_surface)
		return 0;
	const Graphics::ManagedSurface &surface = *_bitmap->_surface;
	const uint32 color = surface.getPixel(x, y);
	if (surface.hasTransparentColor() && color == surface.getTransparentColor())
		return 0;
	uint8 a;
	uint8 r;
	uint8 g;
	uint8 b;
	surface.format.colorToARGB(color, a, r, g, b);
	return (static_cast<uint32>(a) << 24) | (static_cast<uint32>(r) << 16) | (static_cast<uint32>(g) << 8) | b;
}

// CTexture::GetColor (11B528)
uint32 Texture::getColor(float x, float y) const {
	return getColor(static_cast<uint>(static_cast<int>(x + (x < 0.0f ? -0.5f : 0.5f))), static_cast<uint>(static_cast<int>(y + (y < 0.0f ? -0.5f : 0.5f))));
}

// CTexture::Hit (11B480)
bool Texture::hitAlpha(float x, float y, uint minAlpha) const {
	if (!_hitFlag)
		return false;
	return (getColor(x, y) >> 24) >= minAlpha;
}

bool Texture::hit(int x, int y, int minAlpha) {
	// Texture_isPixelOpaqueAtPos (42AD70): the hit of the 200502 builds
	if (g_ngi->usesEngine2005())
		return isPixelOpaqueAtPos(x, y);

	if (x < _x || y < _y || x >= _x + _width || y >= _y + _height)
		return false;

	if (g_ngi->usesXMLProject()) {
		if (!_bitmap || !_bitmap->_surface)
			return false;
		const Graphics::ManagedSurface &surface = *_bitmap->_surface;
		const uint32 color = surface.getPixel(x - _x, y - _y);
		if (surface.hasTransparentColor() && color == surface.getTransparentColor())
			return false;
		if (!surface.format.aBits())
			return true;
		const uint32 alpha = (color >> surface.format.aShift) & surface.format.aMax();
		// CTexture::Hit compares the 8 bit alpha with the threshold
		return minAlpha > 0 ? alpha * 255 / surface.format.aMax() >= static_cast<uint32>(minAlpha) : alpha != 0;
	}

	if (!_bitmap)
		init();

	_bitmap->_x = _x;
	_bitmap->_y = _y;

	return _bitmap->isPixelHitAtPos(x, y);
}

int Texture::getColor(int x, int y) {
	return getPixelAtPosEx(x / g_ngi->_pictureScale, y / g_ngi->_pictureScale);

	return false;
}

int Texture::getPixelAtPosEx(int x, int y) {
	// Texture_getPixelAtPosEx (42AC50, 200502): returns 0
	if (g_ngi->usesEngine2005())
		return 0;

	if (x < 0 || y < 0)
		return 0;

	// Texture_getPixelAtPosEx (439240, 200408; 43EE80, 200311): the 16 bit pixel of the column x
	if (g_ngi->_gameVersion < 201501) {
		if (g_ngi->usesEngine1997())
			getDimensions();

		if (x < gridCells(_width) && y < gridCells(_height) &&
				_memoryObject2 != nullptr && _memoryObject2->_rows != nullptr)
			return READ_LE_UINT16(_memoryObject2->_rows[x] + 2 * y);

		return 0;
	}

	// TODO: It looks like this doesn't really work.
	if (x < (g_ngi->_pictureScale + _width - 1) / g_ngi->_pictureScale &&
			y < (g_ngi->_pictureScale + _height - 1) / g_ngi->_pictureScale &&
			_memoryObject2 != nullptr && _memoryObject2->_rows != nullptr)
		return _memoryObject2->_rows[x][2 * y];

	return 0;
}

Bitmap::Bitmap() {
	_x = 0;
	_y = 0;
	_width = 0;
	_height = 0;
	_type = 0;
	_dataSize = 0;
	_flags = 0;
	_flipping = Graphics::FLIP_NONE;
	_surface = nullptr;
	_mask = nullptr;
}

Bitmap::Bitmap(const Bitmap &src) {
	_x = src._x;
	_y = src._y;
	_flags = src._flags;
	_dataSize = src._dataSize;
	_type = src._type;
	_width = src._width;
	_height = src._height;
	_flipping = src._flipping;
	_argbRle = src._argbRle;
	_dib = src._dib;
	_surface = nullptr;
	_mask = nullptr;
	if (src._surface) {
		_surface = new Graphics::ManagedSurface();
		_surface->copyFrom(*src._surface);
	}
	if (src._mask) {
		_mask = new Graphics::ManagedSurface();
		_mask->copyFrom(*src._mask);
	}
}

Bitmap::~Bitmap() {
	if (_surface) {
		_surface->free();
		delete _surface;
	}
	if (_mask) {
		_mask->free();
		delete _mask;
	}
}

void Bitmap::load(Common::ReadStream *s) {
	debugC(5, kDebugLoading, "Bitmap::load()");

	_x = s->readSint32LE();
	_y = s->readSint32LE();
	_width = s->readUint32LE();
	_height = s->readUint32LE();
	s->readUint32LE(); // pixels
	_type = s->readUint32LE();
	_dataSize = s->readUint32LE();
	_flags = s->readUint32LE();

	debugC(8, kDebugLoading, "Bitmap: x: %d y: %d w: %d h: %d dataSize: 0x%x", _x, _y, _width, _height, _dataSize);
	debugC(8, kDebugLoading, "Bitmap: type: %s (0x%04x) flags: 0x%x", Common::tag2string(_type).c_str(), _type, _flags);
}

bool Bitmap::isPixelHitAtPos(int x, int y) {
	if (x < _x || x >= _width + _x || y < _y || y >= _y + _height)
		return false;

	if (!_surface)
		return false;

	if (_mask)
		return (*((uint8 *)_mask->getBasePtr(x - _x, y - _y)) != 0);

	if (_surface->hasTransparentColor())
		return _surface->getPixel(x - _x, y - _y) != _surface->getTransparentColor();

	return true;
}

void Bitmap::decode(byte *pixels, const Palette &palette) {
	// the header of a picture without pixels (lostpilots: a scene without a background)
	if (_type == 0)
		return;

	if (_type == MKTAG('R', 'B', '\0', '\0'))
		putDibRB(pixels, palette);
	else if (_type == MKTAG('C', 'B', 0x80, 0x08) || _type == MKTAG('C', 'B', 0x88, 0x88) || _type == MKTAG('C', 'B', 0x08, 0x88))
		decodeArgb(pixels);
	else
		putDibCB(pixels, palette);
}

// the DIB for vrtPutDib16: the bytes before the 32 byte header
void Bitmap::setDib(const byte *pixels, int size) {
	_dib.reset(new Common::Array<byte>());
	_dib->resize(size);
	memcpy(_dib->data(), pixels, size);
}

namespace {

// color_rgb32ToRgb565 (430A30)
uint32 colorRgb32ToRgb565(uint32 color) {
	return ((color & 0xF8) | (((color & 0xFC00) | ((color >> 3) & 0x1F0000)) >> 2)) >> 3;
}

// pictureLL_decompressRle (430D30): the RB stream as rows of bytes, gaps get the key
bool decompressRle(const Bitmap &bitmap, const byte *data, int size, Common::Array<byte> &rows, int stride) {
	if (bitmap._type != static_cast<int>(MKTAG('R', 'B', 0, 0))) {
		warning("Not RLE format");
		return false;
	}

	const int height = bitmap._height;
	const byte key = bitmap._flags & 0xFF;

	rows.resize(stride * 4 * ((height + 3) / 4));

	int pos = 0;
	int col = 0;
	int row = 0;

	// the stores are cut to the buffer and the reads to the stream (crash guard)
	auto fill = [&](int start, int count, byte color) {
		for (int i = 0; i < count; i++) {
			if (start + i >= 0 && start + i < static_cast<int>(rows.size()))
				rows[start + i] = color;
		}
	};

	auto next = [&]() -> int {
		if (pos >= size)
			return -1;

		return data[pos++];
	};

	for (;;) {
		const int count = next();

		if (count < 0)
			break;

		if (count) {
			const int color = next();

			if (color < 0)
				break;

			fill(row * stride + col, count, color);
			col += count;
			continue;
		}

		const int command = next();

		if (command < 0 || command == 1)
			break;

		if (command == 0) {
			if (col < stride)
				fill(row * stride + col, stride - col, key);

			col = 0;
			row++;
		} else if (command == 2) {
			const int dx = next();
			const int dy = next();

			if (dx < 0 || dy < 0)
				break;

			if (dy) {
				int offset = row * stride;

				row += dy;

				for (int i = 0; i < dy; i++) {
					if (col < stride)
						fill(offset + col, stride - col, key);

					col = 0;
					offset += stride;
				}
			}

			if (dx) {
				fill(row * stride + col, dx, key);
				col += dx;
			}
		} else {
			for (int i = 0; i < command; i++) {
				const int color = next();

				if (color < 0)
					break;

				fill(row * stride + col, 1, color);
				col++;
			}

			if (pos & 1)
				pos++;
		}
	}

	if (row < height) {
		int offset = row * stride;

		do {
			if (col < stride)
				fill(offset + col, stride - col, key);

			col = 0;
			row++;
			offset += stride;
		} while (row < height);
	}

	return true;
}

} // End of anonymous namespace

// Bitmap_getPixelAt (438E40): the picture as 8 bit rows of the stride 4 * ((w + 3) / 4)
uint32 Bitmap::getPixelAt(int x, int y) const {
	const int stride = 4 * ((_width + 3) / 4);

	if (_type & 0x43420000) {
		const int offset = x + y * stride;

		return offset >= 0 && offset < static_cast<int>(_dib->size()) ? ngiGetPalettePointer()[(*_dib)[offset]] : 0;
	}

	if (_type & 0x43420565)
		return 0;

	const int offset = 2 * (x + y * stride);

	return offset >= 0 && offset + 1 < static_cast<int>(_dib->size()) ? READ_LE_UINT16(_dib->data() + offset) : 0;
}

// Bitmap_convertTo16Bit565 (438EA0): color where the pixel is not the key, 0 elsewhere
Bitmap *Bitmap::convertTo16Bit565(uint32 color) const {
	if (!_dib)
		return nullptr;

	const Bitmap *source = this;
	Bitmap decoded;

	// the test is a mask: every RB and CB picture goes through the decompression
	if (_type & 0x52420000) {
		const int stride = 4 * ((_width + 3) / 4);

		decoded._width = _width;
		decoded._height = _height;
		decoded._type = MKTAG('C', 'B', 0, 0);
		decoded._flags = (_flags & 0xFF) | 0x1000000;
		decoded._dib.reset(new Common::Array<byte>());

		if (!decompressRle(*this, _dib->data(), _dib->size(), *decoded._dib, stride))
			return nullptr;

		source = &decoded;
	}

	uint32 key;

	if (source->_type & 0x43420000)
		key = source->_dib->empty() ? 0 : ngiGetPalettePointer()[(*source->_dib)[0]] & 0xFFFF;
	else if (source->_type & 0x43420565)
		key = 0;
	else
		return nullptr;

	// rows are padded to 4 bytes
	const int stride = 4 * ((_width + 1) / 2);

	uint32 pixel565 = colorRgb32ToRgb565(color);

	if (!pixel565)
		pixel565 = 0x821;

	Bitmap *result = new Bitmap();

	result->_width = _width;
	result->_height = _height;
	result->_type = MKTAG('C', 'B', 5, 0x65);
	result->_flags = 0x1000000;
	result->_dataSize = stride * _height;
	result->_dib.reset(new Common::Array<byte>());
	result->_dib->resize(stride * _height);

	for (int y = 0; y < _height; y++) {
		for (int x = 0; x < _width; x++)
			WRITE_LE_UINT16(result->_dib->data() + y * stride + 2 * x, source->getPixelAt(x, y) != key ? pixel565 : 0);
	}

	return result;
}

// putDib (430CC0) and vrtPutDib of the 16 bit virtual screen (Ngi32 10006340)
void Bitmap::putDib16(int x, int y, const Palette &palette, byte alpha, bool blend) const {
	if (!_dib || !_width || !_height || (_flipping & Graphics::FLIP_V))
		return;

	// Texture_render (439040): the palette of the picture or the scene, for the pictures that use it
	if (palette.size && (_type == MKTAG('R', 'B', 0, 0) || _type == MKTAG('C', 'B', 0, 0)))
		ngiSetPalettePointer(palette.pal);

	Dib16 dib;

	dib._x = x - g_ngi->_sceneRect.left;
	dib._y = y - g_ngi->_sceneRect.top;
	dib._width = _width;
	dib._height = _height;
	dib._data = _dib->data();
	dib._size = _dib->size();
	dib._type = _type;
	dib._flags = _flags;

	Common::Array<byte> mirrored;

	// Bitmap_reverseImage (431440)
	if (_flipping & Graphics::FLIP_H) {
		static bool warned = false;

		if (!warned) {
			warning("STUB/untested: Ngi32 16 bit mirrored DIB");
			warned = true;
		}

		ngiReverseDib(dib, dib._size, mirrored);

		dib._data = mirrored.data();
		dib._size = mirrored.size();
	}

	const Common::Rect area = vrtPutDib16(g_ngi->_backgroundSurface, dib, blend, alpha);

	if (!area.isEmpty())
		g_ngi->presentRect(area.left, area.top, area.width(), area.height());
}

// putDib of the 8 bit virtual screen (Ngi32 of 199705), the screen is shown by the module
void Bitmap::putDib8(int x, int y, int keyColor, const byte *shadeTable) const {
	putDib8To(g_ngi->_backgroundSurface, x - g_ngi->_sceneRect.left, y - g_ngi->_sceneRect.top, keyColor, shadeTable);
}

void Bitmap::putDib8To(Graphics::ManagedSurface &surface, int x, int y, int keyColor, const byte *shadeTable) const {
	if (!_dib || !_width || !_height)
		return;

	Dib16 dib;

	dib._x = x;
	dib._y = y;
	dib._width = _width;
	dib._height = _height;
	dib._data = _dib->data();
	dib._size = _dib->size();
	dib._type = _type;
	dib._flags = _flags;

	Common::Array<byte> mirrored;
	Common::Array<byte> flipped;

	// Bitmap_reverseImage (417DF0, 417F10)
	if (_flipping & Graphics::FLIP_H) {
		ngiReverseDib(dib, dib._size, mirrored);

		dib._data = mirrored.data();
		dib._size = mirrored.size();
	}

	// FlipVerticalCmp (4181A0), FlipVerticalRle (418080)
	if (_flipping & Graphics::FLIP_V) {
		ngiFlipDibVertical(dib, flipped);

		dib._data = flipped.data();
		dib._size = flipped.size();
	}

	if (shadeTable)
		vrtPutShadedDib8(surface, dib, shadeTable);
	else
		vrtPutDib8(surface, dib, keyColor);
}

void Bitmap::putDib(int x, int y, const Palette &palette, byte alpha) {
	debugC(7, kDebugDrawing, "Bitmap::putDib(%d, %d)", x, y);

	// PutImage (416E80): vrtPutDib (10007AE0) skips the key colour of a picture that has one
	if (g_ngi->usesScreen8()) {
		putDib8(x, y, (_flags & 0x1000000) ? static_cast<int>(_flags & 0xFF) : -1);
		return;
	}

	if (g_ngi->usesScreen16()) {
		putDib16(x, y, palette, alpha, alpha != 0xFF);
		return;
	}

	int x1 = x - g_ngi->_sceneRect.left;
	int y1 = y - g_ngi->_sceneRect.top;

	if (!_width || !_height || !_surface)
		return;

	// Common::Rect holds 16 bits: a position that cannot be on the screen is not drawn
	if (x < -10000 || x > 10000 || y < -10000 || y > 10000)
		return;

	Common::Rect sub(0, 0, _width, _height);
	sub.translate(x, y);

	// putDib (43B2B0): the DLL clips to the whole screen, the scene rectangle (799, 599) is inclusive
	if (g_ngi->_game->usesVrtPutDib()) {
		const Common::Rect &view = g_ngi->_sceneRect;

		sub.clip(Common::Rect(view.left, view.top, view.left + g_ngi->_backgroundSurface.w, view.top + g_ngi->_backgroundSurface.h));
	} else {
		sub.clip(g_ngi->_sceneRect);
	}

	sub.translate(-x, -y);

	if (sub.isEmpty())
		return;

	if (x1 < 0)
		x1 = 0;

	if (y1 < 0)
		y1 = 0;

	// vrtPutDib of Ngi32 (200502): the 32 bit pictures with the arithmetic of the DLL
	if (g_ngi->_game->usesVrtPutDib() && vrtPutDib(g_ngi->_backgroundSurface, *this, sub, x1, y1, alpha)) {
		g_ngi->presentRect(x1, y1, sub.width(), sub.height());
		return;
	}

	if (_mask)
		g_ngi->_backgroundSurface.maskBlitFrom(*_surface, *_mask, sub, Common::Point(x1, y1), _flipping, false, alpha);
	else
		g_ngi->_backgroundSurface.simpleBlitFrom(*_surface, sub, Common::Point(x1, y1), _flipping, g_ngi->usesEngine2005() && _type != MKTAG('C', 'B', 0x08, 0x88) && _surface->format.aBits() > 0, alpha);
	g_ngi->presentRect(x1, y1, sub.width(), sub.height());
}

void Bitmap::putDibRB(byte *pixels, const Palette &palette) {
	int endy;
	int x;
	int start1;
	int fillLen;
	uint16 pixel;
	int y;
	uint16 *srcPtr2;
	uint16 *srcPtr;

	if (!palette.size) {
		debugC(2, kDebugDrawing, "Bitmap::putDibRB(): Both global and local palettes are empty");
		return;
	}

	_surface = new Graphics::ManagedSurface();
	_surface->create(_width, _height, Graphics::PixelFormat::createFormatCLUT8());
	_mask = new Graphics::ManagedSurface();
	_mask->create(_width, _height, Graphics::PixelFormat::createFormatCLUT8());

	convertPalette(palette);

	debugC(8, kDebugDrawing, "Bitmap::putDibRB()");

	endy = _height - 1;

	int startx = 0;
	int starty = 0;

	y = endy;

	srcPtr = (uint16 *)pixels;

	bool breakup = false;
	for (y = endy; y >= starty && !breakup; y--) {
		x = startx;

		while ((pixel = FROM_LE_16(*srcPtr++)) != 0) {
			if (pixel == 0x100) {
				breakup = true;
				break;
			}

			while (pixel == 0x200 && y >= starty) {
				uint16 value = FROM_LE_16(*srcPtr++);

				x += (byte)(value & 0xff);
				y -= (byte)((value >> 8) & 0xff);

				pixel = FROM_LE_16(*srcPtr++);
			}

			if (y < starty || pixel == 0)
				break;

			start1 = x;
			fillLen = (byte)(pixel & 0xff);

			if (fillLen) {
				x += fillLen;

				if (start1 < 0) {
					fillLen += start1;

					if (fillLen > 0)
						start1 = 0;
				}

				if (fillLen > 0 || start1 >= 0) {
					if (x <= _width + 1 || (fillLen += _width - x + 1, fillLen > 0)) {
						if (y <= endy) {
							uint8 *curDestPtr = (uint8 *)_surface->getBasePtr(start1, y);
							uint8 *curMaskPtr = (uint8 *)_mask->getBasePtr(start1, y);
							fillLen = MIN(_width - start1, fillLen);
							colorFill(curDestPtr, curMaskPtr, (pixel >> 8) & 0xff, fillLen);
						}
					}
				}
			} else {
				fillLen = (pixel >> 8) & 0xff;
				srcPtr2 = srcPtr;
				x += fillLen;
				srcPtr += (fillLen + 1) >> 1;

				if (start1 < 0) {
					fillLen += start1;
					if (fillLen > 0) {
						srcPtr2 = (uint16 *)((byte *)srcPtr2 - start1);
						start1 = 0;
					}
				}

				if (x > _width) {
					fillLen += _width - x;
					if (fillLen <= 0)
						continue;
				}

				if (y <= endy) {
					uint8 *curDestPtr = (uint8 *)_surface->getBasePtr(start1, y);
					uint8 *curMaskPtr = (uint8 *)_mask->getBasePtr(start1, y);
					fillLen = MIN(_width - start1, fillLen);
					paletteFill(curDestPtr, curMaskPtr, (byte *)srcPtr2, fillLen);
				}
			}
		}
	}
}

void Bitmap::putDibCB(byte *pixels, const Palette &palette) {
	int endx;
	int endy;
	int bpp;
	uint pitch;
	bool cb05_format;

	endx = _width - 1;
	endy = _height - 1;

	cb05_format = (_type == MKTAG('C', 'B', '\05', 'e'));

	if (!palette.size && !cb05_format)
		error("Bitmap::putDibCB(): Both global and local palettes are empty");

	bpp = cb05_format ? 2 : 1;
	pitch = (bpp * _width + 3) & 0xFFFFFFFC;

	byte *srcPtr = &pixels[pitch * endy];

	if (endy < _height)
		srcPtr = &pixels[pitch * (_height - 1)];

	int starty = 0;
	int startx = 0;

	if (cb05_format) {
		_surface = new Graphics::ManagedSurface();
		_surface->create(_width, _height, Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0));

		if (_flags & 0x1000000)
			_surface->setTransparentColor(0);

		for (int y = starty; y <= endy; srcPtr -= pitch, y++) {
			uint16 *curDestPtr = (uint16 *)_surface->getBasePtr(startx, y);
			copier16(curDestPtr, srcPtr, endx - startx + 1);
		}

		// Converting from true colour is slow compared to converting
		// from paletted surfaces, so we do this up-front.
		_surface->convertToInPlace(g_system->getScreenFormat());
	} else {
		_surface = new Graphics::ManagedSurface();
		_surface->create(_width, _height, Graphics::PixelFormat::createFormatCLUT8());

		if (_flags & 0x1000000)
			_surface->setTransparentColor(_flags & 0xff);
		convertPalette(palette);

		for (int y = starty; y <= endy; srcPtr -= pitch, y++) {
			uint8 *curDestPtr = (uint8 *)_surface->getBasePtr(startx, y);
			copier8(curDestPtr, srcPtr, endx - startx + 1);
		}
	}
}

void Bitmap::convertPalette(const Palette &palette) {
	constexpr Graphics::PixelFormat format(2, 5, 6, 5, 0, 11, 5, 0, 0);

	for (uint i = 0; i < palette.size; i++) {
		byte col[3];
		format.colorToRGB(palette.pal[i] & 0xffff, col[0], col[1], col[2]);
		_surface->setPalette(col, i, 1);
	}
}

void Bitmap::colorFill(uint8 *dest, uint8 *mask, byte color, int len) {
#if 0
	if (blendMode) {
		if (blendMode != 1)
			error("vrtPutDib : RLE Fill : Invalid alpha blend mode");

		colorFill = ptralphaFillColor16bit;
	} else {
		colorFill = ptrfillColor16bit;
	}
#endif
	for (int i = 0; i < len; i++) {
		*dest++ = color;
		*mask++ = 0xff;
	}
}

void Bitmap::paletteFill(uint8 *dest, uint8 *mask, byte *src, int len) {
#if 0
	if (blendMode) {
		if (blendMode != 1)
			error("vrtPutDib : RLE Fill : Invalid alpha blend mode");

		paletteFill = ptrcopierWithPaletteAlpha;
	} else {
		paletteFill = ptrcopierWithPalette;
	}
#endif

	for (int i = 0; i < len; i++) {
		*dest++ = *src++;
		*mask++ = 0xff;
	}
}

void Bitmap::copier8(uint8 *dest, byte *src, int len) {
#if 0
	if (blendMode) {
		if (blendMode == 1) {
			copier = ptrcopierWithPaletteAlpha;
		} else {
			copier = 0;
		}
	} else {
		copier = ptrcopierWithPalette;
	}
#endif

	for (int i = 0; i < len; i++) {
		*dest++ = *src++;
	}
}

void Bitmap::copier16(uint16 *dest, byte *src, int len) {
#if 0
	if (blendMode) {
		if (blendMode == 1) {
			copier = ptrcopier16bitAlpha;
		} else {
			copier = 0;
		}
	} else {
		copier = ptrcopier16bit;
	}
#endif

	int16 *src16 = (int16 *)src;

	for (int i = 0; i < len; i++) {
		*dest++ = READ_LE_UINT16(src16++);
	}
}

Bitmap *Bitmap::reverseImage(bool flip) const {
	Bitmap *b = new Bitmap(*this);

	if (flip)
		b->_flipping ^= Graphics::FLIP_H;

	return b;
}

Bitmap *Bitmap::flipVertical() const {
	Bitmap *b = new Bitmap(*this);

	b->_flipping ^= Graphics::FLIP_V;

	return b;
}

void Bitmap::drawShaded(int type, int x, int y, const Palette &palette, int alpha) {
	// Bitmap_drawShaded (431060) of pilot7 returns without drawing
	if (g_ngi->usesScreen16())
		return;

	// Bitmap_drawShaded (431060) of the 2004 engine draws nothing for the flipped shadow (type 1)
	if (type == 1 && g_ngi->usesEngine2004())
		return;

	if (alpha != 255)
		warning("STUB: Bitmap::drawShaded(%d, %d, %d, %d)", type, x, y, alpha);

	putDib(x, y, palette, alpha);
}

// the angle is never set: Windows only, AniObject::_encodedRotation stays 0
void Bitmap::drawRotated(int x, int y, int, const Palette &palette, int alpha) {
	// Bitmap_drawRotated (431090) of pilot7 is empty
	if (g_ngi->usesScreen16())
		return;

	putDib(x, y, palette, alpha);
}

bool BigPicture::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "BigPicture::load()");
	Texture::load(file);

	return true;
}

void BigPicture::render(int x, int y, int style, int angle) {
	if (!_bitmap)
		init();

	if (_bitmap) {
		// BigPicture_draw (40CAC0) of 199705 draws the picture as it is, with its key
		if (!g_ngi->usesScreen8())
			_bitmap->_flags &= 0xFEFFFFFF;

		int nx = _x;
		int ny = _y;

		if (x != -1)
			nx = x;

		if (y != -1)
			ny = y;

		_bitmap->putDib(nx, ny, Palette(), _alpha);
	}
}

Shadows::Shadows() {
	_staticAniObjectId = 0;
	_movementId = 0;
	_sceneId = 0;
}

bool Shadows::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Shadows::load()");
	_sceneId = file.readUint32LE();
	_staticAniObjectId = file.readUint32LE();
	_movementId = file.readUint32LE();

	return true;
}

void Shadows::init() {
	Scene *scene = g_ngi->findScene(_sceneId);

	AniObject *st;
	Movement *mov;

	if (scene && (st = scene->findAniObjectByCopy(_staticAniObjectId)) != nullptr
		&& ((mov = st->getMovement(_movementId)) != nullptr))
		fillData(mov);
}

void Shadows::fillData(Movement *mov) {
	uint num;

	if (mov->_currMovement)
		num = mov->_currMovement->_phases.size();
	else
		num = mov->_phases.size();

	_items.clear();
	_items.resize(num);

	_items[0].dynPhase = mov->_prevStatic;
	Dims dims = _items[0].dynPhase->getDimensions();
	_items[0].width = dims.x;
	_items[0].height = dims.y;

	for (uint i = 1; i < num; i++) {
		_items[i].dynPhase = mov->getPhase(i - 1);
		dims = _items[i].dynPhase->getDimensions();
		_items[i].width = dims.x;
		_items[i].height = dims.y;
	}
}

Phase *Shadows::findSize(int width, int height) {
	int idx = 0;
	int min = 1000;

	if (!_items.size())
		return nullptr;

	for (uint i = 0; i < _items.size(); i++) {
		int w = abs(width - _items[i].width);
		if (w < min) {
			min = w;
			idx = i;
		}
	}
	return _items[idx].dynPhase;
}

void NGIEngine::drawAlphaRectangle(int x1, int y1, int x2, int y2, int alpha) {
	// TODO: Let the backend handle this?
	const Graphics::PixelFormat &format = g_ngi->_backgroundSurface.format;

	for (int y = y1; y < y2; y++) {
		for (int x = x1; x < x2; x++) {
			uint32 color = g_ngi->_backgroundSurface.getPixel(x, y);

			uint8 a, r, g, b;
			format.colorToARGB(color, a, r, g, b);
			r = (r * alpha) / 0xff;
			g = (g * alpha) / 0xff;
			b = (b * alpha) / 0xff;
			color = format.ARGBToColor(a, r, g, b);

			g_ngi->_backgroundSurface.setPixel(x, y, color);
		}
	}
}

void NGIEngine::sceneFade(Scene *sc, bool direction) {
	// sceneFade (403DC0): pilot7 fades in 26 passes of 10
	const int step = _game->sceneFadeStep();

	for (int dim = 0; dim < 255; dim += step) {
		int ticks = g_ngi->_system->getMillis();
		sc->render();

		// a black rectangle in blend mode 1 over the scene (vrtRectangle 10005980)
		if (usesScreen16()) {
			const Common::Rect area = vrtRectangle16(g_ngi->_backgroundSurface, 0, 0, 0, _backgroundSurface.w, _backgroundSurface.h, true, direction ? 255 - dim : dim);

			g_ngi->presentRect(area.left, area.top, area.width(), area.height());
		} else {
			drawAlphaRectangle(0, 0, g_ngi->_backgroundSurface.w, g_ngi->_backgroundSurface.h, direction ? dim : 255 - dim);
			g_ngi->presentRect(0, 0, g_ngi->gameWidth(), g_ngi->gameHeight());
		}

		g_ngi->_system->updateScreen();
		ticks = g_ngi->_system->getMillis() - ticks;

		if (ticks < 42)
			g_ngi->_system->delayMillis(42 - ticks);
	}
}

} // End of namespace NGI
