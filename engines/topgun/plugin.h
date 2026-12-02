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

#ifndef TOPGUN_PLUGIN_H
#define TOPGUN_PLUGIN_H

#include "common/array.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str-array.h"
#include "common/str.h"

#define TG_REGISTRY_PLUGIN_ACTIVE_KEY            "Tamagotchi\\Active"
#define TG_REGISTRY_PLUGIN_SCRAPBOOK_KEY         "Tamagotchi\\Scrapbook"
#define TG_REGISTRY_PLUGIN_DESKTOP_KEY           "Control Panel\\Desktop"

namespace Common {

class INIFile;
class OutSaveFile;

} // End of namespace Common

namespace Graphics {

class Font;
class ManagedSurface;

} // End of namespace Graphics

namespace GUI {

class Dialog;

} // End of namespace GUI

namespace Topgun {

class ChildWindowList;
class MidiSequencer;
class MolSoundDriverRegistry;
class TopgunEngine;
class SpriteBoundsProcedure;
struct ResourceRecord;
struct SpriteInfo_v1_2_4;

enum MmioFlag {
	kMmioRead = 0,
	kMmioWrite = 1,
	kMmioReadWrite = 2,
	kMmioDenyNone = 0x40,
	kMmioDelete = 0x200,
	kMmioCreate = 0x1000,
	kMmioExist = 0x4000
};

enum PluginSceneEvent {
	kPluginSceneLoaded = 1,
	kPluginSceneSwitching = 2,
	kPluginSceneClosed = 3
};

class PluginServices {
public:
	virtual ~PluginServices() {}

	virtual uint16 *variableTable() = 0;

	virtual void setScriptTimer(uint16 timerId, uint32 delay, uint16 script) = 0; // RT_001
	virtual void cancelScriptTimer(uint16 timerId) = 0; // RT_002
	virtual uint16 joystickMessageToIndex(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) = 0; // RT_005
	virtual void setSpriteQueue(uint16 sprite, uint16 data, uint16 flag) = 0; // RT_006
	virtual void setSpritePosition(uint16 sprite, uint16 x, uint16 y) = 0; // RT_007
	virtual void getSpriteRect(uint16 sprite, Common::Rect &rect) = 0; // RT_008
	virtual void setSpriteLevel(uint16 sprite, uint16 level) = 0; // RT_009
	virtual void loadResource(uint16 id) = 0; // RT_021
	virtual void unloadResource(uint16 id) = 0; // RT_022
	virtual void transferSprite(uint16 source, uint16 destination, uint16 data, byte freeSource, byte flag) = 0; // RT_023
	virtual uint16 callScript(uint16 script, uint16 argument1, uint16 argument2) = 0; // RT_024
	virtual void getSpriteFrameIds(uint16 sprite, uint16 *ids) = 0; // RT_025
	virtual uint16 spritesCollide(uint16 first, uint16 second, const Common::Rect *rect) = 0; // RT_027
	virtual void stopSprite(uint16 sprite) = 0; // RT_028
	virtual uint16 isSpriteVisible(uint16 sprite) = 0; // RT_029
	virtual void addCollisionPair(uint16 first, uint16 second, uint16 script, uint16 argument1, uint16 argument2, byte repeat) = 0; // RT_030
	virtual void getSpritePosition(uint16 sprite, Common::Point &position) = 0; // RT_031
	virtual void spriteSkipMessage(uint16 sprite, uint16 count) = 0; // RT_032
	virtual void spriteSwapOrder(uint16 first, uint16 second, uint16 onlyIfSecondAbove, uint16 refresh) = 0; // RT_033
	virtual void getSpriteInfo(uint16 sprite, SpriteInfo_v1_2_4 &info) = 0; // RT_034
	virtual void setSpriteSpeedMotion(uint16 sprite, uint16 speed, uint16 motion) = 0; // RT_035
	virtual char *getString(uint16 id) = 0; // RT_036
	virtual void setString(uint16 id, const char *text) = 0;
	virtual uint16 setText(uint16 id, const char *text) = 0;
	virtual int16 compareStringsIgnoreCase(const char *first, const char *second) = 0;
	virtual void copyStringVariable(uint16 index, char *destination) = 0; // RT_037
	virtual void setScriptResult(uint16 value) = 0; // RT_038
	virtual uint16 getPrivateProfileInt(const char *section, const char *key, uint16 defaultValue) = 0;
	virtual void writePrivateProfileString(const char *section, const char *key, const char *value) = 0;

