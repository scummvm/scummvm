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

#include "common/array.h"
#include "common/debug.h"
#include "common/ptr.h"
#include "common/str.h"
#include "graphics/cursorman.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/adv/barmalei/core.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/hero.h"
#include "ngi/adv/barmalei2000/parrot.h"
#include "ngi/adv/barmalei2000/tools.h"

namespace NGI {
namespace DT {

namespace {

// the parrot runs on a core that does nothing; the scene is the library scene of the project
class TestCore : public Barmalei::Core {
public:
	void tick() override {}
	void post(Message *message, bool owned) override {
		if (owned)
			delete message;
	}
};

// a small generator of its own, so that the cases do not depend on the engine
class Rng {
public:
	explicit Rng(uint32 seed) : _state(seed) {}

	uint32 next() {
		_state = _state * 1664525u + 1013904223u;

		return _state >> 8;
	}

	// a value from lo to hi
	int range(int lo, int hi) {
		return lo + static_cast<int>(next() % static_cast<uint32>(hi - lo + 1));
	}

	bool chance(int percent) {
		return range(0, 99) < percent;
	}

private:
	uint32 _state;
};

Common::String join(const Common::Array<int> &values) {
	Common::String text;

	for (uint i = 0; i < values.size(); i++)
		text += Common::String::format(i ? ",%d" : "%d", values[i]);

	return text.empty() ? Common::String("-") : text;
}

struct Harness;

// the parrot with its effects written down; the dice are the list of the case, then 0, 1, 2 ...
class TestParrot : public Barmalei2000::Parrot {
public:
	explicit TestParrot(Barmalei::Core &game) : Barmalei2000::Parrot(game) {}

	AniObject *_real = nullptr;
	Common::Array<int> _dice;
	uint _diceUsed = 0;
	int _extra = 0;
	Common::Array<int> _sounds;
	Common::Array<int> _soundMs;
	bool _heroSpeaks = false;
	Common::String _events;
	int _queueSource = 0;
	int _queueFlag = 0;
	uint _queueCount = 0;

	void log(const Common::String &text) {
		if (!_events.empty())
			_events += ";";

		_events += text;
	}

	Common::String name(AniObject *ani) const {
		return !ani ? Common::String("0") : ani == _real ? Common::String("P") : Common::String::format("%p", static_cast<void *>(ani));
	}

	Common::String describe(MessageQueue *queue) {
		if (!queue)
			return "null";

		Common::String text = Common::String::format("q%d.%d", _queueSource, _queueFlag);
		bool object = true;

		for (uint i = 0; i < queue->getCount(); i++)
			object = object && queue->getCommandByIndex(i)->_parentId == _real->_id;

		if (_queueSource == 1102) {
			Command *c0 = queue->getCommandByIndex(0);

			text += Common::String::format(".c0=%d/%d/%d.c3=%d.add=%u", c0->_x, c0->_y, c0->_z, queue->getCommandByIndex(3)->_messageNum,
				queue->getCount() - _queueCount);
		} else if (_queueSource == 3958 || _queueSource == 3959) {
			text += Common::String::format(".c1=%d.obj=%d", queue->getCommandByIndex(1)->_z, object ? 1 : 0);
		} else {
			text += Common::String::format(".obj=%d", object ? 1 : 0);
		}

		return text;
	}

	int rollDice() override {
		int value;

		if (_diceUsed < _dice.size())
			value = _dice[_diceUsed++];
		else
			value = _extra++;

		log(Common::String::format("dice,%d", value));

		return value;
	}

	void startMovement(AniObject *ani, int movementId) override {
		log(Common::String::format("start,%s,%d", name(ani).c_str(), movementId));
	}

	void stepMove(AniObject *ani, int stepX, int stepY) override {
		log(Common::String::format("step,%s,%d,%d", name(ani).c_str(), stepX, stepY));
	}

	void setStatic(AniObject *ani, int staticsId) override {
		log(Common::String::format("static,%s,%d", name(ani).c_str(), staticsId));
	}

	void setPosition(AniObject *ani, int x, int y) override {
		log(Common::String::format("pos,%s,%d,%d", name(ani).c_str(), x, y));
	}

	void placeAt(AniObject *ani, int x, int y, int movementId) override {
		log(Common::String::format("place,%s,%d,%d,%d", name(ani).c_str(), x, y, movementId));
	}

