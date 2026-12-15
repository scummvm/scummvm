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

#ifndef NGI_INVENTORY_H
#define NGI_INVENTORY_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/scene.h"
#include "ngi/utils.h"
#include "ngi/xmlnode.h"

namespace Common {
class Serializer;
}

namespace NGI {

class Scene;
class BigPicture;
class BitmapFont;
class MessageQueue;

/** dobrynya: one item that a recipe makes (wIdItemRes, nResItemCount) */
struct InventoryResult {
	int16 itemId;
	byte count;
};

/** dobrynya: the item combined with this one (wIdItem), what it makes and the flags (UnionFlags:
 * 1 uses up the selected item, 2 the clicked one, 4 the recipe is off) */
struct InventoryRecipe {
	int16 itemId;
	Common::Array<InventoryResult> results;
	int flags;
};

struct InventoryPoolItem {
	int16 id;
	int16 pictureObjectNormal;
	int16 pictureObjectId1;
	int16 pictureObjectHover;
	int16 pictureObjectSelected;
	int16 field_A;
	int field_C;
	int obj;
	int flags;
	/** popovich +24: the fourth picture, drawn at the cursor while hovered (0 without one) */
	int16 pictureObjectExtra = 0;
	/** dobrynya +28: the recipes of the item */
	Common::Array<InventoryRecipe> recipes;
};

typedef Common::Array<InventoryPoolItem> InventoryPoolItems;

/** InvState of CInventoryItem::SetState (108CC0) and CInventory::SetItemsState (109302) */
enum InvState {
	kInvStateNormal = 0,
	kInvStateSelected = 1 // the selected picture is drawn
};

class InventoryData : public CObject {
 protected:
	int16 _sceneId;
	InventoryPoolItems _itemsPool;

 public:
	InventoryData() { _sceneId = 0; }

	bool load(MfcArchive &file) override;
	/** the 2005 build reads the scene of the inventory from the XML */
	void setSceneId(int16 sceneId) { _sceneId = sceneId; }

	int getInventoryPoolItemIndexById(int itemId);
	uint getItemsPoolCount() { return _itemsPool.size(); }
	/** dobrynya: the pool record with the recipes (493C4C +12, 32 byte records) */
	InventoryPoolItem &getPoolItem(uint index) { return _itemsPool[index]; }
	bool setItemFlags(int itemId, int flags);
};

struct InventoryEntry {
	int16 itemId;
	int16 count;
	/** popovich +4: a dword that the scene code keeps with the item */
	int extra = 0;

	InventoryEntry() { itemId = count = 0; }
	InventoryEntry(int id, int cnt) : itemId(id), count(cnt) {}
};

class PictureObject;

struct InventoryIcon {
	PictureObject *pictureObjectNormal;
	PictureObject *pictureObjectHover;
	PictureObject *pictureObjectSelected;
	/** popovich +16: the fourth picture of the pool item */
	PictureObject *pictureObjectExtra;
	int x1;
	int y1;
	int x2;
	int y2;
	int16 inventoryItemId;
	bool isSelected;
	bool isMouseHover;
};

class Inventory2 : public InventoryData {
	Common::Array<InventoryEntry> _inventoryItems;
	Common::Array<InventoryIcon> _inventoryIcons;
	int _selectedId;
	int _field_48;
	bool _isInventoryOut;
	bool _isLocked;
	int _topOffset;
	Scene *_scene;
	BigPicture *_picture;
	Common::Rect _itemArea;
	int _itemInterval = 10;

 public:
	Inventory2();
	~Inventory2() override;

	void addPoolItem(const InventoryPoolItem &item) { _itemsPool.push_back(item); }
	bool loadPartial(MfcArchive &file);
	bool savePartial(MfcArchive &file);
	void addItem(int itemId, int count);
	void addItem2(AniObject *obj);
	void removeItem(int itemId, int count);
	void removeItem2(Scene *sceneObj, int itemId, int x, int y, int priority);

