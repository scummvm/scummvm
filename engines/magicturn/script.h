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

namespace MagicTurn {

/** The scripts of Magic Turn */
class Script : public Interpreter {
public:
	/** How many turns there are between two runs of a slow process, which most of them are */
	static const uint kSlowProcessInterval = 8;

	Script();

	/** Run a turn, in which every process continues until it yields */
	void runProcesses();

private:
	void loadCode();
	void loadProcesses();
	void loadVariables();

	uint _turn;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_SCRIPT_H
