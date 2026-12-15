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

#include "common/serializer.h"
#include "common/tokenizer.h"

#include "ngi/ngi.h"

#include "ngi/utils.h"
#include "ngi/inventory.h"
#include "ngi/font.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/messages.h"
#include "ngi/pathmanager.h"
#include "ngi/scene.h"
#include "ngi/scenecontroller.h"
#include "ngi/sound.h"
#include "ngi/statics.h"
#include "ngi/input.h"
#include "ngi/xmlwriter.h"

namespace NGI {

bool InventoryData::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "InventoryData::load()");

	_sceneId = file.readUint16LE();
	int numInvs = file.readUint32LE();

	_itemsPool.resize(numInvs);
	for (int i = 0; i < numInvs; i++) {
		InventoryPoolItem &t = _itemsPool[i];
		t.id = file.readUint16LE();
		t.pictureObjectNormal = file.readUint16LE();
		t.pictureObjectId1 = file.readUint16LE();
		t.pictureObjectHover = file.readUint16LE();
		t.pictureObjectSelected = file.readUint16LE();
		t.flags = file.readUint32LE();
		t.field_C = 0;
		t.field_A = -536;
	}

	return true;
}

int InventoryData::getInventoryPoolItemIndexById(int itemId) {
	for (uint i = 0; i < _itemsPool.size(); i++) {
		if (_itemsPool[i].id == itemId)
			return i;
	}

	return -1;
}

int Inventory2::getCursorPictureId() {
	int index = getInventoryPoolItemIndexById(getSelectedItemId());
	return index >= 0 ? _itemsPool[index].pictureObjectNormal : 0;
}

bool InventoryData::setItemFlags(int itemId, int flags) {
	int idx = getInventoryPoolItemIndexById(itemId);

	if (idx < 0)
		return false;
	else
		_itemsPool[idx].flags = flags;

	return true;
}

Inventory2::Inventory2() {
	_selectedId = -1;
	_field_48 = -1;
	_scene = nullptr;
	_picture = nullptr;
	_isInventoryOut = false;
	_isLocked = 0;
	// the 2005 build hides the panel one step further up
	_topOffset = g_ngi->usesEngine2005() ? -72 : -65;
}

Inventory2::~Inventory2() {
	removeMessageHandler(125, -1);
}

bool Inventory2::loadPartial(MfcArchive &file) { // Inventory2_SerializePartially
	_inventoryItems.clear();

	int numInvs = file.readUint32LE();

	for (int i = 0; i < numInvs; i++) {
		int16 itemId = file.readUint16LE();
		int16 count = file.readUint16LE();
		_inventoryItems.push_back(InventoryEntry(itemId, count));
	}

	return true;
}

bool Inventory2::savePartial(MfcArchive &file) {
	file.writeUint32LE(_inventoryItems.size());

	for (uint i = 0; i < _inventoryItems.size(); i++) {
		file.writeUint16LE(_inventoryItems[i].itemId);
		file.writeUint16LE(_inventoryItems[i].count);
	}

	return true;
}

void Inventory2::addItem(int itemId, int count) {
	if (getInventoryPoolItemIndexById(itemId) >= 0)
		_inventoryItems.push_back(InventoryEntry(itemId, count));
}

void Inventory2::addItem2(AniObject *obj) {
	if (getInventoryPoolItemIndexById(obj->_id) >= 0 && getInventoryPoolItemFieldCById(obj->_id) != 2) {
		addItem(obj->_id, 1);
		obj->hide();
	}
}

void Inventory2::removeItem(int itemId, int count) {
	debugC(2, kDebugInventory, "Inventory2::removeItem(%d, %d)", itemId, count);

	while (count > 0) {
		int i;
		for (i = _inventoryItems.size() - 1; i >= 0; i--) {
			InventoryEntry &item = _inventoryItems[i];
			if (item.itemId == itemId) {
				if (_selectedId == itemId)
					unselectItem(false);

				if (item.count > count) {
					item.count -= count;
					return;
				} else {
					count -= item.count;
					_inventoryItems.remove_at(i);
				}

				if (getCountItemsWithId(itemId) < 0)
					getInventoryPoolItemFieldCById(itemId);

				break;
			}
		}
		if (i < 0)
			break;
	}
}

void Inventory2::removeItem2(Scene *sceneObj, int itemId, int x, int y, int priority) {
	int idx = getInventoryItemIndexById(itemId);

	debugC(2, kDebugInventory, "removeItem2(*, %d, %d, %d, %d)", itemId, x, y, priority);

	if (idx >= 0) {
		if (_inventoryItems[idx].count) {
			removeItem(itemId, 1);

			Scene *sc = g_ngi->findScene(_sceneId);

			if (sc) {
				AniObject *ani = new AniObject(sc->findAniObjectByCopy(itemId));

				sceneObj->addStaticAni(ani, 1);

				ani->setCurStatics(ani->_staticsList[0]);
				ani->setPos(x, y);
				ani->_z = priority;
			}
		}
	}
}

int Inventory2::getCountItemsWithId(int itemId) {
	int res = 0;

	for (uint i = 0; i < _inventoryItems.size(); i++) {
		if (_inventoryItems[i].itemId == itemId)
			res += _inventoryItems[i].count;
	}

	return res;
}

int Inventory2::getInventoryItemIndexById(int itemId) {
	for (uint i = 0; i < _inventoryItems.size(); i++) {
		if (_inventoryItems[i].itemId == itemId)
			return i;
	}

	return -1;
}

int Inventory2::getInventoryPoolItemIdAtIndex(int itemId) {
	return _itemsPool[itemId].id;
}

int Inventory2::getInventoryPoolItemFieldCById(int itemId) {
	for (uint i = 0; i < _itemsPool.size(); i++) {
		if (_itemsPool[i].id == itemId)
			return _itemsPool[i].field_C;
	}

	return 0;
}

int Inventory2::getItemFlags(int itemId) {
	int idx = getInventoryPoolItemIndexById(itemId);

	if (idx < 0)
		return 0;

	return _itemsPool[idx].flags;
}

void Inventory2::setItemArea(int16 sceneId, const Common::Rect &area, int interval) {
	_sceneId = sceneId;
	_itemArea = area;
	_itemInterval = interval;
}

void Inventory2::recalcItemPos() {
	debugC(2, kDebugInventory, "recalcItemPos()");

	if (g_ngi->usesEngine2005()) {
		recalcItemPos2005();
		return;
	}

	_scene = g_ngi->findScene(_sceneId);

	if (!_scene)
		return;

	_inventoryIcons.clear();

	if (g_ngi->usesXMLProject()) {
		for (const InventoryEntry &item : _inventoryItems) {
			const int idx = getInventoryPoolItemIndexById(item.itemId);
			if (idx < 0)
				continue;
			const InventoryPoolItem &pool = _itemsPool[idx];
			InventoryIcon icon = {};
			icon.pictureObjectNormal = _scene->findPictureObjectById(pool.pictureObjectNormal, 0);
			if (!icon.pictureObjectNormal)
				continue;
			icon.pictureObjectSelected = _scene->findPictureObjectById(pool.pictureObjectSelected, 0);
			const Dims size = icon.pictureObjectNormal->getFullSize();
			icon.x1 = _itemArea.left + _inventoryIcons.size() * (size.x + _itemInterval);
			icon.y1 = _itemArea.top;
			icon.x2 = icon.x1 + size.x;
			icon.y2 = icon.y1 + size.y;
			if (icon.x2 >= _itemArea.right)
				break;
			icon.inventoryItemId = item.itemId;
			_inventoryIcons.push_back(icon);
		}
		return;
	}

	_picture = _scene->getBigPicture(0, 0);
	_picture->setAlpha(50);

	int itemX = 9;
	int itemY = 0;

	// Inventory_recalcItemPos (44D6A0): from the second picture, the first pool item that matches
	for (uint i = g_ngi->_gameVersion < 200408 ? 1 : 0; i < _scene->_pictureObjects.size();) {
		PictureObject *pic = _scene->_pictureObjects[i];
		bool removed = false;

		for (uint j = 0; j < _itemsPool.size(); j++) {
			if (_itemsPool[j].pictureObjectNormal == pic->_id) {
				if (pic->_copyId) {
					_scene->removePicture(pic);
					delete pic;
					removed = true;
				} else {
					pic->_flags &= 0xFFFB;
				}
				break;
			}
		}

		if (!removed)
			i++;
	}

	for (uint i = 0; i < _inventoryItems.size(); i++) {
		int idx = getInventoryPoolItemIndexById(_inventoryItems[i].itemId);

		_inventoryIcons.push_back(InventoryIcon());
		InventoryIcon &icn = _inventoryIcons.back();

		icn.inventoryItemId = _itemsPool[idx].id;

		icn.pictureObjectNormal = _scene->findPictureObjectById(_itemsPool[idx].pictureObjectNormal, 0);
		icn.pictureObjectHover = _scene->findPictureObjectById(_itemsPool[idx].pictureObjectHover, 0);
		icn.pictureObjectSelected = _scene->findPictureObjectById(_itemsPool[idx].pictureObjectSelected, 0);

		const Dims dims = icn.pictureObjectNormal->getFullSize();

		if (_itemsPool[idx].flags & 0x10000) {
			icn.x1 = 730;
			icn.y1 = itemY;
			icn.x2 = dims.x + 730;
			icn.y2 = dims.y + itemY + 10;
		} else {
			icn.x1 = itemX;
			icn.y1 = itemY;
			icn.x2 = itemX + dims.x;
			itemX = icn.x2 + 1;
			icn.y2 = dims.y + itemY + 10;
		}

		if (itemX >= 2 * (icn.x1 - icn.x2) + 800) {
			itemX = 9;
			itemY = icn.y2 + 1;
		}
	}
}

