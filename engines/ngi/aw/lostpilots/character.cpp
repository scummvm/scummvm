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
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// CCharacter_ctor (463630)
CCharacter::CCharacter() {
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
	_dialog = nullptr;
	_dialogItem = nullptr;
}

// CCharacter_dialogFlag0Clear (465880)
bool CCharacter::dialogFlag0Clear() const {
	return (*(reinterpret_cast<const int *>(static_cast<const byte *>(_dialog) + 8)) & 1) == 0;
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

	if (save)
		return 0;

	_idName = Serializable_getInt(node, "m_nIdName");
	_id = Serializable_getInt(node, "m_nId");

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

	if (!save) {
		_idSnchPathItem = Serializable_getInt(node, "m_nIdSnchPathItem");
		_delayBeforeLeave = Serializable_getInt(node, "m_nDelayBeforeLeave");
		_delay = Serializable_getInt(node, "m_nDelay");
		_pathItemFlags = Serializable_getInt(node, "m_dwPathItemFlags");
		_canLeave = Serializable_getInt(node, "m_bCanLeave");
		_justLeaved = Serializable_getInt(node, "m_bJustLeaved");
	}

	_categoryBits = 64;
	_collideBits = -1;

	return _justLeaved;
}

// CPathItem_setOccupied (469890)
int CPathItem::setOccupied(int occupied) {
	if (_occupied != occupied)
		_delay = _delayBeforeLeave;

	_occupied = occupied;

	return occupied;
}

// CPathItem_onLeave (4698C0)
int CPathItem::onLeave(int a1) {
	_justLeaved = 1;
	_occupied = 0;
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

	if (save)
		return 0;

	GameVar *ids = findSubVar(node, "IntArray", "m_aDialogPartIds");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_dialogPartIds.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CDialogSequence_reset (46DDF0)
void CDialogSequence::reset() {
	_index = 0;
	_playing = 0;
	_speaker = nullptr;
}

} // End of namespace Lostpilots

} // End of namespace NGI
