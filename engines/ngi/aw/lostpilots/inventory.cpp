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
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// AwInvItem_ctorDefault (45A480)
CAwInvItem::CAwInvItem() : _idImageNormal(0), _idImageHot(0), _idImageSelected(0), _imageNormal(nullptr),
		_imageHot(nullptr), _imageSelected(nullptr), _itemFlags(0), _pickable(nullptr) {
}

// AwInvItem_ctorCopy (45A530)
CAwInvItem::CAwInvItem(const CAwInvItem &src) : CStaticGameObject(src), _idImageNormal(src._idImageNormal),
		_idImageHot(src._idImageHot), _idImageSelected(src._idImageSelected), _imageNormal(nullptr),
		_imageHot(nullptr), _imageSelected(nullptr), _itemFlags(src._itemFlags), _pickable(nullptr) {
	// guard: the original copies the pickable of the source without a test
	if (src._pickable)
		_pickable = new CAwPickable(*src._pickable);

	loadImages();
}

CAwInvItem::~CAwInvItem() {
	freeImages();

	delete _pickable;
}

// AwInvItem_serialize (45A6A0)
int CAwInvItem::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwItemFlags", _itemFlags);
	Serializable_int(node, save, "m_nIdImageNorm", _idImageNormal);
	Serializable_int(node, save, "m_nIdImageHot", _idImageHot);
	Serializable_int(node, save, "m_nIdImageSelected", _idImageSelected);

	if (flag && save) {
		if (_pickable) {
			GameVar *pickable = Popovich::GameVar_createInt(Serializable_className("CAwPickable"), 0);

			_pickable->serialize(pickable, save, flag);
			pickable->setAttrAsString("sName", Serializable_memberName("m_pPickableItem"));
			node->addSubVar(pickable);
		}
	} else if (flag) {
		GameVar *pickable = node->getChildByAttrString("sName", "pPickableItem");

		if (pickable) {
			if (!_pickable)
				_pickable = new CAwPickable();

			_pickable->serialize(pickable, 0, flag);
		}
	}

	return _idImageSelected;
}

// AwInvItem_setIconPos (45A5E0)
void CAwInvItem::setIconPos(int x, int y) {
	if (!_pickable)
		return;

	_pickable->setPosition(x, y);

	Scene_addChild(getCurrentScene(), _pickable);

	_pickable = nullptr;
}

// AwInvItem_setPickable (45A630)
void CAwInvItem::setPickable(CAwPickable *pickable) {
	if (!pickable)
		return;

	delete _pickable;

	_pickable = new CAwPickable(*pickable);
}

// AwInvItem_loadImages (45A890)
void CAwInvItem::loadImages() {
	CRepository *repo = Project_getCurrentSceneRepo(getProject());

	if (repo) {
		freeImages();

		_imageNormal = Repository_getTexture(repo, _idImageNormal);
		_imageHot = Repository_getTexture(repo, _idImageHot);
		_imageSelected = Repository_getTexture(repo, _idImageSelected);
	} else {
		_imageSelected = nullptr;
		_imageHot = nullptr;
		_imageNormal = nullptr;
	}
}

// AwInvItem_freeImages (45A8F0)
void CAwInvItem::freeImages() {
	delete _imageNormal;
	_imageNormal = nullptr;

	delete _imageHot;
	_imageHot = nullptr;

	delete _imageSelected;
	_imageSelected = nullptr;
}

// AwInvItem_startMove (45A940)
int CAwInvItem::startMove(void *surface, int x, int y) {
	Texture *image;

	// CAwInvItem_vf6 (47B3F0) draws nothing without the normal image
	if (g_ngi->_gameVersion >= 200605 && !_imageNormal)
		return 0;

	if (_itemFlags & 2)
		image = _imageHot;
	else if (_itemFlags & 4)
		image = _imageSelected;
	else
		image = _imageNormal;

	// guard: the original draws the image without a test
	if (!image)
		return 0;

	image->renderAt(x, y);

	return 1;
}

// AwInvStock_ctorDefault (45AA20)
CAwInvStock::CAwInvStock() {
}

CAwInvStock::~CAwInvStock() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
}

