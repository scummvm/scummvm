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

#ifndef NGI_ADV_ANIGAMES_MODEL_MAPOBJECTS_H
#define NGI_ADV_ANIGAMES_MODEL_MAPOBJECTS_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"
#include "ngi/adv/anigames/model/dealtable.h"
#include "ngi/adv/anigames/model/equipment.h"
#include "ngi/adv/anigames/model/events.h"
#include "ngi/adv/anigames/model/funds.h"
#include "ngi/adv/anigames/model/gameclock.h"
#include "ngi/adv/anigames/model/grid.h"
#include "ngi/adv/anigames/model/mathconst.h"
#include "ngi/adv/anigames/model/random.h"
#include "ngi/adv/anigames/model/status.h"

namespace NGI {

namespace AniGames {

class IniFile;
class TextPaks;
class MapObjects;

struct CellPos {
	int _x = 0;
	int _y = 0;
};

// An object of the map: a village, a team, a reserve, a feeding place, an event (MapObject 43A000)
class MapObject {
public:
	enum Type {
		kDecor = 0,
		kPatrol = 1,
		kVillage = 2,
		kReserve = 3,
		kFireTeam = 4,
		kFirePrepare = 5,
		kFireBreak = 6,
		kGeneral = 7,
		kNursery = 8,
		kFeedSoy = 9,
		kFeedSalt = 10,
		kFeedMusk = 11,
		kFeedRoe = 12,
		kDefence = 13,
		kFire = 14,
		kEpizootic = 15,
		kFoodEvent = 16
	};

	// the bits of the flags that the model reads
	enum Flag {
		kSelected = 0x1000,
		kRunning = 0x10000,
		kDeerPark = 0x20000,
		kRestored = 0x40000,
		kParkGrant = 0x80000,
		kEcoVillage = 0x800,
		kVillageEvent = 0x10000000,
		kHalted = 0x40000000
	};

	MapObject(MapObjects *owner, int type);

	// MapObject_setFlags (43A240), MapObject_clearFlags (43A260), MapObject_toggleFlags (43A280)
	void setFlags(uint32 flags);
	void clearFlags(uint32 flags);
	void toggleFlags(uint32 flags);

	// slot 24 and 28 of the classes: the account of the upkeep and the deal of the object
	int account() const;
	int dealId() const;
	// slot 20 of the classes: the object has to apply its state
	bool needsApply();
	// slot 8 of the classes
	void apply();
	// slot 36: the 150 day steps since the start
	int ageSteps() const;
	// MapObject_start (4420F0), MapObject_stop (442120)
	void start();
	void stop();
	// MapObject_recalcUpkeep (43A5A0), MapObject_clearByType (43A760)
	void recalcUpkeep();
	// MapObject_upkeepA (43A6F0), MapObject_upkeepB (43A740): the deals of a village and its park
	int dealUpkeep() const;
	int parkUpkeep() const;
	void clearByType();
	// Goal_closeObject (438E10), Goal_closeObjectB (439120), Goal_clearCells (437710)
	void closePatrol();
	void closeNursery();
	void clearCells();
	// Grid_setCellFlags (437960), Grid_clearCellFlags (4379C0)
	void setCellFlags(uint32 flags);
	void clearCellFlags(uint32 flags);
	// Grid_collectCells (437B20): the cells with all the flags of the mask and none of the others
	void collectCells(uint32 mask, uint32 none, bool append);
	// Grid_loadCellsFromPicture (437A30)
	void loadCells(const char *picture);
	// MapObject_buildBorder (43B460): the frame of the border picture of every cell
	void buildBorder();

	// MapObject_serialize (43A430) and the ones of the classes
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	// MapObject1_poacherEffect (43AB30)
	void poacherEffect();
	// MapObject_snapshotDate31 (43BB80), 29 (43AF20), 28 (43B240), 32 (43BBB0)
	void snapshotAliveDate();
	void snapshotStamp();
	void snapshotStart();
	void snapshotProfitDate();
	// MapObject_efficiency (43AE10)
	double efficiency() const;

	int _type;
	// the object has changed and the observers want to know
	bool _dirty = false;
	uint32 _flags = 0;
	// the entry of geo.ini and the text of the name
	Common::String _key;
	Common::String _name;
	// the place of the label and of the object (the dwords +40 to +52 and +56, +60)
	int _label[2] = { 0, 0 };
	int _pos[2] = { 0, 0 };
	int _extra[2] = { 0, 0 };
	// the yearly upkeep, it is not paid when the money is not there
	int _upkeep = 0;
	bool _defaulted = false;
	// the answer to the warning that the upkeep cannot be paid (+104, +108)
	int _warned = 0;
	int _answer = 0;
	Common::Array<CellPos> _cells;
	// the frame of the border of every cell (+92)
	Common::Array<int> _frames;

	// the members of the classes: reserve cost and bonus, start of a nursery or event, village share
	int _cost = 0;
	int _bonus = 0;
	int _start = 0;
	int _step = 0;
	int _param = 0;
	int _bits = 0;
	float _factor = 0;
	int _houses = 0;
	int _aliveDate = 0;
	int _profitDate = 0;
	int _stamp = 0;
	Common::SharedPtr<EquipGrid> _equip;

private:
	MapObjects *_owner;
};

// The objects of the map (MapObjects 482CBC, ctor 435370)
class MapObjects {
public:
	class Observer {
	public:
		virtual ~Observer() {}

		virtual void onObjectsChanged(MapObjects *objects) = 0;
	};

	// what the objects use of the rest of the game
	struct Env {
		Grid *_grid = nullptr;
		MathConstants *_math = nullptr;
		Funds *_funds = nullptr;
		DealTable *_deals = nullptr;
		Equipment *_equipment = nullptr;
		const GameClock *_clock = nullptr;
		EventQueue *_events = nullptr;
		const MiscConstants *_misc = nullptr;
		Random *_random = nullptr;
		TextPaks *_texts = nullptr;
		MapSource *_maps = nullptr;
		// Leo.ini messages: the player is asked before an object closes
		bool _messages = false;
	};

	explicit MapObjects(const Env &env);

	const Env &env() const { return _env; }
	// the option of the messages (byte_482F54)
	void setMessages(bool on) { _env._messages = on; }
	void addObserver(Observer *observer) { _observers.push_back(observer); }

	// MapObjects_load (4358A0), MapObjects_loadGeoIni (435550)
	void load(const IniFile &geo);
	// MapObjects_tick (4358C0)
	void tick();
	// MapObjects_dealTick (435970)
	void dealTick();

	uint size() const { return _objects.size(); }
	MapObject *at(uint index) { return _objects[index].get(); }
	// MapObjects_find (439680): the first object of the type with all the flags and none of the others
	MapObject *find(int type, uint32 flags, uint32 none);
	// MapObjects_serialize (435E60)
	void save(Common::WriteStream &stream) const;
	void load(Common::ReadStream &stream);

	// the counters of the default names (Value and dword_47E790)
	int nextPatrolNumber() { return _patrolNumber++; }
	int nextNurseryNumber() { return _nurseryNumber++; }

private:
	MapObject *add(MapObject *object);
	MapObject *createEntry(const IniFile &geo, const Common::String &entry);

	Env _env;
	Common::Array<Common::SharedPtr<MapObject> > _objects;
	Common::Array<Observer *> _observers;
	int _nextDealDay = 0;
	int _patrolNumber = 1;
	int _nurseryNumber = 1;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
