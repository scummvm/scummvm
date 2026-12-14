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

const Room *findRoom(uint entry) {
	switch (entry) {
	case 1051: case 1052: return &kScene1050;
	case 1080: case 1081: return &kScene1080;
	case 1091: return &kScene1090;
	case 1101: case 1102: case 1103: case 1104: return &kScene1100;
	case 1111: case 1112: return &kScene1110;
	case 2030: case 2031: return &kScene2030;
	case 2060: case 2061: case 2062: case 2063: return &kScene2060;
	case 2070: case 2071: case 2072: return &kScene2070;
	case 2080: case 2081: case 2082: return &kScene2080;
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
	static const Bank river[] = {{4, anim}, {6, mask}, {7, mask}, {8, mask}, {16, anim}, {20, anim},
		{24, anim}, {33, anim}, {37, anim}, {29, patch}, {30, patch}, {31, patch}, {39, anim}};
	static const Bank shelter[] = {{4, mask}, {5, mask}, {7, anim}, {9, anim}, {12, patch},
		{13, patch}, {14, patch}, {15, patch}};
	static const Bank outside[] = {{4, anim}, {6, anim}, {8, anim}, {10, mask}, {11, mask}, {14, anim}, {24, mask},
		{28, mask}, {34, mask}, {38, patch}, {39, patch}, {40, patch}, {41, patch}, {42, patch}, {43, mask},
		{48, RoomGraphic::kPackedAnimation}, {49, RoomGraphic::kPackedAnimation}};
	static const Bank lookout[] = {{4, patch}, {5, patch}, {6, mask}, {11, mask}, {12, mask}, {13, mask},
		{20, anim}, {22, anim}, {24, anim}, {30, anim}, {32, anim}, {36, anim}, {38, anim},
		{40, RoomGraphic::kPackedAnimation}, {41, RoomGraphic::kPackedAnimation}, {42, RoomGraphic::kPackedAnimation},
		{43, RoomGraphic::kPackedAnimation}, {44, RoomGraphic::kPackedAnimation}, {45, anim},
		{49, RoomGraphic::kPackedAnimation}, {50, RoomGraphic::kPackedAnimation}};
	const RoomGraphic::Format packed = RoomGraphic::kPackedAnimation;
	static const Bank flashback[] = {{4, anim}, {6, anim}, {8, anim}, {10, anim}, {12, anim}, {14, patch}, {15, patch},
		{16, patch}};
	static const Bank seaLock[] = {{4, patch}, {5, patch}, {6, mask}, {7, mask}, {8, patch}, {9, mask}, {10, packed},
		{11, packed}, {12, patch}, {13, anim}, {15, anim}, {17, anim}, {19, anim}, {21, anim},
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
		{32, packed}, {33, packed}, {34, patch}, {46, packed}, {47, packed}, {48, packed}, {49, packed},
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
	case kGlobe: return loadGlobeFrames();
	case kLookout: banks = lookout; count = ARRAYSIZE(lookout); break;
	default: return false;
	}
	for (uint i = 0; i < count; ++i) {
		const Bank &bank = banks[i];
		if (!_graphics[bank.chunk].load(_archive, bank.chunk, bank.format))
			return false;
	}
	return true;
}

bool RunawayEngine::loadBackground(uint chunk) {
	Common::Array<byte> pixels;
	_backgroundChunk = chunk;
	const bool closeup = (_room->id == kCabin && chunk == 31) || (_room->id == kLaunch && chunk == 20);
	const uint width = closeup ? kRunawayScreenWidth : _room->width;
	return _archive.readVariableChunk(chunk, pixels) && decodeRunawaySurface(pixels, width, _room->height, _background);
}

bool RunawayEngine::loadRoom(uint entry, bool restore) {
	const uint chapter = _room ? _room->id / 1000 : 1;
	_room = findRoom(entry);
	if (!_room)
		return false;
	if (!_demo && chapter != _room->id / 1000) {
		_itemZoom = RoomGraphic();
		_portraitIdleBank = 0;
		_cursorTile = _outfit = -1;
		if (!loadUI())
			return false;
	}
	const Common::Path path(Common::String::format("RESOURCE.%c%02u", _demo ? 'W' : chapterSix() ? 'E' : chapterFive() ? 'D' : 'A', (_room->id % 1000) / 10));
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
	if (!loadRunawayMask(*source, _room->width, _room->height, _mask, _maps, maskChunk) ||
			(_room->id != kGlobe && (!source->readVariableChunk(maskChunk + 2, _routes) || _routes.size() != 51 * 51 * (80 + 49))))
		return false;
	if (entry == 2062) {
		const byte banks[] = {16, 18, 22, 24};
		for (uint chunk : banks) {
			if (!_graphics[chunk].load(_archive, chunk, RoomGraphic::kAnimation))
				return false;
		}
	}
	if (_room->id != kCockpit && _room->id != kGlobe) {
		const int outfit = _room->id == kPlane || _room->id == kCabin ? 0 : _room->id == kShelter ? 303 : 101;
		if (_outfit != outfit && !_actor.loadTurtle(_demo ? 2 : chapterSix() ? 5 : chapterFive() ? 4 : 1, outfit))
			return false;
		_outfit = outfit;
	}
	if (_room->id == kTreasure) {
		memcpy(_treasureZones, _maps.data(), sizeof(_treasureZones));
		if (!restore)
			setFlag(kGallery);
		setTreasureLevel();
	}
	if (_room->id == kQuicksand) {
		memcpy(_quicksandZones, _maps.data(), sizeof(_quicksandZones));
		setQuicksandLevel(restore ? flag(kUpperLevel) != 0 : entry == 1112);
	}
	if (_room->id == kTank) {
		memcpy(_tankZones, _maps.data(), sizeof(_tankZones));
		if (!restore)
			setFlag(kUpperWalkway, entry == 4140);
		setTankLevel();
	}
	_entry = entry;
	_commandDelay = _roomTime = _roomAnimTick = _npcHold = _overlay = _overlayFrame = _riverFrame = _splashFrame = 0;
	_npcFrame = _room->id == kRiver && flag(kMadeHole) ? 61 : 0;
	if (_room->id == kSeaLock) {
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
	_offerGrog = _room->id == kOffice && randomVariant(2);
	_doorDirection = 0;
	_npcDirection = 1;
	_npcTalking = _endingCloseup = _bodyIdle = false;
	_idleHead.reset(0);
	_idleBody.reset(0);
	_animation = _heldAnimation = 0;
	_hovered = _pendingAction = _selected = 0;
	_inventory = _alternate = _dialogue = false;
	_shownItem = _zoomDirection = _portraitFrame = _portraitPose = _portraitDirection = 0;
	_portraitTick = _portraitRest = _portraitBlink = _portraitIdleStart = 0;
	_walk.clear();
	_choices.clear();
	_audio.stopSpeech();
	_speechIndex = -1;
	_subtitle.clear();
	if ((entry != 2061 && entry != 1103) || restore)
		_audio.roomSound(entry == 2062 ? 0 : _room->id);
	if (!restore)
		enter(entry);
	debugC(1, kDebugScene, "Runaway 2: entered scene %u", entry);
	return true;
}

void RunawayEngine::enter(uint entry) {
	if (!_demo) {
		if (chapterSix())
			enterChapterSix(entry);
		else if (chapterFive())
			enterChapterFive(entry);
		else
			enterChapterOne(entry);
		_walk.reset(_position);
		updateCamera();
		return;
	}
	switch (entry) {
	case 2061:
		_position = Common::Point(560, 463);
		_facing = 1;
		movie(2);
		movie(0);
		_commands.push({kRoomSound, 0});
		say(60, 0);
		reply(60, 1);
		approach(560, 485, 4);
		say(60, 2);
		break;
	case 2060:
		_position = Common::Point(-200, 590);
		_facing = 1;
		_audio.playEffect(95);
		approach(130, 560, 1);
		break;
	case 2063:
		_position = Common::Point(560, 463);
		_facing = 1;
		say(70);
		reply(70, 1);
		say(70, 2);
		reply(70, 3);
		approach(560, 463, 4);
		say(70, 4);
		goTo(2062);
		break;
	case 2062:
		_position = Common::Point(560, 463);
		animate(16, 156, 156);
		reply(71);
		say(71, 1);
		animate(16, 157, 193);
		say(55, 7);
		animate(18, 95, 139);
		movie(24);
		animate(22, 0, 0);
		reply(71, 2);
		say(71, 3);
		animate(24, 14, 28);
		animate(24, 29, 87, true);
		reply(71, 4);
		animate(24, 88, 98, true);
		say(80, 51);
		movie(14);
		movie(1);
		goTo(0);
		break;
	case 2070: case 2071: case 2072:
		_position = entry == 2070 ? Common::Point(600, 568) : entry == 2071 ? Common::Point(585, 609) : Common::Point(640, 524);
		_facing = entry == 2072 ? 5 : 1;
		if (entry == 2071 && flag(kWazowskiAway) && !flag(kBearGone)) {
			setFlag(kWazowskiAway, 0);
		}
		if (entry == 2071) {
			approach(640, 570, 1);
		} else if (entry == 2072) {
			effect(95);
			animate(25, 0, 31);
		}
		break;
	case 2080: case 2081: case 2082:
		_position = entry == 2080 ? Common::Point(418, 531) : entry == 2081 ? Common::Point(0, 540) : Common::Point(1465, 749);
		_facing = entry == 2080 ? 7 : entry == 2081 ? 3 : 5;
		if (entry == 2081) {
			approach(200, 590, 3);
		} else if (entry == 2082 && !flag(kMetWazowski)) {
			approach(418, 531, 7);
			perform(314);
		} else if (entry == 2082) {
			approach(1345, 595, 5);
		}
		break;
	case 2030: case 2031:
		_position = entry == 2030 ? Common::Point(819, 435) : Common::Point(1726, 579);
		_facing = entry == 2030 ? 5 : 7;
		if (entry == 2031)
			approach(1621, 537, 7);
		if (!flag(kVisitedRiver))
			say(0);
		setFlag(kVisitedRiver);
		break;
	}
	_walk.reset(_position);
	updateCamera();
}

void RunawayEngine::updateCamera() {
	if (_room->id == kCabin && !flag(kFree)) {
		_camera = Common::Point(448, 0);
		return;
	}
	const auto &limits = _room->cameraLimits;
	_camera.x = CLIP<int>(_position.x - 512, limits.left, limits.right);
	if (_room->id == kQuicksand)
		_camera.y = flag(kUpperLevel) ? 0 : 400;
	else if (_room->id == kBalcony)
		_camera.y = limits.bottom;
	else
		_camera.y = CLIP<int>(_position.y - 400, limits.top, limits.bottom);
}

int RunawayEngine::actorHeight(Common::Point p) const {
	switch (_room->id) {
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
		const byte zone = _maps[_mask[CLIP<int>(p.y, 0, _room->height - 1) * _room->width + CLIP<int>(p.x, 0, _room->width - 1)]];
		if (zone < 12)
			return 172.6667f + p.y * 0.2280702f;
		return zone < 14 ? 441.8759f - p.y * 0.4413793f : 506.0976f - p.y * 0.3414634f;
	}
	default: return 455;
	}
}

void RunawayEngine::walk(Common::Point target, byte facing, bool scripted) {
	RunawayWalkMap map(_room->width, _room->height, _mask, _maps, &_routes, 51);
	if (!scripted && !map.projectToFloor(target))
		return;
	_walk.findPath(map, target);
	for (auto &point : _walk.waypoints())
		point.scale = MAX(1, actorHeight(point.position)) / 455.0f;
	_walk.start(_facing, facing, MAX(1, actorHeight(_position)) / 455.0f);
}

const Hotspot *RunawayEngine::hotspot(byte id) const {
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
	if (!_room || _inventory || _dialogue || mouse.y < kRunawayViewportTop || mouse.y >= kRunawayViewportTop + kRunawayViewportHeight)
		return 0;
	const int x = mouse.x + _camera.x, y = mouse.y + _camera.y - kRunawayViewportTop;
	if (x < 0 || y < 0 || x >= (int)_room->width || y >= (int)_room->height)
		return 0;
	const byte id = _maps[256 + _mask[y * _room->width + x]];
	if (chapterSix())
		return chapterSixHotspot(id);
	if (chapterFive())
		return chapterFiveHotspot(id);
	if (!_demo)
		return chapterOneHotspot(id);
	switch (_room->id) {
	case kShelter:
		if (id == 3 && flag(kTookOil)) return 0;
		if (id == 6 && flag(kTookKnife)) return 0;
		if (id == 21) return flag(kTookKnife) ? 17 : 6;
		if (id == 4 && flag(kTookStick)) return 0;
		if (id == 24) return flag(kTookStick) ? 2 : 4;
		if (id == 22 || id == 23) return 7;
		break;
	case kOutside:
		if (id == 16) return flag(kCutHead) ? 0 : 6;
		if (id == 9 && flag(kTookSaw)) return 11;
		if (id == 8 && flag(kTookBleach)) return 0;
		break;
	case kRiver:
		if (id == 6 && !flag(kMadeHole)) return 8;
		if (id == 7 && (!flag(kBearGone) || flag(kTookClaw))) return 8;
		if (id == 5 || id == 9) return flag(kMadeHole) && !flag(kBearGone) ? 5 : id == 9 ? 4 : 0;
		break;
	case kLookout:
		if (id == 2 && flag(kTookBottle)) return 0;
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

const ItemAction *RunawayEngine::itemAction(byte id) const {
	for (uint i = 0; i < _room->itemCount; ++i) {
		const ItemAction &entry = _room->items[i];
		if (entry.hotspot == id && (!entry.item || entry.item == _selected))
			return &entry;
	}
	return nullptr;
}

void RunawayEngine::perform(uint action) {
	if ((chapterFive() || chapterSix()) && action == 1) {
		refuseItem();
		return;
	}
	if (_room->action(*this, action))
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
		graphic.draw(_screen, Common::Point(offsetX - _camera.x, kRunawayViewportTop + offsetY - _camera.y), frame % graphic.frameCount(), &_background);
}

void RunawayEngine::drawRoom() {
	if (_room->id == kLaunch && _backgroundChunk == 20) {
		_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, _background.getBounds());
		drawGraphic(21, _animation ? _animationFrame : _speechIndex >= 0 && !_npcSpeaking ? _audio.mouth(_system->getMillis() - _speechStart) : 0);
		return;
	}
	if (_room->id == kCabin && _backgroundChunk == 31) {
		// The shackles close-up fills the viewport regardless of the cabin scroll position.
		_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, _background.getBounds());
		return;
	}
	const Common::Rect view(_camera.x, _camera.y, _camera.x + kRunawayScreenWidth, _camera.y + kRunawayViewportHeight);
	_screen.copyRectToSurface(_background, 0, kRunawayViewportTop, view);
	const uint tick = _roomTime / 80;
	switch (_room->id) {
	case kFlashback: case kSeaLock: case kWheelhouse: case kWorkshop: case kDeck: case kHallway:
	case kStairwell: case kTank: case kInterview: case kDive: case kLaunch:
		drawChapterFive();
		break;
	case kCabin: case kBalcony: case kPassage: case kOffice: case kTreasure: case kGlobe:
		drawChapterSix();
		break;
	case kPlane: drawPlane(); break;
	case kCockpit: drawCockpit(); break;
	case kJungle: drawJungle(); break;
	case kQuicksand: drawQuicksand(); break;
	case kBridge: drawBridge(); break;
	case kShelter:
		drawGraphic(12);
		if (flag(kTookOil)) drawGraphic(13);
		if (flag(kTookKnife)) drawGraphic(14);
		if (flag(kTookStick)) drawGraphic(15);
		drawGraphic(7, tick);
		if (_entry == 2062) {
			drawShelterEnding();
			drawGraphic(4);
			break;
		}
		drawGraphic(9, _npcFrame == 63 && _npcSpeaking && _speechIndex >= 0 ? 63 + _audio.mouth(_system->getMillis() - _speechStart) : _npcFrame);
		drawActor();
		if (_position.y < 495) drawGraphic(5);
		drawGraphic(4);
		break;
	case kOutside: {
		const uint animation = _animation ? _animation : _heldAnimation;
		const bool roomAnimation = animation && animation != kReachAnimation;
		const bool behindTruck = _position.y < (roomAnimation ? 470 : 471);
		drawGraphic(6, tick);
		drawGraphic(4, tick);
		if (_animation == 22)
			drawGraphic(8, CLIP<int>(_animationFrame - 8, 0, 26));
		else if (_animation == 25)
			drawGraphic(8, MAX<int>(0, 26 - _animationFrame));
		else
			drawGraphic(8);
		if (!behindTruck) drawGraphic(14);
		if (flag(kCutHead)) drawGraphic(39);
		if (flag(kTookSaw)) drawGraphic(38);
		if (flag(kTookBleach)) drawGraphic(42);
		drawActor();
		// The chainsaw cels include the moose. Only the truck is in front of them.
		if (behindTruck && !roomAnimation) drawGraphic(flag(kCutHead) ? 43 : 34);
		if (_position.y < 550) drawGraphic(10);
		if (_position.x < 641 && _position.y < 526) drawGraphic(24);
		if (behindTruck) {
			if (roomAnimation) drawGraphic(11);
			drawGraphic(14);
			drawGraphic(28);
		}
		drawGraphic(40, 0, -25 - _camera.x / 2);
		drawGraphic(41, 0, 140 - _camera.x / 5);
		break;
	}
	case kRiver:
		drawGraphic(4, _riverFrame);
		drawGraphic(16, tick);
		drawGraphic(20, flag(kMadeHole));
		drawGraphic(24, flag(kBearGone) && !flag(kTookClaw));
		drawActor();
		if (flag(kMadeHole) && !flag(kBearGone))
			drawGraphic(39, _npcFrame);
		if (_splashFrame) drawGraphic(33, _splashFrame);
		if (_position.y < 350) drawGraphic(6);
		if (_position.y < 300) drawGraphic(7);
		if (_position.y < 400) drawGraphic(8);
		drawGraphic(29, 0, 400 - _camera.x / 2);
		drawGraphic(30, 0, 120 - _camera.x / 6);
		drawGraphic(31, 0, 20 - _camera.x / 6);
		break;
	case kLookout:
		drawGraphic(6);
		drawGraphic(38, tick % 8);
		drawGraphic(36, tick);
		drawGraphic(30, flag(kGaveDisguise) && !flag(kWazowskiAway));
		drawGraphic(32, !flag(kWazowskiAway));
		drawGraphic(20, !flag(kTookBottle));
		drawGraphic(24, 1);
		if (_position.y < 496) drawActor();
		if (_animation == 47 || _heldAnimation == 47)
			drawGraphic(47, _animation == 47 ? _animationFrame : _heldFrame);
		else if (!flag(kWazowskiAway)) {
			const bool speaking = _npcFrame == 170 && _speechIndex >= 0 && _npcSpeaking;
			drawGraphic(45, speaking ? 248 + _audio.mouth(_system->getMillis() - _speechStart) : _npcFrame);
			if (_npcFrame == 170 && _npcHold == 1 && !speaking)
				drawGraphic(45, 257);
		}
		drawGraphic(22, _npcFrame >= 58 && _npcFrame <= 126 ? 0 : 1);
		if (_overlay)
			drawGraphic(_overlay, _overlayFrame);
		if (_position.y >= 496) drawActor();
		if (_position.y < 460) drawGraphic(12);
		if (_position.y < 495) drawGraphic(13);
		drawGraphic(11);
		drawGraphic(4, 0, 5 - _camera.x / 4);
		drawGraphic(5, 0, 25 - _camera.x / 4);
		break;
	}
}

void RunawayEngine::drawActor() {
	const uint animation = _animation ? _animation : _heldAnimation;
	const bool chainsawSpeech = (_room->id == kRiver && animation == 22 && (_heldFrame == 257 || _heldFrame == 281)) ||
		(_room->id == kOutside && animation == 48 && _heldFrame == 64);
	if (!_animation && _speechIndex >= 0 && chainsawSpeech) {
		drawGraphic(animation, _heldFrame + _audio.mouth(_system->getMillis() - _speechStart));
		return;
	}
	if (animation && animation != kReachAnimation && !(_room->id == kLookout && animation == 47)) {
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
	static const byte outsideLights[][3] = {{100,100,100}, {75,62,80}, {66,54,70}, {56,46,60}, {56,46,60}, {56,46,60}, {47,38,50}};
	const byte light = findRunawayLight(_position, _room->width, _mask, _maps);
	static const byte planeLights[][3] = {{100,100,100}, {70,60,70}, {65,55,65}, {60,50,60}, {55,45,55}};
	static const byte jungleLights[][3] = {{100,100,100}, {80,90,90}, {70,80,80}, {60,70,70}, {55,65,65}};
	static const byte sandLights[][3] = {{100,100,100}, {60,65,65}, {70,75,75}, {72,76,76}, {74,77,77}};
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
	else if (_room->id == kShelter && light < ARRAYSIZE(shelterLights))
		memcpy(params.light, shelterLights[light], 3);
	else if (_demo && light < ARRAYSIZE(outsideLights))
		memcpy(params.light, outsideLights[light], 3);
	if (_room->id == kLookout && light == 1) {
		params.light[1] = 66;
		params.light[2] = 75;
	}
	int head = _idleHead.frame() ? _idleHead.frame() : -1;
	if (_speechIndex >= 0 && !_npcSpeaking && !_walk.active())
		head = _audio.mouth(_system->getMillis() - _speechStart);
	bool ready;
	if (_animation == kReachAnimation) {
		const uint frame = _reverseReach ? MIN(_animationFrame, _animationLast - _animationFrame) : _animationFrame;
		ready = _actor.setActionFrame(frame);
	} else {
		ready = _bodyIdle || _actor.setFrame(_facing, _walk.frame(), head);
	}
	if (ready)
		_actor.draw(_screen, params, _mask, _maps);
}

Common::U32String RunawayEngine::hotspotName(byte id) const {
	if (_room->id == kWorkshop) {
		if (id == 6 && flag(kSawDevice)) return Common::U32String(chapterFiveItem(kMagnets));
		if (id == 7 && flag(kAskedSub)) return Common::U32String("MINI-SUB");
	} else if (_room->id == kHallway && id == 2 && flag(kMetSaturn)) {
		return Common::U32String("SATURN'S ROOM");
	}
	if (_room->id == kCabin) {
		if (id == 1 && flag(kSawBalcony)) return Common::U32String("BALCONY");
		if (id == 7 && flag(kDrawersOpen)) return Common::U32String("DRAWERS");
		if (id == 15 && flag(kMetCamille)) return Common::U32String("MADEMOISELLE CAMILLE");
		if (id == 16 && flag(kFlask) == 1) return Common::U32String(chapterSixItem(kDragonTongue));
	} else if (_room->id == kPassage) {
		if (id == 2 && flag(kMetHound)) return Common::U32String("HUSKY HOUND'S OFFICE");
		if (id == 4 && flag(kVisitedHold)) return Common::U32String("TREASURE HOLD");
	} else if (_room->id == kTreasure) {
		if (id == 3 && flag(kSawFunnel)) return Common::U32String("FUNNEL");
		if (id >= 6 && id <= 11 && (flag(kPortraits) & (1 << (id - 6)))) {
			static const char *const portraits[] = {
				"PORTRAIT OF THE NAKAYAMA ROGUE", "PORTRAIT OF THE DRAGON QUEENS",
				"PORTRAIT OF THE INFAMOUS BARON VON KORDSMEIER", "PORTRAIT OF ALPHALPHUS PRIMUS",
				"PORTRAIT OF SMOKEY R. PLANTENBERG", "PORTRAIT OF ANDREA SPYDER"
			};
			return Common::U32String(portraits[id - 6]);
		}
	}
	if (_room->id == kCockpit && id == 6 && flag(kLeverPulls))
		return Common::U32String("HATCH LEVER");
	if (_room->id == kOutside) {
		if (id == 8 && flag(kSawBleach))
			id = 17;
		else if (id == 6 && flag(kCutHead))
			id = 16;
	}
	const Hotspot *spot = hotspot(id);
	if (!spot)
		return Common::U32String();
	if (_strings.language() == Common::EN_ANY)
		return Common::U32String(spot->name);
	const Common::U32String name = _strings.hotspotName(_room->id, id);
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
