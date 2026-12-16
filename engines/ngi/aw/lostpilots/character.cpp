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
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// CCharacter_ctor (463630)
CCharacter::CCharacter() {
}

// CCharacter_copyCtor (463710): the movement ids are copied, the geoms and the dialog are not
CCharacter::CCharacter(const CCharacter &src) : CPhysicalObject(src), _curHitpoints(src._curHitpoints),
		_goForce(src._goForce), _jumpForce(src._jumpForce), _jumpVel(src._jumpVel), _ladderForce(src._ladderForce),
		_maxHitpoints(src._maxHitpoints), _attackHitpoints(src._attackHitpoints), _attackLimits(src._attackLimits),
		_checkOffsetX(src._checkOffsetX), _checkOffsetY(src._checkOffsetY), _behavior(src._behavior) {
	for (uint i = 0; i < src._moveIds.size(); i++)
		_moveIds.push_back(new CMovementId(*src._moveIds[i]));
}

// CCharacter_dtor (463970)
CCharacter::~CCharacter() {
	for (uint i = 0; i < _moveIds.size(); i++)
		delete _moveIds[i];

	for (uint i = 0; i < _geoms.size(); i++)
		delete _geoms[i];

	clearDialog();
	_behavior.clear();
}

// CCharacter_vf18 (46CD20)
int CCharacter::unload() {
	_aniCache = nullptr;

	return CAnimatedObject::unload();
}

// CCharacter_vf29 (46BEF0): the character is gone (CCharacter_postMsg116 46BF00)
int CCharacter::onRemove() {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = 116;
	cmd->_param = _id;
	cmd->_excFlags |= 2;
	cmd->postMessage();

	return 1;
}

// CCharacter_getMinBehaviorValue (4654D0)
uint32 CCharacter::getMinBehaviorValue() const {
	uint32 result = 0xFFFFFFFF;

	for (uint i = 0; i < _behavior.size(); i++) {
		for (uint j = 0; j < _behavior[i]._entries.size(); j++) {
			if (result > _behavior[i]._entries[j]._delay)
				result = _behavior[i]._entries[j]._delay;
		}
	}

	return result;
}

// CCharacter_resetBehavior (465260)
void CCharacter::resetBehavior() {
	_curGroup = 0;
	_behaviorCount = 0;
	_behaviorFlags = 0;
	_curGroupIndex = -1;
	_minTrigger = getMinBehaviorValue();
}

// CCharacter_clearDialog (465890)
void CCharacter::clearDialog() {
	DialogItem *item = _dialogItem;

	_dialog = nullptr;

	if (item) {
		delete item;
		_dialogItem = nullptr;
	}
}

// CCharacter_dialogFlag0Clear (465880)
bool CCharacter::dialogFlag0Clear() const {
	return (_dialog->_flags & 1) == 0;
}

// CCharacter_vf29 (4647A0)
int CCharacter::getMoveId(int role, int reverse) {
	if (reverse != 1) {
		for (uint i = 0; i < _moveIds.size(); i++) {
			if (_moveIds[i]->_idName == role)
				return _moveIds[i]->_id;
		}

		return 0;
	}

	for (uint i = 0; i < _moveIds.size(); i++) {
		if (_moveIds[i]->_id == role)
			return _moveIds[i]->_idName;
	}

	return 0;
}

// CCharacter_updateBehavior (4652D0)
// +12, +36, +40, +164 of the AniObject: flags, movement, statics, queue id (from the popovich code)
void CCharacter::updateBehavior(int ms) {
	AniObject *ani = _ani;

	if (!ani)
		return;

	if (ani->currMovement() || !(ani->_flags & 4) || (ani->_flags & 2)) {
		_curGroup = 0;
		return;
	}

	const int staticsId = ani->_staticsId;

	if (staticsId == _curGroup) {
		_behaviorCount++;

		if ((uint32)_behaviorCount >= _minTrigger && _curGroupIndex >= 0 && !(_behaviorFlags & 1) && ani->_messageQueueId <= 0
				&& getProject()->_lockFlag == 0)
			pickBehavior(_behavior[_curGroupIndex]);
	} else {
		_curGroup = staticsId;
		_behaviorCount = 0;
		_curGroupIndex = -1;

		for (uint i = 0; i < _behavior.size(); i++) {
			if (_behavior[i]._id == _curGroup) {
				_curGroupIndex = i;
				break;
			}
		}
	}
}

