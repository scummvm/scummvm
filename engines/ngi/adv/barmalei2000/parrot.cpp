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
#include "ngi/adv/barmalei/core.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/scene.h"
#include "ngi/adv/barmalei2000/parrot.h"

namespace NGI {

namespace Barmalei2000 {

namespace Ani = Barmalei::Ani;

namespace {

// the library scene with the parrot and its queues, and the parrot itself
const int kLibraryScene = 429;
const int kParrotId = 560;
// the queues of the library scene
const int kFlyInQueue = 1102;
const int kRestQueueRight = 2106;
const int kRestQueueLeft = 2107;
const int kReactQueueRight = 3958;
const int kReactQueueLeft = 3959;

// the lists of the sounds that the parrot says (4E17E0 to 4E1868), the gates are all open
const uint16 kSpeechEarly[6] = { 8177, 8178, 8179, 8180, 8181, 8182 };
const uint16 kSpeechMiddle[11] = { 8215, 8216, 8217, 8218, 8108, 8109, 8110, 8114, 8115, 8116, 8117 };
const uint16 kSpeechLate[11] = { 8219, 8220, 8221, 8222, 8223, 8224, 8225, 8109, 8115, 8116, 8117 };
const int kGateOpen[11] = { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 };

// the remainder of rand(); the original divides by zero for a divisor of 0
int remainder(int value, int divisor) {
	return divisor ? value % divisor : 0;
}

}

Parrot::Parrot(Barmalei::Core &game) : _game(game) {
}

Common::Rect Parrot::view() const {
	return g_ngi->_sceneRect;
}

int Parrot::rollDice() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

void Parrot::startMovement(AniObject *ani, int movementId) {
	Ani::startAnim(ani, movementId, 0);
}

void Parrot::stepMove(AniObject *ani, int stepX, int stepY) {
	Ani::setStepMove(ani, 0, 0, stepX, stepY);
}

void Parrot::setStatic(AniObject *ani, int staticsId) {
	Ani::setStatic(ani, staticsId);
}

void Parrot::setPosition(AniObject *ani, int x, int y) {
	ani->setPos(x, y);
}

void Parrot::placeAt(AniObject *ani, int x, int y, int movementId) {
	Ani::setStaticsAt(ani, x, y, movementId, 0);
}

void Parrot::updateAni(AniObject *ani) {
	Ani::update(ani);
}

void Parrot::runQueue(AniObject *ani, MessageQueue *queue) {
	Ani::queueMessageQueue(ani, queue);
}

MessageQueue *Parrot::libraryQueue(int queueId, int flag) {
	Barmalei::Scene *library = _game.sceneById(kLibraryScene);
	MessageQueue *source = library ? library->queueById(queueId) : nullptr;

	// crash guard: the original copies the queue without a test
	return source ? new MessageQueue(source, 0, flag) : nullptr;
}

int Parrot::soundDuration(int soundId) {
	return _game.soundDurationMs(soundId);
}

bool Parrot::heroSpeaks() {
	return _game._groups && _game._groups->anyEnabled();
}

void Parrot::fadeOut(int aniId) {
	if (_game._groups)
		_game._groups->fadeOut(aniId);
}

void Parrot::post(Message *message) {
	_game.post(message);
}

void Parrot::startAnim(int movementId) {
	startMovement(_ani, movementId);
}

bool Parrot::tooRight(int x, int heroX) const {
	return (x > heroX + _followDist && x > _leftLimit + 70) || x > _rightLimit || (!_rightEdgeFree && x > view().right - 40);
}

bool Parrot::tooLeft(int x, int heroX) const {
	return (x < heroX - _followDist && x < _rightLimit - 70) || x < _leftLimit || (!_leftEdgeFree && x < view().left + 40)
		|| (_mode && !_airborne);
}

// the sound goes to the handler, the length of the speech is the repeat count
int Parrot::speak(int speechMovementId) {
	uint16 soundId = 0;
	const int count = playNextSpeech(soundId, speechMovementId);

	if (count)
		post(new Message(0, soundId, 0, 0, 0, 1, 0, 0, 0));

	_loopCount = count;

	return count;
}

// the label of Parrot_onMovementEnd that lets the parrot go at the perch
void Parrot::land() {
	if (_ani) {
		runQueue(_ani, nullptr);
		_ani = nullptr;
	}
}

// the queue of the library scene runs on the parrot, for every command of it
void Parrot::playLibraryQueue(int queueId) {
	MessageQueue *queue = libraryQueue(queueId, 1);

	// crash guard: the original takes the copy without a test
	if (!queue)
		return;

	Ani::setQueueObject(queue, _ani->_id, 0);
	runQueue(_ani, queue);
	_queueBusy = 1;
}

// Parrot_start (42C980)
int Parrot::start(int depth, int id, int x, int y) {
	_ani = _game._scene ? _game._scene->aniById(id, 0) : nullptr;

	if (!_ani)
		return _hoverOffset;

	const bool turned = (_ani->_flags & 8) != 0;
	const int pose = _altPose ? (turned ? 326 : 325) : (turned ? 321 : 319);

	placeAt(_ani, x, y, pose);
	updateAni(_ani);
	startMovement(_ani, pose);
	_mode = 0;
	_activated = 0;
	_ani->_z = depth;
	_fallLimitY = y - _hoverOffset;
	_airborne = 0;
	_speechCount = 0;
	_speechFlags = 0;
	_speechIndex = 0;
	_queueBusy = 0;
	_loopCount = 0;
	_perchX = -1;
	_fallStep = 8;
	_ceilingY = 120;

	return _hoverOffset;
}

// Parrot_release (42CAE0)
void Parrot::release() {
	if (_ani) {
		runQueue(_ani, nullptr);
		_ani = nullptr;
	}
}

// Parrot_attach (42CB10)
void Parrot::attach() {
	_ani = _game._scene ? _game._scene->aniById(kParrotId, 0) : nullptr;
	_queueBusy = 0;
}

// Parrot_forceMovement (42EEB0)
void Parrot::forceMovement(int movementId) {
	Movement *movement = _ani ? _ani->getMovement(movementId) : nullptr;

	if (!movement)
		return;

	// the handler does not see the parrot while the movement is set up
	AniObject *saved = _ani;

	_ani = nullptr;

	if (movement->_prevStatic)
		setStatic(saved, static_cast<uint16>(movement->_prevStatic->_id));

	startMovement(saved, movementId);
	_ani = saved;
	_leftEdgeFree = 0;
	_rightEdgeFree = 0;
}

// Parrot_setMode (42EFB0)
void Parrot::setMode(int mode) {
	_mode = mode;

	if (mode != 2)
		return;

	_airborne = 1;

	if (_perchX == -1 || ABS(_ani->pivotX() - _perchX) < _perchTol)
		stepMove(_ani, 0, _fallStep);
}

// Parrot_setSpeechList (42F220)
void Parrot::setSpeechList(int count, const uint16 *ids, const int *gate) {
	_speechCount = MIN(count, static_cast<int>(kSpeechMax));
	_speechIds = ids;

	for (int i = 0; i < kSpeechMax; i++)
		_speechUsed[i] = 0;

	_speechGate = gate;
	_speechFlags = 0;
	_speechIndex = 0;
}

// Parrot_chooseSpeechSet (42F500)
void Parrot::chooseSpeechSet(bool progress, bool other) {
	if (progress)
		setSpeechList(11, kSpeechLate, kGateOpen);
	else if (other)
		setSpeechList(11, kSpeechMiddle, kGateOpen);
	else
		setSpeechList(6, kSpeechEarly, kGateOpen);

	setSpeechFlags(2);
}

// Parrot_leave (42F040)
void Parrot::leave() {
	if (_activated && _ani)
		return;

	_activated = 1;

	if (!_ani) {
		_ani = _game._scene ? _game._scene->aniById(kParrotId, 0) : nullptr;

		if (!_ani)
			return;

		runQueue(_ani, nullptr);
		_mode = 0;
		_airborne = 0;
		_perchX = -1;
		_fallLimitY = _ani->pivotY() - _hoverOffset;
		_fallStep = 8;
		_ceilingY = 120;
		_queueBusy = 0;
	}

	g_ngi->_globalMessageQueueList->_deleteParent = true;
	runQueue(_ani, nullptr);
	g_ngi->_globalMessageQueueList->_deleteParent = false;

	const int movementId = (_ani->_flags & 8) ? 1038 : 1037;
	Movement *movement = _ani->getMovement(movementId);

	if (movement) {
		AniObject *saved = _ani;

		_ani = nullptr;

		if (movement->_prevStatic)
			setStatic(saved, static_cast<uint16>(movement->_prevStatic->_id));

		startMovement(saved, movementId);
		_leftEdgeFree = 0;
		_ani = saved;
		_rightEdgeFree = 0;
	}

	setPosition(_ani, _ani->pivotX(), _ani->pivotY() + 20);
	_speechCount = 0;

	fadeOut(_ani->_id);
}

// Parrot_reactQueue (42F390)
void Parrot::reactQueue(int x, int value) {
	if (!_ani)
		return;

	MessageQueue *queue = libraryQueue(x > _ani->pivotX() ? kReactQueueRight : kReactQueueLeft, 1);

	// crash guard: the original takes the copy without a test
	if (!queue)
		return;

	Ani::setQueueObject(queue, _ani->_id, 0);
	queue->getCommandByIndex(1)->_z = static_cast<uint16>(value);
	runQueue(_ani, queue);
	_queueBusy = 1;
}

// Parrot_playNextSpeech (42CB50)
int Parrot::playNextSpeech(uint16 &soundId, int movementId, AniObject *ani) {
	if (!ani)
		ani = _ani;

	bool pick = !heroSpeaks();
	int used = 0;

	for (int i = 0; i < _speechCount; i++) {
		int flag = _speechUsed[i];

		if (_speechGate)
			flag = flag || !_speechGate[i];

		used += flag;
	}

	if (used == _speechCount) {
		if (_speechFlags & 2) {
			for (int i = 0; i < _speechCount; i++)
				_speechUsed[i] = 0;

			_speechIndex = 0;
		} else {
			pick = false;
			_speechCount = 0;
			post(new Message(kParrotId, 2000, 0, 0, 177, 1, 0, 0, 0));
		}
	}

	// crash guard: the original divides by the count of the empty list
	if (pick && !(_speechFlags & 1) && _speechCount <= 0)
		pick = false;

	if (pick) {
		int index;

		if (_speechFlags & 1) {
			index = _speechIndex++;
		} else {
			do {
				do
					index = remainder(rollDice(), _speechCount);
				while (_speechUsed[index]);
				// crash guard: the original reads the gate without a test
			} while (_speechGate && !_speechGate[index]);
		}

		_speechUsed[index] = 1;
		soundId = _speechIds[index];
	}

	const int duration = soundDuration(soundId);
	Movement *movement = ani->getMovement(movementId);
	int count = 0;

	if (duration >= 0 && movement && movement->calcDuration() > 0) {
		const double ratio = static_cast<double>(duration) / static_cast<double>(movement->calcDuration());

		count = static_cast<int>(ratio + (ratio < 0.0 ? -0.5 : 0.5));
	}

	return count / (ani->_initialCounter + 1);
}

// Parrot_flyInFromLeft (42EC60): a movement 562 when leftward, else 23
void Parrot::flyInFromLeft(int leftward) {
	uint16 soundId = 0;
	int count = 0;

	if (_ani->pivotX() < view().left)
		count = playNextSpeech(soundId, 1093);

	MessageQueue *queue = count ? libraryQueue(kFlyInQueue, 0) : nullptr;

	if (!queue) {
		startAnim(leftward ? 562 : 23);
		return;
	}

	queue->getCommandByIndex(0)->_x = view().left;
	queue->getCommandByIndex(0)->_y = _ceilingY;
	queue->getCommandByIndex(0)->_z = static_cast<int>(_ani->_z);
	queue->getCommandByIndex(3)->_messageNum = soundId;

	for (int i = count - 1; i > 0; i--)
		queue->addCommand(4, new Command(queue->getCommandByIndex(4)));

	runQueue(_ani, queue);
}

// Parrot_onMovementEnd (42CE10)
bool Parrot::onMovementEnd(Message *message) {
	if (!_ani)
		return false;

	AniObject *hero = _game._hero;

	// crash guard: the original reads the hero without a test
	if (!hero)
		return false;

	if (_queueBusy) {
		if (message->_z < 1044 || message->_z > 1045)
			return false;

		_queueBusy = 0;
		runQueue(_ani, nullptr);
	}

	const int px = _ani->pivotX();
	const int py = _ani->pivotY();
	const int hx = hero->pivotX();
	const int heroFlags = hero->_flags;
	const int chance = (~_speechFlags & 2) | 1;
	const Common::Rect box = view();

	// the movements 319 and 1044: the rest on the right side
	auto restRight = [&]() {
		if (_perchX != -1) {
			if (px < _perchX - _perchTol)
				startAnim(319);
			else if (px <= _perchX + _perchTol)
				startAnim(1048);
			else
				startAnim(956);

			return;
		}

		if (tooRight(px, hx))
			startAnim(956);
		else if (!_speechCount || px >= hx || remainder(rollDice(), chance))
			startAnim(319);
		else if (speak(1046) > 0)
			startAnim(1046);
		else
			startAnim(319);
	};

	// the movements 321 and 1045: the rest on the left side
	auto restLeft = [&]() {
		if (_perchX != -1) {
			if (px > _perchX + _perchTol)
				startAnim(321);
			else
				startAnim(957);

			return;
		}

		if (tooLeft(px, hx))
			startAnim(957);
		else if (!_speechCount || px <= hx || remainder(rollDice(), chance))
			startAnim(321);
		else if (speak(1046) > 0)
			startAnim(1047);
		else
			startAnim(321);
	};

	// the movements 325 and 1050
	auto altRestRight = [&]() {
		if (_perchX == -1) {
			if (tooRight(px, hx)) {
				startAnim(521);
			} else if (_speechCount && px < hx && !remainder(rollDice(), chance) && speak(1046) > 0) {
				startAnim(1046);
			} else {
				startAnim(325);
			}

			return;
		}

		if (px < _perchX - _perchTol)
			startAnim(325);
		else if (px > _perchX + _perchTol)
			startAnim(521);
		else
			startAnim(1052);
	};

	// the movements 326 and 1051
	auto altRestLeft = [&]() {
		if (_perchX == -1) {
			if (!tooLeft(px, hx)) {
				if (_speechCount && px > hx && !remainder(rollDice(), chance) && speak(1046) > 0)
					startAnim(1047);
				else
					startAnim(326);

				return;
			}
		} else if (px > _perchX + _perchTol) {
			startAnim(326);
			return;
		}

		startAnim(522);
	};

	const int z = message->_z;

	switch (z) {
	case 23:
		if (!_airborne && py < _ceilingY)
			stepMove(_ani, (hx - px > _followDist) ? 2 * _speed : _speed, 0);

		if (_perchX != -1) {
			if (px < _perchTol + _perchX) {
				if (px > _perchX - _perchTol) {
					stepMove(_ani, 0, _fallStep);
					_perchX = -1;
				}

				startAnim(23);
			} else {
				startAnim(563);
			}

			return false;
		}

		if (_airborne || _mode == 2) {
			if (py > _fallLimitY) {
				setPosition(_ani, px, _fallLimitY);
				startAnim(1039);
				stepMove(_ani, 0, 0);
			} else {
				startAnim(23);
			}

			return false;
		}

		if (_mode) {
			if (_mode == 1) {
				if (px > box.left + 200) {
					startAnim(1042);
				} else {
					stepMove(_ani, 20, 0);
					startAnim(23);
				}
			}

			return false;
		}

		if (tooRight(px, hx)) {
			startAnim(563);
		} else if (!_speechCount || remainder(rollDice(), _talkChance * chance)) {
			startAnim(23);
		} else if (_rightLimit <= box.left) {
			flyInFromLeft(0);
		} else if (speak(1093) > 0) {
			startAnim(1093);
		} else {
			startAnim(23);
		}

		return false;

	case 210:
	case 213:
	case 625:
	case 639:
		if (--_loopCount > 0)
			startAnim(z);
		else
			startAnim((_ani->_flags & 8) ? 627 : 626);

		return false;

	case 309:
		if (_speechCount && remainder(rollDice(), 4)) {
			startAnim(speak(213) <= 0 ? 210 : 213);
		} else {
			startAnim(210);
			_loopCount = 2;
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
				startAnim(1047);
				return false;
			}

			if ((heroFlags & 9) == 0 && (!(rollDice() & chance) || !(rollDice() & chance))) {
				startAnim(1053);
				return false;
			}
		}

		startAnim(326);
		return false;

	case 522:
		if (_perchX == -1) {
			if (_loopCount > 0) {
				startAnim(1046);
				--_loopCount;
				return false;
			}

			if ((heroFlags & 1) || !(heroFlags & 8) || ((rollDice() & chance) && (rollDice() & chance))) {
				startAnim(325);
				return false;
			}
		} else if (px < _perchX - _perchTol || px > _perchX + _perchTol) {
			startAnim(325);
			return false;
		}

		startAnim(1052);
		return false;

	case 562:
		if (py < _ceilingY)
			stepMove(_ani, (hx - px >= -_followDist) ? -_speed : -2 * _speed, 0);

		if (_perchX != -1) {
			startAnim(px > _perchX + _perchTol ? 562 : 564);
			return false;
		}

		if (tooLeft(px, hx)) {
			startAnim(564);
		} else if (_speechCount && !remainder(rollDice(), _talkChance * chance)) {
			if (_rightLimit <= box.left)
				flyInFromLeft(1);
			else if (speak(1093) > 0)
				startAnim(1094);
			else
				startAnim(562);
		} else {
			startAnim(562);
		}

		return false;

	case 563:
		stepMove(_ani, -_speed, (py >= _ceilingY) ? -8 : 0);

		if (_loopCount > 0) {
			--_loopCount;
			startAnim(1094);
		} else {
			startAnim(562);
		}

		return false;

	case 564:
		stepMove(_ani, _speed, (py >= _ceilingY) ? -8 : 0);

		if (_loopCount > 0) {
			--_loopCount;
			startAnim(1093);
		} else if (_perchX != -1) {
			message->_z = 23;
			onMovementEnd(message);
		} else {
			startAnim(23);
		}

		return false;

	case 596:
		if (_speechCount && remainder(rollDice(), 4)) {
			startAnim(speak(213) <= 0 ? 639 : 625);
		} else {
			startAnim(639);
			_loopCount = 2;
		}

		return false;

	case 626:
		startAnim(_altPose ? 1050 : 1044);
		return false;

	case 627:
		startAnim(_altPose ? 1051 : 1045);
		return false;

	case 956:
		if (_perchX != -1) {
			startAnim(321);
			return false;
		}

		if (_loopCount > 0) {
			startAnim(1047);
			--_loopCount;
			return false;
		}

		if ((heroFlags & 9) != 0 || ((rollDice() & chance) && (rollDice() & chance)))
			startAnim(321);
		else
			startAnim(1049);

		return false;

	case 957:
		if (_perchX == -1) {
			if (_loopCount > 0) {
				--_loopCount;
				startAnim(1046);
				return false;
			}

			if ((heroFlags & 1) || !(heroFlags & 8) || ((rollDice() & chance) && (rollDice() & chance))) {
				startAnim(319);
				return false;
			}
		} else if (px < _perchX - _perchTol || px > _perchX + _perchTol) {
			startAnim(319);
			return false;
		}

		startAnim(1048);
		return false;

	case 1031:
		startAnim(1044);
		return false;

	case 1037:
		startAnim(23);
		stepMove(_ani, _speed, -8);
		_activated = 1;
		_ani->_shadowsOn = 0;
		return true;

	case 1038:
		startAnim(562);
		stepMove(_ani, -_speed, -8);
		_activated = 1;
		_ani->_shadowsOn = 0;
		return true;

	case 1039:
		_ani->_shadowsOn = 1;

		if (_mode != 2) {
			message->_z = 1048;
			onMovementEnd(message);
		}

		return false;

	case 1042:
		startAnim(23);
		_airborne = 1;
		stepMove(_ani, 0, _fallStep);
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
		} else if (tooRight(px, hx)) {
			startAnim(956);
		} else {
			startAnim(1046);
		}

