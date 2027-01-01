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
#include "common/endian.h"
#include "common/events.h"
#include "common/memstream.h"
#include "graphics/cursorman.h"
#include "image/bmp.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

static const RunawayInventoryGrid kInventoryGrid = {96, 6};
static const Common::Point kInventoryOffset(386, -36);

bool loadInterfaceBitmap(Common::File &file, uint chunk, int width, int height, Graphics::ManagedSurface &sheet) {
	Common::Array<byte> pixels;
	if (!readRunawayIndexedChunk(file, 24, 319, chunk, pixels))
		return false;
	Common::MemoryReadStream stream(pixels.data(), pixels.size());
	Image::BitmapDecoder bitmap;
	if (!bitmap.loadStream(stream) || !bitmap.getSurface() || bitmap.getSurface()->w != width ||
			bitmap.getSurface()->h != height || !bitmap.getSurface()->format.aBits())
		return false;
	sheet.copyFrom(*bitmap.getSurface());
	return true;
}

bool RunawayEngine::loadInterface() {
	Common::File file;
	if (!file.open("RESOURCE.000") || !file.seek(20) || file.readUint32LE() != 319 * 4)
		return false;
	Common::Array<byte> pixels, metrics;
	if (!readRunawayIndexedChunk(file, 24, 319, 125, pixels) ||
			!readRunawayIndexedChunk(file, 24, 319, 126, metrics) ||
			!_font.loadWindows(Common::move(pixels), metrics, _strings.windowsCodePage()))
		return false;

	for (uint i = 0; i < ARRAYSIZE(_toolbar); ++i) {
		if (!readRunawayIndexedChunk(file, 24, 319, 250 + i, pixels) ||
				!_toolbar[i].loadPackedAnimation(Common::move(pixels), true))
			return false;
	}

	return true;
}

bool RunawayEngine::loadBank(SceneId id) {
	const uint group = id / 1000;
	if (!loadPlayer(id))
		return false;
	if (group == _bank)
		return true;

	uint bag, icons, cursors, rows, captions;
	switch (group) {
	case 1: bag = 140; icons = 176; cursors = 113; rows = 21; captions = 1; break;
	case 2: bag = 141; icons = 177; cursors = 115; rows = 36; captions = 2; break;
	case 3: bag = 142; icons = 178; cursors = 116; rows = 19; captions = 3; break;
	case 5: bag = 145; icons = 180; cursors = 121; rows = 10; captions = 5; break;
	case 6: bag = 144; icons = 181; cursors = 117; rows = 21; captions = 4; break;
	case 7: bag = 146; icons = 179; cursors = 120; rows = 13; captions = 6; break;
	default: return false;
	}

	Common::File file;
	Common::Array<byte> pixels;
	if (!file.open("RESOURCE.000") || !_strings.loadCaptions(captions) ||
			!readRunawayIndexedChunk(file, 24, 319, bag, pixels) ||
			!decodeRunawaySurface(pixels, kWidth, kHeight, _bag) ||
			!readRunawayIndexedChunk(file, 24, 319, icons, pixels) ||
			!_icons.loadPackedAnimation(Common::move(pixels), true) ||
			!loadInterfaceBitmap(file, group == 1 || group == 3 || group == 7 ? 112 : 114, 1280, 1024, _cursors) ||
			!loadInterfaceBitmap(file, cursors, 960, rows * 64, _itemCursors))
		return false;
	if (group == 3 && (!readRunawayIndexedChunk(file, 24, 319, 260, pixels) ||
			!_sheriffButton.loadPackedAnimation(Common::move(pixels), true)))
		return false;
	_cursor = -1;
	_bank = group;
	_music.stop();
	_musicCue.stop();
	return true;
}

