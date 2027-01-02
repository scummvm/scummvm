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

#include "topgun/games/mol/linmgr.h"
#include "topgun/topgun_v1_0.h"

namespace Topgun {

static const char *const kLinMgrFunctionNames[kLinMgrFunctionCount] = {
	"Linear_Init",
	"Linear_DefineObject",
	"Linear_AddSprite",
	"Linear_AddWave",
	"Linear_OverrideLevel",
	"Linear_ResetLevel",
	"Linear_SetDefaultLevel",
	"Linear_EnableIdleAtEnd",
	"Linear_Callback",
	"Linear_Abort",
	"Linear_SequenceAppend",
	"Linear_SequencePlay",
	"Linear_SequencePlaySingle",
	"Linear_GoToMarker",
	"Linear_SetAnimationHook",
	"Linear_IsAnimating",
	"Linear_IsAborting",
	"Linear_CleanUp",
	"Linear_BeginAnimation",
	"Linear_EndAnimation",
	"Linear_Play"
};

LinMgrPlugin::LinMgrPlugin(PluginServices32 *host) : _host(host) {
}

LinMgrPlugin::~LinMgrPlugin() {
	delete _context;
}

bool LinMgrPlugin::init() {
	_context = new LinMgrContext();

	if (!initPluginContext()) {
		freePluginContext();
		return false;
	}

	return true;
}

void LinMgrPlugin::free() {
	if (_callDepth != 0 && _context) {
		warning("LinMgrPlugin::free(): the plug-in is freed during a script");
		_freePending = true;
		return;
	}

	freePluginContext();
}

int LinMgrPlugin::findFunction(const Common::String &name) const {
	for (int i = 0; i < kLinMgrFunctionCount; i++) {
		if (name == kLinMgrFunctionNames[i])
			return i;
	}

	return -1;
}

int32 LinMgrPlugin::callFunction(int function, const int32 *arguments, uint32 count) {
	if (function < 0 || function >= kLinMgrFunctionCount) {
		warning("LinMgrPlugin::callFunction(): invalid function %d", function);
		return 0;
	}

	if (!_context) {
		warning("LinMgrPlugin::callFunction(): the function '%s' is called without a context", kLinMgrFunctionNames[function]);
		return 0;
	}

	uint32 expected = 0;
	switch (function) {
	case kLinMgrFunctionInit:
		expected = 4;
		break;
	case kLinMgrFunctionDefineObject:
		expected = 5;
		break;
	case kLinMgrFunctionAddSprite:
		expected = 3;
		break;
	case kLinMgrFunctionAddWave:
	case kLinMgrFunctionOverrideLevel:
	case kLinMgrFunctionEnableIdleAtEnd:
	case kLinMgrFunctionSequenceAppend:
	case kLinMgrFunctionSequencePlay:
		expected = 2;
		break;
	case kLinMgrFunctionSequencePlaySingle:
		expected = 3;
		break;
	case kLinMgrFunctionResetLevel:
	case kLinMgrFunctionSetDefaultLevel:
	case kLinMgrFunctionGoToMarker:
	case kLinMgrFunctionSetAnimationHook:
		expected = 1;
		break;
	default:
		expected = 0;
		break;
	}

	if (count < expected)
		warning("LinMgrPlugin::callFunction(): the function '%s' expects %u arguments, got %u", kLinMgrFunctionNames[function], expected, count);

	if (count > kLinMgrMaxArguments) {
		warning("LinMgrPlugin::callFunction(): the function '%s' got %u arguments, only %d are used", kLinMgrFunctionNames[function], count, kLinMgrMaxArguments);
		count = kLinMgrMaxArguments;
	}

	int32 values[kLinMgrMaxArguments];
	for (uint32 i = 0; i < kLinMgrMaxArguments; i++)
		values[i] = (i < count) ? arguments[i] : 0;

	_callDepth++;
	int32 result = runFunction(function, values, count);
	_callDepth--;

	if (_callDepth == 0) {
		deleteRetiredCommands();

		if (_freePending) {
			_freePending = false;
			freePluginContext();
		}
	}

	return result;
}

int32 LinMgrPlugin::runFunction(int function, const int32 *values, uint32 count) {
	switch (function) {
	case kLinMgrFunctionInit:
		return scriptInit(values[0], values[1], values[2], values[3]);
	case kLinMgrFunctionDefineObject:
		return scriptDefineObject(values[0], values[1], values[2], values[3], values[4]);
	case kLinMgrFunctionAddSprite:
		return scriptAddSprite(values[0], values[1], values[2]);
	case kLinMgrFunctionAddWave:
		return scriptAddWave(values[0], values[1]);
	case kLinMgrFunctionOverrideLevel:
		return scriptOverrideLevel(values[0], values[1]);
	case kLinMgrFunctionResetLevel:
		return scriptResetLevel(values[0]);
	case kLinMgrFunctionSetDefaultLevel:
		return scriptSetDefaultLevel(values[0]);
	case kLinMgrFunctionEnableIdleAtEnd:
		return scriptEnableIdleAtEnd(values[0], values[1]);
	case kLinMgrFunctionCallback:
		return scriptCallback();
	case kLinMgrFunctionAbort:
		return scriptAbort();
	case kLinMgrFunctionSequenceAppend:
		return scriptSequenceAppend(values, count);
	case kLinMgrFunctionSequencePlay:
		return scriptSequencePlay(values[0], values[1]);
	case kLinMgrFunctionSequencePlaySingle:
		return scriptSequencePlaySingle(values, count);
	case kLinMgrFunctionGoToMarker:
		return scriptGoToMarker(values[0]);
	case kLinMgrFunctionSetAnimationHook:
		return scriptSetAnimationHook(values[0]);
	case kLinMgrFunctionIsAnimating:
		return scriptIsAnimating();
	case kLinMgrFunctionIsAborting:
		return scriptIsAborting();
	case kLinMgrFunctionCleanUp:
		return scriptCleanUp();
	case kLinMgrFunctionBeginAnimation:
		return scriptBeginAnimation();
	case kLinMgrFunctionEndAnimation:
		return scriptEndAnimation();
	case kLinMgrFunctionPlay:
		return scriptPlay();
	default:
		break;
	}

	return 0;
}

bool LinMgrPlugin::initPluginContext() {
	_context->ready = false;

	return pluginSubsystemsInit();
}

void LinMgrPlugin::freePluginContext() {
	if (!_context)
		return;

	if (_context->ready)
		pluginSubsystemsFree();

	delete _context;
	_context = nullptr;
}

bool LinMgrPlugin::pluginSubsystemsInit() {
	if (_context->ready)
		return true;

	_context->ready = linearStateInit();

	_host->windowAddDoubleClickStyle();

	return _context->ready;
}

void LinMgrPlugin::pluginSubsystemsFree() {
	if (!_context->ready)
		return;

	linearStateFree();

	_context->ready = false;
}

bool LinMgrPlugin::linearStateInit() {
	_context->animating = 0;
	_context->aborting = 0;
	_context->hookValid = 0;
	_context->commands.clear();
	_context->objects.clear();
	_context->spriteEntries.clear();
	_context->current = nullptr;
	_context->chainMark = nullptr;
	_context->playWaveScript = 0;
	_context->stopWaveScript = 0;
	_context->playSingleWaveScript = 0;
	_context->notifyScript = 0;
	_context->hookScript = 0;
	_context->firstArgument = 0;
	_context->defaultLevel = 0;

	return true;
}

void LinMgrPlugin::linearStateFree() {
	_context->commands.clear();
	_context->objects.clear();
	_context->spriteEntries.clear();
}

LinMgrCommand *LinMgrPlugin::commandHead() {
	for (LinMgrCommandList::iterator command = _context->commands.begin(); command != _context->commands.end(); ++command) {
		if (!command->retired)
			return &(*command);
	}

	return nullptr;
}

LinMgrCommand *LinMgrPlugin::commandNext(LinMgrCommand *command) {
	if (!command)
		return commandHead();

	if (command->retired)
		return nullptr;

	LinMgrCommandList::iterator position = _context->commands.begin();
	while (position != _context->commands.end() && &(*position) != command)
		++position;

	if (position == _context->commands.end()) {
		warning("LinMgrPlugin::commandNext(): the command is not in the list");
		return nullptr;
	}

	++position;

	while (position != _context->commands.end()) {
		if (!position->retired)
			return &(*position);

		++position;
	}

	return nullptr;
}

LinMgrCommand *LinMgrPlugin::findCommand(int32 id) {
	for (LinMgrCommandList::iterator command = _context->commands.begin(); command != _context->commands.end(); ++command) {
		if (!command->retired && command->id == id)
			return &(*command);
	}

	return nullptr;
}

LinMgrSpriteEntry *LinMgrPlugin::findSpriteEntry(int32 id) {
	for (LinMgrSpriteEntryList::iterator entry = _context->spriteEntries.begin(); entry != _context->spriteEntries.end(); ++entry) {
		if (entry->objectId == id)
			return &(*entry);
	}

	return nullptr;
}

LinMgrObject *LinMgrPlugin::findObject(int32 id) {
	for (LinMgrObjectList::iterator object = _context->objects.begin(); object != _context->objects.end(); ++object) {
		if (object->id == id)
			return &(*object);
	}

	return nullptr;
}

void LinMgrPlugin::retireCommands() {
	for (LinMgrCommandList::iterator command = _context->commands.begin(); command != _context->commands.end(); ++command)
		command->retired = true;

	_context->current = nullptr;
	_context->previous = nullptr;
	_context->chainMark = nullptr;
}

void LinMgrPlugin::deleteRetiredCommands() {
	if (!_context)
		return;

	LinMgrCommandList::iterator command = _context->commands.begin();
	while (command != _context->commands.end()) {
		if (command->retired)
			command = _context->commands.erase(command);
		else
			++command;
	}
}

bool LinMgrPlugin::checkResourceType(int32 id, int32 type) {
	return id != 0 && _host->getResourceType(id) == type;
}

int32 LinMgrPlugin::resolveSpriteHandle(int32 id) {
	if (!checkResourceType(id, kLinMgrSpriteResourceType))
		return 0;

	const ResourceRecord *record = _host->getResource(id);
	if (!record)
		return 0;

	return record->handle;
}

void LinMgrPlugin::advanceOnCallback() {
	if (!_context->current)
		return;

	if (stepCommand(0) != 0) {
		runNextCommand();
		return;
	}

	if (_context->aborting != 0)
		runNextCommand();
}

int32 LinMgrPlugin::runScript1WithValue(int32 value) {
	if (_context->playWaveScript == 0)
		return 0;

	int32 arguments[4] = { value, 0, 0, 0 };

	return _host->runMessage(_context->playWaveScript, arguments, 4);
}

int32 LinMgrPlugin::runScript2WithValue(int32 value) {
	if (_context->stopWaveScript == 0)
		return 0;

	int32 arguments[1] = { value };

	return _host->runMessage(_context->stopWaveScript, arguments, 1);
}

int32 LinMgrPlugin::runScript3WithValue(int32 value) {
	if (_context->playSingleWaveScript == 0)
		return 0;

	int32 arguments[1] = { value };

	return _host->runMessage(_context->playSingleWaveScript, arguments, 1);
}

void LinMgrPlugin::freeCommandArguments(LinMgrCommand &command) {
	command.arguments.clear();
}

void LinMgrPlugin::replayLevelCommand(const LinMgrCommand &command) {
	switch (command.type) {
	case kLinMgrCommandOverrideLevel: {
		LinMgrObject *object = findObject(command.id);
		if (object)
			object->level = command.value;

		break;
	}
	case kLinMgrCommandResetLevel: {
		LinMgrObject *object = findObject(command.id);
		if (object)
			object->level = object->defaultLevel;

		break;
	}
	case kLinMgrCommandSetDefaultLevel:
		_context->defaultLevel = command.value;
		break;
	default:
		break;
	}
}

void LinMgrPlugin::startSequence() {
	beginAnimationState();

	_context->current = commandHead();
	_context->previous = nullptr;

	notifySequence(kLinMgrNotifySequenceBegin, _context->sequenceId);
	runNextCommand();
}

void LinMgrPlugin::beginAnimationState() {
	if (_context->hookValid != 0) {
		if (_context->hookScript == 0)
			return;

		int32 arguments[1] = { 1 };

		_host->runMessage(_context->hookScript, arguments, 1);
	}

	_context->animating = 1;
}

void LinMgrPlugin::endAnimationState() {
	if (_context->hookValid != 0) {
		if (_context->hookScript == 0)
			return;

		int32 arguments[1] = { 0 };

		_host->runMessage(_context->hookScript, arguments, 1);
	}

	_context->animating = 0;
}

void LinMgrPlugin::runNextCommand() {
	if (_context->current && _context->aborting == 0) {
		stepCommand(1);
		return;
	}

	if (_context->aborting != 0) {
		for (LinMgrCommandList::iterator command = _context->commands.begin(); command != _context->commands.end(); ++command) {
			if (!command->retired)
				replayLevelCommand(*command);
		}
	}

	for (LinMgrCommandList::iterator command = _context->commands.begin(); command != _context->commands.end(); ++command) {
		if (!command->retired)
			freeCommandArguments(*command);
	}

	if (_context->previous)
		releaseCommand(_context->previous);

	_context->current = nullptr;
	retireCommands();

	notifySequence(kLinMgrNotifySequenceEnd, _context->sequenceId);
	endAnimationState();
}

int32 LinMgrPlugin::stepCommand(int32 begin) {
	if (begin != 0) {
		int32 ran = 0;
		uint32 type = (uint32)_context->current->type;

		if (type != 0 && (type <= kLinMgrCommandGroupScript || type == kLinMgrCommandMarker)) {
			ran = runCommandScript(_context->current);

			if (_context->previous)
				releaseCommand(_context->previous);
		}

		if (!_context->current) {
			warning("LinMgrPlugin::stepCommand(): the sequence ended while the script of its command was running");
			return 1;
		}

		type = (uint32)_context->current->type;

		if (type > kLinMgrCommandOverrideLevel) {
			switch (type) {
			case kLinMgrCommandResetLevel: {
				LinMgrObject *object = findObject(_context->current->id);
				if (!object)
					return 1;

				object->level = object->defaultLevel;
				_host->spriteSetLevel((uint16)resolveSpriteHandle(object->sprite), object->level);
				advanceOnCallback();
				break;
			}
			case kLinMgrCommandSetDefaultLevel:
				_context->defaultLevel = _context->current->value;
				advanceOnCallback();
				break;
			case kLinMgrCommandSetIdleAtEnd: {
				LinMgrSpriteEntry *entry = findSpriteEntry(_context->current->id);
				if (!entry)
					return 1;

				entry->idleAtEnd = _context->current->value;
				advanceOnCallback();
				break;
			}
			default:
				break;
			}
		} else if (type == kLinMgrCommandOverrideLevel) {
			LinMgrObject *object = findObject(_context->current->id);
			if (!object)
				return 1;

			object->level = _context->current->value;
			_host->spriteSetLevel((uint16)resolveSpriteHandle(object->sprite), object->level);
			advanceOnCallback();
		} else {
			switch (type) {
			case kLinMgrCommandScript:
				preloadCommand(_context->current);
				notifySequence(kLinMgrNotifyCommandBegin, _context->current->id);

				if (ran != 0)
					applyCommandSprites(_context->current);

				break;
			case kLinMgrCommandGroupScript:
				_context->chainMark = preloadGroupChain(_context->current, 1);
				notifySequence(kLinMgrNotifyCommandBegin, _context->current->id);

				if (ran != 0)
					applyCommandSprites(_context->current);

				break;
			case kLinMgrCommandWave:
				preloadCommand(_context->current);
				notifySequence(kLinMgrNotifyCommandBegin, _context->current->id);

				if (_context->current && !_context->current->waves.empty())
					runScript3WithValue(_context->current->waves[0]);

				break;
			case kLinMgrCommandMarker:
				notifySequence(kLinMgrNotifyMarker, _context->current->id);
				advanceOnCallback();
				break;
			default:
				return 1;
			}
		}

		return 1;
	}

	if (!_context->current) {
		warning("LinMgrPlugin::stepCommand(): there is no current command");
		return 1;
	}

	int32 type = _context->current->type;

	if (type == kLinMgrCommandScript || type == kLinMgrCommandWave) {
		notifySequence(kLinMgrNotifyCommandEnd, _context->current->id);
	} else if (type == kLinMgrCommandGroupScript) {
		if (_context->chainMark == _context->current || _context->aborting != 0) {
			preloadGroupChain(commandNext(_context->current), 0);
			notifySequence(kLinMgrNotifyCommandEnd, _context->current->id);
		} else {
			_context->previous = _context->current;
			_context->current = commandNext(_context->current);

			int32 ran = runCommandScript(_context->current);

			if (_context->previous)
				releaseCommand(_context->previous);

			if (ran != 0)
				applyCommandSprites(_context->current);

			return 0;
		}
	}

	_context->previous = _context->current;
	_context->current = commandNext(_context->current);

	return 1;
}

LinMgrCommand *LinMgrPlugin::preloadGroupChain(LinMgrCommand *first, int32 load) {
	int32 id = 0;
	if (first)
		id = first->id;

	warning("LinMgrPlugin::preloadGroupChain(): the chain of group commands starting at the command %d (load %d) is not supported", id, load);

	return nullptr;
}

int32 LinMgrPlugin::notifySequence(int32 code, int32 value) {
	if (_context->notifyScript == 0)
		return 0;

	int32 arguments[2] = { code, value };

	if (code != kLinMgrNotifySequenceEnd)
		return _host->runMessage(_context->notifyScript, arguments, 2);

	_host->postMessage(_context->notifyScript, arguments, 2);

	return 1;
}

int32 LinMgrPlugin::runCommandScript(LinMgrCommand *command) {
	if (!command) {
		warning("LinMgrPlugin::runCommandScript(): there is no command");
		return 0;
	}

	if (command->hasScript == 0)
		return 0;

	if (command->type == kLinMgrCommandWave || command->type == kLinMgrCommandMarker)
		return 1;

	if (command->script == 0)
		return 0;

	uint32 count = command->arguments.size();
	if (count > kLinMgrMaxRunArguments) {
		warning("LinMgrPlugin::runCommandScript(): %u arguments do not fit in the run record", count);
		return 0;
	}

	int32 arguments[kLinMgrMaxRunArguments] = {};
	for (uint32 i = 0; i < count; i++)
		arguments[i] = command->arguments[i];

	return _host->runMessage(command->script, arguments, count);
}

void LinMgrPlugin::preloadSpriteEntry(const LinMgrSpriteEntry &entry) {
	_host->loadResource(entry.pending);
}

void LinMgrPlugin::releaseSpriteEntry(LinMgrSpriteEntryList::iterator entry, int32 force) {
	if (force == 0 && (entry->pending != 0 || entry->idleAtEnd == 0))
		return;

	LinMgrObject *object = findObject(entry->objectId);

	if ((entry->current != 0 || entry->idleAtEnd != 0) && object) {
		_host->loadResource(object->sprite);
		_host->spriteSetLevel((uint16)resolveSpriteHandle(object->sprite), object->defaultLevel);

		if (entry->current != 0)
			_host->spriteTransfer(entry->current, object->sprite, object->idleQueue, true);
		else
			_host->setQueue(object->sprite, object->idleQueue, false);
	} else if (entry->current != 0) {
		_host->unloadResource(entry->current);
	} else {
		warning("LinMgrPlugin::releaseSpriteEntry(): the sprite entry of the object %d has no sprite to unload", entry->objectId);
	}

	_context->spriteEntries.erase(entry);
}

void LinMgrPlugin::applySpriteEntry(LinMgrSpriteEntry &entry) {
	LinMgrObject *object = findObject(entry.objectId);

	if (entry.pending == 0)
		return;

	_host->loadResource(entry.pending);

	int32 level = _context->defaultLevel;
	if (object)
		level = object->level;

	_host->spriteSetLevel((uint16)resolveSpriteHandle(entry.pending), level);

	if (entry.current != 0)
		_host->spriteTransfer(entry.current, entry.pending, entry.pendingQueue, true);
	else if (object && _host->isResourceLoaded(entry.current))
		_host->spriteTransfer(object->sprite, entry.pending, entry.pendingQueue, object->sprite == entry.current);
	else
		_host->setQueue(entry.pending, entry.pendingQueue, false);

	entry.current = entry.pending;
	entry.pending = 0;
	entry.pendingQueue = 0;
}

void LinMgrPlugin::stopWaveEntry(int32 wave) {
	runScript2WithValue(wave);
	_host->unloadResource(wave);
}

void LinMgrPlugin::preloadWaveEntry(int32 wave) {
	_host->loadResource(wave);
}

void LinMgrPlugin::preloadCommand(LinMgrCommand *command) {
	for (LinMgrSpriteEntryList::iterator entry = _context->spriteEntries.begin(); entry != _context->spriteEntries.end(); ++entry)
		preloadSpriteEntry(*entry);

	for (uint32 i = 0; i < command->waves.size(); i++)
		preloadWaveEntry(command->waves[i]);
}

void LinMgrPlugin::releaseCommand(LinMgrCommand *command) {
	for (uint32 i = 0; i < command->waves.size(); i++)
		stopWaveEntry(command->waves[i]);

	int32 force = 0;
	if (_context->aborting != 0)
		force = 1;

	LinMgrSpriteEntryList::iterator entry = _context->spriteEntries.begin();
	while (entry != _context->spriteEntries.end()) {
		LinMgrSpriteEntryList::iterator next = entry;
		++next;

		releaseSpriteEntry(entry, force);

		entry = next;
	}
}

void LinMgrPlugin::applyCommandSprites(LinMgrCommand *command) {
	if (!command) {
		warning("LinMgrPlugin::applyCommandSprites(): there is no command");
		return;
	}

	for (LinMgrSpriteEntryList::iterator entry = _context->spriteEntries.begin(); entry != _context->spriteEntries.end(); ++entry)
		applySpriteEntry(*entry);

	if (!command->waves.empty() && command->waves[0] != 0 && command->waveFlag != 0)
		runScript1WithValue(command->waves[0]);
}

int32 LinMgrPlugin::scriptInit(int32 first, int32 playWave, int32 stopWave, int32 playSingleWave) {
	if (!checkResourceType(playWave, kLinMgrScriptResourceType))
		return 0;

	if (!checkResourceType(stopWave, kLinMgrScriptResourceType))
		return 0;

	if (!checkResourceType(playSingleWave, kLinMgrScriptResourceType))
		return 0;

	_context->firstArgument = first;
	_context->playWaveScript = playWave;
	_context->stopWaveScript = stopWave;
	_context->playSingleWaveScript = playSingleWave;

	return 1;
}

int32 LinMgrPlugin::scriptDefineObject(int32 id, int32 sprite, int32 queue, int32 level, int32 now) {
	if (!checkResourceType(sprite, kLinMgrSpriteResourceType))
		return 0;

	if (!checkResourceType(queue, kLinMgrQueueResourceType))
		return 0;

	LinMgrObject *object = findObject(id);
	if (!object) {
		_context->objects.push_back(LinMgrObject());
		object = &_context->objects.back();
	}

	_host->loadResource(sprite);
	_host->spriteSetLevel((uint16)resolveSpriteHandle(sprite), level);

	if (now != 0 && _context->animating == 0) {
		if (object->sprite != 0)
			_host->spriteTransfer(object->sprite, sprite, queue, true);
		else
			_host->setQueue(sprite, queue, false);
	}

	object->id = id;
	object->sprite = sprite;
	object->idleQueue = queue;
	object->level = level;
	object->defaultLevel = level;

	return 1;
}

int32 LinMgrPlugin::scriptAddSprite(int32 objectId, int32 sprite, int32 queue) {
	if (_context->animating == 0)
		return 0;

	if (!checkResourceType(sprite, kLinMgrSpriteResourceType))
		return 0;

	if (!checkResourceType(queue, kLinMgrQueueResourceType))
		return 0;

	LinMgrSpriteEntry *entry = findSpriteEntry(objectId);
	bool existing = entry != nullptr;

	if (!entry) {
		_context->spriteEntries.push_back(LinMgrSpriteEntry());
		entry = &_context->spriteEntries.back();
	}

	entry->pending = sprite;
	entry->pendingQueue = queue;

	if (!existing) {
		entry->objectId = objectId;
		entry->idleAtEnd = 1;
	}

	return 1;
}

int32 LinMgrPlugin::scriptAddWave(int32 wave, int32 flag) {
	if (_context->animating == 0)
		return 0;

	if (!_context->current)
		return 0;

	if (!checkResourceType(wave, kLinMgrWaveResourceType))
		return 0;

	if (_context->current->waves.empty())
		_context->current->waveFlag = flag;

	_context->current->waves.push_back(wave);

	return 1;
}

int32 LinMgrPlugin::scriptOverrideLevel(int32 objectId, int32 level) {
	if (_context->animating != 0)
		scriptAbort();

	if (!findObject(objectId))
		return 0;

	LinMgrCommand command;
	command.id = objectId;
	command.type = kLinMgrCommandOverrideLevel;
	command.value = level;
	_context->commands.push_back(command);

	return 1;
}

int32 LinMgrPlugin::scriptResetLevel(int32 objectId) {
	if (_context->animating != 0)
		scriptAbort();

	if (!findObject(objectId))
		return 0;

	LinMgrCommand command;
	command.id = objectId;
	command.type = kLinMgrCommandResetLevel;
	_context->commands.push_back(command);

	return 1;
}

int32 LinMgrPlugin::scriptSetDefaultLevel(int32 level) {
	int32 previous = _context->defaultLevel;

	_context->defaultLevel = level;

	return previous;
}

int32 LinMgrPlugin::scriptEnableIdleAtEnd(int32 objectId, int32 flag) {
	if (_context->animating != 0)
		scriptAbort();

	if (!findObject(objectId))
		return 0;

	LinMgrCommand command;
	command.id = objectId;
	command.type = kLinMgrCommandSetIdleAtEnd;
	command.value = flag;
	_context->commands.push_back(command);

	return 1;
}

int32 LinMgrPlugin::scriptCallback() {
	advanceOnCallback();

	return 0;
}

int32 LinMgrPlugin::scriptAbort() {
	_context->aborting = 1;
	advanceOnCallback();

	return 0;
}

int32 LinMgrPlugin::scriptSequenceAppend(const int32 *values, uint32 count) {
	int32 type = values[0];
	int32 id = values[1];
	int32 script = 0;
	int32 group = 0;
	int32 wave = 0;
	uint32 extras = 0;
	uint32 next = 2;

	if (count > 2)
		extras = count - 2;

	if (_context->animating != 0)
		scriptAbort();

	if (type == 0 || (uint32)type > 6)
		return 0;

	if (type == 1 || type == 2) {
		if (extras == 0)
			return 0;

		extras--;
		script = values[next++];

		if (!checkResourceType(script, kLinMgrScriptResourceType))
			return 0;
	}

	if (type == 2) {
		if (extras == 0)
			return 0;

		extras--;
		group = values[next++];

		if (!checkResourceType(group, kLinMgrGroupResourceType))
			return 0;
	}

	if (type == 3) {
		if (extras == 0)
			return 0;

		extras--;
		wave = values[next++];

		if (!checkResourceType(wave, kLinMgrWaveResourceType))
			return 0;
	}

	LinMgrCommand command;
	command.id = id;
	command.type = type;

	switch (type) {
	case 1:
		command.hasScript = 1;
		command.script = script;
		break;
	case 2:
		command.hasScript = 1;
		command.script = script;
		command.groupId = group;
		break;
	case 3:
		command.waves.push_back(wave);
		command.waveFlag = 1;
		break;
	case 5:
		command.type = kLinMgrCommandScript;
		break;
	case 6:
		command.type = kLinMgrCommandGroupScript;
		break;
	default:
		break;
	}

	if (extras != 0 && (command.type == kLinMgrCommandScript || command.type == kLinMgrCommandGroupScript)) {
		for (uint32 i = 0; i < extras; i++)
			command.arguments.push_back(values[next + i]);
	}

	_context->commands.push_back(command);

	return 1;
}

int32 LinMgrPlugin::scriptSequencePlay(int32 script, int32 id) {
	if (script != 0 && !checkResourceType(script, kLinMgrScriptResourceType))
		return 0;

	_context->aborting = 0;
	_context->notifyScript = script;
	_context->sequenceId = id;

	startSequence();

	return 1;
}

int32 LinMgrPlugin::scriptSequencePlaySingle(const int32 *values, uint32 count) {
	int32 notifyScript = values[0];
	int32 type = values[1];
	int32 id = values[2];
	int32 script = 0;
	int32 group = 0;
	int32 wave = 0;
	uint32 extras = 0;
	uint32 next = 3;

	if (count > 3)
		extras = count - 3;

	if (_context->animating != 0)
		scriptAbort();

	if (notifyScript != 0 && !checkResourceType(notifyScript, kLinMgrScriptResourceType))
		return 0;

	_context->notifyScript = notifyScript;
	_context->sequenceId = id;

	if (type == 0 || (uint32)type > 6)
		return 0;

	if (type == 1 || type == 2) {
		if (extras == 0)
			return 0;

		extras--;
		script = values[next++];

		if (!checkResourceType(script, kLinMgrScriptResourceType))
			return 0;
	}

	if (type == 2) {
		if (extras == 0)
			return 0;

		extras--;
		group = values[next++];

		if (!checkResourceType(group, kLinMgrGroupResourceType))
			return 0;
	}

	if (type == 3) {
		if (extras == 0)
			return 0;

		extras--;
		wave = values[next++];

		if (!checkResourceType(wave, kLinMgrWaveResourceType))
			return 0;
	}

	LinMgrCommand command;
	command.id = id;
	command.type = type;

	switch (type) {
	case 1:
		command.hasScript = 1;
		command.script = script;
		break;
	case 2:
		command.hasScript = 1;
		command.script = script;
		command.groupId = group;
		break;
	case 3:
		command.waves.push_back(wave);
		command.waveFlag = 1;
		break;
	case 5:
		command.type = kLinMgrCommandScript;
		break;
	case 6:
		command.type = kLinMgrCommandGroupScript;
		break;
	default:
		break;
	}

	if (extras != 0 && (command.type == kLinMgrCommandScript || command.type == kLinMgrCommandGroupScript)) {
		for (uint32 i = 0; i < extras; i++)
			command.arguments.push_back(values[next + i]);
	}

	_context->commands.push_back(command);

	startSequence();

	return 1;
}

int32 LinMgrPlugin::scriptGoToMarker(int32 id) {
	LinMgrCommand *marker = findCommand(id);
	if (!marker)
		return 0;

	if (_context->current && stepCommand(0) != 0) {
		if (marker->retired) {
			warning("LinMgrPlugin::scriptGoToMarker(): the sequence ended before the marker %d was reached", id);
			return 1;
		}

		_context->current = marker;
		runNextCommand();
	}

	return 1;
}

int32 LinMgrPlugin::scriptSetAnimationHook(int32 script) {
	int32 previous = _context->hookScript;

	_context->hookValid = checkResourceType(script, kLinMgrScriptResourceType) ? 1 : 0;

	if (_context->hookValid == 0)
		return 0;

	_context->hookScript = script;

	return previous;
}

int32 LinMgrPlugin::scriptIsAnimating() {
	return _context->animating;
}

int32 LinMgrPlugin::scriptIsAborting() {
	return _context->aborting;
}

int32 LinMgrPlugin::scriptCleanUp() {
	if (_context->current)
		warning("LinMgrPlugin::scriptCleanUp(): the sequence %d is cleaned up while it is playing", _context->sequenceId);

	for (LinMgrCommandList::iterator command = _context->commands.begin(); command != _context->commands.end(); ++command) {
		if (!command->retired)
			freeCommandArguments(*command);
	}

	retireCommands();
	_context->objects.clear();
	_context->spriteEntries.clear();
	_context->firstArgument = 0;
	_context->defaultLevel = 0;
	_context->animating = 0;
	_context->aborting = 0;

	return 1;
}

int32 LinMgrPlugin::scriptBeginAnimation() {
	beginAnimationState();

	return 0;
}

int32 LinMgrPlugin::scriptEndAnimation() {
	_context->animating = 0;

	return 0;
}

int32 LinMgrPlugin::scriptPlay() {
	if (_context->animating == 0)
		return 0;

	if (!_context->current) {
		warning("LinMgrPlugin::scriptPlay(): there is no current command");
		return 1;
	}

	uint32 type = (uint32)_context->current->type;

	if (type != 0) {
		if (type <= kLinMgrCommandGroupScript)
			applyCommandSprites(_context->current);
		else if (type == kLinMgrCommandWave && !_context->current->waves.empty())
			runScript3WithValue(_context->current->waves[0]);
	}

	return 1;
}

} // End of namespace Topgun
