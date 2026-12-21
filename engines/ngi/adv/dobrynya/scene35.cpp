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

#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/debugchannels.h"
#include "ngi/gameloader.h"
#include "ngi/gfx.h"
#include "ngi/messages.h"
#include "ngi/objects.h"
#include "ngi/scene.h"
#include "ngi/statics.h"
#include "ngi/adv/popovich/framework.h"
#include "ngi/adv/dobrynya/framework.h"
#include "ngi/adv/dobrynya/scenes.h"

namespace NGI {

namespace Dobrynya {

namespace {

enum {
	// consts begin
	SC_34 = 334,
	SC_35 = 335,
	MV_SC35_DARTS_ROT_BACK = 1093,
	SND_35_012 = 1104,
	SND_35_013 = 1105,
	SND_35_014 = 1106,
	PIC_SC35_LOCK = 1128,
	ANI_SC35_DARTS = 5522,
	MV_SC35_DARTS_1 = 5523,
	MV_SC35_DARTS_2 = 5526,
	MV_SC35_DARTS_3 = 5528,
	ANI_SC35_PYL = 5531,
	MV_SC35_PYL = 5532,
	ANI_SC35_ARM = 5535,
	MV_SC35_ARM = 5536,
	ANI_SC35_ARROW = 5539,
	MV_SC35_ARROW = 5540,
	PIC_SC35_ARROW = 5544,
	PIC_SC35_LIGHT = 5546,
	ANI_SC35_FIRE = 5547,
	MV_SC35_FIRE = 5548,
	MSG_SC35_SHOW_PYL = 5817,
	SND_35_002 = 7323,
	SND_35_003 = 7324,
	SND_35_004 = 7325,
	SND_35_005 = 7326,
	MV_SC35_DARTS_ROT = 7741,
	PIC_CSR_CROSS = 7750
	// consts end
};

const char kVar_Dobrynya[] = "\xC4\xEE\xE1\xF0\xFB\xED\xFF"; // Добрыня
const char kVar_Mishen[] = "\xCC\xE8\xF8\xE5\xED\xFC"; // Мишень

// the mini game messages: no names in gameobj.h
enum {
	MSG_SC35_ARROW_FLIES = 601,
	MSG_SC35_ARROW_ENDED = 602,
	MSG_SC35_STAGE_DONE = 603,
	MSG_SC35_TARGET_STARTED = 604,
	MSG_SC35_ARROWS_HIDE = 605,
	MSG_HELP = 109
};

// 482AA8, 482AB4, 482AC0: the end of a stage (movement), the turning movement, the sound
const int kStageMovements[3] = { MV_SC35_DARTS_1, MV_SC35_DARTS_2, MV_SC35_DARTS_3 };
const int kTargetMovements[3] = { MV_SC35_DARTS_ROT, MV_SC35_DARTS_ROT, MV_SC35_DARTS_ROT };
const int kStageSounds[3] = { SND_35_013, SND_35_013, SND_35_005 };

const double kTurnStep = 0.08726646; // 5 degrees
const Common::Point kTargetCentre(413, 289);

int g_turnDirection = 1; // 490998: the way the target turns
Common::Point g_armOffset(5, 74); // 494C80, 494C84
Common::Point g_dartOffset(0, 0); // 494C78, 494C7C

class Scene35Darts;
Scene35Darts *g_darts = nullptr; // 494CA8

// SetCursorPos of the original: the screen position of the pointer
void setCursorPos(int x, int y) {
	g_ngi->_system->warpMouse(x, y);
	g_ngi->_mouseScreenPos = Common::Point(x, y);
}

// a message of the mini game goes to the queue of the messages
void postMessage(int messageNum) {
	Command *cmd = new Command();

	cmd->_cmd = kCmdMessage;
	cmd->_messageNum = messageNum;
	cmd->_excFlags |= 2;

	cmd->postMessage();
}

// the dart in the air and stuck in the target (vtable 482B3C)
class Scene35Arrow : public SceneObject {
public:
	int _finished = 0; // +4: the handler of the scene deletes the object
	float _radius = 0.0f; // +56: the distance from the middle of the target once it stuck

	// scene35_arrow_ctor (412040)
	Scene35Arrow(int aniId, const PointD &pos, int vx, int vy)
		: _aniId(aniId), _pos(pos), _vx(vx), _vy(vy) {}
	// scene35_arrow_dtor (4120F0)
	~Scene35Arrow() override;

