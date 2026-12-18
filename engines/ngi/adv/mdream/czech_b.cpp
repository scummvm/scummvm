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
#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/adv/mdream/dispatcher.h"
#include "ngi/adv/mdream/env.h"
#include "ngi/adv/mdream/inert_env.h"
#include "ngi/adv/mdream/rules.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

// RandomBag_reset (439100)
void RandomBag::reset() {
	for (uint i = 0; i < _used.size(); i++) {
		_used[i] = 0;
		_kept[i] = 0;
	}

	_remaining = _used.size();
}

int DispatcherEnv::aniMoveToStaticQueueId(AniObject *ani, int staticId) {
	aniMoveToStatic(ani, staticId);

	return 0;
}

// AniObject_moveToStatic (4322F0)
int RuntimeEnv::aniMoveToStaticQueueId(AniObject *ani, int staticId) {
	MessageQueue *queue = Mdream::aniMoveToStatic(ani, staticId);

	return queue ? queue->_id : 0;
}

// SoundList_releaseAll (439750)
void RuntimeEnv::releaseSounds(Scene *scene) {
	_runtime->releaseSounds(scene);
}

// Scene_reset (42F490): the view of the screen stays
void RuntimeEnv::resetSceneKeepView(int sceneId) {
	NGI::Scene *scene = _runtime->findScene(sceneId);

	if (!scene)
		return;

	const Common::Rect view = g_ngi->_sceneRect;

	_runtime->resetScene(scene);
	g_ngi->_sceneRect = view;
}

// RandomBag_reset (439100)
void RuntimeEnv::randomBagReset(RandomBag *bag) {
	bag->reset();
}

// AniObject_moveToStatic (4322F0): the empty queue 3333 is not kept by the object
void Dispatcher::moveToStaticChecked(AniObject *ani, int staticId) {
	if (!czechRules()) {
		_env->aniMoveToStatic(ani, staticId);
		return;
	}

	if (_env->aniMoveToStaticQueueId(ani, staticId) == 3333)
		_env->aniSetMessageQueue(ani, nullptr);
}

// MSG_MOUSE (415A74): the click left of the hero is refused while the basket moves
bool Dispatcher::mouseBasketGate(Message *msg) {
	AniObject *hero = _hero;

	if (hero->pivotX() <= _click.x || _click.x >= 1910 || msg->_z == 21)
		return false;

	AniObject *basket = objectById(188);

	// the exe reads the basket without a test
	if (!basket)
		return false;

	if (basket->currMovement() && basket->currMovement()->_id == 210)
		return false;

	return basket->pivotX() + _env->aniPivotXY(basket).x + 85 > hero->pivotX();
}

// MSG_MOUSE (415D5D): the boy with the pot walks by key steps
bool Dispatcher::mouseKeyStep(Message *msg) {
	AniObject *hero = _hero;

	if (msg->_z != 0 || _heroStateId != 276)
		return false;

	if (hero->_flags & 1) {
		const int id = movementIdOf(hero);

		if (id != 289 && id != 290 && id != 286 && id != 295)
			return false;
	}

	_keyReleased = 1;
	sendOwned(new Message(2, _click.x >= hero->pivotX() ? 1019 : 1018, 0, 0, 0, 1, 0, 0, 0));
	sendOwned(new Message(0, 1003, msg->_x, msg->_y, 1, 1, 0, 0, 0));

	return true;
}

// MSG_START_GAME of the basket at the second visit (4232EB)
void Dispatcher::startGameBasketAgain() {
	_env->cdPlayTrack(3);
	queueToObject(216, nullptr);
	queueToObject(228, nullptr);

	MessageQueue *queue = copyQueue(1124);

	_inputEnabled = 0;
	addCommand(queue, 16, newCommand(0, kCmdMessage, 867, 0, 0, 0, 0));
	addCommand(queue, 15, newCommand(0, kCmdMessage, 870, 0, 0, 0, 0));
	addCommand(queue, 9, newCommand(188, kCmdMessage, 1006, 0, 0, 0, 0));
	addCommand(queue, 5, newCommand(0, kCmdMessage, 635, 0, 0, 0, 0));
	addCommand(queue, 4, newCommand(0, kCmdMessage, 633, 0, 0, 0, 0));
	addCommand(queue, 0, newCommand(0, kCmdMessage, 631, 0, 0, 0, 0));
	addCommand(queue, 0, newCommand(0, kCmdMessage, 634, 0, 0, 0, 0));
	_cameraFollowOn = 0;
	_env->queueNext(queue);
	_basketStartDone = 1;
}

// MSG_START_GAME of the wolf (423AEB)
void Dispatcher::startGameWolfCzech() {
	AniObject *hero = _hero;

	if (hero->_id == 2) {
		_wolfHitEnabled = 0;

		if (_stageWolfStarted) {
			queueToObject(255, nullptr);
			_env->aniSetMessageQueue(hero, nullptr);
			_env->cdQueueTrack(6);
			moveToStaticChecked(hero, 16415);
			_stickLatch = 0;
			_inputEnabled = 0;
			queueToObject(255, copyQueue(590));
		} else {
			post(0, 845);
			_env->cdQueueTrack(6);

			AniObject *mushman = objectById(649);

			queueToObject(649, copyQueue((mushman && (mushman->_flags & 8)) ? 679 : 678));

			MessageQueue *walk = _env->makeWalkQueue(_pt600_380.x - 150, _pt600_380.y);

			if (!walk)
				walk = new MessageQueue(555);

			walk->addCommandToEnd(newCommand(2, kCmdQueue, 269, 0, 0, 0, 1));

			if (_heroStateId != 31)
				walk->addCommandToEnd(newCommand(2, kCmdMessage, 1090, 0, 0, 0, 0));

			registerQueue(walk);
			_env->aniSetMessageQueue(hero, walk);
			_stickLatch = 0;

			MessageQueue *queue = copyQueue(264);

			addCommand(queue, 5, newCommand(255, kCmdMessage, 1006, 0, 0, 0, 0));
			addCommand(queue, 3, newCommand(2, kCmdMessage, 3335, 0, 0, 0, 0));

			if (_heroStateId == 31)
				addCommand(queue, 1, newCommand(2, kCmdMessage, 1090, 0, 0, 0, 0));

			queue->addCommandToEnd(newCommand(255, kCmdMessage, 1009, 0, 0, 0, 0));
			queueToObject(255, queue);
			_stageWolfStarted = 1;
			_inputEnabled = 0;
		}

		_wolfAttackWatch = 1;
		heroPose(31, 24, 27);
	} else if (hero->_id == 163) {
		MessageQueue *queue = copyQueue(590);

		queue->addCommandToEnd(newCommand(255, kCmdMessage, 1009, 0, 0, 0, 0));
		queueToObject(255, queue);
		_env->aniSetMessageQueue(hero, nullptr);
		moveToStaticChecked(hero, 318);
		_bearWolfStarted = 1;
		_env->timerSetCounter(_timers.wolfBeat, -1);
		_wolfAttackCount = 0;
		_wolfChasesBear = 0;
		_wolfHitEnabled = 1;
	}

	_chapter = 255;
}

