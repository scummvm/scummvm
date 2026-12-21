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

#include "common/algorithm.h"

#include "ngi/ngi.h"

#include "ngi/objects.h"
#include "ngi/ngiarchive.h"
#include "ngi/ngi32.h"
#include "ngi/statics.h"
#include "ngi/sceneobjects.h"
#include "ngi/behavior.h"
#include "ngi/preloadmanager.h"
#include "ngi/messages.h"
#include "ngi/interaction.h"
#include "ngi/motion.h"
#include "ngi/pathmanager.h"
#include "ngi/scene.h"
#include "ngi/xmlnode.h"
#include "ngi/xmlwriter.h"

#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/objectnames.h"

namespace NGI {

// The movement is mirrored: the original tests _currMovement, the 2004 engine also its id
static bool isMirrored(const Movement *mov) {
	if (!mov->_currMovement)
		return false;

	return !g_ngi->usesEngine2004() || mov->_currMovement->_id;
}

StepArray::StepArray() {
	_currPointIndex = 0;
	_isEos = false;
}

void StepArray::clear() {
	_currPointIndex = 0;
	_isEos = false;
	_points.clear();
}

Common::Point StepArray::getCurrPoint() const {
	if (_isEos || !_points.size()) {
		return Common::Point();
	}

	return Common::Point(_points[_currPointIndex].x,
						 _points[_currPointIndex].y);
}

Common::Point StepArray::getPoint(int index, int offset) const {
	if (index == -1)
		index = _currPointIndex;

	if (index + offset > getPointsCount() - 1)
		offset = getPointsCount() - index;

	Common::Point point;

	while (offset >= 1) {
		point.x += _points[index].x;
		point.y += _points[index].y;

		index++;
		offset--;
	}

	return point;
}

bool StepArray::gotoNextPoint() {
	if (_currPointIndex < getPointsCount() - 1) {
		_currPointIndex++;
		return true;
	} else {
		_isEos = true;
		return false;
	}
}

void StepArray::insertPoints(const PointList &points) {
	_points.resize(_currPointIndex + points.size());
	Common::copy(points.begin(), points.end(), _points.begin() + _currPointIndex);
}

AniObject::AniObject() {
	initAni();
}

void AniObject::initAni() {
	_shadowsOn = 1;
	_encodedRotation = 0;
	_queueReleaseMode = 1;
	_initialCounter = 0;
	_messageQueueId = 0;
	_animExFlag = 0;
	_counter = 0;
	_movementTime = 0;
	setCurMovement(nullptr);
	setCurStatics(nullptr);
	_flags = 0;
	_callback1 = nullptr; // Really NULL
	_callback2 = nullptr; // Really NULL
	_sceneId = -1;
	_targetFrame = -1;

	_field_32 = 0;
	_field_96 = 0;
	_messageNum = 0;
	_objtype = kObjTypeStaticANIObject;
}

AniObject::AniObject(Scene *scene) : VisibleObject(scene) {
	initAni();
	// CAniObject class id (+24)
	_classIds.push_back(4);
	_sceneId = scene->_sceneId;
}

// std::map<unsigned int, CStatics *>::insert: ascending by id, the first of equal ids stays
static bool insertStatics(Common::Array<Statics *> &list, Statics *item) {
	uint index = 0;
	while (index < list.size() && static_cast<uint16>(list[index]->_id) < static_cast<uint16>(item->_id))
		index++;
	if (index < list.size() && list[index]->_id == item->_id)
		return false;
	list.insert_at(index, item);
	return true;
}

// std::map<unsigned int, CMovement *>::insert
static bool insertMovement(Common::Array<Movement *> &list, Movement *item) {
	uint index = 0;
	while (index < list.size() && static_cast<uint16>(list[index]->_id) < static_cast<uint16>(item->_id))
		index++;
	if (index < list.size() && list[index]->_id == item->_id)
		return false;
	list.insert_at(index, item);
	return true;
}

// CAniObject::Init (F29FC)
void AniObject::init(const XmlNode &node) {
	VisibleObject::init(node);
	for (uint i = 0; i < node.childCount(); i++) {
		const Common::String &name = node[i].name();
		if (name == "STATICS") {
			Common::ScopedPtr<Statics> statics(new Statics(_scene, _id));
			statics->init(node[i]);
			if (insertStatics(_staticsList, statics.get()))
				statics.release();
		} else if (name == "MOVEMENT") {
			Common::ScopedPtr<Movement> movement(new Movement(_scene, _id));
			movement->init(node[i]);
			movement->_prevStatic = getStatic(movement->_prevStaticId);
			movement->_nextStatic = getStatic(movement->_nextStaticId);
			if (!movement->_prevStatic || !movement->_nextStatic)
				error("Missing statics for movement '%s' of %s", transCyrillic(movement->_title), transCyrillic(_title));
			// the Windows layout: the end statics closes the phases and its step the offsets
			if (g_ngi->_gameVersion < 201501) {
				movement->_phases.push_back(movement->_nextStatic);
				movement->_framePosOffsets.push_back(Common::Point(movement->_nextStepX, movement->_nextStepY));
			}
			movement->updateCurrDynamicPhase();
			if (insertMovement(_movements, movement.get()))
				movement.release();
		}
	}
	if (_staticsList.empty())
		error("Missing initial statics for animation %s", transCyrillic(_title));
	// +160 = 0: no movement runs
	const bool mirror = (_flags & 8) != 0;
	if (node.checkAttr("static"))
		setStatic(static_cast<int16>(g_ngi->_gameProject->_objectIds.find(node.attrStr("static", ""))), mirror);
	else
		setStatic(_staticsList[0]->_id, mirror);
	if (node.checkAttr("movement") || _movements.empty())
		_lastMovementId = g_ngi->_gameProject->_objectIds.find(node.attrStr("movement", ""));
	else
		_lastMovementId = static_cast<uint16>(_movements[0]->_id);
	if (!currStatics())
		error("Missing initial statics for animation %s", transCyrillic(_title));
}

// CAniObject::SetXmlData (F2CC8), COldAniObject::SetXmlData (161DD0)
void AniObject::setXmlData(const XmlNode &node) {
	stopMovementToPrev(true);
	VisibleObject::setXmlData(node);
	setCurStatics(nullptr); // +164 = 0
	const Common::String name = node.attrStr("static", "");
	const bool mirror = (_flags & 8) != 0;

	if (!name.empty())
		setStatic(static_cast<int16>(g_ngi->_gameProject->_objectIds.find(name.c_str())), mirror);
	else
		setStatic(_staticsList[0]->_id, mirror);

	if (_oldAni)
		_characterSent = node.attrBool("isUnlock", false);
}

// CAniObject::GetXmlData (F2BC4), COldAniObject::GetXmlData (161A54): the movement is stopped to
// write the statics, then started again
void AniObject::getXmlData(Common::String &text) {
	const Movement *movement = currMovement();
	const bool moving = movement != nullptr;
	bool cycled = false;
	bool reverse = false;
	bool mirror = false;
	bool timerRuns = false;
	int movementId = 0;
	int curFrame = -1;
	int stopFrame = -1;
	if (moving) {
		movementId = movement->_id;
		cycled = movement->_cycled;
		reverse = movement->_reverse;
		mirror = (_flags & 8) != 0;
		curFrame = getCurFrame();
		timerRuns = movement->_timerRuns;
		stopFrame = movement->_stopFrame;
		stopMovementToPrev(true);
	}

	if (_oldAni) {
		GameObject::getXmlData(text);
		xmlSerializeFloat(text, "x", getCenterF().x);
		xmlSerializeFloat(text, "y", getCenterF().y);
		xmlSerializeFloat(text, "z", _z);
		xmlSerializeFloat(text, "rot", _rotation);
		Vector2 scale;
		scale.x = _scaleX;
		scale.y = _scaleY;
		xmlSerializeVector2(text, "scale", scale);
		Vector4 partial;
		partial.x = _windowLeft;
		partial.y = _windowTop;
		partial.z = _windowRight;
		partial.w = _windowBottom;
		xmlSerializeVector4(text, "partial", partial);
		xmlSerializeInt(text, "mirror", (_flags & 8) ? 1 : 0);
	} else {
		VisibleObject::getXmlData(text);
	}
	xmlSerializeString(text, "static", g_ngi->_gameProject->_objectIds.findName(static_cast<uint16>(_staticsId)));
	if (_oldAni)
		xmlSerializeInt(text, "isUnlock", _characterSent ? 1 : 0);

	if (moving) {
		startMovementAndroid(movementId, stopFrame, mirror, cycled, reverse, -1, true);
		setCurFrame(curFrame, timerRuns, true);
	}
}

AniObject::~AniObject() {
	Common::for_each(_staticsList.begin(), _staticsList.end(), Common::DefaultDeleter<Statics>());
	Common::for_each(_movements.begin(), _movements.end(), Common::DefaultDeleter<Movement>());
	// CAniObject::~CAniObject (F0AEC) leaves the shared handler alone
	if (g_ngi->_gameVersion < 201501)
		g_ngi->_aniHandler->detachAllObjects();
}

// CAniObject::CAniObject (F2818)
AniObject::AniObject(AniObject *src) : VisibleObject(src) {
	_scale = src->_scale;
	_scaleMode = src->_scaleMode;
	_shadowsOn = src->_shadowsOn;
	_encodedRotation = src->_encodedRotation;
	_queueReleaseMode = 1;
	_initialCounter = 0;

	_field_32 = 0;
	_field_96 = 0;
	_messageNum = 0;

	_messageQueueId = 0;
	_animExFlag = 0;
	_counter = 0;
	_targetFrame = -1;
	_sceneId = src->_sceneId;
	_oldAni = false; // CAniObject::CAniObject(CAniObject *) (F2818) makes a plain animation
	_callback1 = src->_callback1;
	_callback2 = src->_callback2;
	_objtype = kObjTypeStaticANIObject;

	for (uint i = 0; i < src->_staticsList.size(); i++)
		_staticsList.push_back(new Statics(src->_staticsList[i], false));

	setCurMovement(nullptr);
	setCurStatics(nullptr);
	_lastMovementId = src->_lastMovementId; // F2818 copies +168
	// F2818: the copy keeps +164 of the source
	if (g_ngi->_gameVersion >= 201501)
		_staticsId = src->_staticsId;

	for (uint i = 0; i < src->_movements.size(); i++) {
		Movement *newmov;

		if (g_ngi->_gameVersion < 201501 && isMirrored(src->_movements[i])) {
			// This is weird code. Logically it should be
			newmov = new Movement(getMovement(src->getMovementIdById(src->_movements[i]->_id)), this);
			newmov->_id = src->_movements[i]->_id;
		} else {
			newmov = new Movement(src->_movements[i], nullptr, -1, this);
		}

		if (g_ngi->usesEngine2002())
			newmov->_scale = static_cast<float>(_scale);

		_movements.push_back(newmov);
	}
}

// AniObject_setScale (10037100)
void AniObject::setScaleFactor(float scale) {
	_scale = scale;

	for (uint i = 0; i < _movements.size(); i++) {
		Movement *movement = _movements[i];

		movement->_scale = scale;
		movement->_nextStepX = static_cast<int>(movement->_nextStepX * static_cast<double>(scale));
		movement->_nextStepY = static_cast<int>(movement->_nextStepY * static_cast<double>(scale));
		movement->_prevStepX = static_cast<int>(movement->_prevStepX * static_cast<double>(scale));
		movement->_prevStepY = static_cast<int>(movement->_prevStepY * static_cast<double>(scale));

		if (!movement->_currMovement)
			movement->scaleOffsets();
	}
}

bool AniObject::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "AniObject::load()");

	VisibleObject::load(file);

	debugC(6, kDebugXML, "%% <OLDANI %s>", VisibleObject::toXML().c_str());

	int count = file.readUint16LE();

	for (int i = 0; i < count; i++) {
		Statics *st = new Statics();

		st->load(file);
		_staticsList.push_back(st);
	}

	count = file.readUint16LE();
	debugC(7, kDebugLoading, "Movements: %d", count);

	for (int i = 0; i < count; i++) {
		int movNum = file.readUint16LE();

		Common::Path movname = genFileName(_id, movNum, "mov");

		Common::ScopedPtr<Common::SeekableReadStream> f(g_ngi->_currArchive->createReadStreamForMember(movname));

		// guard: the exe shows "Can't open file" and goes on
		if (!f) {
			warning("AniObject::load: can't open file %s", transCyrillic(movname.toString()));
			continue;
		}

		Movement *mov = new Movement();

		MfcArchive archive(f.get());

		mov->load(archive, this);

		// AniObject::load (43ADD0): a movement is kept with both statics (1997 and 2000: all)
		if (g_ngi->_gameVersion >= 200408 || g_ngi->usesEngine1997() || g_ngi->usesEngine2000() || (mov->_prevStatic && mov->_nextStatic))
			_movements.push_back(mov);
	}

	Common::Point pt;
	if (count) { // We have movements
		pt = _movements[0]->getCurrDynamicPhaseXY();
	} else {
		pt.x = pt.y = 100;
	}

	debugC(6, kDebugXML, "%% </OLDANI>");

	setPos(pt.x, pt.y);

	return true;
}

Common::Point AniObject::pivotAnchor() const {
	const Phase *phase = currMovement() ? currMovement()->_curPhase : currStatics();
	if (!phase)
		return Common::Point();
	Common::Point anchor = getSomeXY();
	if (_flags & 8)
		anchor.x = phase->getDimensions().x - anchor.x;
	return anchor;
}

Common::Point AniObject::topLeft() const {
	if (g_ngi->_gameVersion >= 201501)
		return Common::Point(static_cast<int>(_x), static_cast<int>(_y));
	return Common::Point(static_cast<int>(_x), static_cast<int>(_y)) - pivotAnchor();
}

int AniObject::pivotX() const {
	if (g_ngi->_gameVersion >= 201501)
		return static_cast<int>(_x + pivotAnchor().x);
	return static_cast<int>(_x);
}

int AniObject::pivotY() const {
	if (g_ngi->_gameVersion >= 201501)
		return static_cast<int>(_y + pivotAnchor().y);
	return static_cast<int>(_y);
}

float AniObject::pivotXF() const {
	if (g_ngi->_gameVersion >= 201501)
		return _x + pivotAnchor().x;
	return _x;
}

float AniObject::pivotYF() const {
	if (g_ngi->_gameVersion >= 201501)
		return _y + pivotAnchor().y;
	return _y;
}

void AniObject::setPivotX(int x) {
	if (g_ngi->_gameVersion >= 201501)
		_x = x - pivotAnchor().x;
	else
		_x = x;
}

void AniObject::setPivotY(int y) {
	if (g_ngi->_gameVersion >= 201501)
		_y = y - pivotAnchor().y;
	else
		_y = y;
}

// the Movement keeps a copy of the pivot for the Windows code (CMovement has no position)
void AniObject::storeTopLeft(float x, float y) {
	_x = x;
	_y = y;

	if (currMovement())
		currMovement()->setPos(pivotX(), pivotY());
}

void AniObject::setTopLeft(Common::Point topLeft) {
	if (g_ngi->_gameVersion >= 201501)
		storeTopLeft(topLeft.x, topLeft.y);
	else
		VisibleObject::setTopLeft(topLeft);
}

void AniObject::setTopLeftF(float x, float y) {
	if (g_ngi->_gameVersion >= 201501)
		storeTopLeft(x, y);
	else
		VisibleObject::setTopLeftF(x, y);
}

// Statics_getMirrorBaseId (4363C0)
int16 Statics::getMirrorBaseId() const {
	if (!(_id & 0x4000))
		return 0;

	return static_cast<int16>(static_cast<uint16>(_id) & ~0x4000);
}

void AniObject::setPos(int x, int y) {
	if (g_ngi->_gameVersion >= 201501) {
		const Common::Point anchor = pivotAnchor();
		storeTopLeft(x - anchor.x, y - anchor.y);
		return;
	}

	_x = x;
	_y = y;

	if (currMovement())
		currMovement()->setPos(x, y);
}

void AniObject::setPosF(float x, float y) {
	if (g_ngi->_gameVersion >= 201501) {
		const Common::Point anchor = pivotAnchor();
		storeTopLeft(x - anchor.x, y - anchor.y);
		return;
	}

	setPos(static_cast<int>(x), static_cast<int>(y));
}

// COldAniObject::SetPos (161924): a standing object is set into its statics again
void AniObject::setOldAniPos(float x, float y, float z) {
	const Vector2 topLeft = getPositionF();
	_z = z;
	if (g_ngi->_gameVersion >= 201501 ? (_x == x && _y == y) : (topLeft.x == x && topLeft.y == y))
		return;
	if (g_ngi->_gameVersion < 201501) {
		if (currMovement())
			setTopLeft(Common::Point(static_cast<int>(x), static_cast<int>(y)));
		else
			setPos(static_cast<int>(x), static_cast<int>(y));
		return;
	}

	storeTopLeft(x, y);
	if (_kind == 0) {
		const int staticsId = _staticsId;
		_staticsId = 0;
		setStatic(staticsId, (_flags & 8) != 0);
	}
}

// slot 20 of an OLDANI is COldAniObject::SetPos, of an ANI CVisibleObject::SetPos
void AniObject::setPositionF(float x, float y) {
	if (_oldAni)
		setOldAniPos(x, y, _z);
	else
		setTopLeftF(x, y);
}

