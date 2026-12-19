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

int32 EventMgrPlugin::scriptDisplayWindow() {
	warning("EventMgrPlugin::scriptDisplayWindow(): the developer window is not ported");

	return 0;
}

int32 EventMgrPlugin::scriptDataInit(int32 slot) {
	_context->stringSlot = slot;

	return 1;
}

int32 EventMgrPlugin::scriptDataCreate(int32 nameRef, int32 type, int32 flags, int32 callback, int32 kind, int32 count, int32 init) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataCreate(): the name of the data is not valid");
		return 0;
	}

	const char *initText = nullptr;
	if (type == kEventMgrItemString)
		initText = _host->getString(init);

	return dataCreate(name, type, flags, callback, kind, (uint32)count, init, initText);
}

int32 EventMgrPlugin::dataCreate(const char *name, int32 type, int32 flags, int32 callback, int32 kind, uint32 count, int32 init, const char *initText) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataCreate(): the name of the data is empty");
		_context->lastError = kEventMgrErrorBadArgument;
		return 0;
	}

	int32 result = itemStoreCreate(name, type, flags, callback, kind, count, init, initText);

	if (result == 0) {
		if (_context->lastError == kEventMgrErrorExists)
			warning("EventMgrPlugin::dataCreate(): the data '%s' exists already", name);
		else
			warning("EventMgrPlugin::dataCreate(): the data '%s' cannot be created", name);

		_context->lastError = kEventMgrErrorCreate;
	}

	return result;
}

int32 EventMgrPlugin::scriptDataDelete(int32 handle) {
	if (!itemFromHandle(handle)) {
		warnHandle("scriptDataDelete", handle);
		return 2;
	}

	return dataDelete(handle);
}

int32 EventMgrPlugin::dataDelete(int32 handle) {
	_context->lastError = kEventMgrErrorNone;

	if (itemFromHandle(handle))
		return itemStoreDelete(handle);

	warnHandle("dataDelete", handle);
	_context->lastError = kEventMgrErrorNotFound;

	return 2;
}

int32 EventMgrPlugin::scriptDataDeleteByName(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataDeleteByName(): the name of the data is not valid");
		return 0;
	}

	if (dataDeleteByName(name) != 0) {
		_context->lastError = kEventMgrErrorNotFound;
		return 2;
	}

	return 0;
}

int32 EventMgrPlugin::dataDeleteByName(const char *name) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataDeleteByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorBadArgument;
		return 0;
	}

	int32 handle = itemStoreFind(name);
	if (handle != 0)
		return itemStoreDelete(handle);

	warning("EventMgrPlugin::dataDeleteByName(): the data '%s' does not exist", name);
	_context->lastError = kEventMgrErrorNotFound;

	return 0;
}

int32 EventMgrPlugin::scriptDataGet(int32 handle) {
	if (!itemFromHandle(handle)) {
		warnHandle("scriptDataGet", handle);
		return 0;
	}

	Common::String text;
	int32 value = dataGet(handle, text);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	EventMgrItem *item = itemFromHandle(handle);
	if (item && item->type == kEventMgrItemString)
		return stringResult(text);

	return value;
}

int32 EventMgrPlugin::dataGet(int32 handle, Common::String &text) {
	_context->lastError = kEventMgrErrorNone;

	if (!itemFromHandle(handle)) {
		warnHandle("dataGet", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	return itemStoreGet(handle, 0, text);
}

int32 EventMgrPlugin::scriptDataGetByName(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataGetByName(): the name of the data is not valid");
		return 0;
	}

	Common::String text;
	int32 value = dataGetByName(name, text);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	EventMgrItem *item = itemFromHandle(itemStoreFind(name));
	if (item && item->type == kEventMgrItemString)
		return stringResult(text);

	return value;
}

int32 EventMgrPlugin::dataGetByName(const char *name, Common::String &text) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataGetByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	int32 handle = itemStoreFind(name);
	if (handle != 0)
		return itemStoreGet(handle, 0, text);

	warning("EventMgrPlugin::dataGetByName(): the data '%s' does not exist", name);
	_context->lastError = kEventMgrErrorNotFound;

	return 0;
}

int32 EventMgrPlugin::scriptDataGetAt(int32 handle, int32 index) {
	if (!itemFromHandle(handle)) {
		warnHandle("scriptDataGetAt", handle);
		return 0;
	}

	Common::String text;
	int32 value = dataGetAt(handle, (uint32)index, text);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	EventMgrItem *item = itemFromHandle(handle);
	if (item && item->type == kEventMgrItemString)
		return stringResult(text);

	return value;
}