	void updateAni(AniObject *ani) override {
		log(Common::String::format("update,%s", name(ani).c_str()));
	}

	void runQueue(AniObject *ani, MessageQueue *queue) override {
		log(Common::String::format("queue,%s,%s", name(ani).c_str(), describe(queue).c_str()));
		delete queue;
	}

	MessageQueue *libraryQueue(int queueId, int flag) override {
		MessageQueue *queue = Barmalei2000::Parrot::libraryQueue(queueId, flag);

		_queueSource = queueId;
		_queueFlag = flag;
		_queueCount = queue ? queue->getCount() : 0;

		return queue;
	}

	int soundDuration(int soundId) override {
		for (uint i = 0; i < _sounds.size(); i++) {
			if (_sounds[i] == soundId)
				return _soundMs[i];
		}

		return -1;
	}

	bool heroSpeaks() override {
		return _heroSpeaks;
	}

	void fadeOut(int aniId) override {
		log(Common::String::format("fade,%d", aniId));
	}

	void post(Message *message) override {
		log(Common::String::format("post,%d,%d,%d,%d,%d,%d,%d,%d,%d", message->_parentId, message->_cmd, message->_x, message->_y, message->_z,
			message->_wait, message->_sceneClickX, message->_sceneClickY, message->_invId));
		delete message;
	}

	void flyIn(int leftward) {
		flyInFromLeft(leftward);
	}

	// the state as the model of the exe prints it
	Common::String state(const Message *message) {
		const int v[22] = {
			_mode, _airborne, _activated, _leftEdgeFree, _rightEdgeFree, _loopCount, _altPose, _speechCount, _speechIndex,
			_speechFlags, _queueBusy, _ceilingY, _fallLimitY, _followDist, _leftLimit, _rightLimit, _hoverOffset, _fallStep, _perchX,
			_perchTol, _talkChance, _speed
		};
		const char *names[22] = {
			"mode", "air", "act", "lfree", "rfree", "loops", "alt", "count", "idx", "flags", "busy", "ceil", "fall",
			"follow", "lleft", "lright", "hover", "fstep", "perchx", "perchtol", "talk", "speed"
		};
		Common::String text;

		for (int i = 0; i < 22; i++)
			text += Common::String::format(i ? " %s=%d" : "%s=%d", names[i], v[i]);

		Common::Array<int> used;

		for (int i = 0; i < kSpeechMax; i++)
			used.push_back(_speechUsed[i]);

		text += " used=" + join(used);
		text += Common::String::format(" hasani=%d az=%d ashadow=%d", _ani ? 1 : 0, static_cast<int>(_real->_z), _real->_shadowsOn);

		if (_speechIds && _speechCount > 0 && _speechCount <= kSpeechMax) {
			Common::Array<int> ids;

			for (int i = 0; i < _speechCount; i++)
				ids.push_back(_speechIds[i]);

			text += " ids=" + join(ids);
		}

		if (_speechGate && _speechCount > 0 && _speechCount <= kSpeechMax) {
			Common::Array<int> gate;

			for (int i = 0; i < _speechCount; i++)
				gate.push_back(_speechGate[i]);

			text += " gate=" + join(gate);
		}

		if (message)
			text += Common::String::format(" z=%d", message->_z);

		return text;
	}

	friend struct Harness;
};

const int kMovementIds[5] = { 1093, 213, 1046, 1037, 1038 };
const int kSpeechPool = 12;

// the objects of a case and the lists that the case takes from the project
struct Harness {
	TestCore _core;
	TestParrot _parrot;
	AniObject _hero;
	Rng _rng;
	Barmalei::Scene *_library = nullptr;
	uint16 _ids[17];
	int _gate[17];
	uint _cases = 0;
	Common::Array<int> _movementIds;
	Common::Array<int> _movementDurations;
	Common::Array<int> _movementPrev;

	Harness() : _parrot(_core), _rng(12345) {
		for (int i = 0; i < 17; i++) {
			_ids[i] = 0;
			_gate[i] = 1;
		}
	}

	bool setup() {
		_library = _core.sceneById(429);

		if (!_library)
			return false;

		_core._scene = _library;
		_core._hero = &_hero;
		_parrot._real = _library->aniById(560, 0);

		if (!_parrot._real || !_library->queueById(1102) || !_library->queueById(2106) || !_library->queueById(2107)
			|| !_library->queueById(3958) || !_library->queueById(3959))
			return false;

		return true;
	}

