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

#include "common/list.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/dialogcontroller.h"
#include "ngi/gameloader.h"
#include "ngi/inventory.h"
#include "ngi/messages.h"
#include "ngi/motion.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"

namespace NGI {

namespace Dobrynya {

namespace {

// The ids of the authors (gameobj.h)
enum {
	SC_14 = 314,
	ANI_SC14_FLY = 465,
	MV_SC14_FLY_1 = 466,
	MV_SC14_FLY_2 = 468,
	MV_SC14_FLY_3 = 470,
	MV_SC14_FLY_4 = 472,
	MV_SC14_FLY_6 = 474,
	MV_SC14_FLY_7 = 476,
	MV_SC14_FLY_8 = 478,
	MV_SC14_FLY_9 = 480,
	ST_SC14_FLY_SIT_1 = 483,
	MV_SC14_FLY_LNK_2 = 484,
	ST_SC14_FLY_SIT_2 = 485,
	ST_SC14_FLY_SIT_3 = 487,
	ST_SC14_FLY_SIT_4 = 489,
	ST_SC14_FLY_SIT_6 = 491,
	ST_SC14_FLY_SIT_7 = 493,
	ST_SC14_FLY_SIT_8 = 495,
	ST_SC14_FLY_SIT_9 = 497,
	ST_SC14_FLY_DEAD = 499,
	ANI_FLYSMASHER = 501,
	MV_SC14_FLYSMASHER = 502,
	TK_SC14_ELI_001 = 506,
	TK_SC14_ELI_002 = 507,
	ANI_INV_MUHOBOYKA = 5130,
	SND_14_008 = 7176,
	SND_14_012 = 7730,
	QU_SC13_SC14 = 5175,
	QU_SC13_SC14_FAILED = 936
};

enum {
	// the swat message (no name in gameobj.h): the rectangle of the swatter is in x, y and the click
	MSG_SWAT = 600,
	MSG_HELP = 109
};

// the logic variables Писец and Стол_с_мухами
const char kVarPise[] = "\xCF\xE8\xF1\xE5\xF6";
const char kVarStolSMuhami[] = "\xD1\xF2\xEE\xEB_\xF1_\xEC\xF3\xF5\xE0\xEC\xE8";

// the field of the flies (494B28, set by the initialiser 40BC90)
const int kFieldLeft = 5;
const int kFieldTop = 5;
const int kFieldRight = 795;
const int kFieldBottom = 595;

bool inField(const Common::Point &point) {
	return Common::Rect(kFieldLeft, kFieldTop, kFieldRight, kFieldBottom).contains(point);
}

// the offset of the swatter to the cursor (494B10, 494B14) and its rectangle (494B18)
const int kSmasherOffsetX = 205;
const int kSmasherOffsetY = 80;
const int kSmasherWidth = 100;
const int kSmasherHeight = 115;

// the movement of a flying direction and the statics of a sitting one (494B40, set by 40B4B0)
const int kFlyTable[][2] = {
	{ MV_SC14_FLY_1, ST_SC14_FLY_SIT_1 },
	{ MV_SC14_FLY_2, ST_SC14_FLY_SIT_2 },
	{ MV_SC14_FLY_3, ST_SC14_FLY_SIT_3 },
	{ MV_SC14_FLY_4, ST_SC14_FLY_SIT_4 },
	{ MV_SC14_FLY_6, ST_SC14_FLY_SIT_6 },
	{ MV_SC14_FLY_7, ST_SC14_FLY_SIT_7 },
	{ MV_SC14_FLY_8, ST_SC14_FLY_SIT_8 },
	{ MV_SC14_FLY_9, ST_SC14_FLY_SIT_9 }
};

// the float 0.000030518509 of 48265C
const double kRandScale = static_cast<double>(0.000030518509f);

// rand() * 0.000030518509
double randomUnit() {
	return static_cast<double>(g_ngi->_rnd.getRandomNumber(32767)) * kRandScale;
}

// scene14_randomSpeed (40C450): 0.1 .. 0.2 as floats
double randomSpeed() {
	return randomUnit() * (static_cast<double>(0.2f) - static_cast<double>(0.1f)) + static_cast<double>(0.1f);
}

// scene14_randomSitTime (40C480)
int randomSitTime() {
	return static_cast<int>((randomUnit() + 1.0) * 10000.0);
}

// scene14_randomShortTime (40C4B0)
int randomShortTime() {
	return static_cast<int>((randomUnit() + 1.0) * 2500.0);
}

// scene14_randomPoint (40C4E0): inside the field, or in the 50 px margin outside it
Common::Point randomPoint(bool inside) {
	int x;
	int y;

	if (inside) {
		x = static_cast<int>(randomUnit() * (kFieldRight - kFieldLeft) + kFieldLeft);
		y = static_cast<int>(randomUnit() * (kFieldBottom - kFieldTop) + kFieldTop);
	} else {
		double r = randomUnit();

		if (r <= 0.5)
			x = static_cast<int>(r * 50.0 + kFieldRight);
		else
			x = static_cast<int>(r * 50.0 + kFieldLeft - 50.0);

		r = randomUnit();

		if (r <= 0.5)
			y = static_cast<int>(r * 50.0 + kFieldBottom);
		else
			y = static_cast<int>(r * 50.0 + kFieldTop - 50.0);
	}

	return Common::Point(x, y);
}

// One fly of the mini game (0x2C bytes), the copy of the animation of the scene
class Fly {
public:
	AniObject *_ani = nullptr; // +0
	int _targetX = 0; // +4
	int _targetY = 0; // +8
	float _dirX = 0.0f; // +12
	float _dirY = 0.0f; // +16
	float _posX = 0.0f; // +20
	float _posY = 0.0f; // +24
	int _unused28 = 5; // +28: set to 5 at the start and by kill, never read
	float _speed = 0.0f; // +32
	int _timer = 0; // +36