void AniObject::clearFlags() {
	_flags = 0;

	stopQueue();
	_queue = nullptr;
	_messageQueueId = 0;
	setCurMovement(nullptr);
	setCurStatics(nullptr);
	_animExFlag = 0;
	_counter = 0;
	_movementTime = 0;
	_messageNum = 0;
	_stepArray.clear();
}

void AniObject::setFlags40(bool state) {
	if (state) {
		_flags |= 0x40;
	} else {
		if (_flags & 0x40)
			_flags ^= 0x40;
	}
}

// CVisibleObject::StopQueue (EF19A)
void AniObject::stopQueue() {
	if (g_ngi->_gameVersion >= 201501) {
		if (_queue)
			_queue->stop(false);
		return;
	}
	while (_messageQueueId) {
		if (g_ngi->_globalMessageQueueList->getMessageQueueById(_messageQueueId)) {
			if (!isIdle())
				return;

			g_ngi->_globalMessageQueueList->deleteQueueById(_messageQueueId);
		} else {
			_messageQueueId = 0;
		}
	}
}

// CVisibleObject::SetQueue (126E70): the behavior controller stops what it started
// AniObject_setQueue (43C0D0): 0 when the object is not idle
bool AniObject::setQueue(MessageQueue *mq) {
	if (g_ngi->_gameVersion >= 201501) {
		_queue = mq;
		Scene *scene = g_ngi->getCurrentScene();
		if (scene && scene->_behaviorController)
			scene->_behaviorController->onSetQueue(getKey());
		return true;
	}

	if (!isIdle())
		return false;

	if (_flags & 0x80)
		return false;

	stopQueue();
	_messageQueueId = 0;
	_messageNum = 0;

	if (_flags & 2)
		_flags ^= 2;

	if (mq) {
		_animExFlag = 0;
		if (currMovement())
			_messageQueueId = mq->_listId;
		else
			mq->next();
	} else {
		_messageQueueId = 0;
	}

	return true;
}

void AniObject::restartMessageQueue(MessageQueue *mq) {
	if (g_ngi->_gameVersion >= 201501) {
		// a function of the Windows scene code (scene 25)
		return;
	}
	Command *ex = mq->getCommandByIndex(0);
	if (ex) {
		while (ex->_cmd != kCmdStartMovement || ex->_parentId != _id) {
			ex->_parId = 0;
			ex->_excFlags |= 2;
			ex->handleMessage();

			mq->removeCommand(0, 0);

			ex = mq->getCommandByIndex(0);

			if (!ex)
				return;
		}

		if (ex) {
			startMovement(ex->_messageNum, mq->_listId, -1);
			mq->removeCommand(0, 1);
		}
	}
}

MessageQueue *AniObject::getMessageQueue() {
	if (g_ngi->_gameVersion >= 201501)
		return _queue; // CVisibleObject +104

	if (this->_messageQueueId <= 0)
		return nullptr;

	return g_ngi->_globalMessageQueueList->getMessageQueueById(_messageQueueId);
}

bool AniObject::trySetMessageQueue(int msgNum, int qId) {
	if (g_ngi->_gameVersion >= 201501) {
		// SET_ANI_QUEUE is a command of the Windows queues (no data of the Android builds has it)
		return false;
	}
	if (_messageQueueId || !msgNum) {
		updateGlobalMessageQueue(qId, _id);
		return false;
	}

	_flags |= 2;

	_messageNum = msgNum;
	_messageQueueId = qId;

	return true;
}

void AniObject::startMQIfIdle(int qId, int flag) {
	if (g_ngi->_gameVersion >= 201501) {
		// the queue of the scene runs for the object when it is not busy (CScene::RunQueueByIdWithAni)
		if (isIdle() && !(_flags & 0x100))
			g_ngi->_currentScene->runQueueWithAni(qId, this, 4);
		return;
	}
	MessageQueue *msg = g_ngi->_currentScene->findMessageQueue(qId);

	if (msg && isIdle() && !(_flags & 0x100)) {
		MessageQueue *mq = new MessageQueue(msg, 0, 0);

		mq->setFlags(mq->getFlags() | flag);

		Command *ex = mq->getCommandByIndex(0);

		if (ex) {
			while (ex->_cmd != kCmdStartMovement || ex->_parentId != _id) {
				ex->_parId = 0;
				ex->_excFlags |= 2;
				ex->handleMessage();

				mq->removeCommand(0, 0);

				ex = mq->getCommandByIndex(0);

				if (!ex)
					return;
			}

			if (ex) {
				startMovement(ex->_messageNum, mq->_listId, -1);
				mq->removeCommand(0, 1);
			}
		}
	}
}

bool AniObject::isIdle() {
	assert(_objtype == kObjTypeStaticANIObject);

	if (g_ngi->_gameVersion >= 201501)
		return !_queue || _queue->_state == 0;

	if (_messageQueueId) {
		MessageQueue *m = g_ngi->_globalMessageQueueList->getMessageQueueById(_messageQueueId);

		if (m && m->getFlags() & 1)
			return false;
	}

	return true;
}

Statics *AniObject::getStatic(int itemId) {
	for (uint i = 0; i < _staticsList.size(); i++)
		if (_staticsList[i]->_id == itemId)
			return _staticsList[i];

	return nullptr;
}

Statics *AniObject::currStatics() const {
	if (!_staticsId)
		return nullptr;
	for (uint i = 0; i < _staticsList.size(); i++)
		if (_staticsList[i]->_id == _staticsId)
			return _staticsList[i];

	return nullptr;
}

Movement *AniObject::currMovement() const {
	if (_kind != 1)
		return nullptr;
	for (uint i = 0; i < _movements.size(); i++)
		if (_movements[i]->_id == _lastMovementId)
			return _movements[i];

	return nullptr;
}

void AniObject::setCurStatics(Statics *statics) {
	_staticsId = statics ? statics->_id : 0;
}

void AniObject::setCurMovement(Movement *movement) {
	if (movement) {
		_kind = 1;
		_lastMovementId = movement->_id;
	} else {
		_kind = 0;
	}
}

Statics *AniObject::getStaticsByName(const Common::String &name) {
	for (uint i = 0; i < _staticsList.size(); i++)
		if (_staticsList[i]->_title.equalsIgnoreCase(name))
			return _staticsList[i];

	return nullptr;
}

Movement *AniObject::getMovement(int itemId) {
	for (uint i = 0; i < _movements.size(); i++)
		if (_movements[i]->_id == itemId)
			return _movements[i];

	return nullptr;
}

// CAniObject::FindMovement (EF142)
Movement *AniObject::findMovement(uint index) const {
	return index < _movements.size() ? _movements[index] : nullptr;
}

// CAniObject::FindStatic (EF16C)
Statics *AniObject::findStatic(uint index) const {
	return index < _staticsList.size() ? _staticsList[index] : nullptr;
}

// CAniObject::GetCurCommand (F0D1E)
Command *AniObject::getCurCommand() const {
	const Movement *movement = currMovement();
	if (!movement || movement->_curFrame < 0 || static_cast<uint>(movement->_curFrame) >= movement->_phases.size())
		return nullptr;
	return movement->_phases[movement->_curFrame]->getCommand();
}

// CAniObject::SetCycled (F104E)
void AniObject::setCycled(bool cycled) {
	if (_kind == 1 && currMovement())
		currMovement()->_cycled = cycled;
}

// CAniObject::IsCycled (F1072)
bool AniObject::isCycled() const {
	return _kind == 1 && currMovement() && currMovement()->_cycled;
}

// CAniObject::IsReverse (F1098)
bool AniObject::isReverse() const {
	return _kind == 1 && currMovement() && currMovement()->_reverse;
}

// CAniObject::GetTexture (F146A)
Texture *AniObject::getTexture() const {
	if (_kind == 0) {
		Statics *statics = currStatics();
		return statics ? statics->getTexture() : nullptr;
	}
	if (_kind == 1) {
		Movement *movement = currMovement();
		return movement ? movement->getTexture() : nullptr;
	}
	return nullptr;
}

// CAniObject::Copy (F2960)
AniObject *AniObject::copy() {
	AniObject *ani = new AniObject(this);
	ani->_oldAni = _oldAni; // COldAniObject::Copy (161A34)
	return ani;
}

// CAniObject::RemoveThis (EEB54)
void AniObject::removeThis() {
	if (_scene)
		_scene->removeAni(this);
	delete this;
}

int AniObject::getMovementIdById(int itemId) const {
	for (uint i = 0; i < _movements.size(); i++) {
		Movement *mov = _movements[i];

		if (mov->_currMovement) {
			if (mov->_id == itemId)
				return mov->_currMovement->_id;

			if (mov->_currMovement->_id == itemId)
				return mov->_id;
		}
	}

	return 0;
}

Movement *AniObject::getMovementByName(const Common::String &name) {
	for (uint i = 0; i < _movements.size(); i++)
		if (_movements[i]->_title.equalsIgnoreCase(name))
			return _movements[i];

	return nullptr;
}

bool AniObject::hit(int x, int y) {
	if (g_ngi->usesXMLProject()) {
		if (_hitregion)
			return _hitregion->hit((float)x, (float)y);
		if (g_ngi->_gameVersion >= 201501)
			return hitTextureRect(x, y);
		Phase *phase = currMovement() ? currMovement()->_curPhase : currStatics();
		if (!phase)
			return false;
		Common::Point anchor = getSomeXY();
		int localX = (_flags & 8) ? _x - x - 1 + anchor.x : x - _x + anchor.x;
		return phase->hit(phase->_x + localX, phase->_y + y - _y + anchor.y, _hitAlpha);
	}
	return getPixelAtPos(x, y, nullptr, true);
}

bool AniObject::getPixelAtPos(int x, int y, uint32 *pixel, bool hitOnly) {
	bool res = false;
	Phase *phase = currMovement() ? currMovement()->_curPhase : currStatics();
	if (!phase)
		return false;
	Texture *pic = phase->getTexture();

	int ongoing;
	int xani, yani;
	int oxani, oyani;

	if (currMovement())
		ongoing = isMirrored(currMovement());
	else
		ongoing = currStatics()->_id & 0x4000;

	if (currMovement()) {
		const Common::Point point = currMovement()->getCurrDynamicPhaseXY();
		xani = point.x;
		yani = point.y;
		oxani = currMovement()->_x;
		oyani = currMovement()->_y;
	} else {
		const Common::Point point = currStatics()->getSomeXY();
		xani = point.x;
		yani = point.y;
		oxani = pivotX();
		oyani = pivotY();
	}

	int xtarget = x - (oxani - xani);
	int ytarget = y - (oyani - yani);

	if (ongoing && currMovement())
		xtarget = pic->getDimensions().x - xtarget;

	x = pic->_x;
	y = pic->_y;
	pic->_x = 0;
	pic->_y = 0;

	if (hitOnly) {
		const bool hit = pic->hit(xtarget, ytarget);

		// AniObject_getPixelAtPos (43C7C0): the position of the picture is put back
		pic->_x = x;
		pic->_y = y;

		return hit;
	}

	if (pic->hit(xtarget, ytarget)) {
		*pixel = pic->getColor(xtarget, ytarget);

		res = true;
	} else {
		res = false;
	}
	pic->_x = x;
	pic->_y = y;

	return res;
}

void Movement::draw(bool flipFlag, int angle) {
	debugC(3, kDebugDrawing, "Movement::draw(%d, %d)", flipFlag, angle);

	if (g_ngi->usesEngine2005()) {
		draw(flipFlag, angle, 1.0, 2);
		return;
	}

	if (g_ngi->usesEngine1997()) {
		draw1997(flipFlag);
		return;
	}

	Common::Point point = getCurrDynamicPhaseXY();

	int x = _x - point.x;
	int y = _y - point.y;

	if (_curPhase->getPaletteData().size)
		g_ngi->_globalPalette = &_curPhase->getPaletteData();

	Common::ScopedPtr<Bitmap> bmp;
	if (_currMovement) {
		bmp.reset(_curPhase->getPixelData()->reverseImage());
	} else {
		bmp.reset(_curPhase->getPixelData()->reverseImage(false));
	}

	if (flipFlag) {
		Bitmap *flipped = bmp->flipVertical();
		flipped->drawShaded(1, x, y + 30 + _curPhase->_rect.bottom, _curPhase->getPaletteData(), _curPhase->getAlpha());
		delete flipped;
	} else if (angle) {
		bmp->drawRotated(x, y, angle, _curPhase->getPaletteData(), _curPhase->getAlpha());
	} else {
		bmp->putDib(x, y, _curPhase->getPaletteData(), _curPhase->getAlpha());
	}

	if (g_ngi->usesScreen16()) {
		// Movement_draw (434DC0): the second picture of the phase
		if (_curPhase->getOverlayAlpha())
			_curPhase->drawOverlay(x, y, _currMovement != nullptr);
	} else if (_curPhase->_rect.top) {
		if (!_curPhase->getConvertedBitmap()) {
			//v12 = Picture_getPixelData(v5);
			//v13 = Bitmap_convertTo16Bit565(v12, (unsigned int *)&_curPhase->rect);
			//_curPhase->convertedBitmap = v13;
		}

		if (_curPhase->getConvertedBitmap()) {
			if (_currMovement) {
				//vrtSetAlphaBlendMode(g_vrtDrawHandle, 1, LOBYTE(_curPhase->rect.top));
				bmp.reset(_curPhase->getConvertedBitmap()->reverseImage());
				bmp->putDib(x, y, _curPhase->getPaletteData(), _curPhase->getAlpha());
				//vrtSetAlphaBlendMode(g_vrtDrawHandle, 0, 255);
			} else {
				//vrtSetAlphaBlendMode(g_vrtDrawHandle, 1, LOBYTE(_curPhase->rect.top));
				bmp.reset(_curPhase->getConvertedBitmap()->reverseImage(false));
				bmp->putDib(x, y, _curPhase->getPaletteData(), _curPhase->getAlpha());
				//vrtSetAlphaBlendMode(g_vrtDrawHandle, 0, 255);
			}
		}
	}
}

// Movement_draw (412360), 199705: the corner of the first picture is added, the white is the key
void Movement::draw1997(bool flipFlag) {
	const Common::Point point = getCurrDynamicPhaseXY();
	int x = _x - point.x;
	int y = _y - point.y;
	const Scene *scene = g_ngi->_currentScene;

	if (scene && !scene->_pictureObjects.empty()) {
		x += scene->_pictureObjects[0]->_x;
		y += scene->_pictureObjects[0]->_y;
	}

	Common::ScopedPtr<Bitmap> bmp(_curPhase->getPixelData()->reverseImage(_currMovement != nullptr));

	if (flipFlag) {
		Common::ScopedPtr<Bitmap> flipped(bmp->flipVertical());

		flipped->putDib8(x, y + _curPhase->getDimensions().y + 10, -1, ngiGetFadeTable(0.3f));
		return;
	}

	// gfx_putDib (417910): the white of a plain picture is not drawn
	int white = 0;

	for (int i = 0; i < 256; i++) {
		if ((g_ngi->_globalPalette->pal[i] & 0xFFFFFF) == 0xFFFFFF) {
			white = i;
			break;
		}
	}

	bmp->putDib8(x, y, white);
}

uint AniObject::loadMovements() {
	uint size = 0;
	for (uint i = 0; i < _movements.size(); i++)
		size += _movements[i]->load();
	return size;
}

uint AniObject::unloadMovements() {
	uint size = 0;
	for (uint i = 0; i < _movements.size(); i++)
		size += _movements[i]->unload();
	return size;
}

// CAniObject::LoadMovement (F0BD2)
uint AniObject::loadMovement(int movementId) {
	Movement *movement = getMovement(movementId);
	return movement ? movement->load() : 0;
}

// CAniObject::UnloadMovement (F0C00)
uint AniObject::unloadMovement(int movementId) {
	Movement *movement = getMovement(movementId);
	return movement ? movement->unload() : 0;
}

// CAniObject::Load (F0A1A)
uint AniObject::load() {
	uint size = 0;
	for (Statics *statics : _staticsList)
		size += statics->loadTexture();
	if (currMovement() && !g_ngi->_preloadManager->isPreloaded(currMovement()->_id))
		g_ngi->_preloadManager->onLoadMove(currMovement()->load());
	return size;
}

// CAniObject::Unload (F0A82)
uint AniObject::unload() {
	uint size = 0;
	for (Statics *statics : _staticsList)
		size += statics->unloadTexture();
	if (currMovement() && !g_ngi->_preloadManager->isPreloaded(currMovement()->_id))
		g_ngi->_preloadManager->onUnloadMove(currMovement()->unload());
	return size;
}

// CAniObject::IsTextureLoaded (F14D2)
bool AniObject::isTextureLoaded() const {
	if (currMovement())
		return currMovement()->isTextureLoaded();
	return currStatics() && currStatics()->isTextureLoaded();
}

// CAniObject::PushToPreload (F2980)
void AniObject::pushToPreload(Scene *scene) {
	// the original never makes the copy: it looks the movement up in this very animation
	for (uint i = 0; i < _movements.size(); i++) {
		Movement *source = _movements[i];
		if (!source || getMovement(source->_id))
			continue;
		Movement *copy = new Movement(source, nullptr, -1, this);
		_movements.push_back(copy);
		g_ngi->_preloadManager->pushToPreload(scene, _id, copy->_id);
	}
}

