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
#include "ngi/debugger.h"
#include "ngi/gameloader.h"
#include "ngi/objects.h"
#include "ngi/anihandler.h"
#include "ngi/fullpipe/mobile/achievements.h"
#include "ngi/fullpipe/mobile/arcadeinterface.h"
#include "ngi/fullpipe/mobile/catalog.h"
#include "ngi/fullpipe/mobile/settings.h"
#include "ngi/behavior.h"
#include "ngi/input.h"
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/fullpipe/mobile/chaptermanager.h"
#include "ngi/fullpipe/mobile/hypertext.h"
#include "ngi/fullpipe/mobile/inventorycontroller.h"
#include "ngi/guimanager.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/fullpipe/mobile/notebook.h"
#include "ngi/scene.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/sound.h"
#include "ngi/fullpipe/mobile/platformservices.h"
#include "ngi/fullpipe/mobile/taskmanager.h"
#include "ngi/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace {

enum {
	kSndFoil = 23541,       // 0x5BF5, scratching
	kSndHintShown = 23540,  // 0x5BF4
	kSndBlocked = 23264,    // 0x5AE0, a blocked hint was touched
	kSndBookmark = 28080,   // 0x6DB0
	kHintX = 477,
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

enum {
	kPicStamp = 23244,        // PIC_INV_COMPL_TASK_P: the "completed" stamp, tilted
	kPicCheck = 23243,        // PIC_INV_COMPL_TASK: the check mark on the bookmark of a closed task
	kPicBookmarkGreen = 23247, // PIC_INV_BOOKMARK_G
	kPicScratchText = 23261,  // PIC_FOLGA_TEXT
	kPicScratchAlpha = 23262, // PIC_FOLGA_TEXT_ALPHA
	kPicBlocked = 23263,      // PIC_HINT_BLOCKED
	kPicFoil = 23265,         // PIC_TASK_FOIL
	kPicFoilBack = 23266,     // PIC_TASK_FOIL_BACK
	kPicLine = 23271          // PIC_TASK_LINE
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

// CFoil::CFoil (1512A8)
Foil::Foil(float x, float y, float width, float height) : _x(x), _y(y) {
	_columns = static_cast<float>(roundHalfAway(width / 18.0f));
	_rows = static_cast<float>(roundHalfAway(height / 18.0f));
	Scene *scene = g_ngi->findScene(SC_NOTEBOOK);
	_piece = scene ? scene->findPictureObjectById(kPicFoil, 0) : nullptr;
	const Vector2 size = _piece ? _piece->getSizeF() : Vector2();
	_halfWidth = size.x * 0.5f;
	_halfHeight = size.y * 0.5f;
	_back = scene ? scene->findPictureObjectById(kPicFoilBack, 0) : nullptr;
	for (int i = 0; static_cast<float>(i) < _columns * _rows; i++) {
		_covered.push_back(true);
		_angles.push_back(static_cast<float>((static_cast<float>(g_ngi->_rnd.getRandomNumber(0x7FFFFFFF)) * 4.656613e-10f) * M_PI));
	}
	_left = x - _halfWidth;
	_top = y - _halfHeight;
	_right = x + _columns * 18.0f;
	_bottom = y + _rows * 18.0f;
}

// CFoil::Hit (150B8A)
bool Foil::hit(float x, float y) const {
	return x >= _left && x <= _right && y >= _top && y <= _bottom;
}

void Foil::refresh(bool covered) {
	for (uint i = 0; i < _covered.size(); i++)
		_covered[i] = covered;
}

// CFoil::OnMouseLKeyDown (150B4A)
void Foil::onMouseLKeyDown(float x, float y) {
	if (x >= _left && x <= _right && y >= _top && y <= _bottom)
		_scratching = true;
}

// CFoil::OnMouseMove (150FB8)
void Foil::onMouseMove(float x, float y) {
	if (_scratching)
		cleanPoint(x - _x, y - _y);
}

// CFoil::CleanPoint (150DF8): the pieces closer than 1.2 pieces to the pointer come off
void Foil::cleanPoint(float x, float y) {
	const float cx = static_cast<float>(roundHalfAway(x / 18.0f));
	const float cy = static_cast<float>(roundHalfAway(y / 18.0f));
	for (int i = 0; static_cast<float>(i) < _columns; i++) {
		for (int j = 0; static_cast<float>(j) < _rows; j++) {
			if (!(sqrtf((cx - i) * (cx - i) + (cy - j) * (cy - j)) < 1.2f))
				continue;
			const uint index = static_cast<uint>(i + j * _columns);
			if (_covered[index]) {
				if (!g_ngi->_soundManager.isPlayed(kSndFoil, 0))
					g_ngi->_soundManager.play(kSndFoil, 0, -1.0f, -1.0f, 0);
			}
			_covered[index] = false;
		}
	}
}

float Foil::getCleanPercent() const {
	int clean = 0;
	for (bool covered : _covered)
		clean += !covered;
	return clean / (float)_covered.size();
}

// CFoil::NextPoint (150FE6): a zigzag over the columns
void Foil::nextPoint() {
	_row += (static_cast<int>(_column) & 1) ? -1.0f : 1.0f;
	if (_rows <= _row || _row < 0.0f) {
		_column += 1.0f;
		_row = (static_cast<int>(_column) & 1) ? _rows - 1.0f : 0.0f;
	}
	cleanPoint(18.0f * _column, 18.0f * _row);
}

bool Foil::nextPoint(uint32 elapsed) {
	for (_timer += elapsed; _timer > 41; _timer -= 41)
		nextPoint();
	return getCleanPercent() < 1.0f;
}

// CNotebookController::CNotebookController: the controller is also the notebook of the engine
Notebook::Notebook(int sceneId) : ISceneController(sceneId) {
	g_ngi->_notebook = this;
	g_ngi->getFont("dlg.xml"); // +40
	_headingFont = g_ngi->getFont("task_dlg_29.fnt");
	_font = g_ngi->getFont("task_dlg_25.fnt");
	g_ngi->getFont("task_dlg_24.fnt"); // +52
	g_ngi->getFont("task_dlg_19.fnt"); // +64
	_bookmarkFont = g_ngi->getFont("task_dlg_17.fnt");
	_bookmarkLabelFont = g_ngi->getFont("task_dlg_16.fnt");
}

Notebook::~Notebook() {
	clearHints();
	if (g_ngi->_catalogManager)
		g_ngi->_catalogManager->clear();
	if (g_ngi->_notebook == this)
		g_ngi->_notebook = nullptr;
}

// CNotebookController::OnSceneInit (15BCB8)
void Notebook::onSceneInit() {
	_picCheck = _scene->findPictureObjectById(kPicCheck, 0);
	_picStamp = _scene->findPictureObjectById(kPicStamp, 0);
	_picScratchText = _scene->findPictureObjectById(kPicScratchText, 0);
	_picScratchAlpha = _scene->findPictureObjectById(kPicScratchAlpha, 0);
	_picBlocked = _scene->findPictureObjectById(kPicBlocked, 0);
	_picLine = _scene->findPictureObjectById(kPicLine, 0);
	_textBonus = _scene->_guiManager->getElement("TEXT_BONUS");
	_textBonusCount = _scene->_guiManager->getElement("TEXT_BONUS_COUNT");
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

GuiElement *Notebook::guiElement(const char *id) const {
	return _scene->_guiManager->getElement(id);
}

// FindAniObject(ANI_MARK_CATALOG)->SetStatic
void Notebook::setCatalogMark(int staticId) {
	if (AniObject *mark = _scene->findAniObjectById(ANI_MARK_CATALOG, 0))
		mark->setStatic(staticId, false);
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

// CNotebookController::CleanXml (1590C8); the +192 (the purchase) is not ported
void Notebook::cleanXml() {
	_tasks.clear();
	_bookmarks.clear(); // ClearBookmarks (15905C)
	clearHints();
	_tutorialId = "TUTORIAL_USE_TASK";
	_purchaseNum = -1;
}

// CNotebookController::OnPurchaseCompleted (159B2C)
void Notebook::onPurchaseCompleted(const Common::String &productId, bool showInfo) {
	const int num = g_ngi->settings().getAdditionalPurchaseNum(productId);
	if (num > _purchaseNum) {
		_purchaseNum = num;
		_showPurchaseInfo = showInfo;
	}
}

// CNotebookController::SortTasks (15FB40): pushes the started tasks of the chapter, sorts by number
void Notebook::sortTasks() {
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
	if (task && task->_enableChapter == g_ngi->_chapterManager->getActiveChapter() && task->getState() != Task::kStateInactive) {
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

// CNotebookController::CheckAngles: a closed task's stamp gets a random tilt away from 0
// and differs by more than 10 degrees from the one before when they lean the same way
void Notebook::checkAngles() {
	if (_tasks.size() < _angles.size())
		_angles.clear();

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

	if (!g_ngi->_tutorialManager->isTutorialCompleted() || _current == -1)
		return;

	const Task *task = currentTask();
	for (int i = 0; task && i < task->getNumHints(); i++) {
		if (!task->isHintEnabled(i))
			continue;
		Foil *foil = new Foil(kHintX, i * kHintStep + kHintY, kHintWidth, kHintHeight);
		foil->refresh(!task->isHintShowing(i));
		_foils.push_back(foil);
		_foilHints.push_back(task->getHintText(i));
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

// CNotebookController::UnblockNextHint: timer over, the next hint of every open task is allowed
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

// CNotebookController::SetAutoFoil (15DF54): the hint of a task that is free to scratch itself
void Notebook::setAutoFoil() {
	warning("STUB/untested: CNotebookController::SetAutoFoil");
	_autoFoilHint = _tasks[_current]->getAvailableHintNum();
	if (_autoFoilHint < 0) {
		for (uint i = 0; i < _tasks.size(); i++) {
			if (_tasks[i]->getAvailableHintNum() >= 0) {
				_autoFoilHint = _tasks[i]->getAvailableHintNum();
				_current = i;
				updateBookMarks();
				updateHints();
				break;
			}
		}
	}
	if (_autoFoilHint >= 0) {
		_autoFoil = true;
		g_ngi->_tutorialManager->findTutorial("EXTRA_TUTORIAL_SEE_HELP")->setState(4);
	}
}

bool Notebook::checkAutoFoil() const {
	for (const Task *task : _tasks) {
		if (task->getAvailableHintNum() >= 0)
			return true;
	}
	return false;
}

bool Notebook::isFoilHit(float x, float y) const {
	const Task *task = currentTask();
	if (!task || _page == kPageCatalog)
		return false;
	if (g_ngi->_taskManager->getTime() != -1 && task->_state != Task::kStateClosed)
		return false;
	for (uint i = 0; i < _foils.size(); i++) {
		if (_foils[i]->hit(x, y) && !task->isHintShowing(i) && !task->isHintBlocked(i))
			return true;
	}
	return false;
}

// CNotebookController::ShowHint
void Notebook::showHint(int index) {
	Task *task = currentTask();
	if (!task)
		return;

	// the hints cost ACHIEVEMENT_HELPLESS_CHAPTER_n / _FINISH points (50 or 100)
	const int chapter = g_ngi->_chapterManager->getActiveChapter();
	const int blocked = chapter == 1 ? 50 : 100;
	g_ngi->_achievementsManager->blockActivatingCounter(Common::String::format("ACHIEVEMENT_HELPLESS_CHAPTER_%d", chapter), blocked);
	g_ngi->_achievementsManager->blockActivatingCounter("ACHIEVEMENT_HELPLESS_FINISH", blocked);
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
		_textBonus->hide();
		_textBonusCount->hide();
		tasks.startTimer();
		blockHints();
		showGiveButtonHint(isTimerShowing());
	}
}

// CNotebookController::ShowGiveButtonHint (15C294): offered while the hint timer runs
void Notebook::showGiveButtonHint(bool timerShowing) {
	if (!timerShowing || isAllTasksClosed() || _current == -1 || _tasks[_current]->getState() == Task::kStateClosed) {
		_scene->_guiManager->getElement("GIVE_HINT")->deactivate();
		_scene->_guiManager->getElement("GIVE_HINT")->hide();
	} else if (_page != kPageBuy && _page != kPageCatalog) {
		_scene->_guiManager->getElement("GIVE_HINT")->activate();
		_scene->_guiManager->getElement("GIVE_HINT")->show();
	}
}

// CNotebookController::UpdateBookMarks: the left tabs (drawn by the dialog) and the buttons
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
	if (!_tasks.empty() && _page != kPageBuy && _page != kPageCatalog && _current != -1) {
		g_ngi->_catalogManager->hide();
		const bool showBonuses = g_ngi->_taskManager->getBonuses() > 0 && task && task->_state <= Task::kStateSeen && g_ngi->_tutorialManager->isTutorialCompleted();
		setBonusesVisible(showBonuses);
		guiElement("BTN_TASK_PREV")->activate();
		guiElement("BTN_TASK_PREV")->show();
		guiElement("BTN_TASK_NEXT")->activate();
		guiElement("BTN_TASK_NEXT")->show();
	} else {
		setElementVisible("GIVE_HINT", false);
		setBonusesVisible(false);
		if (!g_ngi->_catalogManager->isPageShown()) {
			guiElement("BTN_TASK_PREV")->deactivate();
			guiElement("BTN_TASK_PREV")->hide();
			guiElement("BTN_TASK_NEXT")->deactivate();
			guiElement("BTN_TASK_NEXT")->hide();
		}
	}
	// the arrows only belong to the pages of the catalog (CCatalogManager::ShowPage)
	guiElement("BTN_TASK_PREV")->deactivate();
	guiElement("BTN_TASK_PREV")->hide();
	guiElement("BTN_TASK_NEXT")->deactivate();
	guiElement("BTN_TASK_NEXT")->hide();
}

// CNotebookController::UpdateBuyPage (15D308)
void Notebook::updateBuyPage(int page) {
	if (page == kPageBuy)
		warnOnce("STUB/untested: CNotebookController::UpdateBuyPage: the buttons of the hint shop only show the Not implemented box");
	if (page == kPageCatalog)
		g_ngi->_catalogManager->setOpenedByCommand(false);
	_page = page;
	activateGuiMenuBuy(page == kPageBuy);
	updateBookMarks();
}

// CNotebookController::ActivateGuiMenuBuy (15BD70)
void Notebook::activateGuiMenuBuy(bool buy) {
	static const char *const buttons[] = { "BTN_MENU_BAY_BACK", "BTN_MENU_BAY_1", "BTN_MENU_BAY_2", "BTN_MENU_BAY_3" };
	for (const char *button : buttons) {
		if (buy) {
			guiElement(button)->activate();
			guiElement(button)->show();
		} else {
			guiElement(button)->deactivate();
			guiElement(button)->hide();
		}
	}
	const int upgrade = g_ngi->_taskManager->getUpgrade();
	if (upgrade == 1) {
		guiElement("BTN_MENU_BAY_1")->deactivate();
		guiElement("BTN_MENU_BAY_1")->hide();
		guiElement("BTN_MENU_BAY_2")->setPos(460, 190);
		guiElement("BTN_MENU_BAY_3")->setPos(460, 295);
	}
	if (upgrade == 2) {
		guiElement("BTN_MENU_BAY_1")->deactivate();
		guiElement("BTN_MENU_BAY_1")->hide();
		guiElement("BTN_MENU_BAY_2")->deactivate();
		guiElement("BTN_MENU_BAY_2")->hide();
		guiElement("BTN_MENU_BAY_3")->setPos(460, 190);
	}
}

void Notebook::onShow() {
	// the texts (CTextContainer)
	_russian = g_ngi->getResourceLocale() == Common::String("ru");
	const Common::Path directory(Common::String("data/res_") + g_ngi->getResourceLocale());
	if (!_texts.load(directory))
		warning("Could not load the texts of the notebook");

	static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->scrollOut();
	_current = -1;
	_pressed = false;
	_blinkTimer = -1;
	_pulse = _pulseStep = _pulseWait = 0;
	_blinkStep = 0;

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

	// CSettings::GetIsCompleted is not ported, the catalog bookmark follows the tutorials
	warnOnce("CSettings::GetIsCompleted: the settings are not ported (the catalog bookmark follows the tutorials)");
	AniObject *catalog = _scene->findAniObjectById(ANI_MARK_CATALOG, 0);
	if (g_ngi->_tutorialManager->isTutorialCompleted())
		catalog->_flags |= 4; // the visible flag (+8 & 1 of the original)
	else
		catalog->_flags &= ~4;
	// ("1st_run_press_note" is an event of the analytics of the original)
	if (!g_ngi->_tutorialManager->isActive() && _tutorialId != "EXTRA_TUTORIAL_SEE_HELP" && _tutorialId != "EXTRA_TUTORIAL_SEE_EXTRA_HELP" && _tutorialId != "UNDEF")
		_tutorialId = "AFTER_TUTORIAL_SEE_ALL_TASKS";
	checkTutorial();
	if (g_ngi->_taskManager->getBonuses() > 0)
		static_cast<GuiText *>(_textBonusCount)->setText(Common::String::format("%d", g_ngi->_taskManager->getBonuses()));
}

// CNotebookController::CheckTutorial (15B604)
void Notebook::checkTutorial() {
	TutorialManager *manager = g_ngi->_tutorialManager.get();
	const bool running = manager->isActive() || _tutorialId == "EXTRA_TUTORIAL_SEE_HELP" || _tutorialId == "AFTER_TUTORIAL_SEE_ALL_TASKS" ||
		_tutorialId == "EXTRA_TUTORIAL_SEE_EXTRA_HELP";
	if (!running || _tutorialId == "UNDEF" || g_ngi->_sceneStack.size() != 2)
		return;
	if (manager->activateTutorial(_tutorialId))
		return;
	const Common::String previous = _tutorialId;
	if (_tutorialId == "TUTORIAL_USE_TASK") {
		_tutorialId = "AFTER_TUTORIAL_USE_TASK";
		g_ngi->popScene();
	} else if (_tutorialId == "AFTER_TUTORIAL_USE_TASK") {
		_tutorialId = "TUTORIAL_SEE_COMPLETE_TASK";
	} else if (_tutorialId == "TUTORIAL_SEE_COMPLETE_TASK") {
		_tutorialId = "TUTORIAL_SEE_ALL_TASKS";
	} else if (_tutorialId == "TUTORIAL_SEE_ALL_TASKS") {
		_tutorialId = "AFTER_TUTORIAL_SEE_ALL_TASKS";
		g_ngi->popScene();
	} else if (_tutorialId == "AFTER_TUTORIAL_SEE_ALL_TASKS") {
		// a hint is not scratched yet: the player is shown where the help is
		if (_current != -1 && _tasks[_current]->_state != Task::kStateClosed) {
			for (Foil *foil : _foils) {
				if (!foil->isEnd())
					_tutorialId = "EXTRA_TUTORIAL_SEE_HELP";
			}
		}
	} else if (_tutorialId == "EXTRA_TUTORIAL_SEE_HELP") {
		if (_current == -1 || !isTimerShowing())
			return;
		if (_tasks[_current]->_state != Task::kStateClosed) {
			bool stopped = true;
			for (Foil *foil : _foils)
				stopped = stopped && foil->isStopped();
			if (!stopped)
				return;
		}
		if (g_ngi->_soundManager.isPlayed(SND_CMN_082, 0))
			return;
		_tutorialId = "EXTRA_TUTORIAL_SEE_EXTRA_HELP";
	} else {
		_tutorialId = "UNDEF";
	}
	if (previous != _tutorialId)
		checkTutorial();
}

// CNotebookController::IsBookMarksHit (158FD4): hit test on the bookmark pictures
bool Notebook::isBookMarksHit(Common::Point pos) const {
	for (const Common::Rect &bookmark : _bookmarks) {
		if (bookmark.contains(pos))
			return true;
	}
	return false;
}

void Notebook::onHide() {
	const ArcadeInterface::State arcade = g_ngi->arcadeInterface().getState();
	if (arcade != ArcadeInterface::kShown && arcade != ArcadeInterface::kScrollingIn)
		static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->scrollIn();
	g_ngi->_catalogManager->hide();
	updateBuyPage(kPageTask);
	setCatalogMark(ST_MARK_CATALOG);
	// the notebook button of the inventory is released: PIC_INV_TASK shows, PIC_INV_TASK_PRESSED hides
	g_ngi->_inventory->_guiManager->getElement("PIC_INV_TASK")->show();
	g_ngi->_inventory->_guiManager->getElement("PIC_INV_TASK_PRESSED")->hide();
	_autoFoil = false;
	_autoFoilHint = -1;
}

void Notebook::onUpdate(uint32 elapsed) {
	if (_purchaseNum >= 0)
		warnOnce("STUB/untested: CNotebookController::ApplyPurchase");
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

	// CNotebookController::OnUpdate (15D7BC): the scene below goes on
	g_ngi->getSceneInStack(0)->update(elapsed);
	if (_autoFoil)
		removeFoil(elapsed);
	else
		checkTutorial();
}

// CNotebookController::RemoveFoil: the hint is revealed by itself
void Notebook::removeFoil(uint32 elapsed) {
	if (!_foils[_autoFoilHint]->nextPoint(elapsed)) {
		_autoFoil = false;
		showHint(_autoFoilHint);
	}
}

void Notebook::onMessage(const Common::String &name, const Common::String &param, MessageQueue *queue) {
	if (name == "TASK_STATE_CHANGED") {
		showGiveButtonHint(isTimerShowing());
		updateChapterTasks(param);
		updateCurrentTask();
		if (isTimerShowing() && !_tasks.empty())
			blockHints();
		if (g_ngi->isSceneInStack(SC_NOTEBOOK)) {
			updateBookMarks();
			updateHints();
		}
	} else if (name == "ACTIVE_CHAPTER_CHANGED") {
		_tasks.clear();
	} else if (name == "TIMER_STOPPED") {
		showGiveButtonHint(isTimerShowing());
		unblockNextHint();
	} else if (name == "PURCHASE_COMPLETED") {
		onPurchaseCompleted(param, false);
	}
	// the scene below gets every message
	if (Scene *below = g_ngi->getSceneInStack(0))
		below->message(name, param, queue);
}

bool Notebook::onMouseLKeyDown(uint32 id, float x, float y) {
	_pressed = true;
	const Task *task = currentTask();
	if (!task || _page == kPageCatalog)
		return true;
	if (g_ngi->_taskManager->getTime() != -1 && task->_state != Task::kStateClosed)
		return true;
	for (uint i = 0; i < _foils.size(); i++) {
		if (_foils[i]->hit(x, y) && !task->isHintShowing(i) && !task->isHintBlocked(i)) {
			_foils[i]->onMouseLKeyDown(x, y);
			return true;
		}
	}
	return true;
}

bool Notebook::onMouseMove(uint32 id, float x, float y) {
	const Task *task = currentTask();
	if (!task || _page == kPageCatalog)
		return false;
	for (uint i = 0; i < _foils.size(); i++) {
		if (!_foils[i]->hit(x, y) || task->isHintBlocked(i))
			continue;
		_foils[i]->onMouseMove(x, y);
		if (_pressed && (g_ngi->_taskManager->getTime() == -1 || task->_state == Task::kStateClosed) &&
				_foils[i]->isEnd() && !task->isHintShowing(i))
			showHint(i);
		return false;
	}
	return false;
}

bool Notebook::onMouseLKeyUp(uint32 id, float x, float y) {
	const Common::Point pos(x, y);
	const VisibleObject *hit = g_ngi->_inputController->getHitObject();
	if (hit && hit->_id == ANI_MARK_CATALOG && !hit->_copyId) {
		play(kSndBookmark);
		onGuiEvent("BTN_MARK_CATALOG", "unpress");
		_scene->_behaviorController->enableMoves(_scene->findAniObjectById(ANI_MARK_CATALOG, 0), QU_MARK_CATALOG, false);
		return true;
	}
	// A click outside of the book closes it
	bool onBook = false;
	if (_scene) {
		PictureObject *book = _scene->findPictureObjectById(kPicBook, 0);
		onBook = book && book->isPointInside(pos.x, pos.y);
	}
	for (uint i = 0; i < _bookmarks.size(); i++)
		onBook |= _bookmarks[i].contains(pos);
	if (!onBook) {
		g_ngi->_catalogManager->hide();
		updateBuyPage(kPageTask);
		setCatalogMark(ST_MARK_CATALOG);
		g_ngi->popScene(); // CGame::PopScene
		return false;
	}

	for (uint i = 0; i < _bookmarks.size(); i++) {
		if (!_bookmarks[i].contains(pos))
			continue;
		g_ngi->_catalogManager->hide();
		updateBuyPage(kPageTask);
		setCatalogMark(ST_MARK_CATALOG);
		// (the analytics event 1st_run_press_note_2 is not ported)
		play(kSndBookmark);
		if ((int)i != _current) {
			_current = i;
			g_ngi->_catalogManager->hide();
			updateBuyPage(kPageTask);
			setCatalogMark(ST_MARK_CATALOG);
			updateHints();
			showGiveButtonHint(isTimerShowing());
		}
		_pressed = false;
		return true;
	}

	if (_page != kPageCatalog) {
		const Task *task = currentTask();
		if (task)
			task->getText()->onMouseUp(x, y);
		for (uint i = 0; task && i < _foils.size(); i++) {
			// the link of a hint that was scratched free
			if (_foils[i]->isEnd() && task->isHintShowing(i))
				_foilHints[i]->onMouseUp(x, y);
			if (_foils[i]->hit(pos.x, pos.y) && !task->isHintShowing(i)) {
				_foils[i]->onMouseLKeyUp();
				if (task->isHintBlocked(i)) {
					play(kSndBlocked);
					if (isTimerShowing())
						_blinkTimer = 0;
					break;
				}
			}
		}
	}
	_pressed = false;
	return true;
}

// CNotebookController::OnKeyUp: the back button presses the button of the page that is shown
void Notebook::onKeyUp(uint32 key) {
	if (key != 4)
		return;
	switch (_page) {
	case kPageTask:
		onGuiEvent("BTN_SC_NOTEBOOK_CLOSE", "unpress");
		break;
	case kPageBuy:
		onGuiEvent("BTN_MENU_BAY_BACK", "unpress");
		break;
	case kPageCatalog:
		onGuiEvent("BTN_MARK_CATALOG", "unpress");
		break;
	default:
		break;
	}
}

// CNotebookController::OnGuiEvent (15F61C): the buttons of the notebook
void Notebook::onGuiEvent(const Common::String &id, const Common::String &event) {
	if (event != "unpress")
		return;

	CatalogManager *catalog = g_ngi->_catalogManager.get();
	if (id == "GIVE_HINT") {
		// (the analytics events 1st_run_press_want_more and press_want_more are not ported)
		updateBuyPage(kPageBuy);
		setCatalogMark(ST_MARK_CATALOG);
	} else if (id == "BTN_TASK_PREV") {
		if (_page == kPageCatalog) {
			catalog->prevPage();
			return;
		}
		if (--_current < 0)
			_current = _tasks.size() - 1;
		updateBookMarks();
		updateHints();
	} else if (id == "BTN_TASK_NEXT") {
		if (_page == kPageCatalog) {
			catalog->nextPage();
			return;
		}
		if (++_current >= (int)_tasks.size())
			_current = 0;
		updateBookMarks();
		updateHints();
	} else if (id == "BTN_MENU_BAY_BACK") {
		if (_page == kPageCatalog) {
			catalog->hidePage();
			guiElement("BTN_TASK_PREV")->hideAndDeactivate();
			guiElement("BTN_TASK_NEXT")->hideAndDeactivate();
		}
		if (!catalog->isOpenedByCommand() && _page != kPageBuy) {
			updateBuyPage(kPageCatalog);
			catalog->show();
			setCatalogMark(ST_MARK_CATALOG_BACK);
		} else {
			updateBuyPage(kPageTask);
			setCatalogMark(ST_MARK_CATALOG);
		}
	} else if (id == "BTN_MENU_BAY_1" || id == "BTN_MENU_BAY_2" || id == "BTN_MENU_BAY_3") {
		showNotImplemented("Purchases of hints (CNotebookController::OnBuyButtonPressed)");
	} else if (id == "BTN_MARK_CATALOG") {
		catalog->hidePage();
		if (_page == kPageCatalog) {
			catalog->hide();
			updateBuyPage(kPageTask);
			setCatalogMark(ST_MARK_CATALOG);
		} else if (_page <= kPageBuy) {
			updateBuyPage(kPageCatalog);
			catalog->show();
			setCatalogMark(ST_MARK_CATALOG_BACK);
		}
	} else if (id == "BTN_SC_NOTEBOOK_CLOSE") {
		catalog->hide();
		updateBuyPage(kPageTask);
		setCatalogMark(ST_MARK_CATALOG);
		g_ngi->popScene(); // CGame::PopScene
	} else if (catalog->isUnlockItem(id)) {
		catalog->hide();
		catalog->showPage(id);
	}
}

void Notebook::blit(int id, int x, int y, int angle) const {
	PictureObject *picture = _scene->findPictureObjectById(id, 0);
	if (picture && picture->_picture)
		picture->_picture->blitTo(g_ngi->_backgroundSurface, Common::Point(x, y), false, angle);
}

Dims Notebook::size(int id) const {
	PictureObject *picture = _scene->findPictureObjectById(id, 0);
	return picture ? picture->getFullSize() : Dims();
}

void Notebook::text(const BitmapFont &font, const Common::Rect &bounds, const Common::String &string) const {
	font.drawCentered(g_ngi->_backgroundSurface, bounds, string);
}


// CNotebookController::RenderBookMarks (159DC4): task numbers, "Task" label, check marks
void Notebook::renderBookmarks() const {
	const int count = (int)_tasks.size();
	const bool plain = _page == kPageBuy || _page == kPageCatalog; // pages without an open tab

	// the pictures of the bookmarks: the tabs that are not open alternate between the two pictures
	int pictures[64];
	int depth[64];
	if (count > 64)
		return;
	bool alternate = false;
	for (int i = 0; i < count; i++) {
		if (i == _current) {
			pictures[i] = plain ? kPicBookmark : kPicBookmarkActive;
		} else {
			pictures[i] = (alternate && !plain) ? (int)kPicBookmarkGreen : (int)kPicBookmark;
			alternate = !alternate;
		}
		depth[i] = _current == -1 ? 0 : (i >= _current ? i - _current : _current - i);
	}
	for (int z = count; z >= 0; z--) { // the scene draws the greater z first
		for (int i = 0; i < count; i++) {
			if (depth[i] == z)
				blit(pictures[i], kBookmarkX, kBookmarkY + kBookmarkStep * i);
		}
	}

	const Dims check = size(kPicCheck);
	const bool german = g_ngi->getResourceLocale() == Common::String("de");
	const bool russian = _russian;
	const BitmapFont &labelFont = german ? *_bookmarkLabelFont : *_bookmarkFont;
	for (int i = 0; i < count; i++) {
		const float x = kBookmarkX;
		const float y = kBookmarkY + kBookmarkStep * i;
		Common::String label;
		float offset;
		if ((_current == -1 && i == count - 1) || _current == i) {
			label = _texts.getText("STR_TASK_CONTROLLER");
			offset = 8.0f;
		} else if (i <= _current || _current == -1) {
			offset = 6.0f;
		} else {
			offset = 75.0f;
		}
		const float checkX = x + 8.0f;
		const float checkY = y + offset;
		const int labelGap = i == 0 ? 5 : (russian ? 5 : 0);

		float numberWidth;
		float numberHeight;
		const Common::String number = Common::String::format("%d", i + 1);
		_bookmarkFont->getTextSize(number, numberWidth, numberHeight);
		const float numberX = (checkX + check.x * 0.5f) - numberHeight * 0.5f - (russian ? 4 : 0);
		const float numberY = (checkY + check.y * 0.5f) + numberWidth * 0.5f;
		float labelWidth;
		float labelHeight;
		labelFont.getTextSize(label, labelWidth, labelHeight);
		const float labelY = (numberY + labelGap) + labelWidth;
		const float quarterTurn = -1.5707964f;
		_bookmarkFont->printRotate(g_ngi->_backgroundSurface, number, numberX, numberY, quarterTurn);
		labelFont.printRotate(g_ngi->_backgroundSurface, label, x + 12.0f, labelY, quarterTurn);
		if (_tasks[i]->_state == Task::kStateClosed)
			blit(kPicCheck, (int)checkX, (int)checkY);
	}
}


// CNotebookController::OnRenderMenuTask
void Notebook::renderTaskPage() const {
	const Notebook &notebook = *this;
	const Task *task = notebook.currentTask();
	if (!task) {
		text(*_font, Common::Rect(130, 210, 380, 360), _texts.getText("STR_TASK_CONTROLLER_NO_TASK"));
		return;
	}

	// Headings: the task, and the hints while the task is open
	text(*_headingFont, Common::Rect(177, 121, 327, 151), _texts.getText("STR_TASK_CONTROLLER_QUESTION"));
	if (task->_state != Task::kStateClosed && g_ngi->_tutorialManager->isTutorialCompleted())
		text(*_headingFont, Common::Rect(507, 121, 657, 151), _texts.getText("STR_TASK_CONTROLLER_HINT"));

	task->getText()->print(130.0f, 240.0f, 250.0f, 120.0f, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
	if (task->_state == Task::kStateClosed) {
		const int angle = notebook._current < (int)notebook._angles.size() ? (int)notebook._angles[notebook._current] : 0;
		blit(kPicStamp, 180, 380, angle);
	}
	blit(kPicLine, 130, 185);

	if (notebook.isTimerShowing() && task->_state != Task::kStateClosed && notebook._blinkTimer + 199 <= 398) {
		const int time = g_ngi->_taskManager->getTime();
		const Common::String clock = Common::String::format("%02d : %02d", time / 60000, (time - 60000 * (time / 60000)) / 1000);
		const int top = 490 - (_russian ? 5 : 0);
		text(_russian ? *_headingFont : *_font, Common::Rect(455, top, 680, top + 74), clock);
	}

	if (task->_state != Task::kStateClosed) {
		for (uint i = 0; i < notebook._foils.size(); i++) {
			text(*_font, Common::Rect(438, 200 + 110 * i - 15, 478, 200 + 110 * i + 15), Common::String::format("%d", i + 1));
			notebook._foilHints[i]->print(479.0f, i * 110.0f + 180.0f, 221.0f, 90.0f, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
		}
	}
}


// CNotebookController::OnRenderTopMenuTask and CFoil::Render
void Notebook::renderFoils() const {
	const Notebook &notebook = *this;
	const Task *task = notebook.currentTask();
	if (!task || notebook._page != Notebook::kPageTask || task->_state == Task::kStateClosed)
		return;

	const bool cheater = g_ngi->debugger().isCheater();
	for (uint i = 0; i < notebook._foils.size(); i++) {
		const Foil &foil = *notebook._foils[i];
		blit(foil._back->_id, foil._left + 4.0f, foil._top + 4.0f);
		for (int column = 0; !cheater && column < foil._columns; column++) {
			for (int row = 0; row < foil._rows; row++) {
				const int index = static_cast<int>(column + row * foil._columns);
				if (foil._covered[index]) {
					blit(foil._piece->_id, column * Foil::kPiece + foil._x - foil._halfWidth, row * Foil::kPiece + foil._y - foil._halfHeight,
						static_cast<int>(foil._angles[index] * 180.0f / M_PI));
				}
			}
		}
	}
	for (uint i = 0; !cheater && i < notebook._foils.size(); i++) {
		const Foil &foil = *notebook._foils[i];
		if (!foil.isStart())
			continue;
		const int centerX = static_cast<int>((foil._left + foil._right) * 0.5f);
		const int centerY = static_cast<int>((foil._top + foil._bottom) * 0.5f);
		int picture = kPicBlocked;
		if (!task->isHintBlocked(i))
			picture = notebook._pulse <= 499 ? kPicScratchAlpha : kPicScratchText; // flashes
		const Dims marker = size(picture);
		blit(picture, centerX - marker.x / 2, centerY - marker.y / 2);
	}
}

// CNotebookController::OnRender: the page that is shown, then the bookmarks
void Notebook::onRender(Common::Point) {
	switch (_page) {
	case kPageBuy:
		warnOnce("CNotebookController::OnRenderMenuBuy is not ported");
		break;
	case kPageCatalog:
		g_ngi->_catalogManager->onRenderCatalogInfo();
		break;
	case kPageTask:
		renderTaskPage();
		break;
	default:
		break;
	}
	renderBookmarks();
}

// CNotebookController::OnRenderTop: the foils over the hints of the task page
void Notebook::onRenderTop(Common::Point) {
	if (_page == kPageTask)
		renderFoils();
}

} // End of namespace NGI