	// the movements of the parrot with their length and the statics before them
	bool takeMovements(const Common::Array<int> &extra) {
		_movementIds.clear();
		_movementDurations.clear();
		_movementPrev.clear();

		Common::Array<int> ids(extra);

		for (int i = 0; i < 5; i++)
			ids.push_back(kMovementIds[i]);

		for (uint i = 0; i < ids.size(); i++) {
			Movement *movement = _parrot._real->getMovement(ids[i]);

			if (!movement)
				continue;

			_movementIds.push_back(ids[i]);
			_movementDurations.push_back(movement->calcDuration());
			_movementPrev.push_back(movement->_prevStatic ? static_cast<uint16>(movement->_prevStatic->_id) : 0);

			if (movement->calcDuration() <= 0)
				return false;
		}

		return true;
	}

	Common::String movementTable() const {
		Common::String text;

		for (uint i = 0; i < _movementIds.size(); i++)
			text += Common::String::format(i ? ",%d:%d:%d" : "%d:%d:%d", _movementIds[i], _movementDurations[i], _movementPrev[i]);

		return text.empty() ? Common::String("-") : text;
	}

	Common::String soundTable() const {
		Common::String text;

		for (uint i = 0; i < _parrot._sounds.size(); i++)
			text += Common::String::format(i ? ",%d:%d" : "%d:%d", _parrot._sounds[i], _parrot._soundMs[i]);

		return text.empty() ? Common::String("-") : text;
	}

	// a point of the view that is often near the thresholds of the state machine
	int pickX(int hx) {
		const TestParrot &p = _parrot;
		const Common::Rect &view = g_ngi->_sceneRect;
		const int anchors[14] = {
			hx, hx + p._followDist, hx - p._followDist, p._leftLimit, p._rightLimit, p._leftLimit + 70,
			p._rightLimit - 70, view.left + 40, view.right - 40, view.left, view.right, view.left + 200, p._perchX, p._perchX + p._perchTol
		};

		if (_rng.chance(35))
			return _rng.range(-150, 1400);

		int base = anchors[_rng.range(0, 13)];

		if (base == -1 && _rng.chance(50))
			base = hx;

		return base + _rng.range(-2, 2);
	}

	// lists the original can use: a random pick needs a gated entry, a sequence stays inside
	void fixSpeech() {
		TestParrot &p = _parrot;

		if (!(p._speechFlags & 1)) {
			if (!p._speechGate)
				p._speechGate = _gate;

			if (p._speechCount > 0)
				_gate[_rng.range(0, p._speechCount - 1)] = 1;
			else
				p._speechFlags &= ~2;
		} else {
			if (p._speechIndex >= p._speechCount)
				p._speechIndex = 0;

			for (int i = 0; i < p._speechIndex; i++)
				p._speechUsed[i] = 1;
		}
	}

