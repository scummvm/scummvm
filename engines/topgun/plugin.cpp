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

#include "common/archive.h"
#include "common/config-manager.h"
#include "common/endian.h"
#include "common/events.h"
#include "common/savefile.h"
#include "common/system.h"
#include "common/textconsole.h"
#include "common/ustr.h"
#include "common/util.h"
#include "gui/dialog.h"

#include "topgun/child_windows.h"
#include "topgun/display.h"
#include "topgun/games/ace/ace1util.h"
#include "topgun/games/ace/dynalloc.h"
#include "topgun/games/ace/fileio.h"
#include "topgun/games/ace/pathfind.h"
#include "topgun/games/barney/barny7th.h"
#include "topgun/games/barney/toy7th.h"
#include "topgun/games/battle/battle.h"
#include "topgun/games/battledemo/battledemo.h"
#include "topgun/games/mol/canvas.h"
#include "topgun/games/mol/eventmgr.h"
#include "topgun/games/mol/linmgr.h"
#include "topgun/games/mol/mol7th.h"
#include "topgun/games/mol/molfileio.h"
#include "topgun/games/mol/smacker.h"
#include "topgun/games/mol/waveplay.h"
#include "topgun/games/mol/window7th.h"
#include "topgun/games/mol/ydkj.h"
#include "topgun/games/reading/readbook.h"
#include "topgun/games/reading/readdb.h"
#include "topgun/games/reading/readdbfg.h"
#include "topgun/games/reading/readdbhr.h"
#include "topgun/games/reading/readdbms.h"
#include "topgun/games/tama/tama7th.h"
#include "topgun/games/virgil/re.h"
#include "topgun/games/virgil/wordlist.h"
#include "topgun/libraries/resource/resource_v1_2_4.h"
#include "topgun/libraries/sprite/sprite_v1_2_4.h"
#include "topgun/libraries/utils/utils.h"
#include "topgun/plugin.h"
#include "topgun/topgun_v2_0.h"

namespace Topgun {

struct MmioFile {
	bool open;
	bool writable;
	bool modified;
	Common::String name;
	Common::Array<byte> data;
	uint32 position;

	MmioFile() : open(false), writable(false), modified(false), position(0) {}
};

class MmioFiles {
public:
	MmioFiles(const Common::String &savePrefix, const Common::String &otherReleases) : _savePrefix(savePrefix), _otherReleases(otherReleases) {}
	~MmioFiles();

	uint32 open(const char *name, uint32 flags);
	uint32 close(uint32 handle);
	int32 read(uint32 handle, byte *buffer, int32 count);
	int32 write(uint32 handle, const byte *buffer, int32 count);
	int32 seek(uint32 handle, int32 offset, int origin);
	bool rename(const char *oldName, const char *newName);
	Common::StringArray listSaveFiles(const Common::String &pattern);
	bool isSaveFile(const Common::String &fileName);

private:
	MmioFile *findFile(uint32 handle);
	Common::String lastComponent(const char *name) const;

	Common::String _savePrefix;
	Common::String _otherReleases;
	Common::Array<MmioFile> _files;
};

class EnginePluginHost : public PluginHost {
public:
	EnginePluginHost(TopgunEngine_v1_2 *engine) : _engine(engine), _files(engine->getPluginSaveFileName(Common::String()), engine->getGameId() + "-") {}
	~EnginePluginHost() override;

	uint16 *variableTable() override;
	void setScriptTimer(uint16 timerId, uint32 delay, uint16 script) override;
	void cancelScriptTimer(uint16 timerId) override;
	uint16 joystickMessageToIndex(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) override;
	void setSpriteQueue(uint16 sprite, uint16 data, uint16 flag) override;
	void setSpritePosition(uint16 sprite, uint16 x, uint16 y) override;
	void getSpriteRect(uint16 sprite, Common::Rect &rect) override;
	void setSpriteLevel(uint16 sprite, uint16 level) override;
	void loadResource(uint16 id) override;
	void unloadResource(uint16 id) override;
	void transferSprite(uint16 source, uint16 destination, uint16 data, byte freeSource, byte flag) override;
	uint16 callScript(uint16 script, uint16 argument1, uint16 argument2) override;
	void getSpriteFrameIds(uint16 sprite, uint16 *ids) override;
	uint16 spritesCollide(uint16 first, uint16 second, const Common::Rect *rect) override;
	void stopSprite(uint16 sprite) override;
	uint16 isSpriteVisible(uint16 sprite) override;
	void addCollisionPair(uint16 first, uint16 second, uint16 script, uint16 argument1, uint16 argument2, byte repeat) override;
	void getSpritePosition(uint16 sprite, Common::Point &position) override;
	void spriteSkipMessage(uint16 sprite, uint16 count) override;
	void spriteSwapOrder(uint16 first, uint16 second, uint16 onlyIfSecondAbove, uint16 refresh) override;
	void getSpriteInfo(uint16 sprite, SpriteInfo_v1_2_4 &info) override;
	void setSpriteSpeedMotion(uint16 sprite, uint16 speed, uint16 motion) override;
	char *getString(uint16 id) override;
	void setString(uint16 id, const char *text) override;
	uint16 setText(uint16 id, const char *text) override;
	int16 compareStringsIgnoreCase(const char *first, const char *second) override;
	uint32 getConstantStringRoom(uint16 id) override;
	byte *tgMalloc(uint32 size, uint16 zeroInit) override;
	byte *tgFree(byte *block) override;
	uint16 globalAlloc(uint32 size) override;
	byte *globalLock(uint16 handle, uint32 &size) override;
	void globalFree(uint16 handle) override;
	ResourceRecord *getResource(uint16 id) override;
	bool isPaletteDevice() override;
	void getPalette(byte *entries, uint16 first, uint16 count) override;
	void replaceSpriteBitmap(uint16 sprite, byte *oldBitmap, byte *newBitmap) override;
	byte *deviceBitmapToDibData(const Graphics::ManagedSurface *bitmap, bool remap, byte color) override;
	void mapBytes(byte *buffer, uint32 count, const byte *table) override;
	byte *expandBitmap(byte *bitmap) override;
	void showPrintDialog(const Graphics::ManagedSurface &page, const Common::String &jobName, bool landscape) override;
	uint16 createFont(int16 height, const char *face) override;
	void deleteFont(uint16 font) override;
	const Graphics::Font *getFont(uint16 font) override;
	void copyStringVariable(uint16 index, char *destination) override;
	void setScriptResult(uint16 value) override;
	uint16 getPrivateProfileInt(const char *section, const char *key, uint16 defaultValue) override;
	void writePrivateProfileString(const char *section, const char *key, const char *value) override;
	char *getVariableString(uint16 id) override;
	uint16 readAddress(uint16 address) override;
	void writeAddress(uint16 address, uint16 value) override;
	uint16 runMessage(uint16 script, const uint16 *arguments, uint16 count) override;
	uint16 getModulePath(char *destination, uint16 size) override;
	uint16 getErrorFileHandle() override;
	uint16 mmioOpen(const char *name, uint32 flags) override;
	uint16 mmioClose(uint16 handle) override;
	int32 mmioRead(uint16 handle, byte *buffer, int32 count) override;
	int32 mmioWrite(uint16 handle, const byte *buffer, int32 count) override;
	int32 mmioSeek(uint16 handle, int32 offset, int origin) override;
	Common::StringArray listSaveFiles(const Common::String &pattern) override;
	bool isSaveFile(const Common::String &fileName) override;
	void setMessageFilter(Plugin *plugin) override;
	void setNetworkMessageCallback(Plugin *plugin) override;
	void setScriptHook(Plugin *plugin) override;
	void repostMessage(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) override;

private:
	TopgunEngine_v1_2 *_engine;
	MmioFiles _files;
	Common::Array<Common::Array<byte> *> _globalBlocks;
};

class EnginePluginHost32 : public PluginServices32 {
public:
	EnginePluginHost32(TopgunEngine_v1_2_4 *engine) : _engine(engine), _files(engine->getPluginSaveFileName(Common::String()), engine->getGameId() + "-") {}

