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
#include "ngi/scene.h"
#include "ngi/sound.h"
#include "ngi/adv/mdream/album.h"
#include "ngi/adv/mdream/dispatcher.h"
#include "ngi/adv/mdream/env.h"
#include "ngi/adv/mdream/inert_env.h"
#include "ngi/adv/mdream/rules.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

// word_4644A0: the bit of the album game of the object that the index of the bag stands for
const int kGameBits[7] = { 8, 16, 32, 64, 2, 4, 1 };

// the z of MSG_RESTART_GAME_TOTAL after the raven: no loss movie
const int kSoftDeath = 17;

} // End of anonymous namespace

// MSG_BOY_LOOSE_VORON (426650): the raven made the boy fall twice, the restart has no loss
void Dispatcher::onBoyLooseVoron(Message *msg) {
	if (voronEndCounter() != 0 || !_hero)
		return;

	_inputEnabled = 0;

	MessageQueue *queue = copyQueue(1123);	// BOY_LOOSE_VORON_TOT

	queue->addCommandToEnd(newCommand(0, kCmdMessage, 2010, 0, 0, kSoftDeath));	// MSG_RESTART_GAME_TOTAL
	_env->aniSetMessageQueue(_hero, queue);
}

// MSG_INGAME_STOP (4271B9): sub_40B890 gives the index of the game of the kind, sub_4390A0 marks it
void Dispatcher::markSolvedGame(int kind) {
	if (!(static_cast<uint16>(kind) & static_cast<uint16>(_albumSolvedMask)) || !_randomBag7)
		return;

	for (int i = 0; i < 7; i++) {
		if (kGameBits[i] == kind) {
			_randomBag7->markUsed(i);
			return;
		}
	}
}

// RandomBag, sub_4390A0: the entry stays used when the bag is filled again
void RandomBag::markUsed(int index) {
	const int size = _used.size();

	if (index < 0 || index >= size)
		return;

	if (!_used[index])
		_remaining--;

	_kept[index] = 1;
	_used[index] = 1;

	if (!_remaining) {
		_remaining = size;

		for (int i = 0; i < size; i++) {
			_used[i] = _kept[i];

			if (_used[i])
				_remaining--;
		}
	}
}

// MSG_GETOUT_COTTAGE (4279D0): the goats stop and a goat that is not solved yet is clicked
void Dispatcher::startRandomGoat() {
	NGI::Scene *cottage = g_ngi->findScene(288);	// COTTAGE

	for (int i = 0; i < 7; i++) {
		AniObject *goat = cottage ? sceneAniObject(cottage, kGoatIds[i]) : nullptr;

		if (goat)
			_env->aniSetMessageQueue(goat, nullptr);
	}

	postKept(kGoatIds[_env->randomBagNext(_randomBag7)], 2002);	// MSG_CLICK_OBJECT
}

// MSG_HIDE_GOATS (422B88): in the cottage every goat but the clicked one is hidden
void Dispatcher::hideOtherGoats() {
	if (scene()->_sceneId != 288)	// COTTAGE
		return;

	for (int i = 0; i < 7; i++) {
		AniObject *goat = objectById(kGoatIds[i]);

		if (goat && goat->_id != _clickedGoat) {
			_env->aniGotoMovementEnd(goat);
			_env->aniSetMessageQueue(goat, nullptr);
			_env->aniHide(goat);
		}
	}
}

// MSG_CLICK_OBJECT (41FF7A): the boy with the pot is clicked at the bear, left or right of it
void Dispatcher::clickBearWithPot() {
	AniObject *bear = objectById(163);	// BEAR

	if (!bear || !_hero)
		return;

	const int heroSide = _hero->pivotX() + currSize(_hero).x / 2;

	if (heroSide > bear->pivotX() - currSize(bear).x / 2 - 100) {
		_potCarrierRight = 1;
		post(0, 1003, 0, 300, 1);	// MSG_MOUSE
	} else {
		_bearGivePotWatch = 1;
		post(0, 1003, 650, 300, 1);	// MSG_MOUSE
		_inputEnabled = 0;
	}
}