	int getInventoryItemIndexById(int itemId);
	int getInventoryPoolItemIdAtIndex(int itemId);
	int getInventoryPoolItemFieldCById(int itemId);
	int getCountItemsWithId(int itemId);
	int getItemFlags(int itemId);

	void setItemArea(int16 sceneId, const Common::Rect &area, int interval);
	void recalcItemPos();

	Scene *getScene() { return _scene; }
	bool getIsLocked() { return _isLocked; }
	void setIsLocked(bool val) { _isLocked = val; }
	bool getIsInventoryOut() { return _isInventoryOut; }

	int getCursorPictureId();
	int getSelectedItemId() { return _selectedId < 0 ? 0 : _selectedId; }
	int getItemAtPos(Common::Point *point);
	void slideIn();
	void slideOut();

	bool onMouseLKeyDown(Command *cmd);
	int putOnCursor(int itemId);
	bool unselectItem(bool flag);

	void render(bool immediate = false);

	void removeAllItems();

	// The 2005 build (popovich/inventory.cpp)
	/** Inventory_getItemAt (441800): null for a negative index */
	InventoryEntry *getItemAt(int idx);
	/** Inventory_setItemExtra (442680), getItemExtra (4426B0) */
	bool setItemExtra(int itemId, int extra);
	int getItemExtra(int itemId);
	/** Inventory_setItemCursorPicture (441690): the picture must be in the scene of the inventory */
	bool setItemCursorPicture(int itemId, int pictureId);
	/** Inventory_onMouseMove (4423A0): the panel slides by the mouse, the id of the icon under it */
	int onMouseMove(const Common::Point &point);
	/** Inventory_recalcItemPos (441A90) and Inventory_render (441E90) */
	void recalcItemPos2005();
	void render2005(bool immediate = false);
	/** Inventory_onMouseLKeyDown (446970, 200601): the icon under the click, the recipes */
	bool onMouseLKeyDown2006(Command *cmd);
};

/** CInventoryItem: an item of the inventory bar (egg, coin, ...); pictures are in scene SC_INV */
class InventoryItem : public CObject {
public:
	InventoryItem();
	~InventoryItem() override;

	/** CInventoryItem::Init: colors and fonts come from the INVENTORY node (CInventory::Init) */
	void init(const XmlNode &node, const BitmapFont *counterFont, const XmlColor &counterColor, const BitmapFont *textFont, const XmlColor &textColor,
			float scaleSpeed, float maxScale, float minScale, bool autoCombine, const XmlVector2 &cursorOfs, PictureObject *itemPicture);
	/** CInventoryItem::GetXmlData (108130) */
	void getXmlData(Common::String &text) const;
	/** CInventoryItem::SetXmlData: "counter" and "presentDelay" */
	void setXmlData(const XmlNode &node);
	/** CInventoryItem::CleanXml (1080B2): no counter */
	void cleanXml() { _counter = 0; }
	/** CInventoryItem::Load (1080B8) and Unload (1080D8): the pictures */
	using CObject::load;
	uint load();
	uint unload();
	/** CInventoryItem::OnUpdate: the queue and the growing of the picture when an item is added */
	void onUpdate(uint32 elapsed);

	void setPos(float x, float y);
	Vector2 getPos() const;
	void setCenter(float x, float y);
	Vector2 getCenter() const;
	/** CInventoryItem::GetSize: the size of the picture without the scale of the item */
	void getSize(float &width, float &height) const;
	bool hit(float x, float y) const;
	int getCursorType(float x, float y) const;
	void onMouseMove(uint32 id, float x, float y);
	void setCounter(int counter);
	void addCounter(int delta);
	void setState(InvState state) { _state = state; }
	void render(float scrollX, float scrollY, bool printCounter);
	void renderName();
	uint getNumAssemblies() const { return _isPartOf.size(); }
	Common::String getAssembly(int index) const;
	/** CInventoryItem::PushIsPart: the item is a part of the assembly `itemId` */
	void pushIsPart(const Common::String &itemId);
	/** CInventoryItem::CheckCombines: first assembly whose parts are all in the inventory */
	InventoryItem *checkCombines(bool addResult, bool consume);
	bool isCombine() const;
	void checkCursorObj();
	bool tryTakeFromCursor(float x, float y);
	bool tryPutOnCursor(float x, float y, bool needHit);
	bool runQueue();

