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

#ifndef NGI_ADV_ANIGAMES_MODEL_GOALS_H
#define NGI_ADV_ANIGAMES_MODEL_GOALS_H

#include "common/str.h"

#include "ngi/adv/anigames/model/dealtable.h"
#include "ngi/adv/anigames/model/equipeditor.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/model/mapobjects.h"
#include "ngi/adv/anigames/model/mapview.h"
#include "ngi/adv/anigames/model/mathconst.h"
#include "ngi/adv/anigames/model/status.h"
#include "ngi/adv/anigames/model/yeardata.h"

namespace NGI {

namespace AniGames {

class Resources;

// The goals and deals of the player: what a goal needs, costs and does (Goal 42D080 to 42DD50)
class Goals {
public:
	// the goals by the number of the deal that they use
	enum Kind {
		kPatrol = 1,
		kEducation = 2,
		kEmployment = 8,
		kParkRestore = 13,
		kParkGrant = 14,
		kEvidence = 15,
		kEvidenceClose = 16,
		kFeedSoy = 18,
		kFeedSalt = 19,
		kFeedRoe = 20,
		kFeedMusk = 21,
		kFireTeam = 23,
		kFirePrepare = 24,
		kFireBreak = 25,
		kGeneral = 26,
		kNursery = 27,
		kReserve = 28,
		kEcoVillage = 31,
		kPrivate = 32,
		kCorporate = 33,
		kFunds = 34
	};

	struct Env {
		MapObjects *_objects = nullptr;
		Grid *_grid = nullptr;
		ScenarioState *_state = nullptr;
		Funds *_funds = nullptr;
		DealTable *_table = nullptr;
		Deals *_deals = nullptr;
		FundRecords *_records = nullptr;
		YearData *_year = nullptr;
		LeoStatus *_leo = nullptr;
		StatusText *_status = nullptr;
		EquipEditor *_editor = nullptr;
		const MathConstants *_math = nullptr;
		const GameClock *_clock = nullptr;
		Resources *_resources = nullptr;
	};

	explicit Goals(const Env &env) : _env(env) {}

	// Goal_computeCosts (42D860): the pending costs of the funds for the goal
	void computeCosts(int goal);
	// Goal_apply (42D6E0)
	void apply(int goal);
	// Goal_cancel (42DD50)
	void cancel(int goal);
	// Goal_tipText (42D310): the text and the key of it, the number that it shows
	Common::String tipText(int goal);
	const char *tipKey(int goal, int &count);
	// Goal_isAvailable (42DAE0), Goal_canStart (42DBA0), Goal_isRunning (42DC70)
	bool isAvailable(int goal);
	bool canStart(int goal);
	bool isRunning(int goal);

	// selected villages (Goal_hasPoachers 437C30), those without an event (Goal_hasFodderPoint 437C90)
	// and the ones with the event of the evidence (Goal_hasEquipTarget 437D00)
	int selectedVillages();
	int quietVillages();
	int evidenceVillages();

	// MapObjects_hasType16 (439990), Goal_hasChainA (4383C0), Goal_has23 (438520)
	bool hasEcoVillage();
	bool hasFireTeam();
	bool hasGeneral();
	// Goal_has13 (4389C0), Goal_has14 (438840)
	bool hasParkRestore();
	bool hasParkGrant();
	// Goal_hasType4 (438630), Goal_hasType5 (438690)
	int selectedReserves();
	int openReserves();

private:
	int countObjects(int type, uint32 flags, uint32 none);
	MapObject *firstObject(int type, uint32 flags, uint32 none);
	void applyCells();
	void applyPatrol();
	void applyNursery();
	void costVillages(int &once, int &year);
	void costCells(int &once, int &year);

	Env _env;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
