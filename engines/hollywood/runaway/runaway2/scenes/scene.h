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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_SCENES_SCENE_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_SCENES_SCENE_H

#include "common/rect.h"
#include "common/ustr.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/runaway1/graphics.h"

namespace Hollywood {

struct RunawayWalkWaypoint;

namespace Runaway2 {

enum SceneId {
	kJungle = 1050, kCockpit = 1080, kBridge = 1090, kPlane = 1100, kQuicksand = 1110,
	kSimonsHouse = 2010, kRiver = 2030, kTower = 2040, kTowerRoof = 2049, kTowerCabin = 2050,
	kShelter = 2060, kOutside = 2070, kLookout = 2080, kLake = 2090, kGhostTown = 2200,
	kColonel = 3010, kHighway = 3020, kBeachBar = 3030, kMonkShack = 3040, kSurferCove = 3050,
	kKnifeTalk = 3060, kKaiTalk = 3065, kBeachHummer = 3090, kBronco = 3100, kPhotoStand = 3110,
	kBasement = 3120, kMotorboat = 3130, kBasementDoors = 3140, kBeach = 3150, kIslandMap = 3160,
	kBreakers = 3170, kRitualHut = 3180, kMilitaryCamp = 3190, kGraves = 3200, kKoala = 3210,
	kFlashback = 4060, kSeaLock = 4080, kWheelhouse = 4090, kWorkshop = 4100, kDeck = 4110,
	kHallway = 4120, kStairwell = 4130, kTank = 4140, kInterview = 4150, kDive = 4160, kLaunch = 4170,
	kCabin = 5010, kBalcony = 5020, kPassage = 5030, kOffice = 5040, kTreasure = 5050, kGlobe = 5070,
	kColiseum = 7010, kTemple = 7020, kHummers = 7030, kOConnor = 7039, kStatueHead = 7040,
	kCrypt = 7050, kBallRoom = 7060, kStatueMouth = 7070, kOpening = 7080, kArrival = 7100,
	kMonitor = 7110, kCove = 7120, kEscape = 7130
};

// Inventory numbers are local to each chapter.
enum Item {
	kNoItem = 0,
	kAmber = 1, kLicense, kBag, kKey, kWhiskey, kWater, kSnowshoes, kPuppy, kGlass, kSpray,
	kBinoculars, kGoggles, kBranch, kMonkey, kHairClip, kSlingshot, kTool, kMagnifier, kStrap,

	kLittleDemon = 1, kMetalDetector, kSteelCable, kPhotoToken, kChalkboard, kPignonPhoto, kAolani, kBeerBottle,
	kRope, kSouvenir, kBogusLeg, kToolBox, kButter, kCigarHolder, kChalk, kCoordinates, kGPS, kTalc,
	kSpellBook, kTurtleShell, kDoctoredPhoto,

	kPhone = 1, kWallet, kSalmon, kClaw, kStick, kChainsaw, kGasTank, kMooseHead, kAntlers,
	kLeaf, kChopsticks, kSparkPlug, kBambooMat, kBottle, kKnife, kOilCan, kWhistle, kFirewood, kPlasticTube, kBleach,

	kHelmet = 1, kCaseKey, kBroom, kBroomPiece, kTies, kTube, kTubes, kHose, kSand,
	kJugs, kHourglass, kTrident, kWatchFork, kSketchPad, kArticle, kMagnets, kSaw, kMarker,

	kGrog = 1, kSeeds, kNail, kPaperweight, kLetterOpener, kCertificate, kBoard, kIdol,
	kDemonDog, kDragonTongue, kVoucher, kFunnel, kSoap,

