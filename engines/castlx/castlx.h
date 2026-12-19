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

#ifndef CASTLX_H
#define CASTLX_H

#include "common/scummsys.h"
#include "common/system.h"
#include "common/error.h"
#include "common/events.h"
#include "common/random.h"
#include "common/serializer.h"
#include "engines/engine.h"
#include "graphics/screen.h"
#include "graphics/font.h"

#include "castlx/detection.h"

namespace Castlx {

class CastlxEngine;
class Sound;
struct CastlxGameDescription;

// struc_displayStringList: messages currently displayed
struct DisplayStringQueue {
	int16 _id;                 // In the original, a pointer to _shownCount of the header. 0 = free slot
	int16 _posX;               // Holds Y (dx), same as the original
	int16 _posY;               // Holds X (cx), same as the original
	Common::String _message;
	void *_headerPtr;          // DisplMessage *, its _expiry is the expiry time
	// Area drawn by drawMessage, in 320x400. The original recomputes it from its fixed width font
	int16 _rectY, _rectX, _rectHeight, _rectWidth;

	DisplayStringQueue() {
		_id = _posX = _posY = 0;
		_message = "";
		_headerPtr = nullptr;
		_rectY = _rectX = _rectHeight = _rectWidth = 0;
	}
};

struct DisplMessage {
	uint16 _expiry;                 // _int8Counter3 value when the message is erased
	uint8 _shownCount;              // Times shown, cleared when the message expires

	uint8 _width;                   // Line length in characters, 0 for a message without text
	Common::String _detail;
	Common::String _menuName;

	DisplMessage() {
		_expiry = 0;
		_shownCount = _width = 0;
		_detail = "";
		_menuName = "";
	}
	void setParam(uint16 expiry, uint8 shownCount) { _expiry = expiry; _shownCount = shownCount; };
	void init(uint8 width, Common::String msg, Common::String name) { _width = width; _detail = msg; _menuName = name; };
};

struct SpriteCtrl {
	int16 _boundaryType;
	int16 _param1;
	int16 _param2;
	int16 _spriteId;
	int16 _spriteBank;

	SpriteCtrl() {
		_boundaryType = -1;
		_param1 = _param2 = _spriteId = _spriteBank = -1;
	}
};

typedef void (CastlxEngine::*OpcodePtr)(byte **buffer);
typedef void (CastlxEngine::*HardcodedLogic)();

struct OpcodeDic {
	Common::String _keyword;
	OpcodePtr _opcodePtr;
};

struct Label {
	Common::String _keyword;
	byte *_gstLabelPtr;
};

/**
 * Game flags, in the order of the original flag table. Saved games and the game reset follow it
 */
enum {
	kSavegameVersion = 1
};

enum GameFlag {
	kFlagLookTit,
	kFlagUseTit,
	kFlagLookAlley,
	kFlagTakeSeed,
	kFlagEnterHall,
	kFlagHearMoanings,
	kFlagHearGhost,
	kStatusLightSwitch,
	kFlagTakeAmChair,
	kUnusedFlag,
	kFlagTakeMessage,   // The armchair is under the painting
	kFlagTakeMessage_2,   // The message stuck behind the painting is taken
	kFlagSeeKeyInBasin,
	kFlagTakeKeyInBasin,
	kFlagOpenLibraryDoor,
	kFlagOpenBathRoom,
	kFlagLookChandelier,
	kFlagLookChandelier_2,
	kFlagUseRemovableWall,
	kFlagUseLiquorOnUrn,
	kFlagSmellKitchen,
	kFlagLookHatch,
	kFlagUseCellarStairs,
	kStatusKitchenHood,
	kFlagTakeMarmite,
	kFlagSearchDrawer,
	kStatusKitchenDrawerDescription,
	kFlagTakeCookingBook,
	kFlagTakeCorkscrew,
	kFlagTakeCookingBookPage,
	kFlagMissingGinger,
	kFlagSoupComplete,
	kFlagOpenWindow,
	kFlagUnkFlag,
	kFlagUnkFlag_0,
	kFlagUnkFlag_1,
	kFlagLookLadder,
	kFlagLookElectricBox,
	kFlagLookElectricBox_2,
	kStatusElectricLever,
	kFlagLookCircuitBreaker,
	kUnusedFlag_2,
	kFlagUseOnBottle,
	kFlagLookPicture,
	kFlagReachableBottles,
	kFlagTakeBottle,
	kFlagTakeLadder,
	kFlagFindEngravedText,
	kFlagCleanEngravedText,
	kFlagTranslateEngravedText,
	kFlagSearchBox,
	kFlagEmptyBox,
	kFlagChaliceTaken,
	kFlagStrangeNumbness,
	kFlagPaintingMoved,
	kFlagOpenSafe,
	kFlagGetMessageFragment,
	kFlagGetSilverCuttlery,
	kFlagTakeRemote,
	kFlagStartVCR,
	kFlagOpenFakeBook,
	kFlagSwitchVCR,
	kFlagExamineDuckPottery,
	kFlagTakeDuckPottery,
	kFlagOpenDuckPottery,
	kFlagSearchBathrobe,
	kFlagTakeHandkerchief,
	kFlagLookDictionnaries,
	kFlagTakeDictionnaries,
	kFlagLookBoatInBottle_1,
	kFlagLookBoatInBottle_2,
	kFlagFixPainting,
	kFlagUseClock,
	kFlagTakeAshtray,
	kFlagTakeKeyInVase,
	kFlagDungeonFirstDescription,
	kFlagUseBatteriesInDildo,
	kFlagLookDildo,
	kFlagUseDildo,
	kFlagTakeDildo,
	kFlagTakeEroticObject4,
	kFlagTakeEroticObject1,
	kFlagTakeEroticObject2,
	kFlagTakeEroticObject3,
	kFlagTakeEroticObject5,
	kFlagTakeLubricant,
	kFlagTakeFamiliarThing1,
	kFlagTakeFamiliarThing2,
	kFlagLookLibraryBook,
	kFlagGetMissingRecipePage,
	kFlagExamineStool,
	kFlagMoveStool,
	kFlagOpenBuffet,
	kFlagGetTurpentine,
	kFlagLookPaintings,
	kFlagGetParchment,
	kFlagLookMaevaPaintings1,
	kFlagLookMaevaPaintings2,
	kFlagCleanMaevaPaintings,
	kFlagLookUnnamedBook,
	kFlagSeeBustStria,
	kFlagUseStatueHead,
	kFlagUseBulb,
	kFlagChangeBulb,
	kCounterHearMaevaVoice1,
	kCounterHearMaevaVoice2,
	kFlagExamineStatuette,
	kFlagDescribeMaevaRoom,
	kFlagLookUnderBed,
	kFlagPutPaintingsOnWall,
	kFlagGetEnvelope,
	kFlagGetOrnament,
	kFlagGetClothInVase,
	kCounterUnknown,
	kFlagLookMasonryWork,
	kFlagGetMaevaTowel,
	kUnusedFlag_3,
	kFlagTakeSponge,
	kFlagTakeLeaf,
	kFlagTakeBathSalts,
	kFlagUseBathSalts,
	kFlagHearMaevaVoice_Bathroom,
	kFlagOpenCellarHatch,
	kFlagGetSilkOutfit,
	kFlagTakePerfume,
	kFlagUsePerfumeOnBulb,
	kFlagSlightlyOpenDoor,
	kFlagCompletelyOpenDoor,
	kFlagTakeMatchbox,
	kFlagOpenWardrobe,
	kFlagGiveSilkOutfit,
	kFlagLookDesk,
	kFlagGetPaperclip,
	kFlagOpenChest,
	kFlagLookMaevaPictures,
	kFlagFindPhotoDetail,
	kFlagMoveChest,
	kFlagUseOnArmours,
	kFlagGetKeyInHelm,
	kFlagGetPistols,
	kFlagCount
};

struct DefinedVar {
	Common::String _name;
	int _value;
};

class CastlxEngine : public Engine {
private:
	const ADGameDescription *_gameDescription;
	Common::RandomSource _rnd;

