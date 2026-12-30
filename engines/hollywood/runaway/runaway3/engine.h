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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY3_ENGINE_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY3_ENGINE_H

#include "common/hashmap.h"
#include "common/random.h"
#include "hollywood/hotspots.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/runaway/menu.h"
#include "hollywood/runaway/ui.h"
#include "hollywood/runaway/runaway1/font.h"
#include "hollywood/runaway/runaway1/navigation.h"
#include "hollywood/runaway/runaway2/audio.h"
#include "hollywood/runaway/runaway3/menu.h"
#include "hollywood/runaway/runaway3/scenes/scene.h"

namespace Hollywood {
namespace Runaway3 {

class RunawayEngine : public RunawayMenuEngine, private HotspotSource {
public:
	RunawayEngine(OSystem *system, bool demo);
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	void getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) override;
	bool hotspotDirty() const override;
	Graphics::HotspotRenderer *createHotspotRenderer() override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	bool copySaveThumbnail(Graphics::Surface &thumbnail) override;

private:
	friend class RunawayScene;
	friend class Scene1010;
	friend class Scene1020;
	friend class Scene1030;
	friend class Scene1040;
	friend class Scene1050;
	friend class Scene1060;
	friend class Scene1070;
	friend class Scene1080;
	friend class Scene1090;
	friend class Scene1100;
	friend class Scene1110;
	friend class Scene1120;
	friend class Scene2010;
	friend class Scene2020;
	friend class Scene2030;
	friend class Scene2040;
	friend class Scene2050;
	friend class Scene2070;
	friend class Scene2080;
	friend class Scene2100;
	friend class Scene2110;
	friend class Scene2120;
	friend class Scene2130;
	friend class Scene2140;
	friend class Scene2150;
	friend class Scene2160;
	friend class Scene2190;
	friend class Scene2200;
	friend class Scene2990;
	friend class Scene3010;
	friend class Scene3020;
	friend class Scene3030;
	friend class Scene3060;
	friend class Scene3070;
	friend class Scene3080;
	friend class Scene3090;
	friend class Scene3100;
	friend class Scene3110;
	friend class Scene3120;
	friend class Scene3150;
	friend class Scene5010;
	friend class Scene5030;
	friend class Scene5040;
	friend class Scene6010;
	friend class Scene6020;
	friend class Scene6030;
	friend class Scene6040;
	friend class Scene6050;
	friend class Scene6060;
	friend class Scene6070;
	friend class Scene6100;
	friend class Scene6110;
	friend class Scene7010;
	friend class Scene8010;

	enum { kWidth = 1280, kHeight = 720, kFrameTime = 60, kHintDelay = 3000, kChapter2FrameTime = 80, kSaveVersion = 1 };
	static const byte kCemeteryVolume = 95;
	static const byte kTreatmentVolume = 95;
	enum { kTurnAround = 50, kHelpButton, kHotspotsButton, kInventoryButton, kAlmanacButton, kMenuButton, kSheriffButton };

	struct State {
		SceneId room = kCorridor;
		Common::Point position;
		byte facing = 3;
		byte flags[kFlagCount] = {};
		Common::Array<byte> items;
		Common::Array<byte> hospitalItems;
		Common::Array<byte> brianItems;
	};
	struct HotspotView {
		SceneId room = kEnd;
		Common::Point camera;
		bool visible = false, toolbar = false;
		uint npcFrame = 0;
		byte flags[kFlagCount] = {};
		Common::Array<byte> items;
	};
	struct Hint {
		uint32 line;
		int image;
		uint32 followUp;

		Hint(uint32 speech, int frame = -1, uint32 next = 0) : line(speech), image(frame), followUp(next) {}
	};

	bool running() const;
	void fail(const char *message);
	bool poll(bool interactive);
	uint animationFrameTime() const { return _scene->frameTime(*this); }
	void tick();
	void advanceScene(uint elapsed);
	void clearChapterState();

	void startDemo();
	bool playOpeningCredits();
	void openingCue(uint frame);
	void playEnding();
	void playCredits();
	void creditsCue(uint frame);
	void endingCue(uint movie, uint frame);
	void playCreditLine();