bool FateStrings::loadCaptions(uint group) {
	// Use the shared Runaway catalog for ScummVM's save and load errors.
	if (_captions.empty())
		RunawayStrings::load();
	_captions.clear();
	Common::File file;
	if (!file.open("RESOURCE.005"))
		return false;
	// Shared verbs and each chapter have independent text keys.
	for (uint bank : {0U, group}) {
		if (!file.seek(8 + bank * 12 + 4))
			return false;
		const uint count = file.readUint32LE();
		const uint32 offset = file.readUint32LE();
		if (count > 4096 || (uint64)offset + count * 220 > (uint64)file.size() || !file.seek(offset))
			return false;
		for (uint i = 0; i < count; ++i) {
			byte record[220];
			if (file.read(record, sizeof(record)) != sizeof(record))
				return false;
			Caption caption;
			caption.room = READ_LE_UINT32(record + 4);
			caption.object = READ_LE_UINT32(record + 8);
			caption.verb = READ_LE_UINT32(record + 12);
			caption.type = READ_LE_UINT32(record + 216);
			caption.text = decodeRunawayText(record + 16, 200, i, windowsCodePage());
			// Some Spanish and English actions run a word into the target placeholder.
			const uint32 target = caption.text.find('@');
			if (target != Common::U32String::npos) {
				if (target + 1 < caption.text.size() && Common::isAlpha(caption.text[target + 1]))
					caption.text.insertChar(' ', target + 1);
				if (target && Common::isAlpha(caption.text[target - 1]))
					caption.text.insertChar(' ', target);
			}
			_captions.push_back(caption);
		}
	}
	return true;
}

Common::U32String FateStrings::caption(uint type, uint room, uint object, uint verb) const {
	for (const Caption &c : _captions) {
		if (c.room == room && c.object == object && c.verb == verb && c.type == type)
			return c.text;
	}
	return Common::U32String();
}

uint RunawayEngine::itemFrame(byte item) const {
	if (_bank == 1) {
		static const byte frames[] = {0, 0, 1, 3, 4, 5, 6, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20};
		if (item == kGlove && _state.flags[kGloveState])
			return 2 * 6;
		if (item == kManual && _state.flags[kTranslatedManual])
			return 7 * 6;
		return frames[item] * 6;
	}
	if (_bank == 3) {
		if (!item)
			return 0;
		if (item == kArrow && _state.flags[kTiedArrow])
			return 4 * 6;
		if (item == kBoot && _state.flags[kFoundLaptop])
			return 12 * 6;
		return (item - 1 + (item > kArrow) + (item > kBoot)) * 6;
	}
	if (_bank == 6)
		return chapter6ItemFrame(item);
	if (isChapter5(_state.room))
		return chapter5ItemFrame(item);
	switch (item) {
	case kFlower: return 0;
	case kBox: return 6;
	case kMachete: return 18;
	case kMints: return _state.flags[kGaveMint] ? 30 : 24;
	case kBoard: return _state.flags[kBoardState] == 3 ? 42 : _state.flags[kBoardState] == 2 ? 48 : 36;
	case kMarker: return 54;
	case kElastics: return _state.flags[kMadeBraces] ? 66 : 60;
	case kClips: return _state.flags[kMadeBraces] && useFullHospitalActions() ? 78 : 72;
	case kWeight: return 84;
	case kPlans: return 90;
	case kFlashlight: return 96;
	case kForceps: return 102;
	case kIronBar: return 108;
	case kHose: return 114;
	case kBowl: return 120 + 6 * _state.flags[kBowlState];
	case kCandles: return 138;
	case kVacuum: return 144 + 6 * _state.flags[kVacuumState];
	case kTube: return 162;
	case kShackles: return 168;
	case kPen: return 174;
	case kPhotocopy: return 180;
	case kChips: return 186;
	case kPill: return 192;
	case kKurganBody: return 198;
	case kFunnel: return 204;
	case kKey: return 210;
	default: return 0;
	}
}

