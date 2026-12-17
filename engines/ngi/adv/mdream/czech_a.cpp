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

#include "common/debug.h"
#include "common/events.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/scene.h"
#include "ngi/adv/mdream/dispatcher.h"
#include "ngi/adv/mdream/env.h"
#include "ngi/adv/mdream/inert_env.h"
#include "ngi/adv/mdream/rules.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

Common::Point DispatcherEnv::mousePos() {
	return Common::Point(0, 0);
}

int DispatcherEnv::hitObjectAt(const Common::Point &pos) {
	return 0;
}

// GetCursorPos (40F02A)
Common::Point RuntimeEnv::mousePos() {
	return g_system->getEventManager()->getMousePos();
}

// sub_40E020
int RuntimeEnv::hitObjectAt(const Common::Point &pos) {
	return sceneObjectAt(g_ngi->_currentScene, pos.x, pos.y);
}

// MSG_TEST_DIST: the cursor of the mouse and the light of the door (40F02A)
void Dispatcher::testDistCursor() {
	const Common::Rect view = viewport();
	Common::Point pos = _env->mousePos();
	int cursor = kOverArrow;

	pos.x += view.left;
	pos.y += view.top;

	if (scene()->_sceneId == 288 && _rectCottageDoor.contains(pos)) {
		_hoverObject = _doorObject;
		cursor = kOverHand;
	} else {
		_hoverObject = nullptr;
	}

	// GetCursor: the mouse is not hidden
	if (!_env->cursorVisible())
		return;

	const int id = _env->hitObjectAt(pos);

	if (!id) {
		if (scene()->_sceneId == 1 && _rectStick.contains(pos))
			cursor = kOverHand;
	} else if (handCursorOver(id) != kOverArrow) {
		cursor = handCursorOver(id);
	}

	_env->setCursorOver(cursor);
}

// MSG_TEST_DIST: the raven that flies to the left beyond the screen beats again (41050A)
void Dispatcher::testDistVoronGone() {
	AniObject *voron = objectById(115);

	// crash guard: the exe reads the raven without a test
	if (!voron || !voron->currMovement())
		return;

	const int id = voron->currMovement()->_id;

	if ((id == 116 || id == 143) && voron->pivotX() + _env->aniPivotXY(voron).x + 20 < viewport().left)
		post(115, 1009);
}

// MSG_TEST_DIST: the wall of the basket, after the chain of the blocks E to K (4112B7)
void Dispatcher::testDistBasketWallCzech() {
	if (!_stageWolfStarted || _albumSolvedCount < albumGamesNeeded() || _chapter || _hero->pivotX() >= 100) {
		if (!_stageWolfStarted)
			return;

		AniObject *basket = objectById(188);

		// crash guard: the exe reads the basket without a test
		if (!basket)
			return;

		if (_albumSolvedCount < albumGamesNeeded() || _basketApproachWatch || _chapter == 255 || staticsIdOf(basket) != 209)
			return;

		const int limit = basket->pivotX() + _env->aniPivotXY(basket).x + 80;

		if (!(_hero->_flags & 1) || (_hero->_flags & 8) || (basket->_flags & 1) || _chapter || _hero->pivotX() >= limit)
			return;

		const int id = movementIdOf(_hero);

		if (id != 52 && id != 570 && id != 573 && id != 566 && id != 275 && id != 284 && id != 286 && id != 289 && id != 598 && id != 291) {
			_env->aniMoveToStaticChain(_hero, _heroStateId);
			post(2, 1020);
		}

		return;
	}

	if (!(_hero->_flags & 1) || (_hero->_flags & 8))
		return;

	const int id = movementIdOf(_hero);

	if (id != 52 && id != 570 && id != 573 && id != 275 && id != 284 && id != 286 && id != 289 && id != 598 && id != 291) {
		_env->aniMoveToStaticChain(_hero, _heroStateId);
		post(2, 1020);
	}
}

// MSG_TEST_DIST: the pot carrier clicked the bear from the left and is now far enough (41442D)
void Dispatcher::testDistPotCarrierRight() {
	AniObject *bear = objectById(163);

	// crash guard: the exe reads the bear without a test
	if (!bear)
		return;

	if (currSize(_hero).x / 2 + _hero->pivotX() < bear->pivotX() - currSize(bear).x / 2 - 100) {
		_potCarrierRight = 0;
		post(0, 1003, 700, 360, 1);
		_bearGivePotWatch = 1;
	}
}

