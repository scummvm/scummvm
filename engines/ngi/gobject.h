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

#ifndef NGI_GOBJECT_H
#define NGI_GOBJECT_H

#include "common/str.h"

#include "ngi/utils.h"

namespace NGI {

class XmlNode;

// CGObject: the base of what saves itself as XML (CGame, CScene, the game objects, the managers).
// The files are those of SaveFiles. The virtuals are the slots 1 to 8 of its vtable.
class GObject : public CObject {
public:
	/** CGObject::CGObject (FE9B4) */
	GObject();
	/** CGObject::CGObject(const CGObject *) (FE9DC): copies the serializable flag */
	explicit GObject(const GObject *source);

	/** CGObject::Init (FE930), slot 0 of the vtable; not virtual here (D119) */
	bool init(const XmlNode &node);
	/** CGObject::SaveXml (FE8D8): saves to the path of GetSavePath, the temp one for a snapshot */
	virtual void saveXml(bool temp);
	/** CGObject::LoadXml (FE904) */
	virtual void loadXml(bool temp);
	/** CGObject::SaveXmlToPath (FF1A0): the temp file is copied after a snapshot, else GetXmlData */
	virtual void saveXmlToPath(const Common::String &path);
	/** CGObject::LoadXmlToPath (FF550): SetXmlData of the first node, the snapshot is gone */
	virtual void loadXmlToPath(const Common::String &path);
	/** CGObject::CleanXml (ED09A): nothing */
	virtual void cleanXml() {}
	/** CGObject::GetSavePath (ED0C0): no file */
	virtual Common::String getSavePath(bool temp);
	/** CGObject::GetXmlData (ED09C): nothing; the text has the header, the nodes come after */
	virtual void getXmlData(Common::String &text) {}
	/** CGObject::SetXmlData (ED09E): nothing */
	virtual void setXmlData(const XmlNode &node) {}

	/** +4, XML "serializable" (default true) */
	bool _serializable;
	/** +5: the snapshot of the start of a queue is taken (OnStartQueue), a load clears it */
	bool _snapshotTaken;
};

} // End of namespace NGI

#endif // NGI_GOBJECT_H