// CCharacter_pickBehavior (4653F0)
void CCharacter::pickBehavior(const BehaviorGroup &group) {
	const int roll = 1000 * g_ngi->_rnd.getRandomNumber(32767) / 0x7FFF;
	int sum = 0;

	for (uint i = 0; i < group._entries.size(); i++) {
		const BehaviorEntry &e = group._entries[i];

		if ((e._flags & 1) || (uint32)_behaviorCount < e._delay || e._percent == 0)
			continue;

		const int upper = e._percent + sum;

		if (roll >= sum && roll <= upper) {
			if (e._flags & 4)
				_ani->startMovement(e._id, 0, -1);
			else if (getCurrentScene()->anyControlledAvailable() != 1)
				setDialogById(e._id);

			return;
		}

		sum = upper;
	}
}

// CCharacter_isInActiveArea (4655F0)
bool CCharacter::isInActiveArea() {
	CScene *scene = getCurrentScene();
	int i = (int)scene->_physObjects.size() - 1;

	while (i >= 0 && !(scene->_physObjects[i]->_categoryBits & 2))
		i--;

	if (i < 0)
		return false;

	int pos[2];

	getPosition(pos);

	WinRect box;

	box.left = pos[0] - 600;
	box.right = pos[0] + 600;
	box.top = pos[1] - 300;
	box.bottom = pos[1] + 300;

	for (;;) {
		int p[2];

		scene->_physObjects[i]->getPosition(p);

		if (p[0] >= box.left && p[0] < box.right && p[1] >= box.top && p[1] < box.bottom)
			return true;

		i--;

		if (i < 0 || !(scene->_physObjects[i]->_categoryBits & 2))
			return false;
	}
}

// CCharacter_isTalking (465820)
bool CCharacter::isTalking() {
	if (!_dialog)
		return false;

	return Scene_isQueuePlaying(getCurrentScene(), _queueId);
}

// CCharacter_endDialogLine (4657D0)
void CCharacter::endDialogLine(int stopSound) {
	resetToStatics();

	if (stopSound)
		runQueue();

	clearDialog();
}

// CCharacter_stopTalking (465800)
bool CCharacter::stopTalking() {
	if (!isTalking())
		return false;

	endDialogLine(1);

	return true;
}

// CCharacter_startDialog (465780)
void CCharacter::startDialog() {
	stop();
	resetToStatics();

	const int movement = _dialog->_movementId;

	if (movement)
		playMovement(movement, 0);
	else
		startTalkMovement();

	_dialogItem = _dialog->getNextItem();

	// guard: a part without lines
	if (_dialogItem)
		startSound(_dialogItem->_soundId, 0);
}

// CCharacter_setDialog (465760)
void CCharacter::setDialog(DialogPart *dialogPart) {
	if (dialogPart) {
		_dialog = dialogPart;
		startDialog();
	}
}

// CCharacter_setDialogById (465730)
void CCharacter::setDialogById(int id) {
	_dialog = getProject()->_currentRepo->getDialogPart(id);

	if (_dialog)
		startDialog();
}

// CCharacter_vf8 (464520)
int CCharacter::update(int ms) {
	updateBehavior(ms);

	if (_dialog && !isTalking())
		endDialogLine(1);

	return CPhysicalObject::update(ms);
}

// CCharacter_vf18 (4704E0)
int CCharacter::draw(void *screen, const WinPoint *offset) {
	return CPhysicalObject::draw(screen, offset);
}