// MSG_RESTART_GAME_TOTAL (427BCD): the loss and the soft death at the raven
void Dispatcher::restartAfterLoss(Message *msg) {
	const bool soft = msg->_z == kSoftDeath;

	if (!soft) {
		_env->playLoss();
		_afterRealLoss = 1;
	}

	const bool farFromRaven = _hero && _hero->pivotX() < 3800;

	_env->resetState(1);

	// after the first loss the bear waits at the place of the end of the bear stage
	if (_afterRealLoss) {
		AniObject *bear = objectById(163);	// BEAR

		if (bear) {
			_env->aniShow2(bear, 2595, 356, 168);
			_env->aniSetMessageQueue(bear, nullptr);
			bear->_z = 60;
		}

		_basketApproachWatch = 1;
		_bearPassed = 1;
	}

	if (soft) {
		_inputEnabled = 0;

		MessageQueue *queue = copyQueue(farFromRaven ? 1126 : 1127);	// BOY_AFTER_VOR_FAR, BOY_AFTER_VOR_NEAR

		cmdMsg(queue, 0, 1090);	// MSG_REACT
		_env->queueNext(queue);
	} else {
		_rectListA.push_back(Common::Rect(2200, 350, 3100, 480));
		_env->setPalette(0);
	}

	post(0, 3000);	// MSG_GAME_START
}

// the buffer of the sound is set to its start (IDirectSoundBuffer::SetCurrentPosition 0, 41ECF1)
void RuntimeEnv::soundRewind(Scene *scene, int kind) {
	Sound *sound = _runtime->findSound(scene, kind);

	if (sound && sound->isPlaying())
		sound->stop();
}

int RuntimeEnv::albumKind(AlbumOverlay *overlay) {
	return static_cast<AlbumScreen *>(overlay)->_kind;
}

// the self test of the kinds of this part, the game data of the exe of 1999

namespace {

class TestOverlay : public AlbumOverlay {
public:
	TestOverlay(int kind) : _kind(kind) {
	}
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
	}

	int _kind;
};

// the calls of the dispatcher are written to a log, the kinds before 1027 are only noted
class RecordEnv : public InertEnv {
public:
	Common::String _log;
	int _counter = 0;
	int _bagIndex = 0;
	MessageQueue *_lastQueue = nullptr;
	MessageQueue *_speech = nullptr;
	Scene *_forest = nullptr;

	void add(const Common::String &text) {
		if (!_log.empty())
			_log += " ";

		_log += text;
	}

	static int idOf(AniObject *ani) {
		return ani ? ani->_id : 0;
	}

