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

#include "ngi/ngi.h"
#include "ngi/debugger.h"
#include "ngi/gameloader.h"
#include "ngi/objects.h"
#include "ngi/anihandler.h"
#include "ngi/adv/fullpipe/mobile/achievements.h"
#include "ngi/adv/fullpipe/mobile/arcadeinterface.h"
#include "ngi/adv/fullpipe/mobile/catalog.h"
#include "ngi/adv/fullpipe/mobile/settings.h"
#include "ngi/behavior.h"
#include "ngi/input.h"
#include "ngi/gfx.h"
#include "ngi/statics.h"
#include "ngi/adv/fullpipe/mobile/chaptermanager.h"
#include "ngi/adv/fullpipe/mobile/hypertext.h"
#include "ngi/adv/fullpipe/mobile/inventorycontroller.h"
#include "ngi/guimanager.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/notebook.h"
#include "ngi/scene.h"
#include "ngi/adv/fullpipe/scenes.h"
#include "ngi/sound.h"
#include "ngi/adv/fullpipe/mobile/platformservices.h"
#include "ngi/adv/fullpipe/mobile/taskmanager.h"
#include "ngi/adv/fullpipe/mobile/tutorialmanager.h"

namespace NGI {

namespace Fullpipe {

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

// CFoil::Render (150C84)
void Foil::render() const {
	_back->renderAtPos(static_cast<int>(_left + 4.0f), static_cast<int>(_top + 4.0f));
	if (g_ngi->debugger().isCheater())
		return;
	for (int column = 0; static_cast<float>(column) < _columns; column++) {
		for (int row = 0; static_cast<float>(row) < _rows; row++) {
			const uint index = static_cast<uint>(static_cast<float>(column) + static_cast<float>(row) * _columns);
			if (!_covered[index])
				continue;
			_piece->_rotation = _angles[index];
			_piece->renderAtPos(static_cast<int>(static_cast<float>(column) * kPiece + _x - _halfWidth),
				static_cast<int>(static_cast<float>(row) * kPiece + _y - _halfHeight));
		}
	}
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
	g_ngi->getFont("dlg.xml"); // +40
	_headingFont = g_ngi->getFont("task_dlg_29.fnt");
	_font = g_ngi->getFont("task_dlg_25.fnt");
	_buyFont = g_ngi->getFont("task_dlg_24.fnt");
	g_ngi->getFont("task_dlg_19.fnt"); // +64
	_bookmarkFont = g_ngi->getFont("task_dlg_17.fnt");
	_bookmarkLabelFont = g_ngi->getFont("task_dlg_16.fnt");
	_question = g_ngi->getText("STR_TASK_CONTROLLER_QUESTION");
	_hintHeading = g_ngi->getText("STR_TASK_CONTROLLER_HINT");
	// (+164 holds the names of the arcade animations that FlurryShowHint reads: analytics, D43)
}

Notebook::~Notebook() {
	clearHints();
	if (g_ngi->_catalogManager)
		g_ngi->_catalogManager->clear();
}

// CNotebookController::OnSceneInit (15BCB8)
void Notebook::relocalize() {
	_question = g_ngi->getText("STR_TASK_CONTROLLER_QUESTION");
	_hintHeading = g_ngi->getText("STR_TASK_CONTROLLER_HINT");
}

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

Task *Notebook::currentTask() const {
	return _current >= 0 && _current < (int)_tasks.size() ? _tasks[_current] : nullptr;
}

bool Notebook::isTimerShowing() const {
	return g_ngi->_taskManager->getTime() != -1;
}

// CNotebookController::CleanXml (1590C8); the +192 (the purchase) is not ported
void Notebook::cleanXml() {
	_tasks.clear();
	clearBookmarks();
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

// CNotebookController::ShowHint (15C374)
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
	g_ngi->_soundManager.play(kSndHintShown, 0, -1.0f, -1.0f, 0);
	if (tasks.getBonuses() > 0) {
		unblockNextHint();
		static_cast<GuiText *>(_textBonusCount)->setText(Common::String::format("%d", tasks.getBonuses()));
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

// CNotebookController::UpdateGiveHintButton (15C1CC)
void Notebook::updateGiveHintButton() {
	if (_current == -1)
		return;
	GuiElement *button = _scene->_guiManager->getElement("GIVE_HINT");
	if (_tasks[_current]->getState() == Task::kStateClosed) {
		button->deactivate();
		button->hide();
	} else {
		button->activate();
		button->show();
	}
}

// CNotebookController::IsDialogShowing (159B56)
bool Notebook::isDialogShowing() const {
	for (uint i = 0; i < g_ngi->_sceneStack.size(); i++) {
		const Scene *scene = g_ngi->getSceneInStack(i);
		if (scene && _scene->_sceneId == scene->_sceneId)
			return true;
	}
	return false;
}

// CNotebookController::ResetBuyCount (15A5D2)
void Notebook::resetBuyCount() {
	g_ngi->_taskManager->setUpgrade(kHintUpgradeNone);
}

// CNotebookController::OnBuyButtonPressed (159BB8): PP_storeBeginPurchase of the product
void Notebook::onBuyButtonPressed(int num) {
	const Common::String product = g_ngi->settings().getAdditionalUnlockId(num);
	showNotImplemented(Common::String::format("PP_storeBeginPurchase(%s)", product.c_str()).c_str());
}

// CNotebookController::ApplyPurchase (15D400): the product is bought, the timer of the hints stops
void Notebook::applyPurchase() {
	Common::String info;
	if (_purchaseNum == 2)
		info = "STR_BUY_CONFIRM_5";
	else if (_purchaseNum == 3)
		info = "STR_BUY_HINT";
	else if (_purchaseNum == 1)
		info = "STR_BUY_CONFIRM_15";

	Scene *dialog = g_ngi->findScene(SC_INFO);
	if (dialog && !info.empty() && !_showPurchaseInfo) {
		static_cast<GuiText *>(dialog->_guiManager->getElement("TEXT_INFO"))->setText(info);
		g_ngi->pushScene(SC_INFO);
	}
	// (the events buy_hints_N and usd_spent go to the analytics, D43)

	g_ngi->_taskManager->setUpgrade(static_cast<HintUpgrade>(_purchaseNum));
	g_ngi->_taskManager->stopTimer();
	blockHints();
	onMessage("TIMER_STOPPED", Common::String(), nullptr);
	updateBuyPage(kPageTask);
	setCatalogMark(ST_MARK_CATALOG);
	_purchaseNum = -1;
}

// CNotebookController::ClearBookmarks (15905C)
void Notebook::clearBookmarks() {
	for (PictureObject *bookmark : _bookmarks) {
		if (_scene)
			_scene->removePicture(bookmark);
		delete bookmark;
	}
	_bookmarks.clear();
}

// CNotebookController::UpdateBookMarks (15CE70)
void Notebook::updateBookMarks() {
	clearBookmarks();
	if (_scene) {
		PictureObject *normal = _scene->findPictureObjectById(kPicBookmark, 0);
		PictureObject *green = _scene->findPictureObjectById(kPicBookmarkGreen, 0);
		PictureObject *active = _scene->findPictureObjectById(kPicBookmarkActive, 0);
		if (_page == kPageBuy || _page == kPageCatalog) {
			green = normal;
			active = normal;
		}
		bool alternate = false;
		for (uint i = 0; normal && green && active && i < _tasks.size(); i++) {
			PictureObject *source;
			if (_current == (int)i) {
				source = active;
			} else if (alternate) {
				source = green;
				alternate = false;
			} else {
				source = normal;
				alternate = true;
			}
			PictureObject *bookmark = new PictureObject(source);
			_scene->addPicture(bookmark);
			_bookmarks.push_back(bookmark);
		}
		for (uint i = 0; i < _bookmarks.size(); i++) {
			_bookmarks[i]->_x = kBookmarkX;
			_bookmarks[i]->_y = kBookmarkY + kBookmarkStep * static_cast<float>(i);
			_bookmarks[i]->_flags |= 4; // +8 |= 1
		}
		// the open bookmark is in front, the others lie behind it one step per bookmark
		if (_current >= 0 && _current < (int)_bookmarks.size()) {
			float z = 0.0f;
			for (uint i = _current; i < _bookmarks.size(); i++) {
				_bookmarks[i]->_z = z;
				z += 1.0f;
			}
			z = 1.0f;
			for (int i = _current - 1; i >= 0; i--) {
				_bookmarks[i]->_z = z;
				z += 1.0f;
			}
		}
	}

	showGiveButtonHint(isTimerShowing());

	const Task *task = currentTask();
	if (!_tasks.empty() && _page != kPageBuy && _page != kPageCatalog && _current != -1) {
		g_ngi->_catalogManager->hide();
		const bool showBonuses = g_ngi->_taskManager->getBonuses() > 0 && task && task->_state <= Task::kStateSeen && g_ngi->_tutorialManager->isTutorialCompleted();
		_textBonus->setVisible(showBonuses);
		_textBonusCount->setVisible(showBonuses);
		guiElement("BTN_TASK_PREV")->activate();
		guiElement("BTN_TASK_PREV")->show();
		guiElement("BTN_TASK_NEXT")->activate();
		guiElement("BTN_TASK_NEXT")->show();
	} else {
		setElementVisible("GIVE_HINT", false);
		_textBonus->hide();
		_textBonusCount->hide();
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
	const HintUpgrade upgrade = g_ngi->_taskManager->getUpgrade();
	if (upgrade == kHintUpgradeLevel1) {
		guiElement("BTN_MENU_BAY_1")->deactivate();
		guiElement("BTN_MENU_BAY_1")->hide();
		guiElement("BTN_MENU_BAY_2")->setPos(460, 190);
		guiElement("BTN_MENU_BAY_3")->setPos(460, 295);
	}
	if (upgrade == kHintUpgradeLevel2) {
		guiElement("BTN_MENU_BAY_1")->deactivate();
		guiElement("BTN_MENU_BAY_1")->hide();
		guiElement("BTN_MENU_BAY_2")->deactivate();
		guiElement("BTN_MENU_BAY_2")->hide();
		guiElement("BTN_MENU_BAY_3")->setPos(460, 190);
	}
}

// CNotebookController::OnShow (15DD3C)
void Notebook::onShow() {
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

	AniObject *catalog;
	if (g_ngi->settings().getIsCompleted()) {
		_tutorialId = "UNDEF";
		_page = kPageTask;
		onGuiEvent("BTN_MARK_CATALOG", "unpress");
		catalog = _scene->findAniObjectById(ANI_MARK_CATALOG, 0);
		catalog->_flags &= ~4; // the visible flag (+8 & 1 of the original)
	} else if (g_ngi->_tutorialManager->isTutorialCompleted()) {
		catalog = _scene->findAniObjectById(ANI_MARK_CATALOG, 0);
		catalog->_flags |= 4;
	} else {
		catalog = _scene->findAniObjectById(ANI_MARK_CATALOG, 0);
		catalog->_flags &= ~4;
	}
	// ("1st_run_press_note" is an event of the analytics, D43)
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

// CNotebookController::IsBookMarksHit (158FD4)
bool Notebook::isBookMarksHit(float x, float y) const {
	for (PictureObject *bookmark : _bookmarks) {
		if (bookmark->visibleHit(x, y))
			return true;
	}
	return false;
}

// CNotebookController::OnHide (15D330)
void Notebook::onHide() {
	const ArcadeInterface::State arcade = g_ngi->arcadeInterface().getState();
	if (arcade != ArcadeInterface::kShown && arcade != ArcadeInterface::kScrollingIn)
		static_cast<InventoryController *>(g_ngi->_inventory->_controller.get())->scrollIn();
	g_ngi->_catalogManager->hide();
	updateBuyPage(kPageTask);
	setCatalogMark(ST_MARK_CATALOG);
	// the notebook button of the inventory is released: PIC_INV_TASK shows, PIC_INV_TASK_PRESSED hides
	// iOS 1.5 has no PIC_INV_TASK_PRESSED (DR602)
	if (g_ngi->_gameVersion >= 201509) {
		g_ngi->_inventory->_guiManager->getElement("PIC_INV_TASK")->show();
		g_ngi->_inventory->_guiManager->getElement("PIC_INV_TASK_PRESSED")->hide();
	}
	_autoFoil = false;
	_autoFoilHint = -1;
}

// CNotebookController::OnUpdate (15D7BC)
void Notebook::onUpdate(uint32 elapsed) {
	if (_purchaseNum >= 0)
		applyPurchase();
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

	// the scene below goes on
	g_ngi->getSceneInStack(0)->update(elapsed);
	if (_autoFoil)
		removeFoil(elapsed);
	else
		checkTutorial();
}

// CNotebookController::RemoveFoil (15C744): the hint is revealed by itself
void Notebook::removeFoil(uint32 elapsed) {
	if (!_foils[_autoFoilHint]->nextPoint(elapsed)) {
		_autoFoil = false;
		showHint(_autoFoilHint);
	}
}

// CNotebookController::OnMessage (15DFEC)
void Notebook::onMessage(const Common::String &name, const Common::String &param, MessageQueue *queue) {
	if (name == "TASK_STATE_CHANGED") {
		showGiveButtonHint(isTimerShowing());
		updateChapterTasks(param);
		updateCurrentTask();
		if (isTimerShowing() && !_tasks.empty())
			blockHints();
		if (isDialogShowing()) {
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

// CNotebookController::OnMouseLKeyDown (15A4B2)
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

// CNotebookController::OnMouseMove (15C690)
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

// CNotebookController::OnMouseLKeyUp (15D9D0)
bool Notebook::onMouseLKeyUp(uint32 id, float x, float y) {
	const VisibleObject *hit = g_ngi->_inputController->getHitObject();
	if (hit && hit->_id == ANI_MARK_CATALOG) {
		g_ngi->_soundManager.play(kSndBookmark, 0, -1.0f, -1.0f, 0);
		onGuiEvent("BTN_MARK_CATALOG", "unpress");
		_scene->_behaviorController->enableMoves(_scene->findAniObjectById(ANI_MARK_CATALOG, 0), QU_MARK_CATALOG, false);
		return true;
	}
	// A click outside of the book closes it
	bool onBook = false;
	if (_scene) {
		PictureObject *book = _scene->findPictureObjectById(kPicBook, 0);
		onBook = book && book->visibleHit(x, y);
	}
	if (!onBook)
		onBook = isBookMarksHit(x, y);
	if (!onBook) {
		g_ngi->_catalogManager->hide();
		updateBuyPage(kPageTask);
		setCatalogMark(ST_MARK_CATALOG);
		g_ngi->popScene(); // CGame::PopScene
		return false;
	}

	for (uint i = 0; i < _bookmarks.size(); i++) {
		if (!_bookmarks[i]->visibleHit(x, y))
			continue;
		g_ngi->_catalogManager->hide();
		updateBuyPage(kPageTask);
		setCatalogMark(ST_MARK_CATALOG);
		// (the analytics event 1st_run_press_note_2 is not ported)
		g_ngi->_soundManager.play(kSndBookmark, 0, -1.0f, -1.0f, 0);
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
			if (_foils[i]->hit(x, y) && !task->isHintShowing(i)) {
				_foils[i]->onMouseLKeyUp();
				if (task->isHintBlocked(i)) {
					g_ngi->_soundManager.play(kSndBlocked, 0, -1.0f, -1.0f, 0);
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

// CNotebookController::OnKeyUp (158A0C): back presses the button of the page that is shown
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
		onBuyButtonPressed(id == "BTN_MENU_BAY_1" ? 1 : id == "BTN_MENU_BAY_2" ? 2 : 3);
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

// CNotebookController::RenderBookMarks (159DC4): task numbers, "Task" label, check marks
void Notebook::renderBookmarks() const {
	const int count = (int)_bookmarks.size();
	const bool german = g_ngi->getResourceLocale() == Common::String("de");
	const bool russian = g_ngi->getResourceLocale() == Common::String("ru");
	const BitmapFont &labelFont = german ? *_bookmarkLabelFont : *_bookmarkFont;
	for (int i = 0; i < count; i++) {
		const float x = _bookmarks[i]->_x;
		const float y = _bookmarks[i]->_y;
		Common::String label;
		float offset;
		if ((_current == -1 && i == count - 1) || _current == i) {
			label = g_ngi->getText("STR_TASK_CONTROLLER");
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
		const Vector2 check = _picCheck->getSizeF();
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
			_picCheck->renderAtPos(static_cast<int>(checkX), static_cast<int>(checkY));
	}
}

// CNotebookController::OnRenderMenuTask (15B100)
void Notebook::onRenderMenuTask() const {
	const bool russian = g_ngi->getResourceLocale() == Common::String("ru");
	const Task *task = currentTask();
	if (_current == -1) {
		_font->print(g_ngi->_backgroundSurface, g_ngi->getText("STR_TASK_CONTROLLER_NO_TASK"), 130.0f, 210.0f, 250.0f, 150.0f,
			BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
	} else if (task) {
		_headingFont->printAligned(g_ngi->_backgroundSurface, _question, 252.0f, 136.0f, BitmapFont::kAlignCenter, 150.0f);
		if (task->_state != Task::kStateClosed && g_ngi->_tutorialManager->isTutorialCompleted())
			_headingFont->printAligned(g_ngi->_backgroundSurface, _hintHeading, 582.0f, 136.0f, BitmapFont::kAlignCenter, 150.0f);

		task->getText()->print(130.0f, 240.0f, 250.0f, 120.0f, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
		if (task->_state == Task::kStateClosed) {
			const float angle = _current < static_cast<int>(_angles.size()) ? _angles[_current] : 0.0f;
			_picStamp->_rotation = static_cast<float>(angle * 3.14159265358979 / 180.0);
			const Vector2 position = _picStamp->getPositionF();
			_picStamp->renderAtPos(static_cast<int>(position.x), static_cast<int>(position.y));
		}
		_picLine->renderAtPos(130, 185);
	}

	if (isTimerShowing() && task && task->_state != Task::kStateClosed && static_cast<uint>(_blinkTimer + 199) <= 398) {
		const int time = g_ngi->_taskManager->getTime();
		const Common::String clock = Common::String::format("%02d : %02d", time / 60000, (time - 60000 * (time / 60000)) / 1000);
		const BitmapFont *font = russian ? _headingFont : _font;
		font->print(g_ngi->_backgroundSurface, clock, 455.0f, 490.0f - (russian ? 5.0f : 0.0f), 225.0f, 74.0f,
			BitmapFont::kAlignLeft, BitmapFont::kVerticalCenter);
	}

	if (task && task->_state != Task::kStateClosed) {
		for (uint i = 0; i < _foils.size(); i++) {
			const float top = static_cast<float>(i) * 110.0f;
			_font->print(g_ngi->_backgroundSurface, Common::String::format("%d", i + 1), XmlColor(), 438.0f, top + 200.0f, 0.0f);
			_foilHints[i]->print(479.0f, top + 180.0f, 221.0f, 90.0f, BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
		}
	}
}

// CNotebookController::OnRenderMenuBuy (159BEC)
void Notebook::onRenderMenuBuy() const {
	_headingFont->print(g_ngi->_backgroundSurface, g_ngi->getText("STR_MENU_BAY_MORE"), 125.0f, 128.0f, 280.0f, 50.0f,
		BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
	_headingFont->printAligned(g_ngi->_backgroundSurface, g_ngi->getText("STR_MENU_BAY_VARIANTS"), 568.0f, 141.0f, BitmapFont::kAlignCenter, 150.0f);
	_picLine->renderAtPos(130, 185);
	_buyFont->print(g_ngi->_backgroundSurface, g_ngi->getText("STR_MENU_BAY_TEXT"), 130.0f, 240.0f, 250.0f, 120.0f,
		BitmapFont::kAlignCenter, BitmapFont::kVerticalCenter);
}

// CNotebookController::OnRenderTopMenuTask (15B848): the foils and the markers of the hints
void Notebook::onRenderTopMenuTask() const {
	const Task *task = currentTask();
	if (_current == -1 || !task || task->_state == Task::kStateClosed)
		return;

	for (const Foil *foil : _foils)
		foil->render();

	if (g_ngi->debugger().isCheater())
		return;

	for (uint i = 0; i < _foils.size(); i++) {
		const Foil &foil = *_foils[i];
		const float centerX = (foil._left + foil._right) * 0.5f;
		const float centerY = (foil._top + foil._bottom) * 0.5f;
		if (!task->isHintBlocked(i) && foil.isStart()) {
			const Vector2 marker = _picScratchText->getSizeF();
			PictureObject *flash = _pulse <= 499 ? _picScratchAlpha : _picScratchText;
			flash->renderAtPos(static_cast<int>(centerX - marker.x * 0.5f), static_cast<int>(centerY - marker.y * 0.5f));
		} else if (task->isHintBlocked(i) && foil.isStart()) {
			_picBlocked->setCenterF(centerX, centerY);
			const Vector2 position = _picBlocked->getPositionF();
			_picBlocked->renderAtPos(static_cast<int>(position.x), static_cast<int>(position.y));
		}
	}
}

// CNotebookController::OnRender (15B5B8): the page that is shown, then the bookmarks
void Notebook::onRender(Common::Point) {
	switch (_page) {
	case kPageBuy:
		onRenderMenuBuy();
		break;
	case kPageCatalog:
		g_ngi->_catalogManager->onRenderCatalogInfo();
		break;
	case kPageTask:
		onRenderMenuTask();
		break;
	default:
		break;
	}
	renderBookmarks();
}

// CNotebookController::OnRenderTop (15B9E0): the foils over the hints of the task page
void Notebook::onRenderTop(Common::Point) {
	if (_page == kPageTask)
		onRenderTopMenuTask();
	else if (_page == kPageBuy)
		onRenderTopMenuBuy();
}

} // End of namespace Fullpipe

} // End of namespace NGI
