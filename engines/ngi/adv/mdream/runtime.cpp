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

#include "audio/mixer.h"
#include "common/events.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/sound.h"
#include "ngi/adv/mdream/dispatch_if.h"
#include "ngi/adv/mdream/dispatcher.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

Runtime *g_runtime = nullptr;

enum {
	kMsgTestDist = 214,
	kMsgLoop = 1016,
	kMsgHit = 1007,
	kMsgIdle = 1001,
	kMsgMouseDown = 1003,
	kMsgKeyLeft = 1018,
	kMsgKeyRight = 1019,
	kMsgKeyLeftUp = 1020,
	kMsgKeyRightUp = 1021,
	kMsgMouseMove = 2000,
	kMsgMouseUp = 2001,
	kMsgChangeState = 2880,
	kMsgGameStart = 3000,
	kChapterBasket = 188,
	kForestScene = 1
};

Message *makeMessage(int parentId, int kind, int x = 0, int y = 0, int z = 0) {
	return new Message(parentId, kind, x, y, z, 1, 0, 0, 0);
}

} // End of namespace

Runtime *rt() {
	return g_runtime;
}

bool tickTimersAndSounds(Message *msg) {
	return g_runtime ? g_runtime->tickTimersAndSounds(msg) : false;
}

// TimedCommand_ctor (402240)
TimedCommand::TimedCommand(Message *message, int count, int key, int oneShot, int aux) {
	_key = key;
	_count = count;
	_aux = aux;
	_oneShot = oneShot;
	_armed = 0;
	_message = message;
	_counter = aux;
}

TimedCommand::~TimedCommand() {
	delete _message;
}

// TimedCommand_setf3c (402350)
void TimedCommand::setf3c(int counter) {
	if (counter != -1)
		_counter = counter;

	_armed = 1;
}

// TimedCommand_rearm (402370)
void TimedCommand::rearm() {
	_armed = 1;
	_counter = _aux;
}

// TimedCommand_firef34 (402380)
void TimedCommand::fire() {
	if (!_armed)
		return;

	_counter++;

	if (_count > _counter)
		return;

	debugC(3, kDebugEvents, "TimedCommand: key %d sends message %d to %d", _key, _message->_cmd, _message->_parentId);

	if (g_runtime)
		g_runtime->_timerFired[_message->_cmd]++;

	dispatch(_message, false);

	_armed = 0;

	if (!_oneShot) {
		if (_aux != -1)
			_counter = _aux;

		_armed = 1;
	}
}

// TimedCommand_disarm (4023D0)
void TimedCommand::disarm() {
	_armed = 0;
}

// RandomBag_ctor (409C00)
RandomBag::RandomBag(int size) : _used(size, 0), _remaining(size) {
}

// RandomBag_next (409C60): the draw uses the random numbers of the engine
int RandomBag::next() {
	const int size = _used.size();
	int draw = _remaining > 0 ? g_ngi->_rnd.getRandomNumber(_remaining - 1) : 0;

	for (int i = 0; i < size; i++) {
		if (!_used[i]) {
			if (!draw) {
				draw = i;
				_used[i] = 1;
				_remaining--;
				break;
			}

			draw--;
		}
	}

	if (!_remaining) {
		_remaining = size;

		for (int i = 0; i < size; i++)
			_used[i] = 0;
	}

	return draw;
}

Runtime::Runtime(NGIEngine *vm) : _vm(vm) {
	_hero = nullptr;
	_startQueue = nullptr;
	_randomBag7 = nullptr;
	_heroGoId = 0;
	_heroStopId = 0;
	_heroStateId = 0;
	_chapter = 0;
	_frameCounter = 0;
	_appActive = true;
	_modalRunning = false;
	_mouseInputEnabled = true;
	_soundOn = true;
	_menuDialog = nullptr;
	_overlayObject = nullptr;
	_idleTimer = nullptr;
	_timerVoronEnd = nullptr;
	_timerStumpLoose = nullptr;
	_timerVoronFall = nullptr;
	_timerBasketEnd = nullptr;
	_timerRaven3x1050 = nullptr;
	_timerMushroomBeat = nullptr;
	_timerCarefull = nullptr;
	_timerStick = nullptr;
	_timerBearDefault = nullptr;
	_timerBearRelie = nullptr;
	_timerBearRelie2 = nullptr;
	_timerStump72 = nullptr;
	_timerStump24 = nullptr;
	_timerWolfBeat = nullptr;
	_lastDirectionKey = 0;
	_logicFrames = 0;
	_selfTestLoops = 0;
	_moveTestLoops = 0;
	_moveTestStatics = 0;

	g_runtime = this;
}