// MSG_START_GAME of the goats (42465A)
void Dispatcher::startGameGoatCzech() {
	if (_env->cdCurrentTrack() != 14)
		_env->cdQueueTrack(14);

	_inputEnabled = 0;
	_hero = nullptr;
	_env->clearAniMovements();
	_env->enterScene(288);

	if (_randomBag7)
		_env->randomBagReset(_randomBag7);

	if (_albumSolvedCount < albumGamesNeeded())
		_env->queueNext(copyQueue(676));

	MessageQueue *queue = copyQueue(368);

	queue->addCommandToEnd(newCommand(340, kCmdMessage, 1009, 0, 0, 0, 0));
	_env->queueNext(queue);
	_env->setPalette(1);

	if (!_finishedOnce) {
		_env->createFinishedMarker();
		_env->saveStage(340);
	}
}

// MSG_STOP_MOVE of the hero (414B8E): the basket starts when the boy stops near it
void Dispatcher::stopMoveStartBasket(AniObject *hero) {
	AniObject *basket = objectById(188);

	// the exe reads the basket without a test
	if (!basket)
		return;

	const int distance = hero->pivotX() - basket->pivotX() - currSize(basket).x / 2;

	if (distance < 200 && distance > 0 && !_basketStartDone && _albumSolvedCount >= albumGamesNeeded()
			&& staticsIdOf(basket) != 213 && !(rules2004() && _stageBasketDone)) {
		post(0, 312);
		post(188, 1004);
	}
}

// MSG_END_GAME of the wolf, the bear (40CCAD): the queue for the wolf, or none
MessageQueue *Dispatcher::endGameWolfBear(Message *msg) {
	if (msg->_z) {
		sendOwned(new Message(0, 2010, 0, 0, 1, 1, 0, 0, 0));
		return nullptr;
	}

	post(0, 1023);

	MessageQueue *talk = copyQueue(1122);

	addCommand(talk, 2, newCommand(0, kCmdMessage, 747, 0, 0, 0, 0));
	talk->addCommandToEnd(newCommand(0, kCmdMessage, 1090, 0, 0, 0, 0));
	_inputEnabled = 0;
	_env->aniMoveToStaticChain(_hero, _heroStateId);
	_env->aniSetMessageQueue(_hero, talk);

	MessageQueue *queue = copyQueue(593);

	queue->addCommandToEnd(newCommand(255, kCmdMessage, 1010, 0, 0, 0, 0));
	_chapter = 0;
	_env->timerDisarm(_timers.wolfBeat);

	return queue;
}

// MSG_END_GAME of the goats (40D168)
void Dispatcher::endGameGoatCzech() {
	_hoverObject = nullptr;
	_inputEnabled = 1;
	_stickWalkStarted = 0;

	if (scene()->_soundList)
		_env->releaseSounds(scene());

	if (_finishedOnce) {
		_finishedOnce = 0;
		_env->restoreStage(_env->loadStageWord());
	} else {
		_env->selectScene(1);
		_hero = objectById(2);

		MessageQueue *queue;

		if (_albumSolvedCount < albumGamesNeeded()) {
			_stanceGoDefault = 7;
			_stanceStopDefault = 3;
			_stanceStateDefault = 11;
			queue = copyQueue(762);
		} else {
			_stanceStateDefault = 276;
			_stanceGoDefault = 272;
			_stanceStopDefault = 272;
			_basketApproachWatch = 1;
			_bearApproachWatch = 1;

			for (Common::List<Common::Rect>::iterator it = _rectListA.begin(); it != _rectListA.end();) {
				if (it->left == 2200)
					it = _rectListA.erase(it);
				else
					++it;
			}

			_env->cdPrepareTrack(11);
			queue = copyQueue(670);
		}

		heroPose(_stanceStateDefault, _stanceStopDefault, _stanceGoDefault);
		_env->resetScene();

		if (_hero)
			_env->aniSetMessageQueue(_hero, queue);
		else
			delete queue;

		_env->setPalette(1);
	}

	_env->resetSceneKeepView(288);
}

// MSG_STOP_MOVE of the basket (414E5D)
void Dispatcher::stopMoveBasketCzech() {
	if (!_basketEndArmed)
		return;

	_basketEndArmed = 0;

	AniObject *basket = objectById(188);

	if (basket) {
		_env->aniStopMovementClearAnimEx(basket);
		_env->aniSetMessageQueue(basket, nullptr);
	}

	if (AniObject *mushroom = objectById(464))
		_env->aniStopMovementClearAnimEx(mushroom);

	if (AniObject *mushroom = objectById(470))
		_env->aniStopMovementClearAnimEx(mushroom);

	if (!_basketEnding) {
		Message *end = new Message(188, 1010, 0, 0, 0, 0, 0, 0, 0);

		handle(end, false);
		delete end;
	}
}

