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

#ifndef NGI_VLADIMIR_GENERATORS_H
#define NGI_VLADIMIR_GENERATORS_H

#include "common/array.h"

#include "ngi/aw/lostpilots/classes.h"
#include "ngi/aw/vladimir/hud.h"

// The wave spawners and the bonus generator of vladimir.exe

namespace NGI {

namespace Vladimir {

extern const Lostpilots::ClassInfo kObjGenDescriptorClass;
extern const Lostpilots::ClassInfo kObjectGeneratorClass;
extern const Lostpilots::ClassInfo kBonusClass;
extern const Lostpilots::ClassInfo kVladimirBonusClass;
extern const Lostpilots::ClassInfo kBonusGenDescriptorClass;
extern const Lostpilots::ClassInfo kBonusGeneratorClass;

// the number of the rows in the class table (registry.cpp)
enum {
	kGeneratorClassCount = 13
};

// CObjGenDescriptor (512DDC, 92 bytes): one wave of the generator
class CObjGenDescriptor : public Lostpilots::CStaticGameObject {
public:
	Common::Array<int> _idObjs;		// +20: the ids of the templates of the wave
	Common::Array<int> _spawnPoints;	// +40: the spawn point of each template of the wave
	int _stateCanGen = 0;			// +60
	int _stateStopGen = 0;		// +64
	int _genFlags = 0;			// +68
	float _weight = 0;			// +72
	int _totalDelay = 0;			// +76: the time to the next spawn
	int _index = 0;			// +80: the next template of the wave

	CObjGenDescriptor();			// CObjGenDescriptor_ctor (49A610)

	void reset(int constDelay, int randDelay);	// CObjGenDescriptor_reset (49AA00)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// CObjGenDescriptor_serialize (49A6D0)
};

// CObjectGenerator (512DF4, 1072 bytes): spawns the enemies of a level wave by wave
class CObjectGenerator : public Lostpilots::CVisibleObject {
public:
	Common::Array<Lostpilots::CSerializable *> _objects;		// +280: the templates
	Common::Array<Lostpilots::CSerializable *> _descriptors;	// +300: CObjGenDescriptor
	Common::Array<Lostpilots::CSerializable *> _points;		// +320: CFloatPoint, the spawn points
	Common::Array<Lostpilots::CSerializable *> _commands;		// +340: CSheduledCommand
	int _constDelay = 0;			// +360
	int _minRandDelay = 0;		// +364
	int _maxRandDelay = 0;		// +368
	int _startDelay = 0;			// +372
	CAwStrip _progressStrip;		// +376
	CMultyNumber _progressBar;		// +672
	int _generatorFlags = 0;		// +1040: 1 spawn now, 2 the start message is posted, 4 no progress bar
	int _curStateId = 0;			// +1044
	int _maxInGroupDelay = 0;		// +1048
	int _maxObjects = 0;			// +1052
	int _generated = 0;			// +1056
	int _timer = 0;			// +1060
	float _progress = 0;			// +1064

	CObjectGenerator();			// CObjectGenerator_ctor (49AAD0)
	~CObjectGenerator() override;

	void postStartMessage();		// CObjectGenerator_postStartMessage (49B8C0)
	void postSpawnedMessage();		// CObjectGenerator_postSpawnedMessage (49B940)
	static int getLayerSpawnMask(int flags);	// CObjectGenerator_getLayerSpawnMask (49BD10)
	int assignSpawnPoints(CObjGenDescriptor *descriptor);	// CObjectGenerator_assignSpawnPoints (49BDC0)
	int pickSpawnPoint(int *index, int *bit, int mask);	// CObjectGenerator_pickSpawnPoint (49C100)
	int findDescriptorIndex() const;	// CObjectGenerator_findDescriptorIndex (49C2A0)
	void sortDescriptors();			// CObjectGenerator_sortDescriptors (49C2E0)
	void updateProgress(void *screen);	// CObjectGenerator_updateProgress (49C430)
	Lostpilots::CGameObject *findObjectById(int id) const;	// CObjectGenerator_findObjectById (49D2D0)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// CObjectGenerator_serialize (49AE00)
	virtual int handleMessage(Command *msg, int parId) override;		// CObjectGenerator_vf7 (49C670)
	virtual int update(int ms) override;					// CObjectGenerator_update (49B9C0)
	virtual int postLoad() override;					// CObjectGenerator_postLoad (49C200)
	virtual int draw(void *screen, const Lostpilots::WinPoint *offset) override;	// CObjectGenerator_draw (49C550)
	virtual int load() override;						// CObjectGenerator_vf17 (49C340)
	virtual int unload() override;						// CObjectGenerator_vf18 (49C3C0)
};

class CBonusGenDescriptor;

// CBonus (512E6C, 40 bytes): how often a bonus is generated
class CBonus : public Lostpilots::CSerializable {
public:
	int _countOnLevel = 0;		// +4: m_nCountOnLevel
	int _used = 0;			// +8: generated so far
	int _id = 0;				// +12: m_nId, the id of the bonus object
	int _beginState = 0;			// +16
	int _endState = 0;			// +20
	int _onScreen = 0;			// +24: on the screen now
	int _countOnScreenMax = 0;		// +28
	int _idInvItem = 0;			// +32: the inventory item of the object
	CBonusGenDescriptor *_owner = nullptr;	// +36

