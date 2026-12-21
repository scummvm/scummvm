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
#include "ngi/adv/anigames/model/funds.h"

namespace NGI {

namespace AniGames {

static const AccountKind kAccountKinds[] = {
	{ 1, -1, "desc_acc_com", 128, 63 },
	{ 2, 4, "desc_acc_poa", 129, 64 },
	{ 3, 7, "desc_acc_edu", 130, 65 },
	{ 4, 5, "desc_acc_evi", 131, 66 },
	{ 5, 7, "desc_acc_fir", 132, 67 },
	{ 6, 5, "desc_acc_fod", 133, 68 }
};

// Account_kindIndex (43BF60)
const AccountKind *accountKind(int id) {
	for (uint i = 0; i < ARRAYSIZE(kAccountKinds); i++) {
		if (kAccountKinds[i]._id == id)
			return &kAccountKinds[i];
	}

	return nullptr;
}

Funds::Funds() {
	for (int i = 0; i < kAccounts; i++)
		_balance[i] = 0;
}

void Funds::removeObserver(Observer *observer) {
	for (uint i = 0; i < _observers.size(); i++) {
		if (_observers[i] == observer) {
			_observers.remove_at(i);
			break;
		}
	}
}

void Funds::notify() {
	for (uint i = 0; i < _observers.size(); i++)
		_observers[i]->onFundsChanged(this);
}

void Funds::spend(int account, int amount) {
	_balance[account] -= amount;

	if (amount != 0) {
		_spent += amount;
		notify();
	}
}

// Funds_subtract (43D150)
void Funds::subtract(int account, int amount) {
	spend(account, amount);
}

// Funds_add (43D1A0)
void Funds::add(int account, int amount) {
	_balance[account] += amount;

	if (amount != 0) {
		if (account == kPendingOnce)
			_lastOnce = amount;
		else if (account == kPendingUnit)
			_lastUnit = amount;

		notify();
	}
}

// Funds_drain (43D210)
void Funds::drain(int account) {
	spend(account, get(account));
}

// Funds_resetPending (43D2C0)
void Funds::resetPending() {
	drain(kPendingOnce);
	drain(kPendingUnit);
	drain(kPendingYear);
}

// Funds_loadFinanceCod (43CF30)
void Funds::loadInitial(const IniFile &finance, int difficulty) {
	static const char *const kNames[8] = { "com", "poa", "edu", "evi", "fir", "fod", "mem", "cor" };

	for (int i = 0; i < 8; i++) {
		int values[3];

		finance.getTriple("initial", kNames[i], values);

		const int account = i + 1;

		spend(account, get(account));
		add(account, values[difficulty]);
	}

	drain(kPendingUnit);
	drain(kPendingOnce);
	drain(kPendingYear);
	_spent = 0;
}

// Funds_canPay (43D390)
bool Funds::canPay(PayRequest &request) const {
	const int common = get(kCommon);
	const int own = get(request._account);
	const int once = get(kPendingOnce);
	const int unit = get(kPendingUnit);
	const int year = get(kPendingYear);

	request._common = common;
	request._commonShort = 0;
	request._own = own;
	request._ownShort = 0;

	if (request._kind == 1)
		request._common = common + year;
	else
		request._own = own + year;

	if (request._fromCommon) {
		request._common = request._common - (once + unit);
	} else {
		const int left = request._own - (once + unit);

		request._own = left;

		if (left < 0) {
			request._ownShort = -left;
			request._common = left + request._common;
			request._own = 0;
		}
	}

	if (request._common < 0) {
		request._commonShort = -request._common;
		request._common = 0;
	}

	return request._commonShort == 0;
}

// Funds_pay (43D460)
void Funds::pay(PayRequest &request) {
	canPay(request);

	if (request._kind) {
		add(request._kind, get(kPendingYear));
		subtract(kPendingYear, get(kPendingYear));
	}

	if (request._ownShort) {
		spend(request._account, get(kPendingUnit) - request._ownShort + get(kPendingOnce));
		spend(kCommon, request._ownShort - get(kPendingUnit));
	} else {
		spend(request._fromCommon ? (int)kCommon : request._account, get(kPendingOnce));
	}

	spend(kPendingOnce, get(kPendingOnce));
	spend(kPendingUnit, get(kPendingUnit));
}

// Funds_serialize (43D260)
void Funds::save(Common::WriteStream &stream) const {
	stream.writeSint32LE(_lastOnce);

	for (int i = 0; i < 11; i++)
		stream.writeSint32LE(_balance[i]);
}

void Funds::load(Common::ReadStream &stream) {
	_lastOnce = stream.readSint32LE();

	for (int i = 0; i < 11; i++)
		_balance[i] = stream.readSint32LE();

	notify();
}

// Funds_load (44B1E0)
void FundRecords::load(const IniFile &funds) {
	for (int i = 0; i < kCount; i++) {
		const Common::String section = Common::String::format("fund_%02d", i + 1);
		FundRecord &r = _records[i];

		r._minChance = funds.getFloat(section.c_str(), "p_min");
		r._maxChance = funds.getFloat(section.c_str(), "p_max");
		r._breakChance = funds.getFloat(section.c_str(), "p_brk");
		r._stopChance = funds.getFloat(section.c_str(), "p_stp");
		r._weight[2] = funds.getFloat(section.c_str(), "p_poa");
		r._weight[3] = funds.getFloat(section.c_str(), "p_edu");
		r._weight[4] = funds.getFloat(section.c_str(), "p_evi");
		r._weight[5] = funds.getFloat(section.c_str(), "p_fir");
		r._weight[6] = funds.getFloat(section.c_str(), "p_fod");
		r._amountMin = funds.getInt(section.c_str(), "a_min");
		r._amountMax = funds.getInt(section.c_str(), "a_max");
		r._costFactor = funds.getFloat(section.c_str(), "a_cst");
		r._waitDays = 30 * funds.getInt(section.c_str(), "t_wai");
		r._payDays = 30 * funds.getInt(section.c_str(), "t_pay");
		r._breakDays = 30 * funds.getInt(section.c_str(), "t_brk");
		r._yearly = funds.getInt(section.c_str(), "yearly");

		const Common::String type = funds.getString(section.c_str(), "type");

		r._type = FundRecord::kNone;

		if (type == "FAML")
			r._type = FundRecord::kFamily;
		else if (type == "CORP")
			r._type = FundRecord::kCorporation;
		else if (type == "AGNC")
			r._type = FundRecord::kAgency;
		else if (type == "PRIV")
			r._type = FundRecord::kPrivate;
		else if (type == "GVRM")
			r._type = FundRecord::kGovernment;
	}

	reset();
}

// Funds_reset (44B7B0)
void FundRecords::reset() {
	for (int i = 0; i < kCount; i++) {
		FundRecord &r = _records[i];

		r._state = 0;
		r._kind = 0;
		r._amount = 0;
		r._startDay = 0;
		r._waitEnd = 0;
		r._payEnd = 0;
		r._nextDate = 0;
		r._installments = 0;
		r._installmentCount = 0;
		r._paidSum = 0;
	}
}

// Funds_getInstallmentCost (44A200)
int FundRecords::installmentCost(int index, int amount) const {
	return roundToInt((double)amount * _records[index]._costFactor + 0.5);
}

// Funds_getAcceptProbability (44A230)
double FundRecords::acceptProbability(int index, int amount) const {
	const FundRecord &r = _records[index];
	const float weight = r._kind >= 0 && r._kind < 7 ? r._weight[r._kind] : 0.0f;
	const float low = (float)((double)r._minChance * weight);
	const double high = (double)r._maxChance * weight;
	const float amountMin = (float)r._amountMin;
	const float amountMax = (float)r._amountMax;
	const float lowEdge = (float)((double)amountMin * (double)0.8f);
	const float highEdge = (float)((double)amountMax * (double)1.2f);
	const double x = (double)amount;
	double result = high;

	if (x < lowEdge)
		return 0.0;

	if (x < amountMin) {
		result = result * ((x - lowEdge) * (5.0 / amountMin));
	} else if (x >= amountMax) {
		if (x >= highEdge)
			return 0.0;

		result = (highEdge - x) * (5.0 / amountMax) * low;
	} else if (amountMax != amountMin) {
		result = result - (x - amountMin) * (result - low) / ((double)amountMax - amountMin);
	}

	if (result < 0.0)
		return 0.0;

	if (result > 1.0)
		return 1.0;

	return result;
}

// Funds_setState (44A360)
void FundRecords::setState(int state, int index, int amount, int kind, int day) {
	FundRecord &r = _records[index];

	switch (state) {
	case FundRecord::kIdle:
		r._state = 0;
		r._kind = 0;
		r._amount = 0;
		r._startDay = 0;
		r._waitEnd = 0;
		r._payEnd = 0;
		r._nextDate = 0;
		r._installments = 0;
		r._installmentCount = 0;
		r._paidSum = 0;
		break;
	case FundRecord::kWaiting:
		r._state = 1;
		r._kind = kind;
		r._amount = amount;
		r._startDay = day;
		r._waitEnd = day + r._waitDays;
		break;
	case FundRecord::kPaying: {
		const bool fromWaiting = r._state == FundRecord::kWaiting;

		r._state = 2;

		if (fromWaiting) {
			r._payEnd = r._yearly ? 10950 : r._payDays + r._waitEnd;
			r._nextDate = r._waitEnd;
			r._installments = 0;
			r._paidSum = 0;
			r._installmentCount = r._yearly ? 121 : r._payDays / 90;
		}

		break;
	}
	case FundRecord::kBroken:
		r._state = 3;
		r._payEnd += r._breakDays;
		r._nextDate += r._breakDays;
		break;
	default:
		break;
	}
}

// Funds_playEventSound (44A730)
void FundRecords::playEventSound(int index) {
	if (_records[index]._heard)
		return;

	int id = 0;
	bool second = false;

	for (int i = 0; i < kCount; i++)
		_records[i]._heard = 1;

	switch (index) {
	case 11:
		id = 50;
		break;
	case 12:
		id = 54;
		break;
	case 13:
		id = 53;
		break;
	case 14:
		id = 55;
		break;
	case 15:
		id = 56;
		break;
	case 21:
		id = 52;
		second = true;
		break;
	case 22:
		id = 51;
		second = true;
		break;
	default:
		break;
	}

	_events->pushEvent(id);

	if (second)
		_events->pushEvent(78);
}

// Funds_tick (44A470)
void FundRecords::tick(int index, int day) {
	FundRecord &r = _records[index];

	if (r._state == FundRecord::kWaiting) {
		if (day <= r._waitEnd)
			return;

		const double chance = (double)_random->next() * kRandomScale;

		if (acceptProbability(index, r._amount) >= chance)
			setState(FundRecord::kPaying, index, 0, 0, day);
		else
			setState(FundRecord::kIdle, index, 0, 0, day);
	} else if (r._state == FundRecord::kPaying) {
		if (day > r._nextDate && r._installments < r._installmentCount) {
			if (r._stopChance != 0.0f && (double)_random->next() * kRandomScale <= r._stopChance) {
				playEventSound(index);
				setState(FundRecord::kIdle, index, 0, 0, day);

				return;
			}

			if (r._breakChance != 0.0f && (double)_random->next() * kRandomScale <= r._breakChance) {
				playEventSound(index);
				setState(FundRecord::kBroken, index, 0, 0, day);

				return;
			}

			const int part = r._yearly ? r._amount / 4 : r._amount / r._installmentCount;

			r._nextDate += 90;
			r._paidSum += part;
			r._installments++;
			_funds->add(r._kind, part);
		}

		if (day <= r._payEnd)
			return;

		if (r._paidSum < r._amount)
			_funds->add(r._kind, r._amount - r._paidSum);

		setState(FundRecord::kIdle, index, 0, 0, day);
	} else if (r._state == FundRecord::kBroken) {
		if (day > r._nextDate)
			setState(FundRecord::kPaying, index, 0, 0, day);
	}
}

// FundsTick_onDay (4488B0)
void FundRecords::onDay(int day) {
	if (_lastDay == day)
		return;

	_lastDay = day;

	for (int i = 0; i < kCount; i++) {
		if (_records[i]._state)
			tick(i, day);
	}
}

// Funds_setKindForIdle (44A640)
void FundRecords::setKindForIdle(int kind) {
	for (int i = 0; i < kCount; i++) {
		if (!_records[i]._state)
			_records[i]._kind = kind;
	}
}

// Funds_sumPaying (44A670)
int FundRecords::sumPaying(int kind) const {
	int sum = 0;

	for (int i = 0; i < kCount; i++) {
		if (_records[i]._state == FundRecord::kPaying && _records[i]._kind == kind)
			sum += _records[i]._amount;
	}

	return sum;
}

// Funds_findIdleByGroup (44A6B0)
int FundRecords::findIdleByType(int type, int kind) const {
	for (int i = 0; i < kCount; i++) {
		if (_records[i]._type == type && !_records[i]._state && kind >= 0 && kind < 7 && _records[i]._weight[kind] != 0.0f)
			return i;
	}

	return -1;
}

// Funds_findByGroup (44A700)
int FundRecords::findByType(int type) const {
	for (int i = 0; i < kCount; i++) {
		if (_records[i]._type == type)
			return i;
	}

	return -1;
}

// FundRecords_serialize (44B860)
void FundRecords::save(Common::WriteStream &stream) const {
	for (int i = 0; i < kCount; i++) {
		const FundRecord &r = _records[i];

		stream.writeSint32LE(r._state);
		stream.writeSint32LE(r._kind);
		stream.writeSint32LE(r._amount);
		stream.writeSint32LE(r._startDay);
		stream.writeSint32LE(r._waitEnd);
		stream.writeSint32LE(r._payEnd);
		stream.writeSint32LE(r._nextDate);
		stream.writeSint32LE(r._installments);
		stream.writeSint32LE(r._installmentCount);
		stream.writeSint32LE(r._paidSum);
	}
}

void FundRecords::load(Common::ReadStream &stream) {
	for (int i = 0; i < kCount; i++) {
		FundRecord &r = _records[i];

		r._state = stream.readSint32LE();
		r._kind = stream.readSint32LE();
		r._amount = stream.readSint32LE();
		r._startDay = stream.readSint32LE();
		r._waitEnd = stream.readSint32LE();
		r._payEnd = stream.readSint32LE();
		r._nextDate = stream.readSint32LE();
		r._installments = stream.readSint32LE();
		r._installmentCount = stream.readSint32LE();
		r._paidSum = stream.readSint32LE();
	}
}

Deals::Deals(Funds *funds, Random *random) : _funds(funds), _random(random) {
	_deals[0]._id = kPrivate;
	_deals[0]._name = "mem_prv";
	_deals[0]._account = Funds::kMembers;
	_deals[1]._id = kCorporate;
	_deals[1]._name = "mem_crp";
	_deals[1]._account = Funds::kCorporate;
}

// Deals_load (44CC50)
void Deals::load(const IniFile &deals) {
	for (int i = 0; i < kCount; i++) {
		Deal &d = _deals[i];

		d._yearLimit = deals.getInt(d._name, "year_limit");
		d._unitProfit = deals.getFloat(d._name, "unit_profit");
		d._unitCost = deals.getInt(d._name, "unit_cost");
		d._minOut = deals.getFloat(d._name, "min_out");
		d._maxOut = deals.getFloat(d._name, "max_out");
	}

	reset();
}

// Deals_reset (44CE40), DealsTick_reset (44C830)
void Deals::reset() {
	for (int i = 0; i < kCount; i++) {
		_deals[i]._count = 0;
		_deals[i]._paid = 0;
		_deals[i]._month = 0;
		_deals[i]._year = 0;
	}

	_nextDay = 0;
}

// Deals_find (44CC10)
Deal *Deals::find(int id) {
	for (int i = 0; i < kCount; i++) {
		if (_deals[i]._id == id)
			return &_deals[i];
	}

	return nullptr;
}

// Deals_getCost (44CB10)
int Deals::cost(int id, int count) {
	return count * find(id)->_unitCost;
}

// Deals_setCount (44CB30)
void Deals::setCount(int id, int count) {
	Deal *d = find(id);

	d->_count = count;
	d->_paid = 0;
	d->_month = 0;
}

// Deals_getDues (44CB70)
int Deals::dues(int id) {
	const Deal *d = find(id);

	return roundToInt((double)_funds->get(d->_account) * d->_unitProfit);
}

// Deals_isActive (44CBC0)
bool Deals::isActive(int id) {
	return find(id)->_count != 0;
}

// Deals_monthlyTick (44C8C0)
void Deals::monthlyTick(int index) {
	Deal &d = _deals[index];

	if (d._count) {
		const int part = d._count / 12;

		_funds->add(d._account, part);
		d._paid += part;
		d._month++;

		if (d._month == 12) {
			d._month = 0;

			if (d._paid < d._count)
				_funds->add(d._account, d._count - d._paid);

			const int total = d._count * find(d._id)->_unitCost;

			if (_funds->get(Funds::kCommon) <= total) {
				d._count = 0;
				d._paid = 0;
				d._month = 0;
			} else {
				_funds->subtract(Funds::kCommon, d._count * find(d._id)->_unitCost);
			}
		}
	}

	d._year++;

	if (d._year == 12) {
		d._year = 0;

		if (d._minOut != 0.0f || d._maxOut != 0.0f) {
			const double fraction = (double)(float)((double)_random->next() * ((double)d._maxOut - d._minOut) * kRandomScale + d._minOut);
			int lost = roundToInt((double)_funds->get(d._account) * fraction);

			if (!lost)
				lost = 1;

			if (_funds->get(d._account) <= lost)
				_funds->drain(d._account);
			else
				_funds->subtract(d._account, lost);
		}

		const Deal *own = find(d._id);

		_funds->add(Funds::kCommon, roundToInt((double)_funds->get(own->_account) * own->_unitProfit));
	}
}

// DealsTick_onDay (44C840)
void Deals::onDay(int day) {
	if (day >= _nextDay) {
		for (int i = 0; i < kCount; i++)
			monthlyTick(i);

		_nextDay += 30;
	}
}

// Deals_serialize (44CE70)
void Deals::save(Common::WriteStream &stream) const {
	for (int i = 0; i < kCount; i++) {
		stream.writeSint32LE(_deals[i]._count);
		stream.writeSint32LE(_deals[i]._paid);
		stream.writeSint32LE(_deals[i]._month);
		stream.writeSint32LE(_deals[i]._year);
	}
}

void Deals::load(Common::ReadStream &stream) {
	for (int i = 0; i < kCount; i++) {
		_deals[i]._count = stream.readSint32LE();
		_deals[i]._paid = stream.readSint32LE();
		_deals[i]._month = stream.readSint32LE();
		_deals[i]._year = stream.readSint32LE();
	}
}

} // End of namespace AniGames

} // End of namespace NGI
