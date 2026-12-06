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
#include "common/debug.h"
#include "common/formats/xmlparser.h"
#include "common/serializer.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/debugger.h"
#include "ngi/gameloader.h"
#include "ngi/objects.h"
#include "ngi/anihandler.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/hypertext.h"
#include "ngi/fullpipe/mobile/notebook.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/mobile/taskmanager.h"

namespace NGI {

namespace {

bool boolValue(const Common::String &value, bool defaultValue) {
	if (value.empty())
		return defaultValue;
	return value == "1" || value.equalsIgnoreCase("true");
}

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB: %s", what);
	}
}

HyperText *createHyperText(const char *font, const char *redFont, const Common::String &textId) {
	return new HyperText(font, redFont, g_ngi->getText(textId), g_ngi->getTextNode(textId));
}

// PP_Split with a space
void splitWords(const Common::String &text, Common::StringArray &words) {
	Common::String word;
	for (uint i = 0; i <= text.size(); i++) {
		if (i == text.size() || text[i] == ' ') {
			if (!word.empty())
				words.push_back(word);
			word.clear();
		} else {
			word += text[i];
		}
	}
}

} // End of anonymous namespace

// tasks.xml (CTaskManager::Init 15FD64): a known task only loads its parameters, a new one is made
class TaskXmlParser : public Common::XMLParser {
public:
	TaskXmlParser(TaskManager &manager, const ObjectIdList &ids) : _manager(manager), _ids(ids) {}

private:
	TaskManager &_manager;
	const ObjectIdList &_ids;
	Task *_task = nullptr;
	bool _known = false;
	uint _hintIndex = 0;

	CUSTOM_XML_PARSER(TaskXmlParser) {
		XML_KEY(TASKS)
			XML_KEY(TASK)
				XML_PROP(id, true)
				XML_PROP(enableChapter, false)
				XML_PROP(title, false)
				XML_PROP(scene, false)
				XML_PROP(text_id, false)
				XML_PROP(state, false)
				XML_PROP(objId, false)
				XML_PROP(object, false)
				XML_PROP(obj_state, false)
				XML_KEY(HINT)
					XML_PROP(text, false)
					XML_PROP(itemFind, false)
					XML_PROP(itemUsed, false)
					XML_PROP(enabled, false)
				KEY_END()
			KEY_END()
		KEY_END()
	} PARSER_END()

	bool parserCallback_TASKS(ParserNode *) { return true; }

	bool parserCallback_TASK(ParserNode *node) {
		_hintIndex = 0;
		_task = _manager.findTask(node->values["id"]);
		_known = _task != nullptr;
		if (_known) {
			_task->loadParam(node->values);
		} else {
			_task = new Task();
			_task->init(node->values, _ids);
			_manager._tasks.push_back(_task);
		}
		if (node->values.contains("objId")) {
			// std::map insert: the first task of an object stays
			const uint objectId = _ids.find(node->values["objId"].c_str());
			if (!_manager._tasksByObject.contains(objectId))
				_manager._tasksByObject[objectId] = _task;
		}
		return true;
	}

	bool parserCallback_HINT(ParserNode *node) {
		if (_known)
			_task->loadHintParam(_hintIndex, node->values);
		else
			_task->addHint(node->values);
		_hintIndex++;
		return true;
	}
};

// CScene::Message to the notebook scene (CNotebookController::OnMessage)
void notifyNotebook(const char *message, const Common::String &param) {
	if (g_ngi->_notebook)
		g_ngi->_notebook->onMessage(message, param, nullptr);
}

// CTask::CTask (15E47C)
Task::Task() : _id("UNDEF") {
}

// CTask::~CTask (15E9E4)
Task::~Task() {
	for (TaskHint &hint : _hints)
		delete hint.text;
	delete _text;
}

// CTask::Init (15EDE8): the task attributes
void Task::init(const Common::StringMap &values, const ObjectIdList &ids) {
	_id = values.getValOrDefault("id");
	_sceneId = ids.find(values.getValOrDefault("scene").c_str());
	_state = atoi(values.getValOrDefault("state").c_str());
	_title = values.getValOrDefault("title");
	_text = createHyperText("task_dlg_25.fnt", "task_dlg_25_red.fnt", values.getValOrDefault("text_id"));
	_object = values.getValOrDefault("object");
	_objectState = values.getValOrDefault("obj_state");
	_enableChapter = atoi(values.getValOrDefault("enableChapter").c_str());
	if (values.contains("objId"))
		_objectId = ids.find(values["objId"].c_str());
}