	kCatalyzingGlove = 1, kCard, kNeuralizer, kSunglasses, kMarbles, kEnvelope, kRing, kSocketCam, kDuctTape,
	kAmoebaChart, kWalkieTalkie, kWhip, kStenchazol, kWorkGlove, kAdelina, kStrongBag, kProbes
};

enum Flag {
	// Chapter 4 and the demo
	kMetJoshua, kMetWazowski, kNeedDisguise, kCutHead, kHeadCut, kHeadBleached,
	kGaveDisguise, kWazowskiAway, kSwitchedBottles, kBearGone, kMadeHole, kClawOnStick,
	kSawStick, kTookStick, kTookKnife, kTookOil, kTookSaw, kTookBleach, kTookBottle,
	kSawBleach, kSawClaw, kTookClaw, kExaminedKit, kKnowsBearScent, kVisitedRiver, kLeftShelter,
	kLookedBucket, kLookedBooks, kTriedFishing, kDinnerInvitation, kExaminedKitAgain,
	kVisitedTower, kEnteredTower, kVisitedRoof, kLookedLadder, kSawTower, kReadTowerSign, kSawGuitar,
	kPlayedGuitar, kTriedSlide, kMetArchibald, kAskedSushiRecipe, kAgreedPrice, kOrderedSushi,
	kDeliveredSalmon, kDeliveredLeaf, kDeliveredSticks, kDeliveredMat, kAteSushi,
	kSawLamp, kTriedLamp, kSawAnemometer, kCheckedBarrel, kTookTube, kSawBoots, kReadBook, kCheckedTrunk,
	kSawBottles, kLookedAtSaw, kSawFuel, kFuelMix, kCheckedMix, kFueledSaw, kCheckedSaw, kTriedSaw, kSawEngine,
	kHoodOpen, kTriedHood, kTookGasTank, kTookPlug, kFixedTruck, kTriedTruck, kCheckedWire, kTriedWinch,
	kTriedMoose, kTriedGas, kCheckedMat, kSawLeaf, kTookLeaf, kCheckedCupboard,
	kJoshuaTalks, kAskedGuitar, kAskedStick, kAskedArchibald, kAskedLocation, kAskedMusic,
	kAskedBears, kSeenLake, kTalkedAtLake, kTriedLakeStick,
	kSawLog, kSawBear, kTriedLog, kSawIceHole, kCaughtSalmon,
	kTriedLakeAntlers, kTriedScaringBear, kTriedAntlers, kSawCupboardBottle,
	kSawCabinWood, kTriedBoots, kTriedBook, kSawKettle, kTriedKettle, kTriedHeater, kTriedWoodOnBoots,
	kSawMoose, kSawTruckDoor, kSawLakePath, kSawTrees, kTriedWinchAntlers, kNeedTube, kProppedHood,
	kExaminedClaws, kTriedClaws, kLeftLookout, kCheckedIngredients,

	// Chapter 1
	kSearchedBag, kTriedKey, kWeldedKey, kTriedWeld, kFiledKey, kExtendedHandle,
	kCutBranch, kCutStrap, kFilledWater, kPuppyWater, kPuppyWhiskey, kSawValve, kUsedWhiskey,
	kEnteredPlane, kSawDoor, kSawCockpit, kUnlocked, kTookSnowshoes, kSawBoxes, kSearchedBoxes,
	kTookGlass, kSawClip, kTookClip, kSawTail, kReadBeforeShoes,
	kEnteredCockpit, kOpenedGloveBox, kGloveOpen, kTookWhiskey, kTookBinoculars, kTriedControls,
	kTriedRadio, kTriedSwitches, kTookMagnifier, kSawGloveBox, kLeverPulls, kLeverOpen, kLeverFixed,
	kLeverSlips, kClosedLever,
	kEnteredJungle, kTriedLeftPath, kTookRightPath, kSearchedHatch, kSawBag, kNeedHandle, kPlacedLens,
	kEnteredQuicksand, kSlipped, kSprayed, kAttacked, kAttackedAgain, kCrossed, kUpperLevel,
	kSawGoggles, kTookGoggles, kSawLedge, kUsedPuppy, kTriedWater, kCaughtMonkey, kJumped,
	kEnteredBridge, kReadSign,