// AwInvStock_serialize (45AB20)
int CAwInvStock::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	if (!flag)
		return 0;

	if (save) {
		Serializable_saveArray(node, "m_aData", _items, flag);

		return 0;
	}

	GameVar *array = node->getChildByAttrString("sName", "aData");

	if (!array)
		return 0;

	for (GameVar *child = array->_subVars; child; child = child->_nextVarObj) {
		CSerializable *item = Serializable_createByName(child->_varName.c_str());

		if (!item)
			continue;

		item->serialize(child, 0, flag);

		_items.push_back(static_cast<CAwInvItem *>(item));
	}

	return 1;
}

// CAwInvStock_takeItem (45ADA0)
int CAwInvStock::takeItem(CGameObject *hero, int idItem, CAwPickable *pickable) {
	CAwInvItem *found = nullptr;

	for (uint i = 0; i < _items.size(); i++) {
		if (StaticGameObject_getId(_items[i]) == idItem) {
			found = _items[i];
			found->setPickable(pickable);

			break;
		}
	}

	// CAwInvStock_takeItem (47BD60): the hero takes the item itself
	if (hero && found && g_ngi->_gameVersion >= 200605)
		return static_cast<CHeroBase *>(hero)->pickUp(found);

	if (hero && found)
		return CHero_addInvItem(static_cast<CHero *>(hero), found);

	return 0;
}

// CAwInvStock_loadImages (45AE10)
void CAwInvStock::loadImages() {
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->loadImages();
}

// CAwPickable_ctor (45AEE0)
CAwPickable::CAwPickable() : _idInvItem(0), _centerX(0), _centerY(0), _origX(0), _origY(0), _origX2(0), _bobY(0),
		_pickFlags(0), _idSnd(0) {
}

// CAwPickable_copyCtor (45AFB0)
CAwPickable::CAwPickable(const CAwPickable &src) : CAwPicture(src), _idInvItem(src._idInvItem), _centerX(src._centerX),
		_centerY(src._centerY), _origX(src._origX), _origY(src._origY), _origX2(src._origX2), _bobY(src._bobY),
		_pickFlags(src._pickFlags), _idSnd(src._idSnd) {
	// CAwPickable_ctorCopy (479D90): the points are copied, the slot of the generator is not
	for (uint i = 0; i < src._offsetPoints.size(); i++)
		_offsetPoints.push_back(new CFloatPoint(*static_cast<CFloatPoint *>(src._offsetPoints[i])));
}

// CAwPickable_dtorBody (47A070)
CAwPickable::~CAwPickable() {
	for (uint i = 0; i < _offsetPoints.size(); i++)
		delete _offsetPoints[i];
}

// CAwPickable_clone (45AF30)
CGameObject *CAwPickable::clone() {
	return new CAwPickable(*this);
}

// CAwPickable_vf5 (45B050)
int CAwPickable::serialize(GameVar *node, int save, int flag) {
	CAwPicture::serialize(node, save, flag);

	if (flag && g_ngi->_gameVersion >= 200605) {
		if (save) {
			GameVar *array;

			Serializable_saveArrayBegin(array, "m_aOffsetPoints");

			for (uint i = 0; i < _offsetPoints.size(); i++)
				Serializable_saveArrayItem(array, _offsetPoints[i], save, flag);

			Popovich::GameVar_addSubVar(node, array);
		} else {
			Serializable_loadArray(node, "m_aOffsetPoints", _offsetPoints, flag);
		}
	}

	Serializable_int(node, save, "m_nIdInvItem", _idInvItem);
	Serializable_int(node, save, "m_dwPickFlags", _pickFlags);
	Serializable_int(node, save, "m_nIdSnd", _idSnd);

	return _idSnd;
}

// the bob of CAwPickable_vf9 (47A5C0) writes the origin without touching the bounds
static void bobTo(CAwPickable *pickable, int x, int y) {
	if (g_ngi->_gameVersion >= 200605) {
		pickable->_region._pos._x = (double)x;
		pickable->_region._pos._y = (double)y;
		pickable->_region._pos._z = 0.0;
	} else {
		pickable->setPosition(x, y);
	}
}

