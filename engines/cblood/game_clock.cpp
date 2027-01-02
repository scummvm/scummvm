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

#include "cblood/debug.h"
#include "cblood/game_clock.h"
#include "cblood/native_clock.h"
#include "cblood/readout.h"
#include "cblood/screen_controller.h"
#include "common/debug.h"
#include "common/serializer.h"

namespace CBlood {

GameClock::GameClock(ScreenController &host, GameState &state, Resources &resources, Renderer &renderer)
	: _host(host),
	  _state(state),
	  _resources(resources),
	  _renderer(renderer) {
	reset();
}

void GameClock::initData() {
	_resources.readResource(Atari::kClockDigits, _digits, sizeof(_digits));
}

void GameClock::reset() {
	_shown = _reply = 0;
	_replyReady = false;
	_refreshPending = false;
	_pollTicks = -1;
}

void GameClock::restoreReply() {
	const NativeSave::Runtime runtime(_state.nativeSaveState);
	_reply = runtime.word(NativeSave::kElapsed);
	_replyReady = (runtime.word(NativeSave::kClockReady) & 1) != 0;

	if (_replyReady)
		_refreshPending = true;
}

void GameClock::tick() {
	if (_pollTicks >= 0)
		--_pollTicks;
}

void GameClock::poll() {
	if (_pollTicks >= 0)
		return;

	_pollTicks = 16;

	// Consume the previous clock reply, not the result of the new request.
	uint16 elapsed = _reply;
	bool ready = _replyReady;

	byte *clockState = _state.nativeSaveState + NativeSave::kClockReply;
	clockState[NativeClock::kReplyReady + 1] &= ~1;

	byte packet[NativeClock::kPacketSize] = {};
	NativeClock::encodeTime(_host.millis() - _state.gameStartMillis, packet + NativeClock::kTime);
	NativeClock::decodeReply(packet, clockState);
	_reply = READ_BE_UINT16(clockState + NativeClock::kElapsed);
	_replyReady = true;

	if (!ready && !_refreshPending)
		return;

	if (elapsed == _shown && !_refreshPending)
		return;

	_refreshPending = false;
	_shown = elapsed;
	_state.handMotion.refresh(elapsed, _state.bloodDeadline, _state.forceHandTremor);
	Digits::formatClock(_digits, elapsed);
	Digits::drawDigits(_renderer.screen, _resources.digitGlyphs, _digits);
	debugC(1, kDebugScreens, "cblood: clock display %u", elapsed);
}

void GameClock::synchronize(Common::Serializer &s) {
	s.syncAsUint16BE(_shown);
	s.syncAsSint16BE(_pollTicks);
}

} // namespace CBlood