	// All three are 640x400, each game pixel (320x400) being doubled horizontally.
	// _surfaceV: visible VGA page. _surfaceF: hidden work page, holds the clean background.
	// _surfaceB: RAM copy of the visible page without the software mouse cursor.
	Graphics::Surface *_surfaceF, *_surfaceV;
	Graphics::Surface *_surfaceB;

	byte *_gstPtr;
	byte *_curGstPtr;
	byte *_song0;
	byte *_song1;
	uint32 _song0Size, _song1Size;
	Sound *_sound;
	int _lastFileSize;
	DisplayStringQueue _displayStringList[5];
	bool _roomChanged;         // Set by goRoom, stops the current room logic
	int _lastQueueSlot;        // Slot filled by the last setDisplayStringQueue call, -1 if none
	// Non-zero while an opcode is called from native code: parameters then come from the caller, not from the script
	int _nativeCallDepth;
	byte *_word2A302;
	byte *_backgroundImgPtr;
	byte *_gstEndPtr;
	byte _keyPressed[128];         // Indexed by PC scancode, like the original INT 9 handler
	byte _keyReleasePending[128];
	byte _keycode;                 // Scancode of the last key pressed, 0 once released
	byte _buttonReleasePending;
	OpcodeDic _opcodes[63];
	HardcodedLogic _hardcodedLogic[14];
	Label _label;
	int16 _mousePosX, _mousePosY;
	int16 _oldMousePosX, _oldMousePosY;
	int16 _mouseMinX, _mouseMaxX;
	int16 _mouseMinY, _mouseMaxY;
	uint32 _lastTimerMillis;
	uint64 _timerAccum;
	uint32 _lastPresentMillis;
	uint32 _lastRetraceMillis;
	uint32 _lastYieldMillis;
	DefinedVar _defineArray[16];
	int _paletteFctStart;
	int _paletteFctCounter;
	Common::String _filename;
	byte *_spritePtr[5];
	byte *_postGstSegment;
	byte _loadedPalette[768];
	byte _currentPalette[768];
	byte _fadePalette[768];
	byte _blendingCol1[3];
	byte _unkCol2[3];
	byte _blending1Map[256];
	int _flagEnableHotspots;
	int _mouseButtonStatus;
	// Copy rectangle, in 320x400 game coordinates. The original names them Min/Max but they are a position and a size
	int16 _opCopyY, _opCopyX;
	int16 _opCopyHeight, _opCopyWidth;
	// Rectangle of the last displayed message
	int16 _dirtyY, _dirtyX, _dirtyHeight, _dirtyWidth;
	byte _blitOpaqueOnce;           // Next sprite blit is opaque, next panel is cleared. Reset after use
	int _int8Counter3;
	int _int8SlowCounter2;          // +1 every 3 timer ticks
	uint32 _tickCount;
	byte _musicStarted;             // Set once the first music has been started
	byte _soundDisabled;            // F10 or ScummVM's "Mute all"
	int16 _songIndex;               // Song file being played: 0 = SONG0.OUT, 1 = SONG1.OUT
	byte _musicActive;              // The timer interrupt runs the sound driver
	byte _musicStopped;
	uint16 _musicCheckCounter;      // Ticks before the next "is the song still playing" check
	int16 _roomFileNumber;          // Number used in Ixx.IMG and Sxx.SPR
	byte _soundDevice;             // Returned by the driver init: 0 = PC speaker, 1 = AdLib, 2 = MPU-401
	byte _displayMessageRect;
	bool _meltDrip;                 // The screen melt alternates between two effects