	void tickTimersAndSounds(Message *msg) override {
		add(Common::String::format("m%d/%d", msg->_cmd, msg->_parentId));

		if (msg->_cmd <= 1026)
			msg->_cmd = 9999;
	}
	int timerCounter(TimedCommand *timer) override {
		return _counter;
	}
	void timerRearm(TimedCommand *timer) override {
		add("rearm");
	}
	int crtRand() override {
		return 0;
	}
	int randomBagNext(RandomBag *bag) override {
		return _bagIndex;
	}
	void releaseIdleSounds(Scene *scene) override {
		add("release");
	}
	void cdQueueTrack(int track) override {
		add(Common::String::format("cdq%d", track));
	}
	void cdPlayTrack(int track) override {
		add(Common::String::format("cdplay%d", track));
	}
	void resetState(int stage) override {
		add(Common::String::format("reset%d", stage));

		// the stage is the forest again
		if (_forest)
			g_ngi->_currentScene = _forest;
	}
	void playLoss() override {
		add("loss");
	}
	void setPalette(int fade) override {
		add(Common::String::format("palette%d", fade));
	}
	void startStoneFall(int dir) override {
		add(Common::String::format("stone%d", dir));
	}
	MessageQueue *makeGoatSpeechQueue(int goatId) override {
		add(Common::String::format("speech%d", goatId));
		return _speech;
	}
	void soundRewind(Scene *scene, int kind) override {
		add(Common::String::format("rewind%d", kind));
	}
	int albumKind(AlbumOverlay *overlay) override {
		return static_cast<TestOverlay *>(overlay)->_kind;
	}
	void aniGotoMovementEnd(AniObject *ani) override {
		add(Common::String::format("end%d", idOf(ani)));
	}
	void aniSetMessageQueue(AniObject *ani, MessageQueue *queue) override {
		_lastQueue = queue;
		add(Common::String::format("setq%d,%d", idOf(ani), queue ? queue->_id : 0));
	}
	void queueNext(MessageQueue *queue) override {
		_lastQueue = queue;
		add(Common::String::format("next%d", queue ? queue->_id : 0));
	}
	void aniStartMovement(AniObject *ani, int movementId, int queueId, int x, int y) override {
		add(Common::String::format("mov%d,%d", idOf(ani), movementId));
	}
	void aniShow2(AniObject *ani, int x, int y, int movementId) override {
		add(Common::String::format("show%d,%d,%d,%d", idOf(ani), x, y, movementId));
	}
	void aniHide(AniObject *ani) override {
		add(Common::String::format("hide%d", idOf(ani)));
	}
	void aniUnloadMovements(AniObject *ani) override {
		add(Common::String::format("unload%d", idOf(ani)));
	}
	bool aniPixelOverlap(AniObject *ani, AniObject *other) override {
		return false;
	}
	bool aniPixelOverlapGrid(AniObject *ani, AniObject *other, int &cell) override {
		return false;
	}
};

struct Check {
	int failures = 0;
	int total = 0;
};

void expectLog(Check &check, RecordEnv &env, const char *name, const Common::String &expected) {
	check.total++;

	if (env._log != expected) {
		warning("DT czech c: %s\n  got      %s\n  expected %s", name, env._log.c_str(), expected.c_str());
		check.failures++;
	}

	env._log.clear();
}

void expectTrue(Check &check, const char *name, bool value) {
	check.total++;

	if (!value) {
		warning("DT czech c: %s", name);
		check.failures++;
	}
}

void send(Dispatcher &d, int parent, int kind, int x = 0, int y = 0, int z = 0) {
	d.handle(new Message(parent, kind, x, y, z, 1, 0, 0, 0), true);
}

// the message of the command of the queue, at the index
bool commandIs(MessageQueue *queue, int index, int parent, int kind, int messageNum, int z) {
	Command *command = queue ? queue->getCommandByIndex(index) : nullptr;

	return command && command->_parentId == parent && command->_cmd == kind && command->_messageNum == messageNum && command->_z == z;
}

} // End of anonymous namespace

