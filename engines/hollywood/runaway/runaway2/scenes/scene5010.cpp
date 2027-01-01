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

#include "common/system.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene5010 final : public RunawayScene {
public:
	void enter(RunawayEngine &vm, uint entry) const override;
	void update(RunawayEngine &vm, uint elapsed) const override;
	void advance(RunawayEngine &vm) const override;
	void adjustCamera(RunawayEngine &vm) const override;
	void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const override;
	void draw(RunawayEngine &vm) const override;
	void animationCues(RunawayEngine &vm, uint first, uint last) const override;
	bool turnToSpeak(RunawayEngine &vm) const override;
	int actorHeight(const RunawayEngine &vm, Common::Point p) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override;
	const Hotspot *hotspot(const RunawayEngine &vm, byte id) const override;
	Common::U32String hotspotName(const RunawayEngine &vm, byte id) const override;
	byte resolveHotspot(const RunawayEngine &vm, byte id) const override;
	bool canSkipExit(const RunawayEngine &vm, byte id) const override;
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	const char *itemCaption(const RunawayEngine &vm, byte id) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	byte replyColor(uint row) const override;
	void beginDialogue(RunawayEngine &vm, uint variant) const override;
	uint topicRow(const RunawayEngine &vm, const Topic &topic) const override;
	void chooseTopic(RunawayEngine &vm, const Topic &topic) const override;
	void cancelDialogue(RunawayEngine &vm) const override;
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"DOOR", {120, 500}, {0, 500}, 301, 302, 0, 0, 4, 4, "GO OUTSIDE"},
	{"SHIELD", {}, {204, 446}, 303, 304, 0, 0, 1, 2, "USE #"},
	{"CHAIR", {}, {370, 402}, 305, 306, 0, 0, 1, 2, "SIT DOWN ROYAL HINDQUARTERS"},
	{"BOTTLE", {593, 409}, {550, 350}, 307, 308, 0, 0, 1, 2, "TAKE #"},
	{"PAPERWEIGHT", {}, {608, 355}, 309, 310, 0, 0, 1, 2, "TAKE #"},
	{"DAGGER", {}, {670, 345}, 311, 312, 0, 0, 1, 2, "TAKE #"},
	{"CABINET", {803, 353}, {780, 336}, 313, 314, 0, 1, 1, 2, "OPEN THE CABINET"},
	{"CHESS BOARD TABLE", {}, {720, 466}, 315, 316, 0, 0, 1, 2, "PLAY CHESS"},
	{"GLOBE", {1150, 393}, {1180, 406}, 317, 318, 0, 1, 1, 2, "SPIN GLOBE"},
	{"JAPANESE ARMOR", {}, {1002, 326}, 319, 320, 0, 0, 1, 2, "PUT ON THE JAPANESE ARMOR"},
	{"PASSAGEWAY", {1049, 338}, {1101, 321}, 321, 322, 0, 0, 1, 4, "GO INTO PASSAGEWAY"},
	{"SWORDS OF THE RISING SUN", {}, {1188, 342}, 323, 324, -1, 0, 1, 2, "USE #"},
	{"MAPS", {1351, 395}, {1383, 370}, 325, 326, 1, 0, 1, 2, "USE #"},
	{"ETHNICALLY INSPIRED SWORDS", {}, {482, 379}, 327, 328, 0, 0, 1, 2, "USE #"},
	{"WRITING GIRL", {847, 394}, {1187, 510}, 329, 330, 0, 1, 1, 3, nullptr},
	{"GLASS FLASK", {951, 340}, {919, 330}, 331, 332, 1, 1, 1, 2, "TAKE #"},
	{"PARROT", {436, 431}, {384, 403}, 333, 334, 0, 1, 1, 3, nullptr},
	{"NAIL", {}, {989, 599}, 335, 336, 0, 0, 1, 2, "TAKE #"},
	{"SHACKLES", {}, {838, 329}, 346, 347, 0, 0, 1, 2, "FORCE THE SHACKLES"},
	{"SHOOTING DEVICE OF DRACONIC INSPIRATION", {1049, 338}, {1101, 321}, 343, 344, 0, 0, 1, 2, "LOAD SHOOTING DEVICE INSPIRED BY DRAGON"},
	{"SWORD", {}, {303, 415}, 361, 362, 0, 0, 1, 2, "TAKE #"},
	{"VASE", {951, 340}, {919, 330}, 364, 365, 0, 0, 1, 2, "SPIT INTO #"}
};

const ItemAction kItems[] = {
	{0, 1, 350, "THROW # ONTO THE BALCONY"}, // Throw an item onto the balcony.
	{kPaperweight, 2, 351, "HIT THE SHIELD WITH #"}, // Hit the shield with the paperweight.
	{kBoard, 2, 351, "HIT THE SHIELD WITH #"}, // Hit the shield with the board.
	{kDemonDog, 10, 359, "PUT DEMON DOG INTO THE JAPANESE ARMOR"}, // Put the demon dog in the armor.
	{kDragonTongue, 11, 338, "TIE THE SEVEN-TAILED DRAGON'S TONGUE TO THE BARS ON THE DOOR"}, // Tie the dragon's tongue to the bars on the door.
	{kSeeds, 12, 358, "CUT # WITH @"}, // Cut the sunflower seeds with a katana.
	{kCertificate, 12, 358, "CUT # WITH @"}, // Cut the pirate certificate with a katana.
	{kBoard, 12, 358, "CUT # WITH @"}, // Cut the board with a katana.
	{kDragonTongue, 12, 358, "CUT # WITH @"}, // Cut the dragon's tongue with a katana.
	{kVoucher, 12, 358, "CUT # WITH @"}, // Cut the treasure voucher with a katana.
	{kSeeds, 14, 358, "CUT # WITH @"}, // Cut the sunflower seeds with an ethnically inspired sword.
	{kCertificate, 14, 358, "CUT # WITH @"}, // Cut the pirate certificate with an ethnically inspired sword.
	{kBoard, 14, 358, "CUT # WITH @"}, // Cut the board with an ethnically inspired sword.
	{kDragonTongue, 14, 358, "CUT # WITH @"}, // Cut the dragon's tongue with an ethnically inspired sword.
	{kVoucher, 14, 358, "CUT # WITH @"}, // Cut the treasure voucher with an ethnically inspired sword.
	{kGrog, 15, 357, "GIVE THE BOTTLE TO CAMILLE"}, // Give Camille the bottle of grog.
	{kSeeds, 15, 352, "GIVE SUNFLOWER SEEDS TO CAMILLE"}, // Give Camille sunflower seeds.
	{kLetterOpener, 15, 340, "THROW LETTER-OPENER TO @"}, // Give Camille the letter opener or try to stab her.
	{kBoard, 15, 369, "POKE @"}, // Poke Camille with the board.
	{kIdol, 15, 360, "GIVE # TO @"}, // Give Camille the golden idol.
	{kDemonDog, 15, 354, "GIVE CAMILLE A LOVELY LITTLE PET"}, // Give Camille the demon dog.
	{kVoucher, 15, 360, "GIVE # TO @"}, // Give Camille the treasure voucher.
	{kFunnel, 15, 353, "PLACE FUNNEL ON CAMILLE"}, // Put the funnel on Camille.
	{kSoap, 15, 356, "GIVE BODY-CLEANER TO CAMILLE"}, // Give Camille the soap.
	{kSeeds, 17, 339, "GIVE SUNFLOWER SEEDS TO THE PARROT"}, // Feed the parrot sunflower seeds.
	{kLetterOpener, 17, 355, "STAB @"}, // Stab the parrot with the letter opener.
	{kBoard, 17, 369, "POKE @"}, // Poke the parrot with the board.
	{kIdol, 17, 360, "GIVE # TO @"}, // Give the parrot the golden idol.
	{kVoucher, 17, 360, "GIVE # TO @"}, // Give the parrot the treasure voucher.
	{kLetterOpener, 18, 337, "REMOVE @ WITH #"}, // Pry out the nail with the letter opener.
	{kNail, 19, 341, "FORCE SHACKLES OPEN WITH THE NAIL"}, // Force the shackles open with the nail.
	{kPaperweight, 19, 348, "SMASH SHACKLES BY HITTING WITH THE PAPERWEIGHT"}, // Smash the shackles with the paperweight.
	{kLetterOpener, 19, 349, "FORCE SHACKLES OPEN WITH THE LETTER-OPENER"}, // Pry open the shackles with the letter opener.
	{kPaperweight, 20, 345, "LAUNCH THE PAPERWEIGHT LIKE A PROJECTILE USING THE SHOOTING DEVICE OF DRACONIC INSPIRATION"}, // Fire the paperweight from the dragon launcher.
	{kSeeds, 21, 358, "CUT # WITH @"}, // Cut the sunflower seeds with Malantunez's sword.
	{kCertificate, 21, 358, "CUT # WITH @"}, // Cut the pirate certificate with Malantunez's sword.
	{kBoard, 21, 358, "CUT # WITH @"}, // Cut the board with Malantunez's sword.
	{kDragonTongue, 21, 358, "CUT # WITH @"}, // Cut the dragon's tongue with Malantunez's sword.
	{kVoucher, 21, 358, "CUT # WITH @"}, // Cut the treasure voucher with Malantunez's sword.
	{kDemonDog, 22, 367, "PUT DEMON DOG INTO THE MING\xc2\xa9 SPITTOON"}, // Put the demon dog in the spittoon.
	{0, 22, 366, "THROW # INTO THE @"} // Throw an item into the spittoon.
};

