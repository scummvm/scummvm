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

#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

void RunawayEngine::enterChapterOne(uint entry) {
	switch (_room->id) {
	case kPlane: enterPlane(entry); break;
	case kCockpit: enterCockpit(entry); break;
	case kJungle: enterJungle(entry); break;
	case kQuicksand: enterQuicksand(entry); break;
	case kBridge: enterBridge(); break;
	default: break;
	}
}

void RunawayEngine::chapterOneCues(uint first, uint last) {
	static const FootstepCue steps[] = {
		{kPlane, 10, 2, 967, 364, {9}},
		{kPlane, 14, 2, 228, 240, {10, 21, 29, 40, 51}},
		{kPlane, 16, 2, 228, 240, {9, 20, 29, 37}},
		{kPlane, 22, 2, 546, 400, {10, 12, 19, 21, 23, 30, 62, 65, 69, 72, 79, 84, 91, 101}},
		{kCockpit, 4, 2, -1, 0, {13, 15}},
		{kCockpit, 32, 2, 512, 0, {6, 59, 65}},
		{kJungle, 11, 1, -1, 0, {8}},
		{kJungle, 16, 1, -1, 0, {18, 96, 110, 113, 138}},
		{kJungle, 18, 1, -1, 0, {42, 55}},
		{kJungle, 20, 1, -1, 0, {26, 35}},
		{kJungle, 24, 1, -1, 0, {21, 43}},
		{kQuicksand, 8, 1, -1, 0, {46, 48, 63}},
		{kQuicksand, 10, 1, -1, 0, {5, 11, 16, 18, 33, 41, 46}},
		{kQuicksand, 12, 1, -1, 0, {1, 3}},
		{kQuicksand, 18, 1, -1, 0, {38, 41, 50, 53, 120, 132}},
		{kQuicksand, 20, 1, 670, 0, {7, 17}},
		{kQuicksand, 22, 1, -1, 0, {7, 15}},
		{kQuicksand, 24, 1, -1, 0, {14}},
		{kQuicksand, 30, 1, -1, 0, {16, 29, 31, 40, 47}},
		{kBridge, 16, 1, -1, 0, {5, 40}},
		{kBridge, 18, 1, -1, 0, {147, 155}},
		{kBridge, 18, 4, -1, 0, {167, 189, 213}}
	};
	playFootstepCues(steps, ARRAYSIZE(steps), first, last);
}

uint32 RunawayEngine::chapterOneMovieLine(uint index, uint frame) const {
	// Movie dialogue is stored with the room's regular speech samples.
	struct Cue {
		byte movie;
		uint16 frame;
		byte row, variant;
	};
	static const Cue cues[] = {
		{1, 455, 1, 14}, {2, 308, 1, 6},
		{3, 31, 20, 2}, {4, 31, 20, 2}, {5, 31, 20, 2},
		{6, 180, 19, 7}, {8, 1214, 50, 0}, {8, 1872, 50, 1},
		{8, 1944, 50, 2}, {8, 2200, 50, 3}, {9, 10, 1, 0}
	};
	const uint32 base = _room->id * 10000U;
	if (index == 2 && frame == 395)
		return base + 1000 + (flag(kAttacked) ? 90 : 70);
	if (index == 7 && frame == 180)
		return base + 19000 + (flag(kSawBag) ? 50 : 20);
	for (const Cue &cue : cues) {
		if (index == cue.movie && frame == cue.frame)
			return base + cue.row * 1000 + cue.variant * 10;
	}
	return 0;
}

byte RunawayEngine::chapterOneHotspot(byte id) const {
	switch (_room->id) {
	case kPlane:
		if ((id == 5 && flag(kTookGlass)) || (id == 6 && flag(kTookClip) && !_restoredContent))
			return 0;
		break;
	case kCockpit:
		if (id == 13)
			return 6;
		if (id == 8 || id == 9) {
			if (!flag(kGloveOpen))
				return 2;
			if (flag(id == 8 ? kTookWhiskey : kTookBinoculars))
				return 2;
		}
		break;
	case kJungle:
		if (id == 10)
			return has(kLicense) ? 4 : 7;
		if ((id == 4 && !has(kLicense)) || (id == 6 && !flag(kLeverPulls)) ||
				(id == 8 && !flag(kPlacedLens)))
			return 0;
		break;
	case kQuicksand:
		if (flag(kUpperLevel)) {
			if (id == 1 || id == 11)
				return 5;
			if (id == 8 || id == 9)
				return 0;
		} else {
			if (id == 5)
				return 0;
			if (id == 11)
				return 8;
		}
		if (id == 6 && flag(kTookGoggles))
			return 2;
		if (id == 7 && flag(kCaughtMonkey) && !(_restoredContent && _selected == kPuppy))
			return 0;
		break;
	default:
		break;
	}
	return hotspot(id) ? id : 0;
}

