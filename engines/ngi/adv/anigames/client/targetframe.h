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



#ifndef NGI_ANIGAMES_CLIENT_TARGETFRAME_H
#define NGI_ANIGAMES_CLIENT_TARGETFRAME_H

#include "ngi/adv/anigames/core.h"

namespace NGI {

namespace AniGames {

/** TargetFrame (0x20 bytes, ctor 10008840): lines close in on a map rectangle, then it blinks */
class TargetFrame {
public:
	explicit TargetFrame(Core *core);

	/** TargetFrame_init (10008890): the rectangle, the colour and the frames the lines take */
	void init(int x1, int y1, int x2, int y2, uint32 color, uint frames);
	/** TargetFrame_update (100088E0): one frame of the closing lines, then of the blinking */
	void update();
	/** TargetFrame_isHolding (10008BC0): the lines have met */
	bool isHolding() const { return _state != kClosing; }

private:
	enum State {
		kClosing = 65,
		kHolding = 66,
		kBlinking = 67
	};

	/** TargetFrame_drawLines (100089F0): two lines from every side of the screen */
	void drawLines(uint frame);

	Core *_core;
	int _x1 = 0;
	int _y1 = 0;
	int _x2 = 0;
	int _y2 = 0;
	uint _duration = 1;
	uint _counter = 0;
	uint32 _color = 0;
	uint _state = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