uint RunawayEngine::itemLabel(byte item) const {
	if (_bank == 1) {
		switch (item) {
		case kUrn: return _state.flags[kUrnState] ? 25 + _state.flags[kUrnState] : 33;
		case kGlove: return _state.flags[kGloveState] ? 25 : 34;
		case kCryptKey: return _state.flags[kTriedLatticeKey] ? 32 : 35;
		case kManual: return _state.flags[kTranslatedManual] ? 31 : 36;
		case kWoodenBox: return _state.flags[kBoxState] ? 28 + _state.flags[kBoxState] : 37;
		default: return item;
		}
	}
	if (_bank == 3 && item == kNote && _state.flags[kSeenChapmanNote])
		return 18;
	if (_bank == 2 && item == kBox)
		return 29;
	if (_bank == 2 && item == kBowl)
		return _state.flags[kBowlState] == 2 ? 28 : 30;
	if (_bank == 5 && item == kKnife)
		return _state.flags[kExaminedKnife] ? 11 : 10;
	return item;
}

void RunawayEngine::combine(byte item) {
	if (isChapter1(_state.room))
		combineChapter1(item);
	else if (isChapter3(_state.room))
		combineChapter3(item);
	else if (_bank == 6 && _state.flags[kChapter6Phase])
		combineChapter6(item);
	else if (isChapter5(_state.room))
		combineChapter5(item);
	else
		combineChapter2(item);
}

void RunawayEngine::examine(byte item) {
	if (isChapter1(_state.room))
		examineChapter1(item);
	else if (isChapter3(_state.room))
		examineChapter3(item);
	else if (_bank == 6 && _state.flags[kChapter6Phase])
		examineChapter6(item);
	else if (isChapter5(_state.room))
		examineChapter5(item);
	else
		examineChapter2(item);
}

byte RunawayEngine::inventoryAt(Common::Point pos) const {
	const int slot = kInventoryGrid.slotAt(_state.items.size(), pos - kInventoryOffset);
	return slot < 0 ? 0 : _state.items[slot];
}

void RunawayEngine::toggleMenuInventory() {
	stopFightDialogue();
	if (_state.room == kWorkshop && _ambientLine >= 0)
		stopAmbientSpeech();
	if (_demo && _state.room != kBedroom && _state.room != kCorridor)
		return;
	stopWalk();
	_inventory = !_inventory;
	_spot = 0;
	_toolbarTime = 0;
}

void RunawayEngine::openGuide(bool hints) {
	if (_busy || _inventory || _state.room == kEnd)
		return;
	stopFightDialogue();
	_busy = true;
	resetScroll();
	_toolbarTime = _spot = 0;
	const byte held = _held;
	_held = 0;
	_ambientVoice.pause(true);
	if (hints)
		enter(kHelpRoom);
	else
		showAlmanac();
	_ambientVoice.pause(false);
	_held = held;
	_cursor = -1;
	_time = _system->getMillis();
	_busy = false;
}

// Some commands change while the pointer stays on the same object.
// The displayed verb and the response must use the same variant.
void RunawayEngine::updateTimedCommands() {
	if (isChapter1(_state.room)) {
		byte *flags = _state.flags;
		const bool crypt = _state.room == kCrypt || _state.room == kAngel || _state.room == kBasement;
		if (_time - _commandTime < (crypt || _state.room == kUrnChamber ? 4000u : 3000u))
			return;
		_commandTime = _time;
		if (crypt) {
			// In the original the cable action stops changing as soon as Gina learns its name.
			if (!flags[kAskedCable] || _restoredContent)
				flags[kCableAction] = (flags[kCableAction] + 1 + _random.getRandomNumber(2)) % 4;
		}
		_scene->updateCommands(*this);
		return;
	}
	byte *flags = _state.flags;
	if (useFullHospitalActions() && (_state.room == kCorridor || _state.room == kBedroom || _state.room == kRecreation) &&
			_time - _radiatorTime >= 6000) {
		// All the hospital radiators share one verb, on a separate timer.
		static const byte variants[] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 8, 9, 10};
		const bool tried = flags[flags[kChuckState] ? kTriedRepairedRadiator : kTriedRadiator];
		_radiatorAction = tried ? variants[_random.getRandomNumber(ARRAYSIZE(variants) - 1)] : 0;
		_radiatorTime = _time;
	}
	if (_state.room == kKurgan || _state.room == kIncinerator) {
		if (flags[kFanAction] < 2 || _time - _commandTime < 6000)
			return;
		static const byte variants[] = {7, 7, 8, 8, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 5, 5, 5, 6, 6};
		byte next;
		do {
			next = variants[_random.getRandomNumber(ARRAYSIZE(variants) - 1)];
		} while (flags[kFanAction] == next);
		flags[kFanAction] = next;
	} else {
		if (_time - _commandTime < 4000)
			return;
		_scene->updateCommands(*this);
	}
	_commandTime = _time;
}

