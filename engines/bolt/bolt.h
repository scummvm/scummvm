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

#ifndef BOLT_H
#define BOLT_H

#include "common/scummsys.h"
#include "common/system.h"
#include "common/error.h"
#include "common/fs.h"
#include "common/hash-str.h"
#include "common/random.h"
#include "common/serializer.h"
#include "common/util.h"
#include "engines/engine.h"
#include "engines/savestate.h"
#include "graphics/screen.h"

#include "bolt/detection.h"
#include "bolt/xplib/xplib.h"

namespace Bolt {

#define SCREEN_WIDTH           320
#define SCREEN_HEIGHT          200
#define EXTENDED_SCREEN_WIDTH  384
#define EXTENDED_SCREEN_HEIGHT 240

#define CDI_SECTOR_SIZE         2352
#define CDI_SECTOR_HEADER_SIZE  24
#define CDI_SECTOR_PAYLOAD_SIZE 2324

struct BoltGameDescription;
class XpLib;
class CdiCompositor;

typedef struct DisplaySpecs {
	int16 id;
	int16 width;
	int16 height;
} DisplaySpecs;

typedef struct BOLTHeader {
	byte header[11];
	byte groupCount;
	uint32 dataEndOffset;

	BOLTHeader() {
		memset(header, 0, sizeof(header));
		groupCount = 0;
		dataEndOffset = 0;
	}
} BOLTHeader;

typedef void (*BOLTCallback)(void);

typedef struct BOLTCallbacks {
	BOLTCallback *typeLoadCallbacks;
	BOLTCallback *typeFreeCallbacks;
	BOLTCallback *memberLoadCallbacks;
	BOLTCallback *memberFreeCallbacks;
	BOLTCallback *groupLoadCallbacks;
	BOLTCallback *groupFreeCallbacks;

	BOLTCallbacks() {
		typeLoadCallbacks = nullptr;
		typeFreeCallbacks = nullptr;
		memberLoadCallbacks = nullptr;
		memberFreeCallbacks = nullptr;
		groupLoadCallbacks = nullptr;
		groupFreeCallbacks = nullptr;
	}
} BOLTCallbacks;

typedef struct BOLTMemberEntry {
	byte flags;
	byte preLoadCbIndex;
	byte preFreeCbIndex;
	byte typeCbIndex;
	uint32 decompSize;
	uint32 fileOffset;
	uint32 dataPtrPlaceholder;
	byte *dataPtr;

	BOLTMemberEntry() {
		flags = 0;
		preLoadCbIndex = 0;
		preFreeCbIndex = 0;
		typeCbIndex = 0;
		decompSize = 0;
		fileOffset = 0;
		dataPtrPlaceholder = 0;
		dataPtr = nullptr;
	}
} BOLTMemberEntry;

typedef struct BOLTGroupEntry {
	byte flags;
	byte loadCbIndex;
	byte freeCbIndex;
	byte memberCount;
	uint32 groupDataSize;
	uint32 memberDirOffset;
	uint32 groupDataPtrPlaceholder;
	byte *memberData;
	byte *groupBlock;
	BOLTMemberEntry *members;

	BOLTGroupEntry() {
		flags = 0;
		loadCbIndex = 0;
		freeCbIndex = 0;
		memberCount = 0;
		groupDataSize = 0;
		memberDirOffset = 0;
		groupDataPtrPlaceholder = 0;
		memberData = nullptr;
		groupBlock = nullptr;
		members = nullptr;
	}

	~BOLTGroupEntry() {
		free(memberData);
		memberData = nullptr;

		free(groupBlock);
		groupBlock = nullptr;

		delete[] members;
		members = nullptr;
	}

	void initMembers(int numMembers) {
		int actualNumber = numMembers == 0 ? 256 : numMembers;
		members = new BOLTMemberEntry[actualNumber];
	}

} BOLTGroupEntry;

typedef struct BOLTLib {
	int16 refCount;
	int16 groupCount;
	Common::File *fileHandle;
	BOLTCallbacks callbacks;
	BOLTGroupEntry *groups;

	BOLTLib(int inGroupCount) {
		refCount = 0;
		groupCount = 0;
		fileHandle = nullptr;
		groups = new BOLTGroupEntry[inGroupCount];
	}

	~BOLTLib() {
		delete[] groups;
	}
} BOLTLib;

typedef struct RTFResource {
	Common::File *fileHandle;
	uint32 *indexTablePtr;
	int16 entryCount;
	byte *indexTableRawData;
	uint32 *indexTable;

	RTFResource() {
		fileHandle = nullptr;
		indexTablePtr = nullptr;
		entryCount = 0;
		indexTableRawData = nullptr;
		indexTable = nullptr;
	}

	~RTFResource() {
		if (indexTable)
			delete[] indexTable;
	}

	void reserveTableSize(int numElements) {
		indexTable = new uint32[numElements];
	}
} RTFResource;

struct RTFPacket;
typedef struct RTFPacket {
	uint32 tag;
	uint32 allocSize;
	uint32 dataSize;
	byte *dataPtr;
	int16 skipCount;
	int16 frameRate;
	int16 duration;
	int16 timestamp;
	RTFPacket *next;
	byte *ringBufPtr;

	RTFPacket() {
		tag = 0;
		allocSize = 0;
		dataSize = 0;
		dataPtr = nullptr;
		skipCount = 0;
		frameRate = 0;
		duration = 0;
		timestamp = 0;
		next = nullptr;
		ringBufPtr = nullptr;
	}
} RTFPacket;

struct SSprite;

typedef void (*SSpriteUpdateFunc)(void);
typedef void (*SSpritePathCallback)(SSprite *);

typedef struct SSprite {
	int16 flags;
	int16 x;
	int16 y;
	int16 frameCount;
	int16 currentFrame;
	byte **frameData;
	SSpriteUpdateFunc updateFunc;
	SSpritePathCallback pathCallback;
	int16 frameTimer;
	int16 frameRate;
	int16 startFrame;
	int16 stopFrame;
	int16 velocityX;
	int16 velocityY;
	int16 xLimitLow;
	int16 xLimitHigh;
	int16 yLimitLow;
	int16 yLimitHigh;
	int16 accelX;
	int16 accelY;
	int16 dragX;
	int16 dragY;
	byte *pathData;
	int16 pathOffset;
	int16 pathLength;
	int16 collX;
	int16 collY;
	int16 collW;
	int16 collH;
	int16 userInfo;

	SSprite() {
		flags = 0;
		x = 0;
		y = 0;
		frameCount = 0;
		currentFrame = 0;
		frameData = nullptr;
		updateFunc = nullptr;
		pathCallback = nullptr;
		frameTimer = 0;
		frameRate = 0;
		startFrame = 0;
		stopFrame = 0;
		velocityX = 0;
		velocityY = 0;
		xLimitLow = 0;
		xLimitHigh = 0;
		yLimitLow = 0;
		yLimitHigh = 0;
		accelX = 0;
		accelY = 0;
		dragX = 0;
		dragY = 0;
		pathData = nullptr;
		pathOffset = 0;
		pathLength = 0;
		collX = 0;
		collY = 0;
		collW = 0;
		collH = 0;
		userInfo = 0;
	}
} SSprite;

typedef void (*IntNodeFunc)(void);
typedef void (*SignalHandler)(int32 arg);
typedef void (*ViewPortHook)(byte *viewPort);
typedef void (*ViewPortAddHook)(byte *viewPort, uint16 page, byte *rect);

typedef struct DrawInfo {
	uint16 color;
	int16 x;
	int16 y;

	DrawInfo() {
		color = 0;
		x = 0;
		y = 0;
	}
} DrawInfo;

typedef struct IntNode {
	IntNode *next;
	IntNodeFunc func;
	int16 counter;
	int16 reload;
	uint16 flags;

	IntNode() {
		next = nullptr;
		func = nullptr;
		counter = 0;
		reload = 0;
		flags = 0;
	}
} IntNode;

typedef struct IntState {
	int32 tickCount;
	int32 tickStep;
	uint16 frameCount;
	uint16 frameStep;
	uint16 fieldCount;
	int16 flipCountdown;
	int16 flipReload;
	int32 spare;
	int32 fieldTotal;

	IntState() {
		tickCount = 0;
		tickStep = 0;
		frameCount = 0;
		frameStep = 0;
		fieldCount = 0;
		flipCountdown = 0;
		flipReload = 0;
		spare = 0;
		fieldTotal = 0;
	}
} IntState;

typedef struct ControllerData {
	uint16 flags;
	int32 path;
	int32 lastX;
	int32 lastY;
	int16 remainderX;
	int16 remainderY;
	byte stateA;
	byte stateB;

	ControllerData() {
		flags = 0;
		path = 0;
		lastX = 0;
		lastY = 0;
		remainderX = 0;
		remainderY = 0;
		stateA = 0;
		stateB = 0;
	}
} ControllerData;

typedef struct ControllerRecord {
	int16 direction;
	int16 directionBits;
	int16 deltaX;
	int16 deltaY;
	byte buttonA;
	byte buttonB;
	byte spare[2];

	ControllerRecord() {
		direction = 0;
		directionBits = 0;
		deltaX = 0;
		deltaY = 0;
		buttonA = 0;
		buttonB = 0;
		spare[0] = 0;
		spare[1] = 0;
	}
} ControllerRecord;

// FRED GAME

typedef struct SoundInfo {
	byte *data;
	uint32 size;
	byte priority;
	byte channel;

	SoundInfo() {
		data = nullptr;
		size = 0;
		priority = 0;
		channel = 0;
	}
} SoundInfo;

class BoltEngine : public Engine {
friend class XpLib;

private:
	const ADGameDescription *_gameDescription;
	Common::RandomSource _randomSource;
protected:
	// BoltEngine can only be constructed by one of the Carnival, Merlin or Crete engines.
	BoltEngine(OSystem *syst, const ADGameDescription *gameDesc);

