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


#ifndef NGI_ANIGAMES_UI_REPORT_H
#define NGI_ANIGAMES_UI_REPORT_H

#include "common/array.h"

namespace NGI {

namespace AniGames {

// The report for the organisers: XML of the player, the years and the deals, every byte masked
class Report {
public:
	// the text of the report (the body of Report_write 44DED0)
	static void build(Common::Array<byte> &text);
	// ReportFile_writeString (4513A0): the byte i is xor ((i and 255) xor 0xAA)
	static void mask(Common::Array<byte> &data);
	// Report_write (44DED0): the file of [urls] dat_file
	static bool write();
	// Report_send (454070): the report is written and the mail is started
	static void send();
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
