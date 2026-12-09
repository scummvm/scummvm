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

#ifndef NGI_PATHMANAGER_H
#define NGI_PATHMANAGER_H

#include "common/path.h"

#include "ngi/gfx.h"

namespace NGI {

class GameProject;

/** CPathManager: the names of the resources of the XML objects */
class PathManager {
public:
	/** CPathManager::GetResFilePath: data/res, data/res_<language> for a localized resource */
	static Common::Path resFilePath(const Common::String &name, bool locale);
	/** CPathManager::MakePicturePath (113910): scene/picture.png */
	static Common::Path makePicturePath(int sceneId, int pictureId, bool locale);
	/** CPathManager::MakeStaticsPath (1139A8): scene/animation/statics.png */
	static Common::Path makeStaticsPath(int sceneId, int aniId, int staticsId, bool locale);
	/** CPathManager::MakePhasePath (113A68): scene/animation/movement/movement.index.png */
	static Common::Path makePhasePath(int sceneId, int aniId, int movementId, int index, bool locale);
	/** CPathManager::MakeSoundPath (113B64): Sounds/scene/[Talks/]file */
	static Common::Path makeSoundPath(int sceneId, const Common::String &file, bool speech);
	/** CPathManager::GetVideoPath (113888): Video/file */
	static Common::Path makeVideoPath(const Common::String &file, bool locale);
	/** CPathManager::GetProgectPathInMyDoc (113494): no platform folder, the subdirectory wins */
	static Common::String projectPathInMyDoc(const Common::String &directory, const Common::String &subdirectory);
	/** CPathManager::GetGlobalSavePath (1136A4) */
	static Common::String globalSavePath();
	/** CPathManager::GetSavePath (113320): the folder of the current profile, "temp" for a snapshot */
	static Common::String savePath(bool temp);
};

/** CRender::CreateTexture: the file and the size of a texture of its own (statics, phases) */
void createTexture(Texture &texture, const Common::Path &path);
/** CRender::CreateTexture (11DAEA): the shared texture of the file (NGIEngine::_renderResources);
 * before 201509 a texture of its own that the caller owns */
Texture *createTexture(const Common::Path &path);
/** The size that tex_data_*.xml gives for the file */
Dims textureSize(const Common::Path &path);
/** CRenderResources::LoadSizeInfo (11E950): the first size of a path stays */
void loadTextureSizes(GameProject &project);

} // End of namespace NGI

#endif // NGI_PATHMANAGER_H
