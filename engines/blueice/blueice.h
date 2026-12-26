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

#ifndef BLUEICE_BLUEICE_H
#define BLUEICE_BLUEICE_H

#include "common/language.h"
#include "common/platform.h"

#include "engines/engine.h"

#include "common/array.h"
#include "common/random.h"

#include "audio/audiostream.h"
#include "audio/mixer.h"

#include "graphics/surface.h"

#include "blueice/tables.h"

struct ADGameDescription;

namespace Common {
class SeekableReadStream;
class Serializer;
class WriteStream;
}

namespace Video {
class FlicDecoder;
}

namespace BlueIce {

// Original screen: one 8-bit 640x480 buffer
static const int kScreenWidth = 640;
static const int kScreenHeight = 480;

// Pointers are 32x32 frames in ptrs.img
static const int kPointerSize = 32;
static const int kPointerCount = 108;
static const int16 kPointerInfo = 99;
// Pointers with a role in the main loop (frames of ptrs.img)
static const int16 kPointerTravel = 0;
static const int16 kPointerGrab = 2;
static const int16 kPointerSickle = 3; // cuts the loop of the spark once the quotes screen is available
static const int16 kPointerWind = 12;
static const int16 kPointerScrap = 38;
static const int16 kPointerGrabFlash = 48; // shown briefly when a drag starts
static const int16 kPointerGrabbing = 49;  // held while dragging
static const int16 kPointerThought = 9;    // given by some thoughts

// Sections of all.rik, in the order used by the original
enum TextSection {
	kTextStory = 0,
	kTextRules = 1,
	kTextThoughts = 2,
	kTextBooks = 3,
	kTextMisc = 4,
	kTextInfo = 5,
	kTextCharacters = 6,
	kTextSectionCount = 7
};

static const int kTextBufSize = 4000;

// Game state sizes
static const int kFlagCount = 255;
static const int kVarCount = 100;
static const int kInventoryCount = 50;
static const int kRoomCount = 32;

// Game flags read or written by the code itself (the tables use plain numbers)
enum GameFlag {
	kFlagRooms14And27Open = 89, // set in room 18: until then, the travel menu shows rooms 14 and
	                            // 27 as 30 and 31; also sets entry 14 of _save20B
	kFlagRoom10Open = 186, // set in room 29: the travel menu shows room 10 instead of 29
	kFlagEyeOpen = 247,    // both clocks of room 0 at midnight: starts the eye opening sequence
	kFlagQuotes = 248,     // set in room 20: the rules button shows the quotes screen
	kFlagRoom11Done = 251  // set by a room 11 timer, one of the flags counted in kVarCombos
};

// Game variables read or written by the code itself
enum GameVar {
	kVarThought = 1,       // set by the thoughts that give the thought pointer
	kVarCombos = 28,       // number of flags 250..254 obtained
	kVarEyeState = 42,     // room 0 eye sequence state (0..9, then 10..19 once opened)
	kVarTvSlot = 44,       // room 28: last selected TV screen (1..16)
	kVarRoom10Seq = 45,    // room 10 timer sequence (1 -> 2 -> 0)
	kVarRoom15Quiet = 21   // room 15: when 1, its ambient sample 14 is not played
};

// Room 28 TV wall: 4 x 4 screens, numbered 1..16 row by row
static const int kTvSlotCount = 16;
static const int16 kTvVideo1 = -1; // screen showing the room's video (sprites 7...)
static const int16 kTvVideo2 = -2; // screen showing the room's other video (sprites 29...)
static const int kVideoSprite1 = 7;
static const int kVideoSprite2 = 29;
static const int kVideoFrameCount = 22;
static const int kTvPictureSize = 80 * 40;
// Room names (keys of the code puzzle and of the room 28 videos)
static const int kRoomNameCount = 30;
static const int kRoomNameSize = 17;
// The word typed in the code puzzle: up to 17 characters
static const int kCodeTextMax = 17;
static const int kCodeTextSize = kCodeTextMax + 1;

// Pointer shown while a room loads
static const int16 kPointerWait = 42;
static const int16 kPointerMenu = 41;

// sprites\panel: the in-game menu sprites
static const int kPanelCount = 54;
// Save slots of the load and save buttons of the in-game menu
static const int kPanelSlotCount = 12;

// Movement of the sound effect pan
enum PanMotion {
	kPanNone = 0,
	kPanRightClamp = 1,
	kPanLeftClamp = 2,
	kPanRightWrap = 3,
	kPanLeftWrap = 4,
	kPanPingPongRight = 5,
	kPanPingPongLeft = 6
};

// Map markers (scrap of paper)
static const int kMarkerCount = 6;
// Room of each map marker (scrap of paper)
static const int16 kMarkerRoom[kMarkerCount] = { 2, 7, 14, 19, 26, 27 };

// Room animations running at once
static const int kAnimSlotCount = 4;
static const int16 kAnimUnused = 0xFF;

// Room 8 bubbles
static const int kBubbleWaveCount = 16;
static const int kBubbleMax = 23;

struct Bubble {
	int16 x, y;
	int16 size;  // 0: one pixel, 1: ring, 2: burst
	int16 speed;
	int16 top;   // bursts above this height (172..217)
};

// Room 20 soot
static const int kSootCount = 400;

// Sparks: the room's spark, plus 4 more in room 21. Frames of ptrs.img.
static const int kSparkCount = 5;
static const int kSparkTrailNormal = 3;
static const int kSparkTrailMax = 6; // the thought spark has a longer trail
static const int kSparkHeadFrame = 46;
static const int kSparkTrailFrame = 45;

// Room 21 snow
static const int kSnowCount = 200;
static const uint32 kPalCycleStepMs = 62;	// Palette cycling step: 32 colours in about 2 seconds

// Sparks: per room state, saved
static const int kSparkRoomCount = 30;

// Savegames: SAVEnn.ICE. The first 1321 bytes are the data of the original savegame, followed by
// the ScummVM header and the data that the original kept in other files
static const int kOriginalSaveSize = 1321;
static const int kSavegameVersion = 1;
static const int kSavegameSignatureSize = 15;
static const char kSavegameSignature[kSavegameSignatureSize + 1] = "SCUMMVM_BLUEICE";
static const int kAutosaveSlot = 99;
static const int kMaxSaveSlot = 99;

struct SavegameHeader {
	uint8 version;
	Common::String saveName;
	Graphics::Surface *thumbnail;
	int16 saveYear, saveMonth, saveDay;
	int16 saveHour, saveMinutes;
	uint32 playTime;
};

class BlueIceEngine : public Engine {
public:
	BlueIceEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~BlueIceEngine() override;

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;