// CTask::Init (15EDE8): a HINT child
void Task::addHint(const Common::StringMap &values) {
	TaskHint hint;
	// PP_GetLang: the Russian hints have their own font
	const Common::String textId = values.getValOrDefault("text");
	if (g_ngi->getResourceLocale() == Common::String("ru"))
		hint.text = createHyperText("task_dlg_19.fnt", "task_dlg_19_red.fnt", textId);
	else
		hint.text = createHyperText("task_dlg_17_smile.fnt", "task_dlg_17_smile_red.fnt", textId);
	splitWords(values.getValOrDefault("itemFind"), hint.itemFind);
	splitWords(values.getValOrDefault("itemUsed"), hint.itemUsed);
	hint.blocked = !_hints.empty(); // only the first hint can be shown at once
	hint.enabled = boolValue(values.getValOrDefault("enabled"), true);
	_hints.push_back(hint);
}

// CTask::LoadParam (158D3C): the task attributes and the state of the hints
void Task::loadParam(const Common::StringMap &values) {
	_state = atoi(values.getValOrDefault("state").c_str());
	_title = values.getValOrDefault("title");
	_enableChapter = atoi(values.getValOrDefault("enableChapter").c_str());
	for (uint i = 0; i < _hints.size(); i++) {
		_hints[i].showing = false;
		_hints[i].blocked = i != 0;
	}
}

// CTask::LoadParam (158D3C): the enabled flag of a HINT child
void Task::loadHintParam(uint index, const Common::StringMap &values) {
	if (index < _hints.size())
		_hints[index].enabled = boolValue(values.getValOrDefault("enabled"), true);
}

int Task::getAvailableHintNum() const {
	if (_state <= kStateSeen) {
		for (uint i = 0; i < _hints.size(); i++) {
			if (_hints[i].enabled && !_hints[i].showing)
				return i;
		}
	}
	return -1;
}

int Task::getNumHintsShowing() const {
	int count = 0;
	for (const TaskHint &hint : _hints)
		count += hint.showing;
	return count;
}

// The hints that are showing and name the item that was found or the item that was used
int Task::getNumHintsShowing(const Common::String &itemFind, const Common::String &itemUsed) const {
	int count = 0;
	for (const TaskHint &hint : _hints) {
		if (!hint.showing)
			continue;
		bool match = false;
		for (const Common::String &item : hint.itemFind)
			match |= item == itemFind;
		for (const Common::String &item : hint.itemUsed)
			match |= item == itemUsed;
		count += match;
	}
	return count;
}

HyperText *Task::getHintText(int index) const {
	return index >= 0 && index < (int)_hints.size() ? _hints[index].text : nullptr;
}

bool Task::isHintShowing(int index) const {
	return index >= 0 && index < (int)_hints.size() && _hints[index].showing;
}

void Task::showHint(int index) {
	if (index >= 0 && index < (int)_hints.size())
		_hints[index].showing = true;
}

bool Task::isHintBlocked(int index) const {
	return index >= 0 && index < (int)_hints.size() && _hints[index].blocked;
}

void Task::unblockHint(int index) {
	if (index >= 0 && index < (int)_hints.size())
		_hints[index].blocked = false;
}

// the original writes out of range for a closed task (a bug): ignored
void Task::blockHint(int index) {
	if (index >= 0 && index < (int)_hints.size())
		_hints[index].blocked = true;
}

bool Task::isHintEnabled(int index) const {
	return index >= 0 && index < (int)_hints.size() && _hints[index].enabled;
}

void Task::enableHint(int index, bool enable) {
	if (index >= 0 && index < (int)_hints.size())
		_hints[index].enabled = enable;
}

// CTask::SetState
void Task::setState(int newState) {
	const int oldState = _state;
	_state = newState;

	if (newState == kStateClosed) {
		// When every hint is showing or blocked, the first blocked one is released
		uint i = 0;
		while (i < _hints.size() && (_hints[i].showing || _hints[i].blocked))
			i++;
		if (i == _hints.size()) {
			for (TaskHint &hint : _hints) {
				if (hint.blocked && !hint.showing) {
					hint.blocked = false;
					break;
				}
			}
		}
	}

	debugC(1, kDebugSceneLogic, "Task %s: state %d -> %d", _id.c_str(), oldState, newState);
	if (_state != oldState && g_ngi->_taskManager)
		g_ngi->_taskManager->onTaskStateChanged(_id);
}