Verb RunawayEngine::defaultVerb(byte spot) const {
	if (_inventory || spot >= kHelpButton || _state.room == kEnd)
		return kUse;
	if (spot == kTurnAround && !isChapter1(_state.room))
		return kGo;
	return _scene->defaultVerb(*this, spot);
}

Verb RunawayEngine::nextVerb(byte spot, Verb verb) const {
	if (_inventory)
		return verb == kUse ? kLook : kUse;
	return _scene->nextVerb(*this, spot, verb);
}

Verb RunawayScene::nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const {
	// Most hotspots pair Look with one other verb.
	if (verb != kLook)
		return kLook;
	const Verb first = vm.defaultVerb(spot);
	return first == kLook ? kUse : first;
}

ItemCaption RunawayScene::itemCaption(const RunawayEngine &vm, byte spot, byte item) const {
	return vm._strings.caption(3, roomNumber(vm._state.room), spot, item);
}

Common::U32String RunawayEngine::command() const {
	if (_spot >= kTurnAround)
		return hotspotName(_spot);
	if (!_inventory) {
		const uint exit = _scene->exitCaption(_spot);
		if (exit)
			return _strings.caption(2, roomNumber(_state.room), exit, kGo);
	}
	const Common::U32String item = _strings.caption(4, 0, itemLabel(_held));
	if (!_spot)
		return _held ? _strings.caption(7, 0, 3) + item : Common::U32String();
	const Common::U32String target = _inventory ? _strings.caption(4, 0, itemLabel(_spot)) : hotspotName(_spot);
	if (_held) {
		if (_inventory && _spot == _held)
			return _strings.caption(7, 0, 6) + item;
		Common::U32String custom;
		if (_inventory && _bank == 3)
			custom = cabinInventoryCommand(_spot);
		else if (_inventory && _bank == 2 && useFullHospitalActions()) {
			// The pen has its own captions. The marker uses the same reply
			// for either drawing, with the drawing first in the template.
			if (_restoredContent && ((_held == kMarker && (_spot == kPlans || _spot == kPhotocopy)) ||
					(_spot == kMarker && (_held == kPlans || _held == kPhotocopy)))) {
				custom = _strings.caption(6, 0, 30, 31);
				if (_held == kMarker && !custom.empty())
					return formatRunawayActionCaption(custom, target, item);
			}
			if (custom.empty())
				custom = hospitalInventoryCommand(_spot);
		} else if (_inventory)
			custom = _strings.caption(6, 0, _held, _spot);
		else if (_bank == 1 && canAskForDonation(_spot, _held))
			custom = _strings.caption(6, 0, kBasket, 20);
		else {
			const ItemCaption caption = _scene->itemCaption(*this, _spot, _held);
			if (caption.targetFirst)
				return formatRunawayActionCaption(caption.pattern, target, item);
			custom = caption.pattern;
		}
		if (_inventory && _bank == 1) {
			const bool heldTie = _held == kStrap || _held == kOtherStrap || _held == kRibbon;
			const bool targetTie = _spot == kStrap || _spot == kOtherStrap || _spot == kRibbon;
			const bool container = _spot == kWoodenBox || _spot == kUrn;
			const byte other = container ? _held : _spot;
			if ((_held == kUrn && _spot == kGlove) || (_held == kGlove && _spot == kUrn)) {
				if (_state.flags[kUrnState] == 2)
					custom = _strings.caption(6, 0, 20, 2);
			} else if (_restoredContent && _held == kUrn && !_state.flags[kUrnState] && _spot == kBasket) {
				custom = _strings.caption(6, 0, 22, 20);
			} else if (_restoredContent && (container || _held == kWoodenBox || _held == kUrn) &&
					(other == kCarKey || other == kCryptKey || other == kManual)) {
				custom = _strings.caption(6, 0, 20, container ? 23 : 24);
			} else if (heldTie && targetTie) {
				custom = _strings.caption(6, 0, 12, _held == kRibbon || _spot == kRibbon ? 8 : 13);
			} else if (_held == kTorch) {
				custom = _strings.caption(6, 0, 20, 22);
			} else if (heldTie || targetTie) {
				custom = _strings.caption(6, 0, 20, heldTie ? 20 : 21);
			} else if (_restoredContent && container && _held != kUrn && _held != kWoodenBox) {
				custom = _strings.caption(6, 0, 20, 25);
			} else if (_restoredContent && (_spot == kBollard || _spot == kProp)) {
				return formatRunawayActionCaption(_strings.caption(6, 0, 21, 20), target, item);
			} else if (_restoredContent && (_spot == kGrinder || _spot == kLongGrinder) && _held != kBasket) {
				return formatRunawayActionCaption(_strings.caption(6, 0, 21, 21), target, item);
			}
		}
		if (_inventory && (_bank == 5 || _bank == 7) && custom.empty()) {
			const byte action = _bank == 5 && _held == kGrenade && _state.flags[kGrenadeUSB] ? 10 : _held;
			custom = _strings.caption(6, 0, 20, action);
		}
		if (_inventory && _bank == 6 && custom.empty()) {
			const byte a = MIN(_held, _spot);
			const byte b = MAX(_held, _spot);
			// The hammer overrides the torch caption but not its response.
			const byte tool = _held == kHammer && _spot == kBlowtorch ? _held : chapter6CombinationItem(_spot);
			const bool held = tool == _held;
			if (a == kRubble && b == kHammer && _state.flags[kTestedRubble])
				custom = _strings.caption(6, 0, 30, 38);
			else if ((a == kFlyers && b == kBills) || ((a == kFlyers || a == kBills) && b == kTenMillion))
				custom = _strings.caption(6, 0, 30, 30);
			else if (tool == kSpray)
				custom = _strings.caption(6, 0, 30, held ? 35 : 34);
			else if (tool == kBlowtorch)
				custom = _strings.caption(6, 0, 30, held ? 37 : 36);
			else if (tool == kSilkScarf)
				custom = _strings.caption(6, 0, held ? 30 : 31, held ? 33 : 32);
			else if (tool == kBriefcase)
				custom = _strings.caption(6, 0, 30, held ? 32 : 31);
			else if (tool == kRubble)
				custom = _strings.caption(6, 0, 31, held ? 31 : 30);
			else if (tool == kBills || tool == kTenMillion)
				custom = _strings.caption(6, 0, 31, held ? 34 : 33);
			else if (tool == kIronHook)
				custom = _strings.caption(6, 0, 31, held ? 35 : 36);
			else if (tool == kHammer)
				custom = _strings.caption(6, 0, 31, held ? 37 : 38);
		}
		if (_inventory && custom.empty())
			custom = _strings.caption(6, 0, _spot, _held);
		if (custom.empty() && target.empty())
			return _strings.caption(7, 0, 3) + item;
		if (custom.empty())
			return _strings.caption(7, 0, 3) + item + _strings.caption(7, 0, 10) + target;
		return formatRunawayActionCaption(custom, item, target);
	}
	if (_inventory) {
		const Common::U32String custom = _strings.caption(5, 0, _spot, _verb);
		if (!custom.empty())
			return formatRunawayActionCaption(custom, target, target);
	} else {
		const byte *flags = _state.flags;
		if (_verb == kUse && isVentilationFan(_state.room, _spot)) {
			const byte action = flags[kFanAction];
			return _strings.caption(5, 0, action < 2 || action >= 7 ? 30 : 31, 3);
		}
		if (useFullHospitalActions() && _verb == kUse && ((_state.room == kBedroom && _spot == 20) ||
				(_state.room == kCorridor && (_spot == 8 || _spot == 11)) ||
				(_state.room == kRecreation && isRecreationRadiator(_spot)))) {
			if (_state.room == kCorridor && _spot == 8 && flags[kChuckState] == 1)
				return _strings.caption(2, roomNumber(kCorridor), 34, kUse);
			static const byte commands[] = {30, 31, 31, 32, 32, 32, 32, 33, 34, 35, 36};
			return _strings.caption(5, 0, commands[_radiatorAction], kUse);
		}
		const ActionCaption caption = _scene->actionCaption(*this, _spot, _verb);
		const Common::U32String custom = _strings.caption(2, roomNumber(_state.room), caption.object, caption.action);
		if (!custom.empty())
			return formatRunawayActionCaption(custom, target, target);
		if (caption.fallback)
			return _strings.caption(7, 0, caption.fallback) + target;
	}
	static const byte verbs[] = {0, 1, 3, 4, 5};
	return _strings.caption(7, 0, verbs[_verb]) + target;
}

