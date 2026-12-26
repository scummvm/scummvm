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
#include "cblood/flight_crash_timing.h"
#include "cblood/flight_loop.h"
#include "cblood/flight_noise.h"
#include "cblood/input.h"
#include "cblood/native_save.h"
#include "cblood/planar.h"
#include "cblood/screen_controller.h"
#include "cblood/upcom_gate.h"
#include "common/debug.h"
#include "common/util.h"

namespace CBlood {

static const uint16 kTos104MfpVectorHigh = 0x40b0;
static const uint32 kPilotFrameMs = 76;
static const uint32 kWipeFrameMs = 29;
static const uint32 kSceneryHoldMs = 160;
static const uint32 kFlightSetupMs = 772;
static const uint32 kDescentFirstFrameMs = 100;
static const uint32 kDescentFrameMs = 79;
static const uint32 kDescentPacketMs = 10;

void FlightController::startFlight(uint32 selection, bool reactivation) {
	_landingVoice = false;

	if (reactivation) {
		_sound.startSpeech(Sound::kVisionOorxx);
		_host.showRing(kReactivationRing);
	} else {
		_host.waitForDraw();

		if (_host.shouldQuit())
			return;

		_sound.startSpeech(Sound::kLandingActivated);
	}

	if (_host.shouldQuit())
		return;

	const uint32 initStart = _host.millis();
	_panel.hand.y = _panel.hand.maxY = 4;
	_panel.hand.held = _panel.hand.pressed = 0;

	if (!_flight.deploy(selection, _state.alienState, _state.localSeed))
		error("CBlood: invalid OORXX terrain variation table");

	if (!_options.originalTiming()) {
		_renderer.splitPalette = false;
		_renderer.setPalette(_renderer.palettes[Planar::kCockpit]);
	}

	_host.queueDraw(kRestore);
	_panel.updateButtons(kNoButtons);
	_host.queueDraw(kFlightBackup);

	if (_options.originalTiming())
		_window.drawWindowStrips(Resources::kFlightStrips);

	_host.waitForDraw();

	if (_host.shouldQuit())
		return;

	prepareViewport();

	while (_options.originalTiming() && !_host.shouldQuit() && _host.millis() - initStart < kFlightSetupMs) {
		_host.pumpFrames();
		_host.delay(1);
	}

	if (_host.shouldQuit())
		return;

	resetPilotInput();
	if (reactivation)
		previewReactivation();

	_flightStage = reactivation ? kReactivationSpeech : kLandingSpeech;
	_flightNextFrame = _host.millis();
	_host.enableKeymap("cblood", false);
	_host.enableKeymap("cblood-flight", true);
	debugC(1, kDebugFlight, "cblood: OORXX %s started", reactivation ? "reactivation" : "contact");
}

void FlightController::tickFlightInput() {
	if (!active())
		return;

	_flightMouseX = CLIP(_flightMouseX + _flightMousePendingX, 0, 2 * FlightState::kMouseCenterX);
	_flightMouseY = CLIP(_flightMouseY + _flightMousePendingY, 0, 2 * FlightState::kMouseCenterY);
	_flightMousePendingX = _flightMousePendingY = 0;
}

void FlightController::prepareViewport() {
	if (_panel.hand.active)
		_panel.hand.restore();

	_panel.hand.active = false;
	_panel.handCountersEnabled = false;
	FlightIndicators::clearViewport(_renderer.screen, _flight.overlay);

	for (int index = 0; index < 2; ++index) {
		byte descriptor[16];
		if (!_resources.readResourceChecked(Atari::kEdgeMasks + index * sizeof(descriptor),
				descriptor, sizeof(descriptor)) ||
				!FlightIndicators::applyEdgeMask(_renderer.screen, descriptor))
			error("CBlood: invalid OORXX row mask");
	}

	uint16 palette[16];

	for (int i = 0; i < 16; ++i)
		palette[i] = _resources.readU16(Atari::kFlightPalette + i * 2);

	_renderer.splitPalette = false;
	_renderer.setPalette(palette);
}

void FlightController::resetPilotInput() {
	_flightMouseX = FlightState::kMouseCenterX;
	_flightMouseY = FlightState::kMouseCenterY;
	_flightMouseFraction = 0;
	_flightMousePendingX = _flightMousePendingY = 0;
	_flightButtons = 0;
	_flight.motion.buttons = 0;
	_flightFeedbackPending = false;
	_flightFeedbackFrames = -1;
}

void FlightController::previewReactivation() {
	_flight.beginReactivation(kTos104MfpVectorHigh);
	if (!_options.originalTiming()) {
		// Preview the first frame without advancing the canyon or interrupting speech.
		Common::ScopedPtr<FlightModel> preview(new FlightModel(_flight));

		if (FlightLoop::project(*preview) == FlightLoop::kProjected)
			FlightIndicators::blit(_renderer.screen, preview->overlay);
	}
}

void FlightController::sendFlightPacket() {
	byte packet[5] = {_flightButtons, 0, 0, 0, 0};
	WRITE_BE_UINT16(packet + 1, _flightMouseX);
	WRITE_BE_UINT16(packet + 3, _flightMouseY);
	_flightButtons = 0;
	const uint16 previousSpeed = _flight.speed();
	_flight.applyPacket(packet, 0x100);

	if (_landingVoice && !_sound.isPlaying()) {
		_landingVoice = false;
		_sound.setFlightIdle();
	}

	if (!_landingVoice)
		_sound.writeFlightPsg(_flight.psg);

	if (_flight.speed() != previousSpeed)
		debugC(1, kDebugFlight, "cblood: OORXX speed %u", _flight.speed());
}

void FlightController::beginSceneryWipe(uint32 now) {
	_wipe.begin(_flight.motion);
	_flightStage = kSceneryWipe;
	_flightNextFrame = now + kSceneryHoldMs;
	debugC(1, kDebugFlight, "cblood: OORXX scenery wipe started");
}

void FlightController::beginScenery(uint32 now) {
	_sound.setFlightIdle();
	_sceneryResume =
			(int16)_flight.terrain.remaining >= 0 && _host.keyAction() && _host.keyAction() != kFlightExit &&
			!_host.skipRequested();
	debugC(1, kDebugFlight, "cblood: OORXX scenery started resume=%d", _sceneryResume);

	if (!_sceneryReady) {
		_resources.readResource(Atari::kScenerySpans, _wipe.spans, sizeof(_wipe.spans));
		_resources.readResource(Atari::kSceneryThresholds, _wipe.thresholds, sizeof(_wipe.thresholds));
		_sceneryReady = true;
	}

	if (FlightScenery::prepareEntry(_flight.field, _flight.records, _flight.motion, _flight.depth)) {
		_flightStage = kSceneryApproach;
		_flightNextFrame = now + kPilotFrameMs;
	} else
		beginSceneryWipe(now);
}

void FlightController::showFlightFrame(bool steer) {
	if (steer)
		FlightControl::steer(_flight.records, _flight.motion);

	if (_flight.updateIndicators(_renderer.screen))
		_flightFeedbackPending = true;
}

void FlightController::tickFlightFeedback() {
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

void FlightController::finishFlight() {
	_host.clearKey();
	_host.resetSkip();
	_flightButtons = 0;
	_panel.hand.held = _panel.hand.pressed = 0;
	_panel.hand.y = 50;
	_panel.hand.maxY = 100;
	_panel.hand.active = true;
	_panel.handCountersEnabled = true;
	_host.enableKeymap("cblood-flight", false);
	_host.enableKeymap("cblood", true);
	_flightFeedbackPending = false;
	_flightFeedbackFrames = -1;

	if (!UpcomGate::recordVisit(_state.visitedPlanets, sizeof(_state.visitedPlanets), _state.currentPlanet,
				_flight.defenseProgress, _state.oorxxVisitScan, _state.oorxxVisitOffset))
		error("CBlood: unsupported OORXX visit offset");
	_renderer.currentPalette[0] = 0;
	_renderer.setPalette(_renderer.currentPalette);
	_flightStage = kNoFlight;
}

void FlightController::close() {
	_flightStage = kNoFlight;
	_flightFeedbackPending = false;
	_flightFeedbackFrames = -1;
}

bool FlightController::updateFlight(uint32 now) {
	switch (_flightStage) {
	case kNoFlight:
		return false;
	case kCrashNoise:
		updateCrash(now);
		break;
	case kSceneryApproach:
	case kSceneryWipe:
	case kSceneryComplete:
		if (_host.skipRequested()) {
			while (_flightStage != kSceneryComplete)
				updateScenery(_flightNextFrame);

			_flightNextFrame = now;
		}
		updateScenery(now);
		break;
	default:
		updatePilot(now);
		break;
	}

	return !active();
}

void FlightController::updateCrash(uint32 now) {
	const uint32 deadline = _crashStart + crashFrameMillis(kCrashFrameCycles[_crashFrame]);
	if ((int32)(now - deadline) < 0)
		return;

	FlightNoise::pass(_renderer.screen, _flight.overlay, _state.localSeed, _flight.defenseProgress);
	++_crashFrame;
	debugC(1, kDebugFlight, "cblood: OORXX crash noise frame %u", _crashFrame);

	if (_crashFrame == ARRAYSIZE(kCrashFrameCycles)) {
		_sound.resetFlightPsg();
		finishFlight();
	}
}

void FlightController::updateScenery(uint32 now) {
	if ((int32)(now - _flightNextFrame) < 0)
		return;

	if (_flightStage == kSceneryApproach) {
		const bool finished = FlightScenery::stepApproach(_renderer.screen, _flight.overlay, _flight.field,
				_flight.records, _flight.motion, _flight.depth);

		if (finished)
			beginSceneryWipe(now);
		else
			_flightNextFrame += kPilotFrameMs;
	} else if (_flightStage == kSceneryWipe) {
		if (!_wipe.step(_renderer.screen, _flight)) {
			_flightNextFrame += kWipeFrameMs;
			return;
		}

		_flightStage = kSceneryComplete;
		_flightNextFrame = now + kSceneryHoldMs;
		debugC(1, kDebugFlight, "cblood: OORXX scenery wipe complete");
	} else if (_sceneryResume) {
		if (!_host.keyAction() && !_host.skipRequested())
			return;

		FlightIndicators::clearViewport(_renderer.screen, _flight.overlay);
		_host.clearKey();
		_host.resetSkip();
		_flightStage = kPilotFlight;
		_flightNextFrame = now + kPilotFrameMs;
		debugC(1, kDebugFlight, "cblood: OORXX flight resumed");
	} else {
		_flight.defenseProgress = 0;
		finishFlight();
	}
}

void FlightController::updatePilot(uint32 now) {
	if (_flightStage == kReactivationSpeech) {
		if (_sound.isPlaying())
			return;

		_sound.setFlightIdle();
		_host.resetSkip();
		_flightStage = kPilotFlight;
		_flightNextFrame = now;
	}

	if (_flightStage == kLandingSpeech || _flightStage == kDescentWait) {
		waitForSpeech(now);
		if (_flightStage != kDescent)
			return;
	}

	updateFlightFrame(now);
}

void FlightController::waitForSpeech(uint32 now) {
	if (_flightStage == kLandingSpeech) {
		if (_options.originalTiming() && _sound.isPlaying())
			return;

		_flight.beginDescent();
		FlightIndicators::blit(_renderer.screen, _flight.overlay);
		showFlightFrame(false);
		_flightStage = kDescentWait;
	}

	if (_flightStage == kDescentWait) {
		const bool speaking = _sound.isPlaying();
		if (_options.originalTiming() && speaking)
			return;

		_landingVoice = !_options.originalTiming() && speaking;

		if (!_landingVoice)
			_sound.setFlightIdle();

		_flightNextFrame = _options.originalTiming() ? now + kDescentFirstFrameMs : now;
		_flightStage = kDescent;
	}
}

void FlightController::updateFlightFrame(uint32 now) {
	if (_flightStage == kDescentPacket) {
		finishDescentPacket(now);
		return;
	}

	const bool resumeCollision = _flightStage == kCollisionSound;

	if (resumeCollision && !_flightFatal && _sound.isPlaying())
		return;

	if (!resumeCollision && (int32)(now - _flightNextFrame) < 0)
		return;

	if (_flightStage == kPilotFrameEnd) {
		if ((int16)_flight.terrain.remaining < 0 || _host.keyAction() || _host.skipRequested()) {
			beginScenery(now);
			return;
		}

		_flightStage = kPilotFlight;
	}

	// Measured native descent and pilot frame intervals.
	if (!resumeCollision)
		_flightNextFrame += _flightStage == kDescent ? kDescentFrameMs : kPilotFrameMs;

	if (_flightStage == kDescent) {
		advanceDescent(now);
		return;
	}

	if (_flightStage == kPilotFlight && !projectFlight())
		return;

	if (resumeCollision) {
		_sound.setFlightIdle();
		_flightNextFrame = now + kPilotFrameMs;
		FlightLoop::resumeAfterCollision(_flight);
		_flightStage = kPilotFlight;
	}

	showFlightFrame(true);
	sendFlightPacket();

	if ((int16)_flight.damage < 0)
		beginCrash(now);
	else
		_flightStage = kPilotFrameEnd;
}

void FlightController::finishDescentPacket(uint32 now) {
	if ((int32)(now - _flightPacketAt) < 0)
		return;

	sendFlightPacket();

	if (_flight.finishDescentFrame()) {
		_host.resetSkip();
		_flightStage = kPilotFlight;
		_flightNextFrame = now;
		debugC(1, kDebugFlight, "cblood: OORXX descent complete");
	} else {
		_flightStage = kDescent;
	}
}

void FlightController::advanceDescent(uint32 now) {
	bool sync = false;
	_flight.advanceDescent(_renderer.screen, sync);

	if (sync)
		_flightFeedbackPending = true;

	_flightPacketAt = now + kDescentPacketMs;
	_flightStage = kDescentPacket;
}

bool FlightController::projectFlight() {
	const FlightLoop::ProjectionResult result = FlightLoop::project(_flight);
	if (result == FlightLoop::kProjected)
		return true;

	_flightFeedbackPending = true;
	_sound.startFlightCollision();
	FlightLoop::applyCollision(_flight);
	_flightFatal = result == FlightLoop::kFatalCollision;
	_flightStage = kCollisionSound;
	return false;
}

void FlightController::beginCrash(uint32 now) {
	_sound.setFlightCrash();
	_flight.defenseProgress = 9;
	_crashStart = now;
	_crashFrame = 0;
	_flightStage = kCrashNoise;
	debugC(1, kDebugFlight, "cblood: OORXX crash started");
}

void FlightController::flightEvent(const Common::Event &event) {
	switch (event.type) {
	case Common::EVENT_FOCUS_LOST:
	case Common::EVENT_MAINMENU:
		_flightButtons = 0;
		_flight.motion.buttons = 0;
		_flightMousePendingX = _flightMousePendingY = _flightMouseFraction = 0;
		break;
	case Common::EVENT_MOUSEMOVE:
		_flightMousePendingX += event.relMouse.x;
		_flightMousePendingY += scaleMouseY(event.relMouse.y, _renderer.stretchBorder(), _flightMouseFraction);
		break;
	case Common::EVENT_RBUTTONDOWN:
		_flightButtons |= FlightControl::kAccelerate;
		break;
	case Common::EVENT_RBUTTONUP:
		_flightButtons |= FlightControl::kAccelerateUp;
		break;
	case Common::EVENT_LBUTTONDOWN:
		_flightButtons |= FlightControl::kBrake;
		break;
	case Common::EVENT_LBUTTONUP:
		_flightButtons |= FlightControl::kBrakeUp;
		break;
	default:
		break;
	}
}

} // namespace CBlood