Runtime::~Runtime() {
	if (g_runtime == this)
		g_runtime = nullptr;

	delete _menuDialog;
	delete _overlayObject;
	delete _randomBag7;

	for (uint i = 0; i < _timers.size(); i++)
		delete _timers[i];
}

void Runtime::addTimer(TimedCommand *timer) {
	_timers.push_back(timer);
}

// the TimedCommand of game_start: the message, the count of the key, the way it runs
TimedCommand *Runtime::newTimer(int parentId, int kind, int z, int count, int key, int oneShot, bool armed) {
	TimedCommand *timer = new TimedCommand(makeMessage(parentId, kind, 0, 0, z), count, key, oneShot, 0);

	if (armed)
		timer->setf3c(-1);

	addTimer(timer);

	return timer;
}

static NGI::Scene *findProjectScene(NGIEngine *vm, int sceneId) {
	SceneTag *tag = nullptr;

	if (vm->_gameLoader->getSceneTagBySceneId(sceneId, &tag) < 0)
		return nullptr;

	return tag->_scene;
}

// game_start (42D600): the project is loaded by the caller, the forest is the first scene
bool Runtime::gameStart() {
	NGI::Scene *forest = _vm->_currentScene;

	if (!forest)
		return false;

	// project_load (4017C0): the cottage is made current first, then the forest
	NGI::Scene *cottage = findProjectScene(_vm, 288);

	if (cottage)
		makeSceneCurrent(cottage);

	forest->init();
	makeSceneCurrent(forest);

	_heroGoId = 27;
	_heroStopId = 24;
	_heroStateId = 31;

	MessageQueue *start = sceneQueue(forest, 23);

	_startQueue = start ? copyQueue(start, 0) : nullptr;
	_hero = sceneAniObject(forest, 2);

	_timerVoronEnd = newTimer(115, 1008, 0, 3, 1050, 0, true);
	_timerStumpLoose = newTimer(54, 1052, 0, 3, 1034, 0, true);
	_timerVoronFall = newTimer(115, 1052, 0, 4, 1051, 1, true);
	newTimer(0, kMsgTestDist, 0, 1, kMsgLoop, 0, true);
	_timerBasketEnd = newTimer(188, 1008, 0, 7, 1061, 0, true);
	newTimer(188, 2102, 0, 3, 1061, 0, true);
	newTimer(188, 2101, 0, 4, 1062, 0, true);
	_timerRaven3x1050 = newTimer(0, 0, 0, 3, 1050, 0, true);
	_timerMushroomBeat = newTimer(246, 1009, 0, 12, kMsgLoop, 0, false);
	_timerCarefull = newTimer(0, 1013, 0, 24, kMsgLoop, 1, true);
	_timerStick = newTimer(0, 1014, 0, 24, kMsgLoop, 1, false);
	_timerBearDefault = newTimer(163, 1017, 0, 54, kMsgLoop, 0, true);
	_timerBearRelie = newTimer(163, 2110, 0, 4, 0, 0, true);
	_timerBearRelie2 = newTimer(163, 2111, 0, 48, kMsgLoop, 0, false);
	_timerStump72 = newTimer(54, 1017, 1, 72, kMsgLoop, 0, false);
	_timerStump24 = newTimer(54, 1017, 0, 24, kMsgLoop, 0, false);
	_timerWolfBeat = newTimer(255, 1009, 0, 48, kMsgLoop, 0, false);

	static const int kFollowIds[] = { 163, 54, 188 };

	for (uint i = 0; i < ARRAYSIZE(kFollowIds); i++) {
		AniObject *ani = sceneAniObject(forest, kFollowIds[i]);

		if (ani)
			_followList.push_back(ani);
	}

	if (_startQueue)
		copyQueue(_startQueue, 0)->next();

	if (_hero) {
		Movement *mov = _hero->getMovement(313);

		if (mov)
			mov->_link = 0;

		mov = _hero->getMovement(314);

		if (mov)
			mov->_link = 0;
	}

	NGI::Scene *drop = findProjectScene(_vm, 232);
	AniObject *ani = drop ? sceneAniObject(drop, 422) : nullptr;

	if (ani)
		ani->_initialCounter = 12;

	NGI::Scene *scene1 = findProjectScene(_vm, kForestScene);

	if (scene1) {
		ani = sceneAniObject(scene1, 115);

		if (ani) {
			ani->_shadowsOn = 387;

			Movement *mov = ani->getMovement(62);

			if (mov)
				mov->_link = 0;
		}

		static const struct {
			int id;
			int shadow;
		} kShadows[] = { { 188, 387 }, { 611, 0 }, { 163, 0 }, { 426, 0 }, { 216, 0 }, { 228, 0 } };

		for (uint i = 0; i < ARRAYSIZE(kShadows); i++) {
			ani = sceneAniObject(scene1, kShadows[i].id);

			if (ani)
				ani->_shadowsOn = kShadows[i].shadow;
		}

		if (scene1->_soundList) {
			static const struct {
				int sound;
				int object;
			} kSounds[] = { { 737, 163 }, { 740, 163 }, { 631, 216 }, { 873, 216 }, { 810, 649 } };

			for (uint i = 0; i < ARRAYSIZE(kSounds); i++) {
				Sound *sound = scene1->_soundList->getSound(kSounds[i].sound);

				if (sound)
					sound->_objectId = kSounds[i].object;
			}
		}
	}

	_randomBag7 = new RandomBag(7);

	return true;
}

