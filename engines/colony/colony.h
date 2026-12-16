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
 * Based on the original sources
 *   https://github.com/Croquetx/thecolony
 * Copyright (C) 1988, David A. Smith
 *
 * Distributed under Apache Version 2.0 License
 *
 */

#ifndef COLONY_H
#define COLONY_H

#include "common/array.h"
#include "common/random.h"
#include "common/rect.h"
#include "common/rendermode.h"
#include "engines/advancedDetector.h"
#include "engines/engine.h"
#include "graphics/pixelformat.h"
#include "graphics/surface.h"

namespace Common {
struct Event;
class MacResManager;
class SeekableReadStreamEndian;
}

namespace Graphics {
class Cursor;
class Font;
class FrameLimiter;
class MacMenu;
struct MacMenuItem;
class MacWindowManager;
class ManagedSurface;
}

namespace Colony {

class Renderer;
class Sound;

// Engine-wide color packing. The OpenGL renderer's useColor() treats values
// with the high byte == 0xFF as direct ARGB (R=bits 16-23, G=8-15, B=0-7) and
// values with high byte 0 as palette indices. The PixelFormat below matches
// that direct-ARGB layout exactly so we can build colors via ARGBToColor.
inline Graphics::PixelFormat renderColorFormat() {
	return Graphics::PixelFormat(4, 8, 8, 8, 8, 16, 8, 0, 24);
}

inline uint32 packRGB(byte r, byte g, byte b) {
	return renderColorFormat().ARGBToColor(255, r, g, b);
}

// Mac native QuickDraw stores RGB as 16-bit-per-channel; we collapse to 8 bits.
inline uint32 packMacColor(const uint16 rgb[3]) {
	return packRGB((byte)(rgb[0] >> 8), (byte)(rgb[1] >> 8), (byte)(rgb[2] >> 8));
}

enum ColonyAction {
	kActionNone,
	kActionMoveForward,
	kActionMoveBackward,
	kActionStrafeLeft,
	kActionStrafeRight,
	kActionRotateLeft,
	kActionRotateRight,
	kActionLookLeft,
	kActionLookRight,
	kActionLookBehind,
	kActionFaceForward,
	kActionToggleMouselook,
	kActionToggleDashboard,
	kActionToggleWireframe,
	kActionToggleFullscreen,
	kActionEscape,
	kActionFire,
	kActionAutomapZoomIn,
	kActionAutomapZoomOut
};

enum GameMode {
	kModeColony = 2,
	kModeBattle = 1
};

enum WallFeatureType {
	kWallFeatureNone = 0,
	kWallFeatureDoor = 2,
	kWallFeatureWindow = 3,
	kWallFeatureShelves = 4,
	kWallFeatureUpStairs = 5,
	kWallFeatureDnStairs = 6,
	kWallFeatureChar = 7,
	kWallFeatureGlyph = 8,
	kWallFeatureElevator = 9,
	kWallFeatureTunnel = 10,
	kWallFeatureAirlock = 11,
	kWallFeatureColor = 12
};

enum MapDirection {
	kDirNorth = 0,
	kDirEast = 1,
	kDirWest = 2,
	kDirSouth = 3,
	kDirCenter = 4
};

enum RobotType {
	kRobEye = 1,
	kRobPyramid = 2,
	kRobCube = 3,
	kRobUPyramid = 4,
	kRobFEye = 5,
	kRobFPyramid = 6,
	kRobFCube = 7,
	kRobFUPyramid = 8,
	kRobSEye = 9,
	kRobSPyramid = 10,
	kRobSCube = 11,
	kRobSUPyramid = 12,
	kRobMEye = 13,
	kRobMPyramid = 14,
	kRobMCube = 15,
	kRobMUPyramid = 16,
	kRobQueen = 17,
	kRobDrone = 18,
	kRobSoldier = 19,
	kRobSnoop = 20
};

// 3D bounding radius (max XY extent from center) for each robot type.
// Used by clampToWalls to keep robot geometry from intersecting wall polygons.
// The original 2D wireframe renderer drew walls over robots (painter's algorithm);
// in OpenGL 3D both exist as real geometry, so padding is needed.
// Capped at 112 so the robot keeps at least 32 units of movement freedom
// within a 256-unit cell (256 - 2*112 = 32).
inline int robotWallPad(int robotType) {
	const int kMaxPad = 112;
	switch (robotType) {
	case kRobEye:      return 66;
	case kRobPyramid:
	case kRobUPyramid: return 85;
	case kRobCube:     return 100;
	case kRobQueen:    return kMaxPad; // actual 120
	case kRobDrone:
	case kRobSoldier:  return kMaxPad; // actual 130
	case kRobSnoop:    return kMaxPad; // actual 180
	default:           return 40;      // eggs and other small types
	}
}

enum ObjectType {
	kObjDesk = 21,
	kObjPlant = 22,
	kObjCChair = 23,
	kObjBed = 24,
	kObjTable = 25,
	kObjCouch = 26,
	kObjChair = 27,
	kObjTV = 28,
	kObjScreen = 29,
	kObjConsole = 30,
	kObjPowerSuit = 31,
	kObjForkLift = 32,
	kObjCryo = 33,
	kObjBox1 = 34,
	kObjBox2 = 35,
	kObjTeleport = 36,
	kObjDrawer = 37,
	kObjTub = 38,
	kObjSink = 39,
	kObjToilet = 40,
	kObjBench = 41,
	kObjPToilet = 43,
	kObjCBench = 44,
	kObjProjector = 45,
	kObjReactor = 46,
	kObjFWall = 48,
	kObjCWall = 49,
	kObjBBed = 42
};

enum ObjColor {
	kColorClear = 0,
	kColorBlack = 1,
	kColorBlue = 2,
	kColorGreen = 3,
	kColorCyan = 4,
	kColorRed = 5,
	kColorMagenta = 6,
	kColorBrown = 7,
	kColorWhite = 8,
	kColorDkGray = 9,
	kColorLtBlue = 10,
	kColorLtGreen = 11,
	kColorLtCyan = 12,
	kColorLtRed = 13,
	kColorLtMagenta = 14,
	kColorYellow = 15,
	kColorIntWhite = 16,
	kColorBath = 17,
	kColorWater = 18,
	kColorSilver = 19,
	kColorReactor = 20,
	kColorBlanket = 21,
	kColorSheet = 22,
	kColorBed = 23,
	kColorBox = 24,
	kColorBench = 25,
	kColorChair = 26,
	kColorChairBase = 27,
	kColorCouch = 28,
	kColorConsole = 29,
	kColorTV = 30,
	kColorTVScreen = 31,
	kColorDrawer = 32,
	kColorDesk = 37,
	kColorDeskTop = 38,
	kColorDeskChair = 39,
	kColorMac = 40,
	kColorMacScreen = 41,
	kColorCryo = 33,
	kColorCryoGlass = 34,
	kColorCryoBase = 35,
	kColorForklift = 49,
	kColorTread1 = 50,
	kColorTread2 = 51,
	kColorPot = 52,
	kColorPlant = 53,
	kColorPower = 54,
	kColorPBase = 55,
	kColorPSource = 56,
	kColorTable = 61,
	kColorTableBase = 62,
	kColorPStand = 63,
	kColorPLens = 64,
	kColorProjector = 65,
	kColorTele = 66,
	kColorTeleDoor = 67,
	kColorWall = 77,
	kColorRainbow1 = 80,
	kColorRainbow2 = 81,
	kColorRainbow3 = 82,
	kColorRainbow4 = 83,
	// Robot colors
	kColorCube = 36,
	kColorDrone = 42,
	kColorClaw1 = 43,
	kColorClaw2 = 44,
	kColorEyes = 45,
	kColorEye = 46,
	kColorIris = 47,
	kColorPupil = 48,
	kColorPyramid = 57,
	kColorQueen = 58,
	kColorTopSnoop = 59,
	kColorBottomSnoop = 60,
	kColorUPyramid = 68,
	kColorShadow = 74,
	kColorLtGray = 75,
	kColorGray = 76,
	// Animated reactor/power suit colors (Mac: c_hcore1..c_hcore4, c_ccore, c_color0..c_color3)
	kColorHCore1 = 100,
	kColorHCore2 = 101,
	kColorHCore3 = 102,
	kColorHCore4 = 103,
	kColorCCore = 104,
	// Semantic robot colors that need platform- or level-specific mapping.
	kColorEyeball = 105,
	kColorEyeIris = 106,
	kColorMiniEyeIris = 107,
	kColorDroneEye = 108,
	kColorSoldierBody = 109,
	kColorSoldierEye = 110,
	kColorQueenBody = 111,
	kColorQueenEye = 112,
	kColorQueenWingRed = 113,
	// The monolith is cBLACK in the DOS table but has its own Mac entry
	// (c_monolith), so it cannot share the generic kColorBlack mapping.
	kColorMonolith = 114
};

enum {
	kColonyDebugMove = 1 << 0,
	kColonyDebugRender = 1 << 1,
	kColonyDebugAnimation = 1 << 2,
	kColonyDebugMap = 1 << 3,
	kColonyDebugSound = 1 << 4,
	kColonyDebugUI = 1 << 5,
	kColonyDebugCombat = 1 << 6,
};

// Mac menu action IDs (matching original Mac Colony menu structure)
enum MenuAction {
	kMenuActionAbout = 1,
	kMenuActionNew,
	kMenuActionOpen,
	kMenuActionSave,
	kMenuActionSaveAs,
	kMenuActionQuit,
	kMenuActionSound,
	kMenuActionCrosshair,
	kMenuActionPolyFill,
	kMenuActionCursorShoot
};

// Menu bar order, matching inits.c:43-48 (myMenus[0..3]).
enum MenuIndex {
	kMenuApple = 0,
	kMenuFile,
	kMenuEdit,
	kMenuOptions
};

// Object and robot angles keep the original's convention, where the sine table's
// own 45-degree phase supplied the last 32 steps; player angles are already
// world-absolute. Convert whenever one is used as the other.
uint8 objWorldAng(uint8 objectAng);
uint8 objAngFromPlayer(uint8 playerAng);

const int kBaseObject = 20;
const int kMeNum = 101;

struct Locate {
	uint8 ang = 0;
	uint8 look = 0;
	int8  lookY = 0;
	int lookx = 0;
	int delta = 0;
	int xloc = 0;
	int yloc = 0;
	int xindex = 0;
	int yindex = 0;
	int xmx = 0, xmn = 0;
	int zmx = 0, zmn = 0;
	int32 power[3] = {};
	int type = 0;
	int dx = 0, dy = 0;
	int dist = 0;
	int wallPad = 0; // 3D bounding radius for wall clamping (0 = use default kWallPad)
};

struct Thing {
	int type = 0;
	int visible = 0;
	int alive = 0;
	Common::Rect clip;
	int count = 0;
	Locate where;
	int opcode = 0;
	int counter = 0;
	int time = 0;
	int grow = 0;
	// void (*make)(); // To be implemented as virtual functions or member function pointers
	// void (*think)();
};

// PATCH.C: Tracks object relocations across levels (forklift carry/drop).
struct PatchEntry {
	struct { uint8 level, xindex, yindex; } from;
	struct { uint8 level, xindex, yindex; int xloc, yloc; uint8 ang; } to;
	uint8 type;
	uint8 mapdata[5];
};

// Temporary location reference for carrying objects.
struct PassPatch {
	uint8 level, xindex, yindex;
	int xloc, yloc;
	uint8 ang;
};

// Per-level persistence: door and airlock states, and visit flags.
struct LevelData {
	uint8 visit;
	uint8 queen;
	uint8 object[kBaseObject + 1];
	uint8 count;           // airlock open count (termination check)
	uint8 size;            // number of saved wall changes (max 10)
	uint8 location[10][3]; // [x, y, direction] of each changed wall
	uint8 data[10][5];     // saved wall feature bytes (5 per location)
	uint8 openDoors[31][31]; // direction bits for open ordinary doors
};

struct MacColor {
	uint16 fg[3];
	uint16 bg[3];
	uint16 pattern;
};

struct Image {
	int16 width;
	int16 height;
	int16 align;
	int16 rowBytes;
	int8 bits;
	int8 planes;
	byte *data;

	Image() : width(0), height(0), align(0), rowBytes(0), bits(0), planes(0), data(nullptr) {}
	~Image() { delete[] data; }
};

struct Sprite {
	Image *fg;
	Image *mask;
	Common::Rect clip;
	Common::Rect locate;
	bool used;

	// Per-sprite render cache: bit-pattern + mask are baked into an
	// alpha-keyed RGBA surface and uploaded once via drawSurface, instead
	// of issuing setPixel per pixel each frame. Invalidated when the
	// (fgColor, bgColor) pair changes (level/palette transition).
	Graphics::Surface *baked;
	uint64 bakedKey;

	Sprite() : fg(nullptr), mask(nullptr), used(false), baked(nullptr), bakedKey(0) {}
	~Sprite() {
		delete fg;
		delete mask;
		if (baked) {
			baked->free();
			delete baked;
		}
	}
};

struct ComplexSprite {
	struct SubObject {
		int16 spritenum;
		int16 xloc, yloc;
	};
	Common::Array<SubObject> objects;
	Common::Rect bounds;
	bool visible;
	int16 current;
	int16 xloc, yloc;
	int16 acurrent;
	int16 axloc, ayloc;
	uint8 type;
	uint8 frozen;
	uint8 locked;
	int16 link;
	int16 key;
	int16 lock;
	bool onoff;

