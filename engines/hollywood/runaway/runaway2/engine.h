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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_ENGINE_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_ENGINE_H

#include "common/queue.h"
#include "common/random.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/menu.h"
#include "hollywood/runaway/ui.h"
#include "hollywood/runaway/runaway2/menu.h"
#include "hollywood/hotspots.h"
#include "hollywood/runaway/runaway1/animation.h"
#include "hollywood/runaway/runaway1/font.h"
#include "hollywood/runaway/runaway1/graphics.h"
#include "hollywood/runaway/runaway1/navigation.h"
#include "hollywood/runaway/runaway2/audio.h"
#include "hollywood/runaway/runaway2/scenes/scene.h"

namespace Video {
class BinkDecoder;
}

namespace Hollywood {
namespace Runaway2 {

class RunawayEngine : public RunawayMenuEngine, private HotspotSource {
public:
	RunawayEngine(OSystem *system, Common::Language language, bool demo);
	Common::Error run() override;
	bool copySaveThumbnail(Graphics::Surface &thumbnail) override;
	bool hasFeature(EngineFeature feature) const override;
	void getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) override;
	Graphics::HotspotRenderer *createHotspotRenderer() override;
	bool hideCursorForHotspots() const override { return false; }
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;

	void say(uint row, uint variant = 0);
	void reply(uint row, uint variant = 0, byte color = 0);
	void receive(Item item, uint row, uint variant, uint pose = 0);
	void returnToHallway(bool wine);
	void moveDoor(uint bank, bool opening);
	void waitForDoor();
	bool isDemo() const { return _demo; }
	bool restoredContentEnabled() const { return _restoredContent; }
	bool skippingExit() const { return _skippingExit; }
	void summonArchibald();
	void beginInventoryAction(uint sample, byte volume, uint ticks);
	void endInventoryAction();
	void panColiseum(bool up);
	void tryYachtDoor(uint chunk, uint last);
	byte yachtVerb() const { return _yachtVerb; }
	void checkDive(Item acquired = kNoItem);
	void checkPirateTests();
	bool isHoundHumming() const { return !_npcTalking && _audio.humming(); }
	void requestGrog();
	void makeChalk();
	void writeOnChalkboard(uint line, bool first = false);
	byte breakers() const;
	struct GraveActions {
		bool lever = false;
		byte heads[2] = {4, 4};
	};
	const GraveActions &graveActions() const { return _graveActions; }
	// Keep the displayed verb and Brian's reply on the same variant.
	struct TempleActions {
		byte table = 2, boxes = 1, crates = 0, symbols = 0, slot = 0;
	};
	TempleActions &templeActions() { return _templeActions; }
	struct PirateActions {
		byte chess, camille, shackles, jump, bottle, cask, dress, notice;
	};
	const PirateActions &pirateActions() const { return _pirateActions; }
	void background(uint chunk) { _commands.push({kBackground, chunk}); }
	void sayGlobal(uint row, uint variant = 0);
	void replyGlobal(uint row, uint variant, byte color) { _commands.push({kReply, row * 100 + variant * 10, color}); }
	void approach(int x, int y, byte facing, bool stop = true);
	// Allow the other actors to continue a scripted sequence while Brian walks.
	void startWalk(int x, int y, byte facing) { _commands.push({kStartWalk, facing, x, y}); }
	void waitForWalk() { _commands.push({kWaitForWalk, 0}); }
	void setPosition(int x, int y, byte facing) { _commands.push({kPosition, facing, x, y}); }
	void animate(uint chunk, uint first, uint last, bool withSpeech = false);
	void continueAnimation(uint chunk, uint first, uint last) {
		_commands.push({kContinueAnimation, chunk, (int)first, (int)last});
	}
	void lookInCockpit(uint pose);
	void callLokelani();
	void moveHead(RunawayHeadMovement::Direction direction, uint16 hold, bool withSpeech = false) {
		_commands.push({kMoveHead, (uint32)direction, hold, withSpeech});
	}
	void lookAround();
	void getIdea() { reach(kIdeaBank, 0); }
	void reach(uint action, uint trim, uint hold = 0);
	void effect(uint sample, bool waitForEnd = false);
	void music(uint track, int fadeOut, int fadeIn) { _commands.push({kMusic, track, fadeOut, fadeIn}); }
	void footstep(byte surface, int x, int y, bool duringSpeech = false) { _commands.push({kFootstep, surface, x, y, duringSpeech}); }
	void panTo(int x, int y, uint ms) { _commands.push({kPan, ms, x, y}); }
	void lockCamera(bool lock) { _commands.push({kLockCamera, lock}); }
	void delay(uint ms, bool duringSpeech = false) { _commands.push({kDelay, ms, 0, 0, duringSpeech}); }
	void fadeRoom(uint ms, bool fadeIn, bool duringSpeech = false) { _commands.push({kFadeRoom, ms, fadeIn, 0, duringSpeech}); }
	Common::Point position() const { return _position; }
	Common::Point mousePosition() const { return _mouse; }
	void changeFlag(Flag id, byte value = 1);
	void askJoshuaHowHeFeels();
	void sendWazowskiFishing();
	void setRoomTimer(uint32 duration) { _roomTimer = duration; }
	void goTo(uint entry);
	void movie(uint number);
	void converse(uint variant = 0);
	void give(Item item);
	void showItem(Item item, uint pose = 0, byte closeup = 0);
	void hideItem(bool closeInventory = true);
	void take(Item item);
	void queueTake(Item item) { _commands.push({kRemoveItem, (uint)item}); }
	bool has(Item item) const;
	byte flag(Flag id) const { return _flags[id]; }
	void setFlag(Flag id, byte value = 1) { _flags[id] = value; }
	uint randomVariant(uint count) { return _random.getRandomNumber(count - 1); }

private:
	enum CommandType { kSay, kReply, kEnter, kMovie, kDialogue, kWalk, kWalkThrough, kStartWalk, kWaitForWalk,
		kAnimate, kAnimateWithSpeech, kContinueAnimation, kMoveHead, kReach,
		kEffect, kFootstep, kDelay, kSetFlag, kShowItem, kHideItem, kRemoveItem, kPosition, kPan, kBackground, kRoomSound,
		kMusic, kMoveDoor, kWaitForDoor, kPortraitPose, kInventoryEffect, kLockCamera, kFadeRoom, kFinish };
	enum { kPortraitAnimation = 0xfe, kReachAnimation = 0xff, kIdeaBank = 7 };
	enum { kDoubleClickDelay = 500 };
	enum { kHoundColor = 32, kCamilleColor = 47, kCaptainColor = 51, kGuardColor = 52 };
	struct Command {
		CommandType type;
		uint32 value;
		int x, y;
		bool duringSpeech;
		Command(CommandType t, uint32 v, int a = 0, int b = 0, bool overlap = false) :
			type(t), value(v), x(a), y(b), duringSpeech(overlap) {}
	};
	bool loadRoom(uint entry, bool restore = false);
	void enterChapterOne(uint entry);
	void walkToChapterOneHotspot(byte id, uint action, int approach);
	void chapterOneCues(uint first, uint last);
	bool chapterTwo() const { return _room && _room->id >= kColonel && _room->id <= kKoala; }
	void enterChapterTwo(uint entry);
	void drawChapterTwo();
	void advanceChapterTwo();
	bool turnToSpeakInChapterTwo();
	bool readyForChapterTwoAnimation() const;
	void finishChapterTwoAnimation();
	void chapterTwoCues(uint first, uint last);
	void beginChapterTwoDialogue(uint page);
	void chooseChapterTwoTopic(const Topic &topic);
	void enterHighway(uint entry);
	void advanceHighway(uint elapsed);
	void advanceSoldier();
	void escortToCamp(bool firstVisit);
	void drawHighway();
	void enterMilitaryCamp(uint entry);
	void leaveMilitaryCamp();
	void drawMilitaryCamp();
	void enterColonel();
	void drawColonel();
	bool playChapterTwoMovie(uint number);
	void initBeach();
	void enterBeach(uint entry);
	void advanceBeach();
	void drawBeach();
	void enterBeachBar(uint entry);
	void advanceLokelani();
	void advanceAolani();
	void drawBeachBar();
	void enterMonkShack();
	void advanceMonk();
	void finishMonkAnimation();
	void drawMonkShack();
	void enterSurferCove(uint entry);
	void drawSurferCove();
	void enterBeachHummer(uint entry);
	void advanceBeachHummer();
	void drawBeachHummer();
	void enterBronco(uint entry);
	void drawBronco();
	void advanceBronco();
	void enterPhotoStand(uint entry);
	void drawPhotoStand();
	void enterBasement(uint entry);
	void drawBasement();
	void enterMotorboat();
	void drawMotorboat();
	void enterBasementDoors(uint entry);
	void drawBasementDoors();
	void enterBreakers();
	void advanceBreakers();
	void breakerCues(uint first, uint last);
	void drawBreakers();
	void enterRitualHut(uint entry);
	void drawRitualHut();
	void advanceKai();
	void talkToFigure(const Topic &topic);
	void enterGraves(uint entry);
	void drawGraves();
	void enterKoala();
	void koalaResponse(uint sound, uint row, uint line, bool first);
	void advanceKoala();
	void drawKoala();
	void talkToKoala(const Topic &topic);
	void talkToBeachSoldier(const Topic &topic);
	void talkToColonel(const Topic &topic);
	void talkToLokelani(const Topic &topic);
	void talkToMonk(const Topic &topic);
	void talkToSurfers(const Topic &topic);
	void returnLegToKai();
	void inspectChapterTwo(Item item);
	void combineChapterTwo(Item first, Item second);
	byte chapterTwoHotspot(byte id) const;
	const char *chapterTwoItem(byte id) const;
	const char *chapterTwoCaption(byte id, bool use) const;
	const char *chapterTwoItemCaption(byte id) const;
	void drawIslandMap();
	bool chapterThree() const { return _room && _room->id >= kColiseum && _room->id <= kEscape; }
	void enterChapterThree(uint entry);
	void drawChapterThree();
	void advanceChapterThree();
	void updateChapterThree(uint elapsed);
	void startBackgroundDialogue(uint32 id, byte color, uint count = 1, byte replyColor = 0);
	void playBackgroundLine();
	void updateBackgroundDialogue();
	void stopBackgroundDialogue();
	void talkBehindExit();
	uint32 _radioLine = 0;
	Common::U32String _backgroundText;
	int _backgroundLine = -1;
	byte _backgroundColor = 0, _backgroundReplyColor = 0;
	uint _backgroundLines = 0;
	uint32 _backgroundStart = 0;
	uint16 _guardTopics = 0;
	static uint oscillatingFrame(uint tick, uint last) {
		const uint frame = tick % (2 * last);
		return frame <= last ? frame : 2 * last - frame;
	}
	void chapterThreeCues(uint first, uint last);
	void finishChapterThreeAnimation();
	bool playChapterThreeMovie(uint number);
	void beginChapterThreeDialogue();
	void chooseChapterThreeTopic(const Topic &topic);
	void talkToOConnor(const Topic &topic);
	void chooseDestination(const Topic &topic);
	void talkAtCove(const Topic &topic);
	void leaveCove(bool cancelled);
	void inspectChapterThree(Item item);
	void combineChapterThree(Item first, Item second);
	byte chapterThreeHotspot(byte id) const;
	void walkToChapterThreeHotspot(byte id, uint action, int approach);
	const char *chapterThreeCaption(byte id, bool use) const;
	const char *chapterThreeItemCaption(byte id) const;
	const char *chapterThreeItem(byte id) const;
	uint chapterThreeFrame(byte id) const;
	void setTempleLevel(bool upper);
	bool loadWalkMap(ChunkArchive &source, uint maskChunk);
	void enterColiseum(uint entry);
	void drawColiseum();
	void advanceColiseum();
	void advanceSpiders();
	void advanceTarantula();
	void tarantulaFootsteps(uint first, uint last);
	uint coliseumFrame() const { return (_camera.y * 48 + 135) / 271; }
	void enterTemple(uint entry);
	void walkToTempleHotspot(byte id, uint action, int approach);
	void drawTemple();
	void advanceTemple();
	void checkTempleTimer(uint elapsed);
	void updateTempleCamera();
	void enterHummers(uint entry);
	void drawHummers();
	void advanceHummers();
	void startRadioReply();
	void advanceOConnor();
	void oConnorCues(uint first, uint last);
	void enterStatueHead(uint entry);
	void drawStatueHead();
	void faceStatueHotspot(byte id);
	void enterCrypt(uint entry);
	void drawCrypt();
	void enterBallRoom(uint entry);
	void drawBallRoom();
#ifdef USE_BINK
	Common::SharedPtr<Video::BinkDecoder> _gloveMovie;
	SoundChannel _gloveSound;
	const Graphics::Surface *_gloveFrame = nullptr;
#endif
	void enterStatueMouth(uint entry);
	void drawStatueMouth();
	void enterOpening(uint entry);
	void drawOpening();
	void enterArrival();
	void drawArrival();
	void enterMonitor();
	void advanceMonitor();
	void drawMonitor();
	void enterCove();
	void drawCove();
	void advanceCove();
	void enterEscape();
	void drawEscape();
	bool chapterFour() const { return _demo || (_room && _room->id >= kSimonsHouse && _room->id <= kGhostTown); }
	uint speechRoom() const;
	void enterChapterFour(uint entry);
	void walkToChapterFourHotspot(byte id, uint action, int approach);
	const char *chapterFourCaption(byte id, bool use) const;
	const char *chapterFourItemCaption(byte id) const;
	void enterSimonsHouse(uint entry);
	void drawSimonsHouse();
	void advanceHouseCamera();
	void finishDoorbell();
	void enterTower(uint entry);
	void drawTower();
	void enterTowerCabin(uint entry);
	void drawTowerCabin();
	void enterLake(uint entry);
	void drawLake();
	void advanceLake();
	void advanceLakeIdle();
	void drawGhostTown();
	void drawTruck(uint animation);
	void beginChapterFourDialogue(uint variant);
	void talkToWazowski(const Topic &topic);
	byte chapterFourAnswer(const Topic &topic);
	void chooseChapterFourTopic(const Topic &topic);
	void talkToArchibald(const Topic &topic);
	void checkSushiIngredients();
	void beginHandover();
	void handOverItem(Item item, uint frame);
	void endHandover();
	void advanceArchibald();
	void advanceTowerRoof();
	void updateTowerRoofBackground();
	void updateTowerDialogue(uint elapsed);
	void inspectChapterFour(Item item);
	void tryChainsawItem(Flag tried, uint line, uint variant = 0);
	void combineChapterFour(Item first, Item second);
	bool readyForChapterFourAnimation() const;
	void startChapterFourAnimation();
	void startFootprints(uint bank, uint interval, uint first = 0, uint last = 0);
	void drawFootprints();
	void chapterFourCues(uint first, uint last);
	bool playChapterFourMovie(uint number);
	bool chapterFive() const { return _room && _room->id >= kFlashback && _room->id < kCabin; }
	uint backgroundChunk() const;
	void enterChapterFive(uint entry);
	void drawChapterFive();
	void chapterFiveCues(uint first, uint last);
	bool turnToSpeakOnYacht();
	void advanceChapterFive();
	void updateYachtVerbs(uint elapsed);
	uint openDoorFrame() const;
	void updateYachtDoor(uint elapsed);
	uint doorFrame(uint bank) const { return _overlay == bank ? _overlayFrame : 0; }
	byte chapterFiveHotspot(byte id) const;
	const char *chapterFiveCaption(byte id, bool use) const;
	const char *chapterFiveItem(byte id) const;
	uint chapterFiveFrame(byte id) const;
	void inspectChapterFive(Item item);
	void combineChapterFive(Item first, Item second);
	void beginYachtDialogue();
	void chooseYachtTopic(const Topic &topic, bool cancelled);
	bool playYachtMovie(uint number);
	void enterSeaLock(uint entry);
	void advanceSeaLock();
	void updateFilmCrewDialogue(uint elapsed);
	uint _nextFilmLine = 0;
	void drawFilmCrew(uint anim, uint frame, uint mouth);
	void drawSeaLock();
	void talkToDean(const Topic &topic);
	void enterWheelhouse(uint entry);
	void advanceWheelhouse();
	void drawWheelhouse();
	void talkToSushi(const Topic &topic);
	void enterWorkshop(uint entry);
	void advanceSaturn();
	void drawWorkshop();
	void talkToSaturn(const Topic &topic);
	void enterDeck(uint entry);
	void hearBanging();
	void advanceRutger();
	void drawDeck();
	void talkToRutger(const Topic &topic);
	void enterHallway(uint entry);
	void advanceHallway();
	void drawHallway();
	void enterStairwell(uint entry);
	void advanceCamille();
	void leaveCamille(uint call);
	void drawStairwell();
	void talkToCamille(const Topic &topic);
	void enterTank(uint entry);
	void drawTank();
	bool chapterSix() const { return _room && _room->id >= kCabin && _room->id < kColiseum; }
	void enterChapterSix(uint entry);
	void drawChapterSix();
	void chapterSixCues(uint first, uint last);
	void enterCabin(uint entry);
	void enterBalcony(uint entry);
	void initBalconyAnimations();
	void advanceBalcony();
	void updateBalconyDialogue(uint elapsed);
	void enterPassage(uint entry);
	void enterOffice();
	void enterTreasure();
	void drawCabin();
	void advanceCabin();
	void advanceHound();
	void advanceOfficeCabinet();
	void playHoundTune();
	void drawBalcony();
	void drawPassage();
	void loadPassageMap();
	void drawSmallPassageBrian(RunawayActor::RenderParams &params);
	void expandPassage();
	void startSwordTrap();
	void advancePassage();
	void drawOffice();
	void drawTreasure();
	bool loadGlobeFrames();
	void drawGlobe();
	bool loadBackground(uint chunk);
	uint _backgroundChunk = 0;
	byte chapterSixHotspot(byte id) const;
	const char *chapterSixCaption(byte id, bool use) const;
	const char *chapterSixItemCaption(byte id) const;
	void updatePirateVerbs(uint elapsed);
	const char *chapterSixItem(byte id) const;
	uint chapterSixFrame(byte id) const;
	void inspectChapterSix(Item item);
	struct Combination {
		uint action;
		const char *caption;
	};
	Combination chapterSixCombination(Item first, Item second) const;
	void chapterSixItemResponse(uint action);
	void beginPirateDialogue();
	void choosePirateTopic(const Topic &topic);
	void talkToHound(const Topic &topic);
	void pirateCrossing(const Topic &topic);
	void talkInCabin(const Topic &topic);
	bool playPirateMovie(uint number);
	void enterPlane(uint entry);
	void enterJungle(uint entry);
	void enterCockpit(uint entry);
	void enterQuicksand(uint entry);
	void enterBridge();
	void advanceBridge(bool entering);
	void drawCockpit();
	void updateCockpit(uint elapsed);
	void cockpitCues(uint first, uint last);
	void drawJungle();
	void drawBridge();
	void drawPlane();
	void drawQuicksand();
	void setQuicksandLevel(bool upper);
	byte chapterOneHotspot(byte id) const;
	const char *chapterOneCaption(byte id, bool use) const;
	const char *chapterOneItem(byte id) const;
	uint chapterOneFrame(byte id) const;
	void inspectChapterOne(Item item);
	void combineChapterOne(Item first, Item second);
	struct ChapterData {
		char group;
		uint cursors, bag, portrait, icons, closeUp;
	};
	byte chapterNumber() const;
	const ChapterData &chapterData() const;
	bool loadUI();
	bool loadGraphics();
	void enter(uint entry);
	bool atBeach() const { return _room->id == kBeach || _room->id == kBeachBar; }
	bool actionBlocksInput() const { return _pendingAction && (!atBeach() || !_walk.active()); }
	bool canWalkInRoom() const;
	bool canWalkToZone(byte zone) const;
	void walk(Common::Point target, byte facing, bool scripted = false, bool stop = true);
	bool skipWalk();
	void click(Common::Point mouse, bool alternate);
	bool canSkipExit(byte id) const;
	void useHotspot(byte id, bool skip);
	void perform(uint action);
	void combine(Item a, Item b);
	const char *combinationCaption(Item first, Item second) const;
	void refuseItem();
	void enableQuestion(uint question, bool enabled = true);
	void setAnswer(uint question, byte answer, int nextPage = -1);
	void beginDialogue(uint variant);
	void chooseTopic(uint index);
	void runTopic(const Topic &topic, bool cancelled);
	void cancelDialogue();
	void listTopics();
	uint itemFrame(byte id) const;
	uint itemCursor(byte id) const;
	byte inventoryAt(Common::Point mouse) const;
	void update(uint32 now);
	void updateRoomAnimations(uint elapsed);
	void updateInventory();
	void advanceJoshua();
	void advanceWazowski();
	struct Footprints {
		uint bank, interval, first, last;
		uint32 start;
	};
	struct FootstepCue {
		SceneId room;
		byte bank, surface;
		int16 x, y; // A negative x follows the animation.
		uint16 frames[18];
	};
	void playFootstepCues(const FootstepCue *cues, uint count, uint first, uint last);
	struct AnimationCue {
		SceneId room;
		byte bank;
		uint16 frame;
		byte sample, variants;
	};
	void animationCues(uint first, uint last);
	void startRoomFade(uint duration, bool fadeIn);
	uint animationFrameTime() const;
	void animationFootstep(byte surface, uint bank, uint frame);
	void playAnimationCues(const AnimationCue *cues, uint count, uint first, uint last);
	void wazowskiCues(uint first, uint last);
	void drawLookout();
	void drawRiver();
	void advanceRiver();
	void advanceBear();
	bool turnToSpeak();
	void drawShelterEnding();
	void nextCommand();
	bool startLine();
	void skipSpeech();
	void advanceSpeech();
	class Cutscene;
	bool enterScene(uint entry);
	bool openMovie(Video::BinkDecoder &decoder, const Common::String &name);
	bool playMovie(uint index);
	bool playTitle(const RoomGraphic &title, bool ending);
	void skipChapterOneIntro();
	uint32 chapterOneMovieLine(uint index, uint frame) const;
	void draw();
	void drawRoom();
	void drawActor();
	void drawBrian();
	void drawInterface();
	int selectChapter();
	void showPauseMenu();
	bool menuInventoryOpen() const override { return _inventory; }
	void toggleMenuInventory() override { _inventory = !_inventory; _alternate = false; }
	bool playMenuPresentation(RunawayMenu::Command command) override;
	bool playCredits();
	bool playPreviously();
	bool skipPresentation(bool allowSkipLine = false);
	void applySettings(const RunawayMenu::Settings &settings, bool restoreDefaults) override;
	void drawSubtitle(byte color) { drawSubtitle(color, _subtitle); }
	void drawSubtitle(byte color, const Common::U32String &text);
	void drawGraphic(uint chunk, uint frame = 0, int offsetX = 0, int offsetY = 0);
	void drawTalkingPose(uint chunk, uint pose, uint mouth, bool blink);
	byte hotspotAt(Common::Point mouse) const override;
	byte hotspotRun(Common::Point mouse, int &right) const override;
	Common::U32String hotspotName(byte id) const override;
	const Hotspot *hotspot(byte id) const;
	Combination itemAction(byte id) const;
	const char *itemName(byte id) const;
	byte walkZone(Common::Point p) const;
	int actorHeight(Common::Point p) const;
	void updateCamera();
	int viewY() const;
	void updateListener();
	void updateCursor();
	Common::U32String caption(byte id) const;

