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

#ifndef NGI_VLADIMIR_KIDS_H
#define NGI_VLADIMIR_KIDS_H

#include "ngi/aw/lostpilots/classes.h"

namespace NGI {

namespace Vladimir {

class CAttackDescription;

extern const Lostpilots::ClassInfo kLoc1EnemyClass;

// CLoc1Enemy (50D9EC, 1856 bytes): the snowball kids of the levels 1 and 2
class CLoc1Enemy : public Lostpilots::CShooterEnemy {
public:
	enum State {
		kStop = 0,
		kBirth = 1,
		kPatrol = 2,
		kGetout = 3,
		kGotoHero = 4,
		kAttackArrowBegin = 5,
		kAttackArrow = 6,
		kDeadBegin = 7,
		kDeadEnd = 8,
		kHit = 9
	};

	int _isMegaGiar = 0;			// +672: m_bIsMegaGiar
	int _forcePatrolMax = 75;		// +676: m_nForcePatrolMax
	int _forceGetoutMax = 10;		// +680: m_nForceGetoutMax
	int _gotoHeroWaitMax = 175;		// +684: m_nGotoHeroWaitMax
	int _arrowAttackDelayMax = 500;		// +688: m_nArrowAttackDelayMax
	int _error = 0;				// +692: m_fError, an int that is saved as a float
	Lostpilots::CScene *_scene = nullptr;	// +696: the scene of the post load
	int _sceneLeft = 0;			// +700: the left edge of the scene
	int _sceneRight = 0;			// +704: the right edge, 800 more
	int _sceneGround = 0;			// +708
	Common::Array<Lostpilots::CSerializable *> _attackDescs;	// +712: m_aAttackDescs, owned by the scene
	Common::Array<int> _attackDescIds;	// +732: m_aAttackDescIds
	int _direction = 0;			// +760: 0 idle, 1 left, 2 right
	int _state = kBirth;			// +768
	int _prevState = 0;			// +772
	int _attackDelay = 0;			// +780: counts down to the next attack
	int _waitCounter = 0;			// +784
	int _deathTimer = 0;			// +788
	int _attackMoveId = 0;			// +792: the flags of the attack
	int _patrolLeft = 0;			// +796
	int _patrolRight = 0;			// +800
	char _debugText[4][255];		// +804, +1059, +1314, +1569
	int _aniIndex = 0;			// +1824: the index of the animation that was picked
	int _movePos = 0;			// +1828: the movements of the animation, 0 for all
	Common::Array<int> _aniIds;		// +1832: m_aAniIds

	CLoc1Enemy();							// CLoc1Enemy_ctor (407740)
	CLoc1Enemy(const CLoc1Enemy &src);				// CLoc1Enemy_ctorCopy (4078A0)

	void setForceX(double x);					// CLoc1Enemy_setForceX (408B10)
	bool isHeroInLine(int x, int y, int unused);			// CLoc1Enemy_isHeroInLine (408B80)
	void arrowAttackStep();						// the attack of the states 4 and 5 (408BE0)
	void startGetout();						// CLoc1Enemy_startGetout (408A00)
	void startGotoHero();						// CLoc1Enemy_startGotoHero (408A90)
	void stopAndWait();						// CLoc1Enemy_stopAndWait (408AB0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const;
	virtual int serialize(GameVar *node, int save, int flag);	// CLoc1Enemy_vf5 (407C50)
	virtual Lostpilots::CGameObject *clone();			// CLoc1Enemy_vf6 (407820)
	virtual int update(int ms);					// CLoc1Enemy_vf9 (408BE0)
	virtual int debugDraw(void *screen, Lostpilots::WinPoint *offset);	// CLoc1Enemy_vf10 (4088B0)
	virtual int postLoad();						// CLoc1Enemy_vf14 (408440)
	virtual int takeDamage(int damage, int type);				// CLoc1Enemy_vf25 (4087C0)
	virtual int getMoveId(int role, int reverse);			// CLoc1Enemy_vf30 (408720)
	virtual int startPatrol();						// CLoc1Enemy_vf35 (408980)
	virtual int startArrowAttack(int flags);			// CLoc1Enemy_vf36 (409570)
};

} // End of namespace Vladimir

} // End of namespace NGI

#endif