// MSG_SET_Z_300 (42716B)
void Dispatcher::onSetZ300(Message *msg) {
	// crash guard: the exe reads g_hero without a test
	if (_hero)
		_hero->_z = 256;
}

// MSG_TRY_RIGHT (4267B4)
void Dispatcher::onTryRight(Message *msg) {
	// crash guard: the exe reads g_hero without a test
	if (_hero && _hero->pivotX() < 500)
		post(2, 1019);
}

// MSG_ENTER_COTTAGE (428B0A): the boy walks to the stick of the cottage
void Dispatcher::onEnterCottage(Message *msg) {
	heroPose(31, 24, 27);
	_stanceGoDefault = 7;
	_stanceStopDefault = 3;
	_stanceStateDefault = 11;
	_inputEnabled = 1;
	_cottageEnterWatch = 1;
	post(2, 1003, 50 - viewport().left, 370, 17);	// the stick spot dword_468A40
	_stickWalkStarted = 1;
}

// MSG_CHECK_NOW (428AF3)
void Dispatcher::onCheckNow(Message *msg) {
	if (_overlayObject)
		_overlayObject->isSolved();
}

namespace {

// records the calls into the rest of the game; the messages the handlers post are noted, not run
class CzechAEnv : public InertEnv {
public:
	void tickTimersAndSounds(Message *msg) override {
		if (!_top) {
			_top = true;
			return;
		}

		_log += Common::String::format("post(%d,%d", msg->_parentId & 0xFFFF, msg->_cmd);

		if (msg->_x || msg->_y || msg->_z)
			_log += Common::String::format(",%d,%d,%d", msg->_x, msg->_y, msg->_z);

		_log += ") ";
		msg->_cmd = 9999;
	}
	int crtRand() override {
		return _rand;
	}
	void cdFadeStep(int mode) override {
	}
	bool heroFacesRight() override {
		return false;
	}
	int computeScroll(int scroll) override {
		return scroll;
	}
	bool aniPixelOverlap(AniObject *ani, AniObject *other) override {
		return _overlap;
	}
	void aniSetStepMotion(AniObject *ani, int x, int y, int stepX, int stepY, int flag) override {
		_log += Common::String::format("step(%d,%d,%d,%d,%d) ", ani->_id, x, y, stepX, stepY);
	}
	void aniGotoMovementEnd(AniObject *ani) override {
		_log += Common::String::format("end(%d) ", ani->_id);
	}
	void aniMoveToStaticChain(AniObject *ani, int staticId) override {
		_log += Common::String::format("chain(%d,%d) ", ani->_id, staticId);
	}
	void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) override {
		_log += Common::String::format("queue(%d,", ani->_id);

		if (queue) {
			_log += Common::String::format("n=%u", queue->getCount());
			_lastQueue = queue->getCount() ? queue : nullptr;
		} else {
			_log += "-";
		}

		_log += ") ";

		if (queue != _lastQueue)
			delete queue;
	}
	void aniShow2(AniObject *ani, int x, int y, int movementId) override {
		_log += Common::String::format("show(%d,%d,%d,%d) ", ani->_id, x, y, movementId);
	}
	void aniUpdate(AniObject *ani) override {
		ani->_flags &= ~1;
		_log += "update ";
	}
	void aniSetFlags10(AniObject *ani, bool on) override {
		_log += Common::String::format("back(%d) ", on);
	}
	void aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) override {
		_log += Common::String::format("start(%d,%d) ", ani->_id, movementId);
	}
	void timerDisarm(TimedCommand *timer) override {
		_log += "disarm ";
	}
	void timerSetCounter(TimedCommand *timer, int value) override {
	}
	void timerSetCount(TimedCommand *timer, int count) override {
		_log += Common::String::format("count(%d) ", count);
	}
	int timerCounter(TimedCommand *timer) override {
		return _counter;
	}
	void queueNext(MessageQueue *queue) override {
		_log += Common::String::format("next(n=%u) ", queue->getCount());
		delete queue;
	}
	int cdCurrentTrack() override {
		return _track;
	}
	void cdQueueTrack(int track) override {
		_log += Common::String::format("track(%d) ", track);
	}
	Common::Point aniPivotXY(AniObject *ani) override {
		return Common::Point(0, 0);
	}
	Common::Point mousePos() override {
		return _mouse;
	}
	int hitObjectAt(const Common::Point &pos) override {
		return _hit;
	}
	bool cursorVisible() override {
		return _visible;
	}
	void setCursorOver(int kind) override {
		_log += Common::String::format("over(%d) ", kind);
	}

	Common::String _log;
	MessageQueue *_lastQueue = nullptr;
	bool _top = false;
	bool _overlap = false;
	bool _visible = true;
	int _rand = 0;
	int _counter = 0;
	int _track = -1;
	int _hit = 0;
	Common::Point _mouse;
};

