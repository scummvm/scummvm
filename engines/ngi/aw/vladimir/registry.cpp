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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/aw/vladimir/polygon.h"
#include "ngi/aw/vladimir/spawner.h"
#include "ngi/aw/vladimir/ui.h"
#include "ngi/aw/vladimir/framework.h"

// The class registry of vladimir: the classes of the game that the layer does not have

namespace NGI {

namespace Vladimir {

using namespace Lostpilots;

// the warning of a stand-in comes once per class
static void warnOnce(const char *name) {
	static const char *warned[80];
	static int count = 0;

	for (int i = 0; i < count; i++) {
		if (!strcmp(warned[i], name))
			return;
	}

	if (count < ARRAYSIZE(warned))
		warned[count++] = name;

	warning("STUB/untested: %s is a stand-in, the node is not read", name);
}

// A class that is not ported yet: it makes the node, warns once and reads nothing
template<class Base>
class StandIn : public Base {
public:
	explicit StandIn(const char *name) : _name(name) {
	}

	const ClassInfo *getRuntimeClass() const override {
		return findClassInfo(_name);
	}

	int serialize(GameVar *node, int save, int flag) override {
		warnOnce(_name);

		return 0;
	}

private:
	const char *_name;
};

// name, the base of the C++ class, size, CreateObject, the base of the original
#define STAND_INS(X) \
	X(CAbstractPecheneg, CCharacter, 2048, 0x40CBC0, "CCharacter") \
	X(CArmageddon, CDxAnimatedObject, 464, 0x41A330, "CDxAnimatedObject") \
	X(CAttackDescription, CStaticGameObject, 20, 0x49D880, "CStaticGameObject") \
	X(CAwInvBonus, CAwInvItem, 728, 0x47B450, "CAwInvItem") \
	X(CAwMovingKiller, CAwCylinderKiller, 512, 0x487650, "CAwCylinderKiller") \
	X(CAwStrip, CVisibleObject, 296, 0x469710, "CVisibleObject") \
	X(CBonus, CSerializable, 40, 0x49C6F0, "CSerializable") \
	X(CBonusGenDescriptor, CStaticGameObject, 120, 0x49C940, "CObjGenDescriptor") \
	X(CBonusGenerator, CVisibleObject, 1232, 0x49CF80, "CObjectGenerator") \
	X(CBullet9Side, CBullet, 1088, 0x4825D0, "CBullet") \
	X(CCloseAttackDescription, CStaticGameObject, 96, 0x49D9A0, "CAttackDescription") \
	X(CCloud, CFloatingPlatform, 560, 0x4169D0, "CFloatingPlatform") \
	X(CCounter, CAnimatedObject, 664, 0x478620, "CAnimatedObject") \
	X(CDxAnimatedBullet, CBullet, 1224, 0x481A90, "CBullet") \
	X(CEnemyCharacter, CCharacter, 720, 0x405EB0, "CCharacter") \
	X(CEvilTeleportController, CAnimatedObject, 608, 0x40C4C0, "CAnimatedObject") \
	X(CGaussBullet, CBullet, 536, 0x480460, "CBullet") \
	X(CHKVHelperData, CSerializable, 40, 0x402AA0, "CSerializable") \
	X(CHeroKnyazVladimir, CHeroBase, 2224, 0x402FD0, "CHero") \
	X(CHeroLostPilots, CHeroBase, 1032, 0x46DD90, "CHero") \
	X(CImmortalPic, CCharacter, 424, 0x406C40, "CCharacter") \
	X(CKryvzha, CCharacter, 2016, 0x413560, "CCharacter") \
	X(CLoc1Enemy, CShooterEnemy, 1856, 0x4076A0, "CShooterEnemy") \
	X(CLoc5Bear, CCharacter, 2120, 0x416D60, "CPecheneg") \
	X(CLoc5BearBullet9, CCharacter, 2120, 0x417960, "CLoc5Bear") \
	X(CLoc5BearProtected, CCharacter, 2752, 0x417D60, "CLoc5Bear") \
	X(CLoc8Kryvzha, CCharacter, 2056, 0x415FA0, "CKryvzha") \
	X(CLoc9Kryvzha, CCharacter, 2072, 0x416650, "CLoc8Kryvzha") \
	X(CMegaBullet, CBullet, 568, 0x480DA0, "CBullet") \
	X(CMultyNumber, CAnimatedObject, 368, 0x478CF0, "CAnimatedObject") \
	X(CNumber, CAnimatedObject, 344, 0x478A40, "CAnimatedObject") \
	X(CObjGenDescriptor, CStaticGameObject, 92, 0x49A590, "CStaticGameObject") \
	X(CObjectGenerator, CVisibleObject, 1072, 0x49AA50, "CVisibleObject") \
	X(CPathBullet, CBullet, 608, 0x481E50, "CBullet") \
	X(CPathGoBullet, CBullet, 616, 0x4822F0, "CPathBullet") \
	X(CPecheneg, CCharacter, 2080, 0x409640, "CShooterPecheneg") \
	X(CPechenegGeneral, CCharacter, 2072, 0x409AA0, "CWalkerPecheneg") \
	X(CPechenegKurya, CCharacter, 2152, 0x40B170, "CWalkerPecheneg") \
	X(CPechenegSotnik, CCharacter, 2048, 0x4097B0, "CWalkerPecheneg") \
	X(CRandomNumberDebugger, CVisibleObject, 608, 0x419590, "CVisibleObject") \
	X(CRangedAttackDescription, CStaticGameObject, 64, 0x49E490, "CAttackDescription") \
	X(CRessurectFire, CAnimatedObject, 328, 0x4133F0, "CAnimatedObject") \
	X(CSearchBullet, CBullet, 552, 0x480540, "CBullet") \
	X(CShooterPecheneg, CCharacter, 2080, 0x411010, "CAbstractPecheneg") \
	X(CVladimirBonus, CSerializable, 40, 0x41A0E0, "CBonus") \
	X(CVladimirStatusPanel, CVisibleObject, 960, 0x419B90, "CVisibleObject") \
	X(CWalkerPecheneg, CCharacter, 2048, 0x4123F0, "CAbstractPecheneg")


#define STAND_IN_FACTORY(Name, Base, Size, Addr, BaseName) \
	static CSerializable *create##Name() { \
		return new StandIn<Base>(#Name); \
	}

#define STAND_IN_ROW(Name, Base, Size, Addr, BaseName) \
	{ #Name, Size, Addr, &create##Name, BaseName },

STAND_INS(STAND_IN_FACTORY)

template<class T>
static CSerializable *make() {
	return new T();
}

// the rows of the tables, the stand-ins of the classes of the dialogs are not in the list
static const ClassInfo g_classInfosScene[] = {
	{ "CVladimirScene", 3000, 0x49F840, &make<CVladimirScene>, "CScene" },
	STAND_INS(STAND_IN_ROW)
};

static ClassInfo g_classTable[ARRAYSIZE(g_classInfosScene) + kDialogClassCount + 2];

// CVladimirScene registers itself with the name of the table
const ClassInfo *CVladimirScene::getRuntimeClass() const {
	return findClassInfo("CVladimirScene");
}

// the second table: the rows of the classes of the game, searched before the lostpilots table
void registerClasses() {
	int count = 0;

	for (int i = 0; i < kDialogClassCount; i++)
		g_classTable[count++] = g_classInfosDialogs[i];

	for (uint i = 0; i < ARRAYSIZE(g_classInfosScene); i++)
		g_classTable[count++] = g_classInfosScene[i];

	// the other classes of the game
	g_classTable[count++] = kPolygonClass;
	g_classTable[count++] = kSpawnerClass;

	g_extraClassInfos = g_classTable;
	g_extraClassCount = count;
}

} // End of namespace Vladimir

} // End of namespace NGI