	// Savegames (original File.c savegame / loadgame)
	static Common::String getSavegameFilename(int slot);
	static bool readSavegameHeader(Common::SeekableReadStream *in, SavegameHeader &header, bool skipThumbnail);
	int getAutosaveSlot() const override { return kAutosaveSlot; }
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error loadGameState(int slot) override;
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;
	void syncOriginalSave(Common::Serializer &s, int16 &pointer);
	void syncExtraData(Common::Serializer &s);
	bool writeSavegame(int slot, const Common::String &desc, int16 pointer, const Graphics::Surface *thumbnailSource = nullptr);
	bool readSavegame(int slot, int16 &pointer, bool gameFolderFallback = false);
	void writeSavegameHeader(Common::WriteStream *out, const Common::String &desc, const Graphics::Surface *thumbnailSource);
	void savegameRoomRefresh();
	Common::String savegameRoomName() const;

	Common::Language getLanguage() const;
	Common::Platform getPlatform() const;
	bool isMac() const { return getPlatform() == Common::kPlatformMacintosh; }

	// File access
	Audio::RewindableAudioStream *makeMacAiffStream(Common::SeekableReadStream *file);
	Common::SeekableReadStream *openEither(const char *name);
	Common::SeekableReadStream *openLang(const char *name);
	Common::SeekableReadStream *openTextInLang(const char *name);

	// Screen (original Screen.c)
	void screenUpdateAll();
	void paletteCycle();
	void screenSetPalette(const byte *palette, uint16 count);
	void paletteFadeStep(const byte *palette, byte *out, int32 level);
	void paletteFadeWait();
	void paletteFade(int32 from, int32 to, int16 steps, const byte *palette);
	void paletteSetBlueTint();
	void fi1LoadScreen(const char *name, uint16 numColors, int16 x, int16 y, bool keepPalette, bool unused);
	void screenUpdateRect(int16 x, int16 y, int16 w, int16 h);
	void blitRect(int16 x0, int16 y0, int16 x1, int16 y1, int16 srcPitch, byte *buf, int mode);
	void spriteDrawSaveBg(const byte *sprite, int16 x, int16 y, int16 w, int16 h, byte *saveBuf);
	void imgDraw(const byte *img, int16 x, int16 y, bool update);
	void imgLoadDraw(const char *name, int16 x, int16 y, bool update);