	virtual char *getVariableString(uint16 id) = 0;
	virtual uint16 readAddress(uint16 address) = 0;
	virtual void writeAddress(uint16 address, uint16 value) = 0;
	virtual uint16 runMessage(uint16 script, const uint16 *arguments, uint16 count) = 0;
	virtual uint16 getModulePath(char *destination, uint16 size) = 0;
	virtual uint16 getErrorFileHandle() = 0;

	virtual uint32 getConstantStringRoom(uint16 id) = 0;
	virtual byte *tgMalloc(uint32 size, uint16 zeroInit) = 0;
	virtual byte *tgFree(byte *block) = 0;
	virtual uint16 globalAlloc(uint32 size) = 0;
	virtual byte *globalLock(uint16 handle, uint32 &size) = 0;
	virtual void globalFree(uint16 handle) = 0;

	virtual ResourceRecord *getResource(uint16 id) = 0;
	virtual bool isPaletteDevice() = 0;
	virtual void getPalette(byte *entries, uint16 first, uint16 count) = 0;
	virtual void replaceSpriteBitmap(uint16 sprite, byte *oldBitmap, byte *newBitmap) = 0;
	virtual byte *deviceBitmapToDibData(const Graphics::ManagedSurface *bitmap, bool remap, byte color) = 0;
	virtual void mapBytes(byte *buffer, uint32 count, const byte *table) = 0;
	virtual byte *expandBitmap(byte *bitmap) = 0;
	virtual void showPrintDialog(const Graphics::ManagedSurface &page, const Common::String &jobName, bool landscape) = 0;
	virtual uint16 createFont(int16 height, const char *face) = 0;
	virtual void deleteFont(uint16 font) = 0;
	virtual const Graphics::Font *getFont(uint16 font) = 0;

	virtual uint16 mmioOpen(const char *name, uint32 flags) = 0;
	virtual uint16 mmioClose(uint16 handle) = 0;
	virtual int32 mmioRead(uint16 handle, byte *buffer, int32 count) = 0;
	virtual int32 mmioWrite(uint16 handle, const byte *buffer, int32 count) = 0;
	virtual int32 mmioSeek(uint16 handle, int32 offset, int origin) = 0;
	virtual Common::StringArray listSaveFiles(const Common::String &pattern) = 0;
	virtual bool isSaveFile(const Common::String &fileName) = 0;
};

class Plugin;

class PluginHost : public PluginServices {
public:
	virtual void setMessageFilter(Plugin *plugin) = 0; // RT_039
	virtual void setNetworkMessageCallback(Plugin *plugin) = 0; // RT_040
	virtual void setScriptHook(Plugin *plugin) = 0;

	// Puts a message that a filter has consumed back in the queue
	virtual void repostMessage(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) = 0;
};

class PluginBase {
public:
	virtual ~PluginBase() {}

	virtual bool init() { return true; }
	virtual void free() = 0;
	virtual int findFunction(const Common::String &name) const = 0;

	virtual void tick() {}
	virtual void focusChanged(bool active) {}
	virtual void pauseChanged(bool paused) {}
	virtual void sceneEvent(uint16 mode, const char *name) {}

	void clearCallbacks() {
		_hasTickCallback = false;
		_hasFocusCallback = false;
		_hasPauseCallback = false;
		_hasSceneCallback = false;
	}

	bool hasTickCallback() const { return _hasTickCallback; }
	bool hasFocusCallback() const { return _hasFocusCallback; }
	bool hasPauseCallback() const { return _hasPauseCallback; }
	bool hasSceneCallback() const { return _hasSceneCallback; }

protected:
	bool _hasTickCallback = false;
	bool _hasFocusCallback = false;
	bool _hasPauseCallback = false;
	bool _hasSceneCallback = false;
};

class Plugin : public PluginBase {
public:
	virtual uint16 callFunction(int function, const uint16 *arguments, uint16 count) = 0;
	virtual uint16 messageFilter(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) { return 0; }
	virtual uint32 windowMessage(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) { return 0; }

	// Called before a script; returning true skips it. The arguments are stored at decreasing addresses
	virtual bool scriptHook(uint16 script, const uint16 *arguments) { return false; }
};

class Plugin32;

enum PluginWindowMessage {
	kPluginWindowSize = 5,
	kPluginWindowQueryClose = 0x11,
	kPluginWindowChar = 0x102
};

class PluginServices32 {
public:
	virtual ~PluginServices32() {}

	virtual MidiSequencer *audioOpenMidiDevice(bool &remapDrums) = 0;
	virtual uint32 audioGetWaveVolume() = 0;
	virtual void audioSetWaveVolume(uint32 volume) = 0;
	virtual uint32 audioGetMidiVolume() = 0;
	virtual void audioSetMidiVolume(uint32 volume) = 0;
	virtual void audioActivate(bool active) = 0;

	virtual bool setScreenResolution(int32 width, int32 height, int32 bits, bool change) = 0;
	virtual Common::Point32 windowGetClientViewportOrigin() = 0;
	virtual void windowFillBlack() = 0;
	virtual void windowPutBitmapRows(int32 x, int32 y, int32 destinationWidth, int32 destinationHeight, int32 sourceWidth, int32 sourceHeight, const byte *pixels, uint32 pitch, const byte *colorTable) = 0;
	virtual void windowSetVideoPalette(const byte *colors, byte *remap, byte *colorTable) = 0;
	virtual void windowRealizePalette() = 0;

	virtual void addModuleReference(PluginBase *plugin) = 0;
	virtual void releaseModuleReference(PluginBase *plugin) = 0;

	virtual void windowSetCallback(Plugin32 *plugin) = 0;
	virtual bool windowIsZoomed() = 0;
	virtual void windowGetScreenSize(uint32 &width, uint32 &height) = 0;
	virtual void windowGetClientSize(uint32 &width, uint32 &height) = 0;
	virtual void windowSetPlacement(uint32 width, uint32 height, bool resizable) = 0;
	virtual void windowSetExtents(int32 windowWidth, int32 windowHeight, int32 viewportWidth, int32 viewportHeight) = 0;
	virtual void windowSetViewportOrigin(int32 x, int32 y) = 0;
	virtual void windowSetCaption(const Common::String &caption) = 0;
	virtual void windowClose() = 0;
	virtual void windowGenerateMouseMove() = 0;
	virtual void windowAddDoubleClickStyle() = 0;
	virtual ChildWindowList *childWindowList() = 0;

