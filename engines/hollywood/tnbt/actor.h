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

#ifndef HOLLYWOOD_TNBT_ACTOR_H
#define HOLLYWOOD_TNBT_ACTOR_H

#include "common/scummsys.h"

namespace Hollywood {
namespace NextBigThing {

// The animation goes from a frame to another one, and then another state comes.
struct AnimationState {
	int16 first, last;
	byte next;
};

// A character, or something else that moves by itself in a scene.
class Actor {
public:
	void setStates(const AnimationState *states) { _states = states; }
	void set(byte state);
	byte state() const { return _state; }
	void setFrame(uint frame) { _frame = frame; }
	uint frame() const { return _frame; }
	bool isAtEnd() const { return !_states || (int)_frame == _states[_state].last; }
	// It can stay as it is for some turns. Each question is a turn.
	void pause(uint turns) { _pause = turns; }
	bool isPaused() { return _pause && _pause--; }
	// Show the next frame, or go on to the next state.
	void advance();

private:
	const AnimationState *_states = nullptr;
	byte _state = 0;
	uint _frame = 0, _pause = 0;
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