	// scene14_fly_dtor (40B7F0)
	~Fly();
	// scene14_fly_init (40B8B0)
	bool init(AniObject *source);
	// scene14_fly_update (40B800)
	void update(int ms);
	// scene14_fly_render (40B8A0)
	void render();
	// scene14_fly_spawn (40B930)
	void spawn(const Common::Point &point);
	// scene14_fly_kill (40B970)
	void kill();
	// scene14_fly_hasArrived (40B9A0)
	bool hasArrived() const;
	// scene14_fly_isIdle (40B9E0)
	bool isIdle() const;
	// scene14_fly_setTarget (40B9F0)
	void setTarget(const Common::Point &point, float speed);
	// scene14_fly_updateDirection (40BA20)
	void updateDirection();
	// scene14_fly_sit (40BB60)
	void sit();
	// scene14_fly_setTimer (40BBB0)
	void setTimer(int timer);
};

Fly::~Fly() {
	delete _ani;
}

bool Fly::init(AniObject *source) {
	if (!source)
		return false;

	_ani = new AniObject(source);

	return true;
}

void Fly::update(int ms) {
	if (_timer > 0)
		_timer -= ms;

	_ani->update(ms);

	if (_speed != 0.0f && !hasArrived()) {
		const Common::Point pos = _ani->getPos();
		const int x = static_cast<int>(static_cast<double>(_dirX) * _speed * ms + pos.x);
		const int y = static_cast<int>(static_cast<double>(_dirY) * _speed * ms + pos.y);

		_ani->setPos(x, y);

		updateDirection();
	}
}

void Fly::render() {
	_ani->render();
}

void Fly::spawn(const Common::Point &point) {
	_ani->show1(point.x, point.y, MV_SC14_FLY_LNK_2, 0);
	_ani->setStatic(ST_SC14_FLY_SIT_2);

	_posX = static_cast<float>(point.x);
	_posY = static_cast<float>(point.y);
}

void Fly::kill() {
	_ani->stopMovementClearAnimEx();
	_ani->setStatic(ST_SC14_FLY_DEAD);

	_timer = 0;
	_unused28 = 5;
}

bool Fly::hasArrived() const {
	if (_speed == 0.0f)
		return _timer <= 0;

	return ani_getCenterRect(_ani).contains(_targetX, _targetY);
}

bool Fly::isIdle() const {
	return _timer <= 0;
}

void Fly::setTarget(const Common::Point &point, float speed) {
	_targetX = point.x;
	_targetY = point.y;
	_speed = speed;

	if (speed == 0.0f)
		sit();
}

void Fly::updateDirection() {
	const Common::Point pos = _ani->getPos();
	float vector[2] = { static_cast<float>(_targetX - pos.x), static_cast<float>(_targetY - pos.y) };

	vec2_normalize(vector, vector);

	_dirX = vector[0];
	_dirY = vector[1];

	const int current = _ani->currMovement() ? static_cast<uint16>(_ani->currMovement()->_id) : 0;
	int movement;

	if (vector[0] < -0.866) {
		movement = MV_SC14_FLY_4;
	} else if (vector[0] < -0.5) {
		movement = vector[1] < 0.0f ? MV_SC14_FLY_7 : MV_SC14_FLY_1;
	} else if (vector[0] < 0.5) {
		movement = vector[1] < 0.0f ? MV_SC14_FLY_8 : MV_SC14_FLY_2;
	} else if (vector[0] < 0.866) {
		movement = vector[1] < 0.0f ? MV_SC14_FLY_9 : MV_SC14_FLY_3;
	} else {
		movement = MV_SC14_FLY_6;
	}

	if (current != movement)
		_ani->startAnimEx(movement, 0, -1, -1);
}

void Fly::sit() {
	const int current = _ani->currMovement() ? static_cast<uint16>(_ani->currMovement()->_id) : 0;

	for (uint i = 0; i < ARRAYSIZE(kFlyTable); i++) {
		if (current == kFlyTable[i][0]) {
			_ani->stopMovementClearAnimEx();
			_ani->setStatic(kFlyTable[i][1]);

			return;
		}
	}
}

void Fly::setTimer(int timer) {
	_timer = timer;
}

// the score of the mini game: a number display with the count of the flies that were hit
class Score : public NumDisplay {
public:
	int _hits = 0; // +48

