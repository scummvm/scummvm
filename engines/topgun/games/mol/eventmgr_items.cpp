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

#include "common/endian.h"
#include "common/textconsole.h"

#include "topgun/games/mol/eventmgr.h"

namespace Topgun {

int32 EventMgrPlugin::itemStoreCreate(const char *name, int32 type, int32 flags, int32 callback, int32 kind, uint32 count, int32 init, const char *initText) {
	_context->lastError = kEventMgrErrorNone;

	int32 handle = itemStoreFind(name);
	if (handle != 0) {
		if ((flags & kEventMgrCreateFlagUnique) == 0) {
			itemSetCallback(itemFromHandle(handle), callback, kind);
			return handle;
		}

		_context->lastError = kEventMgrErrorExists;
		return 0;
	}

	if (count > kEventMgrMaxItemSize) {
		warning("EventMgrPlugin::itemStoreCreate(): the size %u of the data '%s' is too large", count, name);
		return 0;
	}

	EventMgrItem *item = nullptr;

	switch (type) {
	case kEventMgrItemInt1:
	case kEventMgrItemInt2:
		item = intItemConstructNamed(type, name, callback, kind, count, init);
		handle = item->handle;
		break;
	case kEventMgrItemString:
		item = stringItemConstructNamed(name, callback, kind, count);
		handle = item->handle;

		if (!initText) {
			warning("EventMgrPlugin::itemStoreCreate(): the initial string of the data '%s' is not valid", name);
			break;
		}

		for (uint32 i = 0; i < count; i++) {
			item = itemFromHandle(handle);
			if (!item) {
				warning("EventMgrPlugin::itemStoreCreate(): the data '%s' was deleted during a script", name);
				return 0;
			}

			Common::String previousText;
			stringItemSetAt(item, initText, i, previousText);
		}

		break;
	case kEventMgrItemBlock:
		item = blockItemConstructNamed(name, callback, kind, count, (byte)init);
		handle = item->handle;
		break;
	}

	if (!item)
		return 0;

	nameTableInsert(_context->itemNames, name, handle);

	return handle;
}

int32 EventMgrPlugin::itemStoreDelete(int32 handle) {
	_context->lastError = kEventMgrErrorNone;

	EventMgrItem *item = itemFromHandle(handle);
	if (!item)
		return 2;

	if (nameTableFind(_context->itemNames, item->name.c_str()) == 0)
		return 2;

	nameTableRemove(_context->itemNames, item->name.c_str());
	itemDestruct(handle);

	return 0;
}

int32 EventMgrPlugin::itemStoreFind(const char *name) {
	_context->lastError = kEventMgrErrorNone;

	return nameTableFind(_context->itemNames, name);
}

int32 EventMgrPlugin::itemStoreGet(int32 handle, uint32 index, Common::String &text) {
	_context->lastError = kEventMgrErrorNone;

	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		_context->lastError = kEventMgrErrorNullArgument;
		return 0;
	}

	if (item->type != kEventMgrItemBlock && item->count <= index) {
		warning("EventMgrPlugin::itemStoreGet(): the index %u of the data '%s' is out of range", index, item->name.c_str());
		_context->lastError = kEventMgrErrorIndex;
		return 0;
	}

	switch (item->type) {
	case kEventMgrItemInt1:
	case kEventMgrItemInt2:
		return intItemGetAt(item, index);
	case kEventMgrItemString: {
		const char *value = stringItemGetAt(item, index);
		text = value ? value : "";
		return 0;
	}
	case kEventMgrItemBlock:
		warning("EventMgrPlugin::itemStoreGet(): the address of the bytes of the data '%s' cannot be given to a script", item->name.c_str());
		return 0;
	}

	return 0;
}