	// Engine APIs
	Common::Error run() override;

public:
	~BoltEngine() override;

	uint32 getFeatures() const;

	/**
	 * Returns the game Id
	 */
	Common::String getGameId() const;

	bool hasFeature(EngineFeature f) const override {
		return (f == kSupportsReturnToLauncher);
	};

	// This engine doesn't save anything!
	bool canLoadGameStateCurrently(Common::U32String *msg = nullptr) override {
		return false;
	}
	bool canSaveGameStateCurrently(Common::U32String *msg = nullptr) override {
		return false;
	}

protected:
	DisplaySpecs _displaySpecs[2] = {
		{0, 384, 240},
		{1, 320, 200}
	};

	XpLib *_xp = nullptr;
	bool _extendedViewport = false;
	bool _isDemo = false;
	bool _isCDi = false;

	// xpMain
	virtual void boltMain() = 0;
	void setCursorPict(byte *sprite);

	// Utils
	void displayColors(byte *palette, int16 page, int16 flags);
	byte getPixel(byte *sprite, int16 localX, int16 localY);
	void boltPict2Pict(XPPicDesc *dest, byte *boltSprite);
	void displayPic(byte *boltSprite, int16 xOff, int16 yOff, int16 page);
	bool pointInRect(Common::Rect *rect, int16 x, int16 y);
	const char *assetPath(const char *fileName);
	void boltCycleToXPCycle(byte *srcData, XPCycleState *cycleDesc);
	void unpackColors(int16 count, byte *packedColors);
	bool intersectRect(const Common::Rect *a, const Common::Rect *b, Common::Rect *out);

