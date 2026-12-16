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

#define CDI_RTF_ID_BUMPER        0xB99E
#define CDI_RTF_ID_TITLE         0xBA16
#define CDI_RTF_ID_HUCK          0xBBAF
#define CDI_RTF_ID_FRED          0xBBA8
#define CDI_RTF_ID_GEORGE        0xBBAC
#define CDI_RTF_ID_SCOOBY        0xBBB3
#define CDI_RTF_ID_YOGI          0xBC29
#define CDI_RTF_ID_TOPCAT        0x20C9
#define CDI_RTF_ID_HUCK_BOOTH    0xBAA1
#define CDI_RTF_ID_FRED_BOOTH    0x9F29
#define CDI_RTF_ID_GEORGE_BOOTH  0xBAD4
#define CDI_RTF_ID_SCOOBY_BOOTH  0xBAB6
#define CDI_RTF_ID_YOGI_BOOTH    0xBAC7
#define CDI_RTF_ID_TOPCAT_BOOTH  0xBAE7
#define CDI_RTF_ID_MAIN_BOOTH    0xBA79
#define CDI_RTF_ID_WIN_LETTER    0x205B
#define CDI_RTF_ID_WIN_FMV       0xBB9A
#define CDI_RTF_ID_FMV_CLIPS_1   0xB4CA
#define CDI_RTF_ID_FMV_CLIPS_2   0x81CA

#define CDI_CURSOR_BLINK 0x8070

#define CDI_VIEWPORT_PAGE_COUNT     0x06
#define CDI_VIEWPORT_PAGE           0x08
#define CDI_VIEWPORT_SHOWN_PAGE     0x0A
#define CDI_VIEWPORT_X              0x0C
#define CDI_VIEWPORT_Y              0x0E
#define CDI_VIEWPORT_WIDTH          0x10
#define CDI_VIEWPORT_HEIGHT         0x12
#define CDI_VIEWPORT_UNUSED_WORD    0x18
#define CDI_VIEWPORT_FILL_COLOR     0x1A
#define CDI_VIEWPORT_PAGE_PIC       0x20
#define CDI_VIEWPORT_BACKGROUND     0x24
#define CDI_VIEWPORT_PAGE_PICS      0x28
#define CDI_VIEWPORT_RECT_LISTS     0x34
#define CDI_VIEWPORT_RECT_COUNTS    0x40
#define CDI_VIEWPORT_CLIP_RECT      0x46
#define CDI_VIEWPORT_DISPLAY_START  0x52
#define CDI_VIEWPORT_SETUP_HOOK     0x82
#define CDI_VIEWPORT_ADD_HOOK       0x86
#define CDI_VIEWPORT_RESTORE_HOOK   0x8A

