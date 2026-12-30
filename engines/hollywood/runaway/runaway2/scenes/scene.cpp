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

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/debug.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

const Room *findRoom(uint entry, bool demo) {
	if (demo) {
		switch (entry) {
		case 2030: case 2031: return &kScene2030;
		case 2060: case 2061: case 2062: case 2063: return &kDemoShelter;
		case 2070: case 2071: case 2072: return &kDemoOutside;
		case 2080: case 2081: case 2082: return &kScene2080;
		default: return nullptr;
		}
	}
	switch (entry) {
	case 1051: case 1052: return &kScene1050;
	case 1080: case 1081: return &kScene1080;
	case 1091: return &kScene1090;
	case 1101: case 1102: case 1103: case 1104: return &kScene1100;
	case 1111: case 1112: return &kScene1110;
	case 2010: case 2011: case 2012: case 2013: case 2014: return &kScene2010;
	case 2030: case 2031: case 2032: case 2033: return &kScene2030;
	case 2040: case 2041: case 2042: case 2043: case 2044: return &kScene2040;
	case 2049: return &kScene2049;
	case 2050: case 2051: case 2052: return &kScene2050;
	case 2060: case 2061: case 2062: return &kScene2060;
	case 2070: case 2071: case 2072: case 2073: case 2074: case 2075: return &kScene2070;
	case 2080: case 2081: case 2082: case 2083: return &kScene2080;
	case 2090: case 2091: case 2092: return &kScene2090;
	case 2200: return &kScene2200;
	case 3010: return &kScene3010;
	case 3020: case 3021: case 3022: return &kScene3020;
	case 3030: case 3031: case 3032: case 3033: case 3034: case 3035: return &kScene3030;
	case 3040: return &kScene3040;
	case 3050: case 3051: case 3052: case 3053: case 3054: case 3055: case 3056: return &kScene3050;
	case 3060: return &kScene3060;
	case 3065: case 3066: case 3067: return &kScene3065;
	case 3090: case 3091: case 3092: return &kScene3090;
	case 3100: case 3101: case 3102: case 3103: case 3104: case 3105: return &kScene3100;
	case 3110: case 3111: case 3112: return &kScene3110;
	case 3120: case 3121: case 3122: case 3123: return &kScene3120;
	case 3130: return &kScene3130;
	case 3140: case 3141: case 3142: case 3143: return &kScene3140;
	case 3150: case 3151: case 3152: case 3153: case 3154: case 3155: case 3156: case 3157: case 3158: case 3159:
	case 3250: case 3251: return &kScene3150;
	case 3160: case 3161: return &kScene3160;
	case 3170: return &kScene3170;
	case 3180: case 3181: case 3182: return &kScene3180;
	case 3190: case 3191: return &kScene3190;
	case 3200: case 3201: return &kScene3200;
	case 3210: return &kScene3210;
	case 4060: return &kScene4060;
	case 4080: case 4081: case 4082: case 4083: case 4084: case 4085: return &kScene4080;
	case 4090: case 4091: case 4092: case 4093: case 4094: case 4095: case 4096: case 4097: case 4098: case 4099: return &kScene4090;
	case 4100: case 4101: case 4102: return &kScene4100;
	case 4110: case 4111: case 4112: case 4113: case 4114: return &kScene4110;
	case 4120: case 4121: case 4122: case 4123: return &kScene4120;
	case 4130: case 4131: case 4132: return &kScene4130;
	case 4140: case 4141: return &kScene4140;
	case 4150: return &kScene4150;
	case 4161: case 4162: case 4163: case 4164: case 4165: case 4166: case 4167: return &kScene4160;
	case 4170: return &kScene4170;
	case 5010: case 5011: case 5012: case 5013: case 5014: case 5015: case 5016: return &kScene5010;
	case 5020: case 5021: return &kScene5020;
	case 5030: case 5031: case 5032: case 5033: case 5034: case 5035: return &kScene5030;
	case 5040: return &kScene5040;
	case 5050: return &kScene5050;
	case 5070: return &kScene5070;
	case 7010: case 7011: case 7012: return &kScene7010;
	case 7020: case 7021: case 7022: case 7023: case 7024: return &kScene7020;
	case 7030: case 7031: case 7032: case 7033: case 7034: return &kScene7030;
	case 7037: case 7038: case 7039: return &kScene7039;
	case 7040: case 7041: case 7042: case 7043: return &kScene7040;
	case 7050: case 7051: case 7052: return &kScene7050;
	case 7060: case 7061: case 7062: return &kScene7060;
	case 7070: case 7071: return &kScene7070;
	case 7080: case 7081: case 7082: case 7083: case 7084: case 7085: return &kScene7080;
	case 7100: return &kScene7100;
	case 7110: return &kScene7110;
	case 7120: return &kScene7120;
	case 7130: return &kScene7130;
	default: return nullptr;
	}
}