Statics *AniObject::addReverseStatics(Statics *st) {
	assert(st);
	Statics *res = getStatic(st->_id ^ 0x4000);

	if (!res) {
		res = new Statics(st, true);
		_staticsList.push_back(res);
	}

	return res;
}

void AniObject::render(Common::Point scroll) {
	// no CAniObject::Render in the original: CVisibleObject::Render with GetTexture (F146A)
	if (g_ngi->_gameVersion >= 201501) {
		if (_flags & 4)
			VisibleObject::render(scroll);
		return;
	}

	if ((_flags & 4) == 0)
		return;

	debugC(6, kDebugDrawing, "AniObject::render() (%s) [%d] [%g, %g]", transCyrillic(_title), _id, _x, _y);

	// AniObject_render (435010) of dobrynya: the animations of the perspective grid
	if (g_ngi->_game->renderAniObject(this))
		return;

	if (_shadowsOn && g_ngi->_currentScene && g_ngi->_currentScene->_shadows
		&& (getFullSize().x != 1.0f || getFullSize().y != 1.0f)) {

		Phase *dyn;

		if (!currMovement() || _flags & 0x20)
			dyn = currStatics();
		else
			dyn = currMovement()->_curPhase;

		if (!dyn) {
			warning("HACK: AniObject::render(): dyn is missing");
			return;
		}

		if (dyn->getDynFlags() & 4) {
			const Common::Rect &rect = dyn->_rect;

			Phase *shd = g_ngi->_currentScene->_shadows->findSize(rect.width(), rect.height());
			if (shd) {
				const Dims dims = shd->getDimensions();
				int midx = _x - dims.x / 2 - dyn->_someX;
				int midy = _y - dims.y / 2 - dyn->_someY + rect.bottom - 3;
				int shdw =  dims.y;

				int px;
				if (!currMovement() || (_flags & 0x20))
					px = currStatics()->getCenter().x;
				else
					px = currMovement()->getCenter().x;

				if (_shadowsOn != 1)
					midy = _shadowsOn - shdw / 2;

				shd->render(px + midx, midy, 0, 0);
			}
		}
	}

	int angle = 0;
	if (_encodedRotation & 0xC000) {
		if (_encodedRotation & 0x8000)
			angle = -(_encodedRotation ^ 0x8000);
		else
			angle = _encodedRotation ^ 0x4000;
	}

	if (g_ngi->usesEngine2005()) {
		renderScaled(angle);
		return;
	}

	if (!currMovement() || (_flags & 0x20)) {
		const Common::Point point = currStatics()->getSomeXY();
		currStatics()->_x = _x - point.x;
		currStatics()->_y = _y - point.y;
		currStatics()->render(currStatics()->_x, currStatics()->_y, 0, angle);
	} else {
		currMovement()->draw(0, angle);
	}
}

void AniObject::draw2() {
	debugC(6, kDebugDrawing, "StatciANIObject::draw2(): id: (%s) %d [%g, %g]", transCyrillic(_title), _id, _x, _y);

	if ((_flags & 4) && (_flags & 0x10)) {
		if (currMovement()) {
			currMovement()->draw(1, 0);
		} else {
			const Common::Point point = currStatics()->getSomeXY();
			currStatics()->render(_x - point.x, _y - point.y, 1, 0);
		}
	}
}

MovTable *AniObject::countMovements() {
	GameVar *preloadSubVar = g_ngi->getGameLoaderGameVar()->getSubVarByName(getName())->getSubVarByName("PRELOAD");

	if (!preloadSubVar || preloadSubVar->getSubVarsCount() == 0)
		return nullptr;

	MovTable *movTable = new MovTable;
	movTable->reserve(_movements.size());
	for (uint i = 0; i < _movements.size(); i++) {
		int16 value = 2;
		for (GameVar *sub = preloadSubVar->_subVars; sub; sub = sub->_nextVarObj) {
			if (scumm_stricmp(_movements[i]->getName().c_str(), sub->_varName.c_str()) == 0) {
				value = 1;
				break;
			}
		}
		movTable->push_back(value);
	}

	return movTable;
}

void AniObject::setSpeed(int speed) {
	GameVar *var = g_ngi->getGameLoaderGameVar()->getSubVarByName(getName())->getSubVarByName("SpeedUp");

	if (!var)
		return;

	for (var = var->_subVars; var; var = var->_nextVarObj) {
		Movement *mov = getMovement(var->_value.intValue);

		if (mov) {
			if (speed) {
				if (mov->_loopDelay == 83)
					mov->_loopDelay = 41;
			} else if (mov->_loopDelay == 41) {
				mov->_loopDelay = 83;
			}
		}
	}

}

void AniObject::setAlpha(int alpha) {
	for (uint i = 0; i < _movements.size(); i++)
		_movements[i]->setAlpha(alpha);

	for (uint i = 0; i < _staticsList.size(); i++)
		_staticsList[i]->setAlpha(alpha);
}

void AniObject::initMovements() {
	for (uint i = 0; i < _movements.size(); i++)
		_movements[i]->removeFirstPhase();
}

void AniObject::preloadMovements(MovTable *mt) {
	if (mt) {
		for (uint i = 0; i < _movements.size(); i++) {
			Movement *mov = _movements[i];

			if ((*mt)[i] == 1)
				mov->load();
			else if ((*mt)[i] == 2)
				mov->unload();
		}
	}
}

// CAniObject::GetFullSize (EEB00): the texture size times the scale, as floats
Vector2 AniObject::getFullSize() const {
	float width = 0.0f;
	float height = 0.0f;
	const Movement *mov = currMovement();
	if (mov && g_ngi->_gameVersion >= 201501) {
		// CMovement::GetTexture (EED6C): the frame +88, nothing outside
		mov->getTextureSize(width, height);
	} else {
		const Phase *phase = mov ? mov->_curPhase : currStatics();
		if (phase) {
			const Dims dims = phase->getDimensions();
			width = dims.x;
			height = dims.y;
		}
	}

	Vector2 size;
	size.x = width * _scaleX;
	size.y = height * _scaleY;
	return size;
}

Common::Point AniObject::getSomeXY() const {
	if (currMovement()) {
		return currMovement()->getCurrDynamicPhaseXY();
	}

	if (currStatics())
		return currStatics()->getSomeXY();

	// AniObject_getSomeXY (43C770)
	return Common::Point(0, 0);
}

// CAniObject::Update (F2D7C): afterwards the object lets go of a stopped queue
// COldAniObject::Update (161DF0) around CAniObject::Update
bool AniObject::update(int counterdiff) {
	if (g_ngi->_gameVersion < 201501)
		return updateAnimation(counterdiff);

	if (_oldAni)
		updateEnableCharacter();
	return updateAndroid(counterdiff);
}

// CAniObject::Update (F2D7C)
bool AniObject::updateAndroid(int counterdiff) {
	updateMoveTo(counterdiff);

	bool changed = false;
	Movement *mov = currMovement();
	if (mov) {
		_movementTime += counterdiff;
		// true when a phase is due, to redraw the screen
		changed = mov->_timerRuns && _movementTime > mov->getPhaseDelay();
		const bool running = mov->update(_x, _y, _movementTime, _scaleX, _scaleY, _rotation);
		storeTopLeft(_x, _y);
		if (!running)
			stopMovement();
	}

	if (_queue && _queue->_state == 0)
		setQueue(nullptr);
	return changed;
}

// COldAniObject::Update (161DF0): a character that shows up on the screen is unlocked once
void AniObject::updateEnableCharacter() {
	if (!(_flags & 4) || _characterSent || !isOnScreen(g_ngi->getCurrentScene()))
		return;
	const Vector2 size = getSizeF();
	if (size.x <= 2.0f && size.y <= 2.0f)
		return;

	_characterSent = true;
	Command command(kCmdUser);
	command.setParamString("type", "ENABLE_CHARACTER");
	command.setParamString("persId", g_ngi->_gameProject->_objectIds.findName(_id));
	debugC(1, kDebugInfo, "INFO ENABLE_CHARACTER %s (%d)", command.getParamString("persId", "").c_str(), _id);
	g_ngi->getCurrentScene()->execCmd(&command, 1);
}

bool AniObject::updateAnimation(int counterdiff) {
	int mqid;

	debugC(6, kDebugAnimation, "AniObject::update() (%s) [%d] [%g, %g] fl: %x", transCyrillic(_title), _id, _x, _y, _flags);

	if (_flags & 2) {
		_messageNum--;
		if (_messageNum)
			return false;

		mqid = _messageQueueId;
		_messageQueueId = 0;
		_flags ^= 2;

		updateGlobalMessageQueue(mqid, _id);
		return true;
	}

	Command *ex, *newex;

	if (currMovement()) {
		currMovement()->_counter += counterdiff;

		if (currMovement()->_counter < currMovement()->_loopDelay)
			return false;

		currMovement()->_counter = 0;

		if (_flags & 1) {
			if (_counter) {
				_counter--;

				return false;
			}

			Phase *dyn = currMovement()->_curPhase;
			if (dyn->_delay == dyn->_countdown) {

				ex = dyn->getCommand();
				if (ex && ex->_cmd != kCmdSound) {
					newex = ex->createClone();
					newex->_excFlags |= 2;
					if (newex->_cmd == kCmdMessage || (g_ngi->usesEngine2004() && newex->_cmd == kCmdPostQueueHead)) {
						newex->_parentId = _id;
						newex->_param = _copyId;
					}
					newex->sendMessage();

					if (!currMovement())
						return true;
				}
			}

			if (dyn->_delay == dyn->_countdown && dyn->_messageNum != 0) {
				newex = new Command(_id, kCmdMessage, dyn->_messageNum, 0, 0, 0, 1, 0, 0, 0);
				newex->_excFlags = 2;
				newex->_param = _copyId;
				newex->sendMessage();

				if (!currMovement())
					return true;
			}

			if (!currMovement()->setNext(_callback1, _callback2)) {
				stopMovement();
			} else {
				setPos(currMovement()->_x, currMovement()->_y);
				_counter = _initialCounter;

				// AniObject_update (4355E0, 200502): the phase after setNext, the sound knows its animation
				if (g_ngi->usesEngine2005())
					dyn = currMovement()->_curPhase;

				if (dyn->_delay == dyn->_countdown) {
					ex = dyn->getCommand();
					if (ex) {
						if (ex->_cmd == kCmdSound) {
							newex = ex->createClone();
							newex->_excFlags |= 2;
							if (g_ngi->usesEngine2005()) {
								newex->_sceneClickX = _id;
								newex->_sceneClickY = _copyId;
							}
							newex->sendMessage();
						}
					}
				}
			}
			if (!currMovement())
				return true;

			// AniObject_update (434CD0, 200601): the step is taken once the frame has caught up with it
			if (!g_ngi->usesEngine2006() || _stepArray.getCurrPointIndex() <= currMovement()->_curFrame) {
				const Common::Point point = _stepArray.getCurrPoint();
				setPos(point.x + _x, point.y + _y);
				_stepArray.gotoNextPoint();
			}
			if (_targetFrame == currMovement()->_curFrame)
				adjustSomeXY();
		} else if (_flags & 0x20) {
			_flags ^= 0x20;
			_flags |= 1;

			currMovement()->gotoFirstFrame();

			const Common::Point point = currMovement()->getCurrDynamicPhaseXY();
			const Common::Point pointS = currStatics()->getSomeXY();
			currMovement()->setPos(pivotX() + point.x + currMovement()->_prevStepX - pointS.x,
							  pivotY() + point.y + currMovement()->_prevStepY - pointS.y);
		}
		return true;
	}

	if (currStatics() && _messageQueueId) {
		if (currStatics()->_countdown) {
			currStatics()->_countdown--;
			return false;
		}
		mqid = _messageQueueId;
		_messageQueueId = 0;
		updateGlobalMessageQueue(mqid, _id);
		return true;
	}
	return false;
}

void AniObject::updateStepPos() {
	Common::Point point;

	int ox = currMovement()->_x;
	int oy = currMovement()->_y;

	point = currMovement()->getMovementSize(1, _targetFrame);
	int x = point.x;
	int y = point.y;

	point = _stepArray.getPoint(-1, _stepArray.getPointsCount());
	x += point.x;
	y += point.y;

	setCurStatics(currMovement()->_nextStatic);
	setCurMovement(nullptr);

	setPos(ox + x, oy + y);
}

Common::Point *AniObject::calcNextStep(Common::Point *pRes) {
	if (!currMovement()) {
		pRes->x = 0;
		pRes->y = 0;

		return pRes;
	}

	Common::Point point = currMovement()->getMovementSize(1, _targetFrame);

	int resX = point.x;
	int resY = point.y;

	int pointN, offset;

	if (_targetFrame <= 0) {
		pointN = _stepArray.getCurrPointIndex();
		offset = _stepArray.getPointsCount() - _stepArray.getCurrPointIndex();
	} else {
		pointN = _stepArray.getCurrPointIndex();
		offset = 1 - currMovement()->_curFrame + _targetFrame;
	}

	if (pointN >= 0) {
		point = _stepArray.getPoint(pointN, offset);

		resX += point.x;
		resY += point.y;
	}

	pRes->x = resX;
	pRes->y = resY;

	return pRes;
}

// mqGetMovementSizeLeft (1A84A8)
Vector2 AniObject::getMovementSizeLeft() {
	Vector2 size;
	size.x = 0.0f;
	size.y = 0.0f;
	if (currMovement())
		size = currMovement()->getCenterMovementSizeF(1, currMovement()->_stopFrame);
	return size;
}

void AniObject::stopMovement(bool keepSounds) {
	if (g_ngi->_gameVersion >= 201501) {
		stopMovementAndroid(keepSounds);
		return;
	}

	debugC(2, kDebugAnimation, "AniObject::stopMovement()");

	if (!(_flags & 1))
		return;

	_flags ^= 1;

	int oid = 0;
	int oldmqid = _messageQueueId;
	Common::Point point;

	if (currMovement()) {
		setPos(currMovement()->_x, currMovement()->_y);

		if (_flags & 0x40) {
			if (!currMovement()->_currMovement) {
				if (currMovement()->_curFrame)
					goto L11;
L8:
				setCurStatics(currMovement()->_prevStatic);
				point = currMovement()->getCurrDynamicPhaseXY();
				_x -= point.x;
				_y -= point.y;

				_x -= currMovement()->_prevStepX;
				_y -= currMovement()->_prevStepY;

				point = currStatics()->getSomeXY();
				if (currMovement()->_currMovement) {
					_y += point.y;
					_x -= point.x;
					_x += currStatics()->getDimensions().x;
				} else {
					_x += point.x;
					_y += point.y;
				}
				goto L12;
			}
			if (!currMovement()->_curFrame)
				goto L8;
		}
L11:
		setCurStatics(currMovement()->_nextStatic);
		if (currMovement()->_mirrorNext)
			_flags ^= 8;
L12:
		point = currStatics()->getSomeXY();

		currStatics()->_x = _x - point.x;
		currStatics()->_y = _y - point.y;
		oid = currMovement()->_id;
		setCurMovement(nullptr);

		// AniObject_stopMovement (41C120): lostpilots does not post the end of the movement
		if (!g_ngi->usesEngine2006()) {
			Command *ex = new Command(_id, kCmdMessage, kMsgAniMovementEnded, 0, 0, 0, 1, 0, 0, 0);
			ex->_param = _copyId;
			ex->_excFlags = 2;
			ex->postMessage();
		}
	}

	int mqid = _messageQueueId;

	if (_animExFlag) {
		_messageQueueId = 0;
		startAnimEx(oid, mqid, -1, -1);
	} else {
		if (_messageQueueId == oldmqid) {
			_messageQueueId = 0;
			if (_queueReleaseMode == 1)
				updateGlobalMessageQueue(mqid, _id);
		}
	}
}

// CAniObject::StopMovement (F0F28)
void AniObject::stopMovementAndroid(bool keepSounds) {
	debugC(2, kDebugAnimation, "AniObject::stopMovementAndroid(%d)", keepSounds);

	if (!currMovement())
		return;

	_movementTime = 0;
	Movement *mov = currMovement();
	const int oid = mov->_id;

	// the state is the statics from here on
	setCurMovement(nullptr);

	const bool reverse = mov->_reverse;
	const int stopFrame = mov->_stopFrame;
	mov->setCurFrame(_x, _y, stopFrame, false, mov->_mirror, _scaleX, _scaleY, _rotation, false, keepSounds);

	// +164 and +64: the end statics and the facing
	Statics *end = reverse ? mov->_prevStatic : mov->_nextStatic;
	const bool endMirror = (reverse ? mov->_mirrorPrev : mov->_mirrorNext) != ((_flags & 8) != 0);
	setCurStatics(end);
	_flags = (_flags & ~8) | (endMirror ? 8 : 0);

	// CVisibleObject::GetSize of the end statics
	const Vector2 endSize = getSizeF();
	mov->stop(_x, _y, endSize.x, endSize.y, _scaleX, _scaleY, _rotation, -1);
	_targetFrame = -1;

	debugC(1, kDebugAnimation, "movement stop: t %u ani %d copy %d movement %d pos %g,%g topleft %g,%g flags %x statics %d", g_system->getMillis(), _id, _copyId, oid, _x, _y, _x, _y,
		_flags, currStatics()->_id);

	if (keepSounds)
		return;

	if (!g_ngi->_preloadManager->isPreloaded(oid))
		g_ngi->_preloadManager->onUnloadMove(mov->unload());
	g_ngi->_soundManager.stopByCreator(getKey());
}