	Common::String _id; // +8: the XML id (ANI_INV_EGG)
	float _offsetX = 0; // +12: where the picture of the item is inside the extra picture (pic_item)
	float _offsetY = 0; // +16
	PictureObject *_picture = nullptr; // +20: "vis"
	PictureObject *_pictureSelected = nullptr; // +24: "visSel"
	PictureObject *_picturePlate = nullptr; // +28: owned copy of "pic_item" of the INVENTORY node
	/** +32: CONSISTS id -> num, the parts of an assembly (std::map: the keys are sorted) */
	Common::Array<Common::Pair<Common::String, int> > _consists;
	Common::Array<Common::String> _isPartOf; // +56
	int _cursor = 1; // +68: "cursor"
	float _cursorOfsX = 0; // +72
	float _cursorOfsY = 0; // +76
	int _counter = 0; // +80
	const BitmapFont *_counterFont = nullptr; // +84
	const BitmapFont *_textFont = nullptr; // +88: the font of the name under the cursor
	MessageQueue *_queue = nullptr; // +92: "QUEUE" on add
	bool _hovered = false; // +96
	bool _clickable = true; // +97
	int _scaleState = 0; // +100: 1 growing, 2 shrinking after the item was added
	float _scaleX = 1.0f; // +104
	float _scaleY = 1.0f; // +108
	float _scaleSpeed = 0; // +112
	float _maxScale = 1.0f; // +116
	float _minScale = 1.0f; // +120
	XmlColor _counterColor; // +124
	XmlColor _textColor; // +140
	bool _autoCombine = false; // +156
	bool _addNext = true; // +157
	InvState _state = kInvStateNormal; // +160: InvState
	int _presentDelay = 0; // +164: grows while the item is in the inventory
};

/** CInventory: the inventory bar scene (id 0, inventory.xml); Windows games use Inventory2 */
class Inventory : public Scene {
public:
	/** CInventory::CInventory (108CC8): CScene::CScene with the scene 0 and its document; owned */
	explicit Inventory(XmlNode *document);
	~Inventory() override;

	/** CInventory::Init (10B408): CScene::Init, then the INVENTORY node: items, sounds, assembly */
	using GameObject::init;
	void init();
	/** CInventory::SetXmlData: the saved state of the items ("counter", "presentDelay") */
	void setXmlData(const XmlNode &node) override;
	/** CInventory::GetXmlData (108304) and SetXmlData for the savegames: the items, the assemblies */
	void syncGame(Common::Serializer &s);
	/** CInventory::CleanXml (10BC40): CScene::CleanXml, the counters of the items, no visible items */
	void cleanXml() override;
	/** CInventory::GetSavePath (1081FC): the controller's file, else inventory.sav */
	Common::String getSavePath(bool temp) override;
	/** CInventory::GetXmlData (108304) */
	void getXmlData(Common::String &text) override;

	InventoryItem *getItem(uint pictureId) const;
	InventoryItem *getItemAtPos(float x, float y) const;
	InventoryItem *getItemByName(const Common::String &id) const;

