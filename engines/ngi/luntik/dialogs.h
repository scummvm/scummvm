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

#ifndef NGI_LUNTIK_DIALOGS_H
#define NGI_LUNTIK_DIALOGS_H

#include "ngi/adv/popovich/ui.h"

// The dialogs of luntik.exe (0x416FA0 to 0x41ABD0): the widgets of the dialog scenes, the base of
// the
// dialogs that the hero talks in and the exit and change player dialogs. A dialog is a modal object
// of its own scene, the result is -1 while it is open

namespace NGI {

class BaseModalObject;
class Scene;

namespace Luntik {

// A button of a dialog scene (vtable 4788AC, 20 bytes): lit while the cursor is on its picture,
// the click
// sends the picture id as a message. The base of the widgets is the one of popovich
class Button : public Popovich::UiWidget {
public:
	// uiButton_ctor (41A570)
	Button(Scene *scene, int pictureId, int sound);
	// uiButton_dtor (41A5F0)
	~Button() override;

	// uiButton_onClick (41A6E0), uiButton_updateHover (41A640), uiButton_draw (41A790)
	void onLeftDown() override;
	void updateHover() override;
	void draw() override;
	// uiButton_setSelected (41A7A0): a selected button stays lit and ignores the cursor
	void setSelected(bool selected);

	PictureObject *_pic; // +8
	int _msg; // +12: the picture id
	int _sound; // +16

protected:
	bool isHit() const;
};

// A button whose hover is said by the hero (vtable 4788D8, 24 bytes)
class HoverButton : public Button {
public:
	// uiHoverButton_ctor (41A7E0): +20 is not set by the original
	HoverButton(Scene *scene, int pictureId, int sound) : Button(scene, pictureId, sound) {}

	// uiHoverButton_updateHover (41A840)
	void updateHover() override;

	int _talkId = -1; // +20
};

// The button that says a part when it is clicked (vtable 478904, 24 bytes)
class TalkButton : public HoverButton {
public:
	// uiTalkButton_ctor0 (41A810), uiTalkButton_ctor (41A920): the talk id is the third argument
	TalkButton(Scene *scene, int pictureId, int talkId, int sound) : HoverButton(scene, pictureId, sound) {
		_talkId = talkId;
	}

	// uiTalkButton_onClick (41A9F0), uiTalkButton_updateHover (41A950)
	void onLeftDown() override;
	void updateHover() override;
};

// A picture of the dialog scene that is shown with the dialog (vtable 478930, 16 bytes)
class Marker : public Popovich::UiWidget {
public:
	// uiMarker_ctor (41AB60)
	Marker(Scene *scene, int pictureId, int flags);
	// uiImage_dtor (41AAF0)
	~Marker() override;

	void draw() override;
	// uiMarker_show (41ABD0)
	void show();

	PictureObject *_pic; // +8
	int _owned = 0; // +12
};

// CUIDialog (RTTI 4787F0, vtable 478844, 40 bytes): the widgets of a scene of its own
class UiDialog : public Popovich::UiScreen {
public:
	// uiScreen_ctor (41A240)
	UiDialog() {}
	// uiScreen_dtor (41A2A0): the widgets go, the scene of the dialog is unloaded
	~UiDialog() override;

	// uiScreen_handleMessage (41A410), uiScreen_init (41A3B0), uiScreen_update (41A360)
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
};

// CTalkingDialog (RTTI 478670, vtable 4787A0, 68 bytes): the hero of the scene is the hero of the
// dialog scene
class TalkingDialog : public UiDialog {
public:
	// TalkingDialog_ctor (419070)
	TalkingDialog();
	// TalkingDialog_dtorBody (419120): the scene and the hero are back
	~TalkingDialog() override;

	// TalkingDialog_handleMessage (419300), TalkingDialog_init (419210), TalkingDialog_update (4192E0)
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
	// TalkingDialog_enter (4191C0): the scene of the dialog is the current one, the global anis are
	// in it
	void enter();

	Scene *_savedScene; // +40
	AniObject *_hero; // +44
	int _heroX; // +48
	int _heroY; // +52
	int _heroMovement; // +56
	int _heroZ; // +60
	int _closeFlag = 0; // +64
};

// CYesNoDialog (vtable 4786C8, 80 bytes): the question of the exit
class YesNoDialog : public TalkingDialog {
public:
	// YesNoDialog_ctor (417C10): the scene, the pictures of yes and no and their sounds
	YesNoDialog(int sceneId, int yesId, int noId, int yesSound, int noSound);

	// YesNoDialog_handleMessage (417E60)
	bool handleMessage(Command *cmd) override;

	int _yesId; // +68
	int _noId; // +72
	int _answer = 0; // +76
};

// CChangePlayerDialog (vtable 478718, 72 bytes): the six profiles
class ChangePlayerDialog : public TalkingDialog {
public:
	// ChangePlayerDialog_ctor (4181A0)
	ChangePlayerDialog();

	// ChangePlayerDialog_handleMessage (418770), onClose (418860)
	bool handleMessage(Command *cmd) override;
	void onClose() override;

	// ChangePlayerDialog_selectPlayer (418730)
	void selectPlayer(int player);

	int _startPlayer; // +68
};

// CCreditsDialog (vtable 4786F0, 0xBB4 bytes): the scrolling text of the credits
class Credits : public UiDialog {
public:
	// credits_ctor (417F10)
	Credits();
	// credits_dtor (418040): the music of the game is back
	~Credits() override;

	// credits_init (4180B0)
	bool init(int counterdiff) override;

	PictureObject *_credits; // +40
	int _running = 1; // +44
	int _extra = 0; // +48
	int _countdown; // +52
	int _y = 570; // +56
	int _minY; // +60
	int _x = 272; // +64
	void *_musicState; // +72
};

// game_onEndModal (4012E0): the dialog on top has ended; the dialog below it is the result
BaseModalObject *game_onEndModal(BaseModalObject *modal);
// updateScreen_step (4017D0): the modal on top is over
void modalClosed();
// game_enterMenu (404390): the menu of the book, SC_CREDITS, SC_CHANGEPLAYER or SC_ALBUM
void game_enterMenu(int sceneId);
// game_openDebugMenu (401360): STUB, the menu of the authors is not ported
void game_openDebugMenu();

} // End of namespace Luntik

} // End of namespace NGI

#endif
