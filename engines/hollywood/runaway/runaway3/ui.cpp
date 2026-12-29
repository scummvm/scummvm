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
#include "hollywood/runaway/runaway1/graphics.h"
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
			!_font.loadTurtleDemo(Common::move(pixels), metrics))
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
			caption.text = decodeRunawayText(record + 16, 200, i);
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
	case kClips: return _state.flags[kMadeBraces] && !_demo ? 78 : 72;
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
	_inventory = !_inventory;
	_spot = 0;
	_toolbarTime = 0;
}

void RunawayEngine::openGuide(bool hints) {
	if (_demo || _busy || _inventory || _state.room == kEnd)
		return;
	stopFightDialogue();
	_busy = true;
	_scrollLeft = _scrollRight = false;
	_toolbarTime = _spot = 0;
	const byte held = _held;
	_held = 0;
	_ambientVoice.pause(true);
	if (hints)
		showHelp();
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
	byte *flags = _state.flags;
	if (!_demo && (_state.room == kCorridor || _state.room == kBedroom || _state.room == kRecreation) &&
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
	} else if (_state.room == kCryptExterior) {
		if (_time - _commandTime < 3000)
			return;
		if (flags[kSeenAtlas])
			flags[kBallAction] = _random.getRandomBit();
		flags[kAtlasAction] = _random.getRandomNumber(2);
		flags[kMachineAction] = flags[kAgathaOutside] || _random.getRandomBit();
		flags[kOutsideCableAction] = flags[kAskedCable] && _random.getRandomNumber(2) != 0;
	} else if (_time - _commandTime < 4000) {
		return;
	} else if (_state.room == kCrypt || _state.room == kAngel || _state.room == kBasement) {
		if (_state.room == kCrypt)
			flags[kTombAction] ^= 1;
		else if (_state.room == kAngel)
			flags[kStatueAction] ^= 1;
		// In the original the cable action stops changing as soon as Gina learns its name.
		if (!flags[kAskedCable] || _restoredContent)
			flags[kCableAction] = (flags[kCableAction] + 1 + _random.getRandomNumber(2)) % 4;
	} else if (_state.room == kShed) {
		if (flags[kTriedCrates])
			flags[kShedCrate] = _random.getRandomNumber(4);
	} else if (_state.room == kCabinBedroom || _state.room == kCabinBathroom || _state.room == kCabinInterior) {
		updateCabinCommands();
	} else if (_state.room == kBedroom) {
		updateBedroomCommands();
	} else if (_state.room == kCorridor && !_demo) {
		_photoBoardAction = flags[kCasinoUnlocked] || flags[kUsedPhotoBoard] >= 2 ? _random.getRandomBit() : flags[kUsedPhotoBoard];
	} else if (_state.room == kPhotos && !_demo) {
		_markerActions ^= 0x7fff;
	} else if (_state.room == kCasino && !_demo) {
		if (flags[kSeenScales])
			_scalesAction = _random.getRandomBit();
		if (_restoredContent && !flags[kHospitalPhase])
			_pokerTableAction = _random.getRandomNumber(2);
	} else if (_state.room == kRecreation) {
		flags[kChairAction] = (flags[kChairAction] + 1) % 4;
		if (flags[kTriedBookman])
			flags[kBookmanAction] = (flags[kBookmanAction] + 1) % 3;
		flags[kPingPongAction] = flags[kHospitalPhase] == kMedicated ? 1 : 2 * flags[kGaveMint] + _random.getRandomBit();
	} else if (_state.room == kLadder) {
		flags[kFoodStandAction] = _random.getRandomBit() ? 0 : 1 + _random.getRandomBit();
	} else if (_state.room == kIroningRoom) {
		if (hasItem(kIron) || flags[kMarkedScarf])
			flags[kIronAction] = _random.getRandomNumber(3);
		if (hasItem(kBucket) || flags[kBucketOnWindow])
			flags[kBucketAction] = _random.getRandomNumber(3);
		if (flags[kTriedScarf] && !flags[kMarkedScarf])
			flags[kScarfAction] = _random.getRandomBit();
		flags[kSwitchAction] = flags[kChapter6Phase] && (!flags[kSeenSwitchJoke] || !_random.getRandomNumber(9));
	} else if (_state.room == kTreatment) {
		if (flags[kTriedTreatmentTable])
			flags[kTableAction] ^= 1;
	} else if (_state.room == kOffice) {
		if (flags[kTriedPainting])
			flags[kPaintingAction] ^= 1;
		if (flags[kTriedBennett])
			flags[kBennettAction] = (flags[kBennettAction] + 1) % 4;
	} else {
		return;
	}
	_commandTime = _time;
}

