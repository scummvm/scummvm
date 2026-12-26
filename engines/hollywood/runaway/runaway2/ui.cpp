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
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/runaway/runaway1/strings.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {
static const int kLineHeight = 21;
static const RunawayInventoryGrid kInventoryGrid = {88, 6};
static const int kButtonLeft[] = {300, 624};

int MenuButtons::at(Common::Point mouse) {
	for (uint i = 0; i < ARRAYSIZE(kButtonLeft); ++i) {
		if (Common::Rect(kButtonLeft[i], 0, kButtonLeft[i] + 100, kRunawayViewportTop).contains(mouse))
			return i;
	}
	return -1;
}


const char *RunawayEngine::itemName(byte id) const {
	if (chapterTwo())
		return chapterTwoItem(id);
	if (chapterThree())
		return chapterThreeItem(id);
	if (chapterSix())
		return chapterSixItem(id);
	if (chapterFive())
		return chapterFiveItem(id);
	if (!chapterFour())
		return chapterOneItem(id);
	switch (id) {
	case kPhone: return "CELL PHONE";
	case kWallet: return "WALLET";
	case kSalmon: return "SALMON";
	case kClaw: return "BEAR CLAW";
	case kStick: return flag(kClawOnStick) ? "BEAR-STYLE FISHING DEVICE" : "HOCKEY STICK";
	case kChainsaw: return "CHAINSAW";
	case kMooseHead: return "MOOSE HEAD";
	case kAntlers: return "MOOSE ANTLERS";
	case kBottle: return "BOTTLE";
	case kKnife: return "KNIFE";
	case kOilCan: return "OIL CAN";
	case kFirewood: return "PIECE OF FIREWOOD";
	case kBleach: return "BLEACH";
	case kGasTank: return _demo ? "" : "GAS TANK";
	case kLeaf: return _demo ? "" : "LEAF";
	case kChopsticks: return _demo ? "" : "CHOPSTICKS";
	case kSparkPlug: return _demo ? "" : "SPARK PLUG";
	case kBambooMat: return _demo ? "" : "BAMBOO MAT";
	case kWhistle: return _demo ? "" : "WHISTLE";
	case kPlasticTube: return _demo ? "" : "PLASTIC TUBE";
	default: return "";
	}
}

uint RunawayEngine::itemFrame(byte id) const {
	if (chapterTwo()) {
		if (id == kButter && flag(kGaveButter))
			return 21;
		if (id == kLittleDemon && flag(kGotToken))
			return 22;
		return id - 1;
	}
	if (chapterThree())
		return chapterThreeFrame(id);
	if (chapterSix())
		return chapterSixFrame(id);
	if (chapterFive())
		return chapterFiveFrame(id);
	if (!chapterFour())
		return chapterOneFrame(id);
	if (id == kStick && flag(kClawOnStick))
		return 21;
	if (id == kMooseHead) {
		if (!has(kAntlers))
			return kMooseHead - 1;
		const byte frames[] = {22, 25, 23, 26};
		return frames[flag(kHeadCut) + 2 * flag(kHeadBleached)];
	}
	if (id == kBottle && flag(kSwitchedBottles))
		return 24;
	return id - 1;
}

uint RunawayEngine::itemCursor(byte id) const {
	uint frame = itemFrame(id);
	if (chapterNumber() == 1 && frame >= 17) {
		// The cursor sheet has an extra monkey pose before Otto's license.
		++frame;
	} else if (chapterFour()) {
		// The oil can follows the swapped bottle on the cursor sheet.
		if (frame == 15)
			frame = 24;
		else if (frame > 15 && frame <= 24)
			--frame;
	}
	return 15 + frame * 2;
}

byte RunawayEngine::inventoryAt(Common::Point mouse) const {
	const int slot = kInventoryGrid.slotAt(_items.size(), mouse);
	return slot < 0 ? 0 : _items[slot];
}

void RunawayEngine::combine(Item first, Item second) {
	_selected = 0;
	if (chapterTwo())
		combineChapterTwo(first, second);
	else if (chapterThree())
		combineChapterThree(first, second);
	else if (chapterSix())
		chapterSixItemResponse(chapterSixCombination(first, second).action);
	else if (chapterFive())
		combineChapterFive(first, second);
	else if (chapterFour())
		combineChapterFour(first, second);
	else
		combineChapterOne(first, second);
}

const char *RunawayEngine::combinationCaption(Item first, Item second) const {
	// Some combinations work both ways but only have a special caption in one order.
	const Item a = MIN(first, second), b = MAX(first, second);
	switch (chapterNumber()) {
	case 1:
		if (first == kWhiskey && second == kPuppy)
			return "FILL CAPOTE'S TANK WITH WHISKEY";
		if (first == kWater && second == kPuppy)
			return "FILL CAPOTE'S TANK WITH WATER";
		if (first == kWhiskey && second == kMonkey)
			return "GIVE THE LEMUR MORE WHISKEY TO DRINK";
		if (first == kWater && second == kMonkey)
			return "THROW WATER AT THE LEMUR";
		if ((first == kGlass || first == kTool) && second == kMonkey)
			return "DO AWAY WITH THE LEMUR";
		if (first == kGlass && second == kGoggles)
			return flag(kCutStrap) ? "SCRATCH THE GLASS ON OTTO'S GOGGLES" : "CUT THE STRAP ON OTTO'S GOGGLES";
		if (first == kGlass && second == kKey && flag(kTriedWeld) && !flag(kFiledKey))
			return "SMOOTHEN THE WELDING ON THE KEY USING THE GLASS";
		if (a == kTool && b == kMagnifier && flag(kNeedHandle) && !flag(kExtendedHandle))
			return "FIT MAGNIFYING GLASS ONTO THE END OF THE TOOL";
		if (first == kStrap)
			return "TIE STRAP TO @";
		break;
	case 2:
		if (a == kLittleDemon && b == kSteelCable)
			return "TIE LITTLE DEMON UP WITH THE STEEL CABLE";
		if (a == kLittleDemon && b == kRope)
			return "TIE LITTLE DEMON UP WITH THE ROPE";
		if (a == kCoordinates && b == kGPS)
			return "ENTER COORDINATES INTO THE GPS";
		if (first == kTalc && second == kCigarHolder) {
			if (has(kChalk) || flag(kGaveChalk))
				return "FILL CHALK MOULD";
			if (flag(kChalkMould) == 2)
				return "PUT MORE TALCUM POWDER INTO THE CIGAR HOLDER";
			return "USE TALCUM POWDER WITH THE CIGAR HOLDER";
		}
		break;
	case 3:
		if (a == kStenchazol && b == kProbes)
			return "OPEN BOTTLE OF STENCHAZOL USING PROBES";
		break;
	case 4:
		if (a == kClaw && b == kStick)
			return "PUT BEAR CLAW ON THE HOCKEY STICK";
		if (first == kChainsaw)
			return "CUT @ WITH THE CHAINSAW";
		if (first == kKnife && second != kChainsaw)
			return "CUT @ WITH THE KNIFE";
		if (!_demo && second == kChainsaw) {
			if (first == kKnife)
				return "OPEN CHAINSAW WITH THE KNIFE";
			if (first == kGasTank && flag(kFuelMix))
				return "FILL THE CHAINSAW GAS TANK";
		}
		break;
	case 5:
		if (a == kTies && b == kTubes) {
			if (flag(kJoinedTubes))
				return "STRENGTHEN CONNECTION BETWEEN THE TUBES";
			return first == kTies ? "ATTACH TUBES USING PLASTIC TIES" : "JOIN TUBES TOGETHER USING PLASTIC TIES";
		}
		if (a == kTies && b == kJugs)
			return first == kTies ? "ATTACH WINE JUGS USING PLASTIC TIES" : "JOIN WINE JUGS TOGETHER USING PLASTIC TIES";
		if (a == kTies && b == kHourglass)
			return "REINFORCE HOURGLASS USING PLASTIC TIES";
		if (a == kTies && b == kWatchFork)
			return "REINFORCE WATCH-FORK USING PLASTIC TIES";
		if (a == kSand && b == kJugs)
			return "PUT SAND INTO THE WINE JUGS";
		if (a == kHourglass && b == kTrident)
			return "ATTACH TRIDENT TO HOURGLASS";
		if (first == kSand)
			return "BURY @ IN THE SAND";
		if (first == kTrident && second != kWatchFork)
			return "STAB @";
		if (first == kSaw)
			return "CUT @ WITH THE SAW";
		if (first == kMarker)
			return "DRAW ALL OVER @";
		break;
	case 6:
		return chapterSixCombination(first, second).caption;
	}
	return "USE # WITH @";
}

void RunawayEngine::refuseItem() {
	// Unrelated items and hotspots share the same pool of generic refusals.
	const uint pick = randomVariant(35);
	if (pick < 10)
		sayGlobal(14, randomVariant(3));
	else if (pick < 20)
		sayGlobal(1, 2);
	else if (pick < 25)
		sayGlobal(2);
	else if (pick < 28) {
		sayGlobal(20);
		sayGlobal(20, 1 + randomVariant(3));
	} else if (pick < 30)
		sayGlobal(1, randomVariant(3));
	else if (pick < 32)
		sayGlobal(25);
	else if (pick < 34)
		sayGlobal(26);
	else
		sayGlobal(4);
}

void RunawayEngine::enableQuestion(uint question, bool enabled) {
	for (Topic &topic : _topics) {
		if (topic.question == question)
			topic.available = enabled;
	}
}

void RunawayEngine::setAnswer(uint question, byte answer, int nextPage) {
	for (Topic &topic : _topics) {
		if (topic.question != question)
			continue;
		topic.answer = answer;
		if (nextPage >= 0)
			topic.next = nextPage;
	}
}

void RunawayEngine::beginDialogue(uint variant) {
	if (variant != 255) {
		const bool useDemoTopics = _room->id == kShelter && variant != 0;
		const Room &room = useDemoTopics ? kDemoShelter : *_room;
		_page = useDemoTopics ? 0 : variant;
		// Keep the chosen answers and enabled questions until this conversation ends.
		_topics.assign(room.topics, room.topics + room.topicCount);
		if (chapterTwo())
			beginChapterTwoDialogue(variant);
		else if (chapterThree())
			beginChapterThreeDialogue();
		else if (chapterFour())
			beginChapterFourDialogue(variant);
		else if (chapterFive())
			beginYachtDialogue();
		else if (chapterSix())
			beginPirateDialogue();
	}
	listTopics();
}

void RunawayEngine::listTopics() {
	_topicIndices.clear();
	Common::Array<Common::U32String> texts;
	for (uint i = 0; i < _topics.size(); ++i) {
		const Topic &topic = _topics[i];
		if (topic.available && topic.page == _page) {
			_topicIndices.push_back(i);
			texts.emplace_back();
			const bool doorbell = _room->id == kSimonsHouse && _page == 0 && !topic.slot;
			const bool notebook = _room->id == kMilitaryCamp && topic.question != 8;
			const bool names = _room->id == kBeachBar && (_page == 15 || _page == 24 || _page == 32 || _page == 40);
			const uint row = notebook || (_room->id == kBallRoom && topic.slot != 9) ? 90 :
				_room->id == kShelter && topic.answer == 255 ? 62 :
				_room->id == kKaiTalk || names ? 81 : doorbell ? 2 : _room->id == kCabin && _page == 30 ? 85 : 80;
			const int line = _audio.findLine(speechRoom() * 10000U + row * 1000 + topic.question * 10);
			if (line >= 0)
				_audio.readLine(line, texts.back());
		}
	}
	// Some one-shot submenus have no explicit way back to the main questions.
	if (_topicIndices.empty() && _page && (chapterTwo() || chapterFour() || chapterThree()) && !_demo) {
		_page = 0;
		listTopics();
		return;
	}
	_choices.set(_font, texts, kLineHeight);
	_dialogue = !_topicIndices.empty();
	if (_topicIndices.size() == 1)
		chooseTopic(0);
}

void RunawayEngine::cancelDialogue() {
	// Most conversations have a single farewell on the first page.
	int question = -1;
	_dialogue = false;
	switch (_room->id) {
	case kHighway: question = 7; break;
	case kMonkShack: question = _page < 20 ? 16 : _page < 40 ? 48 : 82; break;
	case kRitualHut: question = 21; break;
	case kMilitaryCamp: question = 8; break;
	case kBallRoom: question = 24; break;
	case kCove:
		leaveCove(true);
		return;
	case kSimonsHouse:
		say(80, 7);
		reply(90);
		finishDoorbell();
		return;
	case kSeaLock: question = 29; break;
	case kWheelhouse:
		if (flag(kCleaning)) {
			say(80, 31);
			return;
		}
		question = 31;
		break;
	case kWorkshop: question = 21; break;
	case kDeck:
		if (_page != 90) {
			say(80, 24);
			reply(90, 25);
			return;
		}
		question = 85;
		break;
	case kStairwell: question = 27; break;
	case kCabin: question = _page == 30 ? 9 : 22; break;
	case kPassage: question = 9; break;
	case kOffice:
		_askAboutSong = false;
		if (!_page) {
			const byte greeting = randomVariant(4);
			setFlag(kHoundGreeting, greeting);
			say(80, greeting ? 12 + greeting : 10);
			reply(90, 10);
			reply(90, 11);
			reply(90, 12 + greeting);
		}
		question = 37;
		break;
	default:
		break;
	}

	for (const Topic &topic : _topics) {
		const bool farewell = question < 0 ? topic.page == 0 && topic.available : topic.question == question;
		if (!farewell || topic.next != 255)
			continue;
		_page = topic.page;
		runTopic(topic, true);
		return;
	}
}

void RunawayEngine::chooseTopic(uint index) {
	if (index >= _topicIndices.size())
		return;
	Topic &topic = _topics[_topicIndices[index]];
	_dialogue = false;
	if (topic.once)
		topic.available = false;
	runTopic(topic, false);
}

void RunawayEngine::runTopic(const Topic &topic, bool cancelled) {
	if (chapterTwo())
		chooseChapterTwoTopic(topic);
	else if (chapterThree())
		chooseChapterThreeTopic(topic);
	else if (chapterFour())
		chooseChapterFourTopic(topic);
	else if (chapterFive())
		chooseYachtTopic(topic, cancelled);
	else if (chapterSix())
		choosePirateTopic(topic);
}

void RunawayEngine::click(Common::Point mouse, bool alternate) {
	_idleBody.interact(_roomTime);
	_portraitRest = _roomTime;
	if (_exitHotspot) {
		const bool skip = !alternate && _system->getMillis() - _exitClickTime < kDoubleClickDelay &&
				ABS(mouse.x - _exitClick.x) <= 4 && ABS(mouse.y - _exitClick.y) <= 4 &&
				hotspotAt(mouse) == _exitHotspot;
		useHotspot(_exitHotspot, skip);
		return;
	}
	if (_speechIndex >= 0) {
		skipSpeech();
		return;
	}
	if (_commandDelay) {
		_commandDelay = 0;
		return;
	}
	if (!_commands.empty()) {
		if (!alternate)
			skipWalk();
		return;
	}
	if (_animation || actionBlocksInput() || _zoomDirection || _portraitIdleStart)
		return;
	if (_dialogue) {
		const int choice = _choices.choiceAt(mouse);
		if (!alternate && choice >= 0)
			chooseTopic(choice);
		return;
	}
	const byte id = _inventory ? inventoryAt(mouse) : hotspotAt(mouse);
	if (alternate) {
		if (_selected)
			_selected = 0;
		else
			_alternate = !_alternate;
		return;
	}
	if (mouse.y < kRunawayViewportTop || mouse.y >= kRunawayViewportTop + kRunawayViewportHeight) {
		switch (MenuButtons::at(mouse)) {
		case 0:
			if (_pendingAction || _room->id == kGlobe || _room->id == kIslandMap)
				return;
			_inventory = !_inventory;
			_alternate = false;
			break;
		case 1:
			_menuRequested = true;
			break;
		}
		return;
	}
	if (_inventory) {
		if (!id) {
			_inventory = false;
		} else if (_selected && _selected != id) {
			combine((Item)_selected, (Item)id);
		} else if (_alternate) {
			if (_demo) {
				showItem((Item)id);
				sayGlobal(99 + id);
				hideItem(false);
			} else if (chapterTwo()) {
				inspectChapterTwo((Item)id);
			} else if (chapterThree()) {
				inspectChapterThree((Item)id);
			} else if (chapterFour()) {
				inspectChapterFour((Item)id);
			} else if (chapterSix()) {
				inspectChapterSix((Item)id);
			} else if (chapterFive()) {
				inspectChapterFive((Item)id);
			} else {
				inspectChapterOne((Item)id);
			}
			_alternate = false;
		} else {
			_selected = _selected == id ? 0 : id;
		}
		return;
	}
	if (const Hotspot *spot = hotspot(id)) {
		_pendingAction = 0;
		if (!_selected && spot->usingSecondary(_alternate) && canSkipExit(id)) {
			_exitHotspot = id;
			_exitClick = mouse;
			_exitClickTime = _system->getMillis();
		} else {
			useHotspot(id, false);
		}
	} else if (_room->id == kColiseum && !id) {
		const uint action = _selected ? itemAction(0).action : 317;
		_selected = 0;
		_alternate = false;
		perform(action);
	} else if (!_selected && _room->id == kMilitaryCamp && id == 11) {
		perform(321);
	} else if (!_selected && canWalkInRoom()) {
		walk(Common::Point(mouse.x + _camera.x, mouse.y - kRunawayViewportTop + _camera.y), 0xff);
		_pendingAction = 0;
	}
}

void RunawayEngine::useHotspot(byte id, bool skip) {
	_exitHotspot = 0;
	const Hotspot *spot = hotspot(id);
	const bool use = spot->usingSecondary(_alternate);
	const uint action = _selected ? itemAction(id).action : use ? spot->use : spot->look;
	const int approach = _selected ? 0 : use ? spot->approachUse : spot->approachLook;
	// Mode 3 continues through the exit without turning or stopping.
	const bool walkThrough = (approach == 3 && (atBeach() || _demo)) ||
			(_room->id == kBeach && action == 321 && flag(kLeftBeachByHighway));
	const bool hasTarget = (approach == 1 || walkThrough) && spot->approach.x >= 0 && spot->approach.y > 0;
	// At the gallery opening Brian can turn on the spot but can't walk freely.
	const bool approachSpot = _room->id == kOpening || (canWalkInRoom() &&
			(_room->id < kSimonsHouse || chapterThree() || (chapterFour() && !_demo) || hasTarget));
	_selected = 0;
	_alternate = false;
	if (skip) {
		_walk.reset(_position);
	} else if (_room->id == kStatueHead && flag(kRaisedCatwalk)) {
		faceStatueHotspot(id);
	} else if (approachSpot) {
		_pendingAction = action;
		if (_room->id < kSimonsHouse)
			walkToChapterOneHotspot(id, action, approach);
		else if (chapterThree())
			walkToChapterThreeHotspot(id, action, approach);
		else if (chapterFour() && !_demo)
			walkToChapterFourHotspot(id, action, approach);
		else
			walk(spot->approach, walkThrough ? 0xff : runawayFacingTo(spot->approach, spot->lookAt), true, !walkThrough);
		if (_walk.active())
			return;
		_pendingAction = 0;
	} else {
		if (atBeach() && _walk.active())
			_walk.reset(_position);
		if (spot->lookAt != Common::Point())
			_facing = runawayFacingTo(_position, spot->lookAt);
	}
	// Run the same action so puzzle state and first-visit dialogue are preserved.
	_skippingExit = skip;
	perform(action);
	_skippingExit = false;
}

Common::U32String RunawayEngine::caption(byte id) const {
	switch (MenuButtons::at(_mouse)) {
	case 0: return _strings.translate(_inventory ? "CONTINUE PLAYING" : "INVENTORY");
	case 1: return _strings.translate("OPTIONS");
	}
	if (_inventory) {
		if (!id)
			return _strings.translate(itemName(_selected));
		const Common::U32String target = _strings.translate(itemName(id));
		if (_selected && _selected != id) {
			const char *pattern = combinationCaption((Item)_selected, (Item)id);
			return RunawayStrings::formatActionCaption(_strings.translate(pattern),
				_strings.translate(itemName(_selected)), target);
		}
		return target;
	}
	if (!id && _room->id == kColiseum && _mouse.y >= kRunawayViewportTop && _mouse.y < kRunawayViewportTop + kRunawayViewportHeight) {
		if (!_selected)
			return _strings.translate("GET CLOSER TO THE OPENING");
		if (const char *pattern = itemAction(0).caption)
			return _strings.translate(pattern);
	}
	const Hotspot *spot = hotspot(id);
	if (!spot)
		return _strings.translate(itemName(_selected));
	const Common::U32String name = hotspotName(id);
	if (_selected) {
		const char *pattern = itemAction(id).caption;
		if (!pattern)
			pattern = "USE # WITH @";
		if (_room->id == kOffice && _selected == kGrog && id == 9 && flag(kFullGrog))
			pattern = _offerGrog ? "INVITE @ TO SOME GROG" : "GIVE # TO @";
		if (_room->id == kRiver && _selected == kChainsaw && id == 8 && flag(kMadeHole))
			pattern = "MAKE ANOTHER HOLE IN THE ICE";
		if (_room->id == kOutside && _selected == kChainsaw && id == 6 && flag(kNeedDisguise))
			pattern = "CUT MOOSE HEAD WITH #";
		if (_room->id == kLookout && _selected == kBottle && id == 9 && flag(kSwitchedBottles))
			pattern = "MAKE THE TRADE AGAIN";
		return RunawayStrings::formatActionCaption(_strings.translate(pattern), _strings.translate(itemName(_selected)), name);
	}
	const bool use = spot->usingSecondary(_alternate);
	const char *pattern = !use ? "LOOK AT #" : spot->useCaption;
	if (_room->id == kOutside && id == 2 && use && flag(kHoodOpen))
		pattern = "CLOSE #";
	if (chapterTwo()) {
		if (const char *caption = chapterTwoCaption(id, use))
			pattern = caption;
	} else if (!chapterFour()) {
		if (const char *caption = chapterThree() ? chapterThreeCaption(id, use) : chapterSix() ? chapterSixCaption(id, use) : chapterFive() ? chapterFiveCaption(id, use) : chapterOneCaption(id, use))
			pattern = caption;
	}
	if (!pattern)
		pattern = spot->secondaryVerb == 4 ? "GO TO #" : spot->secondaryVerb == 3 ? "TALK TO #" : "GET #";
	return RunawayStrings::formatActionCaption(_strings.translate(pattern), name, name);
}

void MenuButtons::draw(Graphics::ManagedSurface &screen, Common::Point mouse, uint32 now, bool visible, bool showInventory) {
	const uint steps = MIN<uint>(32, (now - _buttonTick) / 20);
	_buttonTick += (now - _buttonTick) / 20 * 20;
	const int hovered = MenuButtons::at(mouse);
	for (uint i = showInventory ? 0 : 1; i < ARRAYSIZE(_buttonFrame); ++i) {
		byte &frame = _buttonFrame[i];
		for (uint j = 0; j < steps; ++j) {
			if (visible && hovered == (int)i) {
				if (frame <= 20)
					_buttonDirection[i] = 1;
				else if (frame == 31)
					_buttonDirection[i] = -1;
				frame += _buttonDirection[i];
			} else {
				const byte target = visible ? 8 : 0;
				frame += (frame < target) - (frame > target);
			}
		}
		const int x = (frame % 8) * 84, y = (frame / 8) * 84;
		screen.copyRectToSurface(_images[i], kButtonLeft[i] + 8, 0, Common::Rect(x, y, x + 84, y + 84));
	}
}

void RunawayEngine::updateInventory() {
	if (!_inventory) {
		_portraitTick = _portraitRest = _roomTime;
		_portraitIdleStart = _portraitBlink = _portraitFrame = _portraitPose = _portraitDirection = 0;
		return;
	}
	if (_zoomDirection) {
		const int steps = (_roomTime - _zoomTick) / 40;
		_zoomTick += steps * 40;
		_zoomStep = CLIP(_zoomStep + _zoomDirection * steps, 0, 6);
		if (_zoomDirection < 0 && !_zoomStep) {
			_shownItem = _portraitPose = 0;
			_inventory = !_closeAfterZoom;
			_zoomDirection = 0;
		} else if (_zoomDirection > 0 && _zoomStep == 6) {
			_zoomDirection = 0;
		}
	}
	if (_roomTime - _portraitTick < 60)
		return;
	_portraitTick = _roomTime;
	if (_portraitIdleStart) {
		const uint frame = (_roomTime - _portraitIdleStart) / 60;
		if (_portraitIdleBank == chapterData().portrait + 2 && (frame == 3 || frame == 6))
			_audio.playInventorySound(3 + randomVariant(3));
		if (frame >= _portraitIdle.frameCount()) {
			_portraitIdleStart = 0;
			_portraitRest = _roomTime;
		}
		return;
	}
	if (_speechIndex >= 0 || _shownItem || !_commands.empty()) {
		_portraitRest = _roomTime;
		_portraitFrame = _portraitDirection = 0;
		if (_portraitPose > 3)
			_portraitPose = 0;
	} else if (_portraitPose && _portraitPose < 4) {
		_portraitPose = 0;
	} else if (_portraitDirection) {
		const int first = _portraitPose == 4 ? 99 : 107;
		_portraitFrame += _portraitDirection;
		if (_portraitFrame < first) {
			_portraitPose = _portraitFrame = _portraitDirection = 0;
		} else if (_portraitFrame == first + 5) {
			_portraitDirection = 0;
		}
	} else if (!_portraitPose && _roomTime - _portraitRest >= 31000 && _mouse.y >= kRunawayViewportTop) {
		const uint bank = chapterData().portrait + 2 + 2 * randomVariant(3);
		Common::File file;
		if (bank != _portraitIdleBank && (!file.open("RESOURCE.000") || !_portraitIdle.loadInterface(file, bank))) {
			_error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 inventory animation");
			return;
		}
		_portraitIdleBank = bank;
		_portraitIdleStart = _roomTime;
	} else if (_portraitPose >= 4) {
		if (!randomVariant(50))
			_portraitDirection = -1;
	} else if (!_portraitPose && !randomVariant(200)) {
		_portraitPose = 4 + randomVariant(2);
		_portraitFrame = _portraitPose == 4 ? 99 : 107;
		_portraitDirection = 1;
	}
	if (!_portraitDirection)
		updateRunawayBlink(_roomTime, _portraitBlink, _random, 50, 180);
}

void RunawayEngine::drawInterface() {
	_buttons.draw(_screen, _mouse, _system->getMillis(), _mouse.y < kRunawayViewportTop && _commands.empty() && _speechIndex < 0 && !_animation && !_dialogue, _room->id != kIslandMap);
	if (_inventory) {
		const Common::Point origin(0, kRunawayViewportTop);
		if (_animation == kPortraitAnimation || _heldAnimation == kPortraitAnimation) {
			_portrait.draw(_screen, origin, _animation ? _animationFrame : _heldFrame);
		} else if (_portraitIdleStart) {
			_portraitIdle.draw(_screen, origin, MIN<uint>(_portraitIdle.frameCount() - 1, (_roomTime - _portraitIdleStart) / 60));
		} else {
			static const byte eyes[] = {65, 76, 87, 98, 106, 114};
			const uint frame = _portraitPose >= 4 ? _portraitFrame : 55 + _portraitPose * 11 +
				(_speechIndex >= 0 && !_npcSpeaking ? _audio.mouth(_system->getMillis() - _speechStart) : 0);
			_portrait.draw(_screen, origin, frame);
			if (!_portraitDirection)
				_portrait.draw(_screen, origin, eyes[_portraitPose] - (_portraitBlink != 0));
		}
		for (uint i = 0; i < _items.size(); ++i) {
			const Common::Rect rect = kInventoryGrid.itemRect(_items.size(), i);
			if (_shownItem && _shownItem == _items[i]) {
				const Common::Point pos(rect.left + (172 - rect.left) * _zoomStep / 6,
					rect.top + (kRunawayViewportTop + 106 - rect.top) * _zoomStep / 6);
				_itemZoom.draw(_screen, pos, itemFrame(_shownItem) * 7 + 6 - _zoomStep);
			} else if (!_shownItem) {
				_icons.draw(_screen, Common::Point(rect.left, rect.top), itemFrame(_items[i]));
			}
		}
	}
	if (_dialogue) {
		_choices.draw(_screen, _font, _mouse);
	} else if (!_subtitle.empty() && ConfMan.getBool("subtitles")) {
		drawSubtitle(_speechColor);
	} else if (!_inventory && !_backgroundText.empty() && ConfMan.getBool("subtitles")) {
		drawSubtitle(_backgroundColor, _backgroundText);
	} else if (_speechIndex < 0 && _commands.empty()) {
		const Common::U32String text = caption(_inventory ? inventoryAt(_mouse) : _hovered);
		drawRunawayCaption(_screen, _font, text, RunawayFont::getColor(9));
	}
}

void RunawayEngine::drawSubtitle(byte color, const Common::U32String &text) {
	// Movies and rooms use the same Runaway 2 palette. Only some entries match Runaway 1.
	uint16 ink;
	switch (color) {
	case 12: case 39: case 40: ink = RunawayFont::getColor(0); break;
	case 17: ink = _screen.format.RGBToColor(210, 0, 190); break;
	case 34: ink = _screen.format.RGBToColor(229, 0, 79); break;
	case 36: ink = RunawayFont::getColor(37); break;
	case 37: ink = RunawayFont::getColor(36); break;
	case 41: ink = _screen.format.RGBToColor(148, 0, 132); break;
	case 42: ink = _screen.format.RGBToColor(74, 198, 255); break;
	case 43: ink = _screen.format.RGBToColor(0, 110, 250); break;
	case 44: ink = _screen.format.RGBToColor(82, 240, 44); break;
	case 45: ink = _screen.format.RGBToColor(31, 130, 214); break;
	case 46: ink = _screen.format.RGBToColor(174, 210, 232); break;
	case 49: ink = _screen.format.RGBToColor(235, 235, 60); break;
	case 50: ink = _screen.format.RGBToColor(220, 125, 237); break;
	case kCamilleColor: ink = _screen.format.RGBToColor(218, 85, 84); break;
	case 48: ink = RunawayFont::getColor(31); break;
	case kCaptainColor: ink = RunawayFont::getColor(22); break;
	case kGuardColor: ink = RunawayFont::getColor(27); break;
	default: ink = RunawayFont::getColor(color); break;
	}

	drawRunawaySubtitle(_screen, _font, text, ink, kLineHeight);
}

void RunawayEngine::updateCursor() {
	const bool visible = _speechIndex < 0 && _commands.empty() && !_animation && !actionBlocksInput();
	CursorMan.showMouse(visible);
	if (!visible)
		return;
	const Hotspot *spot = hotspot(_hovered);
	int tile = 0;
	if (_selected) {
		tile = itemCursor(_selected) + (_inventory ? inventoryAt(_mouse) != 0 : spot != nullptr);
	} else if (spot) {
		tile = spot->usingSecondary(_alternate) ? spot->secondaryVerb : spot->primaryVerb == 2 ? 2 : 1;
	} else if (_inventory && inventoryAt(_mouse)) {
		tile = _alternate ? 1 : 2;
	}
	_cursor.update(_cursors, tile);
}

} // End of namespace Runaway2
} // End of namespace Hollywood
