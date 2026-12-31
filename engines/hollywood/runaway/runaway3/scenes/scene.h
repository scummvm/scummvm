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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY3_SCENES_SCENE_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY3_SCENES_SCENE_H

#include "common/rect.h"
#include "common/ustr.h"

namespace Hollywood {

class RunawayWalkMap;

namespace Runaway3 {

class RunawayEngine;

enum SceneId {
	kCemeteryPath = 1010, kCryptExterior = 1020, kCrypt = 1030, kAngel = 1040,
	kBasement = 1050, kUrnChamber = 1060, kGallery = 1070, kChapel = 1080,
	kWorkshop = 1090, kGrave = 1100, kCemeteryEntrance = 1110, kCrack = 1120,
	kTreatment = 2010, kCorridor = 2020, kCasino = 2030, kKurgan = 2040, kIncinerator = 2050, kGabbo = 2070,
	kRecreation = 2080, kBedroom = 2100, kOffice = 2110, kDucts = 2120, kBars = 2130, kGrille = 2140,
	kPalmer = 2150, kTelevision = 2160,
	kBlackboard = 2190, kPhotos = 2200, kEnd = 2990,
	kCabinExterior = 3010, kCabinBedroom = 3020, kPhoneCall = 3030, kUnderCabinet = 3060, kCabinBathroom = 3070,
	kBennett = 3080, kCabinHallway = 3090, kBackPorch = 3100, kShed = 3110, kSheriff = 3120, kCabinInterior = 3150,
	kSession = 5010, kTent = 5030, kCamp = 5040,
	kScaffold = 6010, kAlley = 6020, kLadder = 6030, kFinnegan = 6040, kLaundry = 6050, kGoldenChicken = 6060,
	kConstruction = 6070, kAwning = 6100, kRooftop = 6110,
	kIroningRoom = 7010, kHelpRoom = 8010
};

// Scripted transitions that share a destination. The cabin uses the
// original numbered entrances and the ducts use the selected opening.
enum SceneEntry {
	kDefaultEntry, kChapterOpening, kAfterBell, kJoinStraps, kTranslateManual,
	kMarkPortrait, kOpenCasino, kWatchRepairs, kFindKurgan, kFromLadder,
	kFromDucts, kFirstTreatment, kLeftDoor, kGiveChips, kFinishSession,
	kSwapTrophy, kAlleyEnding, kLaundryIntro
};

// Scene numbers, speech banks and caption banks have different orders.
inline uint dialogueBank(SceneId id) {
	switch (id / 1000) {
	case 1: return 1;
	case 3: return 3;
	case 5: return 6;
	case 6: return 4;
	case 7: return 5;
	default: return 2;
	}
}

inline bool isChapter1(SceneId id) {
	return id / 1000 == 1;
}

inline bool isCemeteryExterior(SceneId id) {
	return id == kGrave || id == kCemeteryPath || id == kCryptExterior ||
		id == kGallery || id == kCrack || id == kCemeteryEntrance;
}

inline bool isVentilationFan(SceneId id, byte spot) {
	return (id == kKurgan && (spot == 3 || spot == 8 || spot == 9)) ||
		(id == kIncinerator && (spot == 3 || spot == 7));
}

inline bool isChapter3(SceneId id) {
	return id / 1000 == 3;
}

inline bool isCabinExterior(SceneId id) {
	return id == kCabinExterior || id == kBackPorch || id == kShed;
}

inline bool isCabinFurniture(byte spot) {
	return spot == 4 || (spot >= 8 && spot <= 13) || spot == 24 || spot == 25;
}

inline bool isChapter5(SceneId id) {
	return id == kAlley || id == kLadder || id == kSession || id == kTent || id == kCamp || id == kIroningRoom;
}

inline bool isAlleyExterior(SceneId id) {
	return id == kScaffold || id == kAlley || id == kLadder || id == kConstruction || id == kAwning;
}

inline uint roomNumber(SceneId id) {
	return id / 10 % 100;
}

enum HospitalPhase {
	kFirstVisit, kPlanningEscape, kMedicated
};

enum GabboState {
	kNotMetGabbo, kMetGabbo, kAskedEscapeCount
};

enum BedroomState {
	kNotEnteredBedroom, kEnteredBedroom, kIntroducedMime
};

enum RecreationState {
	kNotSeenRecreation, kSeenRecreation, kVisitedWashroom, kDeclinedWashroom
};

enum MarceloState {
	kNotMetMarcelo, kMetMarcelo, kOffendedMarcelo
};

enum Item {
	kNone, kFlower, kBox, kMachete, kMints, kBoard, kMarker, kElastics, kClips,
	kWeight, kPlans, kFlashlight, kForceps, kIronBar, kHose, kBowl, kCandles, kVacuum, kTube,
	kShackles, kPen, kPhotocopy, kChips, kPill, kKurganBody, kFunnel, kKey
};

inline bool isRecreationExit(byte spot) {
	return spot == 1 || spot == 2 || spot == 10;
}

inline bool isRecreationRadiator(byte spot) {
	return spot == 8 || spot == 9 || spot == 15 || spot == 24 || spot == 29 || spot == 30 || spot == 38;
}

inline bool canDamageRadiator(byte item) {
	return item == kWeight || item == kForceps || item == kIronBar || item == kVacuum || item == kShackles;
}

// Inventory numbers are local to the currently loaded resource bank.
enum CemeteryItem {
	kUrn = 1, kGlove, kTorch, kBasket, kCryptKey, kManual, kGrinder, kRibbon, kLongGrinder, kFile,
	kBollard, kStrap, kOtherStrap, kProp, kPhone, kWoodenBox, kCarKey, kPhoto, kSunglasses
};

enum CabinItem {
	kShades = 1, kMobile, kEnvelope, kArrow, kHook, kCabinKeys, kGlowStick, kRope, kLaptop,
	kBow, kBoot, kDivingMask, kWireCutters, kBoxingGloves, kPendant, kPaddle, kNote
};

enum AlleyItem {
	kAlleyFunnel = 1, kBlowtorch, kSilkScarf, kBriefcase, kSpray, kTrophy, kScript, kFlyers, kSuit,
	kGasMask, kRubble, kPlan, kBills, kIronHook, kHammer, kTenMillion, kTray
};

enum CampItem {
	kTrantonite = 1, kCoconut, kArmyMachete, kGlue, kGrenade, kKnife, kBeltGun, kBootGun, kCigar
};
enum LaundryItem {
	kJuice = 1, kCans, kBucket, kCord, kCommunicator, kLaundryFunnel, kScarf, kIron, kCuffs, kTiePin
};

enum Verb { kLook = 1, kUse, kTalk, kGo };

enum JonahTopic {
	kJonahActing = 1 << 0,
	kJonahSmallTalk = 1 << 1,
	kJonahJob = 1 << 2,
	kJonahDeal = 1 << 3,
	kJonahHealth = 1 << 4,
	kJonahBreath = 1 << 5
};

enum Flag {
	kCheckedPillow, kBedroomState, kGabboState, kAskedGabboHatch, kTriedHatch, kCutElastics, kMadeBraces, kOfferedBox, kOfferedBraces,
	kMarceloState, kAskedHatch, kAskedAct, kAskedRope, kAskedBox, kAskedRetirement,
	kErnieState, kAskedDoctors, kSeenPoster, kSeenWindow,
	kSeenPhotos, kBrianPortrait, kSeenSuitcase, kSeenHatch, kOpenedWindow, kTriedKeypad,
	kSeenRoom303, kSeenRoom301, kSeenRoom302, kSeenCasino, kTriedCasino, kSeenKeypad,
	kSeenSecurityDoor, kSeenRadiator, kTriedRadiator, kSeenMarcelo, kSeenPillow, kTriedPillow,
	kBedroomTableAction, kMarceloTableAction, kMarceloBookAction, kBedAction, kWardrobeAction,
	kSeenWardrobe, kSeenMachetePillow, kSeenBedroomShelves, kPutDownItem,
	kSeenSleepingMarcelo, kTalkedToSleepingMarcelo,
	kRecreationState, kSeenHollister, kTalkedToHollister, kTalkedToDriver, kGaveMint,
	kBoardState, kTalkedToNice, kNiceApproaches,
	kSeenBookman, kTalkedToBookman, kTriedBookman, kBookmanAction, kSeenChairs, kChairAction, kPingPongAction,
	kSeenRecreationHatch, kTriedRecreationHatch, kTriedWeapon,
	kSeenBoards, kTriedSuitcase, kSeenTV, kTVChannel, kTVDocumentary, kTVFilm, kPalmerRepeats,
	kExaminedImaginaryBox, kExaminedMachete, kExaminedBoard, kExaminedWeight, kExaminedTube, kTriedFlower,
	kTriedBoardSwap, kTriedCutElastics, kTriedErniePhoto, kSeenRepairedRadiator, kTriedRepairedRadiator, kSeenChucksRadiator,
	kCasinoUnlocked, kCasinoHatch, kSeenScales, kSeenCopier, kSeenCasinoExit, kTriedCasinoPoster,
	kQuickleState, kUsedPhotoBoard, kTriedUnmaskedHit, kChuckState, kTalkedToChuck, kToolboxState,
	kTriedDoors, kSeenDoors, kSewer, kDumpster, kPosters, kAlleyWindow, kTriedAlleyWindow, kTriedAvenue,
	kSeenTentExit, kSeenGina, kTalkGina, kSeenTarantula, kTalkTarantula, kTalkBrian, kOpenedCapsule,
	kTriedWeaponOnGina, kSeenPhone, kExaminedCoconut, kExaminedGlue, kTriedCampGrenade,
	kGrenadeUSB, kEvidence, kUsedLaptop, kUsedPhone, kAskedPresident, kAskedChapman, kPhoneTopic,
	kSeenCamp, kSeenTent, kSeenOConnor, kSeenHummer, kTriedHummer, kSeenCoconuts, kSeenCigars, kTakenCigar, kSeenRuins,
	kCoconutState, kGaveCoconut, kTriedCoconut, kTriedGrenade, kOfferedStone, kAskedOrders, kAskedGlue,
	kMissionTopic, kAskedMission, kAskedSupplies, kAskedIntelligence,
	kExaminedKnife, kExaminedEvidence, kExaminedSpray, kExaminedMessage,
	kSeenWindowBucket, kSeenHotIron, kTriedClothes, kTriedIronMessage, kSeenIroningDoor, kTriedJump, kScarfAction,
	kBucketOnWindow, kTriedScarf, kWindowOpen, kSeenStreet, kMarkedScarf, kFullBucket,
	kListened, kTriedSwitch, kSeenBasket, kSeenChute, kSeenSwitchJoke, kSwitchAction,
	kIronAction, kBucketAction, kFoodStandAction, kLastHint, kHintImage, kHintGreeting, kNextHintGreeting,
	kEscapeHint, kHeadHint, kNailHint, kWaxHint, kReportsHint, kPoolHint,
	kVolunteerHint, kDisguiseHint, kMoneyHint, kTrapHint,
	kSeenPath, kSeenCrypt, kSeenGrave, kSeenFarCemetery, kSeenGallery, kKnowsHolmgren, kReadHolmgren,
	kTookRibbon, kSeenWreath, kSeenBareWreath, kReadSlab, kTriedSlab, kSeenGraves, kTriedGraves,
	kSeenRaven, kTalkRaven, kTriedRaven, kRavenFrame, kCalledBrian, kSeenCryptFromGrave,
	kHitSlab, kHitRaven, kTiedRaven, kCooledOutsideCable,
	kMetAgatha, kAgathaOutside, kAgathaLeft, kSeenMachine,
	kPhoneDescription, kRibbonDescription, kCarKeyDescription, kPropDescription, kPhotoDescription, kBoxDescription,
	kKeyDescription, kFileDescription, kManualDescription, kBasketDescription, kGloveDescription, kUrnDescription,
	kAtlasPropped, kTriedStrap, kSeenAtlas, kTriedAtlas, kSeenProppedBall, kBallAction, kAtlasAction,
	kTriedMachine, kSeenNamedMachine, kMachineAction,
	kOutsideResults, kAskedOutside, kSeenStrap, kSeenGravestone, kTalkedOutside, kSeenAgatha, kAskedResults, kAskedHistory,
	kAskedBrothers, kAskedManual, kAskedManualOutside, kDiscussedHolmgren, kAskedSpirits,
	kSeenPainting, kSeenStatue, kSeenBook, kTriedBrickWall, kSeenBrickWall,
	kSeenVase, kSeenFragment, kSeenSteel, kSeenRearSteel, kTriedFrontSteel, kTriedRearSteel, kTriedRiggedAngel,
	kHeardHistory, kHeardMurder, kStatueAction, kTombAction, kCableAction, kOutsideCableAction,
	kVisitedCrypt, kTalkedAgatha, kAskedAgatha, kAskedMachine, kAskedCable, kAskedGhost,
	kTakenTorch, kSeenInscription,
	kVisitedBasement, kVisitedChamber, kTakenUrn, kMovedPainting, kFiledStone,
	kExaminedWall, kTriedStone, kTriedUnfiledStone, kTriedRiggedStone, kTriedRingStrap, kTriedRing,
	kPulledStrap, kSeenRigging, kTriedRigging,
	kSeenAngel, kRiggedAngel, kRiggedStone, kAngelFell,
	kUrnState, kGloveState, kTranslatedManual, kBoxState,
	kVisitedGallery, kSeenGalleryStairs, kSeenChapel, kTriedWorkshop, kTriedDoorKey, kSeenFountain, kSearchedStorage,
	kTookHearseStrap, kCheckedHearse, kSeenCrack, kReadNote,
	kVisitedChapel, kMatLifted, kOpenedTrapdoor, kTrapdoorOpen, kClosedTrapdoor, kTakenGlove, kSeenEmptyTrapdoor,
	kSeenBox, kTriedBox, kTakenBox, kLatticeOpen, kTriedLattice, kSeenLattice, kTriedLatticeKey, kTriedClosingLattice,
	kRangBell, kTriedBell, kTakenBasket, kSeenRegister, kReadRegister, kSeenNames, kSeenMailbox,
	kSeenLock, kTriedLock, kTriedDoor, kTriedKey, kSeenRose, kTriedRose, kTriedLamp, kSeenPosterInChapel,
	kTriedPoster, kReadNotices, kTriedNotices,
	kVisitedWorkshop, kLuanneLeft, kOfferedLuanneItem, kGateOpen, kAskedGate, kAskedTools, kTriedGate, kTookGrinder, kSeenGrinder,
	kAskedCoffins, kAskedInstructions, kGotManual, kAskedErnie, kTalkedLuanne, kAskedJob, kLuanneGoodbye,
	kAskedToLeave, kAskedGateTopic, kAskedCareer, kSeenFridge, kTriedFridge, kTookFile, kSeenTools, kCheckedTools,
	kTriedTools, kStoveLit, kSeenStove, kSeenFire, kTriedAnvil,
	kVisitedEntrance, kTakenProp, kSeenExit, kTriedExit, kSearchedLeaves, kSearchedBin, kMetErnie,
	kAskedLuanne, kAskedBrian, kSeenBin, kAskedFuneral, kErnieTopic, kAskedPhoto, kGotPhoto, kErnieGreeting,
	kAskedBowling, kErnieGoodbye, kAskedLuanneAgain,
	kSeenPadlock, kVisitedShed, kTakenCutters, kGabboAtBridge, kTalkedUnderBridge, kBridgeWarnings,
	kBennettAway, kSeenBackPorch, kSeenBedsidePhone, kTriedKicking, kTriedDiscarding,
	kNoticedPendant, kTakenPendant, kLaptopConnected, kReadPasswordPrompt, kTriedWindowItem, kTriedCabinWindow,
	kExplainedWindow, kReadTrophy, kReadPendant, kReportedNickname, kAskedJudge, kCalledBennett, kCalledBarry,
	kAskedVisitors, kAskedIdentity, kAskedBarry, kToldPolice, kAskedConference, kCalledPhoneCompany, kTriedHurricane, kTriedNickname,
	kNextCall, kCalledGabbo, kSeenChapmanNote, kFoundLaptop, kOpenedEnvelope, kTiedArrow, kReadGloves, kTakenCabinKeys,
	kTakenEnvelope, kSeenEnvelope, kTriedEnvelope, kTriedThinItem, kTakenLight, kLookedInHole, kSeenGinaCar, kTriedGinaCar,
	kSeenBennettCar, kTriedBennettCar, kSeenRoad, kTriedRoad, kTriedBridge, kTriedPadlock, kTriedPadlockItem,
	kSeenGabboUnderBridge, kSeenStairs, kSeenTransformer, kSeenSmallBox, kTriedBedroomPhoto, kSeenCabinBed, kTriedMakingBed,
	kTriedBoxes, kSeenDresser, kTriedBall, kTriedCabinWardrobe, kSeenCabinWindow, kSeenBathtub, kTriedGinaSuitcase,
	kSeenBathHole, kSeenToilet, kTriedToilet, kSeenArmyChest, kTriedArmyChest, kSeenGinaSuitcase, kSeenBathDoor,
	kTriedCabinetHole, kSeenEmptyHole, kCalledFather, kExaminedMobile, kExaminedEnvelope, kExaminedArrow, kExaminedRope,
	kExaminedBow, kExaminedMask, kExaminedGloves, kExaminedPaddle, kSeenCabin, kSeenPorch, kSeenBedroomPhoto,
	kSeenCabinWardrobe, kSeenFootball, kTriedSmallBox, kSeenShower, kSeenBathStove, kTriedBathStove,
	kSearchedHoles, kTriedShower, kTriedLaptopName, kTriedLaptopFamily, kTriedLaptopDate, kExaminedShades, kExaminedLight,
	kCallsMade, kSeenCabinetHole, kSeenPictures, kTriedDresser, kTriedToiletLid,
	kCabinBedAction, kCabinWindowAction, kCabinWardrobeAction, kDresserAction, kBoxesAction,
	kArmyChestAction, kGinaSuitcaseAction, kPicturesAction, kToiletAction, kDiscardAction, kCoffeeAction,
	kExaminedSecondArrow, kExaminedHook, kKnowsKeySource, kExaminedKeys, kExaminedBoot, kExaminedMaskAfterBennett,
	kTriedPacking, kTriedPiercing, kTriedWrapping,
	kEnteredCabin, kEnteredCabinBedroom, kAskedForKeys, kBennettGreeting, kOfferedCoffee, kChapmanHistory,
	kAskedAboutCleaning, kAskedAboutFishing, kAskedAboutClues, kAskedAboutFBI, kAskedAboutGabbo, kBennettGoodbye,
	kSeenHallway, kSeenDownstairs, kSeenQuiver, kSeenTapestry, kTakenArrows, kTakenBow, kSeenHallWindow, kSeenBridgeWindow, kSeenRiverWindow, kSeenForestWindow,
	kSeenWellLock, kSeenWell, kWellLid, kLitWell, kRetrievedBoot, kTriedWellRope, kSeenBoot, kSeenWellBottom,
	kSeenFish, kTakenHook, kSeenBackDoor, kSeenFrontPath, kTriedForest, kTakenMask, kTakenRope, kSeenShedExit,
	kSeenCrates, kTriedCrates, kShedCrate, kSeenWasher, kTriedWasher, kWashedItem, kWashedPaper, kSeenDryer, kTriedDryer,
	kDriedItem, kSeenShedPhoto, kSeenSheriffPhoto, kTriedShedPhoto, kSeenWetsuit, kTriedWetsuit, kSeenRaincoat, kTriedRaincoat,
	kSeenRodHolder, kTriedRodHolder, kUsedRodHolder, kRaincoatVisits, kSeenShedTable, kTriedShedTable,
	kSeenBasketInShed, kTriedBasketInShed, kSeenShedTools, kTriedShedTools, kSeenShedBoot, kTriedShedBoot,
	kSheriffVisits, kSheriffTopic, kDeclinedCoffee, kSheriffAttempts, kAskedAboutEnvelope, kAskedAboutFriend,
	kSheriffFarewell, kSearchedCabin, kCabinStairs, kSeenCabinStairs, kSearchedDresser, kTakenGloves,
	kSeenBoxingPhoto, kTriedBoxingPhoto, kSeenBat, kTriedBat, kSearchedShelves, kSearchedBooks,
	kSearchedCupboards, kSearchedDrawers, kSeenCupboards, kSeenDrawers, kSeenRocker, kUsedRocker, kSeenSofa, kSeenArmchair,
	kTriedArmchair, kReadNewspaper, kTriedPaper, kPaperAlternatives, kSeenBathroom, kSeenCabinStove,
	kTakenPaddle, kTriedCooking, kSeenUtensils, kTriedUtensils, kSeenCabinFridge, kTriedCabinFridge, kSeenKitchenCabinet,
	kTriedKitchenCabinet, kSeenCoffeeMaker, kAskedCoffee, kTriedCoffee, kTriedMakingCoffee,
	kHospitalPhase, kAskedPen, kAskedAboutKurgan, kAskedAboutEscape, kGabboReturn,
	kDuctEntrance, kSeenDucts, kFoundTreatment, kPoolState, kPoolDrawer, kTriedPoolDrawer, kSeenPool,
	kSeenTreatmentVent, kSeenHose, kTriedForceps, kSeenHole, kTriedHole, kSeenCart, kTriedControls,
	kSeenTable, kTriedTreatmentTable, kSeenTubs, kTriedTubs, kTriedClimb, kSeenPoolExit, kTakenShackles,
	kBowlState, kVacuumState, kExaminedVacuum, kExaminedPen, kExaminedCopy, kExaminedForceps, kExaminedIronBar,
	kOpenedHatch, kTriedKurganHatch, kCutNail, kCopiedTattoo, kSeenLadder, kSeenBrokenLadder,
	kTriedTattooWithoutPen, kTriedTattooWithoutCopy, kTriedTyingKurgan, kOfferedKurgan, kSeenKurganDoor,
	kTriedMovingKurgan, kTriedKurganDoor, kSeenIncinerator, kSeenFreightLift, kSeenMorgueDoor,
	kSeenBars, kAttachedShackles, kSeenBarLock, kBentBars, kSeenCable, kRiggedCable,
	kSeenOffice, kSeenCoffee, kTriedCoffeeCup, kTriedEmptyCup, kSeenOfficeBennett, kTalkedAfterSwap,
	kSeenDiplomas, kSeenOfficePainting, kTriedDiplomas, kTriedCouch, kTriedCamera, kTriedBust,
	kSeenBust, kSeenCamera, kSeenFilingCabinet, kTriedCabinet, kSeenTreatmentBed, kMime, kPlayedMimes, kSeenMime, kGuessedMovie,
	kAskedErnieChuck, kAskedErnieBennett, kAskedOfficeColor, kLookedAtCopy,
	kMetMickey, kAskedMickey, kAskedExam, kAskedShow, kAskedFuture, kKnowsPill, kAskedAboutPill,
	kCanGiveChips, kAskedAboutErnie, kAskedElvis, kPalmerTopics, kMetGuard, kSeenBasketInBedroom,
	kTriedMeltingWax, kOfferedVacuum, kTriedBedroomRadiator, kBennettPhoto, kPalmerPhoto, kPalmerPhotoAfterQuiz,
	kFanAction, kTriedChecklist, kTableAction, kPaintingAction, kTriedPainting, kBennettAction, kTriedBennett,
	kChapter6Phase, kCalledFinnegan, kPitchedStory, kAskedAppointment, kAskedSign, kAskedRoof, kAskedIdeas, kMetFinnegan,
	kStoryProgress, kAskedAboutJob, kAskedAboutTrophy, kAskedAboutTheft, kKnowsWinner, kAskedCans, kGotScript,
	kSeenUpperAlley, kSeenShutter, kSeenScaffold, kSeenAlleyEnd, kTriedAlleyEnd, kSeenIronHook, kTakenIronHook,
	kMetJonah, kJonahTopics, kImitatedBrian, kNeedsScript, kAskedChicken, kAskedHunger,
	kVisitedBar, kSeenBarExit, kSeenTrophy, kTriedTrophy, kTriedSwap, kTestedRubble, kTakenBills,
	kFoundScarf, kTakenFlyers, kTakenSuit, kSeenBuckets, kSeenLaundryIron, kTriedLaundryIron,
	kOpenedLaundryDoor, kSeenLaundryDoor, kTriedLaundryDoor, kSeenLaundryChute, kCheckedLaundryTank,
	kTalkedToGina, kIronedSuit, kAskedGinaSuit, kTriedLaundryExit, kEnteredLaundry, kAskedGinaMovie, kUsingLaundryWindow, kLaundryUnlocked, kFreightLiftUp,
	kPaintedCase, kCaseContents, kLightRubble, kSeenCans, kOpenedCans,
	kVisitedConstruction, kTriedCrane, kCraneOpen, kPlateRaised, kCrossedTrench, kTakenCase, kSeenRubble, kTakenRubble,
	kSeenHammer, kTakenHammer, kTriedCraneGlass, kTriedChloroform, kSeenRiggedCase, kVisitedRoof, kStruckSign, kSeenBrokenJoint,
	kSeenBennettRoof, kTriedBennettRoof, kTriedSlide, kTriedGinaWindow, kTriedRoofWindow,
	kTakenCans, kPiercedCans, kTakenCord, kTakenFunnel, kCheckedChute, kVisitedAwning, kTriedBull,
	kSeenEntrance, kTriedEntrance, kSeenAwning, kTriedAwning, kBullRoof, kBullOffice, kAskedTomAboutBull, kBullLaundry, kBullTrench,
	kExaminedTorch, kExaminedIronHook, kExaminedTrophy, kExaminedTray,
	kTriedHookOnDoors, kTriedSewerItem, kCheckedLaundryTankA, kAskedGinaTrap,
	kFlagCount
};

struct Choice {
	uint row, variant;
	bool inventory;

