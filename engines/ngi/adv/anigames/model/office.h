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

#ifndef NGI_ADV_ANIGAMES_MODEL_OFFICE_H
#define NGI_ADV_ANIGAMES_MODEL_OFFICE_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"
#include "common/stream.h"
#include "ngi/adv/anigames/model/equipment.h"
#include "ngi/adv/anigames/model/events.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/random.h"
#include "ngi/adv/anigames/model/status.h"

namespace NGI {

namespace AniGames {

class IniFile;
class AdviserOffice;
class Adviser;

// The day of every year on which an adviser looks at a problem (ProblemSchedule 455B50)
class ProblemSchedule {
public:
	enum {
		kYears = 30
	};

	// ProblemSchedule_parseChar (455DE0): '.' none, '1' to '9' and 'a' to 'c' the month, a random day
	void parse(const Common::String &letters, Random *random);
	// ProblemSchedule_isDue (455D80)
	bool isDue(const GameClock &clock) const;

private:
	int _month[kYears] = { 0 };
	int _day[kYears] = { 0 };
};

// A problem that an adviser knows: the text key "adv_" + key, the deal and the group of funds
struct Problem {
	Common::String _key;
	int _deal = 0;
	int _group = 0;
};

// What the adviser asks of the dialogs of the deals and of the saved game
class AdviserHost {
public:
	virtual ~AdviserHost() {}

	// Goal_computeCosts (42D860) and Goal_apply (42D6E0): the costs of the deal and the deal itself
	virtual void computeCosts(int deal) = 0;
	virtual void applyDeal(int deal) = 0;
	// Goal_select (42D080): the dialog of the deal
	virtual void selectDeal(int deal) = 0;
};

// A way of an adviser to work (AdviserState 471C38)
class AdviserState {
public:
	enum Mode {
		kIdle = 0,
		kSolver = 1,
		kAdvise = 2,
		kInform = 3
	};

	AdviserState(Adviser *adviser, Mode mode) : _adviser(adviser), _mode(mode) {}
	virtual ~AdviserState() {}

	Mode mode() const { return _mode; }

	// the key of the text of the state
	virtual Common::String textKey() { return Common::String(); }
	virtual bool isAnswerAvailable(int index) const { return false; }
	virtual void answer(int index) {}
	virtual void tick() = 0;
	// slot 6: the state becomes the one of the adviser
	virtual void reset() { resetPayDay(); }

	// AdviserState_serialize (455B10)
	virtual void save(Common::WriteStream &stream) const;
	virtual void load(Common::ReadStream &stream);

protected:
	// AdviserState_payMonthly (455A60), AdviserState_resetPayDay (455AE0)
	void payMonthly();
	void resetPayDay();

	Adviser *_adviser;
	Mode _mode;
	int _payDay = 0;
};

// AdviserStateIdle (471BF8): off, a reminder once in a while that others work
class AdviserStateIdle : public AdviserState {
public:
	explicit AdviserStateIdle(Adviser *adviser) : AdviserState(adviser, kIdle) {}

	void tick() override;
	void reset() override;
	void save(Common::WriteStream &stream) const override;
	void load(Common::ReadStream &stream) override;

private:
	int _lastNotice = 0;
};

// AdviserStateSolver (471C18): solves the problems itself
class AdviserStateSolver : public AdviserState {
public:
	explicit AdviserStateSolver(Adviser *adviser) : AdviserState(adviser, kSolver) {}

	Common::String textKey() override { return "problem_solver"; }
	void tick() override;
};

// AdviserStateAdvise (471BA0): asks the player to solve the problems
class AdviserStateAdvise : public AdviserState {
public:
	explicit AdviserStateAdvise(Adviser *adviser) : AdviserState(adviser, kAdvise) {}

	Common::String textKey() override;
	bool isAnswerAvailable(int index) const override;
	void answer(int index) override;
	void tick() override;

private:
	enum {
		kMaxProblems = 5
	};

	bool _solvable[kMaxProblems] = { false, false, false, false, false };
	bool _waiting = false;
	int _reply = 0;
};

// AdviserStateInform (471BD8): tells the player where the money goes
class AdviserStateInform : public AdviserState {
public:
	explicit AdviserStateInform(Adviser *adviser) : AdviserState(adviser, kInform) {}

	Common::String textKey() override { return "problem_informer"; }
	bool isAnswerAvailable(int index) const override;
	void answer(int index) override;
	void tick() override { payMonthly(); }
};

// An adviser of the office (Adviser 471DB8 and the eight classes of it, ctor 456B20)
class Adviser {
public:
	Adviser(AdviserOffice *office, const char *name, int index, int slot, int event);

