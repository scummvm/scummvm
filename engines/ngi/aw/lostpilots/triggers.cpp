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
#include "ngi/messages.h"
#include "ngi/aw/lostpilots/framework.h"

// CProximityTrigger, CHeroTrigger, CDialogTrigger, CSpawner, scroll binding

namespace NGI {

namespace Lostpilots {

// the message kind of the objects
enum {
	kMsgObject = 17,
	kMsgKeyDown = 36
};

// the key code of Enter
enum {
	kKeyEnter = 10
};

// CHeroTrigger_getFlag284: the events that are left (the save indicator tests it)
int CHeroTrigger_getFlag284(CGameObject *trigger) {
	return static_cast<CHeroTrigger *>(trigger)->_eventsLeft;
}

// the event is posted again: bit 2 of the flags is cleared and the message goes out
static void postEvent(Command *event) {
	event->_excFlags &= ~2;
	event->postMessage();
}

void drawRectLines(uint32 color, const WinRect &rect) {
	vrtLine(color, 0xFFFFFFFF, rect.left, rect.top, rect.right, rect.top);
	vrtLine(color, 0xFFFFFFFF, rect.left, rect.top, rect.left, rect.bottom);
	vrtLine(color, 0xFFFFFFFF, rect.left, rect.bottom, rect.right, rect.bottom);
	vrtLine(color, 0xFFFFFFFF, rect.right, rect.bottom, rect.right, rect.top);
}

// CHeroTrigger_vf9 (472390): the rectangle, the cross at the origin and the name
static int drawTrigger(CGameObject *object, int eventsLeft, const WinPoint *offset) {
	WinRect rect = object->_region.getBoundsRect();
	const WinPoint topLeft = object->_region.getTopLeft();
	const uint32 color = eventsLeft <= 0 ? 10066329 : 3394815;

	offsetRect(&rect, offset->x, offset->y);

	const int x = offset->x + topLeft.x;
	const int y = offset->y + topLeft.y;

	drawRectLines(color, rect);
	vrtLine(color, 0xFFFFFFFF, x - 1, y, x + 1, y);
	vrtLine(color, 0xFFFFFFFF, x, y - 1, x, y + 1);
	drawText(object->_name.c_str(), rect.left, rect.bottom);

	return 0;
}

// ---- CProximityTrigger ----

// CProximityTrigger_vf5 (471D60)
int CProximityTrigger::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_string(node, save, "m_sObjectClass", _objectClass);
	Serializable_int(node, save, "m_nMaxActivations", _maxActivations);

	if (flag) {
		if (save)
			saveEvent(node, "m_Event", &_event);
		else
			loadEvent(node, "m_Event", &_event);
	}

	if (save)
		return _activationsLeft;

	_activationsLeft = _maxActivations;

	return _activationsLeft;
}

// CProximityTrigger_vf8 (471EA0)
int CProximityTrigger::update(int ms) {
	if (_activationsLeft > 0) {
		const WinPoint topLeft = _region.getTopLeft();
		CGameObject *object = getCurrentScene()->findObjectInCell(topLeft.x, topLeft.y, _objectClass.c_str(), nullptr, -1);

		if (object) {
			fire(object);
			_activationsLeft--;
		}
	}

	return 0;
}

// CProximityTrigger_fire (471F00)
void CProximityTrigger::fire(CGameObject *object) {
	postEvent(&_event);
}

// CHeroTrigger_vf9 (472390), shared by CProximityTrigger and CLoc5FinalTrigger
int CProximityTrigger::debugDraw(void *screen, WinPoint *offset) {
	return drawTrigger(this, _activationsLeft, offset);
}

// ---- CHeroTrigger ----

// CHeroTrigger_vf5 (4720A0)
int CHeroTrigger::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nHeroesNeed", _heroesNeed);
	Serializable_int(node, save, "m_nMaxActivations", _maxActivations);
	Serializable_int(node, save, "m_nEventsLeft", _eventsLeft);
	Serializable_int(node, save, "m_dwTimeElapsed", _timeElapsed);

	if (flag) {
		if (save)
			saveEvent(node, "m_Event", &_event);
		else
			loadEvent(node, "m_Event", &_event);
	}