// MSG_STOP_MOVE of the squirrel (415074): the call after the pot jump
void Dispatcher::stopMoveSquirrelCzech() {
	AniObject *squirrel = objectById(228);

	if (!_potJumpDone || (squirrel && (squirrel->_flags & 4)))
		return;

	_potJumpDone = 0;

	if (_hero && (_hero->_flags & 8) && _hero->pivotX() > 1995)
		post(0, 2910);
}

// MSG_STOP_BASKET (4284F2)
void Dispatcher::onStopBasket(Message *msg) {
	MessageQueue *queue = copyQueue(217);

	addCommand(queue, 13, newCommand(0, kCmdMessage, 642, 0, 0, 0, 0));
	addCommand(queue, 10, newCommand(0, kCmdMessage, 872, 0, 0, 0, 0));
	addCommand(queue, 3, newCommand(0, kCmdMessage, 639, 0, 0, 0, 0));
	queueToObject(216, nullptr);
	queue->addCommandToEnd(newCommand(188, kCmdMessage, 1063, 0, 0, 0, 0));
	queue->addCommandToEnd(newCommand(188, kCmdMessage, 1010, 0, 0, 0, 0));
	_env->queueNext(queue);
	_heroRightOfLookZone = 1;
}

// the self test of the kinds of this part, the game data of the exe of 1999

namespace {

const char *const kTimerNames[] = {
	"carefull", "voronFall", "stick", "bearDefault", "mushroomBeat", "stump24", "basketEnd",
	"bearRelie2", "bearRelie", "wolfBeat", "raven3x1050", "stump72", "idle", "voronEnd", "msg3333", "msg3555"
};

const int kTimerCount = ARRAYSIZE(kTimerNames);

// An environment that writes down what the handlers ask for
class RecordingEnv : public InertEnv {
public:
	Common::String _log;
	Common::Array<int> _rands;
	uint _randPos = 0;
	MessageQueue *_walk = nullptr;
	int _moveQueueId = 0;
	int _cdTrack = -1;
	int _stageWord = 5;
	char _timerMemory[kTimerCount] = {};

	TimedCommand *timer(int index) {
		return reinterpret_cast<TimedCommand *>(&_timerMemory[index]);
	}

	void rec(const Common::String &text) {
		if (!_log.empty())
			_log += ";";

		_log += text;
	}

	Common::String timerName(TimedCommand *t) const {
		const int index = reinterpret_cast<char *>(t) - _timerMemory;

		return index >= 0 && index < kTimerCount ? kTimerNames[index] : "?";
	}

	static Common::String describe(MessageQueue *queue) {
		if (!queue)
			return "-";

		Common::String text = "[";

		for (uint i = 0; i < queue->getCount(); i++) {
			Command *command = queue->getCommandByIndex(i);

			if (i)
				text += ";";

			text += Common::String::format("%d:%d:%d", command->_cmd, command->_messageNum, command->_parentId);
		}

		return text + "]";
	}

	void tickTimersAndSounds(Message *msg) override {
	}
	void timerRearm(TimedCommand *t) override {
		rec("rearm(" + timerName(t) + ")");
	}
	void timerDisarm(TimedCommand *t) override {
		rec("disarm(" + timerName(t) + ")");
	}
	void timerSetCounter(TimedCommand *t, int value) override {
		rec(Common::String::format("counter(%s,%d)", timerName(t).c_str(), value));
	}
	void timerSetCount(TimedCommand *t, int count) override {
		rec(Common::String::format("count(%s,%d)", timerName(t).c_str(), count));
	}
	int crtRand() override {
		return _randPos < _rands.size() ? _rands[_randPos++] : 0;
	}
	void releaseIdleSounds(Scene *scene) override {
		rec("idlesounds");
	}
	void releaseSounds(Scene *scene) override {
		rec("sounds");
	}
	void cdQueueTrack(int track) override {
		rec(Common::String::format("cd(%d)", track));
	}
	void cdPlayTrack(int track) override {
		rec(Common::String::format("cdplay(%d)", track));
	}
	void cdPrepareTrack(int track) override {
		rec(Common::String::format("cdprep(%d)", track));
	}
	int cdCurrentTrack() override {
		return _cdTrack;
	}
	void saveStage(int stage) override {
		rec(Common::String::format("save(%d)", stage));
	}
	bool restoreStage(int stage) override {
		rec(Common::String::format("restore(%d)", stage));
		return true;
	}
	bool onClick(const Common::Point &pos) override {
		return false;
	}
	void playLoss() override {
		rec("loss");
	}
	void resetState(int stage) override {
		rec(Common::String::format("resetstate(%d)", stage));
	}
	void playBearCatch() override {
		rec("catch");
	}
	void setPalette(int fade) override {
		rec(Common::String::format("pal(%d)", fade));
	}
	void enterScene(int sceneId) override {
		rec(Common::String::format("enter(%d)", sceneId));
	}
	MessageQueue *makeWalkQueue(int x, int y) override {
		MessageQueue *queue = _walk;

		_walk = nullptr;
		rec(Common::String::format("walk(%d,%d)", x, y));
		return queue;
	}
	void aniGotoMovementEnd(AniObject *ani) override {
		rec(Common::String::format("gotoend(%d)", ani->_id));
	}
	void aniMoveToStaticChain(AniObject *ani, int staticId) override {
		rec(Common::String::format("chain(%d,%d)", ani->_id, staticId));
	}
	void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) override {
		rec(Common::String::format("setq(%d,%s)", ani->_id, describe(queue).c_str()));
		delete queue;
	}
	void aniMoveToStatic(AniObject *ani, int staticId) override {
		rec(Common::String::format("move(%d,%d)", ani->_id, staticId));
	}
	int aniMoveToStaticQueueId(AniObject *ani, int staticId) override {
		rec(Common::String::format("movec(%d,%d)", ani->_id, staticId));
		return _moveQueueId;
	}
	Common::Point aniPivotXY(AniObject *ani) override {
		return Common::Point(0, 0);
	}
	void aniStopMovementClearAnimEx(AniObject *ani) override {
		rec(Common::String::format("stopclear(%d)", ani->_id));
	}
	void aniShow2(AniObject *ani, int x, int y, int movementId) override {
		rec(Common::String::format("show2(%d,%d,%d,%d)", ani->_id, x, y, movementId));
	}
	void aniUnloadMovements(AniObject *ani) override {
		rec(Common::String::format("unload(%d)", ani->_id));
	}
	void queueNext(MessageQueue *queue) override {
		rec("next" + describe(queue));
		delete queue;
	}
	void selectScene(int sceneId) override {
		rec(Common::String::format("select(%d)", sceneId));
	}
	void clearAniMovements() override {
		rec("clearmoves");
	}
	void resetScene() override {
		rec("reset");
	}
	void resetSceneKeepView(int sceneId) override {
		rec(Common::String::format("resetkeep(%d)", sceneId));
	}
	void randomBagReset(RandomBag *bag) override {
		rec("bagreset");
	}
	int loadStageWord() override {
		return _stageWord;
	}
	void createFinishedMarker() override {
		rec("marker");
	}
};