	int16 _hotspotX, _hotspotY;
	int16 _hotspotWidth, _hotspotHeight;
	int16 _msgPosY, _msgPosX;   // Message position, 0/0 = near the hotspot
	int8 _hotspotHit;
	
	byte _selectedObjectFlags;      // Bit 7: an inventory object is selected
	byte _anyObjectSlot;          // Always 1: slot for addHotSpotUseObjectOn when any object can be used
	uint16 _messageDuration;
	uint16 _messageMaxLineLength;   // In characters

	bool _centerMessage;            // Center the message box on the given position
	SpriteCtrl _spriteCtrl;
	int16 _boundaryType;
	int16 _kitchenDrawerOpen;      // Kitchen drawer shown: only its objects are active
	uint16 _cellarLightLevel;      // Cellar palette level (0-256), bit 15 set once the fade-in is done
	byte _blitDissolveOnce;        // Next sprite blit on a random part of its pixels, see revealSprite
	int16 _dissolveLevel;          // A pixel is drawn when a random number in 0..level is 0
	int16 _blitBoundaryMinX, _blitBoundaryMinY, _blitBoundaryMaxX, _blitBoundaryMaxY;
	
	// Messages are named _r<room><action><object>, with _2, _3... for the other messages of the same object
	// Messages used in all rooms
	DisplMessage _txtNothingHappens;
	DisplMessage _txtTooManyObjects;
	DisplMessage _txtCannotTake;
	DisplMessage _txtNoEffect;
	DisplMessage _txtCannotGo;
	DisplMessage _txtNothingToSee;
	DisplMessage _txtSoundOff;
	DisplMessage _txtSoundOn;
	DisplMessage _txtOptions;
	DisplMessage _txtOptionLoad;
	DisplMessage _txtOptionSave;
	DisplMessage _txtOptionNewGame;
	DisplMessage _txtGameLoaded;
	DisplMessage _txtGameSaved;
	// Room 00: age check
	DisplMessage _r00InfoAgeQuestion;
	DisplMessage _r00InfoTooYoung;
	// Room 01: gate
	DisplMessage _r01LookStatue;
	DisplMessage _r01LookBust;
	DisplMessage _r01UseNipple;
	DisplMessage _r01LookGate;
	DisplMessage _r01ExitGate;
	DisplMessage _r01LookHouse;
	DisplMessage _r01LookAlley;
	DisplMessage _r01LookLawn;
	DisplMessage _r01LookShrub;
	DisplMessage _r01TakeSeeds;
	DisplMessage _r01TakeGravel;
	DisplMessage _r01LookOutbuildings;
	// Room 02: hall
	DisplMessage _r02InfoWakeUp;
	DisplMessage _r02InfoEnterHall;
	DisplMessage _r02InfoMoanings;
	DisplMessage _r02InfoGhost;
	DisplMessage _r02InfoLamentations;
	DisplMessage _r02UseSwitch;
	DisplMessage _r02UseSwitch_2;
	DisplMessage _r02LookSwitch;
	DisplMessage _r02LookArmchair;
	DisplMessage _r02TakeArmchair;
	DisplMessage _r02UseOnScaffold;
	DisplMessage _r02LookStairs;
	DisplMessage _r02ExitStairs;
	DisplMessage _r02LookKitchen;
	DisplMessage _r02ExitKitchen;
	DisplMessage _r02ExitOutside;
	DisplMessage _r02ExitDiningRoom;
	DisplMessage _r02LookPainting;
	DisplMessage _r02LookPainting_2;
	DisplMessage _r02LookPainting_3;
	DisplMessage _r02LookMessage;
	DisplMessage _r02TakeMessage;
	DisplMessage _r02TakeMessage_2;
	DisplMessage _r02LookMaevaPortrait;
	DisplMessage _r02LookBasin;
	DisplMessage _r02TakeBasin;
	DisplMessage _r02TakeMaevaPortrait;
	DisplMessage _r02TakePainting;
	DisplMessage _r02LookLibraryDoor;
	DisplMessage _r02ExitLibraryDoor;
	DisplMessage _r02UseOnLibraryDoor;
	DisplMessage _r02UseOnDoor;
	DisplMessage _r02LookMaevaRoomDoor;
	DisplMessage _r02ExitMaevaRoomDoor;
	DisplMessage _r02LookBedroomDoor;
	DisplMessage _r02ExitBedroomDoor;
	DisplMessage _r02ExitBedroomDoor_2;
	DisplMessage _r02LookBathroomDoor;
	DisplMessage _r02LookBathroomDoor_2;
	DisplMessage _r02ExitBathroomDoor;
	DisplMessage _r02UseOnBathroomDoor;
	DisplMessage _r02LookChandelier;
	DisplMessage _r02LookChandelier_2;
	DisplMessage _r02LookChandelier_3;
	DisplMessage _r02TakeChandelier;
	DisplMessage _r02LookWall;
	DisplMessage _r02UseWall;
	DisplMessage _r02LookUrn;
	DisplMessage _r02LookRecess;
	DisplMessage _r02UseOnUrn;
	DisplMessage _r02UseOnUrn_2;
	DisplMessage _r02InfoPotion;
	DisplMessage _r02UseOnUrn_3;
	DisplMessage _r02InfoNoExit;
	DisplMessage _r02InfoSpiritJourney;
	DisplMessage _r02InfoMaevaHorrified;
	DisplMessage _r02InfoDissociation;
	DisplMessage _r02InfoAwakening;
	DisplMessage _r02InfoCongratulations;
	DisplMessage _r02InfoCopyright;

