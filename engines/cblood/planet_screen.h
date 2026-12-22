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

#ifndef CBLOOD_PLANET_SCREEN_H
#define CBLOOD_PLANET_SCREEN_H

#include "cblood/landing.h"
#include "cblood/planet_destruction.h"
#include "cblood/planet_flight.h"
#include "cblood/planet_geophoto.h"
#include "cblood/planet_hyperspace.h"
#include "cblood/planet_scene.h"
#include "cblood/planet_window.h"
#include "cblood/screen.h"
#include "cblood/upcom_controller.h"

namespace Common {
class Serializer;
}

namespace CBlood {

class PlanetScreen : public Screen {
public:
	PlanetScreen(ScreenController &host, GameState &state, Resources &resources, Renderer &renderer,
			CockpitPanel &panel, Sound &sound);
	void initData();

	void setPlanet(uint16 coordinate);

	void enterFromMap() {
		_entry = kViewFromMap;
	}

	void enterHyperspace() {
		_entry = kMapJump;
	}

	void enterReactivation() {
		_entry = kReactivateFlight;
	}

	bool writeSave(Common::WriteStream &stream);
	bool readSavedState(Common::SeekableReadStream &stream);
	bool finishLoadedGame();
	bool canSaveUpcom() const { return _upcom.canSaveUpcom(); }

	bool canSaveView() const {
		return _scene.view == Planet::kRotating || _scene.view == Planet::kEmpty;
	}

	void syncView(Common::Serializer &s, bool map);
	bool checkSave(const byte *workspace, bool upcom);
	void syncUpcom(Common::Serializer &s) { _upcom.syncUpcom(s); }
	void resetForLoad();
	void resumeUpcom() { _upcom.resumeUpcom(); }

	bool open() override;
	void close() override;
	void handleInput() override;
	void handleEvent(const Common::Event &event) override;
	bool paletteFrame() { return _scene.paletteFrame(); }
	void update(uint32 now) override;
	void render() override;

	void tickFlightFeedback() { _pilot.tickFlightFeedback(); }
	void tickFlightInput() { _pilot.tickFlightInput(); }
	void tickUpcomScroll() { _upcom.tickUpcomScroll(); }
	bool drawWindow(DrawJob job);

private:
	void finishPlanetView();

	enum Entry {
		kViewFromCockpit,
		kViewFromMap,
		kMapJump,
		kReactivateFlight
	};

	Entry _entry = kViewFromCockpit;
	const GameOptions &_options;

	PlanetScene _scene;
	DestructionController _blast;
	GeophotoController _geophoto;
	HyperspaceController _travel;
	PlanetWindow _window;
	FlightController _pilot;
	UpcomController _upcom;
	LandingController _landing;

	bool inMission() const {
		return _pilot.active() || _landing.active() || _upcom.active();
	}
};

} // namespace CBlood

#endif
