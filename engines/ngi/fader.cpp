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
#include "ngi/fader.h"

namespace NGI {

// CFader::StopFade
void Fader::stopFade() {
	_elapsed = 0;
	_state = kIdle;
}

// CFader::SetState
void Fader::setState(int state) {
	_state = state;
	_elapsed = 0;
	switch (state) {
	case kIdle:
		_duration = 0;
		break;
	case kFadeIn:
		_duration = _delayIn;
		break;
	case kWait:
		_duration = _delayWait;
		break;
	case kFadeOut:
		_duration = _delayOut;
		break;
	default:
		break;
	}
}

// CFader::SetFadeParams
void Fader::setFadeParams(int state, float alpha, int delayIn, int delayOut, int delayWait) {
	_state = state;
	_alpha = alpha;
	_delayIn = delayIn;
	_delayOut = delayOut;
	_delayWait = delayWait;
	switch (state) {
	case kIdle:
		_duration = 0;
		_elapsed = 0;
		break;
	case kFadeIn:
		_duration = delayIn;
		_elapsed = (int)((float)delayIn * (1.0f - alpha));
		break;
	case kWait:
		_duration = delayWait;
		_elapsed = 0;
		break;
	case kFadeOut:
		_duration = delayOut;
		_elapsed = (int)((float)delayOut * alpha);
		break;
	default:
		break;
	}
}

// CFader::StartFade
void Fader::startFade(int delayIn, int delayWait, int delayOut) {
	_delayOut = delayOut;
	_delayIn = delayIn;
	_delayWait = delayWait;
	_state = kIdle;
	setNextState();
}

// CFader::SetNextState
void Fader::setNextState() {
	_elapsed = 0;
	switch (_state) {
	case kIdle:
		_alpha = 1.0f;
		_state = kFadeIn;
		_duration = _delayIn;
		break;
	case kFadeIn:
		_alpha = 0;
		_state = kWait;
		_duration = _delayWait;
		if (_duration == 0) {
			if (_delayOut != 0) {
				_state = kFadeOut;
				_duration = _delayOut;
			} else {
				_state = kIdle;
			}
		}
		break;
	case kWait:
		_alpha = 0;
		_state = kFadeOut;
		_duration = _delayOut;
		if (_duration == 0)
			_state = kIdle;
		break;
	case kFadeOut:
		_alpha = 1.0f;
		_duration = 0;
		_state = kIdle;
		break;
	default:
		break;
	}
}

// CFader::CheckState
void Fader::checkState(uint32 elapsed) {
	if (_duration >= 0) {
		_elapsed += elapsed;
		if (_elapsed >= _duration) {
			_elapsed = _duration;
			setNextState();
		}
	}
}

// CFader::OnUpdate
int Fader::onUpdate(uint32 elapsed) {
	switch (_state) {
	case kWait:
		checkState(elapsed);
		_alpha = 0;
		return _state;
	case kFadeOut:
		_alpha = (float)_elapsed / (float)_duration;
		checkState(elapsed);
		break;
	case kFadeIn:
		_alpha = (float)(_duration - _elapsed) / (float)_duration;
		checkState(elapsed);
		break;
	default:
		break;
	}
	return _state;
}

// CFader::OnRender
void Fader::onRender() {
	if (_state != kIdle && _state != kFadeIn && _state != kFadeOut)
		return;
	const Graphics::ManagedSurface &frame = g_ngi->_backgroundSurface;
	// the quad covers the widescreen margins; drawAlphaRectangle's brightness is inverse to opacity
	const int brightness = CLIP<int>((int)(255.0f * (1.0f - _alpha)), 0, 255);
	if (brightness < 255)
		g_ngi->drawAlphaRectangle(0, 0, frame.w, frame.h, brightness);
}

} // End of namespace NGI