	// Room 03: kitchen
	DisplMessage _r03InfoSmell;
	DisplMessage _r03LookHatch;
	DisplMessage _r03ExitHatch;
	DisplMessage _r03UseHatch;
	DisplMessage _r03LookSink;
	DisplMessage _r03LookStove;
	DisplMessage _r03UseOnStove;
	DisplMessage _r03UseOnStove_2;
	DisplMessage _r03LookWindow;
	DisplMessage _r03UseWindow;
	DisplMessage _r03LookHood;
	DisplMessage _r03UseHood;
	DisplMessage _r03InfoBut;
	DisplMessage _r03InfoObjectOnGrid;
	DisplMessage _r03LookObject;
	DisplMessage _r03TakeObject;
	DisplMessage _r03LookGrid;
	DisplMessage _r03LookPlant;
	DisplMessage _r03LookPot;
	DisplMessage _r03TakePot;
	DisplMessage _r03LookPans;
	DisplMessage _r03LookDrawer;
	DisplMessage _r03LookDrawer_2;
	DisplMessage _r03UseDrawer;
	DisplMessage _r03LookBook;
	DisplMessage _r03TakeBook;
	DisplMessage _r03LookCorkscrew;
	DisplMessage _r03TakeCorkscrew;
	DisplMessage _r03UseOnGrid;
	DisplMessage _r03UseOnPans;
	DisplMessage _r03UseOnPans_2;
	DisplMessage _r03LookPans_2;
	DisplMessage _r03ExitCellar;
	DisplMessage _r03ExitHall;
	DisplMessage _r03InfoTrashBinEmpty;
	DisplMessage _r03UseOnTrashBin;
	DisplMessage _r03UseOnTrashBin_2;
	DisplMessage _r03LookTrashBin;

	// Room 04: cellar
	DisplMessage _r04InfoDark;
	DisplMessage _r04InfoGhost;
	DisplMessage _r04InfoGhost_2;
	DisplMessage _r04InfoGhost_3;
	DisplMessage _r04LookGhostAura;
	DisplMessage _r04LookLadder;
	DisplMessage _r04TakeLadder;
	DisplMessage _r04LookBottle;
	DisplMessage _r04LookPillar;
	DisplMessage _r04LookPillar_2;
	DisplMessage _r04LookElectricBox;
	DisplMessage _r04UseElectricBox;
	DisplMessage _r04LookPillar_3;
	DisplMessage _r04UseLever;
	DisplMessage _r04UseLever_2;
	DisplMessage _r04LookBottles;
	DisplMessage _r04LookBottles_2;
	DisplMessage _r04LookBottles_3;
	DisplMessage _r04TakeBottle;
	DisplMessage _r04UseOnBottle;
	DisplMessage _r04TakeBottle_2;
	DisplMessage _r04LookBottle_2;
	DisplMessage _r04InfoPhotoCrumbles;
	DisplMessage _r04UseOnBottle_2;
	DisplMessage _r04LookBottles_4;
	DisplMessage _r04UseOnBottles;
	DisplMessage _r04LookBottles_5;
	DisplMessage _r04LookBottles_6;
	DisplMessage _r04TakeBottle_3;
	DisplMessage _r04LookRoom;
	DisplMessage _r04ExitRoom;
	DisplMessage _r04TakeLadder_2;
	DisplMessage _r04LookFloor;
	DisplMessage _r04UseOnFloor;
	DisplMessage _r04UseOnFloor_2;
	DisplMessage _r04LookFloor_2;
	DisplMessage _r04LookFloor_3;
	DisplMessage _r04LookCrate;
	DisplMessage _r04LookCrate_2;
	DisplMessage _r04TakeTools;
	DisplMessage _r04ExitKitchen;

	// Room 05: dining room
	DisplMessage _r05InfoMaeva;
	DisplMessage _r05InfoMaeva_2;
	DisplMessage _r05LookTable;
	DisplMessage _r05LookPlate;
	DisplMessage _r05LookPlate_2;
	DisplMessage _r05UseSoup;
	DisplMessage _r05InfoSoup;
	DisplMessage _r05InfoSoup_2;
	DisplMessage _r05LookCutlery;
	DisplMessage _r05TakeCutlery;
	DisplMessage _r05LookArmchair;
	DisplMessage _r05LookCup;
	DisplMessage _r05LookCup_2;
	DisplMessage _r05TakeCup;
	DisplMessage _r05LookCandelabra;
	DisplMessage _r05TakeCandelabra;
	DisplMessage _r05LookCandelabra_2;
	DisplMessage _r05TakeCandelabra_2;
	DisplMessage _r05UseOnCandelabra;
	DisplMessage _r05ExitLivingRoom;
	DisplMessage _r05ExitHall;
	DisplMessage _r05LookPainting;
	DisplMessage _r05LookPainting_2;
	DisplMessage _r05UsePainting;
	DisplMessage _r05LookSafe;
	DisplMessage _r05UseSafe;
	DisplMessage _r05UseOnSafe;
	DisplMessage _r05LookSafe_2;
	DisplMessage _r05UseSafe_2;
	DisplMessage _r05LookChandelier;
	DisplMessage _r05TakeChandelier;
	DisplMessage _r05LookMirror;