	// scene35_arrow_init (412160)
	bool init(Scene *scene) override;
	// scene35_arrow_render (4123D0)
	void render() override;
	// scene35_arrow_handleMessage (412450)
	bool handleMessage(Command *cmd) override;
	// scene35_arrow_onFrame (412260)
	void update(int ms) override;

	// scene35_arrow_isMoving (412410), scene35_arrow_getPos (412420)
	bool isMoving() const { return _ani && _ani->currMovement(); }
	Common::Point getPos() const { return _pos.toPoint2(); }

private:
	AniObject *_ani = nullptr; // +8
	int _aniId; // +12
	PointD _pos; // +16
	int _vx; // +48
	int _vy; // +52
	int _phase = -1; // +60: the phase of the target when the dart moved with it last
	float _angle = 0.0f; // +64
	int _timer = 0; // +68
};

// the arm that throws (vtable 482B00)
class Scene35Arm : public SceneObject {
public:
	// scene35_arm_ctor (4118F0)
	explicit Scene35Arm(int aniId) : _aniId(aniId) {}

	// scene35_arm_init (411940)
	bool init(Scene *scene) override;
	// scene35_arm_handleMessage (4119A0)
	bool handleMessage(Command *cmd) override;
	// scene35_arm_onFrame (4119F0)
	void update(int ms) override;
	// scene35_arm_onLDown (411C10)
	void onLeftDown() override;

private:
	// scene35_arm_reset (411FB0)
	void reset();
	// scene35_arm_throw (411C60)
	void throwDart();
	// scene35_arm_notifyHit (411F10)
	void notifyHit(const Common::Point &point);

	Scene35Arrow *_arrow = nullptr; // +8
	AniObject *_ani = nullptr; // +12
	int _aniId; // +16
	float _vx = 0.0f; // +20
	float _vy = 0.0f; // +24
	int _x = 0; // +28
	int _y = 0; // +32
	int _state = 0; // +36: bit 0 stage done, bit 1 throwing, bit 2 the dart flies
};

// the controller of the game (vtable 482AD4, 0x6C bytes)
class Scene35Darts : public SceneObject {
public:
	// scene35_dartsCtrl_ctor (410D70)
	Scene35Darts(int targetId, int fireId, int lightPictureId, int pylId, int level);
	// scene35_dartsCtrl_dtor (410E40)
	~Scene35Darts() override;

	// scene35_dartsCtrl_init (410F60)
	bool init(Scene *scene) override;
	// scene35_dartsCtrl_render (411180)
	void render() override;
	// scene35_dartsCtrl_handleMessage (4111F0)
	bool handleMessage(Command *cmd) override;
	// scene35_dartsCtrl_onFrame (4110C0)
	void update(int ms) override;

	// scene35_dartsCtrl_getTargetPhase (4117A0)
	int getTargetPhase() const;
	// scene35_win (4116F0)
	void win();

private:
	// scene35_dartsCtrl_buildTarget (410EB0)
	void buildTarget();
	// scene35_dartsCtrl_throwAt (4112C0)
	void throwAt(int x, int y);
	// scene35_dartsCtrl_hitTest (411680)
	bool hitTest(int x, int y);
	// scene35_dartsCtrl_turnTarget (411330)
	void turnTarget();
	// scene35_dartsCtrl_startTarget (4113F0)
	void startTarget();
	// scene35_dartsCtrl_nextStage (4114E0)
	void nextStage();

	// the dwords +52 to +80 of the original: the hits of the three stages, the hits they need,
	// the level and the flags (the level indexes the hits, so the index 3 reads what follows)
	int &hits(int stage) { return _counts[stage]; }
	int &needed(int stage) { return _counts[3 + stage]; }
	int &level() { return _counts[6]; }
	int &flags() { return _counts[7]; }

