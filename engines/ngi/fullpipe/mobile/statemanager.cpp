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

#include "common/debug.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/interaction.h"
#include "ngi/objects.h"
#include "ngi/utils.h"
#include "ngi/fullpipe/mobile/controllerhelpers.h"
#include "ngi/fullpipe/lift.h"
#include "ngi/fullpipe/objectnames.h"
#include "ngi/fullpipe/mobile/statemanager.h"

namespace NGI {

namespace {

// CIDList::FindId: 0 for an unknown name
uint32 findId(const char *name) {
	uint32 id = 0;
	if (name[0] && g_ngi->_gameProject)
		g_ngi->_gameProject->_objectIds.findId(name, id);
	return id;
}

// CInteractionController::FindInteraction(id, 0, 0) (106F58): the first interaction with the name
Interact *findInteraction(const Common::String &id) {
	if (!g_ngi->_gameLoader || !g_ngi->_gameLoader->_interactionController)
		return nullptr;
	return g_ngi->_gameLoader->_interactionController->findInteractionByName(id);
}

// CXmlWriter (XmlOpenNodeWithAttr FF438, XmlStartChildren FE988, XmlSerializeString FF118,
// XmlSerializeU32 FEA4C, XmlCloseNodeWithAttr FE95C, XmlCloseNode FF4E8): the text is one string,
// every part starts with the separator its kind needs when the string is not empty
void xmlOpenNodeWithAttr(Common::String &out, const char *name) {
	if (!out.empty())
		out += "\n";
	out += "<";
	out += name;
}

void xmlStartChildren(Common::String &out) {
	if (!out.empty())
		out += " ";
	out += ">";
}

void xmlSerializeString(Common::String &out, const char *name, const Common::String &value) {
	if (!out.empty())
		out += " ";
	out += Common::String::format("%s=\"%s\"", name, value.c_str());
}

void xmlSerializeU32(Common::String &out, const char *name, int value) {
	if (!out.empty())
		out += " ";
	out += Common::String::format("%s=\"%d\"", name, value);
}

void xmlCloseNodeWithAttr(Common::String &out) {
	if (!out.empty())
		out += " ";
	out += "/>";
}

void xmlCloseNode(Common::String &out, const char *name) {
	if (!out.empty())
		out += "\n";
	out += "</";
	out += name;
	out += ">";
}

// CStateManager::SetStartStates (1A01B8): object and state title, in the original order
struct StartState {
	const char *object;
	const char *state;
};

const StartState startStates[] = {
	{ sO_Dude, sO_NotCarryingEgg }, // Дядя: Яйцо не несет
	{ sO_EggCracker, sO_DidNotCrackEgg }, // Яйцекол: Не колол яйцо
	{ sO_GuvTheDrawer, sO_Awaken }, // Дядя-ящик: Бодрствует
	{ sO_EggGulper, sO_First }, // Яйцеглот: Первый
	{ sO_EggGulperGaveCoin, sO_No }, // Яйцеглот отдал монету: Нет
	{ sO_Jar_4, sO_OnTheSpring }, // Банка_4: На пружине
	{ sO_GulpedEgg, sO_NotPresent }, // Проглоченное яйцо: Отсутствует
	{ sO_WeirdWacko, sO_InGlasses }, // Отмороженный: В очках
	{ sO_TummyTrampie, sO_IsDrinking }, // Батута: Пьет
	{ sO_StairsUp_8, sO_NotBroken }, // Лестница сверху_8: Цела
	{ sO_HareTheNooksiter, sO_WithHandle }, // Вуглусед: С ручкой
	{ sO_Elephantine, sO_WithBoot }, // Девочка-слоник: С башмаком
	{ sO_Fly_12, "0" }, // Муха_12: 0
	{ sO_ClockAxis, sO_IsNotAvailable }, // Ось часов: Недоступна
	{ sO_ClockHandle, sO_In_7 }, // Ручка от часов: В_7
	{ sO_BigMumsy, sO_IsSleeping }, // Мамаша: Спит
	{ sO_CoinSlot_1, sO_Empty }, // Монетоприемник 1: Пуст
	{ sO_FriesPit, sO_WithApple }, // Норка козявки: С яблоком
	{ sO_Jug, sO_Blocked }, // Горшок: Блокирован
	{ sO_RightStairs_9, sO_IsClosed }, // Правая лестница_9: Закрыта
	{ sO_Pipe_9, sO_WithJug }, // Труба_9: С горшком
	{ sO_Inflater, sO_WithGum }, // Надуватель: С жвачкой
	{ sO_Swingie, sO_IsSwinging }, // Качеленя: Катается
	{ sO_DudeHasJumped, sO_No }, // Дядя прыгал: Нет
	{ sO_Bridge, sO_Convoluted }, // Мост: Свернут
	{ sO_Guardian, sO_OnRight }, // Сторож: Справа
	{ sO_Grandma, sO_In_14 }, // Бабуля: В_14
	{ sO_Boot_15, sO_NotPresent }, // Ботинок_15: Отсутствует
	{ sO_LeftPipe_15, sO_IsOpened }, // Левая труба_15: Открыта
	{ sO_Pedestal_16, sO_IsFree }, // Тумба_16: Свободна
	{ sO_Cup, sO_InSmokeRoom }, // Кружка: В курилке
	{ sO_Pedestal_17, sO_IsFree }, // Тумба_17: Свободна
	{ sO_UsherHand, sO_WithoutCoin }, // Рука Билетерши: Без монеты
	{ sO_RightPipe_17, sO_IsClosed }, // Правая труба_17: Закрыта
	{ sO_Fly_17, "1" }, // Муха_17: 1
	{ sO_Girl, sO_IsSwinging }, // Девочка: Катается
	{ sO_Sugar, sO_Present }, // Сахарок: Есть
	{ sO_Janitors, sO_Together }, // Уборщики: Вдвоем
	{ sO_Bag_22, sO_NotFallen }, // Мешок_22: Не падал
	{ sO_Grandpa, sO_InSock }, // Дедушка: В носке
	{ sO_CoinSlot_22, sO_Empty }, // Монетоприемник_22: Пуст
	{ sO_UpperHatch_23, sO_Closed }, // Верхний люк_23: Закрыт
	{ sO_LowerHatch_23, sO_Closed }, // Нижний люк_23: Закрыт
	{ sO_Lever_23, sO_NotTaken }, // Рычаг_23: Не взят
	{ sO_LeverHandle_23, sO_WithoutStool }, // Рукоятка рычага_23: Без табуретки
	{ sO_LowerPipe_21, sO_IsClosed }, // Нижняя труба_21: Закрыта
	{ sO_StairsDown_24, sO_IsOpened }, // Лестница вниз_24: Открыта
	{ sO_Hatch_26, sO_Closed }, // Люк_26: Закрыт
	{ sO_Sock_26, sO_NotHanging }, // Носок_26: Не висит
	{ sO_LeftPipe_26, sO_IsClosed }, // Левая труба_26: Закрыта
	{ sO_Valve1_26, sO_Opened }, // Вентиль1_26: Открыт
	{ sO_Valve2_26, sO_Closed }, // Вентиль2_26: Закрыт
	{ sO_Valve3_26, sO_Closed }, // Вентиль3_26: Закрыт
	{ sO_Valve4_26, sO_Closed }, // Вентиль4_26: Закрыт
	{ sO_Valve5_26, sO_Opened }, // Вентиль5_26: Открыт
	{ sO_Pool, sO_Overfull }, // Бассейн: Переполнен
	{ sO_Board_25, sO_NearDudesStairs }, // Доска_25: У Дяди на лестнице
	{ sO_Driver, sO_WithSteering }, // Водила: С рулем
	{ sO_Maid, sO_WithSwab }, // Уборщица: Со шваброй
	{ sO_LeftPipe_29, sO_IsClosed }, // Левая труба_29: Закрыта
	{ sO_LeftPipe_30, sO_IsClosed }, // Левая труба_30: Закрыта
	{ sO_Leg, sO_ShowingHeel }, // Нога: Показывает пятку
	{ sO_Tub, sO_EmptyShe }, // Кадка: Пустая
	{ sO_Cactus, sO_NotGrown }, // Кактус: Не вырос
	{ sO_Fireman, sO_WithHose }, // Пожарник: Со шлангом
	{ sO_Cube, sO_In_33 }, // Кубик: В_33
	{ sO_MommyOfHandle_32, sO_WithoutHandle }, // Мама ручки_32: Без ручки
	{ sO_Pedestal_33, sO_IsFree }, // Тумба_33: Свободна
	{ sO_Valve_34, "\xd1\x20\xf2\xe0\xe1\xf3\xf0\xe5\xf2\xea\xee\xe9" }, // Вентиль_34: С табуреткой
	{ sO_Stool_34, sO_WithoutDrawer }, // Табурет_34: Без ящика
	{ sO_Plank_34, sO_Passive }, // Доска_34: Пассивна
	{ sO_Hatch_34, sO_Closed }, // Люк_34: Закрыт
	{ sO_Valve_35, sO_TurnedOff }, // Кран_35: Выключен
	{ sO_Carpet_35, sO_CannotTake }, // Коврик_35: Нельзя взять
	{ sO_CoinSlot_35, sO_WithCoin }, // Монетоприемник_35: С монетой
	{ sO_BellyInflater, sO_WithCork }, // Пузодув: С пробкой
	{ sO_Jawcrucnher, sO_WithoutCarpet }, // Ротохрус: Без коврика
	{ sO_Guard_1, sO_On }, // Страж 1: Вкл
	{ sO_Guard_2, sO_On }, // Страж 2: Вкл
	{ sO_Guard_3, sO_On }, // Страж 3: Вкл
	{ sO_Bottle_38, sO_OnTheTable }, // Бутылка_38: На столе
	{ sO_Boss, sO_WithHammer }, // Главарь: С молотком
	// Табурет_23: Не забираем
	{ "\xd2\xe0\xe1\xf3\xf0\xe5\xf2\x5f\x32\x33", "\xcd\xe5\x20\xe7\xe0\xe1\xe8\xf0\xe0\xe5\xec" },
};

} // End of anonymous namespace

// CObjState::CObjState() (19F738)
ObjState::ObjState() {
}

// CObjState::CObjState(CXmlNode &) (19FAD0)
ObjState::ObjState(const XmlNode &node) {
	_title = node.attrStr("title", "");
	_curState = node.attrInt("curState", 0);
	for (uint i = 0; i < node.childCount(); i++) {
		const Common::String name = node[i].name();
		if (name == "ITEM") {
			LogicItem *item = new LogicItem;
			item->_id = findId(node[i].attrStr("id", ""));
			item->_scene = findId(node[i].attrStr("scene", ""));
			_items.push_back(item);
		} else if (name == "STATE") {
			LogicState *state = new LogicState;
			state->_name = node[i].attrStr("title", "");
			state->_value = node[i].attrInt("num", 0);
			_states.push_back(state);
		}
	}
}

// CObjState::~CObjState (19F794)
ObjState::~ObjState() {
	for (uint i = 0; i < _items.size(); i++)
		delete _items[i];
	for (uint i = 0; i < _states.size(); i++)
		delete _states[i];
}

// CStateManager::CStateManager (19FDB8)
StateManager::StateManager() {
}

// CStateManager::~CStateManager (1A1564)
StateManager::~StateManager() {
	for (uint i = 0; i < _objStates.size(); i++)
		delete _objStates[i];
	for (IntDataMap::iterator it = _intData.begin(); it != _intData.end(); ++it) {
		Common::Array<IntData *> &list = it->_value;
		for (uint i = 0; i < list.size(); i++) {
			delete list[i]->_objState;
			delete list[i]->_heroState;
			delete list[i];
		}
	}
}

// CStateManager::Init (1A1660)
bool StateManager::init(const Common::Path &path) {
	Common::ScopedPtr<XmlNode> document(loadXmlDocument(path));
	if (!document) {
		warning("Could not read %s", path.toString().c_str());
		return false;
	}

	const XmlNode &root = document->first();
	for (uint i = 0; i < root.childCount(); i++) {
		const Common::String name = root[i].name();
		if (name == "OBJECT") {
			_objStates.push_back(new ObjState(root[i]));
		} else if (name == "INTERACTION") {
			IntData *data = new IntData;
			data->_objState = new LogicState;
			data->_heroState = new LogicState;
			data->_objState->_name = root[i].attrStr("objTitle", "");
			data->_objState->_value = root[i].attrInt("objState", 0);
			data->_heroState->_name = root[i].attrStr("heroTitle", "");
			data->_heroState->_value = root[i].attrInt("heroState", 0);
			data->_id = root[i].attrStr("id", "");
			data->_interact = findInteraction(data->_id);
			if (!data->_interact)
				data->_interact = findInteraction(data->_id);
			// std::map::find / insert: the list of the interactions of the object title
			_intData[data->_objState->_name].push_back(data);
		}
	}

	debugC(1, kDebugXML, "StateManager: %u objects, %u object titles with interactions in %s", _objStates.size(), _intData.size(), path.toString().c_str());
	return true;
}

// CStateManager::InitData (19F814)
bool StateManager::initData(const Common::Path &path) {
	_document.reset(loadXmlDocument(path));
	return _document.get() != nullptr;
}

// CStateManager::GetRootData (19F7F8)
const XmlNode &StateManager::getRootData(const char *name) const {
	static const XmlNode emptyNode;
	if (!_document)
		return emptyNode;
	return _document->child("DATA").child(name);
}

// CStateManager::GetStateId (19F8E0)
int StateManager::getStateId(const Common::String &objTitle) const {
	for (uint i = 0; i < _objStates.size(); i++) {
		if (_objStates[i]->_title == objTitle)
			return _objStates[i]->_curState;
	}
	return 0;
}

// CStateManager::GetObjStatePtr (19F916)
ObjState *StateManager::getObjStatePtr(const Common::String &objTitle) const {
	for (uint i = 0; i < _objStates.size(); i++) {
		if (_objStates[i]->_title == objTitle)
			return _objStates[i];
	}
	return nullptr;
}

// CStateManager::GetLogicStatePtr (19F94A)
LogicState *StateManager::getLogicStatePtr(const ObjState *objState, const Common::String &stateTitle) const {
	for (uint i = 0; i < objState->_states.size(); i++) {
		if (objState->_states[i]->_name == stateTitle)
			return objState->_states[i];
	}
	return nullptr;
}

// CStateManager::GetStateValue (19F97E)
int StateManager::getStateValue(const Common::String &objTitle, const Common::String &stateTitle) const {
	const ObjState *objState = getObjStatePtr(objTitle);
	const LogicState *state = objState ? getLogicStatePtr(objState, stateTitle) : nullptr;
	if (!state) {
		// the original reads through the null pointer here
		warning("StateManager::getStateValue: no state \"%s\" of the object \"%s\"", transCyrillic(stateTitle), transCyrillic(objTitle));
		return 0;
	}
	return state->_value;
}

// CStateManager::GetState (19F9D4)
Common::String StateManager::getState(const Common::String &objTitle) const {
	for (uint i = 0; i < _objStates.size(); i++) {
		const ObjState *objState = _objStates[i];
		if (objState->_title != objTitle)
			continue;
		for (uint j = 0; j < objState->_states.size(); j++) {
			if (objState->_curState == objState->_states[j]->_value)
				return objState->_states[j]->_name;
		}
	}
	return Common::String();
}

// CStateManager::SetState(std::string, int) (1A00FA)
void StateManager::setState(const Common::String &objTitle, int state) {
	for (uint i = 0; i < _objStates.size(); i++) {
		if (_objStates[i]->_title == objTitle) {
			_objStates[i]->_curState = state;
			debugC(1, kDebugSceneLogic, "StateManager::setState: \"%s\" = %d", transCyrillic(objTitle), state);
			mirrorToGameVar(_objStates[i]);
			setActivity();
			return;
		}
	}
}

// CStateManager::SetState(std::string, std::string) (1A013E)
void StateManager::setState(const Common::String &objTitle, const Common::String &stateTitle) {
	for (uint i = 0; i < _objStates.size(); i++) {
		ObjState *objState = _objStates[i];
		if (objState->_title != objTitle)
			continue;
		for (uint j = 0; j < objState->_states.size(); j++) {
			if (objState->_states[j]->_name == stateTitle) {
				objState->_curState = objState->_states[j]->_value;
				debugC(1, kDebugSceneLogic, "StateManager::setState: \"%s\" = \"%s\" (%d)", transCyrillic(objTitle), transCyrillic(stateTitle), objState->_curState);
				mirrorToGameVar(objState);
				setActivity();
				return;
			}
		}
	}
}

// CStateManager::SetActivity (1A0042)
void StateManager::setActivity() {
	int active = 0;
	int inactive = 0;
	for (uint i = 0; i < _objStates.size(); i++) {
		IntDataMap::iterator it = _intData.find(_objStates[i]->_title);
		if (it == _intData.end())
			continue;
		// the original copies the vector of the object title
		const Common::Array<IntData *> list = it->_value;
		for (uint j = 0; j < list.size(); j++) {
			IntData *data = list[j];
			if (!data->_interact)
				continue;
			const int needed = data->_objState->_value;
			if (needed == 0 || needed == _objStates[i]->_curState) {
				data->_interact->_activity = 1.0f;
				active++;
			} else {
				data->_interact->_activity = 0.0f;
				inactive++;
			}
		}
	}
	debugC(2, kDebugInteractions, "StateManager::setActivity: %d interactions active, %d inactive", active, inactive);
}

// CStateManager::SetStartStates (1A01B8)
void StateManager::setStartStates() {
	// CSingleton<CLift>::GetInst()->ResetButtons()
	g_ngi->lift().resetButtons();
	for (uint i = 0; i < ARRAYSIZE(startStates); i++)
		setState(startStates[i].object, Common::String(startStates[i].state));
	setState(sO_DemoScroll, 0);
}

// CStateManager::CleanXml (1A155C)
void StateManager::cleanXml() {
	setStartStates();
}

// CStateManager::GetSavePath (19F864)
Common::String StateManager::getSavePath(bool flag) const {
	warnOnce("CStateManager::GetSavePath: CPathManager is not ported, only the file name is given");
	return "states.sav";
}

// CStateManager::GetXmlData (19F3C8)
void StateManager::getXmlData(Common::String &out) const {
	xmlOpenNodeWithAttr(out, "OBJSTATES");
	xmlStartChildren(out);
	for (uint i = 0; i < _objStates.size(); i++) {
		const ObjState *objState = _objStates[i];
		xmlOpenNodeWithAttr(out, "OBJECT");
		xmlSerializeString(out, "title", objState->_title);
		xmlSerializeU32(out, "curState", objState->_curState);
		xmlStartChildren(out);
		for (uint j = 0; j < objState->_states.size(); j++) {
			xmlOpenNodeWithAttr(out, "STATE");
			xmlSerializeString(out, "title", objState->_states[j]->_name);
			xmlSerializeU32(out, "num", objState->_states[j]->_value);
			xmlCloseNodeWithAttr(out);
		}
		xmlCloseNode(out, "OBJECT");
	}
	xmlCloseNode(out, "OBJSTATES");
}

// CStateManager::SetXmlData (19F5E8)
void StateManager::setXmlData(const XmlNode &node) {
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &objectNode = node[i];
		if (objectNode.name() != "OBJECT")
			continue;
		if (i >= _objStates.size()) {
			warning("StateManager::setXmlData: the object %u is not in objstates.xml", i);
			continue;
		}
		ObjState *objState = _objStates[i];
		objState->_curState = objectNode.attrInt("curState", 0);
		for (uint j = 0; j < objectNode.childCount(); j++) {
			if (objectNode[j].name() != "STATE")
				continue;
			if (j >= objState->_states.size()) {
				warning("StateManager::setXmlData: the state %u of the object %u is not in objstates.xml", j, i);
				continue;
			}
			LogicState *state = objState->_states[j];
			state->_value = objectNode[j].attrInt("num", state->_value);
		}
	}
}

