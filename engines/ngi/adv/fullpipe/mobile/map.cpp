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

#include "common/serializer.h"

#include "ngi/ngi.h"
#include "ngi/pathmanager.h"
#include "ngi/scene.h"
#include "ngi/xmlwriter.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/controllerhelpers.h"
#include "ngi/adv/fullpipe/mobile/map.h"
#include "ngi/adv/fullpipe/mobile/mapwindowcontroller.h"
#include "ngi/adv/fullpipe/mobile/statemanager.h"
#include "ngi/adv/fullpipe/objectnames.h"

namespace NGI {

namespace Fullpipe {

// CMap::CMap (156298): the vector of the items is empty, +20 is 0
Map::Map() {
}

// CMap::GetSavePath (155F54)
Common::String Map::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/map.sav";
}

// CMap::CleanXml (155FF4)
void Map::cleanXml() {
	for (uint i = 0; i < _items.size(); i++) {
		Scene *scene = g_ngi->findScene(SC_MAP);
		VisibleObject *picture = scene ? scene->findVisibleObject(_items[i].id, 0) : nullptr;
		if (picture)
			picture->_flags &= ~4;
	}
	_items.clear();
	_firstEnterToSc13 = 0;
}

// CMap::GetXmlData (156040): the items, then the tutorial of the controller of SC_MAP
void Map::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "MAPOBJECTS");
	xmlSerializeInt(text, "first_enter_sc13", _firstEnterToSc13);
	xmlStartChildren(text);
	for (const MapItem &item : _items) {
		xmlOpenNodeWithAttr(text, "MAPOBJECT");
		xmlSerializeU32(text, "id", item.id);
		xmlSerializeU32(text, "curState", item.state);
		xmlSerializeInt(text, "dont_enter", item.dontEnter);
		xmlCloseNodeWithAttr(text);
	}
	xmlCloseNode(text, "MAPOBJECTS");

	xmlOpenNodeWithAttr(text, "MAPTUTORIAL");
	Scene *scene = g_ngi->findScene(SC_MAP);
	xmlSerializeString(text, "state", static_cast<MapWindowController *>(scene->_controller.get())->tutorial());
	xmlCloseNodeWithAttr(text);
}

// CMap::SetXmlData (157B60)
void Map::setXmlData(const XmlNode &node) {
	_firstEnterToSc13 = node.attrInt("first_enter_sc13", 0);
	for (uint i = 0; i < node.childCount(); i++) {
		const Common::String name = node[i].name();
		if (name == "MAPOBJECT") {
			MapItem item;
			item.id = node[i].attrInt("id", 0);
			item.state = node[i].attrInt("curState", 0);
			item.dontEnter = node[i].attrBool("dont_enter", false);
			_items.push_back(item);
		} else if (name == "MAPTUTORIAL") {
			Scene *scene = g_ngi->findScene(SC_MAP);
			if (scene && scene->_controller)
				static_cast<MapWindowController *>(scene->_controller.get())->setTutorial(node[i].attrStr("state", ""));
		}
	}
}

// the part of the ScummVM savegame: the items and the tutorial of the scene SC_MAP
void Map::syncGame(Common::Serializer &s) {
	MapWindowController *controller = nullptr;
	Scene *scene = g_ngi->findScene(SC_MAP);
	if (scene && scene->_controller)
		controller = static_cast<MapWindowController *>(scene->_controller.get());

	s.syncAsSint32LE(_firstEnterToSc13);

	uint32 count = _items.size();
	s.syncAsUint32LE(count);
	if (s.isLoading())
		_items.resize(count);
	for (uint32 i = 0; i < count; i++) {
		s.syncAsSint32LE(_items[i].id);
		s.syncAsSint32LE(_items[i].state);
		s.syncAsByte(_items[i].dontEnter);
	}

	Common::String tutorial = controller ? controller->tutorial() : "TUTORIAL_USE_MAP";
	s.syncString(tutorial);
	if (s.isLoading() && controller)
		controller->setTutorial(tutorial);
}

// CMap::Reset (157CB4)
void Map::reset() {
	_items.clear();
	setObjState(PIC_MAP_S01, 1);
	setObjState(PIC_MAP_A13, 1);
}

// CMap::GetObjId (156308)
int Map::getObjId(int index) const {
	if (index >= 0 && index < (int)_items.size())
		return _items[index].id;
	return -1;
}

// CMap::GetObjState (156330)
int Map::getObjState(int index) const {
	if (index >= 0 && index < (int)_items.size())
		return _items[index].state;
	return -1;
}

