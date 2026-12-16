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

#include "common/ptr.h"

#include "ngi/ngi.h"
#include "ngi/gobject.h"
#include "ngi/pathmanager.h"
#include "ngi/savefiles.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"

namespace NGI {

// CGObject::CGObject (FE9B4)
GObject::GObject() : _serializable(true), _snapshotTaken(false) {
}

// CGObject::CGObject (FE9DC)
GObject::GObject(const GObject *source) : _serializable(true), _snapshotTaken(false) {
	if (source)
		_serializable = source->_serializable;
}

// CGObject::Init (FE930)
bool GObject::init(const XmlNode &node) {
	_snapshotTaken = false;
	_serializable = node.attrBool("serializable", true);
	return _serializable;
}

// CGObject::SaveXml (FE8D8)
void GObject::saveXml(bool temp) {
	saveXmlToPath(getSavePath(temp));
}

// CGObject::LoadXml (FE904)
void GObject::loadXml(bool temp) {
	loadXmlToPath(getSavePath(temp));
}

// CGObject::SaveXmlToPath (FF1A0)
void GObject::saveXmlToPath(const Common::String &path) {
	SaveFiles &files = g_ngi->saveFiles();

	if (_snapshotTaken) {
		const uint slash = path.rfind('/');
		const Common::String file = path.substr(slash == Common::String::npos ? 0 : slash + 1);
		Common::String text;

		// the snapshot of the temp folder is committed to the file
		if (files.read(PathManager::projectPathInMyDoc("", "temp") + "/" + file, text) && !text.empty() && !path.empty())
			files.write(path, text);
		return;
	}

	if (path.empty())
		return;

	Common::String text;
	xmlCreateHeader(text);
	getXmlData(text);
	if (!text.empty())
		files.write(path, text);
}

// CGObject::LoadXmlToPath (FF550)
void GObject::loadXmlToPath(const Common::String &path) {
	if (path.empty())
		return;

	Common::String text;
	if (g_ngi->saveFiles().read(path, text)) {
		Common::ScopedPtr<XmlNode> document(parseXmlDocument(text, path));

		if (document && document->childCount() != 0)
			setXmlData(*document->first());
	}
	_snapshotTaken = false;
}

// CGObject::GetSavePath (ED0C0)
Common::String GObject::getSavePath(bool temp) {
	return Common::String();
}

} // End of namespace NGI