	// scene14_score_ctor (40BBC0)
	Score();
	// scene14_score_add (40BC20)
	void add(byte flies);
};

Score::Score() {
	setMinDigits(3);
}

void Score::add(byte flies) {
	_hits += flies;

	if (!flies)
		return;

	if (flies == 1)
		setNumber(getNumber() + 5);
	else if (flies == 2)
		setNumber(getNumber() + 20);
	else
		setNumber(getNumber() + 30);
}

// CSc14FlyController (vtable 482870): the flies, the time and the score
class Sc14FlyController : public SceneObject {
public:
	Common::List<Fly *> _flies; // +8: the live flies
	Common::List<Fly *> _dead; // +36: the dead ones, the newest first
	int _spawnTimer = 0; // +64
	int _endTimer = 0; // +68
	Countdown _countdown; // +72
	Score _score; // +128
	AniObject *_flyAni = nullptr; // +180
	int _flyAniId = 0; // +184

	// scene14_flyCtrl_ctor (40BCE0)
	explicit Sc14FlyController(int aniId);
	// scene14_flyCtrl_dtor (40BDF0)
	~Sc14FlyController() override;
	// scene14_flyCtrl_reset (40BD80)
	void reset(int aniId);
	// scene14_flyCtrl_init (40BED0)
	bool init(Scene *scene) override;
	// scene14_flyCtrl_render (40C050)
	void render() override;
	// scene14_flyCtrl_handleMessage (40C0B0)
	bool handleMessage(Command *cmd) override;
	// scene14_flyCtrl_update (40BF90)
	void update(int ms) override;
	// scene14_flyCtrl_onLDown (40C020)
	void onLeftDown() override;