	// Chapter 6
	kFullGrog, kSignedCertificate, kFiveSeeds, kTwoNails, kCleanDog,
	kSawBalcony, kFree, kLeftCabin, kTookGrog, kTookWeight, kTookOpener, kDrawersOpen, kOpenedDrawers,
	kReadPapers, kTookCertificate, kFedParrot, kTriedGlobe, kSawSwords, kLookedCloser, kTriedSwords,
	kSawMaps, kMetCamille, kFlask, kMetParrot, kFoundNail, kLoadedDragon, kSawSword, kSawVase,
	kSpat, kMetGuard, kRemovedNail, kSawShackles, kAskedCamille, kAskedParrot, kCamilleStory,
	kAskedShip, kAskedCrew, kAskedBeacon, kParrotPrompts, kDoorOpen, kGlobeAngle, kGuessedCode, kWrongTurn,
	kVisitedBalcony, kSawWindow, kSill, kPiratesGone, kSawDinghy, kSeedPile, kTriedSill, kSawSea,
	kSawPirates, kTriedJump, kGuardGone, kNeedSoap, kSawStairs, kTriedStairs, kTrap, kSawCask,
	kSoapyWater, kWeightInPassage, kTriedBoard, kWedgedTrap, kGuardReply,
	kMetHound, kSawNotice, kAskedGrog, kPassedTests, kShowedDog, kGaveIdol, kPassedQuiz,
	kHeardRules, kHoundGreeting, kAskedDuties, kAskedTests, kHoundTune, kHoundRefrain,
	kPassedFirstQuestion, kPassedSecondQuestion, kPassedThirdQuestion, kSawCabinet, kSearchedCabinet,
	kReadNotice, kNeedCertificate,
	kVisitedHold, kTookIdol, kGallery, kSawFunnel, kLootedHold, kPortraits,
	kGlobeStep,

	// Chapter 5
	kJoinedTubes, kJugContents, kUsedTies, kTriedPassword,
	kMetDean, kAskedArticle, kGotArticle, kDeanGreeting, kAskedGrassick, kAskedAdventure, kAskedLunch,
	kSawBox, kSawExtinguisher, kSawMonitor, kSawFins, kSawCapsule,
	kMetSushi, kAskedDean, kPassword, kAskedJoshua, kAskedRutger, kAskedFriends,
	kAskedCrewSize, kSawCommandPost, kCleaning, kNeedMagnets, kAskedDivas,
	kMetSaturn, kTookMarker, kAskedHelmet, kAskedSub, kDivePlan, kFirstMessage, kSecondMessage,
	kSawMug, kAskedPad, kTookPad, kSawStatue, kTookTrident, kMagnetRequest, kTookMagnets, kSawDevice,
	kMetRutger, kTookHelmet, kAskedBet, kRequestedHelmet,
	kFirstReply, kSecondReply, kCalledNames, kSawBroom, kTookBroom, kTookSand,
	kSawFridge, kSawBong, kSawHelmet, kTriedHelmet, kDeckDoor, kReturnedFromTank,
	kUsedLift, kOpenedHallDoor, kSawSuit, kSuitVerb, kSawPainting,
	kMetCamilleOnYacht, kCamilleAway, kSawCase, kSawHose, kAskedPaper, kOfferedWine, kTookWine, kTankDoor, kHallDoor,
	kEnteredTank, kUpperWalkway, kSawStairsDown, kTestedDoor, kBlockedDoor, kSawHatches, kHatchesOpen,
	kLockedIn, kCalledIntercom, kTankDrained, kSawToolbox, kTookTool, kTriedLadder, kOpenedTankDoor,
	kSawJoshuaAtLift, kSawJoshuaAtDoor, kHeardBanging, kHeardJoshua,
	kTriedDeckEdge, kCheckedDeckHatch, kAskedMagnets, kExplainedLock, kStairsRemarks, kTriedPassing,
	kExaminedValve, kUsedTubes, kUsedHydrant, kThankedCamille, kTriedCapsule,

	// Chapter 3
	kUpperPlatform, kWarnedUpstairs, kCameraLoop, kTriedAdjacentRoom, kSawTempleLadder,
	kClimbedLadder, kSawSurveillance, kTriedSurveillance, kOpenedBriefcase, kTriedBriefcase, kSawChair, kSatInChair,
	kSawComputer, kUsedComputer, kSawTable, kTookBag, kTookCamera, kTookTape, kSawMat, kSawBucket, kTriedBucket,
	kSawPlatform, kLookedControls, kTriedPlatform, kUnlockedPlatform, kPlannedLoop,
	kMetOConnor, kChallenged, kErasedMemory, kTriedWhip, kWarnedOnce, kAskedCIA, kSawHummers, kSearchedCrates,
	kOpenedEnvelope, kExaminedNeuralizer, kOpenedStenchazol, kExaminedProbes,
	kVisitedCrypt, kMetSoldiers, kSawGod, kTriedGod, kReadSymbols, kDroveOffSoldiers,
	kVisitedBallRoom, kCubeOpen, kPlacedMarbles, kTriedGlove, kUsedCard, kTriedSlot, kTriedBall, kTriedBareBall,
	kLiftedBall, kUsedBall, kTriedCamp, kTriedCage, kTriedPointA, kTriedPointB,
	kCoveVisits, kOperationDone, kCoveQuestion, kCoveReplies, kAskedDemon, kGotProbes,
	kVisitedHead, kOverheardTarantula, kRaisedCatwalk, kReturnedFromHead, kSawHeadRoom, kTriedHeadRoom, kTriedEye, kSawNose,
	kSawCrown, kTriedCrown, kSawEar, kClimbEarring, kNeedRadio,
	kEnteredMouth, kVisitedGallery, kCaughtSpider, kLiftedHat, kTriedHat, kTriedSpider, kSawWhip, kTookWhip,
	kSawLeatherBag, kTookStenchazol, kTriedBoulder, kSawArm, kVisitedOpening, kSawOpening, kNeedDistraction,
	kVisitedColiseum, kSwappedSpider, kTriedColiseum, kCallSoldier, kTookRadio, kSawCrate, kTriedCrate,
	kLookAtSpiders, kTriedOpening,