// CCharacter_vf5 (463AB0)
int CCharacter::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nGoForce", _goForce);
	Serializable_int(node, save, "m_nJumpForce", _jumpForce);
	Serializable_int(node, save, "m_nJumpVel", _jumpVel);
	Serializable_int(node, save, "m_nLadderForce", _ladderForce);
	Serializable_int(node, save, "m_nMaxHitpoints", _maxHitpoints);
	Serializable_int(node, save, "m_nAttackHitpoints", _attackHitpoints);
	Serializable_int(node, save, "m_nAttackLimits", _attackLimits);

	if (flag) {
		if (save) {
			Serializable_savePoint(node, "m_ptCheckOffset", _checkOffsetX, _checkOffsetY);
			Serializable_saveArray(node, "m_aMoveIds", _moveIds, flag);

			GameVar *list = Popovich::GameVar_createInt("BHVRARRAY", 0);

			list->setAttrAsString("sName", Serializable_memberName("m_aBehavior"));

			for (uint i = 0; i < _behavior.size(); i++) {
				GameVar *group = Popovich::GameVar_createInt("BHVR_LIST", 0);

				Popovich::GameVar_setAttrInt(group, "id", _behavior[i]._id);
				group->setAttrAsInt("nQueues", _behavior[i]._entries.size());

				for (uint j = 0; j < _behavior[i]._entries.size(); j++) {
					GameVar *entry = Popovich::GameVar_createInt("BHVR_QDESC", 0);

					Popovich::GameVar_setAttrInt(entry, "id", _behavior[i]._entries[j]._id);
					Popovich::GameVar_setAttrInt(entry, "dwDelay", _behavior[i]._entries[j]._delay);
					Popovich::GameVar_setAttrInt(entry, "dwPercent", _behavior[i]._entries[j]._percent);
					Popovich::GameVar_setAttrInt(entry, "flags", _behavior[i]._entries[j]._flags);
					group->addSubVar(entry);
				}

				Popovich::GameVar_setAttrInt(group, "flags", _behavior[i]._flags);
				list->addSubVar(group);
			}

			node->addSubVar(list);
			Serializable_saveArray(node, "m_aGeoms", _geoms, flag);
		} else {
			GameVar *point = findSubVar(node, "POINT", "m_ptCheckOffset");

			_checkOffsetX = point ? point->getAttrAsInt("x") : 0;
			_checkOffsetY = point ? point->getAttrAsInt("y") : 0;

			GameVar *ids = findSubVar(node, "ARRAY", "m_aMoveIds");

			if (ids) {
				for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj) {
					CSerializable *object = Serializable_createByName(child->_varName.c_str());

					if (!object)
						continue;

					object->serialize(child, 0, flag);
					_moveIds.push_back(static_cast<CMovementId *>(object));
				}
			}

			GameVar *behavior = findSubVar(node, "BHVRARRAY", "m_aBehavior");

			if (behavior) {
				for (GameVar *list = behavior->_subVars; list; list = list->_nextVarObj) {
					BehaviorGroup group;

					group._id = list->getAttrAsInt("id");

					for (GameVar *entry = list->_subVars; entry; entry = entry->_nextVarObj) {
						BehaviorEntry e;

						e._id = entry->getAttrAsInt("id");
						e._unused = 0;
						e._delay = entry->getAttrAsInt("dwDelay");
						e._percent = entry->getAttrAsInt("dwPercent");
						e._flags = entry->getAttrAsInt("flags");
						group._entries.push_back(e);
					}

					// the flags of the group are read from the node of the character (a2 of the exe)
					group._flags = node->getAttrAsInt("flags");
					_behavior.push_back(group);
				}
			}

			GameVar *geoms = findSubVar(node, "ARRAY", "m_aGeoms");

			if (geoms) {
				for (GameVar *child = geoms->_subVars; child; child = child->_nextVarObj) {
					CSerializable *object = Serializable_createByName(child->_varName.c_str());

					if (!object)
						continue;

					object->serialize(child, 0, flag);
					_geoms.push_back(static_cast<CRegion *>(object));
				}
			}
		}
	}

	Serializable_int(node, save, "m_nCurHitpoints", _curHitpoints);

	if (_curHitpoints == 0)
		_curHitpoints = _maxHitpoints;

	return _curHitpoints;
}