void RunawayEngine::click(bool right) {
	updatePointer();
	if (!right && _spot)
		stopFightDialogue();
	if (right && _held) {
		_held = 0;
		return;
	}
	if (_state.room == kEnd) {
		_scene->performAction(*this, _spot, _verb, _held);
		return;
	}
	if (!_inventory && _spot >= kHelpButton) {
		if (_spot == kSheriffButton) {
			_busy = true;
			stopWalk();
			enter(kSheriff);
			_busy = false;
		} else if (_spot == kMenuButton)
			showMenu();
		else if (_spot == kHotspotsButton)
			showHotspotMarkers();
		else if (_spot == kInventoryButton)
			toggleMenuInventory();
		else if (_spot == kHelpButton || _spot == kAlmanacButton)
			openGuide(_spot == kHelpButton);
		return;
	}
	if (_inventory && !_spot) {
		if (!right && _mouse.y == 0)
			toggleMenuInventory();
		return;
	}
	if (right) {
		if (_spot && _spot != kTurnAround && !(_state.room == kPhotos && _spot == 15)) {
			_verb = nextVerb(_spot, _verb);
			_cursorStart = _time;
		}
		return;
	}
	_busy = true;
	const byte item = _held;
	if (_inventory) {
		if (item) {
			if (item != _spot)
				combine(_spot);
			_held = 0;
		} else if (_verb == kLook) {
			examine(_spot);
		} else {
			_held = _spot;
		}
	} else if (_spot) {
		doAction(_spot, _verb, _mouse);
	} else if (!item) {
		walkInView(_mouse + _camera, 0xff, 0, true);
	}
	_busy = false;
	_spot = 0;
}

