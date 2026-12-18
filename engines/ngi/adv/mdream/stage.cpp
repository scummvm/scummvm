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

#include "common/config-manager.h"

#include "ngi/ngi.h"
#include "ngi/adv/mdream/mdream.h"
#include "ngi/adv/mdream/runtime.h"

namespace NGI {

namespace Mdream {

namespace {

// the files game.yyy, game.zzz and g17o34.zz7 are keys of the configuration of the game
const char *const kKeySaved = "stage_saved";
const char *const kKeyPending = "stage_pending";
const char *const kKeyMarker = "marker_g17o34";

enum {
	kStageStart = 2,
	kStageVoron = 115,
	kStageBear = 163,
	kStageBasket = 188,
	kStageWolf = 255,
	kStagePot = 305,
	kStageGoat1 = 340,
	kStageFinished = 356
};

void removeConfigKey(const char *key) {
	if (ConfMan.hasKey(key))
		ConfMan.removeKey(key, ConfMan.getActiveDomainName());
}

// delete game.yyy, copy game.zzz to it (nothing is left without game.zzz), delete game.zzz
void commitStage() {
	removeConfigKey(kKeySaved);

	if (ConfMan.hasKey(kKeyPending))
		ConfMan.setInt(kKeySaved, ConfMan.getInt(kKeyPending));

	removeConfigKey(kKeyPending);
	ConfMan.flushToDisk();
}

// the stage word goes to game.zzz
void writePendingStage(int stage) {
	ConfMan.setInt(kKeyPending, stage);
	ConfMan.flushToDisk();
}

} // End of anonymous namespace

// game_resetState (41A620)
void Runtime::resetState(bool resetSceneToo) {
	Dispatcher &d = _dispatcher;

	if (czechRules())
		d._albumResetsPalette = 1;

	if (rules2004())
		d._bearPassAllowed = 0;

	d._mushmanLimitX = 1500;
	d._stickLatch = 1;
	d._keyReleased = 1;
	d._cameraFollowOn = 1;
	d._scrollLeftAllowed = 1;
	d._attackDone = 0;
	d._basketSwingReady = 1;
	d._mushroomUsed[0] = 0;
	d._mushroomsDropped = 0;
	d._badMushId = 0;
	d._mushroomUsed[1] = 0;
	d._mushroomUsed[2] = 0;
	d._mushroomLeftOfHero = 0;
	d._mushroomUsed[3] = 0;
	d._mushroomRightOfHero = 0;
	d._ravenGlidePending = 0;
	d._ravenDiveRandom = 0;
	d._stoneMayHitWolf = 1;
	d._bearClimbArmed = 0;
	d._bearClimbWalkStarted = 0;
	d._finishedOnce = 0;
	d._potGiven = 0;
	d._wolfHitEnabled = 1;
	d._basketEnding = 0;
	d._basketEndArmed = 0;
	d._bearApproachWatch = 0;
	d._basketApproachWatch = 0;
	d._wolfLeaveWatch = 0;
	d._wolfAttackWatch = 0;
	d._stumpScareCamera = 0;
	d._potPickWatch = 0;
	d._bearGivePotWatch = 0;
	d._cottageEnterWatch = 0;
	d._stickWalkStarted = 0;
	d._potJumpDone = 0;
	d._squirrelCallPending = 0;
	d._heroLeftOfLookZone = 0;
	d._heroRightOfLookZone = 0;
	d._goatsClickable = 0;
	d._stoneDirection = 0;
	d._bearPokes = 0;
	d._carriedMushroom = -1;
	d._mushmanAppearStarted = 0;
	d._finalRun = 0;
	d._bearWolfStarted = 0;
	d._basketStartBlocked = 0;
	d._stageWolfStarted = 0;
	d._stageBasketDone = 0;
	d._bearPassed = 0;
	d._stumpPassed = 0;
	d._bearEncounterStarted = 0;
	d._walkLeftAllowed = 1;
	d._walkRightAllowed = 1;
	d._albumSolvedMask = 0;
	d._inputEnabled = 1;
	d._stumpRound = 0;
	d._stumpCarefullEnabled = 1;
	d._bearSleepState = 181;
	d._heroStateId = 31;
	d._heroStopId = 24;
	d._heroGoId = 27;
	d._albumSolvedCount = 0;
	d._opponentObject = nullptr;
	d._stanceGoDefault = 7;
	d._stanceStopDefault = 3;
	d._stanceStateDefault = 11;
	d._chapter = 0;

	NGI::Scene *forest = findScene(1);

	_vm->_currentScene = forest;

	if (resetSceneToo) {
		AniObject *bear = sceneAniObject(forest, 163);

		resetScene(forest);

		// crash guard: the exe takes the animation without a test
		if (bear) {
			aniSetFlags10(bear, false);
			bear->_shadowsOn = 0;
		}
	}

	d._hero = sceneAniObject(forest, 2);

	d._followList.clear();

	static const int kFollowIds[] = { 163, 54, 188 };

	for (uint i = 0; i < ARRAYSIZE(kFollowIds); i++) {
		AniObject *ani = sceneAniObject(forest, kFollowIds[i]);

		if (ani)
			d._followList.push_back(ani);
	}

	d._rectListA.clear();

	if (czechRules()) {
		Timers &t = _dispatcher.timers();

		t.bearRelie->rearm();
		_timerVoronEnd->rearm();
		t.voronFall->rearm();
		t.msg3333->disarm();
		t.raven3x1050->rearm();
		t.basketEnd->rearm();
		_timerStumpLoose->rearm();
		t.stump72->disarm();
		t.stump24->disarm();
		t.carefull->rearm();
		t.bearDefault->rearm();
		t.wolfBeat->disarm();

		d._wolfBeatAllowed = 1;
		d._basketStartDone = 0;
		d._potCarrierRight = 0;
		d._wolfAttackCount = 0;
		d._wolfChasesBear = 0;
	} else {
		_dispatcher.timers().bearRelie->rearm();
		_timerVoronEnd->rearm();
		_dispatcher.timers().voronFall->rearm();
		_dispatcher.timers().raven3x1050->rearm();
		_dispatcher.timers().basketEnd->rearm();
		_timerStumpLoose->rearm();
		_dispatcher.timers().voronFall->rearm();
		_dispatcher.timers().carefull->rearm();
		_dispatcher.timers().bearDefault->rearm();
	}

	if (resetSceneToo) {
		MessageQueue *start = sceneQueue(forest, 23);

		if (start)
			copyQueue(start, 0)->next();
	}
}

// game_saveStage (41A990): a stage word goes to game.zzz, 0 makes the saved word of it
void Runtime::saveStage(int stage) {
	debugC(3, kDebugEvents, "saveStage %d (saved %d pending %d)", stage, loadStageWord(), ConfMan.hasKey(kKeyPending) ? ConfMan.getInt(kKeyPending) : -1);

	if (stage)
		writePendingStage(stage);
	else
		commitStage();
}

// the stage word that game.yyy kept
int Runtime::loadStageWord() {
	if (!ConfMan.hasKey(kKeySaved))
		return kStageStart;

	return ConfMan.getInt(kKeySaved);
}

bool Runtime::hasSavedStage() const {
	return ConfMan.hasKey(kKeySaved);
}

// the marker file of the first play (the menu starts the stage 340 when it is there, else 356)
void Runtime::createFinishedMarker() {
	ConfMan.setBool(kKeyMarker, true);
	ConfMan.flushToDisk();
}

bool Runtime::finishedMarker() const {
	return ConfMan.hasKey(kKeyMarker);
}

// game_restoreStage (409580): the music of a stage plays at once in the forest, else queued
void Runtime::stageMusic(int track, bool leaveScene) {
	if (czechRules() && !leaveScene)
		cdPlayTrack(track, true);
	else
		cdQueueTrack(track);
}

// game_restoreStage (41AA80, 409580)
bool Runtime::restoreStage(int stage) {
	Dispatcher &d = _dispatcher;

	debugC(3, kDebugEvents, "restoreStage %d in scene %d", stage, _vm->_currentScene->_sceneId);

	if ((stage == kStageGoat1 || stage == kStageFinished) && _vm->_currentScene->_sceneId != 1)
		return false;

	const bool leaveScene = _vm->_currentScene->_sceneId != 1;

	// the build of 1999 first takes the album game away, the screen fades out
	if (czechRules() && d._overlayObject) {
		paletteFadeOut(0);
		d._albumResetsPalette = 0;
		delete d._overlayObject;
		d._overlayObject = nullptr;
	}

	resetState(stage != kStageGoat1 && stage != kStageFinished);

	if (stage == kStageStart) {
		removeConfigKey(kKeyPending);
	} else if (stage == kStageFinished) {
		commitStage();
		d._finishedOnce = 1;
	} else if (stage) {
		writePendingStage(stage);
	} else {
		commitStage();
	}

	NGI::Scene *forest = _vm->_currentScene;
	// the exe tests none of them: the animations are in the forest
	AniObject *mushman = sceneAniObject(forest, 649);
	AniObject *wolf = sceneAniObject(forest, 255);
	const Common::Rect rect(2200, 350, 3100, 480);
	MessageQueue *queue = nullptr;

	switch (stage) {
	case kStageVoron:
		d._stumpPassed = 1;
		queue = sceneQueue(forest, 447);

		if (queue)
			copyQueue(queue, 0)->next();

		stageMusic(7, leaveScene);
		break;

	case kStageStart:
		stageMusic(7, leaveScene);
		break;

	case kStageBear:
		d._stumpPassed = 1;
		d._heroStateId = d._stanceStateDefault;
		d._heroStopId = d._stanceStopDefault;
		d._bearPassed = 1;
		d._basketApproachWatch = 1;
		d._heroGoId = d._stanceGoDefault;
		d._rectListA.push_back(rect);
		queue = sceneQueue(forest, 448);

		if (queue)
			copyQueue(queue, 0)->next();

		stageMusic(15, leaveScene);
		break;

	case kStageBasket:
		d._stumpPassed = 1;
		d._heroStateId = d._stanceStateDefault;
		d._heroStopId = d._stanceStopDefault;
		d._bearPassed = 1;
		d._stageBasketDone = 1;
		d._heroGoId = d._stanceGoDefault;
		d._rectListA.push_back(rect);

		if (mushman)
			d._followList.push_back(mushman);

		queue = sceneQueue(forest, 659);

		if (queue)
			copyQueue(queue, 0)->next();

		{
			AniObject *basket = sceneAniObject(forest, 188);

			if (basket) {
				aniStartMovement(basket, 210, 0);

				while (basket->_flags & 1)
					aniUpdate(basket);
			}
		}

		stageMusic(12, leaveScene);
		break;

	case kStageWolf:
		d._heroStateId = d._stanceStateDefault;
		d._stumpPassed = 1;
		d._bearPassed = 1;
		d._heroStopId = d._stanceStopDefault;
		d._stageBasketDone = 1;
		d._stageWolfStarted = 1;
		d._heroGoId = d._stanceGoDefault;
		d._rectListA.push_back(rect);

		if (mushman)
			d._followList.push_back(mushman);

		if (wolf)
			d._followList.push_front(wolf);

		queue = sceneQueue(forest, 449);

		if (queue)
			copyQueue(queue, 0)->next();

		{
			AniObject *basket = sceneAniObject(forest, 188);

			if (basket) {
				aniStartMovement(basket, 210, 0);

				while (basket->_flags & 1)
					aniUpdate(basket);
			}
		}

		stageMusic(12, leaveScene);
		break;

	case kStagePot:
		// the pot needs the solved games, the stage of 1997 starts with one more
		d._albumSolvedCount = czechRules() ? d.albumGamesNeeded() : 4;
		d._bearClimbArmed = 0;
		d._stumpPassed = 1;
		d._bearPassed = 1;
		d._stageBasketDone = 1;
		d._stanceStateDefault = 276;
		d._stageWolfStarted = 1;
		d._heroStateId = 276;
		d._bearApproachWatch = 1;
		d._stanceGoDefault = 272;
		d._stanceStopDefault = 272;
		d._heroGoId = 272;
		d._heroStopId = 272;

		if (mushman)
			d._followList.push_back(mushman);

		if (wolf)
			d._followList.push_front(wolf);

		queue = sceneQueue(forest, 479);

		if (queue)
			copyQueue(queue, 0)->next();

		stageMusic(11, leaveScene);
		break;

	case kStageGoat1:
	case kStageFinished: {
		d._stumpPassed = 1;
		d._bearPassed = 1;
		d._stageBasketDone = 1;
		d._hero = nullptr;
		d._stageWolfStarted = 1;

		if (mushman)
			d._followList.push_back(mushman);

		if (wolf)
			d._followList.push_front(wolf);

		MessageQueue *own = newQueue(777);
		AniObject *stump = sceneAniObject(forest, 54);

		if (stump)
			aniSetQueue(stump, nullptr);

		own->addCommandToEnd(newCommand(54, 2, 1, 0, 0, 0, 1, 0, 0, 0));
		own->addCommandToEnd(newCommand(340, 17, 1004, 0, 0, 0, 0, 0, 0, 0));
		_vm->_globalMessageQueueList->addMessageQueue(own);
		own->next();
		cdQueueTrack(14);
		break;
	}

	default:
		break;
	}

	if (leaveScene)
		sceneSetPalette(_vm->_currentScene, 1);

	return true;
}

} // End of namespace Mdream

} // End of namespace NGI
