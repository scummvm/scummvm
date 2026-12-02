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

#ifndef TOPGUN_GAMES_MOL_EVENTMGR_H
#define TOPGUN_GAMES_MOL_EVENTMGR_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/list.h"
#include "common/scummsys.h"
#include "common/str.h"

#include "topgun/plugin.h"
#include "topgun/games/mol/molfileio.h"

namespace Topgun {

enum {
	kEventMgrFunctionCount = 42,
	kEventMgrMaxArguments = 7,
	kEventMgrItemBuckets = 100,
	kEventMgrTriggerBuckets = 1000,
	kEventMgrMaxItemSize = 0x1000000,
	kEventMgrNotifyValueChanged = 3,
	kEventMgrTriggerNotMet = 3,
	kEventMgrTriggerOneShot = 0xB,
	kEventMgrCreateFlagUnique = 1
};

enum EventMgrError {
	kEventMgrErrorNone = 0,
	kEventMgrErrorNotFound = 2,
	kEventMgrErrorIndex = 4,
	kEventMgrErrorInvalid = 5,
	kEventMgrErrorOpen = 6,
	kEventMgrErrorNullArgument = 7,
	kEventMgrErrorExists = 8,
	kEventMgrErrorCreate = 9,
	kEventMgrErrorBadArgument = 10
};

enum EventMgrFunction {
	kEventMgrFunctionSetPersistent = 0,
	kEventMgrFunctionDisplayWindow,
	kEventMgrFunctionDataInit,
	kEventMgrFunctionDataCreate,
	kEventMgrFunctionDataDelete,
	kEventMgrFunctionDataDeleteByName,
	kEventMgrFunctionDataGet,
	kEventMgrFunctionDataGetByName,
	kEventMgrFunctionDataGetAt,
	kEventMgrFunctionDataGetAtByName,
	kEventMgrFunctionDataSet,
	kEventMgrFunctionDataSetByName,
	kEventMgrFunctionDataSetAt,
	kEventMgrFunctionDataSetAtByName,
	kEventMgrFunctionDataReset,
	kEventMgrFunctionDataResetByName,
	kEventMgrFunctionDataEnumItemList,
	kEventMgrFunctionDataEnumItemListByName,
	kEventMgrFunctionDataInItemList,
	kEventMgrFunctionDataInItemListByName,
	kEventMgrFunctionDataValueChanged,
	kEventMgrFunctionDataValueChangedByName,
	kEventMgrFunctionDataGetPtr,
	kEventMgrFunctionDataGetPtrByName,
	kEventMgrFunctionDataSaveFile,
	kEventMgrFunctionDataRestoreFile,
	kEventMgrFunctionDataEnumAllData,
	kEventMgrFunctionDataSetNotifyHook,
	kEventMgrFunctionDataGetLastError,
	kEventMgrFunctionDataCleanUp,
	kEventMgrFunctionTriggerCreate,
	kEventMgrFunctionTriggerSetTrigger,
	kEventMgrFunctionTriggerSetTriggerByName,
	kEventMgrFunctionTriggerDelete,
	kEventMgrFunctionTriggerDeleteByName,
	kEventMgrFunctionTriggerGetCount,
	kEventMgrFunctionTriggerGetCountByName,
	kEventMgrFunctionTriggerResetCount,
	kEventMgrFunctionTriggerResetCountByName,
	kEventMgrFunctionTriggerGetHandle,
	kEventMgrFunctionTriggerGetName,
	kEventMgrFunctionTriggerCleanUp
};

enum EventMgrHookKind {
	kEventMgrHookNone = 0,
	kEventMgrHookScript = 1,
	kEventMgrHookNative = 2
};

enum EventMgrNativeHook {
	kEventMgrNativeNone = 0,
	kEventMgrNativeTriggerDataNotify = 1
};

enum EventMgrItemType {
	kEventMgrItemInt1 = 1,
	kEventMgrItemInt2 = 2,
	kEventMgrItemString = 3,
	kEventMgrItemBlock = 4
};

enum EventMgrNameCallback {
	kEventMgrNameCallbackDeleteItem = 0,
	kEventMgrNameCallbackSaveItem,
	kEventMgrNameCallbackEnumAllData,
	kEventMgrNameCallbackDeleteTrigger
};

struct EventMgrString {
	bool present = false;
	Common::String text;
};

struct EventMgrItem {
	int32 handle = 0;
	int32 type = 0;
	Common::String name;
	uint32 count = 0;
	int32 callback = 0;
	int32 callbackKind = 0;
	Common::Array<int32> values;
	int32 defaultValue = 0;
	Common::Array<EventMgrString> strings;
	byte fill = 0;
	Common::Array<byte> bytes;
};

struct EventMgrCondition {
	int32 item = 0;
	int32 value = 0;
	Common::String text;
	int32 op = 0;
};

struct EventMgrTrigger {
	int32 handle = 0;
	Common::String name;
	int32 count = 0;
	int32 callback = 0;
	int32 kind = 0;
	int32 oneShot = 0;
	Common::Array<EventMgrCondition> conditions;
};

struct EventMgrNameEntry {
	Common::String name;
	int32 handle = 0;
};

struct EventMgrNameTable {
	uint32 bucketCount = 0;
	Common::Array<Common::List<EventMgrNameEntry> > buckets;
};

struct EventMgrContext {
	bool ready = false;
	int32 persistent = 0;
	int32 stringSlot = 0;
	int32 lastError = 0;
	int32 hookTarget = kEventMgrNativeNone;
	int32 hookKind = kEventMgrHookNone;
	EventMgrNameTable itemNames;
	EventMgrNameTable triggerNames;
	EventMgrNameTable triggerItemNames;
	Common::HashMap<int32, EventMgrItem *> items;
	Common::HashMap<int32, EventMgrTrigger *> triggers;

