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

int32 EventMgrPlugin::scriptTriggerCreate(int32 nameRef, int32 flags, int32 callback, int32 kind) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptTriggerCreate(): the name of the trigger is not valid");
		return 0;
	}

	if (triggerStoreFind(name) != 0) {
		warning("EventMgrPlugin::scriptTriggerCreate(): the trigger '%s' exists already", name);
		return 0;
	}

	int32 handle = triggerStoreCreate(name, callback, kind);

	if ((flags & 1) != 0)
		triggerSetOneShot(triggerFromHandle(handle), 1);

	return handle;
}

int32 EventMgrPlugin::scriptTriggerSetTrigger(int32 trigger, int32 item, int32 value, int32 op) {
	return triggerStoreSetTrigger(trigger, item, value, op);
}

int32 EventMgrPlugin::scriptTriggerSetTriggerByName(int32 triggerRef, int32 itemRef, int32 value, int32 op) {
	const char *triggerName = _host->getString(triggerRef);
	const char *itemName = _host->getString(itemRef);

	if (!triggerName || !itemName) {
		warning("EventMgrPlugin::scriptTriggerSetTriggerByName(): a name is not valid");
		return 2;
	}

	int32 item = itemStoreFind(itemName);
	if (item == 0) {
		warning("EventMgrPlugin::scriptTriggerSetTriggerByName(): the data '%s' does not exist", itemName);
		return 2;
	}

	if (triggerStoreFind(triggerName) == 0) {
		warning("EventMgrPlugin::scriptTriggerSetTriggerByName(): the trigger '%s' does not exist", triggerName);
		return 2;
	}

	return triggerStoreSetTriggerByName(triggerName, item, value, op);
}

int32 EventMgrPlugin::scriptTriggerDelete(int32 trigger) {
	if (!triggerFromHandle(trigger)) {
		warning("EventMgrPlugin::scriptTriggerDelete(): the trigger handle %d is not valid", trigger);
		return 0;
	}

	triggerStoreDelete(trigger);

	return 0;
}

int32 EventMgrPlugin::scriptTriggerDeleteByName(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptTriggerDeleteByName(): the name of the trigger is not valid");
		return 0;
	}

	int32 trigger = triggerStoreFind(name);
	if (trigger == 0) {
		warning("EventMgrPlugin::scriptTriggerDeleteByName(): the trigger '%s' does not exist", name);
		return 0;
	}

	triggerStoreDelete(trigger);

	return 0;
}

int32 EventMgrPlugin::scriptTriggerGetCount(int32 trigger) {
	EventMgrTrigger *target = triggerFromHandle(trigger);
	if (!target) {
		warning("EventMgrPlugin::scriptTriggerGetCount(): the trigger handle %d is not valid", trigger);
		return 0;
	}

	return target->count;
}

int32 EventMgrPlugin::scriptTriggerGetCountByName(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptTriggerGetCountByName(): the name of the trigger is not valid");
		return 0;
	}

	EventMgrTrigger *target = triggerFromHandle(triggerStoreFind(name));
	if (!target) {
		warning("EventMgrPlugin::scriptTriggerGetCountByName(): the trigger '%s' does not exist", name);
		return 0;
	}

	return target->count;
}

int32 EventMgrPlugin::scriptTriggerResetCount(int32 trigger) {
	EventMgrTrigger *target = triggerFromHandle(trigger);
	if (!target) {
		warning("EventMgrPlugin::scriptTriggerResetCount(): the trigger handle %d is not valid", trigger);
		return 0;
	}

	triggerResetCountMethod(target);

	return 0;
}

int32 EventMgrPlugin::scriptTriggerResetCountByName(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptTriggerResetCountByName(): the name of the trigger is not valid");
		return 0;
	}

	EventMgrTrigger *target = triggerFromHandle(triggerStoreFind(name));
	if (!target) {
		warning("EventMgrPlugin::scriptTriggerResetCountByName(): the trigger '%s' does not exist", name);
		return 0;
	}

	triggerResetCountMethod(target);

	return 0;
}

int32 EventMgrPlugin::scriptTriggerGetHandle(int32 nameRef) {
	const char *name = _host->getString(nameRef);
	if (!name) {
		warning("EventMgrPlugin::scriptTriggerGetHandle(): the name of the trigger is not valid");
		return 0;
	}

	return triggerStoreFind(name);
}