static void destroyGeomChain(PhysGeom *geom) {
	Common::Array<PhysGeom *> chain;

	for (PhysGeom *g = geom; g; g = odeGeomGetBodyNext(g))
		chain.push_back(g);

	for (int i = (int)chain.size() - 1; i >= 0; i--)
		odeGeomDestroy(chain[i]);
}

// CCharacter_vf22 (464830)
int CCharacter::attachBody(PhysWorld *world) {
	if (!CPhysicalObject::attachBody(world))
		return 0;

	PhysMass mass;

	odeMassSetZero(&mass);
	odeMassSetParameters(&mass, 1.0, 0.0, 0.0, 0.0, 1.0, 1.0, 1.0, 0.0, 0.0, 0.0);
	odeBodySetMass(_body, &mass);

	if (!_geoms.empty()) {
		destroyGeomChain(_geom);

		for (uint i = 0; i < _geoms.size(); i++) {
			const CFloatRect wr = _geoms[i]->getWorldPointRect();
			PhysGeom *box = odeCreateBox(nullptr, (wr._right - wr._left) * (1.0 / 70.0),
					(wr._bottom - wr._top) * (1.0 / 70.0), 1.0);
			PhysGeom *transform = odeCreateGeomTransform(nullptr);

			odeGeomTransformSetGeom(transform, box);
			odeGeomTransformSetCleanup(transform, 1);

			const CFloatRect &rc = _geoms[i]->_data;

			odeGeomSetPosition(box, (rc._left + rc._right) * (1.0 / 140.0), (rc._top + rc._bottom) * (1.0 / 140.0), 0.0);
			odeGeomSetBody(transform, _body);
			_geom = transform;
		}

		const CFloatRect self = _region.getWorldPointRect();

		odeGeomSetPosition(_geom, (self._left + self._right) * (1.0 / 140.0), (self._top + self._bottom) * (1.0 / 140.0), 0.0);
	}

	return 1;
}

// CCharacter_updateGeoms (464C70)
void CCharacter::updateGeoms() {
	PhysGeom *g = _geom;

	for (int i = (int)_geoms.size() - 1; i >= 0; i--) {
		const CFloatRect world = _geoms[i]->getWorldPointRect();
		const CFloatRect &rc = _geoms[i]->_data;
		PhysGeom *box = odeGeomTransformGetGeom(g);

		odeGeomBoxSetLengths(box, (world._right - world._left) * (1.0 / 70.0), (world._bottom - world._top) * (1.0 / 70.0), 1.0);
		odeGeomSetPosition(odeGeomTransformGetGeom(g), (rc._left + rc._right) * (1.0 / 140.0),
				(rc._top + rc._bottom) * (1.0 / 140.0), 0.0);
		g = odeGeomGetBodyNext(g);
	}

	const CFloatRect self = _region.getWorldPointRect();

	odeGeomSetPosition(_geom, (self._left + self._right) * (1.0 / 140.0), (self._top + self._bottom) * (1.0 / 140.0), 0.0);
}

// CCharacter_vf13 (464FD0)
int CCharacter::postLoad() {
	if (!CPhysicalObject::postLoad())
		return 0;

	if (!_geoms.empty()) {
		CFloatRect u = _region._data;

		for (uint i = 0; i < _geoms.size(); i++) {
			const CFloatRect &rc = _geoms[i]->_data;

			if (u._left > rc._left)
				u._left = rc._left;
			if (u._right < rc._right)
				u._right = rc._right;
			if (u._top > rc._top)
				u._top = rc._top;
			if (u._bottom < rc._bottom)
				u._bottom = rc._bottom;
		}

		_region._data = u;
	}

	resetBehavior();

	return 1;
}

