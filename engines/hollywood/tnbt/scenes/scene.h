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

#ifndef HOLLYWOOD_TNBT_SCENES_SCENE_H
#define HOLLYWOOD_TNBT_SCENES_SCENE_H

#include "common/rect.h"

namespace Hollywood {
namespace NextBigThing {

enum SceneId {
	kParkingLot = 101, kMansion, kHall, kVestibule, kCoatCheck, kHallway, kOffice, kBeverleysOffice, kReadingRoom = 110,
	kParkingLotByDay = 201, kMansionByDay, kPier, kFlysShip, kStoreroom = 206, kBackyard = 208,
	kBedroom = 301, kOraclesRoom, kCourtyard, kCrypt, kTheater, kAltarRoom = 309, kTheaterBooth,
	kDiningRoom = 401, kBalcony, kColdRoom = 404, kTrophyRoom, kLounge, kArmchair = 421,
	kElevatorPanel = 501, kBathroom, kCrocodile, kBallroom, kQueeniesStudio, kJungle, kFilmSet, kFlowerpot,
	kOtherElevatorPanel = 511, kTreeRings, kMachineHall = 514, kPianoRoom, kOtherJungle, kOtherFilmSet,
	kLaboratory = 601, kIceCave, kCaveBridge, kCorridor, kProducersOffice, kStudio = 607, kLastScene
};

enum Character {
	kDan, kLiz
};

enum Verb { kLook = 1, kUse, kTalk, kGo };

// Every chapter numbers its items from 1.
enum MansionItem {
	kNoItem, kTapeRecorder, kPressPass, kGlasses, kVest, kPigment, kJacket, kTickets, kCan, kHipFlask, kNotebook, kPencil, kCrank,
	kCaviar, kAlienKit
};

enum StoreroomItem {
	kHat = 1, kBaseballCard, kBelt, kBat, kClaw, kRope, kLizsRecorder, kCamera, kLeaf, kSaltOrLemon, kSaltAndLemon, kSoulExtractor,
	kSprayCans, kNoPressPass
};

enum TempleItem {
	kNoTickets = 1, kTempleBat, kCoin, kStaff, kEmergencySign, kPyramid, kTopHat, kMagicWand, kBeetle, kBookOfTheDead,
	kRemoteControl, kDagger
};

enum ZeppelinItem {
	kGlove = 1, kSyringe, kMold, kPistol, kDarts, kSkiPole, kPenKnife, kParachute, kStrap, kDessertCart, kSpeech
};

enum DreamItem {
	kFirstButton = 1, kSecondButton, kSewingKit, kShowerhead, kDanceCard, kThirdButton, kDreamHipFlask, kDreamNotebook, kTeddyBear,
	kHelmet, kCactusButton, kJuicer, kPaint, kCourage
};

// The second part of the dream has other items.
enum SecondDreamItem {
	kDreamTickets = 1, kDreamBracelet, kClamp, kMagnet, kTomTom, kApple, kKnife, kPieceOfApron, kDoll, kSheetMusic,
	kDreamParachute, kDreamCrank, kDreamJacket
};

enum LaboratoryItem {
	kNoPassNoTickets = 1, kRoboticBat, kRobotHead, kBracelet, kReallyBigThing, kNote, kChipExtractor, kPipe, kTeaBag, kSteamGun
};

enum Flag {
	kHintChapter, kLastHint, kHintCount,
	kChapter1Phase, kVisitedMansion, kVisitedHall, kVisitedVestibule, kVisitedCoatCheck, kVisitedReadingRoom, kVisitedHallway, kVisitedOffice,
	kTakenKit, kTakenGlasses, kTakenPigment, kTakenVest, kTakenJacket, kTakenTickets, kTakenPencil, kTakenCrank, kTakenCaviar,
	kTakenNotebook, kReadNotebook, kAddedGlasses, kAddedPigment, kAddedVest,
	kMetEdgar, kToldStory, kTalkedToRobot, kServedRobot, kPlayedMusic, kChangedRecord, kQuarrelled,
	kSeenTrunk, kTriedTrunk, kTakenCan, kTakenHipFlask, kFilledCan, kSeenHood,
	kThreatenedDan, kAskedFault, kAskedOffice, kAskedForHelp, kAccusedDan, kAskedAntifreeze,
	kStoppedGuessing, kDiscussedMonsters, kAskedPunishment,
	kMetPhil, kSeenPhil, kAskedPhilAlbert, kAccusedPhil, kDiscussedAlbert, kPhilSorrows, kAskedPhilNote, kAskedPhilJob,
	kAskedPhilRest, kAskedTobby, kAskedTobbyFood, kRefusedDinner, kTouchedDoghouse, kSeenWindow, kTriedWindow, kSeenSculpture,
	kSeenTheater, kTriedTheater,
	kMetGuards, kSeenGuards, kProvokedGuard, kProvokedOtherGuard, kShownPass, kOfferedOil, kOfferedThings, kAskedStairs, kTriedHallway,
	kSeenPumpkin, kTriedPumpkin, kSeenBallroom, kTriedBallroom,
	kReproachedFitz, kDeniedIntern, kAskedFitzTickets, kToldAboutAlbert, kInsultedDan, kDiscussedSoup, kWorriedFitz,
	kSeenArmchair, kTriedArmchair, kSeenSofa, kTriedSofa, kSeenJar, kTriedJar,
	kSeenEdgar, kTriedPoster, kAskedBook, kAskedBoxer, kAskedJacket, kAskedBeverley, kAskedBeverleysOffice, kAskedForWarning,
	kEdgarThoughts, kWatchedEdgar, kAskedHarrelson, kAskedProducers,
	kSeenBookshelves, kSeenVest,
	kVisitedBeverleysOffice, kSeenFilm, kSeenSheep, kSeenPortrait, kTriedPicture, kSeenDoor, kAskedFirstDoor, kAskedAboutBeverley,
	kQuotedTertullian, kOfferedPunch, kShownRobotPass, kSeenRobot, kConsoledRobot,
	kSeenOfficeDoor, kTriedOfficeDoor, kSeenPhonograph, kTriedPhonograph, kSeenOfficeWindow, kTriedOfficeWindow, kSeenLastWindow,
	kTriedLastWindow, kTriedSculpture, kSeenPainting, kSeenOfficeArmchair, kTriedOfficeArmchair,
	kSeenMug, kSeenBeverleysShelves, kSeenBed, kTriedBed, kSeenArmor, kSeenArmorAndBed, kTriedArmor, kSeenRadio, kTriedRadio,
	kExaminedRecorder, kExaminedPass, kExaminedGlasses, kExaminedFlask, kExaminedCaviar, kExaminedNotebook, kTriedTickets,
	kUsedRecorder, kUsedGlasses, kUsedCaviar,
	// Chapter 2. The number is the one of the room.
	kChapter2Phase, kExaminedBaseballCard200, kExaminedBat200, kExaminedCamera200, kExaminedClaw200, kExaminedLeaf200,
	kExaminedNoPressPass200, kExaminedRope200, kExaminedSprayCans200, kTookSaltAndLemon200, kUsedNoPressPass200,
	kSeenFalconSpirit201, kTookBat201, kTookSoulExtractor201, kUsedBatWithFalconSpirit201, kUsedBatWithFalconSpirit201_2,
	kUsedCameraWithFalconSpirit201, kUsedFalconSpirit201, kUsedFalconSpirit201_2, kUsedFalconSpirit201_3,
	kUsedFalconSpirit201_4, kUsedFalconSpirit201_5, kSeenDoor202, kSeenElChupacabras202, kSeenTobby202, kTookClaw202,
	kTookSaltOrLemon202, kUsedBatWithMansion202, kUsedBeltWithTobby202, kUsedBeltWithTobby202_2, kUsedDoor202, kUsedDoor202_2,
	kUsedTobby202, kWentToMansion202, kAsked203_92_10, kAsked203_92_11, kAsked203_92_12, kSeenBlackboard203, kSeenGalleon203,
	kSeenStudios203, kSeenZeppelin203, kTalkedToPoetOfPain203, kTalkedToPoetOfPain203_2, kTookRope203,
	kUsedBatWithPoetOfPain203, kUsedClawWithBlackboard203, kUsedClawWithPoetOfPain203, kUsedRope203, kUsedRopeWithPoetOfPain203,
	kUsedSaltAndLemonWithPoetOfPain203, kUsedSoulExtractorWithPoetOfPain203, kUsedSprayCansWithPoetOfPain203, kVisitedRoom203,
	kWentToGalleon203, kWentToShip203, kWentToStudios203, kAsked204_92_0, kAsked204_92_15, kAsked204_92_23, kAsked204_92_40,
	kAsked204_92_41, kAsked204_92_5, kAsked204_92_9, kAsked204_94_1, kAsked204_94_20, kAsked204_94_3, kAsked204_94_4,
	kAsked204_96_10, kAsked204_96_60, kAsked204_96_70, kAsked204_96_80, kFlyTests204, kSeenProfessorFly204, kSeenScale204,
	kSeenTable204, kSeenTank204, kTalkedToProfessorFly204, kTalkedToProfessorFly204_2, kTalkedToProfessorFly204_3,
	kTalkedToProfessorFly204_4, kTalkedToProfessorFly204_5, kTalkedToProfessorFly204_6, kTookCamera204, kUsedLeafWithScale204,
	kUsedScale204, kUsedTable204, kVisitedRoom204, kSeenBelt206, kSeenNewspapers206, kSeenSofa206, kSeenTeletransporterBooth206,
	kSeenTrapdoor206, kTookBelt206, kUsedBoiler206, kUsedRopeWithTrapdoor206, kUsedSofa206,
	kUsedSprayCansWithTeletransporterBooth206, kUsedTeletransporterBooth206, kUsedTrapdoor206, kVisitedRoom206, kAsked208_92_0,
	kAsked208_92_3, kSeenGraffiti208, kSeenKajdanovski208, kSeenLeaf208, kSeenSprays208, kTalkedToKajdanovski208,
	kTalkedToKajdanovski208_2, kUsedLeaf208, kUsedSprays208, kVisitedRoom208,
	// Chapter 3. The number is the one of the room.
	kExaminedBat300, kExaminedBeetle300, kExaminedCoin300, kExaminedDagger300, kExaminedEmergencySign300, kExaminedMagicWand300,
	kExaminedNoTickets300, kExaminedPyramid300, kExaminedRemoteControl300, kExaminedStaff300, kExaminedTopHat300,
	kFoundPassage300, kOpenedBookOfTheDead300, kUsedBat300, kUsedDagger300, kUsedNoTickets300, kAsked301_92_1, kAsked301_92_11,
	kAsked301_92_13, kAsked301_94_0, kAsked301_94_1, kAsked301_94_3, kEmbraceLine301, kEmbraced301, kReleaseLine301,
	kSeenBath301, kSeenBed301, kSeenKromHa301, kSeenPlant301, kSeenVase301, kSeenVase301_2, kTookCoin301, kUsedBath301,
	kUsedBed301, kUsedPlant301, kUsedThingsWithBath301, kUsedThingsWithKromHa301, kUsedVase301, kVisitedRoom301,
	kAsked302_94_34, kFailedExams302, kFinalAnswers302, kGaveCoin302, kGaveDagger302, kGaveEmergencySign302, kGaveEverything302,
	kGavePyramid302, kGaveStaff302, kHieroglyph302, kHieroglyph302_2, kHieroglyph302_3, kHieroglyph302_4, kHieroglyph302_5,
	kHieroglyph302_6, kHieroglyph302_7, kHieroglyph302_8, kOracleNames302, kOraclePose302, kPostponedExam302, kRightAnswers302,
	kSeenBirdwoman302, kSeenEmergencySign302, kSeenFishbowl302, kSeenOracle302, kSeenSmallObject302, kSeenStatue302,
	kTookBeetle302, kTookEmergencySign302, kUsedBatWithOracle302, kUsedBirdwoman302, kUsedEmergencySign302, kUsedFishbowl302,
	kUsedSmallObject302, kUsedThingsWithFishbowl302, kVisitedRoom302, kWentToEmergencyExit302, kSeenEye303, kSeenEye303_2,
	kSeenGuard303, kSeenPond303, kSeenSnake303, kSeenStatue303, kShownBook303, kTalkedToGuard303, kTookBookOfTheDead303,
	kTookStaff303, kUsedPond303, kUsedSnake303, kUsedThingsWithPond303, kMummyPlace304, kMummySteps304, kOpenedSarcophagus304,
	kSeenMummy304, kTookDagger304, kUsedThingsWithSarcophagus304, kVisitedRoom304, kWrongSarcophagi304, kAsked305_92_0,
	kAsked305_94_1, kAsked305_94_12, kAsked305_94_4, kMetPazzo305, kSeenCarrot305, kSeenDucky305, kSeenPazzo305,
	kSeenSarcophagus305, kSeenTeletransporterBooth305, kSeenTrick305, kSeenVomitorium305, kTalkedToPazzo305, kTookMagicWand305,
	kTookPyramid305, kUsedBatWithDucky305, kUsedBatWithPazzo305, kUsedCarrot305, kUsedRemoteControlWithTeletransporterBooth305,
	kUsedSarcophagus305, kUsedTopHatWithDucky305, kWentToTeletransporterBooth305, kWentToVomitorium305, kSeenPyramid309,
	kSeenSpinningRabbit309, kUsedBatWithPyramid309, kUsedMagicWandWithSpinningTopHat309, kUsedPyramid309,
	kUsedSpinningRabbit309, kUsedSpinningTopHat309, kUsedTopHatWithPyramid309, kVisitedRoom309,
	// Chapter 4. The number is the one of the room.
	kEverLoadedPistol400, kExaminedDarts400, kExaminedDessertCart400, kExaminedGlove400, kExaminedMold400,
	kExaminedParachute400, kExaminedPenKnife400, kExaminedPistol400, kExaminedSpeech400, kExaminedStrap400, kFilledSyringe400,
	kLoadedPistol400, kUsedDarts400, kUsedGlove400, kUsedSkiPoleWithMold400, kAsked401_92_0, kAsked401_92_10, kAsked401_92_12,
	kAsked401_92_21, kAsked401_92_22, kAsked401_92_24, kAsked401_92_3, kAsked401_94_10, kAsked401_94_13, kAsked401_94_22,
	kAsked401_94_24, kAsked401_94_4, kBadGuyLines401, kOpenedSafe401, kPostponedSafe401, kRecognizedBadGuy401, kSeenBadGuy401,
	kSeenPortrait401, kSeenSafe401, kSeenShelf401, kSeenTurner401, kTalkedToBadGuy401, kTookSpeech401, kTriedSafe401,
	kUsedCart401, kUsedDartsWithBadGuy401, kUsedDessertCartWithSafe401, kUsedFireplace401, kUsedParachuteWithSafe401,
	kUsedPipe401, kUsedPortrait401, kUsedStrapWithSafe401, kUsedSyringeWithBadGuy401, kVisitedRoom401_2,
	kExplainedCurtainRing402, kSeenCurtainRing402, kSeenFootbridge402, kSeenGround402, kUsedCurtainRing402,
	kUsedSkiPoleWithCurtainRing402, kSeenBlueBag404, kSeenCaviar404, kSeenCrabetchup404, kSeenCubanCrabs404, kSeenKingCrab404,
	kSeenLobster404, kSeenSeaWater404, kSeenShelves404, kSeenSkier404, kSeenSurimi404, kUsedFood404, kUsedSkiPoleWithFood404,
	kUsedSkier404, kVisitedRoom404, kSeenBear405, kSeenBox405, kSeenDragonHead405, kSeenFishHead405, kSeenLoweredBox405,
	kSeenPistols405, kSeenPulley405, kSeenRifles405, kSeenShelf405, kSeenTarget405, kTookDarts405, kTookPistol405,
	kTookSkiPole405, kTookStrap405, kUsedBear405, kUsedPistolWithBox405, kUsedPistols405, kUsedPulley405, kUsedRifles405,
	kVisitedRoom405, kAsked406_92_10, kAsked406_92_20, kSeenBowl406, kSeenDoor406, kSeenKitchen406, kSeenKitchenKnives406,
	kSeenPhotograph406, kSeenSculpture406, kSeenSpiralStaircase406, kTalkedToRobot406, kTookMold406, kTookParachute406,
	kTookPenKnife406, kTookSyringe406, kUsedBowl406, kUsedGloveWithSpiralStaircase406, kUsedSculpture406, kWentToDoor406,
	kWentToDoor406_2, kWentToSpiralStaircase406, kVisitedRoom421,
	// Chapter 6. The number is the one of the room.
	kChapter6Phase600, kExaminedBigThing600, kExaminedBracelet600, kExaminedChipExtractor600, kExaminedNote600,
	kExaminedPipe600, kExaminedRoboticBat600, kUsedBigThing600, kUsedNoPass600, kUsedPipe600, kUsedRoboticBat600,
	kAsked601_82_0, kAsked601_82_1, kAsked601_82_4, kAsked601_82_5, kAsked601_82_12, kAsked601_82_20, kAsked601_82_22,
	kAsked601_82_30, kAsked601_82_31, kAsked601_84_50, kAsked601_84_51, kAsked601_84_52, kAsked601_84_53, kAsked601_92_0,
	kAsked601_92_1, kAsked601_92_3, kAsked601_92_4, kAsked601_92_5, kFlyIsDry601, kLoweredCage601, kSeenElevator601,
	kSeenLeg601, kSeenLever601, kSeenLiz601, kSeenProfessorFly601, kSeenSwitch601, kSeenZelssiusPlace601, kTalkedToLiz601,
	kTalkedToProfessorFly601, kTalkedToZelssius601, kUsedLeg601, kUsedLever601, kUsedSwitch601, kVisitedRoom601,
	kWentToElevator601, kZelssiusAnswers601, kSeenBigAlbert602, kSeenBox602, kSeenPoet602, kSeenProfessorFly602,
	kStartedGame602, kTalkedToMonsters602, kTalkedToProfessorFly602, kTookTeaBag602, kUsedBraceletWithProfessorFly602,
	kUsedChipExtractorWithProfessorFly602, kUsedRobotHeadWithProfessorFly602, kUsedSteamGunWithImmaterialMan602,
	kVisitedRoom602, kFilledTeaBag603, kSeenBarrel603, kSeenBridge603, kSeenExit603, kTookRobotHead603, kUsedBarrel603,
	kUsedPipeWithBarrel603, kUsedThingsWithBarrel603, kVisitedRoom603, kWentToBridge603, kWentToExit603, kAsked604_92_0,
	kAsked604_92_2, kAsked604_92_5, kAsked604_92_13, kAsked604_92_20, kConvincedFitz604, kKnockedOnDoor604, kMetFitz604,
	kPressesButtons604, kSeenDoor604, kSeenDoor604_3, kSeenDoor604_4, kSeenHiddenElevator604, kSeenLockedDoor604,
	kSeenPoster604, kSeenZombie604, kTookSteamGun604, kUsedHiddenElevator604, kUsedNoteWithHiddenElevator604,
	kUsedOfficeDoor604, kUsedPoster604, kUsedRoboticBatWithDoor604, kUsedRoboticBatWithHiddenElevator604,
	kUsedTeaBagWithDoor604, kUsedZombie604, kVisitedRoom604, kWentToOffice604, kWentToStudio604, kAsked605_92_10,
	kAsked605_92_15, kAsked605_92_20, kAsked605_92_21, kAsked605_92_22, kAsked605_92_30, kTookPipe605, kVisitedRoom605,
	kAsked607_92_0, kAsked607_92_20, kAsked607_92_40, kAsked607_92_50, kAsked607_92_60, kSeenChair607, kSeenEvaMorte607,
	kSeenGrimReaper607, kSeenJacket607, kTalkedToGrimReaper607, kTookBigThing607, kTookNote607, kUsedJacket607, kVisitedRoom607,
	kSeenEvaMorte608, kSeenGrimReaper608, kSeenLiz608, kTalkedToEvaMorte608, kTalkedToGrimReaper608, kTalkedToLiz608,
	kVisitedRoom608,
	// Chapter 5. The number is the one of the room.
	kExaminedCactusButton500, kExaminedCourage500, kExaminedDanceCard500, kExaminedFirstButton500, kExaminedHelmet500,
	kExaminedHipFlask500, kExaminedJuicer500, kExaminedNotebook500, kExaminedSecondButton500, kExaminedSewingKit500,
	kExaminedTeddyBear500, kExaminedThirdButton500, kUsedCactusButton500, kUsedJuicer500, kUsedPaint500, kFloor501, kFloor501_2,
	kFloor501_3, kHole501, kHole501_2, kHole501_3, kSewnButtons501, kTriedButtons501, kUsedButtonWithFloor501, kUsedHole501,
	kVisitedRoom501, kAsked502_92_11, kAsked502_92_20, kAsked502_92_22, kLeftSpencer502, kSeenBathtub502, kSeenBogeyman502,
	kSeenBrokenFaucet502, kSeenFaucet502, kSeenFaucet502_2, kSeenMobile502, kSeenSafe502, kTalkedToSpencer502, kTookHelmet502,
	kTookShowerhead502, kUsedBathtub502, kUsedBogeyman502, kUsedBrokenFaucet502, kUsedFaucet502, kUsedFaucet502_3,
	kUsedItemWithBathtub502, kUsedMobile502, kUsedSafe502, kUsedShowerheadWithSafe502, kWateredCardTree502, kFoundCardTree503,
	kSeenCardTree503, kSeenCardTree503_2, kSeenCardTree503_3, kSeenExtinguisher503, kSeenMouth503, kSeenParakeets503,
	kSeenShowerhead503, kSeenThickTree503, kTookDanceCard503, kUsedCardTree503, kUsedExtinguisher503,
	kUsedJuicerWithFireExtinguisher503, kUsedJuicerWithMouth503, kUsedParakeets503, kUsedShowerheadWithCardTree503,
	kVisitedRoom503, kWentToMouth503, kAsked504_92_10, kOrchestraPiece504, kSeenArmando504, kSeenBar504, kSeenClock504,
	kSeenIceBucket504, kSeenOrchestra504, kSeenOrchestra504_2, kSeenOrchestra504_3, kSeenPriceList504, kSeenSilentOrchestra504,
	kSeenTunedOrchestra504, kShownDanceCard504, kTalkedToArmando504, kTalkedToOrchestra504, kTookHipFlask504, kTookJuicer504,
	kTookTeddyBear504, kTunedOrchestra504, kUsedBar504, kUsedClock504, kUsedIceBucket504, kUsedItemWithBar504,
	kUsedPriceList504, kVisitedRoom504, kVisitedRoom504_3, kAsked505_92_0, kAsked505_92_3, kAsked505_92_10, kAsked505_92_14,
	kAsked505_92_21, kAsked505_92_22, kAsked505_92_23, kAsked505_94_20, kAsked505_94_22, kGaveHipFlask505, kPaintings505,
	kSeenBeginning505, kSeenBigThing505, kSeenCanvas505, kSeenCharisma505, kSeenDresser505, kSeenHay505, kSeenLiberatedWoman505,
	kSeenLizVsBear505, kSeenQueenie505, kSeenShelf505, kSeenWindow505, kTalkedToQueenie505, kTookSewingKit505,
	kUsedCactusButtonWithQueenie505, kUsedCanvas505, kUsedDresser505, kUsedHay505, kUsedHelmetWithQueenie505,
	kUsedItemWithDresser505, kUsedNotebookWithQueenie505, kUsedPaintWithQueenie505, kUsedPaintings505,
	kUsedSewingKitWithCanvas505, kUsedShelf505, kUsedTeddyBearWithQueenie505, kUsedWindow505, kVisitedRoom505, kFoundWish506,
	kBox507, kBox507_2, kBox507_3, kBox507_4, kBox507_5, kBox507_6, kBox507_7, kBox507_8, kBox507_9, kBox507_10, kBox507_11,
	kBox507_12, kBox507_13, kBox507_14, kBox507_15, kBox507_16, kBox507_17, kBox507_18, kBox507_19, kBox507_20, kBox507_21,
	kBox507_22, kBox507_23, kBox507_24, kBox507_25, kBox507_26, kExplainedBoxes507, kSeenCactus507, kSeenMe507, kSeenTable507,
	kTalkedToMe507, kTookCactusButton507, kTookNotebook507, kUsedBoxes507, kUsedCactus507, kUsedItemWithMe507,
	kUsedItemWithTable507, kUsedTable507, kVisitedRoom507, kMusicStarts508, kOffBeatInstruments508, kPlayedInstrument508,
	kVisitedRoom508, kWrongInstruments508, kExaminedApple510, kExaminedBracelet510, kExaminedClamp510, kExaminedCrank510,
	kExaminedJacket510, kExaminedKnife510, kExaminedMagnet510, kExaminedParachute510, kExaminedPieceOfApron510,
	kExaminedTickets510, kExaminedTomTom510, kMagnetizedApple510, kUsedClamp510, kUsedDollWithPieceOfApron510, kUsedKnife510,
	kUsedMagnet510, kUsedParachute510, kVisitedRoom511, kVisitedRoom512, kFeltNothing514, kSeenCar514, kSeenDrZelssius514,
	kSeenDrZelssius514_2, kSeenGramophone514, kSeenLoudspeaker514, kTalkedToDrZelssius514, kTookParachute514,
	kTookPieceOfApron514, kUsedCrankWithDrZelssius514, kUsedGramophone514, kUsedKnifeWithGramophone514, kUsedLoudspeaker514,
	kUsedMagnetWithGramophone514, kVisitedRoom514, kAsked515_92_0, kAsked515_92_1, kAsked515_92_2, kAsked515_92_3,
	kAsked515_92_4, kAsked515_92_13, kAsked515_92_14, kAsked515_92_15, kAsked515_92_16, kAsked515_92_20, kAsked515_92_21,
	kAsked515_92_22, kSeenAnneMarie515, kSeenCoatRack515, kSeenCrank515, kSeenDiploma515, kSeenDiploma515_2, kSeenLosAngeles515,
	kSeenRitual515, kSeenTomTom515, kSnailHeight515, kSnailRises515, kTalkedToAnneMarie515, kTookCrank515, kTookDoll515,
	kTookJacket515, kUsedItemWithLosAngeles515, kUsedRitual515, kUsedTicketsWithAnneMarie515, kUsedTomTomWithAnneMarie515,
	kVisitedRoom515, kWentToElevator515, kWentToLosAngeles515, kAsked516_92_0, kAsked516_92_2, kAsked516_92_4, kAsked516_92_5,
	kAsked516_92_11, kAsked516_92_20, kAsked516_92_50, kAsked516_94_0, kSeenDan516, kSeenMenhir516, kSeenTree516,
	kTalkedToDan516, kTookSheetMusic516, kTookTomTom516, kUsedMenhir516, kUsedTomTomWithDan516, kUsedTree516, kVisitedRoom516,
	kAsked517_92_0, kAsked517_92_3, kAsked517_92_5, kAsked517_92_20, kAsked517_92_32, kAsked517_92_34, kAsked517_94_14,
	kOtherLizIsOut517, kSeenBag517, kSeenCactus517, kSeenMe517, kSeenTable517, kSeenTools517, kToldOtherLiz517,
	kToldOtherLiz517_2, kToldOtherLiz517_3, kToldOtherLiz517_4, kToldOtherLiz517_5, kToldOtherLiz517_6, kToldOtherLiz517_7,
	kTookMagnet517, kTookTickets517, kUsedAppleWithMe517, kUsedBag517, kUsedBoxes517, kUsedItemWithBag517,
	kUsedItemWithTable517, kUsedItemWithTools517, kUsedSheetMusicWithMe517, kUsedTicketsWithMe517, kUsedTomTomWithMe517,
	kVisitedRoom517, kWentToElevator517,
	kFlagCount
};

enum { kNightNoise, kPartyNoise };
enum { kNightMusic, kPartyMusic, kOldRecord, kNewRecord, kThemeMusic, kSceneMusic };
// In chapter 2 the ship and the storeroom have a music of their own. The one of a movie can go on after it.
enum { kDayMusic, kShipMusic, kStoreroomMusic, kMovieMusic = 7 };
// In the temple of chapter 3 the characters have their own music, and another one is for the embraces.
enum { kTempleMusic, kCharacterMusic, kLoveMusic, kShellGameMusic = 6 };
// In the dream of chapter 5 each place has its own music, and a moment of the story can have another one. The instruments
// of the orchestra take the first channels, one each.
enum { kMomentMusic, kOrchestraMusic, kPaintingMusic, kCrocodileMusic, kStudioMusic = 5, kJungleMusic, kFilmSetMusic, kNoMusic = 255 };
// In chapter 4 some rooms have their own music, and the robot is the theme. When Liz whistles one hears her in the music.
enum { kZeppelinMusic, kTrophyRoomMusic, kBoxMusic, kStaircaseMusic = 5, kArmchairMusic, kWhistleMusic, kLastMusic };
// Chapter 6 has a music for the laboratory and its caves, and one for the studios above them. Dan has one for his great
// moments, and one for his thoughts.
enum { kLaboratoryMusic, kCorridorMusic, kGreatMomentMusic, kThoughtMusic };
// The doors of the elevator are the last actor of the rooms of the dream. Liz can go in when they are half open.
enum { kElevator = 7 };
enum ElevatorState { kElevatorOpens, kElevatorIsHalfOpen, kElevatorIsOpen, kElevatorCloses, kElevatorIsClosed };

class NextBigThingEngine;
struct RoomInfo;

// Room descriptors share immutable scene handlers. The engine owns the runtime state.
class NextBigThingScene {
protected:
	~NextBigThingScene() = default;

public:
	// Some rooms change with the story, or are not like the other ones: their picture, their maps, where one can walk.
	virtual void adjustRoom(const NextBigThingEngine &vm, RoomInfo &room) const {}
	// The characters and the hotspots of the room. A saved game that starts here runs only init.
	virtual void init(NextBigThingEngine &vm) const {}
	// The player comes in from the place of the entrance, unless the way in is a part of the story.
	virtual void enter(NextBigThingEngine &vm, uint way, bool atOnce) const;

