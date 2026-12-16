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
#include "ngi/objects.h"
#include "ngi/statics.h"
#include "ngi/aw/lostpilots/framework.h"

namespace NGI {

namespace Lostpilots {

// ---- CAnimatedObject ----

// CAnimatedObject_ctor (4614B0)
CAnimatedObject::CAnimatedObject() {
}

// CAnimatedObject_copyCtor (461540): the AniObject is not copied
CAnimatedObject::CAnimatedObject(const CAnimatedObject &src) : CVisibleObject(src) {
	_ani = nullptr;
	_curFrame = src._curFrame;
	_idBaseStatics = src._idBaseStatics;
	_idCycledMove = src._idCycledMove;
	_offX = src._offX;
	_offY = src._offY;
	_cycled = src._cycled;
	_curMoveId = src._curMoveId;
	_curStaticsId = src._curStaticsId;
	_queueId = src._queueId;
	_idCycledSnd = src._idCycledSnd;
	_disableDirec = src._disableDirec;
}

// CAnimatedObject_dtor (4615E0): the queue is only looked up (44F7E0)
CAnimatedObject::~CAnimatedObject() {
	delete _ani;
	_ani = nullptr;
	_queueId = 0;
}

// CAnimatedObject_vf5 (461970)
int CAnimatedObject::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdBaseStatics", _idBaseStatics);
	Serializable_int(node, save, "m_nIdCycledMove", _idCycledMove);
	Serializable_int(node, save, "m_nCurMoveId", _curMoveId);
	Serializable_int(node, save, "m_nCurStaticsId", _curStaticsId);
	Serializable_int(node, save, "m_bCycled", _cycled);
	Serializable_int(node, save, "m_nIdCycledSnd", _idCycledSnd);

	// CAnimatedObject_vf5 (4768F0)
	if (g_ngi->_gameVersion >= 200605)
		Serializable_int(node, save, "m_bDisableDirectX", _disableDirec);

