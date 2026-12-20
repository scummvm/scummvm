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

#ifndef NGI_HALGE_HELP_H
#define NGI_HALGE_HELP_H

#include "common/array.h"
#include "common/str.h"

#include "ngi/adv/halge/game.h"

namespace NGI {

namespace Halge {

/** HelpPage (ctor 432CC0): a bubble (picture of the scene 284) with the lines of a text file */
class HelpPage {
public:
	HelpPage(Game &game, int page, int type);

	/** HelpPage_removePictures (432F30) */
	void removePictures();
	/** HelpPage_draw (432F70): the picture goes to the place and the lines are written */
	void draw(int x, int y);
	/** HelpPage_drawDefault (4330C0), HelpPage_redraw (4330E0) */
	void drawDefault();
	void redraw();
	/** HelpPage_isExpired (4330F0): only a type above 6 expires (after 72 ticks), no page is of it */
	bool isExpired(uint ticks) const;
	/** HelpPage_hitTest (433130): 1 for yes or any click, 2 for no, 0 for none */
	int hitTest(int id) const;

private:
	Game &_game;
	/** this[0], this[1], this[2]: the bubble, the button that says no, the one that says yes */
	PictureObject *_picture = nullptr;
	PictureObject *_cancel = nullptr;
	PictureObject *_ok = nullptr;
	/** this[3], this[6]: the lines */
	Common::Array<Common::String> _lines;
	/** this[4], this[5]: where the page was drawn */
	int _x = 0;
	int _y = 0;
	int _type = 0;
};

/** HelpManager (ctor 433300): one page for every type; a page that asks takes the handler */
class HelpManager {
public:
	enum {
		kPages = 7
	};

	explicit HelpManager(Game &game);
	~HelpManager();

	/** HelpManager_openPage (433360): the page of the file number is shown as the type */
	void openPage(int page, int type);
	/** HelpManager_update (4333F0): every page is drawn again and the old ones go */
	void update();
	/** HelpManager_close (433450) */
	void close(int type);
	/** HelpManager_closeWithMessage (433490): the stage gets the message, the pages 0 and 1 go */
	void closeWithMessage(int kind);
	/** HelpManager_hitAndClose (433550): the page that the id hits goes; its answer */
	int hitAndClose(int id);
	/** HelpManager_open (433920): the handler is taken until an answer; first on no, second on yes */
	void open(Message *first, Message *second);
	/** HelpManager_closeRestore (433980): the handler of the stage comes back and gets the message */
	void closeRestore(int answer);
	/** HelpManager_removeAll (433A10) */
	void removeAll();

	/** HelpDialog_handleMessage (4335C0): the handler while the pages are open */
	static void handler(Game &game, Message *message);

private:
	/** The pages: the page of an answer goes, the handler that was there comes back */
	void answer(int type, int answer);

	Game &_game;
	HelpPage *_pages[kPages];
	uint _ticks[kPages];
	/** this[14], this[15], this[16] */
	MessageHandler _saved = nullptr;
	Message *_first = nullptr;
	Message *_second = nullptr;
	/** gameGlobals[7028], gameGlobals[7032]: the place of the mouse */
	int _mouseX = 0;
	int _mouseY = 0;
};

} // End of namespace Halge

} // End of namespace NGI

#endif