const Topic kTopics[] = {
	{0, 0, 10, 10, 10, false, true},
	{0, 1, 11, 11, 11, false, true},
	{0, 2, 11, 12, 12, false, true},
	{0, 3, 12, 14, 14, true, true},
	{0, 4, 21, 15, 255, false, true},
	{0, 5, 13, 16, 16, false, true},
	{0, 6, 0, 18, 18, false, true},
	{0, 7, 0, 21, 21, false, true},
	{0, 8, 255, 22, 22, true, false},
	{10, 0, 10, 25, 25, true, true},
	{10, 1, 10, 26, 26, true, true},
	{10, 2, 10, 27, 27, true, true},
	{10, 3, 0, 29, 29, true, false},
	{11, 0, 11, 35, 35, true, true},
	{11, 1, 20, 36, 36, true, false},
	{12, 0, 12, 40, 40, true, true},
	{12, 1, 12, 41, 41, true, true},
	{12, 2, 12, 42, 42, true, true},
	{12, 3, 21, 43, 43, true, true},
	{12, 4, 0, 44, 45, true, false},
	{13, 0, 13, 50, 50, true, true},
	{13, 1, 13, 52, 52, true, true},
	{13, 2, 13, 53, 53, true, true},
	{13, 3, 13, 54, 54, true, true},
	{13, 4, 13, 55, 55, true, true},
	{13, 5, 0, 56, 255, true, false},
	{20, 0, 20, 60, 60, true, true},
	{20, 1, 20, 63, 63, true, true},
	{21, 0, 21, 70, 70, true, true},
	{21, 1, 21, 72, 72, false, true},
	{21, 2, 21, 73, 73, false, true},
	{21, 3, 21, 74, 74, false, true},
	{21, 4, 12, 75, 255, true, false},
	{30, 0, 30, 2, 0, false, true},
	{30, 1, 30, 3, 0, false, true},
	{30, 2, 30, 4, 0, false, true},
	{30, 3, 30, 5, 0, false, true},
	{30, 4, 30, 6, 0, true, true},
	{30, 5, 30, 7, 15, true, true},
	{30, 6, 30, 8, 10, true, true},
	{30, 7, 255, 9, 7, true, true}
};

const Response kResponses[] = {
	{343, 43}, // Inspect the dragon launcher.
	{344, 44}, // Load the dragon launcher.
	{351, 51}, // Hit the shield with the paperweight or board.
	{352, 52}, // Give Camille sunflower seeds.
	{353, 53}, // Put the funnel on Camille.
	{354, 54}, // Give Camille the demon dog.
	{355, 55}, // Stab the parrot with the letter opener.
	{356, 57}, // Give Camille the soap.
	{359, 59}, // Put the demon dog in the armor.
	{360, 60}, // Give the idol or voucher to Camille or the parrot.
	{369, 55} // Poke Camille or the parrot with the board.
};

void feedParrot(RunawayEngine &vm) {
	const bool five = vm.flag(kFiveSeeds);
	vm.say(39, five ? 5 : 0);
	vm.approach(436, 431, 7);
	vm.animate(23, 0, 16);
	for (uint i = 0; i < (five ? 5 : 3); ++i) {
		if (!i) vm.say(39, 1);
		vm.animate(23, 27, 42);
		vm.animate(12, 165, 224);
		vm.animate(23, 16, 16);
		if (!i) vm.say(39, 2);
		vm.reply(95, 20 + i);
		vm.reply(95, 30);
	}
	vm.say(39, five ? 6 : 3);
	if (!five)
		vm.reply(95, vm.randomVariant(17));
	vm.animate(23, 16, 1);
	vm.setPosition(436, 431, 4);
	vm.say(39, five ? 7 : 4);
	vm.queueTake(kSeeds);
	vm.changeFlag(kFedParrot, five ? 5 : 3);
}

