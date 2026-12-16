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

#include "ngi/ngi.h"
#include "ngi/objects.h"
#include "ngi/aw/lostpilots/framework.h"
#include "ngi/aw/vladimir/framework.h"
#include "ngi/aw/vladimir/generators.h"
#include "ngi/aw/vladimir/ui.h"

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

template<class T>
static CSerializable *make() {
	return new T();
}

const ClassInfo kObjGenDescriptorClass = {
	"CObjGenDescriptor", 92, 0x49A590, &make<CObjGenDescriptor>, "CStaticGameObject"
};

const ClassInfo kObjectGeneratorClass = {
	"CObjectGenerator", 1072, 0x49AA50, &make<CObjectGenerator>, "CVisibleObject"
};

const ClassInfo kBonusClass = {
	"CBonus", 40, 0x49C6F0, &make<CBonus>, "CSerializable"
};

const ClassInfo kVladimirBonusClass = {
	"CVladimirBonus", 40, 0x41A0E0, &make<CVladimirBonus>, "CBonus"
};

const ClassInfo kBonusGenDescriptorClass = {
	"CBonusGenDescriptor", 120, 0x49C940, &make<CBonusGenDescriptor>, "CObjGenDescriptor"
};

const ClassInfo kBonusGeneratorClass = {
	"CBonusGenerator", 1232, 0x49CF80, &make<CBonusGenerator>, "CObjectGenerator"
};

// rand() of the original is the engine generator
static int crtRand() {
	return g_ngi->_rnd.getRandomNumber(32767);
}

// the Command 17 with the message number that the generators post to the scene
static void postObjectMessage(int messageNum, int param) {
	Command *cmd = new Command();

	cmd->_cmd = 17;
	cmd->_messageNum = messageNum;
	cmd->_param = param;
	cmd->_excFlags |= 2;
	cmd->postMessage();
}

// ---- CObjGenDescriptor ----

// CObjGenDescriptor_ctor (49A610)
CObjGenDescriptor::CObjGenDescriptor() {
}

const ClassInfo *CObjGenDescriptor::getRuntimeClass() const {
	return &kObjGenDescriptorClass;
}

// CObjGenDescriptor_serialize (49A6D0)
int CObjGenDescriptor::serialize(GameVar *node, int save, int flag) {
	CStaticGameObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nStateCanGen", _stateCanGen);
	Serializable_int(node, save, "m_nStateStopGen", _stateStopGen);
	Serializable_int(node, save, "m_dwGenFlags", _genFlags);

	if (save) {
		Serializable_saveIntArray(node, "m_aIdObjs", _idObjs);
		Serializable_float(node, save, "m_fWeight", _weight);

		return 0;
	}

	GameVar *ids = findSubVar(node, "INTARRAY", "m_aIdObjs");

	if (ids) {
		for (GameVar *child = ids->_subVars; child; child = child->_nextVarObj)
			_idObjs.push_back(child->getAttrAsInt("nId"));
	}

	Serializable_float(node, save, "m_fWeight", _weight);

	return 0;
}

// CObjGenDescriptor_reset (49AA00)
void CObjGenDescriptor::reset(int constDelay, int randDelay) {
	_totalDelay = (int)((double)(randDelay + constDelay) * (double)_weight);
	_spawnPoints.clear();
	_index = 0;
}

// ---- CObjectGenerator ----

// CObjectGenerator_ctor (49AAD0)
CObjectGenerator::CObjectGenerator() {
}

// CObjectGenerator_dtor (49AC20)
CObjectGenerator::~CObjectGenerator() {
	for (uint i = 0; i < _descriptors.size(); i++)
		delete _descriptors[i];

	for (uint i = 0; i < _points.size(); i++)
		delete _points[i];

	for (uint i = 0; i < _objects.size(); i++)
		delete _objects[i];

	for (uint i = 0; i < _commands.size(); i++)
		delete _commands[i];
}

const ClassInfo *CObjectGenerator::getRuntimeClass() const {
	return &kObjectGeneratorClass;
}