	// Swap
	void swapPicHeader();
	void swapAndResolvePicDesc();
	void swapFirstWord();
	void swapFirstTwoWords();
	void swapFirstFourWords();
	void swapSpriteHeader();
	void freeSpriteCleanUp();

	// Resource
	bool libRead(Common::File *fileHandle, uint32 offset, byte *dest, uint32 size);
	void decompress(byte *dest, uint32 decompSize, byte *src);
	void resolveIt(uint32 *ref);
	void resolvePendingFixups();
	void resolveFunction(uint32 *ref);
	void resolveAllRefs();
	byte *getResolvedPtr(byte *data, int offset);
	bool openBOLTLib(BOLTLib **outLib, BOLTCallbacks *outIdx, const char *fileName);
	bool closeBOLTLib(BOLTLib **lib);
	bool attemptFreeIndex(BOLTLib *lib, int16 groupId);
	bool loadGroupDirectory();
	bool getBOLTGroup(BOLTLib *lib, int16 groupId, int16 flags);
	void freeBOLTGroup(BOLTLib *lib, int16 groupId, int16 flags);
	byte *getBOLTMember(BOLTLib *lib, int16 resId);
	bool freeBOLTMember(BOLTLib *lib, int16 resId);
	Common::Rect memberToRect(byte *data);
	byte *memberAddr(BOLTLib *lib, int16 resId);
	byte *memberAddrOffset(BOLTLib *lib, uint32 resIdAndOffset);
	uint32 memberSize(BOLTLib *lib, int16 resId);
	byte *groupAddr(BOLTLib *lib, int16 groupId);
	bool allocResourceIndex();
	void freeResourceIndex();
	void swapAllWords();
	void swapAllLongs();

