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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef CBLOOD_FRAME_SCHEDULER_H
#define CBLOOD_FRAME_SCHEDULER_H

#include "common/scummsys.h"
#include "common/util.h"

namespace CBlood {

class FrameScheduler {
public:
	void start(uint32 now) {
		_active = true;
		resync(now);
	}

	void resync(uint32 now) { _next = now + kFrameMs; }
	bool active() const { return _active; }
	uint32 next() const { return _next; }
	bool due(uint32 now) const { return (int32)(now - _next) >= 0; }

	void limitLag(uint32 now) {
		if ((int32)(now - _next) > kMaxLagMs)
			_next = now - kMaxLagMs;
	}

	void advance() { _next += kFrameMs; }

	uint32 sleepTime(uint32 now, bool original) const {
		if (original)
			return 1;

		return CLIP<int32>((int32)(_next - now), 0, kMaxSleepMs);
	}

private:
	enum {
		kFrameMs = 20,
		kMaxLagMs = 100,
		kMaxSleepMs = 5
	};

	bool _active = false;
	uint32 _next = 0;
};

} // namespace CBlood

#endif