	MidiSequencer *audioOpenMidiDevice(bool &remapDrums) override;
	uint32 audioGetWaveVolume() override;
	void audioSetWaveVolume(uint32 volume) override;
	uint32 audioGetMidiVolume() override;
	void audioSetMidiVolume(uint32 volume) override;
	void audioActivate(bool active) override;
	bool setScreenResolution(int32 width, int32 height, int32 bits, bool change) override;
	Common::Point32 windowGetClientViewportOrigin() override;
	void windowFillBlack() override;
	void windowPutBitmapRows(int32 x, int32 y, int32 destinationWidth, int32 destinationHeight, int32 sourceWidth, int32 sourceHeight, const byte *pixels, uint32 pitch, const byte *colorTable) override;
	void windowSetVideoPalette(const byte *colors, byte *remap, byte *colorTable) override;
	void windowRealizePalette() override;
	void addModuleReference(PluginBase *plugin) override;
	void releaseModuleReference(PluginBase *plugin) override;
	void windowSetCallback(Plugin32 *plugin) override;
	bool windowIsZoomed() override;
	void windowGetScreenSize(uint32 &width, uint32 &height) override;
	void windowGetClientSize(uint32 &width, uint32 &height) override;
	void windowSetPlacement(uint32 width, uint32 height, bool resizable) override;
	void windowSetExtents(int32 windowWidth, int32 windowHeight, int32 viewportWidth, int32 viewportHeight) override;
	void windowSetViewportOrigin(int32 x, int32 y) override;
	void windowSetCaption(const Common::String &caption) override;
	void windowClose() override;
	void windowGenerateMouseMove() override;
	void windowAddDoubleClickStyle() override;
	ChildWindowList *childWindowList() override;
	void spriteSetStretch(int32 flag) override;
	void setWindowBox(bool windowBox) override;
	void updateBrowse() override;
	void runScript(int32 script, int32 argument1, int32 argument2) override;
	int32 runMessage(int32 script, const int32 *arguments, uint32 count) override;
	bool postScript(int32 script, int32 argument1, int32 argument2) override;
	bool postMessage(int32 script, const int32 *arguments, uint32 count) override;
	char *getString(int32 id) override;
	char *getVariableString(int32 id) override;
	uint32 getStringRoom(int32 id) override;
	void setString(int32 id, const char *text) override;
	bool setText(int32 id, const char *text) override;
	bool loadResource(int32 id) override;
	void unloadResource(int32 id) override;
	ResourceRecord *getResource(int32 id) override;
	const byte *getResourceData(int32 id, uint32 &size) override;
	byte *expandBitmap(byte *bitmap) override;
	byte *tgFree(byte *block) override;
	bool isPaletteDevice() override;
	void getPalette(byte *entries, uint16 first, uint16 count) override;
	uint16 spriteSetSendMsg(uint16 enabled) override;
	uint16 createFont(int16 height, const char *face) override;
	void deleteFont(uint16 font) override;
	const Graphics::Font *getFont(uint16 font) override;
	bool showPrintDialog(const Graphics::ManagedSurface &page, const Common::String &jobName, bool landscape) override;
	bool openUrl(const Common::String &url) override;
	uint16 random15Bit() override;
	int runModalDialog(GUI::Dialog &dialog) override;
	void serviceModalDialog() override;
	const uint32 *variableTable() override;
	int32 readAddress(int32 address) override;
	void writeAddress(int32 address, int32 value) override;
	int32 *variableCells(int32 address, uint32 &count) override;
	int32 getResourceType(int32 id) override;
	bool isResourceLoaded(int32 id) override;
	bool setQueue(int32 sprite, int32 queue, bool hide) override;
	bool spriteTransfer(int32 source, int32 destination, int32 queue, bool deleteSource) override;
	int32 copyResource(int32 id) override;
	void deleteResource(int32 id) override;
	void resourceSetLevel(int32 id, int32 level) override;
	void resourceSetPosition(int32 id, int32 x, int32 y) override;
	void setCursorMode(byte mode) override;
	Common::Point32 getViewportOrigin() override;
	void warpMouse(int32 x, int32 y) override;
	bool isKeyDown(int32 key) override;
	void spriteShow(uint16 sprite, int32 cel, bool refresh) override;
	void spriteHide(uint16 sprite, bool refresh) override;
	void spriteEmptyQueue(uint16 sprite) override;
	void spriteSetQueue(uint16 sprite, const byte *queue, uint32 size) override;
	int32 spriteGetNumCels(uint16 sprite) override;
	void spriteGetInfo(uint16 sprite, SpriteInfo_v1_2_4 &info) override;
	void spriteGetPosition(uint16 sprite, int32 &x, int32 &y) override;
	void spriteSetPosition(uint16 sprite, int32 x, int32 y, int32 relative) override;
	bool spriteIsVisible(uint16 sprite) override;
	void spritePause(uint16 sprite, bool pause) override;
	void spriteSetPickMode(uint16 sprite, uint16 wholeBox, uint16 pickMode) override;
	uint16 spritePicked(int32 x, int32 y) override;
	int32 spriteGetId(uint16 sprite) override;
	int32 spriteGetLevel(uint16 sprite) override;
	void spriteSetLevel(uint16 sprite, int32 level) override;
	Common::Point32 spriteGetAuxiliaryScrollPos() override;
	uint32 spriteGetNumSprites() override;
	uint16 spriteGetSprite(uint32 index) override;
	void spritePaint(uint16 sprite) override;
	byte *spriteDibCreate(int32 width, int32 height, bool zeroed) override;
	void spriteDibCopy(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) override;
	void spriteReplaceBitmap(uint16 sprite, byte *oldBitmap, byte *newBitmap) override;
	void spriteDibFree(byte *bitmap) override;
	uint16 spriteCreate(int32 level, byte *bitmap) override;
	void spriteDestroy(uint16 sprite, bool hideRefresh, bool freeBitmaps) override;
	void spriteSetId(uint16 sprite, int32 id) override;
	bool spriteGetBounds(uint16 sprite, Common::Rect32 &bounds) override;
	bool spriteGetCell(uint16 sprite, uint32 cel, byte *&bitmap) override;
	void spriteSetCell(uint16 sprite, uint32 cel) override;
	bool spriteAppendBitmap(uint16 sprite, byte *bitmap) override;
	void spriteSetScrollable(uint16 sprite, bool scrollable) override;
	bool spriteIsScrollable(uint16 sprite) override;
	void spriteScrollOffset(uint16 sprite, int32 deltaX, int32 deltaY) override;
	void spriteScrollPosition(uint16 sprite, int32 x, int32 y) override;
	int32 spriteGetUserData(uint16 sprite) override;
	int32 spriteSetUserData(uint16 sprite, int32 data) override;
	void spriteSetBoundsProc(uint16 sprite, SpriteBoundsProcedure *procedure) override;
	void spriteSetClipBox(const Common::Rect32 *box) override;
	void spritePaintRect(const Common::Rect32 &rect, bool backgroundCoordinates) override;
	void spriteAnimate() override;
	void spriteScrollDC(const Common::Rect32 &area, int32 deltaX, int32 deltaY, Common::Rect32 &update) override;
	void spriteSetAuxiliaryScrollPos(const Common::Point32 &position) override;
	void offsetAuxiliaryScrollPos(int32 deltaX, int32 deltaY) override;
	void setResourceLoadProc(Plugin32 *plugin) override;
	void setResourceUnloadProc(Plugin32 *plugin) override;
	const char *getSceneName() override;
	Common::String getSignonPath() override;
	bool saveFileExists(const Common::String &fileName) override;
	Common::OutSaveFile *openSaveFile(const Common::String &fileName) override;
	void loadSaveProfile(const Common::String &fileName, Common::INIFile &profile) override;
	uint32 readResourceData(int32 id, byte *buffer, uint32 count, uint32 offset) override;
	uint32 imaToPcm(byte *state, byte *destination, const byte *source, uint32 count, bool stereo) override;
	uint32 audioCdTrackCount() override;
	uint32 audioCdTrackLength(uint32 track) override;
	uint32 audioCdPosition() override;
	bool audioCdPlay(uint32 from) override;
	void audioCdStop() override;
	uint32 audioCdGetVolume() override;
	bool audioCdSetVolume(uint32 volume) override;
	uint32 mmioOpen(const char *name, uint32 flags) override;
	uint32 mmioClose(uint32 handle) override;
	int32 mmioRead(uint32 handle, byte *buffer, int32 count) override;
	int32 mmioWrite(uint32 handle, const byte *buffer, int32 count) override;
	int32 mmioSeek(uint32 handle, int32 offset, int origin) override;
	bool mmioRename(const char *oldName, const char *newName) override;
	Common::StringArray listSaveFiles(const Common::String &pattern) override;
	bool isSaveFile(const Common::String &fileName) override;
	bool registryReadBinary(const char *key, const char *valueName, Common::Array<byte> &data) override;
	void registryWriteBinary(const char *key, const char *valueName, const byte *data, uint32 size) override;
	void registryDeleteValue(const char *key, const char *valueName) override;
	bool registryEnumValue(const char *key, uint32 index, Common::String &valueName) override;
	uint32 registryGetValueCount(const char *key) override;
	uint32 registryGetMaxValueSize(const char *key) override;
	void registryReadString(const char *key, const char *valueName, char *destination) override;
	void registryWriteString(const char *key, const char *valueName, const char *value) override;

private:
	void buildRunRecord(byte *record, int32 script, const int32 *arguments, uint32 count) const;

