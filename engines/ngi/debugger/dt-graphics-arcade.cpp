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
#include "ngi/aw/lostpilots/classes.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/debugger/dt-graphics-data.h"

// lostpilots and vladimir: the pictures live in the scenes of the repositories (CProject::_repos),
// not in the current scene

namespace NGI {
namespace DT {

static Lostpilots::CProject *arcadeProject() {
	if (!g_ngi || !g_ngi->_game->hasRepositoryScenes())
		return nullptr;

	return Lostpilots::getProject();
}

uint gfxArcadeRepositories(Common::Array<Common::String> &labels) {
	Lostpilots::CProject *project = arcadeProject();

	if (!project)
		return 0;

	for (uint i = 0; i < project->_repos.size(); i++) {
		const Lostpilots::CRepository *repo = project->_repos[i];

		labels.push_back(Common::String::format("Repository %d %s%s", repo->getId(), repo->_fileName.c_str(), repo->isLoaded() ? "" : " (not loaded)"));
	}

	return project->_repos.size();
}

bool gfxArcadeSignature(uint index, int &sceneId, uint &count) {
	Lostpilots::CProject *project = arcadeProject();

	if (!project || index >= project->_repos.size() || !project->_repos[index]->_scene)
		return false;

	const Lostpilots::CRepository *repo = project->_repos[index];
	const Scene *scene = repo->_scene;

	sceneId = repo->getId();
	count = scene->_pictureObjects.size() + scene->_aniObjects.size() + scene->_bigPictureArray.size() + repo->_movements.size();

	return true;
}

bool gfxArcadeCollect(GfxSceneInfo &info, uint index) {
	Lostpilots::CProject *project = arcadeProject();

	if (!project || index >= project->_repos.size())
		return false;

	Lostpilots::CRepository *repo = project->_repos[index];

	if (!repo->_scene)
		return false;

	// the pack of a repository is %08d.nl of its id
	gfxCollectSceneObjects(repo->_scene, repo->getId(), info);

	info.name = repo->_fileName;
	info.sceneId = repo->getId();

	for (uint m = 0; m < repo->_movements.size(); m++) {
		const Lostpilots::CDxMovement *movement = repo->_movements[m];

		for (uint p = 0; p < movement->_phases.size(); p++) {
			const Lostpilots::CDxPhase *phase = movement->_phases[p];

			if (phase->_file.empty())
				continue;

			GfxSceneEntry entry;

			entry.group = Common::String::format("DX movement %d %s", movement->getId(), movement->_name.c_str());
			entry.label = Common::String::format("Phase %d", p);
			entry.member = phase->_file;
			entry.sceneId = repo->getId();
			entry.info = Common::String::format("offset %d, %d delay %d", phase->_ofsX, phase->_ofsY, phase->_delay);

			gfxAddSceneEntry(info, entry);
		}
	}

	info.sceneCount += repo->_movements.size();

	return true;
}

} // namespace DT
} // namespace NGI