	// Text
	static void rikDecrypt(byte *buf, const char *key, int32 len);
	void loadAllText();
	void textGetEntry(TextSection section, int16 n);
	void textPrintEntry(int16 entry);
	static byte textRemapChar(byte c);
	void fontDrawChar(byte c, int16 x, int16 y);
	void textPrint(const char *text, int16 setX, int16 y, int16 maxChars, int16 shape, int16 xOffset);
	void screenShowPictureText(TextSection section, const char *name, int16 entry, int16 shape, int16 xOffset,
	                           const char *imgName, int16 imgX, int16 imgY);
	void screenShowPointerInfo(const char *name, int16 pointer, int16 shape, int16 xOffset, int16 y);

	// Rooms
	void initGameState();
	void roomLoad();
	void roomDraw();
	void flagsApplyCombos();
	void roomTimersReset();
	void roomStateSelect();
	void roomAnimsSelect();
	void roomAnimsUpdate();
	void roomAnimsShow();
	void videoUpdate();

	// Particle effects (original Effects.c)
	void effectPutPixel(int16 x, int16 y, byte color);
	void effectRestorePixel(int16 x, int16 y);
	void bubblesNewWave();
	void bubblesInit();
	void bubblesUpdate();
	void sootInit();
	void sootUpdate();
	void sparksLoad();
	void sparkLoadPath(int n, const Common::String &name);
	void sparkPoint(int n, int16 &x, int16 &y) const;
	void sparkInit(int n);
	void sparkStepForward(int n);
	void sparkStepWrap(int n);
	void sparkHopStart();
	void sparkHopEnd();
	const Common::Array<int16> &sparkPathOf(int n) const;
	void sparkDraw(int n);
	void sparkShow(int n);
	void sparkErase(int n);
	void sparkSetLoop();
	void sparkUpdateState();
	int sparkRoomCount() const;
	void snowInit();
	void snowUpdate();
	void snowRestore(int16 x, int16 y);
	void roomStateOnFlag(byte flag);
	void roomStateFixVars(bool select);
	void roomTimerArm(int timer);
	void roomPlayFlic();
	void roomFlicOpen();
	void roomFlicStep();

	// Sound (original Sound.c)
	void sfxPlay(int16 n, int16 pan, int16 volume);
	Audio::AudioStream *sfxMakeStream(int16 n, const char *caller);
	void ambientPlaySample(int16 n, int16 volume);
	void ambientRandom();
	void playVoice();
	bool isVoicePlaying();
	void playMusic();
	void soundService();
	void musicFadeOut();
	void soundStopAll();
	void setMusicVolume(int16 volume);

	// Intro (original play_intro)
	void playIntro();
	bool introWait();
	void flicPlayFile(const char *name, int16 x, int16 y, bool setPalette);
	bool keyboardPoll();
	void confirmQuit();
	void roomStartSound();
	void syncOriginalWord(Common::Serializer &s, int16 &value);
	void ambientUpdate();
	static int8 panToBalance(int16 pan);

	// Pointer (original MOUSE.C)
	void ptrSelectCurrent();
	void ptrShowFrame(int16 frame);
	void ptrAnimUpdate();
	bool inventoryHasItem(int16 item) const;
	void inventoryDrawRow(const int16 *items, int16 count, int16 sel, int16 originX, int16 originY, byte *saveBuf, bool blink);
	void inventorySelect();

	// Main loop and its timing
	void mainLoop();
	void roomUpdate();
	void updateTimerTicks();
	void waitTicks(int16 n);
	void waitTimerTick();

	// Hotspots (original WinMain click handler)
	bool hotspotConditionsHold(const Hotspot &hs) const;
	void grabStart();
	void clickHandle();
	void actionGotoRoom(const Hotspot &hs);
	void actionUse(const Hotspot &hs, bool markRoom);
	void failFlash();
	void actionPointerInfo(const Hotspot &hs);
	void actionGiveAndFlags(const Hotspot &hs);
	void actionShowPicture(const Hotspot &hs);
	void actionPictureGive(const Hotspot &hs);
	void actionPictureMarks(const Hotspot &hs);
	void actionBook(const Hotspot &hs);
	void actionBookSfx(const Hotspot &hs);
	void actionTvSwap(const Hotspot &hs);
	void tvDraw();
	void codeDecryptBuffers();

