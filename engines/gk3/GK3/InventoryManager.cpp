/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/GK3/InventoryManager.h"

#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/GK3/UI/InventoryScreen.h"
#include "gk3/GK3/UI/InventoryInspectScreen.h"
#include "gk3/Engine/Util/Loader.h"
#include "gk3/GK3/Scene/Scene.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

InventoryManager *gInventoryManager = nullptr;

void InventoryManager::Init() {
	Loader::Load([this]() {
		// Get VERBS text file as a raw buffer.
		TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("INVENTORYSPRITES.TXT", AssetScope::Manual);

		// Pass that along to INI parser, since it is plain text and in INI format.
		IniReader parser(textFile->GetText(), textFile->GetTextLength());

		// There's only one unnamed section in this file.
		while (parser.ReadLine()) {
			while (parser.ReadKeyValuePair()) {
				const IniKeyValue &entry = parser.GetKeyValue();

				// INVENTORYSPRITES.TXT is the ONLY INI-style text file I've seen in GK3 that
				// uses "; //" for comments instead of just "//".
				// Rather than muck up the parser code, I'll just catch and ignore those lines here.
				if (entry.key[0] == ';') {
					continue;
				}

				// Save to map.
				mInventoryItems[entry.key] = entry.value;
			}
		}

		// Add special entry to map that's used when no entry exists for an inventory item.
		mInventoryItems["UNDEFINED"] = InventoryItemTextures("UNDEFINED");

		delete textFile;
	});

	// Create inventory screen UI.
	mInventoryScreen = new InventoryScreen();
	mInventoryScreen->SetIsDestroyOnLoad(false);

	// Create inventory inspect UI.
	mInventoryInspectScreen = new InventoryInspectScreen();
	mInventoryInspectScreen->SetIsDestroyOnLoad(false);

	// Give Gabe starting inventory items.
	// TODO: Obviously, this should be data-driven, but not sure where this is defined?
	AddInventoryItem("GABRIEL", "DAGGER");
	AddInventoryItem("GABRIEL", "GABES_PASSPORT");
	AddInventoryItem("GABRIEL", "NOTEPAD");
	AddInventoryItem("GABRIEL", "PRINCE_JAMES_CARD");
	AddInventoryItem("GABRIEL", "R25_ROOM_KEY");
	AddInventoryItem("GABRIEL", "TALISMAN");
	AddInventoryItem("GABRIEL", "TAPE_RECORDER");
	AddInventoryItem("GABRIEL", "WALLET");

	// Give Grace starting inventory items.
	AddInventoryItem("GRACE", "GRACE_WALLET");
	AddInventoryItem("GRACE", "GRACES_PASSPORT");
	AddInventoryItem("GRACE", "R25_ROOM_KEY_GRACE");
	AddInventoryItem("GRACE", "SKETCHPAD");
}

bool InventoryManager::IsValidInventoryItem(const Common::String &itemName) const {
	return mInventoryItems.find(itemName) != mInventoryItems.end();
}

void InventoryManager::AddInventoryItem(const Common::String &itemName) {
	AddInventoryItem(Scene::GetEgoName(), itemName);
}

void InventoryManager::AddInventoryItem(const Common::String &actorName, const Common::String &itemName) {
	// Add to inventory.
	Common::HashMap<Common::String, bool> &items = mInventories[actorName];
	Common::String upperItemName = itemName;
	upperItemName.toUppercase();
	items[upperItemName] = true;

	// Inventory item can be added while screen is showing (ex: combining items to create a new item).
	if (mInventoryScreen->IsActive()) {
		mInventoryScreen->RefreshLayout();
	}
}

void InventoryManager::RemoveInventoryItem(const Common::String &itemName) {
	RemoveInventoryItem(Scene::GetEgoName(), itemName);
}

void InventoryManager::RemoveInventoryItem(const Common::String &actorName, const Common::String &itemName) {
	// Remove from inventory.
	Common::HashMap<Common::String, bool> &items = mInventories[actorName];
	Common::String upperItemName = itemName;
	upperItemName.toUppercase();
	items.erase(upperItemName);

	// If this was the active inventory item, clear that.
	if (GetActiveInventoryItem(actorName).equalsIgnoreCase(itemName)) {
		SetActiveInventoryItem(actorName, "");
	}

	// Inventory item can be removed while screen is showing (ex: eating the candy).
	if (mInventoryScreen->IsActive()) {
		mInventoryScreen->RefreshLayout();
	}
}

bool InventoryManager::HasInventoryItem(const Common::String &itemName) const {
	return HasInventoryItem(Scene::GetEgoName(), itemName);
}

bool InventoryManager::HasInventoryItem(const Common::String &actorName, const Common::String &itemName) const {
	auto it = mInventories.find(actorName);
	if (it == mInventories.end()) {
		return false;
	}
	Common::String upperItemName = itemName;
	upperItemName.toUppercase();
	return it->_value.contains(upperItemName);
}

Common::String InventoryManager::GetActiveInventoryItem() const {
	return GetActiveInventoryItem(Scene::GetEgoName());
}