int32 EventMgrPlugin::itemStoreSet(int32 handle, uint32 index, int32 value, const char *text, Common::String &previousText) {
	_context->lastError = kEventMgrErrorNone;

	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		_context->lastError = kEventMgrErrorNullArgument;
		return 0;
	}

	int32 previous = 0;

	switch (item->type) {
	case kEventMgrItemInt1:
	case kEventMgrItemInt2:
		if (item->count <= index) {
			warning("EventMgrPlugin::itemStoreSet(): the index %u of the data '%s' is out of range", index, item->name.c_str());
			_context->lastError = kEventMgrErrorIndex;
			return 0;
		}

		previous = intItemSetAt(item, value, index);
		break;
	case kEventMgrItemString:
		if (item->count <= index) {
			warning("EventMgrPlugin::itemStoreSet(): the index %u of the data '%s' is out of range", index, item->name.c_str());
			_context->lastError = kEventMgrErrorIndex;
			return 0;
		}

		if (!stringItemSetAt(item, text, index, previousText)) {
			_context->lastError = kEventMgrErrorBadArgument;
			return 0;
		}

		break;
	case kEventMgrItemBlock:
		_context->lastError = kEventMgrErrorInvalid;
		return 0;
	}

	if (!itemFromHandle(handle)) {
		warning("EventMgrPlugin::itemStoreSet(): the data was deleted during a script");
		return previous;
	}

	itemStoreNotifyHook(handle, value);

	return previous;
}

int32 EventMgrPlugin::itemStoreReset(int32 handle) {
	_context->lastError = kEventMgrErrorNone;

	EventMgrItem *item = itemFromHandle(handle);
	if (!item) {
		_context->lastError = kEventMgrErrorNullArgument;
		return 7;
	}

	switch (item->type) {
	case kEventMgrItemInt1:
	case kEventMgrItemInt2:
		intItemReset(item);
		break;
	case kEventMgrItemString:
		stringItemReset(item);
		break;
	case kEventMgrItemBlock:
		blockItemReset(item);
		break;
	}

	item = itemFromHandle(handle);
	if (!item) {
		warning("EventMgrPlugin::itemStoreReset(): the data was deleted during a script");
		return 0;
	}

	itemStoreNotifyHook(handle, itemFirstValue(item));

	return 0;
}

void EventMgrPlugin::itemStoreValueChanged(int32 handle) {
	int32 value = 0;

	EventMgrItem *item = itemFromHandle(handle);
	if (item)
		value = itemFirstValue(item);

	itemStoreNotifyHook(handle, value);
}

int32 EventMgrPlugin::itemFirstValue(EventMgrItem *item) {
	switch (item->type) {
	case kEventMgrItemInt1:
	case kEventMgrItemInt2:
		return intItemGetAt(item, 0);
	}

	return 0;
}

void EventMgrPlugin::itemStoreNotifyHook(int32 handle, int32 value) {
	if (handle == 0)
		return;

	if (_context->hookKind == kEventMgrHookNative) {
		if (_context->hookTarget == kEventMgrNativeTriggerDataNotify)
			triggerDataNotify(handle, value);
		else
			warning("EventMgrPlugin::itemStoreNotifyHook(): a native function cannot be called by a script");
	} else if (_context->hookKind == kEventMgrHookScript) {
		int32 arguments[2] = { handle, value };
		_host->runMessage(_context->hookTarget, arguments, 2);
	}
}

void EventMgrPlugin::itemStoreForEach(int32 callback) {
	nameTableForEach(_context->itemNames, callback);
}

int32 EventMgrPlugin::itemStoreClear() {
	_context->lastError = kEventMgrErrorNone;

	nameTableForEach(_context->itemNames, kEventMgrNameCallbackDeleteItem);
	nameTableClearItems(_context->itemNames);

	return 0;
}

uint32 EventMgrPlugin::itemStoreSave(uint32 file) {
	_context->lastError = kEventMgrErrorNone;
	_saveHandle = file;

	fileWriteDword(file, nameTableCount(_context->itemNames));
	nameTableForEach(_context->itemNames, kEventMgrNameCallbackSaveItem);

	return 0;
}

uint32 EventMgrPlugin::itemStoreRestore(uint32 file) {
	_context->lastError = kEventMgrErrorNone;
	_saveHandle = file;

	uint32 itemCount = 0;
	uint32 bytes = fileReadDword(file, itemCount);
	if (bytes == 0)
		return 1;

	uint32 restored = 0;

	while (restored < itemCount) {
		uint32 type = 0;
		bytes = fileReadDword(file, type);
		if (bytes == 0)
			break;

		EventMgrItem *item = nullptr;

		switch (type) {
		case kEventMgrItemInt1:
		case kEventMgrItemInt2:
			item = intItemConstructDefault();
			break;
		case kEventMgrItemString:
			item = stringItemConstructDefault();
			break;
		case kEventMgrItemBlock:
			item = blockItemConstructDefault();
			break;
		default:
			warning("EventMgrPlugin::itemStoreRestore(): the type %u of the data is not valid", type);
			break;
		}

		if (!item)
			return 1;

		int32 handle = item->handle;

		_fileIo.fileIoSeek(file, -4, 1);

		switch (type) {
		case kEventMgrItemInt1:
		case kEventMgrItemInt2:
			bytes = intItemRead(item, file);
			break;
		case kEventMgrItemString:
			bytes = stringItemRead(item, file);
			break;
		case kEventMgrItemBlock:
			bytes = blockItemRead(item, file);
			break;
		}

		if (bytes != 0) {
			itemDestruct(handle);
			return 1;
		}

		restored++;

		if (item->name.empty()) {
			warning("EventMgrPlugin::itemStoreRestore(): the data has no name");
			itemDestruct(handle);
			return 1;
		}

		nameTableInsert(_context->itemNames, item->name.c_str(), handle);
	}

	return bytes == 0 ? 1 : 0;
}

