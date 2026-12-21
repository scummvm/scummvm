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


#ifndef NGI_ANIGAMES_CLIENT_PROCESSOR_H
#define NGI_ANIGAMES_CLIENT_PROCESSOR_H

#include "ngi/adv/anigames/client/scene.h"

namespace NGI {

namespace AniGames {

/** The scenes of the processor, in the order of its fields (+4 .. +68) */
enum SceneSlot {
	kSlotOffice,
	kSlotTalks,
	kSlotFotoPanorama,
	kSlotFotoZone,
	kSlotFotoResult,
	kSlotSea,
	kSlotRussia,
	kSlotHasan,
	kSlotWinter1,
	kSlotWinter2,
	kSlotWinterPanorama,
	kSlotSpring,
	kSlotAutumn,
	kSlotSummer,
	kSlotScheme,
	kSlotOutroWin,
	kSlotOutroLose,
	kSlotCount
};

/** The data scenes of a slot (the list the constructor of the scene gets), ended by 0 */
const uint16 *sceneDataScenes(SceneSlot slot);

/** Makes the scene of a slot: the classes of the mini games and cut scenes */
class SceneFactory {
public:
	virtual ~SceneFactory() {}

	virtual ClientScene *create(SceneSlot slot, GameSystem *system) = 0;
};

/** Processor (0x50 bytes, ctor 100062F0): the scenes and the one that runs */
class Processor {
public:
	Processor(GameSystem *system, SceneFactory *factory);
	~Processor();

	/** Processor_startGame (10006D90): the kind 1..11 of the server */
	void startGame(int kind);
	/** Processor_startProcess (10006EC0): the code of a scene; 1 gives the control to the server */
	void startProcess(int code);
	/** Processor_endGame (10006E80) */
	void endGame();
	/** Processor_processMessage (10006CD0) */
	void processMessage(const Message *message);
	/** Processor_hasActiveScene (100075A0) */
	bool hasActiveScene() const { return _active != nullptr; }

	ClientScene *activeScene() const { return _active; }
	ClientScene *scene(SceneSlot slot) const { return _scenes[slot].get(); }
	/** The kind of the game that runs (+76), 0 for none */
	int gameKind() const { return _kind; }
	/** The code of the process a kind starts, 0 for a kind that is not known */
	static int processCode(int kind);

private:
	GameSystem *_system;
	Common::ScopedPtr<ClientScene> _scenes[kSlotCount];
	ClientScene *_active = nullptr;
	int _kind = 0;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