// CCharacter_getHitpoints: m_nCurHitpoints (+472)
int CCharacter_getHitpoints(CCharacter *character) {
	return character->_curHitpoints;
}

// CMovementId_ctor (469A80)
CMovementId::CMovementId() {
}

// CMovementId_vf5 (469B00)
int CMovementId::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdName", _idName);
	Serializable_int(node, save, "m_nId", _id);

	return _id;
}

int CMovementId_getId(CMovementId *movement) {
	return movement->_id;
}

// CPathItem_ctor (469540)
CPathItem::CPathItem() {
}

// CPathItem_clone (469580)
CGameObject *CPathItem::clone() {
	return new CPathItem(*this);
}

// CPathItem_vf5 (469680)
int CPathItem::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdSnchPathItem", _idSnchPathItem);
	Serializable_int(node, save, "m_nDelayBeforeLeave", _delayBeforeLeave);
	Serializable_int(node, save, "m_nDelay", _delay);
	Serializable_int(node, save, "m_dwPathItemFlags", _pathItemFlags);
	Serializable_int(node, save, "m_bCanLeave", _canLeave);
	Serializable_int(node, save, "m_bJustLeaved", _justLeaved);

	_categoryBits = 64;
	_collideBits = -1;

	return _justLeaved;
}

// CPathItem_setOccupied (469890)
CGameObject *CPathItem::setOccupied(CGameObject *occupied) {
	if (_occupied != occupied)
		_delay = _delayBeforeLeave;

	_occupied = occupied;

	return occupied;
}

// CPathItem_onLeave (4698C0)
int CPathItem::onLeave(int a1) {
	_justLeaved = 1;
	_occupied = nullptr;
	_canLeave = 0;
	_delay = 0;

	return 0;
}

// CPathItem_isBusy (469950)
bool CPathItem::isBusy() const {
	if (_pathItemFlags & 1)
		return _occupied != 0;

	return _occupied != 0 || _justLeaved != 0;
}

// CPathItem_isReady (469990)
bool CPathItem::isReady() const {
	return isBusy() && _delay <= 0;
}

// CPathItem_isLeaveAllowed (4698F0)
int CPathItem::isLeaveAllowed(int a1) {
	if (_pathItemFlags & 1)
		return _canLeave;

	if (_idSnchPathItem == 0) {
		if (_delay <= 0)
			return 1;
	} else if (_delay <= 0) {
		CPathItem *other = dynamic_cast<CPathItem *>(Scene_getChildById(getCurrentScene(), _idSnchPathItem));

		if (other && other->isReady())
			return 1;
	}

	return 0;
}

// CPathItem_vf8 (4699B0)
int CPathItem::update(int ms) {
	CPhysicalObject::update(ms);

	_justLeaved = 0;

	if (_delay > 0)
		_delay -= ms;

	return _delay;
}

// CPathItem_setCanLeave (4699E0)
void CPathItem::setCanLeave() {
	_canLeave = 1;
}

// CLadder_ctorDefault (454B90)
CLadder::CLadder() {
}

// Ladder_clone (454BB0)
CGameObject *CLadder::clone() {
	return new CLadder(*this);
}

// Ladder_serialize (454C60): VisibleObject_serialize
int CLadder::serialize(GameVar *node, int save, int flag) {
	return CVisibleObject::serialize(node, save, flag);
}

// CDialogSequence_vf5 (46DBA0)
int CDialogSequence::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	if (save) {
		Serializable_saveIntArray(node, "m_aDialogPartIds", _dialogPartIds);

		return 0;
	}

	GameVar *ids = findSubVar(node, "IntArray", "m_aDialogPartIds");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_dialogPartIds.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CDialogSequence_playNext (46DE00)