	// Room 06: living room
	DisplMessage _r06LookCushion;
	DisplMessage _r06LookClock;
	DisplMessage _r06TakeClock;
	DisplMessage _r06LookTv;
	DisplMessage _r06LookVcr;
	DisplMessage _r06LookVcr_2;
	DisplMessage _r06UseOnVcr;
	DisplMessage _r06UseTv;
	DisplMessage _r06UseTv_2;
	DisplMessage _r06UseVcr;
	DisplMessage _r06UseVcr_2;
	DisplMessage _r06LookBook;
	DisplMessage _r06UseBook;
	DisplMessage _r06UseOnVcr_2;
	DisplMessage _r06UseOnVcr_3;
	DisplMessage _r06LookPaintings;
	DisplMessage _r06LookPainting;
	DisplMessage _r06LookCandelabra;
	DisplMessage _r06TakeCandelabra;
	DisplMessage _r06LookDuck;
	DisplMessage _r06UseOnDuck;
	DisplMessage _r06LookDuck_2;
	DisplMessage _r06TakeDuck;
	DisplMessage _r06UseDuck;
	DisplMessage _r06LookHearth;
	DisplMessage _r06LookHearth_2;
	DisplMessage _r06ExitHearth;
	DisplMessage _r06LookBookcase;
	DisplMessage _r06LookBathrobe;
	DisplMessage _r06LookHandkerchief;
	DisplMessage _r06TakeHandkerchief;
	DisplMessage _r06LookDictionaries;
	DisplMessage _r06TakeDictionaries;
	DisplMessage _r06LookBottle;
	DisplMessage _r06TakeBottle;
	DisplMessage _r06LookPainting_2;
	DisplMessage _r06UsePainting;
	DisplMessage _r06UseClock;
	DisplMessage _r06UseOnClock;
	DisplMessage _r06LookAshtray;
	DisplMessage _r06TakeAshtray;
	DisplMessage _r06LookVase;
	DisplMessage _r06TakeVase;
	DisplMessage _r06LookVase_2;
	DisplMessage _r06ExitDiningRoom;
	DisplMessage _r06LookVase_3;
	DisplMessage _r06LookHalogenLamp;
	DisplMessage _r06UseOnTv;
	DisplMessage _r06UseOnVcr_4;

	// Room 07: dungeon
	DisplMessage _r07InfoRoom;
	DisplMessage _r07LookBrazier;
	DisplMessage _r07LookTortureBench;
	DisplMessage _r07LookChains;
	DisplMessage _r07LookHooks;
	DisplMessage _r07UseStrapOn;
	DisplMessage _r07UseOnStrapOn;
	DisplMessage _r07LookStrapOn;
	DisplMessage _r07UseStrapOn_2;
	DisplMessage _r07TakeStrapOn;
	DisplMessage _r07LookVibrator;
	DisplMessage _r07LookVibrator_2;
	DisplMessage _r07LookVibrator_3;
	DisplMessage _r07LookVibrator_4;
	DisplMessage _r07LookGadget;
	DisplMessage _r07LookStrapOn_2;
	DisplMessage _r07TakeStrapOn_2;
	DisplMessage _r07LookLingerie;
	DisplMessage _r07LookBottle;
	DisplMessage _r07TakeLubricant;
	DisplMessage _r07TakeEroticObject;
	DisplMessage _r07TakeEroticObject_2;
	DisplMessage _r07TakeEroticObject_3;
	DisplMessage _r07ExitSecretPassage;
	DisplMessage _r07LookDoor;

	// Room 08: library
	DisplMessage _r08InfoVoice;
	DisplMessage _r08LookPortrait;
	DisplMessage _r08LookBust;
	DisplMessage _r08LookPaintings;
	DisplMessage _r08LookBookcase;
	DisplMessage _r08LookBookcase_2;
	DisplMessage _r08LookBook;
	DisplMessage _r08LookPage;
	DisplMessage _r08UseOnPage;
	DisplMessage _r08LookPage_2;
	DisplMessage _r08LookStepladder;
	DisplMessage _r08UseStepladder;
	DisplMessage _r08UseStepladder_2;
	DisplMessage _r08LookSideboard;
	DisplMessage _r08UseOnSideboard;
	DisplMessage _r08LookSideboard_2;
	DisplMessage _r08LookSideboard_3;
	DisplMessage _r08LookPainting;
	DisplMessage _r08LookPainting_2;
	DisplMessage _r08LookLectern;
	DisplMessage _r08LookLectern_2;
	DisplMessage _r08LookPortrait_2;
	DisplMessage _r08LookPortrait_3;
	DisplMessage _r08LookPortrait_4;
	DisplMessage _r08UseOnPortrait;
	DisplMessage _r08LookBookcase_3;
	DisplMessage _r08LookNotebook;
	DisplMessage _r08LookStatuette;
	DisplMessage _r08TakeBust;
	DisplMessage _r08UseOnBust;
	DisplMessage _r08LookBustHead;
	DisplMessage _r08UseBustHead;
	DisplMessage _r08LookTrapdoor;
	DisplMessage _r08UseTrapdoor;
	DisplMessage _r08UseLamp;
	DisplMessage _r08UseOnLamp;
	DisplMessage _r08LookLamp;
	DisplMessage _r08LookLamp_2;
	DisplMessage _r08UseOnLamp_2;
	DisplMessage _r08ExitHall;

	// Room 09: Maeva's bedroom
	DisplMessage _r09InfoRoom;
	DisplMessage _r09InfoMaeva;
	DisplMessage _r09LookBed;
	DisplMessage _r09LookWall;
	DisplMessage _r09LookUnderBed;
	DisplMessage _r09UseOnWall;
	DisplMessage _r09LookPainting;
	DisplMessage _r09LookWardrobe;
	DisplMessage _r09LookSofa;
	DisplMessage _r09LookCushion;
	DisplMessage _r09LookCushion_2;
	DisplMessage _r09LookCushion_3;
	DisplMessage _r09LookBedsideTable;
	DisplMessage _r09LookBedsideTable_2;
	DisplMessage _r09LookVase;
	DisplMessage _r09LookVase_2;
	DisplMessage _r09LookVase_3;
	DisplMessage _r09LookEiderdown;
	DisplMessage _r09LookWindow;
	DisplMessage _r09ExitHall;

