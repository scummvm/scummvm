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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// the length that FloatPoint_normalize leaves behind (516060)
double g_vectorLength = 0.0;

// ---- the serialization layer ----

// Serializable_memberName (450CE0)
const char *Serializable_memberName(const char *name) {
	static char buffer[256];

	if (name[0] != 'm' || name[1] != '_')
		Common::strlcpy(buffer, name, sizeof(buffer));
	else
		Common::strlcpy(buffer, name + 2, sizeof(buffer));

	return buffer;
}

// Serializable_className (450D50)
const char *Serializable_className(const char *name) {
	static char buffer[256];

	if (name[0] == 'C')
		Common::strlcpy(buffer, name + 1, sizeof(buffer));
	else
		Common::strlcpy(buffer, name, sizeof(buffer));

	for (char *p = buffer; *p; p++)
		*p = toupper(static_cast<unsigned char>(*p));

	return buffer;
}

// Serializable_findRuntimeClass (450DB0)
static const ClassInfo *Serializable_findRuntimeClass(const char *nodeName) {
	for (int i = 0; i < g_extraClassCount; i++) {
		const ClassInfo *info = &g_extraClassInfos[i];

		if (!strcmp(nodeName, Serializable_className(info->name)))
			return info;
	}

	for (int i = 0; i < kClassCount; i++) {
		const ClassInfo *info = &g_classInfos[i];

		if (!strcmp(nodeName, Serializable_className(info->name)))
			return info;
	}

	return nullptr;
}

// Serializable_createByName (450EA0)
CSerializable *Serializable_createByName(const char *nodeName) {
	const ClassInfo *info = Serializable_findRuntimeClass(nodeName);

	if (!info)
		return nullptr;

	return info->create();
}

// isKindOf (451140); guard: a null object is of no class
bool isKindOf(const CSerializable *object, const char *className) {
	if (!object)
		return false;

	const ClassInfo *info = object->getRuntimeClass();

	while (info) {
		if (!strcmp(info->name, className))
			return true;

		info = info->base ? findClassInfo(info->base) : nullptr;
	}

	return false;
}

// GameVar_findSubVarByAttrString (415C90): the class name argument of the original is not used
GameVar *Serializable_findMember(GameVar *node, const char *member) {
	return Popovich::GameVar_findSubVarByAttrString(node, "sName", Serializable_memberName(member));
}

// the event of a node: ExCommand_initFromXml (418BD0) when the member is there
void loadEvent(GameVar *node, const char *member, Command *event) {
	GameVar *eventNode = Serializable_findMember(node, member);

	if (eventNode)
		ExCommand_initFromXml(event, eventNode);
}

void Serializable_loadMember(GameVar *node, const char *member, CSerializable *object, int flag) {
	GameVar *sub = Serializable_findMember(node, member);

	if (sub)
		object->serialize(sub, 0, flag);
}

void Serializable_loadArray(GameVar *node, const char *member, Common::Array<CSerializable *> &array, int flag) {
	GameVar *arrayNode = Serializable_findMember(node, member);

	if (!arrayNode)
		return;

	for (GameVar *child = arrayNode->_subVars; child; child = child->_nextVarObj) {
		CSerializable *object = Serializable_createByName(child->_varName.c_str());

		// guard: the original calls the slot of a null object
		if (!object) {
			warning("Lostpilots: no class for the node %s", child->_varName.c_str());
			continue;
		}

		object->serialize(child, 0, flag);
		array.push_back(object);
	}
}

int Serializable_getInt(GameVar *node, const char *member) {
	return Popovich::GameVar_getAttrInt(node, Serializable_memberName(member));
}

// GameVar_getAttrAsFloat (415F30)
double Serializable_getFloat(GameVar *node, const char *member) {
	return node ? node->getAttrAsFloat(Serializable_memberName(member)) : 0.0;
}

Common::String Serializable_getString(GameVar *node, const char *member) {
	const char *value = Popovich::GameVar_getAttrString(node, Serializable_memberName(member));

	return value ? value : "";
}

// GameVar_setAttrInt (415FE0)
void Serializable_setInt(GameVar *node, const char *member, int value) {
	Popovich::GameVar_setAttrInt(node, Serializable_memberName(member), value);
}