bool RunawayEngine::loadGraphics() {
	struct Bank { byte chunk; RoomGraphic::Format format; };
	const RoomGraphic::Format anim = RoomGraphic::kAnimation, mask = RoomGraphic::kMask, patch = RoomGraphic::kPatch;
	static const Bank jungle[] = {{4, mask}, {5, patch}, {6, patch}, {7, patch}, {8, patch},
		{9, anim}, {11, anim}, {13, mask}, {14, anim}, {18, anim}, {22, anim}, {26, anim}, {28, anim}};
	static const Bank cockpit[] = {{4, anim}, {6, anim}, {8, anim}, {10, anim}, {16, anim}, {20, anim},
		{26, anim}, {30, anim}, {34, anim}, {36, anim}, {38, anim}};
	static const Bank bridge[] = {{4, mask}, {5, patch}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {14, anim}, {20, patch}};
	static const Bank plane[] = {{4, mask}, {5, patch}, {6, anim}, {8, anim}, {18, anim}, {24, patch}, {25, patch}, {28, anim}};
	static const Bank quicksand[] = {{4, mask}, {5, patch}, {6, patch}, {7, patch}, {8, anim}, {10, anim},
		{12, anim}, {14, patch}, {15, mask}, {18, anim}, {26, anim}, {32, patch}, {33, patch}};
	const RoomGraphic::Format packed = RoomGraphic::kPackedAnimation;
	static const Bank house[] = {{4, patch}, {5, mask}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {18, anim}};
	static const Bank arrival[] = {{20, anim}, {22, anim}, {24, anim}, {26, anim}, {28, anim}};
	static const Bank departure[] = {{16, anim}, {30, anim}, {32, anim}, {34, anim}};
	static const Bank tower[] = {{4, patch}, {5, mask}, {7, mask}, {8, mask}, {15, anim},
		{17, anim}, {19, anim}, {21, anim}, {23, anim}, {25, anim}, {27, packed}, {28, packed},
		{29, packed}, {30, packed}, {31, packed}};
	static const Bank roof[] = {{4, mask}, {5, mask}, {6, anim}, {8, anim}, {12, mask}, {13, patch}, {16, patch},
		{17, patch}, {18, patch}, {19, mask}, {20, patch}, {21, patch}};
	static const Bank towerCabin[] = {{6, anim}, {15, mask}, {16, patch}, {17, patch},
		{18, patch}, {19, mask}, {20, anim}, {24, patch}, {25, patch}, {26, mask}, {29, anim}, {31, patch}};
	static const Bank lake[] = {{4, anim}, {6, anim}, {8, anim}, {10, anim}};
	static const Bank ghostTown[] = {{4, anim}, {6, anim}};
	static const Bank river[] = {{4, anim}, {6, mask}, {7, mask}, {8, mask}, {14, anim}, {16, anim}, {20, anim},
		{24, anim}, {33, anim}, {37, anim}, {29, patch}, {30, patch}, {31, patch}, {39, anim}};
	static const Bank shelter[] = {{4, mask}, {5, mask}, {7, anim}, {9, anim}, {12, patch},
		{13, patch}, {14, patch}};
	static const Bank outside[] = {{4, anim}, {6, anim}, {8, anim}, {10, mask}, {11, mask}, {14, anim}, {24, mask},
		{28, mask}, {34, mask}, {39, patch}, {40, patch}, {41, patch}, {42, patch}, {43, mask},
		{48, RoomGraphic::kPackedAnimation}, {49, RoomGraphic::kPackedAnimation}};
	static const Bank truck[] = {{12, anim}, {16, anim}, {18, anim}, {20, anim}, {29, anim}, {31, anim},
		{33, mask}, {44, packed}, {45, packed}, {46, packed},
		{47, packed}, {50, packed}, {51, packed}, {52, packed},
		{53, packed}, {54, packed}, {55, packed}, {56, packed}, {57, packed}};
	static const Bank lookout[] = {{4, patch}, {5, patch}, {6, mask}, {7, mask}, {10, mask}, {11, mask}, {12, mask}, {13, mask},
		{20, anim}, {22, anim}, {24, anim}, {30, anim}, {32, anim}, {34, anim}, {36, anim}, {38, anim},
		{40, RoomGraphic::kPackedAnimation}, {41, RoomGraphic::kPackedAnimation}, {42, RoomGraphic::kPackedAnimation},
		{43, RoomGraphic::kPackedAnimation}, {44, RoomGraphic::kPackedAnimation}, {45, anim},
		{49, RoomGraphic::kPackedAnimation}, {50, RoomGraphic::kPackedAnimation}};
	static const Bank lookoutFull[] = {{8, anim}, {14, mask}, {18, patch}};
	static const Bank flashback[] = {{4, anim}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {14, patch}, {15, patch},
		{16, patch}};
	static const Bank seaLock[] = {{4, patch}, {5, patch}, {6, mask}, {7, mask}, {8, patch}, {9, mask}, {10, packed},
		{11, packed}, {12, RoomGraphic::kGlass}, {13, anim}, {15, anim}, {17, anim}, {19, anim}, {21, anim},
		{23, anim}, {25, anim}, {27, patch}, {28, anim}, {37, anim}, {39, anim}, {41, anim},
		{43, anim}, {45, anim}};
	static const Bank wheelhouse[] = {{4, patch}, {5, patch}, {6, mask}, {7, patch}, {8, anim}, {10, anim}, {12, anim},
		{14, anim}, {16, anim}, {18, anim}, {20, anim}, {22, anim}, {24, anim}, {26, mask},
		{27, patch}, {28, patch}, {29, anim}, {31, anim}};
	static const Bank workshop[] = {{4, patch}, {5, mask}, {6, patch}, {7, anim}, {9, patch}, {10, anim}, {12, anim},
		{14, anim}, {16, anim}, {18, mask}, {19, anim}, {21, anim}, {23, anim}};
	static const Bank deck[] = {{4, mask}, {5, mask}, {6, patch}, {7, anim}, {9, anim}, {11, anim}, {13, patch},
		{14, patch}, {15, patch}, {16, anim}};
	static const Bank hallway[] = {{4, patch}, {5, patch}, {6, mask}, {7, anim}, {9, anim}, {11, anim}, {13, anim},
		{15, anim}, {17, mask}, {18, anim}, {20, anim}, {22, anim}, {24, anim}, {26, patch},
		{27, patch}, {28, anim}, {30, anim}, {32, anim}};
	static const Bank stairwell[] = {{4, mask}, {5, anim}, {7, anim}, {9, anim}, {11, anim}, {13, anim}, {15, anim},
		{17, anim}, {19, anim}, {21, anim}, {23, anim}, {25, anim}, {27, anim}, {29, anim},
		{31, anim}, {33, anim}, {35, anim}, {37, patch}, {38, anim}};
	static const Bank tank[] = {{4, mask}, {5, patch}, {6, patch}, {7, mask}, {8, patch}, {9, patch}, {10, patch},
		{11, packed}, {12, packed}, {13, packed}, {14, packed}, {15, packed}, {16, packed}, {17, patch},
		{18, packed}, {19, packed}, {20, mask}, {21, packed}, {22, packed}, {23, packed}, {24, packed},
		{25, packed}, {26, packed}, {27, packed}, {28, packed}, {29, packed}, {30, packed}, {31, packed},
		{32, packed}, {33, packed}, {34, RoomGraphic::kGlass}, {46, packed}, {47, packed}, {48, packed}, {49, packed},
		{50, packed}, {51, packed}, {52, packed}};
	static const Bank interview[] = {{4, anim}, {6, anim}};
	static const Bank dive[] = {{4, anim}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {14, anim}, {16, anim},
		{18, anim}, {20, anim}};
	static const Bank launch[] = {{4, patch}, {5, patch}, {6, packed}, {7, packed}, {8, packed}, {10, patch}, {11, patch},
		{12, packed}, {13, packed}, {14, packed}, {16, packed}, {17, packed}, {18, packed}, {21, packed}};
	static const Bank cabin[] = {{4, packed}, {5, packed}, {6, mask}, {7, mask}, {8, patch}, {9, patch}, {10, patch},
		{11, packed}, {12, packed}, {13, patch}, {14, patch}, {15, patch}, {16, patch}, {17, packed},
		{18, packed}, {19, mask}, {20, packed}, {21, packed}, {22, packed}, {23, packed}, {24, packed},
		{26, packed}, {27, packed}, {28, packed}, {29, packed}, {30, packed}, {32, packed}, {33, packed},
		{34, packed}, {35, packed}, {44, packed}, {45, packed}};
	static const Bank balcony[] = {{4, mask}, {5, patch}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {14, anim},
		{16, anim}, {18, anim}, {20, anim}, {22, anim}, {24, anim}, {26, anim}, {28, anim},
		{30, anim}, {32, anim}, {34, anim}, {36, anim}, {38, anim}, {40, anim}};
	static const Bank passage[] = {{4, mask}, {5, anim}, {7, anim}, {9, anim}, {11, patch}, {12, anim}, {14, mask},
		{15, anim}, {17, anim}, {19, anim}, {21, anim}, {23, anim}, {25, anim}, {27, anim},
		{29, mask}, {30, anim}, {32, anim}, {34, anim}, {36, anim}, {38, patch}, {39, anim}};
	static const Bank office[] = {{4, anim}, {6, anim}, {8, anim}, {10, mask}, {11, anim}, {13, anim}};
	static const Bank treasure[] = {{4, mask}, {5, packed}, {6, packed}, {7, mask}, {8, packed}, {9, packed}, {10, packed},
		{11, packed}, {13, mask}, {14, packed}, {15, packed}, {16, patch}, {17, mask}, {24, packed},
		{25, packed}};
	static const Bank colonel[] = {{4, mask}, {5, anim}, {7, patch}, {8, anim}};
	static const Bank highway[] = {{4, anim}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {14, anim}, {16, anim},
		{18, anim}, {20, anim}, {22, anim}, {24, anim}, {26, anim}, {28, anim}, {30, anim},
		{32, anim}, {34, anim}, {36, anim}, {38, anim}, {40, anim}, {42, anim}, {44, anim},
		{46, patch}, {47, mask}, {48, patch}, {49, anim}, {51, anim}};
	static const Bank beachBar[] = {{4, anim}, {6, anim}, {8, anim}, {10, patch}, {11, patch}, {12, anim}, {14, anim},
		{16, anim}, {18, anim}, {20, anim}, {22, anim}, {24, anim}, {26, anim}, {28, anim}};
	static const Bank monkShack[] = {{4, mask}, {5, anim}, {7, anim}, {9, anim}, {11, anim}, {13, anim}, {15, anim},
		{17, patch}, {18, anim}, {20, anim}, {22, anim}, {24, anim}};
	static const Bank beachHummer[] = {{4, mask}, {5, anim}, {7, anim}, {9, anim}, {11, anim}, {13, anim}, {15, anim}, {17, anim},
		{19, anim}, {21, anim}, {23, anim}};
	static const Bank professor[] = {{5, anim}, {25, anim}, {27, anim}};
	static const Bank bronco[] = {{4, mask}, {5, anim}, {7, patch}, {8, patch}, {9, anim}, {11, patch}, {12, anim}, {14, anim},
		{16, anim}, {18, anim}, {20, anim}, {22, anim}, {24, anim}, {26, anim}, {28, anim}, {30, anim},
		{32, anim}, {34, mask}, {35, mask}};
	static const Bank photoStand[] = {{4, anim}, {6, anim}, {8, anim}, {10, patch}, {14, patch}, {15, anim}, {17, anim},
		{19, anim}, {21, anim}, {23, anim}, {25, anim}, {27, anim}, {29, anim}, {31, anim}, {33, anim}};
	static const Bank basement[] = {{4, mask}, {5, mask}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {14, anim}, {16, anim},
		{18, anim}, {20, anim}, {22, patch}, {23, patch}, {24, patch}, {25, patch}, {26, patch}, {27, patch},
		{28, patch}, {29, patch}, {30, patch}, {31, patch}, {32, mask}, {33, anim}, {35, anim}};
	static const Bank motorboat[] = {{4, mask}, {5, mask}, {6, anim}, {8, anim}, {10, anim}, {12, patch}};
	static const Bank basementDoors[] = {{4, mask}, {5, anim}, {7, anim}, {9, anim}, {11, anim}, {13, anim}, {15, anim}, {17, anim},
		{19, mask}, {20, anim}, {22, anim}, {24, anim}, {26, anim}};
	static const Bank surferCove[] = {{4, patch}, {5, anim}, {7, anim}, {9, anim}, {11, anim}, {13, anim}, {15, anim},
		{17, mask}, {18, mask}, {19, patch}, {20, patch}, {21, anim}, {23, patch}, {24, anim},
		{26, mask}, {27, patch}, {28, patch}};
	static const Bank surferTalk[] = {{3, patch}, {4, patch}, {5, anim}, {7, anim}};
	static const Bank beach[] = {{4, patch}, {5, mask}, {6, mask}, {7, mask}, {8, mask}, {9, mask}, {10, anim},
		{12, mask}, {13, mask}, {14, anim}, {16, mask}, {17, patch}, {18, patch}, {19, patch},
		{20, patch}, {21, patch}, {22, patch}, {23, anim}};
	static const Bank islandMap[] = {{3, patch}, {4, patch}};
	static const Bank breakers[] = {{3, anim}, {5, anim}, {7, anim}, {9, anim}, {11, anim}, {13, anim}, {15, anim}};
	static const Bank ritualHut[] = {{4, patch}, {5, patch}, {6, anim}, {8, anim}, {10, anim}, {12, patch}, {13, anim},
		{15, anim}, {17, anim}};
	static const Bank militaryCamp[] = {{4, mask}, {5, mask}, {6, anim}, {8, anim}, {10, anim}, {12, anim}};
	static const Bank graves[] = {{4, patch}, {5, patch}, {6, patch}, {7, mask}, {8, mask}, {9, mask}, {10, mask},
		{11, patch}, {12, patch}, {13, patch}, {14, patch}, {15, anim}, {17, anim}, {19, anim}, {21, anim},
		{23, mask}, {24, patch}};
	static const Bank koala[] = {{4, anim}, {6, anim}};
	static const Bank coliseum[] = {{3, anim}, {5, anim}, {7, anim}, {9, anim}, {11, anim}, {13, anim}, {15, anim},
		{17, patch}, {18, patch}, {19, anim}, {21, anim}, {23, anim}, {25, anim}, {27, anim},
		{29, anim}, {31, anim}, {33, patch}, {34, patch}, {35, anim}, {37, anim}};
	static const Bank temple[] = {{4, patch}, {5, mask}, {6, mask}, {7, mask}, {8, mask}, {9, mask}, {10, mask},
		{11, patch}, {12, anim}, {14, anim}, {16, anim}, {18, anim}, {20, anim}, {22, mask},
		{23, patch}, {24, anim}, {26, anim}, {28, anim}, {30, anim}, {32, anim}, {34, anim},
		{36, anim}, {38, anim}, {40, anim}, {42, anim}, {44, anim}, {46, anim}, {48, anim}};
	static const Bank hummers[] = {{4, patch}, {5, patch}, {6, patch}, {7, anim}, {9, anim}, {11, anim}};
	static const Bank oConnor[] = {{3, anim}, {5, anim}, {7, anim}};
	static const Bank statueHead[] = {{4, mask}, {5, anim}, {7, anim}, {9, anim}};
	static const Bank crypt[] = {{4, mask}, {5, mask}, {6, mask}, {7, mask}, {8, mask}, {9, anim}};
	static const Bank ballRoom[] = {{10, mask}, {11, anim}, {13, anim}, {15, anim}, {17, anim}, {19, anim}, {21, anim},
		{23, anim}, {25, anim}, {27, anim}, {29, anim}, {31, anim}};
	static const Bank statueMouth[] = {{4, patch}, {5, patch}, {6, patch}, {7, patch}, {8, patch}, {9, mask}, {10, mask},
		{11, mask}, {12, patch}, {13, anim}, {15, anim}, {17, anim}, {19, anim}, {21, anim},
		{23, anim}, {25, anim}, {27, mask}, {28, anim}};
	static const Bank opening[] = {{4, anim}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {14, anim}, {16, anim}};
	static const Bank templeArrival[] = {{4, mask}, {5, anim}, {7, patch}, {8, anim}, {10, anim}, {12, anim}, {14, anim}};
	static const Bank monitor[] = {{4, anim}, {6, anim}, {8, anim}, {10, anim}, {12, anim}};
	static const Bank cove[] = {{3, anim}, {5, anim}, {7, anim}, {9, anim}, {11, anim}, {13, anim}, {15, anim},
		{17, anim}, {19, anim}, {21, anim}};
	static const Bank escape[] = {{4, anim}, {6, anim}};
	_graphics.clear();
	_graphics.resize(_room->chunkCount);
	const Bank *banks;
	uint count;
	switch (_room->id) {
	case kJungle: banks = jungle; count = ARRAYSIZE(jungle); break;
	case kCockpit: banks = cockpit; count = ARRAYSIZE(cockpit); break;
	case kBridge: banks = bridge; count = ARRAYSIZE(bridge); break;
	case kPlane: banks = plane; count = ARRAYSIZE(plane); break;
	case kQuicksand: banks = quicksand; count = ARRAYSIZE(quicksand); break;
	case kSimonsHouse: banks = house; count = ARRAYSIZE(house); break;
	case kTower: banks = tower; count = ARRAYSIZE(tower); break;
	case kTowerRoof: banks = roof; count = ARRAYSIZE(roof); break;
	case kTowerCabin: banks = towerCabin; count = ARRAYSIZE(towerCabin); break;
	case kLake: banks = lake; count = ARRAYSIZE(lake); break;
	case kGhostTown: banks = ghostTown; count = ARRAYSIZE(ghostTown); break;
	case kRiver: banks = river; count = ARRAYSIZE(river); break;
	case kShelter: banks = shelter; count = ARRAYSIZE(shelter); break;
	case kOutside: banks = outside; count = ARRAYSIZE(outside); break;
	case kFlashback: banks = flashback; count = ARRAYSIZE(flashback); break;
	case kSeaLock: banks = seaLock; count = ARRAYSIZE(seaLock); break;
	case kWheelhouse: banks = wheelhouse; count = ARRAYSIZE(wheelhouse); break;
	case kWorkshop: banks = workshop; count = ARRAYSIZE(workshop); break;
	case kDeck: banks = deck; count = ARRAYSIZE(deck); break;
	case kHallway: banks = hallway; count = ARRAYSIZE(hallway); break;
	case kStairwell: banks = stairwell; count = ARRAYSIZE(stairwell); break;
	case kTank: banks = tank; count = ARRAYSIZE(tank); break;
	case kInterview: banks = interview; count = ARRAYSIZE(interview); break;
	case kDive: banks = dive; count = ARRAYSIZE(dive); break;
	case kLaunch: banks = launch; count = ARRAYSIZE(launch); break;
	case kCabin: banks = cabin; count = ARRAYSIZE(cabin); break;
	case kBalcony: banks = balcony; count = ARRAYSIZE(balcony); break;
	case kPassage: banks = passage; count = ARRAYSIZE(passage); break;
	case kOffice: banks = office; count = ARRAYSIZE(office); break;
	case kTreasure: banks = treasure; count = ARRAYSIZE(treasure); break;
	case kColonel: banks = colonel; count = ARRAYSIZE(colonel); break;
	case kHighway: banks = highway; count = ARRAYSIZE(highway); break;
	case kBeachBar: banks = beachBar; count = ARRAYSIZE(beachBar); break;
	case kMonkShack: banks = monkShack; count = ARRAYSIZE(monkShack); break;
	case kBeachHummer:
		banks = _entry == 3092 ? professor : beachHummer;
		count = _entry == 3092 ? ARRAYSIZE(professor) : ARRAYSIZE(beachHummer);
		break;
	case kBronco: banks = bronco; count = ARRAYSIZE(bronco); break;
	case kPhotoStand: banks = photoStand; count = ARRAYSIZE(photoStand); break;
	case kBasement: banks = basement; count = ARRAYSIZE(basement); break;
	case kMotorboat: banks = motorboat; count = ARRAYSIZE(motorboat); break;
	case kBasementDoors: banks = basementDoors; count = ARRAYSIZE(basementDoors); break;
	case kSurferCove: banks = surferCove; count = ARRAYSIZE(surferCove); break;
	case kKnifeTalk: case kKaiTalk: banks = surferTalk; count = ARRAYSIZE(surferTalk); break;
	case kBeach: banks = beach; count = ARRAYSIZE(beach); break;
	case kIslandMap: banks = islandMap; count = ARRAYSIZE(islandMap); break;
	case kBreakers: banks = breakers; count = ARRAYSIZE(breakers); break;
	case kRitualHut: banks = ritualHut; count = ARRAYSIZE(ritualHut); break;
	case kMilitaryCamp: banks = militaryCamp; count = ARRAYSIZE(militaryCamp); break;
	case kGraves: banks = graves; count = ARRAYSIZE(graves); break;
	case kKoala: banks = koala; count = ARRAYSIZE(koala); break;
	case kColiseum: banks = coliseum; count = ARRAYSIZE(coliseum); break;
	case kTemple: banks = temple; count = ARRAYSIZE(temple); break;
	case kHummers: banks = hummers; count = ARRAYSIZE(hummers); break;
	case kOConnor: banks = oConnor; count = ARRAYSIZE(oConnor); break;
	case kStatueHead: banks = statueHead; count = ARRAYSIZE(statueHead); break;
	case kCrypt: banks = crypt; count = ARRAYSIZE(crypt); break;
	case kBallRoom: banks = ballRoom; count = ARRAYSIZE(ballRoom); break;
	case kStatueMouth: banks = statueMouth; count = ARRAYSIZE(statueMouth); break;
	case kOpening: banks = opening; count = ARRAYSIZE(opening); break;
	case kArrival: banks = templeArrival; count = ARRAYSIZE(templeArrival); break;
	case kMonitor: banks = monitor; count = ARRAYSIZE(monitor); break;
	case kCove: banks = cove; count = ARRAYSIZE(cove); break;
	case kEscape: banks = escape; count = ARRAYSIZE(escape); break;
	case kGlobe: return loadGlobeFrames();
	case kLookout: banks = lookout; count = ARRAYSIZE(lookout); break;
	default: return false;
	}
	auto loadBanks = [&](const Bank *list, uint size) {
		for (uint i = 0; i < size; ++i) {
			const Bank &bank = list[i];
			if (!_graphics[bank.chunk].load(_archive, bank.chunk, bank.format))
				return false;
		}
		return true;
	};
	if (!loadBanks(banks, count))
		return false;
	if (_entry == 2010)
		return loadBanks(arrival, ARRAYSIZE(arrival));
	if (_entry == 2014)
		return loadBanks(departure, ARRAYSIZE(departure));
	if (_room->id == kOutside) {
		// The mask behind the pickup reads the moose from the background.
		if (flag(kCutHead))
			_graphics[39].draw(_background, Common::Point());
		return _demo ? _graphics[38].load(_archive, 38, patch) : loadBanks(truck, ARRAYSIZE(truck));
	}
	if (_room->id == kShelter)
		return _graphics[15].load(_archive, 15, _demo ? patch : packed) &&
			(_demo || _graphics[11].load(_archive, 11, patch));
	if (_room->id == kLookout && !_demo) {
		if (!loadBanks(lookoutFull, ARRAYSIZE(lookoutFull)))
			return false;
		// The foreground mask reads back the plant from the room background.
		if (flag(kTookLeaf))
			_graphics[18].draw(_background, Common::Point());
	}
	return true;
}