// CMap::GetMapItem (156370)
int Map::getMapItem(uint id) const {
	for (uint i = 0; i < _items.size(); i++) {
		if ((uint)_items[i].id == id)
			return i;
	}
	return -1;
}

// CMap::SetObjState (157C80)
void Map::setObjState(uint id, uint state) {
	const int index = getMapItem(id);
	if (index == -1) {
		MapItem item;
		item.id = id;
		item.state = state;
		item.dontEnter = false;
		_items.push_back(item);
	} else {
		_items[index].state = state;
	}
}

// CMap::SetDontEnter (1563A0)
void Map::setDontEnter(uint id, bool dontEnter) {
	const int index = getMapItem(id);
	if (index != -1)
		_items[index].dontEnter = dontEnter;
}

// CMap::IsDontEnter (1563BA)
bool Map::isDontEnter(uint id) const {
	const int index = getMapItem(id);
	if (index == -1)
		return false;
	return _items[index].dontEnter;
}

// CMap::Update (157CD8): the order of the SetObjState calls is the order of the items
void Map::update(uint sceneId, uint entranceId) {
	switch (sceneId) {
	case SC_1:
		setObjState(PIC_MAP_S01, 1);
		if (entranceId == TrubaLeft)
			setObjState(PIC_MAP_A13, 1);
		else if (entranceId == TrubaUp)
			setObjState(PIC_MAP_P01, 1);
		break;
	case SC_2:
		setObjState(PIC_MAP_S02, 1);
		if (entranceId == TrubaLeft)
			setObjState(PIC_MAP_P01, 1);
		break;
	case SC_3:
		setObjState(PIC_MAP_S03, 1);
		break;
	case SC_4:
		setObjState(PIC_MAP_S04, 1);
		if (entranceId == TrubaRight)
			setObjState(PIC_MAP_P04, 1);
		break;
	case SC_5:
		setObjState(PIC_MAP_S05, 1);
		if (entranceId == TrubaLeft) {
			setObjState(PIC_MAP_P04, 1);
		} else if (entranceId == TrubaUp) {
			setObjState(PIC_MAP_P05, 1);
			setObjState(PIC_MAP_A11, 1);
		}
		break;
	case SC_6:
		setObjState(PIC_MAP_S06, 1);
		if (entranceId == TrubaUp)
			setObjState(PIC_MAP_A12, 1);
		break;
	case SC_7:
		setObjState(PIC_MAP_S07, 1);
		if (entranceId == TrubaLeft)
			setObjState(PIC_MAP_P18, 1);
		break;
	case SC_8:
		setObjState(PIC_MAP_S08, 1);
		if (entranceId == TrubaUp)
			setObjState(PIC_MAP_P11, 1);
		else if (entranceId == TrubaRight)
			setObjState(PIC_MAP_P18, 1);
		break;
	case SC_9:
		setObjState(PIC_MAP_S09, 1);
		if (entranceId == TrubaDown)
			setObjState(PIC_MAP_P11, 1);
		break;
	case SC_10:
		setObjState(PIC_MAP_S10, 1);
		if (entranceId == TrubaRight)
			setObjState(PIC_MAP_P02, 1);
		break;
	case SC_11:
		setObjState(PIC_MAP_S11, 1);
		if (entranceId == TrubaLeft)
			setObjState(PIC_MAP_P02, 1);
		break;
	case SC_12:
		setObjState(PIC_MAP_S12, 1);
		break;
	case SC_13:
		setObjState(PIC_MAP_S13, 1);
		if (entranceId == TrubaUp) {
			setObjState(PIC_MAP_P06, 1);
			setObjState(PIC_MAP_A10, 1);
		}
		break;
	case SC_14:
		setObjState(PIC_MAP_S14, 1);
		break;
	case SC_15:
		setObjState(PIC_MAP_S15, 1);
		if (entranceId == TrubaUp) {
			setObjState(PIC_MAP_P08, 1);
			setObjState(PIC_MAP_A14, 1);
		}
		break;
	case SC_16:
		setObjState(PIC_MAP_S16, 1);
		break;
	case SC_17:
		setObjState(PIC_MAP_S17, 1);
		break;
	case SC_18:
		setObjState(PIC_MAP_S1819, 1);
		if (entranceId == ENT_SC18_RTRUBA)
			setObjState(PIC_MAP_P14, 1);
		break;
	case SC_19:
		setObjState(PIC_MAP_S1819, 1);
		if (entranceId == ENT_SC19_RTRUBA3) {
			setObjState(PIC_MAP_P15, 1);
			setObjState(PIC_MAP_A09, 1);
		}
		break;
	case SC_20:
		setObjState(PIC_MAP_S20, 1);
		break;
	case SC_21:
		setObjState(PIC_MAP_S21, 1);
		if (entranceId == TrubaLeft) {
			setObjState(PIC_MAP_P15, 1);
			setObjState(PIC_MAP_A09, 1);
		} else if (entranceId == TrubaDown) {
			setObjState(PIC_MAP_A08, 1);
		}
		break;
	case SC_22:
		setObjState(PIC_MAP_S22, 1);
		break;
	case SC_23:
		if (g_ngi->_stateManager->getState(sO_UpperHatch_23) == sO_Opened) {
			setObjState(PIC_MAP_S23_1, 0);
			setObjState(PIC_MAP_S23_2, 1);
			setObjState(PIC_MAP_P07, 1);
		} else {
			setObjState(PIC_MAP_S23_1, 1);
			setObjState(PIC_MAP_S23_2, 0);
		}
		break;
	case SC_24:
		setObjState(PIC_MAP_S24, 1);
		if (entranceId == TrubaUp) {
			setObjState(PIC_MAP_A08, 1);
		} else if (entranceId == TrubaDown) {
			setObjState(PIC_MAP_P13, 1);
			setObjState(PIC_MAP_A07, 1);
		}
		break;
	case SC_25:
		setObjState(PIC_MAP_S25, 1);
		break;
	case SC_26:
		setObjState(PIC_MAP_S26, 1);
		if (entranceId == TrubaLeft) {
			setObjState(PIC_MAP_A06, 1);
		} else if (entranceId == TrubaUp) {
			setObjState(PIC_MAP_P13, 1);
			setObjState(PIC_MAP_A07, 1);
		}
		break;
	case SC_27:
		setObjState(PIC_MAP_S27, 1);
		break;
	case SC_28:
		setObjState(PIC_MAP_S28, 1);
		if (entranceId == TrubaRight)
			setObjState(PIC_MAP_A06, 1);
		break;
	case SC_29:
		setObjState(PIC_MAP_S29, 1);
		if (entranceId == TrubaUp)
			setObjState(PIC_MAP_A05, 1);
		break;
	case SC_30:
		setObjState(PIC_MAP_S30, 1);
		if (entranceId == TrubaLeft)
			setObjState(PIC_MAP_P09, 1);
		else if (entranceId == TrubaRight)
			setObjState(PIC_MAP_A04, 1);
		break;
	case SC_31:
		setObjState(PIC_MAP_S31_2, 1);
		if (g_ngi->_stateManager->getState(sO_Cactus) == sO_HasGrown)
			setObjState(PIC_MAP_S31_1, 1);
		if (entranceId == TrubaRight)
			setObjState(PIC_MAP_P09, 1);
		break;
	case SC_32:
		setObjState(PIC_MAP_S32_2, 1);
		if (g_ngi->_stateManager->getState(sO_Cactus) == sO_HasGrown)
			setObjState(PIC_MAP_S32_1, 1);
		break;
	case SC_33:
		setObjState(PIC_MAP_S33, 1);
		break;
	case SC_34:
		setObjState(PIC_MAP_S34, 1);
		if (entranceId == TrubaUp)
			setObjState(PIC_MAP_A03, 1);
		break;
	case SC_35:
		setObjState(PIC_MAP_S35, 1);
		if (entranceId == TrubaLeft)
			setObjState(PIC_MAP_A02, 1);
		else if (entranceId == TrubaDown)
			setObjState(PIC_MAP_A03, 1);
		break;
	case SC_36:
		setObjState(PIC_MAP_S36, 1);
		break;
	case SC_37:
		setObjState(PIC_MAP_S37, 1);
		setObjState(PIC_MAP_A01, 1);
		break;
	case SC_38:
		setObjState(PIC_MAP_S38, 1);
		setObjState(PIC_MAP_P10, 1);
		switch (entranceId) {
		case TrubaUp1:
			setObjState(PIC_MAP_P10, 1);
			break;
		case TrubaUp10:
			setObjState(PIC_MAP_P17, 1);
			break;
		case TrubaUp15:
			setObjState(PIC_MAP_P16, 1);
			break;
		case TrubaUp19:
			setObjState(PIC_MAP_P12, 1);
			break;
		default:
			break;
		}
		break;
	default:
		break;
	}
}

} // End of namespace Fullpipe

} // End of namespace NGI