// CAwPickable_tryPick (47A4A0): the hero at the point takes the item, then the picture is gone
int CAwPickable::tryPick(int x, int y) {
	CGameObject *hero = getCurrentScene()->findObjectInCell(x, y, nullptr, nullptr, 2);

	if (!hero)
		return 0;

	if (!getProject()->_invStock->takeItem(hero, _idInvItem, this))
		return 0;

	sound_playById(_idSnd, 0, 0, -1);

	CScene *scene = getCurrentScene();

	if (!scene)
		return 0;

	Command *cmd = new Command(0, 17, 114, 0, 0, 0, 1, 0, 0, 0);

	cmd->_param = _bonusSlot;
	cmd->_auxParam = _bonusId;
	cmd->_excFlags |= 3;
	cmd->_parentId &= ~0xFFFF;
	cmd->postMessage();

	Scene_removeChild(scene, this);

	delete this;

	return 1;
}

// CAwPickable_vf8 (45B130)
int CAwPickable::update(int ms) {
	int pos[2];

	if (_pickFlags & 1) {
		if (_pickFlags & 2) {
			getPosition(pos);

			const int y = pos[1] - 1;

			getPosition(pos);
			bobTo(this, pos[0], y);

			getPosition(pos);

			if (_bobY >= pos[1]) {
				_pickFlags = (_pickFlags & ~6) | 4;

				getPosition(pos);

				_bobY = pos[1] + 5;
			}
		} else if (_pickFlags & 4) {
			getPosition(pos);

			const int y = pos[1] + 1;

			getPosition(pos);
			bobTo(this, pos[0], y);

			getPosition(pos);

			if (_bobY <= pos[1]) {
				_pickFlags = (_pickFlags & ~6) | 2;

				getPosition(pos);

				_bobY = pos[1] - 5;
			}
		}
	}

	if (g_ngi->_gameVersion >= 200605) {
		int result = tryPick(_centerX, _centerY);

		// the picture is deleted by a successful try
		for (uint i = 0; !result && i < _offsetPoints.size(); i++) {
			const CFloatPoint *point = static_cast<CFloatPoint *>(_offsetPoints[i]);

			result = tryPick(_centerX + (int)(int64)point->_x, _centerY + (int)(int64)point->_y);
		}

		return result;
	}

	// FaItem_ctorFromArchive (a point), Scene_findObjectInCell: the hero at the center of the picture
	CGameObject *hero = getCurrentScene()->findObjectInCell(_centerX, _centerY, nullptr, nullptr, 2);

	if (hero) {
		if (getProject()->_invStock->takeItem(hero, _idInvItem, this)) {
			sound_playById(_idSnd, 0, 0, -1);

			CScene *scene = getCurrentScene();

			if (scene) {
				Scene_removeChild(scene, this);

				delete this;
			}
		}
	}

	return 0;
}

// the bobbing of a picked up item: CAwPickable_vf16 (45B2D0), CAwAniPickable_vf16 (45B7E0)
void CAwPickable::startBobbing() {
	int pos[2];

	getPosition(pos);

	_origX = pos[0];
	_origY = pos[1];
	_origX2 = pos[0];

	// rand() - 0x3FFF of the C library of the original, % 6
	_bobY = pos[1] + ((int)g_ngi->_rnd.getRandomNumber(0x7FFF) - 0x3FFF) % 6;

	if (_pickFlags & 1) {
		getPosition(pos);

		if (_bobY >= pos[1])
			_pickFlags = (_pickFlags & ~6) | 4;
		else
			_pickFlags = (_pickFlags & ~6) | 2;
	}
}

// CAwPickable_vf16 (45B2D0)
int CAwPickable::load() {
	if (!CAwPicture::load())
		return 0;

	startBobbing();

	int pos[2];
	int center[2];

	getPosition(pos);

	// the image (size / 2 + position) or the first D3D tile (position + size * 0.5)
	if (!CAwPicture_getCenter(this, pos, center))
		return 0;

	_centerX = center[0];
	_centerY = center[1];

	return 1;
}

// CAwAniPickable_ctor (45B550)
CAwAniPickable::CAwAniPickable() {
}

// CAwAniPickable_copyCtor (45B620): the animation is a new one
CAwAniPickable::CAwAniPickable(const CAwAniPickable &src) : CAwPickable(src) {
	// CAwAniPickable_copyCtor (47ABA0): the animation is assigned
	if (g_ngi->_gameVersion >= 200605)
		_dxAni.assign(src._dxAni);
}

CAwAniPickable::~CAwAniPickable() {
}