// CObjectGenerator_serialize (49AE00)
int CObjectGenerator::serialize(GameVar *node, int save, int flag) {
	CVisibleObject::serialize(node, save, flag);

	Serializable_int(node, save, "m_nCurState", _curStateId);
	Serializable_int(node, save, "m_nConstDelay", _constDelay);
	Serializable_int(node, save, "m_nStartDelay", _startDelay);
	Serializable_int(node, save, "m_nMinRandDelay", _minRandDelay);
	Serializable_int(node, save, "m_nMaxRandDelay", _maxRandDelay);
	Serializable_int(node, save, "m_nMaxInGroupDelay", _maxInGroupDelay);

	if (flag) {
		if (save) {
			Serializable_saveArray(node, "m_aObjects", _objects, flag);
			Serializable_saveArray(node, "m_aDescriptors", _descriptors, flag);
			Serializable_saveArray(node, "m_aPoints", _points, flag);
		} else {
			Serializable_loadArray(node, "m_aObjects", _objects, flag);
			Serializable_loadArray(node, "m_aDescriptors", _descriptors, flag);
			Serializable_loadArray(node, "m_aPoints", _points, flag);
		}
	}

	Serializable_int(node, save, "m_nMaxObjects", _maxObjects);

	if (flag) {
		if (save) {
			Serializable_saveMember(node, "m_ProgressBar", &_progressBar, flag, "CMultyNumber");
			Serializable_saveMember(node, "m_ProgressStrip", &_progressStrip, flag, "CAwStrip");
			Serializable_saveArray(node, "m_aCommands", _commands, flag);
		} else {
			Serializable_loadMember(node, "m_ProgressBar", &_progressBar, flag);
			Serializable_loadMember(node, "m_ProgressStrip", &_progressStrip, flag);
			Serializable_loadArray(node, "m_aCommands", _commands, flag);
		}
	}

	Serializable_int(node, save, "m_dwGeneratorFlags", _generatorFlags);

	return _generatorFlags;
}

// CObjectGenerator_postStartMessage (49B8C0)
void CObjectGenerator::postStartMessage() {
	postObjectMessage(115, _id);
}

// CObjectGenerator_postSpawnedMessage (49B940)
void CObjectGenerator::postSpawnedMessage() {
	postObjectMessage(130, _id);
}

// CObjectGenerator_findObjectById (49D2D0)
CGameObject *CObjectGenerator::findObjectById(int id) const {
	for (uint i = 0; i < _objects.size(); i++) {
		// guard: the original reads the id of any entry
		if (_objects[i] && static_cast<CStaticGameObject *>(_objects[i])->getId() == id)
			return static_cast<CGameObject *>(_objects[i]);
	}

	return nullptr;
}

// CObjectGenerator_findDescriptorIndex (49C2A0)
int CObjectGenerator::findDescriptorIndex() const {
	const int count = (int)_descriptors.size();

	for (int i = 0; i < count; i++) {
		if ((uint)static_cast<CObjGenDescriptor *>(_descriptors[i])->_stateCanGen > (uint)_curStateId)
			return i - 1;
	}

	return count - 1;
}

// CObjectGenerator_sortDescriptors (49C2E0)
void CObjectGenerator::sortDescriptors() {
	if (_descriptors.size() <= 2)
		return;

	bool swapped;

	do {
		swapped = false;

		for (uint i = 0; i < _descriptors.size() - 1; i++) {
			CSerializable *first = _descriptors[i];
			CSerializable *second = _descriptors[i + 1];

			if ((uint)static_cast<CObjGenDescriptor *>(first)->_stateCanGen > (uint)static_cast<CObjGenDescriptor *>(second)->_stateCanGen) {
				_descriptors[i] = second;
				_descriptors[i + 1] = first;
				swapped = true;
			}
		}
	} while (swapped);
}

// CObjectGenerator_getLayerSpawnMask (49BD10): the spawn points of the layers without the hero
int CObjectGenerator::getLayerSpawnMask(int flags) {
	CScene *scene = getCurrentScene();
	int layer = -1;

	if (scene)
		layer = CVladimirScene_getLayer(scene, Scene_getCurrentHero(scene));

	if (flags & 0x10)
		return layer ? 54 : 36;

	if (flags & 0x20)
		return layer == 2 ? 9 : 27;

	int mask;

	switch (layer) {
	case 0:
		mask = 36;
		break;
	case 1:
		mask = 18;
		break;
	case 2:
		mask = 9;
		break;
	default:
		return 0;
	}

	if (flags & 0x40)
		return mask;

	if (flags & 0x80)
		return ~mask & 0x3F;

	return 0;
}