	Choice() : row(0), variant(0), inventory(false) {}
	Choice(uint r, uint v, bool inv = false) : row(r), variant(v), inventory(inv) {}
};

struct AnimationCue {
	byte animation, frame, sound;
};

struct ActionCaption {
	uint object, action, fallback;

	ActionCaption(uint id, uint verb, uint prefix = 0) : object(id), action(verb), fallback(prefix) {}
};

struct ItemCaption {
	Common::U32String pattern;
	bool targetFirst;

	ItemCaption(const Common::U32String &text, bool reverse = false) : pattern(text), targetFirst(reverse) {}
};

// Room descriptors share immutable scene handlers. The engine owns the runtime state.
class RunawayScene {
protected:
	~RunawayScene() = default;

public:
	virtual uint backgroundChunk(const RunawayEngine &vm, uint chunk) const { return chunk; }
	virtual bool loadExtraGraphics(RunawayEngine &vm) const { return true; }
	virtual void mapChunks(const RunawayEngine &vm, uint &mask, uint &routes) const {}
	virtual uint maskHeight(uint height) const { return height; }

	// Scripted entrances call the coordinate overload of enter. Save restores
	// use the coordinates directly and run only init.
	virtual void enter(RunawayEngine &vm, uint entrance) const = 0;
	virtual void init(RunawayEngine &vm) const {}
	virtual int cameraX(const RunawayEngine &vm, int x) const;
	virtual void updateCamera(RunawayEngine &vm, bool initial) const;