// GameVar_setAttrAsFloat (416100): the value is stored as a float
void Serializable_setFloat(GameVar *node, const char *member, double value) {
	if (!node)
		return;

	const char *name = Serializable_memberName(member);
	GameVar *attr = node->getAttr(name);

	if (attr) {
		if (attr->_varType == 1)
			attr->_value.floatValue = (float)value;

		return;
	}

	attr = new GameVar();
	attr->_varType = 1;
	attr->_value.floatValue = (float)value;
	attr->_varName = name;

	if (!node->addAttr(attr))
		delete attr;
}

// GameVar_setAttrAsString (416200)
void Serializable_setString(GameVar *node, const char *member, const char *value) {
	if (node)
		node->setAttrAsString(Serializable_memberName(member), value);
}

// the save direction of an embedded object: a node of its class, sName = member, added to the node
void Serializable_saveMember(GameVar *node, const char *member, CSerializable *object, int flag, const char *className) {
	GameVar *sub = Popovich::GameVar_createInt(Serializable_className(className ? className : object->getRuntimeClass()->name), 0);

	sub->setAttrAsString("sName", Serializable_memberName(member));
	object->serialize(sub, 1, flag);
	Popovich::GameVar_addSubVar(node, sub);
}

// the save direction of an ARRAY node: one node per object, made by its class
void Serializable_saveArrayBegin(GameVar *&array, const char *member) {
	array = Popovich::GameVar_createInt("ARRAY", 0);
	array->setAttrAsString("sName", Serializable_memberName(member));
}

void Serializable_saveArrayItem(GameVar *array, CSerializable *object, int save, int flag) {
	if (!object)
		return;

	GameVar *sub = Popovich::GameVar_createInt(Serializable_className(object->getRuntimeClass()->name), 0);

	object->serialize(sub, save, flag);
	Popovich::GameVar_addSubVar(array, sub);
}

// the save direction of a POINT member: x and y as ints
void Serializable_savePoint(GameVar *node, const char *member, int x, int y) {
	GameVar *sub = Popovich::GameVar_createInt("POINT", 0);

	sub->setAttrAsString("sName", Serializable_memberName(member));
	sub->setAttrAsInt("x", x);
	sub->setAttrAsInt("y", y);
	Popovich::GameVar_addSubVar(node, sub);
}

// the save direction of an INTARRAY member: one child per id, named like the member, attribute nId
void Serializable_saveIntArrayBegin(GameVar *&array, const char *member) {
	array = Popovich::GameVar_createInt("INTARRAY", 0);
	array->setAttrAsString("sName", Serializable_memberName(member));
}

void Serializable_saveIntArrayItem(GameVar *array, const char *member, int id) {
	GameVar *sub = Popovich::GameVar_createInt(Serializable_memberName(member), 0);

	Popovich::GameVar_setAttrInt(sub, "nId", id);
	Popovich::GameVar_addSubVar(array, sub);
}

// ExCommand_save (4184E0): the members of an event as attributes
void ExCommand_saveToXml(const Command *cmd, GameVar *node) {
	Popovich::GameVar_setAttrInt(node, "iId", cmd->_cmd);
	Popovich::GameVar_setAttrInt(node, "oWho", (uint16)cmd->_parentId);
	Popovich::GameVar_setAttrInt(node, "cpXY.x", cmd->_x);
	Popovich::GameVar_setAttrInt(node, "cpXY.y", cmd->_y);
	Popovich::GameVar_setAttrInt(node, "cpXYStep.x", cmd->_sceneClickX);
	Popovich::GameVar_setAttrInt(node, "cpXYStep.y", cmd->_sceneClickY);
	Popovich::GameVar_setAttrInt(node, "cpReserved.x", cmd->_oneShot);
	Popovich::GameVar_setAttrInt(node, "cpReserved.y", cmd->_armed);
	Popovich::GameVar_setAttrInt(node, "iZ", cmd->_z);
	Popovich::GameVar_setAttrInt(node, "iZStep", cmd->_invId);
	Popovich::GameVar_setAttrInt(node, "iReserved", cmd->_param);
	Popovich::GameVar_setAttrInt(node, "iReserved2", cmd->_auxParam);
	Popovich::GameVar_setAttrInt(node, "iNum", cmd->_messageNum);
	Popovich::GameVar_setAttrInt(node, "dwFlags", cmd->_excFlags);
	Popovich::GameVar_setAttrInt(node, "dwParent", cmd->_parId);
	Popovich::GameVar_setAttrInt(node, "bWait", cmd->_wait);
	Popovich::GameVar_setAttrInt(node, "bFree", cmd->_freeWithQueue);
}