	// Resource (CD-i)
	bool getBOLTGroupCDi(BOLTLib *lib, int16 groupId, int16 flags);
	bool freeBOLTGroupCDi(BOLTLib *lib, int16 groupId, int16 flags);
	byte *getBOLTMemberCDi(BOLTLib *lib, int16 resId);
	bool freeBOLTMemberCDi(BOLTLib *lib, int16 resId);
	bool closeBOLTLibCDi(BOLTLib **lib);
	bool attemptFreeIndexCDi(BOLTLib *lib, int16 groupId);
	void resolveFunctionCDi(uint32 *ref);
	byte *decompressCDi(byte *dest, uint32 size, byte flags);
	void initBuffer(BOLTLib *lib, uint32 pos);
	void nextBlock();
	void setResolvedPtr(byte *data, int offset, byte *ptr);
	void initDefault();
	void termDefault();
	void initPtr();
	void initPic();
	void termPic();
	void mirrorHorizontal(byte *source, byte *dest);
	void mirrorVertical(byte *source, byte *dest);
	void initCMap();
	void initCycl();
	void termCycl();
	void termCyclRot();
	void stopCycle();
	void initFredAT();
	void initFredHO();
	void initGeorgeAT();
	void initGeorgeHO();
	void initSoundMap();
	void initViewPort();
	void initViewPortList();
	void initCallbacksCDi();
	bool checkCDiFiles();

	BOLTLib *_cc10Lib = nullptr;
	BOLTLib *_cc20Lib = nullptr;
	BOLTCallbacks _cc10Callbacks;
	BOLTCallbacks _cc20Callbacks;

	BOLTCallback _cc10TypeLoadCallbacks[32] = { nullptr };
	BOLTCallback _cc10TypeFreeCallbacks[32] = { nullptr };
	BOLTCallback _cc10MemberLoadCallbacks[1] = { nullptr };
	BOLTCallback _cc10MemberFreeCallbacks[1] = { nullptr };
	BOLTCallback _cc10GroupLoadCallbacks[2] = { nullptr };
	BOLTCallback _cc10GroupFreeCallbacks[2] = { nullptr };

	BOLTCallback _cc20TypeLoadCallbacks[31] = { nullptr };
	BOLTCallback _cc20TypeFreeCallbacks[31] = { nullptr };
	BOLTCallback _cc20MemberLoadCallbacks[1] = { nullptr };
	BOLTCallback _cc20MemberFreeCallbacks[1] = { nullptr };
	BOLTCallback _cc20GroupLoadCallbacks[1] = { nullptr };
	BOLTCallback _cc20GroupFreeCallbacks[1] = { nullptr };

	byte _cdiSector[CDI_SECTOR_PAYLOAD_SIZE] = { 0 };
	BOLTLib *_cdiSectorLib = nullptr;
	uint32 _cdiSectorPos = 0xFFFFFFFF;
	byte *_cdiBufPos = nullptr;
	byte *_cdiBufEnd = nullptr;
	int32 _cdiBytesLeft = 0;

	Common::Array<BOLTCallback> _resolvedCallbacks;

	byte *_cyclePtr = nullptr;
	uint16 _cycleStatus = 0;
	byte *_viewPortListPtr = nullptr;
	byte *_vPort = nullptr;