	// Room 10: bathroom
	DisplMessage _r10InfoMasonry;
	DisplMessage _r10LookBath;
	DisplMessage _r10LookTowel;
	DisplMessage _r10LookTowel_2;
	DisplMessage _r10TakeTowel;
	DisplMessage _r10LookSponge;
	DisplMessage _r10TakeSponge;
	DisplMessage _r10LookPlant;
	DisplMessage _r10LookPlant_2;
	DisplMessage _r10LookBathSalts;
	DisplMessage _r10TakeBathSalts;
	DisplMessage _r10UseOnBath;
	DisplMessage _r10UseOnBath_2;
	DisplMessage _r10LookTap;
	DisplMessage _r10LookHatch;
	DisplMessage _r10LookHatch_2;
	DisplMessage _r10ExitAttic;
	DisplMessage _r10ExitAttic_2;
	DisplMessage _r10UseOnHatch;
	DisplMessage _r10UseOnHatch_2;
	DisplMessage _r10ExitHall;
	DisplMessage _r10LookMaeva;
	DisplMessage _r10LookPaintings;
	DisplMessage _r10LookMirror;
	DisplMessage _r10LookWashbasin;
	DisplMessage _r10LookDuck;
	DisplMessage _r10LookStool;
	DisplMessage _r10LookLamp;
	DisplMessage _r10LookChestOfDrawers;

	// Room 11: first guest bedroom
	DisplMessage _r11InfoMaeva;
	DisplMessage _r11LookAshtray;
	DisplMessage _r11LookPerfume;
	DisplMessage _r11TakePerfume;
	DisplMessage _r11LookLamp;
	DisplMessage _r11TakeLamp;
	DisplMessage _r11LookFlowers;
	DisplMessage _r11LookBed;
	DisplMessage _r11LookPhoto;
	DisplMessage _r11UseOnLamp;
	DisplMessage _r11ExitHall;
	DisplMessage _r11LookPainting;
	DisplMessage _r11LookLamp_2;
	DisplMessage _r11LookBedsideTable;
	DisplMessage _r11LookChestOfDrawers;
	DisplMessage _r11LookCushions;
	DisplMessage _r11LookMaeva;

	// Room 12: second guest bedroom
	DisplMessage _r12LookDoor;
	DisplMessage _r12UseDoor;
	DisplMessage _r12UseDoor_2;
	DisplMessage _r12ExitDoor;
	DisplMessage _r12ExitHall;
	DisplMessage _r12LookMatchbox;
	DisplMessage _r12TakeMatchbox;
	DisplMessage _r12LookWardrobe;
	DisplMessage _r12UseWardrobe;
	DisplMessage _r12LookWardrobe_2;
	DisplMessage _r12UseOnWardrobe;
	DisplMessage _r12LookLamp;
	DisplMessage _r12LookWindow;
	DisplMessage _r12LookDesk;
	DisplMessage _r12TakePaperclip;
	DisplMessage _r12LookPaperclip;
	DisplMessage _r12LookSeat;

	// Room 13: attic
	DisplMessage _r13LookPainting;
	DisplMessage _r13LookChest;
	DisplMessage _r13TakeChest;
	DisplMessage _r13UseOnChest;
	DisplMessage _r13LookAlbums;
	DisplMessage _r13LookAlbums_2;
	DisplMessage _r13LookAlbums_3;
	DisplMessage _r13LookAlbums_4;
	DisplMessage _r13UseOnAlbums;
	DisplMessage _r13InfoPhotoDetail;
	DisplMessage _r13UseChest;
	DisplMessage _r13LookArmours;
	DisplMessage _r13UseOnArmours;
	DisplMessage _r13LookBeams;
	DisplMessage _r13LookHelm;
	DisplMessage _r13UseHelm;
	DisplMessage _r13ExitHatch;
	DisplMessage _r13LookWindow;
	DisplMessage _r13LookCeilingLight;
	DisplMessage _r13LookTrunk;
	DisplMessage _r13LookCases;
	DisplMessage _r13TakePistols;

	bool _ageChecked;
	int8 _flags[kFlagCount];
	int _pendingRoom;              // Room of a loaded game, entered at the next GAME opcode
	byte _inventorySavedPalette[768];
	byte *_savedSpriteBank2;
	int16 _selectedObjectId;        // Inventory index of the selected object
	byte _savedPalette[768];

	byte _inventory[62];
	byte _trashbin[62];
	int _messageType;              // Selected action: 0 take, 1 activate, 2 go to, 3 examine, 4 inventory, 5 options, -1 none

