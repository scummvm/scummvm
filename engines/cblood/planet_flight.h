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

#ifndef CBLOOD_PLANET_FLIGHT_H
#define CBLOOD_PLANET_FLIGHT_H

#include "cblood/flight_model.h"
#include "cblood/flight_scenery.h"
#include "cblood/screen.h"

namespace CBlood {

class PlanetWindow;

class FlightController : private ScreenContext {
public:
	FlightController(const ScreenContext &context, PlanetWindow &window, const GameOptions &options)
		: ScreenContext(context), _window(window), _options(options) {}

	void initData() { _flight.configure(_resources); }
	void syncFlightState(Common::Serializer &s) { _flight.syncFlightState(s); }
	const FlightModel &model() const { return _flight; }
	bool active() const { return _flightStage != kNoFlight; }

	void startFlight(uint32 selection, bool reactivation);
	void close();
	bool updateFlight(uint32 now);

	void flightEvent(const Common::Event &event);
	void tickFlightInput();
	void tickFlightFeedback();

private:
	enum FlightStage {
		kNoFlight,
		kLandingSpeech,
		kReactivationSpeech,
		kDescentWait,
		kDescent,
		kDescentPacket,
		kPilotFlight,
		kPilotFrameEnd,
		kCollisionSound,
		kCrashNoise,
		kSceneryApproach,
		kSceneryWipe,
		kSceneryComplete
	};

	void prepareViewport();
	void resetPilotInput();
	void previewReactivation();
	void finishFlight();

	void updateCrash(uint32 now);
	void updateScenery(uint32 now);
	void updatePilot(uint32 now);
	void waitForSpeech(uint32 now);
	void updateFlightFrame(uint32 now);
	void finishDescentPacket(uint32 now);
	void advanceDescent(uint32 now);
	bool projectFlight();
	void beginCrash(uint32 now);
	void showFlightFrame(bool steer);
	void sendFlightPacket();

	void beginScenery(uint32 now);
	void beginSceneryWipe(uint32 now);

	PlanetWindow &_window;
	const GameOptions &_options;
	FlightModel _flight = {};
	FlightStage _flightStage = kNoFlight;
	bool _landingVoice = false;
	bool _flightFatal = false;
	bool _flightFeedbackPending = false;
	int _flightFeedbackFrames = -1;
	byte _flightButtons = 0;
	int _flightMousePendingX = 0, _flightMousePendingY = 0;
	uint32 _flightPacketAt = 0;
	int _flightMouseX = FlightState::kMouseCenterX;
	int _flightMouseY = FlightState::kMouseCenterY;
	int _flightMouseFraction = 0;
	uint32 _flightNextFrame = 0;

	uint32 _crashStart = 0;
	uint _crashFrame = 0;

	bool _sceneryReady = false, _sceneryResume = false;
	FlightScenery::Wipe _wipe;
};

} // namespace CBlood

#endif
