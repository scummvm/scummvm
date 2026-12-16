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
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/ptr.h"
#include "common/str.h"
#include "common/str-array.h"

#include "ngi/gobject.h"

namespace Common {
class Serializer;
}

namespace NGI {

class ObjectIdList;
class XmlNode;

namespace Fullpipe {

class HyperText;

// The task list of 2015 (CTask, CTaskManager, data/tasks.xml): tasks, hints and the hint timer.

/** CHintUpgrade of CTaskManager::SetUpgrade (159398): the bought hint timer */
enum HintUpgrade {
	kHintUpgradeNone = 0,
	kHintUpgradeLevel1 = 1, // 15 minutes
	kHintUpgradeLevel2 = 2, // 5 minutes
	kHintUpgradeNotStored = 3
};

// CTask::HINT
struct TaskHint {
	HyperText *text = nullptr; // +0: deleted by CTask::~CTask
	Common::String textId; // the text of the hint in the container, to make the text again (D6516)
	Common::StringArray itemFind, itemUsed;
	bool showing = false;
	bool blocked = false;
	bool enabled = true;
};

// CScene::Message to the notebook scene (SC_NOTEBOOK)
void notifyNotebook(const char *message, const Common::String &param = Common::String());

class Task {
public:
	// 0 not activated, 1 activated, 2 activated (seen in the notebook, guess), 3 closed
	enum State {
		kStateInactive = 0,
		kStateActivated = 1,
		kStateSeen = 2,
		kStateClosed = 3
	};

	/** CTask::CTask (15E47C) */
	Task();
	/** CTask::~CTask (15E9E4): deletes the texts */
	~Task();
	Task(const Task &) = delete;
	Task &operator=(const Task &) = delete;

	Common::String _id;
	int _state = kStateInactive;
	int _enableChapter = 0;
	int _sceneId = 0;
	Common::String _title;
	HyperText *_text = nullptr; // +20: text_id with its links
	Common::String _textId; // text_id, to make the texts again when the language changes (D6516)
	Common::String _object, _objectState;
	int _objectId = 0;
	int _number = 0;
	Common::Array<TaskHint> _hints;

	/** CTask::Init (15EDE8): the attributes of a TASK, every child of it is a hint */
	bool init(const XmlNode &node, const ObjectIdList &ids);
	/** CTask::LoadParam (158D3C): what tasks.xml changes on a reload, the hints are reset */
	void loadParam(const XmlNode &node);
	void cleanXml() { _number = 0; }
	/** The texts of the task and of its hints again, in the language of the game (D6516) */
	void relocalize();

	/** CTask::GetState (158DD0) */
	int getState() const { return _state; }

	int getNumHints() const { return _hints.size(); }
	int getAvailableHintNum() const;
	int getNumHintsShowing() const;
	int getNumHintsShowing(const Common::String &itemFind, const Common::String &itemUsed) const;
	/** CTask::GetText (158DE0) */
	HyperText *getText() const { return _text; }
	/** CTask::GetHintText (158E50): null when there is no such hint */
	HyperText *getHintText(int index) const;
	bool isHintShowing(int index) const;
	void showHint(int index);
	bool isHintBlocked(int index) const;
	void blockHint(int index);
	void unblockHint(int index);
	bool isHintEnabled(int index) const;
	void enableHint(int index, bool enable);

	void setState(int newState);
	/** CTask::GetXmlData (158B20), SetXmlData (158C98) */
	void getXmlData(Common::String &text) const;
	void setXmlData(const XmlNode &node);
	void syncGame(Common::Serializer &s);
};

class TaskManager : public GObject {
	friend struct NGI::XmlCheck;

public:
	TaskManager();
	~TaskManager() override;

	// CTaskManager::Init: loads tasks.xml, known tasks are reloaded, not duplicated
	bool init(const Common::Path &path, const ObjectIdList &objectIds);
	void clear();
	void cleanXml() override;
	/** CTaskManager::GetSavePath (15BBC8), GetXmlData (159854), SetXmlData (15FC00) */
	Common::String getSavePath(bool temp) override;
	void getXmlData(Common::String &text) override;
	void setXmlData(const XmlNode &node) override;

	uint getNumTasks() const { return _tasks.size(); }
	/** D6516: the texts of every task in the language of the game */
	void relocalize();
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

	// Hint bonuses left: showing a hint costs one, the timer starts when none is left
	int getBonuses() const { return _bonuses; }
	void setBonuses(int bonuses) { _bonuses = bonuses; }

	HintUpgrade getUpgrade() const { return _upgrade; }
	void setUpgrade(HintUpgrade upgrade);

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
	HintUpgrade _upgrade = kHintUpgradeNone;
	int _bonuses = 5;

	int64 getSystemTimeMs() const;
};

} // End of namespace Fullpipe

} // End of namespace NGI

#endif // NGI_TASKMANAGER_H