// A scene of the test with the objects and the queues the handlers look for
class SceneFixture {
public:
	SceneFixture() {
		_saved = g_ngi->_currentScene;
		_savedRect = g_ngi->_sceneRect;
		_savedSpeed = g_ngi->_scrollSpeed;
		_scene = new Scene(1, nullptr);
		g_ngi->_currentScene = _scene;
		g_ngi->_sceneRect = Common::Rect(0, 0, 639, 479);
		g_ngi->_scrollSpeed = 16;
	}

	~SceneFixture() {
		g_ngi->_currentScene = _saved;
		g_ngi->_sceneRect = _savedRect;
		g_ngi->_scrollSpeed = _savedSpeed;
		delete _scene;
	}

	AniObject *addAni(int id, int x = 0, int y = 0, int flags = 0) {
		AniObject *ani = new AniObject();

		ani->_id = id;
		ani->_flags = flags;
		ani->setPos(x, y);
		_scene->_aniObjects.push_back(ani);
		return ani;
	}

	static Statics *setStatics(AniObject *ani, int id) {
		Statics *statics = new Statics();

		statics->_id = id;
		ani->_staticsList.push_back(statics);
		ani->_staticsId = id;
		return statics;
	}

	static Movement *addMovement(AniObject *ani, int id, bool current, Statics *next = nullptr) {
		Movement *move = new Movement();

		move->_id = id;
		move->_nextStatic = next;
		ani->_movements.push_back(move);

		if (current) {
			ani->_kind = 1;
			ani->_lastMovementId = id;
		}

		return move;
	}

	// a queue of the scene with count message commands, the parameters are 100, 101 ...
	MessageQueue *addQueue(int id, int count) {
		MessageQueue *queue = new MessageQueue(_scene, false, 0);

		queue->_sceneKey = id;

		for (int i = 0; i < count; i++)
			queue->addCommandToEnd(new Command(0, kCmdMessage, 100 + i, 0, 0, 0, 0, 0, 0, 0));

		_scene->_messageQueues.push_back(queue);
		return queue;
	}

	Scene *_scene;

private:
	Scene *_saved;
	Common::Rect _savedRect;
	int _savedSpeed;
};

struct Run {
	Run() : _fixture(), _dispatcher(&_env) {
		TimedCommand **slots[kTimerCount] = {
			&_dispatcher.timers().carefull, &_dispatcher.timers().voronFall, &_dispatcher.timers().stick,
			&_dispatcher.timers().bearDefault, &_dispatcher.timers().mushroomBeat, &_dispatcher.timers().stump24,
			&_dispatcher.timers().basketEnd, &_dispatcher.timers().bearRelie2, &_dispatcher.timers().bearRelie,
			&_dispatcher.timers().wolfBeat, &_dispatcher.timers().raven3x1050, &_dispatcher.timers().stump72,
			&_dispatcher.timers().idle, &_dispatcher.timers().voronEnd, &_dispatcher.timers().msg3333,
			&_dispatcher.timers().msg3555
		};

		for (int i = 0; i < kTimerCount; i++)
			*slots[i] = _env.timer(i);
	}

	~Run() {
		delete _dispatcher._menuDialog;
		_dispatcher._menuDialog = nullptr;
		_dispatcher._hero = nullptr;
	}

	void send(int parent, int kind, int x = 0, int y = 0, int z = 0) {
		Message message(parent, kind, x, y, z, 1, 0, 0, 0);

		_dispatcher.handle(&message, false);
	}

	SceneFixture _fixture;
	RecordingEnv _env;
	Dispatcher _dispatcher;
};

class Checker {
public:
	void expectLog(const char *name, Run &run, const Common::String &expected) {
		_checks++;

		if (run._env._log != expected) {
			warning("DT czech b: %s: log <%s>, expected <%s>", name, run._env._log.c_str(), expected.c_str());
			_failures++;
		}

		run._env._log.clear();
	}

	void expect(const char *name, bool condition) {
		_checks++;

		if (!condition) {
			warning("DT czech b: %s", name);
			_failures++;
		}
	}

	int _failures = 0;
	int _checks = 0;
};

// The queue as describe() shows it after the inserts and the commands at the end
struct Insert {
	int _pos;
	int _message;
	int _parent;
};