void Inventory2::render(bool immediate) {
	if (g_ngi->usesEngine2005()) {
		render2005(immediate);
		return;
	}

	if (!_scene)
		return;

	if (g_ngi->usesXMLProject()) {
		for (const InventoryIcon &icon : _inventoryIcons) {
			PictureObject *picture = icon.inventoryItemId == _selectedId && icon.pictureObjectSelected ?
				icon.pictureObjectSelected : icon.pictureObjectNormal;
			picture->_picture->blitTo(g_ngi->_backgroundSurface, Common::Point(icon.x1, icon.y1));
		}
		return;
	}

	int oldScLeft = g_ngi->_sceneRect.left;
	int oldScTop = g_ngi->_sceneRect.top;

	g_ngi->_sceneRect.top = -_topOffset;
	g_ngi->_sceneRect.left = 0;

	_picture->render(-1, -1, 0, 0);

	for (uint i = 0; i < _inventoryIcons.size(); i++) {
		const InventoryIcon &icn = _inventoryIcons[i];

		if (icn.isSelected) {
			icn.pictureObjectSelected->renderAtPos(icn.x1, icn.y1 + 10);
		} else {
			if (icn.isMouseHover)
				icn.pictureObjectHover->renderAtPos(icn.x1, icn.y1 + 10);
			else
				icn.pictureObjectNormal->renderAtPos(icn.x1, icn.y1 + 10);
		}
	}

	if (!_isInventoryOut)
		goto LABEL_30;

	int v10, v11, v12;

	if (_topOffset != -10) {
		if (_topOffset < -10) {
			v10 = -10;
			goto LABEL_13;
		}
		if (_topOffset + 10 >= 20) {
			v11 = -20;
cont:
			_topOffset += v11;
			goto reset;
		}
		v12 = -10;
		goto LABEL_25;
	}
	if (!_isInventoryOut) {
LABEL_30:
		if (_topOffset != -65) {
			if (_topOffset < -65) {
				v10 = -65;
LABEL_13:
				v11 = v10 - _topOffset;
				if (v11 >= 20)
					v11 = 20;
				goto cont;
			}
			if (_topOffset + 65 >= 20) {
				v11 = -20;
				goto cont;
			}
			v12 = -65;
LABEL_25:
			v11 = v12 - _topOffset;
			goto cont;
		}
	}

reset:

	g_ngi->_sceneRect.top = oldScTop;
	g_ngi->_sceneRect.left = oldScLeft;

}

void Inventory2::slideIn() {
	_isInventoryOut = false;

	Command *ex = new Command(0, kCmdMessage, kMsgInventory, 0, 0, 0, 1, 0, 0, 0);

	ex->_auxParam = 10;
	ex->_z = _isInventoryOut;
	ex->_invId = !_isInventoryOut;
	ex->_excFlags |= 3;
	ex->postMessage();
}

void Inventory2::slideOut() {
	_isInventoryOut = true;

	Command *ex = new Command(0, kCmdMessage, kMsgInventory, 0, 0, 0, 1, 0, 0, 0);

	ex->_auxParam = 10;
	ex->_z = _isInventoryOut;
	ex->_invId = !_isInventoryOut;
	ex->_excFlags |= 3;
	ex->postMessage();
}

bool Inventory2::onMouseLKeyDown(Command *cmd) {
	if (g_ngi->usesEngine2006())
		return onMouseLKeyDown2006(cmd);

	if (!_isInventoryOut)
		return false;

	bool res = false;

	for (uint i = 0; i < _inventoryIcons.size(); i++) {
		InventoryIcon &icon = _inventoryIcons[i];
		if (cmd->_x >= icon.x1 && cmd->_x <= icon.x2 &&
			cmd->_y >= icon.y1 && cmd->_y <= icon.y2) {
			if (getSelectedItemId()) {
				if (getSelectedItemId() != icon.inventoryItemId)
					unselectItem(0);
			}
			if (getItemFlags(icon.inventoryItemId) & 1) {
				Command *ex = new Command(0, kCmdMessage, kMsgInventory, 0, 0, 0, 1, 0, 0, 0);
				ex->_auxParam = 11;
				ex->_z = _inventoryIcons[i].inventoryItemId;
				ex->_excFlags |= 3;
				ex->postMessage();
			}
			if (!(getItemFlags(icon.inventoryItemId) & 2)) {
				putOnCursor(icon.inventoryItemId);
				icon.isSelected = true;
			}
			res = true;
		}
	}

	if (!res)
		unselectItem(0);

	return res;
}

int Inventory2::putOnCursor(int itemId) {
	if (getInventoryItemIndexById(itemId) < 0)
		return -1;

	unselectItem(0);

	_selectedId = itemId;

	if (_scene && !g_ngi->usesXMLProject()) {
		int idx = getInventoryPoolItemIndexById(itemId);

		Texture *pic = _scene->findPictureObjectById(_itemsPool[idx].pictureObjectId1, 0)->_picture;
		g_ngi->getGameLoaderInputController()->setObject(pic);
	}

	return _selectedId;
}

bool Inventory2::unselectItem(bool flag) {
	if (_selectedId < 0)
		return false;

	_selectedId = -1;

	for (uint i = 0; i < _inventoryIcons.size(); i++) {
		if (_inventoryIcons[i].isSelected)
			_inventoryIcons[i].isSelected = false;
	}

	g_ngi->getGameLoaderInputController()->setObject(nullptr);

	return true;
}

int Inventory2::getItemAtPos(Common::Point *point) {
	if (g_ngi->usesXMLProject()) {
		for (const InventoryIcon &icon : _inventoryIcons)
			if (Common::Rect(icon.x1, icon.y1, icon.x2, icon.y2).contains(*point))
				return icon.inventoryItemId;
		return 0;
	}
	int selId = getSelectedItemId();

	if (point->y <= 20 && !_isInventoryOut && !_isLocked)
		slideOut();

	if (!selId && point->y >= 55) {
		if (!_isInventoryOut)
			return 0;

		if (!_isLocked)
			slideIn();
	}

	if (!_isInventoryOut)
		return 0;

	int res = 0;

	for (uint i = 0; i < _inventoryIcons.size(); i++) {
		InventoryIcon &icn = _inventoryIcons[i];
		if (selId ||
			point->x < icn.x1 ||
			point->x > icn.x2 ||
			point->y < _topOffset + icn.y1 ||
			point->y > _topOffset + icn.y2) {
			icn.isMouseHover = false;
		} else {
			icn.isMouseHover = true;
			res = icn.inventoryItemId;
		}
	}

	return res;
}

void Inventory2::removeAllItems() {
	unselectItem(0);

	for (uint i = 0; i < _inventoryItems.size(); i++)
		getInventoryPoolItemFieldCById(_inventoryItems[i].itemId);

	_inventoryItems.clear();
}

