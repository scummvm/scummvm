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

void RunawayEngine::skipChapterOneIntro() {
	// The original skip destination is the cabin, after checking on Otto.
	_commands.clear();
	_animation = _heldAnimation = 0;
	_headMovement = RunawayHeadMovement();
	_walk.clear();
	_audio.stopSpeech();
	_speechIndex = -1;
	_subtitle.clear();
	goTo(1104);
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
		{8, 1944, 50, 2}, {8, 2200, 50, 3}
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
		_commands.push({kPortraitPose, 3});
		variant = 1;
		break;
	case kBag:
		sayGlobal(52, flag(kSearchedBag) ? 2 : 0);
		beginInventoryAction(0, 0, 5);
		if (!flag(kSearchedBag)) {
			hideItem(false);
			showItem(kKey);
			changeFlag(kSearchedBag);
			variant = 1;
		} else {
			variant = 3;
		}
		endInventoryAction();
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
	if ((first == kStrap && second == kBranch) || (first == kMagnifier && second == kTool))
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
			delay(200);
			setFlag(kSawValve);
		}
		if (first == kWater) {
			const uint variant = flag(kFilledWater) ? 2 : 0;
			sayGlobal(71, variant);
			beginInventoryAction(120, 255, variant ? 5 : 11);
			changeFlag(kFilledWater);
			changeFlag(kPuppyWater);
			showItem(kPuppy);
			endInventoryAction();
			sayGlobal(71, variant + 1);
		} else {
			sayGlobal(72, 1);
			beginInventoryAction(121, 255, 11);
			changeFlag(kPuppyWhiskey);
			changeFlag(kUsedWhiskey);
			showItem(kPuppy);
			endInventoryAction();
			sayGlobal(72, 2);
		}
	} else if (first == kGlass && second == kGoggles && !flag(kCutStrap)) {
		if (!flag(kCutBranch))
			_commands.push({kPortraitPose, 2});
		sayGlobal(flag(kCutBranch) ? 75 : 74);
		beginInventoryAction(125, 255, 11);
		changeFlag(kCutStrap);
		showItem(kStrap);
		endInventoryAction();
		sayGlobal(75, 1);
	} else if (first == kGlass && second == kBranch && !flag(kCutBranch)) {
		_commands.push({kPortraitPose, 2});
		sayGlobal(74, flag(kCutStrap));
		beginInventoryAction(127, 255, 11);
		changeFlag(kCutBranch);
		showItem(kBranch);
		endInventoryAction();
		sayGlobal(74, 2);
	} else if (first == kBranch && second == kStrap) {
		if (!flag(kCutBranch)) {
			sayGlobal(76);
			return;
		}
		sayGlobal(76, 1);
		beginInventoryAction(122, 255, 11);
		queueTake(kBranch);
		queueTake(kStrap);
		showItem(kSlingshot);
		endInventoryAction();
		sayGlobal(76, 2);
	} else if (first == kTool && second == kMagnifier) {
		if (!flag(kNeedHandle)) {
			sayGlobal(83, randomVariant(2));
			return;
		}
		sayGlobal(77);
		beginInventoryAction(123, 179, 7);
		queueTake(kTool);
		changeFlag(kExtendedHandle);
		showItem(kMagnifier);
		endInventoryAction();
		sayGlobal(77, 1);
	} else if (first == kGlass && second == kKey) {
		if (flag(kFiledKey)) {
			sayGlobal(73, 2);
			return;
		}
		if (!flag(kTriedWeld)) {
			sayGlobal(80);
			return;
		}
		sayGlobal(73);
		beginInventoryAction(126, 255, 7);
		changeFlag(kFiledKey);
		showItem(kKey);
		endInventoryAction();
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
		else if ((first == kGlass || first == kTool) && second == kMonkey)
			sayGlobal(82);
		else if (_restoredContent && (first == kGlass || second == kGlass))
			sayGlobal(first == kTool || second == kTool ? 81 : 80);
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