Common::String queueAfter(int count, const Common::Array<Insert> &inserts, const Common::Array<Insert> &ends = Common::Array<Insert>()) {
	Common::Array<int> numbers, owner;

	for (int i = 0; i < count; i++) {
		numbers.push_back(100 + i);
		owner.push_back(0);
	}

	for (uint i = 0; i < inserts.size(); i++) {
		const int pos = inserts[i]._pos;
		int parent = inserts[i]._parent;

		if (!parent)
			parent = pos < static_cast<int>(owner.size()) ? owner[pos] : owner.back();

		numbers.insert_at(pos, inserts[i]._message);
		owner.insert_at(pos, parent);
	}

	for (uint i = 0; i < ends.size(); i++) {
		numbers.push_back(ends[i]._message);
		owner.push_back(ends[i]._parent);
	}

	Common::String text = "[";

	for (uint i = 0; i < numbers.size(); i++) {
		if (i)
			text += ";";

		text += Common::String::format("17:%d:%d", numbers[i], owner[i]);
	}

	return text + "]";
}

void add(Common::Array<Insert> &list, int pos, int message, int parent = 0) {
	Insert insert;

	insert._pos = pos;
	insert._message = message;
	insert._parent = parent;

	list.push_back(insert);
}

} // End of anonymous namespace

