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
#include "cblood/destruction_timing.h"
#include "cblood/planar.h"
#include "cblood/planet_destruction.h"
#include "cblood/screen_controller.h"
#include "common/debug.h"

namespace CBlood {

enum BlastPhase {
	kFirstBlast,
	kSecondBlast,
	kFadeBlast,
	kReverseBlast
};

static const uint kBlastPoints = 97;
static const uint kBlastScriptBytes = 182;
static const uint kBlastTop = 20;
static const uint kBlastRows = 123;
static const uint32 kInitialBlastStep = 0x7ff00002;
static const uint32 kBlastStepDelta = 0x800;
static const uint32 kBlastShiftMask = 0x70007;

void DestructionController::makeDestructImage(byte *image, byte *field, byte *pattern, uint16 midpoint, uint phase) {
	uint32 start = _host.millis();
	DestructImage generator(field, pattern, _state.localSeed >> 16, _resources.readU16(Atari::kBlastFactor), midpoint);
	generator.begin();

	for (uint column = 0; column < 20 && !_host.shouldQuit(); ++column) {
		generator.drawColumn(image);
		_host.pumpFrames();
	}

	_state.localSeed = (_state.localSeed & 0xffff) | ((uint32)generator.seed() << 16);
	_scene.waitForCycles(start, kDestructBuild[phase]);
	debugC(1, kDebugNavigation, "cblood: destruction image %u built in %u ms", phase + 1, _host.millis() - start);
}

uint16 DestructionController::waitPoints(uint phase) {
	_scene.advancePalette();
	_scene.raster.countdown = phase < kFadeBlast ? 100 : phase == kFadeBlast ? 160 : 60;
	WRITE_BE_UINT16(_scene.depthState + Planet::Depth::kDepthStep, Planet::Depth::kRecedeStep);
	const DestructTiming &timing = kDestructWaits[phase];
	uint32 start = _host.millis(), elapsed = 0;
	uint pass = 0;
	uint16 last = 0;

	do {
		last = Planet::projectPoints(_renderer.screen, _scene.depthPoints, _scene.depthState, _state.localSeed, 4);
		elapsed += timing.cycles[pass % timing.count];
		++pass;
		_scene.waitForCycles(start, elapsed);
		_scene.advancePalette();
	} while (!_host.shouldQuit() && (int16)_scene.raster.countdown >= 0);

	WRITE_BE_UINT16(_scene.depthState + Planet::Depth::kDepthStep, 0);
	debugC(1, kDebugNavigation, "cblood: destruction wait %u ended in %u ms, %u projections",
			phase + 1, _host.millis() - start, pass);
	return last;
}

void DestructionController::runDestruction() {
	prepareDestruction();
	if (_host.shouldQuit())
		return;

	_sound.startSpeech(Sound::kDestroyPlanetActivated);
	_scene.data[Planet::kSelection] |= Planet::kDestroyed;

	if (!_state.destroyPlanet())
		error("CBlood: invalid planet state for destruction");

	debugC(1, kDebugNavigation, "cblood: destruction started, Destroy Planet speech playing");
	uint16 midpoint = 0;
	const bool skipped = playBlastOpening(midpoint);
	if (!skipped && !_host.shouldQuit())
		playBlastImages(midpoint);

	if (!_host.shouldQuit()) {
		_scene.initDepthPoints();
		Planet::clearViewport(_renderer.screen);
		Planet::projectPoints(_renderer.screen, _scene.depthPoints, _scene.depthState, _state.localSeed);
	}

	_scene.paletteActive = false;
	_renderer.clearRasterPalette();
	_renderer.splitPalette = false;
	_panel.hand.held = _panel.hand.pressed = 0;
	_panel.updateButtons(kNoButtons);
	_panel.hand.maxY = kEmptyViewLimit;
	_scene.view = Planet::kEmpty;
	debugC(1, kDebugNavigation, "cblood: destruction complete, awaiting click");
}

void DestructionController::prepareDestruction() {
	const uint32 setupStart = _host.millis();
	_panel.revealFrame = 0;
	_state.oorxxVisitScan = 0xffff;
	_panel.hand.maxY = kTransitionLimit;
	byte script[kBlastScriptBytes];
	_resources.readResource(Atari::kBlastSequence, script, sizeof(script));
	_resources.readResource(Atari::kRasterDelays, _scene.rasterDelays, sizeof(_scene.rasterDelays));

	PaletteSequence palette;

	if (!palette.build(script, sizeof(script), _scene.rasterColors, sizeof(_scene.rasterColors)))
		error("CBlood: invalid destruction palette script");

	WRITE_BE_UINT16(_scene.depthState + Planet::Depth::kLastPoint, kBlastPoints - 1);

	for (uint i = 0; i < kBlastPoints; ++i) {
		byte *point = _scene.depthPoints + i * Planet::Depth::kPointSize;
		WRITE_BE_UINT32(point, 0);
		WRITE_BE_INT16(point + Planet::Depth::kX, Planet::shiftPoint((int16)Planet::nextRandom(_state.localSeed), 63));
		WRITE_BE_INT16(point + Planet::Depth::kY, Planet::shiftPoint((int16)Planet::nextRandom(_state.localSeed), 63));
		WRITE_BE_UINT16(point + Planet::Depth::kZ, Planet::nextRandom(_state.localSeed) & Planet::Depth::kDepthMask);
	}

	_scene.waitForCycles(setupStart, kDestructSetup);
}

bool DestructionController::playBlastOpening(uint16 &midpoint) {
	WRITE_BE_UINT16(_scene.depthState + Planet::Depth::kDepthStep, 0xff80);
	WRITE_BE_UINT32(_scene.depthState + Planet::Depth::kPhaseStep, kInitialBlastStep);
	const uint32 start = _host.millis();
	bool skipped = false;

	for (uint pass = 0; pass < ARRAYSIZE(kDestructOpening) && !_host.shouldQuit(); ++pass) {
		if (_panel.hand.pressed & kHandRight) {
			_panel.hand.pressed &= ~kHandRight;
			skipped = true;
			break;
		}

		uint32 step = READ_BE_UINT32(_scene.depthState + Planet::Depth::kPhaseStep);

		midpoint = Planet::projectPoints(
				_renderer.screen, _scene.depthPoints, _scene.depthState,
				_state.localSeed, Planet::swapWords(step & kBlastShiftMask));

		WRITE_BE_UINT32(_scene.depthState + Planet::Depth::kPhaseStep, step + kBlastStepDelta);
		_scene.waitForCycles(start, kDestructOpening[pass]);
	}

	debugC(1, kDebugNavigation, "cblood: destruction opening %s in %u ms",
			skipped ? "skipped" : "finished", _host.millis() - start);
	return skipped;
}

void DestructionController::playBlastImages(uint16 midpoint) {
	byte field[DestructImage::kFieldBytes] = {};
	byte pattern[DestructImage::kPatternBytes];
	Common::Array<byte> image(DestructImage::kImageBytes);
	_resources.readResource(Atari::kBlastPattern, pattern, sizeof(pattern));
	_scene.raster.step = 2;
	_scene.raster.offset = 0;
	_scene.paletteEpoch = _host.millis();
	_scene.paletteFrames = 0;
	_scene.paletteActive = true;

	for (uint phase = kFirstBlast; phase <= kSecondBlast && !_host.shouldQuit(); ++phase) {
		_scene.advancePalette();
		_scene.raster.offset = 0;
		makeDestructImage(image.data(), field, pattern, midpoint, phase);
		midpoint = waitPoints(phase);

		if (_host.shouldQuit())
			break;

		uint32 copyStart = _host.millis();
		_scene.waitForCycles(copyStart, kDestructCopy[phase]);
		memcpy(_renderer.screen + kBlastTop * Planar::kPitch, image.data(),
				kBlastRows * Planar::kPitch);
		debugC(1, kDebugNavigation, "cblood: destruction image %u published", phase + 1);
	}

	if (_host.shouldQuit())
		return;

	_scene.advancePalette();
	_scene.raster.offset = 0x1e0;
	waitPoints(kFadeBlast);

	_scene.advancePalette();
	_scene.raster.step = 0xfffe;
	_scene.raster.offset = 0x200;

	if (!_host.shouldQuit())
		waitPoints(kReverseBlast);
}

} // namespace CBlood
