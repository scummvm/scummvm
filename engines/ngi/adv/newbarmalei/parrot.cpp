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

#include "common/util.h"

#include "ngi/ngi.h"
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/newbarmalei/motion.h"
#include "ngi/adv/newbarmalei/newbarmalei.h"
#include "ngi/adv/newbarmalei/parrot.h"
#include "ngi/adv/newbarmalei/scene.h"

namespace NGI {

namespace Newbarmalei {

namespace {

// the library scene with the parrot and its queues, and the parrot itself
const int kLibraryScene = 429;
const int kParrotId = 560;
// the movements of the parrot that the queues of the library scene have
const int kFlyInQueue = 1102;
const int kRestQueueRight = 2106;
const int kRestQueueLeft = 2107;

// rand of the exe
int randomValue() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

}

Parrot::Parrot(Game &game) : _game(game) {
}

Common::Rect Parrot::view() const {
	return g_ngi->_sceneRect;
}

// the reads of the state machine for a point that is too far from the hero, to the right
bool Parrot::tooRight(int x, int heroX) const {
	return x > heroX + _followDist || x > _rightLimit || (!_rightEdgeFree && x > view().right - 40);
}

bool Parrot::tooLeft(int x, int heroX) const {
	return x < heroX - _followDist || x < _leftLimit || (!_leftEdgeFree && x < view().left + 40) || (_mode && !_airborne);
}

bool Parrot::nearPerch(int x) const {
	return x >= _perchX - _perchTol && x <= _perchX + _perchTol;
}

void Parrot::start(int movementId) {
	Ani::startAnim(_ani, movementId, 0);
}

// the sound of the speech goes to the handler, the length of the speech is the repeat count
void Parrot::talk(int movementId, int speechMovementId) {
	start(movementId);

	uint16 soundId = 0;
	const int count = pickSpeech(soundId, speechMovementId);

	if (count)
		_game.post(new Message(0, soundId, 0, 0, 0, 1, 0, 0, 0));

	_loopCount = count;
}

// Parrot_place (4487D0)
int Parrot::place(int depth, int x, int y) {
	_ani = _game._scene ? _game._scene->aniById(kParrotId, 0) : nullptr;

	if (!_ani)
		return _hoverOffset;

	const int pose = _altPose ? 325 : 319;

	Ani::setStaticsAt(_ani, x, y, pose, 0);
	Ani::update(_ani);
	Ani::startAnim(_ani, pose, 0);
	_mode = 0;
	_activated = 0;
	_airborne = 0;
	_ani->_z = depth;
	_speechCount = 0;
	_queueBusy = 0;
	_fallLimitY = y - _hoverOffset;
	_perchX = -1;
	_fallStep = 8;
	_ceilingY = 120;
	_speechEnabled = 1;

	return _hoverOffset;
}

// Parrot_release (448900)
void Parrot::release() {
	if (_ani) {
		Ani::queueMessageQueue(_ani, nullptr);
		_ani = nullptr;
		_speechEnabled = 1;
	}
}

// Parrot_attach (448940)
void Parrot::attach() {
	_ani = _game._scene ? _game._scene->aniById(kParrotId, 0) : nullptr;
	_queueBusy = 0;
}

// Parrot_restartMovement (44AA90)
void Parrot::restartMovement(int movementId) {
	Ani::gotoMovementEnd(_ani);
	Ani::stopAnim(_ani);
	Ani::startAnim(_ani, movementId, 0);
	_leftEdgeFree = 0;
	_rightEdgeFree = 0;
}

// Parrot_setMode (44AB70)
void Parrot::setMode(int mode) {
	_mode = mode;

	if (mode != 2)
		return;

	_airborne = 1;

	if (_perchX == -1 || ABS(_ani->pivotX() - _perchX) < _perchTol)
		Ani::setStepMove(_ani, 0, 0, 0, _fallStep);
}

// Parrot_setSpeechList (44ADB0)
void Parrot::setSpeechList(int count, const uint16 *ids, const int *gate) {
	_speechCount = MIN(count, static_cast<int>(kSpeechMax));
	_speechIds = ids;

	for (int i = 0; i < kSpeechMax; i++)
		_speechUsed[i] = 0;

	_speechEnabled = 1;
	_speechGate = gate;
}

// Parrot_activate (44AC00)
void Parrot::activate() {
	if (_activated && _ani)
		return;

	_activated = 1;

	if (!_ani) {
		_ani = _game._scene ? _game._scene->aniById(kParrotId, 0) : nullptr;

		if (!_ani)
			return;

		Ani::queueMessageQueue(_ani, nullptr);
		_mode = 0;
		_airborne = 0;
		_perchX = -1;
		_fallLimitY = _ani->pivotY() - _hoverOffset;
		_fallStep = 8;
		_ceilingY = 120;
		_queueBusy = 0;
		_speechEnabled = 1;
	}

	g_ngi->_globalMessageQueueList->_deleteParent = true;
	Ani::queueMessageQueue(_ani, nullptr);
	g_ngi->_globalMessageQueueList->_deleteParent = false;

	if (_game._groups)
		_game._groups->fadeOut(_ani->_id);

	Ani::gotoMovementEnd(_ani);
	Ani::stopAnim(_ani);
	Ani::startAnim(_ani, (_ani->_flags & 8) ? 1038 : 1037, 0);
	_leftEdgeFree = 0;
	_rightEdgeFree = 0;
	_ani->setPos(_ani->pivotX(), _ani->pivotY() + 20);
	_speechCount = 0;
}

// Parrot_pickSpeech (44A660)
int Parrot::pickSpeech(uint16 &soundId, int movementId) {
	int used = 0;

	for (int i = 0; i < _speechCount; i++) {
		int flag = _speechUsed[i];

		if (_speechGate)
			flag = flag || !_speechGate[i];

		used += flag;
	}

	if (used == _speechCount) {
		soundId = _fallbackSpeech[randomValue() % 2];
	} else {
		int pick;

		do {
			do
				pick = randomValue() % _speechCount;
			while (_speechUsed[pick]);
		} while (_speechGate && !_speechGate[pick]);

		_speechUsed[pick] = 1;
		soundId = _speechIds[pick];
	}

	const int duration = _game.soundDurationMs(soundId);
	Movement *movement = _ani->getMovement(movementId);
	int count = 0;

	if (duration >= 0 && movement && movement->calcDuration() > 0) {
		const double ratio = static_cast<double>(duration) / static_cast<double>(movement->calcDuration());

		count = static_cast<int>(ratio + (ratio < 0.0 ? -0.5 : 0.5));
	}

	return count / (_ani->_initialCounter + 1);
}

// Parrot_flyInFromLeft (44A840): a movement 562 when leftward, else 23
void Parrot::flyInFromLeft(int leftward) {
	const int x = _ani->pivotX();
	uint16 soundId = 0;
	int count = 0;

	if (x < view().left)
		count = pickSpeech(soundId, 1093);

	Scene *library = count ? _game.sceneById(kLibraryScene) : nullptr;
	MessageQueue *source = library ? library->queueById(kFlyInQueue) : nullptr;

	if (!source) {
		start(leftward ? 562 : 23);
		return;
	}

	MessageQueue *queue = new MessageQueue(source, 0, 0);

	queue->getCommandByIndex(0)->_x = view().left;
	queue->getCommandByIndex(0)->_y = _ceilingY;
	queue->getCommandByIndex(0)->_z = static_cast<int>(_ani->_z);
	queue->getCommandByIndex(3)->_messageNum = soundId;

	for (int i = count - 1; i > 0; i--)
		queue->addCommand(4, new Command(queue->getCommandByIndex(4)));

	Ani::queueMessageQueue(_ani, queue);
}

// the label of Parrot_onMovementEnd that lets the parrot go at the perch
void Parrot::land() {
	Ani::queueMessageQueue(_ani, nullptr);
	_ani = nullptr;
	_speechEnabled = 1;
}

// Parrot_onMovementEnd (448980)
bool Parrot::onMovementEnd(Message *message) {
	if (!_ani)
		return false;

	AniObject *hero = _game._hero;

	if (!hero)
		return false;

	if (_queueBusy) {
		if (message->_z < 1044 || message->_z > 1045)
			return false;

		_queueBusy = 0;
		Ani::queueMessageQueue(_ani, nullptr);
	}

	const int px = _ani->pivotX();
	const int py = _ani->pivotY();
	const int hx = hero->pivotX();
	const int heroFlags = hero->_flags;
	const Common::Rect box = view();

	// the movements 319 and 1044: the rest on the right side
	auto restRight = [&]() {
		if (_perchX != -1) {
			if (px < _perchX - _perchTol)
				start(319);
			else if (px <= _perchX + _perchTol)
				start(1048);
			else
				start(956);

			return;
		}

		if (tooRight(px, hx))
			start(956);
		else if (!_speechEnabled || !_speechCount || px >= hx || randomValue() % 3)
			start(319);
		else
			talk(1046, 1046);
	};

	// the movements 321 and 1045: the rest on the left side
	auto restLeft = [&]() {
		if (_perchX != -1) {
			if (px > _perchX + _perchTol)
				start(321);
			else
				start(957);

			return;
		}

		if (tooLeft(px, hx))
			start(957);
		else if (!_speechEnabled || !_speechCount || px <= hx || randomValue() % 3)
			start(321);
		else
			talk(1047, 1046);
	};

	// the movements 325 and 1050
	auto altRestRight = [&]() {
		if (_perchX == -1) {
			if (tooRight(px, hx))
				start(521);
			else if (_speechEnabled && _speechCount && px < hx)
				talk(1046, 1046);
			else
				start(325);

			return;
		}

		if (px < _perchX - _perchTol)
			start(325);
		else if (px > _perchX + _perchTol)
			start(521);
		else
			start(1052);
	};

	// the movements 326 and 1051
	auto altRestLeft = [&]() {
		if (_perchX == -1) {
			if (!tooLeft(px, hx)) {
				if (_speechEnabled && _speechCount && px > hx && !(randomValue() % 3))
					talk(1047, 1046);
				else
					start(326);

				return;
			}
		} else if (px > _perchX + _perchTol) {
			start(326);
			return;
		}

		start(522);
	};

	const int z = message->_z;

	switch (z) {
	case 23:
		if (!_airborne && py < _ceilingY)
			Ani::setStepMove(_ani, 0, 0, (hx - px <= _followDist) ? _speed : 2 * _speed, 0);

		if (_perchX != -1) {
			if (px < _perchTol + _perchX) {
				if (px > _perchX - _perchTol) {
					Ani::setStepMove(_ani, 0, 0, 0, _fallStep);
					_perchX = -1;
				}

				start(23);
			} else {
				start(563);
			}

			return false;
		}

		if (_airborne || _mode == 2) {
			if (py > _fallLimitY) {
				_ani->setPos(px, _fallLimitY);
				start(1039);
				Ani::setStepMove(_ani, 0, 0, 0, 0);
			} else {
				start(23);
			}

			return false;
		}

		if (_mode) {
			if (_mode == 1) {
				if (px <= box.left + 200) {
					Ani::setStepMove(_ani, 0, 0, 20, 0);
					start(23);
				} else {
					start(1042);
				}
			}

			return false;
		}

		if (tooRight(px, hx)) {
			start(563);
		} else if (!_speechCount || _talkChance == 0 || randomValue() % (3 * _talkChance)) {
			start(23);
		} else if (_rightLimit <= box.left) {
			flyInFromLeft(0);
		} else {
			talk(1093, 1093);
		}

		return false;

	case 210:
	case 213:
	case 625:
	case 639:
		if (--_loopCount > 0)
			start(z);
		else
			start((_ani->_flags & 8) ? 627 : 626);

		return false;

	case 309:
		if (!_speechEnabled || !_speechCount || !(randomValue() % 4)) {
			start(210);
			_loopCount = 2;
		} else {
			talk(213, 213);
		}

		return false;

	case 319:
		restRight();
		return false;

	case 321:
		restLeft();
		return false;

	case 325:
		altRestRight();
		return false;

	case 326:
		altRestLeft();
		return false;

	case 521:
		if (_perchX == -1) {
			if (_loopCount > 0) {
				--_loopCount;
				start(1047);
				return false;
			}

			if ((heroFlags & 9) == 0 && ((randomValue() & 3) == 0 || (randomValue() & 3) == 0)) {
				start(1053);
				return false;
			}
		}

		start(326);
		return false;

	case 522:
		if (_perchX == -1) {
			if (_loopCount > 0) {
				start(1046);
				--_loopCount;
				return false;
			}

			if ((heroFlags & 1) || !(heroFlags & 8) || ((randomValue() & 3) != 0 && (randomValue() & 3) != 0)) {
				start(325);
				return false;
			}
		} else if (px < _perchX - _perchTol || px > _perchX + _perchTol) {
			start(325);
			return false;
		}

		start(1052);
		return false;

	case 562:
		if (py < _ceilingY)
			Ani::setStepMove(_ani, 0, 0, (hx - px >= -_followDist) ? -_speed : -2 * _speed, 0);

		if (_perchX != -1) {
			if (px > _perchX + _perchTol)
				start(562);
			else
				start(564);

			return false;
		}

		if (tooLeft(px, hx))
			start(564);
		else if (_speechCount && _talkChance != 0 && !(randomValue() % (3 * _talkChance))) {
			if (_rightLimit <= box.left)
				flyInFromLeft(1);
			else
				talk(1094, 1093);
		} else {
			start(562);
		}

		return false;

	case 563:
		Ani::setStepMove(_ani, 0, 0, -_speed, (py >= _ceilingY) ? -8 : 0);

		if (_loopCount > 0) {
			--_loopCount;
			start(1094);
		} else {
			start(562);
		}

		return false;

	case 564:
		Ani::setStepMove(_ani, 0, 0, _speed, (py >= _ceilingY) ? -8 : 0);

		if (_loopCount > 0) {
			--_loopCount;
			start(1093);
		} else if (_perchX != -1) {
			message->_z = 23;
			onMovementEnd(message);
		} else {
			start(23);
		}

		return false;

	case 596:
		if (!_speechEnabled || !_speechCount || !(randomValue() % 4)) {
			start(639);
			_loopCount = 2;
		} else {
			talk(625, 213);
		}

		return false;

	case 626:
		start(_altPose ? 1050 : 1044);
		return false;

	case 627:
		start(_altPose ? 1051 : 1045);
		return false;

	case 956:
		if (_perchX != -1) {
			start(321);
			return false;
		}

		if (_loopCount > 0) {
			start(1047);
			--_loopCount;
			return false;
		}

		if ((heroFlags & 9) != 0 || ((randomValue() & 3) != 0 && (randomValue() & 3) != 0))
			start(321);
		else
			start(1049);

		return false;

	case 957:
		if (_perchX == -1) {
			if (_loopCount > 0) {
				--_loopCount;
				start(1046);
				return false;
			}

			if ((heroFlags & 1) || !(heroFlags & 8) || ((randomValue() & 3) != 0 && (randomValue() & 3) != 0)) {
				start(319);
				return false;
			}
		} else if (px < _perchX - _perchTol || px > _perchX + _perchTol) {
			start(319);
			return false;
		}

		start(1048);
		return false;

	case 1031:
		start(1044);
		return false;

	case 1037:
		start(23);
		Ani::setStepMove(_ani, 0, 0, _speed, -8);
		_activated = 1;
		_ani->_shadowsOn = 0;
		return true;

	case 1038:
		start(562);
		Ani::setStepMove(_ani, 0, 0, -_speed, -8);
		_ani->_shadowsOn = 0;
		_activated = 1;
		return true;

	case 1039:
		_ani->_shadowsOn = 1;

		if (_mode != 2) {
			message->_z = 1048;
			onMovementEnd(message);
		}

		return false;

	case 1042:
		start(23);
		_airborne = 1;
		Ani::setStepMove(_ani, 0, 0, 0, _fallStep);
		return false;

	case 1044:
		_queueBusy = 0;
		restRight();
		return false;

	case 1045:
		_queueBusy = 0;
		restLeft();
		return false;

	case 1046:
		if (--_loopCount <= 0) {
			message->_z = 319;
			onMovementEnd(message);
			return false;
		}

		if (tooRight(px, hx))
			start(956);
		else
			start(1046);

		return false;

	case 1047:
		if (--_loopCount <= 0) {
			message->_z = 321;
			onMovementEnd(message);
			return false;
		}

		if (tooLeft(px, hx))
			start(957);
		else
			start(1047);

		return false;

	case 1048:
		if (_perchX == -1) {
			if (!(randomValue() % 3)) {
				start(309);
			} else {
				Scene *library = _game.sceneById(kLibraryScene);
				MessageQueue *source = library ? library->queueById(kRestQueueRight) : nullptr;

				if (source) {
					Ani::queueMessageQueue(_ani, new MessageQueue(source, 0, 0));
					_queueBusy = 1;
				}
			}
		} else if (px > _perchTol + _perchX || px < _perchX - _perchTol) {
			start(1044);
		} else {
			land();
		}

		return false;

	case 1049:
		if (_perchX == -1) {
			if (randomValue() % 3) {
				Scene *library = _game.sceneById(kLibraryScene);
				MessageQueue *source = library ? library->queueById(kRestQueueLeft) : nullptr;

				if (source) {
					Ani::queueMessageQueue(_ani, new MessageQueue(source, 0, 0));
					_queueBusy = 1;
				}
			} else {
				start(596);
			}
		} else if (px > _perchTol + _perchX || px < _perchX - _perchTol) {
			start(1045);
		} else {
			land();
		}

		return false;

	case 1050:
		altRestRight();
		return false;

	case 1051:
		altRestLeft();
		return false;

	case 1052:
		if (_perchX == -1)
			start(309);
		else if (px > _perchTol + _perchX || px < _perchX - _perchTol)
			start(1050);
		else
			land();

		return false;

	case 1053:
		if (_perchX == -1)
			start(596);
		else if (nearPerch(px))
			land();
		else
			start(1051);

		return false;

	case 1093:
		if (--_loopCount <= 0)
			start(23);
		else if (tooRight(px, hx))
			start(563);
		else
			start(1093);

		return false;

	case 1094:
		if (--_loopCount <= 0)
			start(562);
		else if (tooLeft(px, hx))
			start(564);
		else
			start(1094);

		return false;

	default:
		return false;
	}
}

} // End of namespace Newbarmalei

} // End of namespace NGI
