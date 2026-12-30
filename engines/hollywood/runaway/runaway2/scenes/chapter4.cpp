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

#include "hollywood/runaway/runaway2/cutscene.h"

namespace Hollywood {
namespace Runaway2 {

void RunawayEngine::inspectChapterFour(Item item) {
	uint variant;
	switch (item) {
	case kWallet:
		variant = (flag(kDeliveredSalmon) && flag(kDeliveredLeaf) && flag(kDeliveredSticks) && flag(kDeliveredMat) ? 2 : 0) + randomVariant(2);
		break;
	case kChainsaw:
		if (flag(kTookPlug))
			variant = has(kSparkPlug) ? 3 : 4 + randomVariant(2);
		else if (flag(kFueledSaw))
			variant = 2;
		else
			variant = flag(kCheckedSaw) ? randomVariant(2) : 0;
		setFlag(kCheckedSaw);
		break;
	case kGasTank:
		variant = flag(kFuelMix) == 1 ? 4 : flag(kFuelMix);
		if (variant == 2) {
			variant = flag(kCheckedMix) ? 1 + randomVariant(2) : 1;
			setFlag(kCheckedMix);
		}
		break;
	case kStick:
		if (flag(kCaughtSalmon) && flag(kTriedHood))
			variant = 7;
		else if (flag(kClawOnStick))
			variant = flag(kCaughtSalmon) ? 5 + randomVariant(2) : 4;
		else
			variant = (flag(kTriedFishing) ? 2 : 0) + randomVariant(2);
		break;
	case kBottle:
		variant = flag(kSwitchedBottles) ? 2 : randomVariant(2);
		break;
	case kKnife:
		variant = flag(kTookPlug) ? 2 : randomVariant(2);
		break;
	case kMooseHead:
		variant = flag(kHeadBleached) && flag(kHeadCut) ? randomVariant(2) : 0;
		break;
	case kBambooMat:
		variant = flag(kCheckedMat) < 2 ? flag(kCheckedMat) : randomVariant(2);
		if (flag(kCheckedMat) < 2)
			setFlag(kCheckedMat, flag(kCheckedMat) + 1);
		break;
	case kWhistle:
		variant = flag(kMetArchibald) == 2 ? randomVariant(2) : 0;
		break;
	case kFirewood:
		variant = has(kChopsticks) || flag(kDeliveredSticks) ? MIN<uint>(2, randomVariant(4)) : randomVariant(2);
		break;
	default:
		variant = randomVariant(2);
		break;
	}
	uint pose = 0;
	if ((item == kWhistle || item == kChopsticks) && !variant)
		pose = 3;
	else if (item == kWallet && variant == 2)
		pose = 1;
	showItem(item, pose);
	if (item == kGasTank && !flag(kFuelMix) && randomVariant(2))
		sayGlobal(19);
	else
		sayGlobal(99 + item, variant);
	hideItem(false);
}

void RunawayEngine::tryChainsawItem(Flag tried, uint line, uint variant) {
	if (!flag(tried)) {
		sayGlobal(line, variant);
		setFlag(tried);
		return;
	}
	const uint choice = randomVariant(5);
	if (choice < 3)
		sayGlobal(1, choice);
	else
		sayGlobal(choice == 3 ? 2 : 4);
}

void RunawayEngine::combineChapterFour(Item first, Item second) {
	// Only these combinations have the same action in both directions.
	if ((first == kStick && second == kClaw) || (first == kBleach && second == kMooseHead) ||
			(_demo && first == kMooseHead && second == kKnife))
		SWAP(first, second);
	if (first == kClaw && second == kStick) {
		if (flag(kCaughtSalmon)) {
			sayGlobal(120, 2);
			return;
		}
		if (!_demo && !flag(kTriedFishing)) {
			sayGlobal(25);
			return;
		}
		sayGlobal(120);
		beginInventoryAction(54, 153, 3);
		queueTake(kClaw);
		changeFlag(kClawOnStick);
		showItem(kStick);
		endInventoryAction();
		sayGlobal(120, 1);
		hideItem(false);
	} else if (first == kKnife && second == kMooseHead) {
		if (flag(kHeadCut)) {
			sayGlobal(134, 2);
		} else {
			sayGlobal(134);
			beginInventoryAction(139, 153, 13);
			changeFlag(kHeadCut);
			showItem(kMooseHead);
			endInventoryAction();
			sayGlobal(134, 1);
			hideItem(false);
		}
	} else if (first == kMooseHead && second == kBleach) {
		if (flag(kHeadBleached)) {
			sayGlobal(127, 2);
		} else {
			sayGlobal(127);
			beginInventoryAction(137, 204, 15);
			changeFlag(kHeadBleached);
			showItem(kMooseHead);
			endInventoryAction();
			sayGlobal(127, 1);
			hideItem(false);
		}
	} else if (_demo) {
		sayGlobal(1, randomVariant(3));
	} else if (first == kOilCan && second == kGasTank) {
		if (flag(kCheckedSaw))
			_commands.push({kPortraitPose, 3});
		if (flag(kFuelMix) == 1 && flag(kCheckedSaw)) {
			sayGlobal(133, 2);
			beginInventoryAction(135, 255, 19);
			changeFlag(kFuelMix, 2);
			endInventoryAction();
			_commands.push({kPortraitPose, 2});
			sayGlobal(133, 3);
		} else {
			static const byte variants[] = {1, 0, 4, 5};
			sayGlobal(133, flag(kCheckedSaw) ? variants[flag(kFuelMix)] : 0);
		}
	} else if (first == kGasTank && second == kChainsaw) {
		if (flag(kFuelMix) == 2) {
			sayGlobal(122, 2);
			beginInventoryAction(136, 255, 21);
			sayGlobal(122, 3);
			changeFlag(kFueledSaw);
			changeFlag(kFuelMix, 3);
			endInventoryAction();
		} else {
			if (!flag(kFuelMix))
				_commands.push({kPortraitPose, 3});
			if (flag(kFuelMix) == 1)
				setFlag(kCheckedSaw);
			sayGlobal(122, flag(kFueledSaw) ? 4 : flag(kFuelMix));
		}
	} else if (first == kChainsaw) {
		if (!flag(kFueledSaw) || flag(kTookPlug))
			sayGlobal(121);
		else
			sayGlobal(121, second == kFirewood ? 2 : 1 + randomVariant(2));
	} else if (first == kKnife && second == kChainsaw) {
		if (flag(kTookPlug)) {
			sayGlobal(125, 3);
		} else if (flag(kSawEngine)) {
			_commands.push({kPortraitPose, 3});
			sayGlobal(125, 1);
			beginInventoryAction(134, 204, 19);
			changeFlag(kTookPlug);
			showItem(kSparkPlug, 2);
			endInventoryAction();
			sayGlobal(125, 2);
			hideItem(false);
		} else {
			if (!flag(kTriedKnifeOnSaw))
				_commands.push({kPortraitPose, 1});
			tryChainsawItem(kTriedKnifeOnSaw, 125);
		}
	} else if (first == kOilCan) {
		sayGlobal(132, randomVariant(3));
	} else if (first == kBottle && second == kChainsaw) {
		tryChainsawItem(flag(kFueledSaw) ? kTriedBottleOnFueledSaw : kTriedBottleOnSaw, 123, flag(kFueledSaw));
	} else if (first == kBleach && second == kChainsaw) {
		if (flag(kFueledSaw))
			tryChainsawItem(kTriedBleachOnSaw, 124, 1);
		else
			sayGlobal(124);
	} else if (first == kSparkPlug && second == kChainsaw) {
		if (flag(kTriedPlugOnSaw) && randomVariant(2))
			sayGlobal(21, 3);
		else
			sayGlobal(126);
		setFlag(kTriedPlugOnSaw);
	} else if (first == kKnife && second == kSalmon) {
		sayGlobal(130);
	} else if (first == kAntlers && second == kMooseHead) {
		sayGlobal(128);
	} else if (first == kKnife) {
		sayGlobal(129, second == kFirewood ? 3 : randomVariant(3));
	} else {
		refuseItem();
	}
}

byte RunawayEngine::chapterFourAnswer(const Topic &topic) {
	// Each bit records whether Brian has already heard the full answer.
	static const struct {
		SceneId room;
		byte question, answer;
	} alternatives[] = {
		{kShelter, 1, 2}, {kShelter, 3, 4}, {kShelter, 8, 9}, {kShelter, 11, 12},
		{kLookout, 23, 73}, {kLookout, 40, 74}
	};
	for (uint i = 0; i < ARRAYSIZE(alternatives); ++i) {
		if (_room->id != alternatives[i].room || topic.question != alternatives[i].question)
			continue;
		if (_demo)
			return alternatives[i].answer;
		if (_room->id == kLookout && !_restoredContent)
			break;
		const byte mask = 1 << i;
		const bool asked = flag(kChapterFourReplies) & mask;
		setFlag(kChapterFourReplies, flag(kChapterFourReplies) | mask);
		if (asked && randomVariant(4))
			return alternatives[i].answer;
		break;
	}
	return topic.answer;
}

void RunawayEngine::startFootprints(uint bank, uint interval, uint first, uint last) {
	if (_graphics[bank].frameCount())
		_footprints.push_back({bank, interval, first, last ? last : _graphics[bank].frameCount() - 1, _roomTime});
}

void RunawayEngine::drawFootprints() {
	// Each character's footprints continue to fade while the others move or speak.
	for (uint i = 0; i < _footprints.size();) {
		const Footprints &track = _footprints[i];
		const uint frame = track.first + (_roomTime - track.start) / track.interval;
		if (frame > track.last) {
			_footprints.remove_at(i);
		} else {
			drawGraphic(track.bank, frame);
			++i;
		}
	}
}

bool RunawayEngine::playChapterFourMovie(uint number) {
#ifdef USE_BINK
	_audio.stopRoomSound();
	bool result;
	if (number == 14 || number == 19 || number == 24) {
		// These movies have the same cuts in the demo and the full game.
		result = playMovie(number);
	} else {
		Cutscene scene(*this);
		result = scene.chapterFourMovie(number) || scene.skipped();
	}
	_audio.roomSound();
	return result;
#else
	return false;
#endif
}

#ifdef USE_BINK

bool RunawayEngine::Cutscene::chapterFourMovie(uint number) {
	_scene = _vm._room->id;
	_musicBank = "RESOURCE.M04";
	_effectsBank = "RESOURCE.S04";
	switch (number) {
	case 10: {
		static const Cue cues[] = {{72, 4000, 12}};
		return openMovie("B10.001") && play(1, 170, cues, ARRAYSIZE(cues));
	}
	case 11: {
		if (!_vm.playTitle(_vm._graphics[28], false))
			return true;
		music(0, 128);
		static const Cue cues[] = {{420, 0, 29}, {540, 100, 12}, {636, 101, 12}, {711, 1, 29}};
		return openMovie("B11.001") && play(1, 751, cues, ARRAYSIZE(cues));
	}
	case 23: {
		static const Cue cues[] = {{480, 4100, 20}, {584, 4200, 12}};
		return openMovie(_vm.flag(kTookTube) ? "B23B.001" : "B23A.001") && play(1, 616, cues, ARRAYSIZE(cues));
	}
	case 25: {
		if (_vm._entry == 2091)
			return openMovie("B25A.001") && play(1, 125);
		if (_vm._entry == 2075)
			return openMovie("B25B.001") && play(1, 118);
		static const Cue cues[] = {{210, 1002, 12}};
		return openMovie("B25C.001") && play(1, 237, cues, ARRAYSIZE(cues));
	}
	case 26:
		return professorSimon();
	case 64: {
		static const Cue cues[] = {{7, 0, 30}, {97, 1, 30}, {339, 2, 30}, {400, 3, 30}};
		static const Face faces[] = {
			{Common::Rect(231, 166, 315, 239), Common::Rect(269, 139, 291, 165), 30}
		};
		_poses = faces;
		music(15, 128);
		if (!openMovie("B64.001") || !openFaces("B64.000") || !play(1, 448, cues, ARRAYSIZE(cues)) ||
				!closeUp(449, 4, 0) || !play(460, 584))
			return false;
		static const int x[] = {40, 30, 10, 0, -10};
		wait(100);
		for (uint i = 0; i < ARRAYSIZE(x) && playing(); ++i) {
			_audio.playFootstep(5, x[i], 20 + i * 10);
			wait(i == 4 ? 200 : 500);
		}
		return play(585, 700);
	}
	default:
		return false;
	}
}

#endif

} // End of namespace Runaway2
} // End of namespace Hollywood
