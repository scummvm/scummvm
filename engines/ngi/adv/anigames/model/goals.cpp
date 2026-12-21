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

#include "ngi/adv/anigames/model/goals.h"
#include "ngi/adv/anigames/resources.h"

namespace NGI {

namespace AniGames {

namespace {

// the bits of the flags of the villages that only the goals read
enum {
	kFlagRestored = 0x40000,
	kFlagEvidenceDone = 0x20000000,
	kFlagVillageEvents = 0x30000000,
	kEducationDeals = 0x1F00000,
	kEmploymentDeals = 0xE000000
};

}

int Goals::countObjects(int type, uint32 flags, uint32 none) {
	int count = 0;

	for (uint i = 0; i < _env._objects->size(); i++) {
		const MapObject *object = _env._objects->at(i);

		if (object->_type == type && (object->_flags & flags) == flags && !(object->_flags & none))
			count++;
	}

	return count;
}

MapObject *Goals::firstObject(int type, uint32 flags, uint32 none) {
	return _env._objects->find(type, flags, none);
}

// Goal_hasPoachers (437C30)
int Goals::selectedVillages() {
	return countObjects(MapObject::kVillage, MapObject::kSelected, 0);
}

// Goal_hasFodderPoint (437C90)
int Goals::quietVillages() {
	int count = 0;

	for (uint i = 0; i < _env._objects->size(); i++) {
		const MapObject *object = _env._objects->at(i);

		if (object->_type == MapObject::kVillage && !(object->_flags & kFlagVillageEvents))
			count++;
	}

	return count;
}

// Goal_hasEquipTarget (437D00)
int Goals::evidenceVillages() {
	return countObjects(MapObject::kVillage, MapObject::kVillageEvent, 0);
}

// MapObjects_hasType16 (439990)
bool Goals::hasEcoVillage() {
	return firstObject(MapObject::kVillage, MapObject::kEcoVillage, 0) != nullptr;
}

// Goal_hasChainA (4383C0)
bool Goals::hasFireTeam() {
	return firstObject(MapObject::kFireTeam, MapObject::kRunning, 0) != nullptr;
}

// Goal_has23 (438520)
bool Goals::hasGeneral() {
	return firstObject(MapObject::kGeneral, MapObject::kRunning, 0) != nullptr;
}

// Goal_has13 (4389C0)
bool Goals::hasParkRestore() {
	return firstObject(MapObject::kVillage, MapObject::kDeerPark, kFlagRestored | MapObject::kParkGrant) != nullptr;
}

// Goal_has14 (438840)
bool Goals::hasParkGrant() {
	return firstObject(MapObject::kVillage, kFlagRestored, 0) != nullptr;
}

// Goal_hasType4 (438630)
int Goals::selectedReserves() {
	return countObjects(MapObject::kReserve, MapObject::kSelected, 0);
}

// Goal_hasType5 (438690)
int Goals::openReserves() {
	int count = 0;

	for (uint i = 0; i < _env._objects->size(); i++) {
		const MapObject *object = _env._objects->at(i);

		if (object->_type == MapObject::kReserve && !(object->_flags & MapObject::kRunning))
			count++;
	}

	return count;
}

// Goal_applyDeal (437FD0): the deals that follow the deal of the state and are still to be done
void Goals::costVillages(int &once, int &year) {
	const uint32 mask = _env._state->_value20;
	const int first = _env._table->indexOf(_env._state->_id);

	for (uint i = 0; i < _env._objects->size(); i++) {
		const MapObject *village = _env._objects->at(i);

		if (village->_type != MapObject::kVillage || !(village->_flags & MapObject::kSelected))
			continue;

		for (int j = first + 1; j < DealTable::kCount && _env._table->get(j)._objectFlag; j++) {
			const DealInfo &deal = _env._table->get(j);

			if (!(deal._objectFlag & mask) || (deal._objectFlag & village->_flags))
				continue;

			if (deal._perUnit) {
				once += village->_houses * deal._onceCost;
				year += village->_houses * deal._yearCost;
			} else {
				once += deal._onceCost;
				year += deal._yearCost;
			}
		}
	}
}

// Goal_cellsInUse (437860)
void Goals::costCells(int &once, int &year) {
	const DealInfo *deal = _env._table->find(_env._state->_id);
	const double area = (double)_env._grid->countCells(kCellMarked, 0, 0, 0, 63, 63) * _env._math->_cellArea100;

	once = deal->_onceCost;
	year = deal->_yearCost;

	if (deal->_perUnit) {
		const int64 cells = (int64)area;

		once = (int)(cells * once / 1000);
		year = (int)(cells * year / 1000);
	}
}

// Goal_computeCosts (42D860)
void Goals::computeCosts(int goal) {
	int once = 0;
	int unit = 0;
	int year = 0;
	const MapObject *first = nullptr;

	switch (goal) {
	case kPatrol:
		first = firstObject(MapObject::kPatrol, MapObject::kSelected, 0);

		// Goal_findPark (438C80)
		if (first) {
			once += first->_equip->value();
			unit += first->_equip->yearCost();
		}

		if (!_env._state->_flag24) {
			year = once;
			once = 0;
			unit = 0;
		}

		break;

	case kEducation:
	case kEmployment:
		costVillages(once, unit);
		break;

	case kParkRestore:
		// Goal_find13 (438960)
		if (!firstObject(MapObject::kVillage, kFlagRestored, 0)) {
			once = _env._table->find(13)->_onceCost;
			unit = _env._table->find(13)->_yearCost;
		}

		break;

	case kParkGrant:
	case kEvidenceClose:
	case kEvidence:
		// Goal_find14 (438B70), Goal_findObject (437D70), Goal_findObjectB (437EB0)
		for (uint i = 0; i < _env._objects->size(); i++) {
			const MapObject *village = _env._objects->at(i);
			const DealInfo *deal = _env._table->find(goal);

			if (village->_type != MapObject::kVillage || !(village->_flags & MapObject::kSelected))
				continue;

			if (goal == kParkGrant) {
				once += deal->_onceCost;
				unit += deal->_yearCost;
			} else if (goal == kEvidence) {
				once += deal->_onceCost + deal->_yearCost * village->_houses;
				unit = 0;
			} else {
				once += deal->_onceCost * village->_houses;
				unit += deal->_yearCost;
			}
		}

		break;

	case kFeedSoy:
	case kFeedSalt:
	case kFeedRoe:
	case kFeedMusk:
	case kFirePrepare:
	case kFireBreak:
		costCells(once, unit);
		break;

	case kFireTeam:
		// Goal_findChainA (438420)
		if (!hasFireTeam()) {
			once = _env._table->find(23)->_onceCost;
			unit = _env._table->find(23)->_yearCost;
		}

		break;

	case kGeneral:
		// Goal_find23 (438580)
		if (!hasGeneral()) {
			once = _env._table->find(26)->_onceCost;
			unit = _env._table->find(26)->_yearCost;
		}

		break;

	case kNursery:
		// Goal_findObjectC (439000)
		once = _env._table->find(27)->_onceCost;
		unit = _env._table->find(27)->_yearCost;

		if (!_env._state->_flag24) {
			once = 0;
			unit = 0;
		}

		break;

	case kReserve:
		// Goal_cellsOf28 (438780)
		for (uint i = 0; i < _env._objects->size(); i++) {
			const MapObject *reserve = _env._objects->at(i);

			if (reserve->_type == MapObject::kReserve && (reserve->_flags & MapObject::kSelected))
				once += reserve->_cost;
		}

		break;

	case kEcoVillage:
		// MapObjects_findOwned (4399F0)
		first = firstObject(MapObject::kVillage, MapObject::kSelected, MapObject::kEcoVillage);

		if (first) {
			once = (first->_flags & MapObject::kDeerPark) ? _env._table->find(31)->_onceCost : _env._table->find(31)->_yearCost;
			unit = 0;
		}

		break;

	case kPrivate:
	case kCorporate:
		once = _env._deals->cost(goal, _env._state->_value36);
		break;

	case kFunds:
		once = _env._records->installmentCost(_env._state->_value28, _env._state->_value32);
		break;

	default:
		break;
	}

	_env._funds->resetPending();
	_env._funds->add(Funds::kPendingOnce, once);
	_env._funds->add(Funds::kPendingUnit, unit);
	_env._funds->add(Funds::kPendingYear, year);
}

// Goal_apply1 (438EC0)
void Goals::applyPatrol() {
	MapObject *patrol = firstObject(MapObject::kPatrol, MapObject::kSelected, 0);

	if (!patrol)
		return;

	patrol->setFlags(MapObject::kRunning);
	patrol->clearFlags(MapObject::kSelected);
	patrol->collectCells(kCellMarked, kCellFlood, false);
	patrol->setCellFlags(kCellFlood);
	patrol->clearCellFlags(kCellMarked);
	patrol->_equip->reset();
	patrol->snapshotStamp();
}

// Goal_applyKinds18to25 (4375A0)
void Goals::applyCells() {
	const DealInfo *deal = _env._table->find(_env._state->_id);
	MapObject *object = nullptr;

	for (uint i = 0; i < _env._objects->size() && !object; i++) {
		if (_env._objects->at(i)->_type == deal->_object)
			object = _env._objects->at(i);
	}

	if (!object)
		return;

	object->setFlags(MapObject::kRunning);
	object->clearFlags(MapObject::kSelected);
	object->collectCells(kCellMarked, deal->_cellFlag, true);
	object->setCellFlags(deal->_cellFlag);
	object->clearCellFlags(kCellMarked);

	for (Cell *cell = _env._grid->first(); cell; cell = cell->_next)
		cell->recalc(*_env._math);

	object->recalcUpkeep();
}

// Goal_apply27 (4391C0)
void Goals::applyNursery() {
	MapObject *nursery = firstObject(MapObject::kNursery, MapObject::kSelected, 0);

	if (!nursery)
		return;

	nursery->setFlags(MapObject::kRunning);
	nursery->clearFlags(MapObject::kSelected);
	nursery->collectCells(kCellMarked, kCellSelected, false);
	nursery->setCellFlags(kCellSelected);
	nursery->clearCellFlags(kCellMarked);
	nursery->snapshotStart();
}

// Goal_apply (42D6E0)
void Goals::apply(int goal) {
	switch (goal) {
	case kPatrol:
		applyPatrol();
		break;

	case kEducation:
	case kEmployment: {
		// Goal_apply2and8 (4380F0)
		uint32 deals = 0;

		for (int i = _env._table->indexOf(_env._state->_id) + 1; i < DealTable::kCount && _env._table->get(i)._objectFlag; i++)
			deals |= _env._table->get(i)._objectFlag;

		const uint32 mask = _env._state->_value20 & deals;

		for (uint i = 0; i < _env._objects->size(); i++) {
			MapObject *village = _env._objects->at(i);

			if (village->_type == MapObject::kVillage && (village->_flags & MapObject::kSelected)) {
				village->setFlags(mask);
				village->clearFlags(MapObject::kSelected);
			}
		}

		break;
	}

	case kParkRestore:
		// Goal_apply13 (4388A0)
		for (uint i = 0; i < _env._objects->size(); i++) {
			MapObject *village = _env._objects->at(i);

			if (village->_type != MapObject::kVillage || (village->_flags & kFlagVillageEvents))
				continue;

			if (!(village->_flags & MapObject::kDeerPark)) {
				village->setFlags(MapObject::kDeerPark);
				_env._leo->add(1);
			}

			if (village->_flags & MapObject::kParkGrant)
				village->clearFlags(MapObject::kParkGrant);

			village->setFlags(kFlagRestored);
		}

		break;

	case kParkGrant:
		// Goal_apply14 (438A80)
		for (uint i = 0; i < _env._objects->size(); i++) {
			MapObject *village = _env._objects->at(i);

			if (village->_type == MapObject::kVillage && (village->_flags & MapObject::kSelected)) {
				village->setFlags(MapObject::kParkGrant);
				village->clearFlags(MapObject::kSelected);
			}
		}

		break;

	case kEvidence:
		// Goal_apply15 (437E00)
		for (uint i = 0; i < _env._objects->size(); i++) {
			MapObject *village = _env._objects->at(i);

			if (village->_type != MapObject::kVillage || !(village->_flags & MapObject::kSelected))
				continue;

			if (village->_flags & MapObject::kDeerPark)
				_env._leo->add(-1);

			village->setFlags(MapObject::kVillageEvent);
			village->clearFlags(MapObject::kSelected);
			village->snapshotAliveDate();
		}

		break;

	case kEvidenceClose:
		// Goal_apply16 (437F40)
		for (uint i = 0; i < _env._objects->size(); i++) {
			MapObject *village = _env._objects->at(i);

			if (village->_type == MapObject::kVillage && (village->_flags & MapObject::kSelected)) {
				village->setFlags(kFlagEvidenceDone);
				village->clearFlags(MapObject::kVillageEvent);
				village->clearFlags(MapObject::kSelected);
			}
		}

		break;

	case kFeedSoy:
	case kFeedSalt:
	case kFeedRoe:
	case kFeedMusk:
	case kFirePrepare:
	case kFireBreak:
		applyCells();
		break;

	case kFireTeam:
	case kGeneral: {
		// Goal_apply23 (438480), Goal_apply26 (4385E0)
		MapObject *object = firstObject(goal == kFireTeam ? MapObject::kFireTeam : MapObject::kGeneral, 0, 0);

		if (object)
			object->setFlags(MapObject::kRunning);

		break;
	}

	case kNursery:
		applyNursery();
		break;

	case kReserve:
		// Goal_apply28 (438700)
		for (uint i = 0; i < _env._objects->size(); i++) {
			MapObject *reserve = _env._objects->at(i);

			if (reserve->_type != MapObject::kReserve || !(reserve->_flags & MapObject::kSelected))
				continue;

			reserve->clearFlags(MapObject::kSelected);
			reserve->setFlags(MapObject::kRunning);

			if (reserve->_bonus)
				_env._leo->add(reserve->_bonus);
		}

		break;

	case kEcoVillage: {
		// Goal_apply31 (439A90)
		MapObject *village = firstObject(MapObject::kVillage, MapObject::kSelected, 0);

		if (village) {
			village->setFlags(MapObject::kEcoVillage);
			village->snapshotProfitDate();
		}

		break;
	}

	case kPrivate:
	case kCorporate:
		_env._deals->setCount(goal, _env._state->_value36);
		break;

	case kFunds:
		_env._records->setState(FundRecord::kWaiting, _env._state->_value28, _env._state->_value32, _env._state->_value40, _env._clock->totalDays());
		break;

	default:
		break;
	}

	_env._year->logPeriodEvent(*_env._state, _env._funds);
}

// Goal_cancel (42DD50)
void Goals::cancel(int goal) {
	switch (goal) {
	case kPatrol: {
		// Goal_closeObject (438E10) of the first patrol that the player selected
		MapObject *patrol = firstObject(MapObject::kPatrol, MapObject::kSelected, 0);

		if (patrol)
			patrol->closePatrol();

		break;
	}

	case kEducation:
		for (uint i = 0; i < _env._objects->size(); i++) {
			if (_env._objects->at(i)->_type == MapObject::kVillage)
				_env._objects->at(i)->clearFlags(kEducationDeals);
		}

		break;

	case kParkGrant:
		for (uint i = 0; i < _env._objects->size(); i++) {
			MapObject *village = _env._objects->at(i);

			if (village->_type == MapObject::kVillage && (village->_flags & MapObject::kParkGrant))
				village->clearFlags(MapObject::kParkGrant);
		}

		break;

	case kFeedSoy:
	case kFeedSalt:
	case kFeedRoe:
	case kFeedMusk:
	case kFirePrepare:
	case kFireBreak: {
		// Goal_clearCells (437710) of the object of the deal that the state holds
		const DealInfo *deal = _env._table->find(_env._state->_id);
		MapObject *object = firstObject(deal->_object, 0, 0);

		if (object)
			object->clearCells();

		break;
	}

	case kFireTeam: {
		MapObject *object = firstObject(MapObject::kFireTeam, 0, 0);

		if (object)
			object->clearFlags(MapObject::kRunning);

		break;
	}

	case kNursery: {
		// Goal_closeObjectB (439120)
		MapObject *nursery = firstObject(MapObject::kNursery, MapObject::kSelected, 0);

		if (nursery)
			nursery->closeNursery();

		break;
	}

	case kPrivate:
	case kCorporate:
		_env._deals->find(goal)->_count = 0;
		break;

	default:
		break;
	}
}

// Goal_tipText (42D310)
Common::String Goals::tipText(int goal) {
	int count = 0;
	const char *key = tipKey(goal, count);

	return Common::String::format(_env._resources->getText(key).c_str(), count);
}

const char *Goals::tipKey(int goal, int &count) {
	const char *key = "";

	switch (goal) {
	case kPatrol:
	case kNursery:
		if (!_env._state->_flag24)
			key = "tips_poa_dsb";
		else
			key = _env._grid->countCells(kCellMarked, goal == kPatrol ? kCellFlood : kCellSelected, 0, 0, 63, 63) > 0 ? "tips_poa_crt" : "tips_none_area";

		break;

	case kEducation:
	case kEmployment:
	case kEvidence:
		count = selectedVillages();

		if (count)
			key = "tips_vil_sel";
		else
			key = quietVillages() ? "tips_vil_none" : "tips_vil_evi";

		if (goal == kEmployment && hasParkGrant())
			key = "tips_prk_rst_ok";

		break;

	case kParkRestore:
		key = hasParkGrant() ? "tips_prk_rst_ok" : "tips_prk_rst_none";
		break;

	case kParkGrant:
		count = selectedVillages();

		if (count)
			key = "tips_prk_grt_sel";
		else if (hasParkGrant())
			key = "tips_prk_rst_ok";
		else
			key = hasParkRestore() ? "tips_prk_grt_non" : "tips_prk_grt_ok";

		break;

	case kEvidenceClose:
		count = selectedVillages();

		if (count)
			key = "tips_vil_sel";
		else
			key = evidenceVillages() ? "tips_vil_none" : "tips_evi_non";

		break;

	case kFeedSoy:
	case kFeedSalt:
	case kFeedRoe:
	case kFeedMusk:
	case kFirePrepare:
	case kFireBreak: {
		const double area = (double)_env._grid->countCells(kCellMarked, 0, 0, 0, 63, 63) * _env._math->_cellArea100 + 0.5;

		count = (int)(int64)area;
		key = (uint32)(int64)area ? "tips_sel_area" : "tips_none_area";
		break;
	}

	case kFireTeam:
		key = hasFireTeam() ? "tips_fir_tea_ok" : "tips_fir_tea_none";
		break;

	case kGeneral:
		key = hasGeneral() ? "tips_gen_ok" : "tips_gen_none";
		break;

	case kReserve:
		count = selectedReserves();

		if (count)
			key = "tips_rsv_sel";
		else
			key = openReserves() ? "tips_rsv_none" : "tips_rsv_ok";

		break;

	case kEcoVillage:
		key = hasEcoVillage() ? "tips_eco_ok" : "tips_eco_none";
		break;

	case kPrivate:
	case kCorporate:
		key = "tips_mem_ok";
		break;

	default:
		break;
	}

	return key;
}

// Goal_isAvailable (42DAE0)
bool Goals::isAvailable(int goal) {
	switch (goal) {
	case kPatrol:
	case kEvidence:
	case kEvidenceClose:
	case kFeedSoy:
	case kFeedSalt:
	case kFeedRoe:
	case kFeedMusk:
	case kFirePrepare:
	case kFireBreak:
	case kNursery:
	case kReserve:
		return true;

	case kEducation:
		return (_env._state->_value20 & kEducationDeals) != 0;

	case kEmployment:
		return (_env._state->_value20 & kEmploymentDeals) != 0 && !hasParkGrant();

	case kParkGrant:
		return hasParkRestore();

	case kEcoVillage:
		return !hasEcoVillage();

	default:
		return false;
	}
}

// Goal_canStart (42DBA0)
bool Goals::canStart(int goal) {
	switch (goal) {
	case kPatrol:
		if (_env._state->_flag24)
			return _env._grid->countCells(kCellMarked, kCellFlood, 0, 0, 63, 63) > 0;

		return _env._editor->object() != nullptr;

	case kNursery:
		return _env._state->_flag24 && _env._grid->countCells(kCellMarked, kCellSelected, 0, 0, 63, 63) == 1;

	case kEducation:
	case kEmployment:
	case kParkRestore:
	case kParkGrant:
	case kEvidence:
	case kEvidenceClose:
	case kFeedSoy:
	case kFeedSalt:
	case kFeedRoe:
	case kFeedMusk:
	case kFireTeam:
	case kFirePrepare:
	case kFireBreak:
	case kGeneral:
	case kReserve:
	case kEcoVillage:
	case kPrivate:
	case kCorporate:
	case kFunds:
		return true;

	default:
		return false;
	}
}

// Goal_isRunning (42DC70)
bool Goals::isRunning(int goal) {
	switch (goal) {
	case kPatrol:
		return !_env._state->_flag24 && !_env._editor->object();

	case kEducation:
		for (uint i = 0; i < _env._objects->size(); i++) {
			const MapObject *village = _env._objects->at(i);

			if (village->_type == MapObject::kVillage && (village->_flags & kEducationDeals))
				return true;
		}

		return false;

	case kParkGrant:
		return firstObject(MapObject::kVillage, MapObject::kParkGrant, 0) != nullptr;

	case kFeedSoy:
	case kFeedSalt:
	case kFeedRoe:
	case kFeedMusk:
	case kFirePrepare:
	case kFireBreak: {
		// Goal_hasRunning (437900)
		const MapObject *object = firstObject(_env._table->find(_env._state->_id)->_object, 0, 0);

		return object && (object->_flags & MapObject::kRunning);
	}

	case kFireTeam:
		return hasFireTeam();

	case kNursery:
		return !_env._state->_flag24;

	case kPrivate:
	case kCorporate:
		return _env._deals->isActive(goal);

	default:
		return false;
	}
}

} // End of namespace AniGames

} // End of namespace NGI
