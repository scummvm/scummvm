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

#include "common/ptr.h"
#include "common/serializer.h"

#include "ngi/ngi.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlwriter.h"
#include "ngi/debugger.h"
#include "ngi/font.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/guimanager.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/xmlnode.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/catalog.h"

namespace NGI {

namespace Fullpipe {

namespace {

// CIDList::FindId: 0 for an unknown name
int findId(const char *name) {
	uint32 id = 0;
	if (name[0])
		g_ngi->_gameProject->_objectIds.findId(name, id);
	return id;
}

} // End of anonymous namespace

// CCatalogItem::Init (1595D4)
void CatalogItem::init(GuiElement *button, bool unlocked, int picture, int unlockPicture, const Common::String &id, int infoPicture,
		const Common::String &title, const Common::String &info) {
	_picture = picture;
	_unlocked = unlocked;
	_button = button;
	_unlockPicture = unlockPicture;
	_id = id;
	_infoPicture = infoPicture;
	_title = title;
	_info = info;
}

// CCatalogManager::CCatalogManager (159A70)
CatalogManager::CatalogManager() {
	_titleFont = g_ngi->getFont("task_dlg_29.fnt");
	_infoFont = g_ngi->getFont("catalog_dlg_21.fnt");
}

CatalogManager::~CatalogManager() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
}

void CatalogManager::relocalize() {
	for (CatalogItem *item : _items) {
		item->_title = g_ngi->retranslate(item->_title);
		item->_info = g_ngi->retranslate(item->_info);
	}
}

// CCatalogManager::Init (15FFD4)
void CatalogManager::init(const char *path) {
	_scene = g_ngi->findScene(SC_NOTEBOOK);
	_current = nullptr;
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(Common::Path(path)));
	if (!document || !_scene || !_scene->_guiManager) {
		warning("Could not read %s", path);
		return;
	}
	const XmlNode &root = *document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		const XmlNode &node = root[i];
		if (node.name() != "ITEM")
			continue;
		const Common::String id = node.attrStr("id", "");
		const bool unlocked = node.attrBool("isUnlock", false);
		if (CatalogItem *item = findElement(id)) {
			if (unlocked)
				item->unlock();
			continue;
		}
		const int picture = findId(node.attrStr("pic", "PIC_CATALOG_AVATAR_0"));
		const int unlockPicture = findId(node.attrStr("pic2", "PIC_CATALOG_UNLOCK_1"));
		const int infoPicture = findId(node.attrStr("pic_info", "PIC_CATALOG_AVATAR_0"));
		const Common::String title = g_ngi->getText(node.attrStr("text_title", "\xC7\xE0\xE3\xEE\xEB\xEE\xE2\xEE\xEA"));
		const Common::String info = g_ngi->getText(node.attrStr("text_info", "\xD2\xE5\xEA\xF1\xF2"));

		GuiButtonInit buttonInit;
		buttonInit._texture = unlockPicture;
		buttonInit._disabled = picture;
		buttonInit._pressSound = SND_CMN_078;
		buttonInit._inactiveSound = SND_CMN_081;
		GuiElement *button = _scene->_guiManager->createButton(buttonInit);
		button->_id = id;
		_scene->_guiManager->addGuiElement(button);

		CatalogItem *item = new CatalogItem;
		item->init(button, unlocked, picture, unlockPicture, id, infoPicture, title, info);
		_items.push_back(item);
		button->unloadTexture();
	}
}

// CCatalogManager::CleanXml (1603A0)
void CatalogManager::cleanXml() {
	clear();
	init("data/catalog.xml");
}

// CCatalogManager::Clear (159748)
void CatalogManager::clear() {
	for (uint i = 0; i < _items.size(); i++) {
		_items[i]->_button->removeThis();
		delete _items[i];
	}
	_items.clear();
}

// CCatalogManager::SetXmlData (15A834)
void CatalogManager::setXmlData(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "ITEM" || node[i].attrInt("isUnlock", 0) != 1)
			continue;
		findElement(node[i].attrStr("id", ""))->unlock();
	}
}

// CCatalogManager::GetSavePath (15BC40)
Common::String CatalogManager::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/catalog.sav";
}

