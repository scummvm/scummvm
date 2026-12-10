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

#ifndef NGI_PRELOADMANAGER_H
#define NGI_PRELOADMANAGER_H

#include "common/array.h"

namespace Graphics { class ManagedSurface; }

namespace NGI {

class BitmapFont;
class Scene;
class XmlNode;

/** A movement kept in memory for a scene (PreloadItem: scene, animation, movement) */
struct PreloadEntry {
	uint sceneId;
	uint aniId;
	uint movementId;
};

/** CPreloadManager: loads and frees the scene textures (CGame::DoSetScene calls SetScene) */
class PreloadManager {
	friend struct LoadDump;

public:
	PreloadManager();
	~PreloadManager();

	/** CPreloadManager::AddItem (11AA40): false when the scene has the item already */
	bool addItem(uint sceneId, uint aniId, uint movementId);
	/** CPreloadManager::AddItems (11AB0C): the ITEMs of a PRELOAD node of the scene */
	void addItems(Scene *scene, const XmlNode &node);
	/** CPreloadManager::PushToPreload (11AC60): the movement is added and loaded now */
	void pushToPreload(Scene *scene, uint aniId, uint movementId);
	/** CPreloadManager::IsPreloaded (11A530): a movement with this id is loaded for a scene */
	bool isPreloaded(uint movementId) const;
	/** CPreloadManager::NeedInScene (11A4F0): the PRELOAD list has the movement for that scene */
	bool needInScene(uint movementId, uint sceneId) const;

	/** CPreloadManager::LoadScene (11ACB0) and UnloadScene (11A62C) */
	void loadScene(uint sceneId);
	void unloadScene(uint sceneId);
	/** CPreloadManager::SetScene (11AF5C) */
	void setScene(uint sceneId);
	/** CPreloadManager::PushScene (11B15C) and PopScene (11A758) */
	void pushScene(uint sceneId);
	void popScene();
	/** CPreloadManager::StartGame (11ADDC), LoadAll (11ADF0), UnloadAll (11A8D0) */
	void startGame();
	void loadAll();
	void unloadAll();
	void loadInventory();
	void unloadInventory();
	void loadFonts();
	void unloadFonts();
	/** CPreloadManager::LoadRoamings (11A5C8): the roamings of the current scene */
	void loadRoamings();
	/** CPreloadManager::OnLoadMove (11A564) and OnUnloadMove (11A57A) */
	void onLoadMove(uint size) { _moves += size; }
	void onUnloadMove(uint size) { _moves -= size; }
	/** CPreloadManager::Render (11A238): the counters in millions of bytes */
	void render(Graphics::ManagedSurface &target, const BitmapFont &font) const;

private:
	Common::Array<PreloadEntry> _items; // +8, the PRELOAD lists of all the scenes
	Common::Array<PreloadEntry> _loaded; // +20, the items that are in memory
	float _fonts = 0; // +32
	float _pictures = 0; // +36
	float _anis = 0; // +40
	float _roamings = 0; // +44
	float _preloaded = 0; // +48
	float _moves = 0; // +52
	float _additional = 0; // +56
};

} // End of namespace NGI

#endif // NGI_PRELOADMANAGER_H