// CAwAniPickable_clone (45B5A0)
CGameObject *CAwAniPickable::clone() {
	return new CAwAniPickable(*this);
}

// CAwAniPickable_vf5 (45B6E0)
int CAwAniPickable::serialize(GameVar *node, int save, int flag) {
	CAwPickable::serialize(node, save, flag);

	if (!flag)
		return 0;

	if (save) {
		Serializable_saveMember(node, "m_DxAni", &_dxAni, flag, "CDxAnimatedObject");

		return 0;
	}

	GameVar *dxAni = node->getChildByAttrString("sName", "DxAni");

	if (dxAni)
		_dxAni.serialize(dxAni, 0, flag);

	return 1;
}

// CAwAniPickable_vf8 (45B7B0)
int CAwAniPickable::update(int ms) {
	// CAwAniPickable_vf9 (47AD40): a clone of the generator is loaded on its first update
	if (g_ngi->_gameVersion >= 200605 && _dxAni._movement._phases.empty())
		load();

	_dxAni.update(ms);

	return CAwPickable::update(ms);
}

// CAwAniPickable_vf16 (45B7E0)
int CAwAniPickable::load() {
	if (!_dxAni.load())
		return 0;

	startBobbing();

	int pos[2];
	float size[2];

	getPosition(pos);

	// the size of the frame of the animation: the float pair at +24 of its record
	CDxAnimatedObject_getFrameSize(&_dxAni, size);

	// vladimir (47AD80): the x is the position
	if (g_ngi->_gameVersion >= 200605)
		_centerX = pos[0];
	else
		_centerX = (int)((double)pos[0] + size[0] * 0.5);

	getPosition(pos);

	_centerY = (int)((double)pos[1] + size[1] * 0.5);

	return 1;
}

// CAwAniPickable_vf17 (45B920)
int CAwAniPickable::unload() {
	CAwPicture::unload();

	return _dxAni.unload();
}

// CAwAniPickable_vf18 (45B940)
int CAwAniPickable::draw(void *screen, const WinPoint *a2) {
	const WinPoint *offset = a2;
	int pos[2];

	// vladimir (47AED0): a copy of the template loads its animation at the first draw
	if (g_ngi->_gameVersion >= 200605 && _dxAni._movement._phases.empty())
		load();

	getPosition(pos);

	WinPoint point;

	point.x = pos[0] + offset->x;
	point.y = pos[1] + offset->y;

	return _dxAni.draw(screen, &point);
}

// CPassage and the key table are in input.cpp

// AwInvDisplay_ctorDefault (489DE0)
CAwInvDisplay::CAwInvDisplay() : _idHitpointImage(0), _hitpointImage(nullptr), _hero(nullptr), _idHero(0),
		_anotherPos(0, 0), _field_1328(0) {
}

// AwInvDisplay_ctorCopy (489EE0)
CAwInvDisplay::CAwInvDisplay(const CAwInvDisplay &src) : CVisibleObject(src), _bgrImage(src._bgrImage),
		_selectionImage(src._selectionImage), _heroSelectionImage(src._heroSelectionImage),
		_idHitpointImage(src._idHitpointImage), _hitpointImage(src._hitpointImage), _hero(src._hero),
		_idHero(src._idHero), _anotherPos(src._anotherPos), _field_1328(src._field_1328) {
	loadImages();
}

CHero *CAwInvDisplay::lpHero() const {
	return static_cast<CHero *>(_hero);
}

// AwInvDisplay_setHero (489EB0)
int CAwInvDisplay::setHero(CHero *hero) {
	_hero = hero;

	return 0;
}

// AwInvDisplay_serialize (48A320)
int CAwInvDisplay::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	if (save) {
		Serializable_setString(node, "m_sBgrImage", _bgrImage.c_str());
		Serializable_setString(node, "m_sSelectionImage", _selectionImage.c_str());
		Serializable_setString(node, "m_sHeroSelection", _heroSelectionImage.c_str());
		Serializable_setInt(node, "m_nIdHitpointImage", _idHitpointImage);
		Serializable_setInt(node, "m_nIdHero", _idHero);

		if (flag)
			Serializable_savePoint(node, "m_ptAnotherPos", _anotherPos.x, _anotherPos.y);

		return _idHero;
	}

	const char *text = node->getAttrAsString("sBgrImage");

	_bgrImage = text ? text : "";

	text = node->getAttrAsString("sSelectionImage");
	_selectionImage = text ? text : "";

	text = node->getAttrAsString("sHeroSelection");
	_heroSelectionImage = text ? text : "";

	_idHitpointImage = node->getAttrAsInt("nIdHitpointImage");
	_idHero = node->getAttrAsInt("nIdHero");

	if (flag) {
		GameVar *point = node->getChildByAttrString("sName", "ptAnotherPos");

		_anotherPos.x = point ? point->getAttrAsInt("x") : 0;
		_anotherPos.y = point ? point->getAttrAsInt("y") : 0;

		loadImages();
	}

	return _idHero;
}