	const Room *findRoom(uint id) const;
	bool loadBank(SceneId id);
	bool loadRoom(const Room &room);
	bool loadWalkMap(const Room &room);
	bool loadBackground(const Room &room, uint chunk);
	void enter(SceneId id, uint entrance = kDefaultEntry);
	void enter(SceneId id, Common::Point position, byte facing, bool startAmbience = true);
	void setCameraX(int x);
	void updateCamera();
	float playerScale(Common::Point position) const;
	byte walkZone() const;
	void walkTo(int x, int y, byte facing = 0xff);
	void walkInView(Common::Point target, byte facing, uint32 speech = 0, bool freeWalk = false);
	void startWalk(const RunawayWalkMap &map, Common::Point target, byte facing);
	void stopWalk();
	void walkSegment(const RunawayWalkMap &map, Common::Point target, byte facing, uint32 speech, bool npc = false);
	void animate(uint chunk, uint first = 0, int last = -1, int companion = -1, uint32 speech = 0, bool npc = false);
	void drawRoom();
	void drawActor(bool drawCompanion = true);
	void reachForItem(bool returning);
	void playPlayerFrames(uint first, uint last);

	void doAction(byte spot, Verb verb, Common::Point position);
	uint itemFrame(byte item) const;
	uint itemLabel(byte item) const;
	void removeItem(byte item);
	bool hasItem(byte item) const;
	void take(byte item, uint32 speech);
	void refuse();
	void combine(byte item);
	void examine(byte item);

	void startChapter1(int boot);
	void playChapter1Item(byte item, uint32 speech);
	void examineChapter1(byte item);
	void combineChapter1(byte item);
	Hint chapter1Hint();
	uint cableCommand() const;
	bool lookingForSwede() const;
	bool canAskForDonation(byte spot, byte item) const;
	void cableAction(Verb verb);
	void advanceAgatha();
	void turnAgatha(bool talking);
	void drawAgatha();
	void askAboutManual(bool usingItem);
	void sayGoodbyeToAgatha();
	void describeKilgore(bool painting);
	uint chapter1Variant(Flag flag, uint count, uint repeat);
	void repeatLine(Flag flag, uint row, uint count, uint first = 0);
	int chooseTopic(Common::Array<Choice> &topics);
	uint manualQuestion() const;

	void startChapter2();
	bool useFullHospitalActions() const { return !_demo || _restoredContent; }
	Hint demoHint() const;
	Hint chapter2Hint();
	void finishChapter2();
	bool hasTakenMarker() const;
	void radiatorAction(bool look);
	void refuseWeapon();
	void refuseVacuum();
	Common::U32String hospitalInventoryCommand(byte item) const;
	void combineChapter2(byte item);
	void examineChapter2(byte item);
	void showItem(byte item, uint32 speech);

	void startChapter3(int boot);
	void enterChapter3(uint entrance);
	void finishChapter3();
	bool sheriffAvailable() const;
	void useCabinItem(byte item);
	void tryCabinWindow();
	void advanceCabinCommand(Flag tried, Flag action, byte count);
	Common::U32String cabinInventoryCommand(byte item) const;
	void bedroomItemAction(uint command);
	Hint chapter3Hint();
	void examineChapter3(byte item);
	void combineChapter3(byte item);
	void refuseDiscard();
	void refuseInsert();
	void refusePlacement();

	void startChapter4();
	void fanAction(Verb verb, byte item);
	void showHospitalHints();
	Hint chapter4Hint(uint topic);
	void showKurgan(int step);
	void checkKurgan();

	void startChapter5();
	Hint chapter5Hint();
	void combineChapter5(byte item);
	void examineChapter5(byte item);
	uint chapter5ItemFrame(byte item) const;
	void showChapter5Item(byte item, uint row, uint variant);
	void useAlleyItem(byte spot, byte item);

