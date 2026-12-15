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

#include "ngi/adv/dobrynya/scenesc.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	// consts begin
	PIC_CSR_MOVE = 385,
	ST_ELI_SC44_RIGHT = 5996,
	MV_ELI_SC44_SWIM_RIGHT = 5997,
	MV_ELI_SC44_ROT_RIGHT_LEFT = 5998,
	ST_ELI_SC44_LEFT = 5999,
	MV_ELI_SC44_SWIM_LEFT = 6000,
	MV_ELI_SC44_ROT_LEFT_RIGHT = 6001,
	ANI_SC44_PUZIR_1 = 6012,
	ANI_SC44_PUZIR_2 = 6013,
	ANI_SC44_PUZIR_4 = 6015,
	ANI_SC44_PUZIR_5 = 6016,
	ANI_SC44_PUZIR_6 = 6017,
	ANI_SC44_PUZIR_7 = 6018,
	GD_SC44_MAIN = 6139,
	QU_SC44_TALKS = 6140,
	MSG_SC44_START_INT = 6141,
	// consts end
	// local begin
	// local end
};

// rounds half away from zero, as the code of the exe does it
int roundAway(double value) {
	return static_cast<int>(value + (value < 0.0 ? -0.5 : 0.5));
}

// The swim controller (0x48, vtable 482D54): Eli swims to the point that is clicked
class SwimController : public SceneObject {
public:
	enum {
		kFlagFaceLeft = 2,
		kFlagFaceRight = 4,
		kFlagMoving = 8,
		kFlagTurn = 0x10,
		kFlagToExit = 0x20
	};

	// scene44_swimCtor (415620)
	SwimController() {}

	// scene44_swimInit (4156A0)
	bool init(Scene *scene) override;
	// scene44_swimUpdate (415730)
	void update(int elapsed) override;
	// scene44_swimHandleMessage (415A40)
	bool handleMessage(Command *cmd) override;

private:
	// scene44_swimOnClick (415A90), scene44_swimCanStart (415AC0), scene44_swimTo (415B10)
	void onClick(int x, int y);
	bool canStart(int x, int y) const;
	void swimTo(int x, int y);
	// scene44_swimStop (415C50), scene44_swimToExit (415C70), scene44_swimFinish (415C90)
	void stop();
	void swimToExit();
	bool finish();

	AniObject *_ani = nullptr; // +8
	int _swimLeftId = 0; // +12
	int _rotRightLeftId = 0; // +16
	int _staticLeftId = 0; // +20
	int _swimRightId = 0; // +24
	int _rotLeftRightId = 0; // +28
	int _staticRightId = 0; // +32
	float _speedX = 0.0f; // +36
	float _speedY = 0.0f; // +40
	int _curX = 0; // +44
	int _curY = 0; // +48
	int _targetX = 0; // +52
	int _targetY = 0; // +56
	int _deltaX = 0; // +60
	int _deltaY = 0; // +64
	int _flags = 0; // +68
};

// scene44_swimInit (4156A0)
bool SwimController::init(Scene *scene) {
	_ani = g_eliAni;
	_swimLeftId = MV_ELI_SC44_SWIM_LEFT;
	_rotRightLeftId = MV_ELI_SC44_ROT_RIGHT_LEFT;
	_staticLeftId = ST_ELI_SC44_LEFT;
	_swimRightId = MV_ELI_SC44_SWIM_RIGHT;
	_rotLeftRightId = MV_ELI_SC44_ROT_LEFT_RIGHT;
	_staticRightId = ST_ELI_SC44_RIGHT;
	_speedX = 0.0f;
	_speedY = 0.0f;

	const Common::Point pos = _ani->getPos();

	_curX = pos.x;
	_curY = pos.y;
	_targetX = pos.x;
	_targetY = pos.y;
	_deltaX = _targetX - _curX;
	_deltaY = _targetY - _curY;
	_flags = 0;

	return true;
}