// CAniObject::IsSlidingEnd (F0EEE)
bool AniObject::isSlidingEnd(float endX, float endY) const {
	if (!currMovement())
		return true;
	return currMovement()->isSlidingEnd(_x, _y, endX, endY);
}

// CMovement +92 before 201501: the last phase (reverse: the first) unless _targetFrame is set
int AniObject::movementStopFrame() const {
	const int last = (int)currMovement()->_phases.size() - 1;
	if (_targetFrame >= 0)
		return MIN(_targetFrame, last);
	return currMovement()->_reverse ? 0 : last;
}

// CAniObject::SetReverse (F10BE)
void AniObject::setReverse(bool reverse) {
	if (g_ngi->_gameVersion >= 201501) {
		if (!currMovement())
			return;

		Movement *mov = currMovement();
		mov->_reverse = reverse;
		mov->_stopFrame = static_cast<int>(mov->_phases.size()) - 1 - mov->_stopFrame;
		return;
	}

	if (!(_flags & 1) || !currMovement())
		return;

	const int stopFrame = movementStopFrame();
	currMovement()->_reverse = reverse;
	_targetFrame = (int)currMovement()->_phases.size() - 1 - stopFrame;
}

// CAniObject::StopMovement(uint) (EEB6A)
void AniObject::stopMovementById(uint movementId) {
	if (g_ngi->_gameVersion >= 201501) {
		if (currMovement() && static_cast<uint>(_lastMovementId) == movementId)
			stopMovement(false);
		return;
	}

	if ((_flags & 1) && currMovement() && static_cast<uint>(_lastMovementId) == movementId)
		stopMovement(false);
}

// CAniObject::StopMovementToPrev (F10F4): the movement runs the other way to its start
void AniObject::stopMovementToPrev(bool keepSounds) {
	if (g_ngi->_gameVersion >= 201501) {
		// IsReverse (F1098) is 0 without a movement
		setReverse(!(currMovement() && currMovement()->_reverse));
		stopMovement(keepSounds);
		// the second SetReverse finds no movement
		return;
	}

	if (!currMovement() || !(_flags & 1))
		return;

	setReverse(!currMovement()->_reverse);
	stopMovement(keepSounds);
}

void AniObject::adjustSomeXY() {
	if (currMovement()) {
		const int queueId = _messageQueueId;

		Common::Point point;

		point = currMovement()->getMovementSize(0, -1);

		int diff = abs(point.y) - abs(point.x);

		point = currMovement()->getMovementSize(1, -1);

		if (g_ngi->_gameVersion >= 201501) {
			// the pivot moves, then the object stands in the next statics
			const int pivotX = this->pivotX() + (diff > 0 ? point.x : 0);
			const int pivotY = this->pivotY() + (diff > 0 ? 0 : point.y);
			setCurStatics(currMovement()->_nextStatic);
			setCurMovement(nullptr);
			_targetFrame = -1;
			setPos(pivotX, pivotY);
			return;
		}

		if (diff > 0)
			_x += point.x;
		else
			_y += point.y;

		setCurStatics(currMovement()->_nextStatic);
		setCurMovement(nullptr);
		_targetFrame = -1;

		// the 2004 engine releases the queue that waits for the movement
		if (g_ngi->usesEngine2004()) {
			_messageQueueId = 0;

			if (_queueReleaseMode == 1)
				updateGlobalMessageQueue(queueId, _id);
		}
	}
}

MessageQueue *AniObject::moveToStatic(int msgNum) {
	g_ngi->_aniHandler->attachObject(_id);

	MessageQueue *mq = g_ngi->_aniHandler->makeQueue(this, msgNum, 0, nullptr, nullptr);

	if (!mq)
		return nullptr;

	if (mq->getCount() <= 0) {
		g_ngi->_globalMessageQueueList->addMessageQueue(mq);

		if (_flags & 1)
			_messageQueueId = mq->_listId;
	} else {
		if (!setQueue(mq)) {
			delete mq;

			return nullptr;
		}

		g_ngi->_globalMessageQueueList->addMessageQueue(mq);
	}

	return mq;
}

void AniObject::setStatic(int objId) {
	setStatic(objId, false, false);
}

void AniObject::setStatic(int objId, bool mirror) {
	setStatic(objId, mirror, true);
}

void AniObject::setStatic(int objId, bool mirror, bool useMirror) {
	if (g_ngi->_gameVersion < 201501) {
		_animExFlag = 0;

		stopQueue();
	}

	if (g_ngi->_gameVersion >= 201501) {
		// CAniObject::SetStatic (F22BC): the top left moves by the offset difference of the two
		// statics, turned and mirrored about the center of the old texture
		if (currMovement())
			stopMovementToPrev(true);
		Statics *statics = getStatic(objId);
		if (statics) {
			const bool newMirror = useMirror ? mirror : (_flags & 8) != 0;
			if (statics->_id != _staticsId || newMirror != ((_flags & 8) != 0)) {
				const float x = _x;
				const float y = _y;
				const Dims oldSize = currStatics() ? currStatics()->getDimensions() : Dims();
				const float centerX = x + oldSize.x * 0.5f * _scaleX;
				const float centerY = y + oldSize.y * 0.5f * _scaleX;
				// the offset of a statics (XML x, y) is -someXY
				const float oldOffsetX = currStatics() ? -currStatics()->_someX * _scaleX : 0.0f;
				const float oldOffsetY = currStatics() ? -currStatics()->_someY * _scaleY : 0.0f;

				setCurStatics(statics);
				_flags = (_flags & ~8) | (newMirror ? 8 : 0);

				const float newX = x - statics->_someX * _scaleX - oldOffsetX;
				const float newY = y - statics->_someY * _scaleY - oldOffsetY;
				const Dims newSize = statics->getDimensions();
				const float halfWidth = newSize.x * 0.5f * _scaleX;
				const float halfHeight = newSize.y * 0.5f * _scaleX;
				float dx = newX + halfWidth - centerX;
				const float dy = newY + halfHeight - centerY;
				if (newMirror)
					dx = -dx;
				const float c = cosf(_rotation);
				const float sn = sinf(_rotation);
				storeTopLeft((centerX + (dx * c - dy * sn)) - halfWidth, (centerY + (dx * sn + dy * c)) - halfHeight);
			}
		}
	} else if (currMovement() || currStatics()) {
		// the 2006 build: AniHandler_attachObject (42D770) takes the object itself
		if (g_ngi->usesEngine2006())
			g_ngi->_aniHandler->attachObject(this);
		else
			g_ngi->_aniHandler->attachObject(_id);

		g_ngi->_aniHandler->putObjectToStatic(this, objId);
	} else {
		setCurStatics(getStatic(objId));
	}

	if (g_ngi->_gameVersion >= 201501) {
		_movementTime = 0;
		return;
	}

	if (_messageQueueId) {
		if (g_ngi->_globalMessageQueueList->getMessageQueueById(_messageQueueId))
			g_ngi->_globalMessageQueueList->deleteQueueById(_messageQueueId);

		_messageQueueId = 0;
	}
}

// CAniObject +168: the last started movement, also when over (first: the lowest id)
int AniObject::getLastMovementId() const {
	if (_lastMovementId && g_ngi->_gameVersion >= 201501)
		return _lastMovementId;
	int first = 0;
	for (const Movement *movement : _movements) {
		if (!first || movement->_id < first)
			first = movement->_id;
	}
	return first;
}

// CAniObject::GetCurFrame (F112C)
int AniObject::getCurFrame() const {
	return currMovement() ? currMovement()->_curFrame : -1;
}

// CAniObject::SetCurFrame (F0C76)
void AniObject::setCurFrame(int frame, bool keepPhaseTimer, bool silent) {
	if (!currMovement())
		return;

	currMovement()->setCurFrame(_x, _y, frame, true, (_flags & 8) != 0, _scaleX, _scaleY, _rotation, keepPhaseTimer, silent);
	storeTopLeft(_x, _y);
}

// CAniObject::FastStartMovement (F0CC4): silent start, last frame (first if reversed), stop
bool AniObject::fastStartMovement(int movementId, bool reverse) {
	if (!startMovement(movementId, 0, -1, (_flags & 8) != 0, false, reverse, -1, true))
		return false;
	int frame = 0;
	if (!reverse) {
		Movement *movement = currMovement();
		if (g_ngi->_gameVersion >= 201501)
			frame = (int)movement->_phases.size() - 1;
		else
			frame = (int)(movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size()) - 1;
	}
	setCurFrame(frame, true, true);
	stopMovement();
	return true;
}

static bool movementIdLess(const Movement *a, const Movement *b) {
	return static_cast<uint16>(a->_id) < static_cast<uint16>(b->_id);
}

// CAniObject::FindMovementsBeginStatic (F15EC): depth first search from the statics to the
// target, by id; forwards only linked movements, reversed those that end at the statics
Common::Array<Movement *> AniObject::findMovementsBeginStatic(int excludedMovementId, int fromStaticsId, int toStaticsId, Common::Array<Movement *> visited, bool ignoreLink) {
	Common::Array<Movement *> result;
	Common::Array<Movement *> candidates;
	Common::Array<Movement *> sorted = _movements;
	Common::sort(sorted.begin(), sorted.end(), movementIdLess);

	for (Movement *movement : sorted) {
		if (movement->_id == excludedMovementId || (!ignoreLink && !movement->_link))
			continue;
		bool seen = false;
		for (Movement *other : visited) {
			if (other == movement)
				seen = true;
		}
		if (seen)
			continue;
		const int start = movement->_prevStatic->_id;
		const int end = movement->_nextStatic->_id;
		if (ignoreLink) {
			if (start == toStaticsId) {
				if (end == fromStaticsId) {
					result.push_back(movement);
					return result;
				}
			} else if (end == fromStaticsId && start != fromStaticsId) {
				candidates.push_back(movement);
				visited.push_back(movement);
			}
		} else if (start == fromStaticsId) {
			if (end == toStaticsId) {
				result.push_back(movement);
				return result;
			}
			if (fromStaticsId != end) {
				candidates.push_back(movement);
				visited.push_back(movement);
			}
		}
	}

	for (Movement *candidate : candidates) {
		Common::Array<Movement *> path = findMovementsBeginStatic(candidate->_id, candidate->_nextStatic->_id, toStaticsId, visited, ignoreLink);
		if (path.empty())
			break;
		result.push_back(candidate);
		for (Movement *step : path)
			result.push_back(step);
	}
	return result;
}

// the search of GetLinkedMovements (F1770), IsExistLinkedMovements (F1ED8), MoveToStatic (F1B0C):
// linked movements first, then all of them as the first step
bool AniObject::findLinkedChain(int fromStaticsId, int toStaticsId, Common::Array<Movement *> &chain) {
	chain.clear();
	Common::Array<Movement *> sorted = _movements;
	Common::sort(sorted.begin(), sorted.end(), movementIdLess);

	for (int pass = 0; pass < 2; pass++) {
		Common::Array<Movement *> candidates;
		for (Movement *movement : sorted) {
			if (pass == 0 && !movement->_link)
				continue;
			const int start = movement->_prevStatic->_id;
			const int end = movement->_nextStatic->_id;
			if (end == toStaticsId) {
				if (start == fromStaticsId) {
					chain.push_back(movement);
					return true;
				}
			} else if (start == fromStaticsId && end != fromStaticsId) {
				candidates.push_back(movement);
			}
		}
		for (Movement *candidate : candidates) {
			Common::Array<Movement *> path = findMovementsBeginStatic(candidate->_id, candidate->_nextStatic->_id, toStaticsId, candidates, false);
			if (!path.empty()) {
				chain.push_back(candidate);
				for (Movement *step : path)
					chain.push_back(step);
				return true;
			}
		}
	}
	return false;
}

// CAniObject::GetLinkedMovements (F1770)
MessageQueue *AniObject::getLinkedMovements(int fromStaticsId, int toStaticsId) {
	if (currMovement())
		return nullptr;
	MessageQueue *queue = new MessageQueue(nullptr, false, 1);
	if (toStaticsId == fromStaticsId)
		return queue;
	Common::Array<Movement *> chain;
	if (findLinkedChain(fromStaticsId, toStaticsId, chain)) {
		for (Movement *movement : chain) {
			Command *command = new Command(_id, kCmdStartMovement, movement->_id, 0, 0, 0, 1, 0, 0, 0);
			command->_excFlags = 2;
			command->setParamInt("aniId", _id);
			command->setParamInt("moveId", movement->_id);
			queue->addCommandToEnd(command);
		}
	}
	return queue;
}

// CAniObject::IsExistLinkedMovements (F1ED8)
bool AniObject::isExistLinkedMovements(int fromStaticsId, int toStaticsId) {
	if (fromStaticsId == toStaticsId)
		return true;
	Common::Array<Movement *> chain;
	return findLinkedChain(fromStaticsId, toStaticsId, chain);
}

// CAniObject::MoveToStatic (F1B0C)
void AniObject::moveToStaticChain(int staticsId) {
	if (currMovement())
		stopMovementToPrev(true);
	if (_staticsId == staticsId)
		return;

	const int current = _staticsId;
	Common::Array<Movement *> sorted = _movements;
	Common::sort(sorted.begin(), sorted.end(), movementIdLess);

	// forwards: linked movements that lead to the statics, else from any movement
	Common::Array<Movement *> candidates;
	Common::Array<Movement *> chain;
	if (findLinkedChain(current, staticsId, chain)) {
		for (Movement *step : chain)
			fastStartMovement(step->_id, false);
		return;
	}

	// backwards: the movements that end at the current statics, played in reverse
	candidates.clear();
	for (Movement *movement : sorted) {
		const int start = movement->_prevStatic->_id;
		const int end = movement->_nextStatic->_id;
		if (end != current)
			continue;
		if (start == staticsId) {
			fastStartMovement(movement->_id, true);
			return;
		}
		if (end != start)
			candidates.push_back(movement);
	}
	for (Movement *candidate : candidates) {
		Common::Array<Movement *> path = findMovementsBeginStatic(candidate->_id, candidate->_nextStatic->_id, staticsId, candidates, true);
		if (!path.empty()) {
			chain.push_back(candidate);
			for (Movement *step : path)
				chain.push_back(step);
			break;
		}
	}
	if (chain.empty()) {
		setStatic(staticsId, false);
		return;
	}
	for (Movement *step : chain)
		fastStartMovement(step->_id, true);
}

void AniObject::hide() {
	// CMessageQueue::ExecuteCmdHide hides the object whatever it does
	if (g_ngi->_gameVersion >= 201501 || !_messageQueueId) {
		if (_flags & 4)
			_flags ^= 4;
	}
}

void AniObject::show1(float x, float y, int movId, int mqId) {
	debugC(6, kDebugAnimation, "AniObject::show1(%g, %g, %d, %d)", x, y, movId, mqId);

	// CMessageQueue::ExecuteCmdShow (10CE00): the object is shown whatever its queue does
	if (_messageQueueId && g_ngi->_gameVersion < 201501)
		return;

	if (movId == -1) {
		_flags |= 4u;
		if (x != -1 && y != -1) {
			setPosF(x, y);
		}

		return;
	}

	Movement *mov = getMovement(movId);
	if (!mov)
		return;

	if (x != -1 && y != -1) {
		setPosF(x, y);
	}

	setCurStatics(mov->_prevStatic);

	// the Android SetStatic reads Statics::_x/_y as offsets: ExecuteCmdShow does not write them
	if (g_ngi->_gameVersion < 201501) {
		const Common::Point point = mov->_prevStatic->getSomeXY();
		currStatics()->_x = static_cast<int>(x) - point.x;
		currStatics()->_y = static_cast<int>(y) - point.y;
	}

	currStatics()->_countdown = currStatics()->_delay;

	_flags |= 4;
	setCurMovement(nullptr);

	if (isMirrored(mov))
		_flags |= 8;
	else if (_flags & 8)
		_flags ^= 8;

	if (_flags & 1)
		_flags ^= 1;

	setPosF(x, y);

	// ExecuteCmdShow does not tie the object to a queue
	if (g_ngi->_gameVersion < 201501)
		_messageQueueId = mqId;
}

void AniObject::show2(int x, int y, int movementId, int mqId) {
	if (movementId == -1) {
		_flags |= 4u;
		return;
	}

	// AniObject_show2 (413100, 199705): the object stands on the first statics of the movement
	if (g_ngi->usesEngine1997()) {
		Movement *mov = getMovement(movementId);

		if (_messageQueueId || !mov || !mov->_prevStatic)
			return;

		_x = x;
		_y = y;

		if (currMovement()) {
			currMovement()->_x = x;
			currMovement()->_y = y;
		}

		setCurStatics(mov->_prevStatic);

		const Common::Point point = currStatics()->getSomeXY();

		setCurMovement(nullptr);
		currStatics()->_x = x - point.x;
		currStatics()->_y = y - point.y;
		_flags |= 4;

		if (mov->_currMovement)
			_flags |= 8;
		else
			_flags &= ~8;

		_flags &= ~1;
		return;
	}

	if (!_messageQueueId) {
		_messageQueueId = mqId;

		Movement *mov = getMovement(movementId);

		if (mov) {
			setCurStatics(mov->_prevStatic);
			setCurMovement(mov);
			mov->setLast();
			mov->setPos(x, y);
			mov->gotoFirstFrame();

			Common::Point point = mov->getCurrDynamicPhaseXY();
			currStatics()->_x = mov->_x - point.x - mov->_prevStepX;
			currStatics()->_y = mov->_y - point.y - mov->_prevStepY;

			point = currStatics()->getSomeXY();
			_flags |= 4;
			const float posX = currStatics()->_x + point.x;
			const float posY = currStatics()->_y + point.y;
			if (g_ngi->_gameVersion < 201501) {
				_x = posX;
				_y = posY;
			}

			if (isMirrored(mov)) {
				_flags |= 8;
			} else {
				if (_flags & 8)
					_flags ^= 8;
			}

			if (_flags & 1)
				_flags ^= 1;

			_flags |= 0x20;
			if (g_ngi->_gameVersion >= 201501)
				setPos(posX, posY);
		}
	}
}

