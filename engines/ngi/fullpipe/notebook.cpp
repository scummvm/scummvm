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


#include "common/debug.h"
#include "common/hashmap.h"

#include "ngi/ngi.h"
#include "ngi/gameloader.h"
#include "ngi/objects.h"
#include "ngi/anihandler.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/guimanager.h"
#include "ngi/fullpipe/notebook.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/sound.h"
#include "ngi/fullpipe/taskmanager.h"

namespace NGI {

namespace {

enum {
	kSndFoil = 23541,       // 0x5BF5, scratching
	kSndHintShown = 23540,  // 0x5BF4
	kSndBlocked = 23264,    // 0x5AE0, a blocked hint was touched
	kSndBookmark = 28080,   // 0x6DB0
	kHintX = 479,
	kHintY = 182,
	kHintStep = 110,
	kHintWidth = 230,
	kHintHeight = 90,
	kBookmarkX = 60,
	kBookmarkY = 117,
	kBookmarkStep = 45,
	kPicBook = 23242,          // PIC_INV_BLOKNOT_BG
	kPicBookmarkActive = 23245, // PIC_INV_BOOKMARK_ACT
	kPicBookmark = 23246       // PIC_INV_BOOKMARK_L
};

void warnOnce(const char *what) {
	static Common::HashMap<Common::String, bool> reported;
	if (!reported.contains(what)) {
		reported[what] = true;
		warning("STUB: %s", what);
	}
}

int roundHalfAway(float value) {
	return (int)(value + (value < 0.0f ? -0.5f : 0.5f));
}

} // End of anonymous namespace

Foil::Foil(int x, int y, int width, int height) : _x(x), _y(y) {
	_columns = roundHalfAway(width / (float)kPiece);
	_rows = roundHalfAway(height / (float)kPiece);
	for (int i = 0; i < _columns * _rows; i++) {
		_covered.push_back(true);
		_angles.push_back(g_ngi->_rnd.getRandomNumber(180)); // CFoil: a random angle up to pi
	}
	// The picture of a piece is centered on its cell: the area starts half a piece before the first one
	_area = Common::Rect(x - kPiece / 2, y - kPiece / 2, x + _columns * kPiece + 1, y + _rows * kPiece + 1);
}

bool Foil::hit(Common::Point pos) const {
	return pos.x >= _area.left && pos.x < _area.right && pos.y >= _area.top && pos.y < _area.bottom;
}

void Foil::refresh(bool covered) {
	for (uint i = 0; i < _covered.size(); i++)
		_covered[i] = covered;
}

void Foil::onMouseLKeyDown(Common::Point pos) {
	if (hit(pos))
		_scratching = true;
}

void Foil::onMouseMove(Common::Point pos) {
	if (_scratching)
		cleanPoint(pos.x - _x, pos.y - _y);
}

// CFoil::CleanPoint: the pieces around the pointer (closer than 1.2 pieces) come off
void Foil::cleanPoint(int x, int y) {
	const float cx = roundHalfAway(x / (float)kPiece);
	const float cy = roundHalfAway(y / (float)kPiece);
	for (int i = 0; i < _columns; i++) {
		for (int j = 0; j < _rows; j++) {
			if (sqrtf((cx - i) * (cx - i) + (cy - j) * (cy - j)) >= 1.2f)
				continue;
			const uint index = i + j * _columns;
			if (_covered[index]) {
				Sound *sound = g_ngi->findSound(kSndFoil);
				if (sound && !sound->isPlaying())
					g_ngi->playSound(kSndFoil, 0);
			}
			_covered[index] = false;
		}
	}
}

float Foil::getCleanPercent() const {
	if (_covered.empty())
		return 0.0f;
	int clean = 0;
	for (bool covered : _covered)
		clean += !covered;
	return clean / (float)_covered.size();
}

// CFoil::NextPoint(): a zigzag over the columns
void Foil::nextPoint() {
	_row += (_column & 1) ? -1 : 1;
	if (_rows <= _row || _row < 0) {
		_column++;
		_row = (_column & 1) ? _rows - 1 : 0;
	}
	cleanPoint(kPiece * _column, kPiece * _row);
}

bool Foil::nextPoint(uint32 elapsed) {
	for (_timer += elapsed; _timer > 41; _timer -= 41)
		nextPoint();
	return getCleanPercent() < 1.0f;
}

Notebook::Notebook() {
}

Notebook::~Notebook() {
	clearHints();
}

void Notebook::onSceneInit(Scene &scene) {
	_scene = &scene;
}

void Notebook::play(int soundId) {
	g_ngi->playSound(soundId, 0);
}

void Notebook::setElementVisible(const char *id, bool visible) {
	if (!_scene || !_scene->_guiManager)
		return;
	if (GuiElement *element = _scene->_guiManager->getElement(id)) {
		if (visible)
			element->showAndActivate();
		else
			element->hideAndDeactivate();
	}
}

// TEXT_BONUS and TEXT_BONUS_COUNT of the notebook scene; the count is the bonuses left
void Notebook::setBonusesVisible(bool visible) {
	setElementVisible("TEXT_BONUS", visible);
	setElementVisible("TEXT_BONUS_COUNT", visible);
	if (visible)
		updateBonusCount();
}

void Notebook::updateBonusCount() {
	if (!_scene || !_scene->_guiManager)
		return;
	if (GuiText *count = static_cast<GuiText *>(_scene->_guiManager->getElement("TEXT_BONUS_COUNT")))
		count->setText(Common::String::format("%d", g_ngi->_taskManager->getBonuses()));
}

Task *Notebook::currentTask() const {
	return _current >= 0 && _current < (int)_tasks.size() ? _tasks[_current] : nullptr;
}

bool Notebook::isTimerShowing() const {
	return g_ngi->_taskManager->getTime() != -1;
}

// CNotebookController::SortTasks: the tasks of the active chapter that were started, by their number
void Notebook::sortTasks() {
	_tasks.clear();
	const int chapter = g_ngi->_chapterManager->getActiveChapter();
	for (uint i = 0; i < g_ngi->_taskManager->getNumTasks(); i++) {
		Task *task = g_ngi->_taskManager->getTask(i);
		if (task && task->_enableChapter == chapter && task->_state != 0 && task->_number != -1)
			_tasks.push_back(task);
	}
	for (uint i = 1; i < _tasks.size(); i++) { // stable
		Task *task = _tasks[i];
		uint j = i;
		for (; j > 0 && _tasks[j - 1]->_number > task->_number; j--)
			_tasks[j] = _tasks[j - 1];
		_tasks[j] = task;
	}
}

// CNotebookController::UpdateChapterTasks
void Notebook::updateChapterTasks(const Common::String &taskId) {
	for (const Task *task : _tasks) {
		if (task->_id == taskId)
			return;
	}

	Task *task = g_ngi->_taskManager->findTask(taskId);
	if (task && task->_enableChapter == g_ngi->_chapterManager->getActiveChapter() && task->_state != 0) {
		if (!_tasks.empty())
			task->_number = _tasks.back()->_number + 1;
		_tasks.push_back(task);
	}

	checkAngles();
}

// CNotebookController::UpdateCurrentTask: the first task that is not closed
void Notebook::updateCurrentTask() {
	_current = -1;
	for (uint i = 0; i < _tasks.size(); i++) {
		if (_tasks[i]->_state != Task::kStateClosed) {
			_current = i;
			return;
		}
	}
}

bool Notebook::isExistTask(const Task *task) const {
	for (const Task *known : _tasks) {
		if (known == task)
			return true;
	}
	return false;
}

bool Notebook::isAllTasksClosed() const {
	for (const Task *task : _tasks) {
		if (task->_state != Task::kStateClosed)
			return false;
	}
	return true;
}

// CNotebookController::CheckAngles: the stamp of a closed task is tilted by a random angle that is not close to 0
// and differs by more than 10 degrees from the one before when they lean the same way
void Notebook::checkAngles() {
	if (_tasks.size() < _angles.size())
		_angles.resize(_tasks.size());

	while (_angles.size() < _tasks.size()) {
		float angle;
		for (;;) {
			angle = (float)g_ngi->_rnd.getRandomNumber(59) - 30.0f;
			if (angle >= -5.0f && angle <= 5.0f)
				continue;
			if (_angles.empty())
				break;
			const float previous = _angles.back();
			if ((angle > 0.0f && previous > 0.0f) || (angle < 0.0f && previous < 0.0f)) {
				const float difference = fabsf(fabsf(angle) - fabsf(previous));
				if (difference <= 0.0f || difference > 10.0f)
					break;
				continue;
			}
			break;
		}
		_angles.push_back(angle);
	}
}

void Notebook::clearHints() {
	for (Foil *foil : _foils)
		delete foil;
	_foils.clear();
	_foilHints.clear();
}

// CNotebookController::UpdateHints: a foil over every enabled hint of the current task
void Notebook::updateHints() {
	clearHints();

	if (!sceneTutorial_isCompleted() || _current == -1)
		return;

	const Task *task = currentTask();
	for (int i = 0; task && i < task->getNumHints(); i++) {
		if (!task->isHintEnabled(i))
			continue;
		Foil *foil = new Foil(kHintX, i * kHintStep + kHintY, kHintWidth, kHintHeight);
		foil->refresh(!task->isHintShowing(i));
		_foils.push_back(foil);
		_foilHints.push_back(i);
	}
}

// CNotebookController::BlockHints: the hints that are not shown yet wait for the timer
void Notebook::blockHints() {
	for (Task *task : _tasks) {
		for (int j = 0; j < task->getNumHints(); j++) {
			if (!task->isHintBlocked(j) && !task->isHintShowing(j) && task->_state != Task::kStateClosed)
				task->blockHint(j);
		}
	}
}

// CNotebookController::UnblockNextHint: the timer is over, the next hint of every open task can be shown
void Notebook::unblockNextHint() {
	for (Task *task : _tasks) {
		if (task->_state == Task::kStateClosed)
			continue;
		for (int j = 0; j < task->getNumHints(); j++) {
			if (task->isHintBlocked(j)) {
				task->unblockHint(j);
				break;
			}
		}
	}
}

bool Notebook::checkAutoFoil() const {
	for (const Task *task : _tasks) {
		if (task->getAvailableHintNum() >= 0)
			return true;
	}
	return false;
}

bool Notebook::isFoilHit(Common::Point pos) const {
	const Task *task = currentTask();
	if (!task || _page == kPageCatalog)
		return false;
	if (g_ngi->_taskManager->getTime() != -1 && task->_state != Task::kStateClosed)
		return false;
	for (uint i = 0; i < _foils.size(); i++) {
		if (_foils[i]->hit(pos) && !task->isHintShowing(_foilHints[i]) && !task->isHintBlocked(_foilHints[i]))
			return true;
	}
	return false;
}

// CNotebookController::ShowHint
void Notebook::showHint(int index) {
	Task *task = currentTask();
	if (!task)
		return;

	// The hints cost the achievements ACHIEVEMENT_HELPLESS_CHAPTER_n and ACHIEVEMENT_HELPLESS_FINISH points
	// (CAchievementsManager::BlockActivatingCounter, 50 in chapter 1 and 100 later)
	warnOnce("CAchievementsManager::BlockActivatingCounter: achievements are not ported");
	// (and reports the hint to its analytics)

	task->showHint(index);

	if (task->_state == Task::kStateClosed)
		return;

	TaskManager &tasks = *g_ngi->_taskManager;
	tasks.setBonuses(tasks.getBonuses() - 1);
	play(kSndHintShown);
	if (tasks.getBonuses() > 0) {
		unblockNextHint();
		updateBonusCount();
	} else {
		setBonusesVisible(false);
		tasks.startTimer();
		blockHints();
		showGiveButtonHint(isTimerShowing());
	}
}

// CNotebookController::ShowGiveButtonHint: the button for more hints is offered while the timer runs
void Notebook::showGiveButtonHint(bool timerShowing) {
	const Task *task = currentTask();
	if (!timerShowing || isAllTasksClosed() || !task || task->_state == Task::kStateClosed) {
		setElementVisible("GIVE_HINT", false);
	} else if (_page == kPageTask) {
		setElementVisible("GIVE_HINT", true);
	}
}

// CNotebookController::UpdateBookMarks: the tabs on the left (the dialog draws them) and the buttons
void Notebook::updateBookMarks() {
	// The tabs (PIC_INV_BOOKMARK_L / _ACT) are at x 60 and y 117 + 45 * i
	_bookmarks.clear();
	if (_scene) {
		const PictureObject *normal = _scene->findPictureObjectById(kPicBookmark, 0);
		const PictureObject *active = _scene->findPictureObjectById(kPicBookmarkActive, 0);
		for (uint i = 0; normal && active && i < _tasks.size(); i++) {
			const PictureObject *bookmark = ((int)i == _current && _page == kPageTask) ? active : normal;
			const Dims size = bookmark->getFullSize();
			_bookmarks.push_back(Common::Rect(kBookmarkX, kBookmarkY + kBookmarkStep * i, kBookmarkX + size.x, kBookmarkY + kBookmarkStep * i + size.y));
		}
	}

	showGiveButtonHint(isTimerShowing());

	const Task *task = currentTask();
	if (!_tasks.empty() && _page == kPageTask && _current != -1) {
		const bool showBonuses = g_ngi->_taskManager->getBonuses() > 0 && task && task->_state <= Task::kStateSeen && sceneTutorial_isCompleted();
		setBonusesVisible(showBonuses);
		setElementVisible("BTN_TASK_PREV", true);
		setElementVisible("BTN_TASK_NEXT", true);
	} else {
		setElementVisible("GIVE_HINT", false);
		setBonusesVisible(false);
		const bool paged = _page == kPageCatalog; // the pages of the catalog (CCatalogManager is not ported)
		setElementVisible("BTN_TASK_PREV", paged);
		setElementVisible("BTN_TASK_NEXT", paged);
	}
}

void Notebook::updateBuyPage(int page) {
	if (page == kPageBuy || page == kPageCatalog) {
		warnOnce(page == kPageBuy ? "CNotebookController::ActivateGuiMenuBuy: the hint shop is not ported" :
			"CCatalogManager: the catalog is not ported");
		return;
	}
	_page = page;
	updateBookMarks();
}

void Notebook::onShow() {
	// (the original scrolls the inventory out of the way here, CInventoryController::ScrollOut)
	_current = -1;
	_pressed = false;
	_blinkTimer = -1;
	_pulse = _pulseStep = _pulseWait = 0;
	_blinkStep = 0;
	_closeRequested = false;
	_autoFoil = false;
	_autoFoilHint = -1;

	if (_tutorial) {
		if (!_tasks.empty())
			_current = 0;
		_tutorial = false;
	} else {
		updateCurrentTask();
	}

	updateBookMarks();
	updateHints();
	showGiveButtonHint(isTimerShowing());
	checkAngles();

	// The flashing bookmark of the catalog and the tutorial of the notebook (CheckTutorial, 126 lines) are not ported
	warnOnce("CNotebookController::CheckTutorial and the catalog bookmark are not ported");
}

void Notebook::onHide() {
	// (the original scrolls the inventory back in, hides the catalog and resets the buy page)
	_autoFoil = false;
	_autoFoilHint = -1;
	_page = kPageTask;
}

void Notebook::onUpdate(uint32 elapsed) {
	_pulse += elapsed;
	if (_pulseStep > 3)
		_pulseWait += elapsed;
	if (_pulseWait > 3999) {
		_pulseStep = 0;
		_pulseWait = 0;
	}
	if (_pulse > 999) {
		_pulseStep++;
		if (_pulseStep <= 3)
			_pulse = 0;
	}

	if (_blinkTimer != -1) {
		_blinkTimer += elapsed;
		if (_blinkTimer > 399) {
			int next = 0;
			if (++_blinkStep > 1) {
				_blinkStep = 0;
				next = -1;
			}
			_blinkTimer = next;
		}
	}

	if (_autoFoil)
		removeFoil(elapsed);
}

// CNotebookController::RemoveFoil: the hint is revealed by itself
void Notebook::removeFoil(uint32 elapsed) {
	for (uint i = 0; i < _foilHints.size(); i++) {
		if (_foilHints[i] == _autoFoilHint) {
			if (!_foils[i]->nextPoint(elapsed)) {
				_autoFoil = false;
				showHint(_autoFoilHint);
			}
			return;
		}
	}
	_autoFoil = false;
}

void Notebook::onMessage(const Common::String &name, const Common::String &param) {
	if (name == "TASK_STATE_CHANGED") {
		showGiveButtonHint(isTimerShowing());
		updateChapterTasks(param);
		updateCurrentTask();
		if (isTimerShowing() && !_tasks.empty())
			blockHints();
		if (_open) {
			updateBookMarks();
			updateHints();
		}
	} else if (name == "ACTIVE_CHAPTER_CHANGED") {
		_tasks.clear();
	} else if (name == "TIMER_STOPPED") {
		showGiveButtonHint(isTimerShowing());
		unblockNextHint();
	} else {
		Common::String text = Common::String::format("notebook message %s is not handled", name.c_str());
		warnOnce(text.c_str());
	}
}

void Notebook::onMouseLKeyDown(Common::Point pos) {
	_pressed = true;
	const Task *task = currentTask();
	if (!task || _page == kPageCatalog)
		return;
	if (g_ngi->_taskManager->getTime() != -1 && task->_state != Task::kStateClosed)
		return;
	for (uint i = 0; i < _foils.size(); i++) {
		if (_foils[i]->hit(pos) && !task->isHintShowing(_foilHints[i]) && !task->isHintBlocked(_foilHints[i])) {
			_foils[i]->onMouseLKeyDown(pos);
			return;
		}
	}
}

void Notebook::onMouseMove(Common::Point pos) {
	const Task *task = currentTask();
	if (!task || _page == kPageCatalog)
		return;
	for (uint i = 0; i < _foils.size(); i++) {
		if (!_foils[i]->hit(pos) || task->isHintBlocked(_foilHints[i]))
			continue;
		_foils[i]->onMouseMove(pos);
		if (_pressed && (g_ngi->_taskManager->getTime() == -1 || task->_state == Task::kStateClosed) &&
				_foils[i]->isEnd() && !task->isHintShowing(_foilHints[i]))
			showHint(_foilHints[i]);
		return;
	}
}

void Notebook::onMouseLKeyUp(Common::Point pos) {
	// A click outside of the book closes it
	bool onBook = false;
	if (_scene) {
		PictureObject *book = _scene->findPictureObjectById(kPicBook, 0);
		onBook = book && book->isPointInside(pos.x, pos.y);
	}
	for (uint i = 0; i < _bookmarks.size(); i++)
		onBook |= _bookmarks[i].contains(pos);
	if (!onBook) {
		updateBuyPage(kPageTask);
		_closeRequested = true;
		return;
	}

	for (uint i = 0; i < _bookmarks.size(); i++) {
		if (!_bookmarks[i].contains(pos))
			continue;
		updateBuyPage(kPageTask);
		play(kSndBookmark);
		if ((int)i != _current) {
			_current = i;
			updateHints();
			showGiveButtonHint(isTimerShowing());
			updateBookMarks();
		}
		_pressed = false;
		return;
	}

	if (_page != kPageCatalog) {
		warnOnce("CHyperText::OnMouseUp: the links of the task texts are not ported");
		const Task *task = currentTask();
		for (uint i = 0; task && i < _foils.size(); i++) {
			if (_foils[i]->hit(pos) && !task->isHintShowing(_foilHints[i])) {
				_foils[i]->onMouseLKeyUp();
				if (task->isHintBlocked(_foilHints[i])) {
					play(kSndBlocked);
					if (isTimerShowing())
						_blinkTimer = 0;
					break;
				}
			}
		}
	}
	_pressed = false;
}

// CNotebookController::OnGuiEvent: the buttons of the notebook
void Notebook::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;

	if (id == "GIVE_HINT") {
		updateBuyPage(kPageBuy);
	} else if (id == "BTN_TASK_PREV" || id == "BTN_TASK_NEXT") {
		if (_page == kPageCatalog) {
			warnOnce("CCatalogManager::PrevPage/NextPage: the catalog is not ported");
			return;
		}
		if (_tasks.empty())
			return;
		if (id == "BTN_TASK_PREV") {
			if (--_current < 0)
				_current = _tasks.size() - 1;
		} else if (++_current >= (int)_tasks.size()) {
			_current = 0;
		}
		updateBookMarks();
		updateHints();
	} else if (id == "BTN_MENU_BAY_BACK" || id == "BTN_MENU_BAY_1" || id == "BTN_MENU_BAY_2" || id == "BTN_MENU_BAY_3") {
		warnOnce("CNotebookController::OnBuyButtonPressed: purchases of hints are not ported");
	} else if (id == "BTN_MARK_CATALOG") {
		updateBuyPage(kPageCatalog);
	} else if (id == "BTN_SC_NOTEBOOK_CLOSE") {
		updateBuyPage(kPageTask);
		_closeRequested = true;
	}
}

} // End of namespace NGI