// scene44_swimUpdate (415730)
void SwimController::update(int elapsed) {
	const Common::Point pos = _ani->getPos();

	_curX = pos.x;
	_curY = pos.y;

	if ((_flags & kFlagTurn) && !_ani->currMovement()) {
		if (_flags & kFlagFaceLeft)
			_ani->startAnimEx(_swimLeftId, g_ngi->_globalMessageQueueList->compact(), -1, -1);
		else
			_ani->startAnimEx(_swimRightId, g_ngi->_globalMessageQueueList->compact(), -1, -1);

		_flags &= ~kFlagTurn;
	}

	if (!(_flags & kFlagMoving))
		return;

	_deltaX = _targetX - _curX;
	_deltaY = _targetY - _curY;

	const double stepX = static_cast<double>(elapsed) * _speedX;
	const double stepY = static_cast<double>(elapsed) * _speedY;

	// the step still lies short of the target (left: above, right: below the distance)
	const bool shortOfTarget = (_flags & kFlagFaceLeft) ? roundAway(stepX) > _deltaX : roundAway(stepX) < _deltaX;

	if (shortOfTarget) {
		_ani->setPos(_curX + roundAway(stepX), _curY + roundAway(stepY));
	} else {
		_ani->setPos(_targetX, _curY + roundAway(stepY));
		_speedX = 0.0f;
	}

	if (_speedY > 0.0f) {
		if (roundAway(static_cast<double>(elapsed) * _speedY) > _deltaY) {
			_ani->setPos(_curX, _targetY);
			_speedY = 0.0f;
		}
	} else if (_speedY < 0.0f) {
		if (roundAway(static_cast<double>(elapsed) * _speedY) < _deltaY) {
			_ani->setPos(_curX, _targetY);
			_speedY = 0.0f;
		}
	}

	if ((!_deltaX && !_deltaY) || (_speedX == 0.0f && _speedY == 0.0f)) {
		finish();
		stop();
	}
}

// scene44_swimHandleMessage (415A40)
bool SwimController::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == kMsgLButtonDown) {
		onClick(cmd->_x, cmd->_y);
		return true;
	}

	if (cmd->_messageNum == MSG_SC44_START_INT) {
		swimToExit();
		return true;
	}

	return result;
}

// scene44_swimOnClick (415A90)
void SwimController::onClick(int x, int y) {
	if (canStart(x, y))
		swimTo(x, y);
}

// scene44_swimCanStart (415AC0)
bool SwimController::canStart(int x, int y) const {
	if (!_ani->isIdle())
		return false;

	if ((_ani->_flags & 0x80) || (_ani->_flags & 0x100))
		return false;

	return static_cast<Popovich::PopScene *>(g_ngi->_currentScene)->findGridObjectAtPos(x, y) != nullptr;
}

// scene44_swimTo (415B10)
void SwimController::swimTo(int x, int y) {
	stop();

	_targetX = x;
	_targetY = y;
	_deltaX = _targetX - _curX;
	_deltaY = _targetY - _curY;

	if (_deltaX >= 0) {
		if (_flags & kFlagFaceLeft) {
			_ani->startMovement(_rotLeftRightId, g_ngi->_globalMessageQueueList->compact(), -1);
			_flags = (_flags & ~(kFlagFaceLeft | kFlagTurn)) | kFlagTurn;
		} else {
			_ani->startAnimEx(_swimRightId, g_ngi->_globalMessageQueueList->compact(), -1, -1);
		}

		_flags |= kFlagFaceRight;
	} else {
		if (_flags & kFlagFaceRight) {
			_ani->startMovement(_rotRightLeftId, g_ngi->_globalMessageQueueList->compact(), -1);
			_flags = (_flags & ~(kFlagFaceRight | kFlagTurn)) | kFlagTurn;
		} else {
			_ani->startAnimEx(_swimLeftId, g_ngi->_globalMessageQueueList->compact(), -1, -1);
		}

		_flags |= kFlagFaceLeft;
	}

	_flags |= kFlagMoving;

	const int dy = _deltaY;
	const double length = static_cast<double>(abs(_deltaX) + abs(dy));

	_speedX = static_cast<double>(_deltaX) * 0.1 / length;
	_speedY = static_cast<double>(dy) * 0.1 / length;
}