struct CzechATest {
	CzechATest() : _dispatcher(&_env) {
		_dispatcher._cameraFollowOn = 0;
	}
	~CzechATest() {
		_dispatcher._hero = nullptr;
		delete _env._lastQueue;
	}

	AniObject *ani(int id) {
		return g_ngi->_currentScene->findAniObjectByCopy(id);
	}

	void place(int id, int x, int y) {
		AniObject *object = ani(id);

		if (object) {
			object->setPivotX(x);
			object->setPivotY(y);
		}
	}

	void run(int kind, int parent = 0, int x = 0, int y = 0, int z = 0) {
		_env._log.clear();
		_env._top = false;

		Message message(parent, kind, x, y, z, 1, 0, 0, 0);

		_dispatcher.handle(&message, false);
	}

	void expect(const char *name, bool ok) {
		_checks++;

		if (!ok) {
			warning("DT czech a: %s", name);
			_failures++;
		}
	}

	// the log has the word (the text is part of the log)
	void has(const char *name, const char *word) {
		_checks++;

		if (!_env._log.contains(word)) {
			warning("DT czech a: %s: '%s' is not in '%s'", name, word, _env._log.c_str());
			_failures++;
		}
	}

	void hasNot(const char *name, const char *word) {
		_checks++;

		if (_env._log.contains(word)) {
			warning("DT czech a: %s: '%s' is in '%s'", name, word, _env._log.c_str());
			_failures++;
		}
	}

	void check(const char *name, const char *expected) {
		_checks++;

		if (_env._log != expected) {
			warning("DT czech a: %s: got '%s' expected '%s'", name, _env._log.c_str(), expected);
			_failures++;
		}
	}

	CzechAEnv _env;
	Dispatcher _dispatcher;
	int _checks = 0;
	int _failures = 0;
};

