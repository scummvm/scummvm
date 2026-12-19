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
#include "cblood/screen_controller.h"
#include "cblood/input.h"
#include "cblood/planar.h"
#include "cblood/native_clock.h"
#include "common/debug.h"
#include "common/system.h"

namespace CBlood {
CockpitPanel::CockpitPanel(ScreenController &host, GameState &state, Resources &resources, Renderer &renderer)
	: handActive(false), buttonMask(0xffff), cursorX(160), cursorY(50), cursorYClamp(50),
	pointerButton(0), pointerButtonLatch(0), revealFrame(0), _host(host), _state(state),
	_resources(resources), _renderer(renderer), handAnimation(0), oldHandHeight(-1),
	oldHandDest(32000), _handTop(0x400) {
	memset(savedHand, 0, sizeof(savedHand));
	resetClock();
}
void CockpitPanel::initData() {
	frameWait = _resources.readU16(0x174be);
	_disintegrBase = _resources.readU16(0x17f72);
	_disintegrPhase = _resources.readU16(0x17f74);
	HandMotion &motion = _state.handMotion;
	motion.gate = _resources.readU16(0x174aa);
	motion.delayX = _resources.readU16(0x174ac);
	motion.reloadX = _resources.readU16(0x174ae);
	motion.stepX = _resources.readU16(0x174b0);
	motion.delayY = _resources.readU16(0x174b4);
	motion.reloadY = _resources.readU16(0x174b6);
	motion.stepY = _resources.readU16(0x174b8);
	_resources.readResource(0x17d6a, digits, sizeof(digits));
	_resources.readResource(0x17cf0, _resources.digitGlyphs, sizeof(_resources.digitGlyphs));
	_resources.readResource(0x17d54, clockDigits, sizeof(clockDigits));
}
void CockpitPanel::resetClock() {
	shownClock = clockReply = 0;
	clockReplyReady = false;
	clockRefreshPending = false;
	clockPollTicks = -1;
}
void CockpitPanel::restoreClockReply() {
	clockReply = READ_BE_UINT16(_state.nativeSaveState + 8);
	clockReplyReady = (_state.nativeSaveState[7] & 1) != 0;
	if (clockReplyReady) clockRefreshPending = true;
}
void CockpitPanel::tickClock() {
	if (handCountersEnabled) {
		--frameWait;
		--upcomReplyCounter;
	}
	if (clockPollTicks >= 0) --clockPollTicks;
}
void CockpitPanel::pollGameClock() {
	if (clockPollTicks >= 0) return;
	clockPollTicks = 16;
	// Consume the previous clock reply, not the result of the new request.
	uint16 elapsed = clockReply;
	bool ready = clockReplyReady;
	byte *clockState = _state.nativeSaveState + 4;
	clockState[3] &= 0xfe;
	byte packet[6] = {};
	NativeClock::encodeTime(_host.playTime() - _state.gameStartMillis, packet + 3);
	NativeClock::decodeReply(packet, clockState);
	clockReply = READ_BE_UINT16(clockState + 4);
	clockReplyReady = true;
	if (!ready && !clockRefreshPending) return;
	if (elapsed == shownClock && !clockRefreshPending) return;
	clockRefreshPending = false;
	shownClock = elapsed;
	_state.handMotion.refresh(elapsed, _state.bloodDeadline, _state.forceHandTremor);
	Planet::formatClock(clockDigits, elapsed);
	Planet::drawDigits(_renderer.screen, _resources.digitGlyphs, clockDigits);
	debug(1, "cblood: clock display %u", elapsed);
}

void CockpitPanel::updateButtons(uint16 requested) {
	if (int16(_state.carriedAlienOffset) < 0) requested &= ~0x002;
	if (int16(_state.oorxxVisitScan) < 0) requested &= ~0x200;
	uint16 previous = buttonMask;
	buttonMask = requested;
	Startup::buttons(previous, requested, [this](int button, bool covered) {
		_host.queueDraw(covered ? kCover : kReveal, button);
	});
}

void CockpitPanel::handleEvent(const Common::Event &event) {
	if (!handActive || (handFlags & 0x80)) return;
	byte buttons = pointerButton;
	int dx = 0, dy = 0;
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE:
		dx = event.relMouse.x;
		dy = scaleMouseY(-event.relMouse.y, _renderer.stretchBorder(), _mouseYFraction);
		break;
	case Common::EVENT_LBUTTONDOWN: buttons |= 2; break;
	case Common::EVENT_LBUTTONUP: buttons &= ~2; break;
	case Common::EVENT_RBUTTONDOWN: buttons |= 1; break;
	case Common::EVENT_RBUTTONUP: buttons &= ~1; break;
	default: return;
	}
	Startup::moveHand(cursorX, cursorY, cursorYClamp, pointerButton, pointerButtonLatch, dx, dy, buttons);
}
void CockpitPanel::restoreHand() {
	_fixedHand = handFlags == 0xc0;
	Startup::restoreHand(_renderer.screen, savedHand, oldHandDest, _fixedHand ? 31 : oldHandHeight);
}
void CockpitPanel::updateHand() {
	if (_fixedHand) {
		_handHeight = 31;
	} else {
		int y = cursorY + (pointerButton ? 6 : 0);
		if (y > cursorYClamp) cursorY = y = cursorYClamp;
		oldHandHeight = MIN(y, handRows);
		oldHandDest = (200 - y) * 160 + (cursorX & ~15) / 2;
		_handHeight = oldHandHeight;
		_handShift = cursorX & 15;
	}
	int top = 0x400;
	handFlags &= 0xbf;
	if (pointerButton) {
		handFlags |= 0x40;
		handAnimation += 0x60;
		top -= (handAnimation & 0x300) + 0x100;
	}
	_handTop = top;
	const int rows = _handHeight <= 15 ? _handHeight + 1 : _handHeight + 2;
	for (int row = 0; row < rows; ++row)
		memcpy(savedHand + row * 24, _renderer.screen + oldHandDest + row * 160, 24);
}
void CockpitPanel::drawHand() {
	byte scratch[2664];
	Startup::mergeHand(_renderer.screen, scratch, &_resources.bloodM[0], oldHandDest,
		_handHeight, _handShift, _handTop);
	_state.handMotion.tick(cursorX, cursorY, cursorYClamp);
}
void CockpitPanel::queueFlightStrip(uint16 offset, uint16 columns, uint frame) {
	_host.waitForDraw();
	_stripOffset = offset;
	_stripColumns = columns;
	_stripFrame = frame;
	_host.queueDraw(kFlightStrip);
}
void CockpitPanel::stepDisintegrPalette() {
	const uint16 base = _disintegrBase;
	_disintegrPhase += 2;
	uint16 phase = _disintegrPhase & 0x0e;
	if (!phase) _disintegrBase += 2;
	for (int index = 1; index <= 7; ++index) {
		const uint16 color = _resources.readU16(uint32(0x17f76 + int16(base) + int16(phase)));
		if (int16(color) < 0) {
			_disintegrBase = _disintegrPhase = 0;
			_renderer.setPalette(_renderer.palettes[2]);
			return;
		}
		_renderer.palettes[2][index] = color;
		phase = (phase + 2) & 0x0e;
	}
	_renderer.setPalette(_renderer.palettes[2]);
	_host.queueDraw(kDisintegrPalette);
}

