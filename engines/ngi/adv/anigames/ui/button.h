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


#ifndef NGI_ANIGAMES_UI_BUTTON_H
#define NGI_ANIGAMES_UI_BUTTON_H

#include "ngi/adv/anigames/ui/control.h"

namespace NGI {

namespace AniGames {

struct Picture;

// A button of a picture strip, one frame per state (Button_ctor 408480, vtable 46CBE0)
class Button : public Widget {
public:
	enum State {
		kNormal = 0,
		kPressed = 1,
		kDisabled = 2
	};

	Button(Control *parent, const Area &area, const char *tooltipKey, const char *textKey);

	// Button_paint (408510)
	void paint() override;
	// Button_onLButtonDown (4085A0), Button_onLButtonUp (408610)
	bool onLeftDown(const MouseEvent &event) override;
	bool onLeftUp(const MouseEvent &event) override;

	// slot 16, Button_getState (408580): the frame of the strip
	virtual int state() const;
	// slots 17 to 19: the button goes down, comes up, is clicked
	virtual void onPress() {}
	virtual void onRelease() {}
	virtual void onClick() {}

	// Button_setPicture (408680): the strip of the image and the height of a frame
	void setPicture(int image, int frameHeight);
	Picture *picture() const { return _picture; }
	int frameHeight() const { return _frameHeight; }
	bool pressed() const { return _pressed; }
	// the id the parent reads in its onCommand (the index of the control)
	void setIndex(int index) { _index = index; }

protected:
	Picture *_picture = nullptr;
	int _frameHeight = 0;
	int _stripTop = 0;
	bool _pressed = false;
};

// A button that stays down (ToggleButton_ctor 4086F0, vtable 46CC60)
class ToggleButton : public Button {
public:
	ToggleButton(Control *parent, const Area &area, const char *tooltipKey, const char *textKey);

	// ToggleButton_getState (408770)
	int state() const override;
	// ToggleButton_toggle (4087C0)
	void onClick() override;

	// ToggleButton_setState (4087A0)
	void setState(bool on);
	bool on() const { return _on; }

protected:
	bool _on = false;
};

// A button with a frame, a face and a shadow (FramedButton_ctor 40A660, vtable 46D000)
class FramedButton : public Button {
public:
	FramedButton(Control *parent, const Area &area, const char *tooltipKey, const char *textKey);

	// FramedButton_paint (40A6E0)
	void paint() override;
	// slot 20, FramedButton_nullsub (40A8E0): the face of the button
	virtual void drawFace(int left, int top, int right, int bottom) {}

protected:
	uint _highlight = 16769471;
};

// A framed button with a text or a picture (ImageButton_ctor 4096E0, vtable 46CD90)
class ImageButton : public FramedButton {
public:
	ImageButton(Control *parent, const Area &area, const char *tooltipKey, const char *textKey);

	// ImageButton_slot20 (4097F0)
	void drawFace(int left, int top, int right, int bottom) override;
};

// The button of a picture with the zoomed view (ZoomPicButton_ctor 40A8F0, vtable 46D088)
class ZoomPicButton : public ImageButton {
public:
	ZoomPicButton(Control *parent, const Area &area);

	// slot 16, the code at 4557D0: no frame of a state
	int state() const override { return 0; }

	// ZoomPicButton_setPicture (40A960): the height of a frame is the height of the picture
	void setPicture(Picture *picture);
};

// A small box with a text beside it (CheckBox_ctor 409920, vtable 46CE38)
class CheckBox : public ToggleButton {
public:
	CheckBox(Control *parent, const Area &area, const char *tooltipKey, const char *textKey);

	// CheckBox_paint (409A10)
	void paint() override;
};

// The caret of a text input, it blinks (BlinkCaret_ctor 408800, vtable 46CCB0)
class BlinkCaret {
public:
	explicit BlinkCaret(float period);
	virtual ~BlinkCaret() {}

	// BlinkCaret_tick (4088A0)
	void tick();
	// BlinkCaret_reset (408900): the caret is shown from now on
	void reset();
	// BlinkCaret_draw (408870): the black bar of 3 rows over y
	void draw(int x, int y);
	// slot 2: the caret changed
	virtual void onToggle() {}

	bool shown() const { return _shown; }

private:
	float _period;
	uint64 _stamp = 0;
	bool _shown = false;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