int RunawayEngine::choose(const Common::Array<Choice> &options, bool npc, bool speakChoice, uint timeout,
                          const Common::Array<Choice> &prompts) {
	Common::Array<Common::U32String> labels;
	for (const Choice &choice : options) {
		Common::U32String label;
		const int index = _audio.findLine(lineId(choice.row, choice.variant, choice.inventory));
		if (index < 0 || !_audio.readLine(index, label)) {
			fail("Cannot read a Runaway 3 dialogue option");
			return -1;
		}
		labels.push_back(label);
	}
	_choices.set(_font, labels, 30, kWidth, kHeight);
	uint prompt = 0;
	int selected = -1;
	bool cancel = false;
	const uint32 start = _system->getMillis();
	while (running() && !cancel && selected < 0) {
		if (timeout && _system->getMillis() - start >= timeout)
			break;
		if (prompt < prompts.size() && _ambientLine < 0) {
			const Choice &line = prompts[prompt++];
			startAmbientSpeech(line.row, line.variant);
		}
		tick();
		Common::Event event;
		while (_eventMan->pollEvent(event)) {
			const RunawayAction action = inputAction(event);
			if (action == kMouseMove)
				_mouse = event.mouse;
			if (action == kLeftClick) {
				selected = _choices.choiceAt(event.mouse);
				if (selected >= 0)
					break;
			}
			if (action == kRightClick || action == kCancelAction) {
				cancel = true;
				break;
			}
		}
	}
	_choices = RunawayDialogueChoices();
	if (!prompts.empty())
		stopAmbientSpeech();
	if (selected >= 0 && speakChoice) {
		const Choice &choice = options[selected];
		speak(lineId(choice.row, choice.variant, choice.inventory), npc);
	}
	return selected;
}