int32 EventMgrPlugin::dataGetAt(int32 handle, uint32 index, Common::String &text) {
	_context->lastError = kEventMgrErrorNone;

	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		warnHandle("dataGetAt", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	if (item->count > index)
		return itemStoreGet(handle, index, text);

	warning("EventMgrPlugin::dataGetAt(): the index %u is out of range", index);
	_context->lastError = kEventMgrErrorIndex;

	return 0;
}

int32 EventMgrPlugin::scriptDataGetAtByName(int32 nameRef, int32 index) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataGetAtByName(): the name of the data is not valid");
		return 0;
	}

	Common::String text;
	int32 value = dataGetAtByName(name, (uint32)index, text);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	EventMgrItem *item = itemFromHandle(itemStoreFind(name));
	if (item && item->type == kEventMgrItemString)
		return stringResult(text);

	return value;
}

int32 EventMgrPlugin::dataGetAtByName(const char *name, uint32 index, Common::String &text) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataGetAtByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	int32 handle = itemStoreFind(name);
	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		warning("EventMgrPlugin::dataGetAtByName(): the data '%s' does not exist", name);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	if (item->count > index)
		return itemStoreGet(handle, index, text);

	warning("EventMgrPlugin::dataGetAtByName(): the index %u is out of range", index);
	_context->lastError = kEventMgrErrorIndex;

	return 0;
}

int32 EventMgrPlugin::scriptDataSet(int32 handle, int32 valueRef) {
	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		warnHandle("scriptDataSet", handle);
		return 0;
	}

	int32 value = valueRef;
	const char *text = nullptr;

	if (item->type == kEventMgrItemString) {
		value = 0;
		text = _host->getString(valueRef);
	}

	Common::String previousText;
	int32 previous = dataSet(handle, value, text, previousText);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	item = itemFromHandle(handle);
	if (item && item->type == kEventMgrItemString)
		return stringResult(previousText);

	return previous;
}

int32 EventMgrPlugin::dataSet(int32 handle, int32 value, const char *text, Common::String &previousText) {
	_context->lastError = kEventMgrErrorNone;

	if (!itemFromHandle(handle)) {
		warnHandle("dataSet", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	int32 previous = itemStoreSet(handle, 0, value, text, previousText);

	if (_context->lastError == kEventMgrErrorInvalid)
		warning("EventMgrPlugin::dataSet(): the type of the data does not allow a value");

	return previous;
}

int32 EventMgrPlugin::scriptDataSetByName(int32 nameRef, int32 valueRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataSetByName(): the name of the data is not valid");
		return 0;
	}

	EventMgrItem *item = itemFromHandle(itemStoreFind(name));
	if (!item) {
		warning("EventMgrPlugin::scriptDataSetByName(): the data '%s' does not exist", name);
		return 0;
	}

	int32 value = valueRef;
	const char *text = nullptr;

	if (item->type == kEventMgrItemString) {
		value = 0;
		text = _host->getString(valueRef);
	}

	Common::String previousText;
	int32 previous = dataSetByName(name, value, text, previousText);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	item = itemFromHandle(itemStoreFind(name));
	if (item && item->type == kEventMgrItemString)
		return stringResult(previousText);

	return previous;
}

int32 EventMgrPlugin::dataSetByName(const char *name, int32 value, const char *text, Common::String &previousText) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataSetByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	int32 handle = itemStoreFind(name);
	if (handle == 0) {
		warning("EventMgrPlugin::dataSetByName(): the data '%s' does not exist", name);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	int32 previous = itemStoreSet(handle, 0, value, text, previousText);

	if (_context->lastError == kEventMgrErrorInvalid)
		warning("EventMgrPlugin::dataSetByName(): the type of the data '%s' does not allow a value", name);

	return previous;
}

int32 EventMgrPlugin::scriptDataSetAt(int32 handle, int32 index, int32 valueRef) {
	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		warnHandle("scriptDataSetAt", handle);
		return 0;
	}

	int32 value = valueRef;
	const char *text = nullptr;

	if (item->type == kEventMgrItemString) {
		value = 0;
		text = _host->getString(valueRef);
	}

	Common::String previousText;
	int32 previous = dataSetAt(handle, (uint32)index, value, text, previousText);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	item = itemFromHandle(handle);
	if (item && item->type == kEventMgrItemString)
		return stringResult(previousText);

	return previous;
}