	// Additional chapter 4 interactions
	kLookedShelterDoor, kLookedShelter, kTriedBottleOnSaw, kTriedBottleOnFueledSaw,
	kTriedBleachOnSaw, kTriedKnifeOnSaw, kTriedPlugOnSaw, kChapterFourReplies,

	// Additional chapter 5 interactions
	kTriedPainting, kSawBelt, kSawDeanAtWork, kTearSign, kTankVerb, kDrainedTankVerb, kDetectorVerb,
	kSawTank, kSawDiveTank, kForcedDoors, kSaidByeToSushi, kRutgerFollowUp, kRutgerGoodbye,

	// Additional chapter 6 interactions
	kTriedSword, kTriedShackles, kOfferedOpener, kWarnedCamille, kSawGuard, kLeftCabinAfterGuard,
	kTriedSign, kTriedCabinetSign,

	// Restored chapter 5 interaction
	kExplainedHose,

	// Repeat conversations in chapters 5 and 6
	kAskedDeanAboutDive, kAskedDeanAboutJoshua, kSaidByeToDean, kAskedSushiAboutShow, kAskedSaturnAboutJoshua,
	kStartedPirateQuiz, kAskedGrogRules,

	// Chapter 2
	kMetColonel, kAskedGina, kVisitedCamp, kReadNotebook, kWroteOrders, kCampEvents,
	kSawPoles, kQuestionedSoldier, kSawHighway, kVisitedBeach, kSawBeachCar, kBeachEvents, kSawBasement,
	kUsedWestHighway, kUsedEastHighway, kLeftBeachByHighway,
	kMetLokelani, kAolaniDialogue, kAskedSurfers, kAskedAboutKai, kLostAolani, kRetrievedAolani,
	kAskedAboutMonk, kAskedAboutCharlie, kAskedAboutBrian, kAskedAboutMikhail,
	kHeardMakeup, kAskedAboutFilms, kAskedAboutSoftware,
	kTookChalkboard, kSawAshtray, kSawMonk, kMetMonk, kMonkChalkboard, kOutOfChalk, kGaveChalk,
	kIdentifiedMonk, kSawCable, kTriedCable, kTookCable, kVisitedSurfers, kMetKnife, kMetKai,
	kAskedKai, kAskedKnife, kAskedMotorboat, kAskedHut, kSawMotorboat, kSawPlasticBottle,
	kSawRope, kTookRope, kTookTalc, kDugTurtle, kSawSandTurtle, kHeardAboutLeg, kAskedAboutGrandpa, kTriedHammock,
	kMetBeachSoldier, kKnowsLumberjack, kAskedPignon, kSawPignon, kGaveRope, kSoldierInTree,
	kSawPalm, kReadManual, kAskedGPS, kKnowsChalk, kChalkMould,
	kVisitedBronco, kTrapInspection, kAskedBronco, kHeardBroncoTrick, kKnowsTrap, kJoshuaHelping, kGaveTools, kGaveButter,
	kBroncoFixed, kKnifeRiding, kWaitingForPower, kProvedIdentity, kDroppedButter, kSawButter, kSawBronco,
	kVisitedStand, kSawPanel, kKnowsToken, kTestedPlatform, kBehindPanel, kDemonOnStand, kSawPhotographer,
	kSawUnlitStand, kGotToken, kTriedToken, kSawCoinSlot, kTriedBeerQuiz,
	kVisitedBasement, kLampOn, kUsedBasementLamp, kSawBreaker, kTriedBigBottle, kTriedBoards,
	kSawStore, kTookDetector, kSawBarrels, kSawBoards,
	kVisitedBoat, kSawToolBox, kTookToolBox, kSawOpenSea,
	kSearchedBin, kSawDoors, kCableOnBoard, kPulledCable, kBrokeBoard, kBasementOpen,
	kSeenBreakers, kBreakerSwitches, kBreakerWarnings, kSawFuses,
	kAskedMakeover, kGavePhoto, kOrderedSearch, kVisitedGraves,
	kVisitedKoala, kConsole, kSawToys, kSawManatee, kLeavingKoala, kTriedLeg,
	kVisitedHut, kKaiInHut, kSawFigure, kTriedFigure, kMetFigure, kSawShells, kTookShell,
	kSawStones, kSawDressingTable, kUsedDressingTable, kAskedGrimarium, kHeardAboutBurial,
	kAskedGrave, kAskedBook, kSawGravePath, kSawGraves, kTriedGraves, kFoundGrave, kDugGrave, kTriedJungle,
	kTrippedBreakers,