	virtual uint frameTime(const RunawayEngine &vm) const;
	virtual void advance(RunawayEngine &vm, bool idle) const;
	virtual void prepareDraw(RunawayEngine &vm) const {}
	virtual void draw(RunawayEngine &vm) const {}
	virtual bool speechPose(int animation, uint frame) const { return false; }

	// Perspective planes use the room reference points in thousandths.
	virtual float playerScale(const RunawayEngine &vm, Common::Point pos) const { return 0.8f; }
	virtual bool adjustWalkTarget(RunawayEngine &vm, Common::Point &target) const { return true; }
	virtual bool canWalkToZone(const RunawayEngine &vm, byte zone) const { return true; }
	virtual void beforeWalk(RunawayEngine &vm, const RunawayWalkMap &map, Common::Point target) const {}

	virtual byte hotspotAt(const RunawayEngine &vm, Common::Point pos, int &right) const { return 0; }
	virtual byte resolveHotspot(const RunawayEngine &vm, byte spot, byte zone, Common::Point pos) const { return spot; }
	virtual uint hotspotLabel(const RunawayEngine &vm, byte spot) const { return spot; }

	virtual void changeView(RunawayEngine &vm) const {}
	virtual void turnAround(RunawayEngine &vm, Common::Point target) const;
	virtual void performAction(RunawayEngine &vm, byte spot, Verb verb, byte item) const {}

