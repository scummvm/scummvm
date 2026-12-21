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
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/anigames/client/automove.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/sealaunch.h"
#include "ngi/adv/anigames/client/seaworld.h"

namespace NGI {

namespace AniGames {

namespace {

namespace Ani = Barmalei::Ani;

// the animations of the boat and of its crew
const int kBoatAni = 295;
const int kCrewAni = 303;
const int kStartMovement = 296;

// dword_100995C8 .. dword_100995A8: where the boat and the parts of the crew stand
const Common::Point kBoatStart(494, 627);
const Common::Point kLeftPlace(-6, 725);
const Common::Point kRightPlace(977, 725);
const Common::Point kLeftTurnPlace(153, 505);
const Common::Point kRightTurnPlace(814, 514);

// the depth of the crew and of the boat
const int kCrewDepth = 200;
const int kBoatDepth = 100;

// the squared distance of an obstacle that the boat avoids (0x27100) and the countdown of the start
const uint kAvoidDistance = 0x27100;
const int kStartCounter = 18;

// dbl_100995A0, dbl_10099598: sin and cos of 5 degrees
const double kTurnAngle = 0.08726388888888889;

} // End of anonymous namespace

bool SeaLaunch::_bobUp = false;
uint SeaLaunch::_bobFrame = 0;
float SeaLaunch::_bobLast = 0.0f;

// SeaLaunch_ctor (10018D20)
SeaLaunch::SeaLaunch(GameSystem *system, SeaWorld *world) : _system(system), _world(world), _targetX(kSeaHidden), _targetY(kSeaHidden) {
	IGameServer *server = system->server();

	_boat = system->aniObject(kBoatAni);
	_crewLeft = system->aniObject(kCrewAni);
	_crewRight = new AniObject(_crewLeft);
	system->addAni(_crewRight);

	_start.reset(server->loadWave("Se_start.wav", false));
	_engine1.reset(server->loadWave("Se_eng1.wav", false));
	_engine2.reset(server->loadWave("Se_eng2.wav", false));
	_waves1.reset(server->loadWave("Se_wv1.wav", false));
	_waves2.reset(server->loadWave("Se_wv2.wav", false));
}

// SeaLaunch_dtor (10018F00)
SeaLaunch::~SeaLaunch() {
	_system->removeAni(_crewRight);
	delete _crewRight;
}

// SeaLaunch_reset (10018F90)
void SeaLaunch::reset() {
	_state = kLaunchStart;
	Ani::setStaticsAt(_boat, kBoatStart.x, kBoatStart.y, kStartMovement, 0);
	_boat->_z = kBoatDepth;
	_counter = kStartCounter;
	Ani::hide(_crewRight);
	Ani::hide(_crewLeft);
	_avoiding = 0;

	if (_waves1)
		_waves1->play(true);
}

// SeaLaunch_turn (100195A0)
void SeaLaunch::turn(int direction, bool force) {
	if (_avoiding && !force)
		return;

	int boat = 0;
	int left = 0;
	int right = 0;

	if (direction == kSeaTurnLeft) {
		if (_state == kLaunchSail) {
			boat = 299;
			_state = kLaunchLeftBegin;
			left = 320;
			right = 310;
		} else if (_state == kLaunchRightHold) {
			boat = 304;
			_state = kLaunchRightEnd;
			left = 323;
		} else {
			return;
		}
	} else if (direction == kSeaTurnRight) {
		if (_state == kLaunchSail) {
			boat = 302;
			_state = kLaunchRightBegin;
			left = 320;
			right = 310;
		} else if (_state == kLaunchLeftHold) {
			boat = 301;
			right = 316;
			_state = kLaunchLeftEnd;
		} else {
			return;
		}
	} else {
		return;
	}

	if (!boat)
		return;

	Ani::startAnim(_boat, boat, 0);
	_counter = movementFrames(_boat, boat) + 1;

	if (left) {
		Ani::gotoMovementEnd(_crewLeft);
		Ani::stopAnimPlain(_crewLeft);
		Ani::startAnim(_crewLeft, left, 0);
	}

	if (right) {
		Ani::gotoMovementEnd(_crewRight);
		Ani::stopAnimPlain(_crewRight);
		Ani::startAnim(_crewRight, right, 0);
	}
}

// SeaLaunch_checkObstacle (100198A0)
bool SeaLaunch::checkObstacle(uint index) {
	if (_avoiding)
		return false;

	const SeaObject *obstacle = _world->object(index);
	const int dx = obstacle->_x - _x;
	const int dy = obstacle->_y - _y;

	if (static_cast<uint>(dy * dy + dx * dx) >= kAvoidDistance)
		return false;

	_targetX = obstacle->_x;
	_targetY = obstacle->_y;
	_targetIndex = index;
	_avoiding = static_cast<double>(dy) * _headingX - static_cast<double>(dx) * _headingY >= 0.0 ? kSeaTurnLeft : kSeaTurnRight;

	return true;
}

// SeaLaunch_stopSounds (10019980)
void SeaLaunch::stopSounds() {
	if (_engine1)
		_engine1->stop();

	if (_engine2)
		_engine2->stop();

	if (_start)
		_start->stop();

	if (_waves2)
		_waves2->stop();

	if (_waves1)
		_waves1->play(true);
}

// SeaLaunch_update (10019010)
void SeaLaunch::update() {
	if (_avoiding) {
		turn(_avoiding, true);

		const int dx = _targetX - _x;
		const int dy = _targetY - _y;

		if (static_cast<uint>(dy * dy + dx * dx) > kAvoidDistance || !_world->isVisible(_targetIndex)) {
			if (_state == kLaunchLeftHold)
				turn(kSeaTurnRight, true);

			if (_state == kLaunchRightHold)
				turn(kSeaTurnLeft, true);

			_avoiding = 0;
			_targetIndex = -1;
		}
	}

	if (_counter) {
		_counter--;

		if (!_counter)
			endState();
	}

	if (_state != kLaunchStart)
		bob();

	if (_state == kLaunchAccelerate && _counter == kStartCounter && _start)
		_start->play(false);

	if ((_state == kLaunchAccelerate && _counter == 4) || (_state == kLaunchLeftEnd && _counter == 3) || (_state == kLaunchRightEnd && _counter == 3)) {
		Ani::setStaticsAt(_crewLeft, kLeftPlace.x, kLeftPlace.y, 318, 0);
		_crewLeft->_z = kCrewDepth;
		Ani::startAnim(_crewLeft, 318, 0);
		Ani::setStaticsAt(_crewRight, kRightPlace.x, kRightPlace.y, 305, 0);
		Ani::startAnim(_crewRight, 305, 0);
		_crewRight->_z = kCrewDepth;
	}

	if (_counter == 3) {
		if (_state == kLaunchRightBegin) {
			Ani::setStaticsAt(_crewLeft, kLeftTurnPlace.x, kLeftTurnPlace.y, 321, 0);
			Ani::startAnim(_crewLeft, 321, 0);
			_crewLeft->_z = kCrewDepth;
		}

		if (_state == kLaunchLeftBegin) {
			Ani::setStaticsAt(_crewRight, kRightTurnPlace.x, kRightTurnPlace.y, 312, 0);
			Ani::startAnim(_crewRight, 312, 0);
			_crewRight->_z = kCrewDepth;
		}
	}

	move();
}

// the animation of a state is over (the switch of SeaLaunch_update): the next state starts
void SeaLaunch::endState() {
	switch (_state) {
	case kLaunchStart:
		Ani::startAnim(_boat, kStartMovement, 0);
		_counter = movementFrames(_boat, kStartMovement) + 1;
		_state = kLaunchAccelerate;
		return;

	case kLaunchAccelerate:
		if (_waves1)
			_waves1->stop();

		if (_waves2)
			_waves2->play(true);

		sail();
		break;

	case kLaunchLeftBegin:
		_state = kLaunchLeftHold;
		Ani::gotoMovementEnd(_crewRight);
		Ani::startAnimEx(_crewRight, 315, 0);
		turnSounds();
		break;

	case kLaunchLeftEnd:
	case kLaunchRightEnd:
		sail();
		break;

	case kLaunchRightBegin:
		_state = kLaunchRightHold;
		Ani::gotoMovementEnd(_crewLeft);
		Ani::startAnimEx(_crewLeft, 322, 0);
		turnSounds();
		break;

	default:
		break;
	}
}

// the boat sails on: the crew goes back to its places
void SeaLaunch::sail() {
	_state = kLaunchSail;
	Ani::gotoMovementEnd(_crewLeft);
	Ani::startAnimEx(_crewLeft, 319, 0);
	Ani::gotoMovementEnd(_crewRight);
	Ani::startAnimEx(_crewRight, 309, 0);

	if (_engine2)
		_engine2->stop();

	if (_engine1)
		_engine1->play(true);
}

// the engines of a turn
void SeaLaunch::turnSounds() {
	if (_engine1)
		_engine1->stop();

	if (_engine2)
		_engine2->play(true);
}

// the bobbing of the boat: two parabolas, 12 frames up and 4 frames down (SeaLaunch_update)
void SeaLaunch::bob() {
	double value;

	_bobFrame++;

	const double frame = static_cast<double>(_bobFrame);

	if (_bobUp) {
		value = 30.0 * -4.0 * frame * frame / (12.0 * 12.0) + 4.0 / 12.0 * frame * 30.0;

		if (frame == 12.0) {
			_bobUp = false;
			_bobFrame = 0;
		}
	} else {
		value = -10.0 * -4.0 * frame * frame / (4.0 * 4.0) + 4.0 / 4.0 * frame * -10.0;

		if (frame == 4.0) {
			_bobUp = true;
			_bobFrame = 0;
		}
	}

	const float bob = static_cast<float>(value);

	_bobShift = static_cast<int>(static_cast<double>(bob) - _bobLast);
	_boat->setPos(_boat->pivotX(), _boat->pivotY() - _bobShift);
	_bobLast = bob;
}

// SeaLaunch_move (10019720)
void SeaLaunch::move() {
	if (_state == kLaunchRightHold || _state == kLaunchLeftHold) {
		const double sine = _state == kLaunchLeftHold ? -sin(kTurnAngle) : sin(kTurnAngle);
		const double x = cos(kTurnAngle) * _headingX - sine * _headingY;
		const double y = cos(kTurnAngle) * _headingY + sine * _headingX;
		const double scale = 1.0 / sqrt(y * y + x * x);

		_headingX = scale * x;
		_headingY = scale * y;
	}

	// the original multiplies the movement ratio of the start by 0.0
	double speed = _state == kLaunchStart || _state == kLaunchAccelerate ? 0.0 : 15.0;

	if (_avoiding)
		speed *= 0.5;

	_x += static_cast<int>(speed * _headingX);
	_y += static_cast<int>(speed * _headingY);
}

} // End of namespace AniGames

} // End of namespace NGI