	virtual void spriteSetStretch(int32 flag) = 0;
	virtual void setWindowBox(bool windowBox) = 0;
	virtual void updateBrowse() = 0;
	virtual void runScript(int32 script, int32 argument1, int32 argument2) = 0;
	virtual int32 runMessage(int32 script, const int32 *arguments, uint32 count) = 0;
	virtual bool postScript(int32 script, int32 argument1, int32 argument2) = 0;
	virtual bool postMessage(int32 script, const int32 *arguments, uint32 count) = 0;
	virtual char *getString(int32 id) = 0;
	virtual char *getVariableString(int32 id) = 0;
	virtual uint32 getStringRoom(int32 id) = 0;
	virtual void setString(int32 id, const char *text) = 0;
	virtual bool setText(int32 id, const char *text) = 0;
	virtual bool loadResource(int32 id) = 0;
	virtual void unloadResource(int32 id) = 0;
	virtual ResourceRecord *getResource(int32 id) = 0;
	virtual const byte *getResourceData(int32 id, uint32 &size) = 0;
	virtual byte *expandBitmap(byte *bitmap) = 0;
	virtual byte *tgFree(byte *block) = 0;
	virtual bool isPaletteDevice() = 0;
	virtual void getPalette(byte *entries, uint16 first, uint16 count) = 0;
	virtual uint16 spriteSetSendMsg(uint16 enabled) = 0;
	virtual uint16 createFont(int16 height, const char *face) = 0;
	virtual void deleteFont(uint16 font) = 0;
	virtual const Graphics::Font *getFont(uint16 font) = 0;
	virtual bool showPrintDialog(const Graphics::ManagedSurface &page, const Common::String &jobName, bool landscape) = 0;
	virtual bool openUrl(const Common::String &url) = 0;
	virtual uint16 random15Bit() = 0;
	virtual int runModalDialog(GUI::Dialog &dialog) = 0;
	virtual void serviceModalDialog() = 0;
	virtual const uint32 *variableTable() = 0;
	virtual int32 readAddress(int32 address) = 0;
	virtual void writeAddress(int32 address, int32 value) = 0;
	virtual int32 *variableCells(int32 address, uint32 &count) = 0;
	virtual int32 getResourceType(int32 id) = 0;
	virtual bool isResourceLoaded(int32 id) = 0;
	virtual bool setQueue(int32 sprite, int32 queue, bool hide) = 0;
	virtual bool spriteTransfer(int32 source, int32 destination, int32 queue, bool deleteSource) = 0;
	virtual int32 copyResource(int32 id) = 0;
	virtual void deleteResource(int32 id) = 0;
	virtual void resourceSetLevel(int32 id, int32 level) = 0;
	virtual void resourceSetPosition(int32 id, int32 x, int32 y) = 0;
	virtual void setCursorMode(byte mode) = 0;
	virtual Common::Point32 getViewportOrigin() = 0;
	virtual void warpMouse(int32 x, int32 y) = 0;
	virtual bool isKeyDown(int32 key) = 0;
	virtual void spriteShow(uint16 sprite, int32 cel, bool refresh) = 0;
	virtual void spriteHide(uint16 sprite, bool refresh) = 0;
	virtual void spriteEmptyQueue(uint16 sprite) = 0;
	virtual void spriteSetQueue(uint16 sprite, const byte *queue, uint32 size) = 0;
	virtual int32 spriteGetNumCels(uint16 sprite) = 0;
	virtual void spriteGetInfo(uint16 sprite, SpriteInfo_v1_2_4 &info) = 0;
	virtual void spriteGetPosition(uint16 sprite, int32 &x, int32 &y) = 0;
	virtual void spriteSetPosition(uint16 sprite, int32 x, int32 y, int32 relative) = 0;
	virtual bool spriteIsVisible(uint16 sprite) = 0;
	virtual void spritePause(uint16 sprite, bool pause) = 0;
	virtual void spriteSetPickMode(uint16 sprite, uint16 wholeBox, uint16 pickMode) = 0;
	virtual uint16 spritePicked(int32 x, int32 y) = 0;
	virtual int32 spriteGetId(uint16 sprite) = 0;
	virtual int32 spriteGetLevel(uint16 sprite) = 0;
	virtual void spriteSetLevel(uint16 sprite, int32 level) = 0;
	virtual Common::Point32 spriteGetAuxiliaryScrollPos() = 0;
	virtual uint32 spriteGetNumSprites() = 0;
	virtual uint16 spriteGetSprite(uint32 index) = 0;
	virtual void spritePaint(uint16 sprite) = 0;
	virtual byte *spriteDibCreate(int32 width, int32 height, bool zeroed) = 0;
	virtual void spriteDibCopy(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) = 0;
	virtual void spriteReplaceBitmap(uint16 sprite, byte *oldBitmap, byte *newBitmap) = 0;
	virtual void spriteDibFree(byte *bitmap) = 0;
	virtual uint16 spriteCreate(int32 level, byte *bitmap) = 0;
	virtual void spriteDestroy(uint16 sprite, bool hideRefresh, bool freeBitmaps) = 0;
	virtual void spriteSetId(uint16 sprite, int32 id) = 0;
	virtual bool spriteGetBounds(uint16 sprite, Common::Rect32 &bounds) = 0;
	virtual bool spriteGetCell(uint16 sprite, uint32 cel, byte *&bitmap) = 0;
	virtual void spriteSetCell(uint16 sprite, uint32 cel) = 0;
	virtual bool spriteAppendBitmap(uint16 sprite, byte *bitmap) = 0;
	virtual void spriteSetScrollable(uint16 sprite, bool scrollable) = 0;
	virtual bool spriteIsScrollable(uint16 sprite) = 0;
	virtual void spriteScrollOffset(uint16 sprite, int32 deltaX, int32 deltaY) = 0;
	virtual void spriteScrollPosition(uint16 sprite, int32 x, int32 y) = 0;
	virtual int32 spriteGetUserData(uint16 sprite) = 0;
	virtual int32 spriteSetUserData(uint16 sprite, int32 data) = 0;
	virtual void spriteSetBoundsProc(uint16 sprite, SpriteBoundsProcedure *procedure) = 0;
	virtual void spriteSetClipBox(const Common::Rect32 *box) = 0;
	virtual void spritePaintRect(const Common::Rect32 &rect, bool backgroundCoordinates) = 0;
	virtual void spriteAnimate() = 0;
	virtual void spriteScrollDC(const Common::Rect32 &area, int32 deltaX, int32 deltaY, Common::Rect32 &update) = 0;
	virtual void spriteSetAuxiliaryScrollPos(const Common::Point32 &position) = 0;
	virtual void offsetAuxiliaryScrollPos(int32 deltaX, int32 deltaY) = 0;
	virtual void setResourceLoadProc(Plugin32 *plugin) = 0;
	virtual void setResourceUnloadProc(Plugin32 *plugin) = 0;
	virtual MolSoundDriverRegistry *soundDriverRegistry() = 0;
	virtual const char *getSceneName() = 0;
	virtual Common::String getSignonPath() = 0;
	virtual bool saveFileExists(const Common::String &fileName) = 0;
	virtual Common::OutSaveFile *openSaveFile(const Common::String &fileName) = 0;
	virtual void loadSaveProfile(const Common::String &fileName, Common::INIFile &profile) = 0;