bool selfTestCzechB() {
	if (!czechRules()) {
		debug("DT czech b: 0 failures (the data is not of the exe of 1999)");
		return true;
	}

	Checker check;

	// MSG_CAREFULL: the empty queue 3333 is not kept by the hero
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380, 1);

		run._dispatcher._hero = hero;
		run._dispatcher._heroStateId = 11;
		run._dispatcher._stanceStateDefault = 11;
		run._env._moveQueueId = 3333;
		run.send(2, 1002);
		run._dispatcher._heroStateId = 11;
		hero->_flags = 1 | 8;
		run._env._moveQueueId = 0;
		run.send(2, 1002);
		check.expectLog("careful: the queue 3333", run, "movec(2,31);setq(2,-);movec(2,16415)");
	}

	// MSG_MOUSE: the key steps of the boy with the pot, the clamp and the gate at the basket
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 500, 380);

		run._dispatcher._hero = hero;
		run._dispatcher._inputEnabled = 1;
		run._dispatcher._heroStateId = 276;
		run.send(0, 1003, 100, 50, 0);
		check.expectLog("mouse: key step to the left", run, "chain(2,276);walk(370,400);walk(200,50)");
		check.expect("mouse: the flag of the key step is used up", run._dispatcher._keyReleased == 0);

		hero->_flags = 1;
		run._fixture.addMovement(hero, 289, true);
		run._dispatcher._walkRightAllowed = 1;
		run.send(0, 1003, 600, 50, 0);
		check.expectLog("mouse: key step to the right while it walks", run, "chain(2,276);walk(630,400);walk(600,50)");

		run._fixture.addMovement(hero, 70, true);
		run.send(0, 1003, 600, 50, 0);
		check.expectLog("mouse: no key step in another movement", run, "walk(600,50)");

		hero->_flags = 0;
		run.send(0, 1003, 600, 50, 1);
		check.expectLog("mouse: a click with z 1 walks", run, "walk(600,50)");

		run._dispatcher._heroStateId = 11;
		run.send(0, 1003, 100, 50, 21);
		check.expectLog("mouse: z 21 is not moved to 200", run, "walk(100,50)");
		run.send(0, 1003, 100, 50, 17);
		check.expectLog("mouse: z 17 is not moved to 200", run, "walk(100,50)");
		run.send(0, 1003, 100, 50, 0);
		check.expectLog("mouse: z 0 is moved to 200", run, "walk(200,50)");

		AniObject *basket = run._fixture.addAni(188, 1500, 380);

		hero->setPos(1550, 380);
		run._dispatcher._stageWolfStarted = 1;
		run._dispatcher._albumSolvedCount = 5;
		run.send(0, 1003, 300, 50, 0);
		check.expectLog("mouse: five games, no gate", run, "walk(300,50)");
		run._dispatcher._albumSolvedCount = 6;
		run.send(0, 1003, 300, 50, 0);
		check.expectLog("mouse: six games, the gate holds the click", run, "");
		run.send(0, 1003, 300, 50, 21);
		check.expectLog("mouse: z 21 passes the gate", run, "walk(300,50)");
		hero->setPos(1584, 380);
		run.send(0, 1003, 300, 50, 0);
		check.expectLog("mouse: the gate holds the boy before the 85 of the basket", run, "");
		hero->setPos(1585, 380);
		run.send(0, 1003, 300, 50, 0);
		check.expectLog("mouse: the gate lets the boy go at the 85 of the basket", run, "walk(300,50)");
		hero->setPos(1550, 380);
		run._dispatcher._chapter = 255;
		run.send(0, 1003, 300, 50, 0);
		check.expectLog("mouse: no gate in the chapter of the wolf", run, "walk(300,50)");
		run._dispatcher._chapter = 0;
		run._fixture.addMovement(basket, 210, true);
		run.send(0, 1003, 300, 50, 0);
		check.expectLog("mouse: the basket in the movement 210 does not hold the boy", run, "walk(300,50)");
		run.send(0, 1003, 1950, 50, 0);
		check.expectLog("mouse: a click right of 1910", run, "walk(1950,50)");
	}

	// MSG_LEFT: the call to the static 11 of the basket chapter checks the queue 3333
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.setStatics(hero, 16395);
		run._dispatcher._hero = hero;
		run._dispatcher._chapter = 188;
		run._dispatcher._walkLeftAllowed = 0;
		run._env._moveQueueId = 3333;
		run.send(2, 1018);
		check.expectLog("left: the queue 3333 is dropped", run, "movec(2,11);setq(2,-)");
	}

	// MSG_START_GAME of the raven: the soft death timer runs
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.addAni(115, 900, 380);
		run._fixture.addQueue(123, 3);
		run._dispatcher._hero = hero;
		run.send(115, 1004);
		check.expectLog("start raven", run, "setq(115,[17:100:0;17:101:0;17:102:0;17:1006:115]);rearm(msg3333)");
	}

	// MSG_START_GAME of the basket: the first queue runs at once, the second visit
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.addQueue(202, 3);
		run._fixture.addQueue(1124, 20);
		run._dispatcher._hero = hero;
		run._dispatcher._stageBasketDone = 1;
		run._dispatcher._basketEnding = 1;
		run._dispatcher._walkLeftAllowed = 1;
		run.send(188, 1004);

		Common::Array<Insert> list;

		add(list, 16, 867);
		add(list, 15, 870);
		add(list, 9, 1006, 188);
		add(list, 5, 635);
		add(list, 4, 633);
		add(list, 0, 631);
		add(list, 0, 634);
		check.expectLog("start basket again", run, "next" + queueAfter(3, Common::Array<Insert>()) + ";cdplay(3);next" + queueAfter(20, list));
		check.expect("start basket again: the words", run._dispatcher._basketStartDone == 1 && run._dispatcher._inputEnabled == 0
			&& run._dispatcher._cameraFollowOn == 0 && run._dispatcher._basketEnding == 0 && run._dispatcher._walkLeftAllowed == 0
			&& run._dispatcher._basketSwingReady == 1);
	}

	// MSG_START_GAME of the wolf: the boy the first time, the second time, the bear
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.addAni(255, 900, 380);
		run._fixture.addQueue(264, 8);
		run._fixture.addQueue(590, 2);
		run._fixture.addQueue(678, 1);
		run._dispatcher._hero = hero;
		run._dispatcher._heroStateId = 11;
		run._dispatcher._stickLatch = 1;
		run.send(255, 1004);

		Common::Array<Insert> list;
		Common::Array<Insert> ends;

		add(list, 5, 1006, 255);
		add(list, 3, 3335, 2);
		add(ends, 0, 1009, 255);
		check.expectLog("start wolf boy", run, "cd(6);walk(450,380);setq(2,[18:269:2;17:1090:2]);setq(255," + queueAfter(8, list, ends) + ")");
		check.expect("start wolf boy: the words", run._dispatcher._stageWolfStarted == 1 && run._dispatcher._chapter == 255
			&& run._dispatcher._stickLatch == 0 && run._dispatcher._inputEnabled == 0 && run._dispatcher._wolfAttackWatch == 1);

		run._env._log.clear();
		run._dispatcher._heroStateId = 31;
		run._dispatcher._stageWolfStarted = 0;
		run._dispatcher._stickLatch = 1;
		run.send(255, 1004);
		add(list, 1, 1090, 2);
		check.expectLog("start wolf boy, standing", run, "cd(6);walk(450,380);setq(2,[18:269:2]);setq(255," + queueAfter(8, list, ends) + ")");

		run._env._log.clear();
		run._dispatcher._stickLatch = 1;
		run._env._moveQueueId = 3333;
		run.send(255, 1004);
		check.expectLog("start wolf boy again", run, "setq(255,-);setq(2,-);cd(6);movec(2,16415);setq(2,-);setq(255,[17:100:0;17:101:0])");
		check.expect("start wolf boy again: the words", run._dispatcher._stickLatch == 0 && run._dispatcher._inputEnabled == 0);

		AniObject *bear = run._fixture.addAni(163, 100, 380);

		run._env._log.clear();
		run._dispatcher._hero = bear;
		run._dispatcher._wolfAttackCount = 3;
		run._dispatcher._wolfChasesBear = 1;
		run._env._moveQueueId = 3333;
		run.send(255, 1004);
		check.expectLog("start wolf bear", run, "setq(255,[17:100:0;17:101:0;17:1009:255]);setq(163,-);movec(163,318);setq(163,-);counter(wolfBeat,-1)");
		check.expect("start wolf bear: the words", run._dispatcher._wolfAttackCount == 0 && run._dispatcher._wolfChasesBear == 0
			&& run._dispatcher._bearWolfStarted == 1 && run._dispatcher._chapter == 255);
	}

	// MSG_END_GAME of the raven: the soft death timer stops
	{
		Run run;

		run._fixture.addAni(54, 3000, 380);
		run._dispatcher._chapter = 115;
		run.send(115, 1008);
		check.expectLog("end raven", run, "disarm(msg3333);setq(54,[2:1:54;17:1010:115])");
		run._dispatcher._chapter = 115;
		run._dispatcher._ravenSitEnabled = 1;
		run.send(115, 1008);
		check.expectLog("end raven, the stump", run, "disarm(msg3333);setq(54,[2:40:54;17:1010:115])");
	}

	// MSG_END_GAME of the wolf: the boy lost, the bear
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.addAni(255, 900, 380);
		run._fixture.addQueue(268, 2);
		run._dispatcher._hero = hero;
		run._dispatcher._chapter = 255;
		run.send(255, 1008, 0, 0, 1);
		check.expectLog("end wolf, the boy lost", run, "gotoend(255);loss;cd(11);pal(0);setq(255,-)");
		check.expect("end wolf, the boy lost: the chapter", run._dispatcher._chapter == 0);

		run._dispatcher._chapter = 255;
		run.send(255, 1008, 0, 0, 0);
		check.expectLog("end wolf, the boy wins", run, "gotoend(255);gotoend(2);setq(2,-);cd(12);save(255);setq(255,[17:100:0;17:101:0;17:1010:255])");

		AniObject *bear = run._fixture.addAni(163, 100, 380);

		run._fixture.addQueue(593, 2);
		run._fixture.addQueue(1122, 5);
		run._dispatcher._hero = bear;
		run._dispatcher._chapter = 255;
		run._dispatcher._heroStateId = 318;
		run.send(255, 1008, 0, 0, 1);
		check.expectLog("end wolf, the bear caught", run, "gotoend(255);loss;resetstate(1);show2(163,2595,356,168);setq(163,-);pal(0);setq(255,-)");

		Common::Array<Insert> list;
		Common::Array<Insert> ends;

		add(list, 2, 747);
		add(ends, 0, 1090);
		run._dispatcher._chapter = 255;
		run.send(255, 1008, 0, 0, 0);
		check.expectLog("end wolf, the bear wins", run, "gotoend(255);chain(163,318);setq(163," + queueAfter(5, list, ends) + ");disarm(wolfBeat);"
			"setq(255,[17:100:0;17:101:0;17:1010:255])");
		check.expect("end wolf, the bear wins: the words", run._dispatcher._inputEnabled == 0);
	}

	// MSG_END_GAME of the basket: the squirrel gets the call 3334
	{
		Run run;

		run._fixture.addAni(228, 1500, 380);
		AniObject *pot = run._fixture.addAni(305, 700, 300);
		run._fixture.addQueue(671, 4);
		run._dispatcher._chapter = 188;
		run._dispatcher._stageWolfStarted = 1;
		run._dispatcher._basketStartBlocked = 0;
		run.send(188, 1008);

		Common::Array<Insert> list;
		Common::Array<Insert> ends;

		add(list, 2, 640);
		add(ends, 0, 3334);
		check.expectLog("end basket", run, "rearm(idle);count(idle,720);gotoend(228);setq(228," + queueAfter(4, list, ends)
			+ Common::String::format(");show2(305,%d,%d,306);count(carefull,36)", pot->pivotX(), pot->pivotY()));
		check.expect("end basket: the words", run._dispatcher._basketStartBlocked == 0 && run._dispatcher._basketEnding == 1
			&& run._dispatcher._basketEndArmed == 1 && run._dispatcher._inputEnabled == 0);
	}

	// MSG_END_GAME of the goats: the cottage
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.addQueue(762, 2);
		run._fixture.addQueue(670, 3);
		run._dispatcher._hero = hero;
		run._dispatcher._albumSolvedCount = 5;
		run._dispatcher._inputEnabled = 0;
		run.send(340, 1008);
		check.expectLog("end goats, five games", run, "select(1);reset;setq(2,[17:100:0;17:101:0]);pal(1);resetkeep(288)");
		check.expect("end goats, five games: the words", run._dispatcher._inputEnabled == 1 && run._dispatcher._stanceStateDefault == 11
			&& run._dispatcher._stanceGoDefault == 7 && run._dispatcher._stanceStopDefault == 3);

		run._dispatcher._albumSolvedCount = 6;
		run._dispatcher._rectListA.push_back(Common::Rect(2200, 350, 3100, 480));
		run._dispatcher._rectListA.push_back(Common::Rect(0, 350, 100, 480));
		run.send(340, 1008);
		check.expectLog("end goats, six games", run, "select(1);cdprep(11);reset;setq(2,[17:100:0;17:101:0;17:102:0]);pal(1);resetkeep(288)");
		check.expect("end goats, six games: the words", run._dispatcher._rectListA.size() == 1 && run._dispatcher._stanceStateDefault == 276
			&& run._dispatcher._basketApproachWatch == 1 && run._dispatcher._bearApproachWatch == 1);

		run._dispatcher._finishedOnce = 1;
		run.send(340, 1008);
		check.expectLog("end goats, after the end", run, "restore(5);resetkeep(288)");
		check.expect("end goats, after the end: the words", run._dispatcher._finishedOnce == 0 && run._dispatcher._chapter == 0);
	}

	// MSG_END_END_GAME: the bear leaves the input as it is in the chapter of the wolf
	{
		Run run;
		AniObject *hero = run._fixture.addAni(163, 100, 380);

		run._fixture.addAni(255, 900, 380);
		run._dispatcher._hero = hero;
		run._dispatcher._inputEnabled = 0;
		run.send(255, 1010);
		check.expect("end end wolf, bear", run._dispatcher._inputEnabled == 0 && run._dispatcher._cameraFollowOn == 1);
		run.send(54, 1010);
		check.expect("end end stump, bear", run._dispatcher._inputEnabled == 1);
		run._dispatcher._inputEnabled = 0;
		run._dispatcher._hero = run._fixture.addAni(2, 100, 380);
		run.send(255, 1010);
		check.expect("end end wolf, boy", run._dispatcher._inputEnabled == 1 && run._dispatcher._walkLeftAllowed == 1);
	}

	// MSG_START_MOVE: the call of the squirrel is not made at the start
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);

		run._fixture.addMovement(hero, 5, true);
		run._dispatcher._hero = hero;
		run._dispatcher._potJumpDone = 1;
		run.send(2, 1011, 0, 0, 5);
		check.expectLog("start move", run, "");
		check.expect("start move: the jump stays", run._dispatcher._potJumpDone == 1 && run._dispatcher._squirrelCallPending == 0);
	}

	// MSG_STOP_MOVE of the boy
	{
		Run run;
		AniObject *hero = run._fixture.addAni(2, 100, 380);
		Statics *go = run._fixture.setStatics(hero, 16395);

		run._fixture.addMovement(hero, 5, false, go);
		run._dispatcher._hero = hero;
		run._dispatcher._heroStateId = 11;
		run.send(2, 1012, 0, 0, 73);
		check.expect("stop boy: the latch at 73", run._dispatcher._stickLatch == 1);

		// the basket starts at the stop near it
		AniObject *basket = run._fixture.addAni(188, 400, 380);

		run._fixture.addQueue(202, 3);
		hero->setPos(500, 380);
		run._dispatcher._albumSolvedCount = 5;
		run.send(2, 1012, 0, 0, 5);
		check.expectLog("stop boy: five games", run, "disarm(carefull);disarm(stick)");
		run._dispatcher._albumSolvedCount = 6;
		run.send(2, 1012, 0, 0, 5);
		check.expect("stop boy: six games start the basket", run._dispatcher._basketStartDone == 0 && run._env._log.contains("next["));
		run._env._log.clear();

		run._dispatcher._basketStartDone = 1;
		run.send(2, 1012, 0, 0, 5);
		check.expectLog("stop boy: the basket started", run, "disarm(carefull);disarm(stick)");
		run._dispatcher._basketStartDone = 0;
		hero->setPos(700, 380);
		run.send(2, 1012, 0, 0, 5);
		check.expectLog("stop boy: too far", run, "disarm(carefull);disarm(stick)");
		hero->setPos(400, 380);
		run.send(2, 1012, 0, 0, 5);
		check.expectLog("stop boy: left of the basket", run, "disarm(carefull);disarm(stick)");
		basket->setPos(400, 380);

		// the stop in the stance 31
		Statics *wait = run._fixture.setStatics(hero, 31);

		run._fixture.addMovement(hero, 6, false, wait);
		run._fixture.addQueue(588, 2);
		run._dispatcher._chapter = 255;
		hero->setPos(2100, 380);
		run._dispatcher._wolfBeatAllowed = 0;
		run._dispatcher._inputEnabled = 0;
		run.send(2, 1012, 0, 0, 6);
		check.expectLog("stop boy 31: the wolf does not beat", run, "counter(carefull,0)");
		check.expect("stop boy 31: the input", run._dispatcher._inputEnabled == 0);
		run._dispatcher._wolfBeatAllowed = 1;
		run.send(2, 1012, 0, 0, 6);
		check.expect("stop boy 31: the wolf beats", run._dispatcher._inputEnabled == 1 && run._env._log.contains("counter(carefull,0)"));
		run._env._log.clear();
		run._dispatcher._chapter = 0;
		run._dispatcher._opponentObject = basket;
		run.send(2, 1012, 0, 0, 6);
		check.expectLog("stop boy 31: no chapter", run, "counter(carefull,0)");
		check.expect("stop boy 31: no opponent", run._dispatcher._opponentObject == nullptr);
	}

	// MSG_STOP_MOVE of the raven, the bear, the basket, the squirrel and the wolf
	{
		Run run;
		AniObject *hero = run._fixture.addAni(163, 100, 380, 8);

		run._dispatcher._hero = hero;
		run._dispatcher._chapter = 115;
		run.send(115, 1012, 0, 0, 149);
		check.expectLog("stop raven 149", run, "rearm(raven3x1050)");
		run.send(115, 1012, 0, 0, 116);
		check.expectLog("stop raven 116", run, "");

		run.send(163, 1012, 0, 0, 301);
		check.expect("stop bear 301", hero->_shadowsOn == 1);
		run.send(163, 1012, 0, 0, 317);
		check.expectLog("stop bear 317", run, "cdplay(7)");

		run._fixture.addAni(188, 400, 380);
		run._fixture.addAni(464, 0, 0);
		run._fixture.addAni(470, 0, 0);
		run.send(188, 1012, 0, 0, 1);
		check.expectLog("stop basket, not started", run, "");
		run._dispatcher._basketEndArmed = 1;
		run._dispatcher._basketEnding = 1;
		run.send(188, 1012, 0, 0, 1);
		check.expectLog("stop basket", run, "stopclear(188);setq(188,-);stopclear(464);stopclear(470)");
		check.expect("stop basket: the word", run._dispatcher._basketEndArmed == 0);

		Common::Array<Insert> list;

		add(list, 2, 873);
		run._dispatcher._potJumpDone = 1;
		run._fixture.addAni(228, 0, 0, 0);
		run._fixture.addAni(216, 0, 0, 0);
		run._fixture.addQueue(534, 3);
		hero->setPos(2100, 380);
		run.send(216, 1012, 0, 0, 1);
		check.expectLog("stop squirrel", run, "setq(216," + queueAfter(3, list) + ")");
		check.expect("stop squirrel: the word", run._dispatcher._potJumpDone == 0);
		run._dispatcher._potJumpDone = 1;
		run._dispatcher._squirrelCallPending = 0;
		hero->_flags = 0;
		run.send(216, 1012, 0, 0, 1);
		check.expectLog("stop squirrel, the boy is not at the pot", run, "");
		check.expect("stop squirrel, the boy is not at the pot: the word", run._dispatcher._potJumpDone == 0);

		run._dispatcher._wolfAttackWatch = 0;
		run._dispatcher._wolfChasesBear = 0;
		run._dispatcher._wolfAttackCount = 0;

		for (int i = 0; i < 3; i++)
			run.send(255, 1012, 0, 0, 120);

		check.expect("stop wolf 120, three times", run._dispatcher._wolfAttackWatch == 0 && run._dispatcher._wolfChasesBear == 0);
		run.send(255, 1012, 0, 0, 119);
		run.send(255, 1012, 0, 0, 120);
		check.expect("stop wolf 120, four times", run._dispatcher._wolfAttackWatch == 1 && run._dispatcher._wolfChasesBear == 1);
	}

	// MSG_STOP_BASKET
	{
		Run run;

		run._fixture.addAni(216, 0, 0);
		run._fixture.addQueue(217, 14);
		run.send(0, 3334);

		Common::Array<Insert> list;
		Common::Array<Insert> ends;

		add(list, 13, 642);
		add(list, 10, 872);
		add(list, 3, 639);
		add(ends, 0, 1063, 188);
		add(ends, 0, 1010, 188);
		check.expectLog("stop basket kind", run, "setq(216,-);next" + queueAfter(14, list, ends));
		check.expect("stop basket kind: the word", run._dispatcher._heroRightOfLookZone == 1);
	}

	debug("DT czech b: %d checks, %d failures", check._checks, check._failures);

	return check._failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
