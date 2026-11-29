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


#include "ngi/ngi.h"
#include "ngi/fullpipe/constants.h"
#include "ngi/font.h"
#include "ngi/gameloader.h"
#include "ngi/modal.h"
#include "ngi/anihandler.h"
#include "ngi/fullpipe/chaptermanager.h"
#include "ngi/guimanager.h"
#include "ngi/fullpipe/notebook.h"
#include "ngi/fullpipe/scenes.h"
#include "ngi/fullpipe/taskmanager.h"

namespace NGI {

namespace {

enum {
	kPicStamp = 23244,        // PIC_INV_COMPL_TASK_P: the "completed" stamp, tilted
	kPicCheck = 23243,        // PIC_INV_COMPL_TASK: the check mark on the bookmark of a closed task
	kPicBookmark = 23246,     // PIC_INV_BOOKMARK_L
	kPicBookmarkGreen = 23247, // PIC_INV_BOOKMARK_G
	kPicBookmarkActive = 23245, // PIC_INV_BOOKMARK_ACT
	kPicScratchText = 23261,  // PIC_FOLGA_TEXT
	kPicScratchAlpha = 23262, // PIC_FOLGA_TEXT_ALPHA
	kPicBlocked = 23263,      // PIC_HINT_BLOCKED
	kPicFoil = 23265,         // PIC_TASK_FOIL
	kPicFoilBack = 23266,     // PIC_TASK_FOIL_BACK
	kPicLine = 23271          // PIC_TASK_LINE
};

// CHyperText marks the words that open the catalog with [command]; the links are not ported
Common::String plainText(Common::String text) {
	while (text.contains("[command]")) {
		const uint at = text.find("[command]");
		text.erase(at, 9);
	}
	return text;
}

class ModalNotebook : public BaseModalObject {
public:
	explicit ModalNotebook(Scene &scene) : _scene(scene) {}

	~ModalNotebook() override {
		if (_opened) {
			_scene._guiEventHandler = nullptr;
			g_ngi->_notebook->onHide();
			g_ngi->_notebook->setOpen(false);
		}
	}

	bool open() {
		const bool russian = g_ngi->getResourceLocale() == Common::String("ru");
		const Common::Path directory(Common::String("data/res_") + g_ngi->getResourceLocale());
		const Common::Path fonts = directory.join("Fonts");
		if (!_texts.load(directory) || !_headingFont.load(fonts.join("task_dlg_29.fnt")) || !_font.load(fonts.join("task_dlg_25.fnt")) ||
				!_hintFont.load(fonts.join(russian ? "task_dlg_19.fnt" : "task_dlg_17_smile.fnt")) || !_scene._guiManager)
			return false;
		_russian = russian;

		Notebook &notebook = *g_ngi->_notebook;
		notebook.onSceneInit(_scene);
		_scene._guiEventHandler = onGuiEvent;
		notebook.setOpen(true);
		notebook.onShow();
		_opened = true;
		return true;
	}

	bool pollEvent() override { return true; }
	void saveload() override {}

	bool init(int elapsed) override {
		Notebook &notebook = *g_ngi->_notebook;
		notebook.onUpdate(elapsed);
		_scene.update(elapsed);
		return !notebook.wantsClose();
	}

	bool handleMessage(Command *cmd) override {
		if (cmd->_cmd != kCmdMessage)
			return false;
		Notebook &notebook = *g_ngi->_notebook;
		const Common::Point pos(cmd->_x, cmd->_y);
		GuiManager &gui = *_scene._guiManager;
		switch (cmd->_messageNum) {
		case kMsgMouseMove:
			gui.onMouseMove(pos);
			notebook.onMouseMove(pos);
			return true;
		case kMsgLButtonDown:
			gui.onMouseMove(pos);
			gui.onMouseLKeyDown(pos);
			notebook.onMouseLKeyDown(pos);
			return true;
		case kMsgLButtonUp: {
			gui.onMouseMove(pos);
			const bool onButton = gui.hit(pos);
			gui.onMouseLKeyUp(pos);
			if (!onButton)
				notebook.onMouseLKeyUp(pos);
			return true;
		}
		case kMsgKeyUp:
			// CNotebookController::OnKeyUp: back presses the button of the page that is shown
			if (cmd->_param == kActionCloseDialog) {
				notebook.onGuiEvent(notebook._page == Notebook::kPageTask ? "BTN_SC_NOTEBOOK_CLOSE" :
					(notebook._page == Notebook::kPageBuy ? "BTN_MENU_BAY_BACK" : "BTN_MARK_CATALOG"), "unpress");
				return true;
			}
			return false;
		default:
			return false;
		}
	}