	const bool _demo;
	const bool _restoredContent;
	const Room *_room = nullptr;
	uint16 _entry = 0;
	Common::Point _position, _camera, _mouse;
	bool _cameraLocked = false;
	Common::Point _panStart, _panEnd;
	uint _panDuration = 0;
	byte _facing = 1, _selected = 0, _hovered = 0;
	bool _scrollLeft = false, _scrollRight = false;
	bool _alternate = false, _inventory = false, _done = false;
	byte _shownItem = 0, _portraitFrame = 0, _portraitPose = 0;
	int _portraitDirection = 0, _zoomDirection = 0, _zoomStep = 0;
	bool _closeAfterZoom = false;
	uint32 _portraitTick = 0, _portraitRest = 0, _portraitBlink = 0, _portraitIdleStart = 0, _zoomTick = 0;
	uint _portraitIdleBank = 0;
	bool _inMovie = false, _inMenu = false, _menuRequested = false;
	bool _antialias = true;
	Common::Array<byte> _items;
	byte _flags[kFlagCount] = {};
	RunawayWalkPath _walk;
	bool _walkInBackground = false;
	uint16 _pendingAction = 0;
	byte _exitHotspot = 0;
	Common::Point _exitClick;
	uint32 _exitClickTime = 0;
	bool _skippingExit = false;
	Common::Queue<Command> _commands;
	Common::Error _error = Common::kNoError;
	int _speechIndex = -1;
	bool _npcSpeaking = false;
	byte _speechColor = 0;
	uint _reachAction = 0;
	Common::Array<byte> _reachFrames;
	uint _animation = 0, _animationFrame = 0, _animationLast = 0;
	uint _heldAnimation = 0, _heldFrame = 0;
	bool _reverseAnimation = false;
	uint32 _animationTick = 0, _roomTimer = 0, _commandDelay = 0;
	uint32 _roomFadeDuration = 0;
	bool _roomFadeIn = true;
	uint32 _speechStart = 0, _speechEnd = 0, _lastTick = 0, _roomTime = 0;
	Common::U32String _subtitle;
	bool _dialogue = false;
	byte _page = 0;
	Common::Array<Topic> _topics;
	byte _crossedPirates = 0, _crossingTime = 0;
	Common::Array<uint> _topicIndices;
	RunawayDialogueChoices _choices;
	RunawayStrings _strings;
	Common::RandomSource _random;
	RunawayAudio _audio;
	RunawayActor _actor;
	RunawayIdleHead _idleHead;
	RunawayHeadMovement _headMovement;
	RunawayIdleBody _idleBody;
	bool _bodyIdle = false;
	uint _coliseumActors[6] = {};
	struct Spider {
		uint frame;
		bool reverse;
	};
	Spider _spiders[4] = {};
	uint _bridgeFrames[4] = {};
	uint _soldierPause = 0;
	uint32 _tarantulaReply = 0;
	uint _roomAnimTick = 0, _npcFrame = 0, _npcHold = 0;
	Common::Array<Footprints> _footprints;
	uint _overlay = 0, _overlayFrame = 0, _riverFrame = 0, _splashFrame = 0;
	int _doorDirection = 0;
	int _npcDirection = 1;
	bool _npcTalking = false;
	bool _npcBlink = false, _otherNpcBlink = false;
	uint _seatedFrame = 0, _parrotFrame = 0;
	GraveActions _graveActions;
	TempleActions _templeActions;
	uint _trafficFrame[2] = {};
	byte _flagFrames[3] = {}, _gunFrames[2] = {};
	byte _feltonFrame = 0;
	bool _feltonPaused = false;
	bool _campPhoneCaption = false;
	uint _barLoops = 0;
	byte _barPhoto = 0;
	byte _turretFrame = 0;
	PirateActions _pirateActions = {};
	byte _balconyFrames[5] = {};
	byte _treasureName = 0;
	bool _offerGrog = false, _askAboutSong = false;
	byte _yachtVerb = 0;
	bool _endingCloseup = false;
	int _outfit = -1;
	RunawayFont _font;
	RunawayCursor _cursor;
	Graphics::ManagedSurface _screen, _background, _cursors, _bag;
	MenuButtons _buttons;
	TurtleMenu _menu;
	Common::Array<byte> _mask, _maps, _routes;
	Common::Array<byte> _smallPassageMask;
	mutable Common::Array<byte> _coliseumMask;
	mutable uint _coliseumMaskFrame = 0;
	byte _quicksandZones[256] = {};
	ChunkArchive _archive;
	Common::Array<RoomGraphic> _graphics;
	RoomGraphic _icons, _portrait, _portraitIdle, _itemZoom;
};

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif
