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

namespace NGI {

class Scene;
class Task;

// A cover over a hint that is scratched off with the pointer (CFoil): a grid of 18 pixel pieces. The hint counts as
// revealed when a tenth of the pieces is gone; the same grid is cleaned in a zigzag when the hint is revealed for the
// player (CFoil::NextPoint).
class Foil {
public:
	static const int kPiece = 18;

	// x and y are the origin of the first piece, the size is rounded to whole pieces
	Foil(int x, int y, int width, int height);

	bool hit(Common::Point pos) const;
	void refresh(bool covered);

	void onMouseLKeyDown(Common::Point pos);
	void onMouseLKeyUp() { _scratching = false; }
	void onMouseMove(Common::Point pos);

	float getCleanPercent() const;
	bool isStart() const { return getCleanPercent() == 0.0f; }
	bool isEnd() const { return getCleanPercent() >= 0.1f; }
	// CFoil::NextPoint(uint): the zigzag; false when nothing is left
	bool nextPoint(uint32 elapsed);

	int _x, _y;
	int _columns, _rows;
	Common::Rect _area;
	Common::Array<bool> _covered;
	Common::Array<int> _angles; // degrees

private:
	void cleanPoint(int x, int y);
	void nextPoint();

	bool _scratching = false;
	int _column = 0;
	int _row = -1;
	int _timer = -410;
};

// The logic of the notebook (CNotebookController): the tasks of the active chapter, the page that is shown, the
// hints with their foils and the hint bonuses and timer. The pages are drawn by the dialog (fullpipe/sceneNotebook.cpp).
class Notebook {
public:
	enum Page { kPageTask = 0, kPageBuy = 1, kPageCatalog = 2 };

	Notebook();
	~Notebook();

	// The scene of the notebook (SC_NOTEBOOK); the GUI elements of its GUIMNGR are switched from here
	void onSceneInit(Scene &scene);
	void onShow();
	void onHide();
	void onUpdate(uint32 elapsed);
	void onMessage(const Common::String &name, const Common::String &param);
	void onGuiEvent(const Common::String &id, const Common::String &event);
	void onMouseLKeyDown(Common::Point pos);
	void onMouseLKeyUp(Common::Point pos);
	void onMouseMove(Common::Point pos);

	void setTutorial(bool tutorial) { _tutorial = tutorial; }
	void setOpen(bool open) { _open = open; }
	bool isOpen() const { return _open; }
	bool wantsClose() const { return _closeRequested; }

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
	bool checkAutoFoil() const;
	bool isTimerShowing() const;
	bool isFoilHit(Common::Point pos) const;

	void updateBookMarks();
	void showGiveButtonHint(bool timerShowing);
	void updateBuyPage(int page);

	// State read by the dialog
	Common::Array<Task *> _tasks;
	int _current = -1;
	int _page = kPageTask;
	Common::Array<float> _angles; // tilt of the stamp of every closed task, degrees
	Common::Array<Foil *> _foils; // one per enabled hint
	Common::Array<int> _foilHints; // the hint index of every foil
	int _pulse = 0;       // 0 .. 999 ms
	int _pulseStep = 0;   // flashing of the first hint in steps of a second
	int _blinkTimer = -1; // flashing of the timer (CNotebookController +100)
	int _blinkStep = 0;
	bool _bonusVisible = false;           // the hint bonuses are shown (TEXT_BONUS, TEXT_BONUS_COUNT)
	Common::Array<Common::Rect> _bookmarks; // hit areas of the bookmarks (60, 117 + 45 * i)

private:
	Scene *_scene = nullptr;
	bool _open = false;
	bool _tutorial = false;
	bool _pressed = false;
	bool _closeRequested = false;
	bool _autoFoil = false;
	int _autoFoilHint = -1;
	int _pulseWait = 0;

	void clearHints();
	void removeFoil(uint32 elapsed);
	void setElementVisible(const char *id, bool visible);
	void setBonusVisible(bool visible);
	void play(int soundId);
};

} // End of namespace NGI

#endif // NGI_NOTEBOOK_H