void NGIEngine::getAllInventory() {
	Inventory2 *inv = getGameLoaderInventory();

	for (uint i = 0; i < inv->getItemsPoolCount(); ++i ) {
		int id = inv->getInventoryPoolItemIdAtIndex(i);

		if (inv->getCountItemsWithId(id) < 1)
			inv->addItem(id, 1);
	}

	inv->recalcItemPos();
}

// ---- Android: CInventoryItem ----

namespace {

// CIDList::FindId: 0 when the symbol is not in obj.h
int findObjectId(const char *symbol) {
	uint32 id = 0;
	if (g_ngi->_gameProject && g_ngi->_gameProject->_objectIds.findId(symbol, id))
		return id;
	return 0;
}

} // End of anonymous namespace

// CInventoryItem::CInventoryItem (1087F8): the colors are zero until Init
InventoryItem::InventoryItem() {
	_counterColor.r = 0;
	_counterColor.g = 0;
	_counterColor.b = 0;
	_counterColor.a = 0;
	_textColor.r = 0;
	_textColor.g = 0;
	_textColor.b = 0;
	_textColor.a = 0;
}

// CInventoryItem::~CInventoryItem: the queue and the extra picture go, the others belong to SC_INV
InventoryItem::~InventoryItem() {
	delete _queue;
	delete _picturePlate;
}

// CInventoryItem::Load (1080B8): the original does not test +20
uint InventoryItem::load() {
	uint size = 0;
	if (_picture)
		size += _picture->load();
	if (_pictureSelected)
		size += _pictureSelected->load();
	return size;
}

// CInventoryItem::Unload (1080D8)
uint InventoryItem::unload() {
	uint size = 0;
	if (_picture)
		size += _picture->unload();
	if (_pictureSelected)
		size += _pictureSelected->unload();
	return size;
}

// CInventoryItem::Init (109DD0)
void InventoryItem::init(const XmlNode &node, const BitmapFont *counterFont, const XmlColor &counterColor, const BitmapFont *textFont, const XmlColor &textColor,
		float scaleSpeed, float maxScale, float minScale, bool autoCombine, const XmlVector2 &cursorOfs, PictureObject *itemPicture) {
	_id = node.attrStr("id", "");
	Scene *scene = g_ngi->findScene(findObjectId(node.attrStr("sc", "")));
	if (!scene)
		return;
	_picture = static_cast<PictureObject *>(scene->findVisibleObject(findObjectId(node.attrStr("vis", "")), 0));
	if (!_picture)
		return;
	_pictureSelected = static_cast<PictureObject *>(scene->findVisibleObject(findObjectId(node.attrStr("visSel", "")), 0));
	_cursor = node.attrInt("cursor", 1);
	_clickable = node.attrBool("clickable", true);
	_queue = nullptr;
	for (uint i = 0; i < node.childCount(); i++) {
		const Common::String &childName = node[i].name();
		if (childName == "CONSISTS") {
			// std::map<std::string, int>::insert: an id that is there already keeps its number
			const Common::String partId = node[i].attrStr("id", "");
			const int num = node[i].attrInt("num", 1);
			uint position = 0;
			bool found = false;
			while (position < _consists.size() && !found) {
				if (_consists[position].first == partId)
					found = true;
				else if (_consists[position].first > partId)
					break;
				else
					position++;
			}
			if (!found)
				_consists.insert_at(position, Common::Pair<Common::String, int>(partId, num));
		}
		if (childName == "QUEUE") {
			_queue = new MessageQueue(nullptr, false, 1);
			_queue->init(node[i]);
			_queue->checkId(100);
		}
	}
	// the original attribute name starts with the Cyrillic es (0xF1), not a Latin c: never found
	const XmlVector2 ofs = node.attrVector2("\xF1ursorOfs", cursorOfs.x, cursorOfs.y);
	_cursorOfsX = ofs.x;
	_cursorOfsY = ofs.y;
	_picturePlate = itemPicture;
	if (itemPicture) {
		_offsetX = (itemPicture->getSizeF().x - _picture->getSizeF().x) * 0.5f;
		_offsetY = (_picturePlate->getSizeF().y - _picture->getSizeF().y) * 0.5f;
	}
	_textFont = textFont;
	_counterFont = counterFont;
	_counterColor = counterColor;
	_textColor = textColor;
	_scaleSpeed = scaleSpeed;
	_maxScale = maxScale;
	_minScale = minScale;
	_autoCombine = node.attrBool("auto_combine", autoCombine);
	_addNext = node.attrBool("add_next", true);
	_state = kInvStateNormal;
}

// CInventoryItem::SetXmlData (1080F8)
void InventoryItem::setXmlData(const XmlNode &node) {
	_counter = node.attrInt("counter", 0);
	_presentDelay = node.attrInt("presentDelay", 0);
	_state = kInvStateNormal;
}

// CInventoryItem::GetXmlData (108130)
void InventoryItem::getXmlData(Common::String &text) const {
	xmlSerializeString(text, "id", _id);
	xmlSerializeU32(text, "counter", _counter);
	xmlSerializeU32(text, "presentDelay", _presentDelay);
}

// CInventoryItem::OnUpdate (1085F6)
void InventoryItem::onUpdate(uint32 elapsed) {
	if (_queue)
		_queue->update(elapsed);
	if (_counter == 0)
		return;
	_presentDelay += elapsed;
	float scaleX;
	float scaleY;
	if (_scaleState == 1) {
		const float step = (float)elapsed * _scaleSpeed;
		scaleX = step + _scaleX;
		scaleY = step + _scaleY;
		if (scaleX >= _maxScale || scaleY >= _maxScale) {
			_scaleState = 2;
			_scaleX = _maxScale;
			_scaleY = _maxScale;
			return;
		}
	} else {
		if (_scaleState != 2)
			return;
		const float step = (float)elapsed * _scaleSpeed;
		scaleX = _scaleX - step;
		scaleY = _scaleY - step;
		if (scaleX <= _minScale || scaleY <= _minScale) {
			_scaleState = 0;
			_scaleX = _minScale;
			_scaleY = _minScale;
			return;
		}
	}
	_scaleX = scaleX;
	_scaleY = scaleY;
}

// CInventoryItem::SetPos (10889C): the extra picture moves when there is one
void InventoryItem::setPos(float x, float y) {
	PictureObject *target = _picturePlate ? _picturePlate : _picture;
	target->setPositionF(x, y);
}

// CInventoryItem::GetPos (1088BA)
Vector2 InventoryItem::getPos() const {
	const PictureObject *target = _picturePlate ? _picturePlate : _picture;
	Vector2 pos;
	pos.x = target->_x;
	pos.y = target->_y;
	return pos;
}

// CInventoryItem::SetCenter (1088CE)
void InventoryItem::setCenter(float x, float y) {
	if (_picturePlate)
		_picturePlate->setCenterF(x, y);
	else if (_picture)
		_picture->setCenterF(x, y);
}

// CInventoryItem::GetCenter (1088F0)
Vector2 InventoryItem::getCenter() const {
	if (_picturePlate)
		return _picturePlate->getCenterF();
	if (_picture)
		return _picture->getCenterF();
	Vector2 zero;
	zero.x = 0.0f;
	zero.y = 0.0f;
	return zero;
}

// CInventoryItem::GetSize (108A3E): the picture size includes the scale of the item
void InventoryItem::getSize(float &width, float &height) const {
	const PictureObject *target = _picturePlate ? _picturePlate : _picture;
	if (!target) {
		width = 0;
		height = 0;
		return;
	}
	const Vector2 size = target->getSizeF();
	width = size.x / _scaleX;
	height = size.y / _scaleY;
}

// CInventoryItem::Hit (108914)
bool InventoryItem::hit(float x, float y) const {
	if (_picturePlate)
		return _picturePlate->visibleHit(x, y);
	if (_state == kInvStateSelected && _pictureSelected)
		return _pictureSelected->visibleHit(x, y);
	if (_picture)
		return _picture->visibleHit(x, y);
	return false;
}

// CInventoryItem::GetCursorType (10893E)
int InventoryItem::getCursorType(float x, float y) const {
	if (_counter > 0 && _picture && hit(x, y))
		return 1;
	return -1;
}

// CInventoryItem::SetCounter (10895E)
void InventoryItem::setCounter(int counter) {
	const int old = _counter;
	if (_addNext || old <= 0)
		_counter = counter;
	if (_counter > 0 && counter > old)
		_scaleState = 1;
}

