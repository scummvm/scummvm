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

#include "common/textconsole.h"

#include "ngi/ngi.h"
#include "ngi/luntik/luntik1/scenes.h"

// The mini game scenes that are not ported yet: entered, but empty

namespace NGI {

namespace Luntik {

namespace Luntik1 {

// sc11_init (4093C0)
void sc11_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc11_init");
}

// sc11_messageHandler (409330)
int sc11_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc12_init (40A600)
void sc12_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc12_init");
}

// sc12_messageHandler (40A590)
int sc12_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc21_init (40BBA0)
void sc21_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc21_init");
}

// sc21_messageHandler (40BB10)
int sc21_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc22_init (40D880)
void sc22_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc22_init");
}

// sc22_messageHandler (40D7A0)
int sc22_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc31_init (40F2B0)
void sc31_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc31_init");
}

// sc31_messageHandler (40F220)
int sc31_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc32_init (410C80)
void sc32_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc32_init");
}

// sc32_messageHandler (410C10)
int sc32_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc41_init (412860)
void sc41_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc41_init");
}

// sc41_messageHandler (4127F0)
int sc41_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc42_init (413620)
void sc42_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc42_init");
}

// sc42_messageHandler (4135B0)
int sc42_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc51_init (4145E0)
void sc51_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc51_init");
}

// sc51_messageHandler (414550)
int sc51_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

// sc52_init (415BB0)
void sc52_init(Scene *scene, const Entrance &entrance) {
	warning("STUB/untested: sc52_init");
}

// sc52_messageHandler (415B20)
int sc52_messageHandler(Command *cmd) {
	return Dobrynya::sceneHandler_forwardOnly(cmd);
}

} // End of namespace Luntik1

} // End of namespace Luntik

} // End of namespace NGI