	AniObject *_target = nullptr; // +8
	AniObject *_fire = nullptr; // +12
	AniObject *_pyl = nullptr; // +16
	AniObject *_extra = nullptr; // +20: the copy of the target that plays the end of a stage
	PictureObject *_light = nullptr; // +24
	PictureObject *_lock = nullptr; // +28
	int _targetId; // +32
	int _fireId; // +36
	int _lightPictureId; // +44
	int _pylId; // +48
	int _counts[8]; // +52
	Polygon _polygon; // +84
};

// ---- the controller ----

// scene35_dartsCtrl_ctor (410D70): the id of the picture PIC_SC35_ARROW at +40 is never read
Scene35Darts::Scene35Darts(int targetId, int fireId, int lightPictureId, int pylId, int level_)
	: _targetId(targetId), _fireId(fireId), _lightPictureId(lightPictureId), _pylId(pylId) {
	level() = level_;
	flags() = 0;
	needed(0) = 2;
	needed(1) = 3;
	needed(2) = 5;

	for (int i = 0; i <= 2; i++)
		hits(i) = i >= level() ? 0 : needed(i);

	buildTarget();
}

// scene35_dartsCtrl_dtor (410E40)
Scene35Darts::~Scene35Darts() {
	delete _extra;
}

// scene35_dartsCtrl_buildTarget (410EB0)
void Scene35Darts::buildTarget() {
	_polygon.resize(0);
	_polygon.addPoint(413.0f, 289.0f, 0.0f);
	_polygon.addPoint(275.0f, 217.0f, 0.0f);
	_polygon.addPoint(310.0f, 169.0f, 0.0f);
	_polygon.close();
}

// scene35_dartsCtrl_init (410F60)
bool Scene35Darts::init(Scene *scene) {
	_target = scene->findAniObjectById(_targetId, -1);

	if (_target)
		_fire = scene->findAniObjectById(_fireId, -1);

	if (!_target || !_fire) {
		warning("CSc35DartsController::Init : cant find ani obj %i in scene %i", _targetId, scene->_sceneId);
		return false;
	}

	_pyl = scene->findAniObjectById(_pylId, -1);

	_lock = scene->findPictureObjectById(PIC_SC35_LOCK, 0);

	if (_lock)
		_light = scene->findPictureObjectById(static_cast<int16>(_lightPictureId), 0);

	if (!_lock || !_light) {
		warning("CSc35DartsController::Init : cant find picture obj %i in scene %i", _lightPictureId, scene->_sceneId);
		return false;
	}

	startTarget();

	_fire->show1(116, 270, MV_SC35_FIRE, 0);
	_fire->startAnimEx(MV_SC35_FIRE, 0, -1, -1);

	_light->_flags |= 4;

	return true;
}

// scene35_dartsCtrl_render (411180): a lock for every hit that is still to do
void Scene35Darts::render() {
	int count = 0;

	for (int stage = 0; stage < 3; stage++) {
		for (int hit = hits(stage); hit < needed(stage); hit++) {
			_lock->renderAtPos(40 * count + 25, 20);
			count++;
		}
	}

	if (_extra)
		_extra->render();
}

// scene35_dartsCtrl_onFrame (4110C0)
void Scene35Darts::update(int ms) {
	if (_target->_animExFlag) {
		// guard: the original reads the frame of the movement without a test
		if (_target->currMovement() && !_target->currMovement()->_curFrame)
			buildTarget();

		_polygon.rotate(kTargetCentre, static_cast<float>(g_turnDirection * kTurnStep));
	}

	if (!(flags() & 1))
		return;

	if (_extra) {
		_extra->update(ms);

		if (!_extra->currMovement()) {
			delete _extra;
			_extra = nullptr;

			startTarget();
		}

		return;
	}

	// guard: the original reads the animation of the dust without a test
	if (!_target->currMovement() && (!_pyl || !_pyl->currMovement()))
		win();
}

// scene35_dartsCtrl_handleMessage (4111F0)
bool Scene35Darts::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	switch (cmd->_messageNum) {
	case MSG_SC35_ARROW_FLIES:
		return true;

	case MSG_SC35_ARROW_ENDED:
		throwAt(cmd->_x, cmd->_y);
		return true;

	case kMsgKeyDown:
		if (cmd->_param == 32) {
			win();
			return true;
		}
		break;

	case MSG_HELP:
		// scene35_cheatWin (411760)
		Popovich::logicVar_set(kVar_Mishen, 4);
		Popovich::logicVar_set(kVar_Dobrynya, 20);

		g_ngi->_gameLoader->preloadScene(SC_35, SC_34);
		return true;

	case MSG_SC35_SHOW_PYL:
		// guard: the original uses the animation without a test
		if (_pyl) {
			_pyl->show1(379, 519, MV_SC35_PYL, 0);
			_pyl->startMovement(MV_SC35_PYL, g_ngi->_globalMessageQueueList->compact(), -1);
		}
		break;

	default:
		break;
	}

