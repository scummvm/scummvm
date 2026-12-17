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
#include "common/tokenizer.h"
#include "graphics/wincursor.h"

#include "ngi/ngi.h"
#include "ngi/sound.h"

#include "ngi/adv/mdream/album.h"
#include "ngi/adv/mdream/dispatch_if.h"
#include "ngi/adv/mdream/env.h"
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
RandomBag::RandomBag(int size) : _used(size, 0), _kept(size, 0), _remaining(size) {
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

		for (int i = 0; i < size; i++) {
			_used[i] = _kept[i];

			if (_used[i])
				_remaining--;
		}
	}

	return draw;
}

Runtime::Runtime(NGIEngine *vm) : _vm(vm), _dispatcher(nullptr) {
	_startQueue = nullptr;
	_frameCounter = 0;
	_modalRunning = false;
	_mouseInputEnabled = true;
	_soundOn = true;
	_timerVoronEnd = nullptr;
	_timerStumpLoose = nullptr;
	_lastDirectionKey = 0;
	_logicFrames = 0;
	_selfTestLoops = 0;
	_moveTestLoops = 0;
	_moveTestStatics = 0;
	_dispatcher._appActive = 1;
	_introOn = true;
	_throttleOn = true;
	_showFps = false;
	// App_InitInstance (4301F1): both lines start at the nominal volume
	_cdVolume = 0x5FFF;
	_cdVolumeNominal = 0x5FFF;
	_auxVolume = 0x5FFF;
	_auxVolumeNominal = 0x5FFF;
	_cdQueued = false;
	_cdFadeFlag = true;
	// 1999 starts with dword_4697B8 set: the first notification already leaves the first track
	_cdAlternate = czechRules();
	_cdWasPlaying = false;
	_cdCurrentTrack = -1;
	_cdLastTrack = -1;
	_cdFadeStepSize = 0;
	_cdPollCounter = 0;
	// dword_468D34 (468D34) is not loaded from the exe: full volume
	_sfxVolume = 0;

	for (int i = 0; i < kCursorCount; i++)
		_cursors[i] = nullptr;
	_cueCurrent = 0;
	_movieFrame = 0;
	_escAt = 0;
	_startStage = 0;
	_startSolved = -1;
	_idleModelCounter = 0;
	_idleModelFired = 0;
	_pumpCount = 0;
	_gameBlockSet = false;
	memset(_gameBlock, 0, sizeof(_gameBlock));

	g_runtime = this;

	_env = new RuntimeEnv(this);
	_dispatcher.setEnv(_env);
	_vm->_globalPalette = &_gamePalette;
}

void Runtime::closeDialogs() {
	delete _dispatcher._menuDialog;
	_dispatcher._menuDialog = nullptr;
	delete _dispatcher._overlayObject;
	_dispatcher._overlayObject = nullptr;
}

Runtime::~Runtime() {
	cdStop();
	closeDialogs();

	if (g_runtime == this)
		g_runtime = nullptr;

	delete _dispatcher._randomBag7;

	for (uint i = 0; i < _timers.size(); i++)
		delete _timers[i];

	for (int i = 0; i < kCursorCount; i++)
		delete _cursors[i];

	_dispatcher.setEnv(nullptr);
	delete _env;
}

void Runtime::addTimer(TimedCommand *timer) {
	_timers.push_back(timer);
}

