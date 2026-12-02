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

#include "common/textconsole.h"

#include "topgun/games/mol/eventmgr.h"

namespace Topgun {

static const char *const kEventMgrFunctionNames[kEventMgrFunctionCount] = {
	"EM_SetPersistent",
	"Debug_DisplayWindow",
	"Data_Init",
	"Data_Create",
	"Data_Delete",
	"Data_DeleteByName",
	"Data_Get",
	"Data_GetByName",
	"Data_GetAt",
	"Data_GetAtByName",
	"Data_Set",
	"Data_SetByName",
	"Data_SetAt",
	"Data_SetAtByName",
	"Data_Reset",
	"Data_ResetByName",
	"Data_EnumItemList",
	"Data_EnumItemListByName",
	"Data_InItemList",
	"Data_InItemListByName",
	"Data_ValueChanged",
	"Data_ValueChangedByName",
	"Data_GetPtr",
	"Data_GetPtrByName",
	"Data_SaveFile",
	"Data_RestoreFile",
	"Data_EnumAllData",
	"Data_SetNotifyHook",
	"Data_GetLastError",
	"Data_CleanUp",
	"Trigger_Create",
	"Trigger_SetTrigger",
	"Trigger_SetTriggerByName",
	"Trigger_Delete",
	"Trigger_DeleteByName",
	"Trigger_GetCount",
	"Trigger_GetCountByName",
	"Trigger_ResetCount",
	"Trigger_ResetCountByName",
	"Trigger_GetHandle",
	"Trigger_GetName",
	"Trigger_CleanUp"
};

EventMgrContext::~EventMgrContext() {
	for (Common::HashMap<int32, EventMgrItem *>::iterator item = items.begin(); item != items.end(); ++item)
		delete item->_value;

	for (Common::HashMap<int32, EventMgrTrigger *>::iterator trigger = triggers.begin(); trigger != triggers.end(); ++trigger)
		delete trigger->_value;
}

EventMgrPlugin::EventMgrPlugin(PluginServices32 *host) : _host(host), _fileIo(host, _fileIoContext) {
}

EventMgrPlugin::~EventMgrPlugin() {
	delete _context;
}

bool EventMgrPlugin::init() {
	if (_context && _freePending) {
		freeContext();
		_freePending = false;
	}

	if (_context) {
		setSelfReference(false);
		return true;
	}

	_context = new EventMgrContext();

	if (!initContext()) {
		freeContext();
		return false;
	}

	return true;
}

void EventMgrPlugin::free() {
	if (_callDepth != 0 && _context->persistent == 0) {
		warning("EventMgrPlugin::free(): the plug-in is freed during a script");
		_freePending = true;
		return;
	}

	if (_context->persistent != 0)
		setSelfReference(true);
	else
		freeContext();
}

int EventMgrPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kEventMgrFunctionCount; i++) {
		if (name == kEventMgrFunctionNames[i])
			return i;
	}

	return -1;
}