	virtual void advance(NextBigThingEngine &vm) const {}
	// A dialogue goes on when everybody is in a place where one can talk.
	virtual bool areActorsStill(const NextBigThingEngine &vm) const { return true; }
	virtual void runDialogueEvent(NextBigThingEngine &vm, byte event) const {}
	// A close-up shows who says a line.
	virtual void showSpeaker(NextBigThingEngine &vm, uint row, uint variant) const {}

	virtual void draw(NextBigThingEngine &vm) const;
	// 0 in front of all that a scene draws, 1 behind it. In some rooms the player can be behind something more.
	virtual uint isBehind(const NextBigThingEngine &vm, Common::Point position, byte zone) const { return 0; }
	// Some of the things in front of the player hide it only when it is behind them.
	virtual bool isCovered(byte cover, Common::Point position, byte zone) const { return true; }
	// Something else can move together with the player, behind it or in front.
	virtual bool isCompanionInFront() const { return false; }

	// It is false where a click on the floor does nothing.
	virtual bool adjustWalkTarget(const NextBigThingEngine &vm, Common::Point &target) const { return true; }
	virtual void performAction(NextBigThingEngine &vm, byte spot, Verb verb, byte item) const {}
	// A click can end what the characters are doing. It is true when nothing more has to come from that click.
	virtual bool interrupt(NextBigThingEngine &vm) const { return false; }
	// Nobody can save a game where the player goes only for a talk, or where the instruments start again every time.
	virtual bool canSave() const { return true; }

