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

void RunawayEngine::walkToChapterFourHotspot(byte id, uint action, int approach) {
	const Hotspot &spot = *hotspot(id);
	switch (_room->id) {
	case kRiver:
		if (action == 302 && !flag(kVisitedTower))
			approach = 0;
		break;
	case kTower:
		if (id == 4 && action != 307 && action != 308)
			approach = -1;
		break;
	case kTowerCabin:
		if (action == 339)
			approach = 1;
		break;
	case kShelter:
		if (action == 302 && !flag(kLeftShelter))
			approach = 0;
		if (id == 5 && action == 200)
			approach = -1;
		break;
	case kOutside:
		if ((action == 308 && !flag(kMetWazowski)) || (action == 310 && !flag(kSeenLake)))
			approach = 0;
		break;
	case kLookout:
		if ((action == 302 && (!flag(kVisitedRiver) || (flag(kWazowskiAway) && !flag(kBearGone)))) ||
				(action == 306 && !flag(kLeftLookout)))
			approach = 0;
		break;
	default:
		break;
	}

	if (approach == 3) {
		walk(spot.approach, 0xff, true, false);
	} else if (approach == 1) {
		byte facing = runawayFacingTo(spot.approach, spot.lookAt);
		if (_room->id == kTowerRoof)
			facing = id == 6 ? 3 : 1;
		walk(spot.approach, facing, true);
	} else {
		walk(_position, approach < 0 ? 0xff : runawayFacingTo(_position, spot.lookAt), true);
	}
}

const char *RunawayEngine::chapterFourItemCaption(byte id) const {
	if (_room->id == kRiver && id == 8 && _selected == kChainsaw && flag(kMadeHole))
		return "MAKE ANOTHER HOLE IN THE ICE";
	if (_room->id == kTowerCabin && id == 8 && _selected == kBottle && flag(kSwitchedBottles))
		return "LEAVE THE BOTTLE WITH THE OTHER BOTTLES";
	if (_room->id == kOutside && id == 6 && (_selected == kChainsaw || _selected == kKnife) &&
			flag(kNeedDisguise) && !flag(kCutHead))
		return "CUT MOOSE HEAD WITH #";
	if (_room->id == kLookout && id == 9 && _selected == kBottle && flag(kSwitchedBottles))
		return "MAKE THE TRADE AGAIN";
	return nullptr;
}

const char *RunawayEngine::chapterFourCaption(byte id, bool use) const {
	switch (_room->id) {
	case kSimonsHouse:
		if (!use && id >= 3 && id <= 5)
			return "LOOK AT MOUNTAINSIDE";
		if (!use && id == 6)
			return "LOOK AT HOUSE ENTRANCE";
		if (!use && id == 7)
			return "LOOK AT PATH";
		break;
	case kTower:
		if (!use && id == 2)
			return "LOOK TOWARDS PROFESSOR SIMON'S HOUSE";
		break;
	case kTowerRoof:
		if (use && id == 2 && flag(kTriedLamp))
			return "TURN OFF THE #";
		break;
	case kTowerCabin:
		if (!use && id == 1)
			return "LOOK DOWN";
		if (use && id == 3 && flag(kPlayedGuitar) == 1 && !flag(kAskedGuitar))
			return "TUNE THE GUITAR";
		if (use && id == 8 && flag(kTookBottle))
			return "TAKE ANOTHER BOTTLE";
		break;
	case kOutside:
		if (use && id == 2 && flag(kHoodOpen))
			return "TAKE AWAY HOCKEY STICK";
		if (use && id == 7 && flag(kCheckedWire))
			return "START RUNNING THE WINCH";
		break;
	case kLookout:
		if (use && id == 4 && flag(kTookLeaf))
			return "TEAR OFF ANOTHER LEAF FROM THE PLANT";
		break;
	default:
		break;
	}
	return nullptr;
}

