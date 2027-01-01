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

#ifndef HOLLYWOOD_TNBT_ENGINE_H
#define HOLLYWOOD_TNBT_ENGINE_H

#include "common/hashmap.h"
#include "common/ptr.h"
#include "common/random.h"
#include "graphics/framelimiter.h"
#include "hollywood/runaway/engine.h"
#include "hollywood/runaway/graphics.h"
#include "hollywood/tnbt/actor.h"
#include "hollywood/tnbt/audio.h"
#include "hollywood/tnbt/dialogue.h"
#include "hollywood/tnbt/font.h"
#include "hollywood/tnbt/menu.h"
#include "hollywood/tnbt/room.h"
#include "hollywood/tnbt/scenes/scene.h"
#include "hollywood/tnbt/text.h"
#include "hollywood/tnbt/walk.h"

namespace Video {
class BinkDecoder;
class VideoDecoder;
}

namespace Hollywood {
namespace NextBigThing {

class NextBigThingEngine : public RunawayEngineBase {
public:
	explicit NextBigThingEngine(OSystem *system);
	Common::Error run() override;
	bool hasFeature(EngineFeature feature) const override;
	void getHotspotPositions(Common::Array<Graphics::HotspotInfo> &hotspots) override;
	Graphics::HotspotRenderer *createHotspotRenderer() override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	bool copySaveThumbnail(Graphics::Surface &thumbnail) override;
	static bool openArchive(ChunkArchive &archive, const Common::Path &name);
	static bool loadPicture(ChunkArchive &archive, uint chunk, Graphics::ManagedSurface &picture);

protected:
	void pauseEngineIntern(bool pause) override;

private:
	friend class NextBigThingScene;
	friend class Scene101;
	friend class Scene102;
	friend class Scene103;
	friend class Scene104;
	friend class Scene105;
	friend class Scene106;
	friend class Scene107;
	friend class Scene108;
	friend class Scene110;
	friend class Scene201;
	friend class Scene202;
	friend class Scene203;
	friend class Scene204;
	friend class Scene206;
	friend class Scene208;
	friend class Scene301;
	friend class Scene302;
	friend class Scene303;
	friend class Scene304;
	friend class Scene305;
	friend class Scene309;
	friend class Scene310;
	friend class Scene401;
	friend class Scene402;
	friend class Scene404;
	friend class Scene405;
	friend class Scene406;
	friend class Scene421;
	friend class Scene501;
	friend class Scene502;
	friend class Scene503;
	friend class Scene504;
	friend class Scene505;
	friend class Scene506;
	friend class Scene507;
	friend class Scene508;
	friend class Scene511;
	friend class Scene512;
	friend class Scene514;
	friend class Scene515;
	friend class Scene516;
	friend class Scene517;
	friend class Scene601;
	friend class Scene602;
	friend class Scene603;
	friend class Scene604;
	friend class Scene605;
	friend class Scene607;
	friend class Scene608;

	enum { kWidth = 1920, kHeight = 1080, kFrameTime = 80, kDoubleClickTime = 500 };
	enum { kCursorSize = 96, kCursorColumns = 16 };
	enum { kPlayerSize = 1080, kPlayerFrames = 123, kFadeSteps = 10 };
	enum { kHotspotNames = 99, kButtonNames = 94 };
	// Each chapter has a page for its goals. What is around them has a number like theirs.
	enum { kGoalCount = 35, kPageWidth = 1586, kPreviousPage = 11, kNextPage, kPageEdge };
	enum { kSceneValueCount = 16 };
	// The noises and the music go on from a room to another one, on channels of their own.
	enum { kNoiseCount = 3, kMusicCount = 9, kEffectCount = 8, kOwnEffectCount = 10 };
	// The buttons of the bar at the top of the screen have a number like the hotspots.
	enum { kHelpButton = 50, kHotspotsButton, kInventoryButton, kSummaryButton, kMenuButton, kButtonCount = 5 };
	enum ToolbarState { kToolbarHidden, kToolbarOpens, kToolbarOpen, kToolbarLeaves, kToolbarReturns };

	enum NarratorState { kNarratorWaits, kNarratorTalks, kNarratorStops };
	enum { kActorCount = kElevator + 1 };

	struct State {
		uint room = kParkingLot;
		Common::Point position;
		byte facing = 3;
		Difficulty difficulty = kEasy;
		byte flags[kFlagCount] = {};
		Common::Array<byte> items;
		// How much help the player has had, and where it has looked for the hotspots.
		uint16 hints = 0;
		Common::Array<uint16> helpedRooms;
		Statistics statistics;
	};

