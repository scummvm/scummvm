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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/bosses.h"
#include "ngi/aw/vladimir/framework.h"

// CArmageddon: the rain of fire particles of the end of the level 4

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

// the area of the damage of CArmageddon_start (41ADC0)
static const WinRect kDamageArea = {
	200, 200, 1000, 800
};

// the random of the C runtime that the original calls
static int crtRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// a POINT member in both directions: saved as a node, read when the node is there
void Serializable_point(GameVar *node, int save, const char *member, WinPoint &point) {
	if (save) {
		Serializable_savePoint(node, member, point.x, point.y);

		return;
	}

	GameVar *sub = findSubVar(node, "POINT", member);

	if (sub) {
		point.x = sub->getAttrAsInt("x");
		point.y = sub->getAttrAsInt("y");
	}
}

static CSerializable *makeArmageddon() {
	return new CArmageddon();
}

// the class record (CreateObject 41A330)
const ClassInfo kArmageddonClass = {
	"CArmageddon", 464, 0x41a330, &makeArmageddon, "CDxAnimatedObject"
};

// CArmageddon_ctor (41A3D0)
CArmageddon::CArmageddon() {
}

const ClassInfo *CArmageddon::getRuntimeClass() const {
	return &kArmageddonClass;
}

// CArmageddon_vf5 (41A530)
int CArmageddon::serialize(GameVar *node, int save, int flag) {
	CDxAnimatedObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nIdVisAlt", _idVisAlt);
	Serializable_int(node, save, "m_nNum", _num);

	if (flag) {
		Serializable_point(node, save, "m_ptMaxOfs", _maxOfs);
		Serializable_point(node, save, "m_ptStartPos", _startPos);
	}

	Serializable_float(node, save, "m_fMaxSpeed", _maxSpeed);
	Serializable_float(node, save, "m_fMinSpeed", _minSpeed);
	Serializable_float(node, save, "m_fMaxAcc", _maxAcc);
	Serializable_float(node, save, "m_fMinAcc", _minAcc);

	return 0;
}

// CArmageddon_vf14 (41A810)
int CArmageddon::postLoad() {
	setPosition(_startPos.x, _startPos.y);

	_particles.clear();

	for (int i = 0; i < _num; i++) {
		Particle particle;
		WinPoint pos;

		getPosition(&pos);

		// guard: the original divides by the offset
		const int randX = crtRand();
		particle._x = pos.x + i * 800 / _num + (_maxOfs.x ? randX % _maxOfs.x : 0);

		getPosition(&pos);

		const int randY = crtRand();
		const float speedRange = _maxSpeed - _minSpeed;

		particle._y = (_maxOfs.y ? randY % _maxOfs.y : 0) + pos.y;
		particle._speed = (double)crtRand() * ((double)speedRange / _maxSpeed) * speedRange * 0.00003051850947599719 + _minSpeed;

		const float accRange = _maxAcc - _minAcc;
		const int randAcc = crtRand();

		particle._acceleration = (double)randAcc * ((double)accRange / _maxAcc) * accRange * 0.00003051850947599719 + _minAcc;
		particle._phase = 0;
		particle._ground = 640;
		particle._exploding = 0;
		_particles.push_back(particle);
	}

	if (_movement._phases.empty() || _movementAlt._phases.empty())
		load();

	_movementAlt._curPhase = 0;
	_movement._curPhase = 0;

	return 1;
}

// CArmageddon_vf7 (41A9D0)
int CArmageddon::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17 || msg->_messageNum != 100)
		return 0;

	start();

	return 1;
}

// CArmageddon_anyParticleAlive (41AA00)
bool CArmageddon::anyParticleAlive() const {
	for (uint i = 0; i < _particles.size(); i++) {
		if (_particles[i]._phase != -1 && _particles[i]._y < 1000)
			return true;
	}

	return false;
}

// CArmageddon_vf9 (41AA40)
int CArmageddon::update(int ms) {
	int result = _dxAniFlags & 1;

	if (!result)
		return result;

	if (!anyParticleAlive())
		_dxAniFlags &= ~1;

	result = _particles.size();

	for (uint i = 0; i < _particles.size(); i++) {
		Particle &particle = _particles[i];

		if (particle._exploding) {
			if (particle._phase != -1) {
				_movementAlt._curPhase = particle._phase;
				_movementAlt.advance(ms);
				particle._phase = _movementAlt._curPhase;

				if (particle._phase == (int)_movementAlt._phases.size() - 1)
					particle._phase = -1;
			}
		} else {
			particle._y = (int)(int64)((double)ms * particle._speed + (double)particle._y);
			particle._speed = (double)ms * particle._acceleration + particle._speed;
			_movement._curPhase = particle._phase;
			CDxAnimatedObject::update(ms);
			particle._phase = _movement._curPhase;

			if (particle._ground < particle._y) {
				particle._exploding = 1;
				particle._phase = 0;
			}
		}
	}

	return result;
}

// CArmageddon_vf17 (41ABA0)
int CArmageddon::load() {
	if (getCurrentSceneEntry()->getId() == 400)
		return 0;

	// the project repository (463800), not the container one
	CRepository *repo = getProject()->_currentRepo;

	_movement.clearPhases();

	// guard: the original has a repository
	if (repo)
		repo->copyMovement(_idVis, &_movement);

	_movementAlt.clearPhases();

	if (repo)
		return repo->copyMovement(_idVisAlt, &_movementAlt);

	return 0;
}

// CArmageddon_vf18 (41ACB0)
int CArmageddon::unload() {
	CDxAnimatedObject::unload();

	_movementAlt.clearPhases();

	return 0;
}

// CArmageddon_vf16 (41ACD0)
int CArmageddon::draw(void *screen, const WinPoint *offset) {
	for (uint i = 0; i < _particles.size(); i++) {
		Particle &particle = _particles[i];

		setPosition(particle._x, particle._y);

		if (particle._exploding) {
			if (particle._phase == -1)
				continue;

			_movementAlt._curPhase = particle._phase;

			WinRect rect;

			getRect(&rect);

			rect.left += offset->x;
			rect.right += offset->x;
			rect.top += offset->y;
			rect.bottom += offset->y;
			_movementAlt.drawStretched(rect, (_dxAniFlags >> 5) & 1, (_dxAniFlags >> 6) & 1);
		} else {
			_movement._curPhase = particle._phase;
			CDxAnimatedObject::draw(screen, offset);
		}
	}

	return 0;
}

// CArmageddon_start (41ADC0)
int CArmageddon::start() {
	if (!(_dxAniFlags & 1)) {
		postLoad();
		sound_playById(5877, 0, 0, -1);
		_dxAniFlags = (_dxAniFlags & ~7) | 5;
	}

	// the damage to the objects of the level: the enemies take 100, the hero all but one
	Scene_moveObjectChecked(getCurrentScene(), kDamageArea, nullptr, 100, 1, 4);

	CGameObject *hero = Scene_getCurrentHero(getCurrentScene());

	// guard: the original reads the hero without a test
	const int damage = hero ? static_cast<CCharacter *>(hero)->_curHitpoints - 1 : 0;

	Scene_moveObjectChecked(getCurrentScene(), kDamageArea, nullptr, damage, 1, 2);

	return 1;
}

} // End of namespace Vladimir

} // End of namespace NGI