// the save direction of loadEvent: an EXCOMMAND node of the member
void saveEvent(GameVar *node, const char *member, const Command *event) {
	GameVar *sub = Popovich::GameVar_createInt("EXCOMMAND", 0);

	sub->setAttrAsString("sName", Serializable_memberName(member));
	ExCommand_saveToXml(event, sub);
	Popovich::GameVar_addSubVar(node, sub);
}

// Serializable_serialize (450ED0)
int CSerializable::serialize(GameVar *node, int save, int flag) {
	if (node)
		node->_serializable = this;

	return 0;
}

// ---- CStaticGameObject ----

// StaticGameObject_ctor (450EE0)
CStaticGameObject::CStaticGameObject() : _unusedType(0), _id(0), _flags(0) {
}

// StaticGameObject_ctorCopy (450F60)
CStaticGameObject::CStaticGameObject(const CStaticGameObject &src) : CSerializable(), _unusedType(0), _id(src._id), _flags(src._flags), _name(src._name) {
}

// StaticGameObject_setName (451130)
void CStaticGameObject::setName(const char *name) {
	_name = name ? name : "";
}

// StaticGameObject_serialize (451060)
int CStaticGameObject::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_int(node, save, "m_nId", _id);
	Serializable_string(node, save, "m_sName", _name);
	Serializable_int(node, save, "m_nFlags", _flags);

	return 0;
}

// ---- CFloatPoint ----

// FloatPoint_assign (452690)
CFloatPoint &CFloatPoint::operator=(const CFloatPoint &src) {
	_x = src._x;
	_y = src._y;
	_z = src._z;

	return *this;
}

// FloatPoint_fromIntPoint (4526E0)
void CFloatPoint::fromIntPoint(const WinPoint &p) {
	_x = (double)p.x;
	_y = (double)p.y;
	_z = 0;
}

// FloatPoint_setAll (452710)
void CFloatPoint::setAll(double v) {
	_x = v;
	_y = v;
	_z = v;
}

// FloatPoint_add (452740)
CFloatPoint CFloatPoint::add(const CFloatPoint &p) const {
	return CFloatPoint(p._x + _x, p._y + _y, p._z + _z);
}

// FloatPoint_sub (4527E0)
CFloatPoint CFloatPoint::sub(const CFloatPoint &p) const {
	return CFloatPoint(_x - p._x, _y - p._y, _z - p._z);
}

// FloatPoint_scale (452880)
CFloatPoint CFloatPoint::scale(double f) const {
	return CFloatPoint(f * _x, f * _y, f * _z);
}

// FloatPoint_normalize (452920)
void CFloatPoint::normalize() {
	g_vectorLength = sqrt(_x * _x + _y * _y + _z * _z);

	if (g_vectorLength > 0.0) {
		_x = _x / g_vectorLength;
		_y = _y / g_vectorLength;
		_z = _z / g_vectorLength;
	}
}

// FloatPoint_scaleSelf (452980)
void CFloatPoint::scaleSelf(double f) {
	_x = f * _x;
	_y = f * _y;
	_z = f * _z;
}

// FloatPoint_toIntPoint (4529B0)
WinPoint CFloatPoint::toIntPoint() const {
	WinPoint p;

	p.x = (int)(int64)(_x + (_x < 0.0 ? -0.5 : 0.5));
	p.y = (int)(int64)(_y + (_y < 0.0 ? -0.5 : 0.5));

	return p;
}

// FloatPoint_serialize (4525C0)
int CFloatPoint::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_float(node, save, "x", _x);
	Serializable_float(node, save, "y", _y);
	Serializable_float(node, save, "z", _z);

	return 0;
}

// ---- CFloatRect ----

// FloatRect_ctorFromRect (452B90)
CFloatRect::CFloatRect(const WinRect &r) : _left((double)r.left), _top((double)r.top), _right((double)r.right), _bottom((double)r.bottom) {
}

// FloatRect_assign (452DA0)
CFloatRect &CFloatRect::operator=(const CFloatRect &src) {
	_left = src._left;
	_top = src._top;
	_right = src._right;
	_bottom = src._bottom;

	return *this;
}

