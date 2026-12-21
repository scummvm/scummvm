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



#include "ngi/ngi.h"
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/anigames/client/cutscenes.h"
#include "ngi/adv/anigames/client/gamesystem.h"
#include "ngi/adv/anigames/client/targetframe.h"

namespace NGI {

namespace AniGames {

namespace {

namespace Ani = Barmalei::Ani;

enum {
	kPoints = 13,
	kCopies = 12
};

// dword_10099740 (init_schemePoints 1001D150): where the animations stand on the map
const int kPlaces[kPoints][2] = {
	{ 514, 97 }, { 304, 341 }, { 514, 407 }, { 721, 340 }, { 52, 462 }, { 132, 552 }, { 237, 614 },
	{ 398, 667 }, { 514, 677 }, { 629, 662 }, { 790, 610 }, { 888, 547 }, { 968, 463 }
};

// dword_100997B8 (init_schemeBlinkRects 1001D070): the target of every scheme; the first has none
const int kTargets[4][4] = {
	{ 0, 0, 0, 0 }, { 509, 87, 519, 107 }, { 464, 357, 564, 457 }, { 348, 617, 448, 717 }
};

Common::Rect targetRect(uint index) {
	return Common::Rect(kTargets[index][0], kTargets[index][1], kTargets[index][2], kTargets[index][3]);
}

// dword_10082F40: the code that follows every scheme
const int kExits[4] = { kProcessSpring1, kProcessSpring2, kProcessWinterPanorama, kProcessWinter2 };

// the movements of the two kinds of animations
const int kFirstMovement = 327;
const int kSecondMovement = 332;

// Scheme_processMessage (1001D3F0): the scheme of the map with the animations
class Scheme : public ClientScene {
public:
	Scheme(GameSystem *system, uint16 dataScene)
		: ClientScene(system, dataScene), _target(system->core()), _shot(system->server()->loadWave("In_shot.wav", false)) {
		for (int i = 0; i < kPoints; i++) {
			_first[i] = nullptr;
			_second[i] = nullptr;
		}
	}

	void handleMessage(const Message *message) override {
		switch (message->_cmd) {
		case kMsgLoop:
			loop();
			break;

		case kMsgSceneStart:
			start();
			break;

		case kMsgSceneStop:
			for (int i = 1; i <= kCopies; i++) {
				_system->removeAni(_first[i]);
				_system->removeAni(_second[i]);
			}

			break;

		case kMsgEscape:
			setFinish(kProcessEnd);
			break;

		case kMsgSpace:
			setFinish(kExits[_index]);
			break;

		default:
			break;
		}
	}

private:
	enum State {
		kShowing = 19,
		kFirstStep = 20,
		kSecondStep = 21,
		kThirdStep = 22,
		kDone = 23
	};

	// Scheme_onStart (1001DAC0)
	void start() {
		AniObject *first = _system->aniObject(326);
		AniObject *second = _system->aniObject(331);

		_first[0] = first;
		first->_z = 200;
		_second[0] = second;
		second->_z = 200;

		for (int i = 1; i <= kCopies; i++) {
			_first[i] = new AniObject(first);
			_system->addAni(_first[i]);
			_first[i]->_z = 200;

			_second[i] = new AniObject(second);
			_system->addAni(_second[i]);
			_second[i]->setPos(200, 0);
		}

		if (kind() < kProcessScheme1 || kind() > kProcessScheme4)
			error("Unknown intro process call");

		_index = kind() - kProcessScheme1;
		_hole = nullptr;

		if (targetRect(_index) != targetRect(0)) {
			const Common::Rect target = targetRect(_index);

			_target.init(target.left, target.top, target.right, target.bottom, 0xFF0000, 5);
			_hole = _system->pictureObject(343);
		}

		placeStart(0, kPoints);
		_delay = 6;
		_state = _hole ? kShowing : kFirstStep;
	}

