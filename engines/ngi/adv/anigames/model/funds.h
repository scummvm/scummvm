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

#ifndef NGI_ANIGAMES_MODEL_FUNDS_H
#define NGI_ANIGAMES_MODEL_FUNDS_H

#include "common/array.h"
#include "common/stream.h"
#include "common/str.h"

#include "ngi/adv/anigames/model/random.h"

namespace NGI {

namespace AniGames {

class IniFile;

// The message queue of the game (EventQueue_push 43DF90) as the model sees it
class EventSink {
public:
	virtual ~EventSink() {}

	virtual void pushEvent(int id) = 0;
};

// The kind of an account group of the deals (the table at 470288, Account_kindIndex 43BF60)
struct AccountKind {
	int _id;
	int _unused; // not read by the original
	const char *_textKey;
	// the icon of the row of a menu and the picture of the account
	int _icon;
	int _picture;
};

const AccountKind *accountKind(int id);

// The accounts of the player (Funds 482CB0, ctor 43CDC0): 12 balances and the money spent
class Funds {
public:
	enum Account {
		kCommon = 1,
		kPoachers = 2,
		kEducation = 3,
		kEvidence = 4,
		kFire = 5,
		kFodder = 6,
		kMembers = 7,
		kCorporate = 8,
		// the pending cost of the dialog: a part per unit, the cost once, the cost of the year
		kPendingUnit = 9,
		kPendingOnce = 10,
		kPendingYear = 11,
		kAccounts = 12
	};

	// The question and the answer of Funds_canPay (43D390): the dwords +0 to +24 of the request
	struct PayRequest {
		int _account = 0;
		int _kind = 0;
		bool _fromCommon = false;
		int _common = 0;
		int _commonShort = 0;
		int _own = 0;
		int _ownShort = 0;
	};

	class Observer {
	public:
		virtual ~Observer() {}

		virtual void onFundsChanged(const Funds *funds) = 0;
	};

	Funds();

	// the lists at 43CD20 and 43CD60
	void addObserver(Observer *observer) { _observers.push_back(observer); }
	void removeObserver(Observer *observer);

	// Funds_loadFinanceCod (43CF30): the [initial] balances of the difficulty
	void loadInitial(const IniFile &finance, int difficulty);
	// Funds_subtract (43D150), Funds_add (43D1A0), Funds_get (43D1F0), Funds_drain (43D210)
	void subtract(int account, int amount);
	void add(int account, int amount);
	int get(int account, int delta = 0) const { return _balance[account] - delta; }
	void drain(int account);
	// Funds_resetPending (43D2C0)
	void resetPending();
	// Funds_canPay (43D390), Funds_pay (43D460)
	bool canPay(PayRequest &request) const;
	void pay(PayRequest &request);
	// Funds_serialize (43D260)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	int spent() const { return _spent; }
	// the value of the last add to the accounts 10 and 9 (+108, +112)
	int lastOnce() const { return _lastOnce; }
	int lastUnit() const { return _lastUnit; }
	void resetLast() {
		_lastOnce = 0;
		_lastUnit = 0;
	}

private:
	void notify();
	// the Account_subtract of an account whose balance goes into the money spent
	void spend(int account, int amount);

	int _balance[kAccounts];
	int _lastOnce = 0;
	int _lastUnit = 0;
	int _spent = 0;
	Common::Array<Observer *> _observers;
};

// The 23 funds of the corporations, families and others (funds.cod, 4831D0 with 132 bytes a record)
struct FundRecord {
	enum Type {
		kNone = 0,
		kFamily = 1,
		kCorporation = 2,
		kAgency = 3,
		kPrivate = 4,
		kGovernment = 5
	};

	enum State {
		kIdle = 0,
		kWaiting = 1,
		kPaying = 2,
		kBroken = 3
	};