	return _idCycledSnd;
}

// Repository_createAniObject (4A1DD0), noWrap is the third argument (wraps the movements)
static AniObject *createAniObject(CRepository *repo, int id, int noWrap) {
	(void)noWrap;

	return repo ? repo->createAniObject(id) : nullptr;
}

// Repository_unloadAniObject (4A1EA0): defined with the repository wrappers
static int unloadAniObject(CRepository *repo, int id, int noWrap) {
	(void)repo;
	(void)id;
	(void)noWrap;

	warning("STUB/untested: Repository_unloadAniObject");

	return 0;
}

// CAnimatedObject_vf16 (461AF0), vladimir 476AB0: the project repository, then the scene repository
int CAnimatedObject::load() {
	if (_ani)
		return 1;

	if (g_ngi->_gameVersion >= 200605) {
		CProject *project = getProject();

		_ani = createAniObject(project->_currentRepo, _idVis, _disableDirec);

		if (!_ani)
			_ani = createAniObject(Project_getCurrentSceneRepo(project), _idVis, _disableDirec);

		return _ani != nullptr;
	}

	_ani = lrCreateAniObject(_idVis);

	return _ani != nullptr;
}

// CAnimatedObject_vf18 (476B80)
int CAnimatedObject::unload() {
	if (g_ngi->_gameVersion < 200605)
		return CVisibleObject::unload();

	delete _ani;
	_ani = nullptr;

	return 0;
}

// CAnimatedObject_releaseFromRepo (476BB0)
void CAnimatedObject::releaseFromRepo() {
	unload();

	CProject *project = getProject();

	if (project->_currentRepo && unloadAniObject(project->_currentRepo, _id, _disableDirec))
		return;

	CRepository *repo = Project_getCurrentSceneRepo(project);

	if (repo)
		unloadAniObject(repo, _idVis, _disableDirec);
}

// CAnimatedObject_vf20 (461B60), vladimir 476B30: repo is the argument of 476B30
int CAnimatedObject::createAni(CRepository *repo) {
	if (g_ngi->_gameVersion >= 200605) {
		if (_idVis) {
			if (_ani)
				return 1;

			_ani = createAniObject(repo, _idVis, 0);
		}

		return _ani != nullptr;
	}

	if (_idVis) {
		if (_ani)
			return 1;

		_ani = lrCreateAniObject(_idVis);
	}

	return _ani != nullptr;
}

// CAnimatedObject_vf13 (461BB0)
int CAnimatedObject::postLoad() {
	if (_idCycledMove) {
		startMovement(_idCycledMove);
	} else if (_curMoveId) {
		playMovement(_curMoveId, _cycled);
	} else if (_curStaticsId) {
		setStatics(_curStaticsId);
	}

	_queueId = Scene_createQueue(getCurrentScene());

	if (_idCycledSnd)
		startSound(_idCycledSnd, 1);

	return 1;
}

// CAnimatedObject_vf18 (461670)
int CAnimatedObject::draw(void *screen, const WinPoint *offset) {
	if (_idVis) {
		if (_ani || (load(), _ani)) {
			const WinPoint topLeft = _region.getTopLeft();

			// CAnimatedObject_vf16 (4765A0): update follows the offsets
			if (g_ngi->_gameVersion >= 200605)
				setAniPos(offset->x + topLeft.x, offset->y + topLeft.y);
			else
				syncOffset(offset->x + topLeft.x, offset->y + topLeft.y);

			_ani->render();
		}
	}

	return CVisibleObject::draw(screen, offset);
}

// CAnimatedObject_hasMovement (461C20)
bool CAnimatedObject::hasMovement() const {
	return _ani && _ani->currMovement();
}

// CAnimatedObject_syncOffset (4616F0): follows the offsets of the phases of the movement
void CAnimatedObject::syncOffset(int x, int y) {
	if (_idBaseStatics) {
		Movement *movement = _ani->currMovement();

		if (movement) {
			if (_curFrame != movement->_curFrame) {
				_curFrame = movement->_curFrame;

				const Common::Point phaseXY = movement->getCurrDynamicPhaseXY();

				_offX += phaseXY.x;
				_offY += phaseXY.y;

				if (_curFrame - 1 < 0) {
					const Common::Point defXY = movement->_prevStatic->getDefXY();

					_offX -= defXY.x;
					_offY -= defXY.y;
					_offX += movement->_prevStepX;
					_offY += movement->_prevStepY;
				} else {
					if (movement->_framePosOffsets.size() > (uint)movement->_curFrame) {
						_offX += movement->_framePosOffsets[movement->_curFrame].x;
						_offY += movement->_framePosOffsets[movement->_curFrame].y;
					}

					const Common::Point defXY = movement->getPhase(_curFrame - 1)->getDefXY();

					_offX -= defXY.x;
					_offY -= defXY.y;
				}
			}
		} else {
			_curFrame = -1;
		}
	}

	_ani->setPos(_offX + x, _offY + y);
}

// CAnimatedObject_syncOffset (476650): the part of 4616F0 for a running movement
void CAnimatedObject::syncPhaseOffset() {
	Movement *movement = _ani->currMovement();

	if (_curFrame == movement->_curFrame)
		return;

	_curFrame = movement->_curFrame;

	const Common::Point phaseXY = movement->getCurrDynamicPhaseXY();

	_offX += phaseXY.x;
	_offY += phaseXY.y;

	if (_curFrame - 1 < 0) {
		const Common::Point defXY = movement->_prevStatic->getDefXY();

		_offX -= defXY.x;
		_offY -= defXY.y;
		_offX += movement->_prevStepX;
		_offY += movement->_prevStepY;
	} else {
		// guard: the original reads the offset array without a test
		if (movement->_framePosOffsets.size() > (uint)movement->_curFrame) {
			_offX += movement->_framePosOffsets[movement->_curFrame].x;
			_offY += movement->_framePosOffsets[movement->_curFrame].y;
		}

		const Common::Point defXY = movement->getPhase(_curFrame - 1)->getDefXY();

		_offX -= defXY.x;
		_offY -= defXY.y;
	}
}

// CAnimatedObject_getCurPhaseIndex (476620)
int CAnimatedObject::getCurPhaseIndex() const {
	if (!_ani || !_ani->currMovement())
		return -2;

	return _ani->currMovement()->_curFrame;
}

// CAnimatedObject_setAniPos (4767A0)
void CAnimatedObject::setAniPos(int x, int y) {
	_ani->setPos(_offX + x, _offY + y);
}

// CAnimatedObject_vf8 (461880), vladimir 4767D0
int CAnimatedObject::update(int ms) {
	if (_ani) {
		Movement *movement = _ani->currMovement();
		const int before = movement ? movement->_curFrame : -1;

		_ani->update(ms);

		movement = _ani->currMovement();

		const int after = movement ? movement->_curFrame : -1;

		if (!hasMovement()) {
			_curMoveId = 0;
			_curStaticsId = _ani->currStatics()->_id;
			_cycled = 0;
		}

		if (after != before && after >= 0 && movement->_curPhase->getCommand())
			playMovementSound();
	}

	if (_queueId)
		Scene_setQueueParams(getCurrentScene(), _queueId, (int)_region._pos._x, (int)_region._pos._y);

	if (g_ngi->_gameVersion >= 200605 && _idBaseStatics && _ani) {
		if (_ani->currMovement())
			syncPhaseOffset();
		else
			_curFrame = -1;
	}

	return 0;
}

// CAnimatedObject_setFrame (461C40)
bool CAnimatedObject::setFrame(int frame) {
	if (!_ani)
		return false;

	Movement *movement = _ani->currMovement();

	if (!movement)
		return false;

	Movement *group = movement->_currMovement;

	if (frame >= (int)(group ? group->_phases.size() : movement->_phases.size()))
		return false;

	movement->setCurFrame(frame);

	const Common::Point size = movement->getMovementSize(0, frame);

	_offX = size.x;
	_curFrame = frame;
	_offY = size.y;

	return true;
}

// CAnimatedObject_vf19 (461CC0): starts a movement, cycled or not
int CAnimatedObject::playMovement(int movementId, int cycled) {
	if (!_ani)
		load();

	if (g_ngi->_gameVersion >= 200605) {
		// CAnimatedObject_vf19 (476D30)
		if (!_ani)
			return 0;

		setStaticsOfMovement(movementId);

		if (cycled)
			_ani->startAnimEx(movementId, 0, -1, -1);
		else
			_ani->startMovement(movementId, 0, -1);

		Movement *movement = _ani->currMovement();

		if (movement) {
			_cycled = cycled;
			_curMoveId = movementId;

			if (_idBaseStatics)
				syncPhaseOffset();

			if (_ani->currMovement()->_curPhase->getCommand())
				playMovementSound();
		}

		return 0;
	}

	if (_ani) {
		if (cycled)
			_ani->startAnimEx(movementId, 0, -1, -1);
		else
			_ani->startMovement(movementId, 0, -1);

		Movement *movement = _ani->currMovement();

		if (movement) {
			if (_idBaseStatics) {
				const Common::Point movementDef = movement->_prevStatic->getDefXY();
				const Common::Point staticsDef = _ani->getStatic((int16)_idBaseStatics)->getDefXY();

				_offX = staticsDef.x - movementDef.x;
				_offY = staticsDef.y - movementDef.y;

				if (!movement->_framePosOffsets.empty()) {
					const Common::Point frameOffset = movement->_framePosOffsets[0];

					if (frameOffset.x != movement->_prevStepX || frameOffset.y != movement->_prevStepY) {
						_offX += frameOffset.x;
						_offY += frameOffset.y;
					}
				}
			}

			_cycled = cycled;
			_curMoveId = movementId;

			if (movement->_curPhase->getCommand())
				playMovementSound();
		}
	}

	return 0;
}

// CAnimatedObject_startMovement (461DF0)
int CAnimatedObject::startMovement(int movementId) {
	return playMovement(movementId, 1);
}

// CAnimatedObject_getMovementFrameCount (461E00)
int CAnimatedObject::getMovementFrameCount(int movementId) {
	if (!_ani)
		return 0;

	Movement *movement = _ani->getMovement((int16)movementId);

	if (!movement)
		return 0;

	Movement *group = movement->_currMovement;

	return group ? group->_phases.size() : movement->_phases.size();
}

// CAnimatedObject_resetToStatics (461E40)
void CAnimatedObject::resetToStatics() {
	if (_ani && _ani->currMovement()) {
		_curFrame = -1;
		setStatics(_ani->currMovement()->_nextStatic->_id);
	}
}

// AniObject_getPos (41DC90): the position of the current movement, else of the object
static Common::Point aniPos(const AniObject *ani) {
	const Movement *movement = ani->currMovement();

	if (movement)
		return Common::Point((int)movement->_x, (int)movement->_y);

	return Common::Point((int)ani->topLeftXF(), (int)ani->topLeftYF());
}

// CAnimatedObject_setStatics (461E80)
void CAnimatedObject::setStatics(int staticsId) {
	if (!_ani)
		load();

	if (g_ngi->_gameVersion >= 200605) {
		// CAnimatedObject_setStatics (476E70)
		if (!_ani || !_ani->getStatic(staticsId))
			return;

		// sub_42F290
		_ani->_animExFlag = 0;
		_ani->stopMovement();

		int pos[2];

		if (_idBaseStatics) {
			_offX = 0;
			_offY = 0;
			_ani->setCurStatics(_ani->getStatic((int16)_idBaseStatics));
			getPosition(pos);
			_ani->setPos(pos[0], pos[1]);

			if (_idBaseStatics != staticsId) {
				_ani->setStatic(staticsId);
				getPosition(pos);

				const Common::Point after = aniPos(_ani);

				_offX = after.x - pos[0];
				_offY = after.y - pos[1];
			}
		} else {
			_offX = 0;
			_offY = 0;
			_ani->setCurStatics(_ani->getStatic(staticsId));
			getPosition(pos);
			_ani->setPos(pos[0], pos[1]);
		}

		return;
	}

	if (_ani && _ani->getStatic(staticsId)) {
		const Common::Point before = aniPos(_ani);

		_ani->setStatic(staticsId);

		if (_idBaseStatics) {
			const Common::Point after = aniPos(_ani);

			_offX += after.x - before.x;
			_offY += after.y - before.y;
		}
	}
}

// CAnimatedObject_setStaticsOfMovement (461F10)
void CAnimatedObject::setStaticsOfMovement(int movementId) {
	if (!_ani)
		load();

	Movement *movement = _ani ? _ani->getMovement((int16)movementId) : nullptr;

	if (movement && movement->_prevStatic)
		setStatics(movement->_prevStatic->_id);
}

// CAnimatedObject_playMovementSound (461F60)
void CAnimatedObject::playMovementSound() {
	// guard: the original reads the ani, the movement and the phase command without a test
	if (!_ani || !_ani->currMovement() || !_ani->currMovement()->_curPhase)
		return;

	Command *cmd = _ani->currMovement()->_curPhase->getCommand();

	if (!cmd || cmd->_cmd != 35)
		return;

	CScene *scene = getCurrentScene();
	int volume = 0;
	int pan = 0;

	Scene_clampToViewport(scene, (int)_region._pos._x, (int)_region._pos._y, &volume, &pan);

	if (g_ngi->_gameVersion >= 200605) {
		// CAnimatedObject_playMovementSound (477010): the first of three sounds is picked at random
		if (cmd->_auxParam) {
			const int aux = cmd->_auxParam;
			bool swap = true;

			if (cmd->_invId) {
				if (!(g_ngi->_rnd.getRandomNumber(32767) % 3))
					cmd->_messageNum = cmd->_invId;

				swap = !(g_ngi->_rnd.getRandomNumber(32767) & 1);
			} else {
				cmd->_auxParam = cmd->_messageNum;
			}

			if (swap)
				cmd->_messageNum = aux;
		}
	} else if (cmd->_auxParam) {
		const int id = cmd->_messageNum;

		cmd->_messageNum = cmd->_auxParam;
		cmd->_auxParam = id;
	}

	Popovich::SoundSlot *slot = soundCmd_execute(cmd, _queueId, volume, pan);

	if (slot && _queueId)
		scene->queueAddCommand(_queueId, slot);
}

// CAnimatedObject_startSound (462010)
bool CAnimatedObject::startSound(int soundId, int flag) {
	CScene *scene = getCurrentScene();
	int volume = 0;
	int pan = 0;

	Scene_clampToViewport(scene, (int)_region._pos._x, (int)_region._pos._y, &volume, &pan);

	return Scene_playSoundInQueue(scene, soundId, flag, _queueId, volume, pan);
}

// CAnimatedObject_runQueue (4620C0)
bool CAnimatedObject::runQueue() {
	Scene_runQueueCommands(getCurrentScene(), _queueId);

	return true;
}

// ---- CDxAnimatedObject ----

// CDxAnimatedObject_ctor (462170)
CDxAnimatedObject::CDxAnimatedObject() {
}

CDxAnimatedObject::~CDxAnimatedObject() {
}

// CDxAnimatedObject_vf5 (462250)
int CDxAnimatedObject::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwDxAniFlags", _dxAniFlags);

