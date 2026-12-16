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

#ifndef NGI_FULLPIPE_MAP_H
#define NGI_FULLPIPE_MAP_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/gobject.h"
#include "ngi/xmlnode.h"

namespace Common {
class Serializer;
}

namespace NGI {

namespace Fullpipe {

/** MapItem (12 bytes) */
struct MapItem {
	int id = 0; // +0: the picture of the scene SC_MAP
	int state = 0; // +4: 1 = shown
	bool dontEnter = false; // +8
};

/** CMap: the state of the map pictures (visited scenes, pipes, forbidden scenes) */
class Map : public GObject {
public:
	Map();

	/** CMap::GetSavePath (155F54): map.sav */
	Common::String getSavePath(bool temp) override;
	/** CMap::CleanXml (155FF4): the pictures are hidden, the items are forgotten */
	void cleanXml() override;
	/** CMap::GetXmlData (156040) */
	void getXmlData(Common::String &text) override;
	/** CMap::SetXmlData (157B60) */
	void setXmlData(const XmlNode &node) override;
	/** the part of the ScummVM savegame: items and the map tutorial */
	void syncGame(Common::Serializer &s);
	/** CMap::Reset (157CB4): the map of a new game, the first scene and its pipe are shown */
	void reset();
	/** CMap::Update (157CD8): the shown scene and its entrance */
	void update(uint sceneId, uint entranceId);

	/** CMap::GetObjId, GetObjState: -1 for an index that is out of range */
	int getObjId(int index) const;
	int getObjState(int index) const;
	int getNumItems() const { return _items.size(); }
	/** CMap::GetMapItem: the index of the item with this picture id, -1 when there is none */
	int getMapItem(uint id) const;
	/** CMap::SetObjState (157C80): adds the item when there is none */
	void setObjState(uint id, uint state);
	void setDontEnter(uint id, bool dontEnter);
	bool isDontEnter(uint id) const;
	int getFirstEnterToSc13() const { return _firstEnterToSc13; }
	void setFirstEnterToSc13(int value) { _firstEnterToSc13 = value; }

private:
	Common::Array<MapItem> _items; // +8, +12
	int _firstEnterToSc13 = 0; // +20
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_FULLPIPE_MAP_H