void AniObject::playIdle() {
	if (isIdle())
		adjustSomeXY();
}

// CAniObject::StartSliding (F0E3C)
bool AniObject::startSliding(int movementId, bool cycled, int stopFrame, bool mirror, float stepX, float stepY) {
	if (currMovement())
		stopMovement(false);
	_movementTime = 0;
	_lastMovementId = movementId;

	Movement *mov = getMovement(movementId);
	if (!mov)
		return false;

	const bool startMirror = mov->_mirrorPrev != mirror;
	if (_staticsId != mov->_prevStatic->_id || ((_flags & 8) != 0) != startMirror)
		setStatic(mov->_prevStatic->_id, startMirror);
	_flags = (_flags & ~8) | (mirror ? 8 : 0);

	const Vector2 oldSize = getSizeF();
	mov->slide(_x, _y, stopFrame, oldSize.x, oldSize.y, _scaleX, _scaleY, _rotation, cycled, mirror, stepX, stepY);
	setCurMovement(mov);
	storeTopLeft(_x, _y);

	debugC(1, kDebugAnimation, "movement slide: t %u ani %d copy %d movement %d pos %d,%d flags %x mirror %d", g_system->getMillis(), _id, _copyId, movementId, pivotX(), pivotY(),
		_flags, mirror);
	return true;
}

// CAniObject::StartMovement (F0D46)
bool AniObject::startMovementAndroid(int movementId, int stopFrame, bool mirror, bool cycled, bool reverse, int startFrame, bool silent) {
	if (currMovement()) {
		debugC(1, kDebugInfo, "INFO t %u movement %d of %d is started while %d runs (frame %d of %d, queue %d)", g_system->getMillis(), movementId, _id,
			currMovement()->_id, currMovement()->_curFrame, (int)currMovement()->_phases.size(), _queue ? _queue->_listId : 0);
		stopMovementToPrev(true);
	}
	_movementTime = 0;
	_lastMovementId = movementId;

	Movement *mov = getMovement(movementId);
	if (!mov)
		return false;

	Statics *start = reverse ? mov->_nextStatic : mov->_prevStatic;
	const bool startMirror = (reverse ? mov->_mirrorNext : mov->_mirrorPrev) != mirror;
	if ((_staticsId != start->_id || ((_flags & 8) != 0) != startMirror) && startFrame == -1)
		setStatic(start->_id, startMirror);
	_flags = (_flags & ~8) | (mirror ? 8 : 0);

	// the size of the statics, before the first phase is set
	const Vector2 oldSize = getSizeF();
	const bool started = mov->start(_x, _y, stopFrame, oldSize.x, oldSize.y, _scaleX, _scaleY, _rotation, cycled, mirror, reverse, silent);

	setCurMovement(mov);
	storeTopLeft(_x, _y);

	debugC(1, kDebugAnimation, "movement start: t %u ani %d copy %d movement %d pos %d,%d topleft %d,%d flags %x mirror %d frame %d", g_system->getMillis(), _id, _copyId, movementId,
		pivotX(), pivotY(), topLeft().x, topLeft().y, _flags, mirror, mov->_curFrame);

	if (startFrame != -1)
		setCurFrame(startFrame, true, false);
	if (!started)
		stopMovement(false);

	return started;
}

void AniObject::startSliding(int movementId, int messageQueueId, int x, int y, const PointList &points, int someDynamicPhaseIndex, bool mirror, bool cycled) {
	Movement *mov = nullptr;

	// AniObject_startSliding (43BA10): with the flag 0x80 nothing happens
	if (g_ngi->_gameVersion < 200408 && (_flags & 0x80))
		return;

	if (!(_flags & 0x80)) {
		if (!_messageQueueId)
			for (uint i = 0; i < _movements.size(); i++) {
				if (_movements[i]->_id == movementId) {
					mov = _movements[i];
					break;
				}
			}
	}

	if (!mov) {
		updateGlobalMessageQueue(messageQueueId, _id);

		return;
	}


	if (currMovement() || !currStatics())
		return;

	Common::Point point = currStatics()->getSomeXY();

	int newx = _x - point.x;
	int newy = _y - point.y;

	setCurMovement(mov);

	if (_flags & 0x40)
		currMovement()->setLast();
	else
		currMovement()->gotoFirstFrame();

	_stepArray.clear();
	_stepArray.insertPoints(points);

	if (!(_flags & 0x40)) {
		if (!currMovement()->_curFrame) {
			point = _stepArray.getCurrPoint();
			newx += point.x + currMovement()->_prevStepX;
			newy += point.y + currMovement()->_prevStepY;
			_stepArray.gotoNextPoint();

			Command *ex = currMovement()->_curPhase->getCommand();

			if (ex) {
				if (ex->_cmd == kCmdSound) {
					Command *newEx = ex->createClone();

					newEx->_excFlags |= 2u;
					// AniObject_startSliding (434E50, 200502): the sound knows its animation
					if (g_ngi->usesEngine2005()) {
						newEx->_sceneClickX = _id;
						newEx->_sceneClickY = _copyId;
					}
					newEx->sendMessage();
				}
			}
		}
	}

	point = currMovement()->getCurrDynamicPhaseXY();
	setPos(point.x + newx, point.y + newy);

	if ((currMovement()->_nextStatic->_id >> 8) & 0x40)
		_flags |= 8;
	else
		_flags &= 0xFFF7;

	_flags |= 1;
	_messageQueueId = messageQueueId;
	currMovement()->_curPhase->_countdown = currMovement()->_curPhase->_delay;
	currMovement()->_counter = 0;
	_counter = _initialCounter;
	_targetFrame = someDynamicPhaseIndex;

	// AniObject_startSliding (41BEF0): lostpilots does not post the start of the movement
	if (!g_ngi->usesEngine2006()) {
		Command *ex = new Command(_id, kCmdMessage, kMsgAniMovementStarted, 0, 0, movementId, 1, 0, 0, 0);

		ex->_param = _copyId;
		ex->_excFlags = 2;
		ex->postMessage();
	}
}

bool AniObject::startAnimEx(int movid, int parId, int flag1, int flag2) {
	bool res = startMovement(movid, parId, -1);
	if (res)
		_animExFlag = 1;

	_targetFrame = -1;
	return res;
}

bool AniObject::startMovement(int movementId, int messageQueueId, int dynPhaseIdx, bool mirror, bool cycled, bool reverse, int startFrame, bool silent) {
	// the Android StartMovement ignores the queue of the object
	if (g_ngi->_gameVersion >= 201501)
		return startMovementAndroid(movementId, dynPhaseIdx, mirror, cycled, reverse, startFrame, silent);

	if (_flags & 0x80)
		return false;

	debugC(4, kDebugAnimation, "AniObject::startMovement(%d, %d, %d) (%s [%d]) [%g, %g]", movementId, messageQueueId, dynPhaseIdx, transCyrillic(_title), _id, _x, _y);

	if (_messageQueueId) {
		updateGlobalMessageQueue(messageQueueId, _id);
		return false;
	}

	Movement *mov = getMovement(movementId);
	if (!mov) {
		updateGlobalMessageQueue(messageQueueId, _id); // the queue sees that the object stands
		return false;
	}

	if (mov == currMovement()) {
		_flags |= 1;
		_messageQueueId = messageQueueId;

		return true;
	}

	int newx = _x;
	int newy = _y;
	Common::Point point;

	// AniObject_startMovement (434B00): the position through the vtable slot 9, AniObject_getPos
	if (g_ngi->usesEngine2005()) {
		point = getPos();
		newx = point.x;
		newy = point.y;
	}

	// a reverse movement starts from its next statics
	reverse = (_flags & 0x40) != 0;
	if (mirror)
		newx = -newx;

	if (currMovement()) {
		point = currMovement()->getCurrDynamicPhaseXY();

		newx -= point.x;
		newy -= point.y;

	} else if (currStatics()) {
		point = currStatics()->getSomeXY();
		if (reverse ? mov->_mirrorNext : mov->_mirrorPrev)
			point.x = currStatics()->getDimensions().x - point.x;

		newx -= point.x;
		newy -= point.y;
	}

	setCurMovement(mov);

	_stepArray.clear();

	if (reverse) {
		currMovement()->setLast();
	} else {
		currMovement()->gotoFirstFrame();
	}

	if (!reverse) {
		if (!currMovement()->_curFrame) {
			point = _stepArray.getCurrPoint();
			newx += point.x + currMovement()->_prevStepX;
			newy += point.y + currMovement()->_prevStepY;

			_stepArray.gotoNextPoint();

			Command *ex = currMovement()->_curPhase->getCommand();
			if (ex) {
				if (ex->_cmd == kCmdSound) {
					Command *newex = ex->createClone();
					newex->_excFlags |= 2;
					// AniObject_startMovement (434B00, 200502): the sound knows its animation, no queue
					if (g_ngi->usesEngine2005()) {
						newex->_sceneClickX = _id;
						newex->_sceneClickY = _copyId;
						newex->handleMessage();
					} else {
						newex->sendMessage();
					}
				}
			}
		}
	}

	point = currMovement()->getCurrDynamicPhaseXY();
	newx += point.x;
	setPos(mirror ? -newx : newx, point.y + newy);

	if (mirror || (currMovement()->_nextStatic->_id & 0x4000))
		_flags |= 8;
	else
		_flags &= 0xFFF7;

	_flags |= 1;

	_messageQueueId = messageQueueId;
	currMovement()->_curPhase->_countdown = currMovement()->_curPhase->_delay;
	currMovement()->_counter = 0;

	_counter = _initialCounter;
	_targetFrame = dynPhaseIdx;

	_stepArray.clear();

	debugC(1, kDebugAnimation, "movement start: t %u ani %d copy %d movement %d pos %g,%g topleft %d,%d flags %x mirror %d frame %d", g_system->getMillis(), _id, _copyId, movementId, _x, _y,
		static_cast<int>(getPositionF().x), static_cast<int>(getPositionF().y), _flags, mirror, currMovement()->_curFrame);

	// AniObject_startMovement (41BC10): lostpilots does not post the start of the movement
	if (!g_ngi->usesEngine2006()) {
		Command *newex = new Command(_id, kCmdMessage, kMsgAniMovementStarted, 0, 0, movementId, 1, 0, 0, 0);

		newex->_param = _copyId;
		newex->_excFlags = 2;

		newex->postMessage();
	}

	return true;
}

Common::Point *AniObject::calcStepLen(Common::Point *p) {
	if (currMovement()) {
		Common::Point point;

		point = currMovement()->getMovementSize(0, currMovement()->_curFrame);

		p->x = point.x;
		p->y = point.y;

		int idx = _stepArray.getCurrPointIndex() - currMovement()->_curFrame - 1;

		if (idx >= 0) {
			point = _stepArray.getPoint(idx, currMovement()->_curFrame + 2);
			p->x += point.x;
			p->y += point.y;
		}
	} else {
		p->x = 0;
		p->y = 0;
	}

	return p;
}

Statics::Statics() {
	_data = nullptr;
}

// CStatics::CStatics (F0500)
Statics::Statics(Scene *scene, int aniId) : GameObject(scene) {
	_data = nullptr;
	_aniId = aniId;
}

// CStatics::Init (EF69C)
void Statics::init(const XmlNode &node) {
	GameObject::init(node);
	const Common::Path path = PathManager::makeStaticsPath(_scene->_sceneId, _aniId, _id, _locale);
	if (g_ngi->_gameVersion >= 201501)
		_texture = createTexture(path);
	else
		createTexture(*this, path);
	// the offset of the texture is kept as the anchor of the Windows code
	_offsetX = node.attrFloat("x", 0.0f);
	_offsetY = node.attrFloat("y", 0.0f);
	_someX = -static_cast<int>(_offsetX);
	_someY = -static_cast<int>(_offsetY);
}

// CStatics::CStatics (F26B4): the CGameObject part is copied, the animation id is not
Statics::Statics(Statics *src, bool reverse) : GameObject(src), Phase(src, reverse) {
	_offsetX = src->_offsetX;
	_offsetY = src->_offsetY;

	if (reverse) {
		_id ^= 0x4000;
		_title = sO_MirroredTo + src->_title;
	} else {
		_title = src->_title;
	}

	_memfilename = src->_memfilename;
}

bool Statics::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Statics::load()");

	Phase::load(file);

	_id = file.readUint16LE();

	_title = file.readPascalString();
	debugC(6, kDebugXML, "%% <STATICS id=\"%s\" name=\"%s\" %s />",
		g_ngi->gameIdToStr(_id).c_str(), transCyrillic(_title), Phase::toXML().c_str());

	_picture.load(file);

	return true;
}

void Statics::init() {
	Phase::init();

	if (_id & 0x4000) {
		_bitmap.reset(_bitmap->reverseImage());
	}
}

Common::Point Statics::getSomeXY() const {
	if (g_ngi->usesEngine1997())
		return getBottomThirdXY();

	if (g_ngi->usesEngine2005())
		return const_cast<Statics *>(this)->getDefXY();

	return Common::Point(_someX, _someY);
}

Common::Point Statics::getCenter() const {
	if (g_ngi->usesEngine2005())
		const_cast<Statics *>(this)->getRect();

	Common::Rect rect(_rect);

	if (_id & 0x4000) {
		const Dims dims = getDimensions();
		rect.moveTo(dims.x - _rect.right, _rect.top);
	}

	return Common::Point(rect.left + _rect.width() / 2,
						 rect.top + _rect.height() / 2);
}

Movement::Movement() {
	initFields();
}

// CMovement::CMovement (F053C)
Movement::Movement(Scene *scene, int aniId) : GameObject(scene) {
	initFields();
	_aniId = aniId;
}

void Movement::initFields() {
	_lastFrameSpecialFlag = 0;
	_flipFlag = 0;
	_updateFlag1 = 0;
	_prevStatic = nullptr;
	_nextStatic = nullptr;
	_prevStepX = 0;
	_prevStepY = 0;
	_nextStepX = 0;
	_nextStepY = 0;
	_link = 1;
	_field_78 = 0;
	_field_84 = 0;
	_curPhase = nullptr;
	_field_8C = 0;
	_curFrame = 0;
	_field_94 = 0;
	_currMovement = nullptr;
	_counter = 0;
	_loopDelay = 83;
}


// CMovement::Init (F0618)
void Movement::init(const XmlNode &node) {
	GameObject::init(node);
	if (node.checkAttr("nIdNext")) {
		_nextStaticId = static_cast<int16>(g_ngi->_gameProject->_objectIds.find(node.attrStr("nIdNext", "")));
	} else {
		warning("Can't found next static for movement.");
		_nextStaticId = -1;
	}
	if (node.checkAttr("nIdPrev")) {
		_prevStaticId = static_cast<int16>(g_ngi->_gameProject->_objectIds.find(node.attrStr("nIdPrev", "")));
	} else {
		warning("Can't found prev static for movement.");
		_prevStaticId = -1;
	}
	_prevStepX = static_cast<int>(node.attrFloat("nPrevStepX", 0.0f));
	_prevStepY = static_cast<int>(node.attrFloat("nPrevStepY", 0.0f));
	_nextStepX = static_cast<int>(node.attrFloat("nNextStepX", 0.0f));
	_nextStepY = static_cast<int>(node.attrFloat("nNextStepY", 0.0f));
	_mirrorPrev = node.attrBool("mirrorPrev", false);
	_mirrorNext = node.attrBool("mirrorNext", false);
	_loopDelay = node.attrInt("dwLoopDelay", 42);
	_dxt = node.attrBool("dxt", false);
	_link = node.attrBool("link", true);
	for (uint i = 0; i < node.childCount(); i++) {
		if (node[i].name() != "PHASE")
			continue;
		Phase *phase = new Phase(node[i], _scene->_sceneId, _aniId, _id, i, _dxt, _locale);
		_phases.push_back(phase);
		_framePosOffsets.push_back(Common::Point(static_cast<int>(phase->getX()), static_cast<int>(phase->getY())));
	}
	_cycled = false;
	_mirror = false;
	_reverse = false;
	_timerRuns = true;
	_slideX = 0.0f;
	_slideY = 0.0f;
	if (g_ngi->_gameVersion >= 201501) {
		_curFrame = -1;
		_stopFrame = static_cast<int>(_phases.size()) - 1;
		// the pointer cache of the phase has a value before the first frame
		if (!_phases.empty())
			_curPhase = _phases[0];
	}
}