	return _dxAniFlags;
}

// CDxAnimatedObject_assign (477330)
void CDxAnimatedObject::assign(const CDxAnimatedObject &src) {
	_id = src._id;
	_name = src._name;
	_flags = src._flags;
	_field264 = src._field264;
	_region.setOrigin(src._region.getOrigin());
	_region._data = src._region._data;
	_region.updateBounds();
	_idVis = src._idVis;
	_shown = src._shown;
	_dxAniFlags = src._dxAniFlags;
}

// CDxAnimatedObject_vf16 (4622C0)
int CDxAnimatedObject::load() {
	_movement.clearPhases();

	return lrCopyMovement(_idVis, &_movement);
}

// CDxAnimatedObject_vf17 (462350)
int CDxAnimatedObject::unload() {
	_movement.clearPhases();

	return 0;
}

// CDxAnimatedObject_vf8 (462360)
int CDxAnimatedObject::update(int ms) {
	CVisibleObject::update(ms);

	if (g_ngi->_gameVersion >= 200605) {
		// CDxAnimatedObject_vf9 (477460): stops on the last phase of a movement that does not loop
		const int phases = _movement._phases.size();

		if (phases > 0 && !(_dxAniFlags & 2)) {
			if ((_dxAniFlags & 4) || _movement._curPhase != phases - 1) {
				_movement.advance(ms);
			} else {
				_dxAniFlags |= 2;
				_movement._curPhase = 0;
			}
		}

		return 0;
	}

	if (!(_dxAniFlags & 2)) {
		const bool phases = !_movement._phases.empty();

		if (!(_dxAniFlags & 4) && _movement._curPhase < (int)_movement._phases.size()) {
			_movement.advance(ms);
		} else if ((_dxAniFlags & 4) && phases) {
			_movement.advance(ms);
		}
	}

	return 0;
}