void RunawayEngine::enterChapterFour(uint entry) {
	switch (entry) {
	case 2010: case 2011: case 2012: case 2013: case 2014:
		enterSimonsHouse(entry);
		break;
	case 2040: case 2041: case 2042: case 2043: case 2044: case 2049:
		enterTower(entry);
		break;
	case 2050: case 2051: case 2052:
		enterTowerCabin(entry);
		break;
	case 2090: case 2091: case 2092: case 2200:
		enterLake(entry);
		break;
	case 2061:
		_position = Common::Point(560, 463);
		_facing = 1;
		if (!_demo) {
			say(0);
			approach(560, 485, 4);
			say(0, 1);
			break;
		}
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
		if (_demo) {
			animate(16, 156, 156);
			reply(71);
			say(71, 1);
		} else {
			animate(16, 0, 24, true);
			reply(55, 0, 20);
			animate(20, 0, 9);
			animate(20, 10, 64, true);
			reply(55, 1, 20);
			animate(16, 72, 72);
			say(55, 2);
			animate(16, 48, 72, true);
			reply(55, 3, 20);
			animate(16, 83, 89);
			animate(16, 90, 103, true);
			say(55, 4);
			animate(16, 104, 129, true);
			reply(55, 5, 20);
			animate(16, 130, 156, true);
			say(55, 6);
		}
		animate(16, 157, 193);
		say(55, 7);
		animate(18, 95, 139);
		movie(24);
		animate(22, 0, 0);
		reply(_demo ? 71 : 90, _demo ? 2 : 50);
		say(_demo ? 71 : 80, _demo ? 3 : 50);
		animate(24, 14, 28);
		animate(24, 29, 87, true);
		reply(_demo ? 71 : 90, _demo ? 4 : 51);
		animate(24, 88, 98, true);
		say(80, 51);
		movie(14);
		if (_demo) {
			movie(1);
			goTo(0);
		} else {
			changeFlag(kAteSushi);
			goTo(2074);
		}
		break;
	case 2070:
		_position = _demo ? Common::Point(600, 568) : Common::Point(1490, 470);
		_facing = _demo ? 1 : 5;
		break;
	case 2071:
		_position = Common::Point(585, 609);
		_facing = 1;
		if (_demo && !flag(kBearGone))
			setFlag(kWazowskiAway, 0);
		approach(640, 570, 1);
		break;
	case 2072: case 2073: case 2074:
		if (!_demo && entry == 2072) {
			_position = Common::Point(221, 494);
			_facing = 7;
			animate(37, 0, 36);
			break;
		}
		_position = Common::Point(640, 524);
		_facing = 5;
		effect(95);
		animate(25, 0, 31);
		if (entry == 2074) {
			setPosition(640, 524, 5);
			say(0);
			moveHead(RunawayHeadMovement::kUp, 1);
			say(0, 1);
			approach(590, 540, 5);
			moveHead(RunawayHeadMovement::kUp, 1);
			say(0, 2);
		}
		break;
	case 2075:
		_position = Common::Point(1217, 522);
		_facing = 1;
		_overlayFrame = 33;
		say(6, 8);
		animate(56, 0, 80);
		movie(25);
		setPosition(1217, 522, 5);
		say(6, 9);
		delay(1000);
		say(6, 10);
		approach(550, 600, 0xff);
		delay(2500);
		say(6, 11);
		goTo(2092);
		break;
	case 2080: case 2081: case 2082: case 2083:
		if (!_demo && entry != 2080)
			setFlag(kWazowskiAway, 0);
		if (!_demo && entry == 2082) {
			_position = Common::Point(288, 545);
			_facing = 4;
			approach(170, 450, 3);
			break;
		}
		_position = entry == 2080 ? Common::Point(418, 531) : entry == 2081 ? Common::Point(0, 540) : Common::Point(1465, 749);
		_facing = entry == 2080 ? 7 : entry == 2081 ? 3 : 5;
		if (entry == 2081) {
			approach(200, 590, 3);
		} else if (entry != 2080 && !flag(kMetWazowski)) {
			approach(418, 531, 7);
			perform(314);
		} else if (entry != 2080) {
			approach(1345, 595, 5);
		}
		break;
	case 2030: case 2031: case 2032: case 2033:
		if (entry == 2030) {
			_position = Common::Point(819, 435);
			_facing = 5;
		} else if (_demo || entry == 2033) {
			_position = Common::Point(1726, 579);
			_facing = 7;
			approach(1621, 537, 7);
		} else {
			_position = entry == 2031 ? Common::Point(1207, 211) : Common::Point(1327, 208);
			_facing = entry == 2031 ? 3 : 5;
			approach(1240, 390, 5);
		}
		if (!flag(kVisitedRiver))
			say(0);
		setFlag(kVisitedRiver);
		break;
	}
}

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