Common::String InventoryManager::GetActiveInventoryItem(const Common::String &actorName) const {
	auto it = mActiveInventoryItems.find(actorName);
	if (it == mActiveInventoryItems.end()) {
		return "";
	}
	return it->_value;
}

void InventoryManager::SetActiveInventoryItem(const Common::String &itemName) {
	SetActiveInventoryItem(Scene::GetEgoName(), itemName);
}

void InventoryManager::SetActiveInventoryItem(const Common::String &actorName, const Common::String &itemName) {
	mActiveInventoryItems[actorName] = itemName;

	// Active item can be changed via sheep calls while inventory is showing.
	if (mInventoryScreen->IsActive()) {
		mInventoryScreen->RefreshLayout();
	}
}

void InventoryManager::ShowInventory() {
	ShowInventory(Scene::GetEgoName());
}

void InventoryManager::ShowInventory(const Common::String &actorName) {
	mInventoryScreen->Show(actorName, mInventories[actorName]);
}

void InventoryManager::HideInventory() {
	mInventoryScreen->Hide();
}

bool InventoryManager::IsInventoryShowing() const {
	return mInventoryScreen->IsShowing();
}

void InventoryManager::InventoryInspect() {
	InventoryInspect(GetActiveInventoryItem());
}

void InventoryManager::InventoryInspect(const Common::String &itemName) {
	mInventoryInspectScreen->Show(itemName);
}

void InventoryManager::InventoryUninspect() {
	mInventoryInspectScreen->Hide();
}

bool InventoryManager::IsInventoryInspectShowing() const {
	return mInventoryInspectScreen->IsShowing();
}

void InventoryManager::InventoryInspectTurnLSRPageLeft() {
	mInventoryInspectScreen->TurnLSRPageLeft();
}

void InventoryManager::InventoryInspectTurnLSRPageRight() {
	mInventoryInspectScreen->TurnLSRPageRight();
}

Texture *InventoryManager::GetInventoryItemIconTexture(const Common::String &itemName) {
	// Find the item. If doesn't exist, return null.
	auto it = mInventoryItems.find(itemName);
	if (it == mInventoryItems.end()) {
		it = mInventoryItems.find("UNDEFINED");
	}

	// Return cached texture if already loaded.
	if (it->_value.iconTexture != nullptr) {
		return it->_value.iconTexture;
	}

	// Load the texture fresh.
	it->_value.iconTexture = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "3.BMP");
	if (it->_value.iconTexture == nullptr) {
		it->_value.iconTexture = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "_3.BMP");
	}
	return it->_value.iconTexture;
}

Texture *InventoryManager::GetInventoryItemListTexture(const Common::String &itemName) {
	// Find the item. If doesn't exist, return null.
	auto it = mInventoryItems.find(itemName);
	if (it == mInventoryItems.end()) {
		it = mInventoryItems.find("UNDEFINED");
	}

	// Return cached texture if already loaded.
	if (it->_value.listTexture != nullptr) {
		return it->_value.listTexture;
	}

	// Otherwise, load the texture!
	// List texture has a "9" suffix. Also, optionally, an alpha texture (since these show against a see-through background).
	it->_value.listTexture = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "9.BMP");
	if (it->_value.listTexture == nullptr) {
		it->_value.listTexture = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "_9.BMP");
	}

	// If we have a list texture, attempt to find and apply alpha channel.
	if (it->_value.listTexture != nullptr) {
		Texture *listTextureAlpha = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "9_OP.BMP");
		if (listTextureAlpha == nullptr) {
			listTextureAlpha = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "_9_OP.BMP");
		}
		if (listTextureAlpha != nullptr) {
			it->_value.listTexture->ApplyAlphaChannel(*listTextureAlpha);
		}
	}
	return it->_value.listTexture;
}

Texture *InventoryManager::GetInventoryItemCloseupTexture(const Common::String &itemName) {
	// Find the item. If doesn't exist, return null.
	auto it = mInventoryItems.find(itemName);
	if (it == mInventoryItems.end()) {
		it = mInventoryItems.find("UNDEFINED");
	}

	// Return cached texture if already loaded.
	if (it->_value.closeupTexture != nullptr) {
		return it->_value.closeupTexture;
	}

	// Closeup texture has suffix "6" or "6_ALPHA".
	// One asset (MOSELYPRINT_6_ALPHA.BMP) did not follow the naming convention - yuck.
	it->_value.closeupTexture = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "6.BMP");
	if (it->_value.closeupTexture == nullptr) {
		it->_value.closeupTexture = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "6_ALPHA.BMP");
		if (it->_value.closeupTexture == nullptr) {
			it->_value.closeupTexture = gAssetManager->LoadAsset<Texture>(it->_value.textureNamePrefix + "_6_ALPHA.BMP");
		}
	}
	return it->_value.closeupTexture;
}

void InventoryManager::OnPersist(PersistState &ps) {
	ps.Xfer(mInventories);
	ps.Xfer(mActiveInventoryItems);
}

} // namespace GK3