// scene44_swimStop (415C50)
void SwimController::stop() {
	_ani->stopMovementClearAnimEx();
	_flags &= 0xC7;
	_speedY = 0.0f;
	_speedX = 0.0f;
}

// scene44_swimToExit (415C70)
void SwimController::swimToExit() {
	swimTo(418, 237);

	_flags |= kFlagToExit;
}

// scene44_swimFinish (415C90)
bool SwimController::finish() {
	if (!(_flags & kFlagToExit))
		return false;

	_ani->setPos(_targetX, _targetY);
	_flags &= ~kFlagToExit;
	_ani->stopMovementClearAnimEx();
	_ani->setFlags(_ani->_flags | 0x100);

	MessageQueue *queue = g_ngi->_currentScene->findMessageQueue(QU_SC44_TALKS);

	// guard: the original reads the queue without a test
	if (queue)
		queue->setFlags(queue->getFlags() | 1);

	runQueueByIdWithAni(nullptr, QU_SC44_TALKS, 0);

	return true;
}

// The bubbles (0x30, vtable 482D84): a bubble animation shows now and then
class Bubbles : public SceneObject {
public:
	// scene44_bubblesCtor (415D10)
	Bubbles() {}

	// scene44_bubblesInit (415D80)
	bool init(Scene *scene) override;
	// scene44_bubblesUpdate (415E10)
	void update(int elapsed) override;

private:
	// scene44_randomBubblePos (415EF0)
	static Common::Point randomPos();

	AniObject *_bubbles[7] = {}; // +8
	int _timer = 0; // +36
	int _interval = 500; // +40
	float _chance = 20.0f; // +44
};

// scene44_bubblesInit (415D80)
bool Bubbles::init(Scene *scene) {
	_bubbles[0] = scene->findAniObjectById(ANI_SC44_PUZIR_1, -1);
	_bubbles[1] = scene->findAniObjectById(ANI_SC44_PUZIR_2, -1);
	_bubbles[2] = scene->findAniObjectById(ANI_SC44_PUZIR_2, -1);
	_bubbles[3] = scene->findAniObjectById(ANI_SC44_PUZIR_4, -1);
	_bubbles[4] = scene->findAniObjectById(ANI_SC44_PUZIR_5, -1);
	_bubbles[5] = scene->findAniObjectById(ANI_SC44_PUZIR_6, -1);
	_bubbles[6] = scene->findAniObjectById(ANI_SC44_PUZIR_7, -1);

	return true;
}

// scene44_bubblesUpdate (415E10)
void Bubbles::update(int elapsed) {
	for (int i = 0; i < 7; i++) {
		AniObject *bubble = _bubbles[i];

		if ((bubble->_flags & 4) && !bubble->currMovement())
			bubble->hide();
	}

	_timer += elapsed;

	if (_timer > _interval || static_cast<double>(_chance) * 32767.0 > static_cast<double>(sceneRand())) {
		const int index = sceneRand() % 6;
		AniObject *bubble = _bubbles[index];

		if (!(bubble->_flags & 4)) {
			Movement *movement = bubble->getMovementByIndex(1);

			if (movement) {
				const int movementId = static_cast<uint16>(movement->_id);
				const Common::Point pos = randomPos();

				bubble->show1(pos.x, pos.y, movementId, 0);
				bubble->startMovement(movementId, 0, -1);

				_timer = 0;
			}
		}
	}
}

// scene44_randomBubblePos (415EF0)
Common::Point Bubbles::randomPos() {
	const int x = sceneRand() % 800;
	const int y = sceneRand() % 250;

	return Common::Point(x, y + 300);
}

} // End of anonymous namespace

// scene44_cursorCallback (4153B0)
int scene44_cursorCallback(int *cursor, int objectId, CObject *arg3) {
	if (objectId == GD_SC44_MAIN)
		*cursor = PIC_CSR_MOVE;

	return 0;
}

// scene44_initScene (415410)
void scene44_initScene(Scene *scene, const Entrance &entrance) {
	sceneObjects().push_back(new SwimController());
	sceneObjects().push_back(new Bubbles());
}

} // End of namespace Dobrynya

} // End of namespace NGI
