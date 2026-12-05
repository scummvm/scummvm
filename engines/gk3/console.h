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

#ifndef GK3_CONSOLE_H
#define GK3_CONSOLE_H

#include "common/str.h"
#include "gui/debugger.h"

namespace GK3 {

/**
 * The debugger console (Ctrl+Alt+D).
 *
 * Replaces G-Engine's in-game console: any input that isn't a console command is compiled and run as Sheep,
 * just like the original console did, and the report streams that output to the console print here.
 */
class Console : public GUI::Debugger {
public:
	Console();
	~Console() override;

	/** Prints text, which may span several lines. A trailing newline is added if missing. */
	void print(const Common::String &text);

	/**
	 * Compiles and runs a Sheep snippet, e.g. SetFlag("X"); or { SetFlag("X"); }.
	 * The snippet runs on the bottom layer, so it isn't killed if it pops the top layer.
	 */
	void executeSheep(const Common::String &sheep);

private:
	// Raw input line being processed, so "sheep" can pass on text exactly as typed (quotes are significant in Sheep).
	Common::String _input;

	// Counts Sheep snippets run via the console, to give each compiled script a unique name.
	uint32 _sheepCounter;

	bool processInput(const char *input);

	bool cmdSheep(int argc, const char **argv);
	bool cmdLocation(int argc, const char **argv);
	bool cmdTime(int argc, const char **argv);
	bool cmdScene(int argc, const char **argv);
	bool cmdFlag(int argc, const char **argv);
	bool cmdFlags(int argc, const char **argv);
	bool cmdVar(int argc, const char **argv);
	bool cmdScore(int argc, const char **argv);
	bool cmdGive(int argc, const char **argv);
	bool cmdTake(int argc, const char **argv);
	bool cmdDebugFlag(int argc, const char **argv);
	bool cmdDebugFlags(int argc, const char **argv);
	bool cmdLayers(int argc, const char **argv);
	bool cmdTimeScale(int argc, const char **argv);
	bool cmdTools(int argc, const char **argv);
};

/**
 * Prints to the debugger console if the engine is running; otherwise it goes to the log.
 * For output from engine systems, which don't have a Console to hand.
 */
void ConsolePrint(const Common::String &text);

} // End of namespace GK3

#endif