	// scene14_flyCtrl_updateFlies (40C1F0)
	void updateFlies(int ms);
	// scene14_flyCtrl_finish (40C360)
	void finish();
	// scene14_flyCtrl_spawnFly (40C3D0)
	Fly *spawnFly();
};

Sc14FlyController::Sc14FlyController(int aniId) {
	reset(aniId);
}

Sc14FlyController::~Sc14FlyController() {
	for (Common::List<Fly *>::iterator it = _dead.begin(); it != _dead.end(); ++it)
		delete *it;

	for (Common::List<Fly *>::iterator it = _flies.begin(); it != _flies.end(); ++it)
		delete *it;
}

void Sc14FlyController::reset(int aniId) {
	_spawnTimer = 1500;
	_flyAniId = aniId;
	_endTimer = 0;

	_countdown.setTime(30000);
	_countdown.setPos(100, 50);

	// 412E50 stores the argument at +44 of the number display: the id of the animation of the digits
	_score._aniId = 0;
	_score.setPos(100, 100);

	_flyAni = nullptr;
}

bool Sc14FlyController::init(Scene *scene) {
	_flyAni = scene->findAniObjectByCopy(_flyAniId, -1);

	if (!_flyAni) {
		warning("CSc14FlyController::Init : cannot find fly ani with id %i in scene%i", _flyAniId, scene->_sceneId);

		return false;
	}

	for (int i = 0; i < 8; i++)
		_flies.push_back(spawnFly());

	if (!static_cast<uint16>(getGameLoaderInventory()->getCountItemsWithId(ANI_INV_MUHOBOYKA)))
		_endTimer = 5000;

	return _countdown.bindAni(scene) && _score.bindAni(scene);
}

void Sc14FlyController::render() {
	for (Common::List<Fly *>::iterator it = _dead.begin(); it != _dead.end(); ++it)
		(*it)->render();

	for (Common::List<Fly *>::iterator it = _flies.begin(); it != _flies.end(); ++it)
		(*it)->render();

	_countdown.draw();
	_score.drawWrapper();
}

bool Sc14FlyController::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == MSG_SWAT) {
		const Common::Rect rc(cmd->_x, cmd->_y, cmd->_sceneClickX, cmd->_sceneClickY);
		byte hit = 0;

		for (Common::List<Fly *>::iterator it = _flies.begin(); it != _flies.end();) {
			Common::List<Fly *>::iterator current = it;

			++it;

			Fly *fly = *current;
			const Common::Point pos = fly->_ani->getPos();

			if (!rc.contains(pos.x, pos.y))
				continue;

			fly->kill();
			_flies.erase(current);
			_dead.push_front(fly);

			if (_dead.size() > 10) {
				delete _dead.back();
				_dead.pop_back();
			}

			hit++;
		}

		if (hit)
			Popovich::sound_playById(SND_14_008, 0, 0, -1);
		else
			Popovich::sound_playById(SND_14_012, 0, 0, -1);

		_score.add(hit);

		return true;
	}

	if (cmd->_messageNum == MSG_HELP) {
		Popovich::logicVar_set(kVarPise, 3);
		Popovich::logicVar_set(kVarStolSMuhami, 2);
		Popovich::gameLoaderPreloadScene(SC_14, QU_SC13_SC14);
	}