// CInventoryItem::AddCounter (10971C)
void InventoryItem::addCounter(int delta) {
	setCounter(delta + _counter);
	if (delta > 0) {
		g_ngi->_inventory->postMessageToScenes("INVENTORY_ITEM_INC_COUNTER", _id);
	} else if (delta != 0) {
		g_ngi->_inventory->postMessageToScenes("INVENTORY_ITEM_DEC_COUNTER", _id);
	}
}

// CInventoryItem::OnMouseMove (108984)
void InventoryItem::onMouseMove(uint32 id, float x, float y) {
	_hovered = hit(x, y);
}

// CInventoryItem::Render (108AA0)
void InventoryItem::render(float scrollX, float scrollY, bool printCounter) {
	PictureObject *drawn = nullptr;
	if (_state == kInvStateSelected && _pictureSelected)
		drawn = _pictureSelected;
	else
		drawn = _picture;
	if (drawn) {
		if (_picturePlate) {
			const Vector2 center = _picturePlate->getCenterF();
			_picturePlate->_scaleX = _scaleX;
			_picturePlate->_scaleY = _scaleY;
			_picturePlate->setCenterF(center.x, center.y);
			const Vector2 pos = getPos();
			_picturePlate->renderAtPos(pos.x - scrollX, pos.y - scrollY);
		}
		const Vector2 center = _picture->getCenterF();
		drawn->_scaleX = _scaleX;
		drawn->_scaleY = _scaleY;
		drawn->setCenterF(center.x, center.y);
		const Vector2 pos = getPos();
		drawn->renderAtPos((pos.x + _offsetX) - scrollX, (pos.y + _offsetY) - scrollY);
	}
	if (_counterFont && printCounter) {
		if (_counter > 1 && _state != kInvStateSelected) {
			const Common::String text = Common::String::format("%d", _counter);
			const Vector2 pos = getPos();
			float width;
			float height;
			getSize(width, height);
			const float x = (pos.x - scrollX) + (width * 3.0f) * 0.25f;
			const float y = (pos.y - scrollY) + (height + height) / 3.0f;
			_counterFont->print(g_ngi->_backgroundSurface, text, _counterColor, x, y, 0);
		}
	}
}

// CInventoryItem::GetAccembly (108C8C)
Common::String InventoryItem::getAssembly(int index) const {
	if (index < 0 || index >= (int)_isPartOf.size())
		return Common::String();
	return _isPartOf[index];
}

// CInventoryItem::PushIsPart (10A8F6)
void InventoryItem::pushIsPart(const Common::String &itemId) {
	for (uint i = 0; i < _isPartOf.size(); i++) {
		if (_isPartOf[i] == itemId)
			return;
	}
	_isPartOf.push_back(itemId);
}

// CInventoryItem::CheckCombines (1097BC)
InventoryItem *InventoryItem::checkCombines(bool addResult, bool consume) {
	Inventory *inventory = g_ngi->_inventory;
	InventoryItem *result = nullptr;
	for (int i = 0; i < (int)_isPartOf.size(); ++i) {
		InventoryItem *item = inventory->getItemByName(_isPartOf[i]);
		if (!item)
			continue;
		bool complete = true;
		for (uint j = 0; j < item->_consists.size(); j++) {
			InventoryItem *part = inventory->getItemByName(item->_consists[j].first);
			if (!part || part->_counter < item->_consists[j].second) {
				complete = false;
				break;
			}
		}
		if (!complete)
			continue;
		if (consume) {
			for (uint j = 0; j < item->_consists.size(); j++) {
				InventoryItem *part = inventory->getItemByName(item->_consists[j].first);
				inventory->removeItem(part, -item->_consists[j].second);
			}
			if (addResult)
				item->addCounter(1);
			--i;
		}
		result = item;
	}
	return result;
}

// CInventoryItem::IsCombine (1098D4): the parts of the last assembly that exists are all there
bool InventoryItem::isCombine() const {
	if (_isPartOf.empty())
		return false;
	Inventory *inventory = g_ngi->_inventory;
	bool result = true;
	for (uint i = 0; i < _isPartOf.size(); ++i) {
		InventoryItem *item = inventory->getItemByName(_isPartOf[i]);
		if (!item)
			continue;
		result = true;
		for (uint j = 0; j < item->_consists.size(); j++) {
			InventoryItem *part = inventory->getItemByName(item->_consists[j].first);
			if (!part || part->_counter < item->_consists[j].second) {
				result = false;
				break;
			}
		}
	}
	return result;
}

// CInventoryItem::CheckCursorObj (1099B0): an item that is used up leaves the cursor
void InventoryItem::checkCursorObj() {
	if (_counter == 0) {
		CursorController *cursor = g_ngi->_inputController;
		if (cursor->getObject() == _picture)
			cursor->setObject(nullptr, 0, 0);
	}
}

// CInventoryItem::TryTakeFromCursor (109A22)
bool InventoryItem::tryTakeFromCursor(float x, float y) {
	CursorController *cursor = g_ngi->_inputController;
	if (cursor->getObject() == _picture) {
		cursor->setObject(nullptr, 0, 0);
		return true;
	}
	return false;
}

// CInventoryItem::RenderName (109A48)
void InventoryItem::renderName() {
	if (!_textFont || !_hovered || !_picture)
		return;
	CursorController *cursor = g_ngi->_inputController;
	if (cursor->getObject())
		return;
	const float x = cursor->_hotScreenX;
	const float y = cursor->_hotScreenY - 40.0f;
	const Common::String text = g_ngi->_textContainer->getText(_picture->_title);
	_textFont->printAligned(g_ngi->_backgroundSurface, text, x, y, BitmapFont::kAlignCenter, 100.0f, _textColor, 0);
}

// CInventoryItem::TryPutOnCursor (109B28)
bool InventoryItem::tryPutOnCursor(float x, float y, bool needHit) {
	if (_counter <= 0)
		return false;
	const bool clickable = _clickable;
	if (!clickable)
		return false;
	const bool isHit = hit(x, y);
	if (needHit && !isHit)
		return false;
	g_ngi->_inputController->setObject(_picture, _cursorOfsX, _cursorOfsY);
	if (_hovered)
		_hovered = false;
	g_ngi->_inventory->postMessageToScenes("INVENTORY_ITEM_IN_CURSOR", _id);
	return clickable;
}

// CInventoryItem::RunQueue (1093DA)
bool InventoryItem::runQueue() {
	if (!_queue)
		return false;
	_queue->_scene = g_ngi->getCurrentScene();
	_queue->run(4);
	return true;
}

// ---- Android: CInventory ----

namespace {

// CSoundManager::Play: an unknown id does nothing
void playInventorySound(int id) {
	g_ngi->_soundManager.play(id, 0, -1.0f, -1.0f, 0);
}

} // End of anonymous namespace

// CInventory::CInventory (108CC8): the scene 0
Inventory::Inventory(XmlNode *document) : Scene(0, document) {
	_shown = true; // CScene +38: it updates without OnShow
}

// CInventory::~CInventory: the items are deleted
Inventory::~Inventory() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
}

// CInventory::PostMessageToScenes (1093FE)
void Inventory::postMessageToScenes(const Common::String &name, const Common::String &param) {
	message(name, param, nullptr);
	if (Scene *current = g_ngi->getCurrentScene())
		current->message(name, param, nullptr);
}

// CInventory::GetItem(uint) (108E3A): by the id of the picture of the item
InventoryItem *Inventory::getItem(uint pictureId) const {
	for (uint i = 0; i < _items.size(); i++) {
		if (pictureId == (uint16)_items[i]->_picture->_id)
			return _items[i];
	}
	return nullptr;
}

// CInventory::GetItem(float, float) (108E66): the visible item at the position
InventoryItem *Inventory::getItemAtPos(float x, float y) const {
	for (uint i = 0; i < _visibleItems.size(); i++) {
		if (_visibleItems[i]->hit(x, y))
			return _visibleItems[i];
	}
	return nullptr;
}

// CInventory::GetItem(std::string) (109334)
InventoryItem *Inventory::getItemByName(const Common::String &id) const {
	for (uint i = 0; i < _items.size(); i++) {
		if (id == _items[i]->_id)
			return _items[i];
	}
	return nullptr;
}

