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

#include "ngi/adv/anigames/inifile.h"
#include "ngi/adv/anigames/model/fpu.h"
#include "ngi/adv/anigames/model/scenario.h"

namespace NGI {

namespace AniGames {

// the months of a burning, dword_470F38
static const int kBurnMonths[4] = { 4, 5, 8, 9 };

// the zones of the prey for the shot of an epizootic: the flag of the cells
static const uint32 kZoneFlags[3] = { kCellOverflowMusk, kCellOverflowRoe, kCellOverflowDeer };

// a date of scenario.cod is day, month, year from 1
static GameDate readDate(const IniFile &ini, const char *section, const char *key) {
	int values[3];
	GameDate date;

	ini.getTriple(section, key, values);
	date._year = values[2] - 1;
	date._month = values[1] - 1;
	date._day = values[0] - 1;

	return date;
}

// ScenarioEvents_loadCod (442340)
void ScenarioEvents::load(const IniFile &ini) {
	_params._winOn = ini.getInt("win", "on") != 0;
	_params._defenceOn = ini.getInt("def", "on") != 0;
	_params._generalOn = ini.getInt("gen", "on") != 0;
	_params._fireOn = ini.getInt("fir", "on") != 0;
	_params._burnOn = ini.getInt("bur", "on") != 0;
	_params._epizooticOn = ini.getInt("epz", "on") != 0;
	_params._parksOn = ini.getInt("prk", "on") != 0;

	_params._defenceDate[0] = readDate(ini, "def", "date1");
	_params._defenceDate[1] = readDate(ini, "def", "date2");
	_params._defenceMembers = ini.getInt("def", "mems");
	_params._winDate[0] = readDate(ini, "win", "date1");
	_params._winDate[1] = readDate(ini, "win", "date2");
	_params._winDate[2] = readDate(ini, "win", "date3");
	_params._generalDate[0] = readDate(ini, "gen", "date1");
	_params._generalDate[1] = readDate(ini, "gen", "date2");
	_fireDate = readDate(ini, "fir", "date");
	_params._fireMembers = ini.getInt("fir", "mems");
	_params._firePeriod = ini.getInt("fir", "period");
	_params._fireDefer = ini.getInt("fir", "defer");
	_burnDate = readDate(ini, "bur", "date");
	_params._burnPeriod = ini.getInt("bur", "period");
	_epizooticDate = readDate(ini, "epz", "date");
	_params._epizooticPeriod = ini.getInt("epz", "period");
	_parksDate = readDate(ini, "prk", "date");
	_params._parksPeriod = ini.getInt("prk", "period");
	_params._photoDate[0] = readDate(ini, "gph", "date1");
	_params._photoDate[1] = readDate(ini, "gph", "date2");
	_params._photoGoal = ini.getInt("gph", "goal");
	_params._photoMembers = ini.getInt("gph", "mems");
	_params._boatDate = readDate(ini, "gbo", "date");
	_params._talkDate[0] = readDate(ini, "gt1", "date");
	_params._talkDate[1] = readDate(ini, "gt2", "date");
	_params._talkDate[2] = readDate(ini, "gt3", "date");
	_params._prize[0] = ini.getInt("gt1", "prize");
	_params._prize[1] = ini.getInt("gt2", "prize");
	_params._prize[2] = ini.getInt("gt3", "prize");

	_winAnswer = 0;
	_defenceAnswer = 0;
	_fireAnswer = 0;
	_epizooticAnswer = 0;
	_giftAnswer = 0;
	_winPrice = 0;
	_epizooticPrice = 0;
	_foodObject = _env._objects->find(MapObject::kFoodEvent, 0, 0);
	_defenceObject = _env._objects->find(MapObject::kDefence, 0, 0);

	_lastDay = 0;
	_winRound = 0;
	_photoRound = 0;
	_fireStart = Fire::Start();
	_fireStart._mode = 2;
	_fireStart._x = -1;
	_fireStart._y = -1;
	_burnStart = Fire::Start();
	_burnStart._mode = 1;
	_burnStart._x = -1;
	_burnStart._y = -1;
	_defenceState = _winState = _generalState = _fireState = _epizooticState = 0;
	_photoState = _boatState = 0;
	_talkState[0] = _talkState[1] = _talkState[2] = 0;
}

void ScenarioEvents::nextDate(GameDate &date, int months) {
	date._month += months;

	if (date._month >= 12) {
		date._year += date._month / 12;
		date._month %= 12;
	}

	date._day = _env._random->next() % 28;
}

// Deal_priceDefence (439790)
int ScenarioEvents::priceDefence() {
	const DealInfo *deal = _env._deals->find(30);
	int price = 0;

	for (Cell *cell = _env._grid->first(); cell; cell = cell->_next) {
		if (!(cell->_flags & kCellValid) || !(cell->_roe[0] > 0.0f || cell->_deer[0] > 0.0f))
			continue;

		if (!(cell->_flags & kCellSoyFood))
			price += deal->_onceCost;

		if (!(cell->_flags & kCellFodder))
			price += deal->_yearCost;
	}

	return roundToInt((double)price * (double)_env._math->_cellArea100 * 0.001);
}

// Deal_priceVacc (439840)
int ScenarioEvents::priceEpizootic() {
	const DealInfo *deal = _env._deals->find(29);
	int price = 0;

	for (Cell *cell = _env._grid->first(); cell; cell = cell->_next) {
		if (cell->_flags & (kCellOverflowMusk | kCellOverflowRoe | kCellOverflowDeer))
			price += deal->_onceCost;
	}

	return roundToInt((double)price * (double)_env._math->_cellArea100 * 0.001);
}

// Parks_countClosed (438BF0)
int ScenarioEvents::closeParks() {
	int count = 0;

	for (uint i = 0; i < _env._objects->size(); i++) {
		MapObject *object = _env._objects->at(i);

		if (object->_type == MapObject::kVillage && (object->_flags & MapObject::kDeerPark) && !(object->_flags & 0xC0000)) {
			object->clearFlags(MapObject::kDeerPark);
			count++;
			_env._leo->add(-1);
		}
	}

	return count;
}

// ScenarioEvents_tickWin (442E10)
void ScenarioEvents::tickWin() {
	if (!_foodObject || (_foodObject->_flags & MapObject::kRunning))
		return;

	if (_winState == 0) {
		if (!isDate(_params._winDate[_winRound]))
			return;

		_foodObject->setFlags(0x80000000);
		_winPrice = priceDefence();

		Event *event = push(8);

		event->_answer = &_winAnswer;
		event->_price = _winPrice;
		_winState = 1;

		return;
	}

	if (_winState != 1)
		return;

	_winRound++;
	_winState = _winRound < 3 ? 0 : 2;

	if (_winAnswer && _env._funds->get(Funds::kMembers) >= _winPrice) {
		push(9);
		push(76);
		_foodObject->setFlags(MapObject::kHalted);
	} else {
		push(10);
		_foodObject->clearFlags(MapObject::kHalted);
	}

	_foodObject->start();
}

// ScenarioEvents_tickDefence (442FD0)
void ScenarioEvents::tickDefence() {
	if (!_defenceObject || (_defenceObject->_flags & MapObject::kRunning))
		return;

	if (_defenceState == 0) {
		if (!isDate(_params._defenceDate[0]))
			return;

		_defenceState = 1;
		push(11)->_answer = &_defenceAnswer;

		return;
	}

	if (_defenceState != 1 || !isDate(_params._defenceDate[1]))
		return;

	_defenceState = 2;

	if (_defenceAnswer) {
		if (_env._funds->get(Funds::kMembers) >= _params._defenceMembers) {
			push(12);
			push(77);

			return;
		}

		push(13);
	} else {
		push(14);
	}

	_defenceObject->start();
}

// ScenarioEvents_tickGen (443100)
void ScenarioEvents::tickGeneral() {
	MapObjects *objects = _env._objects;

	if (_generalState == 0) {
		if (!isDate(_params._generalDate[0]))
			return;

		if (objects->find(MapObject::kGeneral, MapObject::kRunning, 0)) {
			_generalState = 2;
		} else {
			_generalState = 1;
			push(15);
		}

		return;
	}

	if (_generalState != 1 || !isDate(_params._generalDate[1]))
		return;

	_generalState = 2;

	if (!objects->find(MapObject::kGeneral, MapObject::kRunning, 0)) {
		push(16);
		_env._math->setLeopardFactor(1);

		MapObject *object = objects->find(MapObject::kGeneral, 0, 0);

		if (object)
			object->setFlags(MapObject::kHalted);
	}
}

// ScenarioEvents_tickFire (443200)
void ScenarioEvents::tickFire() {
	switch (_fireState) {
	case 0:
		if (!isDate(_fireDate))
			return;

		_env._fire->start(_fireStart);

		if (_fireStart._chosen) {
			_fireState = 2;
		} else if (_env._objects->find(MapObject::kFireTeam, MapObject::kRunning, 0)) {
			_fireState = 2;
			_fireStart._stay = 1;
		} else {
			_fireState = 1;

			Event *event = push(1);

			event->_price = _params._fireMembers;
			event->_mems = _params._fireMembers;
			event->_answer = &_fireAnswer;
		}

		break;

	case 1:
		_fireState = 2;

		if (_fireAnswer) {
			if (_env._funds->get(Funds::kMembers) < _params._fireMembers) {
				push(3);
			} else {
				push(2)->_price = _params._fireMembers;
				push(74);
				_fireStart._stay = 1;
			}
		} else {
			push(4);
		}

		break;

	case 2: {
		int months = _params._firePeriod;

		_fireState = 0;

		if (_fireStart._chosen)
			months = _params._fireDefer + _params._firePeriod;
		else
			_env._fire->spread(_fireStart);

		_fireDate._year += months;
		_fireDate._day = _env._random->next() % 28;
		_fireStart._x = -1;
		_fireStart._y = -1;
		_fireStart._stay = 0;
		break;
	}

	default:
		break;
	}
}

// the burning of the forest, in ScenarioEvents_tick (442B60)
void ScenarioEvents::tickBurn() {
	if (!isDate(_burnDate))
		return;

	_env._fire->start(_burnStart);
	_env._fire->spread(_burnStart);

	_burnDate._year += _params._burnPeriod;
	_burnDate._month = kBurnMonths[_env._random->next() % 4];
	_burnDate._day = _env._random->next() % 28;
	_burnStart._y = -1;
	_burnStart._x = -1;
	_burnStart._stay = 0;
}

// ScenarioEvents_tickEpizootic (443460)
void ScenarioEvents::tickEpizootic() {
	switch (_epizooticState) {
	case 0:
		if (!isDate(_epizooticDate))
			return;

		if (_env._fire->hasTarget()) {
			_epizooticPrice = priceEpizootic();
			_epizooticState = 1;

			Event *event = push(5);

			event->_price = _epizooticPrice;
			event->_answer = &_epizooticAnswer;
		} else {
			_epizooticState = 4;
		}

		break;

	case 1:
		if (_epizooticAnswer && _env._funds->get(Funds::kMembers) >= _epizooticPrice) {
			_epizooticState = 4;
			_env._fire->applyEpizootic();
			push(7);
			push(75);
		} else {
			_epizooticState = 2;
		}

		break;

	case 2:
		_epizooticState = 3;
		push(6)->_answer = &_epizooticAnswer;
		break;

	case 3:
		_epizooticState = 4;

		if (_epizooticAnswer) {
			for (Cell *cell = _env._grid->first(); cell; cell = cell->_next) {
				if (!(cell->_flags & (kCellOverflowMusk | kCellOverflowRoe | kCellOverflowDeer)))
					continue;

				for (int i = 0; i < 3; i++) {
					if (!(cell->_flags & kZoneFlags[i]))
						continue;

					float *count = i == 0 ? &cell->_musk[0] : (i == 1 ? &cell->_roe[0] : &cell->_deer[0]);

					*count = (float)((double)_env._math->_prey[i]._epizootic[2] * *count);
				}
			}
		} else {
			_env._fire->findTarget();
		}

		break;

	case 4:
		_epizooticState = 0;
		nextDate(_epizooticDate, _params._epizooticPeriod);
		break;

	default:
		break;
	}
}

// ScenarioEvents_tickParks (443670)
void ScenarioEvents::tickParks() {
	if (!isDate(_parksDate))
		return;

	const int closed = closeParks();

	if (closed > 0)
		push(47)->_count = closed;

	nextDate(_parksDate, _params._parksPeriod);
}

// ScenarioEvents_tickPhoto (443760)
void ScenarioEvents::tickPhoto() {
	if (_photoState == 0) {
		if (!isDate(_params._photoDate[_photoRound]))
			return;

		_photoState = 1;

		Event *event = push(25);

		event->_answer = &_giftAnswer;
		event->_members = _params._photoMembers;
		event->_goal = _params._photoGoal;

		return;
	}

	if (_photoState != 1)
		return;

	_photoRound++;
	_photoState = _photoRound < 2 ? 0 : 2;

	if (_giftAnswer)
		push(40);
}

// the boat and talk offers: ScenarioEvents_tick (442B60), ScenarioEvents_tickTalk3 (443890)
void ScenarioEvents::tickGift(int &state, const GameDate &date, int offer, int success) {
	if (state == 0) {
		if (!isDate(date))
			return;

		state = 1;
		push(offer)->_answer = &_giftAnswer;
	} else if (state == 1) {
		state = 2;

		if (_giftAnswer)
			push(success);
	}
}

// ScenarioEvents_tick (442B60)
void ScenarioEvents::tick() {
	const int day = _env._clock->totalDays();

	if (_lastDay == day)
		return;

	_lastDay = day;

	if (_params._winOn)
		tickWin();

	if (_params._defenceOn)
		tickDefence();

	if (_params._generalOn)
		tickGeneral();

	if (_params._fireOn)
		tickFire();

	if (_params._burnOn)
		tickBurn();

	if (_params._epizooticOn)
		tickEpizootic();

	if (_params._parksOn)
		tickParks();

	tickPhoto();
	tickGift(_boatState, _params._boatDate, 28, 41);
	tickGift(_talkState[0], _params._talkDate[0], 31, 42);
	tickGift(_talkState[1], _params._talkDate[1], 34, 43);
	tickGift(_talkState[2], _params._talkDate[2], 37, 44);
}

static void writeDate(Common::WriteStream &stream, const GameDate &date) {
	stream.writeSint32LE(date._year);
	stream.writeSint32LE(date._month);
	stream.writeSint32LE(date._day);
}

static void readDate(Common::ReadStream &stream, GameDate &date) {
	date._year = stream.readSint32LE();
	date._month = stream.readSint32LE();
	date._day = stream.readSint32LE();
}

static void writeStart(Common::WriteStream &stream, const Fire::Start &start) {
	stream.writeSint32LE(start._mode);
	stream.writeSint32LE(start._x);
	stream.writeSint32LE(start._y);
	stream.writeSint32LE(start._chosen);
	stream.writeSint32LE(start._stay);
}

static void readStart(Common::ReadStream &stream, Fire::Start &start) {
	start._mode = stream.readSint32LE();
	start._x = stream.readSint32LE();
	start._y = stream.readSint32LE();
	start._chosen = stream.readSint32LE();
	start._stay = stream.readSint32LE();
}

// the pointer of the second base class, the first word of the serialized object
static const int kBaseTable = 0x470F48;

// ScenarioEvents_serialize (442A50)
void ScenarioEvents::save(Common::WriteStream &stream) const {
	const int states[11] = { _lastDay, _defenceState, _winState, _generalState, _fireState, _epizooticState, _photoState, _boatState, _talkState[0], _talkState[1], _talkState[2] };

	stream.writeSint32LE(kBaseTable);

	for (int i = 0; i < 11; i++)
		stream.writeSint32LE(states[i]);

	stream.writeSint32LE(_parksDate._day);
	stream.writeSint32LE(_winRound);
	writeDate(stream, _fireDate);
	writeStart(stream, _fireStart);
	writeDate(stream, _burnDate);
	writeStart(stream, _burnStart);
	writeDate(stream, _epizooticDate);
	stream.writeSint32LE(_parksDate._year);
	stream.writeSint32LE(_parksDate._month);
}

void ScenarioEvents::load(Common::ReadStream &stream) {
	int *states[11] = { &_lastDay, &_defenceState, &_winState, &_generalState, &_fireState, &_epizooticState, &_photoState, &_boatState, &_talkState[0], &_talkState[1], &_talkState[2] };

	stream.readSint32LE();

	for (int i = 0; i < 11; i++)
		*states[i] = stream.readSint32LE();

	_parksDate._day = stream.readSint32LE();
	_winRound = stream.readSint32LE();
	readDate(stream, _fireDate);
	readStart(stream, _fireStart);
	readDate(stream, _burnDate);
	readStart(stream, _burnStart);
	readDate(stream, _epizooticDate);
	_parksDate._year = stream.readSint32LE();
	_parksDate._month = stream.readSint32LE();
}

} // End of namespace AniGames

} // End of namespace NGI