bool cabinAction(RunawayEngine &vm, uint action) {
	const bool free = vm.flag(kFree);
	if (!free) {
		switch (action) {
		case 302: // Go out onto the balcony.
			vm.say(42, 2);
			return true;
		case 306: // Sit in the chair.
			vm.say(42, 2 + vm.randomVariant(2));
			return true;
		case 308: // Take the bottle of grog.
			vm.say(42, 2 * vm.randomVariant(2));
			return true;
		case 322: // Enter the passageway.
			vm.say(42, 1 + vm.randomVariant(2));
			return true;
		case 362: // Take Malantunez's sword.
		case 363: { // Alternate action for taking Malantunez's sword.
			const uint remark = vm.randomVariant(vm.restoredContentEnabled() ? 5 : 3);
			if (remark < 3) {
				vm.say(42, remark);
			} else if (remark == 3) {
				vm.say(63);
				vm.say(63, 1);
			} else {
				vm.say(63, 2);
			}
			return true;
		}
		case 304: // Use the shield.
		case 316: // Take the table, steal a piece or play chess.
		case 318: // Spin the globe.
		case 320: // Put on the armor.
		case 324: // Use the katanas.
		case 326: // Use the maps.
		case 328: // Use the ethnically inspired swords.
			vm.say(42, vm.randomVariant(4));
			return true;
		}
	}
	switch (action) {
	case 301: // Look at the balcony door.
		vm.say(1, vm.flag(kSawBalcony));
		vm.setFlag(kSawBalcony);
		break;
	case 302: // Go out onto the balcony.
		if (!vm.flag(kLeftCabin))
			vm.say(2);
		vm.setFlag(kLeftCabin);
		vm.approach(120, 500, 7);
		vm.goTo(5020);
		break;
	case 303: // Look at the shield.
	case 304: // Use the shield.
	case 305: // Look at the chair.
	case 306: // Sit in the chair.
	case 315: // Look at the chess table.
	case 326: // Use the maps.
	case 327: // Look at the ethnically inspired swords.
		vm.say(action - 300, vm.randomVariant(2));
		break;
	case 307: // Look at the bottle of grog.
	case 309: // Look at the paperweight.
	case 311: // Look at the dagger.
		vm.say(action - 300);
		break;
	case 310: // Take the paperweight.
	case 312: // Take the dagger as a letter opener.
		vm.say(action - 300);
		vm.animate(28, 241, 251);
		vm.changeFlag(action == 310 ? kTookWeight : kTookOpener);
		vm.receive(action == 310 ? kPaperweight : kLetterOpener, action - 300, 1);
		break;
	case 308: // Take the bottle of grog.
		vm.say(8);
		vm.approach(593, 409, 7);
		vm.reach(5, 3);
		vm.changeFlag(kTookGrog);
		vm.receive(kGrog, 8, 1, 1);
		break;
	case 313: // Inspect the cabinet or search the drawers.
		if (!vm.flag(kDrawersOpen)) {
			vm.say(13, vm.flag(kOpenedDrawers) ? vm.randomVariant(2) : 0);
		} else if (vm.flag(kNeedCertificate) && !vm.flag(kTookCertificate)) {
			vm.say(13, 4);
			vm.approach(803, 353, 7);
			vm.animate(33, 0, 34);
			vm.receive(kCertificate, 13, 5, 2);
			vm.animate(33, 35, 53);
			vm.changeFlag(kTookCertificate);
		} else if (vm.flag(kTookCertificate)) {
			vm.say(13, 6);
		} else {
			vm.say(13, vm.flag(kReadPapers) ? 2 + vm.randomVariant(2) : 2);
			vm.setFlag(kReadPapers);
		}
		break;
	case 314: // Open or close the cabinet.
		if (vm.flag(kDrawersOpen)) {
			vm.animate(34, 51, 110);
			vm.changeFlag(kDrawersOpen, 0);
		} else {
			if (!vm.flag(kOpenedDrawers) && !vm.flag(kPassedTests))
				vm.say(14);
			vm.animate(34, 0, 50);
			vm.changeFlag(kDrawersOpen);
			vm.setPosition(803, 353, 7);
			if (!vm.flag(kOpenedDrawers) && !vm.flag(kPassedTests)) {
				vm.say(14, 1);
				vm.delay(2000);
				vm.say(14, 2);
			}
			vm.setFlag(kOpenedDrawers);
		}
		break;
	case 316: // Take the table, steal a piece or play chess.
		vm.say(16, vm.pirateActions().chess < 2 ? 0 : vm.pirateActions().chess - 1);
		break;
	case 317: // Look at the globe.
		vm.say(17, vm.flag(kFedParrot) ? (vm.flag(kTriedGlobe) ? 3 : 2) : vm.randomVariant(2));
		break;
	case 318: // Spin the globe.
		if (!vm.flag(kTriedGlobe))
			vm.say(18);
		vm.setFlag(kTriedGlobe);
		vm.animate(32, 0, 11);
		vm.goTo(5070);
		break;
	case 319: // Look at the Japanese armor.
	case 320: // Put on the armor.
		vm.say(action - 300, vm.randomVariant(3));
		break;
	case 321: // Look down the passageway.
		if (!free || !vm.flag(kMetGuard) || vm.flag(kGuardGone)) {
			vm.say(21, !free ? 0 : vm.flag(kGuardGone) ? 3 : 1);
		} else {
			vm.say(21, vm.flag(kSawGuard) ? 1 + vm.randomVariant(2) : 2);
			vm.setFlag(kSawGuard);
		}
		break;
	case 322: // Enter the passageway.
		if (vm.flag(kLoadedDragon)) {
			vm.say(vm.restoredContentEnabled() && !vm.flag(kGuardGone) && vm.randomVariant(2) ? 22 : 21, 2);
			break;
		}
		if (!vm.flag(kDoorOpen)) {
			if (!vm.flag(kMetGuard) && !vm.flag(kGuardGone)) {
				vm.say(22);
			} else if (vm.flag(kGuardGone) && !vm.flag(kLeftCabinAfterGuard)) {
				vm.say(22, 1);
			}
			vm.approach(1049, 338, 1);
			vm.animate(18, 0, 27);
			vm.changeFlag(kDoorOpen);
		}
		if (vm.flag(kGuardGone))
			vm.setFlag(kLeftCabinAfterGuard);
		vm.approach(1172, 299, 1);
		vm.goTo(5032);
		break;
	case 323: // Look at the katanas.
		if (free && vm.flag(kSawSwords) && !vm.flag(kLookedCloser)) {
			vm.approach(1134, 338, 1);
			vm.setFlag(kLookedCloser);
		}
		vm.say(23, vm.flag(kSawSwords) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kSawSwords);
		break;
	case 324: // Use the katanas.
	case 328: // Use the ethnically inspired swords.
		vm.say(24, vm.flag(kTriedSwords) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kTriedSwords);
		break;
	case 325: // Look at the maps.
		vm.say(25, free ? 1 + vm.flag(kSawMaps) : 0);
		if (free) vm.setFlag(kSawMaps);
		break;
	case 329: // Watch Camille writing.
		vm.say(29, vm.flag(kMetCamille) ? 1 + vm.pirateActions().camille : 0);
		break;
	case 330: // Talk to Camille.
		if (!vm.flag(kMetCamille)) {
			vm.say(80);
			for (uint i = 1; i <= 3; ++i) {
				vm.say(80, i);
				vm.reply(90, i);
			}
			vm.setFlag(kMetCamille);
		} else {
			vm.say(80, 6);
			vm.reply(90, 6);
		}
		vm.converse();
		break;
	case 331: // Inspect the glass flask.
		vm.say(31, vm.flag(kFlask));
		if (!vm.flag(kFlask))
			vm.setFlag(kFlask);
		break;
	case 332: // Take the dragon's tongue from the flask.
		if (vm.flag(kFlask) == 2) {
			vm.say(32, 2 + vm.randomVariant(2));
		} else {
			if (!vm.flag(kFlask))
				vm.say(31);
			vm.say(32);
			vm.animate(26, 0, 22);
			vm.changeFlag(kFlask, 2);
			vm.receive(kDragonTongue, 32, 1, 1);
			vm.animate(26, 12, 1);
		}
		break;
	case 333: // Look at the parrot.
		vm.say(33, vm.randomVariant(3));
		break;
	case 334: // Talk to the parrot.
		if (!vm.flag(kMetParrot)) {
			vm.say(85);
			vm.reply(95);
			vm.setFlag(kMetParrot);
		}
		vm.say(85, 1);
		vm.converse(30);
		break;
	case 335: // Look at the nail.
		vm.say(35, vm.flag(kFoundNail));
		break;
	case 336: // Take the nail.
		vm.say(42, vm.randomVariant(4));
		break;
	case 337: // Pry out the nail with the letter opener.
		if (!vm.flag(kSawShackles))
			vm.sayGlobal(32, vm.randomVariant(2));
		else if (!vm.flag(kFoundNail)) {
			vm.say(37);
			vm.say(35, 1);
			vm.setFlag(kFoundNail);
		} else {
			vm.say(42, vm.randomVariant(4));
		}
		break;
	case 338: // Tie the dragon's tongue to the bars on the door.
		if (vm.flag(kGuardGone) || vm.flag(kLoadedDragon)) {
			vm.sayGlobal(29);
			break;
		}
		vm.say(38);
		vm.approach(1049, 338, 1);
		vm.animate(21, 0, 56);
		vm.changeFlag(kLoadedDragon);
		vm.queueTake(kDragonTongue);
		if (vm.restoredContentEnabled() && vm.flag(kMetGuard)) {
			vm.approach(1049, 338, 4);
			vm.say(38, 1);
		}
		break;
	case 339: // Feed the parrot sunflower seeds.
		feedParrot(vm);
		break;
	case 340: // Give Camille the letter opener or try to stab her.
		if (!vm.flag(kMetCamille)) {
			if (vm.flag(kOfferedOpener) && vm.randomVariant(2))
				vm.sayGlobal(32, vm.randomVariant(2));
			else
				vm.say(40);
			vm.setFlag(kOfferedOpener);
		} else if (!vm.flag(kFoundNail)) {
			switch (vm.flag(kWarnedCamille) ? vm.randomVariant(3) : 0) {
			case 0: vm.say(40, 1); break;
			case 1: vm.sayGlobal(24); break;
			case 2: vm.sayGlobal(32, vm.randomVariant(2)); break;
			}
			vm.setFlag(kWarnedCamille);
		} else if (!vm.flag(kRemovedNail)) {
			vm.say(40, 2);
			vm.reply(40, 3);
			vm.say(40, 4);
			vm.reply(40, 5);
			vm.say(40, 6);
			// The two actors overlap as Brian hands Camille the letter opener.
			vm.animate(28, 253, 283);
			vm.animate(30, 147, 184);
			vm.changeFlag(kRemovedNail);
			vm.goTo(5031);
		} else {
			vm.say(40, 20);
		}
		break;
	case 341: // Force the shackles open with the nail.
		if (free)
			vm.sayGlobal(25);
		else if (!vm.has(kPaperweight))
			vm.say(41, vm.flag(kSawShackles));
		else {
			vm.say(41, 2);
			vm.changeFlag(kFree);
			vm.goTo(5034);
		}
		break;
	case 345: // Fire the paperweight from the dragon launcher.
		vm.approach(1049, 338, 1);
		vm.say(43);
		vm.say(45);
		vm.animate(22, 0, 61);
		vm.queueTake(kPaperweight);
		vm.movie(70);
		vm.animate(22, 65, 75);
		vm.say(45, 1);
		vm.animate(22, 86, 117);
		vm.receive(kDragonTongue, 45, 2, 1);
		vm.animate(22, 118, 126);
		vm.changeFlag(kLoadedDragon, 0);
		vm.changeFlag(kGuardGone);
		vm.changeFlag(kWeightInPassage);
		break;
	case 346: // Look at the shackles.
		if (free) {
			vm.say(46, 3 + vm.randomVariant(2));
		} else {
			vm.say(46);
			vm.background(31);
			vm.say(46, vm.flag(kSawShackles) ? 1 + vm.randomVariant(2) : 1);
			vm.background(0);
			vm.setFlag(kSawShackles);
		}
		break;
	case 347: // Force, put on or take the shackles.
		if (free)
			vm.say(47, 1 + vm.pirateActions().shackles);
		else if (vm.randomVariant(2))
			vm.sayGlobal(6, vm.randomVariant(2));
		else
			vm.say(47);
		break;
	case 348: // Smash the shackles with the paperweight.
		if (free && vm.randomVariant(2))
			vm.sayGlobal(14, vm.randomVariant(3));
		else
			vm.say(48, free);
		break;
	case 349: // Pry open the shackles with the letter opener.
		if (free) {
			vm.sayGlobal(vm.randomVariant(2) ? 4 : 2);
		} else {
			if (vm.flag(kTriedShackles) && vm.randomVariant(2))
				vm.sayGlobal(5);
			else
				vm.say(49);
			vm.setFlag(kTriedShackles);
		}
		break;
	case 350: // Throw an item onto the balcony.
		vm.sayGlobal(17, vm.randomVariant(2));
		break;
	case 357: // Give Camille the bottle of grog.
		vm.sayGlobal(24);
		break;
	case 358: // Cut an item with one of the swords.
		vm.sayGlobal(22, vm.randomVariant(2));
		break;
	case 361: // Look at Malantunez's sword.
		if (!vm.flag(kSawSword))
			vm.say(61);
		vm.say(61, vm.flag(kSawSword) ? 1 + vm.randomVariant(2) : 1);
		vm.setFlag(kSawSword);
		break;
	case 362: // Take Malantunez's sword.
	case 363: // Alternate action for taking Malantunez's sword.
		if (!vm.flag(kTriedSword)) {
			vm.say(24);
			vm.setFlag(kTriedSword);
		} else {
			vm.say(62, vm.flag(kSawSword) ? vm.randomVariant(2) : 1);
		}
		break;
	case 364: // Look at the vase or spittoon.
		vm.say(64, vm.flag(kSawVase) ? 1 + vm.randomVariant(3) : 0);
		vm.setFlag(kSawVase);
		break;
	case 365: // Spit into the vase.
		if (!vm.flag(kSawVase)) vm.say(64);
		vm.setFlag(kSawVase);
		if (vm.flag(kSpat) && vm.randomVariant(2)) {
			vm.say(65, 2 + vm.randomVariant(2));
			break;
		}
		vm.say(65, vm.flag(kSpat) ? 4 : 0);
		vm.approach(951, 340, 7);
		vm.animate(24, 0, 76);
		vm.say(65, vm.flag(kSpat) ? 5 : 1);
		vm.setFlag(kSpat);
		break;
	case 366: // Throw an item into the spittoon.
		if (vm.flag(kSawVase) && vm.randomVariant(2))
			vm.say(66);
		else
			vm.sayGlobal(17, vm.randomVariant(2));
		break;
	case 367: // Put the demon dog in the spittoon.
		if (vm.flag(kSawVase))
			vm.say(66, 1);
		else
			vm.sayGlobal(14, vm.randomVariant(3));
		break;
	case 368: // Close the passageway door.
		vm.approach(1049, 338, 1);
		vm.animate(18, 29, 55);
		vm.changeFlag(kDoorOpen, 0);
		break;
	default:
		return false;
	}
	return true;
}

} // End of anonymous namespace