	void randomState() {
		TestParrot &p = _parrot;
		const int rl = _rng.range(0, 4) * 150;

		g_ngi->_sceneRect = Common::Rect(rl, 0, rl + 800, 600);
		p._mode = _rng.chance(60) ? 0 : _rng.range(1, 2);
		p._airborne = _rng.chance(25) ? 1 : 0;
		p._activated = _rng.range(0, 1);
		p._leftEdgeFree = _rng.chance(30) ? 1 : 0;
		p._rightEdgeFree = _rng.chance(30) ? 1 : 0;
		p._loopCount = _rng.range(-2, 4);
		p._altPose = _rng.range(0, 1);
		p._queueBusy = _rng.chance(10) ? 1 : 0;
		p._ceilingY = _rng.range(60, 300);
		p._fallLimitY = _rng.range(100, 300);
		p._followDist = _rng.range(60, 200);
		p._leftLimit = _rng.range(0, 300);
		p._rightLimit = _rng.range(300, 1200);
		p._hoverOffset = _rng.range(30, 60);
		p._fallStep = _rng.range(4, 12);
		p._talkChance = _rng.range(1, 12);
		p._speed = _rng.range(3, 8);

		const int hx = _rng.range(0, 1400);

		_hero.setPos(hx, _rng.range(100, 450));
		_hero._flags = _rng.range(0, 15) | (_rng.chance(20) ? 0x200 : 0);

		if (_rng.chance(35)) {
			p._perchX = pickX(hx);
			p._perchTol = _rng.range(4, 40);
		} else {
			p._perchX = -1;
			p._perchTol = _rng.chance(50) ? -1 : _rng.range(4, 40);
		}

		AniObject *ani = p._real;

		ani->setPos(pickX(hx), _rng.chance(50) ? _rng.range(0, 500) : p._ceilingY + _rng.range(-2, 2));
		ani->_flags = (_rng.chance(50) ? 8 : 0) | (_rng.chance(10) ? 0x100 : 0);
		ani->_z = _rng.range(0, 60);
		ani->_shadowsOn = _rng.range(0, 1);
		ani->_initialCounter = _rng.range(0, 3);
		p._ani = p._real;

		// the speech list
		p._speechCount = _rng.chance(15) ? 0 : _rng.range(1, 8);
		p._speechFlags = _rng.range(0, 3);
		p._speechIndex = p._speechCount ? _rng.range(0, p._speechCount - 1) : 0;

		for (int i = 0; i < 17; i++) {
			_ids[i] = 8100 + _rng.range(0, kSpeechPool - 1);
			_gate[i] = _rng.chance(80) ? 1 : 0;
			p._speechUsed[i] = _rng.chance(30) ? 1 : 0;
		}

		p._speechIds = _ids;
		// the gate is read without a test when the sound is drawn at random
		p._speechGate = ((p._speechFlags & 1) || !p._speechCount) && _rng.chance(30) ? nullptr : _gate;

		fixSpeech();

		p._sounds.clear();
		p._soundMs.clear();

		const int ms[6] = { 0, 400, 1500, 4000, 9000, 30000 };

		for (int i = 0; i < kSpeechPool + 4; i++) {
			if (_rng.chance(85)) {
				p._sounds.push_back(8100 + i);
				p._soundMs.push_back(ms[_rng.range(0, 5)]);
			}
		}

		p._heroSpeaks = false;
		p._dice.clear();
		p._diceUsed = 0;
		p._extra = 0;

		const int table[16] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 16, 24, 48, 100, 32767 };

		for (int i = 0; i < 40; i++)
			p._dice.push_back(_rng.chance(50) ? table[_rng.range(0, 15)] : _rng.range(0, 60));

		p._events.clear();
	}

	Common::String inputs() {
		const AniObject *ani = _parrot._real;
		const Common::Rect &view = g_ngi->_sceneRect;
		Common::String text = _parrot.state(nullptr);
		Common::Array<int> pids;
		Common::Array<int> pgate;

		for (int i = 0; i < 17 && _parrot._speechIds; i++)
			pids.push_back(_parrot._speechIds[i]);

		for (int i = 0; i < 17 && _parrot._speechGate; i++)
			pgate.push_back(_parrot._speechGate[i]);

		text += " pids=" + join(pids) + " pgate=" + join(pgate);
		text += Common::String::format(" ax=%d ay=%d aflags=%d aid=%d acount=%d", ani->pivotX(), ani->pivotY(), ani->_flags, ani->_id,
			ani->_initialCounter);
		text += Common::String::format(" hx=%d hy=%d hflags=%d rl=%d rt=%d rr=%d rb=%d", _hero.pivotX(), _hero.pivotY(), _hero._flags, view.left,
			view.top, view.right, view.bottom);
		text += Common::String::format(" dice=%s snd=%s mov=%s anyen=%d", join(_parrot._dice).c_str(), soundTable().c_str(), movementTable().c_str(),
			_parrot._heroSpeaks ? 1 : 0);

		return text;
	}

	void emit(const char *fn, const Common::String &in, const Message *message) {
		_cases++;
		debug("DT b2kparrot c %u fn=%s %s EV %s ST %s", _cases, fn, in.c_str(), _parrot._events.empty() ? "-" : _parrot._events.c_str(),
			_parrot.state(message).c_str());
	}

	// a random state; false when the project cannot give the movements
	bool begin(const Common::Array<int> &extra = Common::Array<int>()) {
		randomState();

		return takeMovements(extra);
	}