int32 EventMgrPlugin::dataSetAt(int32 handle, uint32 index, int32 value, const char *text, Common::String &previousText) {
	_context->lastError = kEventMgrErrorNone;

	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		warnHandle("dataSetAt", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	if (item->count <= index) {
		warning("EventMgrPlugin::dataSetAt(): the index %u is out of range", index);
		_context->lastError = kEventMgrErrorIndex;
		return 0;
	}

	int32 previous = itemStoreSet(handle, index, value, text, previousText);

	if (_context->lastError == kEventMgrErrorInvalid)
		warning("EventMgrPlugin::dataSetAt(): the type of the data does not allow a value");

	return previous;
}

int32 EventMgrPlugin::scriptDataSetAtByName(int32 nameRef, int32 index, int32 valueRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataSetAtByName(): the name of the data is not valid");
		return 0;
	}

	EventMgrItem *item = itemFromHandle(itemStoreFind(name));
	int32 value = valueRef;
	const char *text = nullptr;

	if (item && item->type == kEventMgrItemString) {
		value = 0;
		text = _host->getString(valueRef);
	}

	Common::String previousText;
	int32 previous = dataSetAtByName(name, (uint32)index, value, text, previousText);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	item = itemFromHandle(itemStoreFind(name));
	if (item && item->type == kEventMgrItemString)
		return stringResult(previousText);

	return previous;
}

int32 EventMgrPlugin::dataSetAtByName(const char *name, uint32 index, int32 value, const char *text, Common::String &previousText) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataSetAtByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	int32 handle = itemStoreFind(name);
	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		warning("EventMgrPlugin::dataSetAtByName(): the data '%s' does not exist", name);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	if (item->count <= index) {
		warning("EventMgrPlugin::dataSetAtByName(): the index %u is out of range", index);
		_context->lastError = kEventMgrErrorIndex;
		return 0;
	}

	int32 previous = itemStoreSet(handle, index, value, text, previousText);

	if (_context->lastError == kEventMgrErrorInvalid)
		warning("EventMgrPlugin::dataSetAtByName(): the type of the data '%s' does not allow a value", name);

	return previous;
}

int32 EventMgrPlugin::scriptDataReset(int32 handle) {
	if (!itemFromHandle(handle)) {
		warnHandle("scriptDataReset", handle);
		return 2;
	}

	dataReset(handle);

	if (_context->lastError == kEventMgrErrorNotFound)
		return 2;

	return 0;
}

int32 EventMgrPlugin::dataReset(int32 handle) {
	_context->lastError = kEventMgrErrorNone;

	if (!itemFromHandle(handle)) {
		warnHandle("dataReset", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 2;
	}

	return itemStoreReset(handle);
}

int32 EventMgrPlugin::scriptDataResetByName(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataResetByName(): the name of the data is not valid");
		return 2;
	}

	int32 result = dataResetByName(name);

	if (_context->lastError != kEventMgrErrorNone)
		return 2;

	return result;
}

int32 EventMgrPlugin::dataResetByName(const char *name) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataResetByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	int32 handle = itemStoreFind(name);
	if (handle != 0)
		return itemStoreReset(handle);

	warning("EventMgrPlugin::dataResetByName(): the data '%s' does not exist", name);
	_context->lastError = kEventMgrErrorNotFound;

	return 2;
}

int32 EventMgrPlugin::scriptDataEnumItemList(int32 handle, int32 callback, int32 mode) {
	if (!itemFromHandle(handle)) {
		warnHandle("scriptDataEnumItemList", handle);
		return 2;
	}

	if ((uint32)mode > 2) {
		_context->lastError = kEventMgrErrorInvalid;
		warning("EventMgrPlugin::scriptDataEnumItemList(): the enumeration mode %d is not valid", mode);
		return 5;
	}

	return dataEnumItemList(handle, callback, (uint32)mode);
}

int32 EventMgrPlugin::dataEnumItemList(int32 handle, int32 callback, uint32 mode) {
	_context->lastError = kEventMgrErrorNone;

	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		warnHandle("dataEnumItemList", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 2;
	}

	if (callback == 0) {
		warning("EventMgrPlugin::dataEnumItemList(): the callback is not valid");
		_context->lastError = kEventMgrErrorNullArgument;
		return 7;
	}

	if (mode > 2) {
		_context->lastError = kEventMgrErrorInvalid;
		warning("EventMgrPlugin::dataEnumItemList(): the enumeration mode %u is not valid", mode);
		return 5;
	}

	if (mode == 2) {
		warning("EventMgrPlugin::dataEnumItemList(): a native callback cannot be called by a script");
		return 0;
	}

	if (mode == 1) {
		_enumItemListCallback = callback;

		switch (item->type) {
		case kEventMgrItemInt1:
		case kEventMgrItemInt2:
			intItemEnumerate(handle);
			break;
		case kEventMgrItemString:
			stringItemEnumerate(handle);
			break;
		}
	}

	return 0;
}