// CObjectGenerator_pickSpawnPoint (49C100)
int CObjectGenerator::pickSpawnPoint(int *index, int *bit, int mask) {
	static const int kBits[9] = { 1, 8, 2, 0x10, 4, 0x20, 0x40, 0x80, 0x100 };
	Common::Array<int> candidates;

	for (int i = 0; i < 9 && i < (int)_points.size(); i++) {
		if (mask & kBits[i])
			candidates.push_back(i);
	}

	if (candidates.empty())
		return 0;

	const int pick = candidates[randomRange((int)candidates.size() - 1, 0)];

	*index = pick;
	*bit = kBits[pick];

	return 1;
}

// CObjectGenerator_assignSpawnPoints (49BDC0)
int CObjectGenerator::assignSpawnPoints(CObjGenDescriptor *descriptor) {
	const int count = (int)descriptor->_idObjs.size();
	int used = 0;
	int previous = 0;
	int mask = 63;
	int done = 0;
	int result = count;

	if (count <= 0)
		return result;

	while (true) {
		const int flags = descriptor->_genFlags;

		if (flags) {
			if (flags & 0xF0)
				mask &= ~getLayerSpawnMask(flags);

			if (flags & 0x1F00) {
				if (flags & 0x700) {
					if (flags & 0x100)
						mask &= ~0x09;

					if (flags & 0x200)
						mask &= ~0x12;

					if (flags & 0x400)
						mask &= ~0x24;
				}

				if (flags & 0x1800) {
					if (flags & 0x800)
						mask &= ~0x07;
					else if (flags & 0x1000)
						mask &= ~0x38;
				}
			}

			if (previous) {
				if (flags & 1) {
					if (previous & 0x09)
						mask &= ~0x36;
					else if (previous & 0x12)
						mask &= ~0x2D;
					else if (previous & 0x24)
						mask &= ~0x1B;
				} else if (flags & 2) {
					if (previous & 0x09)
						mask &= ~0x09;
					else if (previous & 0x12)
						mask &= ~0x12;
					else if (previous & 0x24)
						mask &= ~0x24;
				}

				if (flags & 4) {
					if (previous & 0x07)
						mask &= ~0x38;
					else if (previous & 0x38)
						mask &= ~0x07;
				} else if (flags & 8) {
					if (previous & 0x07)
						mask &= ~0x07;
					else if (previous & 0x38)
						mask &= ~0x38;
				}
			}
		}

		if ((flags & 0x2000) && !(used & 0x40))
			mask |= 0x40;

		if ((flags & 0x4000) && !(used & 0x80))
			mask |= 0x80;

		if ((flags & 0x8000) && !(used & 0x100))
			mask |= 0x100;

		int index = 0;
		int bit = 0;

		result = pickSpawnPoint(&index, &bit, mask);

		if (!result)
			return result;

		descriptor->_spawnPoints.push_back(index);

		if ((flags & 8) && (flags & 2)) {
			used |= bit;
			previous = 0;
		} else {
			previous = bit;
		}

		mask = ~used & 0x3F;
		result = ++done;

		if (done >= count)
			return result;
	}
}

