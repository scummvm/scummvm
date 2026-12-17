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

#include "common/archive.h"
#include "common/ptr.h"
#include "common/str.h"

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlnode.h"
#include "ngi/adv/fullpipe/mobile/settings.h"

namespace NGI {

Common::Path PathManager::resFilePath(const Common::String &name, bool locale) {
	const Common::String directory = locale ? Common::String::format("data/res_%s", g_ngi->getResourceLocale()) : "data/res";
	return Common::Path(directory).join(name);
}

Common::Path PathManager::makePicturePath(int sceneId, int pictureId, bool locale) {
	return resFilePath(Common::String::format("%08hu/%08hu.png", static_cast<uint16>(sceneId), static_cast<uint16>(pictureId)), locale);
}

Common::Path PathManager::makeStaticsPath(int sceneId, int aniId, int staticsId, bool locale) {
	return resFilePath(Common::String::format("%08hu/%08hu/%08hu.png", static_cast<uint16>(sceneId), static_cast<uint16>(aniId), static_cast<uint16>(staticsId)), locale);
}

Common::Path PathManager::makePhasePath(int sceneId, int aniId, int movementId, int index, bool locale) {
	return resFilePath(Common::String::format("%08hu/%08hu/%08hu/%08hu.%03d.png", static_cast<uint16>(sceneId), static_cast<uint16>(aniId),
		static_cast<uint16>(movementId), static_cast<uint16>(movementId), index), locale);
}

Common::Path PathManager::makeSoundPath(int sceneId, const Common::String &file, bool speech) {
	Common::Path path(speech ? Common::String::format("data/res_%s", g_ngi->getResourceLocale()) : "data/res");
	path = path.join(Common::String::format("Sounds/%08hu", static_cast<uint16>(sceneId)));
	if (speech)
		path = path.join("Talks");
	path = path.join(file);
	if (!SearchMan.hasFile(path))
		path = Common::Path("assets").join(path);
	return path;
}

// CPathManager::GetProgectPathInMyDoc (113494), without the platform folder (D120)
Common::String PathManager::projectPathInMyDoc(const Common::String &directory, const Common::String &subdirectory) {
	if (!subdirectory.empty())
		return subdirectory;

	// PP_ReplaceSlashes
	Common::String path = directory;
	for (uint i = 0; i < path.size(); i++) {
		if (path[i] == '\\')
			path.setChar('/', i);
	}
	return path;
}

// CPathManager::GetGlobalSavePath (1136A4)
Common::String PathManager::globalSavePath() {
	return projectPathInMyDoc("Saves", "");
}

// CPathManager::GetSavePath (113320)
Common::String PathManager::savePath(bool temp) {
	return g_ngi->settings().getCurSavePath(temp);
}

Common::Path PathManager::makeVideoPath(const Common::String &file, bool locale) {
	return resFilePath("Video/" + file, locale);
}

Dims textureSize(const Common::Path &path) {
	return g_ngi->_gameProject->_textureSizes.getValOrDefault(path);
}

// CRenderResources::LoadSizeInfo (11E950)
void loadTextureSizes(GameProject &project) {
	Common::ScopedPtr<XmlNode> main(loadXmlDocument(Common::Path("data/tex_data_main.xml")));
	if (!main)
		return;

	Common::Array<Common::Path> files;
	const XmlNode &list = main->child("FILES");
	for (uint i = 0; i < list.childCount(); i++)
		files.push_back(Common::Path(list[i].attrStr("path", ""), '\\'));

	for (const Common::Path &file : files) {
		Common::ScopedPtr<XmlNode> document(loadXmlDocument(Common::Path("data").join(file)));
		if (!document)
			continue;
		const XmlNode &sizes = document->child("TEX_DATA");
		for (uint i = 0; i < sizes.childCount(); i++) {
			const Common::Path path = Common::Path("data").join(Common::Path(sizes[i].attrStr("path", ""), '\\'));
			if (!project._textureSizes.contains(path))
				project._textureSizes[path] = Dims(sizes[i].attrInt("w", 0), sizes[i].attrInt("h", 0));
		}
	}
}

void createTexture(Texture &texture, const Common::Path &path) {
	if (g_ngi->_gameVersion >= 201501)
		texture.setPNG(path, textureSize(path));
	else
		texture.loadPNG(path, textureSize(path));
}

Texture *createTexture(const Common::Path &path) {
	if (g_ngi->_gameVersion >= 201501)
		return g_ngi->_renderResources->createTexture(path);
	Texture *texture = new Texture();
	createTexture(*texture, path);
	return texture;
}

} // End of namespace NGI