	return _timeElapsed;
}

// CHeroTrigger_vf8 (472230)
int CHeroTrigger::update(int ms) {
	_timeElapsed += ms;

	if (_timeElapsed > 1000) {
		_timeElapsed = 0;

		if (_eventsLeft > 0) {
			CScene *scene = getCurrentScene();

			_heroesCount = Scene_raycastCount(scene, _region.getBoundsRect(), _objectClass.c_str());

			if (_heroesCount < _heroesNeed) {
				if (_event._messageNum == 200 && _heroesCount == scene->countActiveObjects()) {
					CAwDlgRestartEnd *dialog = new CAwDlgRestartEnd();

					dialog->open(1, nullptr);
					getProject()->pushModal(dialog, 1);
					_eventsLeft = 0;
				}
			} else {
				fire();
				_eventsLeft--;
			}
		}
	}

	return 0;
}

// CHeroTrigger_vf16 (472370)
int CHeroTrigger::fire() {
	postEvent(&_event);

	return 0;
}

// CHeroTrigger_vf9 (472390)
int CHeroTrigger::debugDraw(void *screen, WinPoint *offset) {
	return drawTrigger(this, _eventsLeft, offset);
}

// ---- CDialogTrigger ----

// CDialogTrigger_ctor (472560)
CDialogTrigger::CDialogTrigger() {
	_dialog = new CDialogSequence();
}

// CDialogTrigger_dtor (4725D0)
CDialogTrigger::~CDialogTrigger() {
	// guard: the project is gone when the last scene is destroyed
	if (getProject())
		getProject()->_lockFlag = 0;

	delete _dialog;
}

// CDialogTrigger_vf5 (472670)
int CDialogTrigger::serialize(GameVar *node, int save, int flag) {
	int result = CHeroTrigger::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_Dialog", _dialog, flag);
		else
			Serializable_loadMember(node, "m_Dialog", _dialog, flag);
	}

	return result;
}

// CDialogTrigger_vf6 (4727C0)
int CDialogTrigger::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != kMsgObject || msg->_messageNum != kMsgKeyDown || msg->_param != kKeyEnter ||
			_dialog->_playing != 1)
		return 0;

	_dialog->skip();

	return 1;
}

// CDialogTrigger_vf13 (472640)
int CDialogTrigger::postLoad() {
	_dialog->reset();

	return 1;
}

// CDialogTrigger_vf16 (472740)
int CDialogTrigger::fire() {
	getProject()->_lockFlag = 1;
	getCurrentScene()->resetControlled();
	_dialog->playNext();

	return 0;
}

// CDialogTrigger_vf8 (472770)
int CDialogTrigger::update(int ms) {
	const int state = _dialog->_playing;

	if (state == 1) {
		_dialog->update();

		return 0;
	}

	if (state == 2) {
		getProject()->_lockFlag = 0;
		CHeroTrigger::fire();
	}

	return CHeroTrigger::update(ms);
}

// ---- CSpawner ----

// CSpawner_vf5 (472900)
int CSpawner::serialize(GameVar *node, int save, int flag) {
	CGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwSpawnFlags", _spawnFlags);
	Serializable_int(node, save, "m_nMaxSpawns", _maxSpawns);
	Serializable_int(node, save, "m_nIdSrcObject", _idSrcObject);
	Serializable_int(node, save, "m_nIdSrcScene", _idSrcScene);
	Serializable_int(node, save, "m_dwHeroFlags", _heroFlags);

	if (!save)
		_spawnsLeft = _maxSpawns;

	return _spawnsLeft;
}

// CSpawner_vf9 (472A60)
int CSpawner::debugDraw(void *screen, WinPoint *offset) {
	WinRect rect = _region.getBoundsRect();
	const uint32 color = _spawnsLeft <= 0 ? 10066329 : 16776960;

	offsetRect(&rect, offset->x, offset->y);
	vrtLine(color, 0xFFFFFFFF, rect.left, rect.top, rect.right, rect.bottom);
	vrtLine(color, 0xFFFFFFFF, rect.right, rect.top, rect.left, rect.bottom);
	drawText(_name.c_str(), rect.left, rect.bottom);

	return 0;
}