// FloatRect_toRect (452CD0)
WinRect CFloatRect::toRect() const {
	WinRect r;

	r.left = (int)(int64)(_left + (_left < 0.0 ? -0.5 : 0.5));
	r.top = (int)(int64)(_top + (_top < 0.0 ? -0.5 : 0.5));
	r.right = (int)(int64)(_right + (_right < 0.0 ? -0.5 : 0.5));
	r.bottom = (int)(int64)(_bottom + (_bottom < 0.0 ? -0.5 : 0.5));

	return r;
}

// CFloatRect_equalsRect (45C5D0): the corners cut to integers
bool CFloatRect::equalsRect(const WinRect &r) const {
	return (uint32)(int64)_bottom == (uint32)r.bottom && (uint32)(int64)_top == (uint32)r.top &&
		(uint32)(int64)_left == (uint32)r.left && (uint32)(int64)_right == (uint32)r.right;
}

// FloatRect_offset (452E00)
void CFloatRect::offset(const CFloatPoint &p) {
	_left = _left + p._x;
	_right = _right + p._x;
	_top = p._y + _top;
	_bottom = p._y + _bottom;
}

// FloatRect_center (452E30)
CFloatPoint CFloatRect::center() const {
	CFloatPoint p;

	p._x = (_right + _left) * 0.5;
	p._y = (_bottom + _top) * 0.5;

	return p;
}

// FloatRect_serialize (452BD0)
int CFloatRect::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_float(node, save, "left", _left);
	Serializable_float(node, save, "top", _top);
	Serializable_float(node, save, "right", _right);
	Serializable_float(node, save, "bottom", _bottom);

	return 0;
}

// ---- CRegion ----

// Region_ctor (4515B0)
CRegion::CRegion() : _type(1) {
}

// Region_getWorldPointRect (451870)
CFloatRect CRegion::getWorldPointRect() const {
	CFloatRect rect(_data);

	rect.offset(getOrigin());

	return rect;
}

// Region_getOrigin (451910)
CFloatPoint CRegion::getOrigin() const {
	return _pos;
}

// Region_getBoundsRect (451930)
WinRect CRegion::getBoundsRect() const {
	return getWorldPointRect().toRect();
}

// Region_getTopLeft (451A10)
WinPoint CRegion::getTopLeft() const {
	return getOrigin().toIntPoint();
}

// Region_setPos (451A80)
void CRegion::setPos(int x, int y) {
	_pos._x = (double)x;
	_pos._y = (double)y;

	updateBounds();
}

// Region_setRect (451AA0): the origin is replaced
void CRegion::setOrigin(const CFloatPoint &origin) {
	_pos = origin;

	updateBounds();
}

// Region_updateBounds (451B10)
void CRegion::updateBounds() {
	_points[0] = CFloatPoint(_pos._x + _data._left, _data._top + _pos._y);
	_points[1] = CFloatPoint(_pos._x + _data._left, _data._bottom + _pos._y);
	_points[2] = CFloatPoint(_pos._x + _data._right, _data._bottom + _pos._y);
	_points[3] = CFloatPoint(_pos._x + _data._right, _data._top + _pos._y);
	_points[4] = CFloatPoint(_pos._x + _data._left, _data._top + _pos._y);
}

// Region_hitTest (451D00)
bool CRegion::hitTest(int x, int y) const {
	const WinRect r = getBoundsRect();

	// PtInRect
	return x >= r.left && x < r.right && y >= r.top && y < r.bottom;
}

// Region_getZ (451DE0)
int CRegion::getZ() const {
	return (int)(int64)_pos._z;
}

// Region_setZ (451DF0)
void CRegion::setZ(int z) {
	_pos._z = (double)z;
}

// Region_intersectsRect (451E00)
bool CRegion::intersectsRect(const WinRect &rect) const {
	const WinRect r = getBoundsRect();

	// IntersectRect: an empty rectangle intersects nothing
	if (r.left >= r.right || r.top >= r.bottom || rect.left >= rect.right || rect.top >= rect.bottom)
		return false;

	return MAX(r.left, rect.left) < MIN(r.right, rect.right) && MAX(r.top, rect.top) < MIN(r.bottom, rect.bottom);
}

// Region_serialize (4516D0)
int CRegion::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_int(node, save, "m_nType", _type);

	if (flag) {
		if (save) {
			Serializable_saveMember(node, "m_ptPos", &_pos, flag, "CFloatPoint");
			Serializable_saveMember(node, "m_rcData", &_data, flag, "CFloatPoint");
		} else {
			Serializable_loadMember(node, "m_ptPos", &_pos, flag);
			Serializable_loadMember(node, "m_rcData", &_data, flag);
		}
	}

	if (flag && !save)
		updateBounds();

	return 0;
}