static const Hotspot kOpenCabinDoor = {"PASSAGEWAY", {1049, 338}, {1101, 321}, 368, 322, 0, 0, 2, 4, "GO INTO PASSAGEWAY"};

static const SceneGraphic kGraphics[] = {
	{4, RoomGraphic::kPackedAnimation}, {5, RoomGraphic::kPackedAnimation}, {6, RoomGraphic::kMask},
	{7, RoomGraphic::kMask}, {8, RoomGraphic::kPatch}, {9, RoomGraphic::kPatch}, {10, RoomGraphic::kPatch},
	{11, RoomGraphic::kPackedAnimation}, {12, RoomGraphic::kPackedAnimation}, {13, RoomGraphic::kPatch},
	{14, RoomGraphic::kPatch}, {15, RoomGraphic::kPatch}, {16, RoomGraphic::kPatch},
	{17, RoomGraphic::kPackedAnimation}, {18, RoomGraphic::kPackedAnimation}, {19, RoomGraphic::kMask},
	{20, RoomGraphic::kPackedAnimation}, {21, RoomGraphic::kPackedAnimation}, {22, RoomGraphic::kPackedAnimation},
	{23, RoomGraphic::kPackedAnimation}, {24, RoomGraphic::kPackedAnimation}, {26, RoomGraphic::kPackedAnimation},
	{27, RoomGraphic::kPackedAnimation}, {28, RoomGraphic::kPackedAnimation}, {29, RoomGraphic::kPackedAnimation},
	{30, RoomGraphic::kPackedAnimation}, {32, RoomGraphic::kPackedAnimation}, {33, RoomGraphic::kPackedAnimation},
	{34, RoomGraphic::kPackedAnimation}, {35, RoomGraphic::kPackedAnimation}, {44, RoomGraphic::kPackedAnimation},
	{45, RoomGraphic::kPackedAnimation}
};

