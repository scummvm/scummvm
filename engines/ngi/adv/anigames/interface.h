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


#ifndef NGI_ANIGAMES_INTERFACE_H
#define NGI_ANIGAMES_INTERFACE_H

#include "common/scummsys.h"
#include "common/str.h"

namespace NGI {

namespace AniGames {

class SoundManager;

/** A sound of nas.dll (the object of CreateSound): releasing it (slot 1) is destroying it */
class ISound {
public:
	virtual ~ISound() {}

	/** Slot 2 (10003470): Play */
	virtual void play(bool loop) = 0;
	/** Slot 3 (100034A0): Stop and back to the start */
	virtual void stop() = 0;
	/** Slot 5 (100034F0): the volume 0.0 .. 1.0 */
	virtual void setVolume(float volume) = 0;
	/** Slot 8 (100035A0): the status bit of playing */
	virtual bool isPlaying() = 0;
};

/** An adviser of Leo.exe as the client calls it (vtable at 471DB8: slots 0, 2, 3, 4, 5, 6, 7, 8) */
class IAdviser {
public:
	virtual ~IAdviser() {}

	/** Slot 0 (456ED0): the adviser works the way 0 (off), 1 (solver), 2 (adviser), 3 (informer) */
	virtual void setMode(int mode) = 0;
	/** Slot 2 (456EC0): the way he works now */
	virtual int mode() = 0;
	/** Slot 3 (454630): the salary of a month */
	virtual int salary() = 0;
	/** Slot 4 (454640): the description, the name of the window */
	virtual Common::String description() = 0;
	/** Slot 5 (454650): the greeting when the card of the employee is clicked */
	virtual Common::String greeting() = 0;
	/** Slot 6 (456F40): the text of the way he works now */
	virtual Common::String text() = 0;
	/** Slot 7 (456F50): the answer 0 .. 4 is there */
	virtual bool isAnswerAvailable(int index) = 0;
	/** Slot 8 (456FA0): the text of the answer */
	virtual Common::String answerText(int index) = 0;
};

/** What Leo.exe gives the client: vtable off_46D7C0 without the screen and null slots */
class IGameServer {
public:
	virtual ~IGameServer() {}

	/** Slot 1: the sound manager of nas.dll */
	virtual SoundManager *soundManager() = 0;
	/** Slot 2: the folder of the game, with the separator at its end */
	virtual Common::String rootFolder() = 0;
	/** Slot 3: the text of a key */
	virtual Common::String text(const Common::String &key) = 0;
	/** Slot 4: the file of a font of the resources by its file name, owned by the server */
	virtual const byte *font(const Common::String &name) = 0;
	/** Slot 5: a wave by its file name; null when there is none */
	virtual ISound *loadWave(const Common::String &name, bool flag) = 0;
	/** Slot 6 (456800): the adviser of the index */
	virtual IAdviser *adviser(int index) = 0;
	/** Slot 8 (412E70): the mini game of the kind ended with the result of its scene */
	virtual void finish(int kind, int result) = 0;
};

/** What the server calls in AniGames.dll (vtable off_1007F000) */
class IGameClient {
public:
	virtual ~IGameClient() {}

	/** Slot 0: a game of the kind 1..11 starts */
	virtual void start(int kind) = 0;
	/** Slot 1: the client ends */
	virtual void release() = 0;
	/** Slot 2: a message of the window (WM_*), false for one that is not known */
	virtual bool processMessage(int message, uint32 wParam, uint32 lParam) = 0;
	/** Slot 3: a step of the idle loop */
	virtual void tick() = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