	~EventMgrContext();
};

class EventMgrPlugin : public Plugin32 {
public:
	EventMgrPlugin(PluginServices32 *host);
	~EventMgrPlugin() override;

	bool init() override;
	void free() override;
	int findFunction(const Common::String &name) const override;
	int32 callFunction(int function, const int32 *arguments, uint32 count) override;

private:
	PluginServices32 *_host;
	EventMgrContext *_context = nullptr;
	MolFileIoContext _fileIoContext;
	MolFileIo _fileIo;
	uint32 _callDepth = 0;
	bool _freePending = false;
	int32 _nextHandle = 1;
	uint32 _saveHandle = 0;
	int32 _enumItemListCallback = 0;
	int32 _enumAllDataCallback = 0;

	// Lifecycle
	bool initContext();
	void freeContext();
	bool initStores();
	void freeStores();
	void itemStoreConstruct();
	void itemStoreDestruct();
	void triggerStoreConstruct();
	void triggerStoreDestruct();
	int32 dataSetNotifyHook(int32 hook, uint32 kind);
	int32 itemStoreSetNotifyHook(int32 hook, uint32 kind);
	void setSelfReference(bool add);
	int32 runFunction(int function, const int32 *values);

	// Persistence
	int32 scriptSetPersistent(int32 persistent);

	// Functions called by scripts
	int32 scriptDisplayWindow();
	int32 scriptDataInit(int32 slot);
	int32 scriptDataCreate(int32 nameRef, int32 type, int32 flags, int32 callback, int32 kind, int32 count, int32 init);
	int32 scriptDataDelete(int32 handle);
	int32 scriptDataDeleteByName(int32 nameRef);
	int32 scriptDataGet(int32 handle);
	int32 scriptDataGetByName(int32 nameRef);
	int32 scriptDataGetAt(int32 handle, int32 index);
	int32 scriptDataGetAtByName(int32 nameRef, int32 index);
	int32 scriptDataSet(int32 handle, int32 valueRef);
	int32 scriptDataSetByName(int32 nameRef, int32 valueRef);
	int32 scriptDataSetAt(int32 handle, int32 index, int32 valueRef);
	int32 scriptDataSetAtByName(int32 nameRef, int32 index, int32 valueRef);
	int32 scriptDataReset(int32 handle);
	int32 scriptDataResetByName(int32 nameRef);
	int32 scriptDataEnumItemList(int32 handle, int32 callback, int32 mode);
	int32 scriptDataEnumItemListByName(int32 nameRef, int32 callback, int32 mode);
	int32 scriptDataInItemList(int32 handle, int32 value);
	int32 scriptDataInItemListByName(int32 nameRef, int32 value);
	int32 scriptDataValueChanged(int32 handle);
	int32 scriptDataValueChangedByName(int32 nameRef);
	int32 scriptDataGetPtr(int32 handle);
	int32 scriptDataGetPtrByName(int32 nameRef);
	int32 scriptDataSaveFile(int32 pathRef);
	int32 scriptDataRestoreFile(int32 pathRef);
	int32 scriptDataEnumAllData(int32 callback, int32 mode);
	int32 scriptDataSetNotifyHook(int32 hook, int32 kind);
	int32 scriptDataGetLastError();
	int32 scriptDataCleanUp();
	int32 scriptTriggerCreate(int32 nameRef, int32 flags, int32 callback, int32 kind);
	int32 scriptTriggerSetTrigger(int32 trigger, int32 item, int32 value, int32 op);
	int32 scriptTriggerSetTriggerByName(int32 triggerRef, int32 itemRef, int32 value, int32 op);
	int32 scriptTriggerDelete(int32 trigger);
	int32 scriptTriggerDeleteByName(int32 nameRef);
	int32 scriptTriggerGetCount(int32 trigger);
	int32 scriptTriggerGetCountByName(int32 nameRef);
	int32 scriptTriggerResetCount(int32 trigger);
	int32 scriptTriggerResetCountByName(int32 nameRef);
	int32 scriptTriggerGetHandle(int32 nameRef);
	int32 scriptTriggerGetName(int32 trigger);
	int32 scriptTriggerCleanUp();