// CInventory::Init (10B408)
void Inventory::init() {
	initFromDocument(); // CScene::Init
	const XmlNode &root = *_xmlDocument->first();
	_areaX = root.attrFloat("x", 0.0f);
	_areaY = root.attrFloat("y", 0.0f);
	Common::StringTokenizer fitTo(root.attrStr("fitTo", ""), " ");
	// CRender +8 + +24 and +12 + +28: the margins of the screen
	const float marginX = g_ngi->_render._marginX + g_ngi->_render._offsetX;
	const float marginY = g_ngi->_render._marginY + g_ngi->_render._offsetY;
	while (!fitTo.empty()) {
		const Common::String side = fitTo.nextToken();
		if (side == "left")
			_areaX -= marginX;
		if (side == "right")
			_areaX += marginX;
		if (side == "top")
			_areaY -= marginY;
		if (side == "bottom")
			_areaY += marginY;
	}
	_areaWidth = root.attrFloat("w", 1024.0f);
	_areaHeight = root.attrFloat("h", 100.0f);
	_interval = root.attrFloat("interval", 10.0f);
	const BitmapFont *counterFont = g_ngi->getFont(root.attrStr("fontCounter", "dlg.xml"));
	const Common::String textFontName = root.attrStr("fontText", "");
	const BitmapFont *textFont = textFontName.empty() ? nullptr : g_ngi->getFont(textFontName);
	const XmlColor counterColor = root.attrColor("colorCounter", 1.0f, 1.0f, 1.0f, 1.0f);
	const XmlColor textColor = root.attrColor("colorText", 1.0f, 1.0f, 1.0f, 1.0f);
	const XmlVector2 cursorOfs = root.attrVector2("cursorOfs", 40.0f, 40.0f);
	_autoCombine = root.attrBool("auto_combine", false);
	_clearOnHide = root.attrBool("clear_on_hide", false);

	PictureObject *picture = nullptr;
	const char *sceneName = root.attrStr("scene", nullptr);
	if (sceneName) {
		Scene *scene = g_ngi->findScene(findObjectId(sceneName));
		picture = scene->findPictureObjectById(findObjectId(root.attrStr("pic_item", "")), 0);
		const XmlNode &assembly = root["ACCEMBLY"];
		_assemblyShowTime = assembly.attrInt("time_show", 0);
		_assemblyFlashes = assembly.attrInt("num_flash", 0);
		const Common::String pics = assembly.attrStr("pics", "");
		if (!pics.empty()) {
			for (const Common::String &name : splitBySpace(pics))
				_assemblyPictures.push_back(scene->findPictureObjectById(findObjectId(name.c_str()), 0));
		}
	}

	const XmlNode &sounds = root["SOUNDS"];
	_soundAssembly = findObjectId(sounds.attrStr("SND_ACCEMBLY", ""));
	_soundAddItem = findObjectId(sounds.attrStr("SND_ADD_ITEM", ""));
	_soundClickItem = findObjectId(sounds.attrStr("SND_CLICK_ITEM", ""));
	_soundUnclickItem = findObjectId(sounds.attrStr("SND_UNCLICK_ITEM", ""));
	_soundAssemblyError = findObjectId(sounds.attrStr("SND_ACCEMBLY_ERROR", ""));

	const XmlNode &scale = root["SCALE"];
	const float speed = scale.attrFloat("SPEED", 0.001f);
	const float maxScale = scale.attrFloat("MAX_SCALE", 1.1f);
	const float minScale = scale.attrFloat("MIN_SCALE", 1.0f);

	for (uint i = 0; i < root.childCount(); i++) {
		if (root[i].name() != "ITEM")
			continue;
		InventoryItem *item = new InventoryItem();
		PictureObject *plate = picture ? new PictureObject(picture) : nullptr;
		// the original attribute name starts with the Cyrillic es (see InventoryItem::init): default used
		const XmlVector2 itemOfs = root[i].attrVector2("\xF1ursorOfs", cursorOfs.x, cursorOfs.y);
		item->init(root[i], counterFont, counterColor, textFont, textColor, speed, maxScale, minScale, _autoCombine, itemOfs, plate);
		_items.push_back(item);
	}

	for (uint i = 0; i < _items.size(); i++) {
		const Common::Array<Common::Pair<Common::String, int> > consists = _items[i]->_consists;
		for (uint j = 0; j < consists.size(); j++) {
			if (InventoryItem *part = getItemByName(consists[j].first))
				part->pushIsPart(_items[i]->_id);
		}
	}
	_mode = root.attrInt("mode", 0);
}

// CInventory::SetXmlData (10AFBC)
void Inventory::setXmlData(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		const Common::String name = node[i].name();
		if (name == "ITEM") {
			InventoryItem *item = getItemByName(node[i].attrStr("id", ""));
			if (item) {
				item->setXmlData(node[i]);
				if (item->_counter > 0)
					addVisibleItem(item);
			}
		}
		if (name == "ASSEMBLY_ITEM") {
			InventoryItem *item = getItemByName(node[i].attrStr("id", ""));
			if (item) {
				item->setXmlData(node[i]);
				_assemblyShown = true;
				_assemblies.push_back(item);
				_assemblyFlashTime = 0;
				_assemblyFlashOn = true;
			}
		}
	}
	for (uint i = 0; i < _visibleItems.size(); i++) {
		if (_visibleItems[i]->_autoCombine)
			_visibleItems[i]->checkCombines(true, true);
	}
}

// CInventory::CleanXml (10BC40)
void Inventory::cleanXml() {
	Scene::cleanXml();

	for (uint i = 0; i < _items.size(); i++)
		_items[i]->cleanXml();
	_visibleItems.clear();
}

// CInventory::LoadAdditonal (10BC7C): the original calls CScene::UnloadAdditonal first
uint Inventory::loadAdditional() {
	uint size = Scene::unloadAdditional();
	for (uint i = 0; i < _items.size(); i++)
		size += _items[i]->load();
	return size;
}

// CInventory::UnloadAdditonal (10BCB2)
uint Inventory::unloadAdditional() {
	uint size = Scene::unloadAdditional();
	for (uint i = 0; i < _items.size(); i++)
		size += _items[i]->unload();
	return size;
}

// CInventory::GetXmlData (108304), SetXmlData, CInventoryItem::GetXmlData: id, counter, delay
void Inventory::syncGame(Common::Serializer &s) {
	for (int pass = 0; pass < 2; pass++) {
		const bool assemblies = pass == 1;
		uint32 count = 0;
		if (s.isSaving()) {
			if (assemblies) {
				count = _assemblies.size();
			} else {
				for (uint i = 0; i < _items.size(); i++) {
					if (_items[i]->_counter != 0)
						count++;
				}
			}
		}
		s.syncAsUint32LE(count);

		uint next = 0;
		for (uint32 i = 0; i < count; i++) {
			InventoryItem *item = nullptr;
			if (s.isSaving()) {
				if (assemblies) {
					item = _assemblies[i];
				} else {
					while (_items[next]->_counter == 0)
						next++;
					item = _items[next++];
				}
			}
			Common::String id = item ? item->_id : "";
			int32 counter = item ? item->_counter : 0;
			int32 presentDelay = item ? item->_presentDelay : 0;
			s.syncString(id);
			s.syncAsSint32LE(counter);
			s.syncAsSint32LE(presentDelay);
			if (s.isSaving())
				continue;

			item = getItemByName(id);
			if (!item)
				continue;
			item->_counter = counter;
			item->_presentDelay = presentDelay;
			item->_state = kInvStateNormal;
			if (!assemblies) {
				if (item->_counter > 0)
					addVisibleItem(item);
			} else {
				_assemblyShown = true;
				_assemblies.push_back(item);
				_assemblyFlashTime = 0;
				_assemblyFlashOn = true;
			}
		}
	}

	if (s.isLoading()) {
		for (uint i = 0; i < _visibleItems.size(); i++) {
			if (_visibleItems[i]->_autoCombine)
				_visibleItems[i]->checkCombines(true, true);
		}
	}
}

// CInventory::GetSavePath (1081FC)
Common::String Inventory::getSavePath(bool temp) {
	Common::String path;
	if (_controller)
		path = _controller->getInventorySavePath();
	if (path.empty())
		path = PathManager::savePath(temp) + "/" + "inventory.sav";
	return path;
}