// the cursor over the objects (MSG_TEST_DIST 40F02A) and MSG_MOUSE_MOVE without the door
void testCursor(CzechATest &t) {
	Dispatcher &d = t._dispatcher;
	const Common::Rect view = g_ngi->_sceneRect;
	const int hit[] = { 54, 115, 255 };
	const int hand[] = { 2, 163, 188, 305, 340, 353, 356, 357, 358, 359, 360, 464, 470, 474, 476, 629, 649, 666 };
	const int arrow[] = { 1, 53, 55, 114, 116, 254, 256, 304, 341, 361, 1000 };

	d._hero = t.ani(2);
	t.place(2, 4050, 363);

	for (uint i = 0; i < ARRAYSIZE(hit); i++) {
		t._env._hit = hit[i];
		t.run(214);
		t.check("214 cursor hit", "over(2) back(0) ");
	}

	for (uint i = 0; i < ARRAYSIZE(hand); i++) {
		t._env._hit = hand[i];
		t.run(214);
		t.check("214 cursor hand", "over(1) back(0) ");
	}

	for (uint i = 0; i < ARRAYSIZE(arrow); i++) {
		t._env._hit = arrow[i];
		t.run(214);
		t.check("214 cursor arrow", "over(0) back(0) ");
	}

	// no object: the stick spot of the forest has the hand
	t._env._hit = 0;
	t._env._mouse = Common::Point(240 - view.left, 300 - view.top);
	t.run(214);
	t.check("214 stick spot", "over(1) back(0) ");
	t._env._mouse = Common::Point(300 - view.left, 300 - view.top);
	t.run(214);
	t.check("214 beside the stick spot", "over(0) back(0) ");

	// the hidden mouse cursor is left alone
	t._env._visible = false;
	t._env._hit = 54;
	t.run(214);
	t.check("214 cursor hidden", "back(0) ");
	t._env._visible = true;

	// the door of the cottage: the hand and the hover object come from this message
	Scene *forest = g_ngi->_currentScene;
	Scene *cottage = g_ngi->findScene(288);

	t.expect("the cottage scene", cottage != nullptr);

	if (cottage) {
		g_ngi->_currentScene = cottage;
		t._env._hit = 0;
		t._env._mouse = Common::Point(220 - view.left, 100 - view.top);
		t.run(214);
		t.check("214 door", "over(1) back(0) ");
		t.expect("214 door hover", d._doorObject && d._hoverObject == d._doorObject);
		t._env._mouse = Common::Point(300 - view.left, 100 - view.top);
		t.run(214);
		t.check("214 beside the door", "over(0) back(0) ");
		t.expect("214 beside the door hover", d._hoverObject == nullptr);

		// MSG_MOUSE_MOVE leaves the hover object to MSG_TEST_DIST
		d._hoverObject = d._doorObject;
		t.run(2000, 0, 300 - view.left, 100 - view.top);
		t.expect("2000 without the overlay", d._hoverObject == d._doorObject);
		d._hoverObject = nullptr;
		g_ngi->_currentScene = forest;
	}

	t._env._hit = 0;
	d._hero = nullptr;
}

// a movement of the object that is none of the two ids
Movement *movementExcept(AniObject *ani, int idA, int idB) {
	for (uint i = 0; i < ani->_movements.size(); i++) {
		Movement *movement = ani->_movements[i];

		if (movement && movement->_id != idA && movement->_id != idB)
			return movement;
	}

	return nullptr;
}

