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

#ifndef WW_DARKHALF_DH_GAME_H
#define WW_DARKHALF_DH_GAME_H

#include "common/keyboard.h"
#include "common/str.h"
#include "ww/game.h"
#include "ww/darkhalf/dh_staticdata.h"

namespace Common {
class File;
class Serializer;
}

namespace Graphics {
struct Surface;
}

namespace WW {

class GFTFont;
class GxlArchive;
class WWSurface;

namespace DarkHalf {

// Verbs, then the buttons and function keys
enum {
	kVerbLook = 0,
	kVerbWalkTo = 1,
	kVerbOpen = 2,
	kVerbClose = 3,
	kVerbUse = 4,
	kVerbSearch = 5,
	kVerbPickUp = 6,
	kVerbPush = 7,
	kVerbPull = 8,
	kVerbTalkTo = 9,
	kVerbTravelTo = 10,
	kVerbGiveTo = 11,
	kVerbInv = 12,
	kVerbMenu = 13,
	kVerbToggleMusic = 20,
	kVerbToggleSound = 21
};

enum {
	kInputLeftClick = 2,
	kInputRightClick = 4
};

// Event built by pollInput, as in the original
struct InputEvent {
	uint16 flags = 0;	// kInputLeftClick, kInputRightClick
	int x = 0, y = 0;
	int key = 0;		// ASCII code, or 100 + scan code for the function keys
};

// A step of Thad's walk (walkCalcPath)
struct WalkPoint {
	int16 direction;			// Sprite direction (0-5)
	int16 x, y;
	bool isBehindStaticObjects;	// kStaticObjectGrid is set at this position
};

const int kWalkPointsCount = 36;		// The path search stops at depth 35

struct InventoryItem {
	Common::String name;
	Common::String iconName;
	int16 locationId = 0;
};

class GameDarkHalf : public Game {
	friend class WW::Game;

protected:
	GameDarkHalf(WWEngine *vm) : Game(vm) {}

public:
	~GameDarkHalf() override;

	void run() override;

private:
	// Resources loaded by initDHEngine
	GxlArchive *_kua00Gxl = nullptr;
	GFTFont *_font = nullptr;
	WWSurface *_backgroundSurface = nullptr;			// Room background (320x132)
	WWSurface *_workSurface = nullptr;					// Background with the sprites drawn over it (320x132)
	WWSurface *_verbSprites[kVerbsCount] = {};			// w<verb>.pcx
	WWSurface *_verbSpritesU[kVerbsCount] = {};			// u<verb>.pcx
	WWSurface *_standingSprites[6] = {};				// s<direction>thad.pcx
	WWSurface *_walkingSprites[6][4] = {};				// w<direction>thad<1-4>.pcx
	InventoryItem _inventoryItems[kInventoryItemsCount];

	// Static room objects. Writable copy of kStaticRoomObjects: the original changes some of them during the game
	StaticRoomObject _staticRoomObjects[kWalkRoomCount][kStaticRoomObjectsPerRoom] = {};
	WWSurface *_staticRoomObjectSprites[kStaticRoomObjectsPerRoom] = {};
	int _staticRoomObjectsCount = 0;

	// Game state
	int _roomNumber = -1;
	int _thadX = 0, _thadY = 0;
	int _thadDirection = 0;
	int _verbNumber = -1;

