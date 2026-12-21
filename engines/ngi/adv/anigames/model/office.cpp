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
#include "ngi/adv/anigames/model/office.h"

namespace NGI {

namespace AniGames {

// the problems of the advisers: key, deal and group of funds (47FD88)
struct ProblemInfo {
	const char *_key;
	int _deal;
	int _group;
};

static const ProblemInfo kProblems[] = {
	{ "prk_grt", 14, 0 },
	{ "poa", 1, 0 },
	{ "prk_rst", 13, 0 },
	{ "edu", 2, 0 },
	{ "fod_sol", 19, 0 },
	{ "fod_roe", 20, 0 },
	{ "fod_soy", 18, 0 },
	{ "fir_brk", 25, 0 },
	{ "fir_tea", 23, 0 },
	{ "gen", 26, 0 },
	{ "rsv", 28, 0 },
	{ "rei", 27, 0 },
	{ "mem_prv", 32, 0 },
	{ "mem_crp", 33, 0 },
	{ "eco", 31, 0 },
	{ "fnd_fam", 34, 1 },
	{ "fnd_crp", 34, 2 },
	{ "fnd_prv", 34, 4 },
	{ "fnd_gov", 34, 5 },
	{ "fnd_agn", 34, 3 }
};

// the accounts that the advisers of the funds look at (471BC0)
static const int kFundAccounts[5] = { 2, 3, 4, 5, 6 };

// the advisers of a group of four, by the place (471D60)
static const int kGroupOrder[8] = { 2, 1, 0, 3, 4, 5, 7, 6 };

// ProblemSchedule_parseChar (455DE0)
void ProblemSchedule::parse(const Common::String &letters, Random *random) {
	for (int i = 0; i < kYears; i++) {
		const char letter = (uint)i < letters.size() ? letters[i] : 0;
		int month = -1;

		if (letter >= '1' && letter <= '9')
			month = letter - '1';
		else if (letter >= 'a' && letter <= 'c')
			month = letter - 'a' + 9;

		_month[i] = month;
		_day[i] = random->next() % 28;
	}
}

// ProblemSchedule_isDue (455D80)
bool ProblemSchedule::isDue(const GameClock &clock) const {
	GameDate date;

	// the original reads beyond the thirty years at the end of the game
	if (clock.year() >= kYears)
		return false;

	date._year = clock.year();
	date._month = _month[date._year];
	date._day = _day[date._year];

	return clock.isDate(date);
}

// AdviserState_serialize (455B10)
void AdviserState::save(Common::WriteStream &stream) const {
	stream.writeSint32LE(_payDay);
}

void AdviserState::load(Common::ReadStream &stream) {
	_payDay = stream.readSint32LE();
}

// AdviserState_payMonthly (455A60)
void AdviserState::payMonthly() {
	Funds *funds = _adviser->office()->env()._funds;
	const int day = _adviser->office()->env()._clock->totalDays();

	if (day - _payDay > 30) {
		const int salary = _adviser->salary();

		if (funds->get(Funds::kCommon, salary) > 0)
			funds->subtract(Funds::kCommon, salary);

		_payDay = day;
	}
}

// AdviserState_resetPayDay (455AE0)
void AdviserState::resetPayDay() {
	_payDay = _adviser->office()->env()._clock->totalDays();
}

// AdviserStateIdle_tick (4557E0)
void AdviserStateIdle::tick() {
	AdviserOffice *office = _adviser->office();
	const int day = office->env()._clock->totalDays();

	if (day - _lastNotice > office->noticeDays()) {
		const int working = office->findWorkingInGroup(_adviser->index());

		if (working != -1) {
			office->env()._events->push(_adviser->event())->_param = working;
			_lastNotice = day;
		}
	}

	payMonthly();
}

// AdviserStateIdle_reset (455870)
void AdviserStateIdle::reset() {
	_lastNotice = _adviser->office()->env()._clock->totalDays();
}

// AdviserStateIdle_serialize (4558A0)
void AdviserStateIdle::save(Common::WriteStream &stream) const {
	AdviserState::save(stream);
	stream.writeSint32LE(_lastNotice);
}

void AdviserStateIdle::load(Common::ReadStream &stream) {
	AdviserState::load(stream);
	_lastNotice = stream.readSint32LE();
}

// AdviserStateSolver_tick (455970)
void AdviserStateSolver::tick() {
	const GameClock &clock = *_adviser->office()->env()._clock;

	for (uint i = 0; i < _adviser->problemCount(); i++) {
		if (!_adviser->schedule(i).isDue(clock))
			continue;

		const Problem &problem = _adviser->problem(i);

		if (problem._deal == 1)
			_adviser->prepareLeopardRescue();

		if (_adviser->canSolve(problem)) {
			_adviser->solve(problem);
			break;
		}
	}

	payMonthly();
}

// AdviserStateAdvise_getText (454750)
Common::String AdviserStateAdvise::textKey() {
	for (uint i = 0; i < _adviser->problemCount() && i < kMaxProblems; i++)
		_solvable[i] = _adviser->canSolve(_adviser->problem(i));

	if (_adviser->hasWork())
		return Common::String("advice_") + _adviser->name();

	return "problem_none";
}

// AdviserStateAdvise_isAnswerAvailable (454950)
bool AdviserStateAdvise::isAnswerAvailable(int index) const {
	return (uint)index < _adviser->problemCount() && index < kMaxProblems && _solvable[index];
}

// AdviserStateAdvise_answer (454980)
void AdviserStateAdvise::answer(int index) {
	_adviser->openDeal(_adviser->problem(index));
}

// AdviserStateAdvise_tick (4549A0)
void AdviserStateAdvise::tick() {
	AdviserOffice *office = _adviser->office();

	if (!_waiting) {
		const GameClock &clock = *office->env()._clock;

		for (uint i = 0; i < _adviser->problemCount(); i++) {
			if (_adviser->schedule(i).isDue(clock) && _adviser->canSolve(_adviser->problem(i))) {
				Event *event = office->env()._events->push(61);

				event->_param = _adviser->index();
				event->_answer = &_reply;
				_waiting = true;
				break;
			}
		}

		payMonthly();
		return;
	}

	const int reply = _reply;

	_waiting = false;

	if (reply)
		office->env()._events->push(_adviser->index() >> 2 ? 46 : 45);

	payMonthly();
}

// AdviserStateInform_isAnswerAvailable (455700)
bool AdviserStateInform::isAnswerAvailable(int index) const {
	return (uint)index < _adviser->problemCount();
}

// AdviserStateInform_answer (455720)
void AdviserStateInform::answer(int index) {
	_adviser->openFund(_adviser->problem(index));
}

// Adviser_ctor (456B20)
Adviser::Adviser(AdviserOffice *office, const char *name, int index, int slot, int event) : _office(office), _name(name), _index(index), _slot(slot), _event(event), _idle(this),
	_solver(this), _advise(this), _inform(this), _state(&_idle) {
}

// Adviser_setMode (456ED0)
void Adviser::setMode(AdviserState::Mode mode) {
	switch (mode) {
	case AdviserState::kIdle:
		_state = &_idle;
		break;

	case AdviserState::kSolver:
		_state = &_solver;
		break;

	case AdviserState::kAdvise:
		_state = &_advise;
		break;

	default:
		_state = &_inform;
		break;
	}

	_state->reset();
}

// Adviser_setup (456FE0)
void Adviser::setup(AdviserState::Mode mode, int salary, const IniFile &office) {
	setMode(mode);
	_salary = salary;
	loadProblems(office);
}

// Adviser_clearProblems (456DA0), Adviser_loadProblems (457190)
void Adviser::loadProblems(const IniFile &office) {
	_problems.clear();
	_schedules.clear();

	for (uint i = 0; i < ARRAYSIZE(kProblems); i++) {
		if (!office.hasKey(_name, kProblems[i]._key))
			continue;

		Problem problem;
		ProblemSchedule schedule;

		problem._key = kProblems[i]._key;
		problem._deal = kProblems[i]._deal;
		problem._group = kProblems[i]._group;
		_problems.push_back(problem);
		schedule.parse(office.getString(_name, kProblems[i]._key), _office->env()._random);
		_schedules.push_back(schedule);
	}
}

// Adviser_hasWork (456F60)
bool Adviser::hasWork() const {
	for (uint i = 0; i < _problems.size(); i++) {
		if (isAnswerAvailable(i))
			return true;
	}

	return false;
}

// Adviser_serialize (4573C0)
void Adviser::save(Common::WriteStream &stream) const {
	stream.writeSint32LE(_state->mode());
	_idle.save(stream);
	_solver.save(stream);
	_advise.save(stream);
	_inform.save(stream);
}

void Adviser::load(Common::ReadStream &stream) {
	const int mode = stream.readSint32LE();

	_idle.load(stream);
	_solver.load(stream);
	_advise.load(stream);
	_inform.load(stream);
	setMode((AdviserState::Mode)mode);
}

// Adviser_checkPrecondition (454E50)
bool Adviser::checkPrecondition(const Problem &problem, MapObject *&object) {
	MapObjects *objects = _office->env()._objects;
	Funds *funds = _office->env()._funds;

	object = nullptr;

	switch (problem._deal) {
	case 1:
		object = objects->find(MapObject::kPatrol, 0, 0x10000);
		break;

	case 2:
		object = objects->find(MapObject::kVillage, 0, 0x31F00000);
		break;

	case 13:
		object = objects->find(MapObject::kVillage, 0x20000, 0x40000);
		break;

	case 14:
		object = objects->find(MapObject::kVillage, 0x20000, 0xC0000);
		break;

	case 18:
		object = objects->find(MapObject::kFeedSoy, 0, 0);
		break;

	case 19:
		object = objects->find(MapObject::kFeedSalt, 0, 0);
		break;

	case 20:
		object = objects->find(MapObject::kFeedRoe, 0, 0);
		break;

	case 23:
		object = objects->find(MapObject::kFireTeam, 0, 0x10000);
		break;

	case 25:
		object = objects->find(MapObject::kFireBreak, 0, 0);
		break;

	case 26:
		object = objects->find(MapObject::kGeneral, 0, 0x10000);
		break;

	case 27:
		if (!objects->find(MapObject::kNursery, 0x10000, 0))
			object = objects->find(MapObject::kNursery, 0, 0);

		break;

	case 28:
		object = objects->find(MapObject::kReserve, 0, 0x10000);
		break;

	case 31:
		if (!objects->find(MapObject::kVillage, 0x800, 0))
			object = objects->find(MapObject::kVillage, 0, 0x30000000);

		break;

	case 32:
	case 33:
		return !_office->env()._deals->isActive(problem._deal);

	case 34: {
		int account = 0;
		int lowest = 0x7FFFFFFF;

		for (int i = 0; i < 5; i++) {
			if (funds->get(kFundAccounts[i]) < lowest) {
				account = kFundAccounts[i];
				lowest = funds->get(account);
			}
		}

		return _office->env()._records->findIdleByType(problem._group, account) != -1;
	}

	default:
		break;
	}

	return object != nullptr;
}

// Adviser_prepareScenario (455090)
bool Adviser::prepareScenario(const Problem &problem, MapObject *object) {
	ScenarioState *scenario = _office->env()._scenario;
	Grid *grid = _office->env()._grid;
	bool result = true;

	switch (problem._deal) {
	case 1:
	case 18:
	case 19:
	case 20:
	case 25:
		if (problem._deal == 1)
			scenario->_flag24 = true;

		result = findBestBlock(problem._deal);
		// no object is a crash in the original, the deal has been checked before
		if (object)
			object->setFlags(MapObject::kSelected);

		return result;

	case 27:
		scenario->_flag24 = true;
		grid->cell(57, 10)->_flags |= kCellMarked;

		if (object)
			object->setFlags(MapObject::kSelected);

		return true;

	case 2:
	case 14:
	case 28:
	case 31:
		if (object)
			object->setFlags(MapObject::kSelected);

		return true;

	case 32:
	case 33:
		scenario->_value36 = _office->env()._deals->find(problem._deal)->_yearLimit;
		return true;

	case 34: {
		Funds *funds = _office->env()._funds;
		int account = 0;
		int lowest = 0x7FFFFFFF;

		for (int i = 0; i < 5; i++) {
			if (funds->get(kFundAccounts[i]) < lowest) {
				account = kFundAccounts[i];
				lowest = funds->get(account);
			}
		}

		scenario->_value40 = account;
		scenario->_value28 = _office->env()._records->findIdleByType(problem._group, account);

		const FundRecord &record = _office->env()._records->record(scenario->_value28);

		scenario->_value32 = (record._amountMin + record._amountMax) / 2;
		return true;
	}

	default:
		return true;
	}
}

// Adviser_findBestBlock (4552A0)
bool Adviser::findBestBlock(int deal) {
	Grid *grid = _office->env()._grid;
	const DealInfo *info = _office->env()._table->find(deal);
	float best = 0.0f;
	int bestX = 0;
	int bestY = 0;

	for (int y = 0; y < 56; y++) {
		for (int x = 0; x < 56; x++) {
			if (!grid->markRegion(x, y, x + 7, y + 7, info->_objectFlag, info->_cellFlag))
				continue;

			double sum = 0.0;

			for (int cy = y; cy <= y + 7; cy++) {
				for (int cx = x; cx <= x + 7; cx++) {
					const Cell *cell = grid->cell(cx, cy);
					double value = 0.0;

					if (cell->_flags & kCellMarked) {
						switch (deal) {
						case 1:
							value = (double)cell->_netPoach + (double)cell->_leo[0];
							break;

						case 18:
						case 19:
						case 20:
							value = (double)cell->_roe[0] + (double)cell->_leo[0] + (double)cell->_deer[0];
							break;

						case 25:
							if (cell->_flags & (kCellFire1 | kCellFire2))
								value = cell->_leo[0];

							break;

						default:
							break;
						}

						sum += value;
					}
				}
			}

			const double mean = sum * 0.015625;

			if (mean > (double)best) {
				best = (float)mean;
				bestX = x;
				bestY = y;
			}

			grid->unmarkRegion(x, y, x + 7, y + 7);
		}
	}

	if (best == 0.0f)
		return false;

	grid->markRegion(bestX, bestY, bestX + 7, bestY + 7, info->_objectFlag, info->_cellFlag);
	return true;
}

// Adviser_prepareLeopardRescue (455490)
void Adviser::prepareLeopardRescue() {
	Funds *funds = _office->env()._funds;
	MapObjects *objects = _office->env()._objects;

	for (uint i = 0; i < objects->size(); i++) {
		MapObject *object = objects->at(i);

		if (object->_type != MapObject::kPatrol || !(object->_flags & MapObject::kRunning) || !object->_equip->hasNearlyExpired())
			continue;

		funds->resetPending();
		funds->add(Funds::kPendingOnce, object->_equip->priceNearlyExpired());
		funds->add(Funds::kPendingUnit, 0);
		funds->add(Funds::kPendingYear, 0);

		Funds::PayRequest request;

		request._account = 2;
		request._kind = 1;

		if (funds->canPay(request)) {
			funds->pay(request);
			object->_equip->renewNearlyExpired();
		}

		funds->resetPending();
	}
}

// Adviser_playSound (454CC0)
void Adviser::playSound(const Problem &problem) {
	int event = 0;

	switch (problem._deal) {
	case 1:
		event = 62;
		break;

	case 2:
		event = 65;
		break;

	case 13:
		event = 64;
		break;

	case 14:
		event = 63;
		break;

	case 18:
		event = 68;
		break;

	case 19:
		event = 66;
		break;

	case 20:
		event = 67;
		break;

	case 23:
		event = 70;
		break;

	case 25:
		event = 69;
		break;

	case 26:
		event = 71;
		break;

	case 27:
		event = 73;
		break;

	case 28:
		event = 72;
		break;

	default:
		return;
	}

	if (_office->env()._messages)
		_office->env()._events->push(event)->_param = _index;
}

// Adviser_canSolve (454AB0)
bool Adviser::canSolve(const Problem &problem) {
	MapObject *object;
	bool result = false;

	if (!checkPrecondition(problem, object))
		return false;

	Grid *grid = _office->env()._grid;
	ScenarioState *scenario = _office->env()._scenario;
	Common::Array<bool> marks;

	for (Cell *cell = grid->first(); cell; cell = cell->_next)
		marks.push_back((cell->_flags & kCellMarked) != 0);

	scenario->begin(problem._deal);

	if (prepareScenario(problem, object)) {
		_office->env()._host->computeCosts(problem._deal);

		const int account = _office->env()._table->find(problem._deal)->_account;
		Funds::PayRequest request;

		request._account = account;
		request._kind = 1;
		request._fromCommon = account == 1;
		result = _office->env()._funds->canPay(request);
	}

	scenario->end();

	uint index = 0;

	for (Cell *cell = grid->first(); cell; cell = cell->_next, index++) {
		if (marks[index])
			cell->_flags |= kCellMarked;
		else
			cell->_flags &= ~kCellMarked;
	}

	return result;
}

// Adviser_solve (454BB0)
void Adviser::solve(const Problem &problem) {
	MapObject *object;

	checkPrecondition(problem, object);

	Grid *grid = _office->env()._grid;
	ScenarioState *scenario = _office->env()._scenario;
	Common::Array<bool> marks;

	for (Cell *cell = grid->first(); cell; cell = cell->_next)
		marks.push_back((cell->_flags & kCellMarked) != 0);

	scenario->begin(problem._deal);
	prepareScenario(problem, object);
	_office->env()._host->computeCosts(problem._deal);

	const int account = _office->env()._table->find(problem._deal)->_account;
	Funds::PayRequest request;

	request._account = account;
	request._kind = 1;
	request._fromCommon = account == 1;
	_office->env()._funds->canPay(request);
	_office->env()._funds->pay(request);
	_office->env()._host->applyDeal(problem._deal);
	scenario->end();

	uint index = 0;

	for (Cell *cell = grid->first(); cell; cell = cell->_next, index++) {
		if (marks[index])
			cell->_flags |= kCellMarked;
		else
			cell->_flags &= ~kCellMarked;
	}

	playSound(problem);
}

// Adviser_openDeal (454DC0)
void Adviser::openDeal(const Problem &problem) {
	MapObject *object;

	checkPrecondition(problem, object);
	_office->env()._scenario->begin(problem._deal);
	prepareScenario(problem, object);
	_office->env()._host->selectDeal(problem._deal);
}

// Adviser_openFund (454E10)
void Adviser::openFund(const Problem &problem) {
	if (problem._deal == 34)
		_office->env()._scenario->_value28 = _office->env()._records->findByType(problem._group);

	_office->env()._host->selectDeal(problem._deal);
}

// Office_ctor (4563D0)
AdviserOffice::AdviserOffice(const Env &env) : _env(env) {
	static const struct {
		const char *_name;
		int _slot;
		int _event;
	} advisers[kAdvisers] = {
		{ "poachr", 6, 17 },
		{ "leoprd", 7, 18 },
		{ "fodder", 5, 19 },
		{ "forest", 4, 20 },
		{ "membrs", 2, 21 },
		{ "corpor", 1, 22 },
		{ "ecotur", 0, 23 },
		{ "goverm", 3, 24 }
	};

	for (int i = 0; i < kAdvisers; i++)
		_advisers[i].reset(new Adviser(this, advisers[i]._name, i, advisers[i]._slot, advisers[i]._event));
}

// Office_load (4565E0), Office_loadSettings (456950)
void AdviserOffice::load(const IniFile &office, int difficulty) {
	_noticeDays = 30 * office.getInt("misc", "inv_hire");

	for (int i = 0; i < kAdvisers; i++) {
		Adviser *adviser = _advisers[i].get();
		int salary[3];
		Common::Array<Common::String> letters;
		AdviserState::Mode mode = AdviserState::kIdle;

		office.getTriple(adviser->name(), "salary", salary);
		IniFile::splitTokens(office.getString(adviser->name(), "state"), " ,", letters);

		if ((uint)difficulty < letters.size() && !letters[difficulty].empty()) {
			switch (letters[difficulty][0]) {
			case 'A':
			case 'a':
				mode = AdviserState::kAdvise;
				break;

			case 'I':
			case 'i':
				mode = AdviserState::kInform;
				break;

			case 'S':
			case 's':
				mode = AdviserState::kSolver;
				break;

			default:
				break;
			}
		}

		adviser->setup(mode, salary[difficulty], office);
	}
}

// Office_onDay (456850)
void AdviserOffice::onDay() {
	const int day = _env._clock->totalDays();

	if (_lastDay == day)
		return;

	_lastDay = day;

	for (int i = 0; i < kAdvisers; i++)
		_advisers[i]->tick();
}

// Office_findWorkingInGroup (4568A0)
int AdviserOffice::findWorkingInGroup(int index) {
	const int first = index & ~3;

	for (int i = first; i < first + 4; i++) {
		if (_advisers[kGroupOrder[i]]->mode() != AdviserState::kIdle)
			return kGroupOrder[i];
	}

	return -1;
}

// Office_getYearlySalary (4568F0)
int AdviserOffice::yearlySalary() {
	int sum = 0;

	for (int i = 0; i < kAdvisers; i++) {
		if (_advisers[i]->mode() != AdviserState::kIdle)
			sum += _advisers[i]->salary();
	}

	return 12 * sum;
}

// Office_serialize (456810)
void AdviserOffice::save(Common::WriteStream &stream) const {
	stream.writeSint32LE(_lastDay);

	for (int i = 0; i < kAdvisers; i++)
		_advisers[i]->save(stream);
}

void AdviserOffice::load(Common::ReadStream &stream) {
	_lastDay = stream.readSint32LE();

	for (int i = 0; i < kAdvisers; i++)
		_advisers[i]->load(stream);
}

} // End of namespace AniGames

} // End of namespace NGI
