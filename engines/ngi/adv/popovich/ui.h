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

#ifndef NGI_POPOVICH_UI_H
#define NGI_POPOVICH_UI_H

#include "common/array.h"
#include "common/rect.h"

#include "graphics/surface.h"

#include "ngi/modal.h"

namespace NGI {

namespace Popovich {

// The UI framework of popovich.exe (0x422C50 to 0x4278xx), the same design as the one of pilot7:
// modal dialogs made of widgets; the modal on top is g_ngi->_modalObject, below it _parentObj (+4).

class Modal5 : public BaseModalObject {
public:
	/** +16: -1 while the dialog is open, else the result */
	int _result = -1;

	bool pollEvent() override { return true; }
	void saveload() override {}

	// vtable slot 9 (+36): the close hook, called by ESC and by the close button of the options
	virtual void onClose() {}
	// vtable slot 10 (+40): the modal on top has been closed (the original calls it on the one below)
	virtual void onChildClosed(BaseModalObject *child) {}
};

class UiWidget {
public:
	/** +4: bit 0x10 set = disabled */
	int _flags = 0;

	virtual ~UiWidget() {}

	virtual void onRightDown() {}
	virtual void onLeftDown() {}
	virtual void onLeftUp() {}
	virtual void updateHover() {}
	virtual void draw() {}

	// uiWidget_setEnabled (424060), uiWidget_isEnabled (424080); luntik has it as a slot (41A520)
	virtual void setEnabled(int flag);
	bool isEnabled() const;
};

class UiButton : public UiWidget {
public:
	PictureObject *_pic;
	int _msg;

	UiButton(Scene *scene, int msg, int picId);
	~UiButton() override;

	void onLeftDown() override;
	void updateHover() override;
	void draw() override;
};

class UiImage : public UiWidget {
public:
	PictureObject *_pic;

	UiImage(Scene *scene, int picId);
	~UiImage() override;

	void draw() override;
};

class UiSlider : public UiWidget {
public:
	PictureObject *_thumb;
	PictureObject *_hoverThumb;
	int _msg;
	int _xLeft;
	int _xRight;
	int _y;
	double _value;
	int _halfWidth;
	int _dragging;
	int _steps;

	UiSlider(Scene *scene, int xLeft, int xRight, int y, int msg, int thumbId, int hoverId, int steps);
	~UiSlider() override;

	void onLeftDown() override;
	void onLeftUp() override;
	void updateHover() override;
	void draw() override;

	void apply();
	void setValue(double value);

private:
	void followMouse();
};

// radioItem (427070): one state image of a radio group, a copy of the picture at its own position
class RadioItem : public UiWidget {
public:
	PictureObject *_pic;

	RadioItem(Scene *scene, int picId);
	~RadioItem() override;

	void draw() override;
	void setPos(int x, int y);
	bool hitTest();
};

// radioGroup (427260): the items are enabled one at a time, the enabled one is drawn
class RadioGroup : public UiWidget {
public:
	/** +8: the selected item */
	int _selected;
	Common::Array<RadioItem *> _items;

	RadioGroup(Scene *scene, int picId, const int *positions, int count, int selected);
	~RadioGroup() override;

	void onLeftDown() override;
	void updateHover() override;
	void draw() override;
};

// saveSlot (425540): the thumbnail of a save and a highlight; the slot is a ScummVM slot (D-a)
class SaveSlot : public UiWidget {
public:
	/** the thumbnail of the footer of the save, 112 x 84, in the format of the screen */
	Graphics::Surface *_thumbnail;
	int _msg;
	int _index;
	int _left;
	int _top;
	int _right;
	int _bottom;
	int _hovered;
	int _saving;
	Texture *_highlight;

	SaveSlot(Scene *scene, int msg, int emptyId, int highlightId, int left, int top, int right, int bottom, int index, int saving);
	~SaveSlot() override;

	void onLeftDown() override;
	void updateHover() override;
	void draw() override;

	int getSlot() const { return _index; }

private:
	void loadThumbnail();
};

class UiScreen : public Modal5 {
public:
	/** +12: the scene of the dialog, 0 when the dialog is drawn over the modal below */
	Scene *_scene = nullptr;
	Common::Array<UiWidget *> _widgets;

	UiScreen() {}
	~UiScreen() override;

	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;

	// uiScreen_deleteWidgets (423620)
	void deleteWidgets();
	void addWidget(UiWidget *widget);
};

// menu (4237E0): the main menu on SC_MAINMENU
class Menu : public UiScreen {
public:
	/** +40: the menu that the credits open at the start (new game, load, no way back) */
	int _fromStart = 0;
	/** +76: the rect of the scene and +92 its scroll, restored when the menu closes */
	Common::Rect _rect;
	float _scrollX = 0.0f;
	float _scrollY = 0.0f;
	/** guard: the picker button deletes the menu while a widget loop of the menu runs */
	int _depth = 0;
	bool _deleteLater = false;

	Menu();
	~Menu() override;

	bool handleMessage(Command *cmd) override;
	void update() override;
	void onChildClosed(BaseModalObject *child) override;

	int close();

private:
	bool handleMenuMessage(Command *cmd);
};

// dbgMenu (425BC0): the scene picker of the authors, SC_DBGMENU, reached by the cheat GUBED
class DbgMenu : public UiScreen {
public:
	/** +40: the rect of the scene and +56 its scroll, restored when the picker closes */
	Common::Rect _rect;
	float _scrollX = 0.0f;
	float _scrollY = 0.0f;

	DbgMenu();
	~DbgMenu() override;

	bool handleMessage(Command *cmd) override;
};

class ExitDlg : public UiScreen {
public:
	ExitDlg();

	bool handleMessage(Command *cmd) override;
};

class LoadDlg : public UiScreen {
public:
	LoadDlg();

	bool handleMessage(Command *cmd) override;
};

class SaveDlg : public UiScreen {
public:
	/** +40: the rect and the scroll of the menu that opened the dialog */
	Common::Rect _rect;
	float _scrollX = 0.0f;
	float _scrollY = 0.0f;

	SaveDlg();
	~SaveDlg() override;

	bool handleMessage(Command *cmd) override;
};

class NewGameDlg : public UiScreen {
public:
	NewGameDlg();

	bool handleMessage(Command *cmd) override;
};

class OptionsDlg : public UiScreen {
public:
	/** +40: the detail level and the subtitles radio groups, owned by the widget array */
	RadioGroup *_detail;
	RadioGroup *_subtitles;

	OptionsDlg();

	bool handleMessage(Command *cmd) override;
	void onClose() override;
};

// logo (4274F0): the logo of the studio that fades in and out
class Logo : public BaseModalObject {
public:
	/** +8: finished */
	int _finished = 0;
	PictureObject *_logo;
	/** the black cover (375 x 210 at 215, 160) whose alpha fades */
	byte _alpha = 0xFF;
	uint16 _counter = 100;

	Logo();

	bool pollEvent() override { return true; }
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
	void saveload() override {}
};

// credits (422CB0)
class Credits : public BaseModalObject {
public:
	Scene *_scene;
	PictureObject *_credits;
	/** +20 running, +24 faded in */
	int _running;
	int _fadedIn;
	int _countdown;
	int _y;
	int _minY;
	int _x;
	int _fade;
	UiButton *_close;
	void *_musicState;
	/** the alpha of the black cover (459 x 273 at 187, 160) */
	byte _coverAlpha = 0xFF;

	Credits();
	~Credits() override;

	bool pollEvent() override { return true; }
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
	void saveload() override {}

private:
	void setFade(float step, int in);
};

} // End of namespace Popovich

} // End of namespace NGI

#endif