	ComplexSprite() : visible(false), current(0), xloc(0), yloc(0), acurrent(0), axloc(0), ayloc(0), type(0), frozen(0), locked(0), link(0), key(0), lock(0), onoff(true) {}
};

class Debugger;

class ColonyEngine : public Engine {
	friend class Debugger;
public:
	ColonyEngine(OSystem *syst, const ADGameDescription *gd);
	virtual ~ColonyEngine();

	Common::Error run() override;
	bool hasFeature(EngineFeature f) const override;
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override;
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override;
	Common::Error saveGameStream(Common::WriteStream *stream, bool isAutosave = false) override;
	Common::Error loadGameStream(Common::SeekableReadStream *stream) override;
	void pauseEngineIntern(bool pause) override;
	void applyGameSettings() override;
	Common::Platform getPlatform() const { return _gameDescription->platform; }
	bool isSoundEnabled() const { return _soundOn; }
	const Graphics::Surface *getSavedScreen() const { return _savedScreen; }
	bool isMacRenderMode() const { return _renderMode == Common::kRenderMacintosh || _renderMode == Common::kRenderMacintoshBW; }
	bool isMacColorMode() const { return _renderMode == Common::kRenderMacintosh && _hasMacColors; }

	void initTrig();
	void loadMacColors();
	void loadMap(int mnum);
	void startNewGame();
	void corridor();
	void quadrant();
	bool hasInteractiveWallFeature(int cx, int cy, int dir) const;
	void clampToWalls(Locate *p);
	void clampToDiagonalWalls(Locate *p);
	int checkwallMoveTo(int xnew, int ynew, int xind2, int yind2, Locate *pobject, uint8 trailCode);
	int checkwallTryFeature(int xnew, int ynew, int xind2, int yind2, Locate *pobject, int dir);
	int checkwall(int xnew, int ynew, Locate *pobject);
	void clearPlayerCellMarker();
	void setPlayerCellMarker();
	bool playerIntersectsObjectFootprint(const Thing &obj, int xloc, int yloc) const;
	bool playerStartsInsideObject(int rnum) const;
	void cCommand(int xnew, int ynew, bool allowInteraction);
	bool scrollInfo(const Graphics::Font *macFont = nullptr);
	bool checkSkipRequested();
	bool checkClickRequested();
	bool waitForInput();
	bool waitForMessageInput();
	void checkCenter();
	void fallThroughHole();
	void playTunnelEffect(bool falling);
	int rideTunnel(const uint8 *map, Locate *pobject);
	void doDnStairs();

