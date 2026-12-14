/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#include "cblood/screen_controller.h"
#include "common/crc.h"
#include "common/memstream.h"
#include "common/serializer.h"

namespace CBlood {

// The native block starts at offset 0x18. Older ScummVM saves leave this prefix zeroed.
static const uint32 kUpcomSave = MKTAG('U', 'P', 'C', '1');
static const uint32 kPlanetSave = MKTAG('P', 'L', 'N', '1');
static const uint32 kMapSave = MKTAG('M', 'A', 'P', '1');

bool PlanetScreen::canSaveUpcom() const {
	return _flightStage == kUpcomOwner && !_upcomDispatching &&
		(_upcomSubmitStage == kUpcomSubmitIdle || _upcomSubmitStage == kUpcomSubmitDone);
}

bool ScreenController::canSave() const {
	if (!canLoad() || _nextScreen || _ending) return false;
	if (_active == &_cockpit || _active == &_map) return true;
	if (_active != &_planet) return false;
	if (_planet.canSaveView()) return true;
	return _planet.canSaveUpcom() && (_pending == kNoJob || _pending == kUpcomMouth);
}

void ScreenController::syncScreen(Common::Serializer &s, uint32 tag) {
	_planet.syncWorld(s);
	if (tag == kUpcomSave) {
		if (s.isLoading()) _panel.cursorYClamp = 89;
		_planet.syncUpcom(s);
	} else {
		_planet.syncView(s, tag == kMapSave);
		if (tag == kMapSave) _map.syncMap(s);
		bool pending = _pending == (tag == kMapSave ? kMap : kPlanet);
		s.syncAsByte(pending);
		if (s.isLoading() && pending) _pending = tag == kMapSave ? kMap : kPlanet;
	}
	_panel.syncPanel(s);
}

bool ScreenController::writeSave(Common::WriteStream &stream) {
	if (_active == &_cockpit) return _planet.writeSave(stream);
	const uint32 tag = _active == &_map ? kMapSave : _planet.canSaveView() ? kPlanetSave : kUpcomSave;
	Common::MemoryWriteStreamDynamic data(DisposeAfterUse::YES);
	if (!_planet.writeSave(data)) return false;
	Common::Serializer serializer(nullptr, &data);
	syncScreen(serializer, tag);
	byte *bytes = data.getData();
	WRITE_BE_UINT32(bytes, tag);
	WRITE_BE_UINT32(bytes + 4, data.size());
	WRITE_BE_UINT32(bytes + 8, Common::CRC32().crcFast(bytes + 12, data.size() - 12));
	return stream.write(bytes, data.size()) == data.size() && !stream.err();
}

class SizeStream : public Common::WriteStream {
public:
	uint32 write(const void *, uint32 length) override { _size += length; return length; }
	int64 pos() const override { return _size; }
private:
	uint32 _size = 0;
};

bool ScreenController::readSave(Common::SeekableReadStream &stream) {
	Common::Array<byte> bytes;
	bytes.resize(NativeSave::kFileSize);
	if (stream.read(bytes.data(), bytes.size()) != bytes.size() || stream.err()) return false;
	const uint32 tag = READ_BE_UINT32(bytes.data());
	if (tag && tag != kUpcomSave && tag != kPlanetSave && tag != kMapSave) return false;
	if (tag) {
		SizeStream counter;
		Common::Serializer size(nullptr, &counter);
		syncScreen(size, tag);
		if (READ_BE_UINT32(bytes.data() + 4) != bytes.size() + size.bytesSynced()) return false;
		bytes.resize(bytes.size() + size.bytesSynced());
		if (stream.read(bytes.data() + NativeSave::kFileSize, size.bytesSynced()) != size.bytesSynced() ||
				stream.err() || READ_BE_UINT32(bytes.data() + 8) != Common::CRC32().crcFast(bytes.data() + 12, bytes.size() - 12))
			return false;
	}
	_loading = true;
	const bool valid = _planet.checkSave(bytes.data(), tag == kUpcomSave) &&
		(tag != kMapSave || _map.loadMap());
	_loading = false;
	// The menu can run inside a draw wait. Unwind that screen before replacing its state.
	if (valid) _loadData.swap(bytes);
	return valid;
}

bool ScreenController::finishLoad() {
	if (_loadData.empty()) return true;
	_loading = true;
	Common::Array<byte> bytes;
	bytes.swap(_loadData);
	Common::MemoryReadStream data(bytes.data(), bytes.size());
	if (_active) _active->close();
	_active = _nextScreen = nullptr;
	_ending = false;
	_pending = kNoJob;
	clearKey();
	_panel.resetForLoad();
	_planet.resetForLoad();
	resyncFrame();
	bool ok = _planet.readSavedState(data);
	if (ok && bytes.size() > NativeSave::kFileSize) {
		Common::Serializer serializer(&data, nullptr);
		const uint32 tag = READ_BE_UINT32(bytes.data());
		syncScreen(serializer, tag);
		if (tag == kUpcomSave) _planet.resumeUpcom();
		if (tag == kMapSave) _map.resumeMap();
		_active = &_planet;
		if (tag == kMapSave) _active = &_map;
	} else if (ok) {
		_active = &_cockpit;
		ok = _planet.finishLoadedGame();
		waitForDraw();
	}
	_panel.handActive = true;
	_panel.updateHand();
	_panel.drawHand();
	_renderer.present();
	_loading = false;
	return ok;
}

void CockpitPanel::resetForLoad() {
	resetClock();
	handActive = _fixedHand = false;
	handCountersEnabled = true;
	handFlags = pointerButton = pointerButtonLatch = 0;
	handAnimation = _mouseYFraction = 0;
	cursorYClamp = handRows = 109;
	cursorY = MIN(cursorY, cursorYClamp);
	memcpy(_renderer.screen, _renderer.cockpit, sizeof(_renderer.cockpit));
	buttonMask = 4;
	for (int i = 0; i < 10; ++i)
		if (!(buttonMask & (1 << i))) draw(kCover, i);
}

void PlanetScreen::resetForLoad() {
	_sound.stopTitleMusic();
	_sound.resetFlightPsg();
	_travelQueued = _reactivationQueued = _fromMap = false;
	_upcomDispatching = _upcomOwnerWaitingMouth = _replyShowsOorxx = false;
	_upcomSubmitStage = kUpcomSubmitIdle;
	_scrollDirection = 0;
	_renderer.splitPalette = false;
	for (uint i = 0; i < 16; ++i)
		_renderer.palettes[2][i] = _resources.readU16(0x17fc2 + i * 2);
	_renderer.setPalette(_renderer.palettes[2]);
}

void CockpitPanel::syncPanel(Common::Serializer &s) {
	s.syncAsUint16BE(cursorX);
	s.syncAsUint16BE(cursorY);
	s.syncAsUint16BE(buttonMask);
	s.syncAsUint16BE(revealFrame);
	s.syncAsUint16BE(frameWait);
	s.syncAsUint16BE(upcomReplyCounter);
	s.syncAsUint16BE(shownClock);
	s.syncAsSint16BE(clockPollTicks);
	s.syncBytes(digits, sizeof(digits));
	if (s.isSaving()) {
		// Save the background under the pointer without changing the displayed frame.
		Common::Array<byte> pixels(_renderer.screen, sizeof(_renderer.screen));
		Startup::restoreHand(pixels.data(), savedHand, oldHandDest, oldHandHeight);
		s.syncBytes(pixels.data(), pixels.size());
	} else {
		s.syncBytes(_renderer.screen, sizeof(_renderer.screen));
		cursorX = MIN(cursorX, 288);
		cursorY = MIN(cursorY, cursorYClamp);
	}
}

void PlanetScreen::syncWorld(Common::Serializer &s) {
	s.syncAsByte(_state.language);
	s.syncAsUint16BE(_state.mapPlanet);
	s.syncAsUint32BE(_state.localSeed);
	uint32 seed = _state.planetRandom.getSeed();
	s.syncAsUint32BE(seed);
	if (s.isLoading()) _state.planetRandom.setSeed(seed);
	s.syncBytes(_state.dialogue.data(), _state.dialogue.size());
}

void PlanetScreen::syncView(Common::Serializer &s, bool map) {
	s.syncBytes(_renderer.backup + 0x960, 21600);
	for (uint16 &color : _renderer.palettes[2]) s.syncAsUint16BE(color);
	for (uint16 &color : _renderer.currentPalette) s.syncAsUint16BE(color);
	s.syncAsByte(_renderer.splitPalette);
	s.syncAsUint16BE(_raster.toggle);
	s.syncBytes(_planetState, sizeof(_planetState));
	s.syncBytes(_depthState, sizeof(_depthState));
	s.syncBytes(_depthPoints, sizeof(_depthPoints));
	s.syncAsUint16BE(_scan.colorStep);
	s.syncBytes(_upcomIconWork, sizeof(_upcomIconWork));
	s.syncAsByte(_upcomIconsReady);
	if (s.isLoading()) _renderer.setPalette(_renderer.currentPalette);
	if (map) return;

	s.syncAsByte(_emptyView);
	s.syncBytes(_planetColors, sizeof(_planetColors));
	s.syncBytes(_terrain, sizeof(_terrain));
	s.syncBytes(_packedPlanet, sizeof(_packedPlanet));
	s.syncAsUint32BE(_planetFrames);
	s.syncAsUint32BE(_renderPoint);
	s.syncAsUint16BE(_planetPacer.credit);
	if (s.isLoading()) {
		_panel.cursorYClamp = _emptyView ? 104 : 109;
		_planetActive = !_emptyView;
		_planetPacer.lastMillis = _host.millis();
		if (_renderer.splitPalette) _renderer.setPlanetPalette(_planetColors);
	}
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
		_panel.handRows = 38;
		_panel.cursorYClamp = 188;
		_markers.column &= 0x78;
		_markers.row = MIN<uint16>(_markers.row / 160, 127) * 160;
		if (_draw != kHorizontal && _draw != kVertical) _draw = kReadout;
		_value &= _draw == kHorizontal ? 127 : 255;
	}
}