void CockpitPanel::draw(DrawJob job, int button) {
	if (job == kDisintegrPalette) {
		stepDisintegrPalette();
	} else if (job == kCover || job == kReveal) {
		uint32 descriptor = 0x17dfe + button * 8;
		int destination = _resources.readU16(descriptor + 2);
		if (destination + 19 * 160 + 24 > 32000)
			error("CBlood: invalid cockpit button destination");
		if (job == kCover) {
			const uint rows = _resources.readU16(descriptor + 6) + 1;
			if (rows > 20) error("CBlood: invalid cockpit button height");
			Planar::mergeRows(_renderer.screen, nullptr, &_resources.bloodM[0xbc0], destination, rows, 0);
		} else {
			for (int row = 0; row < 20; ++row)
				memcpy(_renderer.screen + destination + row * 160, _renderer.cockpit + destination + row * 160, 16);
		}
	} else if (job == kBackup) {
		memcpy(_renderer.backup + 0x960, _renderer.screen + 0x960, 21600);
	} else if (job == kRestore) {
		memcpy(_renderer.screen + 0x960, _renderer.backup + 0x960, 21600);
	} else if (job == kLoadRestore) {
		for (uint row = 0; row < 58; ++row)
			memcpy(_renderer.screen + 0x24a8 + row * 160, &_resources.bloodM[0x1582 + row * 16], 16);
	} else if (job == kFlags) {
		Startup::drawFlags(_renderer.screen, _resources.flags);
	} else if (job == kOorxx) {
		uint16 frame = revealFrame;
		Startup::revealOorxx(_renderer.screen, &_resources.bloodM[0x10a0], frame);
	} else if (job == kFlightStrip) {
		byte pattern[40];
		_resources.readResource(0x18174 + _stripFrame * sizeof(pattern), pattern, sizeof(pattern));
		if (!Planar::drawStrip(_renderer.screen, _stripOffset, _stripColumns, pattern))
			error("CBlood: invalid cockpit strip");
	} else if (job == kDigits) {
		Planet::drawDigits(_renderer.screen, _resources.digitGlyphs, digits);
		Planet::drawDigits(_renderer.screen, _resources.digitGlyphs, digits + 6);
	}
}

} // namespace CBlood