void RunawayEngine::beginChapterFourDialogue(uint variant) {
	if (_room->id == kShelter) {
		if (variant) {
			enableQuestion(60, variant == 2);
			enableQuestion(61, variant >= 3 && variant <= 5);
			enableQuestion(62, variant == 2);
			enableQuestion(63, variant == 2);
			enableQuestion(64, variant == 3 && flag(kMetWazowski));
			enableQuestion(65, variant == 3);
			enableQuestion(66, variant == 4);
			enableQuestion(67, variant == 5);
			enableQuestion(25, flag(kMetJoshua) == 2 && randomVariant(2));
			setAnswer(68, variant == 2 ? 68 : variant == 3 ? 69 : 70);
			setFlag(kMetJoshua, 2);
			return;
		}
		// Offer the demo conversation just before the regular farewell.
		if (!flag(kMetJoshua))
			setFlag(kMetJoshua);
		else if (_restoredContent)
			_topics.insert_at(5, Topic{0, 6, 0, 1, 255, true, true});
		enableQuestion(13, flag(kMetWazowski) && !flag(kJoshuaTalks));
		enableQuestion(14, flag(kJoshuaTalks));
		enableQuestion(17, flag(kJoshuaTalks) == 2);
		enableQuestion(38, !flag(kMetWazowski));
	} else if (_room->id == kLookout) {
		enableQuestion(0, !flag(kGaveDisguise));
		enableQuestion(1, flag(kGaveDisguise) && flag(kMadeHole) && !flag(kBearGone));
		enableQuestion(5, flag(kSawClaw));
		if (_demo) {
			enableQuestion(2, false);
			enableQuestion(13, false);
			return;
		}
		const bool knowsArchibald = flag(kAskedArchibald) && flag(kAskedLocation) && flag(kAskedMusic);
		enableQuestion(2, !flag(kAskedBears));
		enableQuestion(3, flag(kAskedBears));
		enableQuestion(4, !flag(kJoshuaTalks));
		enableQuestion(7, flag(kJoshuaTalks) && !flag(kAskedSushiRecipe));
		enableQuestion(8, knowsArchibald && !flag(kAskedSushiRecipe));
		enableQuestion(6, flag(kAskedSushiRecipe));
		enableQuestion(25, !has(kChopsticks) && !flag(kDeliveredSticks));
		enableQuestion(26, !has(kBambooMat) && !flag(kDeliveredMat));
		enableQuestion(27, !has(kLeaf) && !flag(kDeliveredLeaf));
		enableQuestion(28, !has(kSalmon) && !flag(kDeliveredSalmon));
	} else if (_room->id == kTower) {
		_npcTalking = true;
		_npcHold = 50 + randomVariant(50);
		_roomTimer = (10 + randomVariant(5)) * 1000;
		const bool ready = flag(kDeliveredSalmon) && flag(kDeliveredLeaf) && flag(kDeliveredSticks) && flag(kDeliveredMat);
		enableQuestion(10, !flag(kAgreedPrice) || !flag(kAskedSushiRecipe));
		enableQuestion(11, !flag(kAgreedPrice) || !flag(kAskedSushiRecipe));
		enableQuestion(13, !flag(kAgreedPrice) || !flag(kAskedSushiRecipe));
		enableQuestion(14, flag(kAskedSushiRecipe) && !ready);
		enableQuestion(16, flag(kAgreedPrice));
		enableQuestion(17, ready);
		enableQuestion(38, flag(kMetArchibald));
		enableQuestion(51, !flag(kDeliveredLeaf));
		enableQuestion(52, !flag(kDeliveredMat));
		enableQuestion(53, !flag(kDeliveredSticks));
		enableQuestion(54, !flag(kDeliveredSalmon));
		if (flag(kAgreedPrice))
			setAnswer(55, 56, 0);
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

void RunawayEngine::chooseChapterFourTopic(const Topic &topic) {
	if (_room->id == kLookout) {
		talkToWazowski(topic);
		return;
	}
	if (_room->id == kTower) {
		talkToArchibald(topic);
		return;
	}
	if (_room->id == kSimonsHouse) {
		say(!_page && !topic.slot ? 2 : 80, topic.question);
		if (topic.question != 7)
			reply(!_page ? 3 : 90, topic.answer);
	} else if (topic.answer == 255) {
		askJoshuaHowHeFeels();
		return;
	} else {
		say(80, topic.question);
		reply(90, chapterFourAnswer(topic));
		switch (topic.question) {
		case 14:
			say(80, 15);
			reply(90, 15);
			say(80, 16);
			reply(90, 16);
			break;
		case 17:
			say(80, 18);
			reply(90, 18);
			break;
		case 22:
			say(80, 23);
			reply(90, 23);
			break;
		case 33:
			say(80, 34);
			reply(90, 34);
			say(80, 35);
			reply(90, 35);
			if (flag(kJoshuaTalks) < 2)
				setFlag(kJoshuaTalks, flag(kJoshuaTalks) + 1);
			say(80, flag(kJoshuaTalks) == 1 ? 36 : 37);
			break;
		default:
			break;
		}
	}
	_page = topic.next;
	if (_page != 255)
		converse(255);
	else if (_room->id == kSimonsHouse)
		finishDoorbell();
}

bool RunawayEngine::readyForChapterFourAnimation() const {
	const Command &cmd = _commands.front();
	if (_entry == 2062) {
		if (cmd.value == 20 && cmd.x == 0)
			return _heldFrame == 24;
		if (cmd.value == 18)
			return !_npcFrame;
	}
	if (_room->id == kLookout && cmd.value == 45 && cmd.x == 206)
		return _npcFrame == 170;
	return true;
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

void RunawayEngine::startChapterFourAnimation() {
	switch (_room->id) {
	case kSimonsHouse:
		if (_animation == 16 && _animationFrame < 15)
			startFootprints(18, 60);
		else if (_animation == 24 && _animationFrame == 13)
			startFootprints(26, 80, 0, 199);
		break;
	case kRiver:
		if (_animation == 12)
			startFootprints(16, 60);
		else if (_animation == 10)
			startFootprints(14, 60);
		else if (_animation == 35 && _animationFrame == 50)
			_overlayFrame = 1;
		break;
	case kTower:
		if (_animation == 11) {
			_camera.y = 10;
			if (_entry == 2044) {
				_npcTalking = true;
				_npcFrame = 313;
			}
		} else if (_animation == 21 && _animationFrame == 0) {
			startFootprints(27, 80);
			if (flag(kMetArchibald))
				_audio.playMusic(5, true);
		} else if (_animation == 21 && _animationFrame == 182) {
			_npcTalking = false;
			startFootprints(flag(kMetArchibald) ? 30 : 28, 80);
		} else if (_animation == 23 && _animationFrame == 51) {
			startFootprints(29, 80, 1);
		} else if (_animation == 23 && _animationFrame == 94) {
			_npcFrame = 255;
		}
		break;
	case kShelter:
		if (_entry == 2062) {
			if (_animation == 22)
				_endingCloseup = true;
			else if (_animation == 20 && !_animationFrame)
				_overlayFrame = 24;
			else if (_animation == 16 && _animationFrame == 157)
				_overlayFrame = 193;
		}
		break;
	case kLookout:
		if (_animation == 45 && _animationFrame == 221)
			_npcHold = 10 + randomVariant(5);
		break;
	case kOutside:
		if (!_demo && _animation == 18 && _animationFrame == 0)
			startFootprints(29, 60);
		else if (!_demo && _animation == 16)
			startFootprints(31, 60);
		else if (_animation == 18 && flag(kFixedTruck) && _animationFrame == 67)
			_overlayFrame = 1;
		break;
	default:
		break;
	}
}

void RunawayEngine::chapterFourCues(uint first, uint last) {
	static const FootstepCue steps[] = {
		{kSimonsHouse, 16, 3, -1, 0, {10, 27}},
		{kSimonsHouse, 24, 3, -1, 0, {21, 204, 207, 219, 225, 230}},
		{kSimonsHouse, 32, 3, 1100, 519, {12, 27, 70, 75, 79, 125, 179, 184}},
		{kTower, 21, 3, -1, 0, {8, 14, 22, 29, 35, 41, 47, 184, 190, 221, 229, 234, 241, 248}},
		{kTowerRoof, 10, 4, 381, 0, {11, 17, 22}},
		{kTowerCabin, 8, 4, 363, 0, {11, 23}},
		{kTowerCabin, 12, 4, 648, 0, {18, 26}},
		{kTowerCabin, 22, 4, -1, 0, {6, 21, 30, 35, 40}},
		{kShelter, 24, 5, -1, 0, {50, 57, 63, 69, 75, 87, 91, 94, 97}},
		{kOutside, 48, 2, -1, 0, {10, 22, 29}},
		{kOutside, 49, 3, -1, 0, {23}},
		{kOutside, 56, 3, -1, 0, {25, 33, 40}}
	};
	playFootstepCues(steps, ARRAYSIZE(steps), first, last);
	if (_demo)
		return;
	if (_room->id == kSimonsHouse && _animation == 24) {
		if (first <= 195 && last >= 195)
			startFootprints(26, 80, 311, 411);
		if (first <= 201 && last >= 201)
			startFootprints(22, 60);
	} else if (_room->id == kTower && _animation == 23 && first <= 56 && last >= 56) {
		startFootprints(31, 60);
	}

	static const AnimationCue cues[] = {
		{kSimonsHouse, 14, 17, 30, 1}, {kSimonsHouse, 16, 15, 30, 1},
		{kSimonsHouse, 32, 16, 30, 1}, {kSimonsHouse, 32, 99, 44, 1}, {kSimonsHouse, 32, 165, 45, 1},
		{kRiver, 12, 9, 56, 4}, {kRiver, 12, 17, 56, 4}, {kRiver, 12, 24, 56, 4},
		{kRiver, 12, 32, 56, 4}, {kRiver, 12, 39, 56, 4},
		{kRiver, 10, 7, 56, 4}, {kRiver, 10, 12, 56, 4}, {kRiver, 10, 18, 56, 4}, {kRiver, 10, 32, 56, 4},
		{kTower, 9, 8, 60, 1}, {kTower, 11, 0, 61, 1},
		{kTower, 13, 21, 68, 1}, {kTower, 13, 85, 69, 1}, {kTower, 13, 126, 70, 1},
		{kTower, 13, 149, 71, 1}, {kTower, 13, 194, 72, 1}, {kTower, 13, 222, 73, 1},
		{kTower, 13, 275, 74, 1}, {kTowerRoof, 10, 6, 62, 1}, {kTowerRoof, 14, 19, 75, 1},
		{kTower, 17, 28, 79, 1}, {kTower, 17, 53, 145, 1},
		{kTower, 23, 4, 76, 1}, {kTower, 23, 46, 78, 1},
		{kTower, 25, 8, 77, 1}, {kTower, 25, 23, 77, 1}, {kTower, 25, 38, 77, 1},
		{kTower, 25, 53, 77, 1}, {kTower, 25, 68, 77, 1},
		{kTowerCabin, 10, 9, 80, 1}, {kTowerCabin, 12, 14, 62, 1},
		{kTowerCabin, 22, 20, 62, 1},
		{kShelter, 16, 165, 3, 3}, {kShelter, 16, 169, 3, 3},
		{kShelter, 20, 10, 150, 1}, {kShelter, 20, 39, 151, 1}, {kShelter, 20, 46, 150, 1},
		{kShelter, 20, 51, 151, 1}, {kShelter, 20, 58, 150, 1}, {kShelter, 20, 60, 50, 1},
		{kShelter, 18, 106, 125, 4}, {kShelter, 18, 109, 125, 4}, {kShelter, 18, 112, 125, 4},
		{kShelter, 18, 116, 125, 4}, {kShelter, 18, 119, 125, 4}, {kShelter, 18, 122, 125, 4},
		{kShelter, 18, 124, 125, 4}, {kShelter, 24, 33, 152, 1},
		{kOutside, 18, 9, 90, 1}, {kOutside, 18, 52, 91, 1},
		{kOutside, 16, 0, 92, 1}, {kOutside, 16, 30, 93, 1},
		{kOutside, 20, 15, 106, 1}, {kOutside, 20, 112, 100, 1},
		{kOutside, 45, 8, 101, 1}, {kOutside, 46, 26, 103, 1}, {kOutside, 47, 25, 102, 1},
		{kOutside, 56, 16, 155, 1},
		{kLake, 6, 15, 162, 2}, {kLake, 6, 30, 162, 2}, {kLake, 6, 45, 162, 2},
		{kLake, 6, 60, 162, 2}, {kLake, 6, 72, 162, 2}, {kLake, 6, 222, 162, 2},
		{kLake, 6, 232, 162, 2}, {kLake, 6, 242, 162, 2}, {kLake, 6, 256, 162, 2},
		{kLake, 6, 270, 162, 2}, {kLake, 6, 284, 162, 2},
		{kLake, 10, 13, 162, 2}, {kLake, 10, 28, 162, 2}, {kLake, 10, 43, 162, 2},
		{kLake, 10, 56, 162, 2}, {kLake, 10, 67, 162, 2}, {kLake, 10, 18, 156, 1},
		{kLake, 10, 102, 161, 1}, {kLake, 10, 135, 160, 1}
	};
	if (_room->id == kOutside) {
		if (_animation == 56 && first <= 16 && last >= 16)
			_audio.playEffect(158);
		if (_animation == 56 && last == 80)
			_overlay = 40;
		if (_animation == 52) {
			static const AnimationCue pull[] = {{kOutside, 52, 16, 155, 1}, {kOutside, 52, 18, 155, 1}};
			static const AnimationCue tow[] = {
				{kOutside, 52, 14, 157, 1}, {kOutside, 52, 22, 159, 1},
				{kOutside, 52, 76, 156, 1}
			};
			if (flag(kFixedTruck)) {
				static const FootstepCue towSteps[] = {
					{kOutside, 52, 3, -1, 0, {33, 39, 45, 55, 64, 87, 92}},
					{kOutside, 52, 1, -1, 0, {71, 78}}
				};
				playFootstepCues(towSteps, ARRAYSIZE(towSteps), first, last);
				playAnimationCues(tow, ARRAYSIZE(tow), first, last);
			} else {
				playAnimationCues(pull, ARRAYSIZE(pull), first, last);
			}
		}
	}
	playAnimationCues(cues, ARRAYSIZE(cues), first, last);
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