// CObjectGenerator_update (49B9C0)
int CObjectGenerator::update(int ms) {
	int result = _generated;

	_timer += ms;

	if (result >= _maxObjects) {
		if (result > 0) {
			if (!(_generatorFlags & 2))
				postStartMessage();

			_generated = -_generated;
			result = _generated + 1;
			_maxObjects = result;
		}

		if (!(_generatorFlags & 2))
			return result;
	}

	const int last = findDescriptorIndex();
	bool anyActive = false;

	for (int i = 0; i <= last; i++) {
		CObjGenDescriptor *descriptor = static_cast<CObjGenDescriptor *>(_descriptors[i]);

		if (_curStateId > descriptor->_stateStopGen)
			continue;

		anyActive = true;
		descriptor->_totalDelay -= ms;

		if (descriptor->_totalDelay >= 0 && !(_generatorFlags & 1))
			continue;

		_generatorFlags &= ~1;

		if (descriptor->_spawnPoints.empty())
			assignSpawnPoints(descriptor);

		if (descriptor->_spawnPoints.empty() || descriptor->_spawnPoints.size() != descriptor->_idObjs.size())
			continue;

		const int index = descriptor->_index;
		CGameObject *source = findObjectById(descriptor->_idObjs[index]);

		if (!source)
			continue;

		CGameObject *clone = source->clone();
		const CFloatPoint *point = static_cast<CFloatPoint *>(_points[descriptor->_spawnPoints[index]]);
		const int x = (int)point->_x;
		const int y = (int)point->_y;
		WinPoint pos;

		clone->getPosition(&pos);
		clone->setPosition(x + pos.x, y + pos.y);

		if (getProject()->_debugFlag) {
			const Common::String name = Common::String::format("%s_%i_%i_%i_%i", descriptor->_name.c_str(),
					descriptor->_stateCanGen, descriptor->_stateStopGen, _curStateId, index);

			clone->setName(name.c_str());
		}

		Scene_addChild(getCurrentScene(), clone);
		postSpawnedMessage();
		descriptor->_index++;
		_generated++;

		if (descriptor->_index > (int)descriptor->_idObjs.size() - 1) {
			_curStateId++;
			descriptor->reset(_constDelay, randomRange(_maxRandDelay, _minRandDelay));
			postObjectMessage(117, _curStateId);

			for (uint j = 0; j < _commands.size(); j++) {
				CSheduledCommand *command = static_cast<CSheduledCommand *>(_commands[j]);

				if (command->_stateToSend == _curStateId)
					command->post();
			}
		} else if (descriptor->_genFlags & 0x10000) {
			descriptor->_totalDelay = 5;
		} else {
			descriptor->_totalDelay = randomRange(_maxInGroupDelay, 0);
		}
	}

	result = anyActive;

	if (!anyActive) {
		result = _generated;

		if (result > 0)
			_maxObjects = result;
	}

	return result;
}

// CObjectGenerator_vf7 (49C670)
int CObjectGenerator::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17)
		return 0;

	if (msg->_messageNum == 131) {
		_generatorFlags |= 1;

		return 1;
	}

	if (msg->_messageNum == 133) {
		_maxObjects = 123;
		_generated = 123;
		_generatorFlags &= ~2;

		return 1;
	}

	return 0;
}

// CObjectGenerator_postLoad (49C200)
int CObjectGenerator::postLoad() {
	sortDescriptors();

	if (!_descriptors.empty()) {
		static_cast<CObjGenDescriptor *>(_descriptors[0])->reset(_startDelay, 0);

		for (uint i = 1; i < _descriptors.size(); i++)
			static_cast<CObjGenDescriptor *>(_descriptors[i])->reset(_constDelay, randomRange(_maxRandDelay, _minRandDelay));
	}

	_progressBar.postLoad();

	return 1;
}

// CObjectGenerator_updateProgress (49C430)
void CObjectGenerator::updateProgress(void *screen) {
	if (_generatorFlags & 4)
		return;

	WinPoint pos;
	WinPoint zero;

	zero.x = 0;
	zero.y = 0;
	getPosition(&pos);
	const int left = pos.x;

	getPosition(&pos);
	const int top = pos.y;

	const double ratio = (double)_generated / (double)_maxObjects;

	if (ratio > _progress)
		_progress = (float)ratio;

	if (_progress > 1.0)
		_progress = 1.0f;

	const int right = (int)((double)_progress * 100.0 + (double)left);

	_progressStrip.setBounds(left, top, right, top + 3);
	_progressStrip.draw(screen, &zero);

	_progressBar.setValue((int)((double)_progress * 100.0));
	_progressBar.draw(screen, &zero);
}

// CObjectGenerator_draw (49C550)
int CObjectGenerator::draw(void *screen, const WinPoint *offset) {
	return 0;
}

// CObjectGenerator_vf17 (49C340)
int CObjectGenerator::load() {
	for (uint i = 0; i < _objects.size(); i++) {
		if (_objects[i] && isKindOf(_objects[i], "CVisibleObject"))
			static_cast<CVisibleObject *>(_objects[i])->load();
	}

	return _progressBar.load() && _progressStrip.load();
}

// CObjectGenerator_vf18 (49C3C0)
int CObjectGenerator::unload() {
	_progressBar.unload();
	_progressStrip.unload();

	for (uint i = 0; i < _objects.size(); i++) {
		if (_objects[i] && isKindOf(_objects[i], "CVisibleObject"))
			static_cast<CVisibleObject *>(_objects[i])->unload();
	}

	return 0;
}

// ---- CBonus ----

// CBonus_ctor (49C770)
CBonus::CBonus() {
	reset();
}

const ClassInfo *CBonus::getRuntimeClass() const {
	return &kBonusClass;
}

// CBonus_reset (49C7D0)
int CBonus::reset() {
	_countOnLevel = 0;
	_used = 0;
	_onScreen = 0;

	return 0;
}

// CBonus_isAvailable (49C7C0)
int CBonus::isAvailable(int state) {
	return 1;
}

// CBonus_serialize (49C7E0)
int CBonus::serialize(GameVar *node, int save, int flag) {
	CSerializable::serialize(node, save, flag);

	Serializable_int(node, save, "m_nCountOnLevel", _countOnLevel);
	Serializable_int(node, save, "m_nId", _id);
	Serializable_int(node, save, "m_nCountOnScreenMax", _countOnScreenMax);
	Serializable_int(node, save, "m_nBeginState", _beginState);
	Serializable_int(node, save, "m_nEndState", _endState);

	return _endState;
}

// CBonus_setOwner (49C910)
void CBonus::setOwner(CBonusGenDescriptor *owner) {
	_owner = owner;
}

// CBonus_getRemaining (49C920)
int CBonus::getRemaining(int id) const {
	return _owner ? _owner->getRemaining(id) : 0;
}

// ---- CVladimirBonus ----

const ClassInfo *CVladimirBonus::getRuntimeClass() const {
	return &kVladimirBonusClass;
}

// CVladimirBonus_isAvailable (41A170)
int CVladimirBonus::isAvailable(int state) {
	CScene *scene = getCurrentScene();
	CHeroBase *hero = scene ? static_cast<CHeroBase *>(Scene_getCurrentHero(scene)) : nullptr;

	// guard: the original reads the hero without a test
	if (!hero)
		return 0;

	const int health = hero->_curHitpoints;
	const int healthMax = hero->_maxHitpoints;
	const int lives = CHeroKnyazVladimir_getLives(hero);
	const bool livesLow = lives < 2;
	bool room;

	if (_id == 463)
		room = lives + _onScreen < CHeroKnyazVladimir_getMaxLives(hero);
	else
		room = _onScreen + CHeroKnyazVladimir_getBonusValue(hero, _idInvItem) < _countOnScreenMax;

	const bool ok = room && _used <= _countOnLevel && _beginState < state && _endState > state;

	if ((double)health / (double)healthMax >= 0.5) {
		if (livesLow) {
			const bool reserve = getRemaining(463) > 0 || getRemaining(462) > 0 || getRemaining(6666) != 0;

			// ID_BONUS_INCLIFE, ID_BONUS_UNDEST, ID_BONUS_ARMAGEDDON
			if (_id >= 462 && (_id <= 463 || _id == 6666))
				return ok;

			if (ok && !reserve)
				return 1;
		} else {
			// ID_BONUS_INCHEALTH, ID_BONUS_INCHEALTHPLUS
			if (_id != 461 && _id != 12002)
				return ok;

			if (health < healthMax && ok)
				return 1;
		}
	} else if (_id >= 461 && (_id <= 462 || _id == 12002)) {
		return ok;
	}

	return 0;
}

// ---- CBonusGenDescriptor ----

// CBonusGenDescriptor_ctor (49C9E0)
CBonusGenDescriptor::CBonusGenDescriptor() {
}

// CBonusGenDescriptor_dtor (49CA30)
CBonusGenDescriptor::~CBonusGenDescriptor() {
	for (uint i = 0; i < _bonuses.size(); i++)
		delete _bonuses[i];
}