void RunawayEngine::drawInventory() {
	_screen.blitFrom(_bag);
	for (uint i = 0; i < _state.items.size(); ++i) {
		const byte item = _state.items[i];
		const Common::Rect rect = kInventoryGrid.itemRect(_state.items.size(), i);
		const Common::Point origin = kInventoryOffset + Common::Point(rect.left - 16, rect.top - 16);
		if (_held != item)
			_icons.draw(_screen, origin, itemFrame(item) + (_spot == item ? (_time / 120) % 6 : 0));
	}
}

void RunawayEngine::drawSubtitle() {
	const Common::U32String &subtitle = _subtitle.empty() && _state.room != kHelpRoom ? _ambientText : _subtitle;
	if (subtitle.empty() || (!ConfMan.getBool("subtitles") && !ConfMan.getBool("speech_mute")))
		return;
	Common::Array<Common::U32String> lines;
	_font.wordWrapText(subtitle, kWidth - 80, lines);
	int y = (_choices.empty() ? kHeight : _choices.top()) - 12 - (int)lines.size() * 30;
	_screen.fillRect(Common::Rect(0, MAX(0, y - 4), kWidth, kHeight), 0);
	for (const Common::U32String &line : lines) {
		if (y >= 0)
			_font.drawString(_screen.surfacePtr(), line, 40, y, kWidth - 80, RunawayFont::getColor(_npc ? 16 : 15), Graphics::kTextAlignCenter);
		y += 30;
	}
}

void RunawayEngine::draw() {
	if (_blackout)
		_screen.clear(0);
	else if (_closeup.w)
		_screen.blitFrom(_closeup);
	else if (_inventory)
		drawInventory();
	else
		drawRoom();
	if (sheriffAvailable() && !_busy && !_inventory) {
		const uint frame = _spot == kSheriffButton ? MIN<uint>(5, (_time - _cursorStart) / kFrameTime) : 0;
		_sheriffButton.draw(_screen, Common::Point(), frame);
	}
	if (_toolbarTime && !_busy && !_inventory) {
		const uint frame = _toolbarTime / 20;
		_toolbar[0].draw(_screen, Common::Point(), frame);
		for (uint i = 1; i < ARRAYSIZE(_toolbar); ++i)
			_toolbar[i].draw(_screen, Common::Point(), frame == 10 && _spot == kHelpButton + i - 1 ? 11 : frame);
	}
	if (!_choices.empty()) {
		if (_state.room == kPhoneCall && _ambientLine >= 0)
			drawSubtitle();
		_choices.draw(_screen, _font, _mouse);
	} else if (_speaking || (!_inventory && _ambientLine >= 0))
		drawSubtitle();
	else if (!_busy && _state.room != kEnd)
		drawCommand(command());
}

void RunawayEngine::drawCommand(const Common::U32String &text) {
	if (text.empty())
		return;
	_screen.fillRect(Common::Rect(0, kHeight - 38, kWidth, kHeight), 0);
	_font.drawString(_screen.surfacePtr(), text, 12, kHeight - 33, kWidth - 24, RunawayFont::getColor(15), Graphics::kTextAlignCenter);
}

uint RunawayEngine::crossCursorTile(uint frame) {
	const uint pulse = frame % 14;
	return pulse < 8 ? pulse : 14 - pulse;
}