	// code.cpp: the code puzzle
	void codeEnter(int16 view);
	bool codeLoad(int16 room);
	void codeDrawData();
	void codeRun();
	void codeButton(int button, int16 x, int16 y, bool &done);
	void fontDrawHexByte(byte b, int16 x, int16 y);
	void codeDumpHex(int16 x, int16 y);
	void codeDumpChars(int16 x, int16 y);
	void codeDrawLines(int16 count);
	void codeDrawPicture();
	void gfxDrawLine(int16 x0, int16 y0, int16 x1, int16 y1, byte color);
	void gfxPlot(int16 x, int16 y, byte color);
	void codeKeyboard();
	void codeKeyboardDraw();
	void codeTv();
	void actionTakeItem(int16 takeItem);
	void waitForClick();
	void flushMouseClicks();
	void actionThought(const Hotspot &hs);

	// In-game menu (original WinMain)
	void panelLoad();
	bool menuPointerInArea() const;
	void menuRun();
	void menuButtonOff(int16 button);
	void menuButtonOn(int16 button);
	void storyButtonBlink();
	void menuHint();
	void menuStory();
	void menuRules();
	void showQuote();
	int16 menuTravelRoom(int16 room) const;
	void menuTravelPrev();
	void menuTravelNext();
	void menuTravel();
	void menuLoadButton();
	void menuSaveButton();
	bool menuConfirm(int16 xOffset);
	void menuLoad();
	void frameWait();
	void screenShowRule(const char *name, int16 n, int16 shape, int16 xOffset, int16 y);

	// Thoughts (original do_thought)
	void doThought(const Hotspot &hs);
	void thoughtShowPage(int16 character, int16 page, int16 shape, int16 xOffset);

private:
	friend class Console;

	const ADGameDescription *_gameDescription;
	Common::RandomSource _rnd;

	// Debug console requests, applied by the main loop (-1 = none)
	int16 _debugRoom;
	int16 _debugPointer;

	// Language subfolder: "eng", "fre", "ger", "ita" or "spa"
	const char *_langDir;

	// 640x480 8-bit back buffer
	Graphics::Surface _screen;
	Graphics::Surface _screenCopy; // the room screen, without the effects drawn over it

	// FI1 global colour table, entries 240..255 are the UI colours
	byte _fi1Palette[256 * 3];
	// blue.pal, 16 RGB entries copied into the UI colours
	byte _bluePal[16 * 3];
	// Set while the intro plays, prevents the blue tint
	bool _inIntro;

	// FI1 decoder output position
	byte *_fi1Dst;
	int16 _fi1Left;
	int16 _fi1Width;
	int16 _fi1X;
	int16 _fi1Y;
	void fi1PutPixel(byte color);

	// Decrypted all.rik, NUL terminated and its sections
	char *_allText;
	const char *_txtSections[kTextSectionCount];
	// Text entry work buffer
	char _textBuf[kTextBufSize];
	// cset2.img: 128 glyphs of 16x16 pixels
	byte *_fontData;
	// Text output position, kept between calls
	int16 _textX;
	int16 _textY;
	// init.let: drop-cap letter (text\letNN.img, NN = value & 0x1F) of the story page of each room
	byte _initLet[35];
	// '"' is drawn alternately as an opening and a closing quote
	bool _quoteToggle;

	// Game state
	int16 _room;
	byte _flags[kFlagCount + 1];          // one extra byte, the original writes _flags[255]
	byte _vars[kVarCount];
	int16 _inventory[kInventoryCount];
	byte _save20B[kRoomCount];            // the room flic plays in the room update when set
	Video::FlicDecoder *_roomFlic;        // the room flic (start of icxNN), nullptr when none
	bool _roomFlicHold;                   // the next step shows the same frame again
	bool _roomFlicDirty;                  // the flic rectangle must be shown
	byte _roomVisited[kRoomCount];        // the room voice was played
	byte _menuRooms[kRoomCount];          // rooms listed in the menu (menu_build)
	byte _roomDone8[kRoomCount];          // set by HA_USE_MARK_ROOM, enables the spark
	int16 _mapMarkers[kMarkerCount];      // marker shown on the map
	// Room 28 TV wall, indexed by screen 1..16 (0 unused): picture shown (0: none, kTvVideo1/2,
	// else a picture made by the code puzzle) and whether the screen was switched on
	int16 _tvPicture[kTvSlotCount + 1];
	int16 _tvSlotOn[kTvSlotCount + 1];
	int16 _videoFrame; // frame of the room 28 videos, not saved

