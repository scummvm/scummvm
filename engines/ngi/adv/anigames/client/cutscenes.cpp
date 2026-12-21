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

#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/ngi32.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/anigames/client/automove.h"
#include "ngi/adv/anigames/client/cutscenes.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/panda.h"
#include "ngi/adv/anigames/client/targetframe.h"

namespace NGI {

namespace AniGames {

namespace {

namespace Ani = Barmalei::Ani;

// byte_100998CC is never written: every Escape takes the branch without it

// Russia_processMessage (1001CF40): the map of Russia and the target
class Russia : public ClientScene {
public:
	Russia(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene), _target(system->core()) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			if (frame() == _prepointFrame)
				_target.init(876, 620, 918, 653, 0xFFFFFF, 18);

			if (frame() >= _prepointFrame)
				_target.update();

			if (frame() == _exitFrame)
				setFinish(kProcessHasan);

			break;

		case kMsgSceneStart:
			_exitFrame = params()->getFrames("EXIT_TIME");
			_prepointFrame = params()->getFrames("PREPOINT_TIME");
			_system->hideCursor();
			break;

		case kMsgEscape:
			setFinish(kProcessEnd);
			break;

		case kMsgSpace:
			setFinish(kProcessHasan);
			break;

		default:
			break;
		}
	}

private:
	TargetFrame _target;
	uint _prepointFrame = 0;
	uint _exitFrame = 0;
};

// Hasan_ctor (1001CB60), Hasan_processMessage (1001CC90): the map of the Caucasus
class Hasan : public ClientScene {
public:
	Hasan(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene), _target(system->core()) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			if (_prepointFrame == frame())
				_target.init(420, 440, 460, 480, 0xFFFFFF, 18);

			if (_exitFrame == frame())
				setFinish(kProcessWinter1);

			if (frame() >= _prepointFrame)
				_target.update();

			break;

		case kMsgSceneStart:
			_exitFrame = params()->getFrames("EXIT_TIME");
			_prepointFrame = params()->getFrames("PREPOINT_TIME");
			break;

		case kMsgEscape:
			setFinish(kProcessEnd);
			break;

		case kMsgSpace:
			setFinish(kProcessWinter1);
			break;

		default:
			break;
		}
	}

private:
	TargetFrame _target;
	uint _prepointFrame = 0;
	uint _exitFrame = 0;
};

// Winter1_processMessage (1001E990): the first winter, the leopardess comes
class Winter1 : public ClientScene {
public:
	Winter1(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			if (_wait)
				_wait--;

			if (!_wait) {
				if (_phase == kWalking) {
					Ani::startAnim(_ani, 366, 0);
					_wait = movementFrames(_ani, 366);
					_phase = kTurning;
				} else if (_phase == kTurning) {
					Ani::startAnimEx(_ani, 368, 0);
					_phase = kStanding;
				}
			}

			if (frame() == params()->getFrames("EXIT_TIME"))
				setFinish(kProcessScheme1);

			break;

		case kMsgSceneStart:
			_phase = kWalking;
			_ani = _system->aniObject(363);
			Ani::setStaticsAt(_ani, -51, 516, 364, 0);
			_ani->_z = 200;
			Ani::startAnim(_ani, 364, 0);
			_wait = movementFrames(_ani, 364) - 2;
			startBackSound("In_bkg1.wav");
			break;

		case kMsgEscape:
			setFinish(kProcessEnd);
			break;

		case kMsgSpace:
			setFinish(kProcessScheme1);
			break;

		default:
			break;
		}
	}

private:
	enum Phase {
		kWalking = 181,
		kTurning = 182,
		kStanding = 183
	};

	AniObject *_ani = nullptr;
	Phase _phase = kWalking;
	int _wait = 0;
};

// Winter2_ctor (1001EBD0), Winter2_processMessage (1001EC20): the second winter
class Winter2 : public ClientScene {
public:
	Winter2(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			if (frame() == _hideFrame)
				Ani::hide(_system->aniObject(358));

			if (frame() == params()->getFrames("EXIT_TIME"))
				setFinish(kProcessEnd);

			break;

		case kMsgSceneStart: {
			AniObject *ani = _system->aniObject(358);

			Ani::setStaticsAt(ani, 24, 519, 359, 0);
			ani->_z = 200;
			Ani::startAnim(ani, 359, 0);
			_hideFrame = movementFrames(ani, 359) - 1;
			startBackSound("In_bkg1.wav");
			break;
		}

		case kMsgEscape:
		case kMsgSpace:
			setFinish(kProcessEnd);
			break;

		default:
			break;
		}
	}

