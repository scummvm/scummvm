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

#ifndef NGI_DOBRYNYA_UI_H
#define NGI_DOBRYNYA_UI_H

#include "common/array.h"
#include "common/rect.h"

#include "graphics/surface.h"

#include "ngi/modal.h"
#include "ngi/messages.h"
#include "ngi/adv/popovich/ui.h"

namespace NGI {

namespace Dobrynya {

// The UI of dobrynya.exe (0x420200 to 0x4249xx): popovich design, other cursors and dialogs.
// A widget that only differs in a cursor id derives from the popovich one.

enum {
	kCursorArrow = 379,
	kCursorHand = 380
};

// the commands of the hover buttons (uiHoverButton_initCommands 422570)
enum {
	kMsgHoverOn = 100,
	kMsgHoverOff = 101
};

// uiScreen (CUIDialog, 423010): the cursor is 379, init runs the close hook
class UiScreen : public Popovich::UiScreen {
public:
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
};

// uiButton_ctorSameId (423360): the message id is the picture id
class UiButton : public Popovich::UiButton {
public:
	UiButton(Scene *scene, int id);

	void updateHover() override;
};

// uiToggleButton (4833A8): a button that tells its screen when the cursor enters or leaves it
class HoverButton : public UiButton {
public:
	/** +16: the screen that gets the commands */
	BaseModalObject *_owner;
	/** +20: message 100 with the id of the button as its parameter */
	Command _hoverOn;
	/** +92: message 101 */
	Command _hoverOff;

	HoverButton(Scene *scene, int id, BaseModalObject *owner);
	~HoverButton() override;

	void updateHover() override;

private:
	void initCommands(BaseModalObject *owner);
};

class UiSlider : public Popovich::UiSlider {
public:
	UiSlider(Scene *scene, int xLeft, int xRight, int y, int msg, int thumbId, int hoverId, int steps);

	void updateHover() override;
};

// uiImage (483550): the base of the radio item, a picture and the flag that it is owned
class UiImage : public Popovich::UiWidget {
public:
	/** +8 */
	PictureObject *_pic = nullptr;
	/** +12: the picture is deleted by the destructor */
	int _owned = 0;

	UiImage() {}
	~UiImage() override;
};

// radioItem (vtable 4835A0)
class RadioItem : public UiImage {
public:
	RadioItem(Scene *scene, int picId);

	void draw() override;
	void setPos(int x, int y);
	bool hitTest();
};

// radioGroup (vtable 4835C8)
class RadioGroup : public Popovich::UiWidget {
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

// saveSlot (483578, 0x258 bytes): thumbnail, frame and highlight; the slot is a ScummVM slot
class SaveSlot : public Popovich::UiWidget {
public:
	/** +8: the thumbnail of the footer of the save, 108 x 81, in the format of the screen */
	Graphics::Surface *_thumbnail;
	/** +12 */
	int _msg;
	/** +16 */
	int _index;
	/** +28, +32, +36, +40 */
	int _left;
	int _top;
	int _right;
	int _bottom;
	/** +44 */
	int _hovered;
	/** +48 */
	int _saving;
	/** +52: the texture of the highlight, +580 the one of the frame */
	Texture *_highlight;
	Texture *_frame;
	/** +584, +588: the offset of the highlight, +592, +596 the one of the frame */
	int _highlightDx;
	int _highlightDy;
	int _frameDx;
	int _frameDy;

	SaveSlot(Scene *scene, int msg, int frameId, int highlightId, const Common::Rect &rect, int index, int saving,
			const Common::Point &highlightOffset, const Common::Point &frameOffset);
	~SaveSlot() override;

	void onLeftDown() override;
	void updateHover() override;
	void draw() override;

	int getSlot() const { return _index; }

private:
	void loadThumbnail();
};

// logo (483258, 0x18 bytes): the logo of the studio that fades in and out, then the next movie
class Logo : public BaseModalObject {
public:
	/** +8: finished */
	int _finished = 0;
	/** +12: the picture PIC_PIPE_LOGO of the common scene */
	PictureObject *_logo;
	/** +20, +22: the alpha of the black cover (375 x 210 at 215, 160) and the counter */
	byte _alpha = 0xFF;
	uint16 _counter = 100;

	Logo();

	bool pollEvent() override { return true; }
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
	void saveload() override {}
};

// the movie of the intro: the engine plays it at once, the flag skipIntro skips it
void playVideo(ModalVideoPlayer *player, const char *name);

// CCreditsDialog (4833F8, 0xBB4 bytes): the scrolling text of the credits on SC_CREDITSMENU
class Credits : public UiScreen {
public:
	/** +40: PIC_CREDITS_TEXT */
	PictureObject *_credits;
	/** +44, +48 */
	int _running;
	int _extra;
	/** +52, +56, +60, +64 */
	int _countdown;
	int _y;
	int _minY;
	int _x;
	/** +72: the sound state that the dtor puts back */
	void *_musicState;

	Credits();
	~Credits() override;

	bool init(int counterdiff) override;
};

// CModalObject (483420, 0x18 bytes): the information card, a picture of the common scene
class ModalObject : public BaseModalObject {
public:
	/** +8 */
	int _active;
	/** +12 */
	PictureObject *_picture;
	/** +16, +20 */
	int _pictureId;
	int _time;

	ModalObject(int pictureId, int time);

	bool pollEvent() override { return true; }
	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
	void update() override;
	void saveload() override {}

	// modalObject_setup (422DD0): not the slot, the setup run by the message handler
	bool initPicture();
};

// menu (483320, 0x68 bytes): the main menu on SC_MAINMENU, the result is the message of the button
class Menu : public UiScreen {
public:
	/** +96, +100: a3 and a2 of the ctor */
	int _noBack;
	int _noSave;
	/** +72: the rect of the scene and +88 its scroll, restored by the dtor */
	Common::Rect _rect;
	float _scrollX = 0.0f;
	float _scrollY = 0.0f;

	Menu(int noSave, int noBack);
	~Menu() override;

	bool handleMessage(Command *cmd) override;
};

// slotScreen (483348, 0x30 bytes): the save (mode 1) and load (mode 2) screen with nine slots
class SlotScreen : public UiScreen {
public:
	/** +40: 1 saves, 2 loads */
	int _mode;
	/** +44: the backdrop of the load screen */
	PictureObject *_background;

	explicit SlotScreen(int mode);

	bool handleMessage(Command *cmd) override;
	void update() override;
};

// options (483380, 0x30 bytes): two sliders and two radio groups on scene 900
class OptionsDlg : public UiScreen {
public:
	/** +40, +44: the detail level and the subtitles groups, owned by the widget array */
	RadioGroup *_detail;
	RadioGroup *_subtitles;

	OptionsDlg();

	bool handleMessage(Command *cmd) override;
	void update() override;
	void onClose() override;
};

// CYesNoDialog (4833D0, 0x38 bytes): the confirmation with the serpent animation
class YesNoDialog : public UiScreen {
public:
	/** +40, +44: the message ids of the buttons yes and no */
	int _yesId;
	int _noId;
	/** +48: bit 0 the no button is under the cursor, bit 1 the yes button */
	int _hover;
	/** +52: ANI_SC_EXITMENU_ZMEI */
	AniObject *_serpent;

	YesNoDialog(int sceneId, int yesId, int noId);

	bool handleMessage(Command *cmd) override;
	bool init(int counterdiff) override;
};

} // End of namespace Dobrynya

} // End of namespace NGI

#endif