	// Data functions
	int32 dataCreate(const char *name, int32 type, int32 flags, int32 callback, int32 kind, uint32 count, int32 init, const char *initText);
	int32 dataDelete(int32 handle);
	int32 dataDeleteByName(const char *name);
	int32 dataGet(int32 handle, Common::String &text);
	int32 dataGetByName(const char *name, Common::String &text);
	int32 dataGetAt(int32 handle, uint32 index, Common::String &text);
	int32 dataGetAtByName(const char *name, uint32 index, Common::String &text);
	int32 dataSet(int32 handle, int32 value, const char *text, Common::String &previousText);
	int32 dataSetByName(const char *name, int32 value, const char *text, Common::String &previousText);
	int32 dataSetAt(int32 handle, uint32 index, int32 value, const char *text, Common::String &previousText);
	int32 dataSetAtByName(const char *name, uint32 index, int32 value, const char *text, Common::String &previousText);
	int32 dataReset(int32 handle);
	int32 dataResetByName(const char *name);
	int32 dataEnumItemList(int32 handle, int32 callback, uint32 mode);
	int32 dataEnumItemListByName(const char *name, int32 callback, uint32 mode);
	int32 dataInItemList(int32 handle, int32 value);
	int32 dataInItemListByName(const char *name, int32 value);
	int32 dataValueChanged(int32 handle);
	int32 dataValueChangedByName(const char *name);
	int32 dataGetPtr(int32 handle);
	int32 dataGetPtrByName(const char *name);
	int32 dataSaveFile(const char *path);
	int32 dataRestoreFile(const char *path);
	int32 dataEnumAllData(int32 callback);
	int32 dataGetLastError();
	int32 dataCleanUp();
	int32 stringResult(const Common::String &text);
	int32 itemInList(EventMgrItem *item, int32 value);
	void warnHandle(const char *caller, int32 handle) const;

	// Item store
	int32 itemStoreCreate(const char *name, int32 type, int32 flags, int32 callback, int32 kind, uint32 count, int32 init, const char *initText);
	int32 itemStoreDelete(int32 handle);
	int32 itemStoreFind(const char *name);
	int32 itemStoreGet(int32 handle, uint32 index, Common::String &text);
	int32 itemStoreSet(int32 handle, uint32 index, int32 value, const char *text, Common::String &previousText);
	int32 itemStoreReset(int32 handle);
	void itemStoreValueChanged(int32 handle);
	void itemStoreNotifyHook(int32 handle, int32 value);
	void itemStoreForEach(int32 callback);
	uint32 itemStoreSave(uint32 file);
	uint32 itemStoreRestore(uint32 file);
	int32 itemStoreClear();
	int32 itemFirstValue(EventMgrItem *item);