// CDxAnimatedObject_vf18 (4623B0)
int CDxAnimatedObject::draw(void *screen, const WinPoint *offset) {
	// CDxAnimatedObject_vf16 (4774D0): only with phases
	if ((_dxAniFlags & 1) && (g_ngi->_gameVersion < 200605 || !_movement._phases.empty())) {
		WinRect rect;

		getRect(&rect);

		rect.left += offset->x;
		rect.right += offset->x;
		rect.top += offset->y;
		rect.bottom += offset->y;
		_movement.drawStretched(rect, (_dxAniFlags >> 5) & 1, (_dxAniFlags >> 6) & 1);
	}

	return _dxAniFlags & 1;
}

// CDxAnimatedObject_start (477560)
int CDxAnimatedObject::start(int loop) {
	if (_movement._phases.empty())
		return 0;

	_dxAniFlags &= ~2;

	if (loop)
		_dxAniFlags |= 4;
	else
		_dxAniFlags &= ~4;

	_movement._curPhase = 0;

	return 1;
}

// CDxAnimatedObject_stop (4775B0)
void CDxAnimatedObject::stop() {
	_movement._curPhase = 0;
	_dxAniFlags = (_dxAniFlags & ~6) | 2;
}

// CDxAnimatedObject_setAlpha (4775D0)
int CDxAnimatedObject::setAlpha(float alpha) {
	return _movement.setAlpha(alpha);
}

// ---- CMovingAni ----

// CMovingAni_ctor (4625E0)
CMovingAni::CMovingAni() {
}

// CMovingAni_copyCtor (462650)
CMovingAni::CMovingAni(const CMovingAni &src) : CAnimatedObject(src) {
	_speed = src._speed;
}

CMovingAni::~CMovingAni() {
}

