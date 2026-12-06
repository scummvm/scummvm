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

#include "ngi/ngi.h"
#include "ngi/input.h"
#include "ngi/objects.h"
#include "ngi/preloadmanager.h"
#include "ngi/scene.h"
#include "ngi/scenecontroller.h"
#include "ngi/font.h"
#include "ngi/statics.h"
#include "ngi/xmlnode.h"

namespace NGI {

PreloadManager::PreloadManager() {
}

PreloadManager::~PreloadManager() {
}

// CPreloadManager::AddItem (11AA40)
bool PreloadManager::addItem(uint sceneId, uint aniId, uint movementId) {
	for (const PreloadEntry &item : _items) {
		if (item.sceneId == sceneId && item.movementId == movementId)
			return false;
	}
	PreloadEntry item;
	item.sceneId = sceneId;
	item.aniId = aniId;
	item.movementId = movementId;
	_items.push_back(item);
	return true;
}

// CPreloadManager::AddItems (11AB0C)
void PreloadManager::addItems(Scene *scene, const XmlNode &node) {
	const ObjectIdList &ids = g_ngi->_gameProject->_objectIds;

	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "ITEM")
			continue;
		const uint aniId = ids.find(node[i].attrStr("ani", ""));
		const uint movementId = ids.find(node[i].attrStr("move", ""));
		addItem(scene->_sceneId, aniId, movementId);
	}
}

// CPreloadManager::PushToPreload (11AC60)
void PreloadManager::pushToPreload(Scene *scene, uint aniId, uint movementId) {
	if (addItem(scene->_sceneId, aniId, movementId)) {
		_preloaded += scene->loadMovement(aniId, movementId);
		_loaded.push_back(_items.back());
	}
}

// CPreloadManager::IsPreloaded (11A530)
bool PreloadManager::isPreloaded(uint movementId) const {
	for (const PreloadEntry &item : _loaded) {
		if (item.movementId == movementId)
			return true;
	}
	return false;
}

// CPreloadManager::NeedInScene (11A4F0)
bool PreloadManager::needInScene(uint movementId, uint sceneId) const {
	for (const PreloadEntry &item : _items) {
		if (item.sceneId == sceneId && item.movementId == movementId)
			return true;
	}
	return false;
}

// CPreloadManager::LoadScene (11ACB0)
void PreloadManager::loadScene(uint sceneId) {
	debugC(4, kDebugLoading, "CPreloadManager::LoadScene(), id = %s", g_ngi->gameIdToStr(sceneId).c_str());
	Scene *scene = g_ngi->findScene(sceneId);
	if (!scene)
		return;
	_pictures += scene->loadPictures();
	_anis += scene->loadAnis();
	_roamings += scene->loadRoamings(true);
	_additional += scene->loadAdditional();
	for (uint i = 0; i < _items.size(); i++) {
		if (sceneId == _items[i].sceneId) {
			_preloaded += scene->loadMovement(_items[i].aniId, _items[i].movementId);
			_loaded.push_back(_items[i]);
		}
	}
}

// CPreloadManager::UnloadScene (11A62C): the original skips the item after an erased one
void PreloadManager::unloadScene(uint sceneId) {
	debugC(4, kDebugLoading, "CPreloadManager::UnloadScene(), id = %s", g_ngi->gameIdToStr(sceneId).c_str());
	Scene *scene = g_ngi->findScene(sceneId);
	if (!scene)
		return;
	_pictures -= scene->unloadPictures();
	_anis -= scene->unloadAnis();
	_roamings -= scene->unloadRoamings(true);
	_additional -= scene->unloadAdditional();
	for (uint i = 0; i < _loaded.size(); i++) {
		if (sceneId == _loaded[i].sceneId) {
			_preloaded -= scene->unloadMovement(_loaded[i].aniId, _loaded[i].movementId);
			_loaded.remove_at(i);
			i++;
		}
	}
}