	// The story, and where each music was.
	struct SavedGame {
		State state;
		byte pieces[kMusicCount] = {};
		uint32 positions[kMusicCount] = {};
	};

	// An item has a picture, and a close-up in the movie of the items of its chapter.
	struct ItemInfo {
		ItemInfo(byte picture_, uint16 firstFrame_, uint16 lastFrame_, byte nameVariant_ = 0, byte name_ = 0) :
			picture(picture_), firstFrame(firstFrame_), lastFrame(lastFrame_), nameVariant(nameVariant_), name(name_) {}

		byte picture;
		uint16 firstFrame, lastFrame;
		// An item can have another name when it changes, and the number of the name can be another one than its own.
		byte nameVariant, name;
	};
	// The picture of a goal has a border, that shines under the mouse.
	struct Goal {
		byte number = 0, spot = 0, frame = 0;
		bool done = false;
		Common::Point position;
		RoomGraphic border;
	};
	// What the player does when it gets to a hotspot.
	struct Action {
		byte spot = 0, item = 0;
		Verb verb = kLook;
		// After a double click on an exit the player is at once in the next room.
		bool atOnce = false;
	};
	// Where the player is, and which of its pictures it shows.
	struct Figure {
		Common::Point position;
		byte facing, zone;
		uint frame;
	};
	struct MovieLine {
		int frame = 0;
		int text = -1;
	};

	bool running() const;
	uint32 gameTime() const { return _system->getMillis() - _pausedTime; }
	void fail(const char *message);
	bool poll(bool interactive);
	void pressKey(RunawayAction action);
	void pauseGame();
	void tick();
	void advanceScene(uint elapsed);
	void wait(uint duration);

	void startGame();
	bool chooseDifficulty();
	void showMenu();
	bool readGame(Common::SeekableReadStream &stream, SavedGame &game) const;
	bool resumeGame(const SavedGame &game);
	bool loadChapter(uint chapter);
	static const Room *findRoom(uint id);
	bool loadRoom(uint id);
	bool loadBackground();
	void changeBackground(uint chunk);
	bool loadCovers();
	bool openRoom(uint id);
	void enter(uint id, uint way, bool atOnce = false);
	void comeIn(uint way, bool atOnce);
	void placePlayer(Common::Point position, byte facing, byte frame = 0);
	void updatePlace();
	// The screen goes to another corner of the room, while the player stays where it is.
	void panCamera(Common::Point corner, uint duration);
	void walkTo(int x, int y, byte facing = 0xff);
	void startWalk(Common::Point target, byte facing, bool stop = true);
	void walkInView(Common::Point target, byte facing, bool stop = true);
	void walkToSpot(byte spot);
	void turnPlayer(byte facing) { walkInView(_state.position, facing); }
	// Where a hotspot is, from the player.
	byte facingSpot(byte spot) const;
	void finishWalk();
	bool jump();
	void animate(uint chunk, uint first = 0, int last = -1, int companion = -1);
	void hold(uint chunk, uint frame, int companion = -1, bool talks = false);
	// The player gets to a frame where it can talk, and in the end goes back.
	void startGesture(uint chunk, uint frame);
	void endGesture();
	void drawRoom();
	void drawActor(uint behind);
	void waitForActor(uint actor, byte state);
	void waitForActors();
	void startAction(byte spot, Verb verb);
	void runAction();
	bool hasItem(byte item) const;
	void addItem(byte item);
	void removeItem(byte item);
	// Without a row (-1) nothing is said.
	void take(byte item, int row, uint variant = 0, uint room = 0, uint32 other = 0);
	void refuse();
	// The noises of a safe, while somebody looks for its combination.
	void turnDial(uint sample, float volume, float step);
	// The lines are the ones of the inventory, or of a room. Room 0 has the ones for every chapter.
	void showItem(byte item, uint row, uint variant, int second = -1, int third = -1, int room = -1);
	uint nextLine(Flag flag, uint count);
	// The first two lines, and a third one after something has happened.
	uint nextLineAfter(Flag flag, bool happened);
	ItemInfo itemInfo(byte item) const;
	void examine(byte item);
	void combine(byte item);
	// The player tries to use what it does not have any more.
	void useNothing(Flag flag, uint row);