	// Scheme_processMessage (1001D3F0), the message 5000
	void loop() {
		if (_state == kShowing) {
			if (_target.isHolding()) {
				if (_shot)
					_shot->play(false);

				const Dims size = _hole->_picture->getDimensions();
				const Common::Rect target = targetRect(_index);

				_hole->setPos((target.left + target.right) / 2 - size.x / 2, (target.top + target.bottom) / 2 - size.y / 2);
				_delay = 6;
				_state = kFirstStep;
			} else {
				_target.update();
			}
		}

		if (!_delay) {
			switch (_state) {
			case kFirstStep:
				placeStep(0, 1);
				_state = kSecondStep;
				_delay = 6;
				break;

			case kSecondStep:
				placeStep(1, 4);
				_state = kThirdStep;
				_delay = 6;
				break;

			case kThirdStep:
				placeStep(4, kPoints);
				_state = kDone;
				break;

			default:
				break;
			}
		}

		_delay--;

		if (kind() == kProcessScheme1 && frame() == params()->getFrames("START_FADE") && fadeScreenOut(_system, params())) {
			setFinish(kExits[_index]);

			return;
		}

		if (frame() == params()->getFrames("EXIT_TIME"))
			setFinish(kExits[_index]);
	}

	// Scheme_placeStart (1001D820): the animations of the first frame of the scheme
	void placeStart(uint from, uint to) {
		for (uint i = from; i < to; i++) {
			const int x = kPlaces[i][0];
			const int y = kPlaces[i][1];

			switch (i + kPoints * _index) {
			case 0:
			case 13:
			case 15:
			case 28:
			case 33:
			case 34:
			case 46:
			case 47:
			case 52:
			case 99:
				Ani::setStaticsAt(_first[i], x, y, kFirstMovement, 0);
				break;

			case 14:
			case 16:
			case 17:
			case 18:
			case 19:
			case 20:
			case 21:
			case 22:
			case 23:
			case 24:
			case 25:
			case 35:
			case 53:
			case 54:
			case 55:
			case 56:
			case 57:
			case 58:
			case 59:
			case 60:
			case 61:
			case 62:
			case 63:
			case 64:
				Ani::setStaticsAt(_second[i], x, y, kSecondMovement, 0);
				break;

			case 26:
			case 39:
			case 41:
			case 65:
			case 80:
			case 98:
				Ani::setStaticsAt(_first[i], x, y, kFirstMovement, 0);
				Ani::startAnim(_first[i], kFirstMovement, 0);
				Ani::gotoMovementEnd(_first[i]);
				break;

			case 27:
			case 29:
			case 30:
			case 31:
			case 32:
			case 36:
			case 37:
			case 38:
			case 40:
			case 42:
			case 43:
			case 44:
			case 45:
			case 48:
			case 49:
			case 50:
			case 51:
			case 66:
			case 68:
			case 69:
			case 70:
			case 71:
			case 75:
			case 76:
			case 77:
			case 87:
				Ani::setStaticsAt(_second[i], x, y, kSecondMovement, 0);
				Ani::startAnim(_second[i], kSecondMovement, 0);
				Ani::gotoMovementEnd(_second[i]);
				break;

			default:
				break;
			}
		}
	}

	// Scheme_placeStep (1001D980): the animations that change with a step of the scheme
	void placeStep(uint from, uint to) {
		for (uint i = from; i < to; i++) {
			const int x = kPlaces[i][0];
			const int y = kPlaces[i][1];

			switch (i + kPoints * _index) {
			case 0:
			case 47:
				// the queue is the number of the point
				Ani::setStaticsAt(_first[i], x, y, kFirstMovement, i);
				break;

			case 1:
			case 2:
			case 3:
			case 4:
			case 5:
			case 6:
			case 7:
			case 8:
			case 9:
			case 10:
			case 11:
			case 12:
				Ani::setStaticsAt(_second[i], x, y, kSecondMovement, i);
				break;

			case 13:
			case 28:
			case 46:
				Ani::setStaticsAt(_first[i], x, y, kFirstMovement, 0);
				Ani::startAnim(_first[i], kFirstMovement, 0);
				break;

			case 14:
			case 16:
			case 17:
			case 18:
			case 19:
			case 23:
			case 24:
			case 25:
			case 35:
				Ani::setStaticsAt(_second[i], x, y, kSecondMovement, 0);
				Ani::startAnim(_second[i], kSecondMovement, 0);
				break;

			default:
				break;
			}
		}
	}

	TargetFrame _target;
	PictureObject *_hole = nullptr;
	AniObject *_first[kPoints];
	AniObject *_second[kPoints];
	State _state = kDone;
	int _delay = 0;
	uint _index = 0;
	Common::ScopedPtr<ISound> _shot;
};

} // End of anonymous namespace

ClientScene *createSchemeScene(GameSystem *system) {
	return new Scheme(system, sceneDataScenes(kSlotScheme)[0]);
}

} // End of namespace AniGames

} // End of namespace NGI