// CPreloadManager::SetScene (11AF5C)
void PreloadManager::setScene(uint sceneId) {
	debugC(4, kDebugLoading, "CPreloadManager::SetScene(), id = %s", g_ngi->gameIdToStr(sceneId).c_str());
	for (uint i = 0; i < g_ngi->_sceneStack.size(); i++) {
		Scene *stacked = g_ngi->getSceneInStack(i);
		_pictures -= stacked->unloadPictures();
		_anis -= g_ngi->getSceneInStack(i)->unloadAnis();
		_roamings -= g_ngi->getSceneInStack(i)->unloadRoamings(false);
		_additional -= g_ngi->getSceneInStack(i)->unloadAdditional();
	}
	Scene *scene = g_ngi->findScene(sceneId);
	if (!scene)
		return;
	for (uint j = 0; j < _loaded.size(); j++) {
		if (!needInScene(_loaded[j].movementId, sceneId)) {
			Scene *owner = g_ngi->findScene(_loaded[j].sceneId);
			if (owner)
				_preloaded -= owner->unloadMovement(_loaded[j].aniId, _loaded[j].movementId);
			_loaded.remove_at(j);
			j--;
		}
	}
	for (uint k = 0; k < _items.size(); k++) {
		if (sceneId == _items[k].sceneId) {
			_preloaded += scene->loadMovement(_items[k].aniId, _items[k].movementId);
			_loaded.push_back(_items[k]);
		}
	}
	_pictures += scene->loadPictures();
	_anis += scene->loadAnis();
	_roamings += scene->loadRoamings(false);
	_additional += scene->loadAdditional();
}

// CPreloadManager::PushScene (11B15C)
void PreloadManager::pushScene(uint sceneId) {
	debugC(4, kDebugLoading, "CPreloadManager::PushScene(), id = %s", g_ngi->gameIdToStr(sceneId).c_str());
	Scene *scene = g_ngi->findScene(sceneId);
	if (!scene)
		return;
	for (uint i = 0; i < _items.size(); i++) {
		if (sceneId == _items[i].sceneId) {
			_preloaded += scene->loadMovement(_items[i].aniId, _items[i].movementId);
			_loaded.push_back(_items[i]);
		}
	}
	_pictures += scene->loadPictures();
	_anis += scene->loadAnis();
	_roamings += scene->loadRoamings(false);
	_additional += scene->loadAdditional();
}

// CPreloadManager::PopScene (11A758): unloads the current scene, reloads the roamings below it;
// skips the item after an erased one like the original
void PreloadManager::popScene() {
	Scene *current = g_ngi->getCurrentScene();
	debugC(4, kDebugLoading, "CPreloadManager::PopScene(), id = %s", g_ngi->gameIdToStr(current->_sceneId).c_str());
	_pictures -= current->unloadPictures();
	_anis -= current->unloadAnis();
	_roamings -= current->unloadRoamings(false);
	_additional -= current->unloadAdditional();
	for (uint i = 0; i < _loaded.size(); i++) {
		if (static_cast<uint>(current->_sceneId) == _loaded[i].sceneId) {
			_preloaded -= current->unloadMovement(_loaded[i].aniId, _loaded[i].movementId);
			_loaded.remove_at(i);
			i++;
		}
	}
	for (uint i = 0; i + 1 < g_ngi->_sceneStack.size(); i++) {
		Scene *stacked = g_ngi->getSceneInStack(i);
		if (stacked)
			_roamings += stacked->loadRoamings(false);
	}
}

// CPreloadManager::StartGame (11ADDC)
void PreloadManager::startGame() {
	g_ngi->_inputController->load();
	loadInventory();
}