struct BoltGameDescription;
class XpLib;
class CdiCompositor;
class CdiStreamPlayer;
class CdiMpegPlayer;
class CdiAudio;
class CdiPointer;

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
	uint32 groupFreeCallbackCount;

	BOLTCallbacks() {
		typeLoadCallbacks = nullptr;
		typeFreeCallbacks = nullptr;
		memberLoadCallbacks = nullptr;
		memberFreeCallbacks = nullptr;
		groupLoadCallbacks = nullptr;
		groupFreeCallbacks = nullptr;
		groupFreeCallbackCount = 0;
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

	IntState() {
		tickCount = 0;
		tickStep = 0;
		frameCount = 0;
		frameStep = 0;
		fieldCount = 0;
		flipCountdown = 0;
		flipReload = 0;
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

typedef struct DsStatBlock {
	uint16 status;
	uint16 signal;

	DsStatBlock() {
		status = 0;
		signal = 0;
	}
} DsStatBlock;

typedef struct DsPcl {
	byte control;
	byte reserved1;
	byte submode;
	byte coding;
	uint16 signal;
	DsPcl *next;
	byte *buffer;
	uint32 size;
	byte *errorInfo;
	uint16 reserved2;
	uint32 count;

	DsPcl() {
		control = 0;
		reserved1 = 0;
		submode = 0;
		coding = 0;
		signal = 0;
		next = nullptr;
		buffer = nullptr;
		size = 0;
		errorInfo = nullptr;
		reserved2 = 0;
		count = 0;
	}
} DsPcl;

typedef struct DsPcb {
	uint16 status;
	uint16 signal;
	int32 records;
	uint32 channelMask;
	uint16 audioMask;
	DsPcl **video;
	DsPcl **audio;
	DsPcl **data;

	DsPcb() {
		status = 0;
		signal = 0;
		records = 0;
		channelMask = 0;
		audioMask = 0;
		video = nullptr;
		audio = nullptr;
		data = nullptr;
	}
} DsPcb;

struct DsBuffer;

typedef void (*DsBufferFunc)(uint32 code, DsBuffer *buffer);
typedef void (*DsEventFunc)(uint32 code, uint32 value);
typedef void (*DsStatFunc)(uint32 code, DsStatBlock *block);
typedef void (*DsDiscErrorFunc)();

typedef struct DsBuffer {
	uint32 tag;
	DsBuffer *next;
	byte *address;
	uint32 size;
	DsBufferFunc callback;
	uintptr argument;
	byte status;
	byte coding;

	DsBuffer() {
		tag = 0;
		next = nullptr;
		address = nullptr;
		size = 0;
		callback = nullptr;
		argument = 0;
		status = 0;
		coding = 0;
	}
} DsBuffer;

typedef struct DsBufferSet {
	uint32 tag;
	DsBuffer *video;
	DsBuffer *audio;
	DsBuffer *data;

	DsBufferSet() {
		tag = 0;
		video = nullptr;
		audio = nullptr;
		data = nullptr;
	}
} DsBufferSet;

typedef struct DsDecoder {
	uint32 tag;
	const byte *stream;
	byte type;
	byte mode;
	byte mpeg;
	uint16 runLeft;
	uint16 itemsLeft;

	DsDecoder() {
		tag = 0;
		stream = nullptr;
		type = 0;
		mode = 0;
		mpeg = 0;
		runLeft = 0;
		itemsLeft = 0;
	}
} DsDecoder;

typedef struct DsChannel {
	uint32 tag;
	int16 number;
	const byte *label;
	DsPcl pcl[3][3];
	DsPcl *curPcl[3];
	DsBuffer *curBuffer[3];
	DsBuffer *nextBuffer[3];
	DsDecoder decoder[3];

	DsChannel() {
		int32 i;

		tag = 0;
		number = 0;
		label = nullptr;

		for (i = 0; i < 3; i++) {
			curPcl[i] = nullptr;
			curBuffer[i] = nullptr;
			nextBuffer[i] = nullptr;
		}
	}
} DsChannel;

typedef struct DsFile {
	uint32 tag;
	int16 path;
	byte *header;
	byte *rtrm[32];

	DsFile() {
		int32 i;

		tag = 0;
		path = 0;
		header = nullptr;

		for (i = 0; i < 32; i++)
			rtrm[i] = nullptr;
	}
} DsFile;

typedef struct SoundmapDesc {
	uint16 id;
	uint16 loopStart;
	uint16 loopEnd;
	uint16 loopCount;
	uint16 loopCounter;
	byte *address;
	uint32 size;
	byte *current;
	uint16 groups;
	uint16 groupNumber;
	byte coding;

	SoundmapDesc() {
		id = 0;
		loopStart = 0;
		loopEnd = 0;
		loopCount = 0;
		loopCounter = 0;
		address = nullptr;
		size = 0;
		current = nullptr;
		groups = 0;
		groupNumber = 0;
		coding = 0;
	}
} SoundmapDesc;

typedef void (*FhAudioFunc)(int32 argument);

typedef struct FhAudioSlot {
	byte *cursor;
	uint16 chunks;
	int32 id;
	FhAudioFunc callback;
	int32 argument;

	FhAudioSlot() {
		cursor = nullptr;
		chunks = 0;
		id = 0;
		callback = nullptr;
		argument = 0;
	}
} FhAudioSlot;

typedef struct AlarmEntry {
	int32 id;
	int32 signal;
	uint32 period;
	uint32 next;

	AlarmEntry() {
		id = 0;
		signal = 0;
		period = 0;
		next = 0;
	}
} AlarmEntry;

// FRED GAME

typedef struct SoundInfo {
	byte *data;
	uint32 size;
	byte priority;
	byte channel;
	int32 duration;
	int32 counter;

	SoundInfo() {
		data = nullptr;
		size = 0;
		priority = 0;
		channel = 0;
		duration = 0;
		counter = 0;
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
	void pauseEngineIntern(bool pause) override;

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
	Common::String assetPath(const char *fileName);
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
	byte *getBOLTMemberCDi(BOLTLib *lib, int16 resId);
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
	void initSoundMap();
	void initViewPort();
	void initViewPortList();
	void initCallbacksCDi();
	bool checkCDiFiles();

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

	// Boot (CD-i)
	bool initBOLT();

	// Display (CD-i)
	bool initGraphicsCDi();
	bool openVPath();
	bool setCompMode(int16 *palFlag, int32 *ptrOrgDiff);
	bool initColor();
	bool initInterrupts();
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
	void waitMilliseconds(uint32 milliseconds);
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

	static void setUpNoSaveBackCb(byte *viewPort);
	static void setUpSaveRectCb(byte *viewPort);
	static void setUpFillRectCb(byte *viewPort);
	static void addRectNoSaveBackCb(byte *viewPort, uint16 page, byte *rect);
	static void restoreNoSaveBackCb(byte *viewPort);
	static void restoreSaveRectCb(byte *viewPort);
	static void restoreFillRectCb(byte *viewPort);
	static void doCycleIntCb();

	Common::String csdDevname(int32 type, int32 num);
	Common::String csdDevnameMem(int32 type, int32 num);
	Common::String csdDevparam(const Common::String &name);
	int32 osOpen(const Common::String &name, int32 mode);
	int32 osClose(int32 path);
	int32 osLseek(int32 path, int32 position, int32 whence);
	void osSleep(int32 ticks);
	int32 scAtten(int32 path, uint32 attenuation);
	void pumpSignals();
	void releaseInput();

	typedef void (BoltEngine::*SignalIntercept)(int32 code);

	// Disc stream (CD-i)
	int32 dsInit(int16 videoCount, int16 audioCount, int16 dataCount);
	int32 dsTerm();
	void dsVideoSignalHandler(int32 channelIndex);
	void dsAudioSignalHandler(int32 channelIndex);
	void dsDataSignalHandler(int32 channelIndex);
	void dsPcbSignalHandler(int32 arg);
	void dsSeekSignalHandler(int32 arg);
	void dsDefaultDiscError();
	int32 dsOpen(DsFile *file, const Common::String &name, int32 id, byte *buffer, int16 sectors);
	int32 dsReadDataRecord(int16 path, int32 sector, byte *buffer, int16 sectors);
	int32 dsReadDataStatus();
	void dsReadDataSignalHandler(int32 arg);
	int32 dsLoadRtrMap(DsFile *file, int32 record, byte *buffer, int16 sectors);
	int32 dsPreloadRtrMap(DsFile *file, int32 record, byte *buffer, int16 sectors);
	int32 dsReadRtrMap(DsFile *file, int32 record, byte *buffer, int16 sectors, int16 preload);
	int32 dsDumpRtrMap(DsFile *file, int32 record);
	int32 dsClose(DsFile *file);
	int32 dsAudioDisable(uint32 labelId);
	int32 dsBufferInit(DsBuffer *buffer, DsBuffer *next, byte *address, uint32 size, DsBufferFunc callback, uintptr argument);
	int32 dsBufferSetInit(DsBufferSet *set, DsBuffer *video, DsBuffer *audio, DsBuffer *data);
	int32 dsBufferSize(DsFile *file, uint32 labelId, int16 kind, int16 count, DsDecoder *copyOut);
	int32 dsNextBufferSize(DsDecoder *decoder);
	int32 dsPlay(DsBufferSet *sets, int32 recordCount);
	int32 dsAbort();
	int32 dsSeek(DsFile *file, int16 labelCount, const uint32 *labelIds);
	int32 dsSetupChannel(DsFile *file, uint32 labelId, DsChannel *channel);
	int32 dsDecodeInit(const byte *rtrm, const byte *label, DsDecoder *decoder, int16 type);
	int32 dsDecodeSize(DsDecoder *decoder);
	int32 dsDecodeNext(const byte *list, int16 skip, DsDecoder *decoder);
	const byte *dsFindLabel(DsFile *file, uint32 labelId);
	int32 dsPreinit(int32 videoCount, int32 audioCount, int32 dataCount);
	int32 dsPostinit(int32 videoCount, int32 audioCount, int32 dataCount);
	void dsPreterm();
	void dsPostterm();
	int32 dsAllocSignal(SignalHandler handler, int32 data);
	void dsFreeSignal(int32 code);
	void dsCallback(uint32 code, DsEventFunc function, uint32 value);
	void dsCallback(uint32 code, DsBufferFunc function, DsBuffer *buffer);
	void dsCallback(uint32 code, DsStatFunc function, DsStatBlock *block);

	int32 dsFmvInit();
	int32 dsFmvTerm();
	int32 dsFmvPlay();
	int32 dsFmvAbort();
	int32 dsFmvVideoAbort();
	int32 dsFmvAudioAbort();
	int32 dsFmvSetVideoTriggers(uint32 mask);
	int32 dsFmvSetAudioTriggers(uint32 mask);
	void dsFmvIntercept(int32 code);
	void dsFmvVideoSignalHandler(int32 code);
	void dsFmvAudioSignalHandler(int32 code);

	void termMpeg();
	bool checkMpegVideo(int32 path);
	bool checkMpegAudio(int32 path);
	int32 mvCreate(int32 path, int32 mode);
	int32 mvClose(int32 path, int32 mapDesc);
	int32 mvRelease(int32 path);
	int32 mvOff(int32 path);
	int32 mvAbort(int32 path);
	int32 mvHide(int32 path);
	int32 mvShow(int32 path, int32 mode);
	int32 mvBorcol(int32 path, int32 mapDesc, int32 red, int32 green, int32 blue);
	int32 mvSelstrm(int32 path, int32 mapDesc, int32 stream, int32 arg0, int32 arg1, int32 arg2);
	int32 mvOrg(int32 path, int32 mapDesc, int32 x, int32 y, int32 arg0);
	int32 mvPos(int32 path, int32 mapDesc, int32 x, int32 y, int32 arg0);
	int32 mvImgsize(int32 path, int32 mapDesc, int32 width, int32 height, int32 rate);
	int32 mvWindow(int32 path, int32 mapDesc, int32 x, int32 y, int32 width, int32 height, int32 arg0);
	int32 mvTrigger(int32 path, int32 mask);
	int32 mvStatus(int32 path, byte *status);
	int32 mvCdplay(int32 path, int32 mapDesc, int32 speed, int32 offset, DsPcl *pcl, DsStatBlock *block, int32 syncMode, int32 syncOffset);
	int32 maCreate(int32 path, int32 mode);
	int32 maClose(int32 path, int32 mapDesc);
	int32 maRelease(int32 path);
	int32 maAbort(int32 path);
	int32 maCntrl(int32 path, int32 mapDesc, uint32 attenuation, int32 stream);
	int32 maTrigger(int32 path, int32 mask);
	int32 maCdplay(int32 path, int32 mapDesc, int32 offset, DsPcl *pcl, DsStatBlock *block, int32 videoPath, int32 syncOffset);

	// Audio (CD-i)
	bool createSoundMap();
	void termAudio();
	int32 almCycle(int32 signal, int32 interval);
	int32 almDelete(int32 id);
	void pumpAlarms(uint32 now);
	void termSoundMap();
	int16 playSoundMap(byte *member);
	int16 soundMapStatus();
	int16 waitSoundMap();
	int16 abortSoundMap();
	int16 fhAudioInit(byte *start, int16 sectors, int16 period);
	void fhaChannelInit(FhAudioSlot *queue, int16 *writeIndex, int16 *readIndex);
	int16 fhAudioTerm();
	int16 fhAudioLevel(int16 level);
	int16 fhAudioStart(int16 mask);
	int16 fhAudioStop(int16 mask);
	int32 fhAudioStatus(int16 mask);
	int32 fhAudioFeed(byte *address, int16 sectors, FhAudioFunc callback, int32 argument, int16 mask);
	int16 fhaBlockInsert(byte *address, int16 sectors, FhAudioFunc callback, int32 argument, int32 id, FhAudioSlot *queue, int16 *writeIndex);
	void fhaAlarm(int32 arg);
	void fhaAudioInsert();
	void fhaMixStereoToStereo(const byte *first, const byte *second, byte *dest, int32 count);
	void fhaMixMonoToStereo(const byte *source1, const byte *source2, byte *dest, int32 count);

	static void termSoundMapCb();
	static void fhaAlarmCb(int32 arg);

	// Run length animation (CD-i)
	int32 initRla(const Common::String &name, uint16 id, int32 record, int16 numStreams, const uint32 *labels, const uint16 *words, int16 mode);
	int16 doRla(uint32 startLabel, ControllerRecord *record);
	void termRla();
	void demoRlNext(uint32 code, DsBuffer *buffer);
	void rlNext(uint32 code, DsBuffer *buffer);
	void rlDone(uint32 code, uint32 value);
	void clutNext(uint32 code, DsBuffer *buffer);

	static void demoRlNextCb(uint32 code, DsBuffer *buffer);
	static void rlNextCb(uint32 code, DsBuffer *buffer);
	static void rlDoneCb(uint32 code, uint32 value);
	static void clutNextCb(uint32 code, DsBuffer *buffer);

	static void dsVideoSignalHandlerCb(int32 arg);
	static void dsAudioSignalHandlerCb(int32 arg);
	static void dsDataSignalHandlerCb(int32 arg);
	static void dsPcbSignalHandlerCb(int32 arg);
	static void dsSeekSignalHandlerCb(int32 arg);
	static void dsReadDataSignalHandlerCb(int32 arg);
	static void dsDefaultDiscErrorCb();
	static void dispatchSignalCb(int32 code);
	static void dsFmvInterceptCb(int32 code);

	static void videoSigCb(int32 arg);
	static void doFadeIntCb();
	static void initVPGroupCb();
	static void termVPGroupCb();
	static void termViewPortListCb();

	enum {
		kAudioPath = 4,
		kMpegVideoPath = 6,
		kMpegAudioPath = 7,
		kMaxCursorWidth = 16,
		kMaxCursorHeight = 16
	};

	CdiCompositor *_compositor = nullptr;
	bool _tvPal = false;

	int32 _vPath = 0;
	int32 _aPath = 0;
	int16 _palFlag = 0;
	int16 _saveBack = 0;
	int16 _lctLinkSize = 0;
	int16 _lctLinkOffset = 0;
	int16 _lctSize = 0;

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
	int32 _pumpDepth = 0;
	bool _signalActive[16] = { false };
	byte _signalDeferred[16] = { 0 };
	uint32 _hostButtons = 0;

	enum {
		kDsChannelTag = 0x4348414E,
		kDsBufferTag = 0x42554652,
		kDsBufferSetTag = 0x42534554,
		kDsDecoderTag = 0x44434452,
		kDsFileTag = 0x46494C45,
		kDsErrAbort = 0x60A
	};

	CdiStreamPlayer *_stream = nullptr;
	CdiMpegPlayer *_mpeg = nullptr;
	CdiAudio *_audio = nullptr;
	CdiPointer *_pointer = nullptr;
	bool _fmvFiles = false;

	int16 _dsInitialized = 0;
	DsFile *_dsFile = nullptr;
	DsPcb _dsPcb;
	uint32 _dsFlags = 0;
	int16 _dsPlayback = 0;
	int16 _dsPalFlag = 0;
	DsEventFunc _dsEorFunction = nullptr;
	DsEventFunc _dsTriggerFunction = nullptr;
	DsEventFunc _dsAbortFunction = nullptr;
	DsEventFunc _dsErrorFunction = nullptr;
	DsStatFunc _dsSeekFunction = nullptr;
	DsDiscErrorFunc _dsDiscError = nullptr;

	int32 _dsPlayNRecords = 0;
	int32 _dsPlayNChannels = 0;

	int32 _dsVideoSignal[4] = { 0 };
	int32 _dsAudioSignal[4] = { 0 };
	int32 _dsDataSignal[4] = { 0 };
	int32 _dsPcbSignal = 0;
	int32 _dsSeekSignal = 0;
	int32 _dsReadDataSignal = 0;

	DsChannel _dsChannel[4];
	DsStatBlock _dsStatBlk;
	DsPcl *_dsVideoCil[32] = { nullptr };
	DsPcl *_dsAudioCil[16] = { nullptr };
	DsPcl *_dsDataCil[32] = { nullptr };

	DsPcl _dsReadDataPcl;
	DsPcb _dsReadDataPcb;
	DsPcl *_dsReadDataCil[32] = { nullptr };
	int16 _dsReadDataStatus = 0;

	int16 _dsFmvPlayback = 0;
	int16 _dsFmvChannelIndex = -1;
	uint32 _dsFmvFlags = 0;
	int32 _dsMpegVideoPath = -1;
	int32 _dsMpegAudioPath = -1;
	int32 _dsMpegVideoMapDesc = -1;
	int32 _dsMpegAudioMapDesc = -1;
	DsEventFunc _dsMpegVideoFunction = nullptr;
	DsEventFunc _dsMpegAudioFunction = nullptr;
	int16 _dsMpegVideoDisplayed = 0;
	uint32 _dsMpegVideoTriggerMask = 0;
	uint32 _dsMpegAudioTriggerMask = 0;
	DsStatBlock _dsMpegVideoStatusBlock;
	DsStatBlock _dsMpegAudioStatusBlock;
	SignalIntercept _dsFmvInterceptLink = nullptr;

	int16 _haveDiscError = 0;
	int16 _handlingDiscReadError = 0;

	enum {
		kAlarmCount = 4,
		kFhaGroupSize = 128,
		kErrAlarmFull = 200,
		kErrAlarmParam = 203,
		kErrAlarmId = 216
	};

	int32 _boltSoundMapId = 0;
	SoundmapDesc *_boltSoundDesc = nullptr;
	DsStatBlock _soundMapStat;
	int16 _soundMapStarted = 0;
	AlarmEntry _alarms[kAlarmCount];
	int32 _alarmNextId = 0;
	SoundmapDesc _fhaDescriptor;
	byte _fhaSilence[0x300] = { 0 };
	FhAudioSlot _fhaQueue[2][10];
	int16 _fhaWriteIndex[2] = { 0 };
	int16 _fhaReadIndex[2] = { 0 };
	int32 _fhaFeedId = 0;
	int32 _fhaPlayMask = 0;
	int16 _fhaLastMode = 0;
	byte *_fhaRingWrite = nullptr;
	byte *_fhaRingTracked = nullptr;
	byte *_fhaRingStart = nullptr;
	byte *_fhaRingEnd = nullptr;
	int16 _fhaSourceMono = 0;
	int32 _fhaAlarmSignal = 0;
	int32 _fhaAlarmId = -1;
	int16 _fhaStarted = 0;
	DsStatBlock _fhaStat;

	int16 _rlaMode = 0;
	int16 _rlaHasStreams = 0;
	int16 _rlaDemoPhase = 0;
	int16 _rlaAborted = 0;
	int16 _rlaPictureCount = 0;
	int16 _rlaHeldShown = 0;
	int16 _rlaFirstShown = 0;
	uint16 _rlaHeldCount = 0;
	uint16 _rlaShown = 0;
	int32 _rlaFrames = 0;
	ControllerRecord _rlaController;
	DsFile _rlaFile;
	DsBufferSet _rlaBufferSet;
	DsBuffer _rlaBuffers[9];
	DsBuffer *_rlaPictures[4] = { nullptr };
	DsBuffer *_rlaPaletteA = nullptr;
	DsBuffer *_rlaPaletteB = nullptr;
	byte *_rlaHeldRam = nullptr;
	byte *_rlaDemoRam[2] = { nullptr };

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
	bool nvLoad(void *dest, const char *name, uint16 size);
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