	// Action menu
	int16 _actionMenuY, _actionMenuX;
	int16 _actionMenuMode;         // 0 normal, 1 inventory object, 2 trash bin
	int16 _lastActionShown;
	int16 _hoveredActionBox;
	Common::String _hotspotName;

	
	int skipNoiseInString(byte **bufferPtr);
	void skipEndOfLine(byte **buffer);
	int parseString(byte **buffer);
	Common::String copyBuffer(byte **srcBuffer);
	void waitRetrace();
	void setPartialPalette(byte *palette);
	void fadeToBlack();
	void fadeFromBlack(byte *palPtr);
	void loadImgFile(Common::String &filename);
	void loadImgToSurface(byte *imgBuffer, Graphics::Surface *surface);
	void createTransparencyMapping();
	void eraseMessage(DisplayStringQueue &entry);
	void resetDisplayStringList();
	void initMessages();
	void handleInventory();
	void blackOutPalette();
	void setPaletteFrom(const byte *src);
	void loadFullScreenImage(const Common::String &filename);
	void loadInventorySprites();
	void unloadInventorySprites();
	void drawInventoryObjects();
	int getInventoryObjectAtMouse();
	void examineInventoryObject(int objectId);
	void showObjectImage(int image);
	void checkOpenInventory();
	void handleSoundOnOff();
	bool checkHotspot(int ax, int bx, int cx, int dx);
	bool setDisplayStringQueue(int16 di, int16 cx, int16 dx, Common::String message, DisplMessage *bp);
	void pickMessagePosition(int16 width, int16 &y, int16 &x);
	void getMessagePosition(DisplMessage *message, int16 &y, int16 &x);
	void drawMessageText(Graphics::Surface *surface, const Common::String &text, int16 x, int16 y, byte color);
	void drawMessage(byte width, const Common::String &text, int16 cx, int16 dx);
	void drawMessageBox(int16 y, int16 x, int16 height, int16 width);
	void showMessage(byte width, const Common::String &text, int16 cx, int16 dx);
	void showCenteredMessage(byte width, const Common::String &text, int16 cx, int16 dx);
	void addHotSpotLook(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message);
	void addHotSpotUse(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message);
	void addHotSpotUseObjectOn(int16 ax, int16 bx, int16 cx, int16 dx, DisplMessage *message, byte *slot);
	bool isMessageDisplayed() const;
	void waitSlowTicks(int count);
	void waitForInput();
	void waitForClick();
	void fadePaletteStep(int level);
	void setScaledPalette(const byte *src, int level);
	void setNegativeGrayPalette();
	void fadeToRedPalette();
	void initRoomCommon(bool fadeIn = true);
	void leaveHall(int room);
	void takeEroticObject();
	void maevaPaintingAnimation();
	void candelabraVision();
	void mirrorVision();
	void maevaVision();
	void waitTicksOrInput(int ticks);
	void cellarLightStep();
	void fadeCellarLight(int target);
	void cellarGhostMission(bool fromAura);
	void revealSprite(int idx);
	void playMissionSong();
	void hlKitchenDrawer();
	void drawKitchenDrawer();
	void waitMessageOrInput();
	void handleTrashBin();
	void drawTrashBinObjects();
	int getTrashBinObjectAtMouse();
	int countTrashBinObjects() const;
	bool drinkPotion();
	void endGame();
	void gameOver();
	void resetGameState();
	void displayExit(int ax, int bx, int cx, int dx, byte scancode, DisplMessage *message);
	void addHotSpotTake(int ax, int bx, int cx, int dx, DisplMessage *message, byte *inventory);
	int countInventoryObjects() const;
	void setBackgroundHotspot();
	void opCopySurface(Graphics::Surface *src, Graphics::Surface *dest);
	void setCopyRect(int16 y, int16 x, int16 height, int16 width);
	void parseCopyRect(byte **buffer);
	void clearDirtyRect();
	void setSpriteBlitBoundaries(int16 type);
	bool getSpriteHeader(int16 bank, int16 spriteId, byte **data, int16 &posY, int16 &posX, int16 &height, int16 &width);
	void blitSpriteCtrlOnSurfaceF(SpriteCtrl * spriteCtrl);
	void setSpriteCtrlAndBlitOnSurfaceF(int16 ax, int16 bx, int16 cx, uint16 dx);
	void setSpriteCtrlAndBlitOnSurfaceV(int16 ax, int16 bx, int16 cx, int16 dx);
	int getRandom(int max);
	void cleanEvents();
	void updateTimers();
	void presentScreen(bool force);
	void pollInput();
	bool isAnyKeyPressed() const;
	static byte keycodeToScancode(Common::KeyCode keycode);
	void initDisplayMode();
	void switchSurfaceBuffers();
	void initMouse(int16 minX, int16 minY, int16 width, int16 height);
	void setMousePosition(int16 cx, int16 dx);
	void getMouseStateClipped();
	void displayMouseText(DisplMessage *message);
	int getNewMessageType(int &hovered);
	void displayActionString();
	void closeActionMenu();
	void setMouseMinMax(int16 minX, int16 minY, int16 width, int16 height);
	void moveActionMenu();
	void eraseMenuMoveGuides();
	void fillRect(Graphics::Surface *surface, int16 y, int16 x, int16 height, int16 width, byte color);
	void blendRect(Graphics::Surface *surface, int16 y, int16 x, int16 height, int16 width);
	void drawHorLine(Graphics::Surface *surface, int16 y, int16 x, int16 length, byte color);
	void drawVertLine(Graphics::Surface *surface, int16 y, int16 x, int16 length, byte color);
	void drawPanelV(int16 y, int16 x, int16 height, int16 width);
	void drawFrameV(int16 y, int16 x, int16 height, int16 width);
	void drawCenteredTextV(const Common::String &text, int16 y);

