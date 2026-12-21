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


#ifndef NGI_ANIGAMES_UI_BARS_H
#define NGI_ANIGAMES_UI_BARS_H

#include "ngi/adv/anigames/ui/control.h"

namespace NGI {

namespace AniGames {

struct Picture;

// A bar that fills with the value (ProgressBar_ctor 40AC70, vtable 46D180)
class ProgressBar : public Widget {
public:
	ProgressBar(Control *parent, const Area &area, const char *tooltipKey);

	// ProgressBar_paint (40AD90)
	void paint() override;

	// the colours of the field, of the bar and of the text (40AEA0)
	void setColors(uint field, uint bar, uint text);
	void setRange(float minimum, float maximum) {
		_min = minimum;
		_max = maximum;
		_dirty = true;
	}
	void setValue(float value) {
		_value = value;
		_dirty = true;
	}

	float minimum() const { return _min; }
	float maximum() const { return _max; }
	float value() const { return _value; }

private:
	float _min = 0;
	float _max = 0;
	float _value = 0;
	uint _fieldColor = 32512;
	uint _barColor = 65280;
	uint _textColor = 0xFFFFFF;
};

// The shared part of the sliders: a value in a range, dragged with the left button
class Slider : public Widget {
public:
	Slider(Control *parent, const Area &area, const char *tooltipKey, int maximum);

	// Slider_onLButtonUp (40B6F0)
	bool onLeftUp(const MouseEvent &event) override;

	int minimum() const { return _min; }
	int maximum() const { return _max; }
	int value() const { return _value; }
	void setRange(int minimum, int maximum) {
		_min = minimum;
		_max = maximum;
	}
	void setStep(int step) { _step = step; }

protected:
	// the value for the position, rounded to the step; the parent hears a change
	void drag(int position, int low, int high, bool clampValue);
	// the mouse down takes the capture
	bool grab(const MouseEvent &event);

	int _min = 0;
	int _max;
	int _value = 0;
	int _step = 1;
};

// A slider that goes down (VSlider_ctor 40AEE0, vtable 46D1F0)
class VSlider : public Slider {
public:
	VSlider(Control *parent, const Area &area, const char *tooltipKey);

	// VSlider_paint (40B070)
	void paint() override;
	// VSlider_onMouseMove (40B2A0), VSlider_onLButtonDown (40B1D0)
	bool onMouseMove(const MouseEvent &event) override;
	bool onLeftDown(const MouseEvent &event) override;

	// VSlider_setValue (40B350)
	void setValue(int value);

private:
	void dragTo(const MouseEvent &event);

	Picture *_thumb;
};

// A slider that goes across with a thumb and end pieces (HSlider_ctor 40B3B0, vtable 46D260)
class HSlider : public Slider {
public:
	HSlider(Control *parent, const Area &area, const char *tooltipKey);

	// HSlider_paint (40B530)
	void paint() override;
	// the dialog of the options sets the volume without telling its parent
	void setValue(int value) {
		_value = value;
		_dirty = true;
	}
	// HSlider_onMouseMove (40B720), HSlider_onLButtonDown (40B630)
	bool onMouseMove(const MouseEvent &event) override;
	bool onLeftDown(const MouseEvent &event) override;

private:
	void dragTo(const MouseEvent &event);

	Picture *_rightEnd;
	Picture *_thumb;
	Picture *_leftTrack;
	Picture *_rightTrack;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
