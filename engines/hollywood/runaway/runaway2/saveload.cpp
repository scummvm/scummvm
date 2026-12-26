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

#include "common/span.h"
#include "common/stream.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

namespace {

const uint32 kSaveTag = MKTAG('R', 'A', '2', 'S');
const uint16 kSaveVersion = 1;

Common::Span<byte> savedFlags(SceneId room, byte *flags) {
	// Chapter 2 has its own flag block.
	const uint chapterTwoStart = kMetColonel;
	if (room / 1000 == 3)
		return Common::Span<byte>(flags + chapterTwoStart, kFlagCount - chapterTwoStart);
	return Common::Span<byte>(flags, chapterTwoStart);
}

Item lastInventoryItem(SceneId room) {
	switch (room / 1000) {
	case 1: return kStrap;
	case 2: return kBleach;
	case 3: return kDoctoredPhoto;
	case 4: return kMarker;
	case 5: return kSoap;
	case 7: return kProbes;
	default: return kNoItem;
	}
}

} // End of anonymous namespace

bool RunawayEngine::canSaveGameStateCurrently(Common::U32String *) {
	return _room && !_inMovie && !_panDuration && !_dialogue && !_animation && !_shownItem &&
			_commands.empty() && _speechIndex < 0 && !_walk.active() && !_headMovement.blocking() && !_pendingAction && !_exitHotspot && !_done;
}

bool RunawayEngine::canLoadGameStateCurrently(Common::U32String *) {
	return !_inMovie && (_inMenu || (_room && !_done));
}

bool RunawayEngine::copySaveThumbnail(Graphics::Surface &thumbnail) {
	if (!_room)
		return false;
	drawRoom();
	createRunawayThumbnail(_screen, thumbnail);
	return true;
}

Common::Error RunawayEngine::saveGameStream(Common::WriteStream *stream, bool) {
	if (!canSaveGameStateCurrently())
		return Common::kWritingFailed;
	stream->writeUint32BE(kSaveTag);
	stream->writeUint16LE(kSaveVersion);
	stream->writeByte(_demo);
	stream->writeUint16LE(_entry);
	stream->writeSint16LE(_position.x);
	stream->writeSint16LE(_position.y);
	stream->writeSint16LE(_camera.x);
	stream->writeSint16LE(_camera.y);
	stream->writeByte(_facing);
	stream->writeByte(_selected);
	stream->writeByte(_inventory);
	stream->writeByte(_items.size());
	stream->write(_items.data(), _items.size());
	const Common::Span<byte> flags = savedFlags(_room->id, _flags);
	stream->write(flags.data(), flags.size());
	stream->writeUint32LE(_roomTimer);
	if (_room->id == kBeachBar) {
		stream->writeUint16LE(_npcFrame);
		stream->writeByte(_barLoops);
	}
	return stream->err() ? Common::kWritingFailed : Common::kNoError;
}