	void doText(int entry, int center);
	void inform(const char *text, bool hold);
	void printMessage(const char *text[], bool hold);
	void makeMessageRect(Common::Rect &r);
	int runMacEndgameDialog(const Common::String &message);
	int runMacSaveQuery();
	void runMacAbout();

private:
	const ADGameDescription *_gameDescription;

	uint8 _wall[32][32];
	uint8 _mapData[31][31][5][5];
	uint8 _robotArray[32][32];
	uint8 _foodArray[32][32];
	uint8 _dirXY[32][32];
	bool _visited[8][32][32];  // per-level fog-of-war: _visited[level-1][x][y]
	bool _showAutomap;
	float _automapZoom;        // automap scale factor, 1.0 = default cell size

	Locate _me;
	Common::Array<Thing> _objects;
	int _level;
	int _robotNum;
	int _dynamicObjectBase = 0;

	Renderer *_gfx = nullptr;
	Sound *_sound = nullptr;
	Graphics::FrameLimiter *_frameLimiter = nullptr;
	Common::RenderMode _renderMode;
	Graphics::Surface *_savedScreen = nullptr;
	Graphics::Surface *_flIconSurf[5] = {};
	bool _flIconsLoaded = false;


	int _tsin = 0, _tcos = 0;
	int _sint[256];
	int _cost[256];
	int _centerX, _centerY;
	int _width, _height;
	float _mouseSensitivity;
	bool _mouseLocked;
	bool _invertY;
	bool _soundOn = true;
	bool _showDashBoard;
	bool _crosshair;
	bool _cursorShoot = false;
	bool _insight;
	bool _hasKeycard;
	bool _unlocked;
	int _weapons;
	bool _wireframe;
	bool _widescreen;
	bool _fullscreen;
	int _speedShift; // 1-5, movement speed = 1 << (_speedShift - 1)

	// Continuous movement flags (set/cleared by keymapper action events)
	bool _moveForward;
	bool _moveBackward;
	bool _strafeLeft;
	bool _strafeRight;
	bool _rotateLeft;
	bool _rotateRight;
	bool _sprint;

	// Sub-unit accumulators for deltaTime-based smooth movement.
	// Position uses 256-units-per-cell integers, angles are uint8 — these
	// retain fractional progress between frames so low speeds aren't lost.
	float _moveAccumX;
	float _moveAccumY;
	float _rotAccum;

	Common::RandomSource _randomSource;
	Common::Point _mousePos;
	uint8 _decode1[4];
	uint8 _decode2[4];
	uint8 _decode3[4];
	uint8 _animDisplay[6];
	int _coreState[2];
	int _coreHeight[2];
	int _corePower[3];
	int _epower[3];   // log2 display levels for power bars (from qlog)
	int _coreIndex;
	int _orbit = 0;
	int _armor = 0;
	bool _gametest = false;
	uint32 _blackoutColor = 0;
	uint32 _lastClickTime = 0;
	uint32 _displayCount = 0; // Frame counter for COLOR wall animation (Mac: count)
	uint32 _lastColonyThinkTime = 0; // Last 125ms CThink tick, for render-only interpolation
	uint32 _lastHotfootTime = 0;  // Time-gate for HOTFOOT damage (~8fps)
	uint32 _lastAnimUpdate = 0;
	uint32 _lastWarningChimeTime = 0;
	uint32 _lastCollisionSoundTime = 0;
	int _bumpedObject = 0;
	int _action0 = 0, _action1 = 0;
	int _creature = 0;
	bool _allGrow = false;
	bool _suppressCollisionSound = false;

