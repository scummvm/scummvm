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

#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/resources.h"

namespace NGI {

namespace AniGames {

// the 1/36 of a decade in a year (flt_470B14)
static const double kDecade = (double)0.027777778f;
// flt_470E2C: 1 / 252, flt_470E28
static const double kPixelScale = (double)0.0039682542f;
static const double kPoachScale = (double)0.98439997f;

bool ResourceMaps::load(const char *name, uint16 *pixels) {
	Common::Array<byte> file;

	// 16 bytes of header (0, 0, 63, 63, tag) and 64 x 64 words
	if (!_resources->loadGfxMember(name, file) || file.size() < 16 + 2 * Grid::kCells || READ_LE_UINT32(file.data() + 12) != 0x01F0CD16) {
		warning("ResourceMaps: the map %s is not a 64 x 64 picture", name);

		return false;
	}

	for (int i = 0; i < Grid::kCells; i++)
		pixels[i] = READ_LE_UINT16(file.data() + 16 + 2 * i);

	return true;
}

float *Cell::block(int species) {
	switch (species) {
	case 0:
		return _musk;
	case 1:
		return _roe;
	case 2:
		return _deer;
	default:
		return _leo;
	}
}

// Cell_init (43F800)
void Cell::init(int step, const MathConstants &math) {
	if (step == 1) {
		for (int i = 0; i < 4; i++) {
			_leo[i] = 0;
			_musk[i] = 0;
			_roe[i] = 0;
			_deer[i] = 0;
		}

		_musk[4] = _musk[5] = 1;

		for (int i = 4; i < 8; i++)
			_roe[i] = _deer[i] = 1;

		_poachBase = _netPoach = _fire = _patrol = _education = _hunting = _poachers = _protection = 0;
		_food[0] = _food[1] = _food[2] = 1;
	} else if (step == 2) {
		if (_musk[1] == 0 && _roe[1] == 0 && _deer[1] == 0)
			_leo[1] = 0;
		else
			_flags |= kCellPresent;

		if (_musk[1] == 0)
			_musk[0] = 0;

		if (_roe[1] == 0)
			_roe[0] = 0;

		if (_deer[1] == 0)
			_deer[0] = 0;

		if (_leo[1] == 0)
			_leo[0] = 0;

		recalc(math);
		updatePoach();
	}
}

// the tail of Cell_init (43F800) and of the poaching setters (43FF80, 440090, 4400F0)
void Cell::updatePoach() {
	if (!(_flags & kCellValid))
		return;

	const double poachers = (double)_hunting + _poachBase;
	const double protection = (double)_patrol + _education + _fire;

	_poachers = (float)poachers;
	_protection = (float)protection;
	_netPoach = (float)(poachers - protection);
}

// Cell_recalcConstants (43FC80)
void Cell::recalc(const MathConstants &math) {
	const MathConstants::Prey &musk = math._prey[MathConstants::kMusk];
	const MathConstants::Prey &roe = math._prey[MathConstants::kRoe];
	const MathConstants::Prey &deer = math._prey[MathConstants::kDeer];
	const float muskFood = (_flags & kCellFodder) ? musk._food : 1.0f;

	_musk[4] = muskFood;
	_roe[4] = (_flags & kCellFodder) ? roe._food : 1.0f;
	_deer[4] = (_flags & kCellDeerFodder) ? deer._food : 1.0f;
	_roe[5] = (_flags & kCellSoyFood) ? roe._soy : 1.0f;
	_deer[5] = (_flags & kCellSoyFood) ? deer._soy : 1.0f;
	_roe[6] = (_flags & kCellSalt) ? roe._salt : 1.0f;
	_deer[6] = (_flags & kCellSalt) ? deer._salt : 1.0f;

	_musk[2] = (float)((double)_musk[5] * _musk[1] * muskFood * math._defenceFactor);

	const double food = (double)_food[2] * _food[0];

	_roe[2] = (float)((double)_roe[7] * _roe[1] * food * _roe[5] * _roe[4]);
	_deer[2] = (float)((double)_deer[7] * _deer[1] * food * _deer[5] * _deer[4]);
}

// Cell_decadeUpdate (43F9B0)
void Cell::decadeUpdate(const MathConstants &math, int *overflow) {
	const double preySum = (double)_musk[0] + _roe[0] + _deer[0];
	const double press = preySum == 0.0 ? 0.0 : (double)math._leoRequired * _leo[0] / preySum;
	const double open = 1.0 - _netPoach;
	const MathConstants::Prey &muskData = math._prey[MathConstants::kMusk];
	const MathConstants::Prey &roeData = math._prey[MathConstants::kRoe];
	const MathConstants::Prey &deerData = math._prey[MathConstants::kDeer];

	if (_musk[1] != 0.0f) {
		const double value = (((open * muskData._growth - (double)muskData._predation * press - 1.0) * kDecade) + 1.0) * _musk[0];

		_musk[0] = (float)value;

		if (value > _musk[2]) {
			_musk[3] = (float)(value - _musk[2]);
			_musk[0] = _musk[2];
			overflow[0] = 255;

			if (!(_flags & 0x12000000))
				_flags |= kCellOverflowMusk;
		} else {
			_flags &= ~kCellOverflowMusk;

			if (_musk[0] < 0.0f)
				_musk[0] = 0;

			_musk[3] = 0;
		}
	}

	if (_roe[1] != 0.0f) {
		const double value = (((open * _food[1] * _roe[6] * roeData._growth - (double)roeData._predation * press - 1.0) * kDecade) + 1.0) * _roe[0];

		_roe[0] = (float)value;

		if (value > _roe[2]) {
			_roe[3] = (float)(value - _roe[2]);
			_roe[0] = _roe[2];
			overflow[1] = 255;

			if (!(_flags & 0x24000000))
				_flags |= kCellOverflowRoe;
		} else {
			_flags &= ~kCellOverflowRoe;

			if (_roe[0] < 0.0f)
				_roe[0] = 0;

			_roe[3] = 0;
		}
	}

	if (_deer[1] != 0.0f) {
		const double value = (((open * _food[1] * _deer[6] * deerData._growth - (double)deerData._predation * press - 1.0) * kDecade) + 1.0) * _deer[0];

		_deer[0] = (float)value;

		if (value > _deer[2]) {
			_deer[3] = (float)(value - _deer[2]);
			_deer[0] = _deer[2];
			overflow[2] = 255;

			if (!(_flags & 0x48000000))
				_flags |= kCellOverflowDeer;
		} else {
			_flags &= ~kCellOverflowDeer;

			if (_deer[0] < 0.0f)
				_deer[0] = 0;

			_deer[3] = 0;
		}
	}

	if (_leo[1] != 0.0f) {
		_leo[0] = (float)((((open * math._leoFactor * math._leoGrowth) - 1.0) * kDecade + 1.0) * _leo[0]);

		const double target = ((double)_musk[0] + _roe[0] + _deer[0]) / math._leoRequired;

		_leo[2] = (float)target;

		if (target < _leo[0]) {
			_leo[3] = (float)((double)_leo[0] - target);
			_leo[0] = _leo[2];
			overflow[3] = 255;
		} else {
			_leo[3] = 0;
		}
	}
}

// Cell_distributeOverflow (43FD80)
void Cell::distributeOverflow(int species) {
	float *targets[9];
	double room[9];
	int count = 0;
	double total = 0.0;
	Cell *around[9];

	for (int i = 0; i < kNeighbours; i++)
		around[i] = _neighbour[i];

	around[8] = _link;

	for (int i = 0; i < 9; i++) {
		Cell *other = around[i];

		if (!other)
			continue;

		float *block = other->block(species);

		if (block[1] == 0.0f)
			continue;

		const double free = (double)block[2] - block[0];

		if (free > 0.0) {
			room[count] = (float)free;
			targets[count++] = block;
			total = total + free;
		}
	}

	if (count > 0) {
		float *own = block(species);

		if (total < own[3])
			own[3] = (float)total;

		const double scale = 1.0 / total;

		for (int i = 0; i < count; i++) {
			const double share = room[i] * own[3];

			targets[i][0] = (float)(share * scale + targets[i][0]);
		}
	}
}

// Cell_setPoachFlags (43FF80)
void Cell::setPoachFlags(const MathConstants &math, uint32 bits, uint32 flags, float factor) {
	if (flags & 0x30020000) {
		_poachBits &= ~bits;

		if (_poachBits & 0x1FFF) {
			updatePoach();
			return;
		}

		_education = 0;
		_hunting = 0;
	} else {
		double education = 0.0;
		double employment = 0.0;

		for (int i = 0; i < 5; i++) {
			if (flags & (0x100000u << i))
				education = education + math._education[i];
		}

		for (int i = 0; i < 3; i++) {
			if (flags & (0x2000000u << i))
				employment = employment + math._employment[i];
		}

		_poachBits |= bits;
		_education = (float)((employment + education) * factor);
		_hunting = math._hunting;
	}

	updatePoach();
}

// Cell_setAntiPoach (440090)
void Cell::setAntiPoach(const MathConstants &math, uint32 flags) {
	if (flags & kCellPatrolled)
		_patrol = math._reserve;

	updatePoach();
}

// Cell_setFire (4400F0)
void Cell::setFire(float fire) {
	_fire = fire;
	updatePoach();
}

// Cell_setFoodMode (440140)
void Cell::setFoodMode(const MathConstants &math, int mode) {
	switch (mode) {
	case 0:
	case 4:
		_food[1] = 1.0f;
		_food[2] = 1.0f;
		_flags &= ~kCellBurning;
		break;
	case 1:
	case 2:
	case 3:
		_food[1] = math._fireFood[mode - 1];
		_food[2] = math._fireLeo[mode - 1];
		break;
	default:
		break;
	}

	recalc(math);
}

// Cell_setSpeciesFlagMods (4401E0)
void Cell::setSpeciesFlagMods(const MathConstants &math, int mode, uint32 flags) {
	const uint32 species[3] = { 0x2000000, 0x4000000, 0x8000000 };
	float *base[3] = { &_musk[5], &_roe[7], &_deer[7] };

	switch (mode) {
	case 0:
	case 3:
		_flags &= ~(flags | 0x70000000);

		for (int i = 0; i < 3; i++) {
			if (flags & species[i])
				*base[i] = 1.0f;
		}

		break;
	case 1:
		_flags |= flags;

		for (int i = 0; i < 3; i++) {
			if (flags & species[i])
				*base[i] = math._prey[i]._epizootic[0];
		}

		break;
	case 2:
		for (int i = 0; i < 3; i++) {
			if (flags & species[i])
				*base[i] = math._prey[i]._epizootic[1];
		}

		break;
	default:
		break;
	}

	recalc(math);
}

// Cell_setFoodFactor (4402E0)
void Cell::setFoodFactor(const MathConstants &math, int mode) {
	_food[0] = 1.0f;

	if (mode == 1) {
		if (!(_flags & kCellSoyFood))
			_food[0] = math._winterSoy;

		if (!(_flags & kCellFodder))
			_food[0] = (float)((double)math._winterFood * _food[0]);
	}

	recalc(math);
}

// Cell_serialize (440390)
void Cell::save(Common::WriteStream &stream) const {
	stream.writeUint32LE(_flags);
	stream.writeUint32LE(_poachBits);

	for (int i = 0; i < 6; i++)
		stream.writeFloatLE(_musk[i]);

	for (int i = 0; i < 8; i++)
		stream.writeFloatLE(_roe[i]);

	for (int i = 0; i < 8; i++)
		stream.writeFloatLE(_deer[i]);

	for (int i = 0; i < 4; i++)
		stream.writeFloatLE(_leo[i]);

	stream.writeFloatLE(_netPoach);
	stream.writeFloatLE(_fire);
	stream.writeFloatLE(_patrol);
	stream.writeFloatLE(_education);
	stream.writeFloatLE(_hunting);
	stream.writeFloatLE(_poachers);
	stream.writeFloatLE(_protection);

	for (int i = 0; i < 3; i++)
		stream.writeFloatLE(_food[i]);
}

void Cell::load(Common::ReadStream &stream, const MathConstants &math) {
	_flags = stream.readUint32LE();
	_poachBits = stream.readUint32LE();

	for (int i = 0; i < 6; i++)
		_musk[i] = stream.readFloatLE();

	for (int i = 0; i < 8; i++)
		_roe[i] = stream.readFloatLE();

	for (int i = 0; i < 8; i++)
		_deer[i] = stream.readFloatLE();

	for (int i = 0; i < 4; i++)
		_leo[i] = stream.readFloatLE();

	_netPoach = stream.readFloatLE();
	_fire = stream.readFloatLE();
	_patrol = stream.readFloatLE();
	_education = stream.readFloatLE();
	_hunting = stream.readFloatLE();
	_poachers = stream.readFloatLE();
	_protection = stream.readFloatLE();

	for (int i = 0; i < 3; i++)
		_food[i] = stream.readFloatLE();

	recalc(math);
	updatePoach();
}

Grid::Grid(const MathConstants *math) : _math(math) {
	_cells.resize(kCells);

	for (int y = 0; y < kSize; y++) {
		for (int x = 0; x < kSize; x++) {
			Cell *c = cell(x, y);

			c->_x = x;
			c->_y = y;
		}
	}
}

// Grid_zeroTotals (43FE20)
void Grid::zeroTotals() {
	_totals = GridTotals();
}

// Grid_accumulate (43FE90)
void Grid::accumulate(const Cell *c) {
	const float *blocks[4] = { c->_musk, c->_roe, c->_deer, c->_leo };

	for (int i = 0; i < 4; i++) {
		if (blocks[i][1] != 0.0f) {
			if (blocks[i][0] > _totals._max[i])
				_totals._max[i] = blocks[i][0];

			_totals._sum[i] = (float)((double)_totals._sum[i] + blocks[i][0]);
		}
	}
}

void Grid::accumulateAll() {
	for (uint i = 0; i < _cells.size(); i++) {
		if (_cells[i]._flags & kCellValid)
			accumulate(&_cells[i]);
	}
}

void Grid::recount() {
	zeroTotals();
	accumulateAll();
}

void Grid::notify() {
	for (uint i = 0; i < _observers.size(); i++)
		_observers[i]->onGridChanged(this);
}

// Grid_onClockEvent (4411A0)
void Grid::onClockEvent(GameClock *clock, int events) {
	if (!(events & GameClock::kDecade))
		return;

	zeroTotals();
	decadeUpdate();
	accumulateAll();
	notify();
}

// Grid_decadeUpdate (441200)
void Grid::decadeUpdate() {
	for (uint i = 0; i < _cells.size(); i++) {
		if (_cells[i]._flags & kCellValid)
			_cells[i].decadeUpdate(*_math, _totals._overflow);
	}

	for (int species = 0; species < 4; species++) {
		if (!_totals._overflow[species])
			continue;

		for (uint i = 0; i < _cells.size(); i++) {
			if (_cells[i].block(species)[3] != 0.0f)
				_cells[i].distributeOverflow(species);
		}
	}
}

// Grid_loadDensity (440CF0)
bool Grid::loadDensity(MapSource &maps, const char *name, int species, int field, float scale) {
	uint16 pixels[kCells];

	if (!maps.load(name, pixels))
		return false;

	for (int i = 0; i < kCells; i++) {
		const uint value = (pixels[i] >> 3) & 0xFC;

		_cells[i].block(species)[field] = (float)((double)value * scale * kPixelScale);
	}

	return true;
}

// Grid_loadFlagMap (440D80)
bool Grid::loadFlagMap(MapSource &maps, const char *name, uint32 flag) {
	uint16 pixels[kCells];

	if (!maps.load(name, pixels))
		return false;

	for (int i = 0; i < kCells; i++) {
		if (pixels[i] & 0x7E0)
			_cells[i]._flags |= flag;
	}

	return true;
}

// Grid_loadZones (440DF0)
bool Grid::loadZones(MapSource &maps) {
	uint16 pixels[kCells];

	if (!maps.load("zones.ngb", pixels))
		return false;

	for (int i = 0; i < kCells; i++) {
		const uint red = (pixels[i] >> 8) & 0xF8;
		const uint green = (pixels[i] >> 3) & 0xFC;
		const uint blue = 8 * (pixels[i] & 0x1F);

		if (red) {
			if (green && blue)
				_cells[i]._zone = 2;
		} else if (green) {
			if (!blue)
				_cells[i]._zone = 0;
		} else if (blue) {
			_cells[i]._zone = 1;
		}
	}

	return true;
}

// Grid_init (440B30)
bool Grid::init(MapSource &maps) {
	linkNeighbours(1);

	for (uint i = 0; i < _cells.size(); i++)
		_cells[i].init(1, *_math);

	const float scale = (float)(1.0 / _math->_densityScale);
	const MathConstants::Prey &musk = _math->_prey[MathConstants::kMusk];
	const MathConstants::Prey &roe = _math->_prey[MathConstants::kRoe];
	const MathConstants::Prey &deer = _math->_prey[MathConstants::kDeer];
	bool ok = loadDensity(maps, "leo0.ngb", 3, 0, 0.2156f);

	ok = loadDensity(maps, "leo1.ngb", 3, 1, 1.0f) && ok;
	ok = loadDensity(maps, "musk0.ngb", 0, 0, (float)((double)musk._densityMin * scale)) && ok;
	ok = loadDensity(maps, "musk1.ngb", 0, 1, (float)((double)musk._densityMax * scale)) && ok;
	ok = loadDensity(maps, "roe0.ngb", 1, 0, (float)((double)roe._densityMin * scale)) && ok;
	ok = loadDensity(maps, "roe1.ngb", 1, 1, (float)((double)roe._densityMax * scale)) && ok;
	ok = loadDensity(maps, "deer0.ngb", 2, 0, (float)((double)deer._densityMin * scale)) && ok;
	ok = loadDensity(maps, "deer1.ngb", 2, 1, (float)((double)deer._densityMax * scale)) && ok;

	// the poaching map is read into +152, the field after the leopard block
	{
		uint16 pixels[kCells];
		const float poach = (float)((double)_math->_poachTotal * kPoachScale);

		if (maps.load("poa.ngb", pixels)) {
			for (int i = 0; i < kCells; i++)
				_cells[i]._poachBase = (float)((double)((pixels[i] >> 3) & 0xFC) * poach * kPixelScale);
		} else {
			ok = false;
		}
	}

	ok = loadFlagMap(maps, "fire1.ngb", kCellFire1) && ok;
	ok = loadFlagMap(maps, "fire2.ngb", kCellFire2) && ok;
	ok = loadFlagMap(maps, "soy.ngb", kCellSoyMap) && ok;
	ok = loadZones(maps) && ok;

	for (uint i = 0; i < _cells.size(); i++)
		_cells[i].init(2, *_math);

	linkNeighbours(2);
	recount();

	return ok;
}

// Grid_linkNeighbours (440EA0)
void Grid::linkNeighbours(int step) {
	for (int y = 0; y < kSize; y++) {
		for (int x = 0; x < kSize; x++) {
			Cell *c = cell(x, y);

			if (step == 1) {
				c->_link = nullptr;

				if (x + 1 < kSize)
					c->_next = cell(x + 1, y);
				else
					c->_next = y + 1 < kSize ? cell(0, y + 1) : nullptr;

				continue;
			}

			if (step != 2)
				continue;

			// the cell on a side is a neighbour only when it is a valid one
			Cell *north = nullptr;
			Cell *northEast = nullptr;
			Cell *northWest = nullptr;
			Cell *south = nullptr;
			Cell *southEast = nullptr;
			Cell *southWest = nullptr;

			if (y > 0) {
				north = (cell(x, y - 1)->_flags & kCellValid) ? cell(x, y - 1) : nullptr;
				northWest = x > 0 && (cell(x - 1, y - 1)->_flags & kCellValid) ? cell(x - 1, y - 1) : nullptr;
				northEast = x + 1 < kSize && (cell(x + 1, y - 1)->_flags & kCellValid) ? cell(x + 1, y - 1) : nullptr;
			}

			if (y + 1 < kSize) {
				south = (cell(x, y + 1)->_flags & kCellValid) ? cell(x, y + 1) : nullptr;
				southWest = x > 0 && (cell(x - 1, y + 1)->_flags & kCellValid) ? cell(x - 1, y + 1) : nullptr;
				southEast = x + 1 < kSize && (cell(x + 1, y + 1)->_flags & kCellValid) ? cell(x + 1, y + 1) : nullptr;
			}

			c->_neighbour[0] = north;
			c->_neighbour[1] = northEast;
			c->_neighbour[2] = x + 1 < kSize && (cell(x + 1, y)->_flags & kCellValid) ? cell(x + 1, y) : nullptr;
			c->_neighbour[3] = southEast;
			c->_neighbour[4] = south;
			c->_neighbour[5] = southWest;
			c->_neighbour[6] = x > 0 && (cell(x - 1, y)->_flags & kCellValid) ? cell(x - 1, y) : nullptr;
			c->_neighbour[7] = northWest;
		}
	}

	if (step != 2)
		return;

	// the cells of the two sides of a pass are partners (the tables on the stack of 440EA0)
	static const int kColumn[9] = { 43, 44, 44, 43, 42, 43, 42, 42, 41 };
	static const int kRow[9] = { 7, 8, 9, 10, 11, 12, 13, 14, 15 };
	static const int kSpan[9] = { 5, 4, 4, 5, 6, 4, 4, 4, 5 };

	for (int i = 0; i < 9; i++) {
		Cell *a = cell(kColumn[i], kRow[i]);
		Cell *b = cell(kColumn[i] + kSpan[i], kRow[i]);

		a->_link = b;
		b->_link = a;
	}
}

// Grid_removeOneLeopard (441390)
void Grid::removeOneLeopard() {
	if (_totals._sum[3] < 1.0f)
		return;

	double part = 0.0;

	for (uint i = 0; i < _cells.size(); i++) {
		Cell &c = _cells[i];

		if (c._leo[0] >= 1.0f) {
			c._leo[0] = (float)((double)c._leo[0] - 1.0);
			break;
		}

		if (c._leo[0] > 0.0f) {
			part = part + c._leo[0];
			c._leo[0] = 0;

			if (part >= 1.0) {
				c._leo[0] = (float)(1.0 - part);
				break;
			}
		}
	}

	recount();
	notify();
}

// Grid_statistics (441560)
void Grid::statistics(GridStats &stats, bool hasPatrol, float leopardBase) const {
	double leo = 0;
	double musk = 0;
	double roe = 0;
	double deer = 0;
	double preyTotal = 0;
	double poach = 0;
	double protect = 0;
	double status = 0;
	int count = 0;
	bool hasLeo = false;
	bool hasMusk = false;
	bool hasRoe = false;
	bool hasDeer = false;

	for (uint i = 0; i < _cells.size(); i++) {
		const Cell &c = _cells[i];

		if (!(c._flags & kCellMarked))
			continue;

		if (c._leo[1] != 0.0f) {
			hasLeo = true;
			leo = leo + c._leo[0];
		}

		if (c._musk[1] != 0.0f) {
			hasMusk = true;
			musk = musk + c._musk[0];
		}

		if (c._roe[1] != 0.0f) {
			hasRoe = true;
			roe = roe + c._roe[0];
		}

		if (c._deer[1] != 0.0f) {
			hasDeer = true;
			deer = deer + c._deer[0];
		}

		preyTotal = c._deer[1] + c._roe[1] + preyTotal + c._musk[1];
		poach = poach + c._netPoach;
		protect = protect + c._protection;

		if (hasPatrol)
			status = status + 0.5;

		if (c._flags & kCellStatusB)
			status = status + 0.25;

		if (c._flags & kCellStatusA)
			status = status + 0.25;

		count++;
	}

	stats._hasLeopards = hasLeo;
	stats._hasRoe = hasRoe;
	stats._hasMusk = hasMusk;
	stats._leopards = (float)leo;
	stats._roe = (float)roe;
	stats._musk = (float)musk;
	stats._hasDeer = hasDeer;
	stats._deer = (float)deer;

	if (_totals._sum[3] != 0.0f)
		stats._leopards = (float)((double)leopardBase * (leo / _totals._sum[3]) + stats._leopards);

	stats._food = preyTotal == 0.0 ? 0.0f : (float)((deer + roe + musk) / preyTotal);
	stats._predators = leo == 0.0 ? 0.0f : (float)((deer + roe + musk) / ((double)_math->_leoRequired * leo));

	const double scale = 1.0 / (float)count;

	stats._poaching = (float)(scale / _math->_poachTotal * poach);
	stats._protection = (float)(scale / _math->_protectTotal * protect);
	stats._fire = (float)(scale * status);
	stats._area = (float)((float)count * _math->_cellArea100);
}

// Grid_serialize (441300)
void Grid::save(Common::WriteStream &stream) const {
	for (uint i = 0; i < _cells.size(); i++)
		_cells[i].save(stream);

	stream.writeFloatLE(_math->_leoFactor);
	stream.writeFloatLE(_math->_defenceFactor);
}

void Grid::load(Common::ReadStream &stream) {
	MathConstants *math = const_cast<MathConstants *>(_math);

	for (uint i = 0; i < _cells.size(); i++)
		_cells[i].load(stream, *_math);

	math->_leoFactor = stream.readFloatLE();
	math->_defenceFactor = stream.readFloatLE();
	recount();
	notify();
}

// Grid_clearMarks (437290)
void Grid::clearMarks() {
	for (Cell *cell = first(); cell; cell = cell->_next)
		cell->_flags &= ~kCellMarked;
}

// Grid_markFloodRegion (4373A0)
int Grid::markRegion(int x0, int y0, int x1, int y1, uint32 mask, uint32 none) {
	int count = 0;

	for (int y = y0; y <= y1; y++) {
		for (int x = x0; x <= x1; x++) {
			Cell *c = cell(x, y);

			if ((c->_flags & mask) && !(c->_flags & none)) {
				c->_flags |= kCellMarked;
				count++;
			}
		}
	}

	return count;
}

// Grid_unmarkRegion (437440)
void Grid::unmarkRegion(int x0, int y0, int x1, int y1) {
	for (int y = y0; y <= y1; y++) {
		for (int x = x0; x <= x1; x++)
			cell(x, y)->_flags &= ~kCellMarked;
	}
}

// Grid_markObjectCells (4372C0)
void Grid::toggleMarks(int x0, int y0, int x1, int y1, uint32 mask, uint32 none) {
	for (int y = y0; y <= y1; y++) {
		for (int x = x0; x <= x1; x++) {
			Cell *c = cell(x, y);

			if (c->_flags & kCellMarked) {
				c->_flags &= ~kCellMarked;
			} else if ((c->_flags & mask) && !(c->_flags & none)) {
				c->_flags |= kCellMarked;
			}
		}
	}
}

// Grid_countCells (4374A0)
int Grid::countCells(uint32 mask, uint32 none, int x0, int y0, int x1, int y1) const {
	if (x0 > x1)
		SWAP(x0, x1);

	if (y0 > y1)
		SWAP(y0, y1);

	int count = 0;

	for (int y = y0; y <= y1; y++) {
		for (int x = x0; x <= x1; x++) {
			const uint32 flags = cell(x, y)->_flags;

			if (mask == (mask & flags) && !(flags & none))
				count++;
		}
	}

	return count;
}

} // End of namespace AniGames

} // End of namespace NGI