// MSG_TEST_DIST: the blocks that the exe of 1999 changed
void testDist(CzechATest &t) {
	Dispatcher &d = t._dispatcher;
	AniObject *boy = t.ani(2);
	AniObject *bear = t.ani(163);
	AniObject *voron = t.ani(115);
	AniObject *wolf = t.ani(255);
	AniObject *basket = t.ani(188);
	const Common::Rect view = g_ngi->_sceneRect;

	t._env._visible = false;
	d._hero = boy;
	d._inputEnabled = 1;
	d._stumpPassed = 1;
	d._bearPassed = 1;
	t.place(2, 4050, 363);
	t.place(163, 2640, 390);
	t.place(255, -200, 360);
	t.place(115, 100, 130);
	t.place(188, 1900, 380);

	// d: the flag of the front layer changes at 5110
	t.place(54, 9000, 392);
	t.place(2, 5115, 363);
	t.run(214);
	t.check("214 5110", "back(0) ");
	t.place(2, 4500, 363);
	t.run(214);
	t.check("214 4500", "back(1) ");
	t.place(2, 4050, 363);

	// c and k: the raven that left the screen at the left beats again, the chain ends there
	Movement *flight = voron->getMovement(116);

	t.expect("the raven flight", flight != nullptr);

	if (flight) {
		Movement *saved = voron->currMovement();

		d._chapter = 115;
		t.place(2, 3500, 363);
		t.place(115, view.left - 400, 130);
		voron->setCurMovement(flight);
		t.run(214);
		t.has("214 raven left", "post(115,1009) ");
		t.place(115, view.left + 400, 130);
		t.run(214);
		t.hasNot("214 raven in view", "post(115,1009)");
		voron->setCurMovement(saved);
		t.place(115, 100, 130);
		d._chapter = 0;
	}

	// i: the raven chapter reacts to the boy near the start only while the timer counts
	d._chapter = 115;
	t.place(2, 2000, 363);
	t._env._counter = 0;
	t.run(214);
	t.hasNot("214 raven end without the counter", "post(115,1008)");
	t._env._counter = 7;
	t.run(214);
	t.has("214 raven end", "post(115,1008) ");
	d._chapter = 0;

	// k: the raven chapter keeps the chain from the later blocks
	d._stageWolfStarted = 0;
	d._bearPassed = 1;
	d._heroLeftOfLookZone = 1;
	d._heroRightOfLookZone = 0;
	t.place(2, 1595, 363);
	t.run(214);
	t.has("214 squirrels look", "next(");
	d._heroLeftOfLookZone = 1;
	d._heroRightOfLookZone = 0;
	d._chapter = 115;
	t._env._counter = 0;
	t.run(214);
	t.hasNot("214 no look in the raven chapter", "next(");
	d._chapter = 0;
	d._heroLeftOfLookZone = 0;
	d._heroRightOfLookZone = 0;
	t._env._counter = 7;

	// b: the wall of the basket after the chain
	Statics *whole = basket ? basket->getStatic(209) : nullptr;

	t.expect("the basket statics", whole != nullptr);

	if (whole) {
		Statics *saved = basket->currStatics();
		const int flags = boy->_flags;
		const int needed = d.albumGamesNeeded();

		basket->setCurStatics(whole);
		boy->_flags = (flags | 1) & ~8;
		d._stageWolfStarted = 1;
		d._albumSolvedCount = needed;
		d._heroStateId = 11;
		t.place(2, 1500, 363);
		t.run(214);
		t.has("214 wall", "chain(2,11) post(2,1020) ");
		t.place(2, 2100, 363);
		t.run(214);
		t.hasNot("214 beyond the wall", "post(2,1020)");
		t.place(2, 1500, 363);
		d._albumSolvedCount = needed - 1;
		t.run(214);
		t.hasNot("214 wall without the games", "post(2,1020)");
		d._albumSolvedCount = needed;
		d._chapter = 255;
		t.run(214);
		t.hasNot("214 wall in the wolf chapter", "post(2,1020)");
		d._chapter = 0;
		d._basketApproachWatch = 1;
		t.run(214);
		t.hasNot("214 wall of the basket watch", "post(2,1020)");
		d._basketApproachWatch = 0;

		// the wall runs after the wolf approach has acted
		t.place(255, 1600, 360);
		t.run(214);
		t.has("214 wall after the wolf", "post(255,1004) chain(2,11) post(2,1020) ");
		t.place(255, -200, 360);

		// the left wall: no basket is needed below x 100
		basket->setCurStatics(saved);
		t.place(2, 50, 363);
		t.run(214);
		t.has("214 left wall", "chain(2,11) post(2,1020) ");
		boy->_flags = flags & ~9;
		t.run(214);
		t.hasNot("214 left wall standing", "post(2,1020)");
		boy->_flags = flags;
		basket->setCurStatics(saved);
		d._stageWolfStarted = 0;
		d._albumSolvedCount = 0;
		d._heroStateId = 0;
	}

	t.place(2, 4050, 363);

	// h: the flag of the pot in the basket is no more
	d._basketApproachWatch = 1;
	d._stageBasketDone = 1;
	d._heroStateId = 276;
	d._basketStartBlocked = 1;
	t.place(2, 1800, 363);
	t.run(214);
	t.has("214 basket watch", "post(0,1060) ");
	t.expect("214 basket watch flag", d._basketStartBlocked == 1 && !d._basketApproachWatch);
	d._stageBasketDone = 0;
	d._heroStateId = 0;
	d._basketStartBlocked = 1;
	t.place(2, 4050, 363);

	// f: the wolf attack watch
	d._wolfAttackWatch = 1;
	t.place(2, 2500, 363);
	t.run(214);
	t.has("214 R boy", "post(255,1052) ");
	t.expect("214 R boy flag", !d._wolfAttackWatch);

	d._hero = bear;
	d._wolfAttackWatch = 1;
	t.place(163, view.left - 500, 390);
	t.run(214);
	t.has("214 R bear left", "post(255,1052) ");
	t.expect("214 R bear left flag", !d._wolfAttackWatch);

	// the same bear at x 2500 on the screen: only the wolf touching it makes the wolf beat
	Movement *run = wolf ? movementExcept(wolf, 120, 529) : nullptr;

	t.expect("the wolf movement", run != nullptr);

	if (run) {
		Movement *saved = wolf->currMovement();

		wolf->setCurMovement(run);

		const int heroHalf = Dispatcher::currSize(bear).x / 2;
		const int wolfHalf = Dispatcher::currSize(wolf).x / 2;

		d._wolfAttackWatch = 1;
		t.place(163, view.left + 500, 390);
		t.place(255, view.left + 500 + heroHalf + wolfHalf + 5, 360);
		t.run(214);
		t.hasNot("214 R bear wolf 5 apart", "post(255,1009");
		t.place(255, view.left + 500 + heroHalf + wolfHalf - 5, 360);
		t.run(214);
		t.has("214 R bear wolf touches", "end(255) post(255,1009,0,0,1) ");

		// the boy keeps the gap of ten
		d._hero = boy;
		d._wolfAttackWatch = 1;
		t.place(2, view.left + 500, 363);
		t.place(255, view.left + 500 + Dispatcher::currSize(boy).x / 2 + wolfHalf + 5, 360);
		t.run(214);
		t.has("214 R boy wolf 5 apart", "end(255) post(255,1009,0,0,1) ");
		wolf->setCurMovement(saved);
	}

	d._wolfAttackWatch = 0;
	d._hero = boy;
	t.place(2, 4050, 363);
	t.place(255, -200, 360);
	t.place(163, 2640, 390);

	// e: the pot carrier that clicked the bear from its left side
	d._potCarrierRight = 1;
	d._bearGivePotWatch = 0;
	t.place(2, 1000, 363);
	t.run(214);
	t.has("214 T carrier", "post(0,1003,700,360,1) ");
	t.expect("214 T carrier state", !d._potCarrierRight && d._bearGivePotWatch == 1);
	d._bearGivePotWatch = 0;
	d._potCarrierRight = 1;
	t.place(2, 2600, 363);
	t.run(214);
	t.hasNot("214 T carrier near", "post(0,1003");
	t.expect("214 T carrier near state", d._potCarrierRight == 1 && !d._bearGivePotWatch);
	d._potCarrierRight = 0;

	// the bear gives the pot 100 pixels sooner and the stance is reset
	d._bearGivePotWatch = 1;
	d._stanceGoDefault = 0;
	d._heroStateId = 0;
	t.place(2, 2640 - Dispatcher::currSize(bear).x / 2 - 100 - Dispatcher::currSize(boy).x / 2 - 1, 363);
	t.run(214);
	t.hasNot("214 T far", "disarm");
	t.place(2, 2640 - Dispatcher::currSize(bear).x / 2 - 100 - Dispatcher::currSize(boy).x / 2, 363);
	t.run(214);
	t.has("214 T", "disarm queue(2,n=");
	t.expect("214 T state", !d._bearGivePotWatch && !d._inputEnabled && d._stanceGoDefault == 7 && d._stanceStopDefault == 3
		&& d._stanceStateDefault == 11 && d._heroStateId == 11 && d._heroStopId == 3 && d._heroGoId == 7);
	d._inputEnabled = 1;

	t.place(2, 4050, 363);
	t._env._visible = true;
	d._hero = nullptr;
}

