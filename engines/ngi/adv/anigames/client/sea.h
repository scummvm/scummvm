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


#ifndef NGI_ANIGAMES_CLIENT_SEA_H
#define NGI_ANIGAMES_CLIENT_SEA_H

#include "common/ptr.h"

#include "ngi/adv/anigames/interface.h"
#include "ngi/adv/anigames/client/scene.h"
#include "ngi/adv/anigames/client/seaworld.h"

namespace NGI {

namespace AniGames {

/** Sea (ctor 1001A660, vtable off_10082EB8): the boat raid, catch the poachers' ship in time */
class Sea : public ClientScene {
public:
	/** The frame that ends the game, and the frame the end music starts */
	enum {
		kTimeLimit = 2880,
		kTimeWarning = 2844
	};

	Sea(GameSystem *system, uint16 dataScene);
	~Sea() override;

	/** Sea_processMessage (1001A8B0) */
	void handleMessage(const Message *message) override;

	SeaWorld *world() const { return _world.get(); }
	bool hasMoved() const { return _moved; }
	int pendingTurn() const { return _pendingTurn; }
	int pendingState() const { return _pendingState; }

private:
	/** Sea_onStart (1001B010): the cells of the sea get an obstacle and most of them a ship */
	void onStart();
	/** Sea_onStop (1001B490) */
	void onStop();
	void onLoop();
	void drawTime();
	void drawEnd();
	void onMouseMove();
	void onClick();
	void onEscape();
	void onKeyUp(bool right);

	/** +56 */
	Common::ScopedPtr<SeaWorld> _world;
	/** +68: the mouse has not steered since the last frame */
	bool _moved = false;
	/** +72, +76 */
	Common::ScopedPtr<ISound> _win;
	Common::ScopedPtr<ISound> _lose;
	/** +80, +84: the turn that is asked again each frame until the boat is in the state */
	int _pendingTurn = 0;
	int _pendingState = 0;
	/** byte_1009967C: the end of the game is shown and its sounds are started */
	bool _endShown = false;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