// AwInvDisplay_loadImages (48A530)
void CAwInvDisplay::loadImages() {
	getProject()->_invStock->loadImages();

	CAwPicture_setFile(&_bgrPicture, _bgrImage);
	CAwPicture_setFile(&_selectionPicture, _selectionImage);
	CAwPicture_setFile(&_heroSelectionPicture, _heroSelectionImage);

	_hitpointImage = findTextureById(_idHitpointImage);
}

// AwInvDisplay_hide (48A590)
int CAwInvDisplay::unload() {
	_bgrPicture.unload();
	_selectionPicture.unload();

	return _heroSelectionPicture.unload();
}

// AwInvDisplay_getCurInvItem (48A5D0)
CAwInvItem *CAwInvDisplay::getCurInvItem() {
	if (_hero)
		return CHero_getCurInvItem(lpHero());

	return nullptr;
}

// AwInvDisplay_addInvItem (48A5F0)
int CAwInvDisplay::addItem(CAwInvItem *item) {
	// CAwInvDisplay_vf20 (47C6C0): the hero takes the item itself
	if (_hero && g_ngi->_gameVersion >= 200605)
		return _hero->pickUp(item);

	if (_hero)
		return CHero_addInvItem(lpHero(), item);

	return 0;
}

// AwInvDisplay_cycleInvItem (48A610)
int CAwInvDisplay::cycleInvItem(int step) {
	if (_hero)
		return CHero_cycleInvItem(lpHero(), step);

	return 0;
}

// AwInvDisplay_getLastInvItem (48A630): the last of the occupied slots, the slot 0 is not tested
CAwInvItem *CAwInvDisplay::getLastItem() {
	if (!_hero)
		return nullptr;

	int slot = 1;

	do {
		if (!CHero_getInvItem(lpHero(), slot))
			break;

		++slot;
	} while (slot < 4);

	return CHero_getInvItem(lpHero(), slot - 1);
}

// AwInvDisplay_removeInvItemById (48A650)
int CAwInvDisplay::removeItem(CAwInvItem *item) {
	if (_hero)
		return CHero_removeInvItemById(lpHero(), item);

	return 0;
}

// AwInvDisplay_postLoad (48A670)
int CAwInvDisplay::postLoad() {
	if (!_hero)
		_hero = dynamic_cast<CHeroBase *>(Scene_getChildById(getCurrentScene(), _idHero));

	return 1;
}

// AwInvDisplay_swapPosition (48A6A0)
void CAwInvDisplay::swapPosition() {
	int pos[2];

	getPosition(pos);

	const Common::Point old(pos[0], pos[1]);

	setPosition(_anotherPos.x, _anotherPos.y);

	_anotherPos = old;
}