// MSG_TEST_HIT_BOY, MSG_BASKET_HITS and MSG_WOLF_SCARES_BOY
void testHits(CzechATest &t) {
	Dispatcher &d = t._dispatcher;
	AniObject *boy = t.ani(2);
	AniObject *bear = t.ani(163);

	t._env._visible = false;
	d._hero = boy;
	d._inputEnabled = 1;
	t.place(2, 4050, 363);

	// 79: the wolf hits the bear, the count of its attacks starts again
	d._chapter = 255;
	d._wolfAttackCount = 3;
	t._env._overlap = true;
	t.run(79, 255);
	t.check("79 wolf hits the boy", "post(0,842) post(255,1065) ");
	t.expect("79 boy keeps the count", d._wolfAttackCount == 3);
	d._hero = bear;
	t.run(79, 255);
	t.check("79 wolf hits the bear", "post(0,842) post(255,1065) ");
	t.expect("79 bear count", d._wolfAttackCount == 0);
	t._env._overlap = false;
	d._wolfAttackCount = 3;
	t.run(79, 255);
	t.check("79 wolf apart", "");
	t.expect("79 apart count", d._wolfAttackCount == 3);
	d._chapter = 0;
	d._wolfAttackCount = 0;
	d._hero = boy;

	// 205: the squirrels stop before the boy takes the queue of the fall
	d._stageBasketDone = 0;
	t.run(205);
	t.has("205 squirrels", "end(2) queue(216,-) queue(228,-) queue(2,n=");
	t.has("205 carefull", "count(120) ");
	d._stageBasketDone = 1;
	t.run(205);
	t.hasNot("205 done squirrels", "queue(216");
	t.has("205 done", "end(2) queue(2,n=");
	d._stageBasketDone = 0;

	// 764: the wolf scares the boy in the left part of the forest only
	t._env._counter = 37;
	t.place(2, 1500, 363);
	t.run(764);
	t.check("764", "post(2,1019) ");
	t.expect("764 stance", d._heroStateId == 31 && d._heroStopId == 24 && d._heroGoId == 27);
	t.place(2, 2000, 363);
	t.run(764);
	t.check("764 right part", "");
	t.place(2, 1999, 363);
	t.run(764);
	t.check("764 edge", "post(2,1019) ");
	d._hero = bear;
	t.place(163, 1500, 390);
	t.run(764);
	t.check("764 bear", "");
	t.place(163, 2640, 390);
	d._hero = boy;
	t._env._counter = 36;
	t.place(2, 1500, 363);
	t.run(764);
	t.check("764 early", "");

	t.place(2, 4050, 363);
	t._env._counter = 7;
	t._env._visible = true;
	d._hero = nullptr;
}