// CInventory::GetXmlData (108304)
void Inventory::getXmlData(Common::String &text) {
	xmlOpenNode(text, "INVENTORY");
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->_counter != 0) {
			xmlOpenNodeWithAttr(text, "ITEM");
			_items[i]->getXmlData(text);
			xmlCloseNodeWithAttr(text);
		}
	}
	for (uint i = 0; i < _assemblies.size(); i++) {
		xmlOpenNodeWithAttr(text, "ASSEMBLY_ITEM");
		_assemblies[i]->getXmlData(text);
		xmlCloseNodeWithAttr(text);
	}
	xmlCloseNode(text, "INVENTORY");
}

// CInventory::Update (10BCE8)
bool Inventory::update(int elapsed) {
	if (_assemblyFlashTime != -1) {
		_assemblyFlashTime += elapsed;
		_assemblyTimer += elapsed;
		if (_assemblyTimer >= _assemblyShowTime) {
			_assemblyFlashCounter++;
			_assemblyTimer = 0;
			_assemblyFlashOn = !_assemblyFlashOn;
			if (_assemblyFlashCounter > _assemblyFlashes) {
				if (!_snapshotTaken) {
					_assemblyFlashTime = -1;
					_assemblyFlashCounter = 0;
					_assemblyShown = false;
					InventoryItem *item = _assemblies[0];
					_assemblies.remove_at(0);
					addItem(item->_id, 1);
				}
			}
		}
	}
	for (uint i = _firstVisible; i < _items.size(); i++)
		_items[i]->onUpdate(elapsed);
	return Scene::update(elapsed);
}

// CInventory::RenderBottom (108EA4)
void Inventory::renderBottom() {
	for (uint i = _firstVisible; i < _visibleItems.size(); i++) {
		const Vector2 pos = _visibleItems[i]->getPos();
		float width;
		float height;
		_visibleItems[i]->getSize(width, height);
		if (pos.x + width >= _areaX + _areaWidth)
			break;
		_visibleItems[i]->render(_x, _y, true);
	}
}

// CInventory::RenderAccembly (10A410)
void Inventory::renderAssembly() {
	if (_assemblies.empty())
		return;
	const int parts = _assemblies[0]->_consists.size();
	const int index = parts - 1;
	if (index < 0 || index >= (int)_assemblyPictures.size())
		return;
	PictureObject *picture = _assemblyPictures[index];
	const float x = _areaX;
	const Vector2 pictureSize = picture->getSizeF();
	const float y = (_areaY - pictureSize.y) + _interval;
	picture->renderAtPos(x, y);
	if (!_assemblyFlashOn)
		return;
	int number = 0;
	for (uint i = 0; i < _assemblies[0]->_consists.size(); i++) {
		InventoryItem *item = getItemByName(_assemblies[0]->_consists[i].first);
		if (!item)
			continue;
		float width;
		float height;
		item->getSize(width, height);
		const float spacing = (pictureSize.x - (parts * width)) / (parts + 1);
		item->getSize(width, height);
		const float itemY = y + _interval;
		const float itemX = (x + spacing) + (number * (spacing + width));
		item->setPos(itemX, itemY);
		item->render(_x, _y, false);
		number++;
	}
}

// CInventory::RenderTop (10A5C0)
void Inventory::renderTop() {
	for (uint i = _firstVisible; i < _visibleItems.size(); i++) {
		const Vector2 pos = _visibleItems[i]->getPos();
		float width;
		float height;
		_visibleItems[i]->getSize(width, height);
		if (pos.x + width >= _areaX + _areaWidth)
			break;
		_visibleItems[i]->renderName();
	}
	if (_assemblyShown)
		renderAssembly();
}

// CInventory::Render (10A648)
void Inventory::render(bool clear) {
	sortRenderablesPersistent();
	if (_controller)
		_controller->onRenderBottom(Common::Point(_x, _y));
	for (VisibleObject *object : _renderables) {
		if (!(object->_flags & 4))
			continue;
		object->render(Common::Point(_x, _y));
	}
	renderBottom();
	if (_controller)
		_controller->onRender(Common::Point(_x, _y));
	if (_guiManager)
		_guiManager->render(g_ngi->_backgroundSurface, Vector2{ _x, _y });
	if (_controller)
		_controller->onRenderTop(Common::Point(_x, _y));
	renderTop();
}

// CInventory::OnHide (1086CC)
void Inventory::onHide() {
	if (_clearOnHide) {
		saveXml(false);
		cleanXml();
		_selectedItem = nullptr;
		_assemblies.clear();
		_assemblyFlashTime = -1;
		_assemblyFlashCounter = 0;
		_assemblyShown = false;
		_assemblyTimer = 0;
	}
}

// CInventory::OnStartQueue (108E1C)
void Inventory::onStartQueue() {
	if (!_snapshotTaken)
		saveXml(true);
	_snapshotTaken = true;
}

// CInventory::OnMouseLKeyDown (10AB4A)
bool Inventory::onMouseLKeyDown(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (_mode != 1 || !onFirstAction(sceneX, sceneY)) {
		if (!_controller || !_controller->onMouseLKeyDownTop(id, sceneX, sceneY)) {
			if (!_guiManager || !_guiManager->onMouseLKeyDown(id, sceneX, sceneY, _x, _y)) {
				if (_controller)
					_controller->onMouseLKeyDown(id, sceneX, sceneY);
			}
		}
	}
	return false;
}

// CInventory::OnMouseLKeyUp (10AF2C)
bool Inventory::onMouseLKeyUp(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (_mode != 0 || !onFirstAction(sceneX, sceneY)) {
		onSecondAction(sceneX, sceneY);
		if (!_controller || !_controller->onMouseLKeyUpTop(id, sceneX, sceneY)) {
			if (!_guiManager || !_guiManager->onMouseLKeyUp(id, sceneX, sceneY, _x, _y)) {
				if (_controller)
					_controller->onMouseLKeyUp(id, sceneX, sceneY);
			}
		}
	}
	return false;
}

// CInventory::OnMouseRKeyDown (108440)
bool Inventory::onMouseRKeyDown(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (!_controller || !_controller->onMouseRKeyDownTop(id, sceneX, sceneY)) {
		if (!_guiManager || !_guiManager->onMouseRKeyDown(id, sceneX, sceneY, _x, _y)) {
			if (_controller)
				_controller->onMouseRKeyDown(id, sceneX, sceneY);
		}
	}
	return false;
}

// CInventory::OnMouseRKeyUp (1084AE)
bool Inventory::onMouseRKeyUp(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	if (!_controller || !_controller->onMouseRKeyUpTop(id, sceneX, sceneY)) {
		if (!_guiManager || !_guiManager->onMouseRKeyUp(id, sceneX, sceneY, _x, _y)) {
			if (_controller)
				_controller->onMouseRKeyUp(id, sceneX, sceneY);
		}
	}
	return false;
}

// CInventory::OnMouseMove (1089A0): the controller gets the move in any case
bool Inventory::onMouseMove(uint32 id, float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	for (uint i = 0; i < _visibleItems.size(); i++)
		_visibleItems[i]->onMouseMove(id, sceneX, sceneY);
	if (!_controller || !_controller->onMouseMoveTop(id, sceneX, sceneY)) {
		if (_guiManager)
			_guiManager->onMouseMove(id, sceneX, sceneY, _x, _y);
	}
	if (_controller)
		return _controller->onMouseMove(id, sceneX, sceneY);
	return false;
}

// CInventory::GetCursorType (10851C)
int Inventory::getCursorType(float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	int cursorType = -1;
	for (uint i = 0; i < _items.size(); i++) {
		cursorType = _items[i]->getCursorType(sceneX, sceneY);
		if (cursorType != -1)
			break;
	}
	if (_controller && cursorType < _controller->getCursorType(sceneX, sceneY))
		cursorType = _controller->getCursorType(sceneX, sceneY);
	if (_guiManager && _guiManager->getCursorType(sceneX, sceneY, _x, _y) != -1)
		cursorType = _guiManager->getCursorType(sceneX, sceneY, _x, _y);
	if (_controller && _controller->getCursorTypeTop(sceneX, sceneY) != -1)
		return _controller->getCursorTypeTop(sceneX, sceneY);
	return cursorType;
}