	void startChapter6(int boot);
	bool checkPlan();
	uint chapter6ItemFrame(byte item) const;
	void showBriefcase(uint32 speech, uint delay = 0);
	void examineChapter6(byte item);
	byte chapter6CombinationItem(byte item) const;
	void rejectChapter6Item(byte item);
	void rejectThrow();
	void rejectPlacement(bool inside);
	void combineChapter6(byte item);
	void showPlan(bool intro);
	Hint chapter6Hint();
	void showPlanHints();
	Hint planHint(uint topic);

	bool showChapterTitle(uint chapter);
	bool playChapter4Title(ChunkArchive &titles);
	void openGuide(bool hints);
	void giveHint(const Hint &hint);
	bool repeatedHint(byte step, Flag topic = kLastHint);
	bool alternateHint(byte step, Flag topic = kLastHint);
	int repeatImage(byte step, int first, int second, Flag topic = kLastHint);
	void showAlmanac();
	uint almanacPage() const;
	uint almanacEntries(uint page) const;

	bool loadPlayer(SceneId id);
	bool loadGraphic(uint index, bool patch = false);
	bool loadPlayerFrame(uint facing, uint frame);
	uint mouthFrame(bool background = false) const;
	void drawAnimation(uint chunk, uint frame, bool patch = false, int offsetX = 0);
	void advancePlayerIdle();
	void drawPlayer();

	bool loadInterface();
	void showMenu();
	bool hotspotsVisible() const;
	byte hotspotRun(Common::Point position, int &right) const override;
	byte hotspotAt(Common::Point position) const override;
	Common::U32String hotspotName(byte id) const override;
	Common::U32String command() const;
	void updateTimedCommands();
	Verb defaultVerb(byte spot) const;
	Verb nextVerb(byte spot, Verb verb) const;
	byte inventoryAt(Common::Point pos) const;
	bool menuInventoryOpen() const override { return _inventory; }
	void toggleMenuInventory() override;
	void showHotspotMarkers();
	uint cursorTile(byte spot) const;
	static uint crossCursorTile(uint frame);
	uint actionCursorTile(byte spot, Verb verb, uint frame, const Common::Point *marker = nullptr) const;
	void setCursorTile(int tile);
	void updatePointer();
	void click(bool right);
	int choose(const Common::Array<Choice> &options, bool npc = false, bool speakChoice = true, uint timeout = 0,
	           const Common::Array<Choice> &prompts = {});
	void drawInventory();
	void drawSubtitle();
	void drawCommand(const Common::U32String &text);
	void draw();

	void playFootstep();
	const char *soundBank() const;
	void playMusicCue(uint sample);
	void playEffect(uint sample);
	void updateMusic();
	void stopRoomAudio();
	void stopFightDialogue();
	void updateAmbience();
	void animationSound(uint chunk, uint frame, bool reverse) { _scene->animationSound(*this, chunk, frame, reverse); }
	bool playAnimationCue(const AnimationCue *cues, uint count, uint chunk, uint frame);
	uint32 lineId(uint row, uint variant, bool inventory = false) const;
	bool hasRestoredLines(uint32 first, uint count = 1) const;
	void inventoryLine(uint row, uint variant, bool npc = false);
	void say(uint row, uint variant, bool npc = false);
	void startAmbientSpeech(uint row, uint variant);
	void advanceAmbientSpeech(uint elapsed);
	void stopAmbientSpeech();
	void speak(uint32 id, bool npc = false);
	void finishSpeech(uint32 id = 0);

	bool waitMovie(uint ms);
	bool fadeMovie(uint duration, bool fadeIn);
	bool playMovie(const char *file, uint first = 0, uint32 speech = 0, uint hold = 48, uint last = 97,
	               uint speechDelay = 0, const Common::Array<uint32> &following = {});
	bool playMovieRange(const char *file, uint first, uint last);
	void playNarratedMovie(const char *file, uint frame, uint row, uint variant);
	void movieCue(const char *file, uint frame);