	void caseMovementEnd() {
		static const int kMessages[] = {
			23, 210, 213, 625, 639, 309, 319, 321, 325, 326, 521, 522, 562, 563, 564, 596, 626, 627, 956, 957, 1031,
			1037, 1038, 1039, 1042, 1044, 1045, 1046, 1047, 1048, 1049, 1050, 1051, 1052, 1053, 1093, 1094, 24, 100, 400, 700, 1000, 1100
		};

		if (!begin())
			return;

		if (_rng.chance(3))
			_parrot._ani = nullptr;

		Message message(0, 1012, 0, 0, kMessages[_rng.range(0, ARRAYSIZE(kMessages) - 1)], 1, 0, 0, 0);
		const Common::String in = inputs() + Common::String::format(" z=%d", message._z);
		const bool ret = _parrot.onMovementEnd(&message);

		_parrot.log(Common::String::format("ret,%d", ret ? 1 : 0));
		emit("onMovementEnd", in, &message);
	}

	void caseFlyIn() {
		if (!begin())
			return;

		_parrot._speechCount = _rng.range(1, 8);
		_parrot._speechIndex = _rng.range(0, _parrot._speechCount - 1);

		fixSpeech();

		const int leftward = _rng.range(0, 1);
		const Common::String in = inputs() + Common::String::format(" arg=%d", leftward);

		_parrot.flyIn(leftward);
		emit("flyIn", in, nullptr);
	}

	void casePlayNext() {
		static const int kMovements[3] = { 1093, 213, 1046 };

		if (!begin())
			return;

		_parrot._speechCount = _rng.range(1, 8);
		_parrot._speechIndex = _rng.range(0, _parrot._speechCount - 1);

		fixSpeech();

		_parrot._heroSpeaks = _rng.chance(25);

		const int movement = kMovements[_rng.range(0, 2)];
		const int own = _rng.range(0, 1);
		uint16 soundId = 8100 + _rng.range(0, kSpeechPool - 1);
		const Common::String in = inputs() + Common::String::format(" arg=%d aniarg=%d sid=%d", movement, own, soundId);
		const int count = _parrot.playNextSpeech(soundId, movement, own ? _parrot._real : nullptr);

		_parrot.log(Common::String::format("ret,%d", count));
		_parrot.log(Common::String::format("sid,%d", soundId));
		emit("playNext", in, nullptr);
	}

	void caseStart() {
		if (!begin())
			return;

		const int depth = _rng.range(0, 60);
		const int x = _rng.range(-50, 1400);
		const int y = _rng.range(0, 600);
		const Common::String in = inputs() + Common::String::format(" depth=%d id=560 x=%d y=%d", depth, x, y);
		const int hover = _parrot.start(depth, 560, x, y);

		_parrot.log(Common::String::format("ret,%d", hover));
		emit("start", in, nullptr);
	}

	void caseSimple(int which) {
		if (!begin())
			return;

		if (which == 0 && _rng.chance(40))
			_parrot._ani = nullptr;

		const Common::String in = inputs();

		if (which == 0)
			_parrot.release();
		else
			_parrot.attach();

		emit(which == 0 ? "release" : "attach", in, nullptr);
	}

	void caseForce() {
		Common::Array<int> usable;

		for (uint i = 0; i < _parrot._real->_movements.size(); i++) {
			Movement *movement = _parrot._real->_movements[i];

			if (movement->_prevStatic && movement->calcDuration() > 0)
				usable.push_back(movement->_id);
		}

		Common::Array<int> extra;
		const int id = usable[_rng.range(0, usable.size() - 1)];

		extra.push_back(id);

		if (!begin(extra))
			return;

		const Common::String in = inputs() + Common::String::format(" arg=%d", id);

		_parrot.forceMovement(id);
		emit("force", in, nullptr);
	}

	void caseSetMode() {
		if (!begin())
			return;

		const int mode = _rng.range(0, 3);
		const Common::String in = inputs() + Common::String::format(" arg=%d", mode);

		_parrot.setMode(mode);
		emit("setMode", in, nullptr);
	}

	void caseLeave() {
		if (!begin())
			return;

		if (_rng.chance(40))
			_parrot._ani = nullptr;

		const Common::String in = inputs();

		_parrot.leave();
		emit("leave", in, nullptr);
	}

	void caseReact() {
		if (!begin())
			return;

		const int x = pickX(_hero.pivotX());
		const int value = _rng.range(0, 3000);
		const Common::String in = inputs() + Common::String::format(" x=%d value=%d", x, value);

		_parrot.reactQueue(x, value);
		emit("react", in, nullptr);
	}