uint RunawayEngine::backgroundChunk() const {
	if (_room->id == kBallRoom)
		return flag(kCubeOpen) ? (flag(kPlacedMarbles) ? 9 : 4) : (flag(kPlacedMarbles) ? 8 : 0);
	if (_room->id == kTreasure && flag(kLootedHold))
		return 12;
	if (_room->id != kTank)
		return 0;
	if (flag(kNeedMagnets))
		return flag(kHatchesOpen) ? 42 : 41;
	if (flag(kHatchesOpen))
		return 38;
	if (flag(kCleaning))
		return 40;
	return flag(kTankDrained) ? 39 : 0;
}

bool RunawayEngine::loadWalkMap(ChunkArchive &source, uint maskChunk) {
	if (!loadRunawayMask(source, _room->width, _room->height, _mask, _maps, maskChunk))
		return false;
	if ((_room->id == kPhotoStand && maskChunk == 12) || _room->id == kBreakers || _room->id == kIslandMap ||
		_room->id == kKnifeTalk || _room->id == kKaiTalk ||
		_room->id == kGlobe || _room->id == kColiseum || _room->id == kOConnor || _room->id == kCove)
		_routes.clear();
	else if (!source.readVariableChunk(maskChunk + 2, _routes) || _routes.size() != 51 * 51 * (80 + 49))
		return false;
	return true;
}

bool RunawayEngine::loadBackground(uint chunk) {
	Common::Array<byte> pixels;
	_backgroundChunk = chunk;
	const bool closeup = (_room->id == kCabin && chunk == 31) || (_room->id == kLaunch && chunk == 20);
	const uint width = closeup ? (uint)kRunawayScreenWidth : _room->width;
	return _archive.readVariableChunk(chunk, pixels) && decodeRunawaySurface(pixels, width, _room->height, _background);
}

bool RunawayEngine::loadRoom(uint entry, bool restore) {
	const int previousGroup = _room ? _room->id / 1000 : 0;
	_room = findRoom(entry, _demo);
	if (!_room)
		return false;
	_entry = entry;
	const bool newChapter = previousGroup != _room->id / 1000;
	const byte chapter = chapterNumber();
	if (!restore && newChapter) {
		_items.clear();
		_roomTimer = 0;
		memset(_flags, 0, sizeof(_flags));
		if (chapter == 2) {
			give(kLittleDemon);
		} else if (chapter == 4) {
			give(kPhone);
			give(kWallet);
		}
	}
#ifdef USE_BINK
	_gloveSound.stop();
	_gloveMovie.reset();
	_gloveFrame = nullptr;
#endif
	if (!_demo && newChapter) {
		_itemZoom = RoomGraphic();
		_portraitIdleBank = 0;
		_outfit = -1;
		if (!loadUI())
			return false;
	}
	const char group = _demo ? 'W' : chapterData().group;
	const bool surfer = _room->id == kKnifeTalk || _room->id == kKaiTalk;
	const char *suffix = entry == 2049 ? "A" : _room->id == kOConnor || _room->id == kKnifeTalk ? "B" : _room->id == kKaiTalk ? "C" : "";
	const Common::Path path(Common::String::format("RESOURCE.%c%02u%s", group, surfer ? 5 : (_room->id % 1000) / 10, suffix));
	if (!_archive.open(path, _room->chunkCount, true) || !loadBackground(backgroundChunk()) || !loadGraphics())
		return false;

	// The game replaces two room maps with the ones from RESOURCE.001.
	// In particular, RESOURCE.D10 is missing the magnets on Saturn's desk.
	ChunkArchive maps;
	ChunkArchive *source = &_archive;
	uint maskChunk = 1;
	if (_room->id == kSeaLock || _room->id == kWorkshop) {
		if (!maps.open("RESOURCE.001", 14, true))
			return false;
		source = &maps;
		maskChunk = _room->id == kSeaLock ? 8 : 11;
	} else if (_room->id == kTank && flag(kNeedMagnets)) {
		// The ladder has been removed.
		maskChunk = 43;
	}
	if (_room->id == kBallRoom && flag(kCubeOpen))
		maskChunk = 5;
	if (_room->id == kPhotoStand && flag(kBehindPanel))
		maskChunk = 12;
	if (!loadWalkMap(*source, maskChunk))
		return false;
	_smallPassageMask.clear();
	_coliseumMask.clear();
	if (_room->id == kPassage)
		loadPassageMap();
	if (_room->id == kTemple)
		setTempleLevel(restore ? flag(kUpperPlatform) != 0 : entry == 7023);
	if (entry == 2062) {
		if (!_demo && !_graphics[20].load(_archive, 20, RoomGraphic::kAnimation))
			return false;
		const byte banks[] = {16, 18, 22, 24};
		for (uint chunk : banks) {
			if (!_graphics[chunk].load(_archive, chunk, RoomGraphic::kAnimation))
				return false;
		}
	}
	if (_room->id != kCockpit && _room->id != kGlobe && _room->id != kColiseum &&
		_room->id != kIslandMap && _room->id != kBreakers && _room->id != kKaiTalk) {
		int outfit = _room->id == kPlane || _room->id == kCabin ? 0 : _room->id == kShelter ? 303 : 101;
		if (_room->id == kSurferCove || _room->id == kKnifeTalk || _room->id == kMilitaryCamp || _room->id == kKoala)
			outfit = 0;
		if (chapterThree()) {
			if (_room->id == kTemple || _room->id == kCove)
				outfit = 0;
			else if (_room->id == kBallRoom)
				outfit = 303;
			else if (_room->id == kStatueMouth || _room->id == kOpening)
				outfit = 202;
		}
		if (_outfit != outfit && !_actor.loadTurtle(chapterThree() ? 3 : chapterFour() ? 2 : chapterSix() ? 5 : chapterFive() ? 4 : 1, outfit))
			return false;
		_outfit = outfit;
	}
	if (_room->id == kTreasure && !restore)
		setFlag(kGallery);
	if (_room->id == kQuicksand) {
		memcpy(_quicksandZones, _maps.data(), sizeof(_quicksandZones));
		setQuicksandLevel(restore ? flag(kUpperLevel) != 0 : entry == 1112);
	}
	if (_room->id == kTank && !restore)
		setFlag(kUpperWalkway, entry == 4140);
	_footprints.clear();
	_cameraLocked = false;
	if (_room->id == kBridge)
		advanceBridge(true);
	_panDuration = _commandDelay = _roomTime = _roomAnimTick = _npcHold = _overlay = _overlayFrame = _riverFrame = _splashFrame = 0;
	_npcFrame = _room->id == kRiver && flag(kMadeHole) ? 61 : 0;
	_npcBlink = _otherNpcBlink = false;
	if (_room->id == kSurferCove && !flag(kKnifeRiding))
		_npcFrame = 246;
	else if (_room->id == kBronco)
		_npcFrame = flag(kKnifeRiding) ? 1 : flag(kBroncoFixed) ? 92 : 0;
	else if (_room->id == kHighway) {
		_npcFrame = entry == 3020 ? 54 : 33;
		_trafficFrame[0] = _trafficFrame[1] = _turretFrame = 0;
		_feltonFrame = entry == 3020 ? 54 : 53;
		_feltonPaused = false;
		_flagFrames[0] = 2;
		_flagFrames[1] = _flagFrames[2] = _gunFrames[0] = _gunFrames[1] = 0;
	} else if (_room->id == kMonkShack) {
		_npcFrame = flag(kBroncoFixed) ? 8 : 9;
		_overlayFrame = 1;
	} else if (_room->id == kBeachBar) {
		_npcFrame = entry == 3033 ? 651 : entry == 3032 || entry == 3034 ? 190 : 0;
		_npcHold = flag(kLostAolani) ? 0 : 1;
		_barPhoto = 0;
		_barLoops = 0;
	}
	_yachtVerb = 0;
	_roomFadeDuration = 0;
	_roomFadeIn = true;
	if (_room->id == kHallway && !restore)
		setFlag(kSuitVerb, randomVariant(3));
	if (_room->id == kSeaLock) {
		_nextFilmLine = 0;
		_npcFrame = 81;
		_overlayFrame = 62;
	}
	if (_room->id == kWorkshop && flag(kCleaning))
		_npcFrame = 220;
	if (_room->id == kStairwell) {
		_npcFrame = 49;
		_seatedFrame = 0;
	} else {
		_seatedFrame = entry == 5010 && !restore ? 0 : 75;
	}
	_parrotFrame = 0;
	if (chapter == 6 && (newChapter || restore))
		_pirateActions = PirateActions();
	if (_room->id == kBalcony)
		initBalconyAnimations();
	_offerGrog = _room->id == kOffice && randomVariant(2);
	_doorDirection = 0;
	if (_room->id == kHummers) {
		_radioLine = 0;
		_npcFrame = 17;
		_templeActions.crates = randomVariant(3);
	}
	if (_room->id == kCrypt)
		_templeActions.symbols = flag(kReadSymbols) ? randomVariant(3) : 0;
	if (_room->id == kBallRoom && !flag(kTriedSlot))
		_templeActions.slot = 0;
	if (_room->id == kColiseum) {
		memset(_coliseumActors, 0, sizeof(_coliseumActors));
		memset(_spiders, 0, sizeof(_spiders));
		_soldierPause = _tarantulaReply = 0;
		_npcFrame = 191;
	}
	if (_room->id == kBallRoom && (restore || entry != 7062))
		_overlayFrame = 39;
	if (_room->id == kTemple) {
		_templeActions.table = 2 + randomVariant(2);
		_templeActions.boxes = 1 + randomVariant(2);
		_npcFrame = 48;
		_npcHold = 5;
	}
	_npcDirection = 1;
	_npcTalking = _endingCloseup = _bodyIdle = false;
	_idleHead.reset(0);
	_headMovement = RunawayHeadMovement();
	_idleBody.reset(0);
	_animation = _heldAnimation = 0;
	_hovered = _pendingAction = _selected = 0;
	_exitHotspot = 0;
	_inventory = _alternate = _dialogue = false;
	_shownItem = _zoomDirection = _portraitFrame = _portraitPose = _portraitDirection = 0;
	_portraitTick = _portraitRest = _portraitBlink = _portraitIdleStart = 0;
	_walk.clear();
	_walkInBackground = false;
	_topicIndices.clear();
	_audio.stopSpeech();
	_speechIndex = -1;
	_subtitle.clear();
	stopBackgroundDialogue();
	_audio.setRoom(chapter, *_room, entry, restore);
	if (((entry != 2061 || !_demo) && entry != 1103 && entry != 3020) || restore)
		_audio.roomSound();
	if (_room->id == kBeach)
		initBeach();
	if (_room->id == kTowerRoof)
		updateTowerRoofBackground();
	if (_room->id == kBronco && (flag(kKnifeRiding) || flag(kJoshuaHelping)))
		_audio.playMusic(flag(kKnifeRiding) ? 13 : 20);
	if (!restore)
		enter(entry);
	updateListener();
	unlockChapter(chapter);
	debugC(1, kDebugScene, "Runaway 2: entered scene %u", entry);
	return true;
}