	const bool _demo;
	const bool _restoredContent;
	uint _bank = 0, _spriteBank = 0;
	Common::RandomSource _random;
	Runaway2::RunawayAudio _audio;
	SoundChannel _music, _effect, _footstep, _ambientVoice, _musicCue;
	SoundChannel _ambience[2];
	Graphics::ManagedSurface _screen, _background, _actor, _closeup, _bag, _cursors, _itemCursors;
	RunawayFont _font;
	RunawayDialogueChoices _choices;
	FateStrings _strings;
	FateMenu _menu;
	Common::Array<byte> _mask, _maps, _routes, _descriptors;
	ChunkArchive _archive, _sprites;
	Common::HashMap<uint, RoomGraphic> _frames;
	Common::HashMap<uint, RoomGraphic> _graphics;
	RoomGraphic _icons, _sheriffButton, _toolbar[6];
	State _state;
	const RunawayScene *_scene = &kScene2020.scene;
	HotspotView _hotspotView;
	RunawayWalkPath _walk;
	Common::Point _camera, _mouse;
	Common::U32String _subtitle;
	Common::Error _error = Common::kNoError;
	byte _spot = 0, _held = 0, _playerFrame = 0;
	Verb _verb = kLook;
	int _cursor = -1, _animation = -1, _companion = -1;
	uint _frame = 0, _toolbarTime = 0;
	uint _creditLine = 0, _creditTrack = 15;
	uint32 _helpStart = 0, _hintStart = 0;
	uint _helpFrame = 0;
	int _helpVisitor = -1, _hintImage = -1;
	bool _hintShown = false;
	int _ambientLine = -1;
	uint32 _ambientLineTime = 0;
	Common::U32String _ambientText;
	uint32 _commandTime = 0, _radiatorTime = 0;
	struct CemeteryCommands {
		byte slab = 0, graves = 0, scaffold = 0, motorcycle = 0, coffins = 0;
		byte angel = 0, vase = 0, statue = 0, book = 0, painting = 0;
		bool triedBook = false;
	} _cemeteryCommands;
	byte _radiatorAction = 0, _photoBoardAction = 0, _scalesAction = 0, _pokerTableAction = 0;
	byte _sinkholeAction = 0, _phoneAction = 0, _washerAction = 0;
	uint16 _markerActions = 0;
	uint _officeCoffee = 0, _officeTurn = 0, _officeIdle = 0;
	uint _officeSequence = 0, _officeStep = 0, _officePause = 0;
	uint _npcFrame = 0, _actorTime = 0, _corridorDelay = 0;
	byte _finneganTrophyFrame = 0, _jonahWait = 0;
	byte _steamFrame = 0, _chuckFrame = 0, _gestureRepeats = 0, _fightLine = 0;
	enum QuicklePhase { kQuiet, kComplaint, kFirstKnocks, kChant, kLastKnocks, kStriking };
	QuicklePhase _quicklePhase = kQuiet;
	byte _quickleFrame = 0, _quickleChant = 0;
	bool _chuckReverse = false;
	uint _ravenDelay = 0, _stoveFrame = 0;
	uint _luanneDelay = 0;
	bool _luanneCold = false, _luanneShivered = false;
	uint _niceDelay = 0, _hollisterFrame = 0, _hollisterDelay = 0;
	byte _hollisterWait = 0, _steeringStep = 0;
	bool _hollisterReverse = false, _hollisterGesture = false;
	uint _palmerDelay = 0, _palmerLookDelay = 0;
	uint32 _palmerBackgroundTime = 0, _palmerGestureTime = 0;
	byte _campSound = 0, _campWait = 0;
	byte _guardAction = 0;
	byte _palmerFrame = 0, _palmerWindow = 7, _palmerWait = 0;
	bool _palmerTalking = false, _palmerReverse = false;
	byte _gabboView = 2, _gabboDelay = 0;
	bool _bennettLeaning = false;
	byte _idleFrame = 0, _idleWait = 0;
	bool _npcReverse = false, _idleReverse = false;
	uint32 _time = 0, _speechStart = 0, _cursorStart = 0;
	bool _blackout = false, _inventory = false, _busy = false, _done = false, _speaking = false, _npc = false;
	bool _scrollLeft = false, _scrollRight = false;
};

} // End of namespace Runaway3
} // End of namespace Hollywood

#endif