	void eraseMouseCursor();
	void displayInfoMessage(DisplMessage *info_message, uint16 cx, uint16 dx);
	void hideInfoMessage(DisplMessage *info_message);
	void showMessageNearHotspot(DisplMessage *message);
	void eraseAllMessages();
	void showFrame();
	void drawRoomSpriteAndShow(int idx);
	void playSoundEffect(int id);
	void showDefaultActionMessage();
	void handleOptionsMenu();
	int getOptionsMenuClick();
	void restartGame();
	void screenMelt();
	void goRoom(int id);

	
	void opLOADIMG(byte **buffer);
	void opLOADIMG();
	void opEXIT(byte **buffer);
	void opTEMPO(byte **buffer);
	void opOTEPALETTE(byte **buffer);
	void opOTEPALETTE(int start, int end);
	void opMETPALETTE(byte **buffer);
	void opDEF(byte **buffer);
	void opNAME(byte **buffer);
	void opIF(byte **buffer);
	void opLabel(byte **buffer);
	void opJUMP(byte **buffer);
	void opCALL(byte **buffer);
	void opRETURN(byte **buffer);
	void opUNCALL(byte **buffer);
	void opKEY(byte **buffer);
	void opRESO(byte **buffer);
	void opTIMER(byte **buffer);
	void opWAIT(byte **buffer);
	void opTIMEPLAY(byte **buffer);
	void opPLAYFLI(byte **buffer);
	void opPLAYFLX(byte **buffer);
	void opCLIPPLAY(byte **buffer);
	void opAFFMOUSEV(byte **buffer);
	void opAFFMOUSEF(byte **buffer);
	void opVBL(byte **buffer);
	void opDummy(byte **buffer);
	void opOPENFLI(byte **buffer);
	void opOPENFLX(byte **buffer);
	void opENDPLAY(byte **buffer);
	void opSETMOUSE(byte **buffer);
	void opCLIPMOUSE(byte **buffer);
	void opLOAD(byte **buffer);
	void opLOADSPR(byte **buffer);
	void opLOADSPR(int index);
	void opPAUSE(byte **buffer);
	void opRAZSPR(byte **buffer);
	void opRAZSPR(int index);
	void opPALNOIR(byte **buffer);
	void opLOADPALETTE(byte **buffer);
	void opLOADPALETTE(int index);
	void opSETPLAY(byte **buffer);
	void opCLOSEPLAY(byte **buffer);
	void opPALETTE(byte **buffer);
	void opSETCOLORPLAY(byte **buffer);
	void opSWITCH(byte **buffer);
	void opMODEPLAY(byte **buffer);
	void opINCRUSTIMGV(byte **buffer);
	void opINCRUSTIMGF(byte **buffer);
	void opCOPYVF(byte **buffer);
	void opCOPYVF(int16 y, int16 x, int16 height, int16 width);
	void opCOPYFV(byte **buffer);
	void opCOPYFV(int16 y, int16 x, int16 height, int16 width);
	void opCOPYVB(byte **buffer);
	void opCOPYVB(int16 y, int16 x, int16 height, int16 width);
	void opCOPYFB(byte **buffer);
	void opCOPYFB(int16 y, int16 x, int16 height, int16 width);
	void opCOPYBV(int16 y, int16 x, int16 height, int16 width);
	void opCOPYBV(byte **buffer);
	void opCOPYBF(byte **buffer);
	void opCOPYBF(int16 y, int16 x, int16 height, int16 width);
	void opAFFSPRITEV(byte **buffer);
	void opAFFSPRITEF(byte **buffer);
	void opAFFSPRITEF(int ax, int bx, int cx, int dx);
	void opMODESPRITE(byte **buffer);
	void opCLEARV(byte **buffer);
	void opCLEARF(byte **buffer);
	void opOTEPAL(byte **buffer);
	void opMETPAL(byte **buffer);
	void opREADMOUSE(byte **buffer);
	void opGAME(byte **buffer);
	void opTRANSV(byte **buffer);
	void opTRANSF(byte **buffer);
	void opTRANSPARENCE(byte **buffer);

	void stopMusic();
	void startMusic(int songIndex);
	void setMusicActive(byte active);
	void loadBackgroundAndSprites();
	void drawRoomSprite(int param);

	void initRoom00();
	void initRoom01();
	void initRoom02();
	void initRoom03();
	void initRoom04();
	void initRoom05();
	void initRoom06();
	void initRoom07();
	void initRoom08();
	void initRoom09();
	void initRoom10();
	void initRoom11();
	void initRoom12();
	void initRoom13();

	void hlInit();
	void hlGate();
	void hlHall();
	void hlKitchen();
	void hlCellar();
	void hlDiningRoom();
	void hlLivingRoom();
	void hlDungeon();
	void hlLibrary();
	void hlMaevaRoom();
	void hlBathroom();
	void hlBedroom1();
	void hlBedroom2();
	void hlAttic();
	
	byte *loadFile(Common::String &filename);
	void setDisplayStringQueueIdTo0();
	void initOpcodes();
	void initHardcodedLogic();
	void loadGst(int fileNumber);
	void checkExit();
	void handlePauseKey();
	void handleGst(byte **buffer);

protected:
	// Engine APIs
	Common::Error run() override;
	void syncSoundSettings() override;

public:
	Graphics::Screen *_screen = nullptr;

	CastlxEngine(OSystem *syst, const ADGameDescription *gameDesc);
	~CastlxEngine() override;

	uint32 getFeatures() const;

	/**
	 * Returns the game Id
	 */
	Common::String getGameId() const;

	/**
	 * Gets a random number
	 */
	uint32 getRandomNumber(uint maxNum) {
		return _rnd.getRandomNumber(maxNum);
	}

	bool hasFeature(EngineFeature f) const override {
		return
		    (f == kSupportsLoadingDuringRuntime) ||
		    (f == kSupportsSavingDuringRuntime) ||
		    (f == kSupportsReturnToLauncher);
	};

	bool canLoadGameStateCurrently(Common::U32String *msg) override;
	bool canSaveGameStateCurrently(Common::U32String *msg) override;

	/**
	 * Uses a serializer to allow implementing savegame
	 * loading and saving using a single method
	 */
	Common::Error syncGame(Common::Serializer &s);

	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override {
		Common::Serializer s(nullptr, stream);
		return syncGame(s);
	}
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override {
		Common::Serializer s(stream, nullptr);
		return syncGame(s);
	}
	Common::Error saveGameState(int slot, const Common::String &desc, bool isAutosave = false) override;
	void pauseEngineIntern(bool pause) override;

	// The screen as it was when the Options menu opened, for the savegame thumbnail
	Graphics::Surface _menuScreenCopy;
	byte _menuPaletteCopy[768];
};

extern CastlxEngine *g_engine;
#define SHOULD_QUIT ::Castlx::g_engine->shouldQuit()

} // End of namespace Castlx

#endif // CASTLX_H