static const Scene5010 kCabinScene;

const Room kScene5010 = {
	kCabin, 1584, 600, 46, {0, 0, 560, 0},
	kHotspots, ARRAYSIZE(kHotspots), kItems, ARRAYSIZE(kItems), kResponses, ARRAYSIZE(kResponses),
	kTopics, ARRAYSIZE(kTopics),
	kGraphics, ARRAYSIZE(kGraphics), 0, 80, kCabinScene
};

void Scene5010::enter(RunawayEngine &vm, uint entry) const {
	vm._position = Common::Point(840, 395);
	vm._facing = 3;
	switch (entry) {
	case 5010:
		vm.movie(27);
		vm.animate(29, 0, 0, true);
		vm.fadeRoom(500, true);
		vm.reply(0, 15, RunawayEngine::kCaptainColor);
		vm.delay(4000);
		for (uint i = 16; i <= 22; i += 2) {
			vm.reply(0, i, RunawayEngine::kCaptainColor);
			vm.say(0, i + 1);
		}
		vm.animate(11, 43, 33);
		vm.animate(11, 22, 22);
		vm.reply(0, 28, RunawayEngine::kGuardColor);
		vm.reply(0, 29, RunawayEngine::kCaptainColor);
		vm.reply(0, 30, RunawayEngine::kCaptainColor);
		vm.say(0, 31);
		vm.animate(29, 11, 55);
		vm.animate(29, 56, 76, true);
		vm.reply(0, 32, RunawayEngine::kCaptainColor);
		vm.reply(0, 33, RunawayEngine::kGuardColor);
		vm.animate(11, 0, 22);
		vm.animate(11, 32, 43);
		vm.say(0, 34);
		vm.animate(11, 43, 33);
		vm.animate(11, 22, 22);
		vm.reply(0, 35, RunawayEngine::kGuardColor);
		vm.animate(11, 32, 43);
		vm.reply(0, 36, RunawayEngine::kGuardColor);
		vm.animate(28, 108, 103);
		break;
	case 5011:
		vm._position = Common::Point(120, 500);
		vm._facing = 2;
		vm.approach(206, 499, 3);
		break;
	case 5012:
		if (!vm.flag(kGuardGone)) {
			vm._position = Common::Point(1017, 350);
			vm._facing = 1;
			vm.setFlag(kDoorOpen, 0);
			vm.animate(11, 0, 22);
			const uint warning = vm.randomVariant(3);
			vm.reply(0, !vm.flag(kGuardReply) ? 42 : warning == 0 ? 35 : 39 + warning, RunawayEngine::kGuardColor);
			vm.animate(11, 32, 43);
		} else {
			vm._position = Common::Point(1172, 299);
			vm._facing = 5;
			vm.approach(1049, 338, 5);
		}
		break;
	case 5013:
		vm._npcFrame = 129;
		vm.animate(28, 124, 124);
		vm.reply(40, 7);
		vm.say(40, 8);
		vm.animate(28, 124, 121);
		break;
	case 5014:
		vm._position = Common::Point(455, 429);
		vm.animate(45, 0, 0);
		vm.say(41, 3);
		vm.reply(41, 4);
		vm.say(41, 5);
		vm.animate(45, 10, 16);
		vm.approach(120, 500, 7);
		vm.goTo(5021);
		break;
	case 5015:
		vm._position = Common::Point(206, 499);
		vm.say(41, 6);
		vm.reply(41, 7);
		break;
	case 5016:
		vm._position = Common::Point(1150, 393);
		vm.animate(32, 11, 1);
		vm.setPosition(1150, 393, 3);
		if (vm._restoredContent)
			vm.say(18, 1 + vm.randomVariant(vm.flag(kAskedBeacon) ? 3 : 2));
		break;
	}
}

void Scene5010::update(RunawayEngine &vm, uint elapsed) const {
	if (vm._roomTime % 1000 >= elapsed)
		return;
	if (!vm.flag(kFree))
		return;
	if (!vm.randomVariant(5))
		vm._pirateActions.chess = (vm._pirateActions.chess + 1) % 4;
	if (vm.flag(kMetCamille) && !vm.randomVariant(5))
		vm._pirateActions.camille = (vm._pirateActions.camille + 1) % 3;
	if (!vm.randomVariant(5))
		vm._pirateActions.shackles = vm.randomVariant(2);
}