	return result;
}

// scene35_dartsCtrl_throwAt (4112C0)
void Scene35Darts::throwAt(int x, int y) {
	if (x == -1 && y == -1)
		return;

	if (!hitTest(x, y))
		return;

	Popovich::sound_playById(SND_35_014, 0, 0, -1);

	hits(level())++;

	if (hits(level()) == needed(level()))
		nextStage();
	else if (level() == 2)
		turnTarget();
}

// scene35_dartsCtrl_hitTest (411680)
bool Scene35Darts::hitTest(int x, int y) {
	if (!Popovich::AniObject_hitTestAlpha(_target, x, y))
		return false;

	return _polygon.containsPoint(static_cast<float>(x), static_cast<float>(y), 0);
}

// scene35_dartsCtrl_turnTarget (411330): the target turns the other way from the frame it is at
void Scene35Darts::turnTarget() {
	int frame = -255;
	Movement *movement = _target->currMovement();
	const int movementId = static_cast<uint16>(movement->_id) != MV_SC35_DARTS_ROT ? MV_SC35_DARTS_ROT : MV_SC35_DARTS_ROT_BACK;

	if (movement->_curFrame != -1) {
		const int count = movement->_currMovement ? movement->_currMovement->_phases.size() : movement->_phases.size();

		if (movement->_curFrame != count)
			frame = count - movement->_curFrame - 1;
	}

	_target->stopMovementClearAnimEx();
	_target->show1(418, 284, movementId, 0);
	_target->startAnimEx(movementId, 0, -1, -1);

	if (frame != -255)
		_target->currMovement()->setCurFrame(frame);

	g_turnDirection = -g_turnDirection;
}

// scene35_dartsCtrl_startTarget (4113F0)
void Scene35Darts::startTarget() {
	flags() &= ~1;

	if ((_target->_flags & 4) && _target->currMovement()) {
		turnTarget();
	} else {
		_target->show1(418, 284, kTargetMovements[level()], 0);
		_target->startAnimEx(kTargetMovements[level()], g_ngi->_globalMessageQueueList->compact(), -1, -1);
	}

	Popovich::sound_playById(SND_35_004, 1, 0, -1);

	postMessage(MSG_SC35_TARGET_STARTED);
}

// scene35_dartsCtrl_nextStage (4114E0)
void Scene35Darts::nextStage() {
	// scene35_broadcastHiding (4117D0): the last object gets it, then the last that is left
	Command hide;

	hide._cmd = kCmdMessage;
	hide._messageNum = MSG_SC35_ARROWS_HIDE;

	uint count = sceneObjects().size();
	uint last;

	do {
		last = count;

		if (!count)
			break;

		sceneObjects()[count - 1]->handleMessage(&hide);

		count = sceneObjects().size();
	} while (last != count);

	if (needed(level()) > hits(level()) || (flags() & 1))
		return;

	Popovich::sound_stopById(SND_35_004);
	Popovich::sound_playById(kStageSounds[level()], 0, 0, -1);

	flags() |= 1;

	if (level() >= 2) {
		delete _extra;
		_extra = nullptr;

		_target->stopMovementClearAnimEx();
		_target->startMovement(kStageMovements[level()], g_ngi->_globalMessageQueueList->compact(), -1);
	} else {
		_extra = new AniObject(_target);
		_extra->stopMovementClearAnimEx();

		const Common::Point pos = _target->getPos();

		_extra->show1(pos.x, pos.y, kStageMovements[level()], 0);
		_extra->_z = _target->_z - 1;
		_extra->startMovement(kStageMovements[level()], 0, -1);
	}

	level()++;

	postMessage(MSG_SC35_STAGE_DONE);
}

// scene35_dartsCtrl_getTargetPhase (4117A0)
int Scene35Darts::getTargetPhase() const {
	if (_target && _target->currMovement())
		return _target->currMovement()->_curFrame;

	debugC(1, kDebugSceneLogic, "CSc35DartsController::GetTargetPhase: unable to get phase number!!!");

	return -1;
}

// scene35_win (4116F0): the stage that was not finished, 4 when all are
void Scene35Darts::win() {
	int stage = 4;

	for (int i = 2; i >= 0; i--) {
		if (hits(i) < needed(i))
			stage = i + 1;
	}

	Popovich::logicVar_set(kVar_Mishen, stage);

	if (Popovich::logicVar_get(kVar_Mishen) == 4)
		Popovich::logicVar_set(kVar_Dobrynya, 20);

	g_ngi->_gameLoader->preloadScene(SC_35, SC_34);
}

// ---- the dart ----

// scene35_arrow_dtor (4120F0)
Scene35Arrow::~Scene35Arrow() {
	delete _ani;
}

// scene35_arrow_init (412160)
bool Scene35Arrow::init(Scene *scene) {
	AniObject *ani = scene->findAniObjectById(_aniId, -1);

	if (!ani) {
		warning("CSc35Arm::Init : cant find ani obj %i in scene %i", _aniId, scene->_sceneId);
		return false;
	}

	_ani = new AniObject(ani);

	const Common::Point pos = _pos.toPoint2();

	_ani->show1(pos.x, pos.y, MV_SC35_ARROW, 0);
	_ani->startMovement(MV_SC35_ARROW, g_ngi->_globalMessageQueueList->compact(), -1);

	return true;
}

// scene35_arrow_render (4123D0)
void Scene35Arrow::render() {
	// guard: the original uses the animation without a test
	if (!_ani)
		return;

	const Common::Point pos = _pos.toPoint2();

	_ani->setPos(pos.x, pos.y);
	_ani->render();
}

// scene35_arrow_handleMessage (412450): the dart that stuck goes when the stage is over
bool Scene35Arrow::handleMessage(Command *cmd) {
	if (SceneObject::handleMessage(cmd))
		return true;

	if (cmd->_cmd == kCmdMessage && cmd->_messageNum == MSG_SC35_ARROWS_HIDE && _radius != 0.0f) {
		release(true);

		return true;
	}

	return false;
}

// scene35_arrow_onFrame (412260)
void Scene35Arrow::update(int ms) {
	// guard: the original uses the animation without a test
	if (!_ani)
		return;

	if (isMoving()) {
		const int frame = _ani->currMovement()->_curFrame;

		_ani->update(ms);

		Movement *movement = _ani->currMovement();

		if (movement) {
			if (frame != movement->_curFrame) {
				_pos._x = static_cast<double>(_vx) * 0.090909094 + _pos._x;
				_pos._y = static_cast<double>(_vy) * 0.090909094 + _pos._y;
			}
		} else {
			const double dy = _pos._y - 289.0;
			const double dx = _pos._x - 413.0;

			_radius = static_cast<float>(sqrt(pow(dx, 2.0) + pow(dy, 2.0)));

			const float angle = static_cast<float>(atan2(dy / dx, 1.0));

			_angle = angle;

			if (dx < 0.0)
				_angle = static_cast<float>(angle + 3.1415927);

			_phase = g_darts->getTargetPhase();
			_timer = 3000;
		}

		return;
	}

	if (_phase == g_darts->getTargetPhase())
		return;

	_timer -= ms;

	if (_timer < 0)
		_finished = 1;

	const double angle = g_turnDirection * kTurnStep + _angle;

	_angle = static_cast<float>(angle);

	_pos._x = cos(angle) * _radius + 413.0;
	_pos._y = sin(static_cast<double>(_angle)) * _radius - 9.0 + 289.0;

	_phase = g_darts->getTargetPhase();
}

// ---- the arm ----

// scene35_arm_init (411940)
bool Scene35Arm::init(Scene *scene) {
	_ani = scene->findAniObjectById(_aniId, -1);

	if (!_ani) {
		warning("CSc35Arm::Init : cant find ani obj %i in scene %i", _aniId, scene->_sceneId);
		return false;
	}

	reset();

	return true;
}

// scene35_arm_handleMessage (4119A0)
bool Scene35Arm::handleMessage(Command *cmd) {
	const bool result = SceneObject::handleMessage(cmd);

	if (cmd->_messageNum == MSG_SC35_STAGE_DONE) {
		_state |= 1;
		return true;
	}

	if (cmd->_messageNum == MSG_SC35_TARGET_STARTED) {
		reset();
		_state &= ~1;
		return true;
	}

	return result;
}

// scene35_arm_onLDown (411C10)
void Scene35Arm::onLeftDown() {
	if (_state & 7)
		return;

	_state |= 2;

	_ani->startMovement(MV_SC35_ARM, g_ngi->_globalMessageQueueList->compact(), -1);

	Popovich::sound_playById(SND_35_002, 0, 0, -1);
}

// scene35_arm_onFrame (4119F0)
void Scene35Arm::update(int ms) {
	if (_state & 7) {
		if (_state & 2) {
			Movement *movement = _ani->currMovement();

			if (movement && movement->_curFrame == 4)
				throwDart();
		} else if ((_state & 4) && _arrow && !_arrow->isMoving()) {
			if (_arrow->_radius >= 160.0f) {
				_arrow->release(true);

				notifyHit(Common::Point(-1, -1));

				Popovich::sound_playById(SND_35_012, 0, 0, -1);
			} else {
				Popovich::sound_playById(SND_35_003, 0, 0, -1);

				const Common::Point pos = _arrow->getPos();

				notifyHit(Common::Point(g_dartOffset.x + pos.x, g_dartOffset.y + pos.y));
			}
		}
	} else {
		const Common::Point &mouse = g_ngi->_mouseScreenPos;

		_vx = static_cast<float>((static_cast<double>(mouse.x) - static_cast<double>(_x)) * 0.0099999998);
		_vy = static_cast<float>((static_cast<double>(mouse.y) - static_cast<double>(_y)) * 0.0099999998);

		const double step = static_cast<double>(static_cast<uint>(ms));
		const double dx = step * _vx;
		const double dy = step * _vy;

		_x += static_cast<int>(dx + (dx < 0.0 ? -0.5 : 0.5));
		_y += static_cast<int>(dy + (dy < 0.0 ? -0.5 : 0.5));
	}

	if (!_ani->currMovement()) {
		const int x = g_armOffset.x + _x;
		int y = 520;

		if (_y > 300)
			y = static_cast<int>(static_cast<int>(_ani->getFullSize().y) * ((_y - 300.0) * 0.0033333334) + 520.0);

		_ani->show1(x, y, MV_SC35_ARM, 0);
	}

	g_ngi->_mouseScreenPos = Common::Point(_x, _y);
}

// scene35_arm_reset (411FB0)
void Scene35Arm::reset() {
	_vx = 0.0f;
	_vy = 0.0f;

	_ani->show1(435, 519, MV_SC35_ARM, 0);

	_x = 435 - g_armOffset.x;
	_y = 519 - g_armOffset.y;

	setCursorPos(_x, _y);
}

// scene35_arm_throw (411C60)
void Scene35Arm::throwDart() {
	_state = (_state & 0xF9) | 4;

	postMessage(MSG_SC35_ARROW_FLIES);

	const PointD pos(Common::Point(_x + g_dartOffset.x, 520 + g_dartOffset.y));

	_arrow = new Scene35Arrow(ANI_SC35_ARROW, pos, 0, _y - 520);
	_arrow->init(g_ngi->_currentScene);

	sceneObjects().push_back(_arrow);
}

// scene35_arm_notifyHit (411F10): the message goes to every object with the point
void Scene35Arm::notifyHit(const Common::Point &point) {
	_state &= ~4;
	_arrow = nullptr;

	Command cmd;

	cmd._cmd = kCmdMessage;
	cmd._messageNum = MSG_SC35_ARROW_ENDED;
	cmd._x = point.x;
	cmd._y = point.y;

	for (uint i = 0; i < sceneObjects().size(); i++)
		sceneObjects()[i]->handleMessage(&cmd);
}

} // End of anonymous namespace

// scene35_updateCursor (4109A0)
int scene35_updateCursor(int *cursor, int objectId, CObject *arg3) {
	*cursor = PIC_CSR_CROSS;

	return 0;
}

// sceneHandler35 (4109B0)
int sceneHandler35(Command *cmd) {
	if (cmd->_cmd != kCmdMessage)
		return 0;

	for (int i = 0; i < static_cast<int>(sceneObjects().size()); i++) {
		sceneObjects()[i]->handleMessage(cmd);

		if (cmd->_messageNum == kMsgUpdate) {
			// the dart that has been at rest long enough is finished
			Scene35Arrow *arrow = dynamic_cast<Scene35Arrow *>(sceneObjects()[i]);

			if (arrow && arrow->_finished) {
				i--;
				arrow->release(true);
			}
		}
	}

	return 0;
}

// scene35_initScene (410A10)
void scene35_initScene(Scene *scene, const Entrance &entrance) {
	Scene35Darts *darts = new Scene35Darts(ANI_SC35_DARTS, ANI_SC35_FIRE, PIC_SC35_LIGHT, ANI_SC35_PYL,
		Popovich::logicVar_get(kVar_Mishen) - 1);

	g_darts = darts;

	sceneObjects().push_back(darts);
	sceneObjects().push_back(new Scene35Arm(ANI_SC35_ARM));
	sceneObjects().push_back(new Blink(PIC_SC35_LIGHT));
	sceneObjects().push_back(new Hint(1));
}

} // End of namespace Dobrynya

} // End of namespace NGI