int32 EventMgrPlugin::scriptTriggerGetName(int32 trigger) {
	EventMgrTrigger *target = triggerFromHandle(trigger);
	if (!target) {
		warning("EventMgrPlugin::scriptTriggerGetName(): the trigger handle %d is not valid", trigger);
		return 0;
	}

	return stringResult(target->name);
}

int32 EventMgrPlugin::scriptTriggerCleanUp() {
	triggerStoreClear();

	return 0;
}

EventMgrTrigger *EventMgrPlugin::triggerFromHandle(int32 handle) const {
	EventMgrTrigger *trigger = nullptr;

	_context->triggers.tryGetVal(handle, trigger);

	return trigger;
}

EventMgrTrigger *EventMgrPlugin::triggerConstruct(const char *name, int32 callback, int32 kind) {
	EventMgrTrigger *trigger = new EventMgrTrigger();

	trigger->handle = _nextHandle++;
	trigger->name = name;
	trigger->count = 0;
	trigger->callback = callback;
	trigger->kind = kind;

	_context->triggers[trigger->handle] = trigger;

	return trigger;
}

void EventMgrPlugin::triggerDestruct(int32 handle) {
	EventMgrTrigger *trigger = triggerFromHandle(handle);
	if (!trigger)
		return;

	_context->triggers.erase(handle);
	delete trigger;
}

void EventMgrPlugin::triggerAddCondition(EventMgrTrigger *trigger, int32 item, int32 value, const char *text, int32 op) {
	EventMgrCondition condition;

	condition.item = item;
	condition.op = op;

	EventMgrItem *data = itemFromHandle(item);
	if (data && data->type == kEventMgrItemString) {
		if (text)
			condition.text = text;
		else
			warning("EventMgrPlugin::triggerAddCondition(): the string of the condition on the data '%s' is not valid", data->name.c_str());
	} else {
		condition.value = value;
	}

	trigger->conditions.push_back(condition);
}

int32 EventMgrPlugin::triggerSetConditionValue(EventMgrTrigger *trigger, int32 item, int32 value) {
	for (uint32 i = 0; i < trigger->conditions.size(); i++) {
		if (trigger->conditions[i].item == item) {
			trigger->conditions[i].value = value;
			return 0;
		}
	}

	return 2;
}

bool EventMgrPlugin::triggerCompare(int32 item, int32 value, const char *text, int32 op) {
	EventMgrItem *data = itemFromHandle(item);
	if (!data) {
		warning("EventMgrPlugin::triggerCompare(): the data handle %d of a condition is not valid", item);
		return false;
	}

	switch (data->type) {
	case kEventMgrItemInt1:
	case kEventMgrItemInt2: {
		int32 first = itemFirstValue(data);

		switch (op) {
		case 0:
			return first == value;
		case 1:
			return first > value;
		case 2:
			return first < value;
		case 3:
			return first >= value;
		case 4:
			return first <= value;
		case 5:
			return first != value;
		}

		return false;
	}
	case kEventMgrItemString: {
		const char *first = stringItemGetAt(data, 0);
		Common::String current = first ? first : "";
		int difference = current.compareTo(text);

		switch (op) {
		case 0:
			return difference == 0;
		case 1:
			return difference > 0;
		case 2:
			return difference < 0;
		case 3:
			return difference >= 0;
		case 4:
			return difference <= 0;
		case 5:
			return difference != 0;
		}

		return false;
	}
	}

	return false;
}

int32 EventMgrPlugin::triggerEvaluate(int32 handle) {
	EventMgrTrigger *trigger = triggerFromHandle(handle);
	if (!trigger)
		return 0;

	for (uint32 i = 0; i < trigger->conditions.size(); i++) {
		const EventMgrCondition &condition = trigger->conditions[i];

		if (!triggerCompare(condition.item, condition.value, condition.text.c_str(), condition.op))
			return kEventMgrTriggerNotMet;
	}

	trigger->count++;

	triggerFire(handle);

	trigger = triggerFromHandle(handle);
	if (!trigger) {
		warning("EventMgrPlugin::triggerEvaluate(): the trigger was deleted during a script");
		return 0;
	}

	return trigger->oneShot == 0 ? 0 : kEventMgrTriggerOneShot;
}