void PlanetScreen::syncUpcom(Common::Serializer &s) {
	s.syncBytes(_upcomSession.context, sizeof(_upcomSession.context));
	s.syncBytes(_upcomSession.saved, sizeof(_upcomSession.saved));
	s.syncBytes(_upcomSession.text, sizeof(_upcomSession.text));
	s.syncBytes(_upcomSession.workspace, sizeof(_upcomSession.workspace));
	s.syncAsUint16BE(_upcomSession.cursor);
	s.syncBytes(_upcomIconWork, sizeof(_upcomIconWork));
	s.syncAsUint16BE(_upcomDictionaryBase);
	s.syncAsUint16BE(_upcomDictionaryPhase);
	s.syncAsSint32BE(_upcomMarkerDestination);
	s.syncAsUint16BE(_upcomMarkerShift);
	s.syncAsSint32BE(_upcomCursorDestination);
	s.syncBytes(_upcomCursorSaved, sizeof(_upcomCursorSaved));
	s.syncAsUint16BE(_upcomQueuedCursor);
	s.syncAsByte(_upcomMouthPhase);
	s.syncAsByte(_upcomLastText);
	s.syncBytes(_upcomPreviewText, sizeof(_upcomPreviewText));
	s.syncAsByte(_upcomTeleportEnabled);
	s.syncAsByte(_upcomActions[78]);
	s.syncAsByte(_replyShowsOorxx);
	s.syncBytes(_flightBackup, sizeof(_flightBackup));
	s.syncBytes(_upcomVisualChunk, sizeof(_upcomVisualChunk));
	for (uint16 &color : _upcomPrimaryPalette) s.syncAsUint16BE(color);
	for (uint16 &color : _renderer.palettes[2]) s.syncAsUint16BE(color);
	s.syncBytes(_upcomAlternatePalette, sizeof(_upcomAlternatePalette));
	s.syncAsByte(_renderer.splitPalette);
}

void PlanetScreen::resumeUpcom() {
	_state.upcomRace = _state.alienOffset >> 4;
	_upcomIconsReady = true;
	_flightStage = kUpcomOwner;
	_panel.cursorYClamp = 89;
	_renderer.setPalette(_renderer.splitPalette ? _upcomPrimaryPalette : _renderer.palettes[2]);
	if (_renderer.splitPalette) _renderer.setAlternatePalette(_upcomAlternatePalette, 18, 106);
}

} // namespace CBlood
