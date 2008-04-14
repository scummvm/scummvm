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

#include "comet/detection.h"

namespace Comet {

const PlainGameDescriptor cometGames[] = {
	{"comet", "Shadow of the Comet game"},

	{0, 0}
};

const CometGameDescription gameDescriptions[] = {

	{
		// Comet English version
		{
			"comet",
			"English",
			AD_ENTRY1("r00.cc4", "f664b9cf60c9895f6f460d9432d45d85"),
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO1(GUIO_NONE)
		},
		0,
		0
	},

	{ AD_TABLE_END_MARKER, 0, 0 }
};

} // End of namespace Comet
