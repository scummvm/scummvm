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

#ifndef MAGICTURN_SCRIPT_H
#define MAGICTURN_SCRIPT_H

#include "magicturn/interpreter.h"

namespace Common {
class Serializer;
}

namespace MagicTurn {

class Game;

/** The scripts of Magic Turn */
class Script : public Interpreter {
	friend class Console;

public:
	/** How many turns there are between two runs of a slow process, which most of them are */
	static const uint kSlowProcessInterval = 8;

	explicit Script(Game &game);
	void syncGame(Common::Serializer &s);

	/** Run a turn, in which every process continues until it yields */
	void runProcesses();

private:
	void loadCode();
	void loadProcesses();
	void loadVariables();
	void loadSavedBlocks();

	Object *getObject(int number) const override;

	void startProcess(int number, int parent) override;
	void executeOpcode(byte opcode) override;

	// Kernel functions, see kernel.cpp
	struct KernelFunction {
		const char *name;
		void (Script::*function)();
	};

	static const KernelFunction kKernelFunctions[];

	void kernelCall(uint number) override;
	void kernelAtan2();
	void kernelSqrt();
	void kernelRandom();
	void kernelDistance();
	void kernelMakeColor();
	void kernelExitMessage();
	void kernelIsProcessRunning();
	void kernelGetLastKey();
	void kernelIsKeyDown();
	void kernelCreateText();
	void kernelDeleteText();
	void kernelSetTextColor();
	void kernelGetTextLength();
	void kernelGetTextSpeaker();
	void kernelGetTextSound();
	void kernelCameraFollowsPlayer();
	void kernelPlayerControl();
	void kernelCreateObject();
	void kernelDeleteObject();
	void kernelSetPosition();
	void kernelAddPosition();
	void kernelSetVisible();
	void kernelLookAt();
	void kernelLookAtSlowly();
	void kernelSetAnimation();
	void kernelAnimationFrame();
	void kernelGetPathValue();
	void kernelGetObjectKind();
	void kernelAttachObject();
	void kernelCreateLine();
	void kernelDeleteLines();
	void kernelGetPathNumber();
	void kernelGetPathSize();
	void kernelGetPathLength();
	void kernelPlaceOnPath();
	void kernelIsObjectInBox();
	void kernelIsPathInView();
	void kernelPlaySound();
	void kernelMusic();
	void kernelSystem();

	void systemPlayerSpeed(float &speed);
	void systemReadRecording();

	Game &_game;
	uint _turn;
	int _lastKey; // Reset when a script reads it
};

} // End of namespace MagicTurn

#endif // MAGICTURN_SCRIPT_H
