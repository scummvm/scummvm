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
	if (chapterTwo())
		return id - 1;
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

Common::Rect RunawayEngine::itemRect(uint slot) const {
	const uint n = _items.size();
	const uint cols = n <= 4 ? MAX<uint>(1, n) : n <= 8 ? 4 : n <= 15 ? 5 : 6;
	const uint rows = (n + cols - 1) / cols;
	const int x = 356 - (cols - 1) * 48 + (slot % cols) * 96;
	const int y = kRunawayViewportTop + 260 - (rows - 1) * 48 + (slot / cols) * 96;
	return Common::Rect(x, y, x + 88, y + 88);
}

byte RunawayEngine::inventoryAt(Common::Point mouse) const {
	for (uint i = 0; i < _items.size(); ++i) {
		if (itemRect(i).contains(mouse))
			return _items[i];
	}
	return 0;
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
	for (uint i = 0; i < _room->topicCount; ++i) {
		if (_room->topics[i].question == question)
			_available[i] = enabled;
	}
}

void RunawayEngine::beginDialogue(uint variant) {
	if (variant != 255) {
		_page = _demo ? 0 : variant;
		_available.resize(_room->topicCount);
		for (uint i = 0; i < _room->topicCount; ++i)
			_available[i] = _room->topics[i].available;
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
	_choices.clear();
	_choiceLines.clear();
	_choiceRects.clear();
	const int textWidth = 968 - _font.getCharWidth('~');
	int height = 0;
	for (uint i = 0; i < _room->topicCount; ++i) {
		if (_available[i] && _room->topics[i].page == _page) {
			_choices.push_back(i);
			Common::U32String text;
			const bool doorbell = _room->id == kSimonsHouse && _page == 0 && !_room->topics[i].slot;
			const bool notebook = _room->id == kMilitaryCamp && _room->topics[i].question != 8;
			const bool names = _room->id == kBeachBar && (_page == 15 || _page == 24 || _page == 32 || _page == 40);
			const uint row = notebook || (_room->id == kBallRoom && _room->topics[i].slot != 9) ? 90 :
				_room->id == kKaiTalk || names ? 81 : doorbell ? 2 : _room->id == kCabin && _page == 30 ? 85 : 80;
			const int line = _audio.findLine(speechRoom() * 10000U + row * 1000 + _room->topics[i].question * 10);
			if (line >= 0)
				_audio.readLine(line, text);
			Common::Array<Common::U32String> lines;
			_font.wordWrapText(text, textWidth, lines);
			const int choiceHeight = MAX<uint>(1, lines.size()) * 21 + 8;
			_choiceRects.push_back(Common::Rect(20, height, 1004, height + choiceHeight));
			height += choiceHeight;
			_choiceLines.push_back(Common::move(lines));
		}
	}
	for (Common::Rect &rect : _choiceRects)
		rect.translate(0, kRunawayScreenHeight - 12 - height);
	// Some one-shot submenus have no explicit way back to the main questions.
	if (_choices.empty() && _page && (chapterTwo() || chapterFour() || chapterThree()) && !_demo) {
		_page = 0;
		listTopics();
		return;
	}
	_dialogue = !_choices.empty();
	if (_choices.size() == 1)
		chooseTopic(0);
}

void RunawayEngine::cancelDialogue() {
	// Escape uses a farewell even on pages that don't offer one.
	uint question;
	_dialogue = false;
	switch (_room->id) {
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
		if (!_page) {
			const byte greeting = randomVariant(4);
			setFlag(kHoundGreeting, greeting);
			say(80, greeting ? 12 + greeting : 10);
			reply(90, 10);
			reply(90, 11);
			reply(90, 12 + greeting);
		}
		_page = 10;
		question = 37;
		break;
	default:
		return;
	}

	for (uint i = 0; i < _room->topicCount; ++i) {
		const Topic &topic = _room->topics[i];
		if (topic.question != question || topic.next != 255)
			continue;
		if (chapterFive())
			chooseYachtTopic(topic);
		else
			choosePirateTopic(topic);
		return;
	}
}

void RunawayEngine::chooseTopic(uint index) {
	if (index >= _choices.size())
		return;
	const uint i = _choices[index];
	const Topic &topic = _room->topics[i];
	_dialogue = false;
	if (topic.once)
		_available[i] = false;
	if (chapterTwo())
		chooseChapterTwoTopic(topic);
	else if (chapterThree())
		chooseChapterThreeTopic(topic);
	else if (chapterFour())
		chooseChapterFourTopic(topic);
	else if (chapterFive())
		chooseYachtTopic(topic);
	else if (chapterSix())
		choosePirateTopic(topic);
}

void RunawayEngine::click(Common::Point mouse, bool alternate) {
	_idleBody.interact(_roomTime);
	_portraitRest = _roomTime;
	if (_speechIndex >= 0) {
		advanceSpeech();
		return;
	}
	if (_commandDelay) {
		_commandDelay = 0;
		return;
	}
	if (!_commands.empty() || _animation || _pendingAction || _zoomDirection || _portraitIdleStart)
		return;
	if (_dialogue) {
		for (uint i = 0; !alternate && i < _choiceRects.size(); ++i) {
			if (_choiceRects[i].contains(mouse)) {
				chooseTopic(i);
				break;
			}
		}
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
			if (_room->id == kGlobe || _room->id == kIslandMap)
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
		const bool use = spot->usingSecondary(_alternate);
		const ItemAction *item = _selected ? itemAction(id) : nullptr;
		const uint action = _selected ? (item ? item->action : 1) : use ? spot->use : spot->look;
		const int approach = _selected ? 0 : use ? spot->approachUse : spot->approachLook;
		_selected = 0;
		_alternate = false;
		if (_room->id == kStatueHead && flag(kRaisedCatwalk)) {
			faceStatueHotspot(id);
		} else if (canWalkInRoom() && approach == 1 && spot->approach.x >= 0 && spot->approach.y > 0) {
			_pendingAction = action;
			walk(spot->approach, runawayFacingTo(spot->approach, spot->lookAt), true);
			if (_walk.active())
				return;
			_pendingAction = 0;
		} else if (spot->lookAt != Common::Point()) {
			_facing = runawayFacingTo(_position, spot->lookAt);
		}
		perform(action);
	} else if (_room->id == kColiseum && !id) {
		const ItemAction *item = _selected ? itemAction(0) : nullptr;
		_selected = 0;
		_alternate = false;
		perform(item ? item->action : 317);
	} else if (!_selected && _room->id == kMilitaryCamp && id == 11) {
		perform(321);
	} else if (!_selected && canWalkInRoom()) {
		walk(Common::Point(mouse.x + _camera.x, mouse.y - kRunawayViewportTop + _camera.y), 0xff);
	}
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
			const char *pattern = chapterSix() ? chapterSixCombination((Item)_selected, (Item)id).caption : "USE # WITH @";
			return RunawayStrings::formatActionCaption(_strings.translate(pattern),
				_strings.translate(itemName(_selected)), target);
		}
		return target;
	}
	if (!id && _room->id == kColiseum && _mouse.y >= kRunawayViewportTop && _mouse.y < kRunawayViewportTop + kRunawayViewportHeight) {
		if (!_selected)
			return _strings.translate("GET CLOSER TO THE OPENING");
		const ItemAction *item = itemAction(0);
		if (item && item->caption)
			return _strings.translate(item->caption);
	}
	const Hotspot *spot = hotspot(id);
	if (!spot)
		return _strings.translate(itemName(_selected));
	const Common::U32String name = hotspotName(id);
	if (_selected) {
		const ItemAction *item = itemAction(id);
		const char *pattern = item && item->caption ? item->caption : "USE # WITH @";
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
	if (chapterTwo() && use) {
		if (const char *caption = chapterTwoCaption(id))
			pattern = caption;
	} else if (!chapterTwo() && !chapterFour()) {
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
		if (_portraitIdleStart) {
			_portraitIdle.draw(_screen, origin, MIN<uint>(_portraitIdle.frameCount() - 1, (_roomTime - _portraitIdleStart) / 60));
		} else {
			static const byte eyes[] = {65, 76, 87, 98, 106, 114};
			const uint frame = _portraitPose >= 4 ? _portraitFrame : 55 + _portraitPose * 11 +
				(_speechIndex >= 0 ? _audio.mouth(_system->getMillis() - _speechStart) : 0);
			_portrait.draw(_screen, origin, frame);
			if (!_portraitDirection)
				_portrait.draw(_screen, origin, eyes[_portraitPose] - (_portraitBlink != 0));
		}
		for (uint i = 0; i < _items.size(); ++i) {
			const Common::Rect rect = itemRect(i);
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
		_screen.fillRect(Common::Rect(0, _choiceRects.front().top - 8, _screen.w, _screen.h), 0);
		const int markerWidth = _font.getCharWidth('~');
		for (uint i = 0; i < _choiceLines.size(); ++i) {
			const uint16 color = RunawayFont::getColor(_choiceRects[i].contains(_mouse) ? 16 : 15);
			_font.drawChar(_screen.surfacePtr(), '~', 28, _choiceRects[i].top, color);
			for (uint j = 0; j < _choiceLines[i].size(); ++j)
				_font.drawString(&_screen, _choiceLines[i][j], 28 + markerWidth, _choiceRects[i].top + 21 * j, 968 - markerWidth, color);
		}
	} else if (!_subtitle.empty() && ConfMan.getBool("subtitles")) {
		drawSubtitle(_speechColor);
	} else if (!_inventory && !_backgroundText.empty() && ConfMan.getBool("subtitles")) {
		drawSubtitle(_backgroundColor, _backgroundText);
	} else if (_speechIndex < 0 && _commands.empty()) {
		const Common::U32String text = caption(_inventory ? inventoryAt(_mouse) : _hovered);
		_font.drawString(&_screen, text, 20, kRunawayViewportTop + kRunawayViewportHeight, _screen.w - 40, RunawayFont::getColor(9), Graphics::kTextAlignCenter);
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

	Common::Array<Common::U32String> lines;
	_font.wordWrapText(text, _screen.w - 40, lines);
	for (uint i = 0; i < MIN<uint>(4, lines.size()); ++i)
		_font.drawString(&_screen, lines[i], 20, kRunawayViewportTop + kRunawayViewportHeight + 21 * i,
				_screen.w - 40, ink, Graphics::kTextAlignCenter);
}

void RunawayEngine::updateCursor() {
	const bool visible = _speechIndex < 0 && _commands.empty() && !_animation && !_pendingAction;
	CursorMan.showMouse(visible);
	if (!visible)
		return;
	const Hotspot *spot = hotspot(_hovered);
	int tile = 0;
	if (_selected) {
		tile = 15 + itemFrame(_selected) * 2 + (_inventory ? inventoryAt(_mouse) != 0 : spot != nullptr);
	} else if (spot) {
		tile = spot->usingSecondary(_alternate) ? spot->secondaryVerb : spot->primaryVerb == 2 ? 2 : 1;
	} else if (_inventory && inventoryAt(_mouse)) {
		tile = _alternate ? 1 : 2;
	}
	if (_cursorTile != tile) {
		const int x = tile % 15 * 60, y = tile / 15 * 60;
		_cursor.copyRectToSurface(_cursors, 0, 0, Common::Rect(x, y, x + 60, y + 60));
		CursorMan.replaceCursor(_cursor.getPixels(), 60, 60, 30, 30, *(const uint16 *)_cursors.getPixels(), &_cursor.format);
		_cursorTile = tile;
	}
}

} // End of namespace Runaway2
} // End of namespace Hollywood