const ClassInfo *CBonusGenDescriptor::getRuntimeClass() const {
	return &kBonusGenDescriptorClass;
}

// CBonusGenDescriptor_serialize (49CC90): the base is CSerializable, not CObjGenDescriptor
int CBonusGenDescriptor::serialize(GameVar *node, int save, int flag) {
	const int result = CSerializable::serialize(node, save, flag);

	if (flag) {
		if (save) {
			Serializable_saveArray(node, "m_aBonuses", _bonuses, flag);
		} else {
			Common::Array<CSerializable *> loaded;

			Serializable_loadArray(node, "m_aBonuses", loaded, flag);

			for (uint i = 0; i < loaded.size(); i++)
				_bonuses.push_back(static_cast<CBonus *>(loaded[i]));
		}
	}

	return result;
}

// CBonusGenDescriptor_tick (49CC60)
bool CBonusGenDescriptor::tick(int ms) {
	_timer -= ms;

	return _timer < 0;
}

// CBonusGenDescriptor_setTimer (49CC80)
void CBonusGenDescriptor::setTimer(int timer) {
	_timer = timer;
}

// CBonusGenDescriptor_pickBonus (49CAE0): the id of the bonus that is generated now, -1 when none
int CBonusGenDescriptor::pickBonus(int *total) {
	Common::Array<CBonus *> available;
	int availableTotal = 0;
	int allTotal = 0;

	for (uint i = 0; i < _bonuses.size(); i++) {
		CBonus *bonus = _bonuses[i];

		if (bonus->isAvailable(_state)) {
			available.push_back(bonus);
			availableTotal += bonus->_countOnLevel - bonus->_used;
		}

		allTotal += bonus->_countOnLevel - bonus->_used;
	}

	*total = availableTotal;

	CBonus *picked = nullptr;

	if (available.empty()) {
		if (allTotal != 0 || _bonuses.empty())
			return -1;

		picked = _bonuses[0];
		picked->_countOnLevel++;
	} else {
		const int roll = (int)((double)crtRand() * 3.0518509475997192e-05 * (double)availableTotal - 1.0);
		int sum = 0;

		for (uint i = 0; i < available.size(); i++) {
			sum += available[i]->_countOnLevel - available[i]->_used;

			if (roll < sum) {
				picked = available[i];
				break;
			}
		}

		if (!picked)
			picked = available.back();
	}

	picked->_used++;

	return picked->_id;
}

// CBonusGenDescriptor_linkBonuses (49CF10)
void CBonusGenDescriptor::linkBonuses() {
	for (uint i = 0; i < _bonuses.size(); i++)
		_bonuses[i]->setOwner(this);
}

// CBonusGenDescriptor_getRemaining (49CF40)
int CBonusGenDescriptor::getRemaining(int id) const {
	for (uint i = 0; i < _bonuses.size(); i++) {
		if (_bonuses[i]->_id == id)
			return _bonuses[i]->_countOnLevel - _bonuses[i]->_used;
	}

	return 0;
}

// ---- CBonusGenerator ----

// CBonusGenerator_ctor (49D020)
CBonusGenerator::CBonusGenerator() {
}

const ClassInfo *CBonusGenerator::getRuntimeClass() const {
	return &kBonusGeneratorClass;
}

// CBonusGenerator_serialize (49D1C0)
int CBonusGenerator::serialize(GameVar *node, int save, int flag) {
	CObjectGenerator::serialize(node, save, flag);

	if (flag) {
		if (save)
			Serializable_saveMember(node, "m_BonusDescriptor", &_bonusDescriptor, flag, "CBonusGenDescriptor");
		else
			Serializable_loadMember(node, "m_BonusDescriptor", &_bonusDescriptor, flag);
	}

	Serializable_int(node, save, "m_nDelayTick", _delayTick);

	return _delayTick;
}

// CBonusGenerator_pickFreeSlot (49D320)
int CBonusGenerator::pickFreeSlot() {
	if (_freeSlots <= 0)
		return -1;

	const int wanted = _freeSlots * crtRand() / 0x7FFF;
	int found = 0;

	for (int i = 0; i < (int)_slots.size(); i++) {
		if (_slots[i]) {
			if (found == wanted)
				return i;

			found++;
		}
	}

	return -1;
}

