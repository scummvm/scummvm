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


#ifndef NGI_NOTEBOOK_H
#define NGI_NOTEBOOK_H

#include "common/array.h"
#include "common/rect.h"
#include "common/str.h"

#include "ngi/font.h"
#include "ngi/scenecontroller.h"

namespace NGI {

class HyperText;
class PictureObject;

class GuiElement;
class Task;

// CFoil: a cover over a hint, scratched off with the pointer; a grid of 18 pixel pieces,
// the hint counts as revealed when a tenth of them is gone
class Foil {
public:
	static const int kPiece = 18;

	// CFoil::CFoil (1512A8): x, y is the first piece, the size is rounded to whole pieces
	Foil(float x, float y, float width, float height);

	bool hit(float x, float y) const;
	void refresh(bool covered);

	void onMouseLKeyDown(float x, float y);
	void onMouseLKeyUp() { _scratching = false; }
	void onMouseMove(float x, float y);

	float getCleanPercent() const;
	bool isStart() const { return getCleanPercent() == 0.0f; }
	bool isEnd() const { return getCleanPercent() >= 0.1f; }
	// CFoil::IsStopped: nothing is scratched, or everything
	bool isStopped() const { return getCleanPercent() == 0.0f || getCleanPercent() == 1.0f; }
	// CFoil::NextPoint(uint): the zigzag; false when nothing is left
	bool nextPoint(uint32 elapsed);

	PictureObject *_piece = nullptr; // +0
	PictureObject *_back = nullptr; // +4
	float _halfWidth = 0.0f; // +8: half of the piece picture
	float _halfHeight = 0.0f;
	float _x; // +48
	float _y;
	float _columns;
	float _rows;
	float _left; // +64: the area that Hit reads
	float _top;
	float _right;
	float _bottom;
	Common::Array<bool> _covered;
	Common::Array<float> _angles; // radians

private:
	void cleanPoint(float x, float y);
	void nextPoint();

	bool _scratching = false;
	float _column = 0.0f;
	float _row = -1.0f;
	int _timer = -410;
};

/** CNotebookController: SC_NOTEBOOK (0x2715), pushed over the game by CGame::PushScene */
class Notebook : public ISceneController {
	friend struct XmlCheck;

public:
	enum Page { kPageTask = 0, kPageBuy = 1, kPageCatalog = 2 };

	explicit Notebook(int sceneId);
	~Notebook() override;

	void onSceneInit() override;
	void onShow() override;
	void onHide() override;
	void onUpdate(uint32 elapsed) override;
	void onRender(Common::Point scroll) override;
	void onRenderTop(Common::Point scroll) override;
	void onMessage(const Common::String &message, const Common::String &param, MessageQueue *queue) override;
	void onGuiEvent(const Common::String &id, const Common::String &event) override;
	bool onMouseLKeyDown(uint32 id, float x, float y) override;
	bool onMouseLKeyUp(uint32 id, float x, float y) override;
	bool onMouseMove(uint32 id, float x, float y) override;
	void onKeyUp(uint32 key) override;
	void cleanXml() override;
	bool isInventoryRendered() override { return true; }
	bool isInventoryEnabled() override { return true; }

	/** CNotebookController::OnPurchaseCompleted (159B2C): ApplyPurchase takes it on the next update */
	void onPurchaseCompleted(const Common::String &productId, bool showInfo);
	/** CNotebookController::SetTutorial */
	void setTutorial(bool tutorial) { _tutorial = tutorial; }
	/** CNotebookController::CheckTutorial */
	void checkTutorial();

	// Task lists
	void sortTasks();
	void updateChapterTasks(const Common::String &taskId);
	void updateCurrentTask();
	bool isExistTask(const Task *task) const;
	bool isAllTasksClosed() const;
	void checkAngles();
	Task *currentTask() const;

	// Hints
	void updateHints();
	void blockHints();
	void unblockNextHint();
	void showHint(int index);
	void setAutoFoil();
	bool checkAutoFoil() const;
	bool isTimerShowing() const;
	bool isFoilHit(float x, float y) const;
	/** CNotebookController::IsBookMarksHit (158FD4) */
	bool isBookMarksHit(float x, float y) const;
	void clearHints();

	void updateBookMarks();
	void showGiveButtonHint(bool timerShowing);
	void updateBuyPage(int page);

	// State read by the dialog
	Common::Array<Task *> _tasks;
	int _current = -1;
	int _page = kPageTask;
	Common::Array<float> _angles; // tilt of the stamp of every closed task, degrees
	Common::Array<Foil *> _foils; // one per enabled hint
	Common::Array<HyperText *> _foilHints; // TASK_HINT: the text under every foil
	int _pulse = 0;       // 0 .. 999 ms
	int _pulseStep = 0;   // flashing of the first hint in steps of a second
	int _blinkTimer = -1; // flashing of the timer (CNotebookController +100)
	int _blinkStep = 0;
	Common::Array<PictureObject *> _bookmarks; // +128: copies of the bookmark pictures, the scene owns them

	/** +16 ... +36 (OnSceneInit); the renderers still look the pictures up by id */
	PictureObject *_picCheck = nullptr;
	PictureObject *_picStamp = nullptr;
	PictureObject *_picScratchText = nullptr;
	PictureObject *_picScratchAlpha = nullptr;
	PictureObject *_picBlocked = nullptr;
	PictureObject *_picLine = nullptr;
	/** +176, +180 (OnSceneInit) */
	GuiElement *_textBonus = nullptr;
	GuiElement *_textBonusCount = nullptr;

private:
	/** +12: the next tutorial of the notebook, "UNDEF" when there is none */
	Common::String _tutorialId = "TUTORIAL_USE_TASK";
	/** +192, +196: the purchase to apply (-1: none), true to skip the buy dialog */
	int _purchaseNum = -1;
	bool _showPurchaseInfo = false;
	/** +112 (SetTutorial) */
	bool _tutorial = false;
	bool _pressed = false;
	bool _autoFoil = false;
	int _autoFoilHint = -1;
	int _pulseWait = 0;

	void removeFoil(uint32 elapsed);
	void clearBookmarks();
	void setElementVisible(const char *id, bool visible);
	GuiElement *guiElement(const char *id) const;
	void setCatalogMark(int staticId);
	void activateGuiMenuBuy(bool buy);
	void updateBonusCount();
	void setBonusVisible(bool visible);
	void play(int soundId);

	// CNotebookController::OnRender / OnRenderTop and what they call
	void blit(int id, int x, int y, int angle = 0) const;
	Dims size(int id) const;
	void text(const BitmapFont &font, const Common::Rect &bounds, const Common::String &string) const;
	void renderBookmarks() const;
	void renderTaskPage() const;
	void renderFoils() const;

	TextContainer _texts;
	const BitmapFont *_headingFont = nullptr; // task_dlg_29.fnt
	const BitmapFont *_font = nullptr; // task_dlg_25.fnt
	const BitmapFont *_bookmarkFont = nullptr; // task_dlg_17.fnt (+56): the bookmark numbers
	const BitmapFont *_bookmarkLabelFont = nullptr; // task_dlg_16.fnt (+60): the German bookmark label
	bool _russian = false;
};

} // End of namespace NGI

#endif // NGI_NOTEBOOK_H