void RunawayEngine::enter(uint entry) {
	// Some entrances start partway through Brian's stride.
	byte frame = 0;
	if (entry == 7071)
		frame = 1;
	else if (entry == 3031)
		frame = 2;
	else if (entry == 7031)
		frame = 6;
	else if (entry == 3030 || entry == 7021 || entry == 7051 || entry == 7052 || entry == 7061 ||
			(_room->id == kLookout && entry != 2080) ||
			(_room->id == kBeach && (entry != 3150 || !flag(kVisitedBeach))))
		frame = 4;
	if (chapterTwo())
		enterChapterTwo(entry);
	else if (chapterThree())
		enterChapterThree(entry);
	else if (chapterSix())
		enterChapterSix(entry);
	else if (chapterFive())
		enterChapterFive(entry);
	else if (chapterFour())
		enterChapterFour(entry);
	else
		enterChapterOne(entry);
	if (!_walk.active())
		_walk.reset(_position, frame);
	updateCamera();
}

void RunawayEngine::updateCamera() {
	if (_cameraLocked)
		return;
	if (_room->id == kCabin && !flag(kFree)) {
		_camera = Common::Point(448, 0);
		return;
	}
	const auto &limits = _room->cameraLimits;
	// Follow the original scroll ranges. Centering Brian on the last grave
	// would put the foreground vine across the metal detector animation.
	if (_room->id == kGraves) {
		_camera = Common::Point(CLIP<int>(_position.x - 300, 0, 1252) * limits.right / 1252, 0);
		return;
	}
	if (_room->id == kRitualHut) {
		_camera = Common::Point(0, CLIP<int>(_position.y - 464, 0, 176) * limits.bottom / 176);
		return;
	}
	if (_room->id == kHummers) {
		_camera = Common::Point(CLIP<int>(_position.x - 440, 0, 480) * limits.right / 480, 0);
		return;
	}
	if (_room->id == kStatueMouth) {
		_camera = Common::Point(CLIP<int>(_position.x - 200, 0, 1164) * limits.right / 1164, 0);
		return;
	}
	_camera.x = CLIP<int>(_position.x - 512, limits.left, limits.right);
	if (_room->id == kTemple) {
		_camera.x = CLIP<int>(_position.x - 380, 0, 630) * limits.right / 630;
		_camera.y = flag(kUpperPlatform) ? CLIP<int>(_position.y - 542, 0, 128) * 115 / 128 : limits.bottom;
	} else if (_room->id == kColiseum)
		_camera.y = 272;
	else if (_room->id == kQuicksand)
		_camera.y = flag(kUpperLevel) ? 0 : 400;
	else if (_room->id == kBalcony || _room->id == kTower)
		_camera.y = limits.bottom;
	else
		_camera.y = CLIP<int>(_position.y - (_room->id == kBronco && flag(kKnifeRiding) ? 580 : 400), limits.top, limits.bottom);
}

int RunawayEngine::viewY() const {
	if (_room->id != kColiseum)
		return _camera.y;

	// Each frame of the opening covers a specific view. Reproduce the original
	// scroll table (0, 5, 11, 16, ..., 271) while keeping the pan continuous.
	const uint frame = coliseumFrame();
	return frame ? (frame * _room->cameraLimits.bottom - 1) / 48 : 0;
}

byte RunawayEngine::walkZone(Common::Point p) const {
	// A step keeps its zone even where the route crosses a gap in the floor mask.
	if (p == _position && _walk.zone())
		return _walk.zone();
	const int x = CLIP<int>(p.x, 0, _room->width - 1);
	const int y = CLIP<int>(p.y, 0, _room->height - 1);
	return _maps[_mask[y * _room->width + x]];
}

static int beachHeight(int y, byte zone) {
	if (zone > 24)
		return (y + 112) / 17;
	if (y > 415)
		return MIN(45, 31 + (y - 415) * 14 / 85);
	if (y > 345)
		return 21 + (y - 345) / 7;
	return y > 295 ? 15 + (y - 295) * 3 / 25 : (y - 20) * 3 / 55;
}

int RunawayEngine::actorHeight(Common::Point p) const {
	switch (_room->id) {
	case kColonel:
		return 265 + (p.y - 370) * 150 / 130;
	case kHighway:
		return p.y > 432 ? 150 + (p.y - 433) * 60 / 143 : 149 + (p.y - 432) * 50 / 53;
	case kBeachBar:
		return p.y < 553 ? 415 + (p.y - 510) * 40 / 43 : 455;
	case kMonkShack:
		return (p.y > 420 ? 335 + (p.y - 420) * 35 / 90 : 125 + p.y / 2) + (p.x - 850) * 4 / 70;
	case kSurferCove:
		return p.y < 450 ? 200 + (p.y - 427) * 15 / 23 : 215 + (p.y - 450) * 3 / 10;
	case kBeachHummer:
		return p.y < 490 ? 335 + (p.y - 490) * 96 / 65 : 335 + (p.y - 490) * 3 / 10;
	case kBronco:
		if (p.x > 494 && p.y > 885)
			return 242 + (p.y - 886) * 79 / 167;
		if (p.x > 339 && p.y < 887)
			return 242 + (p.y - 886) * 58 / 37;
		if (p.x < 341 && p.y < 894)
			return 205 + (p.y - 894) * 26 / 27;
		return MIN(455, 205 + (p.y - 895) * 4 / 7);
	case kPhotoStand:
		return p.y > 510 ? 410 + (p.y - 510) * 45 / 190 : 410 + (p.y - 510) * 95 / 150;
	case kBasement:
		return MIN(400, 204 + (p.y - 332) * 98 / 117);
	case kMotorboat:
		return 160 + (p.y - 350) * 14 / 55;
	case kBasementDoors:
		return MIN(455, 315 + (p.y - 447) * 140 / 133);
	case kKnifeTalk:
		return 365;
	case kBeach:
		return beachHeight(p.y, walkZone(p));
	case kMilitaryCamp:
		return MIN(455, p.y > 438 ? 350 + (p.x - 228) * 15 / 146 : 350 + (p.y - 439) * 6 / 11);
	case kRitualHut:
		return 230 + (p.y - 434) * 14 / 53 - (p.x - 850) * 3 / 500;
	case kGraves:
		if (p.y <= 400 && p.x > 650)
			return 145 + (p.y - 400) * 35 / 13;
		return 145 + (p.y - 400) * 255 / 199;
	case kKoala:
		return 375 + (p.y - 469) * 40 / 49;
	case kPlane:
		if (p.x > 729 || p.y >= 556)
			return 455;
		if (p.y < 445)
			return 405 + (p.y - 445) * 170 / 145;
		return 405 + (p.y - 445) * 50 / 111;
	case kJungle:
		return p.y > 408 ? 111 + (p.y - 408) * 59 / 64 : 111 + (p.y - 408) * 36 / 83;
	case kQuicksand: return 200;
	case kBridge: return 270;
	case kTemple:
		if (flag(kUpperPlatform))
			return (int)(546.77f - 0.715f * p.y);
		return (int)(1.34615386f * p.y - 1010.38464f) - MAX(0, 460 - p.x) / 10;
	case kHummers:
		return p.y < 430 ? 95 + (p.y - 335) * 31 / 95 : 126 + (p.y - 430) * 279 / 270;
	case kOConnor: return 270 + (p.y - 440) * 75 / 110;
	case kStatueHead: return 88;
	case kCrypt:
		if (p.x > 750 && p.y < 398)
			return 165 + (p.y - 351) * 48 / 47;
		if (p.y < 361)
			return 72 + (p.y - 305) * 83 / 56;
		if (p.y < 387)
			return 155 + (p.y - 361) * 45 / 26;
		return 200 + (p.y - 387) * 255 / 213;
	case kBallRoom: return 283 + (p.y - 504) * 47 / 91;
	case kStatueMouth: return 315 - (p.x - 381) * 140 / 1060;
	case kArrival: return 265 + (p.y - 370) * 150 / 130;
	case kMonitor: return MIN(455, 415 + (p.y - 510) * 40 / 43);
	case kSimonsHouse: return 317 + (p.y - 519) * 28 / 81;
	case kTower: return 260 + (p.y - 779) * 40 / 84;
	case kTowerRoof: return MIN(265, 195 + (p.x - 300) * 70 / 171);
	case kTowerCabin: return MIN(455, 340 + (p.y - 470) * 115 / 110);
	case kSeaLock:
		if (p.y < 266)
			return 62 + (p.y - 180) * 103 / 85;
		if (p.y < 366)
			return 165 + (p.y - 265) * 85 / 100;
		if (p.y < 449)
			return 250 + (p.y - 365) * 100 / 83;
		return 350 + (p.y - 448) * 105 / 151;
	case kWheelhouse: return MIN(455, (int)(1.1147541f * p.y - 0.08852459f * p.x - 69.983604f));
	case kWorkshop:
		return MIN(455, 431 + (p.y > 504 ? (p.y - 504) * 12 / 35 : (p.y - 504) * 176 / 111) + MIN(0, p.x - 806) / 9);
	case kDeck: return MIN(455, (int)(0.9583333f * p.y + 0.12878788f * p.x - 95.34091f));
	case kHallway: return MIN(455, p.y * 15 / 17 - 85 - MAX(0, p.x - 850) / 25);
	case kStairwell:
		if (p.y < 406)
			return 400 + (p.y - 405) * 85 / 38;
		if (p.y < 444)
			return 400 + (p.y - 405) * 20 / 38;
		return 420 + (p.y - 443) * 35 / 38;
	case kTank: case kLaunch:
		return flag(kUpperWalkway) ? 171 : MIN(455, (int)(0.7265047f * p.y + 0.0844773f * p.x - 187.54277f));
	case kCabin:
		// In the cabin the perspective changes across the width of the deck.
		if (p.x < 569)
			return 344 - (MAX<int>(305, p.x) - 305) * 21 / 264;
		if (p.x < 787)
			return 323 - (p.x - 569) * 40 / 218;
		if (p.x < 1047)
			return 283 - (p.x - 787) * 29 / 260;
		return 254 + (MIN<int>(1341, p.x) - 1047) * 29 / 294;
	case kBalcony: return 385 + (p.y - 600) / 6;
	case kPassage:
		if (p.y < 410)
			return 145 + (MAX<int>(319, p.y) - 319) * 175 / 91;
		return 320 + (MIN<int>(542, p.y) - 410) * 135 / 132;
	case kOffice:
		if (p.y < 393)
			return 309 + (MAX<int>(339, p.y) - 339) * 72 / 54;
		return 381 + (MIN<int>(409, p.y) - 393) * 45 / 16;
	case kTreasure: return flag(kGallery) ? 138 - (CLIP<int>(p.y, 186, 210) - 186) * 26 / 24 : 138;
	case kRiver:
		return p.y > 358 ? (p.y * 62 - 7814) / 94 : (p.y * 63 - 4959) / 115;
	case kShelter:
		return 320 + (p.y - 435) * 135 / 185;
	case kOutside:
		if (p.y < 475 && p.x < 360)
			return 85 + (p.y - 408) * 83 / 67;
		if (p.y < 522 && p.x < 308)
			return 168 + (p.y - 475) * 12 / 35;
		if (p.y < 522 && p.x < 420)
			return p.y - 307;
		if (p.y < 509)
			return 203 + (p.y - 496) * 4 / 13;
		if (p.y < 522)
			return 207 + (p.y - 509) * 8 / 13;
		return 215 + (p.y - 522) * 31 / 72;
	case kLookout: {
		const byte zone = walkZone(p);
		if (zone < 12)
			return 172.6667f + p.y * 0.2280702f;
		return zone < 14 ? 441.8759f - p.y * 0.4413793f : 506.0976f - p.y * 0.3414634f;
	}
	default: return 455;
	}
}

