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
#include "common/serializer.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/pathmanager.h"
#include "ngi/xmlwriter.h"
#include "ngi/debugger.h"
#include "ngi/gameloader.h"
#include "ngi/objects.h"
#include "ngi/anihandler.h"
#include "ngi/scene.h"
#include "ngi/xmlnode.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/hypertext.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"

namespace NGI {

namespace Fullpipe {

namespace {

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

// PP_GetLang: the Russian hints have their own font
HyperText *createHintText(const Common::String &textId) {
	if (g_ngi->getResourceLocale() == Common::String("ru"))
		return createHyperText("task_dlg_19.fnt", "task_dlg_19_red.fnt", textId);
	return createHyperText("task_dlg_17_smile.fnt", "task_dlg_17_smile_red.fnt", textId);
}

// PP_Split (EBF98) at a space: an empty text has no part, else every part, the empty ones too
void splitWords(const Common::String &text, Common::StringArray &words) {
	if (text.empty())
		return;
	uint start = 0;
	for (uint i = 0; i < text.size(); i++) {
		if (text[i] == ' ') {
			words.push_back(Common::String(text.c_str() + start, i - start));
			start = i + 1;
		}
	}
	words.push_back(Common::String(text.c_str() + start, text.size() - start));
}

} // End of anonymous namespace

// FindScene(0x2715) and CScene::Message, as every sender of the original does
void notifyNotebook(const char *message, const Common::String &param) {
	g_ngi->findScene(SC_NOTEBOOK)->message(message, param, nullptr);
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

// CTask::Init (15EDE8)
bool Task::init(const XmlNode &node, const ObjectIdList &ids) {
	_id = node.attrStr("id", "");
	_sceneId = ids.find(node.attrStr("scene", ""));
	_state = node.attrInt("state", 0);
	_title = node.attrStr("title", "");
	_textId = node.attrStr("text_id", "");
	_text = createHyperText("task_dlg_25.fnt", "task_dlg_25_red.fnt", _textId);
	_object = node.attrStr("object", "");
	_objectState = node.attrStr("obj_state", "");
	_enableChapter = node.attrInt("enableChapter", 0);
	if (node.checkAttr("objId"))
		_objectId = ids.find(node.attrStr("objId", ""));

	for (uint i = 0; i < node.childCount(); i++) {
		TaskHint hint;
		hint.blocked = i != 0; // only the first hint can be shown at once
		hint.enabled = node[i].attrBool("enabled", true);
		hint.textId = node[i].attrStr("text", "");
		hint.text = createHintText(hint.textId);
		splitWords(node[i].attrStr("itemFind", ""), hint.itemFind);
		splitWords(node[i].attrStr("itemUsed", ""), hint.itemUsed);
		_hints.push_back(hint);
	}
	return true;
}

// D6516: not in the original; the hints have the font of the language
void Task::relocalize() {
	delete _text;
	_text = createHyperText("task_dlg_25.fnt", "task_dlg_25_red.fnt", _textId);
	for (TaskHint &hint : _hints) {
		delete hint.text;
		hint.text = createHintText(hint.textId);
	}
}

void TaskManager::relocalize() {
	for (Task *task : _tasks)
		task->relocalize();
}

// CTask::LoadParam (158D3C)
void Task::loadParam(const XmlNode &node) {
	_state = node.attrInt("state", 0);
	_title = node.attrStr("title", "");
	_enableChapter = node.attrInt("enableChapter", 0);
	for (uint i = 0; i < _hints.size(); i++) {
		_hints[i].showing = false;
		_hints[i].blocked = i != 0;
		// the original reads the child of a missing node as well
		if (i < node.childCount())
			_hints[i].enabled = node[i].attrBool("enabled", true);
	}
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

// CTask::SetState (15A434)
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
	if (_state != oldState)
		g_ngi->_taskManager->onTaskStateChanged(_id);
}

// CTask::GetXmlData (158B20)
void Task::getXmlData(Common::String &text) const {
	xmlOpenNodeWithAttr(text, "TASK");
	xmlSerializeU32(text, "curState", _state);
	xmlSerializeInt(text, "number", _number);
	xmlStartChildren(text);
	for (const TaskHint &hint : _hints) {
		xmlOpenNodeWithAttr(text, "HINT");
		xmlSerializeInt(text, "showing", hint.showing);
		xmlSerializeInt(text, "blocked", hint.blocked);
		xmlSerializeInt(text, "enabled", hint.enabled);
		xmlCloseNodeWithAttr(text);
	}
	xmlCloseNode(text, "TASK");
}

// CTask::SetXmlData (158C98): the children are the hints, in their order
void Task::setXmlData(const XmlNode &node) {
	_state = node.attrInt("curState", 0);
	_number = node.attrInt("number", 0);
	for (uint i = 0; i < node.childCount(); i++) {
		_hints[i].showing = node[i].attrBool("showing", false);
		_hints[i].blocked = node[i].attrBool("blocked", false);
		_hints[i].enabled = node[i].attrBool("enabled", false);
	}
}

// the part of the ScummVM savegame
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

	Common::ScopedPtr<XmlNode> document(loadXmlDocument(SearchMan.createReadStreamForMember(path), path.toString()));
	if (!document)
		return false;

	const XmlNode &tasks = *document->first();
	for (uint i = 0; i < tasks.childCount(); i++) {
		if (tasks[i].name() != "TASK")
			continue;
		Task *task = findTask(Common::String(tasks[i].attrStr("id", "")));
		if (task) {
			task->loadParam(tasks[i]);
		} else {
			task = new Task();
			if (!task->init(tasks[i], objectIds)) {
				delete task;
				continue;
			}
			_tasks.push_back(task);
		}
		if (tasks[i].checkAttr("objId")) {
			// std::map insert: the first task of an object stays
			const uint objectId = objectIds.find(tasks[i].attrStr("objId", ""));
			if (!_tasksByObject.contains(objectId))
				_tasksByObject[objectId] = task;
		}
	}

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

// CTaskManager::ActivateTask(CTask *) (15A958)
void TaskManager::activateTask(Task *task) {
	if (!task)
		return;

	if (isTaskActivated(task->_id)) {
		Notebook *notebook = static_cast<Notebook *>(g_ngi->findScene(SC_NOTEBOOK)->_controller.get());
		if (notebook && !notebook->isExistTask(task))
			onTaskStateChanged(task->_id);
		return;
	}

	if (g_ngi->_chapterManager->getActiveChapter() != task->_enableChapter)
		task->_number = -1;
	task->setState(Task::kStateActivated);
}

void TaskManager::activateTask(const Common::String &id) {
	activateTask(findTask(id));
}

// CTaskManager::ActivateTask(uint) (15AA1A): the task bound to a map object (objId of tasks.xml)
void TaskManager::activateTaskByObject(uint objectId) {
	if (_tasksByObject.contains(objectId))
		activateTask(_tasksByObject[objectId]);
}

// CTaskManager::DeactivateTask (15AA68): closes the task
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
	while (i < _tasks.size() && _tasks[i]->getState() != Task::kStateInactive)
		i++;
	if (i < _tasks.size()) {
		g_ngi->_chapterManager->setActiveChapter(_tasks[i]->_enableChapter);
		_tasks[i]->setState(Task::kStateActivated);
	}
	for (int j = (int)i - 1; j >= 0; j--) {
		if (_tasks[j]->getState() == Task::kStateSeen || _tasks[j]->getState() == Task::kStateActivated)
			_tasks[j]->setState(Task::kStateClosed);
	}
}

// CTaskManager::OnTaskStateChanged (1592D4)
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
		case kHintUpgradeNone:
			_curTime = 2700000; // 45 minutes
			break;
		case kHintUpgradeLevel1:
			_curTime = 900000; // 15 minutes
			break;
		case kHintUpgradeLevel2:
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

// PP_i64GetSecsFromDate (EBE30): the seconds since year 0 of the date, leap years as the original
static int64 secsFromDate(int year, int month, int day, int hour, int minute, int second) {
	int monthDays[11] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30 };
	int64 centuries = 0;
	int64 leapCenturies = 0;
	if (year <= 1600) {
		if ((year & 3) == 0)
			monthDays[1] = 29;
	} else {
		centuries = (year - 1600) / 100;
		leapCenturies = centuries >> 2;
		if (year % 100 != 0) {
			if ((year & 3) == 0)
				monthDays[1] = 29;
		} else if (year % 400 == 0) {
			monthDays[1] = 29;
		}
	}
	int64 secs = 86400 * (year / 4 + 365LL * year - centuries + leapCenturies);
	for (int i = 0; i < month - 1; i++)
		secs += 86400LL * monthDays[i];
	return 60LL * minute + secs + 86400LL * day + 3600LL * hour + second;
}

// CTaskManager::GetSystemTimeInMSeconds (159400): PP_GetSystemTime (E8720) is local time, hour + 2
int64 TaskManager::getSystemTimeMs() const {
	TimeDate date;
	g_system->getTimeAndDate(date, true);
	return 1000 * secsFromDate(date.tm_year + 1900, date.tm_mon + 1, date.tm_mday, date.tm_hour + 2, date.tm_min, date.tm_sec);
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
void TaskManager::setUpgrade(HintUpgrade upgrade) {
	if (upgrade != kHintUpgradeNotStored)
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
	static_cast<Notebook *>(g_ngi->findScene(SC_NOTEBOOK)->_controller.get())->setTutorial(tutorial);
	g_ngi->pushScene(SC_NOTEBOOK);
}

// CTaskManager::GetSavePath (15BBC8)
Common::String TaskManager::getSavePath(bool temp) {
	return PathManager::savePath(temp) + "/tasks.sav";
}

// CTaskManager::GetXmlData (159854)
void TaskManager::getXmlData(Common::String &text) {
	xmlOpenNodeWithAttr(text, "TASKS");
	xmlSerializeInt(text, "timer", _timer);
	xmlSerializeInt(text, "bonuses", _bonuses);
	xmlSerializeInt64(text, "waitTime", _waitTime);
	xmlSerializeInt(text, "curTime", _curTime);
	xmlSerializeInt(text, "upgrade", _upgrade);
	xmlStartChildren(text);
	for (const Task *task : _tasks)
		task->getXmlData(text);
	xmlOpenNodeWithAttr(text, "VISITED_SCENES");
	xmlStartChildren(text);
	for (int sceneId : _visitedScenes) {
		xmlOpenNodeWithAttr(text, "SCENE");
		xmlSerializeString(text, "sceneId", g_ngi->_gameProject->_objectIds.findName(sceneId));
		xmlCloseNodeWithAttr(text);
	}
	xmlCloseNode(text, "VISITED_SCENES");
	xmlCloseNode(text, "TASKS");
}

// CTaskManager::SetXmlData (15FC00): the TASK children are in the order of the tasks
void TaskManager::setXmlData(const XmlNode &node) {
	_timer = node.attrInt("timer", -1);
	_bonuses = node.attrInt("bonuses", 5);
	_curTime = node.attrInt("curTime", 2700000);
	_waitTime = node.attrInt64("waitTime", -1);
	_upgrade = static_cast<HintUpgrade>(node.attrInt("upgrade", kHintUpgradeNone));
	for (uint i = 0; i < node.childCount(); i++) {
		const XmlNode &child = node[i];
		if (child.name() == "TASK") {
			_tasks[i]->setXmlData(child);
		} else if (child.name() == "VISITED_SCENES") {
			for (uint j = 0; j < child.childCount(); j++)
				visitScene(g_ngi->_gameProject->_objectIds.find(child[j].attrStr("sceneId", "")));
		}
	}
	static_cast<Notebook *>(g_ngi->findScene(SC_NOTEBOOK)->_controller.get())->sortTasks();
}

// the part of the ScummVM savegame
void TaskManager::syncGame(Common::Serializer &s) {
	s.syncAsSint32LE(_timer);
	s.syncAsSint32LE(_bonuses);
	s.syncAsSint32LE(_curTime);
	int32 upgrade = _upgrade;
	s.syncAsSint32LE(upgrade);
	_upgrade = static_cast<HintUpgrade>(upgrade);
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

	// CTaskManager::SetXmlData (15FC00) ends with CNotebookController::SortTasks
	if (s.isLoading())
		static_cast<Notebook *>(g_ngi->findScene(SC_NOTEBOOK)->_controller.get())->sortTasks();
}

} // End of namespace Fullpipe

} // End of namespace NGI