// app_initWindow (42F670), the end: the idle timer, then the first message of the game
void Runtime::start() {
	_lastDirectionKey = _vm->_system->getMillis();

	_idleTimer = new TimedCommand(makeMessage(0, kMsgIdle), 340, kMsgLoop, 0, 0);
	_idleTimer->setf3c(-1);
	addTimer(_idleTimer);

	dispatch(makeMessage(0, kMsgGameStart), true);
}

AniObject *Runtime::findAniObject(int id) const {
	for (uint i = 0; i < _allAnis.size(); i++) {
		if (_allAnis[i]->_id == id)
			return _allAnis[i];
	}

	return nullptr;
}

// Scene_makeCurrent (40F590): the animations of the scene are found by id from now on
void Runtime::makeSceneCurrent(NGI::Scene *scene) {
	bool known = false;

	for (uint i = 0; i < _knownScenes.size(); i++)
		known = known || _knownScenes[i] == scene;

	if (!known)
		_knownScenes.push_back(scene);

	_vm->_currentScene = scene;
	_vm->_currArchive = scene->_libHandle.get();	// g_sceneLib

	for (uint i = 0; i < scene->_aniObjects.size(); i++) {
		AniObject *ani = scene->_aniObjects[i];
		bool listed = false;

		for (uint j = 0; j < _allAnis.size(); j++)
			listed = listed || _allAnis[j] == ani;

		if (!listed)
			_allAnis.push_back(ani);
	}
}

// Scene_clearAniMovements (40F560)
void Runtime::clearAniMovements(NGI::Scene *scene) {
	for (uint i = 0; i < scene->_aniObjects.size(); i++)
		scene->_aniObjects[i]->setCurMovement(nullptr);
}

// Scene_updateAniObjects (40F340): the objects of the drawn list, each once
void Runtime::updateAniObjects(NGI::Scene *scene) {
	const Common::Array<AniObject *> drawn = scene->_renderableAnis;

	for (uint i = 0; i < drawn.size(); i++)
		aniUpdate(drawn[i]);
}

// ---- the sound of the scene ----

Runtime::SoundState &Runtime::soundState(const Sound *sound) {
	return _soundStates[sound];
}

// SoundEntry_prepare (401120): the wave is made ready, a fresh buffer plays at full volume
void Runtime::prepareSound(Sound *sound) {
	SoundState &state = soundState(sound);

	state.prepared = true;
	state.volume = 0;
	state.pan = 0;
}

// the volume and the pan of DirectSound (hundredths of a decibel) on the mixer
void Runtime::setSoundVolume(Sound *sound, int volume, int pan) {
	SoundState &state = soundState(sound);

	state.volume = volume;
	state.pan = pan;

	if (!sound->isPlaying())
		return;

	const double gain = pow(10.0, volume / 2000.0);
	const double side = pow(10.0, -ABS(pan) / 2000.0);
	const int balance = static_cast<int>(127.0 * (1.0 - side) + 0.5);

	_vm->_mixer->setChannelVolume(*sound->getHandle(), CLIP(static_cast<int>(255.0 * gain + 0.5), 0, 255));
	_vm->_mixer->setChannelBalance(*sound->getHandle(), pan < 0 ? -balance : balance);
}