bool RunawayEngine::canWalkInRoom() const {
	switch (_room->id) {
	case kColonel: case kKnifeTalk: case kKaiTalk: case kIslandMap: case kBreakers: case kMilitaryCamp:
	case kColiseum: case kOpening: case kCockpit: case kGlobe: case kLake:
		return false;
	case kPhotoStand:
		return !flag(kBehindPanel);
	case kMonkShack:
		return !flag(kBroncoFixed);
	case kStatueHead:
		return !flag(kRaisedCatwalk);
	case kCabin:
		return flag(kFree);
	default:
		return true;
	}
}

bool RunawayEngine::canWalkToZone(byte zone) const {
	switch (_room->id) {
	case kBeach:
		// The road behind the buildings is reserved for arrivals and departures.
		return zone < 25 || zone > 29;
	case kTemple:
		// Zones 13 and 14 are the scripted approach to the exit.
		return flag(kUpperPlatform) ? zone >= 15 : zone >= 1 && zone <= 12;
	case kLookout:
		return zone <= 11 && (flag(kWazowskiAway) || (zone != 5 && zone != 6));
	case kTank:
		return flag(kUpperWalkway) ? zone == 1 : zone >= 2 && zone <= 6;
	case kPassage:
		return zone != 4 || flag(kTrap) == 2;
	case kTreasure:
		if (flag(kGallery))
			return zone == 1;
		return zone == 9 || (flag(kLootedHold) && (zone == 4 || zone == 6 || zone == 7));
	default:
		return true;
	}
}

static byte templeWalkFacing(byte zone, int fromY, int targetY) {
	// On the far side of the catwalk Brian walks towards us as screen Y
	// decreases. The turns at the ends use their own directions.
	switch (zone) {
	case 21:
		return targetY <= fromY ? 5 : 1;
	case 22: case 23:
		return targetY <= fromY ? 3 : 7;
	case 26: case 27:
		return targetY >= fromY ? 1 : 5;
	case 28:
		return targetY >= fromY ? 0 : 4;
	default:
		return 0xff;
	}
}

static byte lookoutWalkFacing(byte fromZone, byte toZone) {
	// On both slopes Brian approaches the camera as screen Y decreases.
	if (fromZone == 13 && toZone == 12)
		return 4;
	if (fromZone == 15 && toZone == 14)
		return 5;
	if (fromZone == 13 && toZone == 13)
		return 0;
	if (fromZone == 15 && toZone == 15)
		return 1;
	return 0xff;
}

void RunawayEngine::walk(Common::Point target, byte facing, bool scripted, bool stop) {
	// Restrict clicks to the accessible floor. Scripted entrances and exits also
	// use the zones behind the scenery, which determine the actor's draw order.
	if (!scripted) {
		Common::Array<byte> floor;
		if (_room->id == kBeach || _room->id == kTemple || _room->id == kLookout || _room->id == kTank ||
				_room->id == kPassage || _room->id == kTreasure) {
			floor.assign(_maps.begin(), _maps.begin() + 256);
			for (byte &zone : floor) {
				if (!canWalkToZone(zone))
					zone = 0;
			}
		}
		// The thin strip behind the boxes is used for the scripted walk to the tail.
		if (_room->id == kPlane && !walkZone(target))
			target.x = CLIP<int>(target.x, 200, 1130);
		else if (_room->id == kBeach)
			target.x = CLIP<int>(target.x, 61, 1323);
		else if (_room->id == kBeachBar)
			target.x = CLIP<int>(target.x, 125, 1111);
		else if (_room->id == kHummers && !walkZone(target))
			target.x = CLIP<int>(target.x, 450, 1050);
		else if (_room->id == kTemple && !canWalkToZone(walkZone(target))) {
			// Project clicks onto the current level, then route on the full map.
			if (flag(kUpperPlatform)) {
				target.x = CLIP<int>(target.x, 137, 1334);
				target.y = MIN<int>(target.y + 1, 690);
			} else {
				target.x = target.x >= 1198 ? 1170 : MAX<int>(target.x, 202);
				++target.y;
			}
		}
		RunawayWalkMap map(_room->width, _room->height, _mask, floor.empty() ? _maps : floor);
		if (!map.projectToFloor(target))
			return;
		if ((atBeach() || chapterThree()) && !_pendingAction && _walk.active() && target == _walk.waypoints().back().position)
			return;
	}
	RunawayWalkMap map(_room->width, _room->height, _mask, _maps, &_routes, 51, _walk.zone());
	_walk.findPath(map, target);
	Common::Point from = _position;
	for (auto &point : _walk.waypoints()) {
		if (_room->id == kTemple)
			point.facing = templeWalkFacing(point.fromZone, from.y, target.y);
		else if (_room->id == kLookout)
			point.facing = lookoutWalkFacing(point.fromZone, point.toZone);
		else if (_room->id == kTowerRoof && point.fromZone == 1) {
			// Brian walks towards the camera from the door despite moving up on screen.
			if (point.toZone != 1 || point.position.x > from.x)
				point.facing = 3;
			else if (point.position.x < from.x)
				point.facing = 7;
		}
		if (_room->id == kBeach && point.fromZone) {
			// The road and the sand use different perspective at the same boundary.
			point.fromScale = beachHeight(from.y, point.fromZone) / 455.0f;
			point.scale = beachHeight(point.position.y, point.fromZone) / 455.0f;
		} else {
			point.scale = MAX(1, actorHeight(point.position)) / 455.0f;
		}
		from = point.position;
	}
	_walk.start(_facing, facing, MAX(1, actorHeight(_position)) / 455.0f, RunawayWalkPath::kTurtle, stop);
}

const Hotspot *RunawayEngine::hotspot(byte id) const {
	if (_room->id == kQuicksand && id == 1 && flag(kCrossed))
		return &kClimbedRock;
	if (_room->id == kRitualHut && id == 2 && flag(kKaiInHut))
		return &kKaiAtHut;
	if (_room->id == kBronco && id == 4 && flag(kJoshuaHelping))
		return &kJoshuaAtBronco;
	if (_room->id == kTemple && id == 14 && flag(kUnlockedPlatform))
		return &kUnlockedControls;
	if (_room->id == kStatueHead) {
		if (id == 1 && flag(kReturnedFromHead) && !flag(kRaisedCatwalk))
			return &kLowerPlatform;
		if (id == 2 && flag(kEnteredMouth))
			return &kEnterStatueMouth;
	}
	if (_demo) {
		if (_room->id == kOutside && id == 8) return &kDemoBleach;
		if (_room->id == kOutside && id == 9) return &kDemoSaw;
		if (_room->id == kLookout && id == 2) return &kDemoBottle;
	}
	if (_room->id == kTower && id == 1 && !flag(kEnteredTower))
		return &kTowerLadder;
	if (_room->id == kTowerCabin && id == 2 && !flag(kVisitedRoof))
		return &kRoofDoor;
	if (_room->id == kHallway && id == 1 && flag(kUsedLift))
		return &kHallwayElevator;
	if (_room->id == kHallway && id == 3 && flag(kOpenedHallDoor))
		return &kOpenHallDoor;
	if (_room->id == kStairwell && id == 1 && flag(kHallDoor))
		return &kDoorToHall;
	if (_room->id == kStairwell && id == 2 && flag(kTankDoor))
		return &kDoorToTank;
	if (_room->id == kTank && id == 3 && flag(kHatchesOpen))
		return &kOpenHatches;
	if (_room->id == kTank && id == 1 && flag(kBlockedDoor) && !flag(kUpperWalkway))
		return &kBlockedTankDoor;
	if (_room->id == kCabin && id == 11 && flag(kDoorOpen))
		return &kOpenCabinDoor;
	return id && id < _room->hotspotCount && _room->hotspots[id].name ? &_room->hotspots[id] : nullptr;
}

byte RunawayEngine::hotspotAt(Common::Point mouse) const {
	int right = mouse.x + 1;
	return hotspotRun(mouse, right);
}

byte RunawayEngine::hotspotRun(Common::Point mouse, int &right) const {
	if (!_room || _inventory || _dialogue || mouse.y < kRunawayViewportTop || mouse.y >= kRunawayViewportTop + kRunawayViewportHeight)
		return 0;
	const int x = mouse.x + _camera.x, y = mouse.y + viewY() - kRunawayViewportTop;
	if (x < 0 || y < 0 || x >= (int)_room->width || y >= (int)_room->height)
		return 0;
	const uint pixel = y * _room->width + x;
	const byte *run = _mask.data() + pixel;
	const byte *opening = nullptr;
	if (_room->id == kColiseum) {
		// Cache the opening's coverage for both mouse clicks and hotspot highlighting.
		const uint frame = coliseumFrame();
		if (_coliseumMask.empty() || _coliseumMaskFrame != frame) {
			_graphics[3].getCoverageMask(frame, _coliseumMask, _room->width, _room->height);
			_coliseumMaskFrame = frame;
		}
		opening = _coliseumMask.data() + pixel;
	}

	const int length = MIN<int>(right - mouse.x, _room->width - x);
	int i = 1;
	while (i < length && run[i] == *run && (!opening || opening[i] == *opening))
		++i;
	right = mouse.x + i;
	if (opening && *opening) {
		const int row = mouse.y - kRunawayViewportTop;
		if (row < 560)
			return row < 300 ? 10 : 11;
		if (x < 512) {
			right = MIN(right, 512 - _camera.x);
			return 12;
		}
		return 13;
	}
	const byte id = _maps[256 + *run];
	// The tapped barrel beside Hound is part of the background.
	if (!id && _restoredContent && _room->id == kOffice && y >= 128 && y < 192) {
		if (x < 300)
			right = MIN(right, 300 - _camera.x);
		else if (x < 386) {
			right = MIN(right, 386 - _camera.x);
			return 10;
		}
	}
	if (chapterTwo())
		return chapterTwoHotspot(id);
	if (chapterThree())
		return chapterThreeHotspot(id);
	if (chapterSix())
		return chapterSixHotspot(id);
	if (chapterFive())
		return chapterFiveHotspot(id);
	if (!chapterFour())
		return chapterOneHotspot(id);
	switch (_room->id) {
	case kTower:
		if (id == 5 && !flag(kMetArchibald)) return 0;
		break;
	case kTowerRoof:
		if (id == 5 && flag(kTookTube)) return 4;
		if (id == 6 && flag(kTookBleach)) return 0;
		break;
	case kTowerCabin:
		if (id == 4 && (has(kBambooMat) || flag(kDeliveredMat))) return 2;
		if (id == 6 && flag(kTookStick)) return 0;
		if (id == 7 && flag(kTookSaw)) return 0;
		if (id == 18) return flag(kTookSaw) ? 15 : 7;
		break;
	case kShelter:
		if (!_demo) {
			if (id == 4) return 0;
			if (id == 24) return flag(kAteSushi) ? 20 : 16;
			if (flag(kAteSushi)) {
				if (id == 7) return 0;
				if (id == 22) return 2;
				if (id == 23) return 12;
			}
		}
		if (id == 3 && flag(kTookOil)) return 0;
		if (id == 6 && flag(kTookKnife)) return 0;
		if (id == 21) return flag(kTookKnife) ? 17 : 6;
		if (id == 4 && flag(kTookStick)) return 0;
		if (id == 24) return flag(kTookStick) ? 2 : 4;
		if (id == 22 || id == 23) return 7;
		break;
	case kOutside:
		if (id == 16) return flag(kCutHead) ? 0 : 6;
		if (_demo) {
			if (id == 2 || id == 5) return 0;
			if (id == 9 && flag(kTookSaw)) return 11;
			if (id == 8 && flag(kTookBleach)) return 0;
		} else {
			if (id == 8 && flag(kTookGasTank)) return 0;
			if (id == 5 && !flag(kAteSushi)) return 0;
			if (flag(kHoodOpen)) {
				if (id == 2) return 0;
				if (id == 14 || id == 15 || id == 17) return 2;
				if (id == 18) return 10;
			} else {
				if (id == 2 || id == 9 || id == 14 || id == 18) return flag(kTriedTruck) ? 2 : 10;
				if (id == 15) return 0;
				if (id == 17) return 10;
			}
		}
		break;
	case kRiver:
		if (_demo && (id == 1 || id == 2)) return 0;
		if (id == 6 && !flag(kMadeHole)) return 8;
		if (id == 7 && (!flag(kBearGone) || flag(kTookClaw))) return 8;
		if (id == 5 || id == 9) return flag(kMadeHole) && !flag(kBearGone) ? 5 : id == 9 ? 4 : 0;
		break;
	case kLookout:
		if (_demo && id == 2 && flag(kTookBottle)) return 0;
		if (_demo && id == 4) return 0;
		if (id == 11 && !flag(kAteSushi)) return 0;
		if (id == 7 && flag(kWazowskiAway)) return 0;
		if (id == 14) return flag(kWazowskiAway) ? 5 : 7;
		if (id == 15 || id == 10) return flag(kGaveDisguise) && !flag(kWazowskiAway) ? 10 : id == 15 ? 5 : 0;
		if (id == 8 && flag(kWazowskiAway)) return 5;
		break;
	default:
		break;
	}
	return hotspot(id) ? id : 0;
}