int32 EventMgrPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kEventMgrFunctionCount) {
		warning("EventMgrPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	if (!_context) {
		warning("EventMgrPlugin::callFunction(): the function '%s' is called without a context", kEventMgrFunctionNames[function]);
		return 0;
	}

	uint32 expected = 0;
	switch (function) {
	case kEventMgrFunctionDataCreate:
		expected = 7;
		break;
	case kEventMgrFunctionTriggerCreate:
		expected = 5;
		break;
	case kEventMgrFunctionDataSetAt:
	case kEventMgrFunctionDataSetAtByName:
	case kEventMgrFunctionDataEnumItemList:
	case kEventMgrFunctionDataEnumItemListByName:
		expected = 3;
		break;
	case kEventMgrFunctionTriggerSetTrigger:
	case kEventMgrFunctionTriggerSetTriggerByName:
		expected = 4;
		break;
	case kEventMgrFunctionDataGetAt:
	case kEventMgrFunctionDataGetAtByName:
	case kEventMgrFunctionDataSet:
	case kEventMgrFunctionDataSetByName:
	case kEventMgrFunctionDataInItemList:
	case kEventMgrFunctionDataInItemListByName:
	case kEventMgrFunctionDataEnumAllData:
	case kEventMgrFunctionDataSetNotifyHook:
		expected = 2;
		break;
	case kEventMgrFunctionDisplayWindow:
	case kEventMgrFunctionDataGetLastError:
	case kEventMgrFunctionDataCleanUp:
	case kEventMgrFunctionTriggerCleanUp:
		expected = 0;
		break;
	default:
		expected = 1;
		break;
	}

	if (count < expected)
		warning("EventMgrPlugin::callFunction(): the function '%s' expects %u arguments, got %u", kEventMgrFunctionNames[function], expected, count);

	int32 values[kEventMgrMaxArguments];
	for (uint32 i = 0; i < kEventMgrMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	_callDepth++;
	int32 result = runFunction(function, values);
	_callDepth--;

	if (_callDepth == 0 && _freePending) {
		_freePending = false;
		freeContext();
	}

	return result;
}

int32 EventMgrPlugin::runFunction(int function, const int32 *values) {
	switch (function) {
	case kEventMgrFunctionSetPersistent:
		return scriptSetPersistent(values[0]);
	case kEventMgrFunctionDisplayWindow:
		return scriptDisplayWindow();
	case kEventMgrFunctionDataInit:
		return scriptDataInit(values[0]);
	case kEventMgrFunctionDataCreate:
		return scriptDataCreate(values[0], values[1], values[2], values[3], values[4], values[5], values[6]);
	case kEventMgrFunctionDataDelete:
		return scriptDataDelete(values[0]);
	case kEventMgrFunctionDataDeleteByName:
		return scriptDataDeleteByName(values[0]);
	case kEventMgrFunctionDataGet:
		return scriptDataGet(values[0]);
	case kEventMgrFunctionDataGetByName:
		return scriptDataGetByName(values[0]);
	case kEventMgrFunctionDataGetAt:
		return scriptDataGetAt(values[0], values[1]);
	case kEventMgrFunctionDataGetAtByName:
		return scriptDataGetAtByName(values[0], values[1]);
	case kEventMgrFunctionDataSet:
		return scriptDataSet(values[0], values[1]);
	case kEventMgrFunctionDataSetByName:
		return scriptDataSetByName(values[0], values[1]);
	case kEventMgrFunctionDataSetAt:
		return scriptDataSetAt(values[0], values[1], values[2]);
	case kEventMgrFunctionDataSetAtByName:
		return scriptDataSetAtByName(values[0], values[1], values[2]);
	case kEventMgrFunctionDataReset:
		return scriptDataReset(values[0]);
	case kEventMgrFunctionDataResetByName:
		return scriptDataResetByName(values[0]);
	case kEventMgrFunctionDataEnumItemList:
		return scriptDataEnumItemList(values[0], values[1], values[2]);
	case kEventMgrFunctionDataEnumItemListByName:
		return scriptDataEnumItemListByName(values[0], values[1], values[2]);
	case kEventMgrFunctionDataInItemList:
		return scriptDataInItemList(values[0], values[1]);
	case kEventMgrFunctionDataInItemListByName:
		return scriptDataInItemListByName(values[0], values[1]);
	case kEventMgrFunctionDataValueChanged:
		return scriptDataValueChanged(values[0]);
	case kEventMgrFunctionDataValueChangedByName:
		return scriptDataValueChangedByName(values[0]);
	case kEventMgrFunctionDataGetPtr:
		return scriptDataGetPtr(values[0]);
	case kEventMgrFunctionDataGetPtrByName:
		return scriptDataGetPtrByName(values[0]);
	case kEventMgrFunctionDataSaveFile:
		return scriptDataSaveFile(values[0]);
	case kEventMgrFunctionDataRestoreFile:
		return scriptDataRestoreFile(values[0]);
	case kEventMgrFunctionDataEnumAllData:
		return scriptDataEnumAllData(values[0], values[1]);
	case kEventMgrFunctionDataSetNotifyHook:
		return scriptDataSetNotifyHook(values[0], values[1]);
	case kEventMgrFunctionDataGetLastError:
		return scriptDataGetLastError();
	case kEventMgrFunctionDataCleanUp:
		return scriptDataCleanUp();
	case kEventMgrFunctionTriggerCreate:
		return scriptTriggerCreate(values[0], values[2], values[3], values[4]);
	case kEventMgrFunctionTriggerSetTrigger:
		return scriptTriggerSetTrigger(values[0], values[1], values[2], values[3]);
	case kEventMgrFunctionTriggerSetTriggerByName:
		return scriptTriggerSetTriggerByName(values[0], values[1], values[2], values[3]);
	case kEventMgrFunctionTriggerDelete:
		return scriptTriggerDelete(values[0]);
	case kEventMgrFunctionTriggerDeleteByName:
		return scriptTriggerDeleteByName(values[0]);
	case kEventMgrFunctionTriggerGetCount:
		return scriptTriggerGetCount(values[0]);
	case kEventMgrFunctionTriggerGetCountByName:
		return scriptTriggerGetCountByName(values[0]);
	case kEventMgrFunctionTriggerResetCount:
		return scriptTriggerResetCount(values[0]);
	case kEventMgrFunctionTriggerResetCountByName:
		return scriptTriggerResetCountByName(values[0]);
	case kEventMgrFunctionTriggerGetHandle:
		return scriptTriggerGetHandle(values[0]);
	case kEventMgrFunctionTriggerGetName:
		return scriptTriggerGetName(values[0]);
	case kEventMgrFunctionTriggerCleanUp:
		return scriptTriggerCleanUp();
	}

	return 0;
}

bool EventMgrPlugin::initContext() {
	_context->ready = false;

	return initStores();
}

void EventMgrPlugin::freeContext() {
	if (!_context)
		return;

	if (_context->ready)
		freeStores();

	delete _context;
	_context = nullptr;
}

bool EventMgrPlugin::initStores() {
	if (_context->ready)
		return true;

	_host->windowAddDoubleClickStyle();

	itemStoreConstruct();
	triggerStoreConstruct();
	dataSetNotifyHook(kEventMgrNativeTriggerDataNotify, kEventMgrHookNative);

	_context->ready = true;

	return _context->ready;
}

void EventMgrPlugin::freeStores() {
	if (!_context->ready)
		return;

	triggerStoreDestruct();
	itemStoreDestruct();

	_context->ready = false;
}

void EventMgrPlugin::itemStoreConstruct() {
	nameTableConstruct(_context->itemNames, kEventMgrItemBuckets);

	_context->hookTarget = kEventMgrNativeNone;
	_context->hookKind = kEventMgrHookNone;
	_context->lastError = kEventMgrErrorNone;
}

void EventMgrPlugin::itemStoreDestruct() {
	nameTableForEach(_context->itemNames, kEventMgrNameCallbackDeleteItem);
	nameTableDestruct(_context->itemNames);
}

void EventMgrPlugin::triggerStoreConstruct() {
	nameTableConstruct(_context->triggerItemNames, kEventMgrTriggerBuckets);
	nameTableConstruct(_context->triggerNames, kEventMgrTriggerBuckets);
}

void EventMgrPlugin::triggerStoreDestruct() {
	nameTableForEach(_context->triggerNames, kEventMgrNameCallbackDeleteTrigger);
	nameTableDestruct(_context->triggerItemNames);
	nameTableDestruct(_context->triggerNames);
}

int32 EventMgrPlugin::dataSetNotifyHook(int32 hook, uint32 kind) {
	_context->lastError = kEventMgrErrorNone;

	if (kind <= kEventMgrHookNative)
		return itemStoreSetNotifyHook(hook, kind);

	_context->lastError = kEventMgrErrorInvalid;
	warning("EventMgrPlugin::dataSetNotifyHook(): the callback kind %u is not valid", kind);

	return 0;
}

int32 EventMgrPlugin::itemStoreSetNotifyHook(int32 hook, uint32 kind) {
	int32 previous = _context->hookTarget;

	_context->hookTarget = hook;
	_context->hookKind = kind;

	return previous;
}

void EventMgrPlugin::setSelfReference(bool add) {
	if (add) {
		_host->addModuleReference(this);
		return;
	}

	_host->releaseModuleReference(this);
	_context->persistent = 0;
}

int32 EventMgrPlugin::scriptSetPersistent(int32 persistent) {
	_context->persistent = persistent;

	return 1;
}

void EventMgrPlugin::nameTableConstruct(EventMgrNameTable &table, uint32 bucketCount) {
	table.bucketCount = bucketCount;
	table.buckets.clear();
	table.buckets.resize(bucketCount);
}

void EventMgrPlugin::nameTableDestruct(EventMgrNameTable &table) {
	table.buckets.clear();
	table.bucketCount = 0;
}

uint32 EventMgrPlugin::hashName(const char *name) const {
	uint32 result = 0;

	for (const char *character = name; *character != 0; character++) {
		result = (result << 4) + (uint32)(int32)(int8)*character;

		uint32 high = result & 0xF0000000;
		if (high != 0)
			result ^= high >> 24;

		result &= ~high;
	}

	return result;
}

uint32 EventMgrPlugin::bucketIndex(const EventMgrNameTable &table, const char *name) const {
	return hashName(name) % table.bucketCount;
}

void EventMgrPlugin::nameTableInsert(EventMgrNameTable &table, const char *name, int32 handle) {
	EventMgrNameEntry entry;
	entry.name = name;
	entry.handle = handle;

	table.buckets[bucketIndex(table, name)].push_back(entry);
}

int32 EventMgrPlugin::nameTableFind(const EventMgrNameTable &table, const char *name) const {
	const Common::List<EventMgrNameEntry> &bucket = table.buckets[bucketIndex(table, name)];

	for (Common::List<EventMgrNameEntry>::const_iterator entry = bucket.begin(); entry != bucket.end(); ++entry) {
		if (entry->name == name)
			return entry->handle;
	}

	return 0;
}

void EventMgrPlugin::nameTableRemove(EventMgrNameTable &table, const char *name) {
	Common::List<EventMgrNameEntry> &bucket = table.buckets[bucketIndex(table, name)];

	for (Common::List<EventMgrNameEntry>::iterator entry = bucket.begin(); entry != bucket.end(); ++entry) {
		if (entry->name == name) {
			bucket.erase(entry);
			bucket.clear();
			return;
		}
	}
}

void EventMgrPlugin::nameTableForEach(EventMgrNameTable &table, int32 callback) {
	Common::Array<EventMgrNameEntry> entries;

	for (uint32 i = 0; i < table.bucketCount; i++) {
		const Common::List<EventMgrNameEntry> &bucket = table.buckets[i];

		for (Common::List<EventMgrNameEntry>::const_iterator entry = bucket.begin(); entry != bucket.end(); ++entry)
			entries.push_back(*entry);
	}

	for (uint32 i = 0; i < entries.size(); i++) {
		switch (callback) {
		case kEventMgrNameCallbackDeleteItem:
			deleteItemCallback(entries[i].handle);
			break;
		case kEventMgrNameCallbackSaveItem:
			saveItemCallback(entries[i].handle);
			break;
		case kEventMgrNameCallbackEnumAllData:
			enumAllDataScriptThunk(entries[i].name, entries[i].handle);
			break;
		case kEventMgrNameCallbackDeleteTrigger:
			triggerStoreDeleteEntry(entries[i].handle);
			break;
		}
	}
}

void EventMgrPlugin::nameTableClearItems(EventMgrNameTable &table) {
	for (uint32 i = 0; i < table.bucketCount; i++)
		table.buckets[i].clear();
}

uint32 EventMgrPlugin::nameTableCount(const EventMgrNameTable &table) const {
	uint32 total = 0;

	for (uint32 i = 0; i < table.bucketCount; i++)
		total += table.buckets[i].size();

	return total;
}

void EventMgrPlugin::deleteItemCallback(int32 handle) {
	itemDestruct(handle);
}

void EventMgrPlugin::saveItemCallback(int32 handle) {
	EventMgrItem *item = itemFromHandle(handle);
	if (!item)
		return;

	switch (item->type) {
	case kEventMgrItemInt1:
	case kEventMgrItemInt2:
		intItemWrite(item, _saveHandle);
		break;
	case kEventMgrItemString:
		stringItemWrite(item, _saveHandle);
		break;
	case kEventMgrItemBlock:
		blockItemWrite(item, _saveHandle);
		break;
	}
}

void EventMgrPlugin::enumAllDataScriptThunk(const Common::String &name, int32 handle) {
	if (!itemFromHandle(handle))
		return;

	_host->setString(_context->stringSlot, name.c_str());

	int32 arguments[2] = { _context->stringSlot, handle };
	_host->runMessage(_enumAllDataCallback, arguments, 2);
}

} // End of namespace Topgun