// SoundList_releaseAll (401500)
void Runtime::releaseSounds(NGI::Scene *scene) {
	if (!scene->_soundList)
		return;

	for (int i = 0; i < scene->_soundList->getCount(); i++) {
		Sound &sound = scene->_soundList->getSoundByIndex(i);

		sound.stop();
		_soundStates.erase(&sound);
	}
}

// SoundList_releaseIdle (401540)
void Runtime::releaseIdleSounds(NGI::Scene *scene) {
	if (!scene->_soundList)
		return;

	for (int i = 0; i < scene->_soundList->getCount(); i++) {
		Sound &sound = scene->_soundList->getSoundByIndex(i);

		if (!sound.isPlaying())
			_soundStates.erase(&sound);
	}
}

// SoundList_findById (4015B0)
Sound *Runtime::findSound(NGI::Scene *scene, int kind) {
	if (!scene->_soundList)
		return nullptr;

	for (int i = 0; i < scene->_soundList->getCount(); i++) {
		Sound &sound = scene->_soundList->getSoundByIndex(i);

		if (sound.getId() == kind)
			return &sound;
	}

	return nullptr;
}

// SoundEntry_updatePan (401E70): 640 pixels outside of the view the sound is silent
void Runtime::updateSoundPan(Sound *sound) {
	if (!sound->_objectId || !soundState(sound).prepared)
		return;

	AniObject *ani = sceneAniObject(_vm->_currentScene, sound->_objectId);

	if (!ani)
		return;

	const int x = ani->pivotX();
	const Common::Rect &view = _vm->_sceneRect;

	if (x < view.left) {
		if (view.left - x > 640) {
			setSoundVolume(sound, -1000, 0);
			return;
		}

		const int level = -1000 * (view.left - x) / 640;

		setSoundVolume(sound, level, level);
	} else if (x <= view.right) {
		setSoundVolume(sound, 0, 0);
	} else {
		const int distance = x - view.right;

		if (distance > 640) {
			setSoundVolume(sound, -1000, 0);
			return;
		}

		setSoundVolume(sound, -1000 * distance / 640, 1000 * distance / 640);
	}
}

// msg_tickTimersAndSounds (401FC0)
bool Runtime::tickTimersAndSounds(Message *msg) {
	bool reacted = false;

	debugC(4, kDebugEvents, "message %d parent %d z %d x %d y %d", msg->_cmd, msg->_parentId, msg->_z, msg->_x, msg->_y);
	_messagesSeen[msg->_cmd]++;

	for (uint i = 0; i < _timers.size(); i++) {
		if (_timers[i]->_key == msg->_cmd) {
			reacted = true;
			_timers[i]->fire();
		}
	}

	if (!_soundOn)
		return reacted;

	NGI::Scene *scene = _vm->_currentScene;

	if (!scene || !scene->_soundList)
		return reacted;

	const int count = scene->_soundList->getCount();

	if (msg->_cmd == kMsgTestDist) {
		for (int i = 0; i < count; i++)
			updateSoundPan(&scene->_soundList->getSoundByIndex(i));
	}

	for (int i = 0; i < count; i++) {
		Sound *sound = &scene->_soundList->getSoundByIndex(i);

		if (sound->getId() != msg->_cmd)
			continue;

		if (!soundState(sound).prepared) {
			prepareSound(sound);
			updateSoundPan(sound);
		}

		// a buffer that plays goes on, one that is too far away does not start
		if (soundState(sound).volume > -1000 && !sound->isPlaying()) {
			sound->play(0);
			setSoundVolume(sound, soundState(sound).volume, soundState(sound).pan);
		}

		reacted = true;
	}

	return reacted;
}

// ---- the frame ----

// App_OnIdle (4307F0): a frame is due after more than 1/24 s (forest) or 2/24 s, in whole ms
bool Runtime::frameDue(uint32 elapsedMs) const {
	if (!_appActive || _modalRunning || !_vm->_currentScene)
		return false;

	const double period = 1000.0 / 24 * (_vm->_currentScene->_sceneId == kForestScene ? 1 : 2);

	return elapsedMs > period;
}