	// Room 8 bubbles
	Bubble _bubbles[kBubbleMax];
	int16 _bubbleCount;
	int16 _bubbleWave; // next wave

	// Room 20 soot (one more position than drawn: it gives the wobble of the last one)
	int16 _sootX[kSootCount + 1];
	int16 _sootY[kSootCount + 1];
	// Sparks: path (x, y pairs), current index in it (2 per point), trail positions and the
	// backgrounds saved under the spark (0) and its trail (1..6)
	Common::Array<int16> _sparkPath[kSparkCount];
	int16 _sparkPos[kSparkCount];
	int16 _sparkTrailLen;
	// The thought of character 1 replaces the path of spark 0 by the one of sparkhop
	Common::Array<int16> _sparkHopPath;
	bool _sparkHopping;
	int16 _sparkTrailX[kSparkCount][kSparkTrailMax];
	int16 _sparkTrailY[kSparkCount][kSparkTrailMax];
	byte _sparkSave[kSparkCount][kSparkTrailMax + 1][kPointerSize * kPointerSize];
	// End of the room's spark file: its quote sprite, and the loop the player has to find
	int16 _sparkQuote;
	int16 _sparkTargetStart;
	int16 _sparkTargetEnd;
	// Room 21 snow, relative to its centre (one more position, for the wobble of the last flake).
	// The original shares these with the soot; here they are kept apart.
	int16 _snowX[kSnowCount + 1];
	int16 _snowY[kSnowCount + 1];
	bool _snowStarted;
	// Not in the original: screen updates are left to the end of the main loop pass
	bool _batchScreenUpdates;
	// Palette entries cycled at each main loop pass (equal: none)
	int16 _palCycleFrom;
	int16 _palCycleTo;
	uint32 _palCycleLastStep;
	int16 _ptrAnimFrame; // frame of the held pointer animation
	Common::Array<byte> _moveSound; // move.raw, played at each room change
	char _roomNames[kRoomNameCount][kRoomNameSize]; // saved: the code puzzle renames a room
	// Sparks, not ported yet but saved: loop of the spark path of each room (-1: none), and
	// whether the spark of the room reached its end (used by the quotes)
	// Loop the player set on each room's spark (-1: none). Only the first 30 are saved.
	int16 _sparkLoopStart[kRoomCount];
	int16 _sparkLoopEnd[kRoomCount];
	byte _sparkDone[kSparkRoomCount];

	// Savegames
	bool _saveLoadAllowed; // the main loop is waiting for input: ScummVM can save or load
	bool _loadPending;     // a savegame was loaded from the ScummVM dialog: the room is shown again

	// Code puzzle
	int16 _codeView;                 // 0: characters, 1: lines, 2: picture
	int16 _codeRoom;                 // room of the code file shown
	Common::String _codeScreenName;  // screens\codeNN.fi1, NN = view
	char _codeText[kCodeTextSize];  // word typed on the keyboard
	byte _codeBuf[kTvPictureSize];   // the code file (3200 bytes)
	// The TV pictures made by the code puzzle, by room (the original writes them as tvNN.rik
	// files into the game folder)
	byte _tvImages[kRoomNameCount][kTvPictureSize];
	bool _tvImageMade[kRoomNameCount];
	int16 _curMarkerSlot;

	// Room timers, 2 slots
	int16 _timerFrom[2];
	int16 _timerTo[2];
	int16 _timerDelay[2];
	int16 _timerVar[2];

	// Room animations (up to 4 at once): room updates before the next sprite (kAnimUnused: slot
	// unused), delay, sprite shown and first / last sprites, position, and whether the sprite was
	// drawn and must be shown
	int16 _animCountdown[kAnimSlotCount];
	int16 _animDelay[kAnimSlotCount];
	int16 _animSprite[kAnimSlotCount];
	int16 _animFirst[kAnimSlotCount];
	int16 _animLast[kAnimSlotCount];
	int16 _animX[kAnimSlotCount];
	int16 _animY[kAnimSlotCount];
	bool _animDirty[kAnimSlotCount];