	void caseChoose() {
		if (!begin())
			return;

		const int progress = _rng.chance(50) ? 8 * _rng.range(0, 1) : _rng.range(0, 15);
		const int other = _rng.range(0, 2);
		const Common::String in = inputs() + Common::String::format(" progress=%d other=%d", progress, other);

		_parrot.chooseSpeechSet((progress & 8) != 0, other != 0);
		emit("choose", in, nullptr);
	}

	void caseSetList() {
		if (!begin())
			return;

		const int count = _rng.range(0, 20);
		Common::Array<int> ids;
		Common::Array<int> gate;

		for (int i = 0; i < 17; i++) {
			_ids[i] = 8100 + _rng.range(0, kSpeechPool - 1);
			_gate[i] = _rng.range(0, 1);
		}

		for (int i = 0; i < 17; i++) {
			ids.push_back(_ids[i]);
			gate.push_back(_gate[i]);
		}

		const Common::String in = inputs() + Common::String::format(" n=%d lids=%s lgate=%s", count, join(ids).c_str(), join(gate).c_str());

		_parrot.setSpeechList(count, _ids, _gate);
		emit("setList", in, nullptr);
	}

	void caseSetters() {
		if (!begin())
			return;

		Common::Array<int> v;

		for (int i = 0; i < 14; i++)
			v.push_back(_rng.range(-20, 1500));

		const Common::String in = inputs() + " v=" + join(v);

		_parrot.setRightLimit(v[0]);
		_parrot.setLeftLimit(v[1]);
		_parrot.setRightEdgeFree(v[2]);
		_parrot.setLeftEdgeFree(v[3]);
		_parrot.setFollowDistance(v[4]);
		_parrot.setSpeechFlags(v[5]);
		_parrot.setTalkChance(v[6]);
		_parrot.setHoverOffset(v[7]);
		_parrot.setPerch(v[8], v[9]);
		_parrot.setFallStep(v[10]);
		_parrot.setAltPose(v[11]);
		_parrot.setTopLimit(v[12]);
		_parrot.setSpeed(v[13]);
		emit("setters", in, nullptr);
	}

	void caseIdle();
};

class TestFlock : public Barmalei2000::Flock {
public:
	explicit TestFlock(Barmalei::Core &game) : Barmalei2000::Flock(game) {}