	// Display (CD-i)
	bool initGraphicsCDi();
	void termGraphics();
	bool openVPath();
	bool setCompMode(int16 *palFlag, int32 *ptrOrgDiff);
	bool initColor();
	void termColor();
	bool initInterrupts();
	void termInterrupts();
	void addIntNode(IntNode *node);
	void deleteIntNode(IntNode *node);
	int32 addSignal(SignalHandler func, int32 arg);
	void removeSignal(int32 code);
	void dispatchSignal(int32 code);
	void videoSig();
	void initVPGroup();
	void termVPGroup();
	void termViewPortList();
	void showBumper();
	void setICF(int16 a, int16 b);
	void setPlaneTransparency(int16 mix, int16 a, int16 b);
	void fadeICF(int16 a0, int16 a1, int16 b0, int16 b1, int16 steps);
	void flipPage();
	void setLCT(int16 mask);
	void setFlip(byte *viewPort);
	void waitFlip();
	void waitFrame(int32 count);
	void setPackedColor(uint16 index, uint32 rgb);
	uint32 getPackedColor(uint16 index);
	void startFade(byte *colorMap);
	void doFadeInt();
	void changeColorsImm();
	bool initCursor();
	void termCursor();
	bool setUpCursor(byte *pic, byte *viewPort, int16 type);
	byte *allocPic(int16 width, int16 height, int16 flags);
	void freePic(byte *pic);
	bool cursorColor(int32 color, int32 blink);
	bool cursorPos(int16 x, int16 y);
	bool hideCursor();
	bool showCursor();
	bool initInput();
	bool readController(int16 code, ControllerRecord *record);
	bool readControllerPointer(int16 index, ControllerRecord *record);
	ViewPortHook getViewPortHook(byte *viewPort, int offset);
	ViewPortAddHook getViewPortAddHook(byte *viewPort, int offset);
	void setViewPortHook(byte *viewPort, int offset, ViewPortHook hook);
	void setViewPortAddHook(byte *viewPort, int offset, ViewPortAddHook hook);
	static bool isViewPort(const byte *object);

	void drawPic(byte *src, byte *dest, int16 x, int16 y);
	void fillPic(byte *pic, byte color);
	int32 readPix(byte *pic, int16 x, int16 y);
	void quickBox(byte *pic, int16 width, int16 height);
	bool clipRectCDi(byte *object, int16 *rect);
	void restoreBack(byte *list, uint16 count, byte *background, byte *dest);
	void replaceBack(byte *list, uint16 count, uint16 color, byte *dest);
	void setUpViewPort(byte *viewPort, byte *clipObject, const byte *rect, ViewPortHook setUpHook, ViewPortAddHook addHook, ViewPortHook restoreHook);
	void setUpNoSaveBack(byte *viewPort);
	void setUpSaveRect(byte *viewPort);
	void setUpFillRect(byte *viewPort);
	void addRectNoSaveBack(byte *viewPort, uint16 page, byte *rect);
	void restoreNoSaveBack(byte *viewPort);
	void restoreSaveRect(byte *viewPort);
	void restoreFillRect(byte *viewPort);
	void startCycleCDi(byte *cycleSet, int16 flag);
	void doCycleInt();
	void shiftColorMapCDi(byte *colorMap, int16 delta);

	static void setUpNoSaveBackCb(byte *viewPort);
	static void setUpSaveRectCb(byte *viewPort);
	static void setUpFillRectCb(byte *viewPort);
	static void addRectNoSaveBackCb(byte *viewPort, uint16 page, byte *rect);
	static void restoreNoSaveBackCb(byte *viewPort);
	static void restoreSaveRectCb(byte *viewPort);
	static void restoreFillRectCb(byte *viewPort);
	static void doCycleIntCb();

	Common::String csdDevname(int32 type, int32 num);
	Common::String csdDevparam(const Common::String &name);
	int32 osOpen(const Common::String &name, int32 mode);
	int32 osClose(int32 path);
	void osSleep(int32 ticks);
	int32 scAtten(int32 path, uint32 attenuation);
	void pumpSignals();

	static void videoSigCb(int32 arg);
	static void doFadeIntCb();
	static void initVPGroupCb();
	static void termVPGroupCb();
	static void termViewPortListCb();

	enum {
		kAudioPath = 4,
		kMaxCursorWidth = 16,
		kMaxCursorHeight = 16
	};

	CdiCompositor *_compositor = nullptr;
	bool _tvPal = false;

