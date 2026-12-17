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

// MSG_SET_Z_300 (42716B)
void Dispatcher::onSetZ300(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onSetZ300");

	warned = true;
}

// MSG_TRY_RIGHT (4267B4)
void Dispatcher::onTryRight(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onTryRight");

	warned = true;
}

// MSG_ENTER_COTTAGE (428B0A)
void Dispatcher::onEnterCottage(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onEnterCottage");

	warned = true;
}

// MSG_CHECK_NOW (428AF3)
void Dispatcher::onCheckNow(Message *msg) {
	static bool warned = false;

	if (!warned)
		warning("STUB/untested: Dispatcher::onCheckNow");

	warned = true;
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

	debug("DT czech a: %d checks, %d failures", t._checks, t._failures);

	return t._failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