private:
	uint _hideFrame = 0;
};

// Spring_processMessage (1001E060): the kittens in the spring, the shot at the end
class Spring : public ClientScene {
public:
	Spring(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene), _shot(system->server()->loadWave("In_shot.wav", false)) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			if (kind() == kProcessSpring2)
				second();

			if (kind() == kProcessSpring1)
				first();

			break;

		case kMsgSceneStart:
			start();
			break;

		case kMsgEscape:
			setFinish(kProcessEnd);
			break;

		case kMsgSpace:
			setFinish(kind() == kProcessSpring1 ? kProcessScheme2 : kProcessSummer);
			break;

		default:
			break;
		}
	}

private:
	void start() {
		startBackSound("In_bkg2.wav");

		if (kind() == kProcessSpring2) {
			AniObject *ani = _system->aniObject(345);

			Ani::setStaticsAt(ani, 442, 569, 346, 0);
			Ani::startAnimEx(ani, 346, 0);
			_shotFrame = movementFrames(ani, 346) * params()->getValue("REPEAT_NUM");
		}

		if (kind() == kProcessSpring1) {
			_step = 0;
			_ani383 = _system->aniObject(383);
			Ani::setStaticsAt(_ani383, 439, 576, 384, 0);
			_ani383->_z = 50;
			_ani387 = _system->aniObject(387);
			Ani::setStaticsAt(_ani387, 545, 484, 388, 0);
			_ani387->_z = 75;
			_ani373 = _system->aniObject(373);
			Ani::setStaticsAt(_ani373, 464, 502, 376, 0);
			_ani373->_z = 100;
			_ani380 = _system->aniObject(380);
			Ani::setStaticsAt(_ani380, 706, 609, 381, 0);
			_ani380->_z = 100;
			Ani::startAnim(_ani380, 381, 0);
		}
	}

	void second() {
		if (frame() == params()->getFrames("EXIT_TIME"))
			setFinish(kProcessSummer);

		if (static_cast<int>(frame()) == _shotFrame) {
			AniObject *ani = _system->aniObject(345);

			Ani::gotoMovementEnd(ani);
			Ani::startAnim(ani, 353, 0);

			if (_shot)
				_shot->play(false);
		}
	}

	// a loop of 128 frames
	void first() {
		if (frame() == params()->getFrames("EXIT_TIME"))
			setFinish(kProcessScheme2);

		switch (_step) {
		case 0:
			Ani::startAnim(_ani373, 377, 0);
			break;

		case 4:
			Ani::setStaticsAt(_ani387, 545, 484, 388, 0);
			Ani::startAnim(_ani387, 388, 0);
			_ani387->_z = 75;
			break;

		case 6:
			Ani::hide(_ani383);
			break;

		case 20:
			Ani::setStaticsAt(_ani383, 439, 576, 384, 0);
			Ani::startAnim(_ani383, 384, 0);
			break;

		case 34:
		case 95:
			Ani::startAnim(_ani373, 374, 0);
			break;

		case 60:
			Ani::startAnim(_ani373, 376, 0);
			break;

		case 96:
			_ani387->_z = 125;
			break;

		default:
			break;
		}

		if (++_step == 128)
			_step = 0;
	}

	Common::ScopedPtr<ISound> _shot;
	int _shotFrame = 0;
	uint _step = 0;
	AniObject *_ani383 = nullptr;
	AniObject *_ani387 = nullptr;
	AniObject *_ani373 = nullptr;
	AniObject *_ani380 = nullptr;
};

// Summer_processMessage (1001E740): the summer; the code 32 adds the panda
class Summer : public ClientScene {
public:
	Summer(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene), _panda(system) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			if (frame() == params()->getFrames("EXIT_TIME"))
				finish();

			break;