	// Items
	EventMgrItem *itemFromHandle(int32 handle) const;
	EventMgrItem *itemCreateObject();
	EventMgrItem *itemConstructDefault();
	EventMgrItem *itemConstructNamed(const char *name, int32 callback, int32 kind);
	EventMgrItem *intItemConstructDefault();
	EventMgrItem *intItemConstructNamed(int32 type, const char *name, int32 callback, int32 kind, uint32 count, int32 init);
	EventMgrItem *stringItemConstructDefault();
	EventMgrItem *stringItemConstructNamed(const char *name, int32 callback, int32 kind, uint32 count);
	EventMgrItem *blockItemConstructDefault();
	EventMgrItem *blockItemConstructNamed(const char *name, int32 callback, int32 kind, uint32 size, byte fill);
	void itemDestruct(int32 handle);
	void itemSetCallback(EventMgrItem *item, int32 callback, int32 kind);
	void itemNotifyCallback(EventMgrItem *item, int32 code, int32 value);
	void enumItemListScriptThunk(int32 value, uint32 index);
	void intItemEnumerate(int32 handle);
	int32 intItemGetAt(const EventMgrItem *item, uint32 index) const;
	int32 intItemSetAt(EventMgrItem *item, int32 value, uint32 index);
	void intItemReset(EventMgrItem *item);
	uint32 intItemRead(EventMgrItem *item, uint32 file);
	void intItemWrite(const EventMgrItem *item, uint32 file);
	void stringItemEnumerate(int32 handle);
	const char *stringItemGetAt(const EventMgrItem *item, uint32 index) const;
	bool stringItemSetAt(EventMgrItem *item, const char *text, uint32 index, Common::String &previousText);
	void stringItemReset(EventMgrItem *item);
	uint32 stringItemRead(EventMgrItem *item, uint32 file);
	void stringItemWrite(const EventMgrItem *item, uint32 file);
	void blockItemReset(EventMgrItem *item);
	uint32 blockItemRead(EventMgrItem *item, uint32 file);
	void blockItemWrite(const EventMgrItem *item, uint32 file);
	uint32 fileReadDword(uint32 file, uint32 &value);
	void fileWriteDword(uint32 file, uint32 value);
	uint32 fileBytesLeft(uint32 file);
	void fileReadName(EventMgrItem *item, uint32 file);
	void fileWriteName(const EventMgrItem *item, uint32 file);

	// Name tables
	void nameTableConstruct(EventMgrNameTable &table, uint32 bucketCount);
	void nameTableDestruct(EventMgrNameTable &table);
	uint32 hashName(const char *name) const;
	uint32 bucketIndex(const EventMgrNameTable &table, const char *name) const;
	void nameTableInsert(EventMgrNameTable &table, const char *name, int32 handle);
	int32 nameTableFind(const EventMgrNameTable &table, const char *name) const;
	void nameTableRemove(EventMgrNameTable &table, const char *name);
	void nameTableForEach(EventMgrNameTable &table, int32 callback);
	void nameTableClearItems(EventMgrNameTable &table);
	uint32 nameTableCount(const EventMgrNameTable &table) const;
	void deleteItemCallback(int32 handle);
	void saveItemCallback(int32 handle);
	void enumAllDataScriptThunk(const Common::String &name, int32 handle);

	// Triggers
	EventMgrTrigger *triggerFromHandle(int32 handle) const;
	EventMgrTrigger *triggerConstruct(const char *name, int32 callback, int32 kind);
	void triggerDestruct(int32 handle);
	void triggerAddCondition(EventMgrTrigger *trigger, int32 item, int32 value, const char *text, int32 op);
	int32 triggerSetConditionValue(EventMgrTrigger *trigger, int32 item, int32 value);
	bool triggerCompare(int32 item, int32 value, const char *text, int32 op);
	int32 triggerEvaluate(int32 handle);
	void triggerFire(int32 handle);
	void triggerSetOneShot(EventMgrTrigger *trigger, int32 oneShot);
	void triggerResetCountMethod(EventMgrTrigger *trigger);
	int32 triggerStoreCreate(const char *name, int32 callback, int32 kind);
	void triggerStoreDelete(int32 handle);
	int32 triggerStoreFind(const char *name);
	void triggerDataNotify(int32 item, int32 value);
	void triggerStoreDataNotify(int32 item);
	int32 triggerStoreSetTriggerByName(const char *name, int32 item, int32 value, int32 op);
	int32 triggerStoreSetTrigger(int32 trigger, int32 item, int32 value, int32 op);
	void triggerStoreClear();
	void triggerStoreDeleteEntry(int32 handle);
};

} // End of namespace Topgun

#endif // TOPGUN_GAMES_MOL_EVENTMGR_H