	// icxNN of the current room, read whole and its sprite bank
	byte *_icxData;
	Common::Array<const byte *> _roomSprites;
	// Offsets in _icxData of the sound effects of the room (RIFF WAV)
	Common::Array<uint32> _sfxRiff;
	// Single sound effect channel and its pan 0..127
	Audio::SoundHandle _sfxHandle;
	Audio::SoundHandle _ambientHandle; // second sample handle, used by some ambient sounds
	Audio::SoundHandle _musicHandle;
	Audio::SoundHandle _voiceHandle;
	int16 _soundState;    // 1: no music (voice or nothing), 2: room or thought music (loops), 3: intro music
	int16 _musicVolume;   // 0..127, lowered by sfxPlay while a sound effect plays, then raised again
	bool _musicFading;    // musicFadeOut runs
	bool _roomLoading;    // no music between roomLoad and the end of roomDraw
	bool _musicAllowed;   // no music before the intro
	bool _keyPressed;     // a key went down since the last keyboardPoll
	uint16 _lastChar;     // character of the last key, 0 once read
	bool _mainLoopPolling; // the main loop is reading its events
	uint16 _mainLoopChar;  // character of a key pressed while the main loop polls, 0 once read
	int16 _introImage;    // next intro overlay of flicPlayFile
	bool _thoughtPointerGiven; // set when a thought gives pointer 9, offers item 50 in the inventory selector
	int16 _thoughtChar;   // music: -1 room, 0..5 thought of that character, -2 intro
	uint32 _lastSoundServiceMillis;
	int16 _sfxPan;
	// Movement of the pan while the sound effect plays, one step per room update
	int16 _sfxPanMotion;  // PanMotion
	int16 _sfxPanSpeed;
	// Last room loaded
	int16 _loadedRoom;
	// Set when room sprites were drawn
	bool _screenDirty;

	// ptrs.img: kPointerCount raw 32x32 frames, no header
	byte *_ptrsImg;
	// Pointer held by the player = frame in ptrs.img (starts as the info pointer)
	int16 _curPointer;
	// red.pal, 16 RGB entries: the UI colours of the 'wrong action' flash
	byte _redPal[16 * 3];

	// In-game menu
	byte *_panelData;
	const byte *_panel[kPanelCount];
	int16 _menuHover;      // button under the pointer, -1 = none
	Graphics::Surface _menuScreenCopy; // the screen when the menu was opened, for the thumbnails
	bool _originalSaveLoad; // game option: the load and save buttons use the original screens
	int16 _menuHeldPointer; // pointer held when the menu was opened, -1 outside of the menu
	int16 _loadSlot;       // save slot shown on the load button, 0..11
	int16 _saveSlot;       // save slot shown on the save button, 0..11
	int16 _menuRoom;        // room of the menu, rooms 29..31 count as the rooms they are later states of
	int16 _menuTravel[3];   // previous, current and next room of the travel button, 32 = none
	int16 _menuTravelShown[3]; // room numbers drawn on the travel button, -1 = to draw
	int16 _menuDragX;       // horizontal moves summed while the right button is held
	int16 _ptrLockX, _ptrLockY; // pointer kept in place by frameWait, -1 = not locked
	int16 _mouseDX;         // horizontal move measured by frameWait
	int16 _storyBlink;     // room updates left before the story button is erased again
	byte _storyRead[kRoomCount]; // the story page of the room was shown (not saved)
	void paletteSetRedTint();

	// _timerTicks: _tickStep (10) is added on each WM_TIMER
	int16 _timerTicks;
	uint32 _lastTimerMillis;

	// Mouse (_mouseButtons: bit 0 left, bit 1 right)
	int16 _mouseX;
	int16 _mouseY;
	byte _mouseButtons;

	// Click being recorded
	bool _waitingPress;  // the press was recorded, waiting for the release
	bool _clickPending;  // the release was recorded, the click handler runs
	int16 _pressX, _pressY;
	int16 _releaseX, _releaseY;

	void handleEvents();
};

} // End of namespace BlueIce

#endif // BLUEICE_BLUEICE_H
