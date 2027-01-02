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

#ifndef CBLOOD_COCKPIT_PANEL_H
#define CBLOOD_COCKPIT_PANEL_H

#include "cblood/game_clock.h"
#include "cblood/hand.h"
#include "cblood/screen.h"

namespace Common {
class Serializer;
}

namespace CBlood {

class CockpitPanel {
public:
	CockpitPanel(ScreenController &host, GameState &state, Resources &resources, Renderer &renderer);

	enum Readout {
		kLocation,
		kMapPointer,
		kMapTarget,
		kReadoutCount
	};

	enum Axis {
		kX,
		kY
	};

	enum {
		kOorxxFullyVisible = 57,
		kOorxxSettled = 59
	};

	void initData();
	bool hit(ShipControl control) const;

	void setCoordinates(Readout display, uint16 coordinates);
	void setCoordinate(Readout display, Axis axis, byte value);
	void drawCoordinates(Readout display);
	void clearLocation();

	void tickClock();
	void updateButtons(uint16 requested);

	void resetForLoad();
	void syncPanel(Common::Serializer &s);

	void draw(DrawJob job, int button);
	void stepDisintegrPalette();
	void queueFlightStrip(uint16 offset, uint16 columns, uint frame);

	Hand hand;
	GameClock clock;

	bool handCountersEnabled = true;
	uint16 buttonMask;

	uint16 upcomReplyCounter = 0;
	uint16 frameWait = 0;
	uint16 revealFrame;

private:
	enum {
		kDigitBytes = 6,
		kControlBytes = 8
	};

	byte _digits[kReadoutCount][2][kDigitBytes];
	byte _controls[kShipControlCount][kControlBytes];

	ScreenController &_host;
	GameState &_state;
	Resources &_resources;
	Renderer &_renderer;

	uint16 _disintegrBase = 0, _disintegrPhase = 0;

	uint16 _stripOffset = 0, _stripColumns = 0;
	uint _stripFrame = 0;
};

} // namespace CBlood

#endif