EventMgrItem *EventMgrPlugin::itemFromHandle(int32 handle) const {
	EventMgrItem *item = nullptr;

	_context->items.tryGetVal(handle, item);

	return item;
}

EventMgrItem *EventMgrPlugin::itemCreateObject() {
	EventMgrItem *item = new EventMgrItem();
	item->handle = _nextHandle++;

	_context->items[item->handle] = item;

	return item;
}

EventMgrItem *EventMgrPlugin::itemConstructDefault() {
	return itemCreateObject();
}

EventMgrItem *EventMgrPlugin::itemConstructNamed(const char *name, int32 callback, int32 kind) {
	EventMgrItem *item = itemCreateObject();

	item->name = name;
	item->callback = callback;
	item->callbackKind = kind;

	return item;
}

EventMgrItem *EventMgrPlugin::intItemConstructDefault() {
	EventMgrItem *item = itemConstructDefault();

	item->values.resize(1, 0);
	item->defaultValue = 0;
	item->count = 1;
	item->type = kEventMgrItemInt1;

	return item;
}

EventMgrItem *EventMgrPlugin::intItemConstructNamed(int32 type, const char *name, int32 callback, int32 kind, uint32 count, int32 init) {
	EventMgrItem *item = itemConstructNamed(name, callback, kind);

	item->values.resize(count, init);
	item->count = count;
	item->type = type;
	item->defaultValue = init;

	return item;
}

EventMgrItem *EventMgrPlugin::stringItemConstructDefault() {
	EventMgrItem *item = itemConstructDefault();

	item->strings.resize(1);
	item->count = 1;
	item->type = kEventMgrItemString;

	return item;
}

EventMgrItem *EventMgrPlugin::stringItemConstructNamed(const char *name, int32 callback, int32 kind, uint32 count) {
	EventMgrItem *item = itemConstructNamed(name, callback, kind);

	item->strings.resize(count);
	item->count = count;
	item->type = kEventMgrItemString;

	return item;
}

EventMgrItem *EventMgrPlugin::blockItemConstructDefault() {
	EventMgrItem *item = itemConstructDefault();

	item->fill = 0;
	item->count = 0;
	item->type = kEventMgrItemBlock;

	return item;
}

EventMgrItem *EventMgrPlugin::blockItemConstructNamed(const char *name, int32 callback, int32 kind, uint32 size, byte fill) {
	EventMgrItem *item = itemConstructNamed(name, callback, kind);

	item->bytes.resize(size, fill);
	item->count = size;
	item->fill = fill;
	item->type = kEventMgrItemBlock;

	return item;
}

void EventMgrPlugin::itemDestruct(int32 handle) {
	EventMgrItem *item = itemFromHandle(handle);
	if (!item)
		return;

	_context->items.erase(handle);
	delete item;
}

void EventMgrPlugin::itemSetCallback(EventMgrItem *item, int32 callback, int32 kind) {
	item->callback = callback;
	item->callbackKind = kind;
}

void EventMgrPlugin::itemNotifyCallback(EventMgrItem *item, int32 code, int32 value) {
	int32 callback = item->callback;
	if (callback == 0)
		return;

	if (item->callbackKind == kEventMgrHookScript) {
		int32 arguments[3] = { item->handle, code, value };
		_host->runMessage(callback, arguments, 3);
	} else if (item->callbackKind == kEventMgrHookNative) {
		warning("EventMgrPlugin::itemNotifyCallback(): a native function cannot be called by a script");
	}
}

