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
		// The original stands the player in the middle of the entrance cell
		float halfCell = 16.0f / scale;
		_position.x() += halfCell;
		_position.z() += halfCell;
		if (_flyMode)
			_position.y() = entrance->getOrigin().y() + halfCell;
		else // The eyes are in the middle of the top cell of the body, which _playerHeight rounds down
			_position.y() = entrance->getOrigin().y() + 32 * (_playerHeightNumber + 1) - halfCell;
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

	Common::Point center(_viewArea.left + _viewArea.width() / 2, _viewArea.top + _viewArea.height() / 2);
	float ndcX = (2.0f * (_crossairPosition.x - _viewArea.left) / _viewArea.width()) - 1.0f;
	float ndcY = 1.0f - (2.0f * (_crossairPosition.y - _viewArea.top) / _viewArea.height());

	float fovHorizontalRad = (float)(75.0f * M_PI / 180.0f);
	float aspectRatio = 1.6f;
	float fovVerticalRad = 2.0f * atan(tan(fovHorizontalRad / 2.0f) / aspectRatio);

	float angleOffsetX = atan(ndcX * tan(fovHorizontalRad / 2.0f)) * 180.0f / M_PI;
	float angleOffsetY = atan(ndcY * tan(fovVerticalRad / 2.0f)) * 180.0f / M_PI;

	Math::Vector3d direction = directionToVector(_pitch + angleOffsetY, _yaw - angleOffsetX, false);
	Math::Ray ray(_position, direction);
	// Use a wide ray to find the object under the pointer. The original code
	// (Lb607_find_object_under_pointer) works in screen-space projected
	// coordinates, so it finds objects regardless of their 3D thickness.
	// The manhattan distance check below handles reachability.
	Object *interacted = _currentArea->checkCollisionRay(ray, 8000.0 / _currentArea->getScale());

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
	Math::Ray ray(_position, direction);
	// Lines have no width: as in the picture the original picks from, they are hit within half a pixel
	float lineTolerance = 0.5f * tan(fovHorizontalRad / 2.0f) / (_viewArea.width() / 2.0f);
	// Original shooting picks from rendered faces, so fully transparent geometry does not catch shots.
	return _currentArea->checkCollisionRay(ray, 8192, true, lineTolerance);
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
	if (_smoothMovement)
		updatePlayerMovementSmooth(deltaTime);
	else
		updatePlayerMovementClassic(deltaTime);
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
	if (_moveForward && !_eventManager->isActionActive(kActionMoveUp))
		_moveForward = false;
	if (_moveBackward && !_eventManager->isActionActive(kActionMoveDown))
		_moveBackward = false;
	if (_strafeLeft && !_eventManager->isActionActive(kActionMoveLeft))
		_strafeLeft = false;
	if (_strafeRight && !_eventManager->isActionActive(kActionMoveRight))
		_strafeRight = false;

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

// The objects of the area as the original's movement code sees them
void FreescapeEngine::prepareCellMovement() {
	int scale = _currentArea->getScale();
	ObjectArray objects;
	for (auto &it : *_currentArea->getObjectsByID()) {
		Object *obj = it._value;
		bool sensor = obj->getType() == kSensorType;
		if ((obj->isGeometric() || sensor) && !obj->isInvisible() && !obj->isDestroyed())
			objects.push_back(obj);
	}
	// Area objects in file order (load indices from 0x4000), then the global ones
	Common::sort(objects.begin(), objects.end(), [](Object *a, Object *b) {
		return (a->_loadIndex ^ 0x4000) < (b->_loadIndex ^ 0x4000);
	});

	_cellMovement->_objects.clear();
	for (uint i = 0; i < objects.size(); i++) {
		CellObject obj;
		obj.id = objects[i]->getObjectID();
		obj.type = objects[i]->getType();
		obj.global = !(objects[i]->_loadIndex & 0x4000);
		for (int axis = 0; axis < 3; axis++) {
			obj.origin[axis] = (int)floor(objects[i]->getOrigin().getValue(axis) * scale / 32 + 0.5f);
			// The original's sensors have no size, the one here is only to see and shoot them
			obj.size[axis] = obj.type == kSensorType ? 0 : (int)floor(objects[i]->getSize().getValue(axis) * scale / 32 + 0.5f);
		}
		_cellMovement->_objects.push_back(obj);
	}

	// The original's limits, in cells: they grow with the scale of the area
	_cellMovement->_flying = _flyMode;
	_cellMovement->_body = _flyMode ? 0 : (_playerHeightNumber + 1) * scale;
	_cellMovement->_maxClimb = scale;
	_cellMovement->_maxFall = 2 * scale;
	_cellMovement->startAction();
}