Verb RunawayEngine::defaultVerb(byte spot) const {
	if (_inventory || spot >= kHelpButton || _state.room == kEnd)
		return kUse;
	if (isChapter3(_state.room)) {
		if (_state.room == kCabinInterior && (spot == 5 || spot == 6))
			return kUse;
		if (_state.room == kCabinExterior && spot == 12)
			return kTalk;
		if (spot == kTurnAround || spot == 1 || (_state.room == kCabinHallway && (spot == 2 || spot == 3)) ||
				(_state.room == kBackPorch && (spot == 2 || spot == 3)) ||
				(_state.room == kCabinInterior && (spot == 3 || spot == 20 || spot == 22 || spot == 28)) ||
				(_state.room == kCabinExterior && spot >= 2 && spot <= 4) ||
				(_state.room == kCabinBedroom && (spot == 2 || spot == 3)))
			return kGo;
		return kLook;
	}
	if (isChapter1(_state.room)) {
		if ((_state.room == kWorkshop || _state.room == kCemeteryEntrance) && spot == 2)
			return kTalk;
		if ((_state.room == kGallery && (spot == 2 || spot == 4 || spot == 8)) ||
				((_state.room == kCrack || (_state.room == kCemeteryEntrance && !_state.flags[kTriedExit])) && spot == 4))
			return kGo;
		if ((_state.room == kCrypt || _state.room == kCryptExterior) && spot == 4)
			return kTalk;
		if (spot == 1 || (_state.room == kBasement && spot == 2) ||
				((_state.room == kCrypt || _state.room == kCryptExterior || _state.room == kGrave) && (spot == 2 || spot == 3)) ||
				(_state.room == kCemeteryPath && ((spot >= 2 && spot <= 5) || spot == 8)))
			return kGo;
		return kLook;
	}
	if (_state.room == kAlley && spot == 4 && _state.flags[kTriedAvenue] && _state.flags[kChapter6Phase] < 3)
		return kLook;
	if (_state.room == kLadder && spot == 2 && _state.flags[kCalledFinnegan] && !_state.flags[kPitchedStory])
		return kTalk;
	if ((_state.room == kAlley && spot >= 1 && spot <= (_state.flags[kLaundryUnlocked] ? 5 : 4)) ||
			(_state.room == kScaffold && (spot == 1 || spot == 2)) ||
			(_state.room == kConstruction && (spot == 1 || spot == 2)) ||
			(_state.room == kAwning && spot == 1) ||
			(_state.room == kRooftop && spot == 1) ||
			(_state.room == kLadder && spot == 7 && _state.flags[kVisitedRoof]) ||
			(_state.room == kGoldenChicken && spot == 1) ||
			(_state.room == kLaundry && spot == 17) ||
			(_state.room == kLadder && (spot == 1 || spot == 2 || spot == 8)) ||
			((_state.room == kTent || _state.room == kCamp) && spot == 1))
		return kGo;
	if (_state.room == kDucts || (_state.room == kTreatment && (spot == 1 || spot == 10 || spot == 16)) ||
			(_state.room == kKurgan && (spot == 1 || spot == 2 || spot == 6)) ||
			(_state.room == kIncinerator && (spot == 1 || spot == 2)) ||
			(_state.room == kOffice && spot == 1) || (_state.room == kBars && (spot == 1 || spot == 4)) ||
			(_state.room == kGrille && spot == 2))
		return kGo;
	if (_state.room == kOffice && spot == 2)
		return kTalk;
	if (spot == kTurnAround || (_state.room == kBedroom && spot == 12) ||
			(_state.room == kCorridor && ((spot >= 1 && spot <= 4) || spot >= 14)) ||
			(_state.room == kPhotos && spot == 15))
		return kGo;
	if ((_state.room == kCasino && (spot == 1 || spot == 2)) || (_state.room == kTelevision && spot == 1) ||
			(_state.room == kRecreation && (spot == 1 || spot == 2 || spot == 31)))
		return kGo;
	if ((_state.room == kCorridor && (spot == 5 || spot == 6 || spot == 9)) ||
			(_state.room == kRecreation && (spot == 3 || spot == 4 || (spot >= 16 && spot <= 18))))
		return kTalk;
	return kLook;
}

Verb RunawayEngine::nextVerb(byte spot, Verb verb) const {
	if (_inventory)
		return verb == kUse ? kLook : kUse;

	const SceneId room = _state.room;
	// The original varies which of three verbs is offered next.
	// Cycle through all three so that each is always reachable.
	if ((room == kOffice && spot == 2) || (room == kGrave && (spot == 7 || spot == 8)) ||
			(room == kRecreation && spot == 26))
		return verb == kTalk ? kLook : verb == kLook ? kUse : kTalk;

	if (room == kDucts || (room == kAngel && spot == 1) || (room == kCrack && (spot == 1 || spot == 4)))
		return kGo;
	if (room == kCabinBathroom && spot == 1 && _state.flags[kTriedShower] >= 2)
		return verb == kGo ? kUse : kGo;

	// All other hotspots pair Look with one other verb.
	if (verb != kLook)
		return kLook;
	const Verb first = defaultVerb(spot);
	if (first != kLook)
		return first;
	if ((room == kGallery && (spot == 7 || spot == 9)) || (room == kAngel && spot == 2) ||
			(room == kCemeteryEntrance && spot == 4) || (room == kCemeteryPath && spot == 7) ||
			(room == kRecreation && spot == 10) || (room == kCabinExterior && (spot == 5 || spot == 8)) ||
			(room == kBackPorch && spot == 6) || (room == kAlley && spot == 4) ||
			((room == kLadder || room == kCamp) && spot == 6) ||
			(room == kAwning && (spot == 3 || spot == 4)) || (room == kRooftop && (spot == 4 || spot == 5)) ||
			(room == kLaundry && (spot == 1 || spot == 4 || spot == 5 || spot == 12)) ||
			(room == kIroningRoom && ((spot == 1 && _state.flags[kWindowOpen]) || (spot == 10 && _state.flags[kChapter6Phase]))))
		return kGo;
	if ((room == kBedroom && (spot == 1 || spot == 22 || spot == 26 || spot == 27)) ||
			(room == kCabinBedroom && spot == 5) || (room == kAwning && spot == 2) ||
			(room == kLaundry && spot == 11) || (room == kCamp && spot == 2) ||
			(room == kTent && ((spot >= 2 && spot <= 4) || spot == 6)))
		return kTalk;
	return kUse;
}

