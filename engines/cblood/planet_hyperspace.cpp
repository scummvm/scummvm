/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers. See the COPYRIGHT file.
 * Distributed under the GNU General Public License, version 3 or later.
 * See the COPYING file for details.
 */
#include "cblood/screen_controller.h"
#include "cblood/hyperspace.h"
#include "cblood/hyperspace_timing.h"
#include "common/debug.h"

namespace CBlood {

void PlanetScreen::travelCountdown(uint phase) {
	advancePalette();
	_raster.countdown = 100;
	WRITE_BE_UINT16(_depthState + 22, 0xff00);
	uint32 start = _host.millis(), elapsed = 0;
	do {
		Planet::projectPoints(_renderer.screen, _depthPoints, _depthState, _state.localSeed, 4);
		elapsed += (READ_BE_UINT16(_depthState + 26) + 1) * kTravelPointCycles[phase];
		waitDestruct(start, elapsed);
		advancePalette();
	} while (!_host.shouldQuit() && int16(_raster.countdown) >= 0);
	WRITE_BE_UINT16(_depthState + 22, 0);
}

bool PlanetScreen::runHyperspace() {
	bool fromMap = _fromMap;
	_fromMap = false;
	_emptyView = _destroyQueued = _planetActive = false;
	if (fromMap) _host.queueDraw(kRestore);
	if (!_state.mapPlanet || _state.mapPlanet == _state.currentPlanet) {
		_host.requestMap();
		return !_host.shouldQuit();
	}
	WRITE_BE_UINT16(_planetState + 20, 0);
	_state.currentPlanet = _state.mapPlanet;
	_panel.cursorYClamp = 50;
	_panel.updateButtons(0x20);
	_host.showRing(true);
	if (_host.shouldQuit()) return false;
	WRITE_BE_UINT16(_depthState, 123);
	_depthState[3] = 0xf0;
	memset(_renderer.screen + 18 * 160, 0, 128 * 160);
	_sound.startSpeech(0x1d034);
	debug(1, "cblood: hyperspace started");
	byte script[320];
	_resources.readResource(0x1a48a, script, sizeof(script));
	_resources.readResource(0x1a2ee, _rasterDelays, sizeof(_rasterDelays));
	PaletteSequence palette;
	if (!palette.build(script, sizeof(script), _rasterColors, sizeof(_rasterColors)))
		error("CBlood: invalid hyperspace palette script");
	for (uint i = 0; i < 2; ++i) {
		memset(_panel.digits + i * 6 + 2, 10, 3);
		_panel.digits[i * 6 + 5] = 0xff;
		Planet::drawDigits(_renderer.screen, _resources.digitGlyphs, _panel.digits + i * 6);
	}
	if (!(_panel.pointerButtonLatch & 1)) {
		_raster.step = 2;
		_paletteEpoch = _host.millis();
		_paletteFrames = 0;
		_paletteActive = true;
		WRITE_BE_UINT16(_depthState + 26, Planet::initPoints(_depthPoints, _state.localSeed));
		travelCountdown(0);
		_depthState[3] = 0;
		byte table[94];
		_resources.readResource(0x19bec, table, sizeof(table));
		uint circle = 0;
		uint32 start = _host.millis(), elapsed = 0;
		for (uint record = 32; record < sizeof(table) && !(table[record] & 0x80) && !_host.shouldQuit(); record += 5) {
			if (record + 5 > sizeof(table) || table[record] >= 4 || !table[record + 2] ||
			    table[record + 2] > table[record + 1] || circle + table[record + 2] > ARRAYSIZE(kTravelRingCycles))
				error("CBlood: invalid hyperspace pattern");
			advancePalette();
			_raster.step = Hyperspace::beginPattern(_depthState, table, table + record);
			bool more;
			do {
				Hyperspace::circle(_renderer.screen, _depthState);
				elapsed += kTravelRingCycles[circle++];
				waitDestruct(start, elapsed);
				more = Hyperspace::nextCircle(_depthState);
			} while (more && !_host.shouldQuit());
			if (_panel.pointerButtonLatch & 1) break;
		}
		if (!(_panel.pointerButtonLatch & 1) && !_host.shouldQuit()) travelCountdown(1);
	}
	debug(1, "cblood: hyperspace effects %s", (_panel.pointerButtonLatch & 1) ? "skipped" : "completed");
	advancePalette();
	_paletteActive = false;
	_renderer.clearRasterPalette();
	_renderer.splitPalette = false;
	if (_host.shouldQuit()) return false;
	if (!(_panel.pointerButtonLatch & 1)) {
		for (uint frame = 0; frame < 2 && !_host.shouldQuit(); ++frame)
			_host.waitFrame();
	}
	memset(_renderer.screen + 18 * 160, 0, 128 * 160);
	_sound.startSpeech(0x1d184);
	Planet::formatDigits(_panel.digits, byte(_state.currentPlanet));
	Planet::formatDigits(_panel.digits + 6, byte(_state.currentPlanet >> 8) & 127);
	_host.queueDraw(kDigits);
	WRITE_BE_UINT16(_depthState + 26, Planet::initPoints(_depthPoints, _state.localSeed));
	WRITE_BE_UINT32(_depthState + 18, 0x8000);
	uint32 phase = 0xff808000, start = _host.millis(), elapsed = 0;
	do {
		WRITE_BE_UINT32(_depthState + 22, phase);
		Planet::projectPoints(_renderer.screen, _depthPoints, _depthState, _state.localSeed);
		elapsed += (READ_BE_UINT16(_depthState + 26) + 1) * kTravelSweepCycles;
		waitDestruct(start, elapsed);
		phase += READ_BE_UINT32(_depthState + 18);
	} while (phase >= 0xff000000 && !_host.shouldQuit());
	WRITE_BE_UINT32(_depthState + 18, 0);
	WRITE_BE_UINT32(_depthState + 22, 0);
	if (_host.shouldQuit()) return false;
	_sound.startSpeech(0x1d016);
	_panel.pointerButton = _panel.pointerButtonLatch = 0;
	_planetState[24] &= 0x7f;
	WRITE_BE_UINT16(_planetState + 26, _state.currentPlanet);
	if (_state.resolvePlanet()) {
		_planetState[24] |= 0x80;
		_panel.updateButtons(0);
		_panel.cursorYClamp = 104;
		_emptyView = true;
		debug(1, "cblood: hyperspace arrived at a destroyed planet");
		return true;
	}
	Planet::initBuffer(_packedPlanet, _renderer.screen);
	revealArrival();
	_panel.updateButtons(0x1c0);
	_panel.pointerButton = _panel.pointerButtonLatch = 0;
	_panel.cursorYClamp = 109;
	WRITE_BE_UINT16(_planetState + 28, 40);
	Planet::curve(_planetState + 28);
	_host.waitForDraw();
	_renderPoint = _planetFrames = 0;
	_planetPacer.reset(_host.millis());
	_planetActive = true;
	debug(1, "cblood: hyperspace arrival complete %u,%u", byte(_state.currentPlanet), byte(_state.currentPlanet >> 8));
	return !_host.shouldQuit();
}

void PlanetScreen::revealArrival() {
	_panel.pointerButtonLatch = 0;
	_planetState[24] &= 0x7f;
	uint16 palette;
	Planet::terrain(_terrain, _planetState, _state.currentPlanet, _state.localSeed, palette,
		[this](int) { _host.pumpFrames(); });
	byte paletteSource[450];
	_resources.readResource(0x1aa32, paletteSource, sizeof(paletteSource));
	Planet::palettes(_planetColors, paletteSource, palette);
	_renderer.setPlanetPalette(_planetColors);
	_renderer.splitPalette = true;
	WRITE_BE_UINT16(_planetState + 30, 0);
	WRITE_BE_UINT16(_planetState + 28, 1);
	_planetPacer.reset(_host.millis());
	do {
		WRITE_BE_UINT16(_planetState + 28, READ_BE_UINT16(_planetState + 28) + 3);
		Planet::curve(_planetState + 28);
		uint total = 48 * (READ_BE_UINT16(_planetState + 28) + 1) * 4, done = 0;
		while (done < total && !_host.shouldQuit()) {
			uint count = MIN(_planetPacer.advance(_host.millis(), _sound.isPlaying()), total - done);
			Planet::renderRange(_packedPlanet, _terrain + 4, _planetState + 28, done, done + count, [](int, int, uint16) {});
			done += count;
			_host.pumpFrames();
			if (done < total) _host.delay(1);
		}
		_host.queueDraw(kPlanet);
		_host.waitForDraw();
		_planetState[31] -= 2;
	} while (READ_BE_UINT16(_planetState + 28) != 38 && !_host.shouldQuit());
	_panel.pointerButtonLatch = 0;
}
} // namespace CBlood
