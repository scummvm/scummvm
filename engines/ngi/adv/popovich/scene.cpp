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
#include "ngi/ngiarchive.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"

namespace NGI {

// SceneTag_ctor (42DC40)
SceneTag::SceneTag(Scene *scene) :
	_scene(scene),
	_sceneId(scene->_sceneId),
	_initialized(false) {}

namespace Popovich {

// Scene_ctorDefault (42CD00)
PopScene::PopScene() : _lib(nullptr), _sounds(nullptr) {}

PopScene::~PopScene() {
	SoundList_destroy(_sounds);

	// the library is the scene's; the NGIArchive destructor clears the current library of the engine
	NGIArchive *current = g_ngi->_currArchive;

	delete _lib;
	g_ngi->_currArchive = current == _lib ? nullptr : current;
}

// Scene_findGridObjectAtPos (42CAE0)
GridObject *PopScene::findGridObjectAtPos(int x, int y) const {
	for (uint i = 0; i < _gridList._list.size(); i++) {
		GridObject *grid = _gridList._list[i];

		if ((grid->_objectFlags & 0x100) && (grid->_flags & 4) && grid->getCellValue(x, y) != 0)
			return grid;
	}

	return nullptr;
}

// Scene_getGridObjectById (42CB30)
GridObject *PopScene::getGridObjectById(int16 id) const {
	return _gridList.getById(id);
}

// Scene_updateAnis (42D9E0)
bool PopScene::update(int counterdiff) {
	bool changed = Scene::update(counterdiff);

	if (_popovichDialogs)
		_popovichDialogs->update();

	return changed;
}

// Scene_draw (42DA20)
void PopScene::draw() {
	updateScrolling();

	drawObjects();

	if (_popovichDialogs)
		_popovichDialogs->render();
}

void PopScene::render(bool clear) {
	if (clear)
		g_ngi->_backgroundSurface.clear(0);

	draw();
}

// Scene_initAnisSecond (42DB50)
void PopScene::initAnisSecond() {
	for (uint i = 0; i < _aniObjects.size(); i++)
		_aniObjects[i]->loadMovements();
}

// Scene_setLibHandle (42DB70)
void PopScene::setLibHandle(NGIArchive *archive) {
	_lib = archive;
	g_ngi->_currArchive = archive;
}

// Scene_restoreLibHandle (42DB90)
void PopScene::restoreLibHandle() {
	g_ngi->_currArchive = _lib;
}

// GameProject_ctorDefault (42E240)
GameProject *GameProject_ctorDefault() {
	GameProject *project = new GameProject();

	g_ngi->_pictureScale = 8;

	return project;
}

// SceneTagList_addScene (42E7E0)
void SceneTagList_addScene(SceneTagList *list, Scene *scene) {
	list->push_back(SceneTag());

	SceneTag &tag = list->back();

	tag._scene = scene;
	tag._sceneId = scene->_sceneId;
}

// SceneTagList_add (42E850): the list takes the scene of the tag
void SceneTagList_add(SceneTagList *list, SceneTag *tag) {
	list->push_back(SceneTag());

	SceneTag &added = list->back();

	added._tag = tag->_tag;
	added._sceneId = tag->_sceneId;
	added._scene = tag->_scene;
	added._initialized = tag->_initialized;
	tag->_scene = nullptr;

	delete tag;
}

// findSceneTag (4316E0)
SceneTag *findSceneTag(int sceneId) {
	return g_ngi->_gameProject->findSceneTag(static_cast<int16>(sceneId));
}

// findScene (431670): the last tag of the id counts
Scene *findScene(int sceneId) {
	Scene *result = nullptr;

	for (SceneTag &tag : *g_ngi->_gameProject->_sceneTagList) {
		if (tag._sceneId != static_cast<int16>(sceneId))
			continue;

		if (tag._scene) {
			result = tag._scene;
		} else if (GameLoader_loadSceneXml(g_ngi->_gameLoader.get(), sceneId)) {
			result = GameLoader_getOrLoadScene(g_ngi->_gameLoader.get(), sceneId);
		}
	}

	return result;
}

// genNlFileName (431900)
Common::String genNlFileName(int id) {
	return Common::String::format("%08i.nl", id);
}

// genSceneAssetPath (431920)
Common::String genSceneAssetPath(int sceneId, int number) {
	return Common::String::format("%08i\\%08i.%03i", sceneId, sceneId, number);
}

// genNlsFileName (431940)
Common::String genNlsFileName(int id) {
	return Common::String::format("%08i.nls", id);
}

// genSoundFileName (431960): the name of the id is "unknown" when the table has none
Common::String genSoundFileName(int dirId, int id, const char *title, int flags) {
	Common::String dir = g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(dirId));

	if (dir.empty())
		dir = "unknown";

	if (flags & 2)
		return Common::String::format("SOUNDS\\%s\\TALKS\\%08i_%.50s.wav", dir.c_str(), id, title);

	return Common::String::format("SOUNDS\\%s\\%08i_%.50s.wav", dir.c_str(), id, title);
}

// genWavFileName (4319F0)
Common::String genWavFileName(int id) {
	return Common::String::format("%08i.wav", id);
}

} // End of namespace Popovich

} // End of namespace NGI