// CInventory::Hit (10927C)
bool Inventory::hit(float x, float y) {
	const float sceneX = x + _x;
	const float sceneY = y + _y;
	for (uint i = 0; i < _visibleItems.size(); i++) {
		const Vector2 pos = _visibleItems[i]->getPos();
		float width;
		float height;
		_visibleItems[i]->getSize(width, height);
		debugC(3, kDebugEvents, "inventory: item %s at %g,%g size %g x %g, point %g,%g", _visibleItems[i]->_id.c_str(), pos.x, pos.y, width, height, sceneX, sceneY);
		if (_visibleItems[i]->hit(sceneX, sceneY))
			return true;
	}
	if (_guiManager->hit(sceneX, sceneY, _x, _y))
		return true;
	if (_controller)
		return _controller->hit((uint32)sceneX, (uint32)sceneY);
	return false;
}

// CInventory::RecalcItemPos (108F20)
void Inventory::recalcItemPos() {
	for (uint i = _firstVisible; i < _visibleItems.size(); i++) {
		float width;
		float height;
		_visibleItems[i]->getSize(width, height);
		const float centerX = (_areaX + width * 0.5f) + (float)(i - _firstVisible) * (width + _interval);
		_visibleItems[i]->getSize(width, height);
		_visibleItems[i]->setCenter(centerX, _areaY + height * 0.5f);
	}
}

// CInventory::IsExistVisibleItem (108FF0)
bool Inventory::isExistVisibleItem(InventoryItem *item) const {
	for (uint i = 0; i < _visibleItems.size(); i++) {
		if (_visibleItems[i] == item)
			return true;
	}
	return false;
}

// CInventory::GetNumInvisibleItems (10901C)
int Inventory::getNumInvisibleItems(bool total) const {
	uint i = _firstVisible;
	while (i < _visibleItems.size()) {
		const Vector2 pos = _visibleItems[i]->getPos();
		float width;
		float height;
		_visibleItems[i]->getSize(width, height);
		if (pos.x + width >= _areaX + _areaWidth)
			break;
		i++;
	}
	if (total)
		return _visibleItems.size() - i + _firstVisible;
	return _visibleItems.size() - i;
}

// CInventory::SetScrollingPos (1090BE)
void Inventory::setScrollingPos(float position) {
	const int invisible = getNumInvisibleItems(true);
	if (invisible != 0) {
		_firstVisible = (int)((float)invisible * position);
		recalcItemPos();
	}
}

// CInventory::GetScrollingPos (1090EA)
float Inventory::getScrollingPos() const {
	return (float)_firstVisible / (float)getNumInvisibleItems(true);
}

// CInventory::GetNumVisibleItems (109110)
int Inventory::getNumVisibleItems() const {
	uint i = _firstVisible;
	while (i < _visibleItems.size()) {
		const Vector2 pos = _visibleItems[i]->getPos();
		float width;
		float height;
		_visibleItems[i]->getSize(width, height);
		if (pos.x + width >= _areaX + _areaWidth)
			break;
		i++;
	}
	return i - _firstVisible;
}

// CInventory::GetNumRealItems (109184)
int Inventory::getNumRealItems() const {
	if (!_items.empty()) {
		float width;
		float height;
		_items[0]->getSize(width, height);
		float sum = 0.0f;
		for (uint i = 0; i < _items.size(); i++) {
			sum = (width + _interval) + sum;
			if (sum >= _areaWidth)
				return i;
		}
	}
	return 0;
}

// CInventory::IsVisibleItem (1091F0)
bool Inventory::isVisibleItem(InventoryItem *item) const {
	for (int i = 0; i < (int)_visibleItems.size(); ++i) {
		if (_visibleItems[i] == item) {
			if (i < _firstVisible)
				return false;
			const Vector2 pos = item->getPos();
			float width;
			float height;
			_visibleItems[i]->getSize(width, height);
			if (pos.x + width >= _areaX + _areaWidth)
				return false;
			if (_firstVisible - i < getNumRealItems())
				return false;
		}
	}
	return true;
}

// CInventory::SetItemsState (109302)
void Inventory::setItemsState(InvState state) {
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->setState(state);
}

// CInventory::Next (10948C)
void Inventory::next() {
	if (getNumInvisibleItems(false) != 0) {
		_firstVisible++;
		const int last = (int)_visibleItems.size() - 1;
		if (_firstVisible >= last)
			_firstVisible = last;
		recalcItemPos();
		postMessageToScenes("INV_SCROLLING", "");
	}
}

// CInventory::Prev (109514)
void Inventory::prev() {
	int first = _firstVisible - 1;
	if (first <= 0)
		first = 0;
	_firstVisible = first;
	recalcItemPos();
	postMessageToScenes("INV_SCROLLING", "");
}

// CInventory::SetItemVisible (10957C)
bool Inventory::setItemVisible(InventoryItem *item, bool flag) {
	if (item && (!isVisibleItem(item) || !flag)) {
		int index = 0;
		while (index < (int)_visibleItems.size()) {
			InventoryItem *current = _visibleItems[index++];
			if (current == item) {
				_firstVisible = index - getNumVisibleItems();
				if ((int)_visibleItems.size() - _firstVisible < getNumRealItems())
					_firstVisible = _visibleItems.size() - getNumRealItems();
				const int last = (int)_visibleItems.size() - 1;
				if (_firstVisible >= last)
					_firstVisible = last - getNumVisibleItems();
				if (_firstVisible < 0)
					_firstVisible = 0;
				recalcItemPos();
				postMessageToScenes("INV_SCROLLING", "");
				return true;
			}
		}
	}
	return false;
}

// CInventory::SetVisibleScroll (109688)
void Inventory::setVisibleScroll() {
	if (getNumInvisibleItems(true) != 0)
		postMessageToScenes("INV_SCROLL_VISIBLE", "INV_SCROLL_SHOW");
	else
		postMessageToScenes("INV_SCROLL_VISIBLE", "INV_SCROLL_HIDE");
}

// CInventory::AddVisibleItem (10AC60)
bool Inventory::addVisibleItem(InventoryItem *item) {
	if (isExistVisibleItem(item)) {
		setItemVisible(item, true);
		return false;
	}
	_visibleItems.push_back(item);
	recalcItemPos();
	setItemVisible(item, true);
	setVisibleScroll();
	postMessageToScenes("INV_SCROLLING", "");
	return true;
}

// CInventory::RemoveVisibleItem (10A988)
bool Inventory::removeVisibleItem(InventoryItem *item) {
	uint index = 0;
	while (index < _visibleItems.size() && _visibleItems[index] != item)
		index++;
	if (index == _visibleItems.size())
		return false;
	_visibleItems.remove_at(index);
	recalcItemPos();
	if (!_visibleItems.empty())
		setItemVisible(_visibleItems.back(), false);
	setVisibleScroll();
	postMessageToScenes("INV_SCROLLING", "");
	return true;
}

// CInventory::RenewVisibleItem (10B374): the item goes to the end, the first selected after it
void Inventory::renewVisibleItem(InventoryItem *item) {
	for (uint i = 0; i < _visibleItems.size(); i++) {
		if (_visibleItems[i] == item) {
			_visibleItems.push_back(item);
			_visibleItems.remove_at(i);
			break;
		}
	}
	for (uint i = 0; i < _visibleItems.size(); i++) {
		if (_visibleItems[i]->_state == kInvStateSelected && _visibleItems[i] != item) {
			InventoryItem *moved = _visibleItems[i];
			_visibleItems.push_back(moved);
			_visibleItems.remove_at(i);
			recalcItemPos();
			return;
		}
	}
	recalcItemPos();
}

// CInventory::AddItem(std::string, int) (10B140)
void Inventory::addItem(const Common::String &id, int count) {
	InventoryItem *item = getItemByName(id);
	if (item) {
		addVisibleItem(item);
		item->addCounter(count);
		playInventorySound(_soundAddItem);
	}
	if (!item) {
		warning("Inventory::addItem: unknown item %s", id.c_str());
		return;
	}
	if (item->_autoCombine) {
		InventoryItem *assembly = item->checkCombines(false, true);
		if (assembly) {
			_assemblyShown = true;
			_assemblies.push_back(assembly);
			_assemblyFlashTime = 0;
			_assemblyFlashOn = true;
			playInventorySound(_soundAssembly);
		}
	}
	item->runQueue();
}