// The original units are 64 per cell, where a cell is 32 / scale here
void FreescapeEngine::positionToCells(int16 position[3]) {
	float unit = 2.0f * _currentArea->getScale();
	for (int axis = 0; axis < 3; axis++)
		position[axis] = (int16)floor(_position.getValue(axis) * unit + 0.5f);
}

void FreescapeEngine::positionFromCells(const int16 position[3]) {
	float unit = 2.0f * _currentArea->getScale();
	for (int axis = 0; axis < 3; axis++)
		_position.setValue(axis, position[axis] / unit);
}

// A step as the original takes it (Dark Side ZX: $A6E0, Total Eclipse ZX: $AB03): along the heading,
// at the height of the feet
void FreescapeEngine::stepOnCells(float yaw, int sign) {
	prepareCellMovement();
	int scale = _currentArea->getScale();
	int step = _playerSteps[_playerStepIndex] * scale;
	if (isDark() && !_flyMode && _playerHeightNumber == 0)
		step = (step + 1) / 2;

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

	// Dark Side's feet are in the middle of the cell under the body, Total Eclipse's at its bottom
	int feet = _flyMode ? 0 : (_cellMovement->_body - 1) * 64 + (isEclipse() ? 32 : 0);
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
		int16 target[3] = {position[0], (int16)(position[1] + _playerSteps[_playerStepIndex] * scale), position[2]};
		raised = _cellMovement->move(position, target);
		positionFromCells(position);
	} else if (_playerHeightNumber < _playerHeightMaxNumber) {
		// Standing up moves like flying: in Dark Side towards where the last move ended, in Total Eclipse up
		int16 height = position[1];
		const int16 *above = isEclipse() ? position : _cellMovement->_target;
		int16 target[3] = {above[0], (int16)(height + scale * 64), above[2]};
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
		int16 target[3] = {position[0], (int16)(position[1] - _playerSteps[_playerStepIndex] * _currentArea->getScale()), position[2]};
		_cellMovement->move(position, target);
		positionFromCells(position);
	} else if (_playerHeightNumber > 0) {
		_playerHeightNumber--;
		changePlayerHeight(_playerHeightNumber);
	}
	afterCellAction();
}