Movement::~Movement() {
	if (g_ngi->_gameVersion >= 201501) {
		// CMovement::~CMovement (EEC7C): the movement owns its phases only
		for (uint i = 0; i < _phases.size(); i++)
			delete _phases[i];
		return;
	}

	if (!_currMovement) {
		if (_updateFlag1) {
			_phases[0]->unload();
			delete _phases.remove_at(0);
		}

		// FIXME: At this point, the last entry in _phases is invalid
		for (uint i = 0; i + 1 < _phases.size(); i++) {
			Phase *phase = _phases[i];
			if (phase != _prevStatic && phase != _nextStatic)
				delete phase;
			else
				_phases[i]->unload();
		}
	}
}

Movement::Movement(Movement *src, AniObject *ani) {
	_mirrorPrev = src->_mirrorPrev;
	_mirrorNext = src->_mirrorNext;
	_lastFrameSpecialFlag = 0;
	_flipFlag = src->_flipFlag;
	_updateFlag1 = src->_updateFlag1;
	_prevStatic = nullptr;
	_nextStatic = nullptr;
	_prevStepX = 0;
	_prevStepY = 0;
	_nextStepX = 0;
	_nextStepY = 0;

	_field_78 = 0;
	_field_84 = 0;
	_curPhase = nullptr;
	_field_8C = 0;
	_curFrame = src->_curFrame;
	_field_94 = 0;

	_somePoint.x = 0;
	_somePoint.y = 0;

	_currMovement = src;
	_x = src->_x;
	_y = src->_y;

	initStatics(ani);

	_loopDelay = src->_loopDelay;
	_counter = src->_counter;
	_link = src->_link;

	updateCurrDynamicPhase();
}

Movement::Movement(Movement *src, int *oldIdxs, int newSize, AniObject *ani) : GameObject(src) {
	_x = src->_x;
	_y = src->_y;
	_z = src->_z;
	_mirrorPrev = src->_mirrorPrev;
	_mirrorNext = src->_mirrorNext;
	_lastFrameSpecialFlag = 0;
	_updateFlag1 = 1;
	_prevStatic = nullptr;
	_nextStatic = nullptr;
	_prevStepX = 0;
	_prevStepY = 0;
	_nextStepX = 0;
	_nextStepY = 0;

	_counter = 0;
	_loopDelay = 0;

	_field_78 = 0;
	_field_84 = 0;
	_curPhase = nullptr;
	_field_8C = 0;
	_curFrame = 0;
	_field_94 = 0;

	_somePoint.x = 0;
	_somePoint.y = 0;

	_link = src->_link;
	_flipFlag = src->_flipFlag;
	_currMovement = nullptr;

	if (g_ngi->_gameVersion >= 201501) {
		copyAndroid(src, ani);
		return;
	}

	_prevStepX = src->_prevStepX;
	_prevStepY = src->_prevStepY;
	_nextStepX = src->_nextStepX;
	_nextStepY = src->_nextStepY;

	if (newSize != -1) {
		if (newSize >= (int)src->_phases.size() + 1)
			newSize = src->_phases.size() + 1;
	} else {
		newSize = src->_phases.size();
	}

	if (!newSize) {
		warning("Movement::Movement: newSize = 0");

		return;
	}

	_framePosOffsets.resize(newSize);

	if (oldIdxs) {
		for (int i = 0; i < newSize - 1; i++, oldIdxs++) {
			if (oldIdxs[i] == -1) {
				_phases.push_back(src->_prevStatic);
			} else {
				src->setCurFrame(oldIdxs[i]);

				_phases.push_back(src->_curPhase);

				_framePosOffsets[i].x = src->_framePosOffsets[oldIdxs[i]].x;
				_framePosOffsets[i].y = src->_framePosOffsets[oldIdxs[i]].y;
			}
		}
		_prevStatic = dynamic_cast<Statics *>(_phases.front());
		_nextStatic = dynamic_cast<Statics *>(_phases.back());
	} else {
		for (int i = 0; i < newSize; i++) {
			src->setCurFrame(i);

			if (i < newSize - 1)
				_phases.push_back(new Phase(src->_curPhase, 0));

			_framePosOffsets[i].x = src->_framePosOffsets[i].x;
			_framePosOffsets[i].y = src->_framePosOffsets[i].y;
		}

		_prevStatic = ani->getStatic(src->_prevStatic->_id);
		_nextStatic = ani->getStatic(src->_nextStatic->_id);

		_phases.push_back(_nextStatic);

		this->_updateFlag1 = src->_updateFlag1;
	}

	updateCurrDynamicPhase();
	removeFirstPhase();

	_loopDelay = src->_loopDelay;
	_counter = src->_counter;
}

// CMovement::CMovement (F271C): CAniObject sets the statics of the copy from its own
void Movement::copyAndroid(Movement *src, AniObject *ani) {
	_prevStaticId = src->_prevStaticId;
	_nextStaticId = src->_nextStaticId;
	_prevStepX = src->_prevStepX;
	_prevStepY = src->_prevStepY;
	_nextStepX = src->_nextStepX;
	_nextStepY = src->_nextStepY;
	_curFrame = src->_curFrame;
	_stopFrame = src->_stopFrame;
	_loopDelay = src->_loopDelay;
	_mirrorPrev = src->_mirrorPrev;
	_mirrorNext = src->_mirrorNext;
	_link = src->_link;
	for (uint i = 0; i < src->_phases.size(); i++)
		_phases.push_back(new Phase(src->_phases[i], false));
	_cycled = src->_cycled;
	_reverse = src->_reverse;
	_slideX = src->_slideX;
	_slideY = src->_slideY;

	_framePosOffsets = src->_framePosOffsets;
	_prevStatic = ani->getStatic(_prevStaticId);
	_nextStatic = ani->getStatic(_nextStaticId);
	if (!_phases.empty())
		_curPhase = _phases[0];
	updateCurrDynamicPhase();
}

Common::String Movement::toXML() {
	return Common::String::format("id=\"%s\" name=\"%s\" x=%g y=%g priority=%g f8=%d",
		g_ngi->gameIdToStr(_id).c_str(), transCyrillic(_title), _x, _y, _z, _objectFlags);
}

// no caller: the movements are loaded with their animation (below)
bool Movement::load(MfcArchive &file) {
	return true;
}

bool Movement::load(MfcArchive &file, AniObject *ani) {
	// Movement_load (430790, 200404): the frames are named by the id of the animation
	if (g_ngi->usesEngine1997())
		g_ngi->_loadOwnerId = ani->_id;

	loadHead(file);
	_x = file.readSint32LE();
	_y = file.readSint32LE();
	_z = file.readUint16LE();
	loadFlags(file);

	int dynCount = file.readUint16LE();

	// Movement_load (411050, 199705): a movement without phases refers to another one
	const int noPhases = g_ngi->usesEngine1997() ? 0 : 0xffff;

	// Movement_ctorFromArchive (10032E50): no exception for the movement 486
	if (dynCount != noPhases || (_id == MV_MAN_TURN_LU && !g_ngi->usesEngine2002())) {
		_framePosOffsets.resize(dynCount + 2);

		for (int i = 0; i < dynCount; i++) {
			Phase *ph = new Phase();
			ph->load(file);

			_phases.push_back(ph);

			_framePosOffsets[i].x = ph->_x;
			_framePosOffsets[i].y = ph->_y;
		}

		int staticsid = file.readUint16LE();

		_prevStatic = ani->getStatic(staticsid);

		if (!_prevStatic && (staticsid & 0x4000)) {
			Statics *s = ani->getStatic(staticsid ^ 0x4000);
			_prevStatic = ani->addReverseStatics(s);
		}

		_prevStepX = file.readSint32LE();
		_prevStepY = file.readSint32LE();

		int staticsid2 = file.readUint16LE();

		_nextStatic = ani->getStatic(staticsid2);

		if (!_nextStatic && (staticsid2 & 0x4000)) {
			Statics *s = ani->getStatic(staticsid2 ^ 0x4000);
			_nextStatic = ani->addReverseStatics(s);
		}

		_nextStepX = file.readSint32LE();
		_nextStepY = file.readSint32LE();

		if (_nextStatic) {
			_phases.push_back(_nextStatic);

			_framePosOffsets[_phases.size() - 1].x = _nextStepX;
			_framePosOffsets[_phases.size() - 1].y = _nextStepY;
		}

		debugC(6, kDebugXML, "%% <MOVEMENT %s staticsId=\"%s\" mX=%d my=%d staticsId2=\"%s\" m2x=%d m2y=%d>",
			toXML().c_str(), g_ngi->gameIdToStr(staticsid).c_str(), _prevStepX, _prevStepY, g_ngi->gameIdToStr(staticsid2).c_str(), _nextStepX, _nextStepY);

		for (int i = 0; i < dynCount; i++)
			debugC(6, kDebugXML, "%% <PHASE %s />", _phases[i]->toXML().c_str());

		debugC(6, kDebugXML, "%% </MOVEMENT>");

	} else {
		int movid = file.readUint16LE();

		_currMovement = ani->getMovement(movid);
		_prevStatic = nullptr;
		_nextStatic = nullptr;

		initStatics(ani);
	}

	if (_prevStatic && _nextStatic) {
		if ((_prevStatic->_id ^ _nextStatic->_id) & 0x4000)
			_flipFlag = 1;
	}

	if (g_ngi->_gameProjectVersion >= 8)
		_link = file.readUint32LE();

	if (g_ngi->_gameProjectVersion < 12)
		_loopDelay = 83;
	else
		_loopDelay = file.readUint32LE();

	_counter = 0;
	updateCurrDynamicPhase();

	g_ngi->_loadOwnerId = 0;

	return true;
}

Common::Point Movement::getCurrDynamicPhaseXY() const {
	if (g_ngi->usesEngine1997())
		return _curPhase->getBottomThirdXY();

	if (g_ngi->usesEngine2005())
		return _curPhase->getDefXY();

	if (_mirrorNext && _curPhase == _nextStatic)
		return Common::Point(_curPhase->getDimensions().x - _curPhase->_someX, _curPhase->_someY);
	return Common::Point(_curPhase->_someX, _curPhase->_someY);
}

// CMovement::GetMovementSize (EFEC2); idx 0: from the previous statics, 1: from the current phase
Vector2 Movement::getCenterMovementSizeF(int idx, int dynidx) {
	if (g_ngi->_gameVersion < 201501)
		return getCenterMovementSizeWindows(idx, dynidx);

	const int stopFrame = _stopFrame;
	const int curFrame = _curFrame;
	const float slideX = _slideX;
	const float slideY = _slideY;
	const bool cycled = _cycled;
	const bool reverse = _reverse;
	const bool timerRuns = _timerRuns;
	const bool mirror = _mirror;
	Phase *curPhase = _curPhase;

	float x = 0.0f;
	float y = 0.0f;
	if (idx) {
		const Dims size = _phases[_curFrame]->getDimensions();
		y = y - (size.y * 0.5f);
		x = x - (size.x * 0.5f);
	} else {
		const Dims size = _prevStatic->getDimensions();
		y = y - (size.y * 0.5f);
		x = x - (size.x * 0.5f);
		start(x, y, -1, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, false, false, false, true);
	}

	if (dynidx == -1)
		dynidx = static_cast<int>(_phases.size()) - 1;

	setCurFrame(x, y, dynidx, false, false, 1.0f, 1.0f, 0.0f, false, true);

	Dims endSize;
	if (static_cast<int>(_phases.size()) - 1 == dynidx) {
		stop(x, y, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, dynidx);
		endSize = _nextStatic->getDimensions();
	} else {
		endSize = _phases[_curFrame]->getDimensions();
	}

	y = (endSize.y * 0.5f) + y;
	x = x + (endSize.x * 0.5f);

	_stopFrame = stopFrame;
	_curFrame = curFrame;
	_cycled = cycled;
	_curPhase = curPhase;
	_reverse = reverse;
	_timerRuns = timerRuns;
	_slideX = slideX;
	_slideY = slideY;
	_mirror = mirror;

	Vector2 result;
	result.x = 0.0f + x;
	result.y = 0.0f + y;
	return result;
}

Vector2 Movement::getCenterMovementSizeWindows(int idx, int dynidx) {
	// the original has no end statics in its phases: its last phase plus Stop is the end statics here
	const int last = (int)_phases.size() - 1;
	const int target = dynidx < 0 || dynidx >= last - 1 ? last : dynidx;
	Dims startSize;
	float dx = 0;
	float dy = 0;
	int frame;
	if (!idx) {
		startSize = _prevStatic->getDimensions();
		dx = _prevStepX;
		dy = _prevStepY;
		frame = 0;
	} else {
		startSize = getPhaseSize(_curFrame);
		frame = _curFrame;
	}
	const Dims endSize = getPhaseSize(target);
	while (frame != target) {
		const int next = frame < target ? frame + 1 : frame - 1;
		float slideX = 0.0f;
		float slideY = 0.0f;
		const Phase *phase = getPhase(next);
		if (idx && phase && (phase->_flags & 1))
			slideX = _slideX;
		if (idx && phase && (phase->_flags & 2))
			slideY = _slideY;
		if (next > frame) {
			if ((uint)next < _framePosOffsets.size()) {
				dx += slideX + _framePosOffsets[next].x;
				dy += slideY + _framePosOffsets[next].y;
			}
		} else if ((uint)frame < _framePosOffsets.size()) {
			dx -= slideX + _framePosOffsets[frame].x;
			dy -= slideY + _framePosOffsets[frame].y;
		}
		frame = next;
	}
	dx += (endSize.x - startSize.x) * 0.5f;
	dy += (endSize.y - startSize.y) * 0.5f;
	Vector2 size;
	size.x = dx;
	size.y = dy;
	return size;
}

// CMovement::GetStepToFrame (EF05E)
void Movement::getStepToFrame(int frame, float &dx, float &dy) const {
	dx = 0.0f;
	dy = 0.0f;
	if (frame >= static_cast<int>(_phases.size()) || frame < 0)
		return;

	for (int i = 0; i <= frame; i++) {
		dx += _phases[i]->getX();
		dy += _phases[i]->getY();
	}

	const Dims first = _phases[0]->getDimensions();
	const Dims current = _phases[frame]->getDimensions();
	dx = dx - ((first.x - current.x) * 0.5f);
	dy = dy - ((first.y - current.y) * 0.5f);
}

Common::Point Movement::getMovementSize(int idx, int dynidx) {
	int oldox = _x;
	int oldoy = _y;
	int oldidx = _curFrame;

	int x = 0;
	int y = 0;

	if (!idx) {
		const Common::Point point = _prevStatic->getSomeXY();
		int x1 = _prevStepX - point.x;
		int y1 = _prevStepY - point.y;

		setCurFrame(0);

		// Movement_getMovementSize (436110): Phase_getDefXY inits a phase that is not loaded yet
		if (g_ngi->usesEngine2005()) {
			const Common::Point anchor = _curPhase->getDefXY();

			x = anchor.x + x1;
			y = anchor.y + y1;
		} else {
			x = _curPhase->_someX + x1;
			y = _curPhase->_someY + y1;
		}
	}

	setPos(x, y);

	while (_curFrame != dynidx && setNext(nullptr, nullptr))
		;

	Common::Point p(_x, _y);

	setCurFrame(oldidx);
	setPos(oldox, oldoy);

	return p;
}

void Movement::setAlpha(int alpha) {
	if (_currMovement)
		for (uint i = 0; i < _currMovement->_phases.size(); i++) {
			_currMovement->_phases[i]->setAlpha(alpha);
		}
	else
		for (uint i = 0; i < _phases.size(); i++) {
			_phases[i]->setAlpha(alpha);
		}
}

Dims Movement::getPhaseSize(int phaseIndex) const {
	int idx = phaseIndex;

	if (idx == -1)
		idx = _curFrame;

	Phase *dyn;

	if (_currMovement)
		dyn = _currMovement->_phases[idx];
	else
		dyn = _phases[idx];

	return dyn->getDimensions();
}

void Movement::initStatics(AniObject *ani) {
	if (!_currMovement)
		return;

	debugC(7, kDebugAnimation, "Movement::initStatics()");

	_nextStatic = ani->addReverseStatics(_currMovement->_nextStatic);
	_prevStatic = ani->addReverseStatics(_currMovement->_prevStatic);

	_prevStepX = _currMovement->_prevStepX;
	_prevStepY = _currMovement->_prevStepY;

	_currMovement->setCurFrame(_currMovement->_updateFlag1 != 0 ? 1 : 0);

	int x1 = _currMovement->_prevStatic->getDimensions().x - _prevStepX;

	_prevStepX = x1 - _currMovement->_curPhase->getDimensions().x;

	_currMovement->setCurFrame(_currMovement->_curFrame);

	_nextStepX = _currMovement->_nextStepX;
	_nextStepY = _currMovement->_nextStepY;
	_currMovement->setLast();

	x1 = _currMovement->_nextStatic->getDimensions().x;
	_nextStepX = _currMovement->_curPhase->getDimensions().x - _nextStepX - x1;
}

void Movement::updateCurrDynamicPhase() {
	debugC(7, kDebugAnimation, "Movement::updateCurrDynamicPhase()");

	if (_currMovement) {
		if (_currMovement->_phases.size() == 0 || (uint)_curFrame >= _currMovement->_phases.size())
			return;

		if (_currMovement->_phases[_curFrame])
			_curPhase = _currMovement->_phases[_curFrame];
	} else {
		if (_phases.size() == 0 || (uint)_curFrame >= _phases.size())
			return;

		if (_phases[_curFrame])
			_curPhase = _phases[_curFrame];
	}
}