// the TimedCommand of game_start: the message, the count of the key, the way it runs
TimedCommand *Runtime::newTimer(int parentId, int kind, int z, int count, int key, int oneShot, bool armed) {
	TimedCommand *timer = new TimedCommand(newMessage(parentId, kind, 0, 0, z), count, key, oneShot, 0);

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
	resetScene(forest);

	_dispatcher._heroGoId = 27;
	_dispatcher._heroStopId = 24;
	_dispatcher._heroStateId = 31;

	MessageQueue *start = sceneQueue(forest, 23);

	_startQueue = start ? copyQueue(start, 0) : nullptr;
	_dispatcher._hero = sceneAniObject(forest, 2);

	_timerVoronEnd = newTimer(115, 1008, 0, 3, 1050, 0, true);
	_dispatcher.timers().voronEnd = _timerVoronEnd;
	_timerStumpLoose = newTimer(54, 1052, 0, 3, 1034, 0, true);
	_dispatcher.timers().voronFall = newTimer(115, 1052, 0, 4, 1051, 1, true);

	if (czechRules())
		_dispatcher.timers().msg3333 = newTimer(115, 3333, 0, 2, 1051, 0, false);

	newTimer(0, kMsgTestDist, 0, 1, kMsgLoop, 0, true);
	_dispatcher.timers().basketEnd = newTimer(188, 1008, 0, 7, 1061, 0, true);
	newTimer(188, 2102, 0, 3, 1061, 0, true);
	newTimer(188, 2101, 0, 4, 1062, 0, true);
	_dispatcher.timers().raven3x1050 = newTimer(0, 0, 0, 3, 1050, 0, true);
	_dispatcher.timers().mushroomBeat = newTimer(246, 1009, 0, 12, kMsgLoop, 0, false);
	_dispatcher.timers().carefull = newTimer(0, 1013, 0, 24, kMsgLoop, 1, true);
	_dispatcher.timers().stick = newTimer(0, 1014, 0, 24, kMsgLoop, 1, false);
	_dispatcher.timers().bearDefault = newTimer(163, 1017, 0, 54, kMsgLoop, 0, true);
	_dispatcher.timers().bearRelie = newTimer(163, 2110, 0, 4, 0, 0, true);
	_dispatcher.timers().bearRelie2 = newTimer(163, 2111, 0, 48, kMsgLoop, 0, false);
	_dispatcher.timers().stump72 = newTimer(54, 1017, 1, 72, kMsgLoop, 0, false);
	_dispatcher.timers().stump24 = newTimer(54, 1017, 0, 24, kMsgLoop, 0, false);
	_dispatcher.timers().wolfBeat = newTimer(255, 1009, 0, 48, kMsgLoop, 0, false);

	if (czechRules())
		_dispatcher.timers().msg3555 = newTimer(0, 3555, 0, 12, kMsgLoop, 1, false);

	static const int kFollowIds[] = { 163, 54, 188 };

	for (uint i = 0; i < ARRAYSIZE(kFollowIds); i++) {
		AniObject *ani = sceneAniObject(forest, kFollowIds[i]);

		if (ani)
			_dispatcher._followList.push_back(ani);
	}

	if (_startQueue)
		copyQueue(_startQueue, 0)->next();

	if (_dispatcher._hero) {
		Movement *mov = _dispatcher._hero->getMovement(313);

		if (mov)
			mov->_link = 0;

		mov = _dispatcher._hero->getMovement(314);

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

			// the build of 1999 also cuts the links of three more movements of the hero of the cottage
			static const int kUnlinked[] = { 62, 150, 119, 120 };

			for (uint i = 0; i < (czechRules() ? ARRAYSIZE(kUnlinked) : 1); i++) {
				Movement *mov = ani->getMovement(kUnlinked[i]);

				if (mov)
					mov->_link = 0;
			}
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

	_dispatcher._randomBag7 = new RandomBag(7);

	return true;
}

// app_initWindow (42F670, 43A790), the end, App_InitInstance (4302F0): idle timer, intro, music
void Runtime::start() {
	_lastDirectionKey = _vm->_system->getMillis();

	loadCursors();

	_dispatcher.timers().idle = new TimedCommand(newMessage(0, kMsgIdle), 340, kMsgLoop, 0, 0);
	_dispatcher.timers().idle->setf3c(-1);
	addTimer(_dispatcher.timers().idle);

	int intro = 0;

	if (_introOn) {
		showCursor(false);
		intro = moviePlayIntro();
	}

	// the build of 1999 fades the picture in when a key ended the intro
	sceneSetPalette(_vm->_currentScene, czechRules() ? intro : 0);

	if (czechRules()) {
		_cdCommand = "play cddream from 16 to 17";
		_cdCurrentTrack = 16;
	} else {
		_cdCommand = "play cddream from 16 to 17 notify";
	}

	if (!_introOn || intro == 17) {
		cdSend(_cdCommand);
		_cdFadeFlag = false;
	} else if (intro == 1) {
		cdStop();
	}

	setCursorKind(kCursorPointer);
	showCursor(true);

	dispatch(newMessage(0, kMsgGameStart), true);

	if (_startStage)
		restoreStage(_startStage);

	if (_startSolved >= 0)
		_dispatcher._albumSolvedCount = _startSolved;

	if (!_moviePlayer.empty()) {
		if (_moviePlayer == "intro")
			moviePlayIntro();
		else if (_moviePlayer == "finale")
			moviePlayFinale();
		else if (_moviePlayer == "loss")
			moviePlayLoss();
		else if (_moviePlayer == "bear")
			moviePlayBearCatch();
		else
			warning("Runtime::start: no movie player %s", _moviePlayer.c_str());

		_vm->quitGame();
	}
}

// App_InitInstance (4302F0): the switches of the command line, separated by blanks; a word without
// a dash names the project, which the engine takes from its detection
void Runtime::parseSwitches(const Common::String &line) {
	Common::StringTokenizer tokens(line, " ");

	while (!tokens.empty()) {
		const Common::String token = tokens.nextToken();

		if (token.size() < 2 || token[0] != '-') {
			debug(1, "Runtime::parseSwitches: the project %s is chosen by the detection", token.c_str());
			continue;
		}

		switch (tolower(token[1])) {
		case 's':
			_soundOn = false;
			break;

		case 'i':
			_introOn = false;
			break;

		case 't':
			_throttleOn = false;
			break;

		case 'f':
			_showFps = true;
			break;

		case 'l':
		case 'm':
		case 'x':
		case 'd':
		case 'b':
			// the packed mode, the MMX code, the direct draw modes: there is only one way to draw here
			debug(1, "Runtime::parseSwitches: the switch %s does not change anything", token.c_str());
			break;

		default:
			warning("Runtime::parseSwitches: the switch %s is not known", token.c_str());
			break;
		}
	}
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

// Project_findScene (4104E0)
NGI::Scene *Runtime::findScene(int sceneId) const {
	return findProjectScene(_vm, sceneId);
}

// Scene_reset (40F480)
void Runtime::resetScene(NGI::Scene *scene) {
	static_cast<Scene *>(scene)->reset();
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
	// SoundEntry_ensureBuffer (439500): the new buffer gets the volume of the slider in 1999
	state.volume = czechRules() ? _sfxVolume : 0;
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

	if (czechRules()) {
		updateSoundPanSlider(sound, x);
		return;
	}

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

// SoundEntry_updatePan (437E60): the slider of the menu is the volume, kSfxRange is silent
void Runtime::updateSoundPanSlider(Sound *sound, int x) {
	const Common::Rect &view = _vm->_sceneRect;
	const int sfx = _sfxVolume;

	if (x >= view.left && x <= view.right) {
		setSoundVolume(sound, sfx, 0);
		return;
	}

	const int distance = x < view.left ? view.left - x : x - view.right;

	if (distance > 640) {
		setSoundVolume(sound, kSfxRange, 0);
		return;
	}

	int volume = kSfxRange + (640 - distance) * (sfx - kSfxRange) / 640;
	const int pan = kSfxRange * distance / 640;

	if (x < view.left) {
		if (volume > sfx)
			volume = sfx;

		setSoundVolume(sound, volume, pan);
	} else {
		setSoundVolume(sound, volume, -pan);
	}
}

// sub_439A10: the sounds of the scene get their volume again (the slider moved)
void Runtime::refreshSounds() {
	NGI::Scene *scene = _vm->_currentScene;

	if (!scene || !scene->_soundList)
		return;

	for (int i = 0; i < scene->_soundList->getCount(); i++)
		updateSoundPan(&scene->_soundList->getSoundByIndex(i));
}

// msg_tickTimersAndSounds (401FC0, 437F90)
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
		if (soundState(sound).volume > (czechRules() ? kSfxRange : -1000) && !sound->isPlaying()) {
			sound->play(0);
			setSoundVolume(sound, soundState(sound).volume, soundState(sound).pan);
		}

		reacted = true;
	}

	return reacted;
}

// ---- the frame ----

// App_OnIdle (4307F0, 43B510): a frame is due after more than 1/24 s (forest) or 2/24 s;
// the build of 1999 waits 1/25 s while the scene scrolls and 1/13 s otherwise
bool Runtime::frameDue(uint32 elapsedMs) const {
	if (!_dispatcher._appActive || _modalRunning || !_vm->_currentScene)
		return false;

	if (!_throttleOn)
		return true;

	if (czechRules()) {
		if (elapsedMs >= 1000.0 * 0.07692307692307693)
			return true;

		return static_cast<int>(_vm->_currentScene->_x) != 0 && elapsedMs >= 1000.0 * 0.04;
	}

	const double period = 1000.0 / 24 * (_vm->_currentScene->_sceneId == kForestScene ? 1 : 2);

	return elapsedMs > period;
}

// the ms of a frame, rounded up: 24 a second in the forest, 12 elsewhere (1999: 25 or 13)
uint32 Runtime::frameMs() const {
	if (czechRules())
		return _vm->_currentScene && static_cast<int>(_vm->_currentScene->_x) != 0 ? 40 : 77;

	return _vm->_currentScene && _vm->_currentScene->_sceneId == kForestScene ? 42 : 84;
}

// the keys Esc and F12, F1 for the help picture alone in 1999 (app_windowProc 42EB60, 439DE0)
void Runtime::toggleMenu(bool helpOnly) {
	if (_dispatcher._menuDialog) {
		delete _dispatcher._menuDialog;
		_dispatcher._menuDialog = nullptr;
	} else {
		_dispatcher._menuDialog = createMenuDialog(helpOnly);
		setCursorKind(kCursorPointer);
	}
}

// app_updateFrame (42E920, 439B90): the game runs on every second frame of the forest in 1997,
// on every second frame while the scene scrolls in 1999
void Runtime::updateFrame() {
	_frameCounter++;

	_vm->_currentScene->draw();

	if (_dispatcher._overlayObject)
		_dispatcher._overlayObject->render();

	if (_dispatcher._menuDialog)
		_dispatcher._menuDialog->draw();

	_vm->presentRect(0, 0, kScreenWidth, kScreenHeight);
	albumPlanTick();
	goatPlanTick();

	const bool skip = (_frameCounter % 2) && (czechRules() ? static_cast<int>(_vm->_currentScene->_x) != 0 : _vm->_currentScene->_sceneId == kForestScene);

	if (!skip && !_dispatcher._menuDialog)
		runFrameLogic();

	if (czechRules())
		cdStatusPoll();
}

void Runtime::runFrameLogic() {
	idleModelTick(false);
	_dispatcher.timers().idle->fire();
	updateAniObjects(_vm->_currentScene);

	const bool heroBusy = _dispatcher._hero && (_dispatcher._hero->_flags & 1);

	if (heroBusy)
		_dispatcher.timers().idle->rearm();

	idleModelTick(heroBusy);
	dispatch(newMessage(0, kMsgLoop), true);

	_logicFrames++;

	if (_selfTestLoops && _logicFrames >= _selfTestLoops)
		reportSelfTest();

	if (_moveTestLoops && _logicFrames >= _moveTestLoops)
		reportMoveTest();
}

// idle timer counter from the loops: one tick before the animations (a busy hero clears it),
// the second tick comes with the loop message
void Runtime::idleModelTick(bool heroBusy) {
	if (!_selfTestLoops)
		return;

	if (heroBusy)
		_idleModelCounter = 0;

	if (++_idleModelCounter >= 340) {
		_idleModelCounter = 0;
		_idleModelFired++;
	}
}

void Runtime::setMoveTest(int loops) {
	_moveTestLoops = loops;
	startMoveTest();
}

// the movement that leaves the statics of the hero and the one that follows it to another statics
bool Runtime::findMovePair(Statics *&home, Movement *&first, Movement *&second) const {
	home = _dispatcher._hero->currStatics();
	first = nullptr;
	second = nullptr;

	for (uint i = 0; i < _dispatcher._hero->_movements.size() && !second; i++) {
		Movement *mov = _dispatcher._hero->_movements[i];

		if (!mov->_link || !mov->_prevStatic || !mov->_nextStatic)
			continue;

		if (!first && mov->_prevStatic == home && mov->_nextStatic != home) {
			first = mov;
			continue;
		}

		if (first && mov->_prevStatic == first->_nextStatic && mov->_nextStatic != home && mov->_nextStatic != first->_nextStatic)
			second = mov;
	}

	return first && second;
}

void Runtime::runChainTest() {
	Statics *home = nullptr;
	Movement *first = nullptr;
	Movement *second = nullptr;

	if (!_dispatcher._hero || !_dispatcher._hero->currStatics() || !findMovePair(home, first, second)) {
		debug("CHAINTEST FAIL: no hero or no movements");
		_vm->quitGame();
		return;
	}

	const int target = second->_nextStatic->_id;

	aniMoveToStaticChain(_dispatcher._hero, target);

	const bool chain = _dispatcher._hero->currStatics() && _dispatcher._hero->currStatics()->_id == target;

	debug("CHAINTEST the hero stands at the statics %d (wanted %d), flags %x", _dispatcher._hero->currStatics() ? _dispatcher._hero->currStatics()->_id : -1, target, _dispatcher._hero->_flags);

	// the grid of the phases of the hero: a cell that is not 0 and has a picture over it
	int gridMovement = 0;
	int gridFrame = -1;

	for (uint m = 0; m < _dispatcher._hero->_movements.size() && gridFrame < 0; m++) {
		Movement *mv = _dispatcher._hero->_movements[m];

		for (int f = 0; mv->getPhase(f) && gridFrame < 0; f++) {
			const Dims size = mv->getPhase(f)->getDimensions();

			for (int c = 0; c < size.x / g_ngi->_pictureScale && gridFrame < 0; c++) {
				for (int r = 0; r < size.y / g_ngi->_pictureScale; r++) {
					if (mv->getPhase(f)->getTexture()->getPixelAtPosEx(c, r)) {
						gridMovement = m;
						gridFrame = f;
						break;
					}
				}
			}
		}
	}

	bool grid = false;

	if (gridFrame >= 0) {
		Movement *mv = _dispatcher._hero->_movements[gridMovement];
		AniObject *basket = findAniObject(188);
		int16 cell = 0;
		int16 otherCell = 0;

		_dispatcher._hero->setCurMovement(mv);
		mv->_curFrame = gridFrame;

		const bool self = aniPixelOverlapGrid(_dispatcher._hero, _dispatcher._hero, &cell);

		debug("CHAINTEST the hero movement %d frame %d overlaps itself on the grid: %d (cell %d)", mv->_id, gridFrame, self, cell);

		// the basket far away does not touch the hero
		bool apart = false;

		if (basket && !basket->_movements.empty()) {
			basket->setCurMovement(basket->_movements[0]);
			apart = !aniPixelOverlapGrid(_dispatcher._hero, basket, &otherCell) && ABS(basket->pivotX() - _dispatcher._hero->pivotX()) > 600;
			debug("CHAINTEST the basket at (%d, %d), the hero at (%d, %d): apart %d", basket->pivotX(), basket->pivotY(), _dispatcher._hero->pivotX(), _dispatcher._hero->pivotY(), apart);
		}

		grid = self && cell && apart;
	} else {
		debug("CHAINTEST no hero phase has a grid");
	}

	// the search between two movements, as the mushman uses it (41FC27)
	AniObject *mushman = findAniObject(649);
	MessageQueue *queue = mushman ? aniGetLinkedMovements(mushman, _dispatcher._hero->pivotX() - 60, 0, 654, 654, 17036) : nullptr;

	debug("CHAINTEST the mushman statics %d at (%d, %d), %d commands", mushman && mushman->currStatics() ? mushman->currStatics()->_id : -1, mushman ? mushman->pivotX() : 0, mushman ? mushman->pivotY() : 0, queue ? queue->getCount() : -1);

	bool walked = false;

	if (queue && mushman) {
		// the walk ends at the first pair of steps that reaches the wanted x (motion_reachedX)
		MessageQueue *pair = newQueue(0);

		for (int i = 0; i < 2; i++)
			queueAddCommand(pair, -1, newCommand(mushman->_id, kCmdStartMovement, 654, 0, 0, 0, 0, 0, 0, 0));

		const int step = aniGetQueueMoveOffset(mushman, pair).x;
		const int reached = mushman->pivotX() + aniGetQueueMoveOffset(mushman, queue).x;
		const int wanted = _dispatcher._hero->pivotX() - 60;

		walked = motionReachedX(reached, 0, wanted, 0, step) && !motionReachedX(reached - step, 0, wanted, 0, step);
		debug("CHAINTEST the walk of %d commands reaches x %d, wanted %d, the step of a pair %d: %s", queue->getCount(), reached, wanted, step, walked ? "ok" : "FAIL");
		delete pair;
	}

	debug("CHAINTEST %s", chain && walked && grid ? "PASS" : "FAIL");
	_vm->quitGame();
}

// the hero walks one movement, then the way to the statics after the next
void Runtime::startMoveTest() {
	if (!_dispatcher._hero || !_dispatcher._hero->currStatics()) {
		warning("Runtime::startMoveTest: no hero");
		_moveTestLoops = 0;
		return;
	}

	Statics *home = nullptr;
	Movement *first = nullptr;
	Movement *second = nullptr;

	findMovePair(home, first, second);

	if (!first || !second) {
		warning("Runtime::startMoveTest: no movements from the statics %d", home->_id);
		_moveTestLoops = 0;
		return;
	}

	_moveTestStatics = second->_nextStatic->_id;
	_moveTestStart = Common::Point(_dispatcher._hero->pivotX(), _dispatcher._hero->pivotY());

	debug("MOVETEST hero %d at (%d, %d) statics %d: movement %d (%d to %d), then movement %d to the statics %d", _dispatcher._hero->_id, _moveTestStart.x, _moveTestStart.y, home->_id, first->_id, first->_prevStatic->_id, first->_nextStatic->_id, second->_id, _moveTestStatics);

	MessageQueue *queue = aniMoveToStatic(_dispatcher._hero, _moveTestStatics);

	debug("MOVETEST the way has %d commands, the hero %s", queue ? queue->getCount() : -1, _dispatcher._hero->_flags & 1 ? "moves" : "stands");
}

void Runtime::reportMoveTest() {
	const int started = _messagesSeen.getValOrDefault(1011, 0);
	const int stopped = _messagesSeen.getValOrDefault(1012, 0);
	const int statics = _dispatcher._hero->currStatics() ? _dispatcher._hero->currStatics()->_id : -1;
	const bool ok = statics == _moveTestStatics && !(_dispatcher._hero->_flags & 1) && started == stopped && started >= 2;

	debug("MOVETEST started %d stopped %d, statics %d (wanted %d), now at (%d, %d) from (%d, %d)", started, stopped, statics, _moveTestStatics, _dispatcher._hero->pivotX(), _dispatcher._hero->pivotY(), _moveTestStart.x, _moveTestStart.y);
	// the picture of the hero covers itself, and a cell of its grid
	int16 cell = 0;
	const bool overlap = aniPixelOverlap(_dispatcher._hero, _dispatcher._hero);
	const bool grid = aniPixelOverlapGrid(_dispatcher._hero, _dispatcher._hero, &cell);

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
		{ kMsgIdle, _idleModelFired, "idle, 340 ticks, two for a loop, a busy hero clears them" }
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

// the messages of the window wait in a list: a movie takes the keys it reads, the rest comes after
void Runtime::handleEvents() {
	Common::Event event;
	Common::EventManager *eventMan = _vm->_system->getEventManager();

	while (eventMan->pollEvent(event))
		_events.push_back(event);

	while (!_events.empty() && !_modalRunning) {
		event = _events.front();
		_events.pop_front();
		handleEvent(event);
	}

	cdPoll();
}

// app_windowProc (42EB60)
void Runtime::handleEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_FOCUS_GAINED:
		_dispatcher._appActive = 1;
		break;

	case Common::EVENT_FOCUS_LOST:
		_dispatcher._appActive = 0;
		break;

	case Common::EVENT_KEYDOWN:
		_dispatcher.timers().idle->rearm();

		switch (event.kbd.keycode) {
		case Common::KEYCODE_RETURN:
		case Common::KEYCODE_KP_ENTER:
			dispatch(newMessage(2, kMsgHit, 0, 0, czechRules() ? 1 : 0), true);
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
			dispatch(newMessage(2, event.kbd.keycode == Common::KEYCODE_LEFT ? kMsgKeyLeft : kMsgKeyRight), true);
			break;
		}

		case Common::KEYCODE_DOWN:
			if (_dispatcher._chapter != kChapterBasket)
				dispatch(newMessage(2, kMsgChangeState), true);
			break;

		case Common::KEYCODE_F1:
			if (czechRules())
				toggleMenu(true);
			break;

		case Common::KEYCODE_q:
			if (_dispatcher._menuDialog) {
				// the music of the end is queued, the fade out stops the CD (1999)
				if (czechRules()) {
					cdQueueTrack(_dispatcher.quitTrack());
					paletteFadeOut(0);
				}

				_vm->quitGame();

				if (!czechRules())
					cdStop();

				_dispatcher._appActive = 0;
			}
			break;

		default:
			break;
		}
		break;

	case Common::EVENT_KEYUP:
		if (event.kbd.keycode == Common::KEYCODE_LEFT)
			dispatch(newMessage(2, kMsgKeyLeftUp), true);
		else if (event.kbd.keycode == Common::KEYCODE_RIGHT)
			dispatch(newMessage(2, kMsgKeyRightUp), true);
		break;

	case Common::EVENT_MOUSEMOVE:
		if (_mouseInputEnabled)
			dispatch(newMessage(0, kMsgMouseMove, event.mouse.x, event.mouse.y), true);
		break;

	case Common::EVENT_LBUTTONDOWN:
		_dispatcher.timers().idle->rearm();
		dispatch(newMessage(0, kMsgMouseDown, event.mouse.x, event.mouse.y), true);
		break;

	case Common::EVENT_LBUTTONUP:
		dispatch(newMessage(0, kMsgMouseUp, event.mouse.x, event.mouse.y), true);
		break;

	case Common::EVENT_RBUTTONDOWN:
		_dispatcher.timers().idle->rearm();

		if (_dispatcher._chapter != kChapterBasket)
			dispatch(newMessage(2, kMsgChangeState), true);
		break;

	default:
		break;
	}
}

} // End of namespace Mdream

} // End of namespace NGI
