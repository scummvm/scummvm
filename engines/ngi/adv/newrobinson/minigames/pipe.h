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

#ifndef NGI_NEWROBINSON_MINIGAMES_PIPE_H
#define NGI_NEWROBINSON_MINIGAMES_PIPE_H

#include "ngi/adv/newrobinson/minigames/minigame.h"

namespace NGI {

namespace Newrobinson {

/** The tubes of the organ and the places along the bottom */
enum {
	kPipeTubes = 8,
	kPipeQueue = 50
};

/** A tube (60 bytes): the box of its place below, the picture and where it is */
struct PipeTube {
	NgbPtr _ngb;
	/** The place of the picture */
	int _x = 0;
	int _y = 0;
	/** Where the tube lies when it is not in the organ */
	int _homeX = 0;
	int _homeY = 0;
	/** The box of the place number of this tube along the bottom */
	Common::Rect _place;
	/** The place of the organ that the tube is in, -1 for none */
	int _slot = -1;
};

/** The organ pipes (game 4): the tubes go in the right order and the melody plays */
class Pipe : public MiniGame {
public:
	Pipe(Game &game, MiniGameMemory &memory, int param) : MiniGame(game, memory, param) {
	}

	// Pipe_init (1000D900)
	void init() override;
	// Pipe_idle (1000D690)
	void idle() override;
	// Pipe_onKeyDown (1000E4E0)
	void keyDown(int key) override;
	// Pipe_onLButtonDown (1000DE30)
	void leftButtonDown(const Common::Point &point) override;
	// Pipe_onMouseMove (1000E460)
	void mouseMove(const Common::Point &point) override;

	/** The state that the self tests read */
	PipeTube _tubes[kPipeTubes];
	int _held = -1;
	/** 0 nothing, 1 the melody was asked for, 2 the movie of the button is over */
	int _phase = 0;
	/** The place of the hero (0 to 7) and the place that the last command goes to */
	int _position = 0;
	int _target = 0;
	/** The tubes by their places: 0 for an empty place, else the number of the tube plus 1 */
	void slotsOfTubes(int *slots) const;
	/** The two rows that finish the game */
	static bool isWinning(const int *slots);

private:
	// the movies of the hero: SDT 14 to 23, then 24 and 25
	Common::SharedPtr<MovieSlot> _slots[12];
	// the sounds of the tubes: WDT 24 to 32
	SoundPtr _pipes[9];
	NgbPtr _table;
	NgbPtr _front;
	NgbPtr _back;
	int _animation = 0;
	bool _blinkA = false;
	bool _blinkB = true;
	int _queue[kPipeQueue];
	int _queueWrite = 0;
	int _queueRead = 0;

	// Pipe_loadTube (1000D860)
	void loadTube(const NlLibrary &lib, int index);
	// Pipe_pushCommand (1000E400)
	void pushCommand(int command);
	// Pipe_popCommand: the command of the queue, 0 when it is empty
	int popCommand();
	// Pipe_findPlace: the place under the point, -1 for none
	int placeAt(const Common::Point &point) const;
	// Pipe_Tube_sendHome (1000E620)
	void sendHome(PipeTube &tube);
	// Pipe_Hero_idle (1000EC60)
	void heroIdle();
	// Pipe_playMelody (1000EF30)
	void playMelody();
	// the picture of the tube at its place
	void drawTube(const PipeTube &tube);
};

} // End of namespace Newrobinson

} // End of namespace NGI

#endif