// the ms of a frame, rounded up: 24 frames a second in the forest, 12 elsewhere
uint32 Runtime::frameMs() const {
	return _vm->_currentScene && _vm->_currentScene->_sceneId == kForestScene ? 42 : 84;
}

MenuDialog *Runtime::createMenuDialog() {
	warning("STUB/untested: Runtime::createMenuDialog: the menu panel is not ported");

	return nullptr;
}

// the keys Esc and F12 (app_windowProc 42EB60)
void Runtime::toggleMenu() {
	if (_menuDialog) {
		delete _menuDialog;
		_menuDialog = nullptr;
	} else {
		_menuDialog = createMenuDialog();
	}
}

// app_updateFrame (42E920)
void Runtime::updateFrame() {
	_frameCounter++;

	_vm->_currentScene->draw();

	if (_overlayObject)
		_overlayObject->render();

	if (_menuDialog)
		_menuDialog->draw();

	_vm->presentRect(0, 0, kScreenWidth, kScreenHeight);

	if ((_frameCounter % 2) && _vm->_currentScene->_sceneId == kForestScene)
		return;

	if (_menuDialog)
		return;

	_idleTimer->fire();
	updateAniObjects(_vm->_currentScene);

	if (_hero && (_hero->_flags & 1))
		_idleTimer->rearm();

	dispatch(makeMessage(0, kMsgLoop), true);

	_logicFrames++;

	if (_selfTestLoops && _logicFrames >= _selfTestLoops)
		reportSelfTest();

	if (_moveTestLoops && _logicFrames >= _moveTestLoops)
		reportMoveTest();
}

void Runtime::setMoveTest(int loops) {
	_moveTestLoops = loops;
	startMoveTest();
}

// the hero walks one movement, then the way to the statics after the next
void Runtime::startMoveTest() {
	if (!_hero || !_hero->currStatics()) {
		warning("Runtime::startMoveTest: no hero");
		_moveTestLoops = 0;
		return;
	}

	Statics *home = _hero->currStatics();
	Movement *first = nullptr;
	Movement *second = nullptr;

	for (uint i = 0; i < _hero->_movements.size() && !second; i++) {
		Movement *mov = _hero->_movements[i];

		if (!mov->_link || !mov->_prevStatic || !mov->_nextStatic)
			continue;

		if (!first && mov->_prevStatic == home && mov->_nextStatic != home) {
			first = mov;
			continue;
		}

		if (first && mov->_prevStatic == first->_nextStatic && mov->_nextStatic != home && mov->_nextStatic != first->_nextStatic)
			second = mov;
	}

	if (!first || !second) {
		warning("Runtime::startMoveTest: no movements from the statics %d", home->_id);
		_moveTestLoops = 0;
		return;
	}

	_moveTestStatics = second->_nextStatic->_id;
	_moveTestStart = Common::Point(_hero->pivotX(), _hero->pivotY());

	debug("MOVETEST hero %d at (%d, %d) statics %d: movement %d (%d to %d), then movement %d to the statics %d", _hero->_id, _moveTestStart.x, _moveTestStart.y, home->_id, first->_id, first->_prevStatic->_id, first->_nextStatic->_id, second->_id, _moveTestStatics);

	MessageQueue *queue = aniMoveToStatic(_hero, _moveTestStatics);

	debug("MOVETEST the way has %d commands, the hero %s", queue ? queue->getCount() : -1, _hero->_flags & 1 ? "moves" : "stands");
}

void Runtime::reportMoveTest() {
	const int started = _messagesSeen.getValOrDefault(1011, 0);
	const int stopped = _messagesSeen.getValOrDefault(1012, 0);
	const int statics = _hero->currStatics() ? _hero->currStatics()->_id : -1;
	const bool ok = statics == _moveTestStatics && !(_hero->_flags & 1) && started == stopped && started >= 2;

	debug("MOVETEST started %d stopped %d, statics %d (wanted %d), now at (%d, %d) from (%d, %d)", started, stopped, statics, _moveTestStatics, _hero->pivotX(), _hero->pivotY(), _moveTestStart.x, _moveTestStart.y);
	// the picture of the hero covers itself, and a cell of its grid
	int16 cell = 0;
	const bool overlap = aniPixelOverlap(_hero, _hero);
	const bool grid = aniPixelOverlapGrid(_hero, _hero, &cell);

	debug("MOVETEST pixel overlap with itself %d, grid %d (cell %d)", overlap, grid, cell);
	debug("MOVETEST %s after %d loops", ok && overlap ? "PASS" : "FAIL", _logicFrames);
	_moveTestLoops = 0;
	_vm->quitGame();
}