const char *RunawayEngine::chapterOneCaption(byte id, bool use) const {
	switch (_room->id) {
	case kPlane:
		if (id == 1 && !use && (flag(kSawDoor) || flag(kEnteredJungle)))
			return "LOOK AT THE JUNGLE";
		if (id == 3 && flag(kUnlocked))
			return use ? "TAKE ITEMS OUT OF THE COMPARTMENT" : "LOOK INSIDE THE COMPARTMENT";
		if (id == 4 && use && flag(kSearchedBoxes))
			return "GET CAPOTE THE PUPPY";
		break;
	case kCockpit:
		if (id == 1 && !use)
			return "LOOK AT PASSENGER CABIN";
		if (id == 2 && use && flag(kGloveOpen))
			return "CLOSE #";
		if (id == 6 && use && flag(kLeverPulls)) {
			if (flag(kLeverFixed))
				return "REMOVE CLIP FROM LEVER";
			return flag(kLeverOpen) ? "CLOSE FRONT HATCH OF THE HYDROPLANE" : "OPEN FRONT HATCH OF THE HYDROPLANE";
		}
		break;
	case kJungle:
		if (id == 3 && use && flag(kTookRightPath))
			return "GO TO THE QUICKSAND AREA";
		if (id == 6 && flag(kLeverOpen))
			return use ? "CLOSE HATCH" : "LOOK INSIDE OF HATCH";
		break;
	case kQuicksand:
		if (id == 1 && use && flag(kCrossed))
			return "CLIMB TO THE LEDGE";
		if (id == 5 && !use)
			return "LOOK DOWN";
		if (id == 6 && !flag(kSawGoggles))
			return use ? "GRAB FLOATING OBJECT FROM THE QUICKSAND" : "LOOK AT FLOATING OBJECT IN QUICKSAND";
		if (id == 6)
			return use ? "GET OTTO'S GOGGLES" : "LOOK AT OTTO'S GOGGLES";
		break;
	default:
		break;
	}
	return nullptr;
}

const char *RunawayEngine::chapterOneItem(byte id) const {
	static const char *const names[] = {
		"", "PIECE OF AMBER", "OTTO'S PILOT LICENSE", "OTTO'S BAG", "KEY",
		"BOTTLE OF WHISKEY", "TANK OF WATER", "SNOW SHOES", "CAPOTE THE PUPPY",
		"SHARD OF GLASS", "ANTI-SLIPPAGE SPRAY", "BINOCULARS", "OTTO'S GOGGLES",
		"BRANCH", "MONKEY", "HAIR CLIP", "SLINGSHOT", "TOOL", "MAGNIFYING GLASS",
		"STRAP OF OTTO'S GOGGLES"
	};
	if (id == kBranch && flag(kCutBranch))
		return "CUT BRANCH";
	if (id == kMagnifier && flag(kExtendedHandle))
		return "LENGTHENED MAGNIFYING GLASS";
	return id < ARRAYSIZE(names) ? names[id] : "";
}

uint RunawayEngine::chapterOneFrame(byte id) const {
	static const byte frames[] = {0, 0, 17, 24, 11, 1, 20, 6, 4, 9, 8, 10, 2, 14, 16, 7, 18, 5, 3, 21};
	switch (id) {
	case kKey: return flag(kFiledKey) ? 13 : flag(kWeldedKey) ? 12 : 11;
	case kMagnifier: return flag(kExtendedHandle) ? 23 : 3;
	case kGoggles: return flag(kCutStrap) ? 15 : 2;
	case kBranch: return flag(kCutBranch) ? 19 : 14;
	case kWhiskey: return flag(kUsedWhiskey) ? 22 : 1;
	default: return id < ARRAYSIZE(frames) ? frames[id] : 0;
	}
}