// CTask::GetXmlData / SetXmlData (the original saves them as XML)
void Task::syncGame(Common::Serializer &s) {
	s.syncAsSint32LE(_state);
	s.syncAsSint32LE(_number);
	for (TaskHint &hint : _hints) {
		s.syncAsByte(hint.showing);
		s.syncAsByte(hint.blocked);
		s.syncAsByte(hint.enabled);
	}
}

TaskManager::TaskManager() {
}

TaskManager::~TaskManager() {
	clear();
}

// CTaskManager::Clear
void TaskManager::clear() {
	for (Task *task : _tasks)
		delete task;
	_tasks.clear();
	_tasksByObject.clear();
	_visitedScenes.clear();
}

// CTaskManager::Init
bool TaskManager::init(const Common::Path &path, const ObjectIdList &objectIds) {
	_path = path;
	_objectIds = &objectIds;

	TaskXmlParser parser(*this, objectIds);
	if (!parser.loadStream(SearchMan.createReadStreamForMember(path), path.toString()) || !parser.parse())
		return false;

	if (g_ngi->_notebook)
		g_ngi->_notebook->sortTasks(); // ends the xml loading in the original
	return true;
}

// CTaskManager::CleanXml: back to the start of the game
void TaskManager::cleanXml() {
	_tasksByObject.clear();
	_visitedScenes.clear();
	for (Task *task : _tasks)
		task->cleanXml();
	_timer = -1;
	_bonuses = 5;
	init(_path, *_objectIds);
}

Task *TaskManager::getTask(uint index) const {
	return index < _tasks.size() ? _tasks[index] : nullptr;
}

Task *TaskManager::findTask(const Common::String &id) const {
	for (Task *task : _tasks) {
		if (task->_id == id)
			return task;
	}
	return nullptr;
}

bool TaskManager::isTaskActivated(const Common::String &id) const {
	const Task *task = findTask(id);
	return task && (task->_state == Task::kStateSeen || task->_state == Task::kStateActivated);
}

bool TaskManager::isTaskClosed(const Common::String &id) const {
	const Task *task = findTask(id);
	return task && task->_state == Task::kStateClosed;
}

Common::String TaskManager::getLastActiveTask() const {
	for (const Task *task : _tasks) {
		if (task->_state == Task::kStateSeen || task->_state == Task::kStateActivated)
			return task->_id;
	}
	return Common::String();
}

// CTaskManager::ActivateTask(CTask *)
void TaskManager::activateTask(Task *task) {
	if (!task)
		return;

	if (isTaskActivated(task->_id)) {
		// the original tells the notebook again when it lacks the task (IsExistTask)
		warnOnce("CTaskManager::ActivateTask of an activated task: notebook list is not ported");
		return;
	}

	if (g_ngi->_chapterManager->getActiveChapter() != task->_enableChapter)
		task->_number = -1;
	task->setState(Task::kStateActivated);
}

void TaskManager::activateTask(const Common::String &id) {
	activateTask(findTask(id));
}

// CTaskManager::ActivateTask(uint): the task bound to a map object (objId of tasks.xml)
void TaskManager::activateTaskByObject(uint objectId) {
	if (_tasksByObject.contains(objectId))
		activateTask(_tasksByObject[objectId]);
}

// CTaskManager::DeactivateTask: closes the task
void TaskManager::deactivateTask(const Common::String &id) {
	Task *task = findTask(id);
	if (task) {
		if (g_ngi->_chapterManager->getActiveChapter() != task->_enableChapter)
			task->_number = -1;
		// (the original reports task_complete to its analytics here)
		task->setState(Task::kStateClosed);
	}

	// Chapter 1 special case: once the glass, the boot and the apple are found, the coin task starts
	if (g_ngi->_chapterManager->getActiveChapter() == 1 && isTaskClosed("FIND_GLASS_SC5") && isTaskClosed("FIND_BOOT_SC4") &&
			isTaskClosed("FIND_APPLE_SC4") && !isTaskClosed("FIND_COIN_SC3"))
		activateTask("FIND_COIN_SC3");
}

// CTaskManager::ActivateNextTask (debugger only)
void TaskManager::activateNextTask() {
	if (!g_ngi->debugger().isCheater())
		return;

	uint i = 0;
	while (i < _tasks.size() && _tasks[i]->_state != Task::kStateInactive)
		i++;
	if (i < _tasks.size()) {
		g_ngi->_chapterManager->setActiveChapter(_tasks[i]->_enableChapter);
		_tasks[i]->setState(Task::kStateActivated);
	}
	for (int j = (int)i - 1; j >= 0; j--) {
		if (_tasks[j]->_state == Task::kStateSeen || _tasks[j]->_state == Task::kStateActivated)
			_tasks[j]->setState(Task::kStateClosed);
	}
}