	bool loadPlayer(uint chapter, uint sprites);
	bool loadPlayerFrame(uint facing, uint frame);
	Common::Rect playerBounds(byte facing, uint frame, RoomGraphic::Part part) const;
	bool loadGraphic(uint chunk);
	bool isBlinking() const { return _time % 3100 >= 2950; }
	byte playerSpeaker() const { return _character == kLiz ? TextStore::kLizSpeaker : TextStore::kDanSpeaker; }
	bool isPlayerTalking() const { return _speaking && _speaker == playerSpeaker(); }
	uint face(bool talking) const { return talking ? mouthFrame() : isBlinking(); }
	uint mouthFrame() const;
	void advancePlayerIdle();
	void restPlayer();
	// The player moves its weight to a foot, or to the other one.
	void leanPlayer(bool right);
	// All the picture gets darker or lighter, by a step at each frame.
	void fadeLight(float light, float step);
	void waitForLight();
	void dimScreen();
	// Something can be nearer or farther than the room, and move by itself.
	void drawAnimation(uint chunk, uint frame, byte alpha = 255, Common::Point shift = Common::Point());
	Figure playerFigure() const;
	void drawPlayer(const Figure &figure, float opacity);
	void drawPlayerPart(const Figure &figure, float opacity, RoomGraphic::Part part, const Common::Rect &bounds);

	bool loadInterface();
	byte buttonAt(Common::Point position) const;
	bool isButtonEnabled(byte button) const;
	void advanceInterface(uint elapsed);
	void hideToolbar();
	void advanceToolbar();
	void drawToolbar();
	byte inventoryAt(Common::Point position) const;
	void toggleInventory();
	bool menuInventoryOpen() const override { return _inventory; }
	void toggleMenuInventory() override { pressButton(kInventoryButton); }
	void drawInventory();
	void turnToSepia();
	bool openSummary(uint chapter);
	bool loadGoalPage(uint chapter);
	// While a page comes the last one goes away.
	void framePage(int offset);
	bool canTurnPage(bool next) const;
	void turnPage(bool next);
	void showGoal(uint number, uint32 id);
	void showSummary();
	void closeSummary();
	void clickSummary(bool right);
	const Goal *goalAt(byte spot) const;
	byte pageSpotAt(Common::Point position) const;
	void advancePage();
	void drawPage();
	bool openHelpMovie(const char *name);
	void showHelpFrame(uint frame);
	void advanceHelp(uint elapsed);
	void setHelpGesture(uint gesture);
	uint countHint(byte step);
	uint hint(byte step, uint line, uint picture = 0, uint other = 0);
	void showHintPicture(uint picture);
	void sayHint(uint line);
	void showHelp();
	Common::U32String hotspotName(byte spot) const;
	byte hotspotAt(Common::Point position) const;
	Verb defaultVerb(byte spot) const;
	Verb nextVerb(byte spot, Verb verb) const;
	int cursorTile() const;
	int hotspotTile(byte spot, Verb verb, uint frame) const;
	static Common::Rect cursorRect(int tile, int columns = kCursorColumns);
	void setCursorTile(int tile);
	void updatePointer();
	void showAllHotspots();
	void click(bool right);
	void pressButton(byte button);
	int choose();
	void draw();
	void drawHotspotName();
	uint32 speakerColor(byte speaker) const;
	// Who has turned the volume of some words down to nothing reads them.
	bool hasSubtitles(Audio::Mixer::SoundType type) const;