	float _minChance = 0;
	float _maxChance = 0;
	float _breakChance = 0;
	float _stopChance = 0;
	// +28: the weight of a kind of the contribution, the index is the account (2 to 6)
	float _weight[7] = { 0, 0, 0, 0, 0, 0, 0 };
	int _amountMin = 0;
	int _amountMax = 0;
	float _costFactor = 0;
	int _waitDays = 0;
	int _payDays = 0;
	int _breakDays = 0;
	int _yearly = 0;
	int _type = 0;

	// the state (+88 to +124 are saved)
	int _state = 0;
	int _kind = 0;
	int _amount = 0;
	int _startDay = 0;
	int _waitEnd = 0;
	int _payEnd = 0;
	int _nextDate = 0;
	int _installments = 0;
	int _installmentCount = 0;
	int _paidSum = 0;
	int _heard = 0;
};

class FundRecords {
public:
	enum {
		kCount = 23
	};

	FundRecords(Funds *funds, Random *random, EventSink *events) : _funds(funds), _random(random), _events(events) {}

	// Funds_load (44B1E0): the numbers of funds.cod
	void load(const IniFile &funds);
	// Funds_reset (44B7B0)
	void reset();
	FundRecord &record(int index) { return _records[index]; }
	const FundRecord &record(int index) const { return _records[index]; }

	// Funds_getInstallmentCost (44A200), Funds_getAcceptProbability (44A230)
	int installmentCost(int index, int amount) const;
	double acceptProbability(int index, int amount) const;
	// Funds_setState (44A360)
	void setState(int state, int index, int amount, int kind, int day);
	// Funds_tick (44A470), FundsTick_onDay (4488B0)
	void tick(int index, int day);
	void onDay(int day);
	// Funds_setKindForIdle (44A640), Funds_sumPaying (44A670)
	// Funds_findIdleByGroup (44A6B0), Funds_findByGroup (44A700)
	void setKindForIdle(int kind);
	int sumPaying(int kind) const;
	int findIdleByType(int type, int kind) const;
	int findByType(int type) const;
	// the day of the tick, saved by itself (Account_serialize 43BF10)
	void saveDay(Common::WriteStream &stream) const { stream.writeSint32LE(_lastDay); }
	void loadDay(Common::ReadStream &stream) { _lastDay = stream.readSint32LE(); }
	// FundRecords_serialize (44B860)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

private:
	// Funds_playEventSound (44A730)
	void playEventSound(int index);

	FundRecord _records[kCount];
	Funds *_funds;
	Random *_random;
	EventSink *_events;
	int _lastDay = 0;
};

// A campaign of members (the table at 47F6F8, deals.cod)
struct Deal {
	int _id = 0;
	const char *_name = nullptr;
	int _account = 0;
	int _yearLimit = 0;
	float _unitProfit = 0;
	int _unitCost = 0;
	float _minOut = 0;
	float _maxOut = 0;
	int _count = 0;
	int _paid = 0;
	int _month = 0;
	int _year = 0;
};

class Deals {
public:
	enum {
		kPrivate = 32,
		kCorporate = 33,
		kCount = 2
	};

	Deals(Funds *funds, Random *random);

	// Deals_load (44CC50)
	void load(const IniFile &deals);
	// Deals_reset (44CE40), DealsTick_reset (44C830)
	void reset();
	// Deals_find (44CC10), Deals_getRecord (44CC00)
	Deal *find(int id);
	Deal &record(int index) { return _deals[index]; }
	// Deals_getCost (44CB10), Deals_setCount (44CB30), Deals_getDues (44CB70), Deals_isActive (44CBC0)
	int cost(int id, int count);
	void setCount(int id, int count);
	int dues(int id);
	bool isActive(int id);
	// Deals_monthlyTick (44C8C0), DealsTick_onDay (44C840)
	void monthlyTick(int index);
	void onDay(int day);
	// the day of the tick, saved by itself (Account_serialize 43BF10)
	void saveDay(Common::WriteStream &stream) const { stream.writeSint32LE(_nextDay); }
	void loadDay(Common::ReadStream &stream) { _nextDay = stream.readSint32LE(); }
	// Deals_serialize (44CE70)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

private:
	Deal _deals[kCount];
	Funds *_funds;
	Random *_random;
	int _nextDay = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