void EventMgrPlugin::enumItemListScriptThunk(int32 value, uint32 index) {
	int32 arguments[2] = { value, (int32)index };

	_host->runMessage(_enumItemListCallback, arguments, 2);
}

void EventMgrPlugin::intItemEnumerate(int32 handle) {
	EventMgrItem *item = itemFromHandle(handle);
	if (!item)
		return;

	uint32 i = 0;
	uint32 count = item->values.size();

	while (count > i) {
		int32 value = item->values[i];
		uint32 index = i;
		i++;

		enumItemListScriptThunk(value, index);

		item = itemFromHandle(handle);
		if (!item)
			return;

		count = item->values.size();
	}
}

int32 EventMgrPlugin::intItemGetAt(const EventMgrItem *item, uint32 index) const {
	if (index >= item->values.size()) {
		warning("EventMgrPlugin::intItemGetAt(): the index %u of the data '%s' is out of range", index, item->name.c_str());
		return 0;
	}

	return item->values[index];
}

int32 EventMgrPlugin::intItemSetAt(EventMgrItem *item, int32 value, uint32 index) {
	int32 previous = item->values[index];

	item->values[index] = value;
	itemNotifyCallback(item, kEventMgrNotifyValueChanged, value);

	return previous;
}

void EventMgrPlugin::intItemReset(EventMgrItem *item) {
	int32 defaultValue = item->defaultValue;

	for (uint32 i = 0; i < item->values.size(); i++)
		item->values[i] = defaultValue;

	itemNotifyCallback(item, kEventMgrNotifyValueChanged, defaultValue);
}

uint32 EventMgrPlugin::intItemRead(EventMgrItem *item, uint32 file) {
	uint32 value = 0;

	fileReadDword(file, value);
	item->type = (int32)value;

	fileReadName(item, file);

	fileReadDword(file, value);
	item->defaultValue = (int32)value;

	fileReadDword(file, value);
	item->count = value;

	item->values.clear();

	if (item->count > fileBytesLeft(file) / 4) {
		warning("EventMgrPlugin::intItemRead(): the data '%s' is longer than the file", item->name.c_str());
		return 1;
	}

	item->values.resize(item->count, 0);

	return _fileIo.fileIoGet(file, 4, item->values.data(), item->count) != item->count ? 1 : 0;
}

void EventMgrPlugin::intItemWrite(const EventMgrItem *item, uint32 file) {
	fileWriteDword(file, (uint32)item->type);
	fileWriteName(item, file);
	fileWriteDword(file, (uint32)item->defaultValue);

	uint32 count = item->values.size();

	fileWriteDword(file, count);
	_fileIo.fileIoPut(file, 4, item->values.data(), count);
}

void EventMgrPlugin::stringItemEnumerate(int32 handle) {
	EventMgrItem *item = itemFromHandle(handle);
	if (!item)
		return;

	warning("EventMgrPlugin::stringItemEnumerate(): the strings of the data '%s' cannot be given to a script", item->name.c_str());
}

const char *EventMgrPlugin::stringItemGetAt(const EventMgrItem *item, uint32 index) const {
	if (index >= item->strings.size()) {
		warning("EventMgrPlugin::stringItemGetAt(): the index %u of the data '%s' is out of range", index, item->name.c_str());
		return nullptr;
	}

	if (!item->strings[index].present)
		return nullptr;

	return item->strings[index].text.c_str();
}

bool EventMgrPlugin::stringItemSetAt(EventMgrItem *item, const char *text, uint32 index, Common::String &previousText) {
	if (!text) {
		warning("EventMgrPlugin::stringItemSetAt(): the string for the data '%s' is not valid", item->name.c_str());
		return false;
	}

	if (index >= item->strings.size()) {
		warning("EventMgrPlugin::stringItemSetAt(): the index %u of the data '%s' is out of range", index, item->name.c_str());
		return false;
	}

	EventMgrString &element = item->strings[index];

	previousText = element.text;
	element.text = text;
	element.present = true;

	itemNotifyCallback(item, kEventMgrNotifyValueChanged, 0);

	return true;
}

void EventMgrPlugin::stringItemReset(EventMgrItem *item) {
	for (uint32 i = 0; i < item->strings.size(); i++) {
		item->strings[i].present = false;
		item->strings[i].text.clear();
	}

	itemNotifyCallback(item, kEventMgrNotifyValueChanged, 0);
}