	uint chapter() const { return _state.room / 100; }
	// The dream of chapter 5 has two parts, with other rooms and other items.
	bool isSecondDream() const;
	// The page of the goals is there too. The second part of the dream has other items, in RESOURCE.E10.
	static Common::Path itemArchive(uint chapter, bool secondPart = false) {
		return Common::Path(Common::String::format("RESOURCE.%c%u0", 'A' + chapter - 1, secondPart));
	}
	Common::Path soundBank() const { return Common::Path(Common::String::format("RESOURCE.S%02u", chapter())); }
	void playInterfaceSound(uint sample);
	void playNoise(uint channel, uint sample, float volume, float side = 0.5f, uint fadeIn = 0);
	// A silent noise stops, and the other ones go on or start.
	void setNoise(uint channel, uint sample, float volume, float side);
	void playMusic(uint channel, uint sample, float volume, float side = 0.5f, uint fadeIn = 0, uint32 start = 0);
	void resumeMusic(uint channel, float volume, float side = 0.5f, uint fadeIn = kMusicFade);
	// The music of a room starts again after some silence.
	void keepMusic(uint channel, uint sample, float volume, uint elapsed);
	// The music of a character goes on until the scene stops it.
	void playTheme(uint sample, float volume, uint fadeIn = 0, uint32 start = 0, uint channel = kThemeMusic);
	void updateSounds();
	// The last music can go on from a chapter to the next one.
	void stopSounds();
	void advanceSounds(uint elapsed);
	Common::Array<MovieLine> loadMovieLines(const Common::String &name) const;
	// The last picture can stay on the screen, until the close-up is free.
	bool playMovie(const Common::String &name, bool hold = false, uint first = 1, uint last = 0);
	void movieCue(const Common::String &name, uint frame);
	Effect &playEffect(uint sample, float side = 0.5f, float volume = 1, GameAudio::Mode mode = GameAudio::kOnce);
	void playEffect(Effect &effect, uint sample, float side, float volume, GameAudio::Mode mode = GameAudio::kOnce);
	// On the floor where the player is, or on another one. Without a volume it is as loud as the player is near.
	void playStep(float side, int surface = -1, bool stop = false, float volume = 0);
	bool isPlayerDistant() const { return _room.hasPlayer && _room.playerHeight(_map, _state.position) < 240; }
	void say(uint row, uint variant);
	// Somebody interrupts who is speaking, before the last word.
	void sayInterrupted(uint row, uint variant, uint cut = 400);
	// Somebody says the same words together with the player.
	void sayTogether(uint row, uint variant, uint otherRow, uint otherVariant);
	void inventoryLine(uint row, uint variant);
	bool startLine(int line);
	void speak(uint32 id);
	void finishSpeech(uint cut = 0);

	void startChapter1(uint boot);
	void chapter1Goals(byte *goals) const;
	void chapter1Hint();
	void updateChapter1Sounds();
	void playPartyMusic(float volume, float side);
	void keepNightMusic(uint elapsed);
	void keepPartyMusic();
	// Which of the two records is on the phonograph of the office.
	uint officeRecord() const;
	void resumeOfficeRecord();
	void keepOfficeRecord(uint elapsed);
	void examineChapter1(byte item);
	void combineChapter1(byte item);
	void endChapter1();
	void startChapter2();
	void startChapter3();
	void startChapter4();
	void startChapter5(bool secondPart);
	void startChapter6();
	void chapter2Goals(byte *goals) const;
	void chapter2Hint();
	void updateChapter2Sounds();
	void playDayNoises();
	void chapter2MovieCue(const Common::String &name, uint frame);
	void playPoetTheme(uint32 start);
	void leaveTheme();
	void examineChapter2(byte item);
	void combineChapter2(byte item);
	void chapter3Goals(byte *goals) const;
	void chapter3Hint();
	void updateChapter3Sounds();
	void advanceChapter3Sounds(uint elapsed);
	void chapter3MovieCue(const Common::String &name, uint frame);
	void examineChapter3(byte item);
	void combineChapter3(byte item);
	void chapter4Goals(byte *goals) const;
	void chapter4Hint();
	void updateChapter4Sounds();
	void advanceChapter4Sounds(uint elapsed);
	void chapter4MovieCue(const Common::String &name, uint frame);
	void playArmchairMusic();
	void examineChapter4(byte item);
	void combineChapter4(byte item);
	void chapter5Goals(byte *goals) const;
	void chapter5Hint();
	void secondDreamHint();
	void updateChapter5Sounds();
	void advanceChapter5Sounds(uint elapsed);
	void chapter5MovieCue(const Common::String &name, uint frame);
	void pressElevatorButton(uint chunk, uint frame = 0);
	void setUpElevator();
	void comeFromElevator(bool atOnce);
	void takeElevator();
	void advanceElevator(float side = 0.52f);
	void examineChapter5(byte item);
	void examineSecondDream(byte item);
	void combineChapter5(byte item);
	void combineSecondDream(byte item);
	void endDream();
	// The player says that an item does nothing here.
	void refuseAloud();
	void chapter6Goals(byte *goals) const;
	void chapter6Hint();
	void updateChapter6Sounds();
	void advanceChapter6Sounds(uint elapsed);
	void chapter6MovieCue(const Common::String &name, uint frame);
	void examineChapter6(byte item);
	void combineChapter6(byte item);
	void playEnding();
	void showNames(uint chunk);
	void addToKit(Flag part);
	bool isKitComplete() const;
	ItemInfo chapter1Item(byte item) const;
	ItemInfo chapter2Item(byte item) const;
	ItemInfo chapter3Item(byte item) const;
	ItemInfo chapter4Item(byte item) const;
	ItemInfo chapter5Item(byte item) const;
	ItemInfo chapter6Item(byte item) const;
	void admireKit();