	void update() override {
		g_ngi->_currentScene->render();
		_scene.render(false);
		renderBookmarks();
		if (g_ngi->_notebook->_page == Notebook::kPageTask)
			renderTaskPage();
		renderFoils();
	}

private:
	static void onGuiEvent(Scene &, const Common::String &id, const Common::String &event) {
		g_ngi->_notebook->onGuiEvent(id, event);
	}

	void blit(int id, int x, int y, int angle = 0) const {
		PictureObject *picture = _scene.findPictureObjectById(id, 0);
		if (picture && picture->_picture)
			picture->_picture->blitTo(g_ngi->_backgroundSurface, Common::Point(x, y), false, angle);
	}

	Dims size(int id) const {
		PictureObject *picture = _scene.findPictureObjectById(id, 0);
		return picture ? picture->getFullSize() : Dims();
	}

	void text(const BitmapFont &font, const Common::Rect &bounds, const Common::String &string) const {
		font.drawCentered(g_ngi->_backgroundSurface, bounds, string);
	}

	// CNotebookController::RenderBookMarks. The labels of the tabs are printed rotated by a quarter turn in the original;
	// they are not drawn here, only the numbers (horizontally).
	void renderBookmarks() const {
		const Notebook &notebook = *g_ngi->_notebook;
		bool green = false;
		for (int pass = 0; pass < 2; pass++) { // the tab that is open on top
			for (uint i = 0; i < notebook._tasks.size(); i++) {
				const bool selected = (int)i == notebook._current && notebook._page == Notebook::kPageTask;
				if (selected != (pass == 1))
					continue;
				int picture = kPicBookmark;
				if (selected) {
					picture = kPicBookmarkActive;
				} else if (notebook._page == Notebook::kPageTask && green) {
					picture = kPicBookmarkGreen;
				}
				if (!selected && notebook._page == Notebook::kPageTask)
					green = !green;
				const int x = 60, y = 117 + 45 * i;
				blit(picture, x, y);
				if (notebook._tasks[i]->_state == Task::kStateClosed) {
					const int offset = selected ? 8 : ((notebook._current == -1 || (int)i <= notebook._current) ? 6 : 75);
					blit(kPicCheck, x + 8, y + offset);
				}
				const Dims bookmark = size(picture);
				text(_font, Common::Rect(x, y, x + bookmark.x, y + bookmark.y), Common::String::format("%d", i + 1));
			}
		}
	}

