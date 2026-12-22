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
#include "cblood/planar.h"
#include "cblood/screen_controller.h"
#include "common/debug.h"
#include "common/serializer.h"
#include "common/translation.h"
#include "gui/message.h"

namespace CBlood {

bool GalaxyMapScreen::loadMap() {
	if (!_resource.empty())
		return true;

	if (_resources.loadFile("BLOOD_K", _resource, _host) &&
			_resource.size() >= GalaxyMap::kImageOffset + GalaxyMap::kImageBytes)
		return true;

	_resource.clear();
	return false;
}

bool GalaxyMapScreen::open() {
	if (!loadMap()) {
		GUI::MessageDialog(_("Could not load BLOOD_K.")).runModal();
		_host.requestCockpit();
		return false;
	}

	_panel.hand.pressed = 0;
	_panel.updateButtons(controlBit(kHyperspace));
	_panel.revealFrame = CockpitPanel::kOorxxFullyVisible;
	_host.showRing(kPlanetRing);

	if (_host.options().originalTiming()) {
		drawStrips(true);
		setMapPalette();
	}

	queue(kBackground);
	_sound.startSpeech(Sound::kGalaxyMapActivated);

	if (_host.options().originalTiming()) {
		queue(kVertical, (byte)_state.mapPlanet);
		queue(kHorizontal, (byte)(_state.mapPlanet >> 8));
	}

	_panel.hand.rows = kMapHandRows;
	_panel.hand.maxY = kMapHandLimit;
	_host.waitForDraw();
	_keyboardReadout = false;
	_countdown = kKeyRepeatDelay;
	_paceRemainder = 0;
	resumeMap();
	debugC(1, kDebugNavigation, "cblood: galaxy map ready %u,%u",
			(byte)_state.mapPlanet, (byte)(_state.mapPlanet >> 8));

	return !_host.shouldQuit();
}

void GalaxyMapScreen::resumeMap() {
	_nextUpdate = _host.millis();
	_foreground = true;
	_host.enableKeymap("cblood-map", true);
}

void GalaxyMapScreen::close() {
	_foreground = false;
	_host.enableKeymap("cblood-map", false);
	_panel.hand.rows = _panel.hand.maxY = kCockpitLimit;
	_renderer.splitPalette = false;
	_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
	_host.resyncFrame();
}

void GalaxyMapScreen::queue(MapDraw draw, uint value) {
	if (_foreground) {
		while (_host.hasPendingDraw() && !_host.shouldQuit())
			sync();
	} else {
		_host.waitForDraw();
	}

	_draw = draw;
	_value = value;
	_host.queueDraw(kMap);
}

void GalaxyMapScreen::drawStrips(bool animate) {
	auto publish = [this](uint offset, uint columns, uint frame) {
		_stripOffset = offset;
		_stripColumns = columns;
		queue(kStrip, frame);
	};

	if (!Planar::drawStrips(_host, _resources, _renderer.screen, Resources::kMapStrips, animate, publish))
		error("CBlood: invalid map strip");
}

void GalaxyMapScreen::render() {
	if (_draw == kBackground && !_host.options().originalTiming()) {
		drawStrips(false);
		drawMap(kBackground, 0);
		drawMap(kVertical, (byte)_state.mapPlanet);
		drawMap(kHorizontal, (byte)(_state.mapPlanet >> 8));
		return;
	}

	drawMap(_draw, _value);
}

void GalaxyMapScreen::setMapPalette() {
	uint16 colors[16];

	for (int i = 0; i < 16; ++i)
		colors[i] = _resources.readU16(Atari::kMapPalette + i * sizeof(uint16));

	_renderer.splitPalette = false;
	_renderer.setPalette(colors);
}

void GalaxyMapScreen::drawMap(MapDraw job, uint value) {
	byte *screen = _renderer.screen;
	const byte *backing = &_resource[GalaxyMap::kImageOffset];

	switch (job) {
	case kStrip: {
		byte pattern[Planar::kStripBytes];
		_resources.readStripPattern(value, pattern);

		if (!Planar::drawStrip(screen, _stripOffset, _stripColumns, pattern))
			error("CBlood: invalid map strip");

		break;
	}
	case kBackground:
		memcpy(screen + GalaxyMap::kImageTop, backing, GalaxyMap::kImageBytes);

		if (!_host.options().originalTiming())
			setMapPalette();

		break;
	case kVertical:
	case kHorizontal: {
		if (job == kVertical)
			_markers.vertical(screen, backing, value, true);
		else
			_markers.horizontal(screen, backing, value, true);

		_panel.drawCoordinates(CockpitPanel::kMapTarget);
		break;
	}
	case kReadout:
		_panel.drawCoordinates(CockpitPanel::kMapPointer);
		break;
	}
}

void GalaxyMapScreen::sync(bool wait) {
	// Measured blocking-gate cadence; outer-control polling keeps its shorter mean.
	const uint32 kPollCycles = 57348;
	const uint32 cycles = wait ? Atari::kFrameCycles : kPollCycles;
	_paceRemainder += cycles * 1000;
	_nextUpdate += _paceRemainder / Atari::kClockHz;
	_paceRemainder %= Atari::kClockHz;

	while (!_host.shouldQuit() && (int32)(_nextUpdate - _host.millis()) > 0) {
		_host.pumpFrames();
		_host.delay(1);
	}

	_host.pollInput();
	_host.drawHandFrame();
	--_countdown;
}

void GalaxyMapScreen::change(const GalaxyMap::Selection &selection) {
	if (selection.axis == GalaxyMap::kNoReadout)
		return;

	_state.mapPlanet = GalaxyMap::selected(_state.mapPlanet, selection);

	if (selection.axis == GalaxyMap::kXAxis || selection.axis == GalaxyMap::kYAxis) {
		bool xAxis = selection.axis == GalaxyMap::kXAxis;
		uint value = xAxis ? selection.x : selection.y;
		_panel.setCoordinate(CockpitPanel::kMapTarget, xAxis ? CockpitPanel::kX : CockpitPanel::kY, (byte)value);

		MapDraw marker = xAxis ? kVertical : kHorizontal;

		// Native axis setters replace the pending coordinate readout.
		if (_foreground && _host.hasPendingDraw()) {
			_draw = marker;
			_value = value;
		} else {
			queue(marker, value);
		}

		sync();
		debugC(1, kDebugNavigation, "cblood: map selection %u,%u",
				(byte)_state.mapPlanet, (byte)(_state.mapPlanet >> 8));
	}

	sync();
	_panel.setCoordinates(CockpitPanel::kMapPointer, (byte)selection.x | ((uint16)(byte)selection.y << 8));
	queue(kReadout);
}

void GalaxyMapScreen::requestTravel() {
	if (!_state.mapPlanet || _state.mapPlanet == _state.currentPlanet) {
		while (_host.hasPendingDraw() && !_host.shouldQuit())
			sync();

		_host.queueDraw(kRestore);
		_host.requestMap();
		return;
	}

	_host.requestHyperspace();
}

GalaxyMapScreen::MapControl GalaxyMapScreen::controlAtHand() const {
	const uint kLaunchExtension = 4;
	byte controls[kControlCount][8];
	_resources.readResource(Atari::kMapControls, &controls[0][0], sizeof(controls));

	for (uint i = 0; i < kControlCount; ++i) {
		const uint extraRows = i == kLaunch && !_host.options().originalHitboxes() ? kLaunchExtension : 0;
		if (hitControl(controls[i], _panel.hand.x, _panel.hand.y, extraRows))
			return static_cast<MapControl>(i);
	}

	return kOutside;
}

void GalaxyMapScreen::updatePointer() {
	sync();
	_panel.hand.pressed = 0;

	if (_panel.hand.x != _pointerX || _panel.hand.y != _pointerY || _panel.hand.held)
		_keyboardReadout = false;

	if (_keyboardReadout)
		sync();
	else if (controlAtHand() == kChart)
		change(GalaxyMap::pointer(_state.mapPlanet, _panel.hand.x, (byte)_panel.hand.y, _panel.hand.held));
}

void GalaxyMapScreen::updateKeyboard() {
	if (_countdown >= 0)
		return;

	const GalaxyMap::Selection selection =
			GalaxyMap::keyboard(_state.mapPlanet, _host.keyAction(), _state.handMotion.gate);

	if (selection.axis != GalaxyMap::kNoReadout) {
		change(selection);
		_keyboardReadout = true;
		_pointerX = _panel.hand.x;
		_pointerY = _panel.hand.y;
	}

	_countdown = kKeyRepeatDelay;
}

void GalaxyMapScreen::handleInput() {
	if (!_foreground || _host.shouldQuit())
		return;

	switch (controlAtHand()) {
	case kChart:
		updatePointer();
		break;

	case kLaunch:
		if (_panel.hand.consumeClick(kHandRight)) {
			_host.requestMapPlanet();
			return;
		}

		if (_panel.hand.consumeClick(kHandLeft)) {
			requestTravel();
			return;
		}

		sync(false);
		break;

	case kCancel:
		if (_panel.hand.consumeClick(kHandLeft)) {
			_host.requestCockpit();
			debugC(1, kDebugNavigation, "cblood: galaxy map cancelled");
			return;
		}

		sync(false);
		break;

	case kOutside:
		_panel.hand.pressed = 0;
		sync();
		break;

	default:
		sync();
		break;
	}

	updateKeyboard();
}

void GalaxyMapScreen::syncMap(Common::Serializer &s) {
	s.syncAsUint16BE(_markers.mask);
	s.syncAsUint16BE(_markers.column);
	s.syncAsUint16BE(_markers.row);
	s.syncAsByte(_keyboardReadout);
	s.syncAsUint16BE(_pointerX);
	s.syncAsUint16BE(_pointerY);
	s.syncAsSint16BE(_countdown);
	s.syncAsUint32BE(_paceRemainder);
	s.syncAsByte(_draw);
	s.syncAsUint16BE(_value);

	if (s.isLoading()) {
		_panel.hand.rows = kMapHandRows;
		_panel.hand.maxY = kMapHandLimit;
		_markers.column &= 0x78;
		_markers.row = MIN<uint16>(_markers.row / Planar::kPitch, GalaxyMap::kLastRow) * Planar::kPitch;

		if (_draw != kHorizontal && _draw != kVertical)
			_draw = kReadout;

		_value &= _draw == kHorizontal ? 127 : 255;
	}
}

} // namespace CBlood