	// Battle state (battle.c)
	int _gameMode = kModeColony;
	Locate _bfight[16];           // 16 battle enemies
	Locate _battleEnter;          // entrance structure
	Locate _battleShip;           // shuttle
	Locate _battleProj;           // enemy projectile
	bool _projon = false;         // projectile active
	int _pcount = 0;              // projectile countdown
	int _mountains[256];          // mountain height profile
	int _battledx = 0;            // mountain parallax divisor (Width/59)
	int _battleRound = 0;         // AI round-robin counter
	bool _battleSendFarX = false; // alternate robot respawn axis
	Locate *_battlePwh[100] = {};  // visible object pointers (for hit detection)
	int _battleMaxP = 0;          // count of visible objects
	Locate _pyramids[4][4][15];   // pyramid obstacles: 4x4 quadrants, 15 each

	// PATCH.C: object relocation + wall state persistence
	Common::Array<PatchEntry> _patches;
	PassPatch _carryPatch[2];   // [0]=forklift, [1]=carried object
	int _carryType;             // type of object being carried
	int _fl;                    // 0=not in forklift, 1=in forklift empty, 2=carrying object
	LevelData _levelData[8];   // per-level wall state persistence

	MacColor _macColors[145];
	bool _hasMacColors;
	Graphics::Cursor *_macCrossCursor = nullptr;
	Graphics::Cursor *_macArrowCursor = nullptr;
	int _lastLoggedCursorMode = -1;

	// Mac menu bar (MacWindowManager overlay)
	Graphics::MacWindowManager *_wm = nullptr;
	Graphics::MacMenu *_macMenu = nullptr;
	Graphics::ManagedSurface *_menuSurface = nullptr;
	int _menuBarHeight = 0;
	int _pendingMenuAction = 0;
	int _pendingLoadSlot = -1;
	void initMacMenus();
	void drawMacMenuBar();
	bool processMacMenuEvent(const Common::Event &event);
	void processPendingMenuAction();
	void loadMacCursorResources();
	void handleMenuAction(int action);
	static void menuCommandsCallback(int action, Common::String &text, void *data);
	// getSubMenuItem() indexes a submenu; our ids are actions. Look up by action.
	Graphics::MacMenuItem *macMenuItemForAction(int menuIndex, int action);
	bool showSaveDialog();

	int _frntxWall = 0, _frntyWall = 0;
	int _sidexWall = 0, _sideyWall = 0;
	int _frntx = 0, _frnty = 0;
	int _sidex = 0, _sidey = 0;
	int _front = 0, _side = 0;
	int _direction = 0;

	float _eyeDepthPull = 0.0f; // world units the eye parts are pulled at the camera
	Common::Point _renderCamera;
	// think.c: the snoop's snout bobs while it hunts (sniff/csniff).
	int _snoopSnoutZ = 0;
	int _snoopSniff = 5;
	int _snoopSniffCount = 0;

	Common::Rect _clip;
	Common::Rect _screenR;
	Common::Rect _dashBoardRect;
	Common::Rect _compassRect;   // DOS: compOval (after shrink); Mac: moveWindow
	Common::Rect _headsUpRect;   // DOS: floorRect; Mac: minimap inside moveWindow
	Common::Rect _powerRect;     // DOS: powerRect; Mac: infoWindow

	// DOS dashboard layout (from original MetaWINDOW pix_per_Qinch values)
	int _pQx = 0;           // pixels per quarter-inch X (24 for EGA 640x350)
	int _pQy = 0;           // pixels per quarter-inch Y (18 for EGA 640x350)
	int _powerWidth = 0;     // width of each of the 3 power bar columns
	int _powerHeight = 0;    // pixel height per power bar unit (max 5)

	// Cached Mac dashboard surfaces
	Graphics::Surface *_pictPower = nullptr;      // PICT -32755 (normal) or -32760 (trouble)
	Graphics::Surface *_pictPowerNoArmor = nullptr; // B&W panel from DrawInfo()
	Graphics::Surface *_pictCompass = nullptr;     // PICT -32757
	int _pictPowerID = 0;   // Track which PICT is cached
	Graphics::Surface *loadPictSurface(int resID);
	void drawPictAt(Graphics::Surface *surf, int destX, int destY);