	virtual Verb defaultVerb(const RunawayEngine &vm, byte spot) const { return kLook; }
	virtual Verb nextVerb(const RunawayEngine &vm, byte spot, Verb verb) const;
	virtual bool takeCursor(const RunawayEngine &vm, byte spot) const { return false; }
	virtual uint exitDirection(const RunawayEngine &vm, byte spot, bool left, bool &turn) const { return 0; }

	virtual void updateCommands(RunawayEngine &vm) const {}
	// Some close-ups keep their exit caption even while holding an item.
	virtual uint exitCaption(byte spot) const { return 0; }
	virtual ActionCaption actionCaption(const RunawayEngine &vm, byte spot, Verb verb) const { return {spot, (uint)verb}; }
	virtual ItemCaption itemCaption(const RunawayEngine &vm, byte spot, byte item) const;

	virtual void startRoomSound(RunawayEngine &vm) const {}
	virtual int musicTrack(RunawayEngine &vm) const { return -1; }
	virtual void animationSound(RunawayEngine &vm, uint chunk, uint frame, bool reverse) const {}
};

struct Room {
	SceneId id;
	uint width, height, chunkCount;
	const char *archive;
	uint backgroundChunk, maskChunk, routeChunk;
	const RunawayScene &scene;
};

extern const Room kScene1010, kScene1020, kScene1030, kScene1040, kScene1050, kScene1060;
extern const Room kScene1070, kScene1080, kScene1090, kScene1100, kScene1110, kScene1120;
extern const Room kScene2010, kScene2020, kScene2030, kScene2040, kScene2050, kScene2070, kScene2080;
extern const Room kScene2100, kDemoBedroom, kScene2110, kScene2120, kScene2130, kScene2140;
extern const Room kScene2150, kScene2160, kScene2190, kScene2200, kScene2990;

extern const Room kScene3010, kScene3020, kScene3030, kScene3060, kScene3070;
extern const Room kScene3080, kScene3090, kScene3100, kScene3110, kScene3120, kScene3150;
extern const Room kScene5010, kScene5030, kScene5040;
extern const Room kScene6010, kScene6020, kScene6030, kScene6040, kScene6050, kScene6060;
extern const Room kScene6070, kScene6100, kScene6110, kScene7010, kScene8010;

} // End of namespace Runaway3
} // End of namespace Hollywood

#endif