	kFlagCount
};

enum BeachEvent {
	kTriedVisitorCenter = 1, kTriedKahuna = 2, kLookedAtKahuna = 4, kLookedAtVisitorCenter = 8,
	kAskedAboutAlarms = 16, kTriedHydroplane = 32, kTriedSwordfish = 64
};

enum Breaker {
	kBroncoPower = 1, kBarPower = 2, kRestaurantPower = 4, kMainPower = 8,
	kPhotoPower = 16, kHousePower = 32, kShopPower = 64
};

bool breakersOverloaded(byte switches);

struct Hotspot {
	const char *name;
	Common::Point approach, lookAt;
	uint16 look, use;
	int8 approachLook, approachUse;
	byte primaryVerb, secondaryVerb;
	const char *useCaption;
	bool usingSecondary(bool alternate) const { return (primaryVerb != 1) != alternate; }
};

struct HotspotApproach {
	Common::Point target, lookAt;
	int mode;
	byte facing;
};

struct ItemAction {
	byte item, hotspot; // Item zero matches any remaining item.
	uint16 action;
	const char *caption;
};

struct Combination {
	uint action;
	const char *caption;
};

struct Response {
	uint16 action;
	byte row;
};

struct FootstepCue {
	byte bank, surface;
	int16 x, y; // A negative x follows the animation.
	uint16 frames[18];
};

struct AnimationCue {
	byte bank;
	uint16 frame;
	byte sample, variants;
};

struct Topic {
	byte page, slot, next, question, answer;
	bool available, once;
};

static const int kAnimationFrameTime = 60;

class RunawayEngine;

// Room definitions and their behavior are shared. Each game keeps its own
// mutable state in the engine, including the state restored from a save.
class RunawayScene {
protected:
	~RunawayScene() = default;

public:
	virtual uint backgroundChunk(const RunawayEngine &vm) const { return 0; }
	virtual bool loadExtraGraphics(RunawayEngine &vm) const { return true; }
	virtual bool loadMap(RunawayEngine &vm) const;

	// Restoring a saved room runs init and skips the entrance sequence.
	virtual void init(RunawayEngine &vm, bool restore) const {}
	virtual void startRoomSound(RunawayEngine &vm) const;
	virtual void enter(RunawayEngine &vm, uint entry) const = 0;
	virtual void onFlagChange(RunawayEngine &vm, Flag id) const {}

	// Only updateAmbient runs in inventory. Outside it, update runs once per
	// frame and advance runs once per room animation interval.
	virtual void updateAmbient(RunawayEngine &vm, uint elapsed) const {}
	virtual void update(RunawayEngine &vm, uint elapsed) const {}
	virtual void advance(RunawayEngine &vm) const {}
	virtual void afterCommands(RunawayEngine &vm, uint elapsed) const {}
	virtual void adjustCamera(RunawayEngine &vm) const {}
	virtual void setupActor(const RunawayEngine &vm, RunawayActor::RenderParams &params, byte light) const;
	virtual int speechPose(uint animation, uint frame) const { return -1; }
	virtual void draw(RunawayEngine &vm) const = 0;

