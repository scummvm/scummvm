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
#include "cblood/native_clock.h"
#include "cblood/native_save.h"
#include "cblood/screen_controller.h"
#include "common/debug.h"
#include "common/memstream.h"
#include "common/serializer.h"
#include "common/stream.h"
#include "common/system.h"

namespace CBlood {

PlanetScreen::PlanetScreen(ScreenController &host, GameState &state, Resources &resources, Renderer &renderer,
		CockpitPanel &panel, Sound &sound)
	: Screen(host, state, resources, renderer, panel, sound),
	  _options(host.options()),
	  _scene(*this),
	  _blast(*this, _scene),
	  _geophoto(*this, _scene, _options),
	  _travel(*this, _scene),
	  _window(*this, _options),
	  _pilot(*this, _window, _options),
	  _upcom(*this, _window, _options),
	  _landing(*this, _window, _upcom, _pilot.model()) {}

void PlanetScreen::initData() {
	_resources.readResource(Atari::kRuntime, _state.nativeSaveState, sizeof(_state.nativeSaveState));
	NativeSave::syncRuntime(_state, NativeSave::kInitialize);
	_state.localSeed = _resources.readU32(Atari::kPlanetSeed);

	_resources.readResource(Atari::kPlanetState, _scene.data, sizeof(_scene.data));
	if (_state.protectionFailure)
		WRITE_BE_UINT32(_scene.data + Planet::kScanCountdown, Planet::kInitialCountdown);

	_scene.initData();
	_geophoto.initData();
	_upcom.initUpcomData();
	_pilot.initData();
}

void PlanetScreen::setPlanet(uint16 coordinate) {
	_state.mapPlanet = coordinate;
	WRITE_BE_UINT16(_scene.data + Planet::kMapPosition, coordinate);
	Planet::select(_scene.data, coordinate);
}

bool PlanetScreen::open() {
	const Entry entry = _entry;
	_entry = kViewFromCockpit;
	_scene.view = Planet::kInactive;
	_scene.action = Planet::kNoAction;

	if (entry == kReactivateFlight) {
		_pilot.startFlight(READ_BE_UINT32(_scene.data + Planet::kSelection), true);
		return !_host.shouldQuit();
	}

	if (entry == kMapJump)
		return _travel.runHyperspace();

	const bool fromMap = entry == kViewFromMap;

	if (fromMap)
		_host.queueDraw(kRestore);

	_panel.hand.maxY = kTransitionLimit;
	_panel.updateButtons(kPlanetButtons);

	if (fromMap) {
		_state.currentPlanet = _state.mapPlanet;
		_host.waitForDraw();
		_panel.setCoordinates(CockpitPanel::kLocation, _state.currentPlanet);
		_host.queueDraw(kDigits);
		Planet::resolve(_scene.data, _state);

		debugC(1, kDebugNavigation, "cblood: map planet view %u,%u, alien=%d", (byte)_state.currentPlanet,
				(byte)(_state.currentPlanet >> 8), (int16)_state.alienOffset);
	} else {
		_host.showRing(kPlanetRing);
	}

	if (_host.shouldQuit())
		return false;

	Planet::clearViewport(_renderer.screen);
	_panel.revealFrame = CockpitPanel::kOorxxFullyVisible;
	_panel.hand.held = _panel.hand.pressed = 0;
	_scene.initDepthPoints();

	_scene.generateSurface();

	Planet::projectPoints(_renderer.screen, _scene.depthPoints, _scene.depthState, _state.localSeed);
	Planet::initBuffer(_scene.packed, _renderer.screen);

	_sound.startSpeech(Sound::kVisionSpaceActivated);
	_panel.hand.maxY = kCockpitLimit;
	_panel.hand.held = _panel.hand.pressed = 0;

	if (_scene.data[Planet::kSelection] & Planet::kDestroyed) {
		_panel.updateButtons(kNoButtons);
		_panel.hand.maxY = kEmptyViewLimit;
		_scene.view = Planet::kEmpty;
		debugC(1, kDebugNavigation, "cblood: destroyed planet view, awaiting click");

		return !_host.shouldQuit();
	}

	_scene.startRotation();
	debugC(1, kDebugNavigation, "cblood: Exterior Vision started, Vision Space speech playing");

	return !_host.shouldQuit();
}

void PlanetScreen::finishPlanetView() {
	if (_scene.view == Planet::kEmpty)
		_panel.revealFrame = 0;

	_panel.hand.pressed = 0;

	if (!_panel.revealFrame) {
		byte descriptor[16];
		_resources.readResource(Atari::kReturnPatch, descriptor, sizeof(descriptor));

		uint32 source = READ_BE_UINT32(descriptor) - Atari::kBloodMBase;
		uint32 destination = READ_BE_UINT32(descriptor + 4) - Atari::kBackupBase + Planar::kWindowTop;
		const uint bytes = (READ_BE_UINT16(descriptor + 8) + 1) * Planar::kGroupBytes;
		const uint rows = READ_BE_UINT16(descriptor + 10) + 1;
		const int sourceStride = (int)bytes + READ_BE_INT16(descriptor + 12);
		const int destStride = (int)bytes + READ_BE_INT16(descriptor + 14);

		for (uint row = 0; row < rows; ++row) {
			if (source > _resources.bloodM.size() || bytes > _resources.bloodM.size() - source ||
					destination > sizeof(_renderer.backup) || bytes > sizeof(_renderer.backup) - destination)
				error("CBlood: invalid cockpit return patch");
			memcpy(_renderer.backup + destination, &_resources.bloodM[source], bytes);
			source += sourceStride;
			destination += destStride;
		}
	}

	_scene.view = Planet::kInactive;
	_host.requestCockpit();
}

void PlanetScreen::close() {
	if (inMission()) {
		_host.enableKeymap("cblood-flight", false);
		_host.enableKeymap("cblood", true);
		_panel.hand.active = true;
		_panel.handCountersEnabled = true;
		_panel.hand.maxY = kCockpitLimit;
	}

	_pilot.close();
	_landing.close();
	_upcom.close();
	_scene.view = Planet::kInactive;
	_scene.action = Planet::kNoAction;
	_scene.paletteActive = false;

	if (_renderer.rasterActive)
		_renderer.clearRasterPalette();
}

void PlanetScreen::handleInput() {
	if (inMission())
		return;

	const Planet::Action action = _scene.action;
	_scene.action = Planet::kNoAction;

	switch (action) {
	case Planet::kLaunch:
		_pilot.startFlight(READ_BE_UINT32(_scene.data + Planet::kSelection), false);
		break;
	case Planet::kStartScan:
		_geophoto.startGeophoto();
		break;
	case Planet::kEndScan:
		_geophoto.exitGeophoto();
		break;
	case Planet::kDestroy:
		_host.waitForDraw();
		if (!_host.shouldQuit())
			_blast.runDestruction();
		break;
	case Planet::kNoAction:
		if (_scene.view == Planet::kEmpty && (_panel.hand.pressed & kHandLeft))
			finishPlanetView();
		break;
	}
}

void PlanetScreen::handleEvent(const Common::Event &event) {
	if (inMission())
		_pilot.flightEvent(event);
}

void PlanetScreen::update(uint32 now) {
	if (_pilot.active()) {
		if (_pilot.updateFlight(now))
			_landing.beginContact();
		return;
	}

	if (_landing.active()) {
		_landing.update();
		return;
	}

	if (_upcom.active()) {
		_upcom.update();
		return;
	}

	if (_scene.view == Planet::kScanning) {
		_geophoto.updateGeophoto(now);
		return;
	}

	if (_scene.view != Planet::kRotating)
		return;

	uint points = _scene.pacer.advance(now, _sound.isPlaying());
	const uint count = Planet::pointCount(_scene.data + Planet::kCurve);

	if (!_options.originalTiming() && _scene.frames && (_panel.hand.pressed & kHandLeft))
		points = count - _scene.renderPoint;

	while (points && _scene.view == Planet::kRotating) {
		uint part = MIN(points, count - _scene.renderPoint);
		Planet::drawSurface(_scene.packed, _scene.terrain, _scene.data, _scene.renderPoint, part);
		_scene.renderPoint += part;
		points -= part;

		if (_scene.renderPoint != count)
			continue;

		_host.publishPlanet();
		Planet::rotate(_scene.data);
		_scene.renderPoint = 0;
		++_scene.frames;
		debugC(1, kDebugNavigation, "cblood: planet render %u queued, next phase=%u",
				_scene.frames, _scene.data[Planet::kPhaseByte]);

		if (!(_panel.hand.pressed & kHandLeft))
			continue;

		_panel.hand.pressed &= ~kHandLeft;

		if (READ_BE_INT16(_scene.data + Planet::kScanCountdown) < 0) {
			_scene.action = Planet::kDestroy;
		} else if (_panel.hand.x <= 170) {
			_scene.view = Planet::kInactive;
			finishPlanetView();
			return;
		} else if (_panel.hit(kOorxxLanding)) {
			_scene.action = Planet::kLaunch;
		} else if (_panel.hit(kDestroyPlanet)) {
			_scene.action = Planet::kDestroy;
		} else if (_panel.hit(kGeophoto)) {
			_scene.action = Planet::kStartScan;
		} else {
			_panel.hand.pressed = 0;
			continue;
		}

		_scene.view = Planet::kInactive;
	}
}

bool PlanetScreen::drawWindow(DrawJob job) {
	switch (job) {
	case kFlightBackup:
		_window.backupFlightBackground();
		return true;
	case kFlightRestore:
		_window.restoreFlightBackground();
		return true;
	case kUpcomOption:
		_upcom.toggleScriptOption();
		return true;
	default:
		return _upcom.draw(job);
	}
}

void PlanetScreen::render() {
	Planet::blit(_renderer.screen, _scene.packed);
	debugC(1, kDebugNavigation, "cblood: planet display %u, partial points=%u", _scene.frames, _scene.renderPoint);
}

bool PlanetScreen::writeSave(Common::WriteStream &stream) {
	byte workspace[NativeSave::kFileSize] = {};
	byte clock[NativeSave::kClockSize];
	memcpy(clock, _state.nativeSaveState + NativeSave::kClockOffset, sizeof(clock));
	NativeClock::encodeTime(_host.millis() - _state.gameStartMillis, clock + NativeClock::kTime);

	if (!_state.prepareNativeSave(workspace, _scene.data + Planet::kSelection, clock, _panel.clock.elapsed()))
		return false;

	Common::MemoryWriteStream flight(workspace + NativeSave::kFlightOffset,
			sizeof(workspace) - NativeSave::kFlightOffset);
	Common::Serializer serializer(nullptr, &flight);
	_pilot.syncFlightState(serializer);
	if (flight.err())
		return false;

	return stream.write(workspace, sizeof(workspace)) == sizeof(workspace) && !stream.err();
}

bool PlanetScreen::readSavedState(Common::SeekableReadStream &stream) {
	byte workspace[NativeSave::kFileSize];

	if (stream.read(workspace, sizeof(workspace)) != sizeof(workspace) || stream.err())
		return false;

	if (_state.restoreNativeSave(workspace, sizeof(workspace), false,
				_scene.data + Planet::kSelection) != NativeSave::kLoaded)
		return false;

	_pilot.initData();
	Common::MemoryReadStream flight(workspace + NativeSave::kFlightOffset,
			sizeof(workspace) - NativeSave::kFlightOffset);
	Common::Serializer serializer(&flight, nullptr);
	_pilot.syncFlightState(serializer);

	_upcom.restoreAssets(workspace);
	_state.mapPlanet = _state.currentPlanet;

	if (!_state.restoreNativeClock(_host.millis()))
		return false;

	_panel.clock.restoreReply();
	_state.handMotion.refresh(_panel.clock.elapsed(), _state.bloodDeadline, _state.forceHandTremor);
	return true;
}

bool PlanetScreen::finishLoadedGame() {
	_panel.setCoordinates(CockpitPanel::kMapTarget, _state.mapPlanet);
	_panel.setCoordinates(CockpitPanel::kLocation, _state.currentPlanet);
	_host.queueDraw(kDigits);
	Planet::resolve(_scene.data, _state);

	_host.queueDraw(kUpcomChamberClear);
	_host.queueDraw(kLoadRestore);
	_panel.revealFrame = 0;
	_host.restartReveal();

	return _upcom.restorePassenger();
}

bool PlanetScreen::checkSave(const byte *workspace, bool upcom) {
	if (_state.dialogue.size() < Dialogue::kRaceTable)
		return false;

	const NativeSave::Runtime runtime(workspace + NativeSave::kRuntimeOffset);
	if (!runtime.valid())
		return false;

	if (!upcom)
		return _upcom.checkLoadVisual(workspace);

	if ((int16)runtime.word(NativeSave::kAlien) < 0)
		return false;

	return _upcom.loadVisualFile();
}

void PlanetScreen::resetForLoad() {
	_sound.stopTitleMusic();
	_sound.resetFlightPsg();
	_entry = kViewFromCockpit;
	_upcom.resetForLoad();
	_renderer.splitPalette = false;

	for (uint i = 0; i < 16; ++i)
		_renderer.palettes[Planar::kCockpit][i] = _resources.readU16(Atari::kCockpitPalette + i * 2);

	_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
}

void PlanetScreen::syncView(Common::Serializer &s, bool map) {
	s.syncBytes(_renderer.backup + Planar::kWindowTop, Planar::kBackupBytes);

	for (uint16 &color : _renderer.palettes[Planar::kCockpit])
		s.syncAsUint16BE(color);

	for (uint16 &color : _renderer.currentPalette)
		s.syncAsUint16BE(color);

	s.syncAsByte(_renderer.splitPalette);
	s.syncAsUint16BE(_scene.raster.toggle);
	s.syncBytes(_scene.data, sizeof(_scene.data));
	s.syncBytes(_scene.depthState, sizeof(_scene.depthState));
	s.syncBytes(_scene.depthPoints, sizeof(_scene.depthPoints));
	s.syncAsUint16BE(_geophoto.colorStep());
	_upcom.syncIcons(s);

	if (s.isLoading())
		_renderer.setPalette(_renderer.currentPalette);

	if (map)
		return;

	bool emptyView = _scene.view == Planet::kEmpty;
	s.syncAsByte(emptyView);
	s.syncBytes(_scene.colors, sizeof(_scene.colors));
	s.syncBytes(_scene.terrain, sizeof(_scene.terrain));
	s.syncBytes(_scene.packed, sizeof(_scene.packed));
	s.syncAsUint32BE(_scene.frames);
	s.syncAsUint32BE(_scene.renderPoint);
	s.syncAsUint16BE(_scene.pacer.credit);

	if (s.isLoading()) {
		_panel.hand.maxY = emptyView ? kEmptyViewLimit : kCockpitLimit;
		_scene.view = emptyView ? Planet::kEmpty : Planet::kRotating;
		_scene.pacer.lastMillis = _host.millis();

		if (_renderer.splitPalette)
			_renderer.setPlanetPalette(_scene.colors);
	}
}

} // namespace CBlood