	uint8 wallAt(int x, int y) const;
	const uint8 *mapFeatureAt(int x, int y, int direction) const;
	bool _visibleCell[32][32] = {};
	void computeVisibleCells();
	void drawStaticObjects();

public:
	struct PrismPartDef {
		int pointCount;
		const int (*points)[3];
		int surfaceCount;
		const int (*surfaces)[8];
	};

private:
	void draw3DPrism(Thing &obj, const PrismPartDef &def, bool useLook, int colorOverride = -1, bool accumulateBounds = false, bool forceVisible = false);
	void draw3DLeaf(const Thing &obj, const PrismPartDef &def);
	void draw3DSphere(Thing &obj, int pt0x, int pt0y, int pt0z,
		int pt1x, int pt1y, int pt1z, uint32 fillColor, uint32 outlineColor,
		bool accumulateBounds = false, bool dosFill = true);
	void drawPrismOval3D(Thing &thing, const PrismPartDef &def, bool useLook, int colorOverride,
		bool forceVisible = false, bool dosFill = true);
	void drawEyeOverlays3D(Thing &thing, const PrismPartDef &irisDef, int irisColorOverride,
		const PrismPartDef &pupilDef, int pupilColorOverride, bool useLook, bool dosFill = true);
	void drawDOSEyeSlit3D(Thing &thing, const PrismPartDef &irisDef, bool useLook);
	void drawBodyEye3D(Thing &obj, int eyeballColor, int pupilColor, float pull);
	void drawEnemyEye3D(Thing &obj, Thing &eye, int eyeballColor, int irisColor, int pupilColor);
	void pullTowardCamera(float *px, float *py, float *pz, int count) const;
	float growRenderTickFraction() const;
	bool drawInterpolatedGrowRobot(Thing &obj, int eyeballColor, int pupilColor);
	void drawInterpolatedGrowPrism(Thing &obj, const PrismPartDef &fromDef, const PrismPartDef &toDef, float progress);
	void drawInterpolatedGrowEye(Thing &obj, int fromStage, int toStage, float progress, int eyeballColor, int pupilColor);
	bool drawStaticObjectPrisms3D(Thing &obj);
	void initRobots();
	void renderCorridor3D();
	void computeRenderCamera();
	void separateRenderCameraFromWall(int x, int y, uint8 bit, int separation, bool featuresVisible);
	void drawWallFeatures3D();
	bool isWallFeatureFacingCamera(int cellX, int cellY, int direction) const;
	void drawWallFeature3D(int cellX, int cellY, int direction);
	void drawCellFeature3D(int cellX, int cellY);
	void getWallFace3D(int cellX, int cellY, int direction, float corners[4][3]);
	bool isVisibleRecessFeature(int x, int y, int direction) const;
	bool wallSegmentIsOpenWell(int x, int y, uint8 bit) const;
	bool wallSegmentIsRendered(int x, int y, uint8 bit) const;
	void getWallRecess3D(const float corners[4][3], float farC[4][3]) const;
	void recessPoint(const float nearC[4][3], const float farC[4][3], float u, float v, float depth, float out[3]) const;
	void recessLine(const float nearC[4][3], const float farC[4][3], float u1, float v1, float d1,
		float u2, float v2, float d2, uint32 color);
	void recessQuad(const float nearC[4][3], const float farC[4][3], const float *u, const float *v,
		const float *d, int count, uint32 color);
	void clipToWallFace(const float corners[4][3]);
	void macFillRecess(const float nearC[4][3], const float farC[4][3], const float *u, const float *v,
		const float *d, int count, int macIdx, bool macColors);
	void getCellFace3D(int cellX, int cellY, bool ceiling, float corners[4][3]);

	int occupiedObjectAt(int xnew, int ynew, int x, int y, const Locate *pobject);
	void interactWithObject(int objNum);

	// Mouse events (and warpMouse) speak window pixels, because we declare
	// kSupportsArbitraryResolutions; the hit-test math (whichSprite, _screenR)
	// is in logical coords. Convert both ways.
	Common::Point eventMouseToLogical(const Common::Point &p) const;
	void warpMouseLogical(int x, int y);

	// shoot.c: shooting and power management
	void setPower(int p0, int p1, int p2);
	void cShoot();
	bool isShootableRobotType(int type) const;
	bool isShotBlockingObjectType(int type) const;
	int findAimedObject(const Common::Point &aim, bool *isBlocker = nullptr, int *targetDist = nullptr) const;
	bool hasAimedRobotTarget() const;
	void destroyRobot(int num);
	void explodeFlash(int silentFlips);
	void invertViewport();
	void doShootCircles(int cx, int cy);
	void doBurnHole(int cx, int cy, int radius);
	void meGetShot();