static Common::U32String expandCommand(const Common::U32String &custom, const Common::U32String &item, const Common::U32String &target) {
	Common::U32String text;
	for (uint32 ch : custom) {
		if (ch == '#')
			text += item;
		else if (ch == '@')
			text += target;
		else
			text += ch;
	}
	return text;
}

Common::U32String RunawayEngine::command() const {
	if (_spot >= kTurnAround)
		return hotspotName(_spot);
	if (!_inventory && _state.room == kCrack && (_spot == 1 || _spot == 4))
		return _strings.caption(2, roomNumber(kCrack), 1, kGo);
	const Common::U32String item = _strings.caption(4, 0, itemLabel(_held));
	if (!_spot)
		return _held ? _strings.caption(7, 0, 3) + item : Common::U32String();
	const Common::U32String target = _inventory ? _strings.caption(4, 0, itemLabel(_spot)) : hotspotName(_spot);
	if (_held) {
		Common::U32String custom;
		if (_inventory && _bank == 3)
			custom = cabinInventoryCommand(_spot);
		else if (_inventory && _bank == 2 && !_demo)
			custom = hospitalInventoryCommand(_spot);
		else if (_inventory)
			custom = _strings.caption(6, 0, _held, _spot);
		else if (_bank == 1)
			custom = chapter1ItemCommand(_spot, _held);
		else
			custom = _strings.caption(3, roomNumber(_state.room), _spot, _held);
		if (!_inventory && isChapter3(_state.room) && custom.empty())
			custom = cabinItemCommand(_spot, _held);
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
				return expandCommand(_strings.caption(6, 0, 21, 20), target, item);
			} else if (_restoredContent && (_spot == kGrinder || _spot == kLongGrinder) && _held != kBasket) {
				return expandCommand(_strings.caption(6, 0, 21, 21), target, item);
			}
		}
		if (_inventory && (_bank == 5 || _bank == 7) && custom.empty()) {
			const byte action = _bank == 5 && _held == kGrenade && _state.flags[kGrenadeUSB] ? 10 : _held;
			custom = _strings.caption(6, 0, 20, action);
		}
		if (!_inventory && _state.room == kTent) {
			const uint room = roomNumber(kTent);
			if (_spot == 1 || (_spot == 5 && custom.empty())) {
				custom = _strings.caption(3, room, _spot, 10);
			} else if (_held == kGrenade && _state.flags[kGrenadeUSB]) {
				custom = _strings.caption(3, room, 11, 5);
			} else if (_held == kGrenade && _spot != 5 && _spot != 7) {
				custom = _strings.caption(3, room, 10, 5);
			} else if (_spot >= 2 && _spot <= 4) {
				if (_held == kGlue)
					return expandCommand(_strings.caption(3, room, 12, 12), target, item);
				if (_held == kTrantonite || _held == kCoconut)
					custom = _strings.caption(3, room, 11, 11);
				else if (_held != kCigar)
					custom = _strings.caption(3, room, 10, 10);
			}
		}
		if (_inventory && _bank == 6 && custom.empty()) {
			const byte a = MIN(_held, _spot);
			const byte b = MAX(_held, _spot);
			// The hammer overrides the torch caption but not its response.
			const byte tool = _held == kHammer && _spot == kBlowtorch ? kHammer : chapter6CombinationItem(_spot);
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
		if (!_inventory && _state.room == kLadder && (_spot == 2 || _spot == 4 || _spot >= 6) &&
				(_held == kSpray || _held == kRubble || _held == kHammer ||
				 ((_held == kBlowtorch || _held == kIronHook) && _spot != 2)))
			custom = _strings.caption(3, roomNumber(kLadder), 20, _held);
		if (!_inventory && custom.empty() && (_state.room == kLadder ||
				(_state.flags[kChapter6Phase] && (_state.room == kScaffold || _state.room == kLaundry))))
			custom = _strings.caption(3, roomNumber(_state.room), _spot, 20);
		if (!_inventory && _state.room == kConstruction && _held != kTray && custom.empty()) {
			uint action = 20;
			if (_spot == 3 && _held != kIronHook)
				action = _held == kBlowtorch ? 21 : (_held == kHammer || _held == kRubble) ? 22 : 23;
			custom = _strings.caption(3, roomNumber(kConstruction), _spot, action);
		}
		if (!_inventory && _state.room == kRooftop && _held != kAlleyFunnel && _held != kPlan && _held != kTray && custom.empty()) {
			// Several targets share the same item captions in row 20.
			uint action = 20;
			if (_spot >= 6)
				action = _held == kIronHook ? 27 : 28;
			else if (_spot == 5)
				action = _held == kIronHook ? 36 : 35;
			else if (_spot >= 2) {
				switch (_held) {
				case kGasMask:
				case kSuit: action = _spot == 4 ? 20 : 26; break;
				case kSpray: action = 30; break;
				case kRubble: action = 31; break;
				case kBills:
				case kTenMillion: action = 32; break;
				case kHammer: action = 33; break;
				case kIronHook: action = 34; break;
				}
			}
			custom = _strings.caption(3, roomNumber(kRooftop), action == 20 ? _spot : 20, action);
		}
		if (!_inventory && (_state.room == kAlley || (_state.room == kAwning && _held != kPlan && _held != kTray)) && custom.empty())
			custom = _strings.caption(3, roomNumber(_state.room), _spot, 0);
		if (!_inventory && _state.room == kCamp) {
			uint action = _held;
			uint spot = _spot;
			if (spot == 1) {
				action = _held == kTrantonite ? 1 : 2;
			} else if (spot == 2) {
				if (_held == kArmyMachete || _held == kKnife || _held == kBootGun)
					action = 7;
				else if (_held == kCoconut || _held == kCigar || (_held == kGrenade && _state.flags[kGrenadeUSB]))
					action = 1;
			} else if (spot == 6) {
				action = 1;
			} else if (_held == kCigar) {
				if (spot == 5) {
					spot = 4;
					action = 2;
				}
			} else if (_held == kTrantonite || _held == kCoconut) {
				action = _held == kTrantonite || spot == 5 || _state.flags[kCoconutState] >= 2 ? 1 : 2;
				spot = MIN<uint>(spot, 4);
			} else {
				spot = 3;
				if (_held == kBootGun)
					action = 7;
				else if (_held == kKnife)
					action = 3;
			}
			custom = _strings.caption(3, roomNumber(kCamp), spot, action);
		}
		if (!_inventory && _state.room == kIroningRoom && custom.empty()) {
			uint action = 20;
			uint spot = _spot;
			if (spot == 1 && _state.flags[kWindowOpen]) {
				if (_held == kBucket && _state.flags[kFullBucket])
					action = 21;
				if (_held == kScarf)
					action = _state.flags[kMarkedScarf] ? 23 : _state.flags[kScarfAction] ? 22 : 20;
			} else if ((spot == 2 && _state.flags[kChapter6Phase] && _held == kIron) || (spot == 13 && _held == kIron)) {
				action = 21;
			} else if (spot == 5 || spot == 7) {
				spot = 3;
			}
			custom = _strings.caption(3, roomNumber(kIroningRoom), spot, action);
		}
		if (!_inventory && _state.room == kCasino) {
			if (_spot == 3 && (_held == kWeight || _held == kForceps || _held == kIronBar || _held == kShackles))
				custom = _strings.caption(3, roomNumber(kCasino), 3, 30);
			else if (_restoredContent && !_state.flags[kHospitalPhase] && _spot <= 2 && custom.empty())
				custom = _strings.caption(3, roomNumber(kCasino), 10, 29 + _spot);
			else if (_restoredContent && !_state.flags[kHospitalPhase] && custom.empty() && (_held == kChips || _held == kFunnel))
				custom = _strings.caption(3, roomNumber(kCasino), 10, _held);
		}
		if (!_inventory && _state.room == kPhotos && !_demo && _spot <= 14) {
			if (_held == kMarker && _spot != 6) {
				// The three staff portraits and Quickle start with their own captions.
				static const byte captions[] = {0, 17, 18, 19, 16, 16, 6, 16, 23, 24, 25, 22, 16, 21, 20};
				const bool alternate = (_markerActions & (1 << _spot)) != 0;
				const bool specific = _spot <= 3 || _spot == 14;
				const byte id = specific != alternate ? captions[_spot] : 16;
				custom = _strings.caption(3, roomNumber(kPhotos), id, kMarker);
			} else if (_held == kPen) {
				custom = _strings.caption(3, roomNumber(kPhotos), 1, kPen);
			}
		}
		if (!_inventory && _state.room == kRecreation) {
			const uint room = roomNumber(kRecreation);
			if (_held == kPhotocopy && !custom.empty()) {
				// The template names the photocopy and takes the recipient as its argument.
				return expandCommand(custom, target, target);
			}
			if (isRecreationRadiator(_spot) && canDamageRadiator(_held))
				custom = _strings.caption(3, room, _state.flags[kChuckState] ? 51 : 50, 30);
			else if (isRecreationRadiator(_spot) && (_held == kCandles || _held == kBowl))
				custom = _strings.caption(3, room, 52, 30);
			else if (_spot == 20 && _held == kMachete && _state.flags[kCutElastics])
				custom = _strings.caption(3, room, 20, 30);
			else if (_spot == 20 && _held != kMachete)
				custom = _strings.caption(3, room, 20, 31);
			else if (_held == kFlashlight && !isRecreationExit(_spot) &&
					_spot != 3 && (_spot < 16 || _spot > 18) && _spot != 19)
				custom = _strings.caption(3, room, 53, 30);
			else if (custom.empty() && _spot != 11 && _held != kKurganBody)
				custom = _strings.caption(3, room, _spot, 30);
			else if (_spot == 11 && (_held == kMachete || _held == kForceps || _held == kIronBar))
				custom = _strings.caption(3, room, 11, 30);
		}
		if (!_inventory && _state.room == kTreatment && _held == kFlashlight && _spot != 16)
			custom = _strings.caption(3, roomNumber(kTreatment), 30, 11);
		if (!_inventory && _state.room == kTreatment && _spot == 14 && _held == kForceps && _state.flags[kTriedPoolDrawer])
			custom = _strings.caption(3, roomNumber(kTreatment), 14, 30);
		if (!_inventory && _state.room == kTreatment && custom.empty()) {
			uint id = _spot;
			if (_spot == 3 || _spot == 4)
				id = 30;
			else if (_spot == 15 || (_spot >= 17 && _spot <= 19))
				id = _spot == 15 && _held == kForceps && _state.flags[kSeenHole] && !hasItem(kIronBar) ? 28 : 29;
			if (_spot != 14)
				custom = _strings.caption(3, roomNumber(kTreatment), id, 30);
		}
		if (!_inventory && _state.room == kOffice && custom.empty()) {
			const uint room = roomNumber(kOffice);
			if (_spot == 2)
				custom = _strings.caption(3, room, 2, 30);
			else if (_held == kFlashlight || _held == kVacuum)
				custom = _strings.caption(3, room, 30, _held);
			else if (_spot == 1)
				custom = _strings.caption(3, room, 1, 30);
		}
		if (!_inventory && _state.room == kIncinerator && _spot == 1)
			custom = _strings.caption(3, roomNumber(kIncinerator), 1, 27);
		if (!_inventory && custom.empty() && (_state.room == kKurgan || _state.room == kBars || _state.room == kGrille))
			custom = _strings.caption(3, roomNumber(_state.room), _spot, 30);
		if (!_inventory && _state.room == kCorridor) {
			if ((_spot == 8 || _spot == 11) && _held == kWeight && _state.flags[kChuckState]) {
				custom = _strings.caption(3, roomNumber(kCorridor), _spot, 30);
			} else if ((_spot == 5 || _spot == 6) && _held != kFunnel && custom.empty()) {
				if (_held == kMachete || _held == kElastics || _held == kTube)
					custom = _strings.caption(3, roomNumber(kCorridor), _spot, _held == kMachete ? 30 : 31);
				else
					custom = _strings.caption(3, roomNumber(kCorridor), 30, 30);
			} else if (_spot == 7) {
				custom = _strings.caption(3, roomNumber(kCorridor), 7, 30);
			} else if (_spot <= 4 || (_spot >= 14 && _spot <= 16)) {
				custom = _strings.caption(3, roomNumber(kCorridor), 25, 30);
			}
		}
		if (!_inventory && _state.room == kBedroom) {
			// Object 21 holds the generic item commands for Marcelo's room.
			uint action = 0;
			switch (_spot) {
			case 1:
			case 22: action = 14; break;
			case 2:
			case 4: action = 5; break;
			case 3:
			case 5: action = 3; break;
			case 6: action = 10; break;
			case 7:
			case 8: action = 4; break;
			case 9:
			case 16: action = 2; break;
			case 12: action = 12; break;
			case 15: action = 11; break;
			case 17:
				if (_held != kChips)
					action = 13;
				break;
			case 20:
				if (_held == kWeight && _state.flags[kChuckState])
					action = 9;
				break;
			case 18:
			case 19: action = 1; break;
			case 36:
				if (_state.flags[kCutElastics])
					custom.clear();
				break;
			}
			if (action)
				custom = _strings.caption(3, roomNumber(kBedroom), 21, action);
		}
		if (_inventory && custom.empty())
			custom = _strings.caption(6, 0, _spot, _held);
		if (custom.empty() && target.empty())
			return _strings.caption(7, 0, 3) + item;
		if (custom.empty())
			return _strings.caption(7, 0, 3) + item + _strings.caption(7, 0, 10) + target;
		return expandCommand(custom, item, target);
	}
	if (!_inventory) {
		uint id = _spot;
		const byte *flags = _state.flags;
		if (_state.room == kGallery) {
			if (_spot == 5 && _verb == kUse && flags[kTookHearseStrap])
				id = 9;
			if (_spot == 4 && !flags[kSeenCrack] && !flags[kVisitedWorkshop] && _verb == kGo)
				id = 21;
		}
		if (_state.room == kChapel) {
			if (_verb == kUse) {
				if (_spot == 8)
					id = flags[kLatticeOpen] ? 22 : 32;
				if (_spot == 10 && flags[kRangBell])
					id = 31;
				if (_spot == 11 && flags[kReadRegister])
					id = flags[kKnowsHolmgren] ? 26 : 27;
				if (_spot == 16)
					id = 23 + flags[kTriedRose];
				if (_spot == 18)
					id = flags[kReadNotices] ? 30 : 28 + flags[kTriedNotices] % 2;
			} else if (_spot == 17)
				id = flags[kSeenPosterInChapel] ? 23 : 22;
			else if (_spot == 18 && flags[kReadNotices])
				id = 30;
		}
		if (_state.room == kWorkshop) {
			if (_verb == kUse && _spot == 9)
				id = flags[kStoveLit] ? 22 : 21;
			if (_verb == kUse && _spot == 3 && flags[kGloveState] == 2)
				id = 20;
			if (_spot == 11 && flags[kAskedCoffins])
				id = _verb == kLook ? 26 : hasItem(kManual) ? 23 : 24;
		}
		if (_state.room == kCemeteryEntrance && _verb == kUse && _spot == 3 && flags[kTakenProp])
			id = 20;
		if (_verb == kUse && _state.room == kGrave && (_spot == 7 || _spot == 8))
			id = 31;
		if (_state.room == kCryptExterior) {
			if (_verb == kUse && _spot == 5 && flags[kSeenAtlas])
				id = 20 + flags[kBallAction];
			if (_verb == kUse && _spot == 6)
				id = 29;
			if (_verb == kUse && _spot == 7)
				id = 22 + flags[kAtlasAction];
			if (_spot == 11) {
				if (_verb == kUse)
					id = (flags[kAskedMachine] ? 30 : 25) + flags[kMachineAction];
				else if (flags[kAskedMachine])
					id = 34;
			}
			if (_verb == kUse && _spot == 13 && flags[kAskedCable])
				id = flags[kOutsideCableAction] ? 32 : 33;
		}
		// The same cable can be reached from three rooms.
		const uint cable = !flags[kAskedCable] ? 0 : flags[kCableAction] < 2 ? 1 : flags[kCableAction] == 2 ? 0 : 2;
		if (_verb == kUse && _state.room == kCrypt && _spot == 11)
			id = cable == 1 ? 12 : cable == 2 ? 14 : 13;
		if (_verb == kUse && _state.room == kAngel) {
			if (_spot == 5)
				id = 4;
			if (_spot == 6 || _spot == 7)
				id = _spot == 6 ? 30 + cable : 33 + flags[kStatueAction];
		}
		if (_verb == kUse && _state.room == kBasement) {
			switch (_spot) {
			case 3: id = 30 + cable; break;
			case 4: id = 33; break;
			case 7: id = 19; break;
			case 8: id = 21; break;
			case 9: id = 26; break;
			default: id = chapter1Label(_spot); break;
			}
		}
		if (_verb == kUse && _state.room == kUrnChamber && _spot == 4)
			id = 20;
		if (_verb == kUse && _state.room == kScaffold && _spot == 7)
			id = 10 + flags[kTriedAlleyEnd];
		if (_verb == kUse && _state.room == kAlley && _spot == 9)
			id = 20 + _state.flags[kTriedAlleyWindow];
		if (_state.room == kLaundry) {
			if (_verb == kGo && _spot == 5)
				id = _state.flags[kFreightLiftUp] ? 20 : 21;
			if (_verb == kUse && _spot == 6)
				id = _state.flags[kSeenBuckets] ? 23 : 22;
			if (_verb == kUse && _spot == 8)
				id = 24;
			if (_verb == kTalk && _spot == 11)
				id = _state.flags[kTalkedToGina] ? 27 : 26;
			if (_verb == kUse && _spot == 14)
				id = _state.flags[kCheckedLaundryTank] ? 29 : 28;
		}
		if (_state.room == kLadder) {
			if (_verb == kGo && _spot == 2)
				id = _camera.y ? 25 : 26;
			if (_verb == kUse && _spot == 4)
				id = 20 + flags[kFoodStandAction];
			if (_verb == kUse && _spot == 5)
				id = 24;
		}
		if (_verb == kUse && _state.room == kConstruction) {
			if (_spot == 3)
				id = flags[kCraneOpen] ? 22 : 21 + flags[kTriedCrane];
			if (_spot == 4 || _spot == 5)
				id = (_spot == 4 ? 23 : 26) + (_time / (4 * kFrameTime)) % 3;
			if (_spot == 6 && flags[kTakenRubble])
				id = 20;
		}
		if (_verb == kUse && _state.room == kRooftop) {
			if (_spot == 2 || _spot == 3)
				id = 20;
			if (_spot == 6) {
				id = flags[kChapter6Phase] >= 2 ? 25 : 24;
				if (flags[kTriedGinaWindow])
					id = 25 + flags[kTriedGinaWindow];
			}
			if (_spot == 7 || _spot == 8)
				id = 21 + flags[kTriedRoofWindow];
		}
		if (_verb == kTalk && _state.room == kAwning && _spot == 2 && flags[kTriedBull])
			id = 5;
		if (_verb == kLook && _state.room == kIroningRoom && _spot == 14)
			id = 27 + flags[kSwitchAction];
		if (_verb == kUse && _state.room == kIroningRoom) {
			if (_spot == 3)
				id = hasItem(kIron) || flags[kMarkedScarf] ? 21 + flags[kIronAction] : 20;
			if (_spot == 5)
				id = hasItem(kBucket) || flags[kBucketOnWindow] ? 21 + flags[kBucketAction] : 20;
			if (_spot == 7)
				id = hasItem(kJuice) || flags[kTakenCans] ? 26 : 25;
		}
		if (_verb == kUse && _state.room == kTent && _spot == 7)
			id = flags[kUsedLaptop] || flags[kEvidence] ? 11 : 10;
		if (_verb == kUse && _state.room == kCamp) {
			if (_spot == 4)
				id = flags[kSeenCoconuts] ? 20 + (hasItem(kCoconut) || flags[kGaveCoconut]) : 4;
			if (_spot == 5)
				id = flags[kSeenCigars] ? 22 + flags[kTakenCigar] : 4;
		}
		if (_verb == kUse && _state.room == kBedroom)
			id = bedroomCommand(_spot);
		if (_verb == kUse && isVentilationFan(_state.room, _spot)) {
			const byte action = flags[kFanAction];
			return _strings.caption(5, 0, action < 2 || action >= 7 ? 30 : 31, 3);
		}
		if (_state.room == kIncinerator && _spot == 2)
			id = 10 + flags[kSeenMorgueDoor];
		if (_verb == kUse && _state.room == kTreatment) {
			if (_spot == 8)
				id = 25 + flags[kTableAction];
			if (_spot == 15 || (_spot >= 17 && _spot <= 19))
				id = _spot == 15 && flags[kSeenHole] && !hasItem(kIronBar) ? 28 : 27;
		}
		if (_verb == kUse && _state.room == kOffice) {
			if (_spot == 2)
				id = 22 + flags[kBennettAction];
			if (_spot == 6)
				id = 20 + flags[kPaintingAction];
		}
		if (_verb == kUse && _state.room == kCorridor && _spot == 10)
			id = 30 + _photoBoardAction;
		if (_verb == kUse && _state.room == kCasino) {
			if (_spot == 4)
				id = _scalesAction ? 10 : 11;
			if (_spot == 7 && _restoredContent && !flags[kHospitalPhase])
				id = 12 + _pokerTableAction;
		}
		if (!_demo && _verb == kUse && ((_state.room == kBedroom && _spot == 20) ||
				(_state.room == kCorridor && (_spot == 8 || _spot == 11)) ||
				(_state.room == kRecreation && isRecreationRadiator(_spot)))) {
			if (_state.room == kCorridor && _spot == 8 && flags[kChuckState] == 1)
				return _strings.caption(2, roomNumber(kCorridor), 34, kUse);
			static const byte commands[] = {30, 31, 31, 32, 32, 32, 32, 33, 34, 35, 36};
			return _strings.caption(5, 0, commands[_radiatorAction], kUse);
		}
		if (isChapter3(_state.room))
			id = chapter3Command(_spot, _verb);
		uint action = _verb;
		if (_state.room == kRecreation) {
			if (_spot == 2 && _verb == kGo && flags[kHospitalPhase])
				action = 3;
			if (_spot == 26 && _verb == kUse && flags[kBookmanAction])
				id = 34;
			if (_spot == 27 && _verb == kLook && flags[kSeenChairs])
				action = 3;
			if (_spot == 27 && _verb == kUse) {
				id = 33;
				action = 1 + flags[kChairAction];
			}
			if (_spot == 28 && _verb == kLook)
				action = flags[kGaveMint] && flags[kHospitalPhase] != kMedicated ? 4 : 3;
			if (_spot == 28 && _verb == kUse)
				id = flags[kPingPongAction] == 2 ? 39 : 35 + flags[kPingPongAction];
			if (_spot == 32 && _verb == kUse && hasTakenMarker())
				id = 40;
		}
		if (_state.room == kLaundry && _spot == 12 && _verb == kGo)
			action = kUse;
		// The first search covers the entire room. Later searches use
		// the individual furniture captions stored under verb 3.
		if (_state.room == kCabinInterior && _verb == kUse && isCabinFurniture(_spot)) {
			action = flags[kSearchedCabin] ? 3 : 1;
			if (!flags[kSearchedCabin])
				id = 40;
		}
		const Common::U32String custom = _strings.caption(2, roomNumber(_state.room), id, action);
		if (!custom.empty())
			return expandCommand(custom, target, target);
	}
	if (!_inventory && _verb == kUse && _state.flags[kHospitalPhase] &&
			((_state.room == kTreatment && (_spot == 2 || _spot == 6 || _spot == 12 || _spot == 13)) ||
			(_state.room == kCasino && _spot == 5)))
		return _strings.caption(7, 0, 2) + target;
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
		endAction(_spot);
		return;
	}
	if (!_inventory && _spot >= kHelpButton) {
		if (_spot == kSheriffButton) {
			_busy = true;
			talkToSheriff();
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
			toggleMenuInventory();
		}
	} else if (_spot) {
		doAction(_spot, _verb, _mouse);
	} else if (!item && _state.room != kCrack && _state.room != kAngel && _state.room != kUnderCabinet &&
			_state.room != kShed &&
			_state.room != kPhotos && _state.room != kTelevision && _state.room != kOffice &&
			_state.room != kDucts && _state.room != kBars) {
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
			if (event.type == Common::EVENT_MOUSEMOVE)
				_mouse = event.mouse;
			if (event.type == Common::EVENT_LBUTTONDOWN) {
				selected = _choices.choiceAt(event.mouse);
				if (selected >= 0)
					break;
			}
			if (event.type == Common::EVENT_RBUTTONDOWN ||
					(event.type == Common::EVENT_CUSTOM_ENGINE_ACTION_START && event.customType == kCancelAction)) {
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
		const bool take = _inventory || (_state.room == kGrave && spot == 4) || (_state.room == kCryptExterior && spot == 6) ||
			(_state.room == kChapel && (spot == 6 || spot == 7 || spot == 9)) ||
			(_state.room == kWorkshop && (spot == 4 || spot == 7)) || (_state.room == kCemeteryEntrance && spot == 3) ||
			(_state.room == kCrypt && spot == 6) || (_state.room == kUrnChamber && spot == 2) ||
			(_state.room == kBedroom && (spot == 7 || spot == 8 || spot == 11 || spot == 36)) ||
			(_state.room == kCorridor && (spot == 7 || spot == 10)) || _state.room == kPhotos ||
			(_state.room == kTreatment && (spot == 2 || spot == 5 || spot == 6 || spot == 12 || spot == 13)) ||
			(_state.room == kCasino && (spot == 5 || spot == 9)) || (_state.room == kTelevision && spot == 2) ||
			(_state.room == kRecreation && (spot == 5 || spot == 6 || spot == 7 || spot == 22 || spot == 32)) ||
			(_state.room == kCabinBedroom && spot == 7 && !_state.flags[kTakenPendant]) ||
			(_state.room == kShed && (spot == 2 || spot == 3)) ||
			(_state.room == kCabinHallway && (spot == 6 || spot == 7)) ||
			(_state.room == kCabinInterior && (spot == 5 || spot == 23)) ||
			(_state.room == kCabinBathroom && spot == 2 && !_state.flags[kTakenLight]) ||
			(_state.room == kConstruction && (spot == 6 || spot == 7)) ||
			(_state.room == kIroningRoom && (spot == 8 || spot == 9)) ||
			(_state.room == kLadder && spot == 3) || (_state.room == kCamp && (spot == 4 || spot == 5)) ||
			(_state.room == kIroningRoom && ((spot >= 3 && spot <= 7) || spot == 12 || spot == 13));
		if (take) {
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
		} else if (spot == kTurnAround) {
			direction = _state.room == kTent ? (_camera.y ? 6 : 2) : 4;
			turn = true;
		} else if (_state.room == kCemeteryPath) {
			static const byte arrows[] = {0, 9, 7, 7, 5, 6, 1, 1, 3};
			direction = arrows[spot];
			turn = spot == 1;
		} else if (_state.room == kGallery) {
			direction = spot == 4 ? 6 : spot == 7 ? 0 : 1;
		} else if (_state.room == kChapel || _state.room == kWorkshop) {
			direction = 4;
		} else if (_state.room == kCemeteryEntrance) {
			direction = spot == 1 ? 3 : 0;
		} else if (_state.room == kCrack) {
			direction = spot == 1 ? 6 : 2;
		} else if (_state.room == kGrave) {
			direction = spot == 1 ? 7 : spot == 2 ? 3 : 1;
			turn = spot == 1;
		} else if (_state.room == kCryptExterior) {
			direction = spot == 3 ? 9 : 7;
			turn = spot != 1;
		} else if (_state.room == kCrypt) {
			direction = spot == 1 ? 3 : 4;
		} else if (_state.room == kBasement) {
			direction = spot == 1 ? 1 : 6;
		} else if (_state.room == kAngel || _state.room == kUrnChamber) {
			direction = 4;
		} else if (_state.room == kCabinExterior) {
			static const byte arrows[] = {0, 7, 2, 7, 9, 5, 0, 0, 6};
			direction = spot < ARRAYSIZE(arrows) ? arrows[spot] : 0;
			turn = spot == 3 || spot == 4;
		} else if (_state.room == kCabinInterior) {
			direction = spot == 1 ? 2 : spot == 3 ? 7 : spot == 28 ? 6 : 0;
		} else if (_state.room == kCabinHallway) {
			direction = spot == 1 ? 6 : spot == 2 ? 2 : 4;
		} else if (_state.room == kBackPorch) {
			direction = spot == 2 ? 7 : spot == 3 ? 9 : spot == 6 ? 5 : 1;
			turn = spot == 2 || spot == 3;
		} else if (_state.room == kCabinBedroom || _state.room == kUnderCabinet || _state.room == kShed) {
			direction = spot == 3 ? 5 : 4;
			turn = _state.room == kUnderCabinet;
		} else if (_state.room == kCabinBathroom) {
			direction = 2;
		} else if (_state.room == kTelevision) {
			direction = left ? 14 : 2;
			turn = true;
		} else if (_state.room == kPhotos) {
			direction = left ? 2 : 14;
			turn = true;
		} else if (_state.room == kTreatment) {
			direction = spot == 1 ? 7 : spot == 10 ? 2 : 1;
		} else if (_state.room == kKurgan) {
			direction = spot == 1 ? 2 : spot == 6 ? 6 : 0;
		} else if (_state.room == kIncinerator) {
			direction = spot == 2 ? 6 : 0;
		} else if (_state.room == kDucts) {
			direction = spot == 1 ? 0 : spot == 2 ? 4 : spot == 3 ? 6 : 2;
		} else if (_state.room == kBars || _state.room == kGrille) {
			direction = spot == 1 ? 6 : 2;
		} else if (_state.room == kCasino && spot == 1) {
			direction = 6;
		} else if (_state.room == kRecreation) {
			direction = spot == 1 ? 2 : spot == 2 ? 11 : spot == 31 ? 9 : 0;
			turn = spot == 2 || spot == 31;
		} else if (_state.room == kConstruction) {
			direction = spot == 1 ? 1 : 0;
		} else if (_state.room == kRooftop) {
			direction = spot == 1 ? 6 : spot == 4 ? 3 : 0;
		} else if (_state.room == kAwning) {
			direction = spot == 1 ? 1 : 0;
		} else if (_state.room == kScaffold) {
			direction = spot == 1 ? 3 : 6;
		} else if (_state.room == kGoldenChicken) {
			direction = 4;
		} else if (_state.room == kLaundry) {
			direction = spot == 17 || (spot == 5 && _state.flags[kFreightLiftUp]) ? 4 : 0;
		} else if (_state.room == kAlley) {
			direction = spot == 1 ? 6 : spot == 2 ? 2 : spot == 3 ? 1 : 0;
		} else if (_state.room == kLadder) {
			direction = spot == 1 ? 3 : spot == 6 ? 1 : spot == 2 && !_camera.y ? 4 : 0;
			turn = spot == 6;
		} else if (_state.room == kTent) {
			direction = 6;
		} else if (_state.room == kCamp) {
			direction = spot == 1 ? 11 : 1;
			turn = spot == 1;
		} else if (_state.room == kIroningRoom) {
			direction = 4;
			turn = true;
		} else if (_state.room == kCorridor) {
			if (spot == 4)
				direction = 1;
			else if (spot == 3 || spot == 14 || spot == 15)
				direction = 2;
			else
				direction = 6;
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