	// Game state flags. Their bits will get names as their meaning is found
	uint16 _gameFlags0 = 0;
	uint16 _gameFlags1 = 0x4000;
	uint16 _gameFlags2 = 0;
	uint16 _gameFlags3 = 0;
	uint16 _gameFlags4 = 0;
	uint16 _gameFlags5 = 0;		// Bits 0x1 (music off) and 0x2 (sound off) are handled by the engine (_isMusicEnabled, _isSoundEnabled)
	uint16 _gameFlags6 = 0;
	uint16 _gameFlags7 = 0;
	bool guess_copsCatchPending = false;
	int _chapter = 1;
	int16 _moneyAmount = 0;			// Thad's money in dollars (kItemMoney)
	int16 _bartenderQuestionsAsked[3] = {};		// Questions 1 to 3 asked to the bartender
	int16 _kidTalkCount = 0;					// Times Thad talked to the kid of the photo store, from chapter 3
	int16 _vaseWaterCount = 0;		// Times water was poured in Miriam's vase (2: the bird whistle comes up)
	int16 _quarterCount = 0;		// Number of quarters (kItemQuarters)
	bool _isInDialog = false;
	Common::String _dialogFilename;
	GxlArchive *_kfa03Gxl = nullptr;	// Faces of the interrogations
	bool _isSaveLoadAllowed = false;		// Between two actions in the game loop, and from the game menu
	bool _isRoomRefreshPending = false;		// Set when a savegame is loaded with the ScummVM dialog
	Graphics::Surface *_menuScreenCopy = nullptr;	// The screen without the game menu, used for the thumbnails
	WWSurface *_animationSprites[3] = {};	// Frames of the room animation (digger in room 7, bartender in room 2)
	int _animationFrame = 0;
	uint32 _animationLastTime = 0;
	GxlArchive *_kea02Gxl = nullptr;	// Faces of the ending
	int _endingStage = 0;				// Series of frames of the ending ('a' + stage - 1)
	Common::String _endingGeorgeFrames[4];
	Common::String _endingThadFrames[4];
	int _dialogTextX = 0, _dialogTextY = 0;
	int _dialogTextId = 0;						// First text displayed by displayDialog
	int _dialogHighlightedChoice = 0;			// Highlighted choice (1 to 3), 0 when no choice is displayed
	const int16 *_dialogChoices = nullptr;
	int _dialogChoice2Y = 0, _dialogChoice3Y = 0;	// Top of the second and third choices
	int16 guess_townMapLocations[6] = {};	// Set to 1 by the events that make a place reachable from the town map (nhouse.pcx), tested by guess_townMap
	int16 _roomObjectRooms[kRoomObjectsCount] = {};		// Writable copy of the room numbers of kRoomObjects
	bool _isInventoryOpen = false;
	int16 _inventoryBottomY = 20;				// Bottom of the inventory icons: 20 pixels per row
	int16 _inventorySlots[kInventoryItemsCount] = {};	// Item of each inventory icon, -1 for none

	// Interface
	WWSurface *_textAreaSurface = nullptr;			// Copy of the text area of the interface (46,133)-(269,158)
	int _textLine = 0;								// Line of the text area where the next text goes
	int _hoverVerb = -1;							// Verb (or button) under the mouse
	int _previousHoverVerb = -1;
	int _hoverVerbRowY = 179;						// y of the highlighted verb sprite

	// Hotspot under the mouse
	int _hotspotTextId = -1;
	Common::String _hotspotName;
	// Walk
	int _walkDestX = 0, _walkDestY = 0;
	WalkPoint _walkPoints[kWalkPointsCount] = {};
	// Cells where the path search failed. The original index is off by one: see walkIsCellVisited
	byte _walkVisitedCells[1 + 10 * 32] = {};

	int _hotspotDirection = 0;
	int _hotspotWalkX = 0, _hotspotWalkY = 0;
	bool _isSecondObjectMode = false;				// "use X with..."
	int _firstObjectId = -1;
	int _secondObjectTextX = 0;						// x of the second object in the text area

	void initGame();
	void cleanupGame();
	void gameLoop();
	void gameMenu();
	void redrawRoomOrCloseup();
	void saveLoadMenu(bool load);
	bool displaySavegameSlot(int slot);
	void syncSavegame(Common::Serializer &s);
	bool writeSavegame(int slot, const Common::String *desc);
	bool readSavegame(int slot);
	bool canSaveLoadGameStateCurrently() override;
	Common::Error saveGameState(int slot, const Common::String &desc) override;
	Common::Error loadGameState(int slot) override;
	void initMouseCursor();
	void loadVerbMenuSprites();
	void initSprites();
	void initInventoryItems();