// DEVIATION D-statemanager-1: see the header
void StateManager::resolveInteractions() {
	for (IntDataMap::iterator it = _intData.begin(); it != _intData.end(); ++it) {
		Common::Array<IntData *> &list = it->_value;
		for (uint i = 0; i < list.size(); i++) {
			IntData *data = list[i];
			if (data->_interact)
				continue;
			data->_interact = findInteraction(data->_id);
			if (!data->_interact)
				continue;
			// SetActivity (1A0042) at the start of the original, with all scenes' interactions loaded
			bool objectExists = false;
			for (uint j = 0; j < _objStates.size(); j++) {
				if (_objStates[j]->_title != it->_key)
					continue;
				objectExists = true;
				const int needed = data->_objState->_value;
				data->_interact->_activity = (needed == 0 || needed == _objStates[j]->_curState) ? 1.0f : 0.0f;
			}
			debugC(2, kDebugInteractions, "StateManager::resolveInteractions: %s found, object %s, activity %f", data->_id.c_str(),
				objectExists ? "known" : "unknown", data->_interact->_activity);
		}
	}
}

// DEVIATION D-statemanager-2: see the header
void StateManager::mirrorToGameVar(const ObjState *objState) {
	// one GameVar per title: it belongs to the first object with it (found by GetStateId)
	if (!g_ngi->_gameLoader || !g_ngi->_gameLoader->_gameVar || getObjStatePtr(objState->_title) != objState)
		return;
	if (GameVar *states = g_ngi->_gameLoader->_gameVar->getSubVarByName("OBJSTATES"))
		states->setSubVarAsInt(objState->_title, objState->_curState);
}

// DEVIATION D-statemanager-2: see the header
void StateManager::syncFromGameVar(GameVar *states) {
	if (!states)
		return;
	for (uint i = 0; i < _objStates.size(); i++) {
		ObjState *objState = _objStates[i];
		// one GameVar per title: it belongs to the first object with it (found by GetStateId)
		if (getObjStatePtr(objState->_title) != objState)
			continue;
		GameVar *var = states->getSubVarByName(objState->_title);
		if (!var)
			continue;
		objState->_curState = var->_value.intValue;
		GameVar *values = var->getSubVarByName("ENUMSTATES");
		if (!values)
			continue;
		for (uint j = 0; j < objState->_states.size(); j++) {
			if (GameVar *value = values->getSubVarByName(objState->_states[j]->_name))
				objState->_states[j]->_value = value->_value.intValue;
		}
	}
	setActivity();
}

} // End of namespace NGI