// an album game that counts the calls
class CountOverlay : public AlbumOverlay {
public:
	void render() override {
	}
	bool mouseUp(const Common::Point &pos) override {
		return true;
	}
	bool mouseDown(const Common::Point &pos) override {
		return true;
	}
	bool mouseMove(const Common::Point &pos) override {
		return true;
	}
	void autoCheck() override {
		_auto++;
	}
	bool isSolved() override {
		_solved++;

		return false;
	}

	int _auto = 0;
	int _solved = 0;
};

// MSG_SET_Z_300, MSG_TRY_RIGHT, MSG_ENTER_COTTAGE and MSG_CHECK_NOW
void testNewKinds(CzechATest &t) {
	Dispatcher &d = t._dispatcher;
	AniObject *boy = t.ani(2);
	const Common::Rect view = g_ngi->_sceneRect;

	t._env._visible = false;
	d._hero = boy;

	// 1121: the boy is drawn in front of the door
	boy->_z = 0;
	t.run(1121);
	t.check("1121", "");
	t.expect("1121 z", boy->_z == 256);
	d._hero = nullptr;
	t.run(1121);
	t.check("1121 without the boy", "");
	d._hero = boy;

	// 3335: the boy takes a step to the right near the left edge
	t.place(2, 400, 363);
	t.run(3335);
	t.check("3335", "post(2,1019) ");
	t.place(2, 499, 363);
	t.run(3335);
	t.check("3335 edge", "post(2,1019) ");
	t.place(2, 500, 363);
	t.run(3335);
	t.check("3335 right", "");
	d._hero = nullptr;
	t.run(3335);
	t.check("3335 without the boy", "");
	d._hero = boy;

	// 3444: the stance of the stick and the walk to the spot
	d._heroStateId = 0;
	d._heroStopId = 0;
	d._heroGoId = 0;
	d._stanceGoDefault = 0;
	d._stanceStopDefault = 0;
	d._stanceStateDefault = 0;
	d._inputEnabled = 0;
	d._cottageEnterWatch = 0;
	d._stickWalkStarted = 0;
	t.run(3444);
	t.check("3444", Common::String::format("post(2,1003,%d,370,17) ", 50 - view.left).c_str());
	t.expect("3444 stance", d._heroStateId == 31 && d._heroStopId == 24 && d._heroGoId == 27);
	t.expect("3444 defaults", d._stanceGoDefault == 7 && d._stanceStopDefault == 3 && d._stanceStateDefault == 11);
	t.expect("3444 flags", d._inputEnabled == 1 && d._cottageEnterWatch == 1 && d._stickWalkStarted == 1);
	d._cottageEnterWatch = 0;
	d._stickWalkStarted = 0;

	// 3555: the overlay checks itself
	CountOverlay overlay;

	d._overlayObject = &overlay;
	t.run(3555);
	t.check("3555", "");
	t.expect("3555 calls", overlay._solved == 1 && overlay._auto == 0);
	d._overlayObject = nullptr;
	t.run(3555);
	t.expect("3555 without the game", overlay._solved == 1);

	// the kinds are not for the build of 1997 (the routing test covers it)
	d._hero = nullptr;
	t._env._visible = true;
}