int Movement::calcDuration() {
	int res = 0;

	if (_currMovement)
		for (uint i = 0; i < _currMovement->_phases.size(); i++) {
			res += _currMovement->_phases[i]->_delay + 1;
		}
	else
		for (uint i = 0; i < _phases.size(); i++) {
			res += _phases[i]->_delay + 1;
		}

	return res;
}

int Movement::countPhasesWithFlag(int maxidx, int flag) {
	int res = 0;
	int sz;

	if (_currMovement)
		sz = _currMovement->_phases.size();
	else
		sz = _phases.size();

	if (maxidx < 0)
		maxidx = sz;

	for (int i = 0; i < maxidx && i < sz; i++)
		if (getPhase(i)->_flags & flag)
			res++;

	return res;
}

void Movement::setCurFrame(int index) {
	debugC(7, kDebugAnimation, "Movement::setCurFrame(%d)", index);

	// Movement_setFrame (433BD0)
	if (_curFrame == index && g_ngi->usesEngine2005())
		updateCurrDynamicPhase();

	while (_curFrame < index)
		setNext(nullptr, nullptr);

	while (_curFrame > index)
		gotoPrevFrame();
}

Phase *Movement::getPhase(int idx) {
	debugC(7, kDebugAnimation, "Movement::updateCurrDynamicPhase()");

	if (_currMovement) {
		if (_currMovement->_phases.size() == 0 || (uint)idx >= _currMovement->_phases.size())
			return nullptr;

		return _currMovement->_phases[idx];
	} else {
		if (_phases.size() == 0 || (uint)idx >= _phases.size())
			return nullptr;

		return _phases[idx];
	}
}

uint Movement::load() {
	if (g_ngi->_gameVersion >= 201501) {
		// CMovement::Load (EF448)
		uint size = 0;
		for (uint i = 0; i < _phases.size(); ++i)
			size += _phases[i]->loadTexture();
		return _dxt ? size >> 2 : size;
	}

	Movement *mov = this;
	while (mov->_currMovement)
		mov = mov->_currMovement;

	for (uint i = 0; i < mov->_phases.size(); i++) {
		if (mov->_phases[i] != mov->_nextStatic || !(mov->_nextStatic->_id & 0x4000))
			mov->_phases[i]->getPixelData();
	}

	if (!(mov->_prevStatic->_id & 0x4000))
		mov->_prevStatic->getPixelData();
	return 0;
}

uint Movement::unload() {
	if (g_ngi->_gameVersion >= 201501) {
		// CMovement::Unload (EF4B0)
		uint size = 0;
		for (uint i = 0; i < _phases.size(); ++i)
			size += _phases[i]->unloadTexture();
		return _dxt ? size >> 2 : size;
	}
	if (!_currMovement)
		for (uint i = 0; i < _phases.size(); i++)
			_phases[i]->unload();

	if (_prevStatic)
		_prevStatic->unload();
	return 0;
}

// CMovement::IsTextureLoaded (EEAEE): the current phase
bool Movement::isTextureLoaded() const {
	if (g_ngi->_gameVersion >= 201501)
		return _curFrame >= 0 && static_cast<uint>(_curFrame) < _phases.size() && _phases[_curFrame]->isTextureLoaded();
	return _curPhase && _curPhase->isTextureLoaded();
}

// CMovement::GetTexture (EED6C)
Texture *Movement::getTexture() const {
	if (_curFrame >= 0 && static_cast<uint>(_curFrame) < _phases.size())
		return _phases[_curFrame]->getTexture();
	return nullptr;
}

void Movement::removeFirstPhase() {
	if (_updateFlag1) {
		if (!_curFrame)
			setNext(nullptr, nullptr);

		if (!_currMovement) {
			delete _phases.remove_at(0);

			for (uint i = 0; i < _phases.size(); i++) {
				_framePosOffsets[i] = _framePosOffsets[i + 1];
			}
			_framePosOffsets.pop_back();
		}
		_curFrame--;
	}

	updateCurrDynamicPhase();
	_updateFlag1 = 0;
}

bool Movement::setNext(void (*callback1)(int, Common::Point *point, int, int), void (*callback2)(int *), bool mirror) {
	if (g_ngi->usesEngine2002())
		return setNextScaled(callback1, callback2);

	return setNextUnscaled(callback1, callback2, mirror);
}

bool Movement::setNextUnscaled(void (*callback1)(int, Common::Point *point, int, int), void (*callback2)(int *), bool mirror) {
	debugC(8, kDebugAnimation, "Movement::setNext()");

	if (!callback2) {
		if (_currMovement) {
			if ((uint)_curFrame == _currMovement->_phases.size() - 1
				&& !(_currMovement->_phases.back()->_countdown)) {
				return false;
			}
		} else if ((uint)_curFrame == _phases.size() - 1
					&& !(_phases.back()->_countdown)) {
			return false;
		}
	}

	if (_curPhase->_countdown) {
		_curPhase->_countdown--;
		return true;
	}

	const int oldX = _x;
	Common::Point point = getCurrDynamicPhaseXY();
	_x -= point.x;
	_y -= point.y;

	int deltax = 0;

	if (_currMovement)
		deltax = _currMovement->getPhaseSize(_curFrame).x;

	int oldDynIndex = _curFrame;

	if (callback2)
		callback2(&_curFrame);
	else
		_curFrame++;

	bool result = true;

	if (_currMovement) {
		if (_currMovement->_phases.size() <= (uint)_curFrame) {
			_curFrame = _currMovement->_phases.size() - 1;
			result = (callback2 == nullptr);
		}
		if (_curFrame < 0) {
			_curFrame = 0;
			result = false;
		}
		if (_currMovement->_framePosOffsets.size()) {
			if (callback1) {
				point = _currMovement->_framePosOffsets[_curFrame];
				callback1(_curFrame, &point, _x, _y);

				_x += deltax - point.x;
				_y += point.y;

				_x -= _currMovement->getPhaseSize(_curFrame).x;
			} else if (oldDynIndex >= _curFrame) {
				while (oldDynIndex > _curFrame) {
					_x += deltax;
					deltax = _currMovement->getPhaseSize(oldDynIndex).x;

					_x += _currMovement->_framePosOffsets[oldDynIndex].x;
					_y -= _currMovement->_framePosOffsets[oldDynIndex].y;
					oldDynIndex--;

					_x -= _currMovement->getPhaseSize(oldDynIndex).x;
				}
			} else {
				for (int i = oldDynIndex + 1; i <= _curFrame; i++) {
					_x += deltax;
					deltax = _currMovement->getPhaseSize(i).x;
					_x -= _currMovement->_framePosOffsets[i].x;
					_y += _currMovement->_framePosOffsets[i].y;
					_x -= _currMovement->getPhaseSize(i).x;
				}
			}
		}
	} else {
		if (_phases.size() <= (uint)_curFrame) {
			_curFrame = _phases.size() - 1;
			result = (callback2 == nullptr);
		}
		if (_curFrame < 0) {
			_curFrame = 0;
			result = false;
		}

		if (_framePosOffsets.size()) {
			if (callback1) {
				point.x = _framePosOffsets[_curFrame].x;
				point.y = _framePosOffsets[_curFrame].y;

				callback1(_curFrame, &point, _x, _y);
				_x += point.x;
				_y += point.y;
			} else if (oldDynIndex >= _curFrame) {
				for (int i = oldDynIndex; i > _curFrame; i--) {
					_x -= _framePosOffsets[i].x;
					_y -= _framePosOffsets[i].y;
				}
			} else {
				for (int i = oldDynIndex + 1; i <= _curFrame; i++) {
					_x += _framePosOffsets[i].x;
					_y += _framePosOffsets[i].y;
				}
			}
		}
	}

	updateCurrDynamicPhase();
	point = getCurrDynamicPhaseXY();
	_x += point.x;
	_y += point.y;

	if (mirror)
		_x = oldX - (_x - oldX);
	_curPhase->_countdown = _curPhase->_delay;

	return result;
}

bool Movement::gotoPrevFrame(bool mirror) {
	debugC(8, kDebugAnimation, "Movement::gotoPrevFrame()");

	if (g_ngi->usesEngine2002())
		return gotoPrevFrameScaled();

	if (!_curFrame) {
		setLast();
		return false;
	}

	const int oldX = _x;

	Common::Point point = getCurrDynamicPhaseXY();

	_x -= point.x;
	_y -= point.y;

	if (_currMovement) {
		if (_currMovement->_framePosOffsets.size()) {
			_x += _currMovement->getPhaseSize(_curFrame).x;
			_x += _currMovement->_framePosOffsets[_curFrame].x;
			_y -= _currMovement->_framePosOffsets[_curFrame].y;
		}

		_curFrame--;
		if (_curFrame < 0)
			_curFrame = _currMovement->_phases.size() - 1;

		_x -= _currMovement->getPhaseSize(_curFrame).x;
	} else {
		if (_framePosOffsets.size()) {
			_x -= _framePosOffsets[_curFrame].x;
			_y -= _framePosOffsets[_curFrame].y;
		}

		_curFrame--;
		if (_curFrame < 0)
			_curFrame = _phases.size() - 1;
	}

	updateCurrDynamicPhase();
	point = getCurrDynamicPhaseXY();

	_x += point.x;
	_y += point.y;

	// mirrored: the other way (as in setNext)
	if (mirror)
		_x = oldX - (_x - oldX);

	return true;
}

namespace {

// the truncating conversion of the original: (int)((double)value * scale)
int scaled(int value, float scale) {
	return static_cast<int>(static_cast<double>(value) * scale);
}

} // namespace

// Movement_setNext (100349C0): the centres of the phases and the sizes of a mirror follow the scale
bool Movement::setNextScaled(void (*callback1)(int, Common::Point *point, int, int), void (*callback2)(int *)) {
	Movement *parent = _currMovement;
	const PointList &offsets = parent ? parent->_framePosOffsets : _framePosOffsets;
	const Common::Array<Phase *> &list = parent ? parent->_phases : _phases;

	if (list.empty() || !_curPhase)
		return false;

	if (!callback2 && static_cast<uint>(_curFrame) == list.size() - 1 && !list.back()->_countdown)
		return false;

	if (_curPhase->_countdown) {
		_curPhase->_countdown--;

		return true;
	}

	bool result = true;
	const int oldX = _x;
	const int oldY = _y;

	_x -= scaled(_curPhase->_someX, _scale);
	_y -= scaled(_curPhase->_someY, _scale);

	// the size of a phase of the movement that is mirrored; -1 is its own frame
	int deltaX = 0;

	if (parent)
		deltaX = scaled(parent->getPhaseSize(_curFrame == -1 ? parent->_curFrame : _curFrame).x, _scale);

	const int oldFrame = _curFrame;

	if (callback2)
		callback2(&_curFrame);
	else
		_curFrame++;

	if (static_cast<int>(list.size()) <= _curFrame) {
		_curFrame = list.size() - 1;
		result = callback2 == nullptr;
	}

	if (_curFrame < 0) {
		_curFrame = 0;
		result = false;
	}

	if (!offsets.empty()) {
		if (parent) {
			if (callback1) {
				Common::Point point = offsets[_curFrame];

				callback1(_curFrame, &point, _x, _y);
				_x += deltaX - point.x;
				_y += point.y;
				_x -= parent->getPhaseSize(_curFrame == -1 ? parent->_curFrame : _curFrame).x;
			} else if (oldFrame >= _curFrame) {
				for (int i = oldFrame; i > _curFrame; i--) {
					_x += deltaX;
					deltaX = scaled(parent->getPhaseSize(i == -1 ? parent->_curFrame : i).x, _scale);
					_x += offsets[i].x;
					_y -= offsets[i].y;
					_x -= scaled(parent->getPhaseSize(i - 1 == -1 ? parent->_curFrame : i - 1).x, _scale);
				}
			} else {
				for (int i = oldFrame + 1; i <= _curFrame; i++) {
					_x += deltaX;
					deltaX = scaled(parent->getPhaseSize(i == -1 ? parent->_curFrame : i).x, _scale);
					_x -= offsets[i].x;
					_y += offsets[i].y;
					_x -= scaled(parent->getPhaseSize(i == -1 ? parent->_curFrame : i).x, _scale);
				}
			}
		} else if (callback1) {
			Common::Point point = offsets[_curFrame];

			callback1(_curFrame, &point, _x, _y);
			_x += point.x;
			_y += point.y;
		} else if (oldFrame >= _curFrame) {
			for (int i = oldFrame; i > _curFrame; i--) {
				_x -= offsets[i].x;
				_y -= offsets[i].y;
			}
		} else {
			for (int i = oldFrame + 1; i <= _curFrame; i++) {
				_x += offsets[i].x;
				_y += offsets[i].y;
			}
		}
	}

	updateCurrDynamicPhase();

	_x += scaled(_curPhase->_someX, _scale);
	_y += scaled(_curPhase->_someY, _scale);

	// a scaled movement stands where the scaled centres of the frames put it
	if (_scale != 1.0f) {
		const PointList &places = parent ? parent->_scaledCenters : _scaledCenters;

		if (_curFrame < static_cast<int>(places.size())) {
			Common::Point prev;
			const Common::Point current = places[_curFrame];

			if (_curFrame > 0)
				prev = places[_curFrame - 1];

			if (parent) {
				_x = oldX - current.x + prev.x;
			} else {
				_x = oldX + current.x - prev.x;
			}

			_y = oldY + current.y - prev.y;
		}
	}

	_curPhase->_countdown = _curPhase->_delay;

	return result;
}

// Movement_gotoPrevFrame (10034FF0)
bool Movement::gotoPrevFrameScaled() {
	Movement *parent = _currMovement;
	const PointList &offsets = parent ? parent->_framePosOffsets : _framePosOffsets;
	const int count = parent ? parent->_phases.size() : _phases.size();

	if (!_curFrame) {
		// the movement runs to its last frame
		while (count != 1 && _curFrame != count - 1)
			setNextScaled(nullptr, nullptr);

		return false;
	}

	if (!offsets.empty() && _curFrame < static_cast<int>(offsets.size())) {
		if (parent) {
			_x += offsets[_curFrame].x;
			_y -= offsets[_curFrame].y;
		} else {
			_x -= offsets[_curFrame].x;
			_y -= offsets[_curFrame].y;
		}
	}

	if (--_curFrame < 0)
		_curFrame = count - 1;

	updateCurrDynamicPhase();

	return true;
}

// sub_100347F0, sub_100348B0: the offsets as positions, then the offsets and centres scaled
void Movement::scaleOffsets() {
	if (_cumulative.empty()) {
		_cumulative.resize(_phases.size());
		_scaledCenters.resize(_phases.size());

		Common::Point sum;

		for (uint i = 0; i < _phases.size() && i < _framePosOffsets.size(); i++) {
			sum.x += _framePosOffsets[i].x;
			sum.y += _framePosOffsets[i].y;
			_cumulative[i] = sum;
		}
	}

	Common::Point previous;

	for (uint i = 0; i < _phases.size() && i < _framePosOffsets.size(); i++) {
		const Common::Point &position = _cumulative[i];
		const Dims size = _phases[i]->getDimensions();

		_framePosOffsets[i].x = scaled(position.x - previous.x, _scale);
		_framePosOffsets[i].y = scaled(position.y - previous.y, _scale);
		_scaledCenters[i].x = scaled(size.x / 2 + position.x, _scale);
		_scaledCenters[i].y = scaled(position.y + size.y / 2, _scale);
		previous = position;
	}
}

// CMovement::GetTexture (EED6C)
bool Movement::getTextureSize(float &width, float &height) const {
	if (_curFrame < 0 || static_cast<uint>(_curFrame) >= _phases.size())
		return false;

	const Dims size = _phases[_curFrame]->getDimensions();
	width = size.x;
	height = size.y;
	return true;
}

// CMovement::SetFrame (EF8B8)
void Movement::setFrame(float &x, float &y, int frame, bool load, bool mirror, float scaleX, float scaleY, float rotation, bool silent) {
	const bool loadTexture = !g_ngi->_preloadManager->isPreloaded(_id) && load;
	const float oldX = x;
	const float oldY = y;
	float oldWidth = 0.0f;
	float oldHeight = 0.0f;
	const bool hasTexture = getTextureSize(oldWidth, oldHeight);
	const float centerX = oldX + (oldWidth * 0.5f) * scaleX;
	const float centerY = oldY + (oldHeight * 0.5f) * scaleX;

	float stepX = 0.0f;
	float stepY = 0.0f;
	if (_phases[frame]->_flags & 1)
		stepX = _slideX;
	if (_phases[frame]->_flags & 2)
		stepY = _slideY;

	if (_curFrame >= frame) {
		if (hasTexture) {
			_phases[_curFrame]->setCurrent(_aniId, loadTexture, silent);
			stepX += _phases[_curFrame]->getX() * scaleX;
			stepY += scaleY * _phases[_curFrame]->getY();
			stepX = -stepX;
			stepY = -stepY;
		}
	} else {
		_phases[frame]->setCurrent(_aniId, loadTexture, silent);
		stepX += _phases[frame]->getX() * scaleX;
		stepY += scaleY * _phases[frame]->getY();
	}

	_curFrame = frame;
	updateCurrDynamicPhase();

	// the new size is read only when the old frame had a texture, as in the original
	float newWidth = 0.0f;
	float newHeight = 0.0f;
	if (hasTexture)
		getTextureSize(newWidth, newHeight);

	const float halfWidth = (newWidth * 0.5f) * scaleX;
	const float halfHeight = (newHeight * 0.5f) * scaleX;
	float dx = ((oldX + stepX) + halfWidth) - centerX;
	const float dy = ((oldY + stepY) + halfHeight) - centerY;
	if (mirror)
		dx = -dx;

	const float c = cosf(rotation);
	const float sn = sinf(rotation);
	x = ((centerX + (dx * c)) - (dy * sn)) - halfWidth;
	y = ((centerY + (dx * sn)) + (dy * c)) - halfHeight;

	if (!silent)
		_phases[_curFrame]->execCmd();
}