// AwInvDisplay_draw (48A0F0)
int CAwInvDisplay::draw(void *screen, const WinPoint *offset) {
	if (!VisibleObject_getVisible(this))
		return 0;

	int pos[2];

	getPosition(pos);

	const int y = pos[1];

	getPosition(pos);

	WinPoint point;

	point.x = pos[0];
	point.y = y;

	_bgrPicture.draw(screen, &point);

	if (!_hero)
		return 0;

	const int hitpoints = CCharacter_getHitpoints(_hero);
	int iconY;
	int iconFlag;

	if (hitpoints > 0) {
		int x = 0;

		for (int i = 0; i < hitpoints; i++) {
			getPosition(pos);
			getPosition(pos);

			if (_hitpointImage)
				_hitpointImage->renderAt(pos[0] + x + 100, pos[1] + 46);

			x += 26;
		}

		getPosition(pos);

		iconY = pos[1] + 12;
		iconFlag = 1;
	} else {
		getPosition(pos);

		iconY = pos[1] + 12;
		iconFlag = 0;
	}

	getPosition(pos);

	CHero_drawIcon(lpHero(), pos[0] + 6, iconY, iconFlag);

	int offsetX = 0;

	for (int slot = 0; slot < 4; slot++) {
		CAwInvItem *item = CHero_getInvItem(lpHero(), slot);

		if (item) {
			getPosition(pos);

			const int itemY = pos[1] + 13;

			getPosition(pos);

			item->startMove(screen, pos[0] + offsetX + 88, itemY);
		}

		offsetX += 25;
	}

	getPosition(pos);

	const int selectionY = pos[1] + 9;

	getPosition(pos);

	point.x = pos[0] + 25 * CHero_getCurSlot(lpHero()) + 83;
	point.y = selectionY;

	_selectionPicture.draw(screen, &point);

	CScene *scene = getCurrentScene();

	if (scene && Scene_getCurrentHero(scene) && StaticGameObject_getId(Scene_getCurrentHero(getCurrentScene())) != _idHero) {
		getPosition(pos);

		point.x = pos[0];
		point.y = pos[1];

		return _heroSelectionPicture.draw(screen, &point);
	}

	return 0;
}

// AwRecBin_ctorDefault (48A6F0)
CAwRecBin::CAwRecBin() : _item(nullptr) {
}

// AwRecBin_serialize (48A860)
int CAwRecBin::serialize(GameVar *node, int save, int flag) {
	return CAwInvDisplay::serialize(node, save, flag);
}

// AwRecBin_setItem (48A880)
int CAwRecBin::addItem(CAwInvItem *item) {
	delete _item;

	_item = new CAwInvItem(*item);

	return 1;
}

// AwRecBin_removeItem (48A900)
int CAwRecBin::removeItem(CAwInvItem *item) {
	if (_item != item)
		return 0;

	delete _item;
	_item = nullptr;

	return 1;
}

// AwRecBin_getItem (48A940)
CAwInvItem *CAwRecBin::getLastItem() {
	return _item;
}

// nullsub_24 (48A710)
int CAwRecBin::setHero(CHero *hero) {
	return 0;
}

// AwRecBin_draw (48A7B0)
int CAwRecBin::draw(void *screen, const WinPoint *offset) {
	int pos[2];

	getPosition(pos);

	const int y = pos[1];

	getPosition(pos);

	WinPoint point;

	point.x = pos[0];
	point.y = y;

	_bgrPicture.draw(screen, &point);

	if (_item) {
		getPosition(pos);

		const int itemY = pos[1] + 13;

		getPosition(pos);

		_item->startMove(screen, pos[0] + 88, itemY);
	}

	getPosition(pos);

	point.x = pos[0];
	point.y = pos[1];

	return _heroSelectionPicture.draw(screen, &point);
}

// AwInvCtrl_ctorDefault (48A950)
CAwInvCtrl::CAwInvCtrl() : _curDisplay(0), _selDisplay(0), _selItem(nullptr) {
	CAwDynamicDxPicture *background = CAwDynamicDxPicture_ctorSized(800, 600, 0x7F000000);

	background->setPosition(0, 0);

	Scene_addChild(this, background);
}

// AwInvCtrl_serialize (48AAC0)
int CAwInvCtrl::serialize(GameVar *node, int save, int flag) {
	return CScene::serialize(node, save, flag);
}

// AwInvCtrl_onMessage (48AAE0)
int CAwInvCtrl::handleMessage(Command *cmd, int parId) {
	if (cmd->_cmd != kCmdMessage || cmd->_messageNum != kMsgKeyDown)
		return 0;

	onKey(cmd->_param);

	return 1;
}

// AwInvCtrl_onKey (48AB10): 1 up, 2 and 12 down, 8 select, 9 cancel, 10 and 11 leave, 50 swap
void CAwInvCtrl::onKey(int key) {
	int step;

	switch (key) {
	case 1:
		step = -1;
		break;
	case 2:
	case 12:
		step = 1;
		break;
	case 8:
		toggleSelectMode();

		sound_playById(getProject()->_idEnterMenuSnd, 0, 0, -1);

		return;
	case 9:
		cancelSelect();

		return;
	case 10:
	case 11:
		getProject()->removeModal(this, 0);

		return;
	case 50:
		for (uint i = 0; i < _displays.size(); i++)
			_displays[i]->swapPosition();

		return;
	default:
		return;
	}

	if (!_selItem)
		cycleItem(step);
	else
		moveSelection(step);

	sound_playById(getProject()->_idEnterMenuSnd, 0, 0, -1);
}