// MSG_END_START, MSG_BEAT of the raven and MSG_HIT
void testStarts(CzechATest &t) {
	Dispatcher &d = t._dispatcher;
	AniObject *boy = t.ani(2);
	const Common::Rect view = g_ngi->_sceneRect;
	const int flags = boy->_flags;

	t._env._visible = false;
	d._hero = boy;

	// 1006: the raven chapter rings the sound 781, the bear chapter keeps the music that plays
	d._heroStateId = 11;
	t.run(1006, 115);
	t.check("1006 raven", "post(2,1002) post(115,1009) post(0,781) ");
	t.expect("1006 raven state", d._chapter == 115 && d._inputEnabled == 1 && d._opponentObject == t.ani(115));
	d._heroStateId = 0;
	t._env._track = 7;
	t.run(1006, 163);
	t.check("1006 bear", "track(15) ");
	t.expect("1006 bear state", d._chapter == 163 && d._walkRightAllowed == 1 && d._walkLeftAllowed == 0);
	t._env._track = 15;
	t.run(1006, 163);
	t.check("1006 bear playing", "");
	t._env._track = -1;
	t.run(1006, 188);
	t.check("1006 basket", "post(246,1009) disarm count(12) ");
	d._chapter = 0;
	d._cameraFollowOn = 0;

	// 1009: the raven comes from 170 pixels left of the screen
	d._chapter = 115;
	d._ravenDiveRandom = 0;
	d._hero = nullptr;
	t.run(1009, 115);
	t.expect("1009 queue", t._env._lastQueue && t._env._lastQueue->getCommandByIndex(1)
		&& t._env._lastQueue->getCommandByIndex(1)->_x == view.left - 170 && t._env._lastQueue->getCommandByIndex(1)->_y == 200);
	d._hero = boy;
	d._chapter = 0;

	// 1007: the basket does not start by the hit and the bear gives no music
	boy->_flags = 4;
	d._heroStateId = 276;
	d._basketStartBlocked = 0;
	d._inputEnabled = 1;
	t.place(2, 2000, 363);
	t.place(188, 1900, 380);
	t.run(1007, 2);
	t.has("1007 pot", "queue(2,n=");
	t.expect("1007 pot queue", t._env._lastQueue && t._env._lastQueue->getCount()
		&& t._env._lastQueue->getCommandByIndex(t._env._lastQueue->getCount() - 1)->_messageNum != 1004
		&& t._env._lastQueue->getCommandByIndex(t._env._lastQueue->getCount() - 1)->_parentId != 305);
	boy->_flags = flags;
	d._heroStateId = 0;
	d._basketStartBlocked = 1;
	d._bearClimbArmed = 1;
	d._walkRightAllowed = 0;
	t.run(1007, 163);
	t.has("1007 bear ride", "queue(2,n=");
	t.hasNot("1007 bear ride music", "track(");
	t.expect("1007 bear ride state", !d._bearClimbArmed && d._walkRightAllowed == 1);
	d._walkRightAllowed = 1;
	d._inputEnabled = 1;

	t.place(2, 4050, 363);
	t._env._visible = true;
	d._hero = nullptr;
}

} // End of anonymous namespace

// the self test of the kinds of this part, the game data of the exe of 1999
bool selfTestCzechA() {
	if (!czechRules()) {
		debug("DT czech a: the game data of the exe of 1999 is needed");

		return false;
	}

	CzechATest t;

	if (!t.ani(2) || !t.ani(163) || !t.ani(115) || !t.ani(255) || !t.ani(54)) {
		warning("DT czech a: the forest scene is not loaded");

		return false;
	}

	testCursor(t);
	testDist(t);
	testHits(t);
	testNewKinds(t);
	testStarts(t);

	debug("DT czech a: %d checks, %d failures", t._checks, t._failures);

	return t._failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