// CCatalogManager::GetXmlData (159640): the id and the state of every item
void CatalogManager::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "CATALOG");
	xmlStartChildren(text);
	for (const CatalogItem *item : _items) {
		xmlOpenNodeWithAttr(text, "ITEM");
		xmlSerializeString(text, "id", item->getId());
		xmlSerializeInt(text, "isUnlock", item->_unlocked);
		xmlCloseNodeWithAttr(text);
	}
	xmlCloseNode(text, "CATALOG");
}

// the part of the ScummVM savegame
void CatalogManager::syncGame(Common::Serializer &s) {
	uint32 count = _items.size();
	s.syncAsUint32LE(count);
	for (uint32 i = 0; i < count; i++) {
		Common::String id;
		bool unlocked = false;
		if (s.isSaving()) {
			id = _items[i]->_id;
			unlocked = _items[i]->_unlocked;
		}
		s.syncString(id);
		s.syncAsByte(unlocked);
		if (s.isLoading() && unlocked) {
			if (CatalogItem *item = findElement(id))
				item->unlock();
		}
	}
}

// CCatalogManager::FindElement (15A7EA)
CatalogItem *CatalogManager::findElement(const Common::String &id) const {
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->_id == id)
			return _items[i];
	}
	return nullptr;
}

// CCatalogManager::UnlockItem (15A8E8)
void CatalogManager::unlockItem(const Common::String &id) {
	CatalogItem *item = findElement(id);
	if (item && !item->_unlocked)
		item->unlock();
}

// CCatalogManager::IsUnlockItem (15A922)
bool CatalogManager::isUnlockItem(const Common::String &id) const {
	const CatalogItem *item = findElement(id);
	return item && item->_unlocked;
}

GuiElement *CatalogManager::element(const char *id) const {
	return _scene->_guiManager->getElement(id);
}

uint CatalogManager::indexOf(const CatalogItem *item) const {
	uint index = 0;
	while (index < _items.size() && _items[index] != item)
		index++;
	return index;
}

// CCatalogManager::AddPicture (1597C8)
void CatalogManager::addPicture(int id) {
	PictureObject *picture = g_ngi->findScene(SC_CATALOG)->findPictureObjectById(id, 0);
	_scene->addRoamingObject(picture, true);
	picture->setCenterF(255.0f, 304.0f);
	picture->_flags |= 4;
}

// CCatalogManager::RemovePicture (159810)
void CatalogManager::removePicture(int id) {
	PictureObject *picture = g_ngi->findScene(SC_CATALOG)->findPictureObjectById(id, 0);
	picture->_flags &= ~4;
	picture->unload();
	_scene->removeRoamingObject(static_cast<uint>(id));
}

// CCatalogManager::SetRenderMessage (159840)
void CatalogManager::setRenderMessage(bool show) {
	removePicture(PIC_CATALOG_EMPTY_AVATAR);
	_renderMessage = show;
}

// CCatalogManager::ShowPage (15C770)
void CatalogManager::showPage(const Common::String &id) {
	_pageShown = true;
	_current = findElement(id);
	addPicture(_current->_infoPicture);
	element("BTN_TASK_PREV")->setPos(480, 490);
	element("BTN_TASK_NEXT")->setPos(590, 490);
	if (_current == _items.front())
		element("BTN_TASK_PREV")->hideAndDeactivate();
	else
		element("BTN_TASK_PREV")->showAndActivate();
	if (_current == _items.back())
		element("BTN_TASK_NEXT")->hideAndDeactivate();
	else
		element("BTN_TASK_NEXT")->showAndActivate();
	element("BTN_MENU_BAY_BACK")->showAndActivate();
	_scene->findAniObjectById(ANI_MARK_CATALOG, 0)->setStatic(ST_MARK_CATALOG_BACK, false);
	setRenderMessage(false);
}

// CCatalogManager::ShowLastUnlockHero (15C908)
void CatalogManager::showLastUnlockHero() {
	for (uint i = _items.size(); i > 0; i--) {
		if (_items[i - 1]->_unlocked) {
			showPage(Common::String(_items[i - 1]->_id));
			return;
		}
	}
}

// CCatalogManager::HidePage (15C944)
void CatalogManager::hidePage() {
	if (_current) {
		removePicture(_current->_infoPicture);
		_current = nullptr;
		element("BTN_TASK_PREV")->hideAndDeactivate();
		element("BTN_TASK_NEXT")->hideAndDeactivate();
		element("BTN_MENU_BAY_BACK")->hideAndDeactivate();
	}
	if (_scene) {
		element("BTN_TASK_PREV")->setPos(160, 490);
		element("BTN_TASK_NEXT")->setPos(270, 490);
	}
	_pageShown = false;
	setRenderMessage(false);
}