	void refreshBackground(int roomNumber, int thadX, int thadY, int thadDirection, bool fade);
	void roomEvents(int previousRoomNumber);
	void r16_waitressComes();
	void r11_beeperRings();
	void r0_copsComeIn(int interrogation);
	void r0_interrogation(int interrogation);
	void r0_animateInterrogation(int duration, const char *sequence);
	void r0_interrogationHomer();
	void r0_interrogationFred();
	void r0_interrogationMiriam();
	void r0_interrogationMiriamEnd();
	void r0_lizComesIn();
	void cutsceneMeanwhileRick();
	void r3_startEnding();
	void r3_georgeWalksIn();
	void r3_georgeWalksOut();
	void endingWriteWithGeorge();
	void endingAnimateGeorge(int count);
	void endingAnimateThad(int count);
	void endingDrawFaces();
	void endingGeorgeWrites();
	void endingNextStage();
	void endingStall(int stallCount);
	void endingNewPencil();
	void gameOverThadKilled();
	void endingFinalCutscene();
	void r5_talkToReggie();
	void r5_talkToReggieAgain();
	void r5_phoneRingsAtReggie();
	void r5_reggieGivesDisguise();
	void r5_reggieComesIn();
	void r5_reggieLeaves();
	void r5_animateReggieTalking(int duration, const char *sequence);
	void cutsceneMeanwhileLiz();
	void r27_talkToDoctor();
	void r27_animateDoctorTalking(int duration, const char *sequence);
	void r27_doctorLeaves();
	int loadStaticRoomObjects(GxlArchive *roomGxl);
	void unloadStaticRoomObjects();

	int getThadScaleFromY(int y) const;
	bool isStaticObjectGridSet(int x, int y) const;
	void displayCharacterSpriteAction(int direction, int action);
	void drawThadSprite(WWSurface *roomSurface, const Graphics::Surface *sprite, int x, int y);
	void drawStaticRoomObjects(WWSurface *roomSurface);

	// Walk
	bool testGrid(const uint16 grid[][10][2], int x, int y) const;
	bool walkIsPixelWalkable(int x, int y) const;
	bool walkAdjustDestPoint(int x, int y);
	int walkGetDirection(int deltaX, int deltaY) const;
	byte *walkGetVisitedCell(int x, int y);
	bool walkStep(int &x, int &y, int step, int pointsCount);
	void walkSetPoint(int x, int y, int step, int pointIndex);
	int walkCalcPath(int x, int y, int previousStep, int depth);
	void walkAdjustDestPerRoom(int &x, int &y) const;
	bool walkTo(int destX, int destY);

	// Rooms
	void refreshRoomBackgroundProc(GxlArchive *roomGxl, int previousRoomNumber);
	void drawRoomImage(GxlArchive *roomGxl, const char *filename, int x, int y);
	void drawRoomImageTransparent(GxlArchive *roomGxl, const char *filename, int x, int y);
	void r7_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r8_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r9_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r18_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r10_15_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r12_19_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r12_setMailboxStaticObject(bool isOpen);
	void r14_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r16_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r26_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r27_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r2_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r5_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r13_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r21_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r1_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r3_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r20_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r28_refreshRoomBackground_proc(GxlArchive *roomGxl, int previousRoomNumber);
	void r0_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r4_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r22_refreshRoomBackground_proc(GxlArchive *roomGxl, int previousRoomNumber);
	void r23_refreshRoomBackground_proc(GxlArchive *roomGxl);
	void r25_refreshRoomBackground_proc(GxlArchive *roomGxl, int previousRoomNumber);
	void guess_resetTownMapLocations();

	// dh_townmap.cpp
	void guess_townMap();

	// dh_dialogs.cpp
	void beginDialog(const char *filename);
	void endDialog();
	void displayDialog(int textId, bool append, int highlightedChoice, bool skipPrefix, const int16 *choices, int colorIndex);
	int selectDialogChoice(const int16 *choices);
	void highlightDialogChoice(int choice);
	void drawDialogText(Common::File &fd, int colorIndex);
	void guess_showDialogMessage(int textId, int seconds);
	void gameOverArrested(int reason);

