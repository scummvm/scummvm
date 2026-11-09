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


#ifndef SNATCHER_ACTION_H
#define SNATCHER_ACTION_H

#include "common/scummsys.h"
#include "snatcher/state.h"

namespace Common {

} // namespace Common

namespace Snatcher {

class ResourcePointer;
class SnatcherEngine;
class ActionSequenceHandler {
public:
	ActionSequenceHandler(SnatcherEngine *vm, ResourcePointer *scd, bool palTiming);
	~ActionSequenceHandler();

	bool run(bool useLightGun, const InputState &input);
	bool resetScore();
	void setup(uint16 stage);
	void setDifficulty(uint16 setting);

	struct Result {
		Result() : hitsTaken(0), shotsFired(0), shotsMissed(0), enemiesShot(0), civiliansShot(0), allCiviliansShot(0), weaponDrawn(0)  {}
		uint8 hitsTaken;
		uint8 shotsFired;
		uint8 shotsMissed;
		uint8 enemiesShot;
		uint8 civiliansShot;
		uint8 allCiviliansShot;
		uint8 weaponDrawn;
	};

	const Result &getResult() const { return _result; }

	bool canSaveHere() const;

private:
	void resetVars();
	void initStage();
	void handleWeaponDrawAndTargetSelection(const InputState &input);
	void handleShot(const InputState &input);
	void updateEnemies();
	void updateStage();
	void enemyAttack();
	void checkFinished();

	//_stage(0), _counter1(0), _counter2(0), _progressMSB(0), _progressLSB(0),
	//	_weaponState(0), _enemySpeed(0), _active(false), _handleShotPhase(0), _updateEnemiesPhase(0), _enemyAttackStatus(0), _targetField(0), _hscrollB(0), _vscrollB(0), _useLightGun(false),
	//	_enemyAppearanceCount(0), _civilianAppearanceCount(0), _abortFight(0), _nextEnemyAppearanceTimer(0), _enemyAttackTimer(0), _shoot_78EE(0), _activeEnemies(0)


	uint16 _stage = 0;
	int16 _progressMSB = 0;
	int16 _progressLSB = 0;
	int16 _weaponState = 0;
	int16 _enemySpeed = 0;
	int16 _handleShotPhase = 0;
	int16 _updateEnemiesPhase = 0;
	int16 _enemyAttackStatus = 0;
	int16 _targetField = 0;
	int16 _enemyAppearanceCount = 0;
	int16 _stage2Temp = 0;
	int16 _civilianAppearanceCount = 0;
	int16 _abortFight = 0;
	int16 _nextEnemyAppearanceTimer = 0;
	int16 _animNo = 0;
	int16 _enemyAttackTimer = 0;
	int16 _shoot_78EE = 0;
	int16 _counter1 = 0;
	int16 _counter2 = 0;
	int16 _activeEnemies = 0;
	int16 _attackerId = 0;
	int16 *_projectileCoords = nullptr;
	bool _active = false;
	bool _useLightGun = false;

	SnatcherEngine *_vm;
	ResourcePointer *_scd;
	const bool _palTiming;

	Result _result;
};

} // End of namespace Snatcher

#endif // SNATCHER_ACTION_H