	TopgunEngine_v1_2_4 *_engine;
	MmioFiles _files;
	uint32 _windowWidth = 0;
	uint32 _windowHeight = 0;
	bool _windowZoomed = false;
};

MidiSequencer *EnginePluginHost32::audioOpenMidiDevice(bool &remapDrums) {
	return _engine->audioLib()->audioOpenMidiDevice(remapDrums);
}

uint32 EnginePluginHost32::audioGetWaveVolume() {
	return _engine->audioLib()->audioGetWaveVolume();
}

void EnginePluginHost32::audioSetWaveVolume(uint32 volume) {
	_engine->audioLib()->audioSetWaveVolume(volume);
}

uint32 EnginePluginHost32::audioGetMidiVolume() {
	return _engine->audioLib()->audioGetMidiVolume();
}

void EnginePluginHost32::audioSetMidiVolume(uint32 volume) {
	_engine->audioLib()->audioSetMidiVolume(volume);
}

void EnginePluginHost32::audioActivate(bool active) {
	_engine->audioLib()->audioActivate(active ? 1 : 0);
}

bool EnginePluginHost32::setScreenResolution(int32 width, int32 height, int32 bits, bool change) {
	return _engine->setScreenResolution(width, height, bits, change);
}

Common::Point32 EnginePluginHost32::windowGetClientViewportOrigin() {
	const Common::Point &origin = _engine->display()->clientViewportOrigin();

	return Common::Point32(origin.x, origin.y);
}

void EnginePluginHost32::windowFillBlack() {
	_engine->display()->clearScreen();
}

void EnginePluginHost32::windowPutBitmapRows(int32 x, int32 y, int32 destinationWidth, int32 destinationHeight, int32 sourceWidth, int32 sourceHeight, const byte *pixels, uint32 pitch, const byte *colorTable) {
	_engine->display()->putBitmapRowsStretched((int16)x, (int16)y, (uint16)destinationWidth, (uint16)destinationHeight, (uint16)sourceWidth, (uint16)sourceHeight, pixels, (uint16)pitch, colorTable);
}

void EnginePluginHost32::windowSetVideoPalette(const byte *colors, byte *remap, byte *colorTable) {
	_engine->display()->setVideoPalette(colors, remap, colorTable);
}

void EnginePluginHost32::windowRealizePalette() {
	_engine->display()->applyScreenPalette();
}

void EnginePluginHost32::addModuleReference(PluginBase *plugin) {
	for (uint32 i = 0; i < _engine->_pluginModules.size(); i++) {
		if (_engine->_pluginModules[i]->plugin == plugin) {
			_engine->_pluginModules[i]->refCount++;
			return;
		}
	}
}

void EnginePluginHost32::releaseModuleReference(PluginBase *plugin) {
	for (uint32 i = 0; i < _engine->_pluginModules.size(); i++) {
		if (_engine->_pluginModules[i]->plugin == plugin) {
			_engine->freePluginModule(_engine->_pluginModules[i]);
			return;
		}
	}
}

void EnginePluginHost32::windowSetCallback(Plugin32 *plugin) {
	_engine->_hostWindowPlugin = plugin;
}

bool EnginePluginHost32::windowIsZoomed() {
	return _windowZoomed;
}

void EnginePluginHost32::windowGetScreenSize(uint32 &width, uint32 &height) {
	width = _engine->display()->width();
	height = _engine->display()->height();
}

void EnginePluginHost32::windowGetClientSize(uint32 &width, uint32 &height) {
	width = _windowWidth;
	height = _windowHeight;
}

void EnginePluginHost32::windowSetPlacement(uint32 width, uint32 height, bool resizable) {
	if (_windowZoomed)
		return;

	if (resizable && ConfMan.hasKey("maximized_window") && ConfMan.getBool("maximized_window")) {
		_windowZoomed = true;
		windowGetScreenSize(width, height);
	} else if (width == 0 || height == 0 || (width == _windowWidth && height == _windowHeight)) {
		return;
	}

	_windowWidth = width;
	_windowHeight = height;
	_engine->setScreenSize((uint16)width, (uint16)height);
	_engine->invalidateScreen();

	if (_engine->_hostWindowPlugin)
		_engine->_hostWindowPlugin->hostWindowCallback(kPluginWindowSize, 0, (height << 16) | (width & 0xFFFF));
}

void EnginePluginHost32::windowSetExtents(int32 windowWidth, int32 windowHeight, int32 viewportWidth, int32 viewportHeight) {
	_engine->display()->setExtents(windowWidth, windowHeight, viewportWidth, viewportHeight);
}

void EnginePluginHost32::windowSetViewportOrigin(int32 x, int32 y) {
	_engine->display()->setViewportOrigin((int16)x, (int16)y);
}

void EnginePluginHost32::windowSetCaption(const Common::String &caption) {
	g_system->setWindowCaption(Common::U32String(caption.c_str(), _engine->getTextCodePage()));
}

void EnginePluginHost32::windowClose() {
	_engine->postMessage(kMsgV2_0_6HostWindowClose, 0, 0);
}

void EnginePluginHost32::windowGenerateMouseMove() {
	Common::Point position = g_system->getEventManager()->getMousePos();

	Message message;
	message.id = kMsgV1_2MouseMove;
	message.data = ((uint32)(uint16)position.y << 16) | (uint16)position.x;

	_engine->_childWindowList->routeMouse(message);
	_engine->drainMessage(kMsgV1_2MouseMove);
	_engine->postMessage(message.id, message.param, message.data);
}

void EnginePluginHost32::windowAddDoubleClickStyle() {
	_engine->_classDoubleClicks = true;
}

ChildWindowList *EnginePluginHost32::childWindowList() {
	return _engine->_childWindowList;
}

void EnginePluginHost32::spriteSetStretch(int32 flag) {
	_engine->spriteLib()->spriteSetStretch(flag);
}

void EnginePluginHost32::setWindowBox(bool windowBox) {
	_engine->_screenBox = windowBox;
}

void EnginePluginHost32::updateBrowse() {
	_engine->refreshHoverAtCursor();
}

void EnginePluginHost32::runScript(int32 script, int32 argument1, int32 argument2) {
	byte record[TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE] = {};

	WRITE_LE_UINT32(record + 2, (uint32)script);
	record[TG_SCRIPT_V2_0_6_CALL_FRAME_SLOTS] = TG_SCRIPT_V2_0_HOST_FRAME_SLOTS;
	record[TG_SCRIPT_V2_0_6_CALL_COUNT] = 2;
	WRITE_LE_UINT32(record + TG_SCRIPT_V2_0_6_CALL_HEADER_SIZE, (uint32)argument1);
	WRITE_LE_UINT32(record + TG_SCRIPT_V2_0_6_CALL_HEADER_SIZE + 4, (uint32)argument2);

	static_cast<TopgunEngine_v2_0 *>(_engine)->callScriptWithArguments(record);
}

void EnginePluginHost32::buildRunRecord(byte *record, int32 script, const int32 *arguments, uint32 count) const {
	WRITE_LE_UINT32(record + 2, (uint32)script);
	record[TG_SCRIPT_V2_0_6_CALL_FRAME_SLOTS] = TG_SCRIPT_V2_0_HOST_FRAME_SLOTS;
	record[TG_SCRIPT_V2_0_6_CALL_COUNT] = (byte)count;

	for (uint32 i = 0; i < count; i++)
		WRITE_LE_UINT32(record + TG_SCRIPT_V2_0_6_CALL_HEADER_SIZE + 4 * i, (uint32)arguments[i]);
}

int32 EnginePluginHost32::runMessage(int32 script, const int32 *arguments, uint32 count) {
	byte record[TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE] = {};

	if (count > TG_SCRIPT_V2_0_6_CALL_MAX_ARGUMENTS) {
		warning("EnginePluginHost32::runMessage(): %u arguments are too many", count);
		count = TG_SCRIPT_V2_0_6_CALL_MAX_ARGUMENTS;
	}

	buildRunRecord(record, script, arguments, count);

	_engine->_scriptResult = 1;
	static_cast<TopgunEngine_v2_0 *>(_engine)->callScriptWithArguments(record);

	return _engine->_scriptResult;
}

bool EnginePluginHost32::postScript(int32 script, int32 argument1, int32 argument2) {
	return _engine->enqueuePostedScriptRun(script, argument1, argument2);
}

bool EnginePluginHost32::postMessage(int32 script, const int32 *arguments, uint32 count) {
	byte record[TG_SCRIPT_V2_0_6_POSTED_RUN_SIZE] = {};

	if (count > TG_SCRIPT_V2_0_6_CALL_MAX_ARGUMENTS) {
		warning("EnginePluginHost32::postMessage(): %u arguments are too many", count);
		count = TG_SCRIPT_V2_0_6_CALL_MAX_ARGUMENTS;
	}

	buildRunRecord(record, script, arguments, count);

	return _engine->enqueuePostedRecord(record);
}

char *EnginePluginHost32::getString(int32 id) {
	return _engine->getStringFromId(id);
}

char *EnginePluginHost32::getVariableString(int32 id) {
	if (id == 0 || _engine->isConstantString(id))
		return nullptr;

	return _engine->getStringFromId(id);
}

uint32 EnginePluginHost32::getStringRoom(int32 id) {
	if (!_engine->getStringFromId(id))
		return 0;

	return _engine->getStringRoom(id);
}

void EnginePluginHost32::setString(int32 id, const char *text) {
	_engine->setStringSlot((uint32)id, text);
}

bool EnginePluginHost32::setText(int32 id, const char *text) {
	return _engine->setTextResourceString(id, text);
}

bool EnginePluginHost32::loadResource(int32 id) {
	return _engine->validateAndGetResourceByType(id, _engine->resourceLib()->resGetType(_engine->_file, id));
}

void EnginePluginHost32::unloadResource(int32 id) {
	if ((uint32)id >= (uint32)_engine->_numFileResources)
		_engine->builtinDeleteResource(id);
	else
		_engine->destroyResourceObjectByType(id, _engine->resourceLib()->resGetType(_engine->_file, id));
}

ResourceRecord *EnginePluginHost32::getResource(int32 id) {
	if (!_engine->isRecordIndexValid(id, "getResource"))
		return nullptr;

	return &_engine->_records[id];
}

const byte *EnginePluginHost32::getResourceData(int32 id, uint32 &size) {
	size = 0;

	if (!_engine->isRecordIndexValid(id, "getResourceData"))
		return nullptr;

	if (!_engine->_records[id].data) {
		warning("EnginePluginHost32::getResourceData(): the resource %d has no data", id);
		return nullptr;
	}

	size = _engine->_records[id].size;
	return _engine->_records[id].data;
}

byte *EnginePluginHost32::expandBitmap(byte *bitmap) {
	return _engine->resourceLib()->resExpandBitmap(_engine->_file, bitmap);
}

byte *EnginePluginHost32::tgFree(byte *block) {
	return _engine->utilsLibrary()->tgFree(block);
}

bool EnginePluginHost32::isPaletteDevice() {
	return _engine->display()->hasPalette();
}

void EnginePluginHost32::getPalette(byte *entries, uint16 first, uint16 count) {
	_engine->spriteLib()->spriteGetPalette(entries, first, count);
}

uint16 EnginePluginHost32::spriteSetSendMsg(uint16 enabled) {
	return _engine->spriteLib()->spriteSetSendMsg(enabled);
}

uint16 EnginePluginHost32::createFont(int16 height, const char *face) {
	return _engine->createTextObjectFont(height, face);
}

void EnginePluginHost32::deleteFont(uint16 font) {
	_engine->deleteTextObjectFont(font);
}

const Graphics::Font *EnginePluginHost32::getFont(uint16 font) {
	return _engine->getTextFont(font);
}

bool EnginePluginHost32::showPrintDialog(const Graphics::ManagedSurface &page, const Common::String &jobName, bool landscape) {
	return _engine->showPrintDialog(page, jobName, landscape);
}

bool EnginePluginHost32::openUrl(const Common::String &url) {
	return g_system->openUrl(url);
}

uint16 EnginePluginHost32::random15Bit() {
	return _engine->getRandom15Bit();
}

int EnginePluginHost32::runModalDialog(GUI::Dialog &dialog) {
	_engine->_childWindowList->setFocus(kChildWindowGame);
	_engine->_childWindowList->releaseCapture();

	if (_engine->_paintPending)
		_engine->handlePaintMessage();

	_engine->presentScreenAndWait();

	int result = dialog.runModal();

	if (Engine::shouldQuit())
		return -1;

	return result;
}

void EnginePluginHost32::serviceModalDialog() {
	_engine->audioLib()->midiServiceTick();
}

const uint32 *EnginePluginHost32::variableTable() {
	return _engine->_variableTable.longs;
}

int32 EnginePluginHost32::readAddress(int32 address) {
	return _engine->readAddress(address);
}

void EnginePluginHost32::writeAddress(int32 address, int32 value) {
	_engine->writeAddress(address, value);
}

int32 *EnginePluginHost32::variableCells(int32 address, uint32 &count) {
	uint32 offset = (uint32)address - TG_SCRIPT_V2_0_6_TABLE_ADDRESS;

	if ((offset & 3) != 0 || offset / 4 >= TG_HOST_V1_2_TABLE_SIZE) {
		warning("EnginePluginHost32::variableCells(): address 0x%X is not inside the variable table", (uint32)address);
		count = 0;
		return nullptr;
	}

	uint32 index = offset / 4;

	if (count > TG_HOST_V1_2_TABLE_SIZE - index) {
		warning("EnginePluginHost32::variableCells(): %u variables from address 0x%X do not fit in the variable table", count, (uint32)address);
		count = TG_HOST_V1_2_TABLE_SIZE - index;
	}

	return reinterpret_cast<int32 *>(&_engine->_variableTable.longs[index]);
}

int32 EnginePluginHost32::getResourceType(int32 id) {
	return _engine->resourceLib()->resGetType(_engine->_file, id);
}

bool EnginePluginHost32::isResourceLoaded(int32 id) {
	return _engine->isResourceObjectLoaded(id, _engine->resourceLib()->resGetType(_engine->_file, id));
}

bool EnginePluginHost32::setQueue(int32 sprite, int32 queue, bool hide) {
	return _engine->o_setSpriteQueue(sprite, queue, hide);
}

bool EnginePluginHost32::spriteTransfer(int32 source, int32 destination, int32 queue, bool deleteSource) {
	byte record[18] = {};

	WRITE_LE_UINT32(record + 2, (uint32)source);
	WRITE_LE_UINT32(record + 6, (uint32)destination);
	WRITE_LE_UINT32(record + 10, (uint32)queue);
	record[14] = deleteSource ? 1 : 0;

	return _engine->o_transferSprite(record);
}

int32 EnginePluginHost32::copyResource(int32 id) {
	return _engine->builtinCopyResource(id);
}

void EnginePluginHost32::deleteResource(int32 id) {
	unloadResource(id);
}

void EnginePluginHost32::resourceSetLevel(int32 id, int32 level) {
	if (!_engine->isResourceObjectLoaded(id, kResV2_0_1Sprite))
		return;

	_engine->spriteLib()->spriteSetLevel(_engine->_records[id].handle, level);
}

void EnginePluginHost32::resourceSetPosition(int32 id, int32 x, int32 y) {
	byte record[18] = {};

	WRITE_LE_UINT16(record, kOpV2_0SetSpritePosition);
	WRITE_LE_UINT32(record + 2, (uint32)id);
	WRITE_LE_UINT32(record + 6, (uint32)x);
	WRITE_LE_UINT32(record + 10, (uint32)y);

	static_cast<TopgunEngine_v2_0 *>(_engine)->o2_setSpritePosition(record);
}

void EnginePluginHost32::setCursorMode(byte mode) {
	_engine->setCursorMode(mode);
}

Common::Point32 EnginePluginHost32::getViewportOrigin() {
	const Common::Point &origin = _engine->display()->viewportOrigin();

	return Common::Point32(origin.x, origin.y);
}

void EnginePluginHost32::warpMouse(int32 x, int32 y) {
	g_system->warpMouse(x, y);
}

bool EnginePluginHost32::isKeyDown(int32 key) {
	return _engine->builtinGetKeyState(key) != 0;
}

void EnginePluginHost32::spriteShow(uint16 sprite, int32 cel, bool refresh) {
	_engine->spriteLib()->spriteShow(sprite, cel, refresh);
}

void EnginePluginHost32::spriteHide(uint16 sprite, bool refresh) {
	_engine->spriteLib()->spriteHide(sprite, refresh);
}

void EnginePluginHost32::spriteEmptyQueue(uint16 sprite) {
	_engine->spriteLib()->spriteEmptyQueue(sprite);
}

void EnginePluginHost32::spriteSetQueue(uint16 sprite, const byte *queue, uint32 size) {
	_engine->spriteLib()->spriteSetQueue(sprite, queue, size);
}

int32 EnginePluginHost32::spriteGetNumCels(uint16 sprite) {
	return static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spriteGetNumCels(sprite);
}

void EnginePluginHost32::spriteGetInfo(uint16 sprite, SpriteInfo_v1_2_4 &info) {
	static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spriteGetInfo(sprite, info);
}

void EnginePluginHost32::spriteGetPosition(uint16 sprite, int32 &x, int32 &y) {
	_engine->spriteLib()->spriteGetPosition(sprite, x, y);
}

void EnginePluginHost32::spriteSetPosition(uint16 sprite, int32 x, int32 y, int32 relative) {
	_engine->spriteLib()->spriteSetPosition(sprite, x, y, relative);
}

bool EnginePluginHost32::spriteIsVisible(uint16 sprite) {
	return _engine->spriteLib()->spriteIsVisible(sprite) != 0;
}

void EnginePluginHost32::spritePause(uint16 sprite, bool pause) {
	static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spritePause(sprite, pause ? 1 : 0);
}

void EnginePluginHost32::spriteSetPickMode(uint16 sprite, uint16 wholeBox, uint16 pickMode) {
	static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spriteSetPickMode(sprite, wholeBox, pickMode);
}

uint16 EnginePluginHost32::spritePicked(int32 x, int32 y) {
	return _engine->spriteLib()->spritePicked(x, y);
}

int32 EnginePluginHost32::spriteGetId(uint16 sprite) {
	return _engine->spriteLib()->spriteGetId(sprite);
}

int32 EnginePluginHost32::spriteGetLevel(uint16 sprite) {
	return _engine->spriteLib()->spriteGetLevel(sprite);
}

void EnginePluginHost32::spriteSetLevel(uint16 sprite, int32 level) {
	_engine->spriteLib()->spriteSetLevel(sprite, level);
}

Common::Point32 EnginePluginHost32::spriteGetAuxiliaryScrollPos() {
	return _engine->spriteLib()->spriteGetAuxiliaryScrollPos();
}

uint32 EnginePluginHost32::spriteGetNumSprites() {
	return _engine->spriteLib()->spriteGetNumSprites();
}

uint16 EnginePluginHost32::spriteGetSprite(uint32 index) {
	return _engine->spriteLib()->spriteGetSprite(index);
}

void EnginePluginHost32::spritePaint(uint16 sprite) {
	_engine->spriteLib()->spritePaint(sprite);
}

byte *EnginePluginHost32::spriteDibCreate(int32 width, int32 height, bool zeroed) {
	return _engine->spriteLib()->spriteDibCreate(width, height, zeroed ? 1 : 0);
}

void EnginePluginHost32::spriteDibCopy(byte *destination, const byte *source, int32 width, int32 height, int32 destinationX, int32 destinationY, int32 sourceX, int32 sourceY) {
	_engine->spriteLib()->spriteDibBlit(destination, source, width, height, destinationX, destinationY, sourceX, sourceY, 0);
}

void EnginePluginHost32::spriteReplaceBitmap(uint16 sprite, byte *oldBitmap, byte *newBitmap) {
	CelReference oldCel(oldBitmap, 0);
	CelReference newCel(newBitmap, READ_LE_INT32(newBitmap + TG_HOST_V2_0_6_BITMAP_RESOURCE_ID));

	_engine->spriteLib()->spriteReplaceBitmap(sprite, oldCel, newCel);
}

void EnginePluginHost32::spriteDibFree(byte *bitmap) {
	_engine->spriteLib()->spriteDibFree(bitmap);
}

uint16 EnginePluginHost32::spriteCreate(int32 level, byte *bitmap) {
	CelReference cel(bitmap, READ_LE_INT32(bitmap + TG_HOST_V2_0_6_BITMAP_RESOURCE_ID));

	return _engine->spriteLib()->spriteCreate(level, cel);
}

void EnginePluginHost32::spriteDestroy(uint16 sprite, bool hideRefresh, bool freeBitmaps) {
	_engine->spriteLib()->spriteDestroy(sprite, hideRefresh, freeBitmaps);
}

void EnginePluginHost32::spriteSetId(uint16 sprite, int32 id) {
	_engine->spriteLib()->spriteSetId(sprite, id);
}

bool EnginePluginHost32::spriteGetBounds(uint16 sprite, Common::Rect32 &bounds) {
	return _engine->spriteLib()->spriteGetBounds(sprite, bounds);
}

bool EnginePluginHost32::spriteGetCell(uint16 sprite, uint32 cel, byte *&bitmap) {
	return _engine->spriteLib()->spriteGetCell(sprite, cel, bitmap);
}

void EnginePluginHost32::spriteSetCell(uint16 sprite, uint32 cel) {
	_engine->spriteLib()->spriteSetCell(sprite, cel);
}

bool EnginePluginHost32::spriteAppendBitmap(uint16 sprite, byte *bitmap) {
	CelReference cel(bitmap, READ_LE_INT32(bitmap + TG_HOST_V2_0_6_BITMAP_RESOURCE_ID));

	return _engine->spriteLib()->spriteAppendBitmap(sprite, cel);
}

void EnginePluginHost32::spriteSetScrollable(uint16 sprite, bool scrollable) {
	_engine->spriteLib()->spriteSetScrollable(sprite, scrollable ? 1 : 0);
}

bool EnginePluginHost32::spriteIsScrollable(uint16 sprite) {
	return _engine->spriteLib()->spriteIsScrollable(sprite);
}

void EnginePluginHost32::spriteScrollOffset(uint16 sprite, int32 deltaX, int32 deltaY) {
	_engine->spriteLib()->spriteScrollOffset(sprite, deltaX, deltaY);
}

void EnginePluginHost32::spriteScrollPosition(uint16 sprite, int32 x, int32 y) {
	_engine->spriteLib()->spriteScrollPosition(sprite, x, y);
}

int32 EnginePluginHost32::spriteGetUserData(uint16 sprite) {
	return _engine->spriteLib()->spriteGetUserData(sprite);
}

int32 EnginePluginHost32::spriteSetUserData(uint16 sprite, int32 data) {
	return _engine->spriteLib()->spriteSetUserData(sprite, data);
}

void EnginePluginHost32::spriteSetBoundsProc(uint16 sprite, SpriteBoundsProcedure *procedure) {
	_engine->spriteLib()->spriteSetBoundsProc(sprite, procedure);
}

void EnginePluginHost32::spriteSetClipBox(const Common::Rect32 *box) {
	_engine->spriteLib()->spriteSetClipBox(box);
}

void EnginePluginHost32::spritePaintRect(const Common::Rect32 &rect, bool backgroundCoordinates) {
	_engine->spriteLib()->spritePaintRect(rect, backgroundCoordinates);
}

void EnginePluginHost32::spriteAnimate() {
	_engine->spriteLib()->spriteAnimate();
}

void EnginePluginHost32::spriteScrollDC(const Common::Rect32 &area, int32 deltaX, int32 deltaY, Common::Rect32 &update) {
	_engine->display()->scrollDevice(SpriteLibrary::narrowRect(area), (int16)deltaX, (int16)deltaY);

	update = area;

	if (deltaX == 0 && deltaY == 0) {
		update = Common::Rect32();
		return;
	}

	if (ABS(deltaX) >= area.right - area.left || ABS(deltaY) >= area.bottom - area.top)
		return;

	if (deltaY == 0) {
		if (deltaX > 0)
			update.right = area.left + deltaX;
		else
			update.left = area.right + deltaX;
	} else if (deltaX == 0) {
		if (deltaY > 0)
			update.bottom = area.top + deltaY;
		else
			update.top = area.bottom + deltaY;
	}
}

void EnginePluginHost32::spriteSetAuxiliaryScrollPos(const Common::Point32 &position) {
	_engine->spriteLib()->spriteSetAuxiliaryScrollPos(position);
}

void EnginePluginHost32::offsetAuxiliaryScrollPos(int32 deltaX, int32 deltaY) {
	_engine->spriteLib()->spriteOffsetAuxiliaryScrollPos(deltaX, deltaY);
}

void EnginePluginHost32::setResourceLoadProc(Plugin32 *plugin) {
	_engine->_resourceLoadPlugin = plugin;
}

void EnginePluginHost32::setResourceUnloadProc(Plugin32 *plugin) {
	_engine->_resourceUnloadPlugin = plugin;
}

const char *EnginePluginHost32::getSceneName() {
	if (_engine->_currentSceneIndex >= _engine->_sceneEntries.size()) {
		warning("EnginePluginHost32::getSceneName(): scene index %d is out of range", _engine->_currentSceneIndex);
		return "";
	}

	return _engine->_sceneEntries[_engine->_currentSceneIndex].name;
}

Common::String EnginePluginHost32::getSignonPath() {
	return _engine->_resourcePath.toString('\\');
}

bool EnginePluginHost32::saveFileExists(const Common::String &fileName) {
	return g_system->getSavefileManager()->exists(_engine->getPluginSaveFileName(fileName));
}

Common::OutSaveFile *EnginePluginHost32::openSaveFile(const Common::String &fileName) {
	return g_system->getSavefileManager()->openForSaving(_engine->getPluginSaveFileName(fileName), false);
}

void EnginePluginHost32::loadSaveProfile(const Common::String &fileName, Common::INIFile &profile) {
	profile.allowNonEnglishCharacters();
	profile.suppressValuelessLineWarning();

	Common::String saveName = _engine->getPluginSaveFileName(fileName);

	if (g_system->getSavefileManager()->exists(saveName) && !profile.loadFromSaveFile(saveName)) {
		warning("EnginePluginHost32::loadSaveProfile(): cannot read '%s', starting with an empty profile", saveName.c_str());
		profile.clear();
	}
}

uint32 EnginePluginHost32::readResourceData(int32 id, byte *buffer, uint32 count, uint32 offset) {
	return static_cast<ResourceLibrary_v1_2_4 *>(_engine->resourceLib())->resReadResourceData(_engine->_file, id, buffer, count, offset);
}

uint32 EnginePluginHost32::imaToPcm(byte *state, byte *destination, const byte *source, uint32 count, bool stereo) {
	AdpcmState adpcm;

	memcpy(&adpcm, state, sizeof(adpcm));
	_engine->audioLib()->decodeImaAdpcm(stereo, count, source, destination, &adpcm);
	memcpy(state, &adpcm, sizeof(adpcm));

	return count;
}

uint32 EnginePluginHost32::audioCdTrackCount() {
	return _engine->audioLib()->audioGetCdTrackCount();
}

uint32 EnginePluginHost32::audioCdTrackLength(uint32 track) {
	uint32 length = 0;

	if (_engine->audioLib()->audioGetCdTrackLengths((byte)track, (byte)track, &length) == 0)
		return 0;

	return length;
}

uint32 EnginePluginHost32::audioCdPosition() {
	return _engine->audioLib()->audioGetCdPosition();
}

bool EnginePluginHost32::audioCdPlay(uint32 from) {
	return _engine->audioLib()->audioPlayCd(from, 0) != 0;
}

void EnginePluginHost32::audioCdStop() {
	_engine->audioLib()->audioStopCd();
}

uint32 EnginePluginHost32::audioCdGetVolume() {
	return _engine->audioLib()->audioGetCdVolume();
}

bool EnginePluginHost32::audioCdSetVolume(uint32 volume) {
	return _engine->audioLib()->setCDAudioVolume(volume) != 0;
}

uint32 EnginePluginHost32::mmioOpen(const char *name, uint32 flags) {
	return _files.open(name, flags);
}

uint32 EnginePluginHost32::mmioClose(uint32 handle) {
	return _files.close(handle);
}

int32 EnginePluginHost32::mmioRead(uint32 handle, byte *buffer, int32 count) {
	return _files.read(handle, buffer, count);
}

int32 EnginePluginHost32::mmioWrite(uint32 handle, const byte *buffer, int32 count) {
	return _files.write(handle, buffer, count);
}

int32 EnginePluginHost32::mmioSeek(uint32 handle, int32 offset, int origin) {
	return _files.seek(handle, offset, origin);
}

bool EnginePluginHost32::mmioRename(const char *oldName, const char *newName) {
	return _files.rename(oldName, newName);
}

Common::StringArray EnginePluginHost32::listSaveFiles(const Common::String &pattern) {
	return _files.listSaveFiles(pattern);
}

bool EnginePluginHost32::isSaveFile(const Common::String &fileName) {
	return _files.isSaveFile(fileName);
}

bool EnginePluginHost32::registryReadBinary(const char *key, const char *valueName, Common::Array<byte> &data) {
	return _engine->registryReadBinary(key, valueName, data);
}

void EnginePluginHost32::registryWriteBinary(const char *key, const char *valueName, const byte *data, uint32 size) {
	_engine->registryWriteBinary(key, valueName, data, size);
}

void EnginePluginHost32::registryDeleteValue(const char *key, const char *valueName) {
	_engine->registryDeleteValue(key, valueName);
}

bool EnginePluginHost32::registryEnumValue(const char *key, uint32 index, Common::String &valueName) {
	return _engine->registryEnumValue(key, index, valueName);
}

uint32 EnginePluginHost32::registryGetValueCount(const char *key) {
	return _engine->registryGetValueCount(key);
}

uint32 EnginePluginHost32::registryGetMaxValueSize(const char *key) {
	return _engine->registryGetMaxValueSize(key);
}

void EnginePluginHost32::registryReadString(const char *key, const char *valueName, char *destination) {
	_engine->registryReadString(key, key, valueName, destination, 0);
}

void EnginePluginHost32::registryWriteString(const char *key, const char *valueName, const char *value) {
	_engine->registryWriteString(key, key, valueName, value, 0);
}

MmioFiles::~MmioFiles() {
	for (uint32 i = 0; i < _files.size(); i++) {
		if (_files[i].open)
			close(i + 1);
	}
}

EnginePluginHost::~EnginePluginHost() {
	for (uint32 i = 0; i < _globalBlocks.size(); i++)
		delete _globalBlocks[i];
}

uint16 *EnginePluginHost::variableTable() {
	return _engine->_variableTable.words;
}

void EnginePluginHost::setScriptTimer(uint16 timerId, uint32 delay, uint16 script) {
	byte record[12];
	memset(record, 0, sizeof(record));

	WRITE_LE_UINT16(record, kOpV1_2_4SetScriptTimer);
	WRITE_LE_UINT16(record + 2, timerId);
	WRITE_LE_UINT16(record + 4, script);
	WRITE_LE_UINT32(record + 6, delay);

	_engine->o_setScriptTimer(record);
}

void EnginePluginHost::cancelScriptTimer(uint16 timerId) {
	byte record[6];
	memset(record, 0, sizeof(record));

	WRITE_LE_UINT16(record, kOpV1_2_4CancelScriptTimer);
	WRITE_LE_UINT16(record + 2, timerId);

	_engine->o_cancelScriptTimer(record);
}

uint16 EnginePluginHost::joystickMessageToIndex(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) {
	Message joystickMessage;
	joystickMessage.id = message;
	joystickMessage.param = wParam;
	joystickMessage.data = ((uint32)lParamHigh << 16) | lParamLow;

	return _engine->joystickMessageToIndex(joystickMessage);
}

void EnginePluginHost::setSpriteQueue(uint16 sprite, uint16 data, uint16 flag) {
	_engine->o_setSpriteQueue(sprite, data, flag != 0);
}

void EnginePluginHost::setSpritePosition(uint16 sprite, uint16 x, uint16 y) {
	byte record[8];
	memset(record, 0, sizeof(record));

	uint16 literalBias = (_engine->_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;

	WRITE_LE_UINT16(record, kOpV1_2_4SetSpritePosition);
	WRITE_LE_UINT16(record + 2, sprite);
	WRITE_LE_UINT16(record + 4, (uint16)(x - literalBias));
	WRITE_LE_UINT16(record + 6, (uint16)(y - literalBias));

	_engine->o_setSpritePosition(record);
}

void EnginePluginHost::getSpriteRect(uint16 sprite, Common::Rect &rect) {
	uint16 index = _engine->operandValue(sprite);
	if (!_engine->isRecordIndexValid(index, "getSpriteRect"))
		return;

	uint16 handle = _engine->_records[index].handle;
	if (handle != 0) {
		Common::Rect32 bounds;

		if (_engine->spriteLib()->spriteGetBounds(handle, bounds))
			rect = SpriteLibrary::narrowRect(bounds);
	}
}

void EnginePluginHost::setSpriteLevel(uint16 sprite, uint16 level) {
	uint16 spriteType = kResV1_2_4Sprite;
	if (_engine->_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_engine->_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_engine->_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;

	if (!_engine->isResourceObjectLoaded(sprite, spriteType))
		return;

	uint16 index = _engine->operandValue(sprite);
	if (!_engine->isRecordIndexValid(index, "setSpriteLevel"))
		return;

	_engine->spriteLib()->spriteSetLevel(_engine->_records[index].handle, (int16)level);
}

void EnginePluginHost::loadResource(uint16 id) {
	_engine->validateAndGetResourceByType(id, _engine->resourceLib()->resGetType(_engine->_file, _engine->operandValue(id)));
}

void EnginePluginHost::unloadResource(uint16 id) {
	_engine->destroyResourceObjectByType(id, _engine->resourceLib()->resGetType(_engine->_file, _engine->operandValue(id)));
}

void EnginePluginHost::transferSprite(uint16 source, uint16 destination, uint16 data, byte freeSource, byte flag) {
	byte record[12];
	memset(record, 0, sizeof(record));

	WRITE_LE_UINT16(record, kOpV1_2_4TransferSprite);
	WRITE_LE_UINT16(record + 2, source);
	WRITE_LE_UINT16(record + 4, destination);
	WRITE_LE_UINT16(record + 6, data);
	record[0x0A] = freeSource;
	record[0x0B] = flag;

	_engine->o_transferSprite(record);
}

uint16 EnginePluginHost::callScript(uint16 script, uint16 argument1, uint16 argument2) {
	if (_engine->_version >= kVersionV2_0) {
		byte call[TG_SCRIPT_V2_0_POSTED_RUN_SIZE];
		memset(call, 0, sizeof(call));

		WRITE_LE_UINT16(call + 2, script);
		call[TG_SCRIPT_V2_0_CALL_FRAME_SLOTS] = TG_SCRIPT_V2_0_HOST_FRAME_SLOTS;
		call[TG_SCRIPT_V2_0_CALL_COUNT] = 2;
		WRITE_LE_UINT16(call + TG_SCRIPT_V2_0_CALL_HEADER_SIZE, argument1);
		WRITE_LE_UINT16(call + TG_SCRIPT_V2_0_CALL_HEADER_SIZE + 2, argument2);

		return static_cast<TopgunEngine_v2_0 *>(_engine)->callScriptWithArguments(call);
	}

	byte record[18];
	memset(record, 0, sizeof(record));

	uint16 literalBias = (_engine->_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;

	WRITE_LE_UINT16(record, kOpV1_2_4CallScript);
	WRITE_LE_UINT16(record + 2, script);
	record[5] = 2;
	WRITE_LE_UINT16(record + 6, (uint16)(argument1 - literalBias));
	WRITE_LE_UINT16(record + 8, (uint16)(argument2 - literalBias));

	bool result = _engine->o_callScript(record);

	// The demo hands back the value returned by the script
	if (_engine->_version < kVersionV1_2_3_2)
		return _engine->_scriptResult;

	return result;
}

void EnginePluginHost::getSpriteFrameIds(uint16 sprite, uint16 *ids) {
	uint16 spriteType = kResV1_2_4Sprite;
	if (_engine->_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_engine->_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_engine->_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;

	if (!_engine->isResourceObjectLoaded(sprite, spriteType))
		return;

	uint16 index = _engine->operandValue(sprite);
	if (!_engine->isRecordIndexValid(index, "getSpriteFrameIds"))
		return;

	SpriteInfo_v1_2_4 info;
	static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spriteGetInfo(_engine->_records[index].handle, info);

	uint16 count = info.frameCount;
	if (count > TG_PLUGIN_V1_2_4_FRAME_IDS_SIZE) {
		warning("EnginePluginHost::getSpriteFrameIds(): the sprite has %d frames", count);
		count = TG_PLUGIN_V1_2_4_FRAME_IDS_SIZE;
	}

	for (uint16 i = 0; i < count; i++) {
		if (info.frames[i])
			ids[i] = READ_LE_UINT16(info.frames[i] + TG_HOST_V1_2_4_BITMAP_RESOURCE_ID);
	}
}

uint16 EnginePluginHost::spritesCollide(uint16 first, uint16 second, const Common::Rect *rect) {
	uint16 firstIndex = _engine->operandValue(first);
	if (!_engine->isRecordIndexValid(firstIndex, "spritesCollide"))
		return 0;

	uint16 firstHandle = _engine->_records[firstIndex].handle;
	if (firstHandle == 0)
		return 0;

	uint16 secondIndex = _engine->operandValue(second);
	if (!_engine->isRecordIndexValid(secondIndex, "spritesCollide"))
		return 0;

	uint16 secondHandle = _engine->_records[secondIndex].handle;
	if (secondHandle == 0)
		return 0;

	if (rect)
		return static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spriteHitDetectRect(firstHandle, secondHandle, SpriteLibrary::widenRect(*rect));

	return static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spriteHitDetect(firstHandle, secondHandle, 0, 0, 0);
}

void EnginePluginHost::stopSprite(uint16 sprite) {
	byte record[6];
	memset(record, 0, sizeof(record));

	WRITE_LE_UINT16(record, kOpV1_2_4StopSprite);
	WRITE_LE_UINT16(record + 2, sprite);

	if (_engine->_version >= kVersionV1_2_5)
		record[4] = 1;

	_engine->o_stopSprite(record);
}

uint16 EnginePluginHost::isSpriteVisible(uint16 sprite) {
	uint16 index = _engine->operandValue(sprite);
	if (!_engine->isRecordIndexValid(index, "isSpriteVisible"))
		return 0;

	uint16 handle = _engine->_records[index].handle;
	if (handle == 0)
		return 0;

	return (_engine->spriteLib()->spriteIsVisible(handle) != 0) ? 1 : 0;
}

void EnginePluginHost::addCollisionPair(uint16 first, uint16 second, uint16 script, uint16 argument1, uint16 argument2, byte repeat) {
	byte record[18];
	memset(record, 0, sizeof(record));

	WRITE_LE_UINT16(record, kOpV1_2_4AddCollisionPair);
	WRITE_LE_UINT16(record + 2, first);
	WRITE_LE_UINT16(record + 4, second);
	uint16 literalBias = (_engine->_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_LITERAL_BIAS : TG_HOST_V1_2_LITERAL_BIAS;

	WRITE_LE_UINT16(record + 6, script);
	WRITE_LE_UINT16(record + 8, (uint16)(argument1 - literalBias));
	WRITE_LE_UINT16(record + 0x0A, (uint16)(argument2 - literalBias));
	record[0x0C] = repeat;

	_engine->addCollisionPair(record);
}

void EnginePluginHost::getSpritePosition(uint16 sprite, Common::Point &position) {
	position = Common::Point();

	uint16 index = _engine->operandValue(sprite);
	if (!_engine->isRecordIndexValid(index, "getSpritePosition"))
		return;

	uint16 handle = _engine->_records[index].handle;

	if (handle != 0) {
		int32 x = 0;
		int32 y = 0;

		if (_engine->spriteLib()->spriteGetPosition(handle, x, y)) {
			position.x = (int16)x;
			position.y = (int16)y;
		}
	}
}

void EnginePluginHost::spriteSkipMessage(uint16 sprite, uint16 count) {
	uint16 index = _engine->operandValue(sprite);
	if (!_engine->isRecordIndexValid(index, "spriteSkipMessage"))
		return;

	uint16 handle = _engine->_records[index].handle;
	if (handle != 0)
		static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spriteSkipMessage(handle, count);
}

void EnginePluginHost::spriteSwapOrder(uint16 first, uint16 second, uint16 onlyIfSecondAbove, uint16 refresh) {
	uint16 firstIndex = _engine->operandValue(first);
	if (!_engine->isRecordIndexValid(firstIndex, "spriteSwapOrder"))
		return;

	uint16 firstHandle = _engine->_records[firstIndex].handle;
	if (firstHandle == 0)
		return;

	uint16 secondIndex = _engine->operandValue(second);
	if (!_engine->isRecordIndexValid(secondIndex, "spriteSwapOrder"))
		return;

	uint16 secondHandle = _engine->_records[secondIndex].handle;
	if (secondHandle == 0)
		return;

	_engine->spriteLib()->spriteSwapOrder(firstHandle, secondHandle, onlyIfSecondAbove != 0, refresh != 0);
}

void EnginePluginHost::getSpriteInfo(uint16 sprite, SpriteInfo_v1_2_4 &info) {
	uint16 spriteType = kResV1_2_4Sprite;
	if (_engine->_version >= kVersionV2_0_1)
		spriteType = kResV2_0_1Sprite;
	else if (_engine->_version >= kVersionV1_2_12)
		spriteType = kResV1_2_12Sprite;
	else if (_engine->_version >= kVersionV1_2_6)
		spriteType = kResV1_2_6Sprite;

	if (!_engine->isResourceObjectLoaded(sprite, spriteType))
		return;

	uint16 index = _engine->operandValue(sprite);
	if (!_engine->isRecordIndexValid(index, "getSpriteInfo"))
		return;

	static_cast<SpriteLibrary_v1_2_4 *>(_engine->spriteLib())->spriteGetInfo(_engine->_records[index].handle, info);
}

void EnginePluginHost::setSpriteSpeedMotion(uint16 sprite, uint16 speed, uint16 motion) {
	uint16 index = _engine->operandValue(sprite);
	if (!_engine->isRecordIndexValid(index, "setSpriteSpeedMotion"))
		return;

	uint16 handle = _engine->_records[index].handle;

	_engine->spriteLib()->spriteSetSpeed(handle, speed);
	_engine->spriteLib()->spriteSetMotion(handle, motion);
}

char *EnginePluginHost::getString(uint16 id) {
	return _engine->getStringFromId(id);
}

void EnginePluginHost::setString(uint16 id, const char *text) {
	_engine->setStringSlot(id, text);
}

uint16 EnginePluginHost::setText(uint16 id, const char *text) {
	return _engine->setTextResourceString(id, text) ? 1 : 0;
}

int16 EnginePluginHost::compareStringsIgnoreCase(const char *first, const char *second) {
	return TopgunEngine_v1_2::compareStringsCustom(first, second, false);
}

uint32 EnginePluginHost::getConstantStringRoom(uint16 id) {
	return _engine->resourceLib()->resGetConstStrRoom(_engine->_file, id & TG_HOST_V1_2_STRING_ID_MASK);
}

byte *EnginePluginHost::tgMalloc(uint32 size, uint16 zeroInit) {
	return _engine->utilsLibrary()->tgMalloc(size, zeroInit);
}

byte *EnginePluginHost::tgFree(byte *block) {
	return _engine->utilsLibrary()->tgFree(block);
}

uint16 EnginePluginHost::globalAlloc(uint32 size) {
	Common::Array<byte> *block = new Common::Array<byte>();
	block->resize(size);

	for (uint16 i = 0; i < _globalBlocks.size(); i++) {
		if (!_globalBlocks[i]) {
			_globalBlocks[i] = block;
			return i + 1;
		}
	}

	_globalBlocks.push_back(block);
	return _globalBlocks.size();
}

byte *EnginePluginHost::globalLock(uint16 handle, uint32 &size) {
	if (handle == 0 || handle > _globalBlocks.size() || !_globalBlocks[handle - 1]) {
		warning("EnginePluginHost::globalLock(): the memory handle %d does not exist", handle);
		size = 0;
		return nullptr;
	}

	size = _globalBlocks[handle - 1]->size();
	return _globalBlocks[handle - 1]->data();
}

void EnginePluginHost::globalFree(uint16 handle) {
	if (handle == 0 || handle > _globalBlocks.size())
		return;

	delete _globalBlocks[handle - 1];
	_globalBlocks[handle - 1] = nullptr;
}

ResourceRecord *EnginePluginHost::getResource(uint16 id) {
	if (!_engine->isRecordIndexValid(id, "getResource"))
		return nullptr;

	return &_engine->_records[id];
}

bool EnginePluginHost::isPaletteDevice() {
	return _engine->display()->hasPalette();
}

void EnginePluginHost::getPalette(byte *entries, uint16 first, uint16 count) {
	_engine->spriteLib()->spriteGetPalette(entries, first, count);
}

void EnginePluginHost::replaceSpriteBitmap(uint16 sprite, byte *oldBitmap, byte *newBitmap) {
	uint16 bitmapResourceIdOffset = (_engine->_version >= kVersionV1_2_3_2) ? TG_HOST_V1_2_4_BITMAP_RESOURCE_ID : TG_HOST_V1_2_BITMAP_RESOURCE_ID;

	CelReference oldCel(oldBitmap, READ_LE_UINT16(oldBitmap + bitmapResourceIdOffset));
	CelReference newCel(newBitmap, READ_LE_UINT16(newBitmap + bitmapResourceIdOffset));

	_engine->spriteLib()->spriteReplaceBitmap(sprite, oldCel, newCel);
}

byte *EnginePluginHost::deviceBitmapToDibData(const Graphics::ManagedSurface *bitmap, bool remap, byte color) {
	return _engine->createDIBFromBitmapHandle(bitmap, remap, color);
}

void EnginePluginHost::mapBytes(byte *buffer, uint32 count, const byte *table) {
	_engine->utilsLibrary()->mapBytes(buffer, count, table);
}

byte *EnginePluginHost::expandBitmap(byte *bitmap) {
	return _engine->resourceLib()->resExpandBitmap(_engine->_file, bitmap);
}

void EnginePluginHost::showPrintDialog(const Graphics::ManagedSurface &page, const Common::String &jobName, bool landscape) {
	_engine->showPrintDialog(page, jobName, landscape);
}

uint16 EnginePluginHost::createFont(int16 height, const char *face) {
	return _engine->createTextObjectFont(height, face);
}

void EnginePluginHost::deleteFont(uint16 font) {
	_engine->deleteTextObjectFont(font);
}

const Graphics::Font *EnginePluginHost::getFont(uint16 font) {
	return _engine->getTextFont(font);
}

void EnginePluginHost::copyStringVariable(uint16 index, char *destination) {
	if (index == 0 || _engine->_currentSceneIndex >= _engine->_sceneEntries.size())
		return;

	const SceneEntry_v1_2 &entry = _engine->_sceneEntries[_engine->_currentSceneIndex];
	if (entry.stringCount < index)
		return;

	Common::strlcpy(destination, (const char *)entry.strings + (index - 1) * TG_HOST_V1_2_STRING_SLOT_SIZE, TG_PLUGIN_V1_2_4_STRING_COPY_SIZE);
}

void EnginePluginHost::setScriptResult(uint16 value) {
	_engine->_scriptResult = value;
}

uint16 EnginePluginHost::getPrivateProfileInt(const char *section, const char *key, uint16 defaultValue) {
	return _engine->getPrivateProfileInt(section, key, defaultValue);
}

void EnginePluginHost::writePrivateProfileString(const char *section, const char *key, const char *value) {
	_engine->writePrivateProfileString(section, key, value);
}

char *EnginePluginHost::getVariableString(uint16 id) {
	if (id == 0 || (id & TG_HOST_V1_2_STRING_ID_CONSTANT) != 0)
		return nullptr;

	return _engine->getStringFromId(id);
}

uint16 EnginePluginHost::readAddress(uint16 address) {
	return _engine->readAddress(address);
}

void EnginePluginHost::writeAddress(uint16 address, uint16 value) {
	_engine->writeAddress(address, value);
}

uint16 EnginePluginHost::runMessage(uint16 script, const uint16 *arguments, uint16 count) {
	byte record[TG_SCRIPT_V2_0_CALL_HEADER_SIZE + 2 * TG_PLUGIN_V1_2_12_RUN_MESSAGE_MAX_ARGUMENTS];
	memset(record, 0, sizeof(record));

	if (count > TG_PLUGIN_V1_2_12_RUN_MESSAGE_MAX_ARGUMENTS) {
		warning("EnginePluginHost::runMessage(): %d arguments are too many", count);
		count = TG_PLUGIN_V1_2_12_RUN_MESSAGE_MAX_ARGUMENTS;
	}

	if (_engine->_version >= kVersionV2_0) {
		WRITE_LE_UINT16(record + 2, script);
		record[TG_SCRIPT_V2_0_CALL_FRAME_SLOTS] = TG_SCRIPT_V2_0_HOST_FRAME_SLOTS;
		record[TG_SCRIPT_V2_0_CALL_COUNT] = (byte)count;

		for (uint16 i = 0; i < count; i++)
			WRITE_LE_UINT16(record + TG_SCRIPT_V2_0_CALL_HEADER_SIZE + 2 * i, arguments[i]);

		_engine->_scriptResult = 1;
		static_cast<TopgunEngine_v2_0 *>(_engine)->callScriptWithArguments(record);

		return _engine->_scriptResult;
	}

	WRITE_LE_UINT16(record, kOpV1_2_4CallScript);
	WRITE_LE_UINT16(record + 2, (uint16)(script - TG_HOST_V1_2_4_LITERAL_BIAS));
	record[4] = TG_PLUGIN_V1_2_12_RUN_MESSAGE_FRAME_OFFSET;
	record[5] = (byte)count;

	for (uint16 i = 0; i < count; i++)
		WRITE_LE_UINT16(record + TG_PLUGIN_V1_2_12_RUN_MESSAGE_HEADER_SIZE + 2 * i, (uint16)(arguments[i] - TG_HOST_V1_2_4_LITERAL_BIAS));

	_engine->_scriptResult = 1;
	_engine->o_callScript(record);

	return _engine->_scriptResult;
}

uint16 EnginePluginHost::getModulePath(char *destination, uint16 size) {
	if (size != 0)
		destination[0] = '\0';

	return 0;
}

uint16 EnginePluginHost::getErrorFileHandle() {
	return static_cast<TopgunEngine_v1_2_4 *>(_engine)->_reservedScriptWord;
}

uint16 EnginePluginHost::mmioOpen(const char *name, uint32 flags) {
	return (uint16)_files.open(name, flags);
}

uint16 EnginePluginHost::mmioClose(uint16 handle) {
	return (uint16)_files.close(handle);
}

int32 EnginePluginHost::mmioRead(uint16 handle, byte *buffer, int32 count) {
	return _files.read(handle, buffer, count);
}

int32 EnginePluginHost::mmioWrite(uint16 handle, const byte *buffer, int32 count) {
	return _files.write(handle, buffer, count);
}

int32 EnginePluginHost::mmioSeek(uint16 handle, int32 offset, int origin) {
	return _files.seek(handle, offset, origin);
}

Common::StringArray EnginePluginHost::listSaveFiles(const Common::String &pattern) {
	return _files.listSaveFiles(pattern);
}

bool EnginePluginHost::isSaveFile(const Common::String &fileName) {
	return _files.isSaveFile(fileName);
}

MmioFile *MmioFiles::findFile(uint32 handle) {
	if (handle == 0 || handle > _files.size() || !_files[handle - 1].open)
		return nullptr;

	return &_files[handle - 1];
}

Common::String MmioFiles::lastComponent(const char *name) const {
	return Common::Path(name, '\\').getLastComponent().toString();
}

uint32 MmioFiles::open(const char *name, uint32 flags) {
	Common::SaveFileManager *saveFileManager = g_system->getSavefileManager();
	Common::String fileName = lastComponent(name);
	Common::String saveName = _savePrefix + fileName;

	if ((flags & kMmioDelete) != 0)
		return saveFileManager->removeSavefile(saveName) ? 1 : 0;

	bool fromGameFolder = !isSaveFile(fileName);

	if ((flags & kMmioExist) != 0)
		return (saveFileManager->exists(saveName) || (fromGameFolder && SearchMan.hasFile(Common::Path(fileName)))) ? 1 : 0;

	MmioFile file;
	file.open = true;
	file.name = saveName;
	file.writable = ((flags & 3) != kMmioRead);

	if ((flags & kMmioCreate) != 0) {
		file.modified = true;
	} else {
		Common::SeekableReadStream *stream = saveFileManager->openForLoading(saveName);
		if (!stream && fromGameFolder)
			stream = SearchMan.createReadStreamForMember(Common::Path(fileName));

		if (!stream)
			return 0;

		file.data.resize(stream->size());
		if (!file.data.empty())
			stream->read(file.data.data(), file.data.size());

		delete stream;
	}

	for (uint32 i = 0; i < _files.size(); i++) {
		if (!_files[i].open) {
			_files[i] = file;
			return i + 1;
		}
	}

	_files.push_back(file);
	return _files.size();
}

uint32 MmioFiles::close(uint32 handle) {
	MmioFile *file = findFile(handle);
	if (!file)
		return 1;

	bool saved = true;

	if (file->writable && file->modified) {
		Common::OutSaveFile *stream = g_system->getSavefileManager()->openForSaving(file->name, false);

		if (stream) {
			if (!file->data.empty())
				stream->write(file->data.data(), file->data.size());

			stream->finalize();
			delete stream;
		} else {
			warning("MmioFiles::close(): cannot write the file '%s'", file->name.c_str());
			saved = false;
		}
	}

	*file = MmioFile();
	return saved ? 0 : 1;
}

int32 MmioFiles::read(uint32 handle, byte *buffer, int32 count) {
	MmioFile *file = findFile(handle);
	if (!file)
		return -1;

	if (count <= 0 || file->position >= file->data.size())
		return 0;

	uint32 length = MIN<uint32>(count, file->data.size() - file->position);

	memcpy(buffer, file->data.data() + file->position, length);
	file->position += length;
	return length;
}

int32 MmioFiles::write(uint32 handle, const byte *buffer, int32 count) {
	MmioFile *file = findFile(handle);
	if (!file || !file->writable)
		return -1;

	if (count <= 0)
		return 0;

	if (file->position + count > file->data.size())
		file->data.resize(file->position + count);

	memcpy(file->data.data() + file->position, buffer, count);
	file->position += count;
	file->modified = true;
	return count;
}

int32 MmioFiles::seek(uint32 handle, int32 offset, int origin) {
	MmioFile *file = findFile(handle);
	if (!file)
		return -1;

	int64 target;

	if (origin == SEEK_SET)
		target = offset;
	else if (origin == SEEK_CUR)
		target = (int64)file->position + offset;
	else if (origin == SEEK_END)
		target = (int64)file->data.size() + offset;
	else
		return -1;

	if (target < 0)
		return -1;

	file->position = (uint32)target;
	return (int32)file->position;
}

bool MmioFiles::rename(const char *oldName, const char *newName) {
	Common::SaveFileManager *saveFileManager = g_system->getSavefileManager();
	Common::String oldSaveName = _savePrefix + lastComponent(oldName);
	Common::String newSaveName = _savePrefix + lastComponent(newName);

	if (!saveFileManager->exists(oldSaveName) || saveFileManager->exists(newSaveName))
		return false;

	return saveFileManager->renameSavefile(oldSaveName, newSaveName, false);
}

Common::StringArray MmioFiles::listSaveFiles(const Common::String &pattern) {
	Common::StringArray found = g_system->getSavefileManager()->listSavefiles(_savePrefix + pattern);
	Common::StringArray names;

	for (uint32 i = 0; i < found.size(); i++) {
		if (_savePrefix.empty() && found[i].hasPrefixIgnoreCase(_otherReleases))
			continue;

		names.push_back(found[i].substr(_savePrefix.size()));
	}

	return names;
}

bool MmioFiles::isSaveFile(const Common::String &fileName) {
	return fileName.hasSuffixIgnoreCase(".sav") || fileName.hasSuffixIgnoreCase(".sv7");
}

void EnginePluginHost::setMessageFilter(Plugin *plugin) {
	_engine->_messageFilter = plugin;
}

void EnginePluginHost::setNetworkMessageCallback(Plugin *plugin) {
	_engine->_windowMessageCallback = plugin;
}

void EnginePluginHost::setScriptHook(Plugin *plugin) {
	_engine->_scriptHook = plugin;
}

void EnginePluginHost::repostMessage(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) {
	_engine->postMessage(message, wParam, ((uint32)lParamHigh << 16) | lParamLow);
}

PluginBase *createPlugin(const Common::String &name, PluginHost *host, const TopgunEngine *engine) {
	if (name.equalsIgnoreCase("BATTLE.DLL"))
		return new BattlePlugin(host);

	if (name.equalsIgnoreCase("BEAST.DLL"))
		return new BattleDemoPlugin(host);

	if (name.equalsIgnoreCase("ACE1UTIL.R16"))
		return new Ace1UtilPlugin();

	if (name.equalsIgnoreCase("FILEIO.R16"))
		return new FileIoPlugin(host);

	if (name.equalsIgnoreCase("DYNALLOC.R16"))
		return new DynAllocPlugin(host);

	if (name.equalsIgnoreCase("PATHFIND.R16"))
		return new PathFindPlugin(host);

	if (name.equalsIgnoreCase("RE.R16"))
		return new RePlugin(host, name, engine);

	if (name.equalsIgnoreCase("WORDLIST.R16"))
		return new WordListPlugin(host, name);

	if (name.equalsIgnoreCase("READDB.R16"))
		return new ReadDbPlugin(host, name);

	if (name.equalsIgnoreCase("READDBFG.R16"))
		return new ReadDbFgPlugin(host, name);

	if (name.equalsIgnoreCase("READDBMS.R16"))
		return new ReadDbMsPlugin(host, name);

	if (name.equalsIgnoreCase("READDBHR.R16"))
		return new ReadDbHrPlugin(host, name);

	if (name.equalsIgnoreCase("READBOOK.R16"))
		return new ReadBookPlugin(host, name);

	return nullptr;
}

Plugin32 *createPlugin32(const Common::String &name, PluginServices32 *host, bool firstBuild) {
	if (name.equalsIgnoreCase("TAMA7TH.R32"))
		return new Tama7thPlugin(host, name);

	if (name.equalsIgnoreCase("BARNY7TH.R32"))
		return new Barny7thPlugin(host);

	if (name.equalsIgnoreCase("TOY7TH.R32"))
		return new Toy7thPlugin(host);

	if (name.equalsIgnoreCase("WIN7TH.R32"))
		return new Window7thPlugin(host);

	if (name.equalsIgnoreCase("MOL7TH.R32"))
		return new Mol7thPlugin(host);

	if (name.equalsIgnoreCase("LINMGR.R32"))
		return new LinMgrPlugin(host);

	if (name.equalsIgnoreCase("CANVAS.R32"))
		return new CanvasPlugin(host);

	if (name.equalsIgnoreCase("EVENTMGR.R32"))
		return new EventMgrPlugin(host);

	if (name.equalsIgnoreCase("FILEIO.R32"))
		return new MolFileIoPlugin(host);

	if (name.equalsIgnoreCase("WAVEPLAY.R32"))
		return new WavePlayPlugin(host);

	if (name.equalsIgnoreCase("SMACKER.R32"))
		return new SmackerPlugin(host, firstBuild);

	if (name.equalsIgnoreCase("YDKJ.R32"))
		return new YdkjPlugin(host);

	return nullptr;
}

void TopgunEngine_v1_2::setStringSlot(uint32 id, const char *text) {
	if (id == 0 || _currentSceneIndex >= _sceneEntries.size())
		return;

	const SceneEntry_v1_2 &entry = _sceneEntries[_currentSceneIndex];
	if (entry.stringCount < id)
		return;

	uint32 copySize = TG_PLUGIN_V1_2_4_STRING_COPY_SIZE;

	if (_version >= kVersionV2_0_7)
		copySize = TG_SCRIPT_V2_0_7_STRING_COPY_SIZE;
	else if (is32Bit())
		copySize = TG_SCRIPT_V2_0_6_STRING_COPY_SIZE;

	Common::strlcpy((char *)entry.strings + (id - 1) * stringSlotSize(), text, copySize);
}

bool TopgunEngine_v1_2::setTextResourceString(int32 id, const char *text) {
	uint16 textType = kResV1_2_12Text;
	if (_version >= kVersionV2_0_1)
		textType = kResV2_0_1Text;

	if (!validateAndGetResourceByType(id, textType))
		return false;

	int32 index = operandValue(id);
	if (!is32Bit())
		index = (uint16)index;

	if (!isRecordIndexValid(index, "setTextResourceString"))
		return false;

	if (!text)
		return false;

	TextObject_v1_2 *object = textObjectFromHandle(_records[index].object);
	if (!object) {
		warning("TopgunEngine_v1_2::setTextResourceString(): the text object %d does not exist", _records[index].object);
		return false;
	}

	if (strchr(text, '%'))
		warning("TopgunEngine_v1_2::setTextResourceString(): the string '%s' is a format without arguments", text);

	Common::String formatted = formatWindowsString(text, nullptr, 0);
	if (formatted.size() >= textBufferSize())
		warning("TopgunEngine_v1_2::setTextResourceString(): the string '%s' does not fit in the text object", text);

	Common::strlcpy(object->text, formatted.c_str(), textBufferSize());

	return refreshTextObjectBitmap(object->handle);
}

bool TopgunEngine_v1_2::loadPluginLibrary(const Common::String &name) {
	if (_plugin)
		unloadPluginLibrary();

	if (!_pluginHost)
		_pluginHost = new EnginePluginHost(this);

	_plugin = static_cast<Plugin *>(createPlugin(name, _pluginHost, this));
	if (!_plugin)
		return false;

	if (!loadPluginFunctionTable()) {
		delete _plugin;
		_plugin = nullptr;
		return false;
	}

	return true;
}

void TopgunEngine_v1_2::unloadPluginLibrary() {
	if (!_plugin)
		return;

	_plugin->free();

	delete _plugin;
	_plugin = nullptr;

	_messageFilter = nullptr;
	_windowMessageCallback = nullptr;
	_scriptHook = nullptr;
}

bool TopgunEngine_v1_2::loadPluginFunctionTable() {
	uint32 size = 0;
	uint32 librariesSize = 0;
	byte *libraries = nullptr;
	byte *names;

	_pluginFunctions.clear();

	ResourceLibrary_v1_2_4 *library = static_cast<ResourceLibrary_v1_2_4 *>(resourceLib());

	if (_version >= kVersionV1_2_12) {
		libraries = library->resLoadKeyResource(_file, TG_PLUGIN_V1_2_12_KEY_FUNCTION_LIBRARIES, &librariesSize);
		if (!libraries)
			return false;

		names = library->resLoadKeyResource(_file, TG_PLUGIN_V1_2_12_KEY_FUNCTION_NAMES, &size);
		if (!names) {
			utilsLibrary()->tgFree(libraries);
			return false;
		}
	} else {
		uint16 key = TG_RES_V1_2_4_KEY_PLUGIN_NAMES;
		if (_version < kVersionV1_2_3_2)
			key = TG_RES_V1_2_3_1_KEY_PLUGIN_NAMES;

		names = library->resLoadKeyResource(_file, key, &size);
		if (!names)
			return size == 0;
	}

	uint32 consumed = 0;
	uint16 index = 0;

	while (consumed < size) {
		uint32 length = 0;
		while (consumed + length < size && names[consumed + length] != 0)
			length++;

		PluginFunction_v1_2_4 entry;
		PluginBase *plugin = _plugin;

		if (_version >= kVersionV1_2_12) {
			uint32 indexSize = is32Bit() ? 4 : 2;

			if (indexSize * (index + 1) > librariesSize) {
				warning("TopgunEngine_v1_2::loadPluginFunctionTable(): function %d has no library", index);
				break;
			}

			uint32 libraryIndex = readResourceField(libraries + indexSize * index);
			if (libraryIndex >= _pluginLibraries.size()) {
				warning("TopgunEngine_v1_2::loadPluginFunctionTable(): library %u does not exist", libraryIndex);
				break;
			}

			entry.library = (uint16)libraryIndex;
			plugin = _pluginLibraries[entry.library]->plugin;
		}

		Common::String name((const char *)names + consumed, length);

		entry.function = plugin->findFunction(name);
		if (entry.function < 0) {
			warning("TopgunEngine_v1_2::loadPluginFunctionTable(): the function '%s' does not exist", name.c_str());
			break;
		}

		_pluginFunctions.push_back(entry);
		consumed += length + 1;
		index++;
	}

	utilsLibrary()->tgFree(names);

	if (libraries)
		utilsLibrary()->tgFree(libraries);

	return consumed >= size;
}

void TopgunEngine_v1_2::exprCallPluginFunction(uint16 function, uint16 count) {
	_expressionStackPointer -= count;

	PluginBase *plugin = _plugin;

	if (_version >= kVersionV1_2_12 && function < _pluginFunctions.size())
		plugin = _pluginLibraries[_pluginFunctions[function].library]->plugin;

	if (!plugin || function >= _pluginFunctions.size()) {
		warning("TopgunEngine_v1_2::exprCallPluginFunction(): plug-in function %d does not exist", function);
		_expressionStack[_expressionStackPointer - 1] = 0;
		return;
	}

	if (is32Bit()) {
		int32 arguments[TG_SCRIPT_V2_0_6_EXPRESSION_STACK_SIZE] = {};
		for (uint16 i = 0; i < count; i++)
			arguments[i] = _expressionStack[_expressionStackPointer + i];

		_expressionStack[_expressionStackPointer - 1] = static_cast<Plugin32 *>(plugin)->callFunction(_pluginFunctions[function].function, arguments, count);
		return;
	}

	uint16 words[TG_SCRIPT_V1_2_EXPRESSION_STACK_SIZE];
	copyStackWords(_expressionStackPointer, words);
	_expressionStack[_expressionStackPointer - 1] = static_cast<Plugin *>(plugin)->callFunction(_pluginFunctions[function].function, words, count);
}

bool TopgunEngine_v1_2::callMessageFilter(uint16 message, uint16 wParam, uint16 lParamLow, uint16 lParamHigh) {
	return _messageFilter && _messageFilter->messageFilter(message, wParam, lParamLow, lParamHigh) != 0;
}

bool TopgunEngine_v1_2::callScriptHook(uint16 script) {
	if (_argumentFrame >= TG_HOST_V1_2_3_1_HOOK_ARGUMENTS - 1)
		return _scriptHook->scriptHook(script, &_variableTable.words[_argumentFrame]);

	warning("TopgunEngine_v1_2::callScriptHook(): the argument frame %d is too close to the first variable", _argumentFrame);

	uint16 arguments[TG_HOST_V1_2_3_1_HOOK_ARGUMENTS] = {};
	for (uint16 i = 0; i <= _argumentFrame; i++)
		arguments[TG_HOST_V1_2_3_1_HOOK_ARGUMENTS - 1 - i] = _variableTable.words[_argumentFrame - i];

	return _scriptHook->scriptHook(script, &arguments[TG_HOST_V1_2_3_1_HOOK_ARGUMENTS - 1]);
}

bool TopgunEngine_v1_2_4::loadAndRegisterLibraries() {
	uint32 size = 0;
	byte *names = resourceLib()->resLoadKeyResource(_file, TG_PLUGIN_V1_2_12_KEY_LIBRARY_NAMES, &size);

	if (!names)
		return size == 0;

	bool ok = true;
	uint32 consumed = 0;

	while (ok && consumed < size) {
		uint32 length = 0;
		while (consumed + length < size && names[consumed + length] != 0)
			length++;

		Common::String fileName = Common::String((const char *)names + consumed, length) + (is32Bit() ? ".r32" : ".r16");

		PluginModule_v1_2_12 *module = loadPluginModule(fileName);
		if (!module) {
			fatalError(102, Common::String::format("Can't open file '%s'.", fileName.c_str()));
			ok = false;
		} else if (!registerExternalLibrary(module)) {
			freePluginModule(module);
			fatalError(102, Common::String::format("Can't open file '%s'.", fileName.c_str()));
			ok = false;
		}

		consumed += length + 1;
	}

	if (ok && !loadPluginFunctionTable()) {
		fatalError(100, "Not enough memory to run program.");
		ok = false;
	}

	utilsLibrary()->tgFree(names);

	return ok;
}

PluginModule_v1_2_12 *TopgunEngine_v1_2_4::loadPluginModule(const Common::String &fileName) {
	for (uint16 i = 0; i < _pluginModules.size(); i++) {
		if (fileName.equalsIgnoreCase(_pluginModules[i]->name)) {
			_pluginModules[i]->refCount++;
			return _pluginModules[i];
		}
	}

	PluginBase *plugin;

	if (is32Bit()) {
		if (!_pluginHost32) {
			_childWindowList = new ChildWindowList(this);
			_pluginHost32 = new EnginePluginHost32(this);
		}

		plugin = createPlugin32(fileName, _pluginHost32, _version == kVersionV2_0_2_1);
	} else {
		if (!_pluginHost)
			_pluginHost = new EnginePluginHost(this);

		plugin = createPlugin(fileName, _pluginHost, this);
	}

	if (!plugin)
		return nullptr;

	PluginModule_v1_2_12 *module = new PluginModule_v1_2_12();
	module->name = fileName;
	module->plugin = plugin;
	module->refCount = 1;

	_pluginModules.push_back(module);
	return module;
}

void TopgunEngine_v1_2_4::freePluginModule(PluginModule_v1_2_12 *module) {
	module->refCount--;

	if (module->refCount != 0)
		return;

	for (uint16 i = 0; i < _pluginModules.size(); i++) {
		if (_pluginModules[i] == module) {
			_pluginModules.remove_at(i);
			break;
		}
	}

	if (_childWindowList)
		_childWindowList->removeWindowProc(module->plugin);

	delete module->plugin;
	delete module;
}

bool TopgunEngine_v1_2_4::registerExternalLibrary(PluginModule_v1_2_12 *module) {
	module->plugin->clearCallbacks();

	if (!module->plugin->init()) {
		warning("TopgunEngine_v1_2_4::registerExternalLibrary(): the library '%s' does not initialize", module->name.c_str());
		return false;
	}

	if (module->plugin->hasTickCallback())
		_pluginTickProcCount++;

	_pluginLibraries.push_back(module);
	return true;
}

void TopgunEngine_v1_2_4::unloadAllPluginModules() {
	if (_pluginLibraries.empty())
		return;

	for (int i = (int)_pluginLibraries.size() - 1; i >= 0; i--)
		_pluginLibraries[i]->plugin->free();

	_pluginFunctions.clear();
	_pluginsPendingFree = _pluginLibraries;
	_pluginLibraries.clear();
	_pluginTickProcCount = 0;

	postMessage(kMsgV1_2_12FreePluginModules, 0, 0);
}

void TopgunEngine_v1_2_4::freeUnloadedPluginModules() {
	for (int i = (int)_pluginsPendingFree.size() - 1; i >= 0; i--)
		freePluginModule(_pluginsPendingFree[i]);

	_pluginsPendingFree.clear();
}

void TopgunEngine_v1_2_4::notifyPluginsFocusChanged(bool active) {
	for (int i = (int)_pluginLibraries.size() - 1; i >= 0; i--) {
		if (_pluginLibraries[i]->plugin->hasFocusCallback())
			_pluginLibraries[i]->plugin->focusChanged(active);
	}
}

void TopgunEngine_v1_2_4::notifyServicePause(bool paused) {
	for (int i = (int)_pluginLibraries.size() - 1; i >= 0; i--) {
		if (_pluginLibraries[i]->plugin->hasPauseCallback())
			_pluginLibraries[i]->plugin->pauseChanged(paused);
	}
}

void TopgunEngine_v1_2_4::notifyPluginsLifecycleEvent(uint16 mode, const char *name) {
	for (int i = (int)_pluginLibraries.size() - 1; i >= 0; i--) {
		if (_pluginLibraries[i]->plugin->hasSceneCallback())
			_pluginLibraries[i]->plugin->sceneEvent(mode, name);
	}
}

void TopgunEngine_v1_2_4::notifyResourceLoaded(int32 id, uint16 type) {
	if (_resourceLoadPlugin)
		_resourceLoadPlugin->resourceLoaded(id, type);
}

void TopgunEngine_v1_2_4::notifyResourceUnloading(int32 id, uint16 type) {
	if (_resourceUnloadPlugin)
		_resourceUnloadPlugin->resourceUnloading(id, type);
}

void TopgunEngine_v1_2_4::runRegisteredServiceCallbacks() {
	uint16 remaining = _pluginTickProcCount;

	for (int i = (int)_pluginLibraries.size() - 1; i >= 0 && remaining != 0; i--) {
		if (_pluginLibraries[i]->plugin->hasTickCallback()) {
			_pluginLibraries[i]->plugin->tick();
			remaining--;
		}
	}
}

} // End of namespace Topgun
