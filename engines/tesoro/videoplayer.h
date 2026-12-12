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

#ifndef TESORO_VIDEOPLAYER_H
#define TESORO_VIDEOPLAYER_H

namespace Tesoro {

class TesoroEngine;

class VideoPlayer {
public:
	explicit VideoPlayer(TesoroEngine &engine) : _engine(engine) {}

	void playVideo(int number);
	bool isPlaying() const { return _playing; }

private:
	/** Handles events for the given time without freezing the window. */
	void pumpEvents(uint32 milliseconds);
	/** Lets the skip key go and waits until the mouse buttons are up. */
	void releaseInput();

	TesoroEngine &_engine;
	bool _playing = false;
};

} // End of namespace Tesoro

#endif
