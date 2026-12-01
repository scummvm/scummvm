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

#ifndef NGI_FULLPIPE_STATEMANAGER_H
#define NGI_FULLPIPE_STATEMANAGER_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/hash-str.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/str.h"

#include "ngi/xmlnode.h"

namespace NGI {

class GameVar;
class Interact;

/** CLogicState (8 bytes): a state name and its number (objstates.xml STATE title, num; help.xml) */
struct LogicState {
	Common::String _name; // +0: "title"
	int _value = 0;       // +4: "num"
};

/** CLogicItem (8 bytes): an ITEM of objstates.xml, the scene object that shows the state */
struct LogicItem {
	uint32 _id = 0;    // +0
	uint32 _scene = 0; // +4
};

/** CObjState (0x20 bytes): an OBJECT of objstates.xml, its possible states and the current one */
class ObjState {
public:
	ObjState();
	/** CObjState::CObjState(CXmlNode &) (19FAD0): title, curState, the ITEM and STATE children */
	explicit ObjState(const XmlNode &node);
	~ObjState();

	Common::String _title;                 // +0
	int _curState = 0;                     // +4
	Common::Array<LogicItem *> _items;     // +8
	Common::Array<LogicState *> _states;   // +20
};

/** CIntData (0x10 bytes): an INTERACTION of objstates.xml, active while objTitle is in objState */
struct IntData {
	Common::String _id;            // +0
	// +4: the interaction, null until found (CInteractionController::FindInteraction)
	Interact *_interact = nullptr;
	LogicState *_objState = nullptr;  // +8: objTitle / objState
	LogicState *_heroState = nullptr; // +12: heroTitle / heroState
};

/** CStateManager (CSingleton, CGObject): object states (objstates.xml) and the activity of
 *  the interactions that depend on them, see docs/android-statemanager-notes.md */
class StateManager {
public:
	StateManager();
	~StateManager();

	/** CStateManager::Init (1A1660): objstates.xml, OBJECT and INTERACTION nodes */
	bool init(const Common::Path &path);
	/** CStateManager::InitData (19F814): data.xml (unused here, scene data is in the GameVar) */
	bool initData(const Common::Path &path);
	/** CStateManager::GetRootData (19F7F8) */
	const XmlNode &getRootData(const char *name) const;

	/** CStateManager::GetStateId (19F8E0): state of the first object with the title, 0 if unknown */
	int getStateId(const Common::String &objTitle) const;
	/** CStateManager::GetObjStatePtr (19F916): the first object with the title */
	ObjState *getObjStatePtr(const Common::String &objTitle) const;
	/** CStateManager::GetLogicStatePtr (19F94A): the first state of the object with the title */
	LogicState *getLogicStatePtr(const ObjState *objState, const Common::String &stateTitle) const;
	/** CStateManager::GetStateValue (19F97E): 0 and a warning where the original would crash */
	int getStateValue(const Common::String &objTitle, const Common::String &stateTitle) const;
	/** CStateManager::GetState (19F9D4): title of the object's state, empty when none */
	Common::String getState(const Common::String &objTitle) const;

	/** CStateManager::SetState(name, int) (1A00FA), then SetActivity */
	void setState(const Common::String &objTitle, int state);
	/** CStateManager::SetState(name, name) (1A013E), then SetActivity */
	void setState(const Common::String &objTitle, const Common::String &stateTitle);
	/** CStateManager::SetActivity (1A0042) */
	void setActivity();
	/** CStateManager::SetStartStates (1A01B8): CLift::ResetButtons, start state of 83 objects */
	void setStartStates();
	/** CStateManager::CleanXml (1A155C, vtable slot CGObject::CleanXml): SetStartStates */
	void cleanXml();

	/** CStateManager::GetSavePath (19F864): CPathManager is not ported */
	Common::String getSavePath(bool flag) const;
	/** CStateManager::GetXmlData (19F3C8): OBJSTATES with OBJECT / STATE nodes as text */
	void getXmlData(Common::String &out) const;
	/** CStateManager::SetXmlData (19F5E8): the node OBJSTATES that GetXmlData wrote */
	void setXmlData(const XmlNode &node);

	// DEVIATION D-statemanager-1: objstates.xml is read before the scenes (the original loads
	// interactions in CGame::LoadInteractions first); unresolved ones are looked up per scene
	void resolveInteractions();

	// DEVIATION D-statemanager-2: saves keep the object states in the GameVar OBJSTATES (Windows
	// format), not states.sav; after a load the numbers are taken from it
	void syncFromGameVar(GameVar *states);

private:
	/** the GameVar OBJSTATES variable of the object follows its state number (D-statemanager-2) */
	void mirrorToGameVar(const ObjState *objState);

	typedef Common::HashMap<Common::String, Common::Array<IntData *> > IntDataMap;

	Common::Array<ObjState *> _objStates; // +8
	IntDataMap _intData;                  // +20: by object title (a std::map of vectors)
	Common::ScopedPtr<XmlNode> _document; // +44

	StateManager(const StateManager &);
	StateManager &operator=(const StateManager &);
};

} // End of namespace NGI

#endif // NGI_FULLPIPE_STATEMANAGER_H
