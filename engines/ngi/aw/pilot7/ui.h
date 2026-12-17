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

#ifndef NGI_PILOT7_UI_H
#define NGI_PILOT7_UI_H

#include "common/array.h"
#include "common/rect.h"

#include "ngi/modal.h"

namespace NGI {

namespace Pilot7 {

// The small UI framework of pilot7.exe (0x428610 to 0x42B700): modal dialogs made of widgets

class Modal7 : public BaseModalObject {
public:
	/** +16: -1 while the dialog is open, else the result */
	int _result = -1;

	// vtable slot 6: the modal on top has been closed (the original calls it on the one below)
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

	void setEnabled(int flag);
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

/** a Texture or a StaticPhase: the digits of the date of a save */
struct Glyph {
	Texture *texture = nullptr;
	StaticPhase *phase = nullptr;

	bool isSet() const { return texture || phase; }
	void render(int x, int y) const;
	int height() const;
};

class SaveSlot : public UiWidget {
public:
	Glyph _glyphs[16];
	int _glyphPos[16][2];
	int _msg;
	int _index;
	int _left;
	int _top;
	int _right;
	int _bottom;
	int _hovered;
	int _saving;
	Texture *_highlight;
	/** the ScummVM slot of the file (0 to 6 of the dialogs, 10 of the finished game) */
	int _slot;

	SaveSlot(Scene *scene, int msg, int emptyId, int highlightId, int left, int top, int right, int bottom, int index, int saving);

	void onLeftDown() override;
	void updateHover() override;
	void draw() override;

	bool readFileDate(int slot);
	int getSlot() const { return _slot; }
};

class UiScreen : public Modal7 {
public:
	/** +12: the scene of the dialog, 0 when the dialog is drawn over the modal below */
	Scene *_scene = nullptr;
	Common::Array<UiWidget *> _widgets;

	UiScreen() {}
	~UiScreen() override;

	bool pollEvent() override { return true; }
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
	void saveload() override {}

	void setWidgetsEnabled(int flag);
	void addWidget(UiWidget *widget);
};

class Menu : public UiScreen {
public:
	/** +40: the menu of the credits (new game restarts) */
	int _fromCredits = 0;
	/** +44 */
	Common::Rect _rect;

	Menu();

	bool handleMessage(Command *cmd) override;
	void onChildClosed(BaseModalObject *child) override;

	int close();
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
	SaveDlg();

	bool handleMessage(Command *cmd) override;
};

class DifficultyDlg : public UiScreen {
public:
	/** +40: 1 for a new game from the menu */
	int _newGame = 0;
	/** +44 */
	char _difficulty[260];

	DifficultyDlg();

	bool handleMessage(Command *cmd) override;

	const char *getDifficulty() const { return _difficulty; }
};

class LevelQuitDlg : public UiScreen {
public:
	/** +40: the scene below */
	Scene *_below;
	/** +44 and +60 */
	Common::Rect _rect;
	Common::Rect _savedRect;

	LevelQuitDlg();

	bool handleMessage(Command *cmd) override;
	void update() override;
};

class ScenePicker : public Modal7 {
public:
	Scene *_scene;
	PictureObject *_hover;

	ScenePicker();

	bool pollEvent() override { return true; }
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
	void saveload() override {}
};

class MapModal : public UiScreen {
public:
	struct Room {
		PictureObject *pic;
		int id;
		int sound;
		int done;
		int unused;
		int iconOfsX;
		int iconOfsY;
		int destOfsX;
		int destOfsY;
	};

	/** +40 to +52: decoration anis */
	AniObject *_anis[4];
	Room _rooms[7];
	/** +308, +312 */
	int _scrollX;
	int _scrollY;
	/** +316, +320, +324, +328 */
	int _targetX;
	int _targetY;
	int _startX;
	int _startY;
	/** +332 current room, +336 first incomplete room */
	int _current;
	int _firstIncomplete;
	Texture *_doneMark;
	AniObject *_marker;
	Texture *_background;
	int _backgroundWidth;
	int _lightMode;
	int _entrance;

	MapModal(int entrance);

	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;

	void scrollStep(int snap);
	void selectRoom(int index, int snap);
	void loadRooms(Scene *scene, int entrance);
	int nextRoom();
	int prevRoom();
	void enterRoom();
	void setMode(int mode);
};

} // End of namespace Pilot7

} // End of namespace NGI

#endif