// CCatalogManager::Hide (15CA5C)
void CatalogManager::hide() {
	hidePage();
	for (uint i = 0; i < _items.size(); i++)
		_items[i]->_button->hideAndDeactivate();
}

// CCatalogManager::NextPage (15E300)
void CatalogManager::nextPage() {
	const uint index = indexOf(_current);
	if (index == _items.size() || index + 1 == _items.size() || !_items[index + 1]->_unlocked) {
		setRenderMessage(true);
		addPicture(PIC_CATALOG_EMPTY_AVATAR);
		removePicture(_current->_infoPicture);
		_current = nullptr;
		element("BTN_TASK_NEXT")->hideAndDeactivate();
		return;
	}
	removePicture(_current->_infoPicture);
	showPage(Common::String(_items[index + 1]->_id));
	if (_current == _items.back())
		element("BTN_TASK_NEXT")->hideAndDeactivate();
}

// CCatalogManager::PrevPage (15E3D8)
void CatalogManager::prevPage() {
	if (_current)
		removePicture(_current->_infoPicture);
	const uint index = indexOf(_current);
	if (index == 0 || !_items[index - 1]->_unlocked)
		showLastUnlockHero();
	else
		showPage(Common::String(_items[index - 1]->_id));
	setRenderMessage(false);
}

// CCatalogManager::SortItem (15F328)
void CatalogManager::sortItem() {
	Common::Array<CatalogItem *> locked;
	Common::Array<CatalogItem *> sorted;
	for (uint i = 0; i < _items.size(); i++) {
		if (_items[i]->_unlocked)
			sorted.push_back(_items[i]);
		else
			locked.push_back(_items[i]);
	}
	for (uint i = 0; i < locked.size(); i++)
		sorted.push_back(locked[i]);
	_items = sorted;
}

// CCatalogManager::Show (15F3C8); the analytics events of the original are not ported
void CatalogManager::show() {
	if (g_ngi->debugger().isCheater()) {
		for (uint i = 0; i < _items.size(); i++)
			_items[i]->unlock();
	}
	hidePage();
	sortItem();
	int y = 55;
	for (uint j = 0; j < _items.size(); j++) {
		int left = 124;
		if (j == 28) {
			y = 55;
			left = 450;
		} else if (j > 28) {
			left = 450;
		}
		const int column = j & 3;
		const int x = left + 42 * column + 25 * column;
		if (column == 0)
			y += 63;
		GuiElement *button = _items[j]->_button;
		button->setPos(x, y);
		if (_items[j]->_unlocked)
			button->activate();
		button->show();
	}
}

// CCatalogManager::OnRenderCatalogInfo (15A108)
void CatalogManager::onRenderCatalogInfo() const {
	Graphics::ManagedSurface &target = g_ngi->_backgroundSurface;
	if (_current) {
		const Common::String lang = g_ngi->getResourceLocale();
		const BitmapFont *titleFont = _titleFont;
		const BitmapFont *infoFont = _infoFont;
		if (_current->_id == "ANI_VISUNCHIK" && (lang == "en" || lang == "de"))
			infoFont = g_ngi->getFont("task_dlg_17.fnt");
		if ((_current->_id == "ANI_WOMAN_28" || _current->_id == "ANI_BATUTA") && lang == "de")
			titleFont = g_ngi->getFont("task_dlg_25.fnt");
		const int titleShift = _current->_title.size() <= 16 ? 20 : 0;
		titleFont->print(target, _current->_title, 450.0f, (float)(titleShift + 118), 250.0f, 50.0f, BitmapFont::kAlignCenter, BitmapFont::kVerticalTop, XmlColor(), 0);
		infoFont->print(target, _current->_info, 450.0f, 170.0f, 250.0f, 350.0f, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter, XmlColor(), 0);
	} else if (_renderMessage) {
		_infoFont->print(target, g_ngi->getText("STR_CATALOG_MORE"), 450.0f, 170.0f, 250.0f, 350.0f, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter, XmlColor(), 0);
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI
