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
#include "ngi/messages.h"
#include "ngi/statics.h"
#include "ngi/adv/barmalei/motion.h"
#include "ngi/adv/barmalei/picker.h"
#include "ngi/adv/anigames/client/automove.h"

namespace NGI {

namespace AniGames {

int movementFrames(AniObject *ani, int movementId) {
	Movement *movement = ani->getMovement(movementId);

	// the original reads on with a null pointer
	if (!movement)
		error("The animation %d has no movement %d", ani->_id, movementId);

	return (movement->_currMovement ? movement->_currMovement : movement)->_phases.size();
}

// AutoMove_ctor (10011C80)
AutoMove::AutoMove(AniObject *ani, uint16 from, uint16 id, int minDelay, int maxDelay, int weight)
	: _id(id), _from(from), _ani(ani), _maxDelay(maxDelay), _minDelay(minDelay), _weight(weight) {
}

// AutoMove_generateDelay (10011D60)
int AutoMove::generateDelay() const {
	if (_maxDelay == _minDelay)
		return _maxDelay;

	return _minDelay + Barmalei::randomNumber() % static_cast<uint>(_maxDelay - _minDelay);
}

// AutoMove_pulse (10011DB0)
void AutoMove::pulse() {
	if (!_ani)
		error("Can't pulse NULL object movement");

	if (_state == kIdle)
		return;

	_counter--;

	if (_counter == movementFrames(_ani, _id)) {
		Barmalei::Ani::setStaticsAt(_ani, _ani->pivotX(), _ani->pivotY(), _id, 0);
		Barmalei::Ani::startAnim(_ani, _id, 0);
		_state = kPlaying;
	}

	if (_counter == 0)
		_state = kIdle;
}

// AutoMove_start (10011E90)
void AutoMove::start(int x, int y) {
	if (!_ani)
		error("Can't start NULL object movement");

	Barmalei::Ani::setStaticsAt(_ani, x, y, _id, 0);

	const int frames = movementFrames(_ani, _id);

	_counter = generateDelay() + frames;
	_state = kWaiting;
}

// AutoMove_stop (10011F70)
void AutoMove::stop() {
	Barmalei::Ani::stopAnim(_ani);
	_state = kIdle;
}

// AutoObject_ctor (10012080)
AutoObject::AutoObject(AniObject *ani) : _ani(ani) {
	for (int i = 0; i < kMaxMoves; i++)
		_moves[i] = nullptr;
}

// AutoObject_dtor (10012140)
AutoObject::~AutoObject() {
	for (int i = 0; i < kMaxMoves; i++)
		delete _moves[i];
}

void AutoObject::setException(uint16 movementId, uint16 staticsId) {
	_exceptionMovement = movementId;
	_exceptionStatics = staticsId;
}

// AutoObject_add (10012420)
void AutoObject::add(AutoMove *move) {
	int index = 0;

	while (_moves[index]) {
		if (++index >= kMaxMoves)
			error("Movement list out of space");
	}

	_moves[index] = move;
	_count++;
}

// AutoObject_find (100124A0)
bool AutoObject::contains(const AutoMove *move) const {
	for (int i = 0; i < kMaxMoves; i++) {
		if (_moves[i] && _moves[i] == move)
			return true;
	}

	return false;
}

// AutoObject_pickNext (10012670)
int AutoObject::pickNext(const AutoMove *from) const {
	const uint16 id = from->id();
	uint sum = 0;

	for (int i = 0; i < kMaxMoves; i++) {
		if (_moves[i] && _moves[i]->from() == id)
			sum += _moves[i]->weight();
	}

	if (!sum)
		error("Next auto movement not found");

	for (int i = 0; i < kMaxMoves; i++) {
		if (!_moves[i] || _moves[i]->from() != id)
			continue;

		const uint weight = _moves[i]->weight();

		if (Barmalei::randomNumber() % sum < weight)
			return i;

		sum -= weight;
	}

	error("Next auto movement not found");
}

// AutoObject_start (100125D0)
void AutoObject::start(AutoMove *move) {
	if (!contains(move))
		error("Can't start NULL automovement");

	_current = move;
	move->start(_ani->pivotX(), _ani->pivotY());
	_state = kPlaying;
}

// AutoObject_pulse (100122F0)
void AutoObject::pulse() {
	if (_state < kRunning)
		return;

	if (!_current)
		error("No automovment active");

	processException();

	if (_state == kPlaying || _state == kRunning)
		_current->pulse();

	if (_current->state() == AutoMove::kIdle)
		start(_moves[pickNext(_current)]);
}

// AutoObject_setPosition (10012580)
void AutoObject::setPosition(int x, int y, int z) {
	_ani->setPos(x, y);
	_ani->_z = z;
}

// AutoObject_startException (10012750)
void AutoObject::startException() {
	_state = kExceptionStart;
	_queue = Barmalei::Ani::moveToStaticOrIdle(_ani, _exceptionStatics);
}

// AutoObject_processException (10012790)
bool AutoObject::processException() {
	const bool inException = _state == kException || _state == kExceptionStart || _state == kExceptionStop;

	if (_state == kExceptionStart && !_ani->_messageQueueId) {
		delete _queue;
		_queue = nullptr;

		Barmalei::Ani::startAnimEx(_ani, _exceptionMovement, 0);
		_state = kException;
	}

	if (_state == kExceptionStop && !_ani->_messageQueueId) {
		start(_moves[0]);
		_state = kRunning;
	}

	return inException;
}

// AutoObject_stopException (10012900)
void AutoObject::stopException() {
	if (_state != kException)
		return;

	Barmalei::Ani::stopAnimPlain(_ani);
	Barmalei::Ani::gotoMovementEnd(_ani);
	Barmalei::Ani::startMovementQueue(_ani, _moves[0]->from());
	_state = kExceptionStop;
}

} // End of namespace AniGames

} // End of namespace NGI
