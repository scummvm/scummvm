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

#ifndef NGI_LUNTIK_IDS_H
#define NGI_LUNTIK_IDS_H

namespace NGI {

namespace Luntik {

// The ids of the authors that the framework uses (gameobj.h of luntik); a scene of a game adds its
// own
// in its file, as the other games do

enum {
	SC_COMMON = 300,
	SC_DBGMENU = 301,
	SC_10 = 310,
	SC_20 = 320,
	SC_30 = 330,
	SC_40 = 340,
	SC_50 = 350,
	SC_CREDITS = 6836,
	SC_EXIT = 6837,
	SC_CHANGEPLAYER = 6838,
	SC_ALBUM = 6839,
	SC_INTRO = 6896,

	ANI_LUNTIK = 5000,
	ANI_FLT_SHOWBTN = 7206,
	PIC_CREDITS_TEXT = 8099,
	PIC_FLT_BGR = 6899,
	PIC_FLT_HELP = 6906,
	PIC_FLT_ALBUM = 6907,
	PIC_FLT_OUT = 6908,
	PIC_FLT_CHANGEPLAYER = 6909,
	PIC_FLT_CREDITS = 6910,

	PIC_CSR_DEF = 7355,
	PIC_CSR_ITN_8 = 7354,

	QU_SC10_GAMESTART = 5001,

	// the commands of the common scene (kind 17, the id is in the message number)
	MSG_UIFLOAT_SHOW = 6897,
	MSG_UIFLOAT_HIDE = 6898,
	MSG_UIFLOAT_RESET = 6911,
	MSG_HELP_TALK = 6912,
	MSG_ENTERMENU = 6914,
	MSG_GOTO_PLAYROOM = 6915,
	MSG_LOOSE_IN_GAME = 8141,

	TK_CMN_LUN_002 = 8070,
	TK_CMN_LUN_003 = 8072,
	TK_CMN_LUN_004 = 8074,
	TK_CMN_LUN_005 = 8077,
	TK_CMN_LUN_006 = 8078,
	TK_CMN_LUN_007 = 8117,
	TK_CMN_LUN_008 = 8118,
	SND_00_042 = 8138
};

} // End of namespace Luntik

} // End of namespace NGI

#endif