	// dh_verbs.cpp
	bool handleLookCloseup();
	void displayFullScreenCloseup(const char *filename, int x, int y);
	void toggleInventory();
	void r0_copsCatchThadSneakingOut();
	void phoneRings();
	void r26_lookAtBook();
	void r6_r7_r30_handleVerb();
	void r7_openCloseShedDoor(bool open);
	void r7_talkToDigger();
	void r7_displayDiggerWalking(GxlArchive *kra07Gxl, int frame);
	void r30_pickUpRopeOrFlashlight(bool isRope);
	void r9_handleVerb();
	void r9_searchForCamera();
	void r10_r11_r17_r18_handleVerb();
	void r10_r11_openPhoneBooth();
	void r10_r11_usePhone();
	void displayCloseupPicture(const char *filename);
	void r12_r19_handleVerb();
	void r12_r19_openCloseMailbox(bool open);
	void r12_r19_putPistolInMailbox(bool put);
	void r12_r19_pullTreeBranch();
	void r2_handleVerb();
	void r2_pickUpStein();
	void r2_talkToBartender();
	void r2_animateBartenderTalking(int duration, const char *sequence);
	void r2_loadBartenderAnimation();
	void r2_animateBartender();
	void r7_loadDiggerAnimation();
	void r7_animateDigger();
	void freeAnimationVirtuals(int count);
	void playLipSyncAnimation(const char *libName, const char *const *frames, int frameCount, int x, int y, int duration, const char *sequence);
	void r16_handleVerb();
	void r16_pickUpGlass();
	void r16_pickUpQuartersOrLighter(bool isQuarters);
	void r16_lightCigaretteButt();
	void r16_moveCushion(bool lift);
	void r16_sitInBooth(bool sit);
	void r16_writeInTrance();
	void displayBackground();
	void r5_r8_handleVerb();
	void r5_climbOutWindow();
	void r5_putOnDisguise();
	void r5_loadDisguiseSprites();
	void r8_useRopeOnTree();
	void r13_handleVerb();
	void r13_managerRefusesToTalk();
	void r13_pickUpFilm();
	void r13_pickUpPhotos();
	void r13_talkToManager();
	void r13_kidDialog(int situation);
	void r13_giveBookToKid();
	void r13_giveMoneyToKid();
	void r13_giveMoneyToManager();
	void r13_animateSalesmanTalking(int duration, const char *sequence, bool isManager);
	void r20_handleVerb();
	void r20_pickUpRazor();
	void r20_barberComesToThad();
	void r20_talkToBarberChapter2();
	void r20_talkToBarberChapter3();
	void r20_barberRunsAway();
	void r20_animateBarberTalking(int duration, const char *sequence);
	void r0_handleVerb();
	void r0_openCloseCabinet(bool open);
	void r0_pushPullBookcase(bool push);
	void r0_lockUnlockCabinet();
	void r0_liftPlant(bool lift);
	void r0_pickUpKey();
	void r0_pickUpPistol();
	void r0_pickUpBook();
	void r0_putBranchInBowl();
	void r0_takeBranchFromBowl();
	void r0_lightBranchInBowl();
	void r0_cutRopes();
	void r0_throwMolotovCocktail();
	void r0_talkToLiz();
	void r0_usePhone(bool dial);
	void r0_dialPhone();
	void playAnimation(const char *libName, const char *const *frames, int count, int x, int y, int delay);
	void restoreBackgroundFromWork();
	void r1_handleVerb();
	void r1_lookInMirror();
	void r1_openCloseDrawer(bool open);
	void r1_openCloseCloset(bool open);
	void r1_pickUpShirt();
	void r1_putBottleInCloset(bool put);
	void r1_putPistolInCloset(bool put);
	void r1_pickUpNote();
	void r1_searchJacket();
	void r1_turnOffLamp();
	void playChapterEndCutscene();
	void beginChapterEndNightmare(GxlArchive *kfa04Gxl);
	void chapterEndBloodyWedding(GxlArchive *kfa04Gxl);
	void chapter1EndCutscene();
	void chapter2EndCutscene();
	void chapter3EndCutscene();
	void thadWakesUp();
	void r3_handleVerb();
	void r3_pickUpPaper();
	void r3_pickUpRazor();
	void r3_putRazorOnTable();
	void r3_openCloseSecretDoor(bool open);
	void r3_sitOnChair();
	void r3_lightCigaretteButt();
	void r3_writeInTrance(int messageNumber);
	void tranceCutscene();
	void displayTrancePaper(const char *filename, bool justWritten);
	void displayTrancePaper1(bool justWritten);
	void displayTrancePaper2(bool justWritten);
	void displayTrancePaper3(bool justWritten);
	void cutsceneMeanwhileFred();
	void r21_handleVerb();
	void r21_pickUpNote();
	void r21_pickUpCrowbar();
	void r21_buyCrowbar();
	void r21_talkToHardwareGuy();
	void r21_hardwareGuyGivesNote();
	void r21_hardwareGuyHandsNote();
	void r21_animateHardwareGuyTalking(int duration, const char *sequence);
	void r4_r24_r25_handleVerb();
	void r25_breakSeal();
	void r25_pickUpPaper();
	void r25_takeElevator();
	void r4_pickUpTissue();
	void r4_pickUpPoker();
	void r4_pickUpBirdWhistle();
	void r4_fillWithWater();
	void r4_talkToGeorge();
	void r4_pourWaterInVase();
	void r4_photographGeorge();
	void r4_hitGeorgeWithPoker();
	void r4_georgeAppears();
	void r14_r22_r23_handleVerb();
	void r22_pickUpTearGas();
	void r22_breakSeal();
	void r14_pickUpPaper();
	void r23_pickUpPillow();
	void r23_pickUpMoney();
	void r23_shootDog();
	void r23_shootStrongbox();
	void r14_talkToOldLady();
	void r23_openCloset();
	void r23_useTearGasOnDog();
	void r23_usePillowWithPistol();
	void r23_useFlashlightOnCloset();
	void r15_r27_handleVerb();
	void r27_openCloseDrawer(bool open);
	void r27_usePhone();
	void r32_displayDrawerCloseup(int arg);
	void r26_r28_handleVerb();
	void r26_pickUpNotes();
	void r26_answerPhone();
	void beginPhoneCall(const char *music, const char *leftPicture, const char *rightPicture, bool leftFirst);
	void endPhoneCall();
	void animateFace(int count, int frameCount, int x, int y, const char *const *frames);
	void phoneCallLizPoliceAtHome();
	void phoneCallMiriam();
	void phoneCallGeorgeAgentDead();
	void phoneCallGeorgeAtRicks();
	void phoneCallLizFromDoctor();
	void phoneCallGeorgeAtReggies();
	void r31_handleVerb();
	void r31_displayTruckCloseup(int arg);
	void r31_pickUpItem(int item);
	void r32_handleVerb();
	void r32_pickUpItem(int item);
	void cutsceneMeanwhileDoctor();
	void r27_georgeDrivesAway();

