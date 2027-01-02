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

#ifndef CBLOOD_GAME_CLOCK_H
#define CBLOOD_GAME_CLOCK_H

#include "cblood/screen.h"

namespace Common {
class Serializer;
}

namespace CBlood {

class GameClock {
public:
	GameClock(ScreenController &host, GameState &state, Resources &resources, Renderer &renderer);

	void initData();
	void reset();
	void tick();
	void poll();
	void restoreReply();
	void synchronize(Common::Serializer &s);

	void requestRefresh() { _refreshPending = true; }
	uint16 elapsed() const { return _reply; }
	uint16 displayed() const { return _shown; }

private:
	ScreenController &_host;
	GameState &_state;
	Resources &_resources;
	Renderer &_renderer;

	byte _digits[10];
	uint16 _shown, _reply;
	bool _replyReady, _refreshPending;
	int _pollTicks;
};

} // namespace CBlood

#endif
