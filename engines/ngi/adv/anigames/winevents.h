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


#ifndef NGI_ANIGAMES_WINEVENTS_H
#define NGI_ANIGAMES_WINEVENTS_H

#include "common/events.h"

namespace NGI {

namespace AniGames {

class App;

// The events of the host as the window procedure of Leo.exe gets them (WndProc 40FE00)
class WindowEvents {
public:
	explicit WindowEvents(App *app) : _app(app) {}

	// the mouse and key messages go to the dispatcher, the focus to the application
	void handle(const Common::Event &event);
	// FlushInput (45B6B0): a key or mouse message is dropped, the state of the buttons stays right
	void flush(const Common::Event &event);

	// the virtual key code of Windows for a key of the host, 0 for none
	static int virtualKey(Common::KeyCode code);
	// the character of WM_CHAR in the code page 1251, 0 if there is none
	static int character(uint16 unicode);

private:
	void sendMouse(uint message, const Common::Point &position, int wheel);

	App *_app;
	int _buttons = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