	return result;
}

void Sc14FlyController::update(int ms) {
	if (_spawnTimer > 0)
		_spawnTimer -= ms;

	if (_endTimer > 0) {
		_endTimer -= ms;

		if (_endTimer <= 0)
			finish();
	}

	if (_score.isLess(100)) {
		updateFlies(ms);

		if (!_countdown.tick(ms) && !_endTimer)
			_endTimer = 1;
	} else if (!_endTimer) {
		_endTimer = 5000;

		// guard: the original reads the dialog controller of the scene without a test
		if (g_ngi->_currentScene && g_ngi->_currentScene->_dialogs)
			g_ngi->_currentScene->_dialogs->say(TK_SC14_ELI_002, 0);
	}
}

void Sc14FlyController::onLeftDown() {
	if (!static_cast<uint16>(getGameLoaderInventory()->getCountItemsWithId(ANI_INV_MUHOBOYKA))) {
		// guard: the original reads the dialog controller of the scene without a test
		if (g_ngi->_currentScene && g_ngi->_currentScene->_dialogs)
			g_ngi->_currentScene->_dialogs->say(TK_SC14_ELI_001, 0);
	}
}

void Sc14FlyController::updateFlies(int ms) {
	if (_spawnTimer <= 0 && _flies.size() < 30) {
		_flies.push_back(spawnFly());
		_spawnTimer = 1500;
	}

	for (Common::List<Fly *>::iterator it = _flies.begin(); it != _flies.end();) {
		Common::List<Fly *>::iterator current = it;

		++it;

		Fly *fly = *current;

		fly->update(ms);

		if (!fly->hasArrived())
			continue;

		const Common::Point pos = fly->_ani->getPos();

		if (inField(pos)) {
			if (fly->isIdle()) {
				const float speed = randomSpeed();

				fly->setTarget(randomPoint(false), speed);
			} else if (randomUnit() <= 0.5) {
				fly->setTarget(Common::Point(0, 0), 0.0f);
				fly->setTimer(randomShortTime());

				_flies.erase(current);
				_flies.push_front(fly);
			} else {
				const float speed = randomSpeed();

				fly->setTarget(randomPoint(true), speed);
			}
		} else {
			_flies.erase(current);
			delete fly;
		}
	}
}

void Sc14FlyController::finish() {
	if (_countdown.isFinished()) {
		Popovich::gameLoaderPreloadScene(SC_14, QU_SC13_SC14_FAILED);
	} else {
		if (_score.isAtLeast(100)) {
			Popovich::logicVar_set(kVarPise, 3);
			Popovich::logicVar_set(kVarStolSMuhami, 2);
		}

		Popovich::gameLoaderPreloadScene(SC_14, QU_SC13_SC14);
	}
}

Fly *Sc14FlyController::spawnFly() {
	Fly *fly = new Fly();

	fly->init(_flyAni);
	fly->spawn(randomPoint(false));

	const float speed = randomSpeed();

	fly->setTarget(randomPoint(true), speed);
	fly->setTimer(randomSitTime());

	return fly;
}

// CSc14FlySmasher (vtable 4828BC): the swatter that follows the cursor
class Sc14FlySmasher : public SceneObject {
public:
	AniObject *_ani = nullptr; // +8
	int _aniId = 0; // +12

	// scene14_flySmasher_ctor (40C670)
	explicit Sc14FlySmasher(int aniId) : _aniId(aniId) {}
	// scene14_flySmasher_init (40C6A0)
	bool init(Scene *scene) override;
	// scene14_flySmasher_render (40C700)
	void render() override;
	// scene14_flySmasher_onLDown (40C720)
	void onLeftDown() override;
};

bool Sc14FlySmasher::init(Scene *scene) {
	_ani = scene->findAniObjectByCopy(_aniId, -1);

	if (!_ani) {
		warning("CSc14FlySmasher::Init : cant find ani obj %i in scene %i", _aniId, scene->_sceneId);

		return false;
	}

	return true;
}

void Sc14FlySmasher::render() {
	if (_ani->currMovement())
		_ani->render();
	else
		_ani->hide();
}

void Sc14FlySmasher::onLeftDown() {
	if (_ani->currMovement())
		return;

	_ani->show1(g_ngi->_mouseVirtX + kSmasherOffsetX, g_ngi->_mouseVirtY + kSmasherOffsetY, MV_SC14_FLYSMASHER, 0);
	_ani->startMovement(MV_SC14_FLYSMASHER, 0, -1);

	Common::Rect rc(0, 0, kSmasherWidth, kSmasherHeight);

	rc.translate(g_ngi->_mouseVirtX - kSmasherWidth / 2, g_ngi->_mouseVirtY - kSmasherHeight / 2);

	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = MSG_SWAT;
	cmd->_x = rc.left;
	cmd->_y = rc.top;
	cmd->_sceneClickX = rc.right;
	cmd->_sceneClickY = rc.bottom;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

}

// scene14_initScene (40B590)
void scene14_initScene(Scene *scene, const Entrance &entrance) {
	sceneObjects().push_back(new Sc14FlyController(ANI_SC14_FLY));

	if (static_cast<uint16>(getGameLoaderInventory()->getCountItemsWithId(ANI_INV_MUHOBOYKA)))
		sceneObjects().push_back(new Sc14FlySmasher(ANI_FLYSMASHER));
}

} // End of namespace Dobrynya

} // End of namespace NGI