void Scene5010::advance(RunawayEngine &vm) const {
	if (vm._entry == 5014) {
		if (vm._walk.active() && (vm._npcFrame < 17 || (vm._position.x < 336 && vm._npcFrame < 34)))
			++vm._npcFrame;
		return;
	}

	if (vm._animation == 12) {
		vm._parrotFrame = 0;
	} else if (!vm._parrotFrame || vm._parrotFrame == 62 || vm._parrotFrame == 88 || vm._parrotFrame == 140 || vm._parrotFrame == 165) {
		static const byte starts[] = {1, 64, 89, 141, 141, 141};
		vm._parrotFrame = starts[vm.randomVariant(ARRAYSIZE(starts))];
	} else {
		++vm._parrotFrame;
	}

	const bool free = vm.flag(kFree);
	if (!free) {
		if (vm._animation == 29 && vm._animationFrame >= 65)
			vm._seatedFrame = 65;
		if (vm._seatedFrame >= 65 && vm._seatedFrame < 75 && vm._animation == 11)
			++vm._seatedFrame;
		// Brian turns to the guard as he opens the door again.
		if (vm._heldAnimation == 11 && vm._heldFrame == 22 && vm._seatedFrame == 75)
			vm._seatedFrame = 103;
		else if ((vm._animation == 11 || vm._heldAnimation == 11) && vm._seatedFrame >= 103)
			vm._seatedFrame = MIN<uint>(108, vm._seatedFrame + 1);
		else if (vm._animation == 28 || (vm._seatedFrame >= 75 && (vm._animation || vm._speechIndex >= 0 || vm._dialogue || !vm._commands.empty()))) {
			vm._seatedFrame = 75;
			vm._npcHold = 0;
		} else if (vm._seatedFrame == 75) {
			if (!vm._npcHold)
				vm._npcHold = 50 + vm.randomVariant(84);
			if (!--vm._npcHold)
				vm._seatedFrame = vm.randomVariant(2) ? 136 : 206;
		} else if (vm._seatedFrame == 204 || vm._seatedFrame == 237) {
			vm._seatedFrame = 75;
		} else if (vm._seatedFrame > 75) {
			++vm._seatedFrame;
		}
	}

	// Camille has separate writing and turning sequences before and after the escape.
	const uint turn = free ? 106 : 111;
	const uint pose = free ? 113 : 129;
	if (vm._npcTalking) {
		if (vm._npcFrame < turn)
			vm._npcFrame = turn;
		else if (vm._npcFrame < pose)
			++vm._npcFrame;
	} else if (vm._npcFrame >= turn) {
		vm._npcFrame = vm._npcFrame == turn ? 0 : vm._npcFrame - 1;
	} else if (free) {
		if (!vm._npcFrame) {
			if (!vm.randomVariant(40))
				vm._npcFrame = vm.randomVariant(2) ? 1 : 90;
		} else if (vm._npcFrame == 88 || vm._npcFrame == 104) {
			vm._npcFrame = 0;
		} else {
			++vm._npcFrame;
		}
	} else if (vm._npcFrame == 50 && vm.randomVariant(2)) {
		vm._npcFrame = 1;
	} else if (vm._npcFrame == 57) {
		if (!vm.randomVariant(25))
			vm._npcFrame = vm.randomVariant(2) ? 63 : 71;
		else if (!vm.randomVariant(25))
			vm._npcFrame = 58;
	} else if (vm._npcFrame == 62) {
		vm._npcFrame = 57;
	} else if (vm._npcFrame == 66 || vm._npcFrame == 109) {
		vm._npcFrame = 1;
	} else {
		++vm._npcFrame;
	}
	vm._npcBlink = !vm._npcBlink && vm._npcFrame == pose && !vm.randomVariant(25);
	vm._otherNpcBlink = !vm._otherNpcBlink && vm._heldAnimation == 11 && vm._heldFrame == 22 && !vm.randomVariant(25);
}

void Scene5010::adjustCamera(RunawayEngine &vm) const {
	if (!vm.flag(kFree))
		vm._camera = Common::Point(448, 0);
}

void Scene5010::setupActor(const RunawayEngine &, RunawayActor::RenderParams &params, byte light) const {
	static const byte lights[][3] = {
		{100, 100, 100}, {55, 51, 51}, {63, 59, 59}, {71, 66, 66}, {79, 73, 73},
		{85, 79, 79}, {82, 76, 76}, {88, 82, 82}, {85, 79, 79}, {91, 85, 85},
		{88, 82, 82}, {94, 87, 87}, {91, 85, 85}, {97, 90, 90}, {94, 87, 87},
		{100, 93, 93}, {100, 100, 100}
	};
	if (light < ARRAYSIZE(lights))
		memcpy(params.light, lights[light], 3);
}

void Scene5010::draw(RunawayEngine &vm) const {
	const uint anim = vm._animation ? vm._animation : vm._heldAnimation;
	const uint frame = vm._animation ? vm._animationFrame : vm._heldFrame;
	const bool free = vm.flag(kFree);
	const bool talking = vm._speechIndex >= 0;
	const byte mouth = talking ? vm._audio.mouth(vm._system->getMillis() - vm._speechStart) : 0;
	const byte brian = vm._npcSpeaking ? 0 : mouth;
	if (vm.flag(kTookWeight)) vm.drawGraphic(13);
	if (vm.flag(kTookOpener)) vm.drawGraphic(14);
	if (vm.flag(kTookGrog)) vm.drawGraphic(15);
	if (vm.flag(kFlask) == 2) vm.drawGraphic(16);
	vm.drawGraphic(12, anim == 12 ? frame : vm._parrotFrame);
	if (anim != 34) {
		vm.drawGraphic(4, anim == 33 ? frame : 0);
		vm.drawGraphic(5, vm.flag(kDrawersOpen) ? 1 : 0);
	}
	const bool behindDoor = free && vm._position.y < 336 && !anim;
	if (!free) {
		uint pose = vm._seatedFrame;
		if (anim == 29)
			pose = MIN<uint>(65, frame);
		else if (anim == 28)
			pose = frame;
		else if (anim != 30 && (vm._npcTalking || vm._dialogue))
			pose = 124;
		if (pose == 0 || pose == 75 || pose == 91 || pose == 108 || pose == 124)
			pose += brian;
		vm.drawGraphic(28, pose);
		if (!talking && vm._seatedFrame == 75 && !anim && !vm._dialogue && vm._roomTime / 80 % 45 == 44)
			vm.drawGraphic(28, 84);
		if (anim == 29 || (anim == 11 && !vm._seatedFrame))
			vm.drawGraphic(29, anim == 29 && frame ? frame : vm._speechColor == RunawayEngine::kCaptainColor ? mouth : 0);
	} else if (behindDoor) {
		vm.drawActor();
	}
	if (anim == 11 && frame == 22)
		vm.drawTalkingPose(11, 22, vm._speechColor == RunawayEngine::kGuardColor ? mouth : 0, vm._otherNpcBlink);
	else if (anim == 11)
		vm.drawGraphic(11, frame);
	else if (anim == 29)
		vm.drawGraphic(11, frame ? CLIP<int>(37 - (int)frame, 0, 22) : 43);
	else if (anim != 18)
		vm.drawGraphic(11, vm.flag(kDoorOpen) ? 0 : 43);
	if (vm.flag(kLoadedDragon) && anim != 22) vm.drawGraphic(20);
	if (behindDoor)
		vm.drawGraphic(19);
	if (free && !behindDoor) {
		if (anim == 11)
			vm.drawBrian();
		else if (anim == 45 && !frame)
			vm.drawGraphic(45, brian);
		else if (anim == 12 || (anim == 23 && frame == 16))
			vm.drawGraphic(23, 16 + brian);
		else if (anim == 22 && frame == 75)
			vm.drawGraphic(22, 75 + brian);
		else
			vm.drawActor();
	}
	vm.drawGraphic(17, vm.flag(kGlobeAngle));
	const uint camille = vm._speechColor == RunawayEngine::kCamilleColor ? mouth : 0;
	if (vm._entry == 5014)
		vm.drawGraphic(44, anim == 45 ? (frame ? frame : camille) : vm._npcFrame);
	else if (anim == 30)
		vm.drawGraphic(30, frame);
	else if (anim == 28 && frame >= 253)
		vm.drawGraphic(30, frame < 277 ? 129 : 140 + frame - 277);
	else
		vm.drawTalkingPose(free ? 35 : 30, vm._npcFrame, camille, vm._npcBlink);
	if (!vm.flag(kRemovedNail))
		vm.drawGraphic(10);
	if (free) {
		vm.drawGraphic(6);
		vm.drawGraphic(7);
	}
	vm.drawGraphic(8, 0, -vm._camera.x / 2);
	vm.drawGraphic(9, 0, ((free ? 340 : 448) - vm._camera.x) / 2);
}

