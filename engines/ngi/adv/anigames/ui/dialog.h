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


#ifndef NGI_ANIGAMES_UI_DIALOG_H
#define NGI_ANIGAMES_UI_DIALOG_H

#include "ngi/adv/anigames/ui/button.h"

namespace NGI {

namespace AniGames {

struct Picture;

// The modal window with the buttons of its style (Dialog_ctor 4089C0, vtable 46CCF0)
class Dialog : public Widget {
public:
	// the bits of the style
	enum Style {
		kOk = 1,
		kCancel = 2,
		kFullScreen = 8,
		kCenterFull = 0x10,
		kCenter = 4,
		kHelp = 0x20,
		kMinimize = 0x40
	};

	Dialog(const Area &area, const char *textKey, int style);
	// Dialog_dtor (408C40): the buttons go, the clock runs again
	~Dialog() override;

	// Dialog_paint (408DB0)
	void paint() override;
	// Dialog_onCommand (4091A0): the id of a button is its index
	void onCommand(Control *child, int code) override;
	// Dialog_onKeyDown (4090D0)
	bool onKeyDown(const KeyEvent &event) override;

	// slot 16, Dialog_createButtons (4091F0)
	virtual void createButtons();
	// slot 17: the window closes; slots 18 and 19: the ok and the cancel
	virtual void onClose() {}
	virtual void onAccepted() {}
	virtual void onCanceled() {}
	// slot 20, Dialog_onIdle (409470): the help
	virtual void onHelp();
	// slot 21: the minimize button
	virtual void onMinimize() {}
	// slots 22 and 23, Dialog_onOk (4094A0), Dialog_onCancel (4094C0)
	virtual void onOk();
	virtual void onCancel();

	// Dialog_close (408DA0)
	void close();

	int style() const { return _style; }
	Button *okButton() const { return _ok; }
	Button *cancelButton() const { return _cancel; }
	Button *helpButton() const { return _help; }
	Button *minimizeButton() const { return _minimize; }
	void setActive(bool active) { _active = active; }
	void setHelpText(const Common::String &text) { _helpText = text; }

protected:
	// Dialog_center (409130)
	void center(bool fullScreen);
	// Dialog_layoutButtons (4093D0)
	void layoutButtons(int bottomGap, int rightGap);

	int _style;
	Picture *_corner;
	Picture *_plateLeft;
	Picture *_plateRight;
	Button *_ok = nullptr;
	Button *_cancel = nullptr;
	Button *_help = nullptr;
	Button *_minimize = nullptr;
	bool _active = true;
	Common::String _helpText;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
