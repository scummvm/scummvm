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

#include "common/translation.h"

#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/standard-actions.h"

#include "freescape/freescape.h"

namespace Freescape {

void FreescapeEngine::initKeymaps(Common::Keymap *engineKeyMap, Common::Keymap *infoScreenKeyMap, const char *target) {
	Common::Action *act;
	const bool isKit = Common::String(_gameDescription->gameId) == "3dkit";

	act = new Common::Action(Common::kStandardActionMoveUp, _("Up"));
	act->setCustomEngineActionEvent(kActionMoveUp);
	act->addDefaultInputMapping("UP");
	act->addDefaultInputMapping("JOY_UP");
	act->addDefaultInputMapping("o");
	if (_useWASDControls)
		act->addDefaultInputMapping("w");
	engineKeyMap->addAction(act);

	act = new Common::Action(Common::kStandardActionMoveDown, _("Down"));
	act->setCustomEngineActionEvent(kActionMoveDown);
	act->addDefaultInputMapping("DOWN");
	act->addDefaultInputMapping("JOY_DOWN");
	act->addDefaultInputMapping("k");
	if (_useWASDControls)
		act->addDefaultInputMapping("s");
	engineKeyMap->addAction(act);

	act = new Common::Action(Common::kStandardActionMoveLeft, _("Strafe left"));
	act->setCustomEngineActionEvent(kActionMoveLeft);
	act->addDefaultInputMapping("LEFT");
	act->addDefaultInputMapping("JOY_LEFT");
	if (_useWASDControls)
		act->addDefaultInputMapping("a");
	engineKeyMap->addAction(act);

	act = new Common::Action(Common::kStandardActionMoveRight, _("Strafe right"));
	act->setCustomEngineActionEvent(kActionMoveRight);
	act->addDefaultInputMapping("RIGHT");
	act->addDefaultInputMapping("JOY_RIGHT");
	if (_useWASDControls)
		act->addDefaultInputMapping("d");
	engineKeyMap->addAction(act);

	act = new Common::Action("SHOOT", _("Shoot"));
	act->setCustomEngineActionEvent(kActionShoot);
	act->addDefaultInputMapping("JOY_A");
	act->addDefaultInputMapping("KP5");
	act->addDefaultInputMapping("5");
	act->addDefaultInputMapping("KP0");
	act->addDefaultInputMapping("0");
	engineKeyMap->addAction(act);

	act = new Common::Action("ROTUP", _("Rotate up"));
	act->setCustomEngineActionEvent(kActionRotateUp);
	act->addDefaultInputMapping("p");
	engineKeyMap->addAction(act);

	act = new Common::Action("ROTDN", _("Rotate down"));
	act->setCustomEngineActionEvent(kActionRotateDown);
	act->addDefaultInputMapping("l");
	engineKeyMap->addAction(act);

	act = new Common::Action("TURNB", _("Turn back"));
	act->setCustomEngineActionEvent(kActionTurnBack);
	act->addDefaultInputMapping("u");
	engineKeyMap->addAction(act);

	act = new Common::Action("SKIP", _("Skip"));
	act->setCustomEngineActionEvent(kActionSkip);
	act->addDefaultInputMapping("SPACE");
	if (!isKit)
		act->addDefaultInputMapping("RETURN");
	act->addDefaultInputMapping("JOY_X");
	engineKeyMap->addAction(act);

	if (isKit) {
		act = new Common::Action("RETURN", _("Return"));
		act->setKeyEvent(Common::KeyState(Common::KEYCODE_RETURN, 13));
		act->addDefaultInputMapping("RETURN");
		act->addDefaultInputMapping("KP_ENTER");
		engineKeyMap->addAction(act);
	}

	// I18N: Toggles between cursor lock modes, switching between free cursor movement and camera/head movement.
	act = new Common::Action("SWITCH", _("Change mode"));
	act->setCustomEngineActionEvent(kActionChangeMode);
	act->addDefaultInputMapping("SPACE");
	act->addDefaultInputMapping("JOY_X");
	engineKeyMap->addAction(act);

	act = new Common::Action("ESCAPE", _("Escape"));
	act->setCustomEngineActionEvent(kActionEscape);
	act->addDefaultInputMapping("ESCAPE");
	engineKeyMap->addAction(act);

	act = new Common::Action("MENU", _("Info menu"));
	act->setCustomEngineActionEvent(kActionInfoMenu);
	act->addDefaultInputMapping("i");
	act->addDefaultInputMapping("JOY_GUIDE");
	engineKeyMap->addAction(act);

	// I18N: Toggles the red/blue stereoscopic 3D effect (anaglyph glasses).
	act = new Common::Action("STEREO3D", _("Toggle red/blue 3D"));
	act->setCustomEngineActionEvent(kActionToggleStereoscopic);
	act->addDefaultInputMapping("3");
	engineKeyMap->addAction(act);
}

Math::AABB createPlayerAABB(Math::Vector3d const position, int playerHeight, float reductionHeight = 0.0f) {
	Math::Vector3d v1(position.x() + 1, position.y() - playerHeight * reductionHeight - 1, position.z() + 1);
	Math::Vector3d v2(position.x() - 1, position.y() - playerHeight, position.z() - 1);

	Math::AABB boundingBox(v1, v2);

	boundingBox.expand(v1);
	boundingBox.expand(v2);
	return boundingBox;
}

void FreescapeEngine::gotoArea(uint16 areaID, int entranceID) {
	error("Function \"%s\" not implemented", __FUNCTION__);
}

void FreescapeEngine::traverseEntrance(uint16 entranceID) {
	Entrance *entrance = (Entrance *)_currentArea->entranceWithID(entranceID);
	assert(entrance);

	int scale = _currentArea->getScale();
	assert(scale > 0);

	Math::Vector3d rotation = entrance->getRotation();
	_position = entrance->getOrigin();

	if (_position.x() < 0) {
		assert(isCastle());
		_position.x() = _lastPosition.x();
	}

	if (_position.y() < 0) {
		assert(isCastle());
		_position.y() = _lastPosition.y();
	}

	if (_position.z() < 0) {
		assert(isCastle());
		_position.z() = _lastPosition.z();
	}

	// TODO: verify if this is needed
	/*if (scale == 1) {
		_position.x() = _position.x() + 16;
		_position.z() = _position.z() + 16;
	} else if (scale == 5) {
		_position.x() = _position.x() + 4;
		_position.z() = _position.z() + 4;
	}*/

	if (rotation.x() >= 0 && rotation.y() >= 0 && rotation.z() >= 0) {
		_pitch = rotation.x();
		if (isDark() || isEclipse()) // Their entrances look up as their pitch decreases
			_pitch = _pitch > 180 ? 360 - _pitch : -_pitch;
		float y = rotation.y();

		// Adjust _yaw based on normalized angle
		if (_cellMovement) // The original's heading
			_yaw = y <= 90 ? 90 - y : 450 - y;
		else if (y >= 0 && y < 90)
			_yaw = 90 - y;			// 0 to 90 maps to 90 to 0 (yaw should be 90 to 0)
		else if (y >= 90 && y <= 180)
			_yaw = 450 - y;			// 90 to 180 maps to 360 to 270 (yaw should be 360 to 270)
		else if (y > 180 && y <= 225)
			_yaw = y;				// 180 to 225 maps to 180 to 225 (yaw should be 180 to 225)
		else if (y > 225 && y < 270)
			_yaw = y - 90;			// 180 to 270 maps to 90 to 0 (yaw should be 90 to 0)
		else
			_yaw = 360 + 90 - y;	// 270 to 360 maps to 90 to 180 (yaw should be 90 to 180)

		_roll = rotation.z();
	}

	debugC(1, kFreescapeDebugMove, "entrace position: %f %f %f", _position.x(), _position.y(), _position.z());
	// Set the player height
	_playerHeight = 0;
	if (isDriller() && _playerHeightNumber == -1) {
		_playerHeight = 2;
		_position.setValue(1, _position.y() + _playerHeight);
	} else
		changePlayerHeight(_playerHeightNumber);
	debugC(1, kFreescapeDebugMove, "player height: %d", _playerHeight);

	if (_cellMovement) {
		// The original stands the player in the middle of the entrance cell, on the axes the entrance gives
		const Math::Vector3d &origin = entrance->getOrigin();
		float halfCell = 16.0f / scale;
		if (origin.x() >= 0)
			_position.x() += halfCell;
		if (origin.z() >= 0)
			_position.z() += halfCell;
		if (origin.y() < 0)
			_position.y() = _lastPosition.y();
		else if (_flyMode)
			_position.y() = origin.y() + halfCell;
		else // The eyes are in the middle of the top cell of the body, which _playerHeight rounds down
			_position.y() = origin.y() + 32 * (_playerHeightNumber + 1) - halfCell;
	}

	_sensors = _currentArea->getSensors();
	_gfx->_scale = _currentArea->_scale;
}

void FreescapeEngine::activate() {
	// Castle Master interaction following the original Z80 code (Lb464 in
	// castlemaster2-annotated.asm). activate() is only called by Castle Master.
	//
	// 1. Find object under pointer via ray cast (equivalent to Lb607)
	// 2. Reject objects where any dimension > room_scale * 5 (line 10216-10223)
	// 3. Compute manhattan distance to object center (lines 10227-10266)
	// 4. Normalize by room_scale if scale >= 2 (lines 10269-10277)
	// 5. If distance >= 300, show "OUT OF REACH" (lines 10279-10283)
	// 6. Otherwise execute the object's rules

	// The original finds the object under the pointer as it does for a shot (Lb607_find_object_under_pointer).
	// The manhattan distance check below handles reachability.
	Object *interacted = shotObjectAt(_crossairPosition);

	if (interacted) {
		GeometricObject *gobj = (GeometricObject *)interacted;
		int scale = _currentArea->getScale();
		// Z80 (line 10216-10222): rejects objects with any raw dimension > scale * 5.
		// ScummVM sizes are in raw * 32 / scale units, so the equivalent
		// threshold is: scale * 5 * 32 / scale = 160.
		int maxSize = 160;
		Math::Vector3d objOrigin = gobj->getOrigin();
		Math::Vector3d objSize = gobj->getSize();

		debugC(1, kFreescapeDebugMove, "Activate: found object %d (type %d) at (%.0f,%.0f,%.0f) size (%.0f,%.0f,%.0f) scale %d",
			gobj->getObjectID(), (int)gobj->getType(),
			objOrigin.x(), objOrigin.y(), objOrigin.z(),
			objSize.x(), objSize.y(), objSize.z(), scale);

		// Reject objects where any dimension > room_scale * 5
		bool tooLarge = false;
		for (int i = 0; i < 3; i++) {
			if ((int)objSize.getValue(i) > maxSize) {
				tooLarge = true;
				break;
			}
		}

		if (tooLarge) {
			debugC(1, kFreescapeDebugMove, "Activate: object %d too large (maxSize %d), skipping", gobj->getObjectID(), maxSize);
		} else {
			// Manhattan distance to object center, matching the Z80 code at
			// Lb486 (castlemaster2-annotated.asm lines 10215-10281).
			//
			// Z80 works in *64 space: center = raw_pos*64 + raw_size*32,
			// player = raw*64+32.
			// ScummVM stores positions as raw*32/scale (after load8bitObject
			// multiplies by 32 and load8bitArea divides by scale).
			// So ScummVM center = origin + size/2, and the Z80 distance
			// (after its /scale normalization) maps to:
			//   dist_z80_normalized = dist_scummvm * 2 * scale / scale
			//                       = dist_scummvm * 2
			// Threshold in Z80 (post-normalization) = 300, so in ScummVM = 150.
			int manhattanDist = 0;
			for (int i = 0; i < 3; i++) {
				float objCenter = objOrigin.getValue(i) + objSize.getValue(i) / 2.0f;
				float playerPos = _position.getValue(i);
				int diff = (int)ABS(objCenter - playerPos);
				debugC(1, kFreescapeDebugMove, "Activate: axis %d: objCenter=%.1f playerPos=%.1f |diff|=%d",
					i, objCenter, playerPos, diff);
				manhattanDist += diff;
			}

			debugC(1, kFreescapeDebugMove, "Activate: object %d manhattanDist=%d (threshold 150)",
				gobj->getObjectID(), manhattanDist);

			if (manhattanDist >= 150) {
				clearTemporalMessages();
				insertTemporaryMessage(_outOfReachMessage, _countdown - 2);
			} else {
				debugC(1, kFreescapeDebugMove, "Activate: interacting with object %d", gobj->getObjectID());
				executeObjectConditions(gobj, false, false, true);
			}
		}
	} else {
		debugC(1, kFreescapeDebugMove, "Activate: no object found under pointer");
		if (!_outOfReachMessage.empty()) {
			clearTemporalMessages();
			insertTemporaryMessage(_outOfReachMessage, _countdown - 2);
		}
	}
}


void FreescapeEngine::shoot() {
	if (_shootingFrames > 0) // No more than one shot at a time
		return;

	playSound(_soundIndexShoot, false, Sound::kTypeMovement);
	g_system->delayMillis(2);
	_shootingFrames = 8;

	Object *shot = shotObjectAt(_crossairPosition);
	if (shot) {
		GeometricObject *gobj = (GeometricObject *)shot;
		debugC(1, kFreescapeDebugMove, "Shot object %d with flags %x", gobj->getObjectID(), gobj->getObjectFlags());

		if (!gobj->_conditionSource.empty())
			debugC(1, kFreescapeDebugMove, "Must use shot = true when executing: %s", gobj->_conditionSource.c_str());

		_delayedShootObject = gobj;
		_delayedShootAreaID = _currentArea->getAreaID();
	}

	executeLocalGlobalConditions(true, false, false); // Only execute "on shot" room/global conditions
}

// The object that a shot through this point of the view hits
Object *FreescapeEngine::shotObjectAt(const Common::Point &crosshair) {
	// Convert to normalized coordinates [-1, 1]
	float ndcX = (2.0f * (crosshair.x - _viewArea.left) / _viewArea.width()) - 1.0f;
	float ndcY = 1.0f - (2.0f * (crosshair.y - _viewArea.top) / _viewArea.height());

	// Calculate angular offsets using perspective projection
	float fovHorizontalRad = Math::deg2rad(_fieldOfView);
	float aspectRatio = _viewAspectRatio;
	float fovVerticalRad = 2.0f * atan(tan(fovHorizontalRad / 2.0f) / aspectRatio);

	// Convert NDC to angle offset
	float angleOffsetX = atan(ndcX * tan(fovHorizontalRad / 2.0f)) * 180.0f / M_PI;
	float angleOffsetY = atan(ndcY * tan(fovVerticalRad / 2.0f)) * 180.0f / M_PI;

	Math::Vector3d direction = directionToVector(_pitch + angleOffsetY, _yaw - angleOffsetX, false);
	// The offsets are only exact looking straight ahead: Castle Master's pointer aims through its pixel,
	// in the camera's axes (the projection mirrors x)
	if (isCastle()) {
		Math::Vector3d front = directionToVector(_pitch, _yaw, false);
		Math::Vector3d right = Math::Vector3d::crossProduct(front, _upVector).getNormalized();
		Math::Vector3d up = Math::Vector3d::crossProduct(right, front);
		direction = front - right * (ndcX * tan(fovHorizontalRad / 2.0f)) + up * (ndcY * tan(fovVerticalRad / 2.0f));
		direction.normalize();
	}
	Math::Ray ray(_position, direction);
	// Lines have no width: as in the picture the original picks from, they are hit within half a pixel
	float lineTolerance = 0.5f * tan(fovHorizontalRad / 2.0f) / (_viewArea.width() / 2.0f);
	// Original shooting picks from rendered faces, so fully transparent geometry does not catch shots.
	return _currentArea->checkCollisionRay(ray, 8192, true, lineTolerance, isCastle());
}

void FreescapeEngine::changeAngle(int offset, bool wrapAround) {
	_angleRotationIndex = _angleRotationIndex + offset;

	if (_angleRotationIndex < 0) {
		if (wrapAround)
			_angleRotationIndex = int(_angleRotations.size()) - 1;
		else
			_angleRotationIndex = 0;
	} else if (_angleRotationIndex >= int(_angleRotations.size())) {
		if (wrapAround)
			_angleRotationIndex = 0;
		else
			_angleRotationIndex = int(_angleRotations.size()) - 1;
	}

	_angleRotationIndex = _angleRotationIndex % int(_angleRotations.size());
}

void FreescapeEngine::changePlayerHeight(int index) {
	if (index < 0) {
		warning("Invalid player height index %d, clamping to 0", index);
		index = 0;
	}

	int scale = _currentArea->getScale();

	_position.setValue(1, _position.y() - _playerHeight);
	_playerHeight = 32 * (index + 1) - 16 / float(scale);
	assert(_playerHeight > 0);
	_position.setValue(1, _position.y() + _playerHeight);
}

void FreescapeEngine::changeStepSize() {
	_playerStepIndex++;
	_playerStepIndex = _playerStepIndex % int(_playerSteps.size());
}

void FreescapeEngine::increaseStepSize() {
	if (_playerStepIndex == int(_playerSteps.size()) - 1)
		return;

	_playerStepIndex++;
}

void FreescapeEngine::decreaseStepSize() {
	if (_playerStepIndex == 0)
		return;

	_playerStepIndex--;
}

bool FreescapeEngine::rise() {
	if (_cellMovement)
		return riseOnCells();

	bool result = false;
	debugC(1, kFreescapeDebugMove, "playerHeightNumber: %d", _playerHeightNumber);
	int previousAreaID = _currentArea->getAreaID();
	if (_flyMode) {
		_moveUp = true;
		Math::Vector3d destination = _position;
		destination.y() = destination.y() + _playerSteps[_playerStepIndex];
		resolveCollisions(destination);
	} else {
		if (_playerHeightNumber >= _playerHeightMaxNumber)
			return result;

		_playerHeightNumber++;
		changePlayerHeight(_playerHeightNumber);

		Math::AABB boundingBox = createPlayerAABB(_position, _playerHeight);
		ObjectArray objs = _currentArea->checkCollisions(boundingBox);
		bool collided = objs.size() > 0;
		if (collided) {
			if (_currentArea->getAreaID() == previousAreaID) {
				_playerHeightNumber--;
				changePlayerHeight(_playerHeightNumber);
				if (!isCastle())
					setGameBit(31);

				Math::Ray ray(_position, _upVector);
				Object *collidedUp = _currentArea->checkCollisionRay(ray, _playerHeight + 3);
				if (collidedUp) {
					GeometricObject *gobj = (GeometricObject *)collidedUp;
					debugC(1, kFreescapeDebugMove, "Collided up with object id %d", gobj->getObjectID());
					executeObjectConditions(gobj, false, true, false);
				}
			}
		} else
			result = true;
	}
	checkIfStillInArea();
	_lastPosition = _position;
	debugC(1, kFreescapeDebugMove, "new player position: %f, %f, %f", _position.x(), _position.y(), _position.z());
	executeMovementConditions();
	return result;
}

void FreescapeEngine::lower() {
	if (_cellMovement) {
		lowerOnCells();
		return;
	}

	debugC(1, kFreescapeDebugMove, "playerHeightNumber: %d", _playerHeightNumber);
	if (_flyMode) {
		_moveDown = true;
		Math::Vector3d destination = _position;
		destination.y() = destination.y() - _playerSteps[_playerStepIndex];
		resolveCollisions(destination);
	} else {
		if (_playerHeightNumber == 0)
			return;

		_playerHeightNumber--;
		changePlayerHeight(_playerHeightNumber);
	}
	checkIfStillInArea();
	_lastPosition = _position;
	debugC(1, kFreescapeDebugMove, "new player position: %f, %f, %f", _position.x(), _position.y(), _position.z());
	executeMovementConditions();
}

void FreescapeEngine::checkIfStillInArea() {
	int maxPositiveDistance = 8192;
	int maxNegativeDistance	= 0;

	if (_currentArea->isOutside()) {
		maxPositiveDistance = 16384;
		maxNegativeDistance = -16384;
	}

	for (int i = 0; i < 3; i++) {
		if (_position.getValue(i) < maxNegativeDistance)
			_position.setValue(i, maxNegativeDistance);
		else if (_position.getValue(i) > maxPositiveDistance)
			_position.setValue(i, maxPositiveDistance);
	}
	if (_position.y() >= 2016)
		_position.y() = _lastPosition.y();

	// Workaround for Castle Master 2: the first area (the crypt) is indoors, but it shares
	// its area ID with the Castle Master courtyard, so it also gets the unbounded synthetic
	// floor added by Area::addFloor(). The player can then walk past the room walls and keep
	// going, ending up far outside the room. Keep them within the room instead, which is the
	// area covered by the crypt floor: 127 units, as in the original bound (MAX_COORDINATE is
	// 127 * 64 in La5d9_move_player, expressed in 1/64th of a unit).
	if (isCastleMaster2() && _currentArea->getAreaID() == _startArea) {
		float roomSize = 127.0f * 32.0f / _currentArea->getScale();
		_position.x() = CLIP(_position.x(), 0.0f, roomSize);
		_position.z() = CLIP(_position.z(), 0.0f, roomSize);
	}
}

void FreescapeEngine::updatePlayerMovement(float deltaTime) {
	if (_smoothMovement && _cellMovement && !_noClipMode)
		updatePlayerMovementOnCells(deltaTime);
	else if (_smoothMovement)
		updatePlayerMovementSmooth(deltaTime);
	else
		updatePlayerMovementClassic(deltaTime);
}

// Smooth movement goes on while the keys are held
void FreescapeEngine::updateMovementKeys() {
	if (_moveForward && !_eventManager->isActionActive(kActionMoveUp))
		_moveForward = false;
	if (_moveBackward && !_eventManager->isActionActive(kActionMoveDown))
		_moveBackward = false;
	if (_strafeLeft && !_eventManager->isActionActive(kActionMoveLeft))
		_strafeLeft = false;
	if (_strafeRight && !_eventManager->isActionActive(kActionMoveRight))
		_strafeRight = false;
}

void FreescapeEngine::updatePlayerMovementClassic(float deltaTime) {
	if (!_moveForward && !_moveBackward && !_strafeLeft && !_strafeRight)
		return;

	if (_cellMovement) {
		if (_moveForward)
			stepOnCells(_yaw, 1);
		else if (_moveBackward)
			stepOnCells(_yaw, -1);
		else
			stepOnCells(_strafeLeft ? _yaw + 90 : _yaw - 90, 1);
		_moveForward = false;
		_moveBackward = false;
		_strafeLeft = false;
		_strafeRight = false;
		return;
	}

	debugC(1, kFreescapeDebugMove, "old player position: %f, %f, %f", _position.x(), _position.y(), _position.z());
	int previousAreaID = _currentArea->getAreaID();

	Math::Vector3d stepFront;
	Math::Vector3d stepRight;

	if (_playerSteps[_playerStepIndex] > 2) {
		stepFront = _cameraFront * (float(_playerSteps[_playerStepIndex]) / 2 / _cameraFront.length());
		stepRight = _cameraRight * (float(_playerSteps[_playerStepIndex]) / 2 / _cameraRight.length());

		stepFront.x() = floor(stepFront.x()) + 0.5;
		stepFront.z() = floor(stepFront.z()) + 0.5;
	} else {
		stepFront = _cameraFront * (float(_playerSteps[_playerStepIndex]) / _cameraFront.length());
		stepRight = _cameraRight * (float(_playerSteps[_playerStepIndex]) / _cameraRight.length());

		stepFront.x() = ceil(stepFront.x());
		stepFront.z() = ceil(stepFront.z());
	}

	float positionY = _position.y();
	Math::Vector3d destination = _position;

	if (_moveForward)
		destination += stepFront;
	if (_moveBackward)
		destination -= stepFront;
	if (_strafeRight)
		destination -= stepRight;
	if (_strafeLeft)
		destination += stepRight;

	_moveForward = false;
	_moveBackward = false;
	_strafeLeft = false;
	_strafeRight = false;

	if (!_flyMode)
		destination.y() = positionY;
	resolveCollisions(destination);
	checkIfStillInArea();

	_lastPosition = _position;
	debugC(1, kFreescapeDebugMove, "new player position: %f, %f, %f", _position.x(), _position.y(), _position.z());
	//debugC(1, kFreescapeDebugMove, "player height: %f", _position.y() - areaScale * _playerHeight);
	if (_currentArea->getAreaID() == previousAreaID)
		executeMovementConditions();
	_gotoExecuted = false;
	if (!isCastle())
		clearGameBit(31);
}

void FreescapeEngine::updatePlayerMovementSmooth(float deltaTime) {
	updateMovementKeys();
	if (!_moveForward && !_moveBackward && !_strafeLeft && !_strafeRight)
		return;

	const float moveSpeed = _playerSteps[_playerStepIndex] * 5.0f;
	Math::Vector3d moveDir;

	if (_moveForward)
		moveDir += _cameraFront;
	if (_moveBackward)
		moveDir -= _cameraFront;
	if (_strafeLeft)
		moveDir += _cameraRight;
	if (_strafeRight)
		moveDir -= _cameraRight;

	if (_flyMode) {
		if (_moveUp)
			moveDir.y() += 1.0f;
		if (_moveDown)
			moveDir.y() -= 1.0f;
	}

	moveDir.normalize();
	moveDir = moveDir * moveSpeed * deltaTime;
	if (moveDir.length() > 1.0f) {
		Math::Vector3d destination = _position + moveDir;
		resolveCollisions(destination);
		checkIfStillInArea();
		_lastPosition = _position;
		executeMovementConditions();
	}
	_gotoExecuted = false;
	if (!isCastle())
		clearGameBit(31);
}

void FreescapeEngine::resolveCollisions(Math::Vector3d position) {
	if (_noClipMode) {
		_position = position;
		return;
	}

	position = clipPosition(position);
	Math::Vector3d newPosition = position;
	Math::Vector3d lastPosition = _lastPosition;

	_gotoExecuted = false;
	bool executed = runCollisionConditions(lastPosition, newPosition);

	if (_gotoExecuted) {
		_gotoExecuted = false;
		return;
	}

	newPosition = _currentArea->resolveCollisions(lastPosition, newPosition, _playerHeight);

	if (_flyMode) {
		if ((lastPosition - newPosition).length() < 1) { // Something is blocking the player
			if (!executed && !isCastle())
				setGameBit(31);
			playSound(_soundIndexCollide, false, Sound::kTypeMovement);
		}
		_position = newPosition;
		return;
	}

	bool isSteppingUp = false;
	bool isSteppingDown = false;
	bool isCollidingWithWall = false;

	// If the player has not moved, try to step up
	if ((lastPosition - newPosition).length() < 1) { // If the player has not moved
		// Try to step up
		newPosition = position;
		newPosition.y() = newPosition.y() + _stepUpDistance;

		lastPosition = _lastPosition;
		lastPosition.y() = lastPosition.y() + _stepUpDistance;

		newPosition = _currentArea->resolveCollisions(lastPosition, newPosition, _playerHeight);
		if (_lastPosition.y() < newPosition.y())
			isSteppingUp = true;

		if (!executed && !isCastle())
			setGameBit(31);

		isCollidingWithWall = true;
	}

	// Check for falling
	Math::Vector3d fallStart = newPosition;   // current standing point
	Math::Vector3d fallEnd   = fallStart;     // copy for downward probe
	fallEnd.y() = -8192;                      // probe way down below
	fallEnd = clipPosition(fallEnd);
	newPosition = _currentArea->resolveCollisions(fallStart, fallEnd, _playerHeight);
	int fallen = _lastPosition.y() - newPosition.y();

	if (fallen > _maxFallingDistance)
		startFatalFall();

	if (!_hasFallen && fallen > 0) {
		isSteppingDown = true;
		// Position in Y was changed, let's re-run effects
		runCollisionConditions(_lastPosition, newPosition);
	}

	if (isSteppingUp && (newPosition - _lastPosition).length() <= 1) {
		isCollidingWithWall = true;
		isSteppingUp = false;
	}

	if (isSteppingDown && (newPosition - _lastPosition).length() <= 1) {
		isCollidingWithWall = true;
		isSteppingDown = false;
	}

	if (isSteppingUp)  {
		//debug("Stepping up sound!");
		if (!isPlayingSound(Sound::kTypeMovement))
			playSound(_soundIndexStepUp, false, Sound::kTypeMovement);
	} else if (isSteppingDown) {
		//debug("Stepping down sound!");
		if (!isPlayingSound(Sound::kTypeMovement))
			playSound(_soundIndexStepDown, false, Sound::kTypeMovement);
	} else if (isCollidingWithWall) {
		//debug("Colliding with wall sound!");
		if (!isPlayingSound(Sound::kTypeMovement))
			playSound(_soundIndexCollide, false, Sound::kTypeMovement);
	}

	_position = newPosition;
}

void FreescapeEngine::startFatalFall() {
	_hasFallen = !_disableFalling;
	if (isDriller() || isDark()) {
		_roll = -90;
		_pitch = 0;
		_yaw = 0;
		changePlayerHeight(0);
	}
	_avoidRenderingFrames = 60 * 3;
	_endGameDelayTicks = 60 * 5;
	if (isEclipse()) // No need for an variable index, since these are special types of sound
		playSoundFx(0, true);
	else
		playSound(_soundIndexFall, false, Sound::kTypeMovement);

	if (_hasFallen)
		stopMovement();
}

void FreescapeEngine::stopMovement() {
	_moveForward = false;
	_moveBackward = false;
	_strafeLeft = false;
	_strafeRight = false;
	_moveUp = false;
	_moveDown = false;
	_eventManager->purgeKeyboardEvents();
}

bool FreescapeEngine::runCollisionConditions(Math::Vector3d const lastPosition, Math::Vector3d const newPosition) {
	bool floorExecuted = false;
	bool wallExecuted = false;

	GeometricObject *gobj = nullptr;
	Object *collided = nullptr;
	_gotoExecuted = false;

	stopAllSounds(Sound::kTypeMovement);

	Math::Ray ray(newPosition, -_upVector);
	collided = _currentArea->checkCollisionRay(ray, _playerHeight + 3);
	if (collided) {
		gobj = (GeometricObject *)collided;
		debugC(1, kFreescapeDebugMove, "Collided down with object id %d of size %f %f %f", gobj->getObjectID(), gobj->getSize().x(), gobj->getSize().y(), gobj->getSize().z());
		floorExecuted |= executeObjectConditions(gobj, false, true, false);
	}

	if (_gotoExecuted) {
		executeMovementConditions();
		return true;
	}

	Math::Vector3d direction = newPosition - lastPosition;
	direction.normalize();
	int rayLenght = 45;
	if (_currentArea->getScale() == 16)
		rayLenght = 20;
	else if (_currentArea->getScale() >= 5)
		rayLenght = MAX(5, 45 / (2 * _currentArea->getScale()));

	_gotoExecuted = false;
	for (int i = 0; i <= 4; i++) {
		Math::Vector3d rayPosition = lastPosition;
		rayPosition.y() = rayPosition.y() - _playerHeight * (i / 4.0);
		ray = Math::Ray(rayPosition, direction);
		collided = _currentArea->checkCollisionRay(ray, rayLenght);
		if (collided) {
			gobj = (GeometricObject *)collided;
			debugC(1, kFreescapeDebugMove, "Collided with object id %d of size %f %f %f", gobj->getObjectID(), gobj->getSize().x(), gobj->getSize().y(), gobj->getSize().z());
			wallExecuted |= executeObjectConditions(gobj, false, true, false);
		}
		if (_gotoExecuted) {
			executeMovementConditions();
			return true;
		}
		if (wallExecuted)
			break;
	}

	return floorExecuted || wallExecuted;
}

// A coordinate in the original's cells, for an area of this scale
int toCells(float coord, int scale) {
	return floor(coord * scale / 32 + 0.5f);
}

// A coordinate in the original's units, 64 per cell, for an area of this scale
int16 toUnits(float coord, int scale) {
	float unit = 2.0f * scale;
	return floor(coord * unit + 0.5f);
}

// An object as the original's movement code sees it, for an area of this scale
CellObject toCellObject(Object *obj, int scale) {
	CellObject cell;
	cell.id = obj->getObjectID();
	cell.type = obj->getType();
	cell.global = !(obj->_loadIndex & 0x4000);
	for (int axis = 0; axis < 3; axis++) {
		cell.origin[axis] = toCells(obj->getOrigin().getValue(axis), scale);
		// The original's sensors have no size
		cell.size[axis] = cell.type == kSensorType ? 0 : toCells(obj->getSize().getValue(axis), scale);
	}
	return cell;
}

// The objects of the area as the original's movement code sees them
void FreescapeEngine::prepareCellMovement() {
	int scale = _currentArea->getScale();
	ObjectArray objects;
	for (auto &it : *_currentArea->getObjectsByID()) {
		Object *obj = it._value;
		// The floor the other movement stands on (Area::addFloor()) is not the original's, whose ground is at 0
		if (_currentArea->hasSyntheticFloor() && obj->getObjectID() == 0)
			continue;
		bool sensor = obj->getType() == kSensorType;
		if ((obj->isGeometric() || sensor) && !obj->isInvisible() && !obj->isDestroyed())
			objects.push_back(obj);
	}
	// Area objects in file order (load indices from 0x4000), then the global ones
	Common::sort(objects.begin(), objects.end(), [](Object *a, Object *b) {
		return (a->_loadIndex ^ 0x4000) < (b->_loadIndex ^ 0x4000);
	});

	_cellMovement->_objects.clear();
	for (uint i = 0; i < objects.size(); i++)
		_cellMovement->_objects.push_back(toCellObject(objects[i], scale));

	// The original's limits, in cells: they grow with the scale of the area
	_cellMovement->_flying = _flyMode;
	_cellMovement->_body = _flyMode ? 0 : (_playerHeightNumber + 1) * scale;
	_cellMovement->_maxClimb = scale;
	_cellMovement->_maxFall = 2 * scale;
	_cellMovement->startAction();
}

// The original units are 64 per cell, where a cell is 32 / scale here
void FreescapeEngine::positionToCells(int16 position[3]) {
	for (int axis = 0; axis < 3; axis++)
		position[axis] = toUnits(_position.getValue(axis), _currentArea->getScale());
}

void FreescapeEngine::positionFromCells(const int16 position[3]) {
	float unit = 2.0f * _currentArea->getScale();
	for (int axis = 0; axis < 3; axis++)
		_position.setValue(axis, position[axis] / unit);
}

// A step along the heading, from the feet (Dark Side ZX $A6E0, Total Eclipse ZX $AB03)
void FreescapeEngine::stepOnCells(float yaw, int sign) {
	prepareCellMovement();
	int scale = _currentArea->getScale();
	int step = _playerSteps[_playerStepIndex] * scale;
	if (isDark() && !_flyMode && _playerHeightNumber == 0)
		step = (step + 1) / 2;
	// Castle Master only walks backwards, even when running (Lafe5)
	else if (isCastle() && sign < 0 && _playerStepIndex == 2)
		step = _playerSteps[1] * scale;

	int16 position[3];
	positionToCells(position);
	int16 target[3] = {position[0], position[1], position[2]};
	float angle = Math::deg2rad(yaw);
	// The original's sine table is in 64ths
	int factor[2] = {(int)floor(64 * cos(angle) + 0.5f), (int)floor(64 * sin(angle) + 0.5f)};
	for (int i = 0; i < 2; i++) {
		int distance = factor[i] * step;
		distance = distance >= 0 ? distance / 64 : -((63 - distance) / 64);
		target[2 * i] += sign * distance;
	}

	int feet = feetOnCells();
	position[1] -= feet;
	target[1] = position[1];
	debugC(1, kFreescapeDebugMove, "Cell step from %d %d %d to %d %d %d", position[0], position[1], position[2], target[0], target[1], target[2]);
	_cellMovement->move(position, target);
	debugC(1, kFreescapeDebugMove, "Cell step ended at %d %d %d, object %d%s", position[0], position[1], position[2],
		   _cellMovement->_collided, _cellMovement->_blocked ? ", blocked" : "");
	position[1] += feet;
	positionFromCells(position);
	afterCellAction();
}

// Dark Side ZX: $A602 and $A62C, Total Eclipse ZX: $AAB0
bool FreescapeEngine::riseOnCells(bool runConditions) {
	prepareCellMovement();
	int scale = _currentArea->getScale();
	int16 position[3];
	positionToCells(position);
	bool raised = false;
	if (_flyMode) {
		int16 target[3] = {position[0], position[1], position[2]};
		target[1] += _playerSteps[_playerStepIndex] * scale;
		raised = _cellMovement->move(position, target);
		positionFromCells(position);
	} else if (_playerHeightNumber < _playerHeightMaxNumber) {
		// Standing up moves like flying: in Dark Side towards where the last move ended (not in DOS), otherwise
		// straight up
		int16 height = position[1];
		const int16 *above = isDark() && !isDOS() ? _cellMovement->_target : position;
		int16 target[3] = {above[0], height, above[2]};
		target[1] += scale * 64;
		_cellMovement->_flying = true;
		_cellMovement->move(position, target);
		_cellMovement->_flying = false;
		raised = position[1] == target[1];
		if (raised) {
			_playerHeightNumber++;
			changePlayerHeight(_playerHeightNumber);
		} else
			position[1] = height;
		positionFromCells(position);
	}
	if (runConditions)
		afterCellAction();
	return raised;
}

// Dark Side ZX: $A689 and $A6AE, Total Eclipse ZX: $AA9B
void FreescapeEngine::lowerOnCells() {
	prepareCellMovement();
	if (_flyMode) {
		int16 position[3];
		positionToCells(position);
		int16 target[3] = {position[0], position[1], position[2]};
		target[1] -= _playerSteps[_playerStepIndex] * _currentArea->getScale();
		_cellMovement->move(position, target);
		positionFromCells(position);
	} else if (_playerHeightNumber > 0) {
		_playerHeightNumber--;
		changePlayerHeight(_playerHeightNumber);
	}
	afterCellAction();
}

// The feet drop onto what is below, to the middle of a cell (Total Eclipse ZX $C701, 2: $C857,
// Dark Side DOS 0x9DA0)
void FreescapeEngine::dropOnCells() {
	_cellMovement->_drop = false;
	if (_flyMode)
		return;
	prepareCellMovement();
	int16 position[3];
	positionToCells(position);
	int16 eyes[3] = {position[0], position[1], position[2]};
	int16 legs = (_cellMovement->_body - 1) * 64;
	position[1] -= legs;
	int16 feet = position[1];
	int16 target[3] = {position[0], 0, position[2]};
	_cellMovement->_flying = true;
	_cellMovement->move(position, target);
	_cellMovement->_flying = false;
	uint8 cells = _cellMovement->cellOf(feet - position[1]);
	if (!cells) {
		// Where the player was, even if the move pushed them away from a face
		for (int axis = 0; axis < 3; axis++)
			position[axis] = eyes[axis];
	} else {
		_cellMovement->_fallCells = cells;
		if (cells > _cellMovement->_maxFall && !isDark()) {
			// As at the end of a move ($C6D0)
			_pitch = 0;
			updateCamera();
			_hasFallen = true;
		}
		position[1] = ((position[1] & ~0x3F) | 0x20) + legs;
	}
	debugC(1, kFreescapeDebugMove, "Cell drop of %d cells to %d %d %d", cells, position[0], position[1], position[2]);
	positionFromCells(position);
	_lastPosition = _position;
	if (cells > _cellMovement->_maxFall && isDark())
		startFatalFall();
}

// How far below the eyes a move starts: Dark Side's feet are in the middle of the cell under the body,
// the later games' at its bottom
int FreescapeEngine::feetOnCells() {
	return _flyMode ? 0 : (_cellMovement->_body - 1) * 64 + (isDark() ? 0 : 32);
}

// The collision code and the conditions after each action (Dark Side ZX $8D4D, Total Eclipse ZX $8EF7)
void FreescapeEngine::afterCellAction() {
	_lastPosition = _position;
	reportCellMove();
	runCellConditions();
}

// A fall or a climb of the last move
void FreescapeEngine::reportCellMove() {
	if (_cellMovement->_fellTooFar && (isEclipse() || isCastle())) {
		// Not fatal there (Total Eclipse ZX $C6D0, Castle Master Lcb78): checkIfGameEnded() takes its toll
		_pitch = 0;
		updateCamera();
		_hasFallen = true;
	} else if (_cellMovement->_fellTooFar)
		startFatalFall();
	else if (_cellMovement->_fell)
		playSound(_soundIndexStepDown, false, Sound::kTypeMovement);
	else if (_cellMovement->_climbed)
		playSound(_soundIndexStepUp, false, Sound::kTypeMovement);
}

// The code of the object the player collided with, then the conditions of the area and the global ones
void FreescapeEngine::runCellConditions() {
	Object *obj = _cellMovement->_collided ? _currentArea->objectWithID(_cellMovement->_collided) : nullptr;
	if (obj && obj->isGeometric()) {
		GeometricObject *gobj = (GeometricObject *)obj;
		bool bump = _cellMovement->_blocked && (isEclipse() || (isCastle() && isDOS()));
		if (!gobj->_conditionSource.empty()) {
			executeObjectConditions(gobj, false, true, false);
			// The DOS release also bumps after code that played no sound and went nowhere (0xCFD8)
			bump = bump && isDOS() && _firstSound && !_gotoExecuted;
		} else if (_cellMovement->_blocked && !isEclipse() && !isCastle())
			setGameBit(31);
		// Total Eclipse's own code for it ($8EF4, DOS 0xCF95), Castle Master DOS's (0x93AF); smooth movement
		// does not wait for it
		int bumpSound = isCastle() ? 32 : (isDOS() ? 22 : 3);
		if (bump && _smoothMovement) {
			if (!isPlayingSound(Sound::kTypeMovement) && (!_sound || _sound->isSoundAvailable(bumpSound)))
				playSound(bumpSound, false, Sound::kTypeMovement);
		} else if (bump) {
			FCLInstruction sound(Token::SOUND);
			sound.setSource(bumpSound);
			sound.setAdditional(true);
			executeSound(sound);
		}
	}
	executeMovementConditions();
	_gotoExecuted = false;
	if (!isCastle())
		clearGameBit(31);
}

// An object that appeared crushes the player if it covers them
bool FreescapeEngine::crushedOnCells(Object *obj) {
	if (!obj->isGeometric())
		return false;
	int16 position[3];
	positionToCells(position);
	if (!_cellMovement->crushes(toCellObject(obj, _currentArea->getScale()), position))
		return false;
	debugC(1, kFreescapeDebugMove, "Object %d appeared on the player", obj->getObjectID());
	return true;
}

// Objects that appeared crush the player; in Dark Side they also push them away from their faces
// (Dark Side ZX $C714, Total Eclipse ZX $C603)
void FreescapeEngine::settleOnCells() {
	_cellMovement->_settle = false;
	prepareCellMovement();
	uint16 areaID = _currentArea->getAreaID();
	int scale = _currentArea->getScale();
	GeometricObject *touched = nullptr;
	for (uint i = 0; i < _cellMovement->_appeared.size();) {
		uint32 key = _cellMovement->_appeared[i];
		if (key >> 16 != areaID) {
			i++;
			continue;
		}
		_cellMovement->_appeared.remove_at(i);
		Object *obj = _currentArea->objectWithID(key & 0xFFFF);
		if (!obj || _playerWasCrushed || !crushedOnCells(obj))
			continue;
		// Castle Master DOS: an object at most three cells a side takes strength and runs its code (0xD37A)
		CellObject cell = toCellObject(obj, scale);
		if (isCastle() && isDOS() && cell.size[0] <= 3 * scale && cell.size[1] <= 3 * scale && cell.size[2] <= 3 * scale) {
			if (_gameStateVars[k8bitVariableShield] > 0)
				_gameStateVars[k8bitVariableShield]--;
			touched = (GeometricObject *)obj;
			continue;
		}
		_playerWasCrushed = true;
		_avoidRenderingFrames = 60 * 3;
		if (isEclipse())
			playSoundFx(2, true);
		_shootingFrames = 0;
	}
	if (touched && !_playerWasCrushed)
		executeObjectConditions(touched, false, true, false);
	if (!isDark() || _playerWasCrushed || _hasFallen)
		return;
	int16 position[3];
	positionToCells(position);
	_cellMovement->move(position, position);
	positionFromCells(position);
	_lastPosition = _position;
}

// Smooth movement under the original's rules: every frame the player makes a little of a step, and
// each step's worth of travel runs what the original runs after a step
void FreescapeEngine::updatePlayerMovementOnCells(float deltaTime) {
	updateMovementKeys();
	if (_cellStepArea != _currentArea) {
		_cellStepArea = _currentArea;
		_cellStepTravel = 0;
		_cellStepCollided = 0;
		_cellStepFace = false;
		_cellStepBlocked = false;
		_cameraHeight = _position.y();
	}
	deltaTime = MIN(deltaTime, 0.1f);

	float angle = Math::deg2rad(_yaw);
	Math::Vector3d forward(cos(angle), 0, sin(angle));
	Math::Vector3d left(-forward.z(), 0, forward.x());
	Math::Vector3d direction;
	if (_moveForward)
		direction += forward;
	if (_moveBackward)
		direction -= forward;
	if (_strafeLeft)
		direction += left;
	if (_strafeRight)
		direction -= left;

	if (direction.length() > 0.5f && !_hasFallen && !_playerWasCrushed) {
		direction.normalize();
		// As fast as the smooth movement of the other releases
		float distance = _playerSteps[_playerStepIndex] * 5.0f * deltaTime;
		int scale = _currentArea->getScale();
		prepareCellMovement();
		int16 start[3];
		positionToCells(start);
		start[1] -= feetOnCells();

		// The whole move, or else along one axis, as the player slides along what stops them
		Math::Vector3d goals[3] = {_position + direction * distance, _position, _position};
		goals[1].x() = goals[0].x();
		goals[2].z() = goals[0].z();
		int16 end[3];
		tryCellMove(goals[0], end);
		uint16 collided = _cellMovement->_collided;
		bool blocked = _cellMovement->_blocked;
		int chosen = 0;
		if (blocked && !_cellMovement->_climbed && !_cellMovement->_fell && !_cellMovement->_fellTooFar) {
			float best = (end[0] - start[0]) * direction.x() + (end[2] - start[2]) * direction.z();
			for (int i = 1; i < 3; i++) {
				tryCellMove(goals[i], end);
				float progress = (end[0] - start[0]) * direction.x() + (end[2] - start[2]) * direction.z();
				if (progress > best + 0.5f) {
					best = progress;
					chosen = i;
				}
			}
			// The chosen move again, as the one that falls, climbs and collides
			tryCellMove(goals[chosen], end);
		}

		// The player keeps what is finer than the original's units where the move got there
		for (int axis = 0; axis < 3; axis += 2) {
			float goal = goals[chosen].getValue(axis);
			_position.setValue(axis, end[axis] == toUnits(goal, scale) ? goal : end[axis] / (2.0f * scale));
		}
		if (end[1] != start[1])
			_position.y() = (end[1] + feetOnCells()) / (2.0f * scale);
		_lastPosition = _position;
		reportCellMove();

		// The end of the step runs the code of the last face met, else of the last object under the player
		if (blocked) {
			_cellStepCollided = collided;
			_cellStepFace = true;
			_cellStepBlocked = !chosen;
		} else if (!_cellStepFace && collided)
			_cellStepCollided = collided;
		_cellStepTravel += distance * 2 * scale;
		int step = _playerSteps[_playerStepIndex] * scale;
		if (_cellStepTravel >= step) {
			_cellStepTravel -= step;
			endCellStep();
		}
	} else if (_cellStepTravel > 0) {
		_cellStepTravel = 0;
		endCellStep();
	}

	// The eyes follow climbs, falls and changes of posture
	_cameraHeight += (_position.y() - _cameraHeight) * (1.0f - exp(-deltaTime / 0.06f));
}

// A move from the feet towards goal under the original's rules, which leaves the player where they are
void FreescapeEngine::tryCellMove(const Math::Vector3d &goal, int16 end[3]) {
	int scale = _currentArea->getScale();
	positionToCells(end);
	end[1] -= feetOnCells();
	int16 target[3] = {toUnits(goal.x(), scale), end[1], toUnits(goal.z(), scale)};
	_cellMovement->startAction();
	_cellMovement->move(end, target);
}

// The end of a step, smoothly made: the conditions run with the object it collided with
void FreescapeEngine::endCellStep() {
	debugC(1, kFreescapeDebugMove, "Smooth step ended at %f %f %f, object %d%s", _position.x(), _position.y(), _position.z(),
		   _cellStepCollided, _cellStepBlocked ? ", blocked" : "");
	_cellMovement->_collided = _cellStepCollided;
	_cellMovement->_blocked = _cellStepBlocked;
	_cellStepCollided = 0;
	_cellStepFace = false;
	_cellStepBlocked = false;
	runCellConditions();
}

} // namespace Freescape