	CBonus();				// CBonus_ctor (49C770)

	int reset();				// CBonus_reset (49C7D0)
	void setOwner(CBonusGenDescriptor *owner);	// CBonus_setOwner (49C910)
	int getRemaining(int id) const;		// 49C920 (the IDB name is AwInvDisplay_addInvItem)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// 49C7E0 (the IDB name is CHeroKollega_vf5)
	virtual int isAvailable(int state);					// CBonus_isAvailable (49C7C0)
};

// CVladimirBonus (50E658, 40 bytes): a bonus that the hero can use
class CVladimirBonus : public CBonus {
public:
	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int isAvailable(int state) override;				// CVladimirBonus_vf6 (41A170)
};

// CBonusGenDescriptor (512E88, 120 bytes): the bonuses of a bonus generator
class CBonusGenDescriptor : public CObjGenDescriptor {
public:
	Common::Array<CBonus *> _bonuses;	// +92
	int _state = 0;			// +112
	int _timer = 0;			// +116

	CBonusGenDescriptor();			// CBonusGenDescriptor_ctor (49C9E0)
	~CBonusGenDescriptor() override;

	int pickBonus(int *total);		// CBonusGenDescriptor_pickBonus (49CAE0)
	void setTimer(int timer);		// CBonusGenDescriptor_setTimer (49CC80)
	void linkBonuses();			// CBonusGenDescriptor_linkBonuses (49CF10)
	int getRemaining(int id) const;		// CBonusGenDescriptor_getRemaining (49CF40)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// 49CC90 (the IDB name is CSearchRects_vf5)
	virtual bool tick(int ms);						// CBonusGenDescriptor_tick (49CC60)
};

// CBonusGenerator (512EB8, 1232 bytes): puts the bonuses on the spawn points
class CBonusGenerator : public CObjectGenerator {
public:
	Common::Array<int> _slots;		// +1072: 1 when the spawn point is free
	CBonusGenDescriptor _bonusDescriptor;	// +1092
	int _freeSlots = 0;			// +1212
	int _loaded = 0;			// +1216: 1 after postLoad
	int _delayTick = 0;			// +1220
	int _active = 0;			// +1224
	int _lastTotal = 0;			// +1228

	CBonusGenerator();			// CBonusGenerator_ctor (49D020)

	int pickFreeSlot();			// CBonusGenerator_pickFreeSlot (49D320)
	int spawnBonus(int idObject, int slot);	// CBonusGenerator_spawnBonus (49D540)

	virtual const Lostpilots::ClassInfo *getRuntimeClass() const override;
	virtual int serialize(GameVar *node, int save, int flag) override;	// CBonusGenerator_serialize (49D1C0)
	virtual int handleMessage(Command *msg, int parId) override;		// CBonusGenerator_vf7 (49D380)
	virtual int update(int ms) override;					// CBonusGenerator_update (49D480)
	virtual int postLoad() override;					// CBonusGenerator_postLoad (49D630)
};

// scene_postGeneratorTrigger (4A03F0): the message that makes the generators spawn now
void scene_postGeneratorTrigger();

} // End of namespace Vladimir

} // End of namespace NGI

#endif