	int32 _vPath = 0;
	int32 _aPath = 0;
	int16 _palFlag = 0;
	int16 _bumperOn = 0;
	int16 _saveBack = 0;
	int16 _lctLinkSize = 0;
	int16 _lctLinkOffset = 0;
	int16 _lctSize = 0;
	int16 _ticksPerSec = 0;
	int16 _interlace = 0;

	int32 _fctA = 0;
	int32 _fctB = 0;
	int32 _lctALink = 0;
	int32 _lctA1 = 0;
	int32 _lctA2 = 0;
	int32 _lctBLink = 0;
	int32 _lctB1 = 0;
	int32 _lctB2 = 0;
	int32 _curLctA = 0;
	int32 _visibleLctA = 0;
	int32 _curLctB = 0;
	int32 _visibleLctB = 0;
	int32 _vidSignal = 0;

	IntState _intStruct;
	IntState *_intPtr = &_intStruct;
	IntNode *_intRoot = nullptr;
	IntNode _fadeIntNode;
	IntNode _cycleIntNode;

	SignalHandler _signalFuncs[16] = { nullptr };
	int32 _signalArgs[16] = { 0 };

	byte _flipRequest = 0;
	byte _syncFlip = 0;
	byte _flipColorChange = 0;
	byte _colorChange = 0;
	uint16 _fadeStatus = 0;
	uint16 _fadeShift = 0;
	uint16 _fadeFirstCol = 0;
	uint16 _fadeLastCol = 0;
	uint16 _fadeCount = 0;

	byte _cdiColors[260 * sizeof(uint32)] = { 0 };
	uint16 _cdiLowColor = 0;
	uint16 _cdiHighColor = 0;

	byte *_clipPtr = nullptr;
	Common::Array<ViewPortHook> _viewPortHooks;
	Common::Array<ViewPortAddHook> _viewPortAddHooks;
	DrawInfo _drawInfo;
	bool _cursorViewPortWarned = false;

	byte *_cycleNext[4] = { nullptr };
	int16 _cycleTime[4] = { 0 };

	int16 _cursorXPos = 0;
	int16 _cursorYPos = 0;
	int16 _cursorXOff = 0;
	int16 _cursorYOff = 0;
	int16 _cursorType = 0;
	int16 _cursorVisibleFlag = 0;
	uint16 _cursorBackSaveX[3] = { 0 };
	uint16 _cursorBackSaveY[3] = { 0 };
	byte *_cursorViewPort = nullptr;
	byte *_cursorPicPtr = nullptr;
	byte *_cursorBackSavePic[3] = { nullptr };

	ControllerData _controllerData[4];
	int16 _numControllers = 0;

	uint32 _fieldEpoch = 0;
	uint32 _fieldCount = 0;
	bool _fieldClockStarted = false;
	bool _inPumpSignals = false;
	uint32 _hostButtons = 0;

	BOLTLib *_boothsBoltLib = nullptr;
	BOLTCallbacks _boothsBoltCallbacks;

	static BOLTCallback _defaultTypeLoadCallbacks[25];
	static BOLTCallback _defaultTypeFreeCallbacks[25];
	static BOLTCallback _defaultMemberLoadCallbacks[25];
	static BOLTCallback _defaultMemberFreeCallbacks[25];
	static BOLTCallback _defaultGroupLoadCallbacks[25];
	static BOLTCallback _defaultGroupFreeCallbacks[25];

	static void noOpCb();

	static void swapAllWordsCb();
	static void swapAllLongsCb();
	static void swapPicHeaderCb();
	static void swapAndResolvePicDescCb();
	static void swapFirstWordCb();
	static void swapFirstTwoWordsCb();
	static void swapFirstFourWordsCb();
	static void swapSpriteHeaderCb();
	static void freeSpriteCleanUpCb();

	static void initDefaultCb();
	static void initDefaultWordsCb();
	static void initDefaultLongsCb();
	static void initDefaultTwoWordsCb();
	static void initDefaultFourWordsCb();
	static void termDefaultCb();
	static void initPtrCb();
	static void initPicCb();
	static void termPicCb();
	static void initCMapCb();
	static void initCyclCb();
	static void termCyclCb();
	static void termCyclRotCb();
	static void initFredATCb();
	static void initFredHOCb();
	static void initGeorgeATCb();
	static void initGeorgeHOCb();
	static void initSoundMapCb();
	static void initViewPortCb();
	static void initViewPortListCb();