void RunawayEngine::inspectChapterOne(Item item) {
	showItem(item);
	uint variant = 0;
	switch (item) {
	case kLicense:
		sayGlobal(51);
		variant = 1;
		break;
	case kBag:
		if (!flag(kSearchedBag)) {
			sayGlobal(52);
			hideItem(false);
			showItem(kKey);
			setFlag(kSearchedBag);
			variant = 1;
		} else {
			sayGlobal(52, 2);
			variant = 3;
		}
		break;
	case kKey:
		if (flag(kFiledKey))
			variant = 5;
		else if (flag(kWeldedKey))
			variant = flag(kTriedWeld) ? 4 : 3;
		else if (flag(kTriedKey))
			variant = 1 + randomVariant(2);
		break;
	case kWhiskey:
		variant = randomVariant(2) ? 2 : flag(kUsedWhiskey);
		break;
	case kWater:
		variant = flag(kFilledWater) ? randomVariant(2) : 0;
		break;
	case kPuppy:
		if (flag(kPuppyWhiskey) || flag(kPuppyWater)) {
			if (randomVariant(100) >= 30)
				variant = flag(kPuppyWhiskey) ? 4 : 3;
		} else if (!flag(kSawValve)) {
			variant = 1;
			setFlag(kSawValve);
		} else if (flag(kCaughtMonkey)) {
			if (randomVariant(100) >= 80)
				variant = randomVariant(2) ? 5 : 2;
		} else if (randomVariant(100) < 40) {
			variant = flag(kFilledWater) ? 2 : 1;
		} else {
			variant = randomVariant(2) ? 5 : 0;
		}
		break;
	case kSpray:
		variant = flag(kSprayed) ? randomVariant(2) : 0;
		break;
	case kGoggles:
		variant = flag(kCutStrap) ? 2 + randomVariant(2) : randomVariant(2);
		break;
	case kBranch:
		variant = flag(kCutBranch) ? 2 : randomVariant(2);
		break;
	case kSlingshot:
		variant = has(kBag);
		break;
	case kMagnifier:
		variant = flag(kExtendedHandle) ? 1 + randomVariant(2) : 0;
		break;
	case kAmber: case kGlass: case kMonkey: case kTool:
		variant = randomVariant(2);
		break;
	default:
		break;
	}
	sayGlobal(49 + item, variant);
	hideItem(false);
}

void RunawayEngine::combineChapterOne(Item first, Item second) {
	if (first > second)
		SWAP(first, second);

	if ((first == kWhiskey || first == kWater) && second == kPuppy) {
		if (flag(kCaughtMonkey)) {
			sayGlobal(71, 6);
			return;
		}
		if (flag(kPuppyWater) || flag(kPuppyWhiskey)) {
			sayGlobal(71, flag(kPuppyWater) || first == kWhiskey ? 4 : 5);
			return;
		}
		if (first == kWhiskey && !flag(kFilledWater)) {
			sayGlobal(72);
			return;
		}
		if (!flag(kSawValve)) {
			sayGlobal(57, 1);
			setFlag(kSawValve);
		}
		if (first == kWater) {
			const uint variant = flag(kFilledWater) ? 2 : 0;
			sayGlobal(71, variant);
			effect(120);
			setFlag(kFilledWater);
			setFlag(kPuppyWater);
			showItem(kPuppy, 1);
			sayGlobal(71, variant + 1);
		} else {
			sayGlobal(72, 1);
			effect(121);
			setFlag(kPuppyWhiskey);
			setFlag(kUsedWhiskey);
			showItem(kPuppy, 1);
			sayGlobal(72, 2);
		}
	} else if (first == kGlass && second == kGoggles && !flag(kCutStrap)) {
		sayGlobal(flag(kCutBranch) ? 75 : 74);
		effect(125);
		changeFlag(kCutStrap);
		showItem(kStrap);
		sayGlobal(75, 1);
	} else if (first == kGlass && second == kBranch && !flag(kCutBranch)) {
		sayGlobal(74, flag(kCutStrap));
		effect(127);
		changeFlag(kCutBranch);
		showItem(kBranch);
		sayGlobal(74, 2);
	} else if (first == kBranch && second == kStrap) {
		if (!flag(kCutBranch)) {
			sayGlobal(76);
			return;
		}
		sayGlobal(76, 1);
		effect(122);
		take(kBranch);
		take(kStrap);
		showItem(kSlingshot);
		sayGlobal(76, 2);
	} else if (first == kTool && second == kMagnifier) {
		if (!flag(kNeedHandle)) {
			sayGlobal(83, randomVariant(2));
			return;
		}
		sayGlobal(77);
		effect(123);
		take(kTool);
		changeFlag(kExtendedHandle);
		showItem(kMagnifier);
		sayGlobal(77, 1);
	} else if (first == kKey && second == kGlass) {
		if (flag(kFiledKey)) {
			sayGlobal(73, 2);
			return;
		}
		if (!flag(kTriedWeld)) {
			sayGlobal(80);
			return;
		}
		sayGlobal(73);
		effect(126);
		changeFlag(kFiledKey);
		showItem(kKey);
		sayGlobal(73, 1);
	} else {
		if (first == kGlass && second == kBranch)
			sayGlobal(74, 3);
		else if (first == kGlass && second == kGoggles)
			sayGlobal(75, 2);
		else if (first == kWhiskey && second == kMonkey)
			sayGlobal(78);
		else if (first == kWater && second == kMonkey)
			sayGlobal(79);
		else if ((first == kGlass && second == kMonkey) || (first == kMonkey && second == kTool))
			sayGlobal(82);
		else if (_restoredContent && (first == kGlass || second == kGlass))
			sayGlobal(second == kTool ? 81 : 80);
		else if (_restoredContent && (first == kBinoculars || second == kBinoculars))
			sayGlobal(83, randomVariant(2));
		else
			refuseItem();
		return;
	}
	hideItem(false);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
