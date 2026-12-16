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

#ifndef NGI_FULLPIPE_CATALOG_H
#define NGI_FULLPIPE_CATALOG_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/gobject.h"

namespace Common {
class Serializer;
}

namespace NGI {

class BitmapFont;
class GuiElement;
class Scene;
class XmlNode;

namespace Fullpipe {


/** CCatalogItem (0x20 bytes): a character of the catalog and its button in the notebook */
class CatalogItem {
public:
	/** CCatalogItem::Init */
	void init(GuiElement *button, bool unlocked, int picture, int unlockPicture, const Common::String &id, int infoPicture,
		const Common::String &title, const Common::String &info);
	/** CCatalogItem::Unlock */
	void unlock() { _unlocked = true; }
	/** CCatalogItem::GetId (159630) */
	Common::String getId() const { return _id; }

	GuiElement *_button = nullptr; // +0
	bool _unlocked = false; // +4
	int _picture = 0; // +8: pic, the picture of a locked character
	int _unlockPicture = 0; // +12: pic2, the picture of an unlocked one
	Common::String _id; // +16
	int _infoPicture = 0; // +20: pic_info, the big picture of the character (scene SC_CATALOG)
	Common::String _title; // +24
	Common::String _info; // +28
};

/** CCatalogManager (NGIEngine::_catalogManager): the characters of catalog.xml (notebook) */
class CatalogManager : public GObject {
public:
	/** CCatalogManager::CCatalogManager */
	CatalogManager();
	/** CCatalogManager::~CCatalogManager: the items go, their buttons belong to the scene */
	~CatalogManager() override;

	/** D6516: the titles and texts of the characters in the language of the game */
	void relocalize();
	/** CCatalogManager::Init: reads the file, one button for every character */
	void init(const char *path);
	/** CCatalogManager::CleanXml: all characters locked again */
	void cleanXml() override;
	/** CCatalogManager::Clear */
	void clear();
	/** CCatalogManager::SetXmlData: "isUnlock" of every ITEM */
	void setXmlData(const XmlNode &node) override;
	/** the part of the ScummVM savegame */
	void syncGame(Common::Serializer &s);
	/** CCatalogManager::GetSavePath (15BC40) and GetXmlData (159640) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;

	/** CCatalogManager::FindElement */
	CatalogItem *findElement(const Common::String &id) const;
	/** CCatalogManager::UnlockItem */
	void unlockItem(const Common::String &id);
	/** CCatalogManager::IsUnlockItem */
	bool isUnlockItem(const Common::String &id) const;

	/** CCatalogManager::Show: the unlocked characters first, in the grid of the two pages */
	void show();
	/** CCatalogManager::Hide: the page and the buttons */
	void hide();
	/** CCatalogManager::ShowPage: the big picture and text of a character */
	void showPage(const Common::String &id);
	/** CCatalogManager::HidePage */
	void hidePage();
	/** CCatalogManager::NextPage, PrevPage, ShowLastUnlockHero */
	void nextPage();
	void prevPage();
	void showLastUnlockHero();
	/** CCatalogManager::OnRenderCatalogInfo: title and text of the page that is shown */
	void onRenderCatalogInfo() const;

	/** +25: a page of a character is shown */
	bool isPageShown() const { return _pageShown; }
	/** +26: opened by the user command CATALOG, the back button leaves the catalog then */
	bool isOpenedByCommand() const { return _openedByCommand; }
	void setOpenedByCommand(bool opened) { _openedByCommand = opened; }

	/** CCatalogManager::SortItem: the unlocked characters first, the order is kept */
	void sortItem();

private:
	// CCatalogManager::AddPicture / RemovePicture / SetRenderMessage
	void addPicture(int id);
	void removePicture(int id);
	void setRenderMessage(bool show);
	GuiElement *element(const char *id) const;
	uint indexOf(const CatalogItem *item) const;

	Common::Array<CatalogItem *> _items; // +8
	CatalogItem *_current = nullptr; // +20: the character whose page is shown
	bool _renderMessage = false; // +24: "progress through the game to meet new characters" instead of a page
	bool _pageShown = false; // +25
	bool _openedByCommand = false; // +26
	Scene *_scene = nullptr; // +28: the notebook (SC_NOTEBOOK)
	const BitmapFont *_titleFont = nullptr; // +32: task_dlg_29.fnt
	const BitmapFont *_infoFont = nullptr; // +36: catalog_dlg_21.fnt
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_CATALOG_H