// CMovement::SetNext (EFB8E)
bool Movement::setNext(float &x, float &y, bool load, bool mirror, float scaleX, float scaleY, float rotation, bool silent) {
	int next;
	if (_reverse) {
		next = _curFrame - 1;
		if (next < _stopFrame) {
			if (!_cycled)
				return false;
			next = static_cast<int>(_phases.size()) - 1;
		}
	} else {
		next = _curFrame + 1;
		if (next > _stopFrame) {
			if (!_cycled)
				return false;
			next = 0;
		}
	}

	setFrame(x, y, next, load, mirror, scaleX, scaleY, rotation, silent);
	return true;
}

// CMovement::SetCurFrame (EFB00)
void Movement::setCurFrame(float &x, float &y, int frame, bool load, bool mirror, float scaleX, float scaleY, float rotation, bool timerRuns, bool silent) {
	_timerRuns = timerRuns;
	if (_phases.empty())
		return;

	while (_curFrame != frame)
		setFrame(x, y, _curFrame < frame ? _curFrame + 1 : _curFrame - 1, load, mirror, scaleX, scaleY, rotation, silent);
}

// CMovement::SetLast (F028E)
void Movement::setLast(float &x, float &y, bool load, bool mirror, float scaleX, float scaleY, float rotation) {
	while (_curFrame < static_cast<int>(_phases.size()) - 1 && _curFrame >= 0)
		setNext(x, y, load, mirror, scaleX, scaleY, rotation, false);
}

// CMovement::Start (EFC96)
bool Movement::start(float &x, float &y, int stopFrame, float oldWidth, float oldHeight, float scaleX, float scaleY, float rotation, bool cycled, bool mirror, bool reverse, bool silent) {
	float width = oldWidth;
	float height = oldHeight;
	float stepX = 0.0f;
	float stepY = 0.0f;

	_cycled = cycled;
	_mirror = mirror;
	_reverse = reverse;
	_slideX = 0.0f;
	_stopFrame = stopFrame;
	_slideY = 0.0f;
	_timerRuns = true;

	const float startX = x;
	const float startY = y;
	const float centerX = x + (width * 0.5f);
	const float centerY = y + (height * 0.5f);

	if (reverse) {
		_curFrame = static_cast<int>(_phases.size());
		stepY = 0.0f - (scaleY * _nextStepY);
		stepX = 0.0f - (scaleX * _nextStepX);
		if (stopFrame == -1)
			_stopFrame = 0;
	} else {
		_curFrame = -1;
		stepX += _prevStepX * scaleX;
		stepY += scaleY * _prevStepY;
		if (_stopFrame == -1)
			_stopFrame = static_cast<int>(_phases.size()) - 1;
	}

	const bool result = setNext(x, y, true, _mirror, scaleX, scaleY, rotation, silent);

	const float targetX = startX + stepX;
	const float targetY = startY + stepY;
	float textureWidth;
	float textureHeight;
	if (getTextureSize(textureWidth, textureHeight)) {
		width = textureWidth;
		height = textureHeight;
	}

	const float halfWidth = (width * 0.5f) * scaleX;
	const float halfHeight = (height * 0.5f) * scaleX;
	float dx = (targetX + halfWidth) - centerX;
	const float dy = (targetY + halfHeight) - centerY;
	if (mirror)
		dx = -dx;

	const float c = cosf(rotation);
	const float sn = sinf(rotation);
	x = ((centerX + (dx * c)) - (dy * sn)) - halfWidth;
	y = ((centerY + (dx * sn)) + (dy * c)) - halfHeight;

	return result;
}

// CMovement::Slide (F00B2)
void Movement::slide(float &x, float &y, int stopFrame, float oldWidth, float oldHeight, float scaleX, float scaleY, float rotation, bool cycled, bool mirror, float slideX, float slideY) {
	_cycled = cycled;
	_mirror = mirror;
	_reverse = false;
	_stopFrame = stopFrame;
	_slideX = slideX;
	_slideY = slideY;
	_timerRuns = true;
	if (mirror)
		_slideX = -_slideX;

	const float startX = x;
	const float startY = y;
	_curFrame = -1;
	const float stepY = scaleY * _prevStepY;
	const float stepX = _prevStepX * scaleX;
	if (_stopFrame == -1)
		_stopFrame = static_cast<int>(_phases.size()) - 1;

	setNext(x, y, true, _mirror, scaleX, scaleY, rotation, false);

	float textureWidth;
	float textureHeight;
	if (!getTextureSize(textureWidth, textureHeight))
		return;

	const float centerX = startX + (oldWidth * 0.5f);
	const float centerY = startY + (oldHeight * 0.5f);
	const float halfWidth = (textureWidth * 0.5f) * scaleX;
	const float halfHeight = (textureHeight * 0.5f) * scaleX;
	float dx = ((startX + stepX) + halfWidth) - centerX;
	const float dy = ((startY + stepY) + halfHeight) - centerY;
	if (mirror)
		dx = -dx;

	const float c = cosf(rotation);
	const float sn = sinf(rotation);
	x = ((centerX + (dx * c)) - (dy * sn)) - halfWidth;
	y = ((centerY + (dx * sn)) + (dy * c)) - halfHeight;
}

void Movement::gotoFirstFrame() {
	while (_curFrame)
			gotoPrevFrame();
}

void Movement::setLast() {
	if (_currMovement) {
		if ((uint)_curFrame != _currMovement->_phases.size() - 1) {
			do {
				setNext(nullptr, nullptr);
			} while ((uint)_curFrame != _currMovement->_phases.size() - 1);
		}
	} else {
		if ((uint)_curFrame != _phases.size() - 1) {
			do {
				setNext(nullptr, nullptr);
			} while ((uint)_curFrame != _phases.size() - 1);
		}
	}
}

// CMovement::Stop (EEE70)
void Movement::stop(float &x, float &y, float width, float height, float scaleX, float scaleY, float rotation, int frame) {
	float stepX = 0.0f;
	float stepY = 0.0f;

	if (_reverse) {
		_curFrame = frame == -1 ? 0 : frame;
		stepY = 0.0f - (scaleY * _prevStepY);
		stepX = 0.0f - (scaleX * _prevStepX);
	} else {
		_curFrame = frame == -1 ? static_cast<int>(_phases.size()) - 1 : frame;
		stepX += _nextStepX * scaleX;
		stepY += scaleY * _nextStepY;
	}

	float textureWidth;
	float textureHeight;
	if (!getTextureSize(textureWidth, textureHeight))
		return;

	const float oldX = x;
	const float oldY = y;
	const float centerX = oldX + (textureWidth * 0.5f) * scaleX;
	const float centerY = oldY + (textureHeight * 0.5f) * scaleX;
	_curFrame = -1;
	_stopFrame = static_cast<int>(_phases.size()) - 1;
	_cycled = false;
	_reverse = false;
	_timerRuns = true;
	_slideX = 0.0f;
	_slideY = 0.0f;

	const float halfWidth = width * 0.5f;
	const float halfHeight = height * 0.5f;
	float dx = ((oldX + stepX) + (halfWidth * scaleX)) - centerX;
	const float dy = ((oldY + stepY) + (halfHeight * scaleX)) - centerY;
	if (_mirror)
		dx = -dx;

	const float c = cosf(rotation);
	const float sn = sinf(rotation);
	x = ((centerX + (dx * c)) - (dy * sn)) - halfWidth;
	y = ((centerY + (dx * sn)) + (dy * c)) - halfHeight;
}

// CMovement::GetPhaseDelay: the delay and the relative delay of the phase that is shown (EFC0E)
int Movement::getPhaseDelay() const {
	int delay = _loopDelay;
	if (_curFrame >= 0 && static_cast<uint>(_curFrame) < _phases.size()) {
		const Phase *phase = _phases[_curFrame];
		delay += phase->_delayMs + _loopDelay * phase->_delayRelative;
	}
	return delay;
}

// CMovement::Update (EFC0E)
bool Movement::update(float &x, float &y, int &counter, float scaleX, float scaleY, float rotation) {
	if (!_timerRuns)
		counter = 0;

	if (static_cast<uint>(counter) > static_cast<uint>(getPhaseDelay())) {
		counter = 0;
		return setNext(x, y, true, _mirror, scaleX, scaleY, rotation, false);
	}
	return true;
}

// CMovement::IsSlidingEnd (EED8E)
bool Movement::isSlidingEnd(float x, float y, float endX, float endY) const {
	if (!_cycled)
		return false;

	const float slideX = _slideX;
	if ((slideX != 0.0f || _slideY != 0.0f) && (slideX >= 0.0f || endX <= ((x + _nextStepX) + slideX))) {
		const float slideY = _slideY;
		if ((slideY >= 0.0f || endY <= ((y + _nextStepY) + slideY))
				&& (slideX <= 0.0f || endX >= ((x + _nextStepX) + slideX))
				&& (slideY <= 0.0f || endY >= ((y + _nextStepY) + slideY)))
			return false;
	}
	return true;
}

Common::Point Movement::getCenter() const {
	if (g_ngi->usesEngine2005())
		_curPhase->getRect();

	Common::Rect rect(_curPhase->_rect);

	if (_currMovement) {
		const Dims dims = _currMovement->getPhaseSize(_curFrame);
		rect.moveTo(dims.x - _curPhase->_rect.right, _curPhase->_rect.top);
	}

	return Common::Point(rect.left + _curPhase->_rect.width() / 2,
						 rect.top + _curPhase->_rect.height() / 2);
}

Phase::Phase() {
	_someX = 0;
	_field_7C = 0;
	_field_7E = 0;
	_flags = 0;
	_someY = 0;
	_data = nullptr;
}

// Statics_getSomeXY (410F40), Movement_getCurrDynamicPhaseXY (411D80): the middle, the bottom third
Common::Point Phase::getBottomThirdXY() const {
	const Dims size = getDimensions();
	const int third = 2 * (size.y / 3);

	return Common::Point(size.x / 2, (size.y - third) / 2 + third);
}

// CPhase::CPhase (EF508)
Phase::Phase(const XmlNode &node, int sceneId, int aniId, int movementId, int index, bool dxt, bool locale) : Phase() {
	_phaseAniId = aniId;
	const Common::Path path = PathManager::makePhasePath(sceneId, aniId, movementId, index, locale);
	if (g_ngi->_gameVersion >= 201501)
		_texture = createTexture(path);
	else
		createTexture(*this, path);
	_flags = node.attrInt("flags", 0);
	if (g_ngi->_gameVersion >= 201501) {
		_offsetX = node.attrFloat("x", 0.0f);
		_offsetY = node.attrFloat("y", 0.0f);
	} else {
		_x = static_cast<int>(node.attrFloat("x", 0.0f));
		_y = static_cast<int>(node.attrFloat("y", 0.0f));
	}
	_soundId = 0;
	const Common::String sound = node.attrStr("sound", "");
	if (!sound.empty()) {
		_soundId = static_cast<uint16>(g_ngi->_gameProject->_objectIds.find(sound.c_str()));
		_loopSound = node.attrBool("cycled", false);
	}
	_delayMs = node.attrInt("delay", 0);
	_delayRelative = node.attrInt("delayRelative", 0);
	if (node.checkChild("COMMAND"))
		_command.reset(new Command(node.child("COMMAND")));
}

Phase::Phase(Phase *src, bool reverse) {
	_phaseAniId = src->_phaseAniId;
	_field_7C = src->_field_7C;
	_field_7E = 0;

	debugC(1, kDebugAnimation, "Phase::Phase(src, %d)", reverse);

	if (!reverse && g_ngi->_gameVersion >= 201501) {
		// CPhase::CPhase(CPhase *) (EF3B4): the texture of the path of the source
		_texture = createTexture(src->getTexture()->getFileName());
		_offsetX = src->_offsetX;
		_offsetY = src->_offsetY;
		_someX = src->_someX;
		_someY = src->_someY;
		_rect = src->_rect;
		if (src->getCommand())
			_command.reset(src->getCommand()->createClone());
		_delay = src->_delay;
		_delayMs = src->_delayMs;
		_delayRelative = src->_delayRelative;
		_soundId = src->_soundId;
		_loopSound = src->_loopSound;
		_field_6A = src->_field_6A;
		_flags = src->_flags;
		return;
	}

	if (reverse) {
		if (!src->_bitmap)
			src->init();

		_bitmap.reset(src->_bitmap->reverseImage());
		_dataSize = src->_dataSize;

		if (g_ngi->_currArchive) {
			_fromFile = 0;
			_libHandle = g_ngi->_currArchive;
		}

		_mflags |= 1;

		_someX = src->_someX;
		_someY = src->_someY;
	} else {
		_fromFile = src->_fromFile;
		_mfield_8 = src->_mfield_8;
		_mflags = src->_mflags;

		_memfilename = src->_memfilename;
		_dataSize = src->_dataSize;
		_mfield_10 = src->_mfield_10;
		_libHandle = src->_libHandle;

		if (src->_bitmap) {
			_hasMirroredBitmap = 1;
			_bitmap.reset(src->_bitmap->reverseImage(false));
		}

		_someX = src->_someX;
		_someY = src->_someY;
	}

	_rect = src->_rect;

	_width = src->_width;
	_height = src->_height;
	_field_7C = src->_field_7C;

	if (src->getCommand())
		_command.reset(src->getCommand()->createClone());
	else
		_command.reset();

	_delay = src->_delay;
	_delayMs = src->_delayMs;
	_delayRelative = src->_delayRelative;
	_soundId = src->_soundId;
	_loopSound = src->_loopSound;
	_field_6A = src->_field_6A;
	_flags = src->_flags;

	debug(8, "Phase::Phase(): pal: %p, pal size: %d",
		(const void *)&src->getPaletteData(), src->getPaletteData().size);
	setPaletteData(src->getPaletteData());

	copyMemoryObject2(*src);
}

Common::String Phase::toXML() {
	return Common::String::format("f7c=%d left=%d top=%d right=%d bottom=%d sX=%d sY=%d dynFlags=%d %s",
			_field_7C, _rect.left, _rect.top, _rect.right, _rect.bottom, _someX, _someY, _flags,
			StaticPhase::toXML().c_str());
}

// CPhase::SetCurrent (EF77C)
Vector2 Phase::setCurrent(int objectId, bool load, bool silent) {
	if (!silent) {
		if (load)
			g_ngi->_preloadManager->onLoadMove(loadTexture());
		if (g_ngi->_gameVersion >= 201501) {
			if (_soundId)
				g_ngi->_soundManager.play(_soundId, _loopSound, -1.0f, -1.0f, _phaseAniId);
		} else if (_soundId && g_ngi->_soundEnabled) {
			g_ngi->playSound(_soundId, _loopSound, objectId);
		}
	}
	const Vector2 offset = {getX(), getY()};
	return offset;
}

float Phase::getX() const {
	return g_ngi->_gameVersion >= 201501 ? _offsetX : static_cast<float>(_x);
}

float Phase::getY() const {
	return g_ngi->_gameVersion >= 201501 ? _offsetY : static_cast<float>(_y);
}

// CPhase::ExecCmd (EF7D0)
void Phase::execCmd() {
	Command *command = getCommand();
	if (!command)
		return;
	if (command->_cmd == kCmdMessage) {
		g_ngi->getSceneInStack(0)->message(command->getParamString("msg", ""), command->getParamString("param", ""), nullptr);
		return;
	}
	g_ngi->getSceneInStack(0)->execCmd(command, command->getParamInt("interupt", 1));
}

bool Phase::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "Phase::load()");

	StaticPhase::load(file);

	_field_7C = file.readUint16LE();
	_rect.left = file.readSint32LE();
	_rect.top = file.readSint32LE();
	_rect.right = file.readSint32LE();
	_rect.bottom = file.readSint32LE();

	if (g_ngi->_gameProjectVersion >= 1) {
		_someX = file.readSint32LE();
		_someY = file.readSint32LE();
	}

	if (g_ngi->_gameProjectVersion >= 12)
		_flags = file.readUint32LE();

	return true;
}

StaticPhase::StaticPhase() {
	_field_6A = 1;
	_delay = 0;
	_countdown = 0;
	_messageNum = 0;
}

Common::String StaticPhase::toXML() {
	return Common::String::format("countdown=%d f6a=%d", _delay, _field_6A);
}

bool StaticPhase::load(MfcArchive &file) {
	debugC(5, kDebugLoading, "StaticPhase::load()");

	Texture::load(file);

	_delay = file.readUint16LE();
	_field_6A = file.readUint16LE();

	if (g_ngi->_gameProjectVersion >= 12)
		_command.reset(file.readClass<Command>());
	else
		_messageNum = file.readUint16LE();

	return true;
}

} // End of namespace NGI
