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
#include "ngi/gameloader.h"
#include "ngi/adv/fullpipe/constants.h"
#include "ngi/adv/fullpipe/mobile/finalflic.h"

namespace NGI {

namespace Fullpipe {

// CFinalFlic::CFinalFlic (198368)
FinalFlic::FinalFlic() {
}

// CFinalFlic::OnRender (198394)
void FinalFlic::onRender() {
	if (_flags & kFadeIn) {
		_alpha += 10;
		if (_alpha > 254) {
			_flags &= ~kFadeIn;
			_alpha = 255;
		}
	} else if (_flags & kFadeOut) {
		_alpha -= 10;
		if (_alpha <= 0) {
			_flags &= ~kFadeOut;
			_alpha = 0;
		}
	}
}

// CFinalFlic::OnUpdate (198408)
void FinalFlic::onUpdate(uint32 elapsed) {
	if (_playing)
		return;

	if (_alpha > 0) {
		_flags |= kFadeOut;
	} else {
		g_ngi->popScene();
		g_ngi->pushScene(SC_TITLES);
	}
}

// CFinalFlic::StopFinal (198438): CGame::SetScene(SC_FINAL1, 0)
void FinalFlic::stopFinal() {
	g_ngi->_gameLoader->preloadScene(SC_FINAL1, 0);
}

} // End of namespace Fullpipe

} // End of namespace NGI