	int depth() const { return birdDepth(); }
};

Harness *g_harness = nullptr;

void check(const char *name, bool ok) {
	debug("DT b2kparrot check %s %s", name, ok ? "ok" : "FAILED");
}

// the movements and statics of the parrot go to the hero and come back
void checkBorrow(Harness &h) {
	AniObject *source = h._parrot._real;
	static const uint16 movements[3] = { 1093, 213, 0 };
	uint16 statics[5] = { 0, 0, 0, 0, 0 };
	uint16 prev[3] = { 0, 0, 0 };
	uint16 next[3] = { 0, 0, 0 };
	int count = 0;
	int before[2] = { 0, 0 };

	for (int i = 0; i < 2; i++) {
		Movement *movement = source->getMovement(movements[i]);

		if (!movement || !movement->_prevStatic || !movement->_nextStatic) {
			check("borrow movements", false);

			return;
		}

		prev[i] = static_cast<uint16>(movement->_prevStatic->_id);
		next[i] = static_cast<uint16>(movement->_nextStatic->_id);
		before[i] = prev[i] * 65536 + next[i];

		for (int k = 0; k < 2; k++) {
			const uint16 id = k ? next[i] : prev[i];
			bool known = false;

			for (int j = 0; j < count; j++)
				known = known || statics[j] == id;

			if (!known)
				statics[count++] = id;
		}
	}

	Barmalei2000::Borrow borrow(h._core);

	borrow.borrowMovements(statics, movements, prev, next, source);
	check("borrow hero set", borrow.hero());

	bool taken = h._hero.getMovement(1093) && h._hero.getMovement(213);

	for (int i = 0; i < count; i++)
		taken = taken && h._hero.getStatic(statics[i]);

	check("borrow movements taken", taken);
	borrow.restoreHero();
	check("borrow hero free", !borrow.hero());

	bool given = !h._hero.getMovement(1093) && !h._hero.getMovement(213);

	for (int i = 0; i < count; i++)
		given = given && !h._hero.getStatic(statics[i]);

	for (int i = 0; i < 2; i++) {
		Movement *movement = source->getMovement(movements[i]);

		given = given && movement && movement->_prevStatic && movement->_nextStatic
			&& static_cast<int>(static_cast<uint16>(movement->_prevStatic->_id)) * 65536 + static_cast<uint16>(movement->_nextStatic->_id) == before[i];
	}

	check("borrow movements back", given);
}

void checkTools(Harness &h) {
	TestFlock flock(h._core);
	Barmalei::Flock base(h._core);

	check("flock depth", flock.depth() == 3);

	for (int stage = 0; stage < 40; stage++) {
		Barmalei2000::updateCursorVisibility(h._core, stage);

		if (CursorMan.isVisible() != (stage != 22 && stage != 24)) {
			check("cursor visibility", false);

			return;
		}
	}

	check("cursor visibility", true);

	Barmalei2000::removeAniById(h._core, 4999);
	check("remove unknown", h._library->aniById(560, 0) != nullptr);

	h._parrot._real->_initialCounter = 3;
	Barmalei2000::removeAniById(h._core, 560);
	check("remove ani", !h._library->aniById(560, 0) && h._parrot._real->_initialCounter == 0);

	h._core._scene = nullptr;
	Barmalei2000::removeAniById(h._core, 560);
	check("remove without scene", true);
}

int idleRoll() {
	return g_harness->_parrot.rollDice();
}

void Harness::caseIdle() {
	if (!begin())
		return;

	Common::Array<int> list;
	const int count = _rng.range(0, 6);

	for (int i = 0; i < 6; i++)
		list.push_back(_rng.range(1000, 9000));

	const int divisor = _rng.range(1, 6);
	uint16 messages[6];

	for (int i = 0; i < 6; i++)
		messages[i] = list[i];

	const bool noList = _rng.chance(10);
	const Common::String in = inputs() + Common::String::format(" idlecount=%d idle=%s idlediv=%d", noList ? 0 : count, join(list).c_str(), divisor);
	const int kind = Barmalei2000::pickAmbientMessage(noList ? nullptr : messages, count, divisor, idleRoll);

	if (kind >= 0)
		_parrot.log(Common::String::format("global,0,%d,0,0,0,1,0,0,0", kind));

	emit("idle", in, nullptr);
}

}

// dttest=b2kparrot: the cases are checked against the machine code of the exe
void selfTestBarmalei2000Parrot(const Common::String &tool) {
	if (tool != "b2kparrot")
		return;

	GameLoader *loader = g_ngi->_gameLoader.get();

	if (!loader || !loader->_gameProject) {
		debug("DT b2kparrot FAILED: no project");

		return;
	}

	const Common::Rect savedView = g_ngi->_sceneRect;
	Common::ScopedPtr<Harness> harness(new Harness());

	g_harness = harness.get();

	if (!harness->setup()) {
		debug("DT b2kparrot FAILED: no library scene");
		g_harness = nullptr;

		return;
	}

	for (int i = 0; i < 24000; i++)
		harness->caseMovementEnd();

	for (int i = 0; i < 4000; i++)
		harness->caseFlyIn();

	for (int i = 0; i < 8000; i++)
		harness->casePlayNext();

	for (int i = 0; i < 500; i++)
		harness->caseStart();

	for (int i = 0; i < 200; i++)
		harness->caseSimple(i & 1);

	for (int i = 0; i < 1500; i++)
		harness->caseForce();

	for (int i = 0; i < 800; i++)
		harness->caseSetMode();

	for (int i = 0; i < 1500; i++)
		harness->caseLeave();

	for (int i = 0; i < 1500; i++)
		harness->caseReact();

	for (int i = 0; i < 200; i++)
		harness->caseChoose();

	for (int i = 0; i < 600; i++)
		harness->caseSetList();

	for (int i = 0; i < 100; i++)
		harness->caseSetters();

	for (int i = 0; i < 1500; i++)
		harness->caseIdle();

	debug("DT b2kparrot cases %u", harness->_cases);
	checkBorrow(*harness);
	checkTools(*harness);
	g_ngi->_sceneRect = savedView;
	g_harness = nullptr;
	harness->_core._scene = nullptr;
	harness->_core._hero = nullptr;
}

} // namespace DT
} // namespace NGI