		return false;

	case 1047:
		if (--_loopCount <= 0) {
			message->_z = 321;
			onMovementEnd(message);
		} else if (tooLeft(px, hx)) {
			startAnim(957);
		} else {
			startAnim(1047);
		}

		return false;

	case 1048:
		if (_perchX == -1) {
			if (!remainder(rollDice(), 3))
				startAnim(309);
			else
				playLibraryQueue(kRestQueueRight);
		} else if (px > _perchTol + _perchX || px < _perchX - _perchTol) {
			startAnim(1044);
		} else {
			land();
		}

		return false;

	case 1049:
		if (_perchX == -1) {
			if (remainder(rollDice(), 3))
				playLibraryQueue(kRestQueueLeft);
			else
				startAnim(596);
		} else if (px > _perchTol + _perchX || px < _perchX - _perchTol) {
			startAnim(1045);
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
			startAnim(309);
		else if (px > _perchTol + _perchX || px < _perchX - _perchTol)
			startAnim(1050);
		else
			land();

		return false;

	case 1053:
		if (_perchX == -1)
			startAnim(596);
		else if (px <= _perchTol + _perchX && px >= _perchX - _perchTol)
			land();
		else
			startAnim(1051);

		return false;

	case 1093:
		if (--_loopCount <= 0)
			startAnim(23);
		else if (tooRight(px, hx))
			startAnim(563);
		else
			startAnim(1093);

		return false;

	case 1094:
		if (--_loopCount <= 0)
			startAnim(562);
		else if (tooLeft(px, hx))
			startAnim(564);
		else
			startAnim(1094);

		return false;

	default:
		return false;
	}
}

} // End of namespace Barmalei2000

} // End of namespace NGI
