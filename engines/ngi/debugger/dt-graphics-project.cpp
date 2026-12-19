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
#include "ngi/gameloader.h"
#include "ngi/scene.h"
#include "ngi/debugger/dt-graphics-data.h"
#include "ngi/debugger/dt-internal.h"

// a game that keeps several scenes of its project in memory (New Barmalei): every scene of the
// project is a source of the scene view, the ones that are not loaded are listed but empty

namespace NGI {
namespace DT {

static SceneTag *projectTag(uint index) {
	if (!g_ngi || !g_ngi->_game->keepsLoadedScenes() || !g_ngi->_gameProject || !g_ngi->_gameProject->_sceneTagList)
		return nullptr;

	SceneTagList *list = g_ngi->_gameProject->_sceneTagList.get();

	if (index >= list->size())
		return nullptr;

	SceneTagList::iterator it = list->begin();

	for (uint i = 0; i < index; i++)
		++it;

	return &*it;
}

static bool tagLoaded(const SceneTag *tag) {
	return tag && tag->_scene && tag->_initialized;
}

uint gfxProjectScenes(Common::Array<Common::String> &labels) {
	uint count = 0;

	for (SceneTag *tag = projectTag(0); tag; tag = projectTag(++count))
		labels.push_back(Common::String::format("Scene %d %s%s", tag->_sceneId, toUtf8(tag->_tag).c_str(), tagLoaded(tag) ? "" : " (not loaded)"));

	return count;
}

bool gfxProjectSignature(uint index, int &sceneId, uint &count) {
	SceneTag *tag = projectTag(index);

	if (!tagLoaded(tag))
		return false;

	sceneId = tag->_sceneId;
	count = tag->_scene->_pictureObjects.size() + tag->_scene->_aniObjects.size() + tag->_scene->_bigPictureArray.size();

	return true;
}

bool gfxProjectCollect(GfxSceneInfo &info, uint index) {
	SceneTag *tag = projectTag(index);

	if (!tagLoaded(tag))
		return false;

	gfxCollectSceneObjects(tag->_scene, tag->_sceneId, info);

	return true;
}

} // namespace DT
} // namespace NGI