// CMovingAni_vf5 (462730)
int CMovingAni::serialize(GameVar *node, int save, int flag) {
	int result = CAnimatedObject::serialize(node, save, flag);

	if (flag && save) {
		Serializable_saveMember(node, "m_ptfSpeed", &_speed, flag);
	} else if (flag) {
		GameVar *speed = findSubVar(node, "FloatPoint", "m_ptfSpeed");

		if (speed)
			result = _speed.serialize(speed, 0, flag);
	}

	return result;
}

// CMovingAni_vf8 (462800): the position moves by the speed of the elapsed time, the z is cut
int CMovingAni::update(int ms) {
	const double z = (double)(int64)_region._pos._z;
	const double elapsed = (double)(uint)ms;
	const double y = elapsed * _speed._y + _region._pos._y;
	const double x = elapsed * _speed._x + _region._pos._x;

	_region._pos._y = y;
	_region._pos._z = z;
	_region._pos._x = x;

	return CAnimatedObject::update(ms);
}

// ---- CFish ----

// CFish_ctor (462A00)
CFish::CFish() {
}

// CFish_copyCtor (462A70)
CFish::CFish(const CFish &src) : CMovingAni(src) {
	_movementIds = src._movementIds;
	_fishFlags = src._fishFlags;
	_currentDelay = src._currentDelay;
	_targetX = src._targetX;
	_targetY = src._targetY;
}

// CFish_vf5 (462D10)
int CFish::serialize(GameVar *node, int save, int flag) {
	CMovingAni::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwFishFlags", _fishFlags);
	Serializable_int(node, save, "m_nCurrentDelay", _currentDelay);

	if (save) {
		Serializable_saveIntArray(node, "m_aMovementIds", _movementIds);

		return 0;
	}

	GameVar *ids = findSubVar(node, "IntArray", "m_aMovementIds");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_movementIds.push_back(child->getAttrAsInt("nId"));
	}

	return 0;
}

// CFish_vf13 (463010)
int CFish::postLoad() {
	if (!CAnimatedObject::postLoad())
		return 0;

	resetDelay();

	return 1;
}

// CFish_resetDelay (463030)
void CFish::resetDelay() {
	if (_fishFlags & 1)
		_currentDelay = randomRange(5000, 500);
	else
		_currentDelay = 0;
}

// CFish_vf8 (463070)
int CFish::update(int ms) {
	CMovingAni::update(ms);

	if (_fishFlags & 1) {
		if (_fishFlags & 0x10) {
			if (!hasMovement()) {
				_fishFlags &= ~0x10;

				if (_fishFlags & 2)
					startMovement(_movementIds[0]);
				else
					startMovement(_movementIds[1]);
			}
		} else if (_currentDelay <= 0) {
			resetToStatics();
			resetDelay();
			playMovement(_movementIds[(_fishFlags & 2) ? 2 : 3], 0);
			_fishFlags |= 0x10;
		} else {
			_currentDelay -= ms;
		}
	}

	const WinRect bounds = _region.getBoundsRect();

	if (_targetX >= bounds.left && _targetX < bounds.right && _targetY >= bounds.top && _targetY < bounds.bottom) {
		_fishFlags |= 8;

		if (!(_fishFlags & 0x10))
			resetToStatics();
	}

	return 0;
}

// CFish_setTarget (4632B0)
void CFish::setTarget(const Common::Point &target, int divisor) {
	_targetX = target.x;
	_targetY = target.y;

	const double speedY = ((double)target.y - _region._pos._y) / (double)divisor;
	const double speedX = ((double)target.x - _region._pos._x) / (double)divisor;

	_speed._x = speedX;
	_speed._y = speedY;
	_speed._z = 0.0;
	_fishFlags &= ~8;

	if (speedX < 0.0) {
		if (!(_fishFlags & 0x10)) {
			resetToStatics();
			startMovement(_movementIds[0]);
		}

		_fishFlags = (_fishFlags & ~6) | 2;
	} else {
		if (!(_fishFlags & 0x10)) {
			resetToStatics();
			startMovement(_movementIds[1]);
		}

		_fishFlags = (_fishFlags & ~6) | 4;
	}
}

// CFish_isActive (463440)
bool CFish::isActive() const {
	return (_fishFlags >> 3) & 1;
}

// ---- CDoorLamp ----

// DoorLamp_serialize (483F40)
int CDoorLamp::serialize(GameVar *node, int save, int flag) {
	CAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nCurPhaseNum", _curPhaseNum);
	Serializable_int(node, save, "m_nOpenedPhaseNum", _openedPhaseNum);
	Serializable_int(node, save, "m_nClosedPhaseNum", _closedPhaseNum);
	Serializable_int(node, save, "m_bAuto", _auto);
	Serializable_int(node, save, "m_bOpen", _open);
	Serializable_int(node, save, "m_nDelay", _delay);
	Serializable_int(node, save, "m_nMaxDelay", _maxDelay);

	return _maxDelay;
}

// DoorLamp_postLoad (484100)
int CDoorLamp::postLoad() {
	CAnimatedObject::postLoad();

	if (_open)
		setOpened();
	else
		setClosed();

	return 1;
}

// DoorLamp_update (484130): the lamp flips between the phases when the delay is over
int CDoorLamp::update(int ms) {
	if (_auto) {
		_delay -= ms;

		if (_delay < 0) {
			if (_open) {
				setFrame(_closedPhaseNum);
				_open = 0;
			} else {
				setFrame(_openedPhaseNum);
				_open = 1;
			}

			_delay = _maxDelay;
		}
	}

	return _auto;
}