	bool update(int elapsed) override;
	void render(bool clear = true) override;
	void renderBottom();
	void renderTop();
	void renderAssembly();
	/** CInventory::LoadAdditonal (10BC7C) and UnloadAdditonal (10BCB2): the pictures of the items */
	uint loadAdditional() override;
	uint unloadAdditional() override;
	void onShow() override { Scene::onShow(); }
	void onHide() override;
	void onStartQueue();
	void onStopQueue() { _snapshotTaken = false; }
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseRKeyDown(uint32 id, float x, float y) override;
	bool onMouseRKeyUp(uint32 id, float x, float y) override;
	bool onMouseMove(uint32 id, float x, float y) override;
	/** CInventory::GetCursorType (the position is the one of the screen) */
	int getCursorType(float x, float y) override;
	/** CInventory::Hit */
	bool hit(float x, float y);

	// the list of the visible items and their positions
	void recalcItemPos();
	bool isExistVisibleItem(InventoryItem *item) const;
	int getNumInvisibleItems(bool total) const;
	void setScrollingPos(float position);
	float getScrollingPos() const;
	int getNumVisibleItems() const;
	int getNumRealItems() const;
	bool isVisibleItem(InventoryItem *item) const;
	void setItemsState(InvState state);
	void next();
	void prev();
	bool setItemVisible(InventoryItem *item, bool flag);
	void setVisibleScroll();
	bool addVisibleItem(InventoryItem *item);
	bool removeVisibleItem(InventoryItem *item);
	void renewVisibleItem(InventoryItem *item);

	// the items
	void addItem(const Common::String &id, int count);
	void addItem(InventoryItem *item, int count);
	void removeItem(const Common::String &id, int count);
	void removeItem(InventoryItem *item, int count);
	void removeAllItems();
	bool isItemInAssembly(const Common::String &id) const;
	bool isExistAssemblies() const;
	bool isExistGeneralAssemblies(InventoryItem *first, InventoryItem *second) const;
	bool disassembleItem(const Common::String &id);
	InventoryItem *checkCombine(InventoryItem *first, InventoryItem *second, bool addResult);

	// the items and the cursor
	bool putOnCursor(const Common::String &id);
	bool putOnCursor(uint pictureId);
	bool putOnCursor(float x, float y);
	bool takeFromCursor(float x, float y);
	bool onFirstAction(float x, float y);
	bool onSecondAction(float x, float y);

	/** CInventory::PostMessageToScenes: the inventory and then the current scene get the message */
	void postMessageToScenes(const Common::String &name, const Common::String &param);

	float _areaX = 0; // +396
	float _areaY = 0; // +400
	float _areaWidth = 1024.0f; // +404
	float _areaHeight = 100.0f; // +408
	int _firstVisible = 0; // +412: the index of the first visible item that is shown
	float _interval = 0; // +416
	Common::Array<InventoryItem *> _items; // +420: all the items of inventory.xml, owned
	Common::Array<InventoryItem *> _visibleItems; // +432: the items that are in the bar
	int _assemblyShowTime = 0; // +444: "time_show"
	int _assemblyTimer = 0; // +448
	int _assemblyFlashTime = -1; // +452: -1 when no assembly is shown
	int _assemblyFlashes = 0; // +456: "num_flash"
	int _assemblyFlashCounter = 0; // +460
	bool _assemblyFlashOn = false; // +464
	bool _assemblyShown = false; // +465
	Common::Array<InventoryItem *> _assemblies; // +468: assemblies found when an item was added
	Common::Array<PictureObject *> _assemblyPictures; // +480: "pics" of ACCEMBLY per part count
	int _soundAddItem = 0; // +492
	int _soundAssembly = 0; // +496
	int _soundClickItem = 0; // +500
	int _soundUnclickItem = 0; // +504
	int _soundAssemblyError = 0; // +508
	InventoryItem *_selectedItem = nullptr; // +512: item under the cursor (OnFirst/SecondAction)
	bool _autoCombine = false; // +516
	bool _clearOnHide = true; // +517
	int _mode = 0; // +520
};

} // End of namespace NGI

#endif /* NGI_INVENTORY_H */