// CInventory::AddItem(CInventoryItem *, int) (10B1F4)
void Inventory::addItem(InventoryItem *newItem, int count) {
	InventoryItem *item = getItemByName(newItem->_id);
	if (item) {
		addVisibleItem(item);
		item->addCounter(count);
		playInventorySound(_soundAddItem);
	} else {
		_items.push_back(newItem);
		item = newItem;
		for (uint i = 0; i < _items.size(); i++) {
			const Common::Array<Common::Pair<Common::String, int> > consists = _items[i]->_consists;
			for (uint j = 0; j < consists.size(); j++) {
				if (InventoryItem *part = getItemByName(consists[j].first))
					part->pushIsPart(_items[i]->_id);
			}
		}
	}
	if (item->_autoCombine) {
		InventoryItem *assembly = item->checkCombines(false, true);
		if (assembly) {
			_assemblyShown = true;
			_assemblies.push_back(assembly);
			_assemblyFlashTime = 0;
			_assemblyFlashOn = true;
			playInventorySound(_soundAssembly);
		}
		item->runQueue();
	}
}

// CInventory::RemoveItem(std::string, int) (10AA34)
void Inventory::removeItem(const Common::String &id, int count) {
	InventoryItem *item = getItemByName(id);
	if (item) {
		item->addCounter(count);
		item->checkCursorObj();
		if (item->_counter <= 0)
			removeVisibleItem(item);
	}
}

// CInventory::RemoveItem(CInventoryItem *, int) (1081CC)
void Inventory::removeItem(InventoryItem *item, int count) {
	removeItem(item->_id, count);
}

// CInventory::RemoveAllItems (1099D6)
void Inventory::removeAllItems() {
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->_counter > 0) {
			_items[i]->setCounter(0);
			_items[i]->checkCursorObj();
		}
	}
	_visibleItems.clear();
	setVisibleScroll();
}

// CInventory::IsItemInAccembly (10938C)
bool Inventory::isItemInAssembly(const Common::String &id) const {
	for (uint i = 0; i < _assemblies.size(); i++) {
		if (id == _assemblies[i]->_id)
			return true;
	}
	return false;
}

// CInventory::IsExistAccemblies (10998C)
bool Inventory::isExistAssemblies() const {
	for (uint i = 0; i < _visibleItems.size(); i++) {
		if (_visibleItems[i]->isCombine())
			return true;
	}
	return false;
}

// CInventory::IsExistGeneralAccemblies (10A324)
bool Inventory::isExistGeneralAssemblies(InventoryItem *first, InventoryItem *second) const {
	if (!first || !second)
		return false;
	if (first->_consists.empty())
		return false;
	for (uint i = 0; i < first->_consists.size(); i++) {
		InventoryItem *item = getItemByName(first->_consists[i].first);
		if (!item)
			continue;
		for (uint j = 0; j < item->getNumAssemblies(); j++) {
			for (uint k = 0; k < second->getNumAssemblies(); k++) {
				if (item->getAssembly(j) == second->getAssembly(k))
					return true;
			}
		}
	}
	return false;
}

// CInventory::DisassembleItem (10A282)
bool Inventory::disassembleItem(const Common::String &id) {
	InventoryItem *item = getItemByName(id);
	if (!item)
		return false;
	const Common::Array<Common::Pair<Common::String, int> > consists = item->_consists;
	if (!consists.empty()) {
		for (uint i = 0; i < consists.size(); i++)
			addItem(consists[i].first, consists[i].second);
		removeItem(item, -1);
	}
	return true;
}

// CInventory::CheckCombine (10A6C6)
InventoryItem *Inventory::checkCombine(InventoryItem *first, InventoryItem *second, bool addResult) {
	// the original does not test the pointers (an item that is not in the inventory crashes it)
	if (!first || !second)
		return nullptr;
	if (first->getNumAssemblies() == 0 || second->getNumAssemblies() == 0 || first == second)
		return nullptr;
	InventoryItem *item = nullptr;
	for (uint i = 0; i < first->getNumAssemblies(); i++) {
		bool found = false;
		for (uint j = 0; j < second->getNumAssemblies(); j++) {
			if (first->getAssembly(i) == second->getAssembly(j)) {
				found = true;
				break;
			}
		}
		if (!found)
			continue;
		item = getItemByName(first->getAssembly(i));
		if (item)
			break;
	}
	if (!item)
		return nullptr;
	int firstNum = 0;
	int secondNum = 0;
	for (uint i = 0; i < item->_consists.size(); i++) {
		if (item->_consists[i].first == first->_id)
			firstNum = item->_consists[i].second;
		if (item->_consists[i].first == second->_id)
			secondNum = item->_consists[i].second;
	}
	if (first->_counter >= firstNum && second->_counter >= secondNum) {
		removeItem(first->_id, -firstNum);
		removeItem(second->_id, -secondNum);
		if (addResult)
			addItem(item, 1);
	} else {
		item = nullptr;
	}
	return item;
}

// CInventory::PutOnCursor(std::string) (109BC4)
bool Inventory::putOnCursor(const Common::String &id) {
	InventoryItem *item = getItemByName(id);
	if (!item)
		return false;
	g_ngi->_inputController->setObject(item->_picture, item->_cursorOfsX, item->_cursorOfsY);
	postMessageToScenes("INVENTORY_ITEM_IN_CURSOR", id);
	return true;
}

// CInventory::PutOnCursor(uint) (109C54)
bool Inventory::putOnCursor(uint pictureId) {
	InventoryItem *item = getItem(pictureId);
	if (!item)
		return false;
	g_ngi->_inputController->setObject(item->_picture, item->_cursorOfsX, item->_cursorOfsY);
	postMessageToScenes("INVENTORY_ITEM_IN_CURSOR", item->_id);
	return true;
}

// CInventory::PutOnCursor(float, float) (10AA80)
bool Inventory::putOnCursor(float x, float y) {
	if (_selectedItem) {
		_selectedItem->tryPutOnCursor(x, y, false);
		if (_selectedItem->_counter <= 0)
			removeVisibleItem(_selectedItem);
		playInventorySound(_soundClickItem);
		_selectedItem = nullptr;
		return true;
	}
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->tryPutOnCursor(x, y, true)) {
			if (_items[i]->_counter <= 0)
				removeVisibleItem(_items[i]);
			playInventorySound(_soundClickItem);
			return true;
		}
	}
	return false;
}

// CInventory::TakeFromCursor (10ACF4)
bool Inventory::takeFromCursor(float x, float y) {
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->tryTakeFromCursor(x, y)) {
			postMessageToScenes("INVENTORY_ITEM_FROM_CURSOR", _items[i]->_id);
			addVisibleItem(_items[i]);
			return true;
		}
	}
	return false;
}

// CInventory::OnFirstAction (10AB2C)
bool Inventory::onFirstAction(float x, float y) {
	_selectedItem = getItemAtPos(x, y);
	return putOnCursor(x, y);
}

// CInventory::OnSecondAction (10ADA0)
bool Inventory::onSecondAction(float x, float y) {
	_selectedItem = getItemAtPos(x, y);
	CursorController *cursor = g_ngi->_inputController;
	bool result = false;
	bool done = false;
	if (cursor->getObject() && _selectedItem && !_selectedItem->_autoCombine) {
		InventoryItem *cursorItem = getItem(cursor->getObjectId());
		if (!isExistGeneralAssemblies(_selectedItem, cursorItem)) {
			InventoryItem *combined = checkCombine(_selectedItem, cursorItem, true);
			if (combined) {
				playInventorySound(_soundAssembly);
				combined->runQueue();
			} else {
				playInventorySound(_soundAssemblyError);
			}
		} else {
			result = disassembleItem(_selectedItem->_id);
			if (result) {
				InventoryItem *combined = nullptr;
				const Common::Array<Common::Pair<Common::String, int> > consists = _selectedItem->_consists;
				for (uint i = 0; i < consists.size() && !combined; i++)
					combined = checkCombine(getItemByName(consists[i].first), cursorItem, true);
				if (combined) {
					playInventorySound(_soundAssembly);
					combined->runQueue();
					done = true;
				} else {
					playInventorySound(_soundAssemblyError);
				}
			}
		}
	}
	if (done)
		return result;
	if (takeFromCursor(x, y))
		playInventorySound(_soundUnclickItem);
	return false;
}

} // End of namespace NGI