uint32 EventMgrPlugin::stringItemRead(EventMgrItem *item, uint32 file) {
	uint32 value = 0;

	fileReadDword(file, value);
	item->type = (int32)value;

	fileReadName(item, file);

	fileReadDword(file, value);
	item->count = value;

	item->strings.clear();

	if (item->count > fileBytesLeft(file) / 4) {
		warning("EventMgrPlugin::stringItemRead(): the data '%s' is longer than the file", item->name.c_str());
		return 1;
	}

	item->strings.resize(item->count);

	for (uint32 i = 0; i < item->count; i++) {
		uint32 length = 0;

		if (fileReadDword(file, length) == 0)
			return 1;

		if (length != 0) {
			char buffer[kMolFileIoStringTransferLimit + 1] = {};

			if (_fileIo.fileIoRead(file, buffer, length) == 0)
				return 1;

			Common::String previousText;
			stringItemSetAt(item, buffer, i, previousText);
		}
	}

	return 0;
}

void EventMgrPlugin::stringItemWrite(const EventMgrItem *item, uint32 file) {
	fileWriteDword(file, (uint32)item->type);
	fileWriteName(item, file);

	uint32 count = item->strings.size();

	fileWriteDword(file, count);

	for (uint32 i = 0; i < count; i++) {
		uint32 length = 0;
		const char *text = nullptr;

		if (item->strings[i].present) {
			text = item->strings[i].text.c_str();
			length = item->strings[i].text.size();
		}

		fileWriteDword(file, length);

		if (length != 0)
			_fileIo.fileIoWrite(file, text, length);
	}
}

void EventMgrPlugin::blockItemReset(EventMgrItem *item) {
	byte fill = item->fill;

	for (uint32 i = 0; i < item->bytes.size(); i++)
		item->bytes[i] = fill;

	itemNotifyCallback(item, kEventMgrNotifyValueChanged, fill);
}

uint32 EventMgrPlugin::blockItemRead(EventMgrItem *item, uint32 file) {
	uint32 value = 0;

	fileReadDword(file, value);
	item->type = (int32)value;

	fileReadName(item, file);

	_fileIo.fileIoReadBytes(file, &item->fill, 1);

	fileReadDword(file, value);
	item->count = value;

	item->bytes.clear();

	if (item->count > fileBytesLeft(file)) {
		warning("EventMgrPlugin::blockItemRead(): the data '%s' is longer than the file", item->name.c_str());
		return 1;
	}

	item->bytes.resize(item->count, 0);

	return (uint32)_fileIo.fileIoReadBytes(file, item->bytes.data(), item->count) != item->count ? 1 : 0;
}

void EventMgrPlugin::blockItemWrite(const EventMgrItem *item, uint32 file) {
	fileWriteDword(file, (uint32)item->type);
	fileWriteName(item, file);

	_fileIo.fileIoWriteBytes(file, &item->fill, 1);

	fileWriteDword(file, item->count);
	_fileIo.fileIoWriteBytes(file, item->bytes.data(), item->count);
}

uint32 EventMgrPlugin::fileReadDword(uint32 file, uint32 &value) {
	byte buffer[4] = {};

	int32 bytes = _fileIo.fileIoReadBytes(file, buffer, 4);

	value = READ_LE_UINT32(buffer);

	return (uint32)bytes;
}

void EventMgrPlugin::fileWriteDword(uint32 file, uint32 value) {
	byte buffer[4];

	WRITE_LE_UINT32(buffer, value);

	_fileIo.fileIoWriteBytes(file, buffer, 4);
}

uint32 EventMgrPlugin::fileBytesLeft(uint32 file) {
	int32 position = _fileIo.fileIoSeek(file, 0, 1);
	int32 length = _fileIo.fileIoLength(file);

	if (position < 0 || length < position)
		return 0;

	return (uint32)(length - position);
}

void EventMgrPlugin::fileReadName(EventMgrItem *item, uint32 file) {
	uint32 length = 0;

	fileReadDword(file, length);

	if (length != 0) {
		char buffer[kMolFileIoStringTransferLimit + 1] = {};

		_fileIo.fileIoRead(file, buffer, length);
		item->name = buffer;
	}
}

void EventMgrPlugin::fileWriteName(const EventMgrItem *item, uint32 file) {
	uint32 length = item->name.size();

	fileWriteDword(file, length);

	if (length != 0)
		_fileIo.fileIoWrite(file, item->name.c_str(), length);
}

} // End of namespace Topgun