bool RunawayEngine::canSkipExit(byte id) const {
	// Several exits only acquire the double-click flag after the first trip.
	switch (_room->id) {
	case kJungle: return id == 1 || id == 3;
	case kCockpit: return id == 1;
	case kBridge: return id == 4;
	case kPlane: return id == 1 || id == 2;
	case kQuicksand:
		return (id == 1 && flag(kCrossed)) || id == 3 || id == 4 || (id == 5 && flag(kJumped) == 2);
	case kHighway:
		return (id == 1 && flag(kUsedWestHighway)) || (id == 2 && flag(kUsedEastHighway)) ||
				(id == 3 && flag(kVisitedCamp));
	case kBeachBar: case kBronco: case kGraves: return id == 1 || id == 2;
	case kMonkShack: case kBasement: case kMotorboat: case kRitualHut: return id == 1;
	case kSurferCove:
		return (id == 1 && flag(kKnifeRiding) && flag(kVisitedKoala) && !has(kGPS)) ||
				id == 2 || (id == 6 && flag(kVisitedBoat));
	case kBeachHummer: return (id == 4 || id == 5) && !flag(kSoldierInTree);
	case kPhotoStand: return id == 2 || id == 3;
	case kBasementDoors: return id == 3;
	case kBeach: return (id >= 1 && id <= 5) || (id >= 8 && id <= 12);
	case kKoala: return id == 7 || id == 8;
	case kTemple:
		if (id == 1 || id == 2)
			return flag(kCameraLoop) && flag(id == 1 ? kVisitedCrypt : kVisitedBallRoom);
		return (id == 3 && flag(kClimbedLadder)) || (id == 14 && flag(kUnlockedPlatform));
	case kHummers: return id == 2 && (!flag(kChallenged) || flag(kErasedMemory));
	case kStatueHead:
		return (id == 1 && !flag(kRaisedCatwalk) && flag(kReturnedFromHead)) || (id == 2 && flag(kEnteredMouth));
	case kCrypt: return id == 1 || (id == 3 && flag(kMetOConnor));
	case kBallRoom: return id == 1;
	case kStatueMouth: return id == 1 || (id == 2 && flag(kVisitedGallery));
	case kOpening: return id >= 1 && id <= 4;
	case kSimonsHouse: return id >= 3 && id <= 5;
	case kRiver: return (id == 1 && flag(kVisitedTower)) || id == 2 || id == 3;
	case kTower: return (id == 1 && flag(kEnteredTower)) || id == 2 || id == 3;
	case kTowerRoof: return id == 1;
	case kTowerCabin: return id == 1 || (id == 2 && flag(kVisitedRoof));
	case kShelter: return id == 1 && flag(kLeftShelter);
	case kOutside: return id == 1 || (id == 4 && flag(kMetWazowski)) || id == 5;
	case kLookout:
		return (id == 1 && flag(kVisitedRiver) && (_demo || !flag(kWazowskiAway) || flag(kBearGone))) ||
				(id == 2 && !_demo) || (id == 3 && flag(kLeftLookout));
	case kSeaLock: case kWorkshop: case kDeck: return id == 1;
	case kWheelhouse: return id == 1 || (id == 2 && flag(kMetRutger));
	case kHallway: return (id == 2 && flag(kMetSaturn)) || (id == 3 && flag(kOpenedHallDoor));
	case kStairwell:
		return (id == 1 && flag(kHallDoor)) || (id == 2 && flag(kTankDoor) && flag(kEnteredTank)) ||
				(id == 5 && flag(kCamilleAway));
	case kTank:
		return (id == 8 && flag(kUpperWalkway) && flag(kOpenedTankDoor) && !flag(kLockedIn)) ||
				(id == 10 && flag(kSawStairsDown));
	case kCabin:
		return flag(kFree) && ((id == 1 && flag(kLeftCabin)) ||
				(id == 11 && flag(kDoorOpen) && flag(kLeftCabinAfterGuard) && !flag(kLoadedDragon)));
	case kBalcony: return id == 1;
	case kPassage: return (id == 2 && flag(kMetHound)) || id == 3 || (id == 4 && flag(kVisitedHold));
	case kOffice: return id == 2;
	case kTreasure: return id == 1 || id == 4 || id == 5;
	default: return false;
	}
}

RunawayEngine::Combination RunawayEngine::itemAction(byte id) const {
	if (_demo && _room->id == kLookout) {
		if (_selected == kStick && id == 7)
			return {330, "GIVE # TO WAZOWSKI"};
		if (_selected == kBottle && id == 5)
			return {329, "PUT # IN THE BACKPACK"};
	}
	if (_room->id == kBeachBar && id == 9 && _selected == kCigarHolder && flag(kChalkMould) != 1)
		return {1, nullptr};
	if (_room->id == kTemple && id == 5 && flag(kOpenedBriefcase))
		return {_selected == kRing ? 344u : 343u, "PUT # IN @"};
	if (_room->id == kCrypt && id == 2 && _selected == kStenchazol && flag(kNeedDistraction))
		return {323, "LEAVE # AS CLOSE AS POSSIBLE TO THE TIKI TEMPLE"};
	if (_room->id == kCockpit && id == 6 && _selected == kHairClip && flag(kLeverSlips))
		return {324, "BLOCK THE LEVER USING GINA'S #"};
	if (_room->id == kPlane && id == 3 && flag(kUnlocked) && _selected != kSnowshoes)
		return {_selected == kMonkey ? 70u : 317u, "PUT # IN @"};
	if (_room->id == kHallway && id == 3 && _selected == kTrident && flag(kPassword))
		return {319, "BLOCK THE DOOR SHUT USING THE TRIDENT"};
	if (_room->id == kStairwell && (id == 6 || id == 8) && has(kCaseKey)) {
		if (_selected == kTrident)
			return {325, "FORCE OPEN THE GLASS CASE"};
		if (_selected == kSaw)
			return {325, "SMASH OPEN THE GLASS CASE"};
	}
	if (_room->id == kTank && id == 1 && _selected == kBroom && flag(kTestedDoor))
		return {330, "BLOCK THE DOOR USING THE BROOM"};

	for (uint i = 0; i < _room->itemCount; ++i) {
		const ItemAction &entry = _room->items[i];
		if (entry.hotspot == id && (!entry.item || entry.item == _selected))
			return {entry.action, entry.caption};
	}

	// The original supplies specific captions even for combinations assigned the generic refusal.
	const auto restoredAction = [this](uint action) { return _restoredContent ? action : 1u; };
	if (_room->id == kJungle && id == 8 && _selected == kLicense) {
		return {restoredAction(29), nullptr};
	} else if (_room->id == kHighway) {
		if (id == 3 || id == 4) {
			if (id == 3 && _selected == kLittleDemon)
				return {restoredAction(332), nullptr};
			if (_selected >= kMetalDetector && _selected <= kTurtleShell && _selected != kAolani)
				return {restoredAction(id == 3 ? 328 : 323), "THROW # AT @"};
		} else if (id == 5 && _selected == kChalk) {
			return {restoredAction(327), nullptr};
		} else if (id == 10) {
			switch (_selected) {
			case kMetalDetector: return {restoredAction(330), nullptr};
			case kPhotoToken: return {restoredAction(324), "GIVE # TO SOLDIER"};
			case kBeerBottle: case kCigarHolder: return {1, "GIVE # TO SOLDIER"};
			case kBogusLeg: return {restoredAction(325), nullptr};
			case kChalk: return {restoredAction(326), _restoredContent ? "GIVE # TO SOLDIER" : nullptr};
			case kAolani: return {restoredAction(333), nullptr};
			default: break;
			}
		} else if (id >= 11 && id <= 18 && flag(kSawPoles)) {
			if (_selected == kMetalDetector)
				return {restoredAction(329), nullptr};
			if (_selected == kSteelCable)
				return {restoredAction(331), nullptr};
		}
	} else if (_room->id == kBreakers && id >= 1 && id <= 7) {
		if (_selected == kSteelCable)
			return {restoredAction(318), nullptr};
		if (_selected == kToolBox)
			return {restoredAction(319), "FIX CIRCUIT-BREAKER PANEL"};
	} else if (_room->id == kStatueMouth && id == 5 && _selected == kStenchazol) {
		return {restoredAction(26), "RETURN SNAKE REPELLENT TO THE POOR WRETCH"};
	} else if (_room->id == kOffice && id == 7 && flag(kSawCabinet) && (_selected == kLetterOpener || _selected == kPaperweight)) {
		return {restoredAction(326), nullptr};
	} else if (_room->id == kTank && id == 1 && _selected == kTrident && flag(kTestedDoor) && !flag(kUpperWalkway)) {
		return {restoredAction(334), nullptr};
	} else if (_room->id == kTank && id == 4) {
		const bool drained = flag(kTankDrained);
		const bool cleaning = flag(kCleaning);
		// The tube captions disappear only between draining the tank and the dive.
		const bool showTubes = !drained || cleaning;
		if (_selected == kTube && showTubes)
			return {1, "EMPTY TANK USING THE TUBE"};
		if (_selected == kTubes && showTubes)
			return {1, "EMPTY TANK USING THE TUBES"};
		if (_selected == kHose)
			return {cleaning ? 1u : restoredAction(332), showTubes ? "EMPTY TANK USING THE MAKESHIFT HOSE" : nullptr};
		if (_selected == kJugs) {
			const uint action = cleaning ? 1 : restoredAction(337);
			if (flag(kJugContents))
				return {action, drained ? "USE WINE JUGS WITH TANK" : "FILL UP THE WINE JUGS"};
			return {action, drained ? "EMPTY WINE JUGS INTO THE TANK" : "WATER DOWN THE WINE"};
		}
	}
	return {1, nullptr};
}

void RunawayEngine::perform(uint action) {
	if (_room->id < kSimonsHouse && (action == 35 || action == 69 || action == 70)) {
		sayGlobal(action == 35 ? 31 : action, randomVariant(2));
		return;
	}
	if ((chapterTwo() || chapterThree() || chapterFive() || chapterSix() || (chapterFour() && !_demo)) && action == 1) {
		refuseItem();
		return;
	}
	if ((_room->id == kColiseum && action == 330) || (_room->id == kOpening && action == 305)) {
		const uint replies = flag(kSwappedSpider) ? 1 : 2;
		const uint choice = randomVariant(replies + 1);
		if (choice < replies)
			sayGlobal(217, choice);
		else
			sayGlobal(14, randomVariant(3));
		return;
	}
	if (chapterFour() && !_demo && (action == 200 || action == 201)) {
		sayGlobal(action == 200 ? 131 : 132, action == 200 ? 0 : randomVariant(3));
		return;
	}
	if (_room->action && _room->action(*this, action))
		return;
	for (uint i = 0; i < _room->responseCount; ++i) {
		const Response &response = _room->responses[i];
		if (response.action != action)
			continue;
		say(response.row);
		return;
	}
	sayGlobal(1);
}