	// CNotebookController::OnRenderMenuTask
	void renderTaskPage() const {
		const Notebook &notebook = *g_ngi->_notebook;
		const Task *task = notebook.currentTask();
		if (!task) {
			text(_font, Common::Rect(130, 210, 380, 360), _texts.getText("STR_TASK_CONTROLLER_NO_TASK"));
			return;
		}

		// Headings: the task, and the hints while the task is open
		text(_headingFont, Common::Rect(177, 121, 327, 151), _texts.getText("STR_TASK_CONTROLLER_QUESTION"));
		if (task->_state != Task::kStateClosed && sceneTutorial_isCompleted())
			text(_headingFont, Common::Rect(507, 121, 657, 151), _texts.getText("STR_TASK_CONTROLLER_HINT"));

		text(_font, Common::Rect(130, 240, 380, 360), plainText(_texts.getText(task->_textId)));
		if (task->_state == Task::kStateClosed) {
			const int angle = notebook._current < (int)notebook._angles.size() ? (int)notebook._angles[notebook._current] : 0;
			blit(kPicStamp, 180, 380, angle);
		}
		blit(kPicLine, 130, 185);

		if (notebook.isTimerShowing() && task->_state != Task::kStateClosed && notebook._blinkTimer + 199 <= 398) {
			const int time = g_ngi->_taskManager->getTime();
			const Common::String clock = Common::String::format("%02d : %02d", time / 60000, (time - 60000 * (time / 60000)) / 1000);
			const int top = 490 - (_russian ? 5 : 0);
			text(_russian ? _headingFont : _font, Common::Rect(455, top, 680, top + 74), clock);
		}

		if (task->_state != Task::kStateClosed) {
			for (uint i = 0; i < notebook._foils.size(); i++) {
				text(_font, Common::Rect(438, 200 + 110 * i - 15, 478, 200 + 110 * i + 15), Common::String::format("%d", i + 1));
				text(_hintFont, Common::Rect(479, 180 + 110 * i, 479 + 221, 180 + 110 * i + 90),
					plainText(_texts.getText(task->getHintText(notebook._foilHints[i]))));
			}
		}

		if (notebook._bonusVisible) {
			text(_font, Common::Rect(460, 505, 660, 535), _texts.getText("STR_BONUSES"));
			text(_headingFont, Common::Rect(660, 505, 720, 535), Common::String::format("%d", g_ngi->_taskManager->getBonuses()));
		}
	}

	// CNotebookController::OnRenderTopMenuTask and CFoil::Render
	void renderFoils() const {
		const Notebook &notebook = *g_ngi->_notebook;
		const Task *task = notebook.currentTask();
		if (!task || notebook._page != Notebook::kPageTask || task->_state == Task::kStateClosed)
			return;

		const Dims piece = size(kPicFoil);
		for (uint i = 0; i < notebook._foils.size(); i++) {
			const Foil &foil = *notebook._foils[i];
			blit(kPicFoilBack, foil._area.left + 4, foil._area.top + 4);
			for (int column = 0; column < foil._columns; column++) {
				for (int row = 0; row < foil._rows; row++) {
					const int index = column + row * foil._columns;
					if (foil._covered[index])
						blit(kPicFoil, foil._x + column * Foil::kPiece - piece.x / 2, foil._y + row * Foil::kPiece - piece.y / 2, foil._angles[index]);
				}
			}
		}
		for (uint i = 0; i < notebook._foils.size(); i++) {
			const Foil &foil = *notebook._foils[i];
			if (!foil.isStart())
				continue;
			const int centerX = (foil._area.left + foil._area.right) / 2;
			const int centerY = (foil._area.top + foil._area.bottom) / 2;
			int picture = kPicBlocked;
			if (!task->isHintBlocked(notebook._foilHints[i]))
				picture = notebook._pulse <= 499 ? kPicScratchAlpha : kPicScratchText; // flashes
			const Dims marker = size(picture);
			blit(picture, centerX - marker.x / 2, centerY - marker.y / 2);
		}
	}

	Scene &_scene;
	TextContainer _texts;
	BitmapFont _headingFont, _font, _hintFont;
	bool _russian = false;
	bool _opened = false;
};

} // End of anonymous namespace

// The dialog of the notebook scene, or null when it cannot be opened
BaseModalObject *sceneNotebook_create() {
	uint32 sceneId = 0;
	if (!g_ngi->_notebook || !g_ngi->_gameProject->_objectIds.findId("SC_NOTEBOOK", sceneId))
		return nullptr;
	Scene *scene = g_ngi->findScene(sceneId);
	if (!scene)
		return nullptr;
	Common::ScopedPtr<ModalNotebook> notebook(new ModalNotebook(*scene));
	return notebook->open() ? notebook.release() : nullptr;
}

} // End of namespace NGI