	virtual void initCallbacks() = 0;

	int16 _resourceIndexCount = 1000;
	uint32 **_resourceIndex = nullptr;
	Common::Array<byte *> _resolvedPtrs;
	Common::File *_cachedFileHandle = nullptr;
	uint32 _cachedFilePos = 0xFFFFFFFF;
	BOLTLib *_boltCurrentLib = nullptr;
	BOLTHeader _boltFileHeader;
	BOLTGroupEntry *_boltCurrentGroupEntry = nullptr;
	int16 _boltLoadDepth = 0;
	byte *_boltRawMemberData = nullptr;
	BOLTMemberEntry *_boltCurrentMemberEntry = nullptr;
	int16 _pendingFixupCount = 0;

	// Game state
	bool initCRS(int16 poolSize);
	bool initVRam(int16 poolSize);
	void freeVRam();
	bool vLoad(void *dest, const char *name);
	bool vSave(void *src, uint16 srcSize, const char *name);
	bool vDelete(const char *name);
	byte *dataAddress(int16 recordOffset);
	uint16 dataSize(int16 recordOffset);
	bool findRecord(const char *name, int16 *outOffset);
	bool nvLoad(void *dest, const char *name);
	bool nvSave(const void *src, const char *name, uint16 size);

	int32 _vramRecordCount = 0;
	int32 _vramUsedBytes = 0;
	byte *_allocatedMemPool = nullptr;
	uint32 _allocatedMemPoolSize = 0;
	int32 _curErrorCode = 0;

	// RTF
	RTFResource *openRTF(const char *fileName);
	void closeRTF(RTFResource *rtf);
	bool playRTF(RTFResource *rtfFile, int16 animIndex, byte *ringBuffer, int32 bufferSize);
	bool fillRTFBuffer();
	void flushRTFSoundQueue();
	bool maintainRTF(int16 mode, RTFPacket **outFrameData);
	bool isRTFPlaying();
	bool killRTF(uint32 *outFilePos);
	bool readPacket();
	void preProcessPacket(RTFPacket *packet);
	void queuePacket(RTFPacket *packet);
	RTFPacket *deQueuePacket();
	RTFPacket *allocPacket(uint32 dataSize);
	void freePacket(RTFPacket *packet);
	void resetPlaybackState();
	void setAVBufferSize(uint32 bufSize);

	RTFResource *_rtfHandle = nullptr;
	Common::File *_rtfFileHandle = nullptr;
	uint32 _rtfChunkRemaining = 0;
	bool _rtfMidChunk = false;
	RTFPacket *_rtfCurrentPacket = nullptr;
	byte *_ringBufBase = nullptr;
	byte *_ringBufWritePtr = nullptr;
	uint32 _ringBufSize = 0;
	uint32 _ringBufFreeSpace = 0;
	uint32 _ringBufLowWater = 0;
	uint32 _ringBufHighWater = 0;
	uint32 _ringBufUsed = 0;
	bool _rtfSoundActive = false;
	int16 _rtfPlaybackTime = 0;
	int16 _rtfCumulativeTime = 0;
	RTFPacket *_rtfPendingFrame = nullptr;
	RTFPacket *_rtfSoundQueueHead = nullptr;
	RTFPacket *_rtfSoundPlayHead = nullptr;
	RTFPacket *_rtfChunkListTail = nullptr;
	RTFPacket *_rtfChunkListHead = nullptr;
	int16 _rtfChunkCount = 0;
	int16 _rtfQueuedSoundCount = 0;
	int16 _rtfSoundTiming = 0;
	uint32 _rtfAnimStartOffset = 0;
	bool _rtfNeedInitialFill = false;
	uint32 _rtfChunkTag = 0;
	uint32 _rtfChunkSize = 0;

	// AV
	bool prepareAV(RTFResource *rtfHandle, int16 animIndex, int16 width, int16 height, int16 xOff, int16 yOff);
	bool maintainAV(int16 mode);
	void stopAV();
	bool playAV(RTFResource *rtfHandle, int16 animIndex, int16 width, int16 height, int16 xOff, int16 yOff);
	void processPacket(RTFPacket *packet);
	void processRL7(RTFPacket *packet);
	void processPLTE(RTFPacket *packet);
	bool initAV(RTFResource *rtfHandle, int16 animIndex, int16 width, int16 height, int16 xOff, int16 yOff);
	void cleanUpAV();

