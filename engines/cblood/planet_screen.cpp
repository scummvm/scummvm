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
#include "cblood/native_clock.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/stream.h"
#include "common/system.h"

namespace CBlood {
PlanetScreen::PlanetScreen(ScreenController &host, GameState &state, Resources &resources,
	Renderer &renderer, CockpitPanel &panel, Sound &sound)
	: Screen(host, state, resources, renderer, panel, sound),
	_destroyQueued(false), _emptyView(false), _paletteActive(false),
	_renderPoint(0), _planetFrames(0), _planetActive(false) {
	memset(_terrain, 0, sizeof(_terrain));
	memset(_packedPlanet, 0, sizeof(_packedPlanet));
}
void PlanetScreen::initData() {
	_atariDrawTiming = ConfMan.hasKey("original_atari_behavior") && ConfMan.getBool("original_atari_behavior");
	_resources.readResource(0x16ab8, _state.nativeSaveState, sizeof(_state.nativeSaveState));
	_raster = {_resources.readU16(0x1a2dc), _resources.readU16(0x1a2de), _resources.readU16(0x1a2e0), _resources.readU16(0x1a2e2)};
	_state.oorxxVisitScan = _resources.readU16(0x16d5e);
	_state.oorxxVisitOffset = _resources.readU16(0x16d60);
	_state.carriedAlienOffset = _resources.readU16(0x16b5a);
	_resources.readResource(0x1d242, _rasterColors, sizeof(_rasterColors));
	_state.destroyedCount = _resources.readU16(0x16b52);
	_state.destroyWriteOffset = _resources.readU16(0x16d5c);
	_resources.readResource(0x16c5c, _state.destroyedCoords, sizeof(_state.destroyedCoords));
	_resources.readResource(0x16d62, _state.visitedPlanets, sizeof(_state.visitedPlanets));
	_resources.readResource(0x18846, _upcomActions, sizeof(_upcomActions));
	_upcomDictionaryPhase = _resources.readU16(0x19008);
	_upcomDictionaryBase = _resources.readU16(0x1900a);
	_upcomMarkerShift = _resources.readU16(0x19540);
	_upcomSession.cursor = _resources.readU16(0x18fe6);
	_upcomMouthPhase = _resources.readU8(0x18f41);
	_upcomLastText = _resources.readU8(0x18f7f);
	for (uint i = 0; i < 16; ++i) _upcomPrimaryPalette[i] = _resources.readU16(0x18062 + i * 2);
	_resources.readResource(0x18082, _upcomAlternatePalette, sizeof(_upcomAlternatePalette));
	_resources.readResource(0x1ac36, _planetState, sizeof(_planetState));
	if (_state.protectionFailure) WRITE_BE_UINT32(_planetState + 20, 7);
	_resources.readResource(0x180a2, _planetColors, sizeof(_planetColors));
	_resources.readResource(0x1db46, _depthPoints, sizeof(_depthPoints));
	_resources.readResource(0x19df0, _depthState, sizeof(_depthState));
	_resources.readResource(0x1b832, _scan.colors, sizeof(_scan.colors));
	_resources.readResource(0x1b852, _scan.masks, sizeof(_scan.masks));
	_scan.colorStep = _resources.readU16(0x1b830);
	byte flight[62], records[256], masks[124], terrain[70], psg[12], variations[64];
	_resources.readResource(0x1c2c0, flight, sizeof(flight));
	_resources.readResource(0x1c2fe, records, sizeof(records));
	_resources.readResource(0x1c206, masks, sizeof(masks));
	_resources.readResource(0x1c72e, terrain, sizeof(terrain));
	_resources.readResource(0x17a7a, psg, sizeof(psg));
	_resources.readResource(0x1c6ee, variations, sizeof(variations));
	_flight.configure(flight, records, masks, terrain, psg, variations,
		_resources.readU16(0x1c6ec), _resources.readU16(0x1c9c6), _resources.readU8(0x17a78));
}
void PlanetScreen::setPlanet(uint16 coordinate) {
	_state.mapPlanet = coordinate;
	WRITE_BE_UINT16(_planetState, coordinate);
	_planetState[24] &= 0x7f;
	WRITE_BE_UINT16(_planetState + 26, coordinate);
}
bool PlanetScreen::writeSave(Common::WriteStream &stream) {
	byte workspace[NativeSave::kFileSize] = {};
	byte clock[NativeSave::kClockSize];
	memcpy(clock, _state.nativeSaveState + NativeSave::kClockOffset, sizeof(clock));
	NativeClock::encodeTime(_host.playTime() - _state.gameStartMillis, clock + 3);
	if (!_state.prepareNativeSave(workspace, _planetState + 24, clock, _panel.elapsedClock())) return false;
	return stream.write(workspace, sizeof(workspace)) == sizeof(workspace) && !stream.err();
}
bool PlanetScreen::checkLoadVisual(const byte *workspace) {
	const uint16 carried = READ_BE_UINT16(workspace + NativeSave::kRuntimeOffset + 0xa2);
	const bool ending = int16(carried) < 0;
	if (ending && !READ_BE_UINT16(workspace + NativeSave::kPackedOffset + 0xfe)) return true;
	if (!ending && (carried > 252 || (carried & 3))) return false;

	Common::Array<byte> file;
	if (_upcomVisualFile.empty() && (!_resources.loadFile("BLOOD_P", file, _host) || file.empty()))
		return false;
	const Common::Array<byte> &visual = file.empty() ? _upcomVisualFile : file;

	// Validate the command stream without drawing over the current game or advancing its RNG.
	Common::Array<byte> chunk(_upcomVisualChunk, sizeof(_upcomVisualChunk));
	memcpy(&chunk[0], workspace, NativeSave::kFileSize);
	UpcomVisual::Transfer transfer = {};
	if (ending) {
		byte tail[2];
		if (!_resources.readResourceChecked(0x363e8 + visual.size(), tail, sizeof(tail)) ||
				!UpcomVisual::selectEnding(&visual[0], visual.size(), tail, sizeof(tail), &chunk[0], chunk.size(), transfer) ||
				!UpcomVisual::initializeCommands(&chunk[0], chunk.size(), transfer)) return false;
	} else {
		uint16 palette[16];
		if (!UpcomVisual::select(&visual[0], visual.size(), carried, &chunk[0], chunk.size(), transfer) ||
				!UpcomVisual::prepareCarried(&chunk[0], chunk.size(), transfer, palette)) return false;
	}
	Common::Array<byte> screen(_renderer.screen, sizeof(_renderer.screen));
	Common::RandomSource random = _state.planetRandom;
	if (!UpcomVisual::runCommands(&chunk[0], chunk.size(), &screen[0], screen.size(), [](void *source) -> uint32 {
			return static_cast<Common::RandomSource *>(source)->getRandomNumber(0xffffff);
		}, &random)) return false;
	if (!file.empty()) _upcomVisualFile.swap(file);
	return true;
}

bool PlanetScreen::checkSave(const byte *workspace, bool upcom) {
	if (_state.dialogue.size() < 0x1830) return false;
	uint32 milliseconds;
	if (!NativeClock::decodeTime(workspace + NativeSave::kRuntimeOffset + NativeSave::kClockOffset + 3,
		milliseconds)) return false;
	const uint16 rewrite = READ_BE_UINT16(workspace + NativeSave::kRuntimeOffset + 0x3aa);
	if (int16(rewrite) >= 0 && (rewrite > 252 || (rewrite & 3))) return false;
	if (!upcom) return checkLoadVisual(workspace);
	const uint16 alien = READ_BE_UINT16(workspace + NativeSave::kRuntimeOffset + 0x9e);
	if (alien > 252 || (alien & 3)) return false;
	if (_upcomVisualFile.empty()) {
		Common::Array<byte> file;
		if (!_resources.loadFile("BLOOD_P", file, _host) || file.empty()) return false;
		_upcomVisualFile.swap(file);
	}
	return true;
}

bool PlanetScreen::readSavedState(Common::SeekableReadStream &stream) {
	byte workspace[NativeSave::kFileSize];
	if (stream.read(workspace, sizeof(workspace)) != sizeof(workspace) || stream.err()) return false;
	byte *icons = _upcomIconsReady ? _upcomIconWork : nullptr;
	if (_state.restoreNativeSave(workspace, sizeof(workspace), false, _planetState + 24,
		icons, sizeof(_upcomIconWork)) != NativeSave::kLoaded) return false;
	memcpy(_upcomVisualChunk, workspace, sizeof(workspace));
	_state.mapPlanet = _state.currentPlanet;
	if (!_state.restoreNativeClock(_host.playTime())) return false;
	_panel.restoreClockReply();
	return true;
}
bool PlanetScreen::open() {
	if (_reactivationQueued) {
		_reactivationQueued = false;
		startFlight(true);
		return !_host.shouldQuit();
	}
	if (_travelQueued) {
		_travelQueued = false;
		return runHyperspace();
	}
	_emptyView = _destroyQueued = false;
	const bool fromMap = _fromMap;
	_fromMap = false;
	if (fromMap) _host.queueDraw(kRestore);
	_panel.cursorYClamp = 50;
	_panel.updateButtons(0x1c0);
	if (fromMap) {
		_state.currentPlanet = _state.mapPlanet;
		_host.waitForDraw();
		Planet::formatDigits(_panel.digits, byte(_state.currentPlanet));
		Planet::formatDigits(_panel.digits + 6, byte(_state.currentPlanet >> 8) & 127);
		_host.queueDraw(kDigits);
		_planetState[24] &= 0x7f;
		WRITE_BE_UINT16(_planetState + 26, _state.currentPlanet);
		if (_state.resolvePlanet()) _planetState[24] |= 0x80;
		debug(1, "cblood: map planet view %u,%u, alien=%d", byte(_state.currentPlanet), byte(_state.currentPlanet >> 8), int16(_state.alienOffset));
	} else {
		_host.showRing(true);
	}
	if (_host.shouldQuit()) return false;
	memset(_renderer.screen + 18 * 160, 0, 128 * 160);
	_panel.revealFrame = 57;
	_panel.pointerButton = _panel.pointerButtonLatch = 0;
	WRITE_BE_UINT16(_depthState + 26, Planet::initPoints(_depthPoints, _state.localSeed));
	uint16 palette;
	Planet::terrain(_terrain, _planetState, _state.currentPlanet, _state.localSeed, palette,
		[this](int) { _host.pumpFrames(); });
	byte paletteSource[450];
	_resources.readResource(0x1aa32, paletteSource, sizeof(paletteSource));
	Planet::palettes(_planetColors, paletteSource, palette);
	_renderer.setPlanetPalette(_planetColors);
	_renderer.splitPalette = true;
	Planet::projectPoints(_renderer.screen, _depthPoints, _depthState, _state.localSeed);
	Planet::initBuffer(_packedPlanet, _renderer.screen);
	_sound.startSpeech(0x1d016);
	_panel.cursorYClamp = 109;
	_panel.pointerButton = _panel.pointerButtonLatch = 0;
	if (_planetState[24] & 0x80) {
		_panel.updateButtons(0);
		_panel.cursorYClamp = 104;
		_emptyView = true;
		_planetActive = false;
		debug(1, "cblood: destroyed planet view, awaiting click");
		return !_host.shouldQuit();
	}
	WRITE_BE_UINT16(_planetState + 28, 40);
	Planet::curve(_planetState + 28);
	_host.waitForDraw();
	_renderPoint = _planetFrames = 0;
	_planetPacer.reset(_host.millis());
	_planetActive = true;
	debug(1, "cblood: Exterior Vision started, Vision Space speech playing");
	return !_host.shouldQuit();
}
void PlanetScreen::update(uint32 now) {
	if (_flightStage != kNoFlight) {
		updateFlight(now);
		return;
	}
	if (_scanActive) {
		updateGeophoto(now);
		return;
	}
	if (!_planetActive) return;
	uint points = _planetPacer.advance(now, _sound.isPlaying());
	const uint count = 48 * (READ_BE_UINT16(_planetState + 28) + 1) * 4;
	if (!_atariDrawTiming && _planetFrames && (_panel.pointerButtonLatch & 2))
		points = count - _renderPoint;
	while (points && _planetActive) {
		uint part = MIN(points, count - _renderPoint);
		Planet::renderRange(_packedPlanet, _terrain + 4, _planetState + 28,
			_renderPoint, _renderPoint + part, [](int, int, uint16) {});
		_renderPoint += part;
		points -= part;
		if (_renderPoint != count) continue;
		_host.publishPlanet();
		_planetState[31] -= 2;
		_renderPoint = 0;
		++_planetFrames;
		debug(1, "cblood: planet render %u queued, next phase=%u", _planetFrames, _planetState[31]);
		if (_panel.pointerButtonLatch & 2) {
			_panel.pointerButtonLatch &= ~2;
			if (int16(READ_BE_UINT16(_planetState + 20)) < 0) {
				_planetActive = false;
				_destroyQueued = true;
			} else if (_panel.cursorX <= 170) {
				_planetActive = false;
				finishPlanetView();
			} else {
				const uint x = ((_panel.cursorX + 4) >> 1) & 255;
				const uint y = _panel.cursorY & 255;
				const uint32 control = 0x18826;
				if ((_panel.buttonMask & 0x40) && scanHit(0x1881e)) {
					_planetActive = false;
					_flightQueued = true;
				} else if ((_panel.buttonMask & 0x80) && x >= _resources.readU8(control) &&
				    x <= _resources.readU8(control + 1) && y >= _resources.readU8(control + 2) &&
				    y <= _resources.readU8(control + 3)) {
					_planetActive = false;
					_destroyQueued = true;
				} else if ((_panel.buttonMask & 0x100) && scanHit(0x1882e)) {
					_planetActive = false;
					_scanQueued = true;
				} else {
					_panel.pointerButtonLatch = 0;
				}
			}
		}
	}
}

void PlanetScreen::render() {
	Planet::blit(_renderer.screen, _packedPlanet);
	debug(1, "cblood: planet display %u, partial points=%u", _planetFrames, _renderPoint);
}

} // namespace CBlood
