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



#ifndef NGI_ANIGAMES_CLIENT_AUTOMOVE_H
#define NGI_ANIGAMES_CLIENT_AUTOMOVE_H

#include "ngi/ngi.h"

namespace NGI {

class AniObject;
class MessageQueue;

namespace AniGames {

/** The frames of a movement; a reversed one has the phases of the movement it turns */
int movementFrames(AniObject *ani, int movementId);

/** AutoMove (0x1C bytes, ctor 10011C80): one movement of an animation that goes by itself */
class AutoMove {
public:
	enum State {
		kIdle = 1,
		kWaiting = 2,
		kPlaying = 3
	};

	/** The movement `id` may follow `from`; the delay before it lies between the limits */
	AutoMove(AniObject *ani, uint16 from, uint16 id, int minDelay, int maxDelay, int weight);

	uint16 id() const { return _id; }
	uint16 from() const { return _from; }
	int weight() const { return _weight; }
	State state() const { return _state; }

	/** AutoMove_pulse (10011DB0): the movement starts when the delay is over */
	void pulse();
	/** AutoMove_start (10011E90): the animation stands at the start of the movement, the delay runs */
	void start(int x, int y);
	/** AutoMove_stop (10011F70) */
	void stop();

private:
	/** AutoMove_generateDelay (10011D60) */
	int generateDelay() const;

	uint16 _id;
	uint16 _from;
	AniObject *_ani;
	int _maxDelay;
	int _minDelay;
	int _weight;
	int _counter = 0;
	State _state = kIdle;
};

/** AutoObject (0x24 bytes, ctor 10012080): an animation that picks its next movement by weights */
class AutoObject {
public:
	enum State {
		kIdle = 1,
		kRunning = 2,
		kPlaying = 3,
		kException = 4,
		kExceptionStart = 5,
		kExceptionStop = 6
	};

	explicit AutoObject(AniObject *ani);
	~AutoObject();

	AniObject *ani() const { return _ani; }
	State state() const { return _state; }
	/** The movement of the animation that is on now (+0) */
	AutoMove *current() const { return _current; }
	AutoMove *first() const { return _moves[0]; }
	int count() const { return _count; }
	AutoMove *move(int index) const { return _moves[index]; }
	/** The movement and the statics of the exception (+28, +30) */
	void setException(uint16 movementId, uint16 staticsId);

	/** AutoObject_add (10012420): the first free place of a hundred */
	void add(AutoMove *move);
	/** AutoObject_pulse (100122F0) */
	void pulse();
	/** AutoObject_start (100125D0): the movement starts where the animation is */
	void start(AutoMove *move);
	/** AutoObject_startException (10012750) */
	void startException();
	/** AutoObject_stopException (10012900) */
	void stopException();
	/** AutoObject_setPosition (10012580) */
	void setPosition(int x, int y, int z);
	/** AutoObject_pickNext (10012670): the index of the movement that follows by the weights */
	int pickNext(const AutoMove *from) const;

	enum {
		kMaxMoves = 100
	};

private:
	/** AutoObject_processException (10012790): true in the exception states */
	bool processException();
	/** AutoObject_find (100124A0) of the check in the starts */
	bool contains(const AutoMove *move) const;

	AutoMove *_current = nullptr;
	int _count = 0;
	State _state = kIdle;
	MessageQueue *_queue = nullptr;
	AutoMove *_moves[kMaxMoves];
	AniObject *_ani;
	uint16 _exceptionMovement = 0;
	uint16 _exceptionStatics = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