		case kMsgSceneStart: {
			AniObject *ani = _system->aniObject(340);

			Ani::setStaticsAt(ani, 125, 424, 341, 0);
			Ani::startAnimEx(ani, 341, 0);
			startBackSound("In_bkg3.wav");

			if (kind() == kProcessOutroTime) {
				const uint bye = params()->getFrames("PANDA_BYE_TIME");
				const uint start = params()->getFrames("PANDA_START_TIME");
				const uint show = params()->getFrames("PANDA_SHOW_TIME");

				_panda.create(show, start, bye);
				_system->hideCursor();
			}

			break;
		}

		case kMsgSceneStop:
			if (kind() == kProcessOutroTime)
				_panda.release();

			break;

		case kMsgEscape:
			setFinish(kProcessEnd);
			break;

		case kMsgSpace:
			finish();
			break;

		case kMsgPreLoop:
			if (kind() == kProcessOutroTime)
				_panda.update(frame());

			break;

		default:
			break;
		}
	}

private:
	void finish() {
		setFinish(kind() == kProcessSummer ? kProcessAutumn : kProcessEnd);
	}

	Panda _panda;
};

// Autumn_ctor (1001C2E0), Autumn_processMessage (1001C3E0): the hunter shoots the leopard
class Autumn : public ClientScene {
public:
	Autumn(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene), _shot(system->server()->loadWave("In_shot.wav", false)) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			loop();
			break;

		case kMsgSceneStart:
			start();
			break;

		case kMsgEscape:
			setFinish(kProcessEnd);
			break;

		case kMsgSpace:
			setFinish(kProcessScheme3);
			break;

		default:
			break;
		}
	}

private:
	void start() {
		startBackSound("In_bkg4.wav");

		_ani93 = _system->aniObject(93);
		Ani::setStaticsAt(_ani93, 419, 603, 94, 0);
		_ani93->_z = 90;
		Ani::startAnimEx(_ani93, 94, 0);

		_ani97 = _system->aniObject(97);
		Ani::setStaticsAt(_ani97, 489, 548, 204, 0);
		_ani97->_z = 110;
		Ani::startAnimEx(_ani97, 204, 0);

		_ani539 = _system->aniObject(539);
		Ani::setStaticsAt(_ani539, 646, 592, 540, 0);
		_ani539->_z = 100;
		Ani::startAnim(_ani539, 540, 0);
		_waitA = movementFrames(_ani539, 540) + 18;
		_idA = 540;

		_ani535 = _system->aniObject(535);
		Ani::setStaticsAt(_ani535, 663, 558, 536, 0);
		_ani535->_z = 150;
		Ani::startAnim(_ani535, 536, 0);
		_waitB = movementFrames(_ani535, 536) + 10;
		_idB = 536;

		_ani542 = _system->aniObject(542);
		Ani::setStaticsAt(_ani542, 345, 511, 543, 0);
		_ani542->_z = 130;
		Ani::startAnimEx(_ani542, 543, 0);
	}

	void loop() {
		if (frame() == params()->getFrames("START_FADE") && fadeScreenOut(_system, params())) {
			setFinish(kProcessScheme3);

			return;
		}

		if (params()->getFrames("KILL_TIME") > frame()) {
			if (_waitA-- == 1) {
				if (_idA == 540) {
					_idA = 545;
					_waitA = movementFrames(_ani539, 545) + 9;
				} else {
					_idA = 540;
					_waitA = movementFrames(_ani539, 540) + 18;
				}

				Ani::startAnim(_ani539, _idA, 0);
				_ani539->setPos(646, 592);
			}

			if (_waitB-- == 1) {
				_idB = _idB == 536 ? 534 : 536;
				_waitB = movementFrames(_ani535, _idB);
				Ani::startAnim(_ani535, _idB, 0);
				_ani535->setPos(663, 558);
			}
		}

		if (frame() == params()->getFrames("KILL_TIME")) {
			Ani::stopAnimPlain(_ani93);
			Ani::startAnim(_ani93, 546, 0);
			_ani93->setPos(419, 603);
			Ani::stopAnimPlain(_ani97);
			Ani::startAnim(_ani97, 548, 0);
			_ani97->setPos(489, 548);
			Ani::startAnim(_ani539, 552, 0);
			_ani539->setPos(646, 592);
			Ani::startAnim(_ani535, 550, 0);
			_ani535->setPos(663, 558);
			Ani::stopAnimPlain(_ani542);
			Ani::hide(_ani542);

			if (_shot)
				_shot->play(false);
		}

		if (frame() == params()->getFrames("EXIT_TIME"))
			setFinish(kProcessScheme3);
	}

	Common::ScopedPtr<ISound> _shot;
	AniObject *_ani93 = nullptr;
	AniObject *_ani97 = nullptr;
	AniObject *_ani539 = nullptr;
	AniObject *_ani535 = nullptr;
	AniObject *_ani542 = nullptr;
	int _waitA = 0;
	int _waitB = 0;
	uint16 _idA = 0;
	uint16 _idB = 0;
};