// nullsub_5 (4516C0)
void CRegion::unused(int a1) {
}

// ---- CGameObject ----

// CGameObject_ctorDefault (451E30)
CGameObject::CGameObject() : _unusedId(-1) {
}

// GameObject_ctorCopy (451EB0)
CGameObject::CGameObject(const CGameObject &src) : CStaticGameObject(src), _unusedId(src._unusedId) {
	_region.setOrigin(src._region.getOrigin());
	_region._data = src._region._data;
	_region.updateBounds();
}

// Region_setBounds (452090)
void CGameObject::setBounds(int left, int top, int right, int bottom) {
	WinRect r;

	r.left = left;
	r.top = top;
	r.right = right;
	r.bottom = bottom;

	_region._data = CFloatRect(r);
}

// GameObject_serialize (451FD0)
int CGameObject::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Rgn", &_region, flag, "CRegion");
		else
			Serializable_loadMember(node, "m_Rgn", &_region, flag);
	}

	return 0;
}

// common_returnFalse (451FC0)
int CGameObject::handleMessage(Command *cmd, int parId) {
	return 0;
}

// nullsub_5 (4516C0)
int CGameObject::onTick(int dt) {
	return 0;
}

// nullsub_5 (4516C0)
int CGameObject::update(int ms) {
	return 0;
}

// nullsub_12 (489DD0)
int CGameObject::debugDraw(void *screen, WinPoint *offset) {
	return 0;
}

// CGameObject_setPosition (401000)
int CGameObject::setPosition(int x, int y) {
	_region.setPos(x, y);

	return 0;
}

// CGameObject_getPosition (401020)
void *CGameObject::getPosition(void *outPtr) {
	WinPoint *out = static_cast<WinPoint *>(outPtr);

	*out = _region.getOrigin().toIntPoint();

	return outPtr;
}

// GameObject_hitTest (4520D0)
int CGameObject::hitTest(int x, int y) {
	return _region.hitTest(x, y);
}

// common_returnTrue (4520C0)
int CGameObject::postLoad() {
	return 1;
}

// CGameObject_clone (401090)
CGameObject *CGameObject::clone() {
	return new CGameObject(*this);
}

// nullsub_1 (401A30)
int CGameObject::restartSound() {
	return 0;
}

// vladimir slot 29 (407810)
int CGameObject::onRemove() {
	return 1;
}

// ---- CVisibleObject ----

// VisibleObject_ctorDefault (4520F0)
CVisibleObject::CVisibleObject() : _idVis(0), _visibleFlag(1) {
}

// VisibleObject_ctorCopy (452140)
CVisibleObject::CVisibleObject(const CVisibleObject &src) : CGameObject(src), _idVis(src._idVis), _visibleFlag(src._visibleFlag) {
}

// CVisibleObject_getRect (402060)
void CVisibleObject::getRect(WinRect *rect) const {
	*rect = _region.getWorldPointRect().toRect();
}

// VisibleObject_serialize (452300)
int CVisibleObject::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdVis", _idVis);

	return 0;
}

// VisibleObject_drawDebugRect (4521C0)
int CVisibleObject::debugDraw(void *screen, WinPoint *offset) {
	WinRect rc = _region.getBoundsRect();
	const WinPoint topLeft = _region.getTopLeft();

	rc.left += offset->x;
	rc.right += offset->x;
	rc.top += offset->y;
	rc.bottom += offset->y;

	const int y = offset->y + topLeft.y;
	const int x = offset->x + topLeft.x;

	vrtLine(56320, 0xFFFFFFFF, rc.left, rc.top, rc.right, rc.top);
	vrtLine(56320, 0xFFFFFFFF, rc.left, rc.top, rc.left, rc.bottom);
	vrtLine(56320, 0xFFFFFFFF, rc.left, rc.bottom, rc.right, rc.bottom);
	vrtLine(56320, 0xFFFFFFFF, rc.right, rc.bottom, rc.right, rc.top);
	vrtLine(56320, 0xFFFFFFFF, x - 1, y, x + 1, y);
	vrtLine(56320, 0xFFFFFFFF, x, y - 1, x, y + 1);

	drawText(_name.c_str(), rc.left, rc.bottom);

	return 0;
}