	// Room objects
	void moveObjectToRoom(int objectId, int roomNum);
	void moveObjectToNowhere(int objectId);
	void walkEnd(int direction);
	void r6_scrollToRoom7();
	void r7_scrollToRoom6();
	void r10_r17_scrollToRoom11_18();
	void r11_r18_scrollToRoom10_17();
	void scrollPanorama(WWSurface *panorama, int fromX, int toX);
	void r9_travelToTown();
	void drawCloseup_shedInterior(int arg);
	void cutscene_meanwhileHomer();

	void displayKeybdn();
	void animateTextAreaWipe();

	// Input and interface
	bool pollInput(InputEvent &event);
	void handleKey(const Common::KeyState &keyState, InputEvent &event);
	void updateMouseMove(const InputEvent &event);
	void handleMouseClick(const InputEvent &event);
	void findHotspotAtMouse(int x, int y);
	void displayVerbSprite(int verbNum, int y, bool highlighted);
	bool selectFirstObject(int verbTextWidth);
	void displayPreposition(const char *preposition, int verbTextWidth);
	void handleVerb();
	void toggleMusic();
	void toggleSound();

	// Text area
	void refreshTextArea();
	void clearTextArea(int x1, int line, int x2);
	void clearWholeTextArea();
	void drawTextAreaText(const char *text, int x, int line);
	void scrollTextArea();
	void displayText(int textId);
};

} // End of namespace DarkHalf
} // End of namespace WW

#endif // WW_DARKHALF_DH_GAME_H
