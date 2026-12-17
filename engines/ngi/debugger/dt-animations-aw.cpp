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
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/lostpilots/classes.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-animations-data.h"

namespace NGI {
namespace DT {

// lostpilots and vladimir keep the animations of a location in a repository (CRepository),
// the NGI scene of a repository file; the objects of the game are copies of those.

Scene *awRepositoryScene(int repositoryId) {
	Lostpilots::CProject *project = Lostpilots::getProject();

	if (!project)
		return nullptr;

	for (Lostpilots::CRepository *repo : project->_repos) {
		if (repo && repo->getId() == repositoryId)
			return repo->_scene;
	}

	return nullptr;
}

Common::String awIdName(int id) {
	Lostpilots::CProject *project = Lostpilots::getProject();

	return project ? project->_symbols.findName(static_cast<uint16>(id)) : Common::String();
}

void awRepositories(Common::Array<AnimSceneInfo> &result) {
	Lostpilots::CProject *project = Lostpilots::getProject();

	if (!project)
		return;

	Lostpilots::CRepository *shown = Lostpilots::Project_getCurrentSceneRepo(project);

	for (Lostpilots::CRepository *repo : project->_repos) {
		if (!repo)
			continue;

		AnimSceneInfo info;

		info.sceneId = repo->getId();
		info.name = toUtf8(repo->_name.empty() ? repo->_fileName : repo->_name);
		info.current = repo == shown;
		info.source = repo->isLoaded() ? kAnimSceneMemory : kAnimSceneNone;
		result.push_back(info);
	}
}

} // namespace DT
} // namespace NGI