void Runtime::setSelfTest(int loops) {
	_selfTestLoops = loops;
}

// the messages that the timers of game_start that run from the start send in the loops
void Runtime::reportSelfTest() {
	const int loops = _logicFrames;
	const struct {
		int message;
		int expected;
		const char *name;
	} checks[] = {
		{ kMsgTestDist, loops, "TEST_DIST, every loop" },
		{ 1013, loops >= 24 ? 1 : 0, "carefull, once at 24" },
		{ 1017, loops / 54, "bear default, every 54" },
		{ kMsgIdle, loops / 170, "idle, 340 ticks, two for a loop" }
	};
	bool ok = true;

	for (uint i = 0; i < ARRAYSIZE(checks); i++) {
		const int fired = _timerFired.getValOrDefault(checks[i].message, 0);
		const bool match = fired == checks[i].expected;

		ok = ok && match;
		debug("TIMERTEST %s: message %d fired %d expected %d %s", checks[i].name, checks[i].message, fired, checks[i].expected, match ? "ok" : "FAIL");
	}

	debug("TIMERTEST %s after %d loops", ok ? "PASS" : "FAIL", loops);
	_selfTestLoops = 0;
	_vm->quitGame();
}

// app_windowProc (42EB60)
void Runtime::handleEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_FOCUS_GAINED:
		_appActive = 1;
		break;

	case Common::EVENT_FOCUS_LOST:
		_appActive = 0;
		break;

	case Common::EVENT_KEYDOWN:
		_idleTimer->rearm();

		switch (event.kbd.keycode) {
		case Common::KEYCODE_RETURN:
		case Common::KEYCODE_KP_ENTER:
			dispatch(makeMessage(2, kMsgHit), true);
			break;

		case Common::KEYCODE_ESCAPE:
		case Common::KEYCODE_F12:
			toggleMenu();
			break;

		case Common::KEYCODE_LEFT:
		case Common::KEYCODE_RIGHT: {
			const uint32 now = _vm->_system->getMillis();

			if (now <= _lastDirectionKey + 500)
				break;

			_lastDirectionKey = now;
			dispatch(makeMessage(2, event.kbd.keycode == Common::KEYCODE_LEFT ? kMsgKeyLeft : kMsgKeyRight), true);
			break;
		}

		case Common::KEYCODE_DOWN:
			if (_chapter != kChapterBasket)
				dispatch(makeMessage(2, kMsgChangeState), true);
			break;

		case Common::KEYCODE_q:
			if (_menuDialog) {
				_vm->quitGame();
				_appActive = false;
			}
			break;

		default:
			break;
		}
		break;

	case Common::EVENT_KEYUP:
		if (event.kbd.keycode == Common::KEYCODE_LEFT)
			dispatch(makeMessage(2, kMsgKeyLeftUp), true);
		else if (event.kbd.keycode == Common::KEYCODE_RIGHT)
			dispatch(makeMessage(2, kMsgKeyRightUp), true);
		break;

	case Common::EVENT_MOUSEMOVE:
		if (_mouseInputEnabled)
			dispatch(makeMessage(0, kMsgMouseMove, event.mouse.x, event.mouse.y), true);
		break;

	case Common::EVENT_LBUTTONDOWN:
		_idleTimer->rearm();
		dispatch(makeMessage(0, kMsgMouseDown, event.mouse.x, event.mouse.y), true);
		break;

	case Common::EVENT_LBUTTONUP:
		dispatch(makeMessage(0, kMsgMouseUp, event.mouse.x, event.mouse.y), true);
		break;

	case Common::EVENT_RBUTTONDOWN:
		_idleTimer->rearm();

		if (_chapter != kChapterBasket)
			dispatch(makeMessage(2, kMsgChangeState), true);
		break;

	default:
		break;
	}
}

} // End of namespace Mdream

} // End of namespace NGI
