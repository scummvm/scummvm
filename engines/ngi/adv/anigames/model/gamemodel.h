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
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#ifndef NGI_ADV_ANIGAMES_MODEL_GAMEMODEL_H
#define NGI_ADV_ANIGAMES_MODEL_GAMEMODEL_H

#include "common/stream.h"
#include "ngi/adv/anigames/model/events.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/office.h"
#include "ngi/adv/anigames/model/scenario.h"
#include "ngi/adv/anigames/model/status.h"
#include "ngi/adv/anigames/model/yeardata.h"

namespace NGI {

namespace AniGames {

// What runs every frame and is saved together (Game_update 421720, Game_serialize 4215B0)
class GameModel {
public:
	struct Parts {
		GameClock *_clock = nullptr;
		Grid *_grid = nullptr;
		LeoStatus *_leo = nullptr;
		MapObjects *_objects = nullptr;
		Funds *_funds = nullptr;
		YearData *_year = nullptr;
		AdviserOffice *_office = nullptr;
		ScenarioState *_state = nullptr;
		ScenarioEvents *_scenario = nullptr;
		FundRecords *_records = nullptr;
		Deals *_deals = nullptr;
		EndCheck *_end = nullptr;
		EventQueue *_events = nullptr;
		const MiscConstants *_misc = nullptr;
	};

	// The screens: the map view moves with the frame, the saved game keeps their parts
	class Host : public EventQueue::Host {
	public:
		enum Part {
			kSelection = 0,
			kMapView = 1,
			kMapState = 2
		};

		virtual void updateMapView() = 0;
		virtual void savePart(Part part, Common::WriteStream &stream) = 0;
		virtual void loadPart(Part part, Common::ReadStream &stream) = 0;
	};

	GameModel(const Parts &parts, Host *host) : _parts(parts), _host(host) {}

	// Game_update (421720)
	void update();
	// Game_serialize (4215B0)
	void save(Common::WriteStream &stream);
	void load(Common::ReadStream &stream);

private:
	Parts _parts;
	Host *_host;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