// DoorLamp_setOpened (4841B0)
void CDoorLamp::setOpened() {
	if (!_auto) {
		setFrame(_openedPhaseNum);
		_open = 1;
	}
}

// DoorLamp_setClosed (4841E0)
void CDoorLamp::setClosed() {
	if (!_auto) {
		setFrame(_closedPhaseNum);
		_open = 0;
	}
}

// DoorLamp_startAuto (484210)
void CDoorLamp::startAuto() {
	_auto = 1;
	_delay = _maxDelay;
}

// ---- CSignalLamp ----

// SignalLamp_serialize (485930)
int CSignalLamp::serialize(GameVar *node, int save, int flag) {
	CAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_bActive", _active);

	return _active;
}

// SignalLamp_onMessage (4859A0)
int CSignalLamp::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17 || msg->_messageNum != 100)
		return 0;

	toggle(0);

	return 1;
}

// SignalLamp_toggle (4859D0)
int CSignalLamp::toggle(int flag) {
	if (_active) {
		_active = 0;
		resetToStatics();
	} else {
		_active = 1;
		startMovement(_idCycledMove);
	}

	return 1;
}

// SignalLamp_postLoad (485A10)
int CSignalLamp::postLoad() {
	if (_active)
		startMovement(_idCycledMove);
	else
		resetToStatics();

	return 1;
}

// SignalLampEx_onMessage (485B00)
int CSignalLampEx::handleMessage(Command *msg, int flag) {
	if (msg->_cmd == 17) {
		if (msg->_messageNum == 100) {
			_active = 1;
			startMovement(_idCycledMove);

			return 1;
		}

		if (msg->_messageNum == 113) {
			_active = 0;
			resetToStatics();

			return 1;
		}
	}

	return 0;
}

// ---- CSaveIndicator ----

// SaveIndicator_serialize (487850)
int CSaveIndicator::serialize(GameVar *node, int save, int flag) {
	CAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMoveSave", _idMoveSave);
	Serializable_int(node, save, "m_nIdSndSave", _idSndSave);

	return _idSndSave;
}

// SaveIndicator_onMessage (4877D0)
int CSaveIndicator::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17 || msg->_messageNum != 111)
		return 0;

	WinPoint position;

	getPosition(&position);

	CGameObject *trigger = Scene_findObjectAtPoint2(getCurrentScene(), position.x, position.y, "CHeroTrigger", this);

	if (trigger && !CHeroTrigger_getFlag284(trigger)) {
		resetToStatics();
		startSound(_idSndSave, 0);
	}

	return 1;
}

// SaveIndicator_postLoad (4878F0)
int CSaveIndicator::postLoad() {
	if (!CAnimatedObject::postLoad())
		return 0;

	_region._pos._z = -195.0;

	WinPoint position;

	getPosition(&position);

	CGameObject *trigger = Scene_findObjectAtPoint2(getCurrentScene(), position.x, position.y, "CHeroTrigger", this);

	if (!trigger || CHeroTrigger_getFlag284(trigger))
		startMovement(_idMoveSave);
	else
		resetToStatics();

	return 1;
}

// ---- CLoc2Water ----

// CLoc2Water_vf5 (408BF0)
int CLoc2Water::serialize(GameVar *node, int save, int flag) {
	CAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_bAnimating", _animating);
	Serializable_int(node, save, "m_dwDelay", _delay);

	return _delay;
}

// CLoc2Water_vf13 (408C90)
int CLoc2Water::postLoad() {
	if (_idCycledMove && _animating && !_delay)
		playMovement(_idCycledMove, 0);

	return 1;
}

// CLoc2Water_vf6 (408CC0)
int CLoc2Water::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17 || msg->_messageNum != 107)
		return 0;

	setActive(msg->_param);

	return 1;
}

// CLoc2Water_setActive (408CF0)
void CLoc2Water::setActive(int flags) {
	if (flags & 0xC) {
		_animating = 1;
		playMovement(_idCycledMove, 0);
	} else {
		_animating = 0;
	}
}

// CLoc2Water_vf18 (408D30)
int CLoc2Water::draw(void *screen, const WinPoint *offset) {
	if (_animating && !_delay)
		return CAnimatedObject::draw(screen, offset);

	if (hasMovement())
		return CAnimatedObject::draw(screen, offset);

	return 0;
}

// CLoc2Water_vf8 (408D70)
int CLoc2Water::update(int ms) {
	if (!hasMovement() && _animating) {
		_delay += ms;

		if ((uint)_delay > 1000) {
			_delay = 0;
			playMovement(_idCycledMove, 0);
		}
	}

	return CAnimatedObject::update(ms);
}

// ---- CLoc3SignalLamp ----

// CLoc3SignalLamp_vf5 (40CFC0)
int CLoc3SignalLamp::serialize(GameVar *node, int save, int flag) {
	CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdMoveOn", _idMoveOn);
	Serializable_int(node, save, "m_nIdMoveOff", _idMoveOff);

	return _idMoveOff;
}

// CLoc3SignalLamp_vf6 (40D060): starts the movement, then the two ids swap
int CLoc3SignalLamp::handleMessage(Command *msg, int flag) {
	if (msg->_cmd != 17 || msg->_messageNum != 100)
		return 0;

	playMovement(_idMoveOn, 0);

	const int id = _idMoveOn;

	_idMoveOn = _idMoveOff;
	_idMoveOff = id;

	return 1;
}