Common::Error RunawayEngine::loadGameStream(Common::SeekableReadStream *stream) {
	const byte demoFlag = _demo ? 1 : 0;
	if (stream->readUint32BE() != kSaveTag || stream->readUint16LE() != kSaveVersion || stream->readByte() != demoFlag)
		return Common::kReadingFailed;
	const uint entry = stream->readUint16LE();
	const Room *room = findRoom(entry, _demo);
	if (!room)
		return Common::kReadingFailed;
	const uint lastItem = lastInventoryItem(room->id);
	Common::Point position, camera;
	position.x = stream->readSint16LE();
	position.y = stream->readSint16LE();
	camera.x = stream->readSint16LE();
	camera.y = stream->readSint16LE();
	// Older saves centered the viewport in the padded cube room background.
	if (room->id == kBallRoom && camera == Common::Point(50, 50))
		camera = Common::Point();
	const byte facing = stream->readByte(), selected = stream->readByte(), inventory = stream->readByte();
	const uint count = stream->readByte();
	if (position.x < 0 || position.x >= (int)room->width || position.y < 0 || position.y >= (int)room->height ||
			camera.x < room->cameraLimits.left || camera.x > room->cameraLimits.right ||
			camera.y < room->cameraLimits.top || camera.y > room->cameraLimits.bottom || facing >= 8 || inventory > 1 || count > lastItem)
		return Common::kReadingFailed;
	Common::Array<byte> items;
	uint32 seen = 0;
	for (uint i = 0; i < count; ++i) {
		const byte item = stream->readByte();
		if (!item || item > lastItem || (_demo && !*itemName(item)) || (seen & (1U << item)))
			return Common::kReadingFailed;
		seen |= 1U << item;
		items.push_back(item);
	}
	byte flags[kFlagCount] = {};
	Common::Span<byte> saved = savedFlags(room->id, flags);
	if (selected > lastItem || (selected && !(seen & (1U << selected))) ||
			stream->read(saved.data(), saved.size()) != saved.size())
		return Common::kReadingFailed;
	const uint32 roomTimer = stream->readUint32LE();
	uint barFrame = 0, barLoops = 0;
	if (room->id == kBeachBar) {
		barFrame = stream->readUint16LE();
		barLoops = stream->readByte();
		if ((barFrame > 82 && barFrame != 190 && (barFrame < 201 || barFrame > 296)) || barLoops > 9)
			return Common::kReadingFailed;
	}
	const uint32 maxRoomTimer = room->id == kBreakers ? 60000 : room->id == kTemple ? 59000 : room->id == kMilitaryCamp ? 34000 :
			(room->id == kBeachHummer || (entry >= 2000 && entry < 3000)) ? 44000 : 30000;
	if (roomTimer > maxRoomTimer || stream->err() || stream->eos())
		return Common::kReadingFailed;
	for (uint i = 0; i < ARRAYSIZE(flags); ++i) {
		byte maximum = 1;
		switch (i) {
		case kLeverPulls: case kFedParrot: case kLookedShelterDoor: maximum = 5; break;
		case kAskedGina: case kQuestionedSoldier: case kMonkChalkboard: case kWroteOrders:
		case kIdentifiedMonk: case kBroncoFixed: case kMetFigure: case kDemonOnStand: case kBehindPanel:
		case kLeverSlips: case kParrotPrompts: case kSill: case kTrap: case kFlask: case kAskedGrog: maximum = 2; break;
		case kBreakerWarnings: case kAolaniDialogue:
		case kConsole: case kHoundGreeting: case kSeedPile: case kGlobeStep: case kForcedDoors: case kFuelMix: maximum = 3; break;
		case kVisitedCrypt: case kOverheardTarantula: case kCoveVisits: case kCoveQuestion: case kTriedGod: case kSatInChair: maximum = 3; break;
		case kUsedComputer: case kTookCamera: case kTriedGlove: case kUsedCard: case kVisitedBallRoom:
		case kVisitedColiseum: case kDroveOffSoldiers: case kReadSymbols: maximum = 2; break;
		case kPlayedGuitar: maximum = 4; break;
		case kTriedLamp: case kSawBottles:
		case kEnteredJungle: case kJumped: case kMetArchibald: case kTriedHeater: case kCheckedBarrel:
		case kSawPignon: case kTrapInspection: case kChalkMould: case kTookDetector: case kGavePhoto:
		case kAskedHut: case kOrderedSearch: case kLeavingKoala: case kTriedLeg: case kTriedGraves: case kSawDressingTable:
		case kCheckedMat: case kCheckedWire: case kTriedHood: case kMetJoshua: case kJoshuaTalks: case kSawExtinguisher: case kSawFins:
		case kJugContents: case kDeanGreeting: case kAskedPad: case kDivePlan:
		case kSuitVerb: case kSawSuit: case kTankVerb: case kTestedDoor:
		case kBlockedDoor: case kLockedIn: case kMagnetRequest: case kStairsRemarks: maximum = 2; break;
		case kGlobeAngle: maximum = 35; break;
		case kCampEvents: case kMetLokelani: case kCoveReplies: maximum = 7; break;
		case kBeachEvents: maximum = 63; break;
		case kHoundTune: maximum = 8; break;
		case kChapterFourReplies: case kPortraits: maximum = 63; break;
		case kBreakerSwitches: maximum = 127; break;
		default: break;
		}
		if (flags[i] > maximum)
			return Common::kReadingFailed;
	}
	if (room->id == kQuicksand && camera.y != (flags[kUpperLevel] ? 0 : 400))
		return Common::kReadingFailed;
	memcpy(_flags, flags, sizeof(_flags));
	if (!loadRoom(entry, true)) {
		_error = Common::Error(Common::kReadingFailed, "Cannot restore the Runaway 2 room");
		return _error;
	}
	_commands.clear();
	if (_room->id == kRiver)
		_npcFrame = flag(kMadeHole) ? 61 : 0;
	if (_room->id == kBeachBar) {
		_npcFrame = barFrame;
		_barLoops = barLoops;
	}
	_roomTimer = roomTimer;
	_items = Common::move(items);
	_position = position;
	_camera = camera;
	updateListener();
	_facing = facing;
	_inventory = inventory != 0;
	_selected = selected;
	_walk.reset(_position);
	_loadedGame = _inMenu;
	return Common::kNoError;
}

} // End of namespace Runaway2
} // End of namespace Hollywood
