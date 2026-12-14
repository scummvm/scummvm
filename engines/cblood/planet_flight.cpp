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
 */
#include "cblood/screen_controller.h"
#include "cblood/input.h"
#include "cblood/flight_crash_timing.h"
#include "cblood/flight_noise.h"
#include "cblood/upcom_gate.h"
#include "cblood/upcom_panel.h"
#include "common/debug.h"
#include "common/util.h"

namespace CBlood {

static const uint16 kTos104MfpVectorHigh = 0x40b0;
static const uint32 kFlightSetupMs = 772;
static const uint32 kDescentFirstFrameMs = 100;
static const uint32 kDescentFrameMs = 79;
static const uint32 kDescentPacketMs = 10;

void PlanetScreen::startFlight(bool reactivation) {
	_landingVoice = false;
	if (reactivation) {
		_sound.startSpeech(0x1d02c);
		_host.showRing(false, true);
	} else {
		_host.waitForDraw();
		if (_host.shouldQuit()) return;
		_sound.startSpeech(0x1cffa);
	}
	if (_host.shouldQuit()) return;
	const uint32 initStart = _host.millis();
	_panel.cursorY = _panel.cursorYClamp = 4;
	_panel.pointerButton = _panel.pointerButtonLatch = 0;
	if (!_flight.deploy(READ_BE_UINT32(_planetState + 24), _state.alienState, _state.localSeed))
		error("CBlood: invalid OORXX terrain variation table");
	if (!_atariDrawTiming) {
		_renderer.splitPalette = false;
		_renderer.setPalette(_renderer.palettes[2]);
	}
	_host.queueDraw(kRestore);
	_panel.updateButtons(0);
	_host.queueDraw(kFlightBackup);
	if (_atariDrawTiming) drawWindowStrips(0x17e86);
	_host.waitForDraw();
	if (_host.shouldQuit()) return;
	if (_panel.handActive) _panel.restoreHand();
	_panel.handActive = false;
	_panel.handCountersEnabled = false;
	for (int row = 0; row < 127; ++row) {
		memset(_renderer.screen + 0xb50 + row * 160, 0, 128);
		memset(_flight.overlay + row * 64, 0, 64);
	}
	for (int index = 0; index < 2; ++index) {
		const uint32 descriptor = 0x18154 + index * 16;
		const uint32 address = _resources.readU32(descriptor);
		if (address < 0x78000 || address - 0x78000 + 130 * 160 + 8 > 32000)
			error("CBlood: invalid OORXX row mask");
		const uint16 clearMask = _resources.readU16(descriptor + 4);
		for (int row = 0; row <= _resources.readU16(descriptor + 14); ++row)
			for (int plane = 0; plane < 4; ++plane) {
				byte *word = _renderer.screen + address - 0x78000 + row * 160 + plane * 2;
				WRITE_BE_UINT16(word, (READ_BE_UINT16(word) & clearMask) | _resources.readU16(descriptor + 6 + plane * 2));
			}
	}
	uint16 palette[16];
	for (int i = 0; i < 16; ++i) palette[i] = _resources.readU16(0x18042 + i * 2);
	_renderer.splitPalette = false;
	_renderer.setPalette(palette);
	while (_atariDrawTiming && !_host.shouldQuit() && _host.millis() - initStart < kFlightSetupMs) {
		_host.pumpFrames();
		_host.delay(1);
	}
	if (_host.shouldQuit()) return;
	_flightMouseX = 110; _flightMouseY = 56; _flightMouseFraction = 0;
	_flightMousePendingX = _flightMousePendingY = 0;
	_flightButtons = 0;
	_flightFeedbackPending = false;
	_flightFeedbackFrames = -1;
	if (reactivation) {
		_flight.beginReactivation(kTos104MfpVectorHigh);
		if (!_atariDrawTiming) {
			// Preview the first frame without advancing the canyon or interrupting speech.
			Common::ScopedPtr<FlightModel> preview(new FlightModel(_flight));
			if (FlightLoop::project(*preview) == FlightLoop::kProjected)
				FlightIndicators::blit(_renderer.screen, preview->overlay);
		}
	}
	_flightStage = reactivation ? kReactivationSpeech : kLandingSpeech;
	_flightNextFrame = _host.millis();
	_host.enableKeymap("cblood", false);
	_host.enableKeymap("cblood-flight", true);
	debug(1, "cblood: OORXX %s started", reactivation ? "reactivation" : "contact");
}

void PlanetScreen::tickFlightInput() {
	if (_flightStage < kLandingSpeech || _flightStage > kSceneryComplete) return;
	_flightMouseX = CLIP(_flightMouseX + _flightMousePendingX, 0, 220);
	_flightMouseY = CLIP(_flightMouseY + _flightMousePendingY, 0, 112);
	_flightMousePendingX = _flightMousePendingY = 0;
}

void PlanetScreen::sendFlightPacket() {
	byte packet[5] = {_flightButtons, 0, 0, 0, 0};
	WRITE_BE_UINT16(packet + 1, _flightMouseX);
	WRITE_BE_UINT16(packet + 3, _flightMouseY);
	_flightButtons = 0;
	const uint16 previousSpeed = READ_BE_UINT16(_flight.flight + 8);
	_flight.applyPacket(packet, 0x100);
	if (_landingVoice && !_sound.isPlaying()) {
		_landingVoice = false;
		_sound.setFlightIdle();
	}
	if (!_landingVoice) _sound.writeFlightPsg(_flight.psg);
	if (READ_BE_UINT16(_flight.flight + 8) != previousSpeed)
		debug(1, "cblood: OORXX speed %u", READ_BE_UINT16(_flight.flight + 8));
}

void PlanetScreen::beginSceneryWipe(uint32 now) {
	FlightScenery::beginWipe(_flight.flight, _scenerySpan, _sceneryWorkspace, _sceneryRow);
	_flightStage = kSceneryWipe;
	_flightNextFrame = now + 160;
	debug(1, "cblood: OORXX scenery wipe started");
}

void PlanetScreen::beginScenery(uint32 now) {
	_sound.setFlightIdle();
	_sceneryResume = int16(_flight.terrain.remaining) >= 0 && _host.keyAction() && _host.keyAction() != kFlightExit;
	debug(1, "cblood: OORXX scenery started resume=%d", _sceneryResume);
	if (!_sceneryReady) {
		_resources.readResource(0x1cb52, _scenerySpans, sizeof(_scenerySpans));
		_resources.readResource(0x1ce80, _sceneryThresholds, sizeof(_sceneryThresholds));
		_sceneryReady = true;
	}
	if (FlightScenery::prepareEntry(_flight.field, _flight.records, _flight.flight, _flight.depth)) {
		_flightStage = kSceneryApproach;
		_flightNextFrame = now + 76;
	} else beginSceneryWipe(now);
}

void PlanetScreen::showFlightFrame(bool steer) {
	if (steer) FlightControl::steer(_flight.records, _flight.flight);
	FlightIndicators::State indicators = {};
	indicators.altitude = READ_BE_UINT16(_flight.flight + 26);
	indicators.speed = READ_BE_UINT16(_flight.flight + 8);
	indicators.heading = READ_BE_UINT16(_flight.flight + 10);
	indicators.mouseX = READ_BE_UINT16(_flight.flight + 22);
	indicators.mouseY = READ_BE_UINT16(_flight.flight + 24);
	indicators.phase = _flight.phase;
	indicators.warning = _flight.warning;
	indicators.progress = _flight.defenseProgress;
	indicators.damage = _flight.damage;
	FlightIndicators::draw(_renderer.screen, _flight.overlay, _flight.masks, indicators);
	_flight.phase = indicators.phase;
	_flight.warning = indicators.warning;
	_flight.defenseProgress = indicators.progress;
	_flight.damage = indicators.damage;
	if (indicators.syncRequested) _flightFeedbackPending = true;
}

void PlanetScreen::tickFlightFeedback() {
	if (_flightFeedbackPending) {
		_flightFeedbackPending = false;
		_flightFeedbackFrames = 3;
		_renderer.currentPalette[0] = 0x700;
		_renderer.setPalette(_renderer.currentPalette);
	} else if (_flightFeedbackFrames >= 0 && --_flightFeedbackFrames < 0) {
		_renderer.currentPalette[0] = 0;
		_renderer.setPalette(_renderer.currentPalette);
	}
}

void PlanetScreen::finishFlight() {
	_host.clearKey();
	_flightButtons = 0;
	_panel.pointerButton = _panel.pointerButtonLatch = 0;
	_panel.cursorY = 50;
	_panel.cursorYClamp = 100;
	_panel.handActive = true;
	_panel.handCountersEnabled = true;
	_host.enableKeymap("cblood-flight", false);
	_host.enableKeymap("cblood", true);
	_flightFeedbackPending = false;
	_flightFeedbackFrames = -1;
	if (!UpcomGate::recordVisit(_state.visitedPlanets, sizeof(_state.visitedPlanets),
		_state.currentPlanet, _flight.defenseProgress, _state.oorxxVisitScan, _state.oorxxVisitOffset))
		error("CBlood: unsupported OORXX visit offset");
	_renderer.currentPalette[0] = 0;
	_renderer.setPalette(_renderer.currentPalette);
	beginContact();
}

void PlanetScreen::updateFlight(uint32 now) {
	if (_flightStage == kFlightBoundary) return;
	if (_flightStage == kCrashNoise) {
		const uint32 deadline = _crashStart + crashFrameMillis(kCrashFrameCycles[_crashFrame]);
		if (int32(now - deadline) < 0) return;
		FlightNoise::pass(_renderer.screen, _flight.overlay, _state.localSeed, _flight.defenseProgress);
		++_crashFrame;
		debug(1, "cblood: OORXX crash noise frame %u", _crashFrame);
		if (_crashFrame == ARRAYSIZE(kCrashFrameCycles)) {
			_sound.resetFlightPsg();
			finishFlight();
		}
		return;
	}
	if (_flightStage == kUpcomEntrySpeech || _flightStage == kUpcomEntryReply) {
		updateUpcomEntry();
		return;
	}
	if (_flightStage == kUpcomOwner) {
		updateUpcomOwner(_panel.frameWait);
		return;
	}
	if (_flightStage == kTeleportSpeech) {
		if (_sound.isPlaying()) return;
		_flightStage = kFlightBoundary;
		_panel.updateButtons(0);
		beginContact();
		return;
	}
	if (_flightStage == kContactRejected) {
		if (_panel.pointerButtonLatch & 2) {
			_panel.pointerButtonLatch &= ~2;
			_flightStage = kFlightBoundary;
			leaveContact();
			debug(1, "cblood: rejected contact returned");
		}
		return;
	}
	if (_flightStage == kContactLanding) {
		if (!(_panel.pointerButtonLatch & 2)) return;
		const uint x = ((_panel.cursorX + 4) >> 1) & 0xff;
		const uint y = _panel.cursorY & 0xff;
		for (uint i = 0; i <= uint(int16(_state.carriedAlienOffset) >= 0); ++i) {
			const uint32 rect = 0x188a2 + i * 8;
			if (x < _resources.readU8(rect) || x > _resources.readU8(rect + 1) ||
				y < _resources.readU8(rect + 2) || y > _resources.readU8(rect + 3)) continue;
			_panel.pointerButtonLatch &= ~2;
			_flightStage = kFlightBoundary;
			if (i == 0) {
				leaveContact();
				debug(1, "cblood: empty landing returned");
			} else {
				_panel.pointerButtonLatch = 0;
				teleportAlienDown();
			}
			return;
		}
		_panel.pointerButtonLatch = 0;
		return;
	}
	if (_flightStage == kSceneryApproach || _flightStage == kSceneryWipe || _flightStage == kSceneryComplete) {
		if (int32(now - _flightNextFrame) < 0) return;
		if (_flightStage == kSceneryApproach) {
			const bool finished = FlightScenery::stepApproach(_renderer.screen, _flight.overlay, _flight.field,
				_flight.records, _flight.flight, _flight.depth);
			if (finished) beginSceneryWipe(now);
			else _flightNextFrame += 76;
		} else if (_flightStage == kSceneryWipe) {
			if (!FlightScenery::stepWipe(_renderer.screen, _flight.overlay, _flight.field,
					_flight.records, _flight.flight, _scenerySpans, _scenerySpan, _sceneryRows,
					_sceneryWorkspace, _sceneryThresholds, _flight.sceneryBaseline, _flight.terrain.seed, _sceneryRow)) {
				_flightNextFrame += 29;
				return;
			}
			_flightStage = kSceneryComplete;
			_flightNextFrame = now + 160;
			debug(1, "cblood: OORXX scenery wipe complete");
		} else if (_sceneryResume) {
			if (!_host.keyAction()) return;
			for (int row = 0; row < 127; ++row) {
				memset(_renderer.screen + 0xb50 + row * 160, 0, 128);
				memset(_flight.overlay + row * 64, 0, 64);
			}
			_host.clearKey();
			_flightStage = kPilotFlight;
			_flightNextFrame = now + 76;
			debug(1, "cblood: OORXX flight resumed");
		} else {
			_flight.defenseProgress = 0;
			finishFlight();
		}
		return;
	}
	if (_flightStage == kReactivationSpeech) {
		if (_sound.isPlaying()) return;
		_sound.setFlightIdle();
		_flightStage = kPilotFlight;
		_flightNextFrame = now;
	}
	if (_flightStage == kLandingSpeech) {
		if (_atariDrawTiming && _sound.isPlaying()) return;
		_flight.beginDescent();
		FlightIndicators::blit(_renderer.screen, _flight.overlay);
		showFlightFrame(false);
		_flightStage = kDescentWait;
	}
	if (_flightStage == kDescentWait) {
		const bool speaking = _sound.isPlaying();
		if (_atariDrawTiming && speaking) return;
		_landingVoice = !_atariDrawTiming && speaking;
		if (!_landingVoice) _sound.setFlightIdle();
		_flightNextFrame = _atariDrawTiming ? now + kDescentFirstFrameMs : now;
		_flightStage = kDescent;
	}
	if (_flightStage == kDescentPacket) {
		if (int32(now - _flightPacketAt) < 0) return;
		sendFlightPacket();
		if (_flight.finishDescentFrame()) {
			_flightStage = kPilotFlight;
			_flightNextFrame = now;
			debug(1, "cblood: OORXX descent complete");
		} else {
			_flightStage = kDescent;
		}
		return;
	}
	const bool resumeCollision = _flightStage == kCollisionSound;
	if (resumeCollision && !_flightFatal && _sound.isPlaying()) return;
	if (!resumeCollision && int32(now - _flightNextFrame) < 0) return;
	if (_flightStage == kPilotFrameEnd) {
		if (int16(_flight.terrain.remaining) < 0 || _host.keyAction()) {
			beginScenery(now);
			return;
		}
		_flightStage = kPilotFlight;
	}
	// Measured native descent and pilot frame intervals.
	if (!resumeCollision) _flightNextFrame += _flightStage == kDescent ? kDescentFrameMs : 76;
	if (_flightStage == kDescent) {
		bool sync = false;
		_flight.advanceDescent(_renderer.screen, sync);
		if (sync) _flightFeedbackPending = true;
		_flightPacketAt = now + kDescentPacketMs;
		_flightStage = kDescentPacket;
		return;
	}
	if (_flightStage == kPilotFlight) {
		const FlightLoop::ProjectionResult result = FlightLoop::project(_flight);
		if (result != FlightLoop::kProjected) {
			_flightFeedbackPending = true;
			_sound.startFlightCollision();
			FlightLoop::applyCollision(_flight);
			_flightFatal = result == FlightLoop::kFatalCollision;
			_flightStage = kCollisionSound;
			return;
		}
	} else if (_flightStage == kCollisionSound) {
		_sound.setFlightIdle();
		_flightNextFrame = now + 76;
		FlightLoop::resumeAfterCollision(_flight);
		_flightStage = kPilotFlight;
	}
	showFlightFrame(true);
	sendFlightPacket();
	if (int16(_flight.damage) < 0) {
		_sound.setFlightCrash();
		_flight.defenseProgress = 9;
		_crashStart = now;
		_crashFrame = 0;
		_flightStage = kCrashNoise;
		debug(1, "cblood: OORXX crash started");
	} else _flightStage = kPilotFrameEnd;
}

void PlanetScreen::teleportAlienDown() {
	if (_state.dialogue.size() < 0x17b0) error("CBlood: missing UPCOM state");
	bool transferred = false;
	if (!UpcomGate::teleportDown(_state.currentPlanet, _state.alienOffset, _state.carriedAlienOffset,
		_state.alienPlanets, sizeof(_state.alienPlanets), &_state.dialogue[0x1730], 128, transferred))
		error("CBlood: invalid carried alien");
	if (transferred) {
		_sound.startSpeech(0x1d008);
		if (!UpcomPanel::patchTeleport(_flightBackup, sizeof(_flightBackup), _renderer.cockpit, sizeof(_renderer.cockpit)))
			error("CBlood: invalid teleport background");
		_flightStage = kTeleportSpeech;
		debug(1, "cblood: carried alien teleported to planet");
		return;
	}
	_panel.updateButtons(0);
	beginContact();
}

void PlanetScreen::beginContact() {
	_flightStage = kFlightBoundary;
	if (int16(_flight.defenseProgress) < 0) {
		leaveContact(false);
		return;
	}
	_panel.cursorYClamp = 100;
	if (int16(_state.alienOffset) >= 0 && (_state.alienOffset > 252 || (_state.alienOffset & 3)))
		error("CBlood: invalid selected alien offset");
	if (_state.dialogue.size() < 0x17ad) error("CBlood: missing UPCOM state");
	const UpcomGate::Result gate = UpcomGate::evaluate(_flight.defenseProgress, _state.alienOffset,
		_state.carriedAlienOffset, &_state.dialogue[0x1730], _state.alienState, _state.upcomRace);
	debug(1, "cblood: OORXX contact gate=%d alien=%d race=%u", int(gate), int16(_state.alienOffset), _state.upcomRace);
	if (gate == UpcomGate::kLanding) {
		_panel.updateButtons(int16(_state.carriedAlienOffset) >= 0 ? 1 : 0);
		_panel.pointerButtonLatch = 0;
		_flightStage = kContactLanding;
		debug(1, "cblood: empty landing controls ready");
		return;
	}
	if (gate == UpcomGate::kRejected) {
		_flightStage = kContactRejected;
		return;
	}
	if (_atariDrawTiming) _host.queueDraw(kUpcomEntryRestore);
	byte flightPalette[32];
	for (int i = 0; i < 16; ++i)
		WRITE_BE_UINT16(flightPalette + i * 2, _renderer.currentPalette[i]);
	_renderer.setAlternatePalette(flightPalette, 18, 106);
	_renderer.splitPalette = true;
	if (_atariDrawTiming) drawWindowStrips(0x17e6e);
	if (_host.shouldQuit()) return;
	auto abortContact = [this]() {
		if (!_host.shouldQuit()) leaveContact();
	};
	if (!_resources.loadFile("BLOOD_P", _upcomVisualFile, _host) || _upcomVisualFile.empty()) {
		_upcomVisualFile.clear();
		warning("cblood: cannot load BLOOD_P for UPCOM");
		return abortContact();
	}
	memcpy(_upcomVisualChunk, _flight.field, sizeof(_upcomVisualChunk));
	if (!UpcomVisual::select(&_upcomVisualFile[0], _upcomVisualFile.size(), int16(_state.alienOffset),
		_upcomVisualChunk, sizeof(_upcomVisualChunk), _upcomVisual)) {
		warning("cblood: invalid BLOOD_P visual resource");
		_upcomVisualFile.clear();
		return abortContact();
	}
	debug(1, "cblood: UPCOM visual prepared race=%u bytes=%u negative=%d",
		_state.upcomRace, _upcomVisual.copied, _upcomVisual.negative);
	if (_upcomVisual.negative) {
		leaveContact();
		return;
	}
	applyUpcomPalettes();
	_sound.startSpeech(0x1d01e);
	if (!_upcomIconsReady) {
		byte flags[111];
		memcpy(flags, _state.nativeSaveState + 0x1a, sizeof(flags));
		if (!_resources.loadFile("IKON.DTA", _upcomIconFile, _host) || _upcomIconFile.empty() ||
			!UpcomVocabulary::unpack(&_upcomIconFile[0], _upcomIconFile.size(), flags,
				_upcomIconWork, sizeof(_upcomIconWork))) {
			warning("cblood: cannot prepare IKON.DTA for UPCOM");
			return abortContact();
		}
		_upcomIconsReady = true;
	}
	if (!UpcomVocabulary::lookup(&_state.dialogue[0], _state.dialogue.size(), _state.upcomRace, _upcomScript)) {
		warning("cblood: invalid UPCOM script resource");
		return abortContact();
	}
	_upcomSession.selectScript(_upcomScript.start, _upcomScript.companion);
	if (!UpcomVocabulary::reveal(&_state.dialogue[0], _state.dialogue.size(),
		_upcomIconWork, sizeof(_upcomIconWork), _upcomScript)) {
		warning("cblood: invalid UPCOM script resource");
		return abortContact();
	}
	debug(1, "cblood: UPCOM script prepared race=%u offset=%x companion=%x",
		_state.upcomRace, _upcomScript.start, _upcomScript.companion);
	startUpcomPanel();
}

int PlanetScreen::dispatchUpcomInput(uint16 &x, uint16 &y) {
	_scrollDirection = 0;
	const int action = UpcomPanel::hitTest(_upcomActions, sizeof(_upcomActions),
		_panel.cursorX, _panel.cursorY, _panel.pointerButtonLatch, x, y);
	if (action == -2) error("CBlood: invalid UPCOM action table");
	if (action == 0) {
		const bool clicked = (_panel.pointerButtonLatch & 2) != 0;
		_panel.pointerButtonLatch &= ~2;
		if (clicked) {
			const int16 mode = int16(READ_BE_UINT16(_upcomSession.context + 28));
			if (mode < 0) leaveContact();
			else if (mode > 0) submitUpcom(true);
			else if (READ_BE_UINT32(_upcomSession.text)) submitUpcom(false);
		}
		return kUpcomHandled;
	}
	if (action == 8) {
		const bool clicked = (_panel.pointerButtonLatch & 2) != 0;
		_panel.pointerButtonLatch &= ~2;
		if (clicked) leaveContact();
		return kUpcomHandled;
	}
	if (action == 9) {
		teleportUpcomAlien();
		return kUpcomHandled;
	}
	if (action == 10) {
		const bool clicked = (_panel.pointerButtonLatch & 2) != 0;
		_panel.pointerButtonLatch &= ~2;
		if (clicked) _host.queueDraw(kUpcomOption);
		return kUpcomHandled;
	}
	if (action == 6 || action == 7) {
		if (_atariDrawTiming) scrollUpcomDictionary(action == 7);
		else {
			_scrollDirection = action == 7 ? 1 : -1;
			_panel.pointerButtonLatch = 0;
		}
	}
	if (action == 5) {
		if (_panel.pointerButton) {
			int16 relative = int16(uint16((x & 0xff00) | byte(x - _upcomActions[42])) - 8);
			if (relative < 0) relative = 0;
			uint16 base = uint16(uint16(relative * 2) / 3 * 2);
			if (base > 92) base = 92;
			_upcomDictionaryBase = base + 2;
			_upcomDictionaryPhase = 0;
			_host.queueDraw(kUpcomMarker);
			if (!UpcomPanel::redrawDictionary(_renderer.screen, sizeof(_renderer.screen), _upcomIconWork,
					sizeof(_upcomIconWork), _upcomDictionaryBase, _upcomDictionaryPhase, _panel.pointerButtonLatch))
				error("CBlood: invalid UPCOM dictionary redraw");
		}
		_panel.pointerButtonLatch = 0;
		return kUpcomHandled;
	}
	if (action == 1) {
		if (_panel.pointerButtonLatch & 2) {
			if (!UpcomPanel::deleteWord(_upcomSession.text, sizeof(_upcomSession.text),
					_upcomSession.cursor, _panel.pointerButtonLatch)) error("CBlood: invalid UPCOM sentence cursor");
			drawUpcomSentence(false);
			const uint16 cursor = _upcomSession.cursor > 7 ? 7 : _upcomSession.cursor;
			_host.waitForDraw();
			if (!_host.shouldQuit()) {
				_upcomQueuedCursor = cursor;
				_host.queueDraw(kUpcomSentenceCursor);
			}
		}
		_panel.pointerButtonLatch = 0;
		return kUpcomHandled;
	}
	if (action == 3 || ((action == 2 || action == 4) && !(_panel.pointerButtonLatch & 2))) {
		bool changed = false;
		if (_state.dialogue.empty() || !UpcomPanel::previewSelection(action, x, y,
				_upcomActions, sizeof(_upcomActions), _upcomDictionaryBase, _upcomDictionaryPhase,
				_upcomSession.text, sizeof(_upcomSession.text), _renderer.screen, sizeof(_renderer.screen),
				_upcomIconWork, sizeof(_upcomIconWork), &_state.dialogue[0], _state.dialogue.size(),
				_upcomLastText, _upcomPreviewText, 15, 0, changed))
			error("CBlood: invalid UPCOM preview");
		return kUpcomHandled;
	}
	if (action == 2 && (_panel.pointerButtonLatch & 2)) {
		uint16 symbol = 0;
		if (!UpcomPanel::selectPreview(action, x, y, _upcomActions, sizeof(_upcomActions),
				_upcomDictionaryBase, _upcomDictionaryPhase, _upcomSession.text, sizeof(_upcomSession.text), symbol))
			error("CBlood: invalid UPCOM dictionary selection");
		_panel.pointerButtonLatch &= ~2;
		const uint32 header = 0x100 + uint32(symbol) * 38;
		if (header + 2 > sizeof(_upcomIconWork)) error("CBlood: invalid UPCOM dictionary symbol");
		if (UpcomPanel::insertWord(_upcomSession.text, sizeof(_upcomSession.text), _upcomSession.cursor,
				READ_BE_UINT16(_upcomSession.context + 28), READ_BE_UINT16(_upcomIconWork + header), symbol)) {
			debug(1, "cblood: UPCOM word inserted symbol=%u", symbol);
			_host.queueDraw(kUpcomSentenceRow);
			const uint16 cursor = _upcomSession.cursor > 7 ? 7 : _upcomSession.cursor;
			_host.waitForDraw();
			if (!_host.shouldQuit()) {
				_upcomQueuedCursor = cursor;
				_host.queueDraw(kUpcomSentenceCursor);
			}
		}
		_panel.pointerButtonLatch = 0;
		debug(1, "cblood: UPCOM insertion finished");
		return kUpcomHandled;
	}
	if (action == 4 && (_panel.pointerButtonLatch & 2)) {
		_panel.pointerButtonLatch &= ~2;
		const uint16 slot = ((x & 0xff00) | byte(x - _upcomActions[34])) >> 3;
		_upcomSession.cursor = slot;
		_host.waitForDraw();
		if (!_host.shouldQuit()) {
			_upcomQueuedCursor = slot > 7 ? 7 : slot;
			_host.queueDraw(kUpcomSentenceCursor);
		}
		return kUpcomHandled;
	}
	return action;
}

void PlanetScreen::tickUpcomScroll() {
	const int direction = _scrollDirection;
	_scrollDirection = 0;
	if (direction && _flightStage == kUpcomOwner && !_upcomDispatching)
		scrollUpcomDictionary(direction > 0);
}

void PlanetScreen::scrollUpcomDictionary(bool forward) {
	_panel.pointerButtonLatch = 0;
	uint16 base = _upcomDictionaryBase;
	uint16 phase;
	if (forward) {
		if (base == 94) return;
		phase = (_upcomDictionaryPhase + 1) & 15;
		if (!phase) {
			base += 2;
			if (base > 92) return;
		}
	} else {
		phase = _upcomDictionaryPhase - 1;
		if (!_upcomDictionaryPhase) {
			phase = 15;
			base -= 2;
			if (int16(base) < 2) return;
		}
	}
	// The incoming right edge belongs to the old viewport's next column.
	const bool rightEdge = forward && !_atariDrawTiming;
	const uint16 sourceBase = rightEdge ? _upcomDictionaryBase : base;
	const uint16 sourcePhase = rightEdge ? _upcomDictionaryPhase : phase;
	_upcomDictionaryBase = base;
	_upcomDictionaryPhase = phase;
	if (_atariDrawTiming) _host.waitForDraw();
	if (_host.shouldQuit()) return;
	_upcomScrollPhase = sourcePhase;
	_upcomScrollOffset = 0x100 + uint32(sourceBase) * 38;
	_upcomScrollForward = forward;
	if (_atariDrawTiming) _host.queueDraw(kUpcomScroll);
	else drawUpcomScroll();
}

void PlanetScreen::teleportUpcomAlien() {
	if (_state.dialogue.size() < 0x1830) error("CBlood: missing UPCOM target state");
	byte *bits = &_state.dialogue[0x1730];
	const UpcomGate::AboardResult result = UpcomGate::teleportAboard(_panel.pointerButtonLatch,
		_state.alienOffset, READ_BE_UINT16(&_state.dialogue[0x182e]), _state.carriedAlienOffset,
		bits, _state.dialogue.size() - 0x1730, _state.disintegrationCredit);
	if (result == UpcomGate::kAboardInvalid) error("CBlood: invalid UPCOM alien state");
	if (result == UpcomGate::kAboardNoClick) return;
	if (result == UpcomGate::kAboardRejected) {
		_panel.updateButtons(0x1e);
		return;
	}
	restoreContact(true);
	_state.alienOffset = 0xffff;
	_sound.startSpeech(0x1d008);
	// Finish the button draw before staging the full alien in the screen buffer.
	if (!_atariDrawTiming) _host.waitForDraw();
	for (uint i = 0; i < 8; ++i) _renderer.palettes[2][i] = READ_BE_UINT16(_upcomVisualChunk + i * 2);
	_renderer.setPalette(_renderer.palettes[2]);
	WRITE_BE_UINT32(_upcomVisualChunk + 0x10, READ_BE_UINT32(_upcomVisualChunk + 0x1c));
	if (!UpcomVisual::runCommands(_upcomVisualChunk, sizeof(_upcomVisualChunk),
			_renderer.screen, sizeof(_renderer.screen), [](void *randomSource) -> uint32 {
				return static_cast<Common::RandomSource *>(randomSource)->getRandomNumber(0xffffff);
			}, &_state.planetRandom)) error("CBlood: invalid UPCOM teleport visual stream");
	sweepUpcomChamber();
	if (bits[0x7c] & 0x80) {
		_flightStage = kFlightBoundary;
		beginTorkaEnding();
		return;
	}
	_panel.updateButtons(0x1e);
	_flightStage = kFlightBoundary;
	_host.requestCockpitFromContact();
}

bool PlanetScreen::finishLoadedGame() {
	Planet::formatDigits(_panel.digits, byte(_state.currentPlanet));
	Planet::formatDigits(_panel.digits + 6, byte(_state.currentPlanet >> 8) & 127);
	_host.queueDraw(kDigits);
	_planetState[24] &= 0x7f;
	WRITE_BE_UINT16(_planetState + 26, _state.currentPlanet);
	if (_state.resolvePlanet()) _planetState[24] |= 0x80;
	_host.queueDraw(kUpcomChamberClear);
	_host.queueDraw(kLoadRestore);
	_panel.revealFrame = 0;
	_host.restartReveal();
	const bool carried = int16(_state.carriedAlienOffset) >= 0;
	if (!carried && !READ_BE_UINT16(&_state.dialogue[0x182e])) return true;
	if (!carried) {
		beginTorkaEnding();
		return true;
	}
	_panel.cursorYClamp = 0x3c;
	if (!UpcomVisual::select(&_upcomVisualFile[0], _upcomVisualFile.size(),
		int16(_state.carriedAlienOffset), _upcomVisualChunk, sizeof(_upcomVisualChunk), _upcomVisual) ||
		_upcomVisual.negative) {
		_panel.cursorYClamp = 0x6d;
		return false;
	}
	if (_atariDrawTiming) applyUpcomPalettes();
	bool success = UpcomVisual::prepareCarried(_upcomVisualChunk, sizeof(_upcomVisualChunk), _upcomVisual,
		_renderer.palettes[2]) && UpcomVisual::runCommands(_upcomVisualChunk, sizeof(_upcomVisualChunk),
		_renderer.screen, sizeof(_renderer.screen), [](void *randomSource) -> uint32 {
			return static_cast<Common::RandomSource *>(randomSource)->getRandomNumber(0xffffff);
		}, &_state.planetRandom);
	if (!_atariDrawTiming) {
		_renderer.splitPalette = false;
		_renderer.setPalette(_renderer.palettes[2]);
	}
	_panel.cursorYClamp = 0x6d;
	return success;
}

void PlanetScreen::beginTorkaEnding() {
	_host.queueDraw(kUpcomChamberClear);
	_panel.cursorYClamp = 40;
	_state.carriedAlienOffset = 0;
	_panel.updateButtons(0x3ff);
	_state.carriedAlienOffset = 0xffff;
	WRITE_BE_UINT16(&_state.dialogue[0x182e], 0xffff);
	showTorkaEnding();
}

void PlanetScreen::showTorkaEnding() {
	byte tail[2];
	if (_upcomVisualFile.empty() ||
			!_resources.readResourceChecked(0x363e8 + _upcomVisualFile.size(), tail, sizeof(tail)) ||
			!UpcomVisual::selectEnding(&_upcomVisualFile[0], _upcomVisualFile.size(), tail, sizeof(tail),
					_upcomVisualChunk, sizeof(_upcomVisualChunk), _upcomVisual) ||
			!UpcomVisual::initializeCommands(_upcomVisualChunk, sizeof(_upcomVisualChunk), _upcomVisual))
		error("CBlood: invalid ending visual resource");
	memcpy(_upcomAlternatePalette, _upcomVisual.palette, sizeof(_upcomVisual.palette));
	for (uint i = 0; i < 8; ++i)
		_renderer.palettes[2][i] = _upcomPrimaryPalette[i] = READ_BE_UINT16(_upcomVisualChunk + i * 2);
	_renderer.splitPalette = false;
	_renderer.setPalette(_renderer.palettes[2]);
	if (!UpcomVisual::runCommands(_upcomVisualChunk, sizeof(_upcomVisualChunk),
			_renderer.screen, sizeof(_renderer.screen), [](void *randomSource) -> uint32 {
				return static_cast<Common::RandomSource *>(randomSource)->getRandomNumber(0xffffff);
			}, &_state.planetRandom)) error("CBlood: invalid ending visual stream");
	_panel.cursorYClamp = 109;
	_state.handMotion.gate = 0;
	_state.bloodDeadline = 0;
	_state.forceHandTremor = 0xffff;
	_panel.requestClockRefresh();
	_panel.pollGameClock();
	if (!_atariDrawTiming) {
		_state.handMotion.refresh(0, _state.bloodDeadline, _state.forceHandTremor);
		_host.holdEnding();
		return;
	}
	for (int i = 0; i < 4 && !_host.shouldQuit(); ++i) {
		_panel.updateButtons(0x3fc);
		_panel.updateButtons(0);
	}
	_state.bloodDeadline = 0xffff;
	_state.forceHandTremor = 0;
	debug(1, "cblood: Torka ending completed");
	_host.requestCockpitFromContact();
}

void PlanetScreen::sweepUpcomChamber() {
	if (!UpcomPanel::saveChamber(_renderer.screen, sizeof(_renderer.screen),
			_upcomVisualChunk, sizeof(_upcomVisualChunk)))
		error("CBlood: invalid UPCOM chamber save");
	UpcomPanel::beginChamberSweep(_upcomChamberBand);
	for (int i = 0; i < 31 && !_host.shouldQuit(); ++i) {
		if (_atariDrawTiming) _host.queueDraw(kUpcomChamberClear);
		_host.queueDraw(kUpcomChamberBand);
		UpcomPanel::advanceChamberSweep(_upcomChamberBand);
	}
}

void PlanetScreen::drawUpcomChamber(bool band) {
	if (!band || !_atariDrawTiming) {
		if (!UpcomPanel::clearChamber(_renderer.screen, sizeof(_renderer.screen),
				_renderer.cockpit + 0x1af8, sizeof(_renderer.cockpit) - 0x1af8, 160))
			error("CBlood: invalid UPCOM chamber background");
	}
	if (band && !UpcomPanel::drawChamberBand(_renderer.screen, sizeof(_renderer.screen),
			_upcomVisualChunk, sizeof(_upcomVisualChunk), _upcomChamberBand))
		error("CBlood: invalid UPCOM chamber band");
}

void PlanetScreen::drawUpcomOption() {
	if (_state.dialogue.size() <= 0x1730) error("CBlood: missing UPCOM option state");
	_renderer.screen[0x5d36] ^= 1;
	_state.dialogue[0x1730] ^= 0x80;
}

void PlanetScreen::drawUpcomMarker() {
	if (!UpcomPanel::updateDictionaryMarker(_renderer.screen, sizeof(_renderer.screen),
			_upcomMarkerInitial, sizeof(_upcomMarkerInitial), _upcomDictionaryBase,
			_upcomMarkerDestination, _upcomMarkerShift)) error("CBlood: invalid UPCOM dictionary marker");
}

void PlanetScreen::drawUpcomScroll() {
	if (_upcomScrollOffset > sizeof(_upcomIconWork) ||
		!UpcomPanel::scrollDictionary(_renderer.screen, sizeof(_renderer.screen),
			_upcomMarkerInitial, sizeof(_upcomMarkerInitial), _upcomIconWork + _upcomScrollOffset,
			sizeof(_upcomIconWork) - _upcomScrollOffset, _upcomDictionaryBase, _upcomScrollPhase,
			_upcomScrollForward, _upcomMarkerDestination, _upcomMarkerShift))
		error("CBlood: invalid UPCOM scroll state");
}

void PlanetScreen::applyUpcomPalettes() {
	_upcomPrimaryPalette[1] = _upcomVisual.primaryColor;
	memcpy(_upcomAlternatePalette, _upcomVisual.palette, sizeof(_upcomVisual.palette));
	_renderer.setPalette(_upcomPrimaryPalette);
	_renderer.setAlternatePalette(_upcomAlternatePalette, 18, 106);
	_renderer.splitPalette = true;
}

void PlanetScreen::drawWindowStrips(uint32 table) {
	const uint placements = uint(_resources.readU16(table)) + 1;
	byte pattern[40];
	if (!_atariDrawTiming) _resources.readResource(0x181ec, pattern, sizeof(pattern));
	for (uint i = 0; i < placements && !_host.shouldQuit(); ++i) {
		const uint16 offset = _resources.readU16(table + 2 + i * 4);
		const uint16 columns = _resources.readU16(table + 4 + i * 4) + 1;
		if (!_atariDrawTiming) {
			UpcomPanel::drawStrip(_renderer.screen, offset, columns, pattern);
			continue;
		}
		for (uint frame = 0; frame < 6 && !_host.shouldQuit(); ++frame) {
			_panel.queueFlightStrip(offset, columns, frame % 3);
			_panel.frameWait = 0;
			_host.waitForDraw();
		}
		if (!_host.shouldQuit()) _panel.queueFlightStrip(offset, columns, 3);
	}
}

void PlanetScreen::startUpcomPanel() {
	if (_atariDrawTiming) _host.queueDraw(kUpcomInitialMouth);
	_panel.cursorYClamp = 89;
	_upcomMarkerDestination = -1;
	if (_atariDrawTiming) _host.queueDraw(kUpcomDictionary);
	memset(_upcomSession.text, 0, 8);
	_upcomCursorDestination = -1;
	if (_atariDrawTiming) {
		_host.queueDraw(kUpcomInitialReplyRow);
		_host.queueDraw(kUpcomSentenceRow);
	}
	_upcomQueuedCursor = _upcomSession.cursor > 7 ? 7 : _upcomSession.cursor;
	if (_atariDrawTiming) {
		_host.queueDraw(kUpcomSentenceCursor);
	} else {
		_host.queueDraw(kUpcomEntryRestore);
		_host.waitForDraw();
		if (_host.shouldQuit()) return;
	}
	if (!UpcomVisual::initializeCommands(_upcomVisualChunk, sizeof(_upcomVisualChunk), _upcomVisual) ||
			!UpcomVisual::runCommands(_upcomVisualChunk, sizeof(_upcomVisualChunk),
				_renderer.screen, sizeof(_renderer.screen), [](void *randomSource) -> uint32 {
					return static_cast<Common::RandomSource *>(randomSource)->getRandomNumber(0xffffff);
				}, &_state.planetRandom)) error("CBlood: invalid UPCOM initial visual stream");
	_flightStage = kUpcomEntrySpeech;
}

void PlanetScreen::drawUpcomDictionary() {
	if (_atariDrawTiming) _host.queueDraw(kUpcomMarker);
	if (!UpcomPanel::redrawDictionary(_renderer.screen, sizeof(_renderer.screen), _upcomIconWork,
			sizeof(_upcomIconWork), _upcomDictionaryBase, _upcomDictionaryPhase, _panel.pointerButtonLatch))
		error("CBlood: invalid UPCOM dictionary redraw");
}

void PlanetScreen::updateUpcomEntry() {
	if (_flightStage == kUpcomEntrySpeech) {
		if (_sound.isPlaying()) return;
		_panel.cursorX = 160;
		_panel.cursorY = 78;
		_state.alienRewrite = 0xffff;
		_upcomSession.clearText();
		_flightStage = kUpcomEntryReply;
		submitUpcom(false);
	}
	if (!advanceUpcomSubmission()) return;
	_panel.upcomReplyCounter = 8;
	_upcomActions[78] |= 0x80;
	WRITE_BE_UINT16(_renderer.screen + 0x5d36, READ_BE_UINT16(_renderer.screen + 0x5d36) & 0x007e);
	_flightStage = kUpcomOwner;
	debug(1, "cblood: UPCOM panel ready race=%u", _state.upcomRace);
}

void PlanetScreen::updateUpcomOwner(uint16 &frameWait) {
	if (_upcomDispatching) return;
	if (_upcomSubmitStage != kUpcomSubmitIdle && _upcomSubmitStage != kUpcomSubmitDone) {
		if (!advanceUpcomSubmission()) return;
		debug(1, "cblood: UPCOM reply completed mode=%d", int16(READ_BE_UINT16(_upcomSession.context + 28)));
		_upcomSubmitStage = kUpcomSubmitIdle;
	}
	const int16 mode = int16(READ_BE_UINT16(_upcomSession.context + 28));
	if (!_upcomOwnerWaitingMouth && int16(_panel.upcomReplyCounter) < 0) {
		_panel.upcomReplyCounter = 16;
		_panel.pollGameClock();
		const bool oldPhase = (_upcomMouthPhase & 1) != 0;
		_upcomMouthPhase ^= 1;
		_upcomOwnerFrameA = !oldPhase && mode != 0;
		_upcomOwnerWaitingMouth = true;
	}
	if (_upcomOwnerWaitingMouth) {
		if (_host.hasPendingDraw()) return;
		queueUpcomMouth(_upcomOwnerFrameA);
		_upcomOwnerWaitingMouth = false;
	}
	if (mode >= 0 && int16(frameWait) < 0) {
		frameWait = (_state.planetRandom.getRandomNumber(0xffffff) & 15) + 5;
		if (!UpcomVisual::runCommands(_upcomVisualChunk, sizeof(_upcomVisualChunk),
				_renderer.screen, sizeof(_renderer.screen), [](void *randomSource) -> uint32 {
					return static_cast<Common::RandomSource *>(randomSource)->getRandomNumber(0xffffff);
				}, &_state.planetRandom)) error("CBlood: invalid UPCOM idle visual stream");
	}
	uint16 x = 0, y = 0;
	_upcomDispatching = true;
	dispatchUpcomInput(x, y);
	_upcomDispatching = false;
}

void PlanetScreen::queueUpcomMouth(bool frameA) {
	_host.waitForDraw();
	if (_host.shouldQuit()) return;
	_upcomMouthFrameA = frameA;
	_host.queueDraw(kUpcomMouth);
}

void PlanetScreen::drawUpcomMouth(bool initial) {
	const uint source = (initial || _upcomMouthFrameA) ? 0xd00 : 0xed0;
	const uint rows = initial ? 29 : 26;
	byte saved[29 * 24];
	if (_resources.bloodM.size() < source + rows * 16 ||
			!UpcomPanel::drawMouth(_renderer.screen, sizeof(_renderer.screen), saved, sizeof(saved),
				&_resources.bloodM[source], _resources.bloodM.size() - source, rows))
		error("CBlood: invalid UPCOM mouth image");
}

void PlanetScreen::queueUpcomGlyph(byte symbol, byte slot) {
	if (slot >= 8) error("CBlood: invalid UPCOM glyph slot");
	_host.waitForDraw();
	_upcomGlyphSymbol = symbol;
	_upcomGlyphSlot = slot;
	_host.queueDraw(kUpcomGlyphStart);
}

void PlanetScreen::drawUpcomReplyRow(bool initial) {
	if (!UpcomPanel::drawSymbols(_renderer.screen, sizeof(_renderer.screen), 0x4608,
		_upcomIconWork, sizeof(_upcomIconWork), _upcomSession.text + (initial ? 0 : 8)))
		error("CBlood: invalid UPCOM reply data");
}

void PlanetScreen::drawUpcomSentence(bool cursor) {
	if (cursor) {
		if (_resources.bloodM.size() < 0xb50 + 7 * 16 ||
			!UpcomPanel::drawSentenceCursor(_renderer.screen, sizeof(_renderer.screen), _upcomCursorSaved,
				&_resources.bloodM[0xb50], _upcomQueuedCursor, _upcomCursorDestination))
			error("CBlood: invalid UPCOM sentence cursor");
	} else if (!UpcomPanel::drawSymbols(_renderer.screen, sizeof(_renderer.screen), 0x4658,
		_upcomIconWork, sizeof(_upcomIconWork), _upcomSession.text)) {
		error("CBlood: invalid UPCOM sentence data");
	}
}

void PlanetScreen::restoreUpcomReply() {
	UpcomPanel::restore(_renderer.screen, _flightBackup, 0x968, 0, 19, 91);
	_replyShowsOorxx = _panel.revealFrame >= 57;
}

void PlanetScreen::submitUpcom(bool resume) {
	UpcomScript::ScanOutcome outcome = UpcomScript::kScanCleanup;
	if (_state.dialogue.empty() || !_upcomSession.submit(&_state.dialogue[0], _state.dialogue.size(),
		_upcomIconWork, _state.alienPlanets, sizeof(_state.alienPlanets), _renderer.screen, sizeof(_renderer.screen),
		_panel.elapsedClock(), _panel.displayedClock(), [](void *randomSource) -> uint32 {
			return static_cast<Common::RandomSource *>(randomSource)->getRandomNumber(0xffffff);
		}, &_state.planetRandom, resume, 0, outcome)) error("CBlood: invalid UPCOM script state");
	if (outcome == UpcomScript::kScanCleanup) {
		_upcomSubmitStage = kUpcomCleanupRow;
	} else {
		startUpcomReply();
		_upcomSubmitStage = kUpcomPresent;
	}
}

bool PlanetScreen::advanceUpcomSubmission() {
	for (;;) {
		switch (_upcomSubmitStage) {
		case kUpcomCleanupRow:
			if (_host.hasPendingDraw()) return false;
			_host.queueDraw(kUpcomSentenceRow);
			_upcomQueuedCursor = _upcomSession.cursor > 7 ? 7 : _upcomSession.cursor;
			_upcomSubmitStage = kUpcomCleanupCursor;
			break;
		case kUpcomCleanupCursor:
			if (_host.hasPendingDraw()) return false;
			_host.queueDraw(kUpcomSentenceCursor);
			startUpcomReply();
			_upcomSubmitStage = kUpcomPresent;
			break;
		case kUpcomPresent:
			if (!advanceUpcomReply()) return false;
			_upcomSubmitStage = kUpcomTail;
			break;
		case kUpcomTail:
			_upcomSubmitStage = kUpcomTailBusy;
			if (int16(_state.carriedAlienOffset) < 0) {
				if (_state.dialogue.size() < 0x1830) error("CBlood: missing UPCOM target state");
				_upcomTeleportEnabled = (_state.dialogue[0x1730] & 0x40) &&
					int16(READ_BE_UINT16(&_state.dialogue[0x182e])) >= 0;
				_upcomActions[78] = (_upcomActions[78] & 0x7f) | (_upcomTeleportEnabled ? 0 : 0x80);
				_panel.updateButtons(_upcomTeleportEnabled ? 1 : 0);
			}
			_upcomSubmitStage = int16(READ_BE_UINT16(_upcomSession.context + 28)) < 0
				? kUpcomTailRestore : kUpcomSubmitDone;
			break;
		case kUpcomTailBusy:
			return false;
		case kUpcomTailRestore:
			if (_host.hasPendingDraw()) return false;
			_host.queueDraw(kUpcomReplyRestore);
			_renderer.splitPalette = false;
			_renderer.setPalette(_renderer.palettes[2]);
			_upcomSubmitStage = kUpcomSubmitDone;
			return true;
		case kUpcomSubmitIdle:
		case kUpcomSubmitDone:
			return true;
		}
	}
}

void PlanetScreen::startUpcomReply() {
	_upcomPresenter = UpcomPresenter::State();
}

bool PlanetScreen::advanceUpcomReply() {
	for (;;) {
		uint16 buttons = (uint16(_panel.pointerButton) << 8) | _panel.pointerButtonLatch;
		uint32 visualPc = READ_BE_UINT32(_upcomVisualChunk + 0x10);
		UpcomPresenter::Context context = {buttons, _panel.handFlags, _panel.upcomReplyCounter,
			_host.hasPendingDraw(), _sound.isPlaying(), visualPc,
			READ_BE_UINT32(_upcomVisualChunk + 0x14), READ_BE_UINT32(_upcomVisualChunk + 0x24),
			_upcomVisualChunk[0x2e], _upcomSession.text + 16};
		const UpcomPresenter::Action action = UpcomPresenter::advance(_upcomPresenter, context);
		_panel.pointerButton = buttons >> 8;
		_panel.pointerButtonLatch = byte(buttons);
		WRITE_BE_UINT32(_upcomVisualChunk + 0x10, visualPc);
		switch (action) {
		case UpcomPresenter::kWait:
			return false;
		case UpcomPresenter::kDrawReply:
			_host.queueDraw(kUpcomReplyRow);
			break;
		case UpcomPresenter::kRunVisual:
			if (!UpcomVisual::runCommands(_upcomVisualChunk, sizeof(_upcomVisualChunk),
				_renderer.screen, sizeof(_renderer.screen), [](void *randomSource) -> uint32 {
					return static_cast<Common::RandomSource *>(randomSource)->getRandomNumber(0xffffff);
				}, &_state.planetRandom)) error("CBlood: invalid UPCOM visual stream");
			break;
		case UpcomPresenter::kSpeak:
			if (!_sound.startAlienWord(_upcomPresenter.token, _upcomPresenter.timerData))
				error("CBlood: invalid UPCOM speech window");
			break;
		case UpcomPresenter::kRevealGlyph:
			queueUpcomGlyph(_upcomPresenter.token, _upcomPresenter.slot);
			UpcomPresenter::glyphPublished(_upcomPresenter);
			break;
		case UpcomPresenter::kDone:
			return true;
		}
	}
}

void PlanetScreen::drawUpcomGlyph(bool first) {
	if (first) _host.queueDraw(kUpcomGlyphEnd);
	if (!UpcomPanel::drawSymbol(_renderer.screen, sizeof(_renderer.screen), 0x4608 + _upcomGlyphSlot * 8,
		_upcomIconWork, sizeof(_upcomIconWork), first ? 1 : _upcomGlyphSymbol))
		error("CBlood: invalid UPCOM glyph data");
}

void PlanetScreen::backupFlightBackground() {
	for (int row = 0; row < 185; ++row)
		memcpy(_flightBackup + row * 152, _renderer.screen + 0x968 + row * 160, 152);
	if (!_atariDrawTiming) drawWindowStrips(0x17e86);
}

void PlanetScreen::restoreUpcomEntry() {
	if (!UpcomPanel::restoreEntry(_renderer.screen, sizeof(_renderer.screen), _flightBackup,
			sizeof(_flightBackup), _flightBackupTail, sizeof(_flightBackupTail)))
		error("CBlood: invalid UPCOM entry background");
	if (!_atariDrawTiming) {
		drawWindowStrips(0x17e6e);
		drawUpcomMouth(true);
		drawUpcomDictionary();
		drawUpcomMarker();
		drawUpcomReplyRow(true);
		drawUpcomSentence(false);
		drawUpcomSentence(true);
		_panel.frameWait = 0xffff;
	}
}

void PlanetScreen::restoreFlightBackground() {
	UpcomPanel::restore(_renderer.screen, _flightBackup, 0x968, 0, 19, 185);
}

void PlanetScreen::restoreContact(bool refreshAlien) {
	if (refreshAlien) {
		const uint16 bitOffset = uint16((_state.alienOffset >> 2) * 5 + 100);
		const uint byteOffset = 0x1730 + (bitOffset >> 3);
		if (byteOffset + 1 >= _state.dialogue.size()) error("CBlood: invalid contact alien state");
		const uint16 packed = uint16(_state.dialogue[byteOffset]) | (uint16(_state.dialogue[byteOffset + 1]) << 8);
		_state.alienState = (packed >> (bitOffset & 7)) & 0x1f;
	}
	if (_replyShowsOorxx) {
		_panel.revealFrame = 59;
	} else {
		_panel.revealFrame = 0;
		if (_resources.bloodM.size() < 0x1582 + 928 ||
			!UpcomPanel::patchExit(_flightBackup, sizeof(_flightBackup), &_resources.bloodM[0x1582], _resources.bloodM.size() - 0x1582))
			error("CBlood: invalid contact return image");
	}
	_replyShowsOorxx = false;
	memcpy(_renderer.backup + 0x960, _flightBackup, 21600);
	_host.queueDraw(kFlightRestore);
	_renderer.splitPalette = false;
	_renderer.setPalette(_renderer.palettes[2]);
	_panel.updateButtons(0x1e);
	_panel.cursorYClamp = 109;
	_panel.pointerButtonLatch = 0;
}

void PlanetScreen::leaveContact(bool refreshAlien) {
	restoreContact(refreshAlien);
	_flightStage = kFlightBoundary;
	_host.requestCockpitFromContact();
}

void PlanetScreen::handleEvent(const Common::Event &event) {
	if (_flightStage != kNoFlight) flightEvent(event);
}

void PlanetScreen::flightEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_MOUSEMOVE: {
		_flightMousePendingX += event.relMouse.x;
		int dy = event.relMouse.y;
		if (_renderer.stretchBorder()) {
			const int scaled = dy * 5 + _flightMouseFraction;
			dy = scaled / 6;
			_flightMouseFraction = scaled % 6;
		} else _flightMouseFraction = 0;
		_flightMousePendingY += dy;
		break;
	}
	case Common::EVENT_RBUTTONDOWN: _flightButtons |= 1; break;
	case Common::EVENT_RBUTTONUP: _flightButtons |= 2; break;
	case Common::EVENT_LBUTTONDOWN: _flightButtons |= 4; break;
	case Common::EVENT_LBUTTONUP: _flightButtons |= 8; break;
	default: break;
	}
}

} // namespace CBlood