	// Adviser_setup (456FE0): the way to work, the salary of a month and the problems of the section
	void setup(AdviserState::Mode mode, int salary, const IniFile &office);

	// Adviser_getMode (456EC0), Adviser_setMode (456ED0)
	AdviserState::Mode mode() const { return _state->mode(); }
	void setMode(AdviserState::Mode mode);
	// Adviser_getSalary (454630)
	int salary() const { return _salary; }
	// Adviser_hasWork (456F60)
	bool hasWork() const;
	// Adviser_getText (456F40), Adviser_isAnswerAvailable (456F50), Adviser_answer (456FC0)
	// Adviser_tick (456FD0)
	Common::String textKey() { return _state->textKey(); }
	bool isAnswerAvailable(int index) const { return _state->isAnswerAvailable(index); }
	void answer(int index) { _state->answer(index); }
	void tick() { _state->tick(); }

	// Adviser_serialize (4573C0)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	AdviserOffice *office() { return _office; }
	const char *name() const { return _name; }
	int index() const { return _index; }
	int slot() const { return _slot; }
	int event() const { return _event; }
	uint problemCount() const { return _problems.size(); }
	const Problem &problem(uint index) const { return _problems[index]; }
	const ProblemSchedule &schedule(uint index) const { return _schedules[index]; }

	// Adviser_canSolve (454AB0), Adviser_solve (454BB0)
	bool canSolve(const Problem &problem);
	void solve(const Problem &problem);
	// Adviser_openDeal (454DC0), Adviser_openFund (454E10)
	void openDeal(const Problem &problem);
	void openFund(const Problem &problem);

private:
	// Adviser_clearProblems (456DA0), Adviser_loadProblems (457190)
	void loadProblems(const IniFile &office);
	// Adviser_checkPrecondition (454E50): the object of the deal is set when it needs one
	bool checkPrecondition(const Problem &problem, MapObject *&object);
	// Adviser_prepareScenario (455090)
	bool prepareScenario(const Problem &problem, MapObject *object);
	// Adviser_findBestBlock (4552A0), Adviser_prepareLeopardRescue (455490)
	bool findBestBlock(int deal);
	void prepareLeopardRescue();
	// Adviser_playSound (454CC0)
	void playSound(const Problem &problem);

	friend class AdviserStateSolver;

	AdviserOffice *_office;
	const char *_name;
	int _index;
	int _slot;
	int _event;
	int _salary = 0;
	Common::Array<Problem> _problems;
	Common::Array<ProblemSchedule> _schedules;

	AdviserStateIdle _idle;
	AdviserStateSolver _solver;
	AdviserStateAdvise _advise;
	AdviserStateInform _inform;
	AdviserState *_state;
};

// The advisers of the player (Office 482CB4, ctor 4563D0)
class AdviserOffice {
public:
	enum {
		kAdvisers = 8
	};

	struct Env {
		const GameClock *_clock = nullptr;
		Funds *_funds = nullptr;
		FundRecords *_records = nullptr;
		Deals *_deals = nullptr;
		DealTable *_table = nullptr;
		EventQueue *_events = nullptr;
		MapObjects *_objects = nullptr;
		Grid *_grid = nullptr;
		ScenarioState *_scenario = nullptr;
		Random *_random = nullptr;
		AdviserHost *_host = nullptr;
		// byte_482F54: the advisers tell what they have done
		bool _messages = false;
	};

	explicit AdviserOffice(const Env &env);

	// Office_loadSettings (456950), Office_load (4565E0): office.cod
	void load(const IniFile &office, int difficulty);

	// Office_getAdviser (456800)
	Adviser *adviser(int index) { return _advisers[index].get(); }
	// Office_onDay (456850)
	void onDay();
	// Office_findWorkingInGroup (4568A0): the first adviser of the four that does not rest, or -1
	int findWorkingInGroup(int index);
	// Office_getYearlySalary (4568F0)
	int yearlySalary();

	// Office_serialize (456810)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	const Env &env() const { return _env; }
	// the option of the messages (byte_482F54)
	void setMessages(bool on) { _env._messages = on; }
	// dword_483EC4: the days between two reminders
	int noticeDays() const { return _noticeDays; }

private:
	Env _env;
	Common::SharedPtr<Adviser> _advisers[kAdvisers];
	int _lastDay = 0;
	int _noticeDays = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
