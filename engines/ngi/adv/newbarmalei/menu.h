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
#ifndef NGI_ADV_NEWBARMALEI_MENU_H
#define NGI_ADV_NEWBARMALEI_MENU_H

#include "common/rect.h"

#include "ngi/adv/newbarmalei/newbarmalei.h"

namespace NGI {

namespace Newbarmalei {

/** The menu (InterfaceMenu, 0x38 bytes, ctor 4055D0): panel, buttons and sliders over the scene */
class InterfaceMenu {
public:
	enum {
		kPanelKinds = 4,
		kSliderSteps = 3,
		kPanelFirst = 0x90D,
		kPanelLast = 0x910
	};

	/** InterfaceMenu_ctor (4055D0): kind is the panel (0 to 3), track -1 the main menu, up to 50 the
	    question with the picture of the track, above 50 the one with two buttons */
	InterfaceMenu(Game &game, int kind, int track);
	/** InterfaceMenu_dtor (406060) */
	~InterfaceMenu();

	/** InterfaceMenu_closeAnimation (405E50) */
	void closeAnimation();
	/** InterfaceMenu_hitTest (406280): 0 to 2 buttons, 3 and 4 sliders, 5 to 7 levels, -1 nothing */
	int hitTest(int x, int y);
	/** InterfaceMenu_getOrigin (405530): the top left of the panel */
	Common::Point origin();
	/** InterfaceMenu_drawShadow (4038D0) */
	void drawShadow();
	/** InterfaceMenu_drawSliders (403960) */
	void drawSliders();

	/** InterfaceMenu_handleMessage (403A80), the Dialog A (405AA0) and B (404FA0) */
	static void handleMessage(Game &game, Message *message);
	static void handleMessageDialogA(Game &game, Message *message);
	static void handleMessageDialogB(Game &game, Message *message);

	/** 0 while open; 1: closes, 2: the game ends, 3 and 4: another menu, -1 and -2: panel closes */
	int _state = 0;
	/** [2], [3]: the pictures of the sliders of the music and of the sounds;
	    [8]: the one that is dragged, or the picture of the question */
	PictureObject *_music = nullptr;
	PictureObject *_sounds = nullptr;
	PictureObject *_dragged = nullptr;
	/** [4], [5]: the point of the last click; [6], [7]: where the slider is held */
	Common::Point _click = Common::Point(-1, -1);
	Common::Point _hold;
	/** [9] to [11]: the buttons */
	AniObject *_buttons[3] = {nullptr, nullptr, nullptr};
	/** [12]: what the last click hit, [13]: the track or -1 */
	int _hover = -1;
	int _track = 0;
	/** dword_4E71D0 */
	int _kind = 0;
	/** The hit test rectangles (rc, 4E71D8): the three buttons, two unused, the difficulty levels */
	Common::Rect _rects[8];
	/** dword_4E7258: the places of the buttons from the origin of the panel */
	const int (*_places)[2] = nullptr;
	/** dword_4E7280, dword_4E7284: half the size of the picture of the question */
	Common::Point _half;
	/** The handler that was there (savedHandler 4E7278), the scroll of the scene (4E7288, 4E728C) */
	MessageHandler _saved = nullptr;
	float _sceneX = 0;
	float _sceneY = 0;

	Game &_game;

	/** The ids of the objects of the scene 2316 for the kind (word_4CE278 to word_4CE2A0) */
	static const uint16 kQuestionButtons[kPanelKinds];
	static const uint16 kButtonIds[kPanelKinds];
	static const uint16 kShadowIds[kPanelKinds];
	static const uint16 kPanelIds[kPanelKinds];
	static const uint16 kSliderIds[kPanelKinds];
	static const uint16 kSliderPictureIds[kPanelKinds];
};

}

}

#endif
