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

#ifndef NGI_NEWBARMALEI_MOVIE_H
#define NGI_NEWBARMALEI_MOVIE_H

#include "common/str.h"

#include "ngi/ngi32vrt.h"
#include "ngi/adv/newbarmalei/fls.h"

namespace NGI {

namespace Newbarmalei {

/** What the movie player needs from the game: the messages, the palette, the screen and the keys */
class MovieHost {
public:
	virtual ~MovieHost() {}

	/** Movie_play (4074C0): the menu object goes and the first stage flag is set */
	virtual void movieStart() = 0;
	/** g_paused: sets it and returns what it was */
	virtual bool setPaused(bool paused) = 0;
	/** Movie_onFrame (407830): the message of a cue goes to the handler, then the hint text */
	virtual void sendCue(uint16 message) = 0;
	/** The palette of a frame: the global palette gets a copy, ngiSetPalette */
	virtual void setPalette(const byte *bgr0) = 0;
	/** palette_fadeIn (479C30): the first palette of a movie fades in */
	virtual void fadeIn(const byte *bgr0) = 0;
	/** vrtFlush of the context of the movie */
	virtual void flush() = 0;
	/** PeekMessage of the key messages, not removed: the virtual key of the first one */
	virtual bool peekKey(int &key) = 0;
	/** PeekMessage of the key messages with the removal of the first one */
	virtual void removeKey() = 0;
	/** InterfaceMenu_run (4064B0): the menu of the key ESC, not 0 ends the movie */
	virtual int runMenu() = 0;
};

/** The movies: name.mv is a library of NGB frames, name.fls the messages that go out at frames */
class MoviePlayer {
public:
	enum {
		kKeyEscape = 27,
		kKeySpace = 32
	};

	MoviePlayer(MovieHost &host, Vrt &context);

	/** Movie_play (4074C0): the result is the one of the menu; ESC opens it, SPACE ends the movie */
	int play(const Common::String &name, bool fadeIn, bool menuOnEscape, bool skipOnSpace);
	/** movie_play (47B590): the frames of the library, shifted by dx and dy */
	int playFrames(const Common::String &fileName, int dx, int dy, bool fadeIn, bool menuOnEscape, bool skipOnSpace);

	/** The cues of the movie that plays */
	FlsCues &cues() { return _cues; }

private:
	MovieHost &_host;
	Vrt &_context;
	FlsCues _cues;
	bool _useCues = false;
};

} // End of namespace Newbarmalei

} // End of namespace NGI

#endif