void RunawayEngine::drawGraphic(uint chunk, uint frame, int offsetX, int offsetY) {
	const RoomGraphic &graphic = _graphics[chunk];
	if (graphic.frameCount())
		graphic.draw(_screen, Common::Point(offsetX - _camera.x, kRunawayViewportTop + offsetY - viewY()), frame % graphic.frameCount(), &_background);
}

void RunawayEngine::drawTalkingPose(uint chunk, uint pose, uint mouth, bool blink) {
	// The closed eyes follow the resting pose and eight mouth frames.
	drawGraphic(chunk, pose + mouth);
	if (blink)
		drawGraphic(chunk, pose + 9);
}

void RunawayEngine::drawRoom() {
	if (_room->id == kLaunch && _backgroundChunk == 20) {
		_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, _background.getBounds());
		drawChapterFive();
		return;
	}
	if (_room->id == kCabin && _backgroundChunk == 31) {
		// The shackles close-up fills the viewport regardless of the cabin scroll position.
		_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, _background.getBounds());
		return;
	}
	const int y = viewY();
	const Common::Rect view(_camera.x, y, _camera.x + kRunawayScreenWidth, y + kRunawayViewportHeight);
	_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, view);
	if (!_footprints.empty() && _room->id != kLookout)
		drawFootprints();
	const uint tick = _roomTime / 80;
	switch (_room->id) {
	case kColonel: case kHighway: case kBeachBar: case kMonkShack: case kSurferCove:
	case kBeachHummer: case kBronco: case kPhotoStand: case kBasement: case kMotorboat: case kBasementDoors:
	case kKnifeTalk: case kKaiTalk: case kBeach: case kIslandMap: case kBreakers: case kRitualHut:
	case kMilitaryCamp: case kGraves: case kKoala:
		drawChapterTwo();
		break;
	case kColiseum: case kTemple: case kHummers: case kOConnor: case kStatueHead: case kCrypt:
	case kBallRoom: case kStatueMouth: case kOpening: case kArrival: case kMonitor: case kCove: case kEscape:
		drawChapterThree();
		break;
	case kFlashback: case kSeaLock: case kWheelhouse: case kWorkshop: case kDeck: case kHallway:
	case kStairwell: case kTank: case kInterview: case kDive: case kLaunch:
		drawChapterFive();
		break;
	case kCabin: case kBalcony: case kPassage: case kOffice: case kTreasure: case kGlobe:
		drawChapterSix();
		break;
	case kSimonsHouse: drawSimonsHouse(); break;
	case kTower: case kTowerRoof: drawTower(); break;
	case kTowerCabin: drawTowerCabin(); break;
	case kLake: drawLake(); break;
	case kGhostTown: drawGhostTown(); break;
	case kPlane: drawPlane(); break;
	case kCockpit: drawCockpit(); break;
	case kJungle: drawJungle(); break;
	case kQuicksand: drawQuicksand(); break;
	case kBridge: drawBridge(); break;
	case kShelter:
		if (_demo || (!flag(kAteSushi) && _entry != 2062))
			drawGraphic(12);
		else
			drawGraphic(11);
		if (flag(kTookOil)) drawGraphic(13);
		if (flag(kTookKnife)) drawGraphic(14);
		if (_demo ? flag(kTookStick) : (_position.y >= 495 || _entry == 2062))
			drawGraphic(15, flag(kAteSushi));
		drawGraphic(7, tick);
		if (_entry == 2062) {
			drawShelterEnding();
			drawGraphic(4);
			break;
		}
		if (!flag(kAteSushi))
			drawGraphic(9, _npcFrame == 63 && _npcSpeaking && _speechIndex >= 0 ? 63 + _audio.mouth(_system->getMillis() - _speechStart) : _npcFrame);
		drawActor();
		if (_position.y < 495) {
			drawGraphic(5);
			if (!_demo)
				drawGraphic(15, flag(kAteSushi));
		}
		drawGraphic(4);
		break;
	case kOutside: {
		const uint animation = _animation ? _animation : _heldAnimation;
		const bool roomAnimation = animation && animation != kReachAnimation;
		const bool behindTruck = _position.y < (roomAnimation ? 470 : 471);
		const bool usingDoor = !_demo && (animation == 16 || animation == 18);
		if (behindTruck && !roomAnimation) {
			// The moose mask also restores the bare truck beneath the hood and winch.
			drawActor();
			drawGraphic(flag(kCutHead) ? 43 : 34);
		}
		drawGraphic(6, tick);
		drawGraphic(4, tick);
		if (_animation == 22)
			drawGraphic(8, CLIP<int>(_animationFrame - 8, 0, 26));
		else if (_animation == 25)
			drawGraphic(8, MAX<int>(0, 26 - _animationFrame));
		else
			drawGraphic(8);
		if (_demo && flag(kTookSaw)) drawGraphic(38);
		if (flag(_demo ? kTookBleach : kTookGasTank)) drawGraphic(42);
		if (!_demo)
			drawTruck(animation);
		uint doorFrame = 0;
		if (usingDoor) {
			const uint frame = _animation ? _animationFrame : _heldFrame;
			drawActor();
			drawGraphic(33);
			doorFrame = animation == 18 ? frame + 1 : 69 + frame;
		} else if (behindTruck && roomAnimation) {
			// The chainsaw cels include the moose. Only the truck is in front of them.
			drawActor();
			drawGraphic(11);
		}
		drawGraphic(14, doorFrame);
		drawGraphic(28);
		if (!behindTruck && !usingDoor && animation != 56)
			drawActor();
		if (_position.y < 550) drawGraphic(10);
		if (_position.x < 641 && _position.y < 526) drawGraphic(24);
		drawGraphic(40, 0, -25 - _camera.x / 2);
		drawGraphic(41, 0, 140 - _camera.x / 5);
		break;
	}
	case kRiver:
		drawRiver();
		break;
	case kLookout:
		drawLookout();
		break;
	}
}

void RunawayEngine::drawActor() {
	const uint animation = _animation ? _animation : _heldAnimation;
	if (!_animation && _room->id == kOutside && animation == 18 && _heldFrame == 53 && _speechIndex >= 0) {
		drawGraphic(18, 54 + _audio.mouth(_system->getMillis() - _speechStart));
		return;
	}
	const bool speechPose = (_room->id == kRiver && ((animation == 12 && _heldFrame == 48) ||
		(animation == 18 && _heldFrame == 93) || (animation == 22 && (_heldFrame == 257 || _heldFrame == 281)) ||
		(animation == 35 && _heldFrame == 108))) ||
		(_room->id == kBridge && animation == 16 && _heldFrame == 23) ||
		(_room->id == kQuicksand && animation == 30 && !_heldFrame) ||
		(_room->id == kCrypt && animation == 9 && _heldFrame == 15) ||
		(_room->id == kTemple && animation == 38 && _heldFrame == 29) ||
		(_room->id == kBallRoom && ((animation == 19 && _heldFrame == 11) ||
		(animation == 27 && _heldFrame == 4))) ||
		(_room->id == kStatueMouth && animation == 28 && _heldFrame == 52) ||
		(_room->id == kOpening && ((animation == 12 && (_heldFrame == 15 || _heldFrame == 88 || _heldFrame == 104)) ||
		(animation == 14 && _heldFrame == 49))) ||
		(_room->id == kOConnor && animation == 5 && _heldFrame == 72) ||
		(_room->id == kOutside && animation == 48 && _heldFrame == 64);
	if (!_animation && _speechIndex >= 0 && speechPose) {
		drawGraphic(animation, _heldFrame + _audio.mouth(_system->getMillis() - _speechStart));
		return;
	}
	if (animation && animation < kPortraitAnimation && !(_room->id == kLookout && (animation == 45 || animation == 47))) {
		drawGraphic(animation, _animation ? _animationFrame : _heldFrame);
		return;
	}
	drawBrian();
}

void RunawayEngine::drawBrian() {
	RunawayActor::RenderParams params;
	params.antialias = _antialias;
	params.position = _position;
	params.camera = _camera;
	params.roomWidth = _room->width;
	params.height = actorHeight(_position);
	static const byte shelterLights[][3] = {{100,100,100}, {90,63,72}, {80,56,64}, {73,51,58}, {66,46,53}};
	static const byte towerLights[][3] = {{100,100,100}, {60,49,64}, {66,54,70}, {73,60,78}};
	static const byte roofLights[][3] = {{100,100,100}, {56,46,60}, {70,58,75}, {85,69,90}};
	static const byte outsideLights[][3] = {{100,100,100}, {75,62,80}, {66,54,70}, {56,46,60}, {56,46,60}, {56,46,60}, {47,38,50}};
	const byte light = findRunawayLight(_position, _room->width, _mask, _maps);
	static const byte planeLights[][3] = {{100,100,100}, {70,60,70}, {65,55,65}, {60,50,60}, {55,45,55}};
	static const byte jungleLights[][3] = {{100,100,100}, {80,90,90}, {70,80,80}, {60,70,70}, {55,65,65}};
	static const byte sandLights[][3] = {{100,100,100}, {60,65,65}, {70,75,75}, {72,76,76}, {74,77,77},
		{76,78,78}, {78,80,80}, {83,84,84}, {87,87,87}, {90,90,90}};
	static const byte cabinLights[][3] = {{100,100,100}, {55,51,51}, {63,59,59}, {71,66,66}, {79,73,73},
		{85,79,79}, {82,76,76}, {88,82,82}, {85,79,79}, {91,85,85}, {88,82,82}, {94,87,87},
		{91,85,85}, {97,90,90}, {94,87,87}, {100,93,93}, {100,100,100}};
	static const byte passageLights[] = {100, 75, 75, 80, 60, 70, 70};
	if (_room->id == kLaunch && _backgroundChunk == 9)
		memset(params.light, 15, 3);
	else if (_room->id == kCabin && light < ARRAYSIZE(cabinLights))
		memcpy(params.light, cabinLights[light], 3);
	else if (_room->id == kPassage && light < ARRAYSIZE(passageLights))
		memset(params.light, passageLights[light], 3);
	else if (_room->id == kOffice && light)
		memset(params.light, 70, 3);
	else if (_room->id == kTreasure && light)
		memset(params.light, 75, 3);
	else if (_room->id == kPlane && light < ARRAYSIZE(planeLights))
		memcpy(params.light, planeLights[light], 3);
	else if (_room->id == kJungle && light < ARRAYSIZE(jungleLights))
		memcpy(params.light, jungleLights[light], 3);
	else if (_room->id == kQuicksand && light < ARRAYSIZE(sandLights))
		memcpy(params.light, sandLights[light], 3);
	else if (_room->id == kBridge && light)
		memset(params.light, 90, 3);
	else if (chapterTwo() && light) {
		if (_room->id == kMilitaryCamp) {
			static const byte lights[][3] = {{100,100,100}, {96,100,100}, {76,80,80}};
			if (light < ARRAYSIZE(lights))
				memcpy(params.light, lights[light], 3);
		} else if (_room->id == kHighway || _room->id == kMonkShack) {
			if (light <= 3)
				memset(params.light, 100 - 10 * light, 3);
		} else if (_room->id == kBasement) {
			static const byte levels[] = {100, 30, 40, 50, 45, 35, 25, 20, 35, 40};
			const byte zone = !flag(kLampOn) && light >= 2 && light <= 5 ? 1 : light;
			if (zone < ARRAYSIZE(levels))
				memset(params.light, levels[zone], 3);
		} else {
			memset(params.light, 80, 3);
		}
	} else if (_room->id == kTemple && light) {
		static const byte lights[][3] = {{100,100,100}, {70,60,70}, {80,69,80}, {90,77,90}, {100,88,100},
			{70,60,70}, {80,69,70}, {90,77,90}, {100,88,100}};
		if (light < ARRAYSIZE(lights)) {
			memcpy(params.light, lights[light], 3);
			// Only the ground floor receives Brian's shadow.
			params.shadowStrength = light <= 4 ? lights[light][0] : 0;
		}
	} else if (_room->id == kStatueMouth && light) {
		static const byte lights[][3] = {{100,100,100}, {30,26,30}, {29,25,29}, {28,24,28}, {27,23,27},
			{26,22,26}, {25,21,25}, {24,21,24}, {23,20,23}, {22,19,22}, {21,18,21}, {20,17,20},
			{19,16,19}, {18,15,18}, {17,15,17}, {16,14,16}, {15,13,15}};
		if (light < ARRAYSIZE(lights))
			memcpy(params.light, lights[light], 3);
	} else if (_room->id == kOpening && light) {
		params.light[0] = params.light[2] = 30;
		params.light[1] = 20;
	} else if ((_room->id == kCrypt || _room->id == kBallRoom) && light) {
		static const byte crypt[][4] = {{100,100,100,100}, {80,75,75,100}, {75,70,70,80}, {65,61,61,55}, {55,51,51,50}};
		static const byte cube[][4] = {{100,100,100,100}, {80,75,75,100}, {70,66,66,100}, {60,56,56,100}, {50,47,47,100}};
		const auto &lights = _room->id == kCrypt ? crypt : cube;
		if (light < ARRAYSIZE(lights)) {
			memcpy(params.light, lights[light], 3);
			params.shadowStrength = lights[light][3];
		}
	} else if ((_room->id == kHummers || _room->id == kOConnor) && light) {
		memset(params.light, 75, 3);
		params.shadowStrength = 70;
	} else if (_room->id == kStatueHead && light) {
		params.light[0] = params.light[2] = 70;
		params.light[1] = 60;
		params.shadowStrength = 0;
	} else if (_room->id == kShelter && light < ARRAYSIZE(shelterLights))
		memcpy(params.light, shelterLights[light], 3);
	else if (_room->id == kTower && light < ARRAYSIZE(towerLights))
		memcpy(params.light, towerLights[light], 3);
	else if (_room->id == kTowerRoof && light < ARRAYSIZE(roofLights))
		memcpy(params.light, roofLights[light], 3);
	else if (_room->id == kTowerCabin && light)
		memset(params.light, 70, 3);
	else if (chapterFour() && light < ARRAYSIZE(outsideLights))
		memcpy(params.light, outsideLights[light], 3);
	if (_room->id == kLookout && light == 1) {
		params.light[1] = 66;
		params.light[2] = 75;
	}
	int head = _idleHead.frame() ? _idleHead.frame() : -1;
	if (_headMovement.active())
		head = _headMovement.frame();
	else if (_speechIndex >= 0 && !_npcSpeaking && !_walk.active())
		head = _audio.mouth(_system->getMillis() - _speechStart);
	bool ready;
	if (_animation == kReachAnimation) {
		ready = _actor.setActionFrame(_reachFrames[_animationFrame]);
	} else {
		ready = _bodyIdle || _actor.setFrame(_facing, _walk.frame(), head);
	}
	if (!ready)
		return;
	if (!_smallPassageMask.empty())
		drawSmallPassageBrian(params);
	else
		_actor.draw(_screen, params, _mask, _maps);
}