// WinterPan_processMessage (1001EEB0): the walk of the leopards over the snow
class WinterPanorama : public ClientScene {
public:
	WinterPanorama(GameSystem *system, uint16 dataScene) : ClientScene(system, dataScene) {}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			loop();
			break;

		case kMsgSceneStart:
			start();
			break;

		case kMsgSceneStop:
			_system->removeAni(_second);
			_system->removeAni(_third);
			break;

		case kMsgEscape:
			setFinish(kProcessEnd);
			break;

		case kMsgSpace:
			setFinish(kProcessScheme4);
			break;

		default:
			break;
		}
	}

private:
	void start() {
		_looking = false;
		_first = _system->aniObject(349);
		_second = new AniObject(_first);
		_third = new AniObject(_first);
		_system->addAni(_second);
		_system->addAni(_third);
		_first->_z = 210;
		_second->_z = 220;
		_third->_z = 200;
		Ani::setStaticsAt(_second, -170, 494, 350, 0);
		Ani::startAnimEx(_second, 350, 0);
		startBackSound("In_bkg1.wav");
	}

	void loop() {
		if (frame() == params()->getFrames("MALE_LOOK_TIME")) {
			Ani::moveToStaticOrIdle(_first, 579);
			_looking = true;
		}

		if (frame() == params()->getFrames("EXIT_TIME"))
			setFinish(kProcessScheme4);

		if (frame() == 9) {
			Ani::setStaticsAt(_third, -170, 531, 350, 0);
			Ani::startAnimEx(_third, 350, 0);
		} else if (frame() == 20) {
			Ani::setStaticsAt(_first, -170, 506, 350, 0);
			Ani::startAnimEx(_first, 350, 0);
		}

		if (_looking && !_first->currMovement()) {
			Ani::startAnim(_first, 348, 0);
			_looking = false;
		}

		if (_second->pivotX() > 512)
			_system->shiftSceneRect(9, 0);
	}

	AniObject *_first = nullptr;
	AniObject *_second = nullptr;
	AniObject *_third = nullptr;
	bool _looking = false;
};

} // End of anonymous namespace

// the fade of Scheme_processMessage (1001D3F0) and Autumn_processMessage (1001C3E0)
bool fadeScreenOut(GameSystem *system, ParamList *params) {
	const float seconds = static_cast<float>(static_cast<double>(static_cast<uint>(params->getValue("EXIT_TIME") - params->getValue("START_FADE"))) * 0.001);
	const uint32 begin = g_system->getMillis();

	vrtFade(2, seconds);

	if (g_system->getMillis() - begin <= 1000)
		return false;

	system->core()->fillRect(0, 0, 0, 1024, 768);
	system->core()->presentDrawn();
	vrtFade(1, 0.1f);

	return true;
}

ClientScene *createCutScene(SceneSlot slot, GameSystem *system) {
	const uint16 dataScene = sceneDataScenes(slot)[0];

	switch (slot) {
	case kSlotRussia:
		return new Russia(system, dataScene);

	case kSlotHasan:
		return new Hasan(system, dataScene);

	case kSlotWinter1:
		return new Winter1(system, dataScene);

	case kSlotWinter2:
		return new Winter2(system, dataScene);

	case kSlotWinterPanorama:
		return new WinterPanorama(system, dataScene);

	case kSlotSpring:
		return new Spring(system, dataScene);

	case kSlotAutumn:
		return new Autumn(system, dataScene);

	case kSlotSummer:
		return new Summer(system, dataScene);

	case kSlotScheme:
		return createSchemeScene(system);

	case kSlotOutroWin:
		return createOutroWinScene(system);

	case kSlotOutroLose:
		return createOutroLoseScene(system);

	default:
		return nullptr;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