	byte *_avRingBuffer = nullptr;
	uint32 _avTargetBufSize = 0x0FA000;
	int16 _avSkipLevel = 0;
	byte *_avFrontPalette = nullptr;
	byte *_avBackPalette = nullptr;
	uint32 _avSavedInactivityTimer = 0;
	uint32 _avSavedScreenSaverTimer = 0;
	int16 _avFrameAccum = 0;
	int16 _avDisplayX = 0;
	int16 _avDisplayY = 0;

	XPPicDesc _avFrontBufDesc;
	XPPicDesc _avBackBufDesc;

	// Anim
	bool startAnimation(RTFResource *rtf, int16 animIndex);
	void stopAnimation();
	bool maintainAudioPlay(int16 mode);
	bool initAnim(RTFResource *rtf, int16 animIndex);
	void cleanUpAnim();

	int16 _animPrevInactivityTimer = 0;
	byte *_animRingBuffer = nullptr;
	Common::File *_animFileHandle = nullptr;

	// SSprite
	void setUpSSprite(SSprite *sprite, int16 frameCount, byte **frameData, int16 frameRate, int16 velocityX, int16 velocityY);
	void animateSSprite(SSprite *sprite, int16 page);
	void displaySSprite(SSprite *sprite, int16 x, int16 y);
	void eraseSSprite(SSprite *sprite);
	void setSSpriteFrames(SSprite *sprite, int16 frameCount, byte **frameData, int16 frameRate);
	void setSSpriteDrag(SSprite *sprite, int16 dragX, int16 dragY);
	void setSSpriteAccel(SSprite *sprite, int16 accelX, int16 accelY);
	void reverseSSpriteAccel(SSprite *sprite);
	void addSSpriteAccel(SSprite *sprite, int16 dx, int16 dy);
	void setSSpriteVelocity(SSprite *sprite, int16 vx, int16 vy);
	void reverseSSpriteVelocity(SSprite *sprite);
	void setSSpriteStart(SSprite *sprite, int16 startFrame, int16 x, int16 y);
	void setSSpriteStop(SSprite *sprite, int16 stopFrame);
	void setSSpritePath(SSprite *sprite, byte *pathData, int16 pathCount, SSpritePathCallback callback);
	bool inSSprite(SSprite *sprite, int16 x, int16 y);
	bool sSpriteCollide(SSprite *spriteA, SSprite *spriteB);
	void setSSpriteCollision(SSprite *sprite, int16 *bounds);
	bool sSpriteAlive(SSprite *sprite);
	void getSSpriteLoc(SSprite *sprite, Common::Point *out);
	void getSSpriteAccel(SSprite *sprite, int16 *out);
	void getSSpriteVelocity(SSprite *sprite, int16 *out);
	void getSSpriteDrag(SSprite *sprite, int16 *out);
	void setSSpriteXLimit(SSprite *sprite, int16 high, int16 low);
	void setSSpriteYLimit(SSprite *sprite, int16 high, int16 low);
	void setSSpriteInfo(SSprite *sprite, int16 info);
	int16 getSSpriteInfo(SSprite *sprite);
	void freezeSSprite(SSprite *sprite);
	void unfreezeSSprite(SSprite *sprite);

	int16 _spriteCollTempX = 0;
	int16 _spriteCollTempY = 0;
	int16 _spriteCollTempW = 0;
	int16 _spriteCollTempH = 0;
	int16 _spriteScreenX = 0;
	int16 _spriteScreenY = 0;
	int16 _spriteCollTempA[4] = { 0 };
	int16 _spriteCollTempB[4] = { 0 };
	int16 _spriteScreenAX = 0;
	int16 _spriteScreenAY = 0;
	int16 _spriteScreenBX = 0;
	int16 _spriteScreenBY = 0;
};

extern BoltEngine *g_engine;
#define SHOULD_QUIT ::Bolt::g_engine->shouldQuit()

} // End of namespace Bolt

#endif // BOLT_H