// Total Eclipse ZX $C701 (Total Eclipse 2: $C857): the feet drop straight down onto what is below, and
// land in the middle of a cell when they fall one or more
void FreescapeEngine::dropOnCells() {
	_cellMovement->_drop = false;
	if (_flyMode)
		return;
	prepareCellMovement();
	int16 position[3];
	positionToCells(position);
	int16 eyes = position[1];
	int16 legs = (_cellMovement->_body - 1) * 64;
	position[1] -= legs;
	int16 start = position[1];
	int16 target[3] = {position[0], 0, position[2]};
	_cellMovement->_flying = true;
	_cellMovement->move(position, target);
	_cellMovement->_flying = false;
	uint8 cells = (uint16)((start - position[1]) * 4) >> 8;
	if (!cells) {
		position[1] = eyes;
	} else {
		if ((int8)(_cellMovement->_maxFall - cells) < 0) {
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
}

// After each action (Dark Side ZX: $8D4D, Total Eclipse ZX: $8EF7): the collision code of the object
// found by the move, then the area and global conditions
void FreescapeEngine::afterCellAction() {
	_lastPosition = _position;
	if (_cellMovement->_fellTooFar && isEclipse()) {
		// Total Eclipse ZX $C6D0: the fall only flashes the view, and checkIfGameEnded() takes its
		// toll on the shield right away
		_pitch = 0;
		updateCamera();
		_hasFallen = true;
	} else if (_cellMovement->_fellTooFar)
		startFatalFall();
	else if (_cellMovement->_fell)
		playSound(_soundIndexStepDown, false, Sound::kTypeMovement);
	else if (_cellMovement->_climbed)
		playSound(_soundIndexStepUp, false, Sound::kTypeMovement);

	Object *obj = _cellMovement->_collided ? _currentArea->objectWithID(_cellMovement->_collided) : nullptr;
	if (obj && obj->isGeometric()) {
		GeometricObject *gobj = (GeometricObject *)obj;
		if (!gobj->_conditionSource.empty())
			executeObjectConditions(gobj, false, true, false);
		else if (_cellMovement->_blocked && isEclipse()) {
			// Total Eclipse's own code for it ($8EF4)
			FCLInstruction sound(Token::SOUND);
			sound.setSource(3);
			sound.setAdditional(true);
			executeSound(sound);
		} else if (_cellMovement->_blocked && !isCastle())
			setGameBit(31);
	}
	executeMovementConditions();
	_gotoExecuted = false;
	if (!isCastle())
		clearGameBit(31);
}

// Dark Side ZX $C759: an object that appeared crushes the player when it covers the cells they
// stand in, from their feet up to their eyes
bool FreescapeEngine::crushedOnCells(Object *obj) {
	if (!obj->isGeometric())
		return false;
	int scale = _currentArea->getScale();
	int16 position[3];
	positionToCells(position);
	int body = _flyMode ? 0 : (_playerHeightNumber + 1) * scale;
	int eyes = _cellMovement->cellOf(position[1]);
	int feet = body ? eyes - (body - 1) : eyes;
	for (int axis = 0; axis < 3; axis++) {
		int origin = (int)floor(obj->getOrigin().getValue(axis) * scale / 32 + 0.5f);
		int size = (int)floor(obj->getSize().getValue(axis) * scale / 32 + 0.5f);
		if (axis == 1) {
			if (origin > eyes || origin + size - 1 < feet)
				return false;
		} else {
			int cell = _cellMovement->cellOf(position[axis]);
			if (cell < origin || cell >= origin + size)
				return false;
		}
	}
	debugC(1, kFreescapeDebugMove, "Object %d appeared on the player", obj->getObjectID());
	return true;
}

// Dark Side ZX $C714: after objects appeared, those of the current area can crush the player,
// who otherwise moves to where they already are. That move starts from the eyes, so the original
// checks the cells above them too.
void FreescapeEngine::settleOnCells() {
	_cellMovement->_settle = false;
	uint16 areaID = _currentArea->getAreaID();
	for (uint i = 0; i < _cellMovement->_appeared.size();) {
		uint32 key = _cellMovement->_appeared[i];
		if (key >> 16 != areaID) {
			i++;
			continue;
		}
		_cellMovement->_appeared.remove_at(i);
		Object *obj = _currentArea->objectWithID(key & 0xFFFF);
		if (obj && !_playerWasCrushed && crushedOnCells(obj)) {
			_playerWasCrushed = true;
			_avoidRenderingFrames = 60 * 3;
			_shootingFrames = 0;
		}
	}
	if (_playerWasCrushed || _hasFallen)
		return;
	prepareCellMovement();
	int16 position[3];
	positionToCells(position);
	_cellMovement->move(position, position);
	positionFromCells(position);
	_lastPosition = _position;
}

} // namespace Freescape