// CPreloadManager::LoadAll (11ADF0)
void PreloadManager::loadAll() {
	debugC(4, kDebugLoading, "CPreloadManager::LoadAll()");
	for (uint i = 0; i < g_ngi->_sceneStack.size(); i++) {
		Scene *scene = g_ngi->getSceneInStack(i);
		for (uint j = 0; j < _items.size(); j++) {
			if (static_cast<uint>(scene->_sceneId) == _items[j].sceneId) {
				const uint size = scene->loadMovement(_items[j].aniId, _items[j].movementId);
				if (size) {
					debugC(4, kDebugLoading, "CPreloadManager::LoadAll(), move = %s", g_ngi->gameIdToStr(_items[j].movementId).c_str());
					_loaded.push_back(_items[j]);
				}
				_preloaded += size;
			}
		}
		_pictures += scene->loadPictures();
		_anis += scene->loadAnis();
		_roamings += scene->loadRoamings(true);
		_additional += scene->loadAdditional();
		if (scene->_controller)
			scene->_controller->onResetRender();
	}
	g_ngi->_inputController->load();
	loadInventory();
}

// CPreloadManager::UnloadAll (11A8D0)
void PreloadManager::unloadAll() {
	debugC(4, kDebugLoading, "CPreloadManager::UnloadAll()");
	while (!_loaded.empty()) {
		Scene *scene = g_ngi->findScene(_loaded[0].sceneId);
		if (scene)
			_preloaded -= scene->unloadMovement(_loaded[0].aniId, _loaded[0].movementId);
		_loaded.remove_at(0);
	}
	for (uint i = 0; i < g_ngi->_sceneStack.size(); i++) {
		Scene *scene = g_ngi->getSceneInStack(i);
		_pictures -= scene->unloadPictures();
		_anis -= scene->unloadAnis();
		_roamings -= scene->unloadRoamings(true);
		_additional -= scene->unloadAdditional();
		if (scene->_controller)
			scene->_controller->onLostDevice();
	}
	g_ngi->_inputController->unload();
	unloadInventory();
	unloadFonts();
}

// CPreloadManager::LoadInventory (11ADC4), UnloadInventory (11A740): the inventory is scene 0
void PreloadManager::loadInventory() {
	if (g_ngi->_inventory)
		loadScene(0);
}

void PreloadManager::unloadInventory() {
	if (g_ngi->_inventory)
		unloadScene(0);
}

// CPreloadManager::LoadFonts (11A590) and UnloadFonts (11A5AC)
// CFontController::Load: every font of the language, kept; BitmapFont::load sends the progress
void PreloadManager::loadFonts() {
	const Common::Path directory = Common::Path("data/res_").appendInPlace(g_ngi->getResourceLocale()).join("Fonts");
	Common::ArchiveMemberList members;
	SearchMan.listMatchingMembers(members, directory.join("*.fnt"));
	Common::StringArray names;
	for (const Common::ArchiveMemberPtr &member : members)
		names.push_back(member->getFileName());
	Common::sort(names.begin(), names.end());
	for (const Common::String &name : names)
		g_ngi->getFont(name);
}

void PreloadManager::unloadFonts() {
	warning("STUB/untested: CFontController::Unload: the fonts are loaded when they are first used and kept");
}

// CPreloadManager::LoadRoamings (11A5C8)
void PreloadManager::loadRoamings() {
	_roamings += g_ngi->getCurrentScene()->loadRoamings(false);
}

// CPreloadManager::Render (11A238)
void PreloadManager::render(Graphics::ManagedSurface &target, const BitmapFont &font) const {
	const float million = 1000000.0f;
	const float all = (float)(_fonts + _pictures + _anis + _roamings + _moves + _preloaded);
	const Common::String lines[] = {
		Common::String::format("Fonts: %f", _fonts / million),
		Common::String::format("Pictures: %f", _pictures / million),
		Common::String::format("Anis: %f", _anis / million),
		Common::String::format("Roamings: %f", _roamings / million),
		Common::String::format("Moves: %f", _moves / million),
		Common::String::format("Preloaded: %f", _preloaded / million),
		Common::String::format("Additional: %f", _additional / million),
		Common::String::format("ALL: %f", all / million)
	};
	float y = 130.0f;
	for (const Common::String &line : lines) {
		font.print(target, line, 200.0f, y, 400.0f, 20.0f, BitmapFont::kAlignLeft, BitmapFont::kVerticalTop, XmlColor(), 0);
		y += y < 270.0f ? 20.0f : 0.0f;
	}
}

} // End of namespace NGI