bool selfTestCzechC() {
	Check check;
	RecordEnv env;
	Dispatcher d(&env);
	Scene *scene = g_ngi->_currentScene;

	if (!scene || scene->_sceneId != 1 || !czechRules()) {
		warning("DT czech c: the forest of the exe of 1999 is not the scene");
		return false;
	}

	AniObject *boy = scene->findAniObjectByCopy(2);
	AniObject *bear = scene->findAniObjectByCopy(163);
	AniObject *wolf = scene->findAniObjectByCopy(255);
	AniObject *mushman = scene->findAniObjectByCopy(649);

	if (!boy || !bear || !wolf || !mushman) {
		warning("DT czech c: objects of the forest are missing");
		return false;
	}

	env._forest = scene;
	d._hero = boy;
	boy->setPos(2100, 380);

	// 1040: the raven hit, the timer of the fall starts again while the end of the raven does not run
	d._chapter = 115;
	d._attackDone = 0;
	env._counter = 0;
	{
		// the overlap of the pixels is set for this check only
		class OverlapEnv : public RecordEnv {
		public:
			bool aniPixelOverlap(AniObject *ani, AniObject *other) override {
				return true;
			}
		} hit;
		Dispatcher hitDispatcher(&hit);

		hitDispatcher._hero = boy;
		hitDispatcher._chapter = 115;
		hitDispatcher._inputEnabled = 1;
		send(hitDispatcher, 115, 1040);
		expectTrue(check, "1040 raven hit fall", hit._log.contains("m1051/2") && hit._log.contains("rearm"));
		hit._log.clear();
		hitDispatcher._attackDone = 0;
		hit._counter = 2;
		send(hitDispatcher, 115, 1040);
		expectTrue(check, "1040 raven hit, the end runs", hit._log.contains("m1051/2") && !hit._log.contains("rearm"));
		hitDispatcher._hero = nullptr;
	}
	d._chapter = 0;
	env._log.clear();

	// 1051: the boy falls, the input is off until he stands (MSG_REACT)
	d._inputEnabled = 1;
	d._heroStateId = 31;
	d._chapter = 115;
	d._walkLeftAllowed = 0;
	send(d, 2, 1051);
	expectLog(check, env, "1051", "m1051/2 setq2,126");
	expectTrue(check, "1051 state", !d._inputEnabled && d._attackDone && d._walkLeftAllowed && d._heroStateId == 31);
	expectTrue(check, "1051 queue", env._lastQueue->getCommandByIndex(0)->_messageNum == 187 && env._lastQueue->getCommandByIndex(1)->_messageNum == 187
		&& commandIs(env._lastQueue, env._lastQueue->getCount() - 1, 2, kCmdMessage, 1090, 0));
	d._heroStateId = 11;
	d._inputEnabled = 1;
	send(d, 2, 1051);
	expectTrue(check, "1051 stick", env._lastQueue->getCommandByIndex(0)->_messageNum == 78 && !d._inputEnabled);
	env._log.clear();

	// 1052: the stump takes only the boy, the raven keeps the input off, the wolf
	d._chapter = 54;
	d._hero = bear;
	send(d, 2, 1052);
	expectLog(check, env, "1052 stump, the bear", "m1052/2");
	d._hero = boy;
	send(d, 2, 1052);
	expectLog(check, env, "1052 stump", "m1052/2 m1008/54 end2 setq2,345");
	d._chapter = 115;
	d._inputEnabled = 1;
	d._walkLeftAllowed = 0;
	send(d, 2, 1052);
	expectLog(check, env, "1052 raven", "m1052/2 setq2,136 m1008/115");
	expectTrue(check, "1052 raven state", !d._inputEnabled && d._walkLeftAllowed && d._heroStateId == 31);
	d._chapter = 255;
	d._wolfBeatAllowed = 1;
	d._albumSolvedCount = 0;
	send(d, 255, 1052);
	expectLog(check, env, "1052 wolf, the boy", "m1052/255 end255 setq255,0 setq255,898 end2 setq2,897");
	{
		MessageQueue *queue = env._lastQueue;
		const int count = queue->getCount();

		expectTrue(check, "1052 wolf flag", (rules2004() ? d._wolfBeatAllowed : !d._wolfBeatAllowed) && d._attackDone && !d._inputEnabled);
		expectTrue(check, "1052 wolf boy queue", commandIs(queue, count - 2, 0, kCmdMessage, 1090, 0) && commandIs(queue, count - 1, 255, kCmdMessage, 1008, 1));
	}
	d._wolfBeatAllowed = 1;
	d._albumSolvedCount = d.albumGamesNeeded() - 1;
	send(d, 255, 1052);
	expectTrue(check, "1052 wolf, five games no pot", env._lastQueue->getCommandByIndex(env._lastQueue->getCount() - 1)->_parentId == 255);
	env._log.clear();
	d._albumSolvedCount = d.albumGamesNeeded();
	send(d, 255, 1052);
	{
		MessageQueue *queue = env._lastQueue;

		expectTrue(check, "1052 wolf, the pot of six games", commandIs(queue, queue->getCount() - 1, 305, kCmdShow, 306, 50));
	}
	d._albumSolvedCount = 0;
	d._hero = bear;
	bear->setPos(2100, 380);
	d._wolfBeatAllowed = 1;
	env._log.clear();
	send(d, 255, 1052);
	expectLog(check, env, "1052 wolf, the bear", "m1052/255 end255 setq255,0 setq255,898 end163 setq163,0");
	expectTrue(check, "1052 wolf bear", d._wolfBeatAllowed && d._attackDone && !d._inputEnabled);
	d._hero = boy;
	boy->setPos(1000, 380);
	send(d, 255, 1052);
	expectLog(check, env, "1052 wolf, left of 2000", "m1052/255 end255 setq255,0 end2 setq2,270");
	expectTrue(check, "1052 wolf restart", commandIs(env._lastQueue, env._lastQueue->getCount() - 1, 0, kCmdMessage, 2010, 1));
	boy->setPos(2100, 380);
	d._chapter = 0;

	// 1060: the squirrels keep their queues
	d._stageBasketDone = 0;
	d._basketSwingReady = 0;
	send(d, 188, 1060);
	expectLog(check, env, "1060", "m1060/188 mov188,189");
	expectTrue(check, "1060 state", !d._inputEnabled && !d._walkLeftAllowed && !d._walkRightAllowed && d._basketSwingReady == 1);

	// 1069: the mushman is unloaded too
	send(d, 0, 1069);
	expectLog(check, env, "1069", "m1069/0 unload188 unload649 unload2");
	expectTrue(check, "1069 state", d._hero == bear && d._heroStateId == 318 && d._inputEnabled && d._stumpRound == -1);
	d._hero = boy;

	// 3333: the soft fall, only when the end of the raven does not run
	d._inputEnabled = 1;
	env._counter = 1;
	send(d, 115, 3333);
	expectLog(check, env, "3333 running", "m3333/115");
	expectTrue(check, "3333 running state", d._inputEnabled);
	env._counter = 0;
	send(d, 115, 3333);
	expectLog(check, env, "3333", "m3333/115 setq2,1123");
	expectTrue(check, "3333 state", !d._inputEnabled);
	expectTrue(check, "3333 queue", commandIs(env._lastQueue, env._lastQueue->getCount() - 1, 0, kCmdMessage, 2010, 17));
	d._hero = nullptr;
	d._inputEnabled = 1;
	send(d, 115, 3333);
	expectLog(check, env, "3333 without the boy", "m3333/115");
	d._hero = boy;

	// 1079, 1080, 1112: the game that was solved leaves the bag of the goats
	RandomBag bag(7);

	d._randomBag7 = &bag;
	d._albumSolvedMask = 127;
	d._albumSolvedCount = 0;
	d._finishedOnce = 0;
	d._overlayObject = new TestOverlay(16);
	send(d, 0, 1079);
	expectLog(check, env, "1079", "m1079/0 cdq14 release");

	{
		bool seen = false;

		for (int i = 0; i < 20; i++)
			seen = seen || bag.next() == 1;

		expectTrue(check, "1079 the game 16 is out of the bag", !seen);
	}

	RandomBag second(7);

	d._randomBag7 = &second;
	d._albumSolvedCount = d.albumGamesNeeded();
	d._overlayObject = new TestOverlay(16);
	send(d, 0, 1079);
	{
		bool seen = false;

		for (int i = 0; i < 7; i++)
			seen = seen || second.next() == 1;

		expectTrue(check, "1079 six games, no mark", seen);
	}
	d._albumSolvedCount = 0;
	d._finishedOnce = 1;
	d._overlayObject = new TestOverlay(16);
	send(d, 0, 1079);
	d._finishedOnce = 0;
	d._albumSolvedMask = 0;
	d._overlayObject = new TestOverlay(32);
	send(d, 0, 1079);
	d._overlayObject = nullptr;
	env._log.clear();
	send(d, 0, 1080);
	expectTrue(check, "1080", d._albumSolvedCount == 6 && d._albumSolvedMask == 127);
	env._log.clear();
	send(d, 0, 1112);
	expectLog(check, env, "1112", "m1112/0 cdplay3");

	// 2002: the bear is clicked by the boy with the pot
	d._chapter = 0;
	d._stageWolfStarted = 1;
	d._inputEnabled = 1;
	d._heroStateId = 276;
	d._bearClimbArmed = 0;
	boy->setPos(100, 380);
	bear->setPos(1500, 380);
	d._bearGivePotWatch = 0;
	d._potCarrierRight = 0;
	env._log.clear();
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear, the boy left", "m2002/163 m1003/0");
	expectTrue(check, "2002 bear, the boy left state", d._bearGivePotWatch == 1 && !d._inputEnabled && !d._potCarrierRight);
	d._inputEnabled = 1;
	boy->setPos(1500, 380);
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear, the boy right", "m2002/163 m1003/0");
	expectTrue(check, "2002 bear, the boy right state", d._potCarrierRight == 1 && d._inputEnabled);
	d._stageWolfStarted = 0;
	d._bearApproachWatch = 0;
	d._stumpPassed = 0;
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear, no walk", "m2002/163");
	d._stumpPassed = 1;
	d._bearPassed = 0;
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear, the walk left", "m2002/163 m1003/2");
	d._bearPassed = 1;
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear, the bear is passed", "m2002/163");
	d._bearApproachWatch = 1;
	send(d, 163, 2002);
	expectLog(check, env, "2002 bear, the stick is dropped", "m2002/163 m1003/2");

	// 2002: the pot of the boy at the pot (the click of the walk has the z 21)
	AniObject *pot = scene->findAniObjectByCopy(305);

	if (pot) {
		d._heroStateId = 11;
		d._inputEnabled = 1;
		send(d, 305, 2002);
		expectLog(check, env, "2002 pot", "m2002/305 m1003/2");
		expectTrue(check, "2002 pot state", d._potPickWatch == 1);
	}

	// 2002: the mushman vanishes only left of the limit
	mushman->_flags &= ~1;
	if (mushman->currStatics() && (mushman->currStatics()->_id == 190 || mushman->currStatics()->_id == 16574)) {
		mushman->setPos(1600, 400);
		send(d, 649, 2002);
		expectLog(check, env, "2002 mushman at the limit", "m2002/649");
		mushman->setPos(1000, 400);
		send(d, 649, 2002);
		expectTrue(check, "2002 mushman left", env._log.contains("next") && env._log.contains("m2002/649"));
		env._log.clear();
	}

	// 2003: the sound is set to its start before the message of the sound
	d._chapter = 163;
	d._stickLatch = 1;
	d._bearSleepState = 181;
	d._inputEnabled = 1;
	env._log.clear();
	send(d, 2, 2003);
	expectLog(check, env, "2003 bear", "m2003/2 rewind700 m700/0");
	{
		SoundList *list = scene->_soundList.release();

		d._bearSleepState = 181;
		send(d, 2, 2003);
		expectLog(check, env, "2003 bear without sounds", "m2003/2");
		scene->_soundList.reset(list);
	}
	d._chapter = 0;
	d._bearSleepState = 181;

	// the cottage: the random goat, the goat that is clicked, the goats that hide
	Scene *cottage = g_ngi->findScene(288);

	if (!cottage) {
		warning("DT czech c: the cottage is missing");
		check.failures++;
	} else {
		d._albumSolvedCount = 3;
		d._finishedOnce = 0;
		env._bagIndex = 2;
		env._log.clear();
		send(d, 0, 2900);
		expectLog(check, env, "2900 random goat", "m2900/0 setq340,0 setq356,0 setq353,0 setq357,0 setq358,0 setq359,0 setq360,0 m2002/353");
		d._albumSolvedCount = d.albumGamesNeeded();
		send(d, 0, 2900);
		expectLog(check, env, "2900 six games", "m2900/0 m1008/340");
		d._albumSolvedCount = 0;
		d._finishedOnce = 1;
		send(d, 0, 2900);
		expectLog(check, env, "2900 finished once", "m2900/0 m1008/340");
		d._finishedOnce = 0;

		g_ngi->_currentScene = cottage;
		d._clickedGoat = 356;
		send(d, 0, 2999);
		expectLog(check, env, "2999", "m2999/0 end340 setq340,0 hide340 end353 setq353,0 hide353 end357 setq357,0 hide357 end358 setq358,0 hide358 end359 setq359,0 hide359 end360 setq360,0 hide360");
		g_ngi->_currentScene = scene;
		send(d, 0, 2999);
		expectLog(check, env, "2999 in the forest", "m2999/0");

		g_ngi->_currentScene = cottage;
		env._speech = new MessageQueue(900);
		d._goatsClickable = 1;
		d._clickedGoat = 0;
		send(d, 358, 2002);
		expectLog(check, env, "2002 goat", "m2002/358 end358 setq358,349 speech358 next900");
		expectTrue(check, "2002 goat state", d._clickedGoat == 358 && !d._goatsClickable);
		expectTrue(check, "2002 goat speech", env._speech->getCount() == 2 && commandIs(env._speech, 0, 358, kCmdSetAniQueue, 1, 0) && commandIs(env._speech, 1, 340, kCmdMessage, 1009, 0));
		delete env._speech;
		env._speech = nullptr;

		// 2010: in the cottage the game of the goats ends first
		d._hero = boy;
		boy->setPos(3000, 380);
		d._rectListA.clear();
		send(d, 0, 2010, 0, 0, 17);
		expectLog(check, env, "2010 in the cottage", "m2010/0 m1008/340 reset1 next1126 m3000/0");
		g_ngi->_currentScene = scene;
	}

	// 2010: after the raven, the boy stands at the raven again, no loss
	d._hero = boy;
	boy->setPos(3000, 380);
	d._rectListA.clear();
	env._log.clear();
	send(d, 0, 2010, 0, 0, 17);
	expectLog(check, env, "2010 soft death", "m2010/0 reset1 next1126 m3000/0");
	expectTrue(check, "2010 soft death state", !d._inputEnabled && !d._afterRealLoss && d._rectListA.empty());
	expectTrue(check, "2010 soft death queue", commandIs(env._lastQueue, env._lastQueue->getCount() - 1, 0, kCmdMessage, 1090, 0));
	boy->setPos(4000, 380);
	send(d, 0, 2010, 0, 0, 17);
	expectLog(check, env, "2010 soft death, far", "m2010/0 reset1 next1127 m3000/0");

	// 2010: a real loss, then the bear stands at the place of the end of its stage
	send(d, 0, 2010, 0, 0, 1);
	expectLog(check, env, "2010 loss", "m2010/0 loss reset1 show163,2595,356,168 setq163,0 palette0 m3000/0");
	expectTrue(check, "2010 loss state", d._afterRealLoss == 1 && d._bearPassed == 1 && d._basketApproachWatch == 1 && d._rectListA.size() == 1 && bear->_z == 60);
	send(d, 0, 2010, 0, 0, 17);
	expectLog(check, env, "2010 soft death after a loss", "m2010/0 reset1 show163,2595,356,168 setq163,0 next1127 m3000/0");

	// the walks of the boy past the bear stop at 2550 in the build of 2004 until the bear is hit
	d._bearApproachWatch = 1;
	d._bearPassed = 1;
	d._bearPassAllowed = 0;
	d._cameraFollowOn = 0;
	d._walkLimited = 1;
	boy->setPos(2100, 380);
	d.limitWalks();
	expectTrue(check, "walk limit before 2550", d._cameraFollowOn == 1 && !d._walkLimited);
	boy->setPos(2600, 380);
	d.limitWalks();
	expectTrue(check, "walk limit after 2550", !d._cameraFollowOn && d._walkLimited);
	d._bearPassAllowed = 1;
	d.limitWalks();
	expectTrue(check, "walk limit after the hit", !d._walkLimited);
	d._bearPassAllowed = 0;
	d._bearApproachWatch = 0;
	d._bearPassed = 0;

	debug("DT czech c: %d checks, %d failures", check.total, check.failures);

	d._overlayObject = nullptr;
	d._randomBag7 = nullptr;
	d._hero = nullptr;

	return check.failures == 0;
}

} // End of namespace Mdream

} // End of namespace NGI
