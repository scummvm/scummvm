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


#include "ngi/debugger/dt-internal.h"

namespace NGI {
namespace DT {

struct AnimationsState {
};

void initAnimations() {
	_state->_animations = new AnimationsState();
}

void showAnimations() {
	if (!_state->_showAnimations)
		return;

	if (ImGui::Begin("Animations", &_state->_showAnimations))
		ImGui::TextDisabled("not written yet");

	ImGui::End();
}

void selfTestAnimations() {
}

void cleanupAnimations() {
	delete _state->_animations;
	_state->_animations = nullptr;
}

} // namespace DT
} // namespace NGI
