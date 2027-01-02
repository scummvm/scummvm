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

#ifndef CBLOOD_LANDING_H
#define CBLOOD_LANDING_H

#include "cblood/screen.h"

namespace CBlood {

struct FlightModel;
class PlanetWindow;
class UpcomController;

class LandingController : private ScreenContext {
public:
	LandingController(const ScreenContext &context, PlanetWindow &window, UpcomController &upcom,
			const FlightModel &flight)
		: ScreenContext(context),
		  _window(window),
		  _upcom(upcom),
		  _flight(flight) {}

	bool active() const { return _stage != kClosed; }
	void close() { _stage = kClosed; }
	void beginContact();
	void update();

private:
	enum Stage {
		kClosed,
		kContactRejected,
		kContactLanding,
		kTeleportSpeech
	};

	void teleportAlienDown();
	void handleLanding();

	PlanetWindow &_window;
	UpcomController &_upcom;
	const FlightModel &_flight;
	Stage _stage = kClosed;
};

} // namespace CBlood

#endif
