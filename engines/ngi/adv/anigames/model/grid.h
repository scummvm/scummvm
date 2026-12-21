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

#ifndef NGI_ANIGAMES_MODEL_GRID_H
#define NGI_ANIGAMES_MODEL_GRID_H

#include "common/array.h"
#include "common/stream.h"

#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/mathconst.h"

namespace NGI {

namespace AniGames {

class Resources;

// The flags of a cell (+40)
enum CellFlags {
	kCellValid = 0x1,
	kCellMarked = 0x2,
	kCellBurning = 0x4,
	kCellFire1 = 0x8,
	kCellFire2 = 0x10,
	kCellFlood = 0x20,
	kCellSoyFood = 0x40,
	kCellFodder = 0x100,
	kCellSalt = 0x80,
	kCellDeerFodder = 0x200,
	kCellStatusA = 0x400,
	kCellStatusB = 0x800,
	kCellSelected = 0x1000,
	kCellSoyMap = 0x8000,
	kCellPatrolled = 0x10000,
	kCellPresent = 0x3F4001,
	kCellOverflowMusk = 0x400000,
	kCellOverflowRoe = 0x800000,
	kCellOverflowDeer = 0x1000000
};

// A cell of the map (200 bytes in Leo.exe, the neighbours are the first nine pointers)
struct Cell {
	enum {
		kNeighbours = 8
	};

	// N, NE, E, SE, S, SW, W, NW (+0..+28), the partner across a pass (+32), the next cell (+36)
	Cell *_neighbour[kNeighbours] = { nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr };
	Cell *_link = nullptr;
	Cell *_next = nullptr;
	uint32 _flags = 0;
	// +44: the education and employment bits of the villages around
	uint32 _poachBits = 0;
	// +48, +72, +104, +136: count, presence, capacity, overflow (musk deer, roe deer, deer, leopard)
	float _musk[6] = { 0, 0, 0, 0, 1, 1 };
	float _roe[8] = { 0, 0, 0, 0, 1, 1, 1, 1 };
	float _deer[8] = { 0, 0, 0, 0, 1, 1, 1, 1 };
	// count, presence, the number the prey can feed, overflow
	float _leo[4] = { 0, 0, 0, 0 };
	// +152 poach map, +156 net poaching, +160 fire, +164 patrol, +168 poacher effect, +172 hunting
	float _poachBase = 0;
	float _netPoach = 0;
	float _fire = 0;
	float _patrol = 0;
	float _education = 0;
	float _hunting = 0;
	// +176 total poachers, +180 total protection, +184, +188, +192 food factors
	float _poachers = 0;
	float _protection = 0;
	float _food[3] = { 1, 1, 1 };
	// +196 zone class of zones.ngb
	int _zone = 0;
	int _x = 0;
	int _y = 0;

	// the first four floats of the species block 0 musk, 1 roe, 2 deer, 3 leopard
	float *block(int species);

	// Cell_init (43F800): 1 sets the cell up, 2 closes it after the maps are in
	void init(int step, const MathConstants &math);
	// Cell_recalcConstants (43FC80)
	void recalc(const MathConstants &math);
	// the net poaching of a valid cell (the tail of 43FF80, 440090, 4400F0, 440390)
	void updatePoach();
	// Cell_decadeUpdate (43F9B0)
	void decadeUpdate(const MathConstants &math, int *overflow);
	// Cell_distributeOverflow (43FD80)
	void distributeOverflow(int species);
	// Cell_setPoachFlags (43FF80)
	void setPoachFlags(const MathConstants &math, uint32 bits, uint32 flags, float factor);
	// Cell_setAntiPoach (440090)
	void setAntiPoach(const MathConstants &math, uint32 flags);
	// Cell_setFire (4400F0)
	void setFire(float fire);
	// Cell_setFoodMode (440140)
	void setFoodMode(const MathConstants &math, int mode);
	// Cell_setSpeciesFlagMods (4401E0)
	void setSpeciesFlagMods(const MathConstants &math, int mode, uint32 flags);
	// Cell_setFoodFactor (4402E0)
	void setFoodFactor(const MathConstants &math, int mode);
	// Cell_serialize (440390)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream, const MathConstants &math);
};

// The sums over the cells (the globals 48307C..4830A8)
struct GridTotals {
	// musk deer, roe deer, deer, leopard
	float _sum[4] = { 0, 0, 0, 0 };
	float _max[4] = { 0, 0, 0, 0 };
	// the species whose cells overflowed in the last update (255)
	int _overflow[4] = { 0, 0, 0, 0 };
};

// What Grid_statistics (441560) tells the terrain dialog
struct GridStats {
	float _leopards = 0;
	float _musk = 0;
	float _roe = 0;
	float _deer = 0;
	bool _hasLeopards = false;
	bool _hasMusk = false;
	bool _hasRoe = false;
	bool _hasDeer = false;
	float _food = 0;
	float _predators = 0;
	float _poaching = 0;
	float _protection = 0;
	float _fire = 0;
	float _area = 0;
};

// The pictures of the map layers: 64 x 64 words of 565 pixels (the NGB files of gfx.pak)
class MapSource {
public:
	virtual ~MapSource() {}