	// battle.c: outdoor battle system (OpenGL 3D)
	void battleInit();
	void battleSet();
	void battleThink();
	void normalizeBattlePlayerPosition();
	void enterColonyFromBattle(int mapNum, int xloc, int yloc);
	void battleCommand(int xnew, int ynew);
	void battleShoot();
	void battleProjCommand(int xcheck, int ycheck, bool &playerHitThisTick);
	void renderBattle();
	void draw3DBattlePrism(const PrismPartDef &def, int worldX, int worldY, uint8 ang, int zShift = 0);
	void battleBackdrop();
	void battleDrawPyramids();
	void battleDrawTanks();

	// PATCH.C: object relocation + wall state persistence
	void resetObjectSlot(int slot, int type, int xloc, int yloc, uint8 ang);
	bool createObject(int type, int xloc, int yloc, uint8 ang);
	void saveLevelState();
	void saveOpenDoors();
	void doPatch();
	void saveWall(int x, int y, int direction);
	void getWall();
	void newPatch(int type, const PassPatch &from, const PassPatch &to, const uint8 *mapdata);
	bool patchMapTo(const PassPatch &to, uint8 *mapdata);
	bool patchMapFrom(const PassPatch &from, uint8 *mapdata);
	void exitForklift();
	void dropCarriedObject();
	bool stepOutOfCell(uint8 angle, bool backwards = false);
	bool exitTeleport();
	void teleportPlayer();
	bool setDoorState(int x, int y, int direction, int state);
	int openAdjacentDoors(int x, int y);
	int goToDestination(const uint8 *map, Locate *pobject);
	int tryPassThroughFeature(int fromX, int fromY, int direction, Locate *pobject);
	void playTunnelAirlockEffect();
	void syncMacMenuChecks();
	void updateMouseCapture(bool recenter = true);
	Common::Point getAimPoint() const;
	void updateViewportLayout();
	bool updateScreenSize();
	void drawDashboardStep1();
	void drawDashboardMac();
	void drawMacNoArmorPanel();
	void drawDOSBarGraph(int x, int y, int height);
	void updateDOSPowerBars();
	void drawMiniMapMarker(int x, int y, int halfSize, uint32 color, bool isMac, const Common::Rect *clip = nullptr);
	bool hasRobotAt(int x, int y) const;
	bool hasFoodAt(int x, int y) const;
	void drawMiniMap(uint32 lineColor);
	void drawAutomap();
	void changeAutomapZoom(bool zoomIn);
	void drawAutomapCryoMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip);
	void drawAutomapTeleportMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip);
	void drawAutomapForkliftMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip);
	void drawAutomapQueenMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip);
	void drawAutomapSnoopMarker(int x, int y, int halfSize, int dirX, int dirY, uint32 color, const Common::Rect &clip);
	void drawAutomapDroneMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip);
	void drawAutomapRobotMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip);
	void drawAutomapObjectMarker(int x, int y, int halfSize, uint32 color, const Common::Rect &clip);
	void markVisited();
	void automapCellCorner(int dx, int dy, int xloc, int yloc, int lExt, int tsin, int tcos, int ccx, int ccy, int &sx, int &sy);
	void automapDrawWall(const Common::Rect &vp, int x1, int y1, int x2, int y2, uint32 color);
	int automapWallFeature(int fx, int fy, int dir);
	void automapDrawWallWithFeature(const Common::Rect &vp, int wx1, int wy1, int wx2, int wy2, int feat, int lExt, uint32 color);
	void drawForkliftOverlay();
	void loadForkliftIcons();
	void drawCrosshair();
	bool clipLineToRect(int &x1, int &y1, int &x2, int &y2, const Common::Rect &clip) const;
	void wallLine(const float corners[4][3], float u1, float v1, float u2, float v2, uint32 color);
	void wallPolygon(const float corners[4][3], const float *u, const float *v, int count, uint32 color);
	void wallChar(const float corners[4][3], uint8 cnum);

	struct TextIndex {
		uint32 offset;
		uint16 ch;
		uint16 lines;
	};

	// Animation system
	Common::Array<Sprite *> _cSprites;
	Common::Array<ComplexSprite *> _lSprites;
	Image *_backgroundMask = nullptr;
	Image *_backgroundFG = nullptr;
	// Same render cache convention as Sprite::baked, applied to the
	// per-animation background image (no Sprite owner, so it lives here).
	Graphics::Surface *_backgroundBaked = nullptr;
	uint64 _backgroundBakedKey = 0;
	Common::Rect _backgroundClip;
	Common::Rect _backgroundLocate;
	bool _backgroundActive;
	Common::MacResManager *_resMan = nullptr;
	Common::MacResManager *_colorResMan = nullptr;
	byte _topBG[8] = {};
	byte _bottomBG[8] = {};
	int16 _divideBG;

	// Cache for the animation background pattern. Regenerated only when
	// pattern bytes / colors / split point change. Replaces a 110k-pixel
	// setPixel loop with one texture upload, fixing cursor choppiness
	// during animations on the OpenGL renderer.
	Graphics::Surface *_animPatternSurface = nullptr;
	byte _animPatternKeyTopBG[8] = {};
	byte _animPatternKeyBottomBG[8] = {};
	int16 _animPatternKeyDivide = -1;
	uint32 _animPatternKeyTopColor = 0;
	uint32 _animPatternKeyBotColor = 0;
	int _animPatternKeyMode = -1; // 0=DOS, 1=Mac B&W, 2=Mac color
	bool _animPatternValid = false;
	Common::String _animationName;
	Common::Array<int16> _animBMColors;
	bool _animationRunning;
	int _animationResult;
	bool _animExitPressed = false;
	bool _animExitInside = false;
	Common::Rect _animExitStrip;
	Common::Rect _animExitButton;
	Common::Rect _messageSourceRect;
	int _coderPick[4] = {};
	int _coderCursor = 0;
	int _coderPressed = -1;
	bool _coderPressInside = false;
	Image *_coderTiles[4] = {};
	Image *_coderBtnUp = nullptr;
	Image *_coderBtnDown = nullptr;
	bool _coderTilesLoaded = false;
	Common::Rect _coderWin;
	Common::Rect _coderIconRects[4];
	bool _doorOpen;
	int _liftObject = 0;  // sprite index for the carried object in lift animation
	bool _liftUp = false;     // current lift state: true=raised, false=lowered
	int _elevatorFloor;
	int _airlockX = -1;
	int _airlockY = -1;
	int _airlockDirection = -1;
	bool _airlockTerminate = false;
	int _teleportX = -1;
	int _teleportY = -1;
	bool _teleportInside = false;
	bool _teleportDone = false;

	void playIntro();
	bool makeStars(const Common::Rect &r, int btn);
	bool makeBlackHole();
	bool makePlanet();
	bool leavePlanet();
	bool explodePlanet();
	bool timeSquare(const Common::String &str, const Graphics::Font *macFont = nullptr, bool gameOver = false);
	bool drawPict(int resID);
	bool loadAnimation(const Common::String &name);
	bool loadLiftAnimation(int objectType);
	void deleteAnimation();
	void takeOff();
	void fullOfStars();
	void gameOver(bool kill);
	void gameOver(bool kill, int savedCryos);
	int countSavedCryos() const;
	void playAnimation();
	void updateAnimation();
	void drawAnimation();
	void drawAnimationExitButton(int ox, int oy);
	void drawColonyCoder(int animOx, int animOy);
	void loadCoderTiles();
	bool handleColonyCoderClick(const Common::Point &pt);
	void drawComplexSprite(int index, int ox, int oy);
	void drawAnimationImage(Image *img, Image *mask, int x, int y, uint32 fillColor,
			Graphics::Surface *&bakedCache, uint64 &bakedCacheKey);
	uint32 resolveAnimColor(int16 bmEntry) const;
	Image *loadImage(Common::SeekableReadStreamEndian &file);
	void unpackBytes(Common::SeekableReadStreamEndian &file, byte *dst, uint32 len);
	Common::Rect readRect(Common::SeekableReadStreamEndian &file);
	int whichSprite(const Common::Point &p);
	void handleAnimationClick(int item);
	void playCollisionSound();
	void handleDeskClick(int item);
	void handleVanityClick(int item);
	void handleSlidesClick(int item);
	void handleTeleshowClick(int item);
	void handleKeypadClick(int item);
	void handleSuitClick(int item);
	void handleDoorClick(int item);
	void handleAirlockClick(int item);
	void handleElevatorClick(int item);
	void handleTeleportClick(int item);
	void flashTeleportBooth();
	void handleControlsClick(int item);
	void dolSprite(int index);
	void moveObject(int index);
	void setObjectState(int num, int state);
	int objectState(int num) const;
	void setObjectOnOff(int num, bool on);
	void refreshAnimationDisplay();
	void cryptArray(uint8 sarray[6], int i, int j, int k, int l);
	void terminateGame(bool blowup);

	// think.c / shoot.c: colony robot AI, egg growth, and egg eating
	void cThink();
	void cubeThink(int num);
	void pyramidThink(int num);
	void upyramidThink(int num);
	void eyeThink(int num);
	void queenThink(int num);
	void droneThink(int num);
	void snoopThink(int num);
	void eggThink(int num);
	int getColonyActiveRobotLimit() const;
	void copyOverflowObjectToSlot(int num);
	bool layEgg(int type, int xindex, int yindex);
	void moveThink(int num);
	void bigGrow(int num);
	void growRobot(int num);
	int scanForPlayer(int num);
	void robotShoot(int num);
	void meEat();
	void respawnObject(int num, int type);
};

} // End of namespace Colony

#endif // COLONY_H
