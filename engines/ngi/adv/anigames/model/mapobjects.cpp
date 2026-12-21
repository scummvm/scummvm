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
#include "ngi/adv/anigames/model/mapobjects.h"

namespace NGI {

namespace AniGames {

// the villages of the table 470090: the bit in the poaching masks and the place of the pictures
static const struct {
	const char *_key;
	int _bit;
	int _x;
	int _y;
} kVillages[] = {
	{ "v_ovchn", 0x1, 1013, 900 }, { "v_anane", 0x2, 1382, 632 }, { "v_gorna", 0x4, 1294, 649 }, { "v_filip", 0x8, 1167, 883 },
	{ "v_suhrk", 0x10, 1126, 1172 }, { "v_nezhn", 0x20, 1425, 555 }, { "v_veniv", 0x40, 1411, 621 }, { "v_tihoe", 0x80, 1463, 464 },
	{ "v_kroun", 0x100, 1350, 147 }, { "v_zanad", 0x200, 1247, 791 }, { "v_bezve", 0x400, 1105, 1272 }, { "v_andre", 0x800, 708, 1740 },
	{ "v_gvozd", 0x1000, 463, 1644 }
};

// the education deals of a village (table 46FF60): the flag of the village and the deal
static const struct {
	uint32 _flag;
	int _deal;
} kVillageDeals[5] = {
	{ 0x100000, 3 }, { 0x200000, 4 }, { 0x400000, 5 }, { 0x800000, 6 }, { 0x1000000, 7 }
};

MapObject::MapObject(MapObjects *owner, int type) : _type(type), _owner(owner) {
	const MapObjects::Env &env = owner->env();

	if (type >= kDefence)
		_start = -1;

	if (type == kPatrol || type == kNursery) {
		const char *key = type == kPatrol ? "default_poa_name" : "default_rei_name";
		const int number = type == kPatrol ? owner->nextPatrolNumber() : owner->nextNurseryNumber();
		const Common::String text = env._texts ? env._texts->get(key) : Common::String();

		_name = Common::String::format("%s%d", text.c_str(), number);
	}

	if (type == kPatrol) {
		_equip.reset(new EquipGrid(env._equipment, env._clock));
		_equip->reset();
	}
}

// MapObject_setFlags (43A240)
void MapObject::setFlags(uint32 flags) {
	const uint32 old = _flags;

	_flags |= flags;

	if (old != _flags)
		_dirty = true;
}

// MapObject_clearFlags (43A260)
void MapObject::clearFlags(uint32 flags) {
	const uint32 old = _flags;

	_flags &= ~flags;

	if (old != _flags)
		_dirty = true;
}

// MapObject_toggleFlags (43A280)
void MapObject::toggleFlags(uint32 flags) {
	const uint32 old = _flags;

	if (_flags & flags)
		_flags &= ~flags;
	else
		_flags |= flags;

	if (old != _flags)
		_dirty = true;
}

// the slot 24 of the classes
int MapObject::account() const {
	switch (_type) {
	case kPatrol:
		return Funds::kPoachers;

	case kVillage:
		return Funds::kEducation;

	case kFireTeam:
	case kFirePrepare:
	case kFireBreak:
		return Funds::kFire;

	case kNursery:
	case kFeedSoy:
	case kFeedSalt:
	case kFeedMusk:
	case kFeedRoe:
		return Funds::kFodder;

	default:
		return 0;
	}
}

// the slot 28 of the classes
int MapObject::dealId() const {
	switch (_type) {
	case kPatrol:
		return 1;

	case kVillage:
		return (_flags & kParkGrant) ? 14 : 2;

	case kReserve:
		return 28;

	case kFireTeam:
		return 23;

	case kFirePrepare:
		return 24;

	case kFireBreak:
		return 25;

	case kGeneral:
		return 26;

	case kNursery:
		return 27;

	case kFeedSoy:
		return 18;

	case kFeedSalt:
		return 19;

	case kFeedMusk:
		return 21;

	case kFeedRoe:
		return 20;

	default:
		return 0;
	}
}

// MapObject_ageSteps (442210), the slot 36 of the fire classes
int MapObject::ageSteps() const {
	if (_type == kDefence)
		return 1;

	return (_owner->env()._clock->totalDays() - _start) / 150 + 1;
}

// MapObject_start (4420F0)
void MapObject::start() {
	setFlags(kRunning);
	_start = _owner->env()._clock->totalDays();
	_step = 0;
}

// MapObject_stop (442120)
void MapObject::stop() {
	clearFlags(0x80010000);
	_start = -1;
	_step = 0;
}

// MapObject_snapshotDate31 (43BB80)
void MapObject::snapshotAliveDate() {
	_aliveDate = _owner->env()._clock->totalDays();
}

// MapObject_snapshotDate29 (43AF20)
void MapObject::snapshotStamp() {
	_stamp = _owner->env()._clock->totalDays();
}

// MapObject_snapshotDate28 (43B240)
void MapObject::snapshotStart() {
	_start = _owner->env()._clock->totalDays();
}

// MapObject_snapshotDate32 (43BBB0)
void MapObject::snapshotProfitDate() {
	_profitDate = _owner->env()._clock->totalDays();
}

// MapObject_efficiency (43AE10)
double MapObject::efficiency() const {
	return _owner->env()._math->curveEfficiency((int)_cells.size()) * _equip->effect() * 5.0;
}

// the slot 20 of the classes
bool MapObject::needsApply() {
	const MapObjects::Env &env = _owner->env();
	const int day = env._clock->totalDays();

	switch (_type) {
	case kPatrol:
		// MapObject1_yearTick (43AEC0)
		if (!(_flags & kRunning) || day - _stamp <= 365)
			return _dirty;

		_stamp = day;

		return true;

	case kVillage:
		// MapObject2_tick (43BA00)
		if (_flags & kVillageEvent) {
			if (day - _aliveDate > env._misc->_eviAliveDays) {
				clearFlags(kVillageEvent);

				Event *event = env._events->push(48);

				event->_name = _name;
			}
		}

		if (!(_flags & kEcoVillage))
			return _dirty;

		if (_flags & kRunning) {
			if (day - _profitDate > 365) {
				const int low = env._deals->ecoMinProfit();
				const int span = env._deals->ecoMaxProfit() - low;

				// a crash guard: the original divides by the span
				env._funds->add(Funds::kCommon, low + (span ? env._random->next() % span : 0));
				_profitDate = day;
			}

			return _dirty;
		}

		if (day - _profitDate <= env._misc->_ecoWaitDays)
			return _dirty;

		setFlags(kRunning);
		_profitDate = day;

		return _dirty;

	case kNursery:
		// MapObject8_tick (43B160)
		if ((_flags & kRunning) && day - _start > env._misc->_reiCloseDays) {
			clearFlags(kRunning);
			clearCellFlags(kCellSelected);
			_cells.clear();

			Event *event = env._events->push(49);

			event->_name = _name;
		}

		return _dirty;

	case kDefence:
	case kFire:
	case kEpizootic:
	case kFoodEvent:
		// MapObject_isDirtyOrAged (442170)
		if (!(_flags & kRunning)) {
			return _dirty;
		} else {
			const int steps = ageSteps();

			if (steps == _step)
				return _dirty;

			_step = steps;

			return true;
		}

	default:
		return _dirty;
	}
}

// the slot 8 of the classes
void MapObject::apply() {
	const MapObjects::Env &env = _owner->env();
	Grid *grid = env._grid;

	switch (_type) {
	case kPatrol:
		poacherEffect();
		break;

	case kVillage:
		// MapObject2_applyVillagePoach (43B990)
		if (_flags & 0x30000000)
			clearFlags(0xFFF0800);

		for (uint i = 0; i < _cells.size(); i++)
			grid->cell(_cells[i]._x, _cells[i]._y)->setPoachFlags(*env._math, _bits, _flags, _factor);

		recalcUpkeep();
		break;

	case kReserve:
		// MapObject3_updatePoach (43B320)
		for (uint i = 0; i < _cells.size(); i++)
			grid->cell(_cells[i]._x, _cells[i]._y)->setAntiPoach(*env._math, _flags);

		break;

	case kFireTeam:
	case kNursery:
		recalcUpkeep();
		break;

	case kGeneral:
		// MapObject_updateLeopardRate (437240)
		if ((_flags & kRunning) && !(_flags & kHalted))
			env._math->setLeopardFactor(2);

		break;

	case kDefence:
		// the function at 441E20
		env._math->setDefenceFactor(_step);

		for (Cell *cell = grid->first(); cell; cell = cell->_next)
			cell->recalc(*env._math);

		break;

	case kFire:
		// the function at 442010
		for (uint i = 0; i < _cells.size(); i++)
			grid->cell(_cells[i]._x, _cells[i]._y)->setFoodMode(*env._math, _step);

		if (_step == 4)
			stop();

		break;

	case kEpizootic:
		// the function at 441F00
		for (uint i = 0; i < _cells.size(); i++)
			grid->cell(_cells[i]._x, _cells[i]._y)->setSpeciesFlagMods(*env._math, _step, _param);

		if (_step == 3) {
			stop();
			_param = 0;
		}

		break;

	case kFoodEvent: {
		// MapObject_updateFoodFactor (442240)
		const int mode = ((_flags & kRunning) && !(_flags & kHalted)) ? _step : 0;

		for (Cell *cell = grid->first(); cell; cell = cell->_next)
			cell->setFoodFactor(*env._math, mode);

		if (_step == 2)
			stop();

		break;
	}

	default:
		break;
	}
}

// MapObject1_poacherEffect (43AB30)
void MapObject::poacherEffect() {
	const MapObjects::Env &env = _owner->env();
	const MathConstants &math = *env._math;
	float value = 0;

	_equip->recalc();

	if (_flags & kRunning) {
		const float effect = _equip->effect();
		value = (float)(math.curveEfficiency((int)_cells.size()) * effect);
	}

	for (uint i = 0; i < _cells.size(); i++)
		env._grid->cell(_cells[i]._x, _cells[i]._y)->setFire(value);

	recalcUpkeep();
}

// MapObject_recalcUpkeep (43A5A0)
void MapObject::recalcUpkeep() {
	const MapObjects::Env &env = _owner->env();
	DealTable *deals = env._deals;

	switch (_type) {
	case kPatrol:
		_upkeep = (_flags & kRunning) ? _equip->yearCost() : 0;
		break;

	case kVillage:
		_upkeep = parkUpkeep() + dealUpkeep();
		break;

	case kFireTeam:
	case kNursery:
		_upkeep = (_flags & kRunning) ? deals->find(_type == kFireTeam ? 23 : 27)->_yearCost : 0;
		break;

	case kFirePrepare:
	case kFireBreak:
	case kFeedSoy:
	case kFeedSalt:
	case kFeedMusk:
	case kFeedRoe: {
		const double area = (double)(uint32)_cells.size() * (double)env._math->_cellArea100;
		const int64 product = (int64)deals->find(dealId())->_yearCost * (int64)roundToInt(area);

		_upkeep = (int32)product / 1000;
		break;
	}

	default:
		break;
	}
}

// MapObject_upkeepA (43A6F0): the deals of the village, a deal per house is paid for every house
int MapObject::dealUpkeep() const {
	DealTable *deals = _owner->env()._deals;
	int sum = 0;

	for (int i = 0; i < 5; i++) {
		if (!(kVillageDeals[i]._flag & _flags))
			continue;

		const DealInfo *deal = deals->find(kVillageDeals[i]._deal);

		sum += deal->_perUnit ? deal->_yearCost * _houses : deal->_yearCost;
	}

	return sum;
}

// MapObject_upkeepB (43A740)
int MapObject::parkUpkeep() const {
	return (_flags & kParkGrant) ? _owner->env()._deals->find(14)->_yearCost : 0;
}

// MapObject_clearByType (43A760)
void MapObject::clearByType() {
	switch (_type) {
	case kPatrol:
		closePatrol();
		break;

	case kVillage:
		if (_flags & kParkGrant)
			clearFlags(kParkGrant);
		else if (_flags & 0x1F00000)
			clearFlags(0x1F00000);

		break;

	case kFireTeam:
		clearFlags(kRunning);
		break;

	case kFirePrepare:
	case kFireBreak:
	case kFeedSoy:
	case kFeedSalt:
	case kFeedMusk:
	case kFeedRoe:
		clearCells();
		break;

	case kNursery:
		closeNursery();
		break;

	default:
		break;
	}
}

// Goal_closeObject (438E10)
void MapObject::closePatrol() {
	clearFlags(kSelected);
	clearFlags(kRunning);
	apply();

	for (uint i = 0; i < _cells.size(); i++) {
		Cell *cell = _owner->env()._grid->cell(_cells[i]._x, _cells[i]._y);

		cell->_flags &= ~kCellFlood;
	}

	_equip->reset();
	_cells.clear();
}

// Goal_closeObjectB (439120)
void MapObject::closeNursery() {
	clearFlags(kRunning);
	clearFlags(kSelected);
	clearCellFlags(kCellSelected);
	_cells.clear();
}

// Goal_clearCells (437710)
void MapObject::clearCells() {
	const MapObjects::Env &env = _owner->env();
	const DealInfo *deal = env._deals->find(dealId());

	clearFlags(kRunning);
	clearCellFlags(deal->_cellFlag);

	for (Cell *cell = env._grid->first(); cell; cell = cell->_next)
		cell->recalc(*env._math);

	_cells.clear();
	recalcUpkeep();
}

// Grid_setCellFlags (437960)
void MapObject::setCellFlags(uint32 flags) {
	for (uint i = 0; i < _cells.size(); i++)
		_owner->env()._grid->cell(_cells[i]._x, _cells[i]._y)->_flags |= flags;
}

// Grid_clearCellFlags (4379C0)
void MapObject::clearCellFlags(uint32 flags) {
	for (uint i = 0; i < _cells.size(); i++)
		_owner->env()._grid->cell(_cells[i]._x, _cells[i]._y)->_flags &= ~flags;
}

// Grid_collectCells (437B20)
void MapObject::collectCells(uint32 mask, uint32 none, bool append) {
	Grid *grid = _owner->env()._grid;

	if (!append)
		_cells.clear();

	for (int y = 0; y < Grid::kSize; y++) {
		for (int x = 0; x < Grid::kSize; x++) {
			const uint32 flags = grid->cell(x, y)->_flags;

			if (mask == (mask & flags) && !(flags & none)) {
				CellPos pos;

				pos._x = x;
				pos._y = y;
				_cells.push_back(pos);
			}
		}
	}
}

// Grid_loadCellsFromPicture (437A30)
void MapObject::loadCells(const char *picture) {
	uint16 pixels[Grid::kCells];

	if (!_owner->env()._maps || !_owner->env()._maps->load(picture, pixels))
		return;

	_cells.clear();

	for (int y = 0; y < Grid::kSize; y++) {
		for (int x = 0; x < Grid::kSize; x++) {
			if (!(pixels[y * Grid::kSize + x] & 0x7E0))
				continue;

			CellPos pos;

			pos._x = x;
			pos._y = y;
			_cells.push_back(pos);
		}
	}
}

// MapObject_buildBorder (43B460), MapObject_buildBorderB (43B5B0)
void MapObject::buildBorder() {
	// dword_470008: the frame of the mask of the neighbours north 1, east 2, south 4, west 8
	static const int kFrames[16] = { 13, 10, 11, 7, 9, 15, 5, 3, 12, 8, 14, 2, 6, 4, 1, 0 };
	byte inside[Grid::kSize][Grid::kSize];

	memset(inside, 0, sizeof(inside));

	for (uint i = 0; i < _cells.size(); i++)
		inside[_cells[i]._y][_cells[i]._x] = 0xFF;

	_frames.resize(_cells.size());

	for (uint i = 0; i < _cells.size(); i++) {
		const int x = _cells[i]._x;
		const int y = _cells[i]._y;
		int mask = 0;

		if (y > 0 && inside[y - 1][x])
			mask = 1;

		if (y < 63 && inside[y + 1][x])
			mask |= 4;

		if (x > 0 && inside[y][x - 1])
			mask |= 8;

		if (x < 63 && inside[y][x + 1])
			mask |= 2;

		_frames[i] = kFrames[mask];
	}
}

// MapObject_serialize (43A430) and the ones of the classes
void MapObject::save(Common::WriteStream &stream) const {
	stream.writeUint32LE(_flags);
	stream.writeSint32LE(_upkeep);
	stream.writeByte(_defaulted ? 1 : 0);
	stream.writeSint32LE(_warned);
	stream.writeSint32LE(_answer);
	stream.writeSint32LE(_cells.size());

	for (uint i = 0; i < _cells.size(); i++) {
		stream.writeSint32LE(_cells[i]._x);
		stream.writeSint32LE(_cells[i]._y);
	}

	switch (_type) {
	case kPatrol:
		_equip->save(stream);
		stream.writeSint32LE(_stamp);
		break;

	case kVillage:
		stream.writeSint32LE(_aliveDate);
		stream.writeSint32LE(_profitDate);
		break;

	case kReserve:
		stream.writeSint32LE(_cost);
		break;

	case kNursery:
		stream.writeSint32LE(_start);
		break;

	case kEpizootic:
		stream.writeSint32LE(_start);
		stream.writeSint32LE(_step);
		stream.writeSint32LE(_param);
		break;

	case kDefence:
	case kFire:
	case kFoodEvent:
		stream.writeSint32LE(_start);
		stream.writeSint32LE(_step);
		break;

	default:
		break;
	}
}

void MapObject::load(Common::ReadStream &stream) {
	_flags = stream.readUint32LE();
	_upkeep = stream.readSint32LE();
	_defaulted = stream.readByte() != 0;
	_warned = stream.readSint32LE();
	_answer = stream.readSint32LE();

	const int count = stream.readSint32LE();

	_cells.resize(count > 0 ? count : 0);

	for (uint i = 0; i < _cells.size(); i++) {
		_cells[i]._x = stream.readSint32LE();
		_cells[i]._y = stream.readSint32LE();
	}

	switch (_type) {
	case kPatrol:
		_equip->load(stream);
		_stamp = stream.readSint32LE();
		_equip->recalc();
		break;

	case kVillage:
		_aliveDate = stream.readSint32LE();
		_profitDate = stream.readSint32LE();
		break;

	case kReserve:
		_cost = stream.readSint32LE();
		buildBorder();
		break;

	case kNursery:
		_start = stream.readSint32LE();
		break;

	case kEpizootic:
		_start = stream.readSint32LE();
		_step = stream.readSint32LE();
		_param = stream.readSint32LE();
		break;

	case kDefence:
	case kFire:
	case kFoodEvent:
		_start = stream.readSint32LE();
		_step = stream.readSint32LE();

		if (_type == kFire)
			buildBorder();

		break;

	default:
		break;
	}
}

MapObjects::MapObjects(const Env &env) : _env(env) {
}

MapObject *MapObjects::add(MapObject *object) {
	_objects.push_back(Common::SharedPtr<MapObject>(object));
	object->_dirty = true;

	return object;
}

// GeoFactory_d (436250), _village (436410), _reserve (436650), _fireTeam (436900), _x, _g
MapObject *MapObjects::createEntry(const IniFile &geo, const Common::String &entry) {
	const char *key = entry.c_str();
	int wxy[2] = { 0, 0 };
	int tof[2] = { 0, 0 };
	int type = -1;

	switch (entry[0]) {
	case 'd':
		type = MapObject::kDecor;
		break;

	case 'v':
		type = MapObject::kVillage;
		break;

	case 'r':
		type = MapObject::kReserve;
		break;

	case 'f':
		type = MapObject::kFireTeam;
		break;

	case 'g':
		type = MapObject::kGeneral;
		break;

	case 'x':
		type = MapObject::kDefence;
		break;

	default:
		return nullptr;
	}

	MapObject *object = new MapObject(this, type);
	uint32 flags = 0;

	geo.getPair(key, "wxy", wxy);

	if (type == MapObject::kDecor || type == MapObject::kVillage || type == MapObject::kReserve) {
		geo.getPair(key, "tof", tof);

		object->_pos[0] = wxy[0];
		object->_pos[1] = wxy[1];
		object->_label[0] = wxy[0] + tof[0];
		object->_label[1] = wxy[1] + tof[1];
	} else if (type == MapObject::kDefence) {
		object->_extra[0] = wxy[0];
		object->_extra[1] = wxy[1];
	} else {
		object->_pos[0] = wxy[0];
		object->_pos[1] = wxy[1];
		object->_label[0] = wxy[0];
		object->_label[1] = wxy[1];
	}

	if (type != MapObject::kFireTeam && type != MapObject::kGeneral && type != MapObject::kDefence)
		object->_name = _env._texts ? _env._texts->get(key) : entry;

	object->_key = entry;

	switch (type) {
	case MapObject::kDecor:
		if (geo.getInt(key, "on_x3"))
			flags = 0x4000;

		if (geo.getInt(key, "on_x1"))
			flags |= 0x2000;

		if (geo.getInt(key, "water"))
			flags |= 0x8000;

		break;

	case MapObject::kVillage:
		if (geo.getInt(key, "deer_park"))
			flags = MapObject::kDeerPark;

		for (uint i = 0; i < ARRAYSIZE(kVillages); i++) {
			if (entry == kVillages[i]._key) {
				object->_bits = kVillages[i]._bit;
				object->_extra[0] = kVillages[i]._x;
				object->_extra[1] = kVillages[i]._y;
			}
		}

		object->_houses = geo.getInt(key, "n_vil");
		object->_factor = geo.getFloat(key, "k_vil");
		object->loadCells((entry + ".ngb").c_str());
		break;

	case MapObject::kReserve:
		if (geo.getInt(key, "working"))
			flags = MapObject::kRunning;

		object->_cost = geo.getInt(key, "cost");
		object->_bonus = geo.getInt(key, "bonus");
		object->loadCells((entry + ".ngb").c_str());
		object->buildBorder();
		break;

	default:
		break;
	}

	object->setFlags(flags);

	return add(object);
}

// MapObjects_load (4358A0), MapObjects_loadGeoIni (435550)
void MapObjects::load(const IniFile &geo) {
	Common::Array<Common::String> lines;

	_objects.clear();
	geo.getSection("enum", lines);

	for (uint i = 0; i < lines.size(); i++) {
		Common::String entry = lines[i];

		entry.trim();

		if (!entry.empty())
			createEntry(geo, entry);
	}

	for (int i = 0; i < 10; i++)
		add(new MapObject(this, MapObject::kPatrol));

	for (int i = 0; i < 10; i++)
		add(new MapObject(this, MapObject::kNursery));

	for (int i = 0; i < 8; i++)
		add(new MapObject(this, MapObject::kFire));

	static const int kFixed[] = {
		MapObject::kEpizootic, MapObject::kFoodEvent, MapObject::kFeedSoy, MapObject::kFeedSalt,
		MapObject::kFeedMusk, MapObject::kFeedRoe, MapObject::kFirePrepare, MapObject::kFireBreak
	};

	for (uint i = 0; i < ARRAYSIZE(kFixed); i++)
		add(new MapObject(this, kFixed[i]));

	_nextDealDay = 0;
}

// MapObjects_tick (4358C0)
void MapObjects::tick() {
	bool changed = false;

	for (uint i = 0; i < _objects.size(); i++) {
		MapObject *object = _objects[i].get();

		if (object->needsApply()) {
			changed = true;
			object->apply();
			object->_dirty = false;
		}
	}

	if (_env._clock->totalDays() > _nextDealDay) {
		_nextDealDay = _env._misc->_payDealsDays + _env._clock->totalDays();
		dealTick();
	}

	if (changed) {
		for (uint i = 0; i < _observers.size(); i++)
			_observers[i]->onObjectsChanged(this);
	}
}

// MapObjects_dealTick (435970)
void MapObjects::dealTick() {
	Funds *funds = _env._funds;

	for (uint i = 0; i < _objects.size(); i++) {
		MapObject *object = _objects[i].get();

		if (!object->_upkeep)
			continue;

		const int amount = object->_upkeep * _env._misc->_payDealsDays / 365;
		const int account = object->account();
		int eventId = -1;
		int *answer = nullptr;

		if (!object->_defaulted) {
			if (funds->get(account, amount) <= 0) {
				if (object->_warned) {
					if (object->_answer) {
						object->_defaulted = true;
					} else {
						eventId = 59;
						object->clearByType();
					}

					object->_warned = 0;
					object->_answer = 0;
				} else {
					funds->drain(account);

					if (_env._messages) {
						eventId = 58;
						answer = &object->_answer;
						object->_answer = 0;
						object->_warned = 1;
					} else {
						object->clearByType();
					}
				}
			} else {
				funds->subtract(account, amount);
			}
		}

		if (object->_defaulted) {
			if (funds->get(Funds::kCommon, amount) <= 0) {
				funds->drain(Funds::kCommon);
				eventId = 60;
				answer = nullptr;
				object->clearByType();
			} else {
				funds->subtract(Funds::kCommon, amount);
			}

			if (funds->get(account, amount) > 0)
				object->_defaulted = false;
		}

		if (eventId != -1) {
			Event *event = _env._events->push(eventId);
			const DealInfo *deal = _env._deals->find(object->dealId());

			event->_answer = answer;
			event->_param = deal->_adviser;
			event->_deal = deal->_id;

			if (object->_type == MapObject::kVillage || object->_type == MapObject::kPatrol || object->_type == MapObject::kNursery)
				event->_name = object->_name;
		}
	}
}

// MapObjects_find (439680)
MapObject *MapObjects::find(int type, uint32 flags, uint32 none) {
	for (uint i = 0; i < _objects.size(); i++) {
		MapObject *object = _objects[i].get();

		if (object->_type == type && flags == (flags & object->_flags) && !(object->_flags & none))
			return object;
	}

	return nullptr;
}

// MapObjects_serialize (435E60)
void MapObjects::save(Common::WriteStream &stream) const {
	for (uint i = 0; i < _objects.size(); i++)
		_objects[i]->save(stream);

	stream.writeSint32LE(_nextDealDay);
}

void MapObjects::load(Common::ReadStream &stream) {
	for (uint i = 0; i < _objects.size(); i++)
		_objects[i]->load(stream);

	_nextDealDay = stream.readSint32LE();
}

} // End of namespace AniGames

} // End of namespace NGI
