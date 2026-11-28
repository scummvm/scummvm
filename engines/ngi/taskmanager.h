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

#ifndef NGI_TASKMANAGER_H
#define NGI_TASKMANAGER_H

#include "common/array.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/str.h"
#include "common/str-array.h"

namespace Common {
class Serializer;
}

namespace NGI {

class ObjectIdList;

// The task list of the 2015 revision (CTask, CTaskManager, data/tasks.xml): what the player has to find, the hints
// of each task and the hint timer. The task and hint texts (CHyperText) and the notebook that shows them
// (CNotebookController) are not ported yet, see the warnings.

// CTask::HINT
struct TaskHint {
	Common::String text;		// text id (STR_...), the original builds a CHyperText from it
	Common::StringArray itemFind, itemUsed;
	bool showing = false;
	bool blocked = false;
	bool enabled = true;
};

class Task {
public:
	// 0 not activated, 1 activated, 2 activated (seen in the notebook, guess), 3 closed
	enum State {
		kStateInactive = 0,
		kStateActivated = 1,
		kStateSeen = 2,
		kStateClosed = 3
	};

	Common::String _id;
	int _state = kStateInactive;
	int _enableChapter = 0;
	int _sceneId = 0;
	Common::String _title;
	Common::String _textId;
	Common::String _object, _objectState;
	int _objectId = 0;
	int _number = 0;
	Common::Array<TaskHint> _hints;

	// CTask::LoadParam: reloads the parameters that tasks.xml changes after the first load
	void loadParam(const Task &source);
	void cleanXml() { _number = 0; }

	int getNumHints() const { return _hints.size(); }
	int getAvailableHintNum() const;
	int getNumHintsShowing() const;
	int getNumHintsShowing(const Common::String &itemFind, const Common::String &itemUsed) const;
	const Common::String &getHintText(int index) const;
	bool isHintShowing(int index) const;
	void showHint(int index);
	bool isHintBlocked(int index) const;
	void blockHint(int index);
	void unblockHint(int index);
	bool isHintEnabled(int index) const;
	void enableHint(int index, bool enable);

	void setState(int newState);
	void syncGame(Common::Serializer &s);
};

class TaskManager {
public:
	TaskManager();
	~TaskManager();

	// CTaskManager::Init: loads tasks.xml, known tasks are reloaded, not duplicated
	bool init(const Common::Path &path, const ObjectIdList &objectIds);
	void clear();
	void cleanXml();

	uint getNumTasks() const { return _tasks.size(); }
	Task *getTask(uint index) const;
	Task *findTask(const Common::String &id) const;
	bool isTaskActivated(const Common::String &id) const;
	bool isTaskClosed(const Common::String &id) const;
	Common::String getLastActiveTask() const;

	void activateTask(Task *task);
	void activateTask(const Common::String &id);
	void activateTaskByObject(uint objectId);
	void deactivateTask(const Common::String &id);
	void activateNextTask();
	void onTaskStateChanged(const Common::String &id);

	// Hint timer, milliseconds; -1 when stopped
	int getTime() const { return _timer; }
	void setTime(int time) { _curTime = _timer = time; }
	void startTimer();
	void stopTimer();
	void onUpdate(uint32 elapsed);
	void onShow();
	void onSuspend();
	void onResume();

	int getUpgrade() const { return _upgrade; }
	void setUpgrade(int upgrade);

	void visitScene(int sceneId);
	bool isSceneVisited(int sceneId) const;

	int getHintUsedNum() const;
	int getHintUsedNumChapter(int chapter) const;
	int getHintUsedNumItem(int chapter, const Common::String &itemFind, const Common::String &itemUsed) const;

	void showActiveTaskDialog(bool tutorial);

	void syncGame(Common::Serializer &s);

private:
	Common::Path _path;
	const ObjectIdList *_objectIds = nullptr; // CIDList, owned by the game project
	Common::Array<Task *> _tasks;
	Common::HashMap<uint, Task *> _tasksByObject;
	Common::Array<int> _visitedScenes;
	int _timer = -1;
	int _curTime = 2700000; // 45 minutes
	int64 _waitTime = -1;
	int _upgrade = 0;
	int _bonuses = 5;

	uint32 getSystemTimeMs() const;
};

// CChapterManager, reduced to the active chapter. The original also updates the achievements and the analytics
// when the chapter changes (CChapterManager::SetActiveChapter, 208 lines, not reviewed yet).
class ChapterManager {
public:
	int getActiveChapter() const { return _activeChapter; }
	void setActiveChapter(int chapter);

private:
	int _activeChapter = 0;
};

} // End of namespace NGI

#endif // NGI_TASKMANAGER_H