void EventMgrPlugin::triggerFire(int32 handle) {
	EventMgrTrigger *trigger = triggerFromHandle(handle);
	if (!trigger)
		return;

	if (trigger->kind == kEventMgrHookNative) {
		warning("EventMgrPlugin::triggerFire(): a native function cannot be called by a script");
	} else if (trigger->kind == kEventMgrHookScript) {
		int32 arguments[2] = { handle, trigger->count };

		_host->runMessage(trigger->callback, arguments, 2);
	}
}

void EventMgrPlugin::triggerSetOneShot(EventMgrTrigger *trigger, int32 oneShot) {
	trigger->oneShot = oneShot;
}

void EventMgrPlugin::triggerResetCountMethod(EventMgrTrigger *trigger) {
	trigger->count = 0;
}

int32 EventMgrPlugin::triggerStoreCreate(const char *name, int32 callback, int32 kind) {
	EventMgrTrigger *trigger = triggerConstruct(name, callback, kind);

	nameTableInsert(_context->triggerNames, name, trigger->handle);

	return trigger->handle;
}

void EventMgrPlugin::triggerStoreDelete(int32 handle) {
	EventMgrTrigger *trigger = triggerFromHandle(handle);
	if (!trigger)
		return;

	for (uint32 i = 0; i < trigger->conditions.size(); i++) {
		EventMgrItem *data = itemFromHandle(trigger->conditions[i].item);

		if (data)
			nameTableRemove(_context->triggerItemNames, data->name.c_str());
		else
			warning("EventMgrPlugin::triggerStoreDelete(): the data handle %d of a condition is not valid", trigger->conditions[i].item);
	}

	nameTableRemove(_context->triggerNames, trigger->name.c_str());
	triggerDestruct(handle);
}

int32 EventMgrPlugin::triggerStoreFind(const char *name) {
	return nameTableFind(_context->triggerNames, name);
}

void EventMgrPlugin::triggerDataNotify(int32 item, int32) {
	triggerStoreDataNotify(item);
}

void EventMgrPlugin::triggerStoreDataNotify(int32 item) {
	EventMgrItem *data = itemFromHandle(item);
	if (!data)
		return;

	int32 trigger = nameTableFind(_context->triggerItemNames, data->name.c_str());

	if (trigger != 0 && triggerEvaluate(trigger) == kEventMgrTriggerOneShot)
		triggerStoreDelete(trigger);
}

int32 EventMgrPlugin::triggerStoreSetTriggerByName(const char *name, int32 item, int32 value, int32 op) {
	int32 trigger = nameTableFind(_context->triggerNames, name);

	if (trigger != 0)
		return triggerStoreSetTrigger(trigger, item, value, op);

	return 2;
}

int32 EventMgrPlugin::triggerStoreSetTrigger(int32 trigger, int32 item, int32 value, int32 op) {
	EventMgrTrigger *target = triggerFromHandle(trigger);
	EventMgrItem *data = itemFromHandle(item);

	if (!target || !data) {
		warning("EventMgrPlugin::triggerStoreSetTrigger(): the trigger handle %d or the data handle %d is not valid", trigger, item);
		return 2;
	}

	if (data->type == kEventMgrItemString) {
		warning("EventMgrPlugin::triggerStoreSetTrigger(): a script cannot give the string of the condition on the data '%s'", data->name.c_str());
		return 0;
	}

	if (triggerSetConditionValue(target, item, value) == 2) {
		nameTableInsert(_context->triggerItemNames, data->name.c_str(), trigger);
		triggerAddCondition(target, item, value, nullptr, op);
	}

	return 0;
}

void EventMgrPlugin::triggerStoreClear() {
	nameTableForEach(_context->triggerNames, kEventMgrNameCallbackDeleteTrigger);
	nameTableDestruct(_context->triggerItemNames);
	nameTableDestruct(_context->triggerNames);
	nameTableConstruct(_context->triggerItemNames, kEventMgrTriggerBuckets);
	nameTableConstruct(_context->triggerNames, kEventMgrTriggerBuckets);
}

void EventMgrPlugin::triggerStoreDeleteEntry(int32 handle) {
	triggerDestruct(handle);
}

} // End of namespace Topgun