int32 EventMgrPlugin::scriptDataEnumItemListByName(int32 nameRef, int32 callback, int32 mode) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataEnumItemListByName(): the name of the data is not valid");
		_context->lastError = kEventMgrErrorNotFound;
		return 2;
	}

	if ((uint32)mode > 2) {
		_context->lastError = kEventMgrErrorInvalid;
		warning("EventMgrPlugin::scriptDataEnumItemListByName(): the enumeration mode %d is not valid", mode);
		return 5;
	}

	return dataEnumItemListByName(name, callback, (uint32)mode);
}

int32 EventMgrPlugin::dataEnumItemListByName(const char *name, int32 callback, uint32 mode) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataEnumItemListByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 2;
	}

	int32 handle = itemStoreFind(name);
	if (handle == 0) {
		warning("EventMgrPlugin::dataEnumItemListByName(): the data '%s' does not exist", name);
		_context->lastError = kEventMgrErrorNotFound;
		return 2;
	}

	return dataEnumItemList(handle, callback, mode);
}

int32 EventMgrPlugin::scriptDataInItemList(int32 handle, int32 value) {
	if (!itemFromHandle(handle)) {
		warnHandle("scriptDataInItemList", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	if (dataInItemList(handle, value) != 0)
		return 1;

	return 0;
}

int32 EventMgrPlugin::dataInItemList(int32 handle, int32 value) {
	_context->lastError = kEventMgrErrorNone;

	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		warnHandle("dataInItemList", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	return itemInList(item, value);
}

int32 EventMgrPlugin::scriptDataInItemListByName(int32 nameRef, int32 value) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataInItemListByName(): the name of the data is not valid");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	if (dataInItemListByName(name, value) != 0)
		return 1;

	return 0;
}

int32 EventMgrPlugin::dataInItemListByName(const char *name, int32 value) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataInItemListByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	EventMgrItem *item = itemFromHandle(itemStoreFind(name));
	if (!item) {
		warning("EventMgrPlugin::dataInItemListByName(): the data '%s' does not exist", name);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	return itemInList(item, value);
}

int32 EventMgrPlugin::itemInList(EventMgrItem *item, int32 value) {
	for (uint32 i = 0; i < item->count; i++) {
		switch (item->type) {
		case kEventMgrItemInt1:
		case kEventMgrItemInt2:
			if (intItemGetAt(item, i) == value)
				return 1;
			break;
		case kEventMgrItemString:
			if (stringItemGetAt(item, i) == nullptr && value == 0)
				return 1;
			break;
		case kEventMgrItemBlock:
			warning("EventMgrPlugin::itemInList(): the type of the data does not allow a search");
			_context->lastError = kEventMgrErrorInvalid;
			return 0;
		}
	}

	return 0;
}

int32 EventMgrPlugin::scriptDataValueChanged(int32 handle) {
	if (!itemFromHandle(handle)) {
		warnHandle("scriptDataValueChanged", handle);
		return 2;
	}

	dataValueChanged(handle);

	if (_context->lastError == kEventMgrErrorNotFound)
		return 2;

	return 0;
}

int32 EventMgrPlugin::dataValueChanged(int32 handle) {
	_context->lastError = kEventMgrErrorNone;

	if (!itemFromHandle(handle)) {
		warnHandle("dataValueChanged", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 2;
	}

	itemStoreValueChanged(handle);

	return 0;
}

int32 EventMgrPlugin::scriptDataValueChangedByName(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataValueChangedByName(): the name of the data is not valid");
		return 2;
	}

	int32 result = dataValueChangedByName(name);

	if (_context->lastError != kEventMgrErrorNone)
		return 2;

	return result;
}

int32 EventMgrPlugin::dataValueChangedByName(const char *name) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataValueChangedByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	int32 handle = itemStoreFind(name);
	if (handle == 0) {
		warning("EventMgrPlugin::dataValueChangedByName(): the data '%s' does not exist", name);
		_context->lastError = kEventMgrErrorNotFound;
		return 2;
	}

	itemStoreValueChanged(handle);

	return 0;
}

int32 EventMgrPlugin::scriptDataGetPtr(int32 handle) {
	if (!itemFromHandle(handle)) {
		warnHandle("scriptDataGetPtr", handle);
		return 0;
	}

	int32 result = dataGetPtr(handle);

	if (_context->lastError == kEventMgrErrorNotFound)
		return 0;

	return result;
}

int32 EventMgrPlugin::dataGetPtr(int32 handle) {
	_context->lastError = kEventMgrErrorNone;

	if (!itemFromHandle(handle)) {
		warnHandle("dataGetPtr", handle);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	warning("EventMgrPlugin::dataGetPtr(): the address of the values cannot be given to a script");

	return 0;
}

int32 EventMgrPlugin::scriptDataGetPtrByName(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptDataGetPtrByName(): the name of the data is not valid");
		return 0;
	}

	int32 result = dataGetPtrByName(name);

	if (_context->lastError != kEventMgrErrorNone)
		return 0;

	return result;
}

int32 EventMgrPlugin::dataGetPtrByName(const char *name) {
	_context->lastError = kEventMgrErrorNone;

	if (name[0] == 0) {
		warning("EventMgrPlugin::dataGetPtrByName(): the name of the data is empty");
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	if (itemStoreFind(name) == 0) {
		warning("EventMgrPlugin::dataGetPtrByName(): the data '%s' does not exist", name);
		_context->lastError = kEventMgrErrorNotFound;
		return 0;
	}

	warning("EventMgrPlugin::dataGetPtrByName(): the address of the values cannot be given to a script");

	return 0;
}

int32 EventMgrPlugin::scriptDataSaveFile(int32 pathRef) {
	const char *path = _host->getString(pathRef);
	if (!path) {
		warning("EventMgrPlugin::scriptDataSaveFile(): the name of the file is not valid");
		return 2;
	}

	if (dataSaveFile(path) != 0)
		return 6;

	return 0;
}

int32 EventMgrPlugin::dataSaveFile(const char *path) {
	_context->lastError = kEventMgrErrorNone;

	uint32 file = _host->mmioOpen(path, kMmioCreate | kMmioWrite);
	if (file == 0) {
		warning("EventMgrPlugin::dataSaveFile(): cannot create the file '%s'", path);
		_context->lastError = kEventMgrErrorOpen;
		return 6;
	}

	itemStoreSave(file);
	_host->mmioClose(file);

	return 0;
}

int32 EventMgrPlugin::scriptDataRestoreFile(int32 pathRef) {
	const char *path = _host->getString(pathRef);
	if (!path) {
		warning("EventMgrPlugin::scriptDataRestoreFile(): the name of the file is not valid");
		return 2;
	}

	if (dataRestoreFile(path) != 0)
		return 6;

	return 0;
}

int32 EventMgrPlugin::dataRestoreFile(const char *path) {
	_context->lastError = kEventMgrErrorNone;

	uint32 file = _host->mmioOpen(path, kMmioRead);
	if (file == 0) {
		warning("EventMgrPlugin::dataRestoreFile(): cannot open the file '%s'", path);
		_context->lastError = kEventMgrErrorOpen;
		return 6;
	}

	itemStoreClear();
	itemStoreRestore(file);
	_host->mmioClose(file);

	return 0;
}

int32 EventMgrPlugin::scriptDataEnumAllData(int32 callback, int32 mode) {
	if (mode == 2) {
		dataEnumAllData(callback);
		return 0;
	}

	if (mode == 1) {
		_enumAllDataCallback = callback;
		itemStoreForEach(kEventMgrNameCallbackEnumAllData);
		return 0;
	}

	warning("EventMgrPlugin::scriptDataEnumAllData(): the enumeration mode %d is not valid", mode);

	return 5;
}

int32 EventMgrPlugin::dataEnumAllData(int32 callback) {
	warning("EventMgrPlugin::dataEnumAllData(): the native callback %d cannot be called by a script", callback);

	return 0;
}

int32 EventMgrPlugin::scriptDataSetNotifyHook(int32 hook, int32 kind) {
	int32 result = dataSetNotifyHook(hook, (uint32)kind);

	if (_context->lastError == kEventMgrErrorInvalid)
		return 0;

	return result;
}

int32 EventMgrPlugin::scriptDataGetLastError() {
	return dataGetLastError();
}

int32 EventMgrPlugin::dataGetLastError() {
	return _context->lastError;
}

int32 EventMgrPlugin::scriptDataCleanUp() {
	return dataCleanUp();
}

int32 EventMgrPlugin::dataCleanUp() {
	return itemStoreClear();
}

int32 EventMgrPlugin::stringResult(const Common::String &text) {
	_host->setString(_context->stringSlot, text.c_str());

	return _context->stringSlot;
}

void EventMgrPlugin::warnHandle(const char *caller, int32 handle) const {
	warning("EventMgrPlugin::%s(): the data handle %d is not valid", caller, handle);
}

} // End of namespace Topgun