void CDialogSequence::playNext() {
	if (_playing)
		return;

	if (_index > (int)_dialogPartIds.size() - 1) {
		_playing = 2;
		_speaker = nullptr;
		return;
	}

	_playing = 1;

	CProject *project = getProject();
	DialogPart *part = project->_currentRepo->getDialogPart(_dialogPartIds[_index]);

	if (!part)
		part = Project_getCurrentSceneRepo(project)->getDialogPart(_dialogPartIds[_index]);

	if (!part)
		return;

	CScene *scene = getCurrentScene();

	_speaker = dynamic_cast<CCharacter *>(scene->findActiveObjectById(part->_aniId));

	if (_speaker) {
		scene->setCursor(_speaker, 1);
		_speaker->setDialog(part);
	}
}

// CDialogSequence_skip (46DEB0)
void CDialogSequence::skip() {
	if (_speaker)
		_speaker->stopTalking();

	_index = _dialogPartIds.size();
}

// CDialogSequence_update (46DED0)
void CDialogSequence::update() {
	if (_index > (int)_dialogPartIds.size() - 1) {
		_playing = 2;
		_speaker = nullptr;
		return;
	}

	if (_playing != 1)
		return;

	if (_speaker) {
		if (_speaker->isTalking())
			return;

		_index++;

		if (_index < (int)_dialogPartIds.size()) {
			_playing = 0;
			playNext();
		}
	} else {
		_index++;
		_playing = 0;
		playNext();
	}
}

// CDialogSequence_reset (46DDF0)
void CDialogSequence::reset() {
	_index = 0;
	_playing = 0;
	_speaker = nullptr;
}

// CCharacter_vf9 (464560)
int CCharacter::debugDraw(void *screen, WinPoint *offset) {
	CPhysicalObject::debugDraw(screen, offset);

	if (_geoms.empty())
		return 0;

	for (PhysGeom *g = _geom; g; g = odeGeomGetBodyNext(g)) {
		PhysGeom *box = g;

		if (odeGeomGetClass(g) == 6)
			box = odeGeomTransformGetGeom(g);

		double lengths[3];

		odeGeomBoxGetLengths(box, lengths);

		const double *p = odeGeomGetPosition(box);
		const double hx = lengths[0] * 0.5;
		const CFloatRect fr((p[0] - hx) * 70.0, (p[1] - lengths[1] * 0.5) * 70.0, (hx + p[0]) * 70.0,
				(lengths[1] * 0.5 + p[1]) * 70.0);
		WinRect rc = fr.toRect();
		const WinRect me = CVisibleObject_getRect(this);

		const int dx = offset->x + (me.left + me.right) / 2;
		const int dy = offset->y + (me.top + me.bottom) / 2;

		rc.left += dx;
		rc.right += dx;
		rc.top += dy;
		rc.bottom += dy;

		vrtLine(14474240, 0xFFFFFFFF, rc.left, rc.top, rc.right, rc.top);
		vrtLine(14474240, 0xFFFFFFFF, rc.left, rc.top, rc.left, rc.bottom);
		vrtLine(14474240, 0xFFFFFFFF, rc.left, rc.bottom, rc.right, rc.bottom);
		vrtLine(14474240, 0xFFFFFFFF, rc.right, rc.bottom, rc.right, rc.top);
	}

	return 0;
}

// CPathItem_vf9 (469810)
int CPathItem::debugDraw(void *screen, WinPoint *offset) {
	const WinPoint topLeft = _region.getTopLeft();
	const int x = offset->x + topLeft.x;
	const int y = offset->y + topLeft.y;

	vrtLine(14474240, 0xFFFFFFFF, x - 5, y, x + 5, y);
	vrtLine(14474240, 0xFFFFFFFF, x, y - 5, x, y + 5);

	return CPhysicalObject::debugDraw(screen, offset);
}

// enemyNames_initStatic (4634E0), enemyNames_construct (4634F0), enemyNames_destruct (463580)
const char *const g_enemyNames[8] = {
	"ENEMY_LEFT", "ENEMY_RIGHT", "ENEMY_WALKS", "ENEMY_ATTACKS", "ENEMY_LOOSES", "ENEMY_DIES", "ENEMY_DONTBEAT", "ENEMY_CHASING"
};

} // End of namespace Lostpilots

} // End of namespace NGI