	// The noises and the music that are only of this place, when the player comes in and then every quarter of a second.
	virtual void startRoomSound(NextBigThingEngine &vm) const {}
	virtual void advanceRoomSound(NextBigThingEngine &vm, uint elapsed) const {}
	// In the dream each place has a channel for its music. There is no piece on it until the story gets there.
	virtual uint musicChannel() const { return kNoMusic; }
	virtual uint musicPiece(const NextBigThingEngine &vm) const { return 0; }
	// Its elevator closes when Liz is inside.
	virtual bool isInElevator(Common::Point place) const { return false; }
};

// The player comes into the room from a point, in the middle of a step, and walks to another one.
struct Entrance {
	byte way;
	int16 fromX, fromY;
	byte fromFacing, frame;
	int16 x, y;
	byte facing;
};

// Where an exit goes when it is always open. The scenes open the other ones.
struct Exit {
	byte spot;
	uint16 room;
	byte way;
};

// What the program of the original knows of a room. The rest is in RESOURCE.TAB.
struct Room {
	SceneId id;
	// The pictures of the player, for more or less light. It is negative where there is no player.
	int8 sprites;
	// Where a click can take the player. A side that is 0 is the one of the room.
	struct {
		uint16 left, top, right, bottom;
	} floor;
	// The chunks with what hides the player.
	byte covers[4];
	const Entrance *entrances;
	uint entranceCount;
	const Exit *exits;
	uint exitCount;
	const NextBigThingScene &scene;
};

extern const Room kScene101, kScene102, kScene103, kScene104, kScene105, kScene106, kScene107, kScene108, kScene110;
extern const Room kScene201, kScene202, kScene203, kScene204, kScene206, kScene208;
extern const Room kScene301, kScene302, kScene303, kScene304, kScene305, kScene309, kScene310;
extern const Room kScene401, kScene402, kScene404, kScene405, kScene406, kScene421;
extern const Room kScene501, kScene502, kScene503, kScene504, kScene505, kScene506, kScene507, kScene508, kScene511;
extern const Room kScene512, kScene514, kScene515, kScene516, kScene517;
extern const Room kScene601, kScene602, kScene603, kScene604, kScene605, kScene607, kScene608;

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