	virtual bool load(const char *name, uint16 *pixels) = 0;
};

// The map pictures of gfx.pak
class ResourceMaps : public MapSource {
public:
	ResourceMaps(Resources *resources) : _resources(resources) {}

	bool load(const char *name, uint16 *pixels) override;

private:
	Resources *_resources;
};

// The map: 64 x 64 cells (Grid_ctor 4408A0, singleton 482CC0)
class Grid : public GameClock::Listener {
public:
	enum {
		kSize = 64,
		kCells = kSize * kSize
	};

	Grid(const MathConstants *math);

	// Grid_init (440B30)
	bool init(MapSource &maps);
	// Grid_reinit (440CE0)
	bool reinit(MapSource &maps) { return init(maps); }
	// Grid_linkNeighbours (440EA0)
	void linkNeighbours(int step);

	Cell *cell(int x, int y) { return &_cells[y * kSize + x]; }
	const Cell *cell(int x, int y) const { return &_cells[y * kSize + x]; }
	Cell *first() { return &_cells[0]; }
	// Grid_clearMarks (437290)
	void clearMarks();
	// Grid_markFloodRegion (4373A0): marks the cells with the mask and not the others
	int markRegion(int x0, int y0, int x1, int y1, uint32 mask, uint32 none);
	// Grid_unmarkRegion (437440)
	void unmarkRegion(int x0, int y0, int x1, int y1);
	// Grid_markObjectCells (4372C0): a marked cell loses the mark, a cell that qualifies gets it
	void toggleMarks(int x0, int y0, int x1, int y1, uint32 mask, uint32 none);
	// Grid_countCells (4374A0): the cells of the rectangle with all flags of mask and no other
	int countCells(uint32 mask, uint32 none, int x0, int y0, int x1, int y1) const;
	const GridTotals &totals() const { return _totals; }
	// flt_483094: the leopards of all cells
	float leopards() const { return _totals._sum[3]; }

	// Grid_zeroTotals (43FE20), Grid_accumulate (43FE90)
	void zeroTotals();
	void accumulate(const Cell *cell);
	void accumulateAll();
	void recount();
	// Grid_onClockEvent (4411A0): the decade
	void onClockEvent(GameClock *clock, int events) override;
	// Grid_decadeUpdate (441200)
	void decadeUpdate();
	// Grid_removeOneLeopard (441390)
	void removeOneLeopard();
	// Grid_statistics (441560): the cells of the selection (flag 2); leopardBase is LeoStatus_getBase
	void statistics(GridStats &stats, bool hasPatrol, float leopardBase) const;
	// Grid_serialize (441300)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	// the grid changed: the listeners (LeoStatus) copy the number of leopards
	class Observer {
	public:
		virtual ~Observer() {}

		virtual void onGridChanged(const Grid *grid) = 0;
	};

	void addObserver(Observer *observer) { _observers.push_back(observer); }
	void notify();

private:
	// Grid_loadDensity (440CF0), Grid_loadFlagMap (440D80), Grid_loadZones (440DF0)
	bool loadDensity(MapSource &maps, const char *name, int species, int field, float scale);
	bool loadFlagMap(MapSource &maps, const char *name, uint32 flag);
	bool loadZones(MapSource &maps);

	const MathConstants *_math;
	Common::Array<Cell> _cells;
	GridTotals _totals;
	Common::Array<Observer *> _observers;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