	Common::RandomSource _random;
	Graphics::FrameLimiter _limiter;
	GameAudio _audio;
	FadingSound _noises[kNoiseCount];
	Music _musics[kMusicCount];
	Effect _effects[kEffectCount];
	// The characters stop their own noises.
	Effect _ownEffects[kOwnEffectCount];
	SoundChannel _footstep, _interface;
	ChunkArchive _archive, _sprites;
	Graphics::ManagedSurface _screen, _background, _closeup, _actor, _cursors, _bag, _itemCursors, _hintPicture, _toolbarLayer;
	// The page of the goals, the last one, and the room in sepia with the frame around them.
	Graphics::ManagedSurface _page, _lastPage, _pageFrame;
	Common::SharedPtr<Video::BinkDecoder> _helpMovie;
	Video::VideoDecoder *_movie = nullptr;
	Font _font, _lineFont;
	Dialogue _dialogue;
	DialogueChoices _choices;
	TextStore _texts;
	RoomInfo _room;
	RoomMap _map, _pageMap;
	WalkMap _walkMap;
	WalkPath _walk, _ghostWalk;
	Figure _ghost = {};
	Action _action;
	Character _character = kLiz;
	uint _spriteBank = 0;
	// What hides the player in the room, a byte for each pixel.
	Common::Array<Common::Array<byte>> _covers;
	Common::Array<byte> _descriptors;
	Common::HashMap<uint, RoomGraphic> _frames;
	Common::HashMap<uint, RoomGraphic> _graphics;
	RoomGraphic _itemIcons, _toolbar[kButtonCount], _pageArrows[2];
	Common::Array<Goal> _goals;
	State _state;
	const NextBigThingScene *_scene = &kScene101.scene;
	// The archive with the items of the chapter, or of its part.
	Common::Path _itemArchive;
	RunawayStrings _strings;
	BigMenu _menu;
	Common::Point _camera, _fadeCamera, _clickPlace;
	Common::U32String _subtitle;
	Common::Error _error = Common::kNoError;
	byte _zone = 0, _spot = 0, _held = 0, _exitSpot = 0;
	Verb _verb = kLook;
	int _cursor = -1, _animation = -1, _companion = -1;
	uint _frame = 0, _idleFrame = 0, _idleTime = 0;
	uint _partyPiece = 0, _interfaceTime = 0, _soundTime = 0, _goalPage = 0, _arrowFrame = 0;
	// The way that the player has taken to the room.
	uint _way = 0;
	float _light = 1, _lightWanted = 1, _lightStep = 0;
	ToolbarState _toolbarState = kToolbarHidden;
	byte _toolbarFrames[kButtonCount] = {}, _toolbarAlpha = 0;
	byte _speaker = 0, _lastStep = 0;
	NarratorState _narrator = kNarratorWaits;
	uint _helpGesture = 0, _helpFrame = 0, _helpTime = 0;
	Actor _actors[kActorCount];
	uint _actorTime = 0;
	// The state that the robot goes to, when it can.
	byte _robotWanted = 0;
	byte _guardWanted[2] = {}, _guard = 0, _edgarWanted = 0;
	bool _fitzCalled = false, _jimmyCalled = false, _together = false;
	uint _jimmyBeats = 0;
	Effect *_growl = nullptr;
	uint _growlNumber = 0;
	Effect *_dreamSound = nullptr;
	uint32 _time = 0, _speechStart = 0, _cursorStart = 0, _eventTime = 0, _fadeTime = 0, _clickTime = 0, _pauseTime = 0, _pausedTime = 0;
	byte _event = 0;
	// What a scene has to remember until the player leaves. Each scene gives its own names to them.
	int _sceneValues[kSceneValueCount] = {};
	bool _busy = false, _inventory = false, _summary = false, _refusing = false, _pointing = false, _choosing = false, _turning = false;
	bool _toolbarCalled = false, _toolbarEntered = false;
	// The player has left with a double click.
	bool _atOnce = false;
	// The music of the place does not start now.
	bool _quiet = false;
	// Who speaks is behind a door.
	bool _muffled = false;
	// Or on the left, at 0.
	float _voiceSide = 0.5f;
	bool _playerHidden = false, _fading = false, _animationTalks = false, _speaking = false, _inConversation = false;
};

} // End of namespace NextBigThing
} // End of namespace Hollywood

#endif