// CTaskManager::OnTaskStateChanged
void TaskManager::onTaskStateChanged(const Common::String &id) {
	debugC(1, kDebugSceneLogic, "Task %s changed its state", id.c_str());
	notifyNotebook("TASK_STATE_CHANGED", id);
}

// CTaskManager::StartTimer: the waiting time for the next hint depends on the bought upgrade
void TaskManager::startTimer() {
	if (g_ngi->debugger().isCheater()) {
		_curTime = 1000;
	} else {
		switch (_upgrade) {
		case 0:
			_curTime = 2700000; // 45 minutes
			break;
		case 1:
			_curTime = 900000; // 15 minutes
			break;
		case 2:
			_curTime = 300000; // 5 minutes
			break;
		default:
			break;
		}
	}
	_timer = _curTime;
	// (the original also cancels and creates the "hint" system notification, STR_NOTIFY_HINT)
	warnOnce("PP_createNotification: the hint notification is not shown");
}

void TaskManager::stopTimer() {
	_timer = -1;
}

// CTaskManager::GetSystemTimeInMSeconds (wall clock there)
uint32 TaskManager::getSystemTimeMs() const {
	return g_system->getMillis();
}

void TaskManager::onUpdate(uint32 elapsed) {
	if (_timer != -1) {
		_timer -= elapsed;
		if (_timer <= 0) {
			_timer = -1;
			notifyNotebook("TIMER_STOPPED");
		}
	}
	_waitTime = getSystemTimeMs();
}

void TaskManager::onSuspend() {
	_waitTime = getSystemTimeMs();
}

// The time away counts down the hint timer
void TaskManager::onResume() {
	if (_timer != -1 && _waitTime != -1) {
		_timer -= (int)(getSystemTimeMs() - _waitTime);
		_waitTime = -1;
	}
}

void TaskManager::onShow() {
	onResume();
}

// Upgrade 3 is not stored
void TaskManager::setUpgrade(int upgrade) {
	if (upgrade != 3)
		_upgrade = upgrade;
}

void TaskManager::visitScene(int sceneId) {
	if (!isSceneVisited(sceneId))
		_visitedScenes.push_back(sceneId);
}

bool TaskManager::isSceneVisited(int sceneId) const {
	for (int visited : _visitedScenes) {
		if (visited == sceneId)
			return true;
	}
	return false;
}

int TaskManager::getHintUsedNum() const {
	int count = 0;
	for (const Task *task : _tasks)
		count += task->getNumHintsShowing();
	return count;
}

int TaskManager::getHintUsedNumChapter(int chapter) const {
	int count = 0;
	for (const Task *task : _tasks) {
		if (task->_enableChapter == chapter)
			count += task->getNumHintsShowing();
	}
	return count;
}

int TaskManager::getHintUsedNumItem(int chapter, const Common::String &itemFind, const Common::String &itemUsed) const {
	int count = 0;
	for (const Task *task : _tasks) {
		if (task->_enableChapter == chapter)
			count += task->getNumHintsShowing(itemFind, itemUsed);
	}
	return count;
}

// CTaskManager::ShowActiveTaskDialog
void TaskManager::showActiveTaskDialog(bool tutorial) {
	g_ngi->_notebook->setTutorial(tutorial);
	g_ngi->pushScene(SC_NOTEBOOK);
}

// CTaskManager::GetXmlData / SetXmlData (tasks.sav of the original)
void TaskManager::syncGame(Common::Serializer &s) {
	s.syncAsSint32LE(_timer);
	s.syncAsSint32LE(_bonuses);
	s.syncAsSint32LE(_curTime);
	s.syncAsSint32LE(_upgrade);
	int32 waitLow = (int32)(_waitTime & 0xffffffff), waitHigh = (int32)(_waitTime >> 32);
	s.syncAsSint32LE(waitLow);
	s.syncAsSint32LE(waitHigh);
	_waitTime = ((int64)waitHigh << 32) | (uint32)waitLow;
	for (Task *task : _tasks)
		task->syncGame(s);
	uint32 visitedCount = _visitedScenes.size();
	s.syncAsUint32LE(visitedCount);
	_visitedScenes.resize(visitedCount);
	for (int &sceneId : _visitedScenes)
		s.syncAsSint32LE(sceneId);
}

} // End of namespace NGI
