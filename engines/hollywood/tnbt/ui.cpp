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
#include "common/memstream.h"
#include "common/system.h"
#include "graphics/cursorman.h"
#include "hollywood/tnbt/engine.h"
#include "image/jpeg.h"
#include "image/png.h"

namespace Hollywood {
namespace NextBigThing {

// The largest of the five sheets of cursors, that the original uses on a screen as large as this one.
static const uint kCursorChunk = 4;
static const int kItemCursorColumns = 15;
static const int kRefusingTile = 47, kFirstItemTile = 256;

static const uint kBagChunk = 17, kToolbarChunk = 42;
static const int kBagColumns = 7, kBagSlots = 21, kSlotSize = 192, kSlotPitch = 196;
static const int kBagX = 276, kBagY = 248;

static Common::Rect toolbarArea() {
	return Common::Rect(600, 0, 1320, 160);
}

bool NextBigThingEngine::loadPicture(ChunkArchive &archive, uint chunk, Graphics::ManagedSurface &picture) {
	const Graphics::PixelFormat format = Graphics::PixelFormat::createFormatRGBA32();
	Common::Array<byte> data;
	if (!archive.readVariableChunk(chunk, data))
		return false;
	Common::MemoryReadStream stream(data.data(), data.size());
	Image::PNGDecoder png;
	Image::JPEGDecoder jpeg;
	jpeg.setOutputPixelFormat(format);
	const bool photo = data.size() > 2 && data[0] == 0xff && data[1] == 0xd8;
	Image::ImageDecoder &decoder = photo ? (Image::ImageDecoder &)jpeg : (Image::ImageDecoder &)png;
	if (!decoder.loadStream(stream))
		return false;
	picture.convertFrom(*decoder.getSurface(), format);
	return true;
}

bool NextBigThingEngine::loadInterface() {
	ChunkArchive archive;
	if (!archive.open("RESOURCE.IFZ", 95, true) || !_font.load(archive, Font::kSize36) || !_lineFont.load(archive, Font::kSize48) ||
			!loadPicture(archive, kCursorChunk, _cursors))
		return false;
	for (uint i = 0; i < kButtonCount; ++i) {
		if (!_toolbar[i].load(archive, kToolbarChunk + i, RoomGraphic::kWideAnimation))
			return false;
	}
	_toolbarLayer.create(toolbarArea().width(), toolbarArea().height(), _screen.format);
	return _texts.load() && _audio.load();
}

Common::U32String NextBigThingEngine::hotspotName(byte spot) const {
	if (spot >= kHelpButton)
		return _texts.get(0, kButtonNames, spot - kHelpButton);
	if (_summary) {
		const Goal *goal = goalAt(spot);
		return goal ? _texts.get(0, kHotspotNames, goal->number) : Common::U32String();
	}
	if (_inventory) {
		const ItemInfo info = itemInfo(spot);
		return _texts.get(chapter() * 100, kHotspotNames, info.name ? info.name : spot, info.nameVariant);
	}
	const RoomInfo::Hotspot &hotspot = _room.hotspots[spot];
	return _texts.get(_room.id, kHotspotNames, hotspot.name, hotspot.nameVariant);
}

byte NextBigThingEngine::hotspotAt(Common::Point position) const {
	if (_toolbarState == kToolbarOpen && toolbarArea().contains(position))
		return buttonAt(position);
	const byte spot = _map.at(RoomMap::kHotspot, position + _camera);
	return spot < RoomInfo::kHotspotCount ? spot : 0;
}

byte NextBigThingEngine::buttonAt(Common::Point position) const {
	static const struct {
		int16 x, y;
		uint radius;
	} buttons[kButtonCount] = {{670, 70, 60}, {810, 70, 60}, {960, 80, 72}, {1110, 70, 60}, {1250, 70, 60}};
	for (uint i = 0; i < kButtonCount; ++i) {
		if (position.sqrDist(Common::Point(buttons[i].x, buttons[i].y)) <= buttons[i].radius * buttons[i].radius)
			return kHelpButton + i;
	}
	return 0;
}

bool NextBigThingEngine::isButtonEnabled(byte button) const {
	switch (button) {
	case kHelpButton:
		return _state.difficulty < kMedium;
	case kHotspotsButton:
		return _state.difficulty < kHard;
	default:
		return true;
	}
}

void NextBigThingEngine::hideToolbar() {
	_toolbarState = kToolbarHidden;
	_toolbarAlpha = 0;
	Common::fill(_toolbarFrames, _toolbarFrames + kButtonCount, 0);
}

void NextBigThingEngine::advanceToolbar() {
	const uint kOpenFrame = 5, kBrightFrame = 12, kDisabledFrame = 13, kNextFrame = 2, kMiddle = kButtonCount / 2, kFade = 25;
	const int kTop = 8;
	const bool allowed = !_busy && !_inventory && !_summary, inside = allowed && toolbarArea().contains(_mouse);
	switch (_toolbarState) {
	case kToolbarHidden:
		// The bar comes when the mouse goes to the top of the screen.
		if (allowed && (_mouse.y < kTop || _toolbarCalled)) {
			_toolbarState = kToolbarOpens;
			_toolbarAlpha = 255;
			_toolbarEntered = false;
		}
		break;
	case kToolbarOpens: {
		// The buttons start one after the other, from the middle.
		byte frames[kButtonCount];
		Common::copy(_toolbarFrames, _toolbarFrames + kButtonCount, frames);
		for (uint i = 0; i < kButtonCount; ++i) {
			const uint previous = i < kMiddle ? i + 1 : i - 1;
			if (frames[i] < kOpenFrame && (i == kMiddle || frames[previous] >= kNextFrame))
				++_toolbarFrames[i];
			if (_toolbarFrames[i] == kOpenFrame && !isButtonEnabled(kHelpButton + i))
				_toolbarFrames[i] = kDisabledFrame;
		}
		if (_toolbarFrames[0] >= kOpenFrame)
			_toolbarState = kToolbarOpen;
		break;
	}
	case kToolbarOpen:
		// The one under the mouse shines.
		for (uint i = 0; i < kButtonCount; ++i) {
			if (isButtonEnabled(kHelpButton + i))
				_toolbarFrames[i] = inside && _spot == kHelpButton + i ? MIN<uint>(_toolbarFrames[i] + 1, kBrightFrame) : kOpenFrame;
		}
		_toolbarEntered |= inside;
		if (!inside && (!allowed || _toolbarEntered || _mouse.y > toolbarArea().bottom))
			_toolbarState = kToolbarLeaves;
		break;
	case kToolbarLeaves:
		if (inside)
			_toolbarState = kToolbarReturns;
		else if (_toolbarAlpha > kFade)
			_toolbarAlpha -= kFade;
		else
			hideToolbar();
		break;
	case kToolbarReturns:
		if (!inside) {
			_toolbarState = kToolbarLeaves;
		} else if (_toolbarAlpha + kFade < 255) {
			_toolbarAlpha += kFade;
		} else {
			_toolbarAlpha = 255;
			_toolbarState = kToolbarOpen;
		}
		break;
	default:
		break;
	}
	_toolbarCalled = false;
}

void NextBigThingEngine::drawToolbar() {
	if (!_toolbarAlpha)
		return;
	const Common::Rect area = toolbarArea();
	_toolbarLayer.clear();
	for (uint i = 0; i < kButtonCount; ++i) {
		if (_toolbarFrames[i])
			_toolbar[i].draw(_toolbarLayer, Common::Point(-area.left, -area.top), _toolbarFrames[i]);
	}
	_screen.transBlitFrom(_toolbarLayer, Common::Point(area.left, area.top), 0, false, _toolbarAlpha);
}

void NextBigThingEngine::advanceInterface(uint elapsed) {
	const uint kStep = 40;
	for (_interfaceTime += elapsed; _interfaceTime >= kStep; _interfaceTime -= kStep) {
		advanceToolbar();
		advancePage();
	}
}

byte NextBigThingEngine::inventoryAt(Common::Point position) const {
	const int x = position.x - kBagX, y = position.y - kBagY;
	if (x < 0 || y < 0 || x >= kBagColumns * kSlotPitch || x % kSlotPitch >= kSlotSize || y % kSlotPitch >= kSlotSize)
		return 0;
	const uint slot = y / kSlotPitch * kBagColumns + x / kSlotPitch;
	return slot < _state.items.size() && _state.items[slot] != _held ? _state.items[slot] : 0;
}

void NextBigThingEngine::toggleInventory() {
	_inventory = !_inventory;
	_spot = 0;
	if (!_inventory)
		return;
	_held = 0;
	// Behind the items the room turns to sepia.
	drawRoom();
	turnToSepia();
	ChunkArchive archive;
	Graphics::ManagedSurface bag;
	if (!archive.open("RESOURCE.IFZ", 95, true) || !loadPicture(archive, kBagChunk, bag)) {
		fail("Cannot load the inventory");
		return;
	}
	_bag.copyFrom(_screen);
	_bag.transBlitFrom(bag);
}

void NextBigThingEngine::drawInventory() {
	// In chapters 3 and 6 the first icon is an empty one, for what the player does not have. It has no cursor, so the icons of
	// the other items come one place after their cursors.
	const bool shifted = chapter() == 3 || chapter() == 6;
	_screen.simpleBlitFrom(_bag);
	for (int i = 0; i < MIN<int>(kBagSlots, _state.items.size()); ++i) {
		// The item under the mouse shines little by little.
		const byte item = _state.items[i];
		const uint icon = itemInfo(item).picture + (shifted && item > kNoTickets);
		const uint frame = _spot == item ? MIN<uint>(5, (_time - _cursorStart) / 30) : 0;
		if (_held != item)
			_itemIcons.draw(_screen, Common::Point(kBagX + i % kBagColumns * kSlotPitch, kBagY + i / kBagColumns * kSlotPitch),
				icon * 6 + frame);
	}
}

Verb NextBigThingEngine::defaultVerb(byte spot) const {
	if (_summary)
		return spot == kPageEdge ? kGo : kUse;
	return _inventory || spot >= kHelpButton ? kUse : (Verb)_room.hotspots[spot].verb;
}

Verb NextBigThingEngine::nextVerb(byte spot, Verb verb) const {
	static const Verb verbs[][2] = {{kLook, kUse}, {kLook, kTalk}, {kUse, kTalk}, {kLook, kGo}, {kUse, kGo}};
	const uint pair = _inventory ? 1 : spot >= kHelpButton ? 0 : _room.hotspots[spot].verbs;
	return pair && pair <= ARRAYSIZE(verbs) ? verbs[pair - 1][verb == verbs[pair - 1][0]] : verb;
}

static uint pulse(uint frame) {
	return frame % 14 < 8 ? frame % 14 : 14 - frame % 14;
}

static int arrowTile(byte arrow, byte direction, uint frame) {
	// Through a door or up the stairs an arrow opens, then goes on moving.
	static const byte arrows[][16] = {
		{4, 6, 7, 16, 17, 18, 19, 20, 21, 22, 23, 22, 21, 20, 19, 18},
		{4, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 14, 13, 12, 11, 10}
	};
	const uint first = 48 + direction * 24;
	if (!arrow || arrow > ARRAYSIZE(arrows))
		return first + pulse(frame);
	return first + arrows[arrow - 1][frame < 16 ? frame : 6 + (frame - 6) % 10];
}

int NextBigThingEngine::cursorTile() const {
	const uint frame = (_time - _cursorStart) / kFrameTime, highlight = frame % 12;
	if (_refusing)
		return kRefusingTile;
	if (_summary && _spot == kPageEdge) {
		// Around the page of the goals the arrow points away from it.
		static const byte directions[3][3] = {{7, 0, 1}, {6, 0, 2}, {5, 4, 3}};
		const uint row = _mouse.y < 180 ? 0 : _mouse.y < 900 ? 1 : 2, column = _mouse.x < 320 ? 0 : _mouse.x < 1600 ? 1 : 2;
		return arrowTile((_mouse.x < kWidth / 2) == (_mouse.y < kHeight / 2) ? 1 : 2, directions[row][column], frame);
	}
	if (_summary || _pointing)
		return pulse(frame);
	// Some hotspots have no verb: they are like the rest of the room.
	const bool active = _spot && _verb;
	if (_held)
		return kFirstItemTile + itemInfo(_held).picture * kItemCursorColumns +
			(active ? 8 + (highlight < 7 ? highlight : 12 - highlight) : pulse(frame));
	return active && _spot < kHelpButton ? hotspotTile(_spot, _verb, frame) : pulse(frame);
}

int NextBigThingEngine::hotspotTile(byte spot, Verb verb, uint frame) const {
	const uint icon = frame % 21, slowPulse = icon < 8 ? icon : icon < 15 ? 7 : 21 - icon;
	if (_inventory || verb != kGo)
		return (verb == kLook ? 8 : verb == kUse ? (!_inventory && _room.hotspots[spot].arrow ? 24 : 16) : 32) + slowPulse;
	return arrowTile(_room.hotspots[spot].arrow, _room.hotspots[spot].arrowDirection, frame);
}

Common::Rect NextBigThingEngine::cursorRect(int tile, int columns) {
	Common::Rect rect(kCursorSize, kCursorSize);
	rect.moveTo(tile % columns * kCursorSize, tile / columns * kCursorSize);
	return rect;
}

void NextBigThingEngine::setCursorTile(int tile) {
	if (_cursor == tile)
		return;
	const bool item = tile >= kFirstItemTile;
	Graphics::ManagedSurface &sheet = item ? _itemCursors : _cursors;
	const Common::Rect rect = item ? cursorRect(tile - kFirstItemTile, kItemCursorColumns) : cursorRect(tile);
	assert(rect.bottom <= sheet.h);
	CursorMan.replaceCursor(sheet.getSubArea(rect), kCursorSize / 2, kCursorSize / 2, 0);
	_cursor = tile;
}

void NextBigThingEngine::updatePointer() {
	const bool enabled = !_busy || _refusing || _pointing || !_choices.empty();
	CursorMan.showMouse(enabled);
	if (!enabled)
		return;
	const byte spot = _busy ? 0 : _summary ? pageSpotAt(_mouse) : _inventory ? inventoryAt(_mouse) : hotspotAt(_mouse);
	if (!_busy && spot != _spot) {
		const Verb verb = defaultVerb(spot);
		// The cursor has a sound when it changes, also when it goes back to the cross.
		const bool silent = _held || _inventory || (_summary && spot != kPageEdge);
		const uint before = _spot < kHelpButton && _spot ? _verb : 0, now = spot < kHelpButton && spot ? verb : 0;
		if (!silent && now != before)
			playInterfaceSound(0);
		_spot = spot;
		_verb = verb;
		_cursorStart = _time;
	}
	setCursorTile(cursorTile());
	// An item goes out of the inventory with the mouse.
	if (!_busy && _inventory && _held && !Common::Rect(252, 223, 1668, 856).contains(_mouse))
		toggleInventory();
}

void NextBigThingEngine::click(bool right) {
	const uint kDoubleClickArea = 100;
	const uint32 now = gameTime();
	const bool twice = !right && now - _clickTime < kDoubleClickTime && _mouse.sqrDist(_clickPlace) < kDoubleClickArea;
	_clickTime = right || twice ? now - kDoubleClickTime : now;
	_clickPlace = _mouse;
	_exitSpot = 0;
	updatePointer();
	if (_fading || (!right && _scene->interrupt(*this)))
		return;
	if (_summary) {
		clickSummary(right);
		return;
	}
	if (right && _held) {
		_held = 0;
		return;
	}
	if (_inventory && !_spot) {
		toggleInventory();
		return;
	}
	if (right) {
		if (_spot && _verb != nextVerb(_spot, _verb)) {
			_verb = nextVerb(_spot, _verb);
			_cursorStart = _time;
			playInterfaceSound(0);
		}
		return;
	}
	const byte spot = _spot;
	if (spot >= kHelpButton) {
		pressButton(spot);
		return;
	}
	if (_inventory) {
		_busy = true;
		if (_held)
			combine(spot);
		else if (_verb == kLook)
			examine(spot);
		else if (chapter() == 2 && spot == kNoPressPass)
			useNothing(kUsedNoPressPass200, 15);
		else if (chapter() == 3 && spot == kNoTickets)
			useNothing(kUsedNoTickets300, 13);
		else if (chapter() == 6 && spot == kNoPassNoTickets)
			useNothing(kUsedNoPass600, 11);
		else
			_held = spot;
		_busy = false;
		return;
	}
	const bool leaves = spot && !_held && _verb == kGo && _room.hotspots[spot].leavesAtOnce;
	if (leaves && !twice && !_walk.active()) {
		// Before the player goes to an exit there is some time for a second click.
		_exitSpot = spot;
	} else if (spot || !twice || !_walk.active() || _action.spot || !jump()) {
		startAction(spot, spot ? _verb : kGo);
		if (leaves && twice) {
			_walk.reset(_state.position);
			_action.atOnce = true;
		}
	}
}

void NextBigThingEngine::pressButton(byte button) {
	_scene->interrupt(*this);
	if (!isButtonEnabled(button)) {
		refuse();
		return;
	}
	hideToolbar();
	switch (button) {
	case kInventoryButton:
		toggleInventory();
		return;
	case kMenuButton:
		showMenu();
		return;
	default:
		break;
	}
	_busy = true;
	if (button == kHelpButton)
		showHelp();
	else if (button == kHotspotsButton)
		showAllHotspots();
	else
		showSummary();
	_busy = false;
}

int NextBigThingEngine::choose() {
	const Common::Array<byte> options = _dialogue.visibleOptions();
	if (options.empty())
		return -1;
	// The player does not have to choose the last option of a menu.
	int selected = 0;
	if (options.size() > 1) {
		Common::Array<Common::U32String> labels;
		for (byte number : options)
			labels.push_back(_texts.get(_room.texts, _dialogue.option(number).row, _dialogue.option(number).variant));
		_choices.set(_lineFont, labels);
		selected = -1;
		bool cancel = false;
		while (running() && !cancel && selected < 0) {
			tick();
			RunawayAction action;
			while (selected < 0 && pollGameInput(action)) {
				if (action == kLeftClick)
					selected = _choices.choiceAt(_mouse);
				else if (action == kCancelAction)
					cancel = true;
			}
		}
		_choices = DialogueChoices();
	}
	if (selected < 0)
		return -1;
	const uint number = options[selected];
	_dialogue.choose(number);
	const Dialogue::Option option = _dialogue.option(number);
	_event = option.event;
	_eventTime = gameTime() + option.delay * 250;
	if (!option.silent)
		say(option.row, option.variant);
	if (option.answerRow || option.answerVariant)
		say(option.answerRow, option.answerVariant);
	return number;
}

uint32 NextBigThingEngine::speakerColor(byte speaker) const {
	static const byte colors[TextStore::kSpeakerCount][3] = {
		{255, 255, 255}, {255, 0, 0}, {255, 192, 0}, {144, 246, 255}, {255, 255, 255}, {255, 120, 0}, {206, 255, 100},
		{164, 255, 166}, {191, 155, 204}, {255, 241, 99}, {71, 255, 197}, {163, 255, 44}, {205, 125, 255},
		{164, 255, 166}, {255, 44, 0}, {255, 44, 44}, {255, 0, 0}, {222, 161, 245}, {219, 254, 99}, {255, 120, 0},
		{255, 64, 0}, {255, 44, 44}, {205, 125, 255}, {206, 255, 100}, {255, 120, 0}, {255, 77, 173}, {191, 140, 255},
		{255, 44, 84}, {163, 255, 44}, {163, 255, 44}, {166, 255, 106}, {135, 149, 255}, {224, 0, 0}, {106, 255, 109},
		{255, 77, 173}, {144, 246, 255}, {191, 140, 255}, {255, 44, 84}, {203, 148, 148}, {191, 155, 204}
	};
	const byte *color = colors[speaker < TextStore::kSpeakerCount ? speaker : 0];
	return _screen.format.RGBToColor(color[0], color[1], color[2]);
}

bool NextBigThingEngine::hasSubtitles(Audio::Mixer::SoundType type) const {
	return ConfMan.getBool("subtitles") || ConfMan.getBool("speech_mute") || !_mixer->getVolumeForSoundType(type);
}

void NextBigThingEngine::draw() {
	if (_closeup.w)
		_screen.simpleBlitFrom(_closeup);
	else if (_inventory)
		drawInventory();
	else
		drawRoom();
	if (_light < 1)
		dimScreen();
	if (_pageFrame.w)
		drawPage();
	drawToolbar();
	if (!_choices.empty())
		_choices.draw(_screen, _lineFont, _mouse, speakerColor(playerSpeaker()), _screen.format.RGBToColor(255, 160, 0));
	else if (_speaking && !_subtitle.empty() && hasSubtitles(Audio::Mixer::kSpeechSoundType))
		drawSubtitle(_screen, _lineFont, _subtitle, speakerColor(_speaker));
	else if (!_busy)
		drawHotspotName();
}

void NextBigThingEngine::drawHotspotName() {
	const Common::U32String name = _spot ? hotspotName(_spot) : Common::U32String();
	if (name.empty())
		return;
	// The name goes on the side of the cursor that has more room on the screen.
	const bool page = _inventory || _summary || _spot >= kHelpButton;
	const Common::Point place = page ? _mouse : _room.hotspots[_spot].namePoint - _camera;
	const int width = _font.getStringWidth(name), margin = kCursorSize / 2;
	const int x = place.x < kWidth / 2 ? _mouse.x + margin : _mouse.x - margin - width;
	const int y = place.y < kHeight / 2 ? _mouse.y + margin : _mouse.y - margin - _font.getFontHeight();
	_font.drawString(&_screen, name, x, y, width, _screen.format.RGBToColor(255, 255, 255));
}

} // End of namespace NextBigThing
} // End of namespace Hollywood