// CSpawner_spawn (472B30)
void CSpawner::spawn() {
	if (!(_spawnFlags & 1))
		return;

	CScene *scene = getCurrentScene();
	CGameObject *object = Scene_getChildById(scene, _idSrcObject);

	if (!object)
		return;

	WinPoint pos;

	getPosition(&pos);
	object->setPosition(pos.x, pos.y);
	object->setFlags(object->_flags & 0xFEFFFFFF);

	if ((_spawnFlags & 2) && isKindOf(object, "CPhysicalObject"))
		scene->setCursorId(object);

	if ((_spawnFlags & 4) && isKindOf(object, "CHero"))
		scene->setCursor(object, 0);

	if (_heroFlags != 0 && isKindOf(object, "CHero"))
		static_cast<CHeroBase *>(object)->_heroFlags = _heroFlags;
}

// CSpawner_findOrAddSource (472C20)
void CSpawner::findOrAddSource() {
	CScene *scene = getCurrentScene();

	if (Scene_getChildById(scene, _idSrcObject))
		return;

	CGameObject *object = Scene_getChildById(getProject()->getCurrentContainer(), _idSrcObject);

	if (!object || !isKindOf(object, "CHero"))
		return;

	static_cast<CHeroBase *>(object)->resetState();
	Scene_addChild(scene, object);
	spawn();

	const WinPoint cursor = getCursorPos();
	WinPoint scroll;

	scene->getScrollPos(&scroll);
	object->setPosition(cursor.x + scroll.x, cursor.y + scroll.y);
}

// CSpawner_vf13 (472CD0)
int CSpawner::postLoad() {
	if (_spawnsLeft == 0)
		return 0;

	_spawnsLeft--;
	spawn();

	return 1;
}

// ---- CScrollBindingZone ----

// ScrollBindingZone_serialize (47ECA0)
int CScrollBindingZone::serialize(GameVar *node, int save, int flag) {
	int result = CGameObject::serialize(node, save, flag);

	if (flag && save) {
		Serializable_savePoint(node, "m_ptBinding", _bindingX, _bindingY);
	} else if (flag) {
		GameVar *point = Serializable_findMember(node, "m_ptBinding");

		_bindingX = point ? point->getAttrAsInt("x") : 0;
		_bindingY = point ? point->getAttrAsInt("y") : 0;
		result = _bindingY;
	}

	return result;
}

// ScrollBindingZone_drawDebug (47ED70)
int CScrollBindingZone::debugDraw(void *screen, WinPoint *offset) {
	WinRect rect = _region.getBoundsRect();

	offsetRect(&rect, offset->x, offset->y);
	drawRectLines(3394815, rect);
	drawText(_name.c_str(), rect.left, rect.bottom);

	return 0;
}

// ---- CScrollBindingController ----

// ScrollBindingController_serialize (47F010)
int CScrollBindingController::serialize(GameVar *node, int save, int flag) {
	int result = CGameObject::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveArray(node, "m_apZones", _zones, flag);
		else
			Serializable_loadArray(node, "m_apZones", _zones, flag);
	}

	return result;
}

// ScrollBindingController_update (47F2D0)
int CScrollBindingController::update(int ms) {
	CScene *scene = getCurrentScene();
	CGameObject *hero = Scene_getCurrentHero(scene);

	if (hero) {
		for (uint i = 0; i < _zones.size(); i++) {
			CScrollBindingZone *zone = static_cast<CScrollBindingZone *>(_zones[i]);
			WinRect rect;

			static_cast<CVisibleObject *>(hero)->getRect(&rect);

			if (zone->_region.intersectsRect(rect)) {
				scene->_forceX = zone->_bindingX;
				scene->_forceY = zone->_bindingY;

				return 0;
			}
		}
	}

	scene->_forceX = -1;
	scene->_forceY = -1;

	return 0;
}

// ScrollBindingController_drawDebug (47F390)
int CScrollBindingController::debugDraw(void *screen, WinPoint *offset) {
	for (uint i = 0; i < _zones.size(); i++)
		static_cast<CScrollBindingZone *>(_zones[i])->debugDraw(screen, offset);

	return 0;
}

} // End of namespace Lostpilots

} // End of namespace NGI