	virtual bool readyForAnimation(RunawayEngine &vm) const { return true; }
	virtual void startAnimation(RunawayEngine &vm) const {}
	virtual uint animationFrameTime(const RunawayEngine &vm) const { return kAnimationFrameTime; }
	virtual void animationCues(RunawayEngine &vm, uint first, uint last) const {}
	virtual void reverseAnimationCues(RunawayEngine &vm, uint first, uint last) const {}
	virtual void finishAnimation(RunawayEngine &vm) const {}
	virtual bool turnToSpeak(RunawayEngine &vm) const { return true; }

	virtual int actorHeight(const RunawayEngine &vm, Common::Point p) const { return 455; }
	virtual bool canWalkInRoom(const RunawayEngine &vm) const { return true; }
	virtual bool canWalkToZone(const RunawayEngine &vm, byte zone) const { return true; }
	virtual void adjustWalkTarget(const RunawayEngine &vm, Common::Point &target) const {}
	virtual void adjustWaypoint(RunawayWalkWaypoint &point, Common::Point from, Common::Point target) const {}
	virtual void adjustApproach(const RunawayEngine &vm, byte id, uint action, HotspotApproach &walk) const {}
	virtual void faceHotspot(RunawayEngine &vm, byte id) const;

	virtual const Hotspot *hotspot(const RunawayEngine &vm, byte id) const;
	virtual Common::U32String hotspotName(const RunawayEngine &vm, byte id) const;
	virtual byte resolveHotspot(const RunawayEngine &vm, byte id) const;
	virtual bool canSkipExit(const RunawayEngine &vm, byte id) const { return false; }
	virtual Combination itemAction(const RunawayEngine &vm, byte id) const;
	virtual const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const { return nullptr; }
	virtual const char *itemCaption(const RunawayEngine &vm, byte id) const { return nullptr; }
	virtual bool performAction(RunawayEngine &vm, uint action) const { return false; }

	virtual SceneId speechRoom(const RunawayEngine &vm) const;
	virtual byte replyColor(uint row) const { return 21; }
	virtual void beginDialogue(RunawayEngine &vm, uint variant) const {}
	virtual uint topicRow(const RunawayEngine &vm, const Topic &topic) const { return 80; }
	virtual void chooseTopic(RunawayEngine &vm, const Topic &topic) const {}
	virtual void cancelDialogue(RunawayEngine &vm) const;
};

struct SceneGraphic {
	byte chunk;
	RoomGraphic::Format format;
};

struct Room {
	SceneId id;
	uint width, height, chunkCount;
	struct { int16 left, top, right, bottom; } cameraLimits;
	const Hotspot *hotspots;
	uint hotspotCount;
	const ItemAction *items;
	uint itemCount;
	const Response *responses;
	uint responseCount;
	const Topic *topics;
	uint topicCount;
	const SceneGraphic *graphics;
	uint graphicCount;
	int16 outfit; // Negative if the room does not need Brian's walk graphics.
	uint16 animationInterval; // Milliseconds per idle animation step.
	const RunawayScene &scene;
};

extern const Room kScene1050, kScene1080, kScene1090, kScene1100, kScene1110;
extern const Room kScene2010, kScene2030, kScene2040, kScene2049, kScene2050;
extern const Room kScene2060, kScene2070, kScene2080, kScene2090, kScene2200;
extern const Room kScene3010, kScene3020, kScene3030, kScene3040, kScene3050, kScene3060, kScene3065;
extern const Room kScene3090, kScene3100, kScene3110, kScene3120, kScene3130, kScene3140;
extern const Room kScene3150, kScene3160, kScene3170, kScene3180, kScene3190, kScene3200, kScene3210;
extern const Room kDemoShelter, kDemoOutside;
extern const Room kScene4060, kScene4080, kScene4090, kScene4100, kScene4110, kScene4120;
extern const Room kScene4130, kScene4140, kScene4150, kScene4160, kScene4170;
extern const Room kScene5010, kScene5020, kScene5030, kScene5040, kScene5050, kScene5070;
extern const Room kScene7010, kScene7020, kScene7030, kScene7039, kScene7040, kScene7050;
extern const Room kScene7060, kScene7070, kScene7080, kScene7100, kScene7110, kScene7120, kScene7130;
const Room *findRoom(uint entry, bool demo);

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif
