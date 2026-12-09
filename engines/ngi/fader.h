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

#ifndef NGI_FADER_H
#define NGI_FADER_H

#include "common/scummsys.h"

#include "ngi/gobject.h"

namespace NGI {

/** CFader: fade to black and back (kFadeIn, kWait, kFadeOut, kIdle); intro and chapter dialog */
class Fader : public GObject {
public:
	enum State {
		kIdle = 0,
		kFadeIn = 1,
		kWait = 2,
		kFadeOut = 3
	};

	/** CFader::CFader (F773C) */
	Fader() {}

	/** CFader::StartFade: fade in for delayIn ms, wait for delayWait, fade out for delayOut */
	void startFade(int delayIn, int delayWait, int delayOut);
	void stopFade();
	void setState(int state);
	int getState() const { return _state; }
	void setAlpha(float alpha) { _alpha = alpha; }
	float getAlpha() const { return _alpha; }
	void setDelayIn(int delay) { _delayIn = delay; }
	int getDelayIn() const { return _delayIn; }
	void setDelayWait(int delay) { _delayWait = delay; }
	int getDelayWait() const { return _delayWait; }
	void setDelayOut(int delay) { _delayOut = delay; }
	int getDelayOut() const { return _delayOut; }
	void setFadeParams(int state, float alpha, int delayIn, int delayOut, int delayWait);
	/** CFader::OnUpdate: advances the fade and returns the state */
	int onUpdate(uint32 elapsed);
	/** CFader::OnRender: the black quad over the screen (opacity = alpha) in states 0, 1, 3 */
	void onRender();

private:
	void setNextState();
	void checkState(uint32 elapsed);

	int _elapsed = 0; // +8: the time in the current state
	int _delayIn = 0; // +12
	int _delayWait = 0; // +16
	int _delayOut = 0; // +20
	int _duration = 0; // +24: the length of the current state
	float _alpha = 0; // +28: the opacity of the black
	int _state = kIdle; // +32
};

} // End of namespace NGI

#endif // NGI_FADER_H