void Scene5010::animationCues(RunawayEngine &vm, uint first, uint last) const {
	static const AnimationCue cues[] = {
		{18, 13, 37, 1}, {18, 45, 38, 1},
		{22, 49, 128, 1}, {23, 38, 34, 3},
		{24, 2, 31, 1}, {24, 11, 32, 1}, {24, 18, 33, 1},
		{28, 280, 60, 1}, {30, 161, 61, 1},
		{33, 10, 132, 1}, {33, 36, 133, 1},
		{34, 15, 130, 1}, {34, 98, 131, 1}
	};
	vm.playAnimationCues(cues, ARRAYSIZE(cues), first, last);
}

bool Scene5010::turnToSpeak(RunawayEngine &vm) const {
	if (vm._entry != 5014 && vm._commands.front().x == RunawayEngine::kCamilleColor) {
		vm._npcTalking = true;
		return vm._npcFrame == (vm.flag(kFree) ? 113U : 129U);
	}
	return true;
}

int Scene5010::actorHeight(const RunawayEngine &, Common::Point p) const {
	// In the cabin the perspective changes across the width of the deck.
	if (p.x < 569)
		return 344 - (MAX<int>(305, p.x) - 305) * 21 / 264;
	if (p.x < 787)
		return 323 - (p.x - 569) * 40 / 218;
	if (p.x < 1047)
		return 283 - (p.x - 787) * 29 / 260;
	return 254 + (MIN<int>(1341, p.x) - 1047) * 29 / 294;
}

bool Scene5010::canWalkInRoom(const RunawayEngine &vm) const {
	return vm.flag(kFree);
}

const Hotspot *Scene5010::hotspot(const RunawayEngine &vm, byte id) const {
	if (id == 11 && vm.flag(kDoorOpen))
		return &kOpenCabinDoor;
	return RunawayScene::hotspot(vm, id);
}

Common::U32String Scene5010::hotspotName(const RunawayEngine &vm, byte id) const {
	if (id == 1 && vm.flag(kSawBalcony)) return vm._strings.translate("BALCONY");
	if (id == 7 && vm.flag(kDrawersOpen)) return vm._strings.translate("DRAWERS");
	if (id == 12 && vm.flag(kSawSwords)) return vm._strings.translate("KATANAS");
	if (id == 15 && vm.flag(kMetCamille)) return vm._strings.translate("MADEMOISELLE CAMILLE");
	if (id == 16 && vm.flag(kFlask) == 1) return vm._strings.translate(vm.chapterSixItem(kDragonTongue));
	if (id == 17 && vm.flag(kMetParrot)) return vm._strings.translate("FEATHERED FLEABAG");
	if (id == 21 && vm.flag(kSawSword)) return vm._strings.translate("MALANTUNEZ'S SWORD");
	if (id == 22 && vm.flag(kSawVase)) return vm._strings.translate("MING\xc2\xa9 SPITTOON");
	return RunawayScene::hotspotName(vm, id);
}

byte Scene5010::resolveHotspot(const RunawayEngine &vm, byte id) const {
	if (!vm.flag(kFree) && (id == 7 || id == 16 || id == 22))
		return 0;
	if (id == 19 || id == 23)
		return (vm.flag(kFree) ? id == 23 : id == 19) ? 19 : 0;
	if ((id == 4 && vm.flag(kTookGrog)) || (id == 5 && vm.flag(kTookWeight)) ||
			(id == 6 && vm.flag(kTookOpener)) || (id == 18 && vm.flag(kRemovedNail)))
		return 0;
	if (id == 20 && !vm.flag(kLoadedDragon))
		return 11;
	return RunawayScene::resolveHotspot(vm, id);
}

bool Scene5010::canSkipExit(const RunawayEngine &vm, byte id) const {
	return vm.flag(kFree) && ((id == 1 && vm.flag(kLeftCabin)) ||
			(id == 11 && vm.flag(kDoorOpen) && vm.flag(kLeftCabinAfterGuard) && !vm.flag(kLoadedDragon)));
}

const char *Scene5010::actionCaption(const RunawayEngine &vm, byte id, bool use) const {
	if (id == 1 && !use) return vm.flag(kSawBalcony) ? "LOOK AT THE BALCONY" : "LOOK AT THE DOOR";
	if (id == 1 && use && vm.flag(kSawBalcony)) return "GO OUT ONTO THE BALCONY";
	if (id == 7 && vm.flag(kDrawersOpen)) return use ? "CLOSE THE CABINET" : "RUMMAGE THROUGH THE DRAWERS";
	if (id == 7 && !use) return "LOOK AT THE CABINET";
	if (id == 8 && use && vm.flag(kFree)) {
		static const char *const verbs[] = {
			"TAKE THE CHESS BOARD TABLE", "STEAL A CHESS PIECE",
			"PLAY CHESS", "MOVE WHITE PIECES AND CHECKMATE IN THREE MOVES"
		};
		return verbs[vm._pirateActions.chess];
	}
	if (id == 11 && !use && vm.flag(kDoorOpen)) return "CLOSE THE DOOR";
	if (id == 15 && !use && vm.flag(kMetCamille) && vm._pirateActions.camille == 2)
		return "ADMIRE MADEMOISELLE CAMILLE'S SKILL WITH THE QUILL AND INKWELL";
	if (id == 19 && use && vm.flag(kFree))
		return vm._pirateActions.shackles ? "GET SHACKLES" : "SHACKLE UP AGAIN";
	if (id == 22 && use && vm.flag(kSawVase)) return "SPIT COURTEOUSLY INTO THE MING\xc2\xa9 SPITTOON";
	return nullptr;
}