Common::U32String RunawayEngine::hotspotName(byte id) const {
	if (_room->id == kHighway && id >= 11 && id <= 18 && flag(kSawPoles))
		return _strings.translate("MOTION DETECTOR");
	if (_room->id == kMonkShack && id == 2 && flag(kMetMonk))
		return _strings.translate(flag(kIdentifiedMonk) ? "JOSHUA" : "MONK-LIKE INDIVIDUAL");
	if (_room->id == kBeachHummer && id == 6 && flag(kReadManual))
		return _strings.translate("WEAPONRY MANUAL");
	if (_room->id == kBeach && (id == 5 || id == 10) && flag(kVisitedStand))
		return _strings.translate("BEACHSIDE PHOTO STAND");
	if (_room->id == kPhotoStand && id == 5 && flag(kSawPhotographer))
		return _strings.translate("ABORIGINAL PHOTOGRAPHER");
	if (_room->id == kBasement && id == 5 && flag(kSawStore))
		return _strings.translate("SMALL DARK ROOM");
	if (_room->id == kBreakers && id == 8 && flag(kSawFuses))
		return _strings.translate("FUSES");
	if (_room->id == kKoala && id == 6 && flag(kConsole))
		return _strings.translate("GPS");
	if (_room->id == kKoala && id == 9 && flag(kSawManatee))
		return _strings.translate("MANATEE");
	if (_room->id == kRitualHut) {
		if (id == 2 && flag(kSawFigure) && !flag(kKaiInHut))
			return _strings.translate("MACABRE THRONE");
		if (id == 4 && flag(kSawStones))
			return _strings.translate("CEREMONIAL BASIN");
		if (id == 10 && flag(kSawDressingTable))
			return _strings.translate("SHRINE");
	}
	if (_room->id == kSurferCove && id == 7 && flag(kSawPlasticBottle))
		return _strings.translate("TALCUM POWDER");
	if (_room->id == kTemple) {
		if (id == 2 && flag(kVisitedBallRoom)) {
			if (!flag(kPlacedMarbles))
				return _strings.translate("ARCHAIC BOWLING ALLEY");
			if (!flag(kTriedGlove) || !has(kAmoebaChart))
				return _strings.translate("ROOM OF SURPRISES");
			return _strings.translate("ROOM OF THE AMOEBA");
		}
		if (id == 4 && flag(kCameraLoop))
			return _strings.translate("DOCTORED CAMERA");
		if (id == 10 && flag(kTookTape))
			return _strings.translate("THREADBARE DOORMAT");
		if (id == 10 && flag(kSawMat))
			return _strings.translate("DOORMAT WITH ROLL OF TAPE ON TOP");
		if (id == 13 && flag(kSawPlatform))
			return _strings.translate("MOTORIZED PLATFORM");
	} else if (_room->id == kStatueHead) {
		if (id == 7 && flag(kSawCrown))
			return _strings.translate("CROWN");
		if ((id == 8 || id == 9) && flag(kSawEar))
			return _strings.translate("EAR-HORN");
	} else if (_room->id == kCrypt && id == 4 && flag(kSawGod)) {
		return _strings.translate("POULTRY GOD");
	} else if (_room->id == kBallRoom && has(kAmoebaChart)) {
		if (id == 2 || id == 6)
			return _strings.translate("AMOEBA");
		if (id == 4 || id == 5)
			return _strings.translate(id == 4 ? "POINT A" : "POINT B");
	}
	if (_room->id == kRiver && id == 1 && flag(kSawTower))
		return _strings.translate("WAZOWSKI'S CABIN");
	if (_room->id == kTower && id == 5 && flag(kMetArchibald) == 2)
		return _strings.translate("PART OF THE FOREST ARCHIBALD COMES FROM");
	if (_room->id == kSeaLock && id == 14 && flag(kSawBox))
		return _strings.translate("DIVING TUBES");
	if (_room->id == kWorkshop) {
		if (id == 5 && flag(kSawStatue)) return _strings.translate("NEPTUNE");
		if (id == 6 && flag(kSawDevice)) return _strings.translate(flag(kMagnetRequest) == 1 ? "ELECTRO-MAGNET" : "ELECTRO-MAGNETS");
		if (id == 7 && flag(kAskedSub)) return _strings.translate("MINI-SUB");
	} else if (_room->id == kDeck && id == 9 && flag(kSawHelmet)) {
		return _strings.translate("TELEPATHIC HELMET");
	} else if (_room->id == kHallway) {
		if (id == 1 && !flag(kUsedLift)) return _strings.translate("CYLINDRICAL TUBE");
		if (id == 2 && !flag(kMetSaturn)) return _strings.translate("NEPTUNE SUITE");
	} else if (_room->id == kTank) {
		if (id == 1 && flag(kBlockedDoor)) return _strings.translate("CARGO HOLD");
		if (id == 3 && flag(kSawHatches)) return _strings.translate("HATCHES ON DECK");
		if (id == 4 && flag(kCleaning)) return _strings.translate("NEUTRANTONITE DETECTOR");
		if (id == 6 && flag(kSawHatches)) return _strings.translate("HATCH-OPENING BUTTON");
	}
	if (_room->id == kCabin) {
		if (id == 1 && flag(kSawBalcony)) return _strings.translate("BALCONY");
		if (id == 7 && flag(kDrawersOpen)) return _strings.translate("DRAWERS");
		if (id == 12 && flag(kSawSwords)) return _strings.translate("KATANAS");
		if (id == 15 && flag(kMetCamille)) return _strings.translate("MADEMOISELLE CAMILLE");
		if (id == 16 && flag(kFlask) == 1) return _strings.translate(chapterSixItem(kDragonTongue));
		if (id == 17 && flag(kMetParrot)) return _strings.translate("FEATHERED FLEABAG");
		if (id == 21 && flag(kSawSword)) return _strings.translate("MALANTUNEZ'S SWORD");
		if (id == 22 && flag(kSawVase)) return _strings.translate("MING\xc2\xa9 SPITTOON");
	} else if (_room->id == kPassage) {
		if (id == 2 && flag(kMetHound)) return _strings.translate("HUSKY HOUND'S OFFICE");
		if (id == 4 && flag(kVisitedHold)) return _strings.translate("TREASURE HOLD");
	} else if (_room->id == kOffice && id == 7 && flag(kSawCabinet)) {
		return _strings.translate("USELESS JUNK CABINET");
	} else if (_room->id == kTreasure) {
		if (id == 2) {
			static const char *const names[] = {
				"INCALCULABLE RICHES", "RESULTS OF LONG CAREER OF PLUNDERING AND PILLAGING",
				"TREASURE OF TREASURES", "GUINNESS WORLD RECORD FOR LARGEST TREASURE EVER",
				"TOTALLY AWESOME BOOTY", "GOLDEN ENVY OF THE SEVEN SEAS", "MALANTUNEZ'S PENSION PLAN", "HUGE TREASURE"
			};
			return _strings.translate(names[_treasureName]);
		}
		if (id == 3 && flag(kSawFunnel)) return _strings.translate("FUNNEL");
		if (id >= 6 && id <= 11 && (flag(kPortraits) & (1 << (id - 6)))) {
			static const char *const portraits[] = {
				"PORTRAIT OF THE NAKAYAMA ROGUE", "PORTRAIT OF THE DRAGON QUEENS",
				"PORTRAIT OF THE INFAMOUS BARON VON KORDSMEIER", "PORTRAIT OF ALPHALPHUS PRIMUS",
				"PORTRAIT OF SMOKEY R. PLANTENBERG", "PORTRAIT OF ANDREA SPYDER"
			};
			return _strings.translate(portraits[id - 6]);
		}
	}
	if (_room->id == kTowerCabin && id == 4 && flag(kReadTowerSign))
		return _strings.translate("ORIENTAL SIGN");
	if (_room->id == kCockpit && id == 6 && flag(kLeverPulls))
		return _strings.translate("HATCH LEVER");
	if (_room->id == kOutside) {
		if (_demo && id == 8 && flag(kSawBleach))
			id = 17;
		else if (id == 6 && flag(kCutHead))
			id = 16;
		else if (id == 7 && flag(kCheckedWire))
			id = 14;
	}
	const Hotspot *spot = hotspot(id);
	if (!spot)
		return Common::U32String();
	if (_strings.language() == Common::EN_ANY)
		return Common::U32String(spot->name);
	const Common::U32String name = _strings.hotspotName(_room->id, id, _demo);
	return name.empty() ? _strings.translate(spot->name) : name;
}

void RunawayEngine::getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) {
	if (!_inMenu && canSaveGameStateCurrently() && !_inventory)
		HotspotSource::getHotspotPositions(hotspots, Common::Rect(0, kRunawayViewportTop,
			kRunawayScreenWidth, kRunawayViewportTop + kRunawayViewportHeight));
}

Graphics::HotspotRenderer *RunawayEngine::createHotspotRenderer() {
	return createHollywoodHotspotRenderer();
}

void RunawayEngine::draw() {
	_screen.clear(0);
	if (_inventory) {
		_screen.copyRectToSurface(_bag, 0, kRunawayViewportTop, Common::Rect(_bag.w, _bag.h));
	} else {
		drawRoom();
	}
	// The viewport clips room artwork at both letterbox bars.
	_screen.fillRect(Common::Rect(0, 0, _screen.w, kRunawayViewportTop), 0);
	_screen.fillRect(Common::Rect(0, kRunawayViewportTop + kRunawayViewportHeight, _screen.w, _screen.h), 0);
	drawInterface();
	updateCursor();
	present(_screen);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