	virtual uint32 readResourceData(int32 id, byte *buffer, uint32 count, uint32 offset) = 0;
	virtual uint32 imaToPcm(byte *state, byte *destination, const byte *source, uint32 count, bool stereo) = 0;
	virtual uint32 audioCdTrackCount() = 0;
	virtual uint32 audioCdTrackLength(uint32 track) = 0;
	virtual uint32 audioCdPosition() = 0;
	virtual bool audioCdPlay(uint32 from) = 0;
	virtual void audioCdStop() = 0;
	virtual uint32 audioCdGetVolume() = 0;
	virtual bool audioCdSetVolume(uint32 volume) = 0;

	virtual uint32 mmioOpen(const char *name, uint32 flags) = 0;
	virtual uint32 mmioClose(uint32 handle) = 0;
	virtual int32 mmioRead(uint32 handle, byte *buffer, int32 count) = 0;
	virtual int32 mmioWrite(uint32 handle, const byte *buffer, int32 count) = 0;
	virtual int32 mmioSeek(uint32 handle, int32 offset, int origin) = 0;
	virtual bool mmioRename(const char *oldName, const char *newName) = 0;
	virtual Common::StringArray listSaveFiles(const Common::String &pattern) = 0;
	virtual bool isSaveFile(const Common::String &fileName) = 0;

	virtual bool registryReadBinary(const char *key, const char *valueName, Common::Array<byte> &data) = 0;
	virtual void registryWriteBinary(const char *key, const char *valueName, const byte *data, uint32 size) = 0;
	virtual void registryDeleteValue(const char *key, const char *valueName) = 0;
	virtual bool registryEnumValue(const char *key, uint32 index, Common::String &valueName) = 0;
	virtual uint32 registryGetValueCount(const char *key) = 0;
	virtual uint32 registryGetMaxValueSize(const char *key) = 0;
	virtual void registryReadString(const char *key, const char *valueName, char *destination) = 0;
	virtual void registryWriteString(const char *key, const char *valueName, const char *value) = 0;
};

class Plugin32 : public PluginBase {
public:
	virtual int32 callFunction(int function, const int32 *arguments, uint32 count) = 0;
	virtual int32 hostWindowCallback(uint32 message, uint32 wParam, uint32 lParam) { return 0; }
	virtual bool editCtrlSubclassProc(uint32 window, uint32 message, uint32 wParam) { return false; }
	virtual void resourceLoaded(int32 id, int32 type) {}
	virtual void resourceUnloading(int32 id, int32 type) {}
};

PluginBase *createPlugin(const Common::String &name, PluginHost *host, const TopgunEngine *engine);
Plugin32 *createPlugin32(const Common::String &name, PluginServices32 *host, bool firstBuild);

} // End of namespace Topgun

#endif // TOPGUN_PLUGIN_H