// common_returnTrue (4520C0)
int CVisibleObject::load() {
	return 1;
}

// nullsub_2 (403E10)
int CVisibleObject::unload() {
	return 0;
}

// nullsub_12 (489DD0)
int CVisibleObject::draw(void *screen, const WinPoint *offset) {
	return 0;
}

// ---- CMessage ----

// MessageParam_serialize (451550)
int CMessageParam::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_int(node, save, "m_nValue", _value);

	return 0;
}

// Message_serialize (451280)
int CMessage::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_aParams", _params, flag);
		else
			Serializable_loadArray(node, "m_aParams", _params, flag);
	}

	return 0;
}

// ---- helpers ----

// dist2d (452390)
double dist2d(const WinPoint &a, const WinPoint &b) {
	const int dy = b.y - a.y;

	return sqrt((double)(dy * dy + (b.x - a.x) * (b.x - a.x)));
}

// nextPowerOfTwo (48B140)
int nextPowerOfTwo(int value) {
	int i;

	for (i = 0; value != 0; i++)
		value >>= 1;

	return 1 << i;
}

// randomRange (48B1C0); rand() of the original is the engine generator
int randomRange(int a, int b) {
	// randomRange (4A11B0): vladimir counts the upper bound in
	const int span = g_ngi->_gameVersion >= 200605 ? a - b + 1 : a - b;

	return (int)(int64)((double)g_ngi->_rnd.getRandomNumber(32767) * (double)0.00003051851f * (double)span + (double)b);
}

// GameObject_removeFromProject (4545A0): the object leaves the scene and is deleted
void CGameObject::removeFromProject() {
	if (g_ngi->_gameVersion >= 200605) {
		// GameObject_removeFromProject (45DEB0)
		if (!onRemove())
			return;

		// guard: the original reads +316 of any object, the id of the cycled sound of an animated one
		CAnimatedObject *animated = dynamic_cast<CAnimatedObject *>(this);

		if (animated && animated->_idCycledSnd)
			animated->runQueue();
	}

	CScene *scene = static_cast<CScene *>(getCurrentSceneEntry());

	if (scene)
		scene->removeChild(this);

	if (CGameObject_getFlags(this) & 0x80000000) {
		// guard: the original reads the flags of the scene without a test
		if (!scene || !(CGameObject_getFlags(scene) & 0x40000000))
			return;
	}

	delete this;
}

// ExCommand_initFromXml (418BD0)
void ExCommand_initFromXml(Command *cmd, GameVar *node) {
	cmd->_cmd = node->getAttrAsInt("iId");
	cmd->_parentId = static_cast<int16>(node->getAttrAsInt("oWho"));
	cmd->_x = node->getAttrAsInt("cpXY.x");
	cmd->_y = node->getAttrAsInt("cpXY.y");
	cmd->_sceneClickX = node->getAttrAsInt("cpXYStep.x");
	cmd->_sceneClickY = node->getAttrAsInt("cpXYStep.y");
	cmd->_oneShot = node->getAttrAsInt("cpReserved.x");
	cmd->_armed = node->getAttrAsInt("cpReserved.y");
	cmd->_z = node->getAttrAsInt("iZ");
	cmd->_invId = node->getAttrAsInt("iZStep");
	cmd->_param = node->getAttrAsInt("iReserved");
	cmd->_auxParam = node->getAttrAsInt("iReserved2");
	cmd->_messageNum = node->getAttrAsInt("iNum");
	cmd->_excFlags = node->getAttrAsInt("dwFlags");
	cmd->_parId = node->getAttrAsInt("dwParent");
	cmd->_wait = node->getAttrAsInt("bWait");
	cmd->_freeWithQueue = node->getAttrAsInt("bFree");
}

// GameVar_findSubVarByAttrString (415C90): the child node of a class with sName = member
GameVar *findSubVar(GameVar *node, const char *className, const char *member) {
	const char *name = Serializable_memberName(member);

	for (GameVar *child = node->_subVars; child; child = child->_nextVarObj) {
		const char *value = child->getAttrAsString("sName");

		if (!scumm_stricmp(child->_varName.c_str(), className) && value && !scumm_stricmp(value, name))
			return child;
	}

	return nullptr;
}

} // End of namespace Lostpilots

} // End of namespace NGI
