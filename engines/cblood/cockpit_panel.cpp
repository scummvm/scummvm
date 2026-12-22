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

#include "cblood/input.h"
#include "cblood/planar.h"
#include "cblood/readout.h"
#include "cblood/screen_controller.h"
#include "common/serializer.h"

namespace CBlood {

CockpitPanel::CockpitPanel(ScreenController &host, GameState &state, Resources &resources, Renderer &renderer)
	: hand(state, resources, renderer),
	  clock{host, state, resources, renderer},
	  buttonMask(0xffff),
	  revealFrame(0),
	  _host(host),
	  _state(state),
	  _resources(resources),
	  _renderer(renderer) {}

bool CockpitPanel::hit(ShipControl control) const {
	return (buttonMask & controlBit(control)) && hitControl(_controls[control], hand.x, hand.y);
}

void CockpitPanel::setCoordinates(Readout display, uint16 coordinates) {
	const PlanetLocation location(coordinates);
	Digits::formatDigits(_digits[display][0], location.x());
	Digits::formatDigits(_digits[display][1], location.y());
}

void CockpitPanel::setCoordinate(Readout display, Axis axis, byte value) {
	Digits::formatDigits(_digits[display][axis], value);
}

void CockpitPanel::drawCoordinates(Readout display) {
	for (const auto &axis : _digits[display])
		Digits::drawDigits(_renderer.screen, _resources.digitGlyphs, axis);
}

void CockpitPanel::clearLocation() {
	const byte kBlankDigit = 10;
	const byte kEndDigits = 0xff;

	for (auto &axis : _digits[kLocation]) {
		memset(axis + 2, kBlankDigit, 3);
		axis[5] = kEndDigits;
	}

	drawCoordinates(kLocation);
}

void CockpitPanel::initData() {
	_resources.readResource(Atari::kShipControls, &_controls[0][0], sizeof(_controls));

	frameWait = _resources.readU16(Atari::kFrameWait);
	_disintegrBase = _resources.readU16(Atari::kDisintegrateBase);
	_disintegrPhase = _resources.readU16(Atari::kDisintegratePhase);

	hand.initMotion();
	clock.initData();

	_resources.readResource(Atari::kCoordinates, &_digits[0][0][0], sizeof(_digits));
	_resources.readResource(Atari::kDigitGlyphs, _resources.digitGlyphs, sizeof(_resources.digitGlyphs));
}

void CockpitPanel::tickClock() {
	if (handCountersEnabled) {
		--frameWait;
		--upcomReplyCounter;
	}

	clock.tick();
}

void CockpitPanel::updateButtons(uint16 requested) {
	if ((int16)_state.carriedAlienOffset < 0)
		requested &= ~controlBit(kDisintegrate);

	if ((int16)_state.oorxxVisitScan < 0)
		requested &= ~controlBit(kReactivate);

	uint16 previous = buttonMask;
	buttonMask = requested;
	Startup::buttons(previous, requested, [this](int button, bool covered) {
		_host.queueDraw(covered ? kCover : kReveal, button);
	});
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

	if (!phase)
		_disintegrBase += 2;

	for (int index = 1; index <= 7; ++index) {
		const uint16 color = _resources.readU16((uint32)(Atari::kDisintegrateRamp + (int16)base + (int16)phase));
		if ((int16)color < 0) {
			_disintegrBase = _disintegrPhase = 0;
			_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
			return;
		}

		_renderer.palettes[Planar::kCockpit][index] = color;
		phase = (phase + 2) & 0x0e;
	}

	_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
	_host.queueDraw(kDisintegrPalette);
}

void CockpitPanel::draw(DrawJob job, int button) {
	if (job == kDisintegrPalette) {
		stepDisintegrPalette();
	} else if (job == kCover || job == kReveal) {
		const uint32 descriptor = Atari::ButtonCover::address(button);
		int destination = _resources.readU16(descriptor + Atari::ButtonCover::kDestination);

		if (destination + 19 * Planar::kPitch + Planar::kMaskedPitch > Planar::kScreenBytes)
			error("CBlood: invalid cockpit button destination");

		if (job == kCover) {
			const uint rows = _resources.readU16(descriptor + Atari::ButtonCover::kHeight) + 1;
			if (rows > 20)
				error("CBlood: invalid cockpit button height");

			Planar::mergeRows(_renderer.screen, nullptr, &_resources.bloodM[Atari::kButtonCover], destination, rows, 0);
		} else {
			for (int row = 0; row < 20; ++row, destination += Planar::kPitch)
				memcpy(_renderer.screen + destination, _renderer.cockpit + destination, 2 * Planar::kGroupBytes);
		}
	} else if (job == kBackup) {
		memcpy(_renderer.backup + Planar::kWindowTop, _renderer.screen + Planar::kWindowTop, Planar::kBackupBytes);
	} else if (job == kRestore) {
		memcpy(_renderer.screen + Planar::kWindowTop, _renderer.backup + Planar::kWindowTop, Planar::kBackupBytes);
	} else if (job == kLoadRestore) {
		for (uint row = 0; row < 58; ++row)
			memcpy(_renderer.screen + 0x24a8 + row * Planar::kPitch,
					&_resources.bloodM[Atari::kCockpitPatch + row * 16], 16);
	} else if (job == kFlags) {
		Startup::drawFlags(_renderer.screen, _resources.flags);
	} else if (job == kOorxx) {
		uint16 frame = revealFrame;
		Startup::revealOorxx(_renderer.screen, &_resources.bloodM[Atari::kOorxxFrames], frame);
	} else if (job == kFlightStrip) {
		byte pattern[Planar::kStripBytes];
		_resources.readStripPattern(_stripFrame, pattern);

		if (!Planar::drawStrip(_renderer.screen, _stripOffset, _stripColumns, pattern))
			error("CBlood: invalid cockpit strip");
	} else if (job == kDigits) {
		drawCoordinates(kLocation);
	}
}

void CockpitPanel::resetForLoad() {
	clock.reset();
	hand.resetForLoad();
	handCountersEnabled = true;
	memcpy(_renderer.screen, _renderer.cockpit, sizeof(_renderer.cockpit));
	buttonMask = controlBit(kSaveLoad);

	for (int i = 0; i < kShipControlCount; ++i)
		if (!(buttonMask & (1 << i)))
			draw(kCover, i);
}

void CockpitPanel::syncPanel(Common::Serializer &s) {
	s.syncAsUint16BE(hand.x);
	s.syncAsUint16BE(hand.y);
	s.syncAsUint16BE(buttonMask);
	s.syncAsUint16BE(revealFrame);
	s.syncAsUint16BE(frameWait);
	s.syncAsUint16BE(upcomReplyCounter);
	clock.synchronize(s);
	s.syncBytes(&_digits[0][0][0], sizeof(_digits));
	hand.syncScreen(s);
}

} // namespace CBlood
