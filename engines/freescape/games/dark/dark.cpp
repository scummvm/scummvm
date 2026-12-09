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
#include "backends/keymapper/action.h"
#include "backends/keymapper/keymap.h"
#include "backends/keymapper/standard-actions.h"
#include "common/file.h"
#include "common/translation.h"

#include "freescape/freescape.h"
#include "freescape/games/dark/dark.h"
#include "freescape/language/variables.h"
#include "freescape/objects/global.h"
#include "freescape/wb.h"
#include "freescape/objects/connections.h"

namespace Freescape {

DarkEngine::DarkEngine(OSystem *syst, const ADGameDescription *gd) : FreescapeEngine(syst, gd) {
	_playerC64Sfx = nullptr;
	_playerMusic = nullptr;
	_c64UseSFX = false;
	_c64CompassInitialized = false;
	_c64CompassPosition = 0;

	// These sounds can be overriden by the class of each platform
	_soundIndexShoot = 1;
	_soundIndexCollide = -1;
	_soundIndexStepDown = 3;
	_soundIndexStepUp = 4;
	_soundIndexMenu = -1;
	_soundIndexStart = 9;
	_soundIndexAreaChange = 5;
	_soundIndexHit = 2;
	_soundIndexFall = 14;
	_soundIndexRestoreECD = 19;
	_soundIndexDestroyECD = -1;

	_soundIndexNoShield = 20;
	_soundIndexNoEnergy = 20;
	_soundIndexFallen = 20;
	_soundIndexTimeout = 20;
	_soundIndexForceEndGame = 20;
	_soundIndexCrushed = 20;
	_soundIndexMissionComplete = -1;

	if (isDOS())
		initDOS();
	else if (isSpectrum())
		initZX();
	else if (isC64())
		initC64();
	else if (isCPC())
		initCPC();
	else if (isAmiga() || isAtariST())
		initAmigaAtari();

	_playerHeightNumber = 1;
	_playerHeightMaxNumber = 1;

	_playerWidth = 12;
	_playerDepth = 32;
	_stepUpDistance = 64;
	_lastTenSeconds = -1;
	_lastSecond = -1;
	_zxTicks = 0;
	_timeLimitSteps = 0;
	_timeLimitPhase = 2;
	_flightSeconds = 0;
	_areaTimerEvent = false;

	_angleRotations.push_back(5);
	_angleRotations.push_back(10);
	_angleRotations.push_back(15);
	_angleRotations.push_back(30);
	_angleRotations.push_back(45);
	_angleRotations.push_back(90);

	_initialEnergy = 11;
	_initialShield = 15;

	_jetFuelSeconds = _initialEnergy * 6;
	_amigaCompassPitchMarker = nullptr;
	_amigaCompassYawPhaseInitialized = false;
	_amigaCompassYawPhase = 0;
	_amigaCompassYawLastUpdateTick = -1;
	_jetpackIndicatorStateInitialized = false;
	_jetpackIndicatorLastFlyMode = false;
	_jetpackIndicatorTransitionFrame = 0;
	_jetpackIndicatorTransitionDirection = 0;
	_jetpackIndicatorNextFrameMillis = 0;
	_cpcActionIndicatorUntilMillis = 0;
}

DarkEngine::~DarkEngine() {
	if (_sound != _playerC64Sfx)
		delete _playerC64Sfx;
	delete _playerMusic;

	for (auto &indicator : _cpcIndicators) {
		indicator->free();
		delete indicator;
	}
	for (auto &indicator : _cpcJetpackIndicators) {
		indicator->free();
		delete indicator;
	}
	for (auto &indicator : _cpcActionIndicators) {
		indicator->free();
		delete indicator;
	}
	for (auto &frame : _c64ModeFrames) {
		frame->free();
		delete frame;
	}
	for (auto &indicator : _indicatorsIndexed) {
		indicator->free();
		delete indicator;
	}
}

void DarkEngine::addECDs(Area *area) {
	if (!area->entranceWithID(255))
		return;

	GlobalStructure *rs = (GlobalStructure *)area->entranceWithID(255);
	debugC(1, kFreescapeDebugParser, "ECD positions:");
	for (uint i = 0; i < rs->_structure.size(); i = i + 3) {
		int x = 32 * rs->_structure[i];
		int y = 32 * rs->_structure[i + 1];
		int z = 32 * rs->_structure[i + 2];

		debugC(1, kFreescapeDebugParser, "%d %d %d", x, y, z);
		if (x == 0 && y == 0 && z == 0) {
			debugC(1, kFreescapeDebugParser, "Skiping ECD zero position");
			continue;
		}
		addECD(area, Math::Vector3d(x, y, z), i / 3);
	}
}

void DarkEngine::addWalls(Area *area) {
	if (!area->entranceWithID(254))
		return;

	AreaConnections *cons = (AreaConnections *)area->entranceWithID(254);
	debugC(1, kFreescapeDebugParser, "Adding walls for area %d:", area->getAreaID());
	int id = 240;
	for (uint i = 1; i < cons->_connections.size(); i = i + 2) {
		int target = cons->_connections[i];
		debugC(1, kFreescapeDebugParser, "Connection to %d using id: %d", target, id);
		if (target > 0) {
			area->addObjectFromArea(id, _areaMap[255]);
			GeometricObject *gobj = (GeometricObject *)area->objectWithID(id);
			assert(gobj);
			assert((*(gobj->_condition[0]._thenInstructions))[0].getType() == Token::Type::GOTO);
			assert((*(gobj->_condition[0]._thenInstructions))[0]._destination == 0);
			(*(gobj->_condition[0]._thenInstructions))[0].setSource(target);
		} else
			area->addObjectFromArea(id + 1, _areaMap[255]);

		id = id + 2;
	}
}

void DarkEngine::addECD(Area *area, const Math::Vector3d position, int index) {
	GeometricObject *obj = nullptr;
	Math::Vector3d origin = position;

	int16 id = 227 + index * 6;
	int heightLastObject = 0;
	for (int i = 0; i < 4; i++) {
		debugC(1, kFreescapeDebugParser, "Adding object %d to room structure", id);
		obj = (GeometricObject *)_areaMap[255]->objectWithID(id);
		assert(obj);
		// Set position for object
		origin.setValue(0, origin.x());
		origin.setValue(1, origin.y() + heightLastObject);
		origin.setValue(2, origin.z());

		obj = (GeometricObject *)obj->duplicate();
		obj->setOrigin(origin);
		obj->makeVisible();
		area->addObject(obj);

		heightLastObject = obj->getSize().y();
		id--;
	}
}

void DarkEngine::restoreECD(Area &area, int index) {
	Object *obj = nullptr;
	int16 id = 227 + index * 6;
	for (int i = 0; i < 4; i++) {
		debugC(1, kFreescapeDebugParser, "Restoring object %d to from ECD %d", id, index);
		obj = (GeometricObject *)area.objectWithID(id);
		assert(obj);
		obj->restore();
		obj->makeVisible();
		id--;
	}
}

bool DarkEngine::checkECD(uint16 areaID, int index) {
	Area *area = _areaMap[areaID];
	assert(area != nullptr);
	int16 id = 227 + index * 6 - 2;
	debugC(1, kFreescapeDebugParser, "Checking object %d to from ECD %d", id, index);
	Object *obj = (GeometricObject *)area->objectWithID(id);
	assert(obj != nullptr);
	debugC(1, kFreescapeDebugParser, "Result: %d", !obj->isDestroyed());
	return !obj->isDestroyed();
}

void DarkEngine::initKeymaps(Common::Keymap *engineKeyMap, Common::Keymap *infoScreenKeyMap, const char *target) {
	FreescapeEngine::initKeymaps(engineKeyMap, infoScreenKeyMap, target);
	Common::Action *act;

	act = new Common::Action("SAVE", _("Save game"));
	act->setCustomEngineActionEvent(kActionSave);
	act->addDefaultInputMapping("s");
	infoScreenKeyMap->addAction(act);

	act = new Common::Action("LOAD", _("Load game"));
	act->setCustomEngineActionEvent(kActionLoad);
	act->addDefaultInputMapping("l");
	infoScreenKeyMap->addAction(act);

	act = new Common::Action("QUIT", _("Quit game"));
	act->setCustomEngineActionEvent(kActionEscape);
	if (isSpectrum())
		act->addDefaultInputMapping("1");
	else
		act->addDefaultInputMapping("ESCAPE");

	infoScreenKeyMap->addAction(act);

	if (!(isAmiga() || isAtariST())) {
		act = new Common::Action("TOGGLESOUND", _("Toggle sound"));
		act->setCustomEngineActionEvent(kActionToggleSound);
		act->addDefaultInputMapping("t");
		infoScreenKeyMap->addAction(act);
	}

	act = new Common::Action("ROTL", _("Rotate left"));
	act->setCustomEngineActionEvent(kActionRotateLeft);
	act->addDefaultInputMapping("q");
	engineKeyMap->addAction(act);

	act = new Common::Action("ROTR", _("Rotate right"));
	act->setCustomEngineActionEvent(kActionRotateRight);
	act->addDefaultInputMapping("w");
	engineKeyMap->addAction(act);

	act = new Common::Action("ROLL_LEFT", _("Roll left"));
	act->setCustomEngineActionEvent(kActionRollLeft);
	act->addDefaultInputMapping("n");
	engineKeyMap->addAction(act);

	act = new Common::Action("ROLL_RIGHT", _("Roll right"));
	act->setCustomEngineActionEvent(kActionRollRight);
	act->addDefaultInputMapping("m");
	engineKeyMap->addAction(act);

	// I18N: Illustrates the angle at which you turn left or right.
	act = new Common::Action("INCANGLE", _("Increase turn angle"));
	act->setCustomEngineActionEvent(kActionIncreaseAngle);
	act->addDefaultInputMapping("a");
	engineKeyMap->addAction(act);

	act = new Common::Action("DECANGLE", _("Decrease turn angle"));
	act->setCustomEngineActionEvent(kActionDecreaseAngle);
	act->addDefaultInputMapping("z");
	engineKeyMap->addAction(act);

	// I18N: STEP SIZE: Measures the size of one movement in the direction you are facing (1-250 standard distance units (SDUs))
	act = new Common::Action("INCSTEPSIZE", _("Increase step size"));
	act->setCustomEngineActionEvent(kActionIncreaseStepSize);
	act->addDefaultInputMapping("s");
	engineKeyMap->addAction(act);

	// I18N: STEP SIZE: Measures the size of one movement in the direction you are facing (1-250 standard distance units (SDUs))
	act = new Common::Action("DECSTEPSIZE", _("Decrease step size"));
	act->setCustomEngineActionEvent(kActionDecreaseStepSize);
	act->addDefaultInputMapping("x");
	engineKeyMap->addAction(act);

	act = new Common::Action("RISE", _("Rise / Fly up"));
	act->setCustomEngineActionEvent(kActionRiseOrFlyUp);
	act->addDefaultInputMapping("JOY_B");
	act->addDefaultInputMapping("r");
	engineKeyMap->addAction(act);

	act = new Common::Action("LOWER", _("Lower / Fly down"));
	act->setCustomEngineActionEvent(kActionLowerOrFlyDown);
	act->addDefaultInputMapping("JOY_Y");
	act->addDefaultInputMapping("f");
	engineKeyMap->addAction(act);

	act = new Common::Action("JETPACK", _("Enable / Disable jetpack"));
	act->setCustomEngineActionEvent(kActionToggleFlyMode);
	act->addDefaultInputMapping("JOY_LEFT_SHOULDER");
	act->addDefaultInputMapping("JOY_RIGHT_SHOULDER");
	act->addDefaultInputMapping("j");
	engineKeyMap->addAction(act);
}

void DarkEngine::initGameState() {
	FreescapeEngine::initGameState();
	_gameStateVars[k8bitVariableEnergy] = _initialEnergy;
	_gameStateVars[k8bitVariableShield] = _initialShield;
	_gameStateVars[kVariableActiveECDs] = 100;

	_playerHeightNumber = 1;
	_exploredAreas[_startArea] = true;

	_endArea = 1;
	_endEntrance = 26;
	// Set when the failed ending starts; a stale value from the last game breaks the next one
	_ticksFromEnd = 0;

	int seconds, minutes, hours;
	getTimeFromCountdown(seconds, minutes, hours);
	_lastMinute = minutes;
	_lastTenSeconds = seconds / 10;

	_angleRotationIndex = 0;
	_playerStepIndex = 6;
	if (isSpectrum()) {
		_zxTicks = 0;
		_timeLimitSteps = 0;
		_timeLimitPhase = 2;
		_flightSeconds = 0;
		_areaTimerEvent = false;
	}
	_amigaCompassYawPhaseInitialized = false;
	_amigaCompassYawPhase = 0;
	_amigaCompassYawLastUpdateTick = -1;
	_jetpackIndicatorStateInitialized = false;
	_jetpackIndicatorTransitionDirection = 0;

	// Start background music
	if (isAmiga() && !_musicData.empty()) {
		Audio::AudioStream *musicStream = makeWallyBebenStream(
			_musicData.data(), _musicData.size(), 1);
		if (musicStream) {
			_mixer->stopHandle(_musicHandle);
			_mixer->playStream(Audio::Mixer::kMusicSoundType,
				&_musicHandle, musicStream);
		}
	}

	if ((isC64() || isAtariST() || isDOS()) && _playerMusic)
		_playerMusic->startMusic();
}

void DarkEngine::loadAssets() {
	FreescapeEngine::loadAssets();

	for (auto &it : _areaMap) {
		addWalls(it._value);
		addECDs(it._value);
		if (it._value->getAreaID() != 255)
			addSkanner(it._value);
	}

	_timeoutMessage = _messagesList[14];
	_noShieldMessage = _messagesList[15];
	_noEnergyMessage = _messagesList[16];
	_fallenMessage = _messagesList[17];
	_crushedMessage = _messagesList[10];
	_forceEndGameMessage = _messagesList[18];
}

bool DarkEngine::tryDestroyECDFullGame(int index) {
	switch (_currentArea->getAreaID()) {
		case 1:
			assert(index == 0);
			return true;

		case 4:
			assert(index == 0);
			return !(checkECD(1, 0) && checkECD(10, 0));

		case 5:
			assert(index == 0);
			return !(checkECD(12, 0) && checkECD(12, 1)); // Check both

		case 8:
			assert(index <= 1);
			if (index == 0)
				return !(checkECD(18, 0) && checkECD(10, 0)); // Check both
			else if (index == 1)
				return true;
			break;

		case 10:
			assert(index <= 2);
			if (index == 0)
				return !(checkECD(4, 0) && checkECD(18, 1));
			else if (index == 1) {
				int connections = 0;
				connections += checkECD(16, 0);
				connections += checkECD(8, 0);
				connections += checkECD(11, 0);
				return connections <= 1;
			} else if (index == 2)
				return true;
			break;

		case 11:
			assert(index <= 1);
			if (index == 0)
				return true;
			else if (index == 1)
				return !(checkECD(10, 0) && checkECD(12, 0)); // TODO: verify
			break;

		case 12:
			assert(index <= 2);
			if (index == 0)
				return !(checkECD(5, 0) && checkECD(11, 1)); // Check last one
			else if (index == 1)
				return !(checkECD(5, 0) && checkECD(13, 0)); // Check both
			else if (index == 2)
				return true;
			else
				assert(false);

			break;

		case 13:
			assert(index <= 1);
			if (index == 0)
				return !(checkECD(13, 1) && checkECD(12, 1));
			else if (index == 1)
				return true;
			else
				assert(false);
			break;

		case 14:
			if (index == 0)
				return true;
			else if (index == 1)
				return !(checkECD(14, 0) && checkECD(14, 2));
			else if (index == 2)
				return !(checkECD(14, 1) && checkECD(18, 0));
			else
				assert(false);
			break;
		case 16:
			assert(index <= 1);
			if (index == 0)
				return !(checkECD(10, 1) && checkECD(18, 0));
			else if (index == 1)
				return !(checkECD(10, 2) && checkECD(18, 1));
			else
				assert(false);
			break;

		case 17:
			assert(index <= 2);
			if (index == 0)
				return !(checkECD(12, 2) && checkECD(18, 1));
			else if (index == 1)
				return true;
			else if (index == 2)
				return !(checkECD(17, 1) && checkECD(18, 1));
			else
				assert(0);
			break;

		case 18:
			assert(index <= 1);
			if (index == 0) {
				int connections = 0;
				connections += checkECD(16, 0);
				connections += checkECD(8, 1);
				connections += checkECD(14, 2);
				return connections <= 1;
			} else if (index == 1) {
				int connections = 0;
				connections += checkECD(10, 0);
				connections += checkECD(16, 1);
				connections += checkECD(17, 0);
				connections += checkECD(17, 2);
				return connections <= 1;
			} else
				assert(false);
		default:
			break;

	}
	error("Not implemented");
}

bool DarkEngine::tryDestroyECD(int index) {
	if (isDemo()) {
		if (index == 0) {
			return false;
		}
		return true;
	} else {
		return tryDestroyECDFullGame(index);
	}
	return true; // Unreachable

}

void DarkEngine::addSkanner(Area *area) {
	debugC(1, kFreescapeDebugParser, "Adding skanner to room %d", area->getAreaID());
	int16 id = 0;
	if (isAmiga() || isAtariST()) {
		id = 251;
		debugC(1, kFreescapeDebugParser, "Adding group %d", id);
		area->addGroupFromArea(id, _areaMap[255]);
	} else {
		Object *obj = nullptr;
		id = 248;
		// If first object is already added, do not re-add any
		if (area->objectWithID(id) != nullptr)
			return;

		debugC(1, kFreescapeDebugParser, "Adding object %d to room structure", id);
		obj = _areaMap[255]->objectWithID(id);
		assert(obj);
		obj = obj->duplicate();
		obj->makeInvisible();
		area->addObject(obj);

		id = 249;
		debugC(1, kFreescapeDebugParser, "Adding object %d to room structure", id);
		obj = _areaMap[255]->objectWithID(id);
		assert(obj);
		obj = obj->duplicate();
		obj->makeInvisible();
		area->addObject(obj);

		id = 250;
		debugC(1, kFreescapeDebugParser, "Adding object %d to room structure", id);
		obj = _areaMap[255]->objectWithID(id);
		assert(obj);
		obj = obj->duplicate();
		obj->makeInvisible();
		area->addObject(obj);
	}
}

bool DarkEngine::checkIfGameEnded() {
	if (_gameStateControl == kFreescapeGameStatePlaying) {
		FreescapeEngine::checkIfGameEnded();

		// If the game state changed to game over, then the player failed
		if (_gameStateControl == kFreescapeGameStateEnd) {
			_gameStateVars[kVariableDarkEnding] = kDarkEndingEvathDestroyed;
		}
	}

	if (_gameStateVars[kVariableDarkECD] > 0) {
		int index = _gameStateVars[kVariableDarkECD] - 1;
		bool destroyed = tryDestroyECD(index);

		waitInLoop(10);

		if (destroyed) {
			_gameStateVars[kVariableActiveECDs] -= 4;
			_gameStateVars[k8bitVariableScore] += 52750;
			insertTemporaryMessage(_messagesList[2], _countdown - 2);
		} else {
			restoreECD(*_currentArea, index);
			insertTemporaryMessage(_messagesList[1], _countdown - 2);
			stopAllSounds(Sound::kTypeMovement);
			playSound(_soundIndexRestoreECD, false);
		}
		_gameStateVars[kVariableDarkECD] = 0;

		if (_gameStateVars[kVariableActiveECDs] == 0) {
			_gameStateControl = kFreescapeGameStateEnd;
			_gameStateVars[kVariableDarkEnding] = kDarkEndingECDsDestroyed;
		}
	}
	return false;
}

bool DarkEngine::triggerWinCondition() {
	_gameStateVars[kVariableActiveECDs] = 0;
	_gameStateVars[kVariableDarkECD] = 0;
	_gameStateVars[kVariableDarkEnding] = kDarkEndingECDsDestroyed;
	_ticksFromEnd = 0;
	_endGameDelayTicks = 0;
	_endGameKeyPressed = false;
	_endGamePlayerEndArea = false;
	_gameStateControl = kFreescapeGameStateEnd;
	return true;
}

void DarkEngine::endGame() {
	FreescapeEngine::endGame();

	if (!_endGamePlayerEndArea)
		return;

	if (_gameStateControl == kFreescapeGameStateEnd) {

		if (_gameStateVars[kVariableDarkEnding] == kDarkEndingECDsDestroyed) {
			insertTemporaryMessage(_messagesList[19], INT_MIN);
			executeLocalGlobalConditions(false, true, false);
			_currentArea->_colorRemaps.clear();
			_gfx->setColorRemaps(&_currentArea->_colorRemaps);
			_gameStateVars[kVariableDarkEnding] = 0;
		} else if (_gameStateVars[kVariableDarkEnding] == kDarkEndingEvathDestroyed) {
			if (!_ticksFromEnd)
				_ticksFromEnd = _ticks;
			else if ((_ticks - _ticksFromEnd) / 15 >= 15) {
				if (_gameStateVars[kVariableDarkEnding]) {
					executeLocalGlobalConditions(false, true, false);
					if (_gameStateVars[kVariableDarkEnding] == kDarkEndingEvathDestroyed)
						insertTemporaryMessage(_messagesList[22], INT_MIN);

					_currentArea->_colorRemaps.clear();
					_gfx->setColorRemaps(&_currentArea->_colorRemaps);
					_gameStateVars[kVariableDarkEnding] = 0;
				}
			}
		}
	}

	if (_endGameKeyPressed && _gameStateVars[kVariableDarkEnding] == 0) {
		_gameStateControl = kFreescapeGameStateRestart;
	}
	_endGameKeyPressed = false;
}

// Dark Side ZX $9F66: past the edge of an area, the player appears in the next one a cell and a
// half from the opposite edge. Crossing to and from the light side pole turns them around.
void DarkEngine::crossEdgeOnCells(int previousArea) {
	int16 position[3];
	positionToCells(position);
	uint8 cell[3];
	for (int axis = 0; axis < 3; axis++)
		cell[axis] = _cellMovement->cellOf(position[axis]);

	int axis = (cell[0] == 0 || cell[0] == 126) ? 0 : ((cell[2] == 0 || cell[2] == 126) ? 2 : -1);
	if (axis < 0)
		return;
	cell[axis] = cell[axis] == 126 ? 1 : 125;
	position[axis] = cell[axis] * 64 + 32;

	int areaID = _currentArea->getAreaID();
	int turn = 0;
	if (previousArea == 18 && areaID != 15) {
		if (areaID == 14) {
			cell[0] = cell[2];
			turn = 18;
		} else if (areaID == 16) {
			cell[0] = 126 - cell[2];
			turn = -18;
		} else {
			cell[0] = 126 - cell[0];
			turn = 36;
		}
		cell[2] = 1;
	} else if (areaID == 18 && previousArea != 15) {
		if (previousArea == 14) {
			cell[2] = cell[0];
			cell[0] = 1;
			turn = -18;
		} else if (previousArea == 16) {
			cell[2] = 126 - cell[0];
			cell[0] = 125;
			turn = 18;
		} else {
			cell[0] = 126 - cell[0];
			cell[2] = 1;
			turn = 36;
		}
	}
	if (turn) {
		position[0] = cell[0] * 64 + 32;
		position[2] = cell[2] * 64 + 32;
		// Headings are 5 degrees each
		_yaw -= 5 * turn;
		if (_yaw < 0)
			_yaw += 360;
		else if (_yaw >= 360)
			_yaw -= 360;
	}
	positionFromCells(position);
}

// Dark Side ZX $C67B: without the jet pack, the player drops to the floor and stands up
void DarkEngine::landOnCells() {
	prepareCellMovement();
	int16 position[3];
	positionToCells(position);
	int16 height = position[1];
	int16 target[3] = {position[0], 0, position[2]};
	_cellMovement->move(position, target);
	_flyMode = false;
	positionFromCells(position);

	uint8 fall = (uint16)((height - position[1]) * 4) >> 8;
	if ((int8)(_cellMovement->_maxFall - fall) < 0) {
		startFatalFall();
		return;
	}
	int scale = _currentArea->getScale();
	position[1] = (position[1] & ~63) + 32 + (scale - 1) * 64;
	_playerHeightNumber = 0;
	changePlayerHeight(_playerHeightNumber);
	positionFromCells(position);
	riseOnCells(false);
	_lastPosition = _position;
}

void DarkEngine::gotoArea(uint16 areaID, int entranceID) {
	debugC(1, kFreescapeDebugMove, "Jumping to area: %d, entrance: %d", areaID, entranceID);

	if (!_exploredAreas.contains(areaID)) {
		_gameStateVars[k8bitVariableScore] += 17500;
		_exploredAreas[areaID] = true;
	}

	if (isDemo()) {
		if (!_areaMap.contains(areaID)) {
			drawFullscreenMessageAndWait(_messagesList[30]);
			return;
		}
	}

	assert(_areaMap.contains(areaID));
	int16 previousArea = _currentArea ? _currentArea->getAreaID() : -127;
	bool sameArea = areaID == previousArea;
	_currentArea = _areaMap[areaID];
	_currentArea->show();

	_currentAreaMessages.clear();
	_currentAreaMessages.push_back(_currentArea->_name);

	int scale = _currentArea->getScale();
	assert(scale > 0);

	if (_cellMovement && entranceID >= 0 && areaID != 127) {
		// The original places the player at the entrance, even in the same area, or at the
		// other side of an edge when there is none
		if (_currentArea->entranceWithID(entranceID))
			traverseEntrance(entranceID);
		else
			crossEdgeOnCells(previousArea);
		_sensors = _currentArea->getSensors();
	} else if (sameArea || entranceID == 0) {
		int newPos = -1;
		/*
		This code needed some modificatins to deal with the area transition
		in the poles. Only the light side is considered, since the dark side
		pole is only reached at the end of the game using a single path.
		*/
		if (_position.z() < 200 || _position.z() >= 3800) {
			if (_position.z() < 200)
				newPos = 4000;
			else
				newPos = 100;
			// Correct position and yaw for transtions to and from the light side
			if (previousArea == 14 && areaID == 18) {
				_position.setValue(2, _position.x());
				_position.setValue(0, 100);
				_yaw = 0;
			} else if (previousArea == 18 && areaID == 17) {
				_yaw = 90;
			} else if (previousArea == 17 && areaID == 18) {
				_yaw = 90;
			} else if (previousArea == 16 && areaID == 18) {
				_position.setValue(2, 4000 - _position.x());
				_position.setValue(0, 4000);
				_yaw = 180;
			} else
				_position.setValue(2, newPos);
		} else if(_position.x() < 200 || _position.x() >= 3800)  {
			if (_position.x() < 200)
				newPos = 4000;
			else
				newPos = 100;
			// Correct position and yaw for transtions to and from the light side
			if (previousArea == 18 && areaID == 14) {
				_position.setValue(0, _position.z());
				_position.setValue(2, 100);
				_yaw = 90;
			} else if (previousArea == 18 && areaID == 16) {
				_position.setValue(0, 4000 - _position.z());
				_position.setValue(2, 100);
				_yaw = 90;
			} else
				_position.setValue(0, newPos);
		}
		assert(newPos != -1);
		_sensors = _currentArea->getSensors();
	} else if (entranceID > 0 || areaID == 127)
		traverseEntrance(entranceID);
	else if (entranceID == -1)
		debugC(1, kFreescapeDebugMove, "Loading game, no change in position");
	else
		error("Invalid area change!");

	_lastPosition = _position;
	_gameStateVars[0x1e] = 0; // Timer ticks since entering the area
	_areaTimerEvent = true;

	if (areaID == _startArea && entranceID == _startEntrance) {
		playSound(_soundIndexStart, true);
	} else if (areaID == _endArea && entranceID == _endEntrance) {
		_pitch = 10;
	} else {
		playSound(_soundIndexAreaChange, false);
	}

	debugC(1, kFreescapeDebugMove, "starting player position: %f, %f, %f", _position.x(), _position.y(), _position.z());
	clearTemporalMessages();
	// Ignore sky/ground fields
	_gfx->_keyColor = 0;
	// Color remaps are not restored in Dark Side
	// since they are used to simulate a fade to black effect
	// that should not persist
	_currentArea->_colorRemaps.clear();
	_gfx->setColorRemaps(&_currentArea->_colorRemaps);

	swapPalette(areaID);
	if (isDOS() && _renderMode == Common::kRenderCGA)
		updateIndicatorsDOS(_gfx->_palette);
	if (isCPC()) {
		// The CPC loader still uses the generic area header parser, but the
		// original Driller code does not use the first header byte as split
		// sky/ground colors. Keep the real per-area background ink and reuse it
		// for the viewport fill instead of interpreting the flag nibble as a sky.
		_currentArea->_skyColor = _currentArea->_usualBackgroundColor;	
	}

	resetInput();
}

void DarkEngine::pressedKey(const int keycode) {
	if (isCPC())
		_cpcActionIndicatorUntilMillis = g_system->getMillis() + 150;

	// This code is duplicated in the DrillerEngine::pressedKey (except for the J case)
	if (keycode == kActionIncreaseStepSize) {
		increaseStepSize();
	} else if (keycode == kActionDecreaseStepSize) {
		decreaseStepSize();
	} else if (keycode == kActionIncreaseAngle) {
		changeAngle(1, false);
	} else if (keycode == kActionDecreaseAngle) {
		changeAngle(-1, false);
	} else if (keycode == kActionRollRight) {
		rotate(0, 0, -_angleRotations[_angleRotationIndex]);
	} else if (keycode == kActionRollLeft) {
		rotate(0, 0, _angleRotations[_angleRotationIndex]);
	} else if (keycode == kActionRiseOrFlyUp) {
		rise();
	} else if (keycode == kActionLowerOrFlyDown) {
		lower();
	} else if (keycode == kActionToggleFlyMode) {
		_flyMode = !_flyMode;
		//debugC(1, kFreescapeDebugMedia, "raw %d, hz: %f", freq, hzFreq);

		if (_flyMode && _gameStateVars[k8bitVariableEnergy] == 0) {
			_flyMode = false;
			insertTemporaryMessage(_messagesList[13], _countdown - 2);
		} else if (_flyMode) {
			// TODO: Reimplement inside Sound class using existing chip instances
			SizedPCSpeaker *speaker = new SizedPCSpeaker();
			float hzFreq = 1193180.0f / 0xd537;
			speaker->play(Audio::PCSpeaker::kWaveFormSquare, hzFreq, -1);
			_mixer->playStream(Audio::Mixer::kSFXSoundType, &_soundFxHandleJetpack, speaker, -1, Audio::Mixer::kMaxChannelVolume, 0, DisposeAfterUse::YES);
			insertTemporaryMessage(_messagesList[11], _countdown - 2);
		} else {
			_mixer->stopHandle(_soundFxHandleJetpack);
			if (_cellMovement) {
				_flyMode = true;
				landOnCells();
			} else
				resolveCollisions(_position);
			if (!_hasFallen)
				insertTemporaryMessage(_messagesList[12], _countdown - 2);
		}
	}
}

void DarkEngine::updateTimeVariables() {
	if (_gameStateControl != kFreescapeGameStatePlaying)
		return;
	if (isSpectrum()) {
		updateTimeVariablesZX();
		return;
	}
	// This function only executes "on collision" room/global conditions
	int seconds, minutes, hours;
	getTimeFromCountdown(seconds, minutes, hours);
	if (_flyMode && seconds != _lastSecond) {
		_jetFuelSeconds--;
		_lastSecond = seconds;
		if (seconds % 6 == 0)
			if (_gameStateVars[k8bitVariableEnergy] > 0)
				_gameStateVars[k8bitVariableEnergy]--;

		if (_flyMode && _gameStateVars[k8bitVariableEnergy] == 0) {
			_mixer->stopHandle(_soundFxHandleJetpack);
			if (_cellMovement)
				landOnCells();
			_flyMode = false;
			insertTemporaryMessage(_messagesList[13], _countdown - 2);
		}
	}
	if (_lastTenSeconds != seconds / 10) {
		_gameStateVars[0x1e] += 1;
		_gameStateVars[0x1f] += 1;
		_lastTenSeconds = seconds / 10;
		executeLocalGlobalConditions(false, false, true);
	}

	if (_lastMinute != minutes) {
		_lastMinute = minutes;
		executeLocalGlobalConditions(false, true, false);
	}
}

// The ZX Spectrum release counts 50 Hz interrupts ($B940). Its time limit, shown by the binary clock,
// takes 0x4000 steps of 2 interrupts, plus one for each ECD destroyed. In flight, a unit of fuel goes
// every five seconds until there is none left. Every ten seconds, and once after entering an area,
// the timer conditions run ($8B86).
void DarkEngine::updateTimeVariablesZX() {
	bool timer = _areaTimerEvent && (_gameStateVars[0x1f] & 0xFF) != 0;
	_areaTimerEvent = false;
	int rate = 2 + (100 - _gameStateVars[kVariableActiveECDs]) / 4;
	while (_zxTicks < _ticks) {
		_zxTicks++;
		if (--_timeLimitPhase <= 0) {
			_timeLimitPhase = rate;
			_timeLimitSteps++;
		}
		if (_zxTicks % 50)
			continue;
		if (_flyMode && ++_flightSeconds == 5) {
			_flightSeconds = 0;
			if (_gameStateVars[k8bitVariableEnergy] > 0)
				_gameStateVars[k8bitVariableEnergy]--;
			else {
				_mixer->stopHandle(_soundFxHandleJetpack);
				landOnCells();
				insertTemporaryMessage(_messagesList[13], _countdown - 2);
			}
		}
		if (_zxTicks % 500 == 0) {
			_gameStateVars[0x1e] += 1;
			_gameStateVars[0x1f] += 1;
			timer = true;
		}
	}
	// The time left, for the time out and the messages
	_countdown = MAX(((0x4000 - _timeLimitSteps - 1) * rate + _timeLimitPhase) / 50, 0);
	if (timer)
		executeLocalGlobalConditions(false, false, true);
	if (_cellMovement->_settle)
		settleOnCells();
}

void DarkEngine::borderScreen() {
	if (_border) {
		drawBorder();
		// Modify and reload the border
		_border->fillRect(_viewArea, _gfx->_texturePixelFormat.ARGBToColor(0xFF, 0, 0, 0));
		delete _borderTexture;
		_borderTexture = nullptr;
		loadBorder();

		if (isDemo()) {
			drawFullscreenMessageAndWait(_messagesList[27]);
			drawFullscreenMessageAndWait(_messagesList[28]);
			drawFullscreenMessageAndWait(_messagesList[29]);
		} else {
			FreescapeEngine::borderScreen();
		}
	}
}

void DarkEngine::executePrint(FCLInstruction &instruction) {
	uint16 index = instruction._source - 1;
	debugC(1, kFreescapeDebugCode, "Printing message %d", index);

	if (index == 239 && (isAmiga() || isAtariST())) {
		// Total Eclipse easter egg in Dark Side (Amiga/Atari)
		Common::String message;
		for (int i = 60; i < 66; i++)
			message += _messagesList[i];

		drawFullscreenMessageAndWait(message);
		return;
	}

	if (index > 127) {
		index = _messagesList.size() - (index - 254) - 2;
		drawFullscreenMessageAndWait(_messagesList[index]);
		return;
	}
	insertTemporaryMessage(_messagesList[index], _countdown - 2);
}

void DarkEngine::drawBinaryClock(Graphics::Surface *surface, int xPosition, int yPosition, uint32 front, uint32 back) {
	int number = isSpectrum() ? _timeLimitSteps : _ticks / 2;

	if (_gameStateControl == kFreescapeGameStatePlaying)
		number = isSpectrum() ? _timeLimitSteps : _ticks / 2;
	else if (_gameStateControl == kFreescapeGameStateEnd) {
		if (_endGameDelayTicks > 0) // Wait until the endgame is ready
			return;

		if (_gameStateVars[kVariableDarkEnding] == 0)
			number = (1 << 15) - 1;
		else {
			int shift = (_ticks - _ticksFromEnd) / 15;
			if (shift >= 15)
				number = (1 << 15) - 1;
			else
				number = 1 << shift;
		}

	} else
		return;

	int maxBits = 14;
	int bits = 0;
	bool isHercules = _renderMode == Common::kRenderHercG;
	while (bits <= maxBits) {
		int y = 0;
		if (isAmiga() || isAtariST()) {
			y = yPosition - (3 * bits);
			surface->fillRect(Common::Rect(xPosition, y - 2, xPosition + 4, y), number & 1 ? front : back);
		} else {
			y = yPosition - ((isHercules ? 10 : 7) * bits);
			surface->drawLine(xPosition, y, xPosition + (isHercules ? 7 : 3), y, number & 1 ? front : back);
		}
		number = number >> 1;
		bits++;
	}
}

void DarkEngine::drawVerticalCompass(Graphics::Surface *surface, int x, int y, float angle, uint32 color) {
	bool isHercules = _renderMode == Common::kRenderHercG;
	int pitch = int(angle / (isHercules ? 1.25 : 1.65));
	int width = isHercules ? 7 : 3;
	Common::Array<int> xpoints;
	Common::Array<int> ypoints;

	xpoints.push_back(x);
	xpoints.push_back(x + width);
	xpoints.push_back(x + width);
	xpoints.push_back(x);

	ypoints.push_back(y - pitch);
	ypoints.push_back(y + 3 - pitch);
	ypoints.push_back(y - 4 - pitch);
	ypoints.push_back(y - pitch);

	surface->drawPolygonScan(xpoints.data(), ypoints.data(), 4, Common::Rect(0, 0, surface->w, surface->h), color);
}

void DarkEngine::drawHorizontalCompass(int x, int y, float angle, uint32 front, uint32 back, Graphics::Surface *surface) {
	// TODO implement different compass styles for C64, Amiga and Atari ST
	uint32 transparent = _gfx->_texturePixelFormat.ARGBToColor(0x00, 0x00, 0x00, 0x00);

	bool isHercules = _renderMode == Common::kRenderHercG;
	int scale = isHercules ? 2 : 1;
	uint32 green = _gfx->_texturePixelFormat.ARGBToColor(0xff, 0x00, 0xaa, 0x00);
	if (isCPC()) {
		uint8 r, g, b;
		_gfx->selectColorFromFourColorPalette(3, r, g, b);
		green = _gfx->_texturePixelFormat.ARGBToColor(0xFF, r, g, b);
	} else if (isSpectrum()) {
		// The ZX HUD uses a single ink color for all the text, including the compass.
		green = front;
	} else if (isDOS() && _renderMode == Common::kRenderCGA) {
		// Use color 1 for labels; front (color 3) highlights the heading.
		uint8 r, g, b;
		_gfx->readFromPalette(1, r, g, b);
		green = _gfx->_texturePixelFormat.ARGBToColor(0xFF, r, g, b);
	} else if (isHercules) {
		green = front;
	}

	int delta = int((angle - 180) / 5.5) * scale;
	Common::String compass = "-N-E-S-W-N-E-S";

	for (uint i = 0; i < compass.size(); i++) {
	  int charX = delta + x + (i * 8 * scale);
	  uint32 color = green;

		if (charX >= x + 52 * scale && charX < x + 60 * scale) {
			color = front;
		}

		drawStringInSurface(Common::String(compass[i]), charX, y, color, back, surface);
	}

	surface->fillRect(Common::Rect(x - 20 * scale, y - 5, x + 40 * scale, y + 10), transparent);
	surface->fillRect(Common::Rect(x + 80 * scale, y - 5, surface->w, y + 10), transparent);
}

void DarkEngine::drawCPCSprite(Graphics::Surface *surface, const Graphics::ManagedSurface *indicator, int xPosition, int yPosition) {
	uint32 colors[4];
	for (uint8 i = 0; i < 4; i++) {
		uint8 r, g, b;
		_gfx->selectColorFromFourColorPalette(i, r, g, b);
		colors[i] = _gfx->_texturePixelFormat.ARGBToColor(0xFF, r, g, b);
	}

	for (int y = 0; y < indicator->h; y++) {
		for (int x = 0; x < indicator->w; x++)
			surface->setPixel(xPosition + x, yPosition + y, colors[(byte)indicator->getPixel(x, y)]);
	}
}

void DarkEngine::drawCPCIndicator(Graphics::Surface *surface, int xPosition, int yPosition) {
	if (_cpcIndicators.empty())
		return;

	const Graphics::ManagedSurface *indicator = nullptr;
	if (_hasFallen)
		indicator = _cpcIndicators[0];
	else if (_flyMode)
		indicator = _cpcIndicators[3];
	else if (_playerHeightNumber == 0)
		indicator = _cpcIndicators[1];
	else
		indicator = _cpcIndicators[2];

	drawCPCSprite(surface, indicator, xPosition, yPosition);

	if (_flyMode && _cpcJetpackIndicators.size() > 1) {
		uint32 frame = (g_system->getMillis() / 40) & 1;
		drawCPCSprite(surface, _cpcJetpackIndicators[frame], xPosition + 4, yPosition + 12);
	}

	bool showActionIndicator = _moveForward || _moveBackward || _moveUp || _moveDown ||
		_shootingFrames > 0 || g_system->getMillis() < _cpcActionIndicatorUntilMillis;
	if (showActionIndicator && _cpcActionIndicators.size() > 1) {
		uint32 frame = (g_system->getMillis() / 40) & 1;
		drawCPCSprite(surface, _cpcActionIndicators[frame], 256, 169);
	}
}

void DarkEngine::drawIndicator(Graphics::Surface *surface, int xPosition, int yPosition) {
	if (isCPC() && !_cpcIndicators.empty()) {
		drawCPCIndicator(surface, xPosition, yPosition);
		return;
	}

	if (isC64() && _indicators.size() >= 4) {
		if (_hasFallen)
			return;

		const Graphics::Surface *indicator = _indicators[1];
		if (_flyMode)
			indicator = _indicators[2 + ((g_system->getMillis() / 40) & 1)];
		surface->copyRectToSurfaceWithKey(*indicator, xPosition, yPosition, Common::Rect(indicator->w, indicator->h), 0);
		return;
	}

	if (_indicators.size() == 0)
		return;
	if (_hasFallen)
		surface->copyRectToSurface(*_indicators[0], xPosition, yPosition, Common::Rect(_indicators[0]->w, _indicators[0]->h));
	else if (_flyMode)
		surface->copyRectToSurface(*_indicators[3], xPosition, yPosition, Common::Rect(_indicators[3]->w, _indicators[3]->h));
	else if (_playerHeightNumber == 0)
		surface->copyRectToSurface(*_indicators[1], xPosition, yPosition, Common::Rect(_indicators[1]->w, _indicators[1]->h));
	else
		surface->copyRectToSurface(*_indicators[2], xPosition, yPosition, Common::Rect(_indicators[2]->w, _indicators[2]->h));
}

void DarkEngine::drawSensorShoot(Sensor *sensor) {
	// Only on the last frame, as in Driller: a synced sound every frame stalls the rays
	if (_underFireFrames == 1 && _gameStateControl == kFreescapeGameStatePlaying) {
		// Avoid playing new sounds, so the endgame can progress
		playSound(_soundIndexHit, true);
	}

	Math::Vector3d target;
	target = _position;
	target.y() = target.y() - _playerHeight;
	target.x() = target.x() - 5;
	_gfx->renderSensorShoot(1, sensor->getOrigin(), target, _viewArea);

	target = _position;
	target.y() = target.y() - _playerHeight;
	_gfx->renderSensorShoot(1, sensor->getOrigin(), target, _viewArea);

	target = _position;
	target.y() = target.y() - _playerHeight;
	target.x() = target.x() + 5;
	_gfx->renderSensorShoot(1, sensor->getOrigin(), target, _viewArea);
}

void DarkEngine::drawInfoMenu() {
	PauseToken pauseToken = pauseEngine();
	if (_savedScreen) {
		_savedScreen->free();
		delete _savedScreen;
	}
	_savedScreen = _gfx->getScreenshot();
	uint32 color = 0;
	switch (_renderMode) {
		case Common::kRenderCGA:
		case Common::kRenderHercG:
			color = 1;
			break;
		case Common::kRenderZX:
			color = 6;
			break;
		default:
			color = 14;
	}

	Texture *menuTexture = nullptr;
	Graphics::Surface *surface = new Graphics::Surface();
	surface->create(_screenW, _screenH, _gfx->_texturePixelFormat);

	if (isAmiga() || isAtariST()) {
		uint32 white = _gfx->_texturePixelFormat.ARGBToColor(0xFF, 0xFF, 0xFF, 0xFF);
		uint32 black = _gfx->_texturePixelFormat.ARGBToColor(0xFF, 0x00, 0x00, 0x00);

		drawString(kDarkFontSmall, "L-LOAD  S-SAVE ESC-ABORT", 32, 145, white, white, black, surface);
		drawString(kDarkFontSmall, "OR USE THE ICONS.  OTHER", 32, 151, white, white, black, surface);
		drawString(kDarkFontSmall, "KEYS WILL CONTINUE  GAME", 32, 157, white, white, black, surface);
	} else {
		uint8 r, g, b;
		_gfx->readFromPalette(color, r, g, b);
		uint32 front = _gfx->_texturePixelFormat.ARGBToColor(0xFF, r, g, b);
		uint32 black = _gfx->_texturePixelFormat.ARGBToColor(0xFF, 0x00, 0x00, 0x00);
		bool isHercules = _renderMode == Common::kRenderHercG;
		auto menuX = [isHercules](int x) { return isHercules ? 2 * x + 32 : x; };
		int menuOffsetY = isHercules ? 76 : 0;

		surface->fillRect(Common::Rect(menuX(88), 48 + menuOffsetY, menuX(231), 103 + menuOffsetY), black);
		surface->frameRect(Common::Rect(menuX(88), 48 + menuOffsetY, menuX(231), 103 + menuOffsetY), front);

		surface->frameRect(Common::Rect(menuX(90), 50 + menuOffsetY, menuX(229), 101 + menuOffsetY), front);

		drawStringInSurface("L-LOAD S-SAVE", menuX(105), 56 + menuOffsetY, front, black, surface);
		if (isSpectrum())
			drawStringInSurface("1-TERMINATE", menuX(105), 64 + menuOffsetY, front, black, surface);
		else
			drawStringInSurface("ESC-TERMINATE", menuX(105), 64 + menuOffsetY, front, black, surface);

		drawStringInSurface("T-TOGGLE", menuX(128), 81 + menuOffsetY, front, black, surface);
		drawStringInSurface("SOUND ON/OFF", menuX(113), 88 + menuOffsetY, front, black, surface);
	}
	menuTexture = _gfx->createTexture(surface);

	Common::Event event;
	bool cont = true;
	while (!shouldQuit() && cont) {
		while (_eventManager->pollEvent(event)) {

			// Events
			switch (event.type) {
				case Common::EVENT_CUSTOM_ENGINE_ACTION_START:
				if (event.customType == kActionLoad) {
					_gfx->setViewport(_fullscreenViewArea);
					_eventManager->purgeKeyboardEvents();
					loadGameDialog();
					_gfx->setViewport(_viewArea);
				} else if (event.customType == kActionSave) {
					_gfx->setViewport(_fullscreenViewArea);
					_eventManager->purgeKeyboardEvents();
					saveGameDialog();
					_gfx->setViewport(_viewArea);
				} else if (isC64() && event.customType == kActionToggleSound) {
					toggleC64Sound();
					_eventManager->purgeKeyboardEvents();
				} else if (isDOS() && event.customType == kActionToggleSound) {
					playSound(6, true);
					_eventManager->purgeKeyboardEvents();
				} else if (event.customType == kActionEscape) {
					_forceEndGame = true;
					cont = false;
				} else
					cont = false;
				break;
				case Common::EVENT_KEYDOWN:
					cont = false;
				break;
			case Common::EVENT_SCREEN_CHANGED:
				_gfx->computeScreenViewport();
				break;
			case Common::EVENT_RBUTTONDOWN:
			// fallthrough
			case Common::EVENT_LBUTTONDOWN:
				if (isTouchscreenActive())
					cont = false;
				break;

			default:
				break;
			}
		}
		drawFrame();
		_gfx->drawTexturedRect2D(_fullscreenViewArea, _fullscreenViewArea, menuTexture);

		_gfx->flipBuffer();
		g_system->updateScreen();
		g_system->delayMillis(15); // try to target ~60 FPS
	}

	_savedScreen->free();
	delete _savedScreen;
	_savedScreen = nullptr;
	surface->free();
	delete surface;

	delete menuTexture;
	pauseToken.clear();
}

void DarkEngine::loadMessagesVariableSize(Common::SeekableReadStream *file, int offset, int number) {
	file->seek(offset);
	debugC(1, kFreescapeDebugParser, "String table:");

	for (int i = 0; i < number; i++) {
		Common::String message = "";
		while (true) {
			byte c = file->readByte();
			if (c <= 21)
				break;
			message = message + c;
		}

		_messagesList.push_back(message);
		debugC(1, kFreescapeDebugParser, "'%s'", _messagesList[i].c_str());
	}
}

Common::Error DarkEngine::saveGameStreamExtended(Common::WriteStream *stream, bool isAutosave) {
	for (auto &it : _areaMap) {
		stream->writeUint16LE(it._key);
		stream->writeUint32LE(_exploredAreas[it._key]);
	}
	return Common::kNoError;
}

Common::Error DarkEngine::loadGameStreamExtended(Common::SeekableReadStream *stream) {
	for (uint i = 0; i < _areaMap.size(); i++) {
		uint16 key = stream->readUint16LE();
		_exploredAreas[key] = stream->readUint32LE();
	}
	_amigaCompassYawPhaseInitialized = false;
	_amigaCompassYawPhase = 0;
	_amigaCompassYawLastUpdateTick = -1;
	_jetpackIndicatorStateInitialized = false;
	_jetpackIndicatorTransitionDirection = 0;
	return Common::kNoError;
}

} // End of namespace Freescape