// ---- CParticle ----

// CParticle_ctor (47CAE0)
CParticle::CParticle() {
}

// CParticle_copyCtor (47CBE0)
CParticle::CParticle(const CParticle &src) : CVisibleObject(src) {
	_lifeMin = src._lifeMin;
	_lifeMax = src._lifeMax;
	_life = src._life;
	_lifeLeft = src._lifeLeft;
	_speed = src._speed;
	_movement.copyFrom(src._movement);
}

CParticle::~CParticle() {
}

// CParticle_vf5 (47CCB0)
int CParticle::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwParticleFlags", _particleFlags);

	if (flag && save) {
		Serializable_saveMember(node, "m_ptSpeed", &_speed, flag);
	} else if (flag) {
		GameVar *speed = findSubVar(node, "FloatPoint", "m_ptSpeed");

		if (speed)
			_speed.serialize(speed, 0, flag);
	}

	Serializable_int(node, save, "m_nLifeMin", _lifeMin);
	Serializable_int(node, save, "m_nLifeMax", _lifeMax);

	return _lifeMax;
}

// CParticle_vf18 (47CE30)
int CParticle::draw(void *screen, const WinPoint *offset) {
	const WinPoint topLeft = _region.getTopLeft();
	WinPoint position;

	position.x = offset->x + topLeft.x;
	position.y = offset->y + topLeft.y;

	_movement.draw(&position);

	return 0;
}

// CParticle_vf8 (47CF50): the position moves by the speed per second
int CParticle::update(int ms) {
	const double elapsed = (double)(uint)ms;

	_movement.advance(ms);
	_lifeLeft -= ms;

	const double z = elapsed * _speed._z * 0.001 + _region._pos._z;
	const double y = elapsed * _speed._y * 0.001 + _region._pos._y;
	const double x = elapsed * _speed._x * 0.001 + _region._pos._x;

	_region._pos._z = z;
	_region._pos._y = y;
	_region._pos._x = x;

	return 0;
}

// CParticle_vf16 (47D080)
int CParticle::load() {
	return lrCopyMovement(_idVis, &_movement);
}

// CParticle_vf17 (47D0D0)
int CParticle::unload() {
	_movement.clearPhases();

	return 0;
}

// CParticle_vf19 (47D0E0): a new life between the minimum and the maximum
int CParticle::restartLife() {
	const int life = (_lifeMax - _lifeMin) * (int)g_ngi->_rnd.getRandomNumber(32767) / 0x7FFF + _lifeMin;

	_movement._curPhase = 0;
	_life = life;
	_lifeLeft = life;

	if (_particleFlags & 1)
		_movement._loopDelay = life * _movement._loopDelay / _lifeMax;

	return 1;
}

// CParticle_copyMovement (47D0B0)
void CParticle::copyMovement(const CParticle &src) {
	_movement.copyFrom(src._movement);
}

// CParticle_getLife (47D160)
int CParticle::getLife() const {
	return _lifeLeft;
}

// ---- CParticleSystem ----

// CParticleSystem_ctor (47D200)
CParticleSystem::CParticleSystem() {
}

// CParticleSystem_dtor (47D2B0)
CParticleSystem::~CParticleSystem() {
	clear();
}

// CParticleSystem_vf5 (47D340)
int CParticleSystem::serialize(GameVar *node, int save, int flag) {
	int result = CPhysicalObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_dwPsysFlags", _psysFlags);
	Serializable_float(node, save, "m_fGenerationFreq", _generationFreq);

	if (flag && save) {
		Serializable_saveMember(node, "m_ParticleRef", &_particleRef, flag);
	} else if (flag) {
		GameVar *particle = findSubVar(node, "Particle", "m_ParticleRef");

		if (particle)
			result = _particleRef.serialize(particle, 0, flag);
	}

	return result;
}

// CParticleSystem_vf18 (47D480)
int CParticleSystem::draw(void *screen, const WinPoint *offset) {
	for (uint i = 0; i < _particles.size(); i++) {
		const WinPoint topLeft = _region.getTopLeft();
		WinPoint position;

		position.x = offset->x + topLeft.x;
		position.y = offset->y + topLeft.y;

		_particles[i]->draw(screen, &position);
	}

	return _particles.size();
}

// CParticleSystem_vf8 (47D690): new particles at random points of the rectangle
int CParticleSystem::update(int ms) {
	if (_psysFlags & 1)
		return _psysFlags & 1;

	const int elapsed = _timer;

	_timer = ms + elapsed;

	int count = (int)((double)(ms + elapsed) * _generationFreq * 0.001);

	if (count > 0) {
		_timer = 0;

		for (; count > 0; count--) {
			CParticle *particle = new CParticle(_particleRef);
			const CFloatRect rect = _region.getWorldPointRect();
			const double scale = 0.00003051850947599719;
			const int x = (int)((double)(int)((double)(int)g_ngi->_rnd.getRandomNumber(32767) * (rect._right - rect._left) * scale) + rect._left);
			const int y = (int)((double)(int)((double)(int)g_ngi->_rnd.getRandomNumber(32767) * (rect._bottom - rect._top) * scale) + rect._top);
			const int z = (int)_region._pos._z;

			particle->_region._pos._x = (double)x;
			particle->_region._pos._y = (double)y;
			particle->_region._pos._z = (double)z;
			particle->restartLife();
			_particles.push_back(particle);
		}
	}

	return count;
}

