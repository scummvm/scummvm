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

#ifndef NGI_ADV_ANIGAMES_MODEL_SCENARIO_H
#define NGI_ADV_ANIGAMES_MODEL_SCENARIO_H

#include "common/stream.h"
#include "ngi/adv/anigames/model/fire.h"

namespace NGI {

namespace AniGames {

class IniFile;

// The dated events of the game: the numbers of scenario.cod (ScenarioEvents_loadCod 442340)
struct ScenarioParams {
	bool _winOn = false;
	bool _defenceOn = false;
	bool _generalOn = false;
	bool _fireOn = false;
	bool _burnOn = false;
	bool _epizooticOn = false;
	bool _parksOn = false;

	GameDate _defenceDate[2];
	int _defenceMembers = 0;
	GameDate _winDate[3];
	GameDate _generalDate[2];
	int _fireMembers = 0;
	int _firePeriod = 0;
	int _fireDefer = 0;
	int _burnPeriod = 0;
	int _epizooticPeriod = 0;
	int _parksPeriod = 0;
	GameDate _photoDate[2];
	int _photoGoal = 0;
	int _photoMembers = 0;
	GameDate _boatDate;
	GameDate _talkDate[3];
	int _prize[3] = { 0, 0, 0 };
};

// The events of the scenario (ScenarioEvents 482C94, ctor 4422C0)
class ScenarioEvents {
public:
	struct Env {
		const GameClock *_clock = nullptr;
		MapObjects *_objects = nullptr;
		Funds *_funds = nullptr;
		EventQueue *_events = nullptr;
		Fire *_fire = nullptr;
		LeoStatus *_leo = nullptr;
		MathConstants *_math = nullptr;
		Grid *_grid = nullptr;
		DealTable *_deals = nullptr;
		Random *_random = nullptr;
	};

	explicit ScenarioEvents(const Env &env) : _env(env) {}

	// ScenarioEvents_loadCod (442340): the parameters and the start of the state
	void load(const IniFile &scenario);
	// ScenarioEvents_tick (442B60), once a day
	void tick();

	// ScenarioEvents_serialize (442A50)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	const ScenarioParams &params() const { return _params; }

	// the answers of the dialogs to the events (dword_483170 to dword_483180)
	int _winAnswer = 0;
	int _defenceAnswer = 0;
	int _fireAnswer = 0;
	int _epizooticAnswer = 0;
	int _giftAnswer = 0;

private:
	void tickWin();
	void tickDefence();
	void tickGeneral();
	void tickFire();
	void tickBurn();
	void tickEpizootic();
	void tickParks();
	void tickPhoto();
	void tickGift(int &state, const GameDate &date, int offer, int success);

	// Deal_priceDefence (439790), Deal_priceVacc (439840), Parks_countClosed (438BF0)
	int priceDefence();
	int priceEpizootic();
	int closeParks();

	bool isDate(const GameDate &date) const { return _env._clock->isDate(date); }
	Event *push(int id) { return _env._events->push(id); }
	// the date of a yearly or monthly event moves on by a period of months
	void nextDate(GameDate &date, int months);

	Env _env;
	ScenarioParams _params;

	// the state of the events: 0 waits for the date, 1 asked, 2 done
	int _lastDay = 0;
	int _defenceState = 0;
	int _winState = 0;
	int _generalState = 0;
	int _fireState = 0;
	int _epizooticState = 0;
	int _photoState = 0;
	int _boatState = 0;
	int _talkState[3] = { 0, 0, 0 };
	int _winRound = 0;
	int _photoRound = 0;
	GameDate _fireDate;
	Fire::Start _fireStart;
	GameDate _burnDate;
	Fire::Start _burnStart;
	GameDate _epizooticDate;
	GameDate _parksDate;

	// dword_48318C and dword_4831A8: the price that was asked
	int _winPrice = 0;
	int _epizooticPrice = 0;
	// dword_483184 and dword_483188: the objects of the events of food and defence
	MapObject *_foodObject = nullptr;
	MapObject *_defenceObject = nullptr;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