// AwInvCtrl_initFromScene (48AC30)
int CAwInvCtrl::initFromScene(CScene *scene) {
	CAwInvDisplay *last = nullptr;

	for (uint i = 0; i < scene->_children.size(); i++) {
		CAwInvDisplay *display = dynamic_cast<CAwInvDisplay *>(scene->getChild(i));

		if (display) {
			CAwInvDisplay *copy = new CAwInvDisplay(*display);

			last = copy;

			StaticGameObject_setFlags(copy, StaticGameObject_getFlags(copy) & 0x7FFFFFFF);

			Scene_addChild(this, copy);
		}
	}

	collectDisplays();

	for (uint i = 0; i < _displays.size(); i++) {
		_displays[i]->postLoad();

		if (last) {
			int pos[2];
			int lastPos[2];

			_displays[i]->getPosition(pos);
			last->getPosition(lastPos);

			if (pos[1] != lastPos[1])
				_displays[i]->swapPosition();
		}
	}

	selectCurrentHero();

	_selDisplay = _curDisplay;
	_selItem = nullptr;

	return 1;
}

// AwInvCtrl_collectDisplays (48ADB0)
void CAwInvCtrl::collectDisplays() {
	_displays.clear();

	for (uint i = 0; i < _children.size(); i++) {
		CAwInvDisplay *display = dynamic_cast<CAwInvDisplay *>(getChild(i));

		if (display)
			_displays.push_back(display);
	}
}

// AwInvCtrl_selectCurrentHero (48AF70)
void CAwInvCtrl::selectCurrentHero() {
	CGameObject *hero = Scene_getCurrentHero(getCurrentScene());

	for (uint i = 0; i < _displays.size(); i++) {
		if (hero == _displays[i]->_hero) {
			_curDisplay = i;

			return;
		}
	}
}

// AwInvCtrl_cycleItem (48AFC0)
void CAwInvCtrl::cycleItem(int step) {
	_displays[_curDisplay]->cycleInvItem(step);
}

// AwInvCtrl_moveSelection (48AFE0)
void CAwInvCtrl::moveSelection(int step) {
	const int oldDisplay = _selDisplay;

	for (uint tries = 0; tries < _displays.size(); tries++) {
		stepDisplay(step);

		if (_displays[_selDisplay]->addItem(_selItem))
			break;

		if (tries + 1 >= _displays.size())
			return;
	}

	_displays[oldDisplay]->removeItem(_selItem);

	_selItem = _displays[_selDisplay]->getLastItem();
}

// AwInvCtrl_toggleSelectMode (48B070)
void CAwInvCtrl::toggleSelectMode() {
	if (_selItem) {
		_selItem = nullptr;

		return;
	}

	_selItem = _displays[_curDisplay]->getCurInvItem();
	_selDisplay = _curDisplay;
}

// AwInvCtrl_stepDisplay (48B0C0)
void CAwInvCtrl::stepDisplay(int step) {
	_selDisplay += step;

	if (_selDisplay > (int)_displays.size() - 1)
		_selDisplay = 0;
	else if (_selDisplay < 0)
		_selDisplay = _displays.size() - 1;
}

// AwInvCtrl_cancelSelect (48B100)
void CAwInvCtrl::cancelSelect() {
	selectCurrentHero();

	_selItem = nullptr;
	_selDisplay = _curDisplay;
}

// nullsub_24 (48A710)
void CAwInvCtrl::updateFrame(int ms) {
}

// AwInvCtrl_draw (48ADA0)
int CAwInvCtrl::draw(void *screen) {
	return CScene::draw(screen);
}

// j_Scene_enter (48B120)
int CAwInvCtrl::load() {
	return CScene::load();
}

// j_Scene_vfn21 (48B130)
int CAwInvCtrl::unload() {
	return CScene::unload();
}

} // End of namespace Lostpilots

} // End of namespace NGI