// CParticleSystem_vf23 (47D960): the particles move, the dead ones go
int CParticleSystem::afterMove(int ms) {
	for (uint i = 0; i < _particles.size(); i++) {
		_particles[i]->update(ms);

		if (_particles[i]->getLife() <= 0) {
			_particles[i]->unload();
			delete _particles[i];
			_particles.remove_at(i);
			i--;
		}
	}

	return _particles.size();
}

// CParticleSystem_clear (47DA10)
void CParticleSystem::clear() {
	for (uint i = 0; i < _particles.size(); i++) {
		_particles[i]->unload();
		delete _particles[i];
	}

	_particles.clear();
	_particleRef.unload();
}

// CParticleSystem_vf13 (47DA90)
int CParticleSystem::postLoad() {
	if (CPhysicalObject::postLoad())
		return _particleRef.postLoad() != 0;

	return 0;
}

// CParticleSystem_vf6 (47DAC0)
int CParticleSystem::handleMessage(Command *msg, int flag) {
	if (msg->_cmd == 17 && msg->_messageNum == 100)
		return activate(0);

	return 0;
}

// CParticleSystem_vf21 (47DAF0)
int CParticleSystem::activate(int flag) {
	_psysFlags ^= 1;

	return 1;
}

// CParticleSystem_vf16 (47DB20)
int CParticleSystem::load() {
	const int result = _particleRef.load();

	if (result) {
		for (uint i = 0; i < _particles.size(); i++)
			_particles[i]->copyMovement(_particleRef);

		return 1;
	}

	return result;
}

// CParticleSystem_vf17 (47DB70)
int CParticleSystem::unload() {
	for (uint i = 0; i < _particles.size(); i++)
		_particles[i]->unload();

	return _particleRef.unload();
}

// CAwDynamicDxPicture_vf9 (45EA20)
int CAnimatedObject::debugDraw(void *screen, WinPoint *offset) {
	return CVisibleObject::debugDraw(screen, offset);
}

// CMovingAni_vf9 (4628E0)
int CMovingAni::debugDraw(void *screen, WinPoint *offset) {
	WinPoint pos;

	CAnimatedObject::debugDraw(screen, offset);
	getPosition(&pos);

	const int x = offset->x + pos.x;

	vrtLine(2642100, 0xFFFFFFFF, x, offset->y + pos.y, (int)(int64)(_speed._x * 100.0 + (double)x),
			(int)(int64)(_speed._y * 100.0 + (double)x));

	return 0;
}

// CFish_vf9 (463190): the delay as text and the line to the target
int CFish::debugDraw(void *screen, WinPoint *offset) {
	WinPoint pos;

	CMovingAni::debugDraw(screen, offset);

	const Common::String text = Common::String::format("nDelay=%i", _currentDelay);
	const WinRect bounds = _region.getBoundsRect();

	drawText(text.c_str(), offset->x + bounds.left, bounds.top + offset->y - 20);

	getPosition(&pos);

	const int y = offset->y + pos.y;

	getPosition(&pos);
	vrtLine(11806780, 0xFFFFFFFF, offset->x + pos.x, y, offset->x + _targetX, offset->y + _targetY);

	return 0;
}

// CParticle_vf9 (47CE80): the cross at the origin and the name
int CParticle::debugDraw(void *screen, WinPoint *offset) {
	WinRect rect = _region.getBoundsRect();
	const WinPoint topLeft = _region.getTopLeft();

	offsetRect(&rect, offset->x, offset->y);

	const int y = offset->y + topLeft.y;
	const int x = offset->x + topLeft.x;

	vrtLine(11141120, 0xFFFFFFFF, x - 10, y - 10, x + 10, y + 10);
	vrtLine(11141120, 0xFFFFFFFF, x + 10, y - 10, x - 10, y + 10);
	drawText(_name.c_str(), rect.left, rect.bottom);

	return 0;
}

// CParticleSystem_vf9 (47D4F0): the rectangle, the cross, the name and the particles at the origin
int CParticleSystem::debugDraw(void *screen, WinPoint *a2) {
	WinRect rect = _region.getBoundsRect();
	const WinPoint topLeft = _region.getTopLeft();

	offsetRect(&rect, a2->x, a2->y);

	const int x = a2->x + topLeft.x;
	const int y = a2->y + topLeft.y;

	drawRectLines(11141120, rect);
	vrtLine(11141120, 0xFFFFFFFF, x - 1, y, x + 1, y);
	vrtLine(11141120, 0xFFFFFFFF, x, y - 1, x, y + 1);
	drawText(_name.c_str(), rect.left, rect.bottom);

	for (uint i = 0; i < _particles.size(); i++) {
		const WinPoint origin = _region.getTopLeft();
		WinPoint offset;

		offset.x = a2->x + origin.x;
		offset.y = a2->y + origin.y;
		_particles[i]->debugDraw(screen, &offset);
	}

	return (int)_particles.size();
}

} // End of namespace Lostpilots

} // End of namespace NGI