const char *Scene5010::itemCaption(const RunawayEngine &vm, byte id) const {
	if (vm._selected == kLetterOpener) {
		if (id == 15 && vm.flag(kFree)) return "STAB LADY CAMILLE IN THE NECK";
		if (id == 18 && vm.flag(kFoundNail)) return "REMOVE NAIL USING THE MULTI-PURPOSE LETTER-OPENER";
		if (id == 19 && vm.flag(kFree)) return "STAB THE SHACKLES";
	}
	return nullptr;
}

bool Scene5010::performAction(RunawayEngine &vm, uint action) const {
	if (vm.flag(kFree))
		return cabinAction(vm, action);

	// While shackled, Brian has three turns, each ending in a set of talking frames.
	uint first = 0, pose = 0;
	switch (action) {
	case 307: // Look at the bottle of grog.
	case 308: // Take the bottle of grog.
	case 309: // Look at the paperweight.
	case 310: // Take the paperweight.
	case 311: // Look at the dagger.
	case 312: // Take the dagger as a letter opener.
	case 327: // Look at the ethnically inspired swords.
	case 328: // Use the ethnically inspired swords.
		first = 86;
		pose = 91;
		break;
	case 319: // Look at the Japanese armor.
	case 320: // Put on the armor.
	case 321: // Look down the passageway.
	case 322: // Enter the passageway.
	case 323: // Look at the katanas.
	case 324: // Use the katanas.
		first = 103;
		pose = 108;
		break;
	case 317: // Look at the globe.
	case 318: // Spin the globe.
	case 325: // Look at the maps.
	case 326: // Use the maps.
	case 329: // Watch Camille writing.
	case 330: // Talk to Camille.
	case 335: // Look at the nail.
	case 336: // Take the nail.
	case 337: // Pry out the nail with the letter opener.
	case 340: // Give Camille the letter opener or try to stab her.
		first = 121;
		pose = 124;
		break;
	}
	if (pose)
		vm.animate(28, first, pose);
	const bool handled = cabinAction(vm, action);
	// The conversation and the handoff have their own return animations.
	const bool handoff = action == 340 && vm.flag(kMetCamille) && vm.flag(kFoundNail) && !vm.flag(kRemovedNail);
	if (pose && action != 330 && !handoff)
		vm.animate(28, pose, first);
	return handled;
}

byte Scene5010::replyColor(uint row) const {
	return row == 95 ? 22 : RunawayEngine::kCamilleColor;
}

void Scene5010::beginDialogue(RunawayEngine &vm, uint) const {
	vm.enableQuestion(10, !vm.flag(kFree));
	vm.enableQuestion(vm.flag(kAskedCamille) ? 12 : 11);
	vm.enableQuestion(15, vm.flag(kAskedParrot));
	vm.enableQuestion(16, vm.flag(kCamilleStory));
	if (vm.flag(kSawBalcony)) {
		vm.enableQuestion(vm.flag(kAskedShip) && !vm.randomVariant(4) ? 21 : 18);
		vm.enableQuestion(!vm.flag(kAskedParrot) || !vm.randomVariant(4) ? 72 : 73);
	} else {
		vm.enableQuestion(73);
	}
	if (vm.flag(kAskedParrot) && vm.randomVariant(4))
		vm.enableQuestion(74);
	if (vm.flag(kFree) || vm.flag(kAskedParrot)) {
		const byte prompts = vm.flag(kParrotPrompts);
		vm.enableQuestion(!prompts ? 2 : prompts == 2 && vm.randomVariant(2) ? 3 : 4);
	}
}

uint Scene5010::topicRow(const RunawayEngine &vm, const Topic &) const {
	return vm._page == 30 ? 85 : 80;
}

void Scene5010::chooseTopic(RunawayEngine &vm, const Topic &topic) const {
	uint next = topic.next;
	if (vm._page == 30) {
		vm.say(85, topic.question);
		const uint seeds = vm.flag(kFedParrot);
		if (topic.question <= 4 && seeds) {
			vm.reply(95, vm.randomVariant(seeds + 1) ? 20 + vm.randomVariant(seeds) : 30);
		} else if (topic.question <= 6 || (topic.question == 7 && seeds != 3)) {
			const uint answer = vm.randomVariant(seeds ? 17 : 16);
			vm.reply(95, !seeds && answer == 15 ? 16 : answer);
		} else {
			vm.reply(95, topic.answer);
		}
		if (topic.question <= 4 && vm.flag(kParrotPrompts) < 2)
			vm.setFlag(kParrotPrompts, vm.flag(kParrotPrompts) + 1);
		if (next == 255) {
			vm.say(85, 10);
			vm.reply(95, 16);
			vm.say(85, 11);
		}
	} else {
		vm.say(80, topic.question);
		if (topic.question == 18) {
			vm.reply(90, !vm.flag(kGuardGone) ? 18 : vm.flag(kSignedCertificate) ? 20 : 19);
			vm.setFlag(kAskedShip);
		} else if (topic.question == 70) {
			vm.reply(90, vm.flag(kAskedCrew) && vm.randomVariant(5) >= 2 ? 71 : 70);
			vm.setFlag(kAskedCrew);
		} else if (topic.answer != 255) {
			vm.reply(90, topic.answer);
		}
		switch (topic.question) {
		case 11: vm.setFlag(kAskedCamille); break;
		case 12: vm.reply(90, 11); break;
		case 16: vm.say(80, 17); break;
		case 27: vm.say(80, 28); break;
		case 43:
			if (vm.flag(kAskedBeacon))
				next = 12;
			vm.setFlag(kAskedBeacon);
			break;
		case 50: vm.say(80, 51); break;
		case 60: case 63:
			vm.setFlag(kCamilleStory);
			next = 0;
			for (const Topic &choice : vm._topics) {
				if (choice.page == 20 && choice.available)
					next = 20;
			}
			if (!next)
				vm.say(80, 65);
			if (topic.question == 63) {
				vm.say(80, 61);
				vm.reply(90, 61);
				vm.say(80, 62);
				vm.say(80, 64);
				vm.reply(90, 64);
			}
			break;
		case 72: vm.setFlag(kAskedParrot); break;
		}
	}
	vm._page = next;
	if (next != 255)
		vm.converse(255);
	else if (!vm.flag(kFree))
		vm.animate(28, 124, 121);
}

void Scene5010::cancelDialogue(RunawayEngine &vm) const {
	vm.farewell(vm._page == 30 ? 9 : 22);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
