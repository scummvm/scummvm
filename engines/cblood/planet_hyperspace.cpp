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

#include "cblood/atari_timing.h"
#include "cblood/debug.h"
#include "cblood/hyperspace.h"
#include "cblood/hyperspace_timing.h"
#include "cblood/planet_hyperspace.h"
#include "cblood/screen_controller.h"
#include "common/debug.h"

namespace CBlood {

enum {
	kBeforeRings,
	kAfterRings
};

static const uint kJumpScriptBytes = 320;
static const uint kRingHoldFrames = 2;
static const uint32 kSweepStart = 0xff808000;
static const uint32 kSweepLimit = 0xff000000;
static const uint32 kSweepStep = 0x8000;

void HyperspaceController::waitForEffect(uint32 start, uint32 cycles) {
	_scene.waitForCycles(start, cycles, true);
	if (_host.skipRequested()) {
		_effectTime = start + Atari::cycleMillis(cycles);
		_scene.advancePaletteTo(_effectTime);
	}
}

void HyperspaceController::travelCountdown(uint phase) {
	_scene.advancePalette();
	_scene.raster.countdown = 100;
	WRITE_BE_UINT16(_scene.depthState + Planet::Depth::kDepthStep, Planet::Depth::kRecedeStep);
	const uint32 start = _host.skipRequested() ? _effectTime : _host.millis();
	uint32 elapsed = 0;

	do {
		Planet::projectPoints(_renderer.screen, _scene.depthPoints, _scene.depthState, _state.localSeed, 4);
		elapsed += (READ_BE_UINT16(_scene.depthState + Planet::Depth::kLastPoint) + 1) * kTravelPointCycles[phase];
		waitForEffect(start, elapsed);
		_scene.advancePalette();
	} while (!_host.shouldQuit() && (int16)_scene.raster.countdown >= 0);
	WRITE_BE_UINT16(_scene.depthState + Planet::Depth::kDepthStep, 0);
}

bool HyperspaceController::runHyperspace() {
	_host.resetSkip();
	_host.queueDraw(kRestore);
	WRITE_BE_UINT16(_scene.data + Planet::kScanCountdown, 0);
	_state.currentPlanet = _state.mapPlanet;
	_panel.hand.maxY = kTransitionLimit;
	_panel.updateButtons(controlBit(kHyperspace));
	_host.showRing(kPlanetRing, true);

	if (_host.shouldQuit())
		return false;

	prepareDeparture();
	if (!(_panel.hand.pressed & kHandRight))
		playTravelEffects();

	debugC(1, kDebugNavigation, "cblood: hyperspace effects %s",
			(_host.skipRequested() || (_panel.hand.pressed & kHandRight)) ? "skipped" : "completed");
	_scene.advancePalette();
	_scene.paletteActive = false;

	if (!(_panel.hand.pressed & kHandRight)) {
		for (uint frame = 0; frame < kRingHoldFrames && !_host.skipRequested() && !_host.shouldQuit(); ++frame)
			_host.waitFrame();
	}

	_renderer.clearRasterPalette();
	_renderer.splitPalette = false;
	if (_host.shouldQuit())
		return false;

	playArrival();
	if (_host.shouldQuit())
		return false;

	const bool arrived = showDestination();
	_host.resetSkip();
	return arrived;
}

void HyperspaceController::prepareDeparture() {
	WRITE_BE_UINT16(_scene.depthState + Planet::Depth::kRadius, 123);
	_scene.depthState[Planet::Depth::kColor] = 0xf0;
	Planet::clearViewport(_renderer.screen);
	if (!_host.skipRequested())
		_sound.startSpeech(Sound::kHyperspaceActivated);
	debugC(1, kDebugNavigation, "cblood: hyperspace started");
	byte script[kJumpScriptBytes];
	_resources.readResource(Atari::kJumpSequence, script, sizeof(script));
	_resources.readResource(Atari::kRasterDelays, _scene.rasterDelays, sizeof(_scene.rasterDelays));
	PaletteSequence palette;
	if (!palette.build(script, sizeof(script), _scene.rasterColors, sizeof(_scene.rasterColors)))
		error("CBlood: invalid hyperspace palette script");

	_panel.clearLocation();
}

void HyperspaceController::playTravelEffects() {
	_scene.raster.step = 2;
	_scene.paletteEpoch = _host.millis();
	_effectTime = _scene.paletteEpoch;
	_scene.paletteFrames = 0;
	_scene.paletteActive = true;
	_scene.initDepthPoints();
	travelCountdown(kBeforeRings);
	drawTravelRings();

	if (!(_panel.hand.pressed & kHandRight) && !_host.shouldQuit())
		travelCountdown(kAfterRings);
}

void HyperspaceController::drawTravelRings() {
	_scene.depthState[Planet::Depth::kColor] = 0;
	byte table[Hyperspace::kTableBytes];
	_resources.readResource(Atari::kTravelRings, table, sizeof(table));

	uint circle = 0;
	const uint32 start = _host.skipRequested() ? _effectTime : _host.millis();
	uint32 elapsed = 0;

	for (uint pos = Hyperspace::kPatternStart; pos < sizeof(table); pos += Hyperspace::kPatternBytes) {
		if ((table[pos] & Hyperspace::kPatternEnd) || _host.shouldQuit())
			break;

		if (sizeof(table) - pos < Hyperspace::kPatternBytes)
			error("CBlood: truncated hyperspace pattern");

		const Hyperspace::Pattern pattern(table + pos);
		if (!pattern.valid(ARRAYSIZE(kTravelRingCycles) - circle))
			error("CBlood: invalid hyperspace pattern");

		_scene.advancePalette();
		_scene.raster.step = Hyperspace::beginPattern(_scene.depthState, table, pattern);

		bool more;
		do {
			Hyperspace::circle(_renderer.screen, _scene.depthState);
			elapsed += kTravelRingCycles[circle++];
			waitForEffect(start, elapsed);
			more = Hyperspace::nextCircle(_scene.depthState);
		} while (more && !_host.shouldQuit());

		if (_panel.hand.pressed & kHandRight)
			break;
	}
}

void HyperspaceController::playArrival() {
	Planet::clearViewport(_renderer.screen);
	if (!_host.skipRequested())
		_sound.startSpeech(Sound::kHyperspaceArrival);
	_panel.setCoordinates(CockpitPanel::kLocation, _state.currentPlanet);
	_host.queueDraw(kDigits);
	_scene.initDepthPoints();
	WRITE_BE_UINT32(_scene.depthState + Planet::Depth::kPhaseStep, kSweepStep);
	uint32 phase = kSweepStart;
	const uint32 start = _host.millis();
	uint32 elapsed = 0;

	do {
		WRITE_BE_UINT32(_scene.depthState + Planet::Depth::kDepthStep, phase);
		Planet::projectPoints(_renderer.screen, _scene.depthPoints, _scene.depthState, _state.localSeed);
		elapsed += (READ_BE_UINT16(_scene.depthState + Planet::Depth::kLastPoint) + 1) * kTravelSweepCycles;
		_scene.waitForCycles(start, elapsed, true);
		phase += READ_BE_UINT32(_scene.depthState + Planet::Depth::kPhaseStep);
	} while (phase >= kSweepLimit && !_host.shouldQuit());

	WRITE_BE_UINT32(_scene.depthState + Planet::Depth::kPhaseStep, 0);
	WRITE_BE_UINT32(_scene.depthState + Planet::Depth::kDepthStep, 0);
}

bool HyperspaceController::showDestination() {
	_sound.startSpeech(Sound::kVisionSpaceActivated);
	_panel.hand.held = _panel.hand.pressed = 0;
	const bool destroyed = Planet::resolve(_scene.data, _state);
	if (destroyed) {
		_panel.updateButtons(kNoButtons);
		_panel.hand.maxY = kEmptyViewLimit;
		_scene.view = Planet::kEmpty;
		debugC(1, kDebugNavigation, "cblood: hyperspace arrived at a destroyed planet");

		return true;
	}

	Planet::initBuffer(_scene.packed, _renderer.screen);
	revealArrival();
	_panel.updateButtons(kPlanetButtons);
	_panel.hand.held = _panel.hand.pressed = 0;
	_panel.hand.maxY = kCockpitLimit;
	_scene.startRotation();
	debugC(1, kDebugNavigation, "cblood: hyperspace arrival complete %u,%u", (byte)_state.currentPlanet,
			(byte)(_state.currentPlanet >> 8));
	return !_host.shouldQuit();
}

void HyperspaceController::revealArrival() {
	_panel.hand.pressed = 0;
	_scene.data[Planet::kSelection] &= ~Planet::kDestroyed;
	_scene.generateSurface();
	WRITE_BE_UINT16(_scene.data + Planet::kRotation, 0);
	WRITE_BE_UINT16(_scene.data + Planet::kCurve, 1);
	_scene.pacer.reset(_host.millis());

	do {
		WRITE_BE_UINT16(_scene.data + Planet::kCurve, READ_BE_UINT16(_scene.data + Planet::kCurve) + 3);
		Planet::curve(_scene.data + Planet::kCurve);

		uint total = Planet::pointCount(_scene.data + Planet::kCurve), done = 0;

		while (done < total && !_host.shouldQuit() && !_host.skipRequested()) {
			uint count = MIN(_scene.pacer.advance(_host.millis(), _sound.isPlaying()), total - done);
			Planet::drawSurface(_scene.packed, _scene.terrain, _scene.data, done, count);
			done += count;
			_host.pumpFrames();

			if (done < total)
				_host.delay(1);
		}

		if (done < total && _host.skipRequested())
			Planet::drawSurface(_scene.packed, _scene.terrain, _scene.data, done, total - done);

		if (!_host.skipRequested() || READ_BE_UINT16(_scene.data + Planet::kCurve) == Planet::kFullSpan) {
			_host.queueDraw(kPlanet);
			_host.waitForDraw();
		}
		Planet::rotate(_scene.data);
	} while (READ_BE_UINT16(_scene.data + Planet::kCurve) != Planet::kFullSpan && !_host.shouldQuit());
	_panel.hand.pressed = 0;
}

} // namespace CBlood