uint RunawayEngine::cursorTile(byte spot) const {
	const uint frame = (_time - _cursorStart) / kFrameTime;
	if (_inventory && _mouse.y == 0)
		return actionCursorTile(0, kGo, frame + 1);
	if (_held) {
		// Each row contains eight normal and seven highlighted item cels.
		const uint highlight = frame % 12;
		const uint item = spot ? 8 + (highlight < 7 ? highlight : 12 - highlight) : crossCursorTile(frame);
		return 320 + itemFrame(_held) / 6 * 15 + item;
	}
	if (!spot || _state.room == kEnd || spot >= kHelpButton)
		return crossCursorTile(frame);
	return actionCursorTile(spot, _verb, frame);
}

uint RunawayEngine::actionCursorTile(byte spot, Verb verb, uint frame, const Common::Point *marker) const {
	switch (verb) {
	case kLook:
		return 8 + frame % 30;
	case kUse: {
		if (_inventory || _scene->takeCursor(*this, spot)) {
			static const byte hand[] = {0, 13, 14, 15, 16, 17, 18, 19, 19, 19, 19, 19, 19, 19, 19, 19, 19, 19, 19, 19, 20, 21, 22, 23};
			return 38 + hand[frame % ARRAYSIZE(hand)];
		}
		return 38 + frame % 13;
	}
	case kTalk:
		return 62 + (frame % 22 <= 10 ? frame % 22 : 0);
	case kGo: {
		// Each direction has six straight and eight turning arrow cels.
		// The second bank of eight directions turns the other way.
		const bool left = (marker ? marker->x : _mouse.x) < kWidth / 2;
		uint direction = 0;
		bool turn = false;
		if (!spot) {
			// Return from the hotspot view at the top edge of the screen.
			direction = left ? 0 : 8;
			turn = true;
		} else if (spot == kTurnAround && _state.room != kTent) {
			direction = 4;
			turn = true;
		} else {
			direction = _scene->exitDirection(*this, spot, left, turn);
		}
		if (turn) {
			// A marker plays the turn once and then holds the third cel.
			if (marker)
				return 73 + direction * 14 + (frame <= 8 ? 5 + frame : 8);
			static const byte arrow[] = {0, 6, 7, 8, 9, 10, 11, 12, 13};
			const uint cel = frame < ARRAYSIZE(arrow) ? frame : 3 + (frame - 9) % 6;
			return 73 + direction * 14 + arrow[cel];
		}
		return 73 + direction * 14 + frame % 6;
	}
	default:
		return 0;
	}
}

void RunawayEngine::updatePointer() {
	const bool enabled = !_busy || !_choices.empty();
	CursorMan.showMouse(enabled);
	if (!enabled)
		return;
	const byte spot = _busy ? 0 : _inventory ? inventoryAt(_mouse) : hotspotAt(_mouse);
	if (spot != _spot) {
		const Verb verb = defaultVerb(spot);
		if (spot && !_held && !_inventory && _state.room != kEnd && spot < kHelpButton && (!_spot || _verb != verb))
			_audio.playInventorySound(0);
		_spot = spot;
		_verb = verb;
		_cursorStart = _time;
	}
	setCursorTile(cursorTile(spot));
}

void RunawayEngine::setCursorTile(int tile) {
	if (_cursor != tile) {
		Graphics::ManagedSurface &sheet = tile >= 320 ? _itemCursors : _cursors;
		const int index = tile >= 320 ? tile - 320 : tile;
		const int x = index % (sheet.w / 64) * 64, y = index / (sheet.w / 64) * 64;
		assert(y + 64 <= sheet.h);
		CursorMan.replaceCursor(sheet.getSubArea(Common::Rect(x, y, x + 64, y + 64)), 32, 32, 0);
		_cursor = tile;
	}
}

Graphics::HotspotRenderer *RunawayEngine::createHotspotRenderer() {
	return createHollywoodHotspotRenderer();
}

} // End of namespace Runaway3
} // End of namespace Hollywood