// CBonusGenerator_spawnBonus (49D540)
int CBonusGenerator::spawnBonus(int idObject, int slot) {
	CGameObject *source = findObjectById(idObject);

	if (!source)
		return 0;

	CGameObject *clone = source->clone();
	const CFloatPoint *point = static_cast<CFloatPoint *>(_points[slot]);
	const int x = (int)point->_x;
	const int y = (int)point->_y;
	WinPoint pos;

	clone->getPosition(&pos);
	clone->setPosition(x + pos.x, y + pos.y);

	if (isKindOf(clone, "CAwPickable")) {
		CAwPickable *pickable = static_cast<CAwPickable *>(clone);

		pickable->_bonusSlot = slot;
		pickable->_bonusId = idObject;

		for (uint i = 0; i < _bonusDescriptor._bonuses.size(); i++) {
			if (_bonusDescriptor._bonuses[i]->_id == idObject) {
				_bonusDescriptor._bonuses[i]->_onScreen++;
				break;
			}
		}
	}

	Scene_addChild(getCurrentScene(), clone);

	_slots[slot] = 0;
	_freeSlots--;

	return _freeSlots;
}

// CBonusGenerator_vf7 (49D380)
int CBonusGenerator::handleMessage(Command *msg, int parId) {
	if (msg->_cmd != 17)
		return 0;

	switch (msg->_messageNum) {
	case 114:
		// guard: the original writes the slot of the message without a test
		if (msg->_param >= 0 && msg->_param < (int)_slots.size())
			_slots[msg->_param] = 1;

		for (uint i = 0; i < _bonusDescriptor._bonuses.size(); i++) {
			if (_bonusDescriptor._bonuses[i]->_id == msg->_auxParam) {
				_bonusDescriptor._bonuses[i]->_onScreen--;
				break;
			}
		}

		_freeSlots++;

		return 1;
	case 115:
		if (!(_generatorFlags & 2))
			_active = 0;

		return 1;
	case 117:
		_bonusDescriptor._state = msg->_param;

		return 1;
	case 118: {
		const int slot = pickFreeSlot();

		if (slot >= 0)
			spawnBonus(msg->_param, slot);

		return 1;
	}
	default:
		return 0;
	}
}

// CBonusGenerator_update (49D480)
int CBonusGenerator::update(int ms) {
	_delayTick--;

	int result = _delayTick;

	if (result > 0)
		return result;

	result = _active;

	if (!result)
		return result;

	result = _bonusDescriptor.tick(ms);

	if (!result)
		return result;

	_bonusDescriptor.setTimer(randomRange(_constDelay + _minRandDelay, _constDelay + _maxRandDelay));

	const int slot = pickFreeSlot();

	if (slot < 0) {
		_lastTotal = 0;

		return slot;
	}

	result = _bonusDescriptor.pickBonus(&_lastTotal);

	if (result == -1) {
		_lastTotal = 0;

		return result;
	}

	return spawnBonus(result, slot);
}

// CBonusGenerator_postLoad (49D630)
int CBonusGenerator::postLoad() {
	if (!CObjectGenerator::postLoad())
		return 0;

	_bonusDescriptor.linkBonuses();
	_bonusDescriptor.setTimer(randomRange(_constDelay + _minRandDelay, _constDelay + _maxRandDelay));
	_loaded = 1;
	_active = 1;
	_freeSlots = (int)_points.size();

	for (int i = 0; i < _freeSlots; i++)
		_slots.push_back(1);

	for (uint i = 0; i < _bonusDescriptor._bonuses.size(); i++) {
		CBonus *bonus = _bonusDescriptor._bonuses[i];

		for (uint j = 0; j < _objects.size(); j++) {
			if (_objects[j] && isKindOf(_objects[j], "CAwPickable") &&
					static_cast<CAwPickable *>(_objects[j])->getId() == bonus->_id) {
				bonus->_idInvItem = static_cast<CAwPickable *>(_objects[j])->_idInvItem;
				break;
			}
		}
	}

	return 1;
}

} // End of namespace Vladimir

} // End of namespace NGI
