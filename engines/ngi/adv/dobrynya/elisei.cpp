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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"

namespace NGI {

namespace Dobrynya {

namespace {

enum {
	ANI_ELISEI = 378,
	MSG_START_CHRCTL = 1180,
	MSG_STOP_CHRCTL = 1181
};

// the rectangle of the cells that a hero blocks (493DD0, 493DD4, 493DC8, 493DCC)
struct BlockedCells {
	int _left = 0;
	int _top = 0;
	int _right = 0;
	int _bottom = 0;
};

BlockedCells g_blockedCells;

// the float 0.000030518509 of 48265C
const double kRandScale = static_cast<double>(0.000030518509f);

// rand() * 0.000030518509 * count, truncated
int randomBelow(int count) {
	return static_cast<int>(static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * kRandScale * count);
}

}

// elisei_ctor (406BE0)
Elisei::Elisei(int mctlIdElisei, int mctlIdDobrynya) : _mctlIdElisei(mctlIdElisei), _mctlIdDobrynya(mctlIdDobrynya) {
}

// elisei_loadScenePositions (406CD0): the USERDATA children of the scene
void Elisei::loadScenePositions(int sceneId) {
	_spots.clear();
	_idleTicks = 0;

	GameVar *userData = Popovich::GameLoader_getUserDataVar();

	if (userData) {
		for (GameVar *spot = userData->_subVars; spot; spot = spot->_nextVarObj) {
			if (sceneId != spot->getAttrAsInt("nIdScene"))
				continue;

			EliseiSpot item;

			item._x = spot->getAttrAsInt("x");
			item._y = spot->getAttrAsInt("y");
			item._staticsId = static_cast<uint16>(spot->getAttrAsInt("nIdStatics"));
			_spots.push_back(item);
		}
	}

	_targetX = 0;
	_anyScreenSpot = 0;
	_hurryOffScreen = 0;
	_targetY = 0;
}

// elisei_setMctlDobrynya (406DC0)
void Elisei::setMctlDobrynya(MotionController *mctl) {
	_mctlDobrynya = mctl;
}

// elisei_setMctlElisei (406DD0)
void Elisei::setMctlElisei(MotionController *mctl) {
	_mctlElisei = mctl;
}

// elisei_initScene (407500)
bool Elisei::init(Scene *scene) {
	if (!SceneObject::init(scene))
		return false;

	_mctlDobrynya = nullptr;
	_mctlElisei = nullptr;
	_idleLimit = 250;
	_idleTicks = 250;
	_walking = 0;
	_spotIndex = 0;

	return true;
}

// elisei_handleMessage (406DE0)
bool Elisei::handleMessage(Command *cmd) {
	bool result = SceneObject::handleMessage(cmd);

	if (cmd->_cmd == kCmdMessage) {
		if (cmd->_messageNum == MSG_START_CHRCTL) {
			_enabled = 1;
			return true;
		}

		if (cmd->_messageNum == MSG_STOP_CHRCTL) {
			_enabled = 0;
			return true;
		}
	}

	return result;
}

// elisei_onFrame (406E20)
void Elisei::update(int ms) {
	if (!_enabled)
		return;

	MctlCompound *compound = getSc2MctlCompoundBySceneId(g_ngi->_currentScene->_sceneId);

	// guard: the original calls the controller without a test
	if (!compound)
		return;

	if (!_mctlElisei) {
		MotionController *mctl = Popovich::MctlCompound_getMotionController(compound, _mctlIdElisei);

		setMctlElisei(mctl);

		// guard: the original attaches without a test
		if (mctl)
			mctl->attachObject(g_eliAni);

		return;
	}

	if (!_mctlDobrynya) {
		setMctlDobrynya(Popovich::MctlCompound_getMotionController(compound, _mctlIdDobrynya));
		return;
	}

	_idleTicks--;

	_dobX = g_dobAni->pivotX();
	_dobY = g_dobAni->pivotY();
	_eliX = g_eliAni->pivotX();
	_eliY = g_eliAni->pivotY();

	if (g_dobAni->_flags & 0x100)
		return;

	elisei_updateBlockedCells(g_eliAni, _mctlDobrynya);
	elisei_updateBlockedCells(g_dobAni, _mctlElisei);

	if (_walking) {
		retarget();

		if (_walking && g_eliAni->_messageQueueId <= 0 && _eliX == _targetX && _eliY == _targetY) {
			_walking = 0;
			_idleTicks = _idleLimit;
		}
	}

	const int distance = static_cast<int>(hypot(static_cast<double>(_dobX - _eliX), static_cast<double>(_dobY - _eliY)));

	if (distance < 50 && canWander() && g_eliAni->_messageQueueId <= 0)
		moveAway();

	if (!_walking && !_spots.empty() && _spotIndex >= 0 && static_cast<uint>(_spotIndex) < _spots.size()) {
		const uint16 staticsId = _spots[_spotIndex]._staticsId;
		const Statics *statics = g_eliAni->currStatics();

		// guard: the original reads the statics without a test
		if (!statics || static_cast<uint16>(statics->_id) != staticsId)
			g_eliAni->setStatic(staticsId);
	}

	if (!isPointOnScreen(g_eliAni->pivotX(), g_eliAni->pivotY())) {
		if (_idleTicks > 10 && _hurryOffScreen)
			_idleTicks = 10;
	}

	if (_idleTicks <= 0 && canWander() && g_eliAni->_messageQueueId <= 0) {
		if (_fixedSpot)
			walkToCurrentSpot();
		else
			wander();
	}
}

// elisei_onFrame (406FA8): a spot away from Dobrynya, the first spot keeps its flag
void Elisei::moveAway() {
	int count = 0;

	_spotIndex = 0;

	for (uint i = 0; i < _spots.size(); i++) {
		if (static_cast<int>(i) == _spotIndex)
			continue;

		EliseiSpot &spot = _spots[i];

		if (_anyScreenSpot || (isPointOnScreen(spot._x, spot._y) && isFarFromTargetAndHero(spot._x, spot._y))) {
			count++;
			spot._flag = 1;
		} else {
			spot._flag = 0;
		}
	}

	int pick;

	if (count) {
		pick = randomBelow(count);
	} else {
		pick = randomBelow(_spots.size());
	}

	int found = 0;

	_spotIndex = 0;

	// the index stops behind the spot that was found
	while (pick > 0 && found < pick && static_cast<uint>(_spotIndex) < _spots.size()) {
		if (_spots[_spotIndex]._flag)
			found++;

		_spotIndex++;
	}

	// guard: the original reads the spot behind the last one
	if (static_cast<uint>(_spotIndex) >= _spots.size())
		return;

	if (_spots[_spotIndex]._flag) {
		const EliseiSpot &spot = _spots[_spotIndex];

		_targetX = spot._x;
		_targetY = spot._y;

		if (startWalk(spot._x, spot._y, spot._staticsId, nullptr, nullptr))
			_idleTicks = _idleLimit;
	}
}

// elisei_onFrame (4071A3): a random spot that is on the screen and away from the heroes
void Elisei::wander() {
	int count = 0;

	_spotIndex = 0;

	for (uint i = 0; i < _spots.size(); i++) {
		EliseiSpot &spot = _spots[i];

		if (_anyScreenSpot || (isPointOnScreen(spot._x, spot._y) && isFarFromTargetAndHero(spot._x, spot._y))) {
			count++;
			spot._flag = 1;
		} else {
			spot._flag = 0;
		}
	}

	if (count <= 0)
		return;

	const int pick = randomBelow(count);
	int found = 0;

	_spotIndex = 0;

	// the index stops behind the spot that was found
	while (pick > 0 && found < pick && static_cast<uint>(_spotIndex) < _spots.size()) {
		if (_spots[_spotIndex]._flag)
			found++;

		_spotIndex++;
	}

	// guard: the original reads the spot behind the last one
	if (static_cast<uint>(_spotIndex) >= _spots.size())
		return;

	if (_spots[_spotIndex]._flag) {
		const EliseiSpot &spot = _spots[_spotIndex];

		_targetX = spot._x;
		_targetY = spot._y;

		if (startWalk(spot._x, spot._y, spot._staticsId, nullptr, nullptr))
			_idleTicks = _idleLimit;
	}
}

// elisei_onFrame (407159): the walk to the fixed spot
void Elisei::walkToCurrentSpot() {
	// guard: the original reads the spot without a test
	if (_spotIndex < 0 || static_cast<uint>(_spotIndex) >= _spots.size())
		return;

	const EliseiSpot &spot = _spots[_spotIndex];

	_targetX = spot._x;
	_targetY = spot._y;

	if (startWalk(spot._x, spot._y, spot._staticsId, nullptr, nullptr))
		_idleTicks = _idleLimit;
}

// elisei_retarget (4075A0)
void Elisei::retarget() {
	if (isFarFromTargetAndHero(_targetX, _targetY))
		return;

	g_eliAni->stopQueue();

	_targetX = _eliX;
	_idleTicks = _idleLimit;
	_targetY = _eliY;
}

// elisei_isFarFromTargetAndHero (407540)
bool Elisei::isFarFromTargetAndHero(int x, int y) {
	if (!(g_dobAni->_flags & 4))
		return true;

	if (!isOutsideBox(x, y, _dobX, _dobY))
		return false;

	return isOutsideBox(x, y, g_ngi->_msgX, g_ngi->_msgY - Popovich::heroYOffset);
}

// elisei_isOutsideBox (4075E0)
bool Elisei::isOutsideBox(int x, int y, int boxX, int boxY) const {
	return x < boxX - _tolX || y < boxY - _tolY || x > boxX + _tolX || y > _tolY + boxY;
}

// elisei_canWander (407630)
bool Elisei::canWander() {
	if (!_mctlElisei)
		return false;

	if (g_eliAni->currMovement() || (g_eliAni->_flags & 0x100) || g_eliAni->_messageQueueId > 0 || isScrollObject())
		return false;

	MessageQueue *queue = g_dobAni->getMessageQueue();

	if (!queue || !queue->getCount())
		return true;

	Command *last = queue->getCommandByIndex(queue->getCount() - 1);

	return last->_cmd != kCmdObjectInteraction || last->_x != ANI_ELISEI || last->_y != 0;
}

// elisei_startWalk (4076D0): the commands are put in the queue of the walk
bool Elisei::startWalk(int x, int y, int staticsId, Command *first, Command *last) {
	if (!_mctlElisei)
		return false;

	MessageQueue *queue = _mctlElisei->makeQueue(g_eliAni, x, y, 1, staticsId);

	if (!queue)
		return false;

	if (first)
		queue->addCommandToFront(first);

	if (last)
		queue->addCommandToEnd(last);

	if (queue->run(g_eliAni))
		_walking = 1;
	else
		delete queue;

	return true;
}

// elisei_isScrollObject (407760): the dialog of the scene runs and Elisei is the one who talks
bool Elisei::isScrollObject() {
	if (!g_ngi->_currentScene)
		return false;

	DialogController *dialog = g_ngi->_currentScene->_dialogs;

	if (dialog && dialog->isTalking(0))
		return dialog->isObjectTalking(ANI_ELISEI);

	return false;
}

// elisei_updateBlockedCells (4072C0): the cells at the feet of the hero are 2 while it stands
void elisei_updateBlockedCells(AniObject *ani, MotionController *motion) {
	Popovich::MctlGrid *grid = static_cast<Popovich::MctlGrid *>(motion);

	if (!grid)
		return;

	const int posX = ani->pivotX();
	const int posY = ani->pivotY();

	if (!posX && !posY)
		return;

	MessageQueue *queue = ani->getMessageQueue();

	if (ani->currMovement() && !queue)
		return;

	if (queue) {
		Command *cmd = queue->getCommandByIndex(0);

		if (cmd && cmd->_cmd == kCmdStartSliding) {
			for (int cx = g_blockedCells._left; cx <= g_blockedCells._right; cx++) {
				for (int cy = g_blockedCells._top; cy <= g_blockedCells._bottom; cy++) {
					if (grid->getCell(cx, cy) == 2)
						grid->setCell(cx, cy, 0);
				}
			}
		}

		return;
	}

	const Common::Point someXY = ani->getSomeXY();
	int x = someXY.x + posX;
	const int y = someXY.y + posY;
	int left = x - static_cast<int>(ani->getFullSize().x);
	const Common::Point size = grid->getSizePx();

	if (left < 0)
		left = 0;

	if (y > size.y) {
		x = size.y;
		left = size.y;
	}

	if (x > size.x) {
		if (left > size.x)
			return;

		x = size.x;
	}

	// MctlGrid_getCellSizePair (44D2D0)
	const Common::Point cellSize = static_cast<MctlGrid *>(grid)->getCellSizePair();
	const int cols = size.x / cellSize.x;
	const int rows = size.y / cellSize.y;

	for (int cx = 0; cx <= cols; cx++) {
		for (int cy = 0; cy <= rows; cy++) {
			if (grid->getCell(cx, cy) == 2)
				grid->setCell(cx, cy, 0);
		}
	}

	const Common::Point first = grid->pointToCell(left, y);

	g_blockedCells._left = first.x;
	g_blockedCells._top = first.y - 2;

	const Common::Point last = grid->pointToCell(x, y);

	g_blockedCells._right = last.x;
	g_blockedCells._bottom = last.y;

	for (int cx = g_blockedCells._left; cx <= g_blockedCells._right; cx++) {
		for (int cy = g_blockedCells._top; cy <= g_blockedCells._bottom; cy++) {
			if (!grid->getCell(cx, cy))
				grid->setCell(cx, cy, 2);
		}
	}
}

} // End of namespace Dobrynya

} // End of namespace NGI
