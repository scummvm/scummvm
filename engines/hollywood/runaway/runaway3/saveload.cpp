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

#include "common/stream.h"
#include "graphics/scaler.h"
#include "hollywood/runaway/runaway3/engine.h"

namespace Hollywood {
namespace Runaway3 {

static bool isHospitalReturnRoom(SceneId id) {
	return id == kTreatment || id == kKurgan || id == kIncinerator || id == kOffice ||
		id == kDucts || id == kBars || id == kGrille;
}

static bool isChapter2Item(byte item) {
	return (item >= kFlower && item <= kFlashlight) || item == kCandles || item == kTube ||
		item == kChips || item == kPill || item == kFunnel || item == kKey;
}

static bool isSaveRoom(SceneId id, bool demo) {
	if (id == kCorridor || id == kBedroom || id == kPhotos)
		return true;
	return !demo && (isChapter1(id) || isHospitalReturnRoom(id) || id == kCasino || id == kRecreation || id == kTelevision ||
		(isChapter3(id) && id != kPhoneCall && id != kBennett && id != kSheriff) || (isChapter5(id) && id != kSession) ||
		id == kScaffold || id == kLaundry || id == kGoldenChicken || id == kConstruction || id == kRooftop || id == kAwning);
}

bool RunawayEngine::canSaveGameStateCurrently(Common::U32String *) {
	// The remaining distraction time determines whether Brian can hit the radiator.
	if (_quicklePhase != kQuiet && _state.flags[kCasinoHatch] && !_state.flags[kChuckState])
		return false;
	return !_busy && !_walk.active() && !_inventory && !_held && !_done && isSaveRoom(_state.room, _demo);
}

bool RunawayEngine::canLoadGameStateCurrently(Common::U32String *) {
	return !_busy && !_done;
}

bool RunawayEngine::copySaveThumbnail(Graphics::Surface &thumbnail) {
	if (!canSaveGameStateCurrently())
		return false;
	drawRoom();
	return createThumbnail(&thumbnail, &_screen);
}

Common::Error RunawayEngine::saveGameStream(Common::WriteStream *stream, bool) {
	if (!canSaveGameStateCurrently())
		return Common::kWritingFailed;
	stream->writeByte(kSaveVersion);
	stream->writeUint16LE(_state.room);
	stream->writeSint16LE(_state.position.x);
	stream->writeSint16LE(_state.position.y);
	stream->writeByte(_state.facing);
	stream->writeSint16LE(_camera.x);
	stream->write(_state.flags, kFlagCount);
	stream->writeByte(_state.items.size());
	for (byte item : _state.items)
		stream->writeByte(item);
	if (isChapter3(_state.room) || (_state.room == kIroningRoom && _state.flags[kChapter6Phase])) {
		const Common::Array<byte> &items = isChapter3(_state.room) ? _state.hospitalItems : _state.brianItems;
		stream->writeByte(items.size());
		for (byte item : items)
			stream->writeByte(item);
	}
	return stream->err() ? Common::kWritingFailed : Common::kNoError;
}

Common::Error RunawayEngine::loadGameStream(Common::SeekableReadStream *stream) {
	if (stream->readByte() != kSaveVersion)
		return Common::kReadingFailed;
	State state;
	const Room *room = findRoom(stream->readUint16LE());
	if (!room || !isSaveRoom(room->id, _demo))
		return Common::kReadingFailed;
	state.room = room->id;
	state.position.x = stream->readSint16LE();
	state.position.y = stream->readSint16LE();
	state.facing = stream->readByte();
	const int camera = stream->readSint16LE();
	if (stream->read(state.flags, kFlagCount) != kFlagCount || state.facing > 7)
		return Common::kReadingFailed;
	for (uint i = 0; i < kFlagCount; ++i) {
		byte limit = 1;
		switch (i) {
		case kMime:
			limit = 10;
			break;
		case kQuickleState:
			limit = 9;
			break;
		case kRaincoatVisits:
		case kSeenOfficeBennett:
			limit = 5;
			break;
		case kAskedElvis:
		case kSeenHallway:
		case kSheriffTopic:
		case kShedCrate:
			limit = 4;
			break;
		case kReadNotices:
		case kPalmerTopics:
			limit = 255;
			break;
		case kPalmerRepeats:
			limit = 127;
			break;
		case kJonahTopics:
			limit = 63;
			break;
		case kRavenFrame:
			limit = 237;
			break;
		case kLastHint:
			limit = 37;
			break;
		case kVolunteerHint:
		case kEscapeHint:
		case kFanAction:
		case kTVChannel:
			limit = 8;
			break;
		case kTVDocumentary:
		case kHintGreeting:
			limit = 7;
			break;
		case kReportsHint:
		case kMissionTopic:
			limit = 6;
			break;
		case kMoneyHint:
		case kSeenChairs:
		case kTriedPillow:
		case kTriedSuitcase:
		case kTriedDresser:
			limit = 5;
			break;
		case kBedroomTableAction:
		case kExaminedBoard:
		case kPhoneDescription:
		case kRibbonDescription:
		case kNextHintGreeting:
		case kWaxHint:
		case kErnieTopic:
		case kSeenSteel:
		case kSeenRearSteel:
		case kHitSlab:
		case kTriedRaven:
		case kTriedSlab:
		case kTriedGraves:
		case kTalkedToNice:
		case kSeenSecurityDoor:
		case kNextCall:
		case kDresserAction:
		case kSeenPictures:
			limit = 4;
			break;
		case kDisguiseHint:
		case kPoolHint:
		case kSeenBookman:
		case kTalkedToBookman:
		case kIronAction:
		case kBucketAction:
		case kChairAction:
		case kPingPongAction:
		case kBennettAction:
		case kAskedShow:
		case kDuctEntrance:
		case kSeenCart:
		case kSeenTreatmentBed:
		case kTriedClimb:
		case kSeenBrokenLadder:
		case kTriedKurganDoor:
		case kOfferedKurgan:
		case kSeenOfficePainting:
		case kSeenDiplomas:
		case kSeenBust:
		case kGloveState:
		case kSeenChapel:
		case kSeenFountain:
		case kSeenCrack:
		case kTriedBox:
		case kReadRegister:
		case kTriedLock:
		case kSeenRose:
		case kAskedGateTopic:
		case kCheckedTools:
		case kTriedTools:
		case kTriedExit:
		case kOutsideResults:
		case kCableAction:
		case kPropDescription:
		case kManualDescription:
		case kBoxDescription:
		case kSeenAgatha:
		case kSeenGrave:
		case kReadSlab:
		case kSeenRaven:
		case kUrnState:
		case kToolboxState:
		case kBoardState:
		case kCasinoHatch:
		case kCoconutState:
		case kBrianPortrait:
		case kMarceloBookAction:
		case kAskedHatch:
		case kSeenDownstairs:
		case kTriedForest:
		case kSeenCrates:
		case kSeenRodHolder:
		case kSheriffVisits:
		case kAskedAboutEnvelope:
		case kAskedAboutFriend:
		case kSheriffFarewell:
		case kTriedCabinWardrobe:
		case kTriedToilet:
		case kTriedArmyChest:
		case kPicturesAction:
		case kTriedPaper:
		case kSearchedDresser:
		case kSeenBoxingPhoto:
		case kSearchedShelves:
		case kSearchedBooks:
		case kSearchedCupboards:
		case kSearchedDrawers:
		case kSeenKitchenCabinet:
		case kTriedKitchenCabinet:
		case kSeenCabin:
		case kSeenPorch:
		case kSeenBedroomPhoto:
		case kSeenCabinWardrobe:
		case kSeenFootball:
		case kSeenShower:
		case kSeenBathStove:
		case kSeenCabinStove:
		case kSearchedHoles:
		case kTriedLaptopName:
		case kTriedLaptopFamily:
		case kTriedLaptopDate:
		case kExaminedShades:
		case kExaminedLight:
		case kCallsMade:
		case kExaminedVacuum:
		case kExaminedCopy:
		case kRecreationState:
		case kChapter6Phase:
		case kCaseContents:
		case kExaminedSpray:
			limit = 3;
			break;
		case kHospitalPhase:
		case kBedroomState:
		case kGabboState:
		case kExaminedPen:
		case kExaminedForceps:
		case kFoundTreatment:
		case kPoolState:
		case kPoolDrawer:
		case kTriedPoolDrawer:
		case kSeenPool:
		case kSeenTreatmentVent:
		case kTriedControls:
		case kAskedFuture:
		case kSeenTubs:
		case kTriedTubs:
		case kSeenPoolExit:
		case kHintImage:
		case kBowlState:
		case kVacuumState:
		case kSeenLadder:
		case kTriedMovingKurgan:
		case kSeenIncinerator:
		case kSeenFreightLift:
		case kSeenCoffee:
		case kTriedCoffeeCup:
		case kSeenGallery:
		case kSeenGalleryStairs:
		case kSearchedStorage:
		case kTriedLattice:
		case kSeenLattice:
		case kTriedLatticeKey:
		case kSeenRegister:
		case kSeenNames:
		case kTriedRose:
		case kTriedPoster:
		case kTriedNotices:
		case kErnieGreeting:
		case kOfferedLuanneItem:
		case kLuanneGoodbye:
		case kTriedFridge:
		case kSeenStove:
		case kSeenFire:
		case kTriedAnvil:
		case kTriedUnfiledStone:
		case kTriedRiggedStone:
		case kTriedRingStrap:
		case kSeenInscription:
		case kAskedResults:
		case kSeenWreath:
		case kSeenGraves:
		case kFoodStandAction:
		case kExaminedCoconut:
		case kTriedCampGrenade:
		case kAskedOrders:
		case kAskedIntelligence:
		case kSeenStreet:
		case kSeenIroningDoor:
		case kTriedClothes:
		case kCheckedChute:
		case kSeenCoconuts:
		case kSeenCigars:
		case kBookmanAction:
		case kAtlasAction:
		case kHitRaven:
		case kMarceloTableAction:
		case kBedAction:
		case kTriedFlower:
		case kTriedFrontSteel:
		case kTriedRearSteel:
		case kTriedRiggedAngel:
		case kBasketDescription:
		case kGloveDescription:
		case kUrnDescription:
		case kTalkRaven:
		case kSeenCryptFromGrave:
		case kBoxState:
		case kNiceApproaches:
		case kSeenCasino:
		case kErnieState:
		case kUsedPhotoBoard:
		case kAskedAppointment:
		case kAskedIdeas:
		case kAskedSign:
		case kTalkedToChuck:
		case kChuckState:
		case kPhoneTopic:
		case kAskedPresident:
		case kMarceloState:
		case kSeenMarcelo:
		case kSeenSleepingMarcelo:
		case kTalkedToSleepingMarcelo:
		case kSeenPillow:
		case kAskedDoctors:
		case kOfferedBox:
		case kOfferedBraces:
		case kSeenGinaCar:
		case kTriedGinaCar:
		case kSeenBennettCar:
		case kTriedBennettCar:
		case kSeenRoad:
		case kTriedRoad:
		case kTriedBridge:
		case kBridgeWarnings:
		case kLookedInHole:
		case kTriedPadlock:
		case kSeenSmallBox:
		case kTriedBedroomPhoto:
		case kTriedBall:
		case kTriedMakingBed:
		case kTriedBoxes:
		case kSeenDresser:
		case kTriedDiscarding:
		case kArmyChestAction:
		case kGinaSuitcaseAction:
		case kToiletAction:
		case kCoffeeAction:
		case kTriedGinaSuitcase:
		case kSeenBathDoor:
		case kSeenBathHole:
		case kSeenToilet:
		case kSeenArmyChest:
		case kTriedCabinetHole:
		case kSeenEmptyHole:
		case kCalledFather:
		case kExaminedMobile:
		case kExaminedEnvelope:
		case kExaminedArrow:
		case kExaminedMask:
		case kExaminedGloves:
		case kExaminedPaddle:
		case kTriedSmallBox:
		case kTriedShower:
		case kTriedPadlockItem:
		case kBennettGreeting:
		case kChapmanHistory:
		case kAskedAboutCleaning:
		case kSeenHallWindow:
		case kSeenBridgeWindow:
		case kSeenRiverWindow:
		case kSeenForestWindow:
		case kSeenQuiver:
		case kSeenTapestry:
		case kTakenArrows:
		case kWellLid:
		case kSeenBoot:
		case kSeenWellBottom:
		case kSeenWasher:
		case kSeenDryer:
		case kDriedItem:
		case kSeenShedPhoto:
		case kTriedShedPhoto:
		case kSeenWetsuit:
		case kTriedWetsuit:
		case kSeenRaincoat:
		case kTriedRaincoat:
		case kUsedRodHolder:
		case kSeenShedTable:
		case kTriedShedTable:
		case kSeenBasketInShed:
		case kTriedBasketInShed:
		case kSeenShedTools:
		case kTriedShedTools:
		case kSeenShedBoot:
		case kTriedShedBoot:
		case kCabinStairs:
		case kSeenCabinStairs:
		case kTriedBat:
		case kSeenDrawers:
		case kSeenRocker:
		case kSeenSofa:
		case kSeenArmchair:
		case kTriedCooking:
		case kSeenUtensils:
		case kTriedUtensils:
		case kSeenCabinFridge:
		case kTriedCabinFridge:
		case kAskedCoffee:
		case kTriedCoffee:
		case kTriedMakingCoffee:
		case kTriedGinaWindow:
		case kTriedRoofWindow:
		case kTriedAlleyEnd:
		case kOpenedCans:
		case kSeenBrokenJoint:
		case kBullRoof:
		case kBullLaundry:
		case kStoryProgress:
		case kLightRubble:
		case kTestedRubble:
		case kCheckedLaundryTank:
		case kSeenCabinetHole:
			limit = 2;
			break;
		}
		if (state.flags[i] > limit)
			return Common::kReadingFailed;
	}
	if ((isHospitalReturnRoom(state.room) && state.flags[kHospitalPhase] != kPlanningEscape) ||
			(state.flags[kHospitalPhase] && (_demo || state.room / 1000 != 2)))
		return Common::kReadingFailed;
	const byte phase = state.flags[kChapter6Phase];
	const bool chapter6 = phase != 0;
	const bool gina = chapter6 && state.room == kIroningRoom;
	if ((chapter6 && !gina && state.room / 1000 != 6) ||
			(!chapter6 && state.room / 1000 == 6 && !isChapter5(state.room)) ||
			(gina && phase != 2) || (state.room == kAwning && phase != 3) ||
			(state.flags[kUsingLaundryWindow] && state.room != kLaundry))
		return Common::kReadingFailed;
	const uint count = stream->readByte();
	const uint maxItems = _demo ? 6 : isChapter1(state.room) ? 19 : chapter6 && !gina ? (uint)kTray :
		isChapter5(state.room) ? 10 : isChapter3(state.room) ? 17 : 26;
	if (count > maxItems)
		return Common::kReadingFailed;
	bool seen[kKey + 1] = {};
	for (uint i = 0; i < count; ++i) {
		const byte item = stream->readByte();
		if (!item || item >= ARRAYSIZE(seen) || seen[item])
			return Common::kReadingFailed;
		if (_demo && item != kFlower && item != kBox && item != kMachete && item != kElastics &&
				item != kClips && item != kFunnel)
			return Common::kReadingFailed;
		if (isChapter1(state.room) && item > kSunglasses)
			return Common::kReadingFailed;
		if (isChapter3(state.room) && item > kNote)
			return Common::kReadingFailed;
		if (state.room / 1000 == 2 && !state.flags[kHospitalPhase] && !isChapter2Item(item))
			return Common::kReadingFailed;
		if (state.room / 1000 == 6 && (chapter6 ? item > kTray : item != kAlleyFunnel && item != kSpray))
			return Common::kReadingFailed;
		if (((state.room == kCamp || state.room == kTent) && item > kCigar) ||
				(state.room == kIroningRoom && item > kTiePin))
			return Common::kReadingFailed;
		seen[item] = true;
		state.items.push_back(item);
	}
	if (isChapter3(state.room) || gina) {
		const uint savedCount = stream->readByte();
		if (savedCount > (gina ? (uint)kTray : (uint)kKey))
			return Common::kReadingFailed;
		bool savedSeen[kKey + 1] = {};
		Common::Array<byte> &items = gina ? state.brianItems : state.hospitalItems;
		for (uint i = 0; i < savedCount; ++i) {
			const byte item = stream->readByte();
			if ((gina ? !item || item > kTray : !isChapter2Item(item)) || savedSeen[item])
				return Common::kReadingFailed;
			savedSeen[item] = true;
			items.push_back(item);
		}
	}
	if (stream->err() || stream->eos() || state.position.x < 0 || state.position.y < 0 ||
			(uint)state.position.x >= room->width || (uint)state.position.y >= (state.room == kIncinerator ? 820 : room->height) ||
			(state.room == kIroningRoom && state.position.y >= kHeight) || (state.room == kLadder && !chapter6 && state.position.y < 632))
		return Common::kReadingFailed;
	stopRoomAudio();
	_scrollLeft = _scrollRight = false;
	_cursor = -1;
	_state = state;
	_loadedGame = true;
	enter(state.room, state.position, state.facing);
	if (state.flags[kUsingLaundryWindow])
		_camera.y = kHeight;
	setCameraX(camera);
	return _error;
}

} // End of namespace Runaway3
} // End of namespace Hollywood
