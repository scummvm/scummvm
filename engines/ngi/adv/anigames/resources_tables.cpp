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

// The id tables of Resources: 46C2B0, 46C930, 46C960, 46CA98

#include "ngi/adv/anigames/resources.h"

namespace NGI {

namespace AniGames {

const ImageRow kImageTable[] = {
	{ 0, "map1.dib", nullptr },
	{ 1, "map2.dib", nullptr },
	{ 3, "lpan.ngb", "lpan.pal" },
	{ 4, "rpan.ngb", "rpan.pal" },
	{ 5, "year1.dib", nullptr },
	{ 6, "year2.dib", nullptr },
	{ 7, "yearx.ngb", "lpan.pal" },
	{ 2, "minimap.dib", nullptr },
	{ 8, "zmbtn.dib", nullptr },
	{ 9, "tsback.dib", "tsbtn.pal" },
	{ 10, "tsball.ngb", "tsbtn.pal" },
	{ 11, "lpbtn1.dib", "lpbtn.pal" },
	{ 12, "lpbtn4.dib", "lpbtn.pal" },
	{ 13, "lpbtn2.dib", "lpbtn.pal" },
	{ 14, "lpbtn5.dib", "lpbtn.pal" },
	{ 15, "lpbtn3.dib", "lpbtn.pal" },
	{ 16, "lpbtn6.dib", "lpbtn.pal" },
	{ 17, "lpbtn7.dib", "lpbtn.pal" },
	{ 18, "lpbtn8.dib", "lpbtn.pal" },
	{ 19, "rpbtn1.dib", "rpbtn.pal" },
	{ 20, "rpbtn2.dib", "rpbtn.pal" },
	{ 21, "rpbtn3.dib", "rpbtn.pal" },
	{ 22, "rpbtn4.dib", "rpbtn.pal" },
	{ 23, "rpbtn5.dib", "rpbtn.pal" },
	{ 24, "rpbtn6.dib", "rpbtn.pal" },
	{ 25, "rpbtn10.dib", "rpbtn.pal" },
	{ 26, "rpbtn11.dib", "rpbtn.pal" },
	{ 27, "rpbtn7.dib", "rpbtn.pal" },
	{ 28, "rpbtn8.dib", "rpbtn.pal" },
	{ 29, "rpbtn9.dib", "rpbtn.pal" },
	{ 30, "dlgrtorn.ngb", "dlg.pal" },
	{ 31, "dlgtl.ngb", "dlg.pal" },
	{ 32, "dlgtr.ngb", "dlg.pal" },
	{ 33, "dlgok.ngb", "dlg.pal" },
	{ 34, "dlgcan.ngb", "dlg.pal" },
	{ 35, "dlghlp.ngb", "dlg.pal" },
	{ 36, "dlgmin.ngb", "dlg.pal" },
	{ 37, "dlgchk.ngb", "dlg.pal" },
	{ 38, "sldtri.ngb", "dlg.pal" },
	{ 39, "sldptr.ngb", "dlg.pal" },
	{ 40, "sld_l.ngb", "dlg.pal" },
	{ 41, "sld_r.ngb", "dlg.pal" },
	{ 42, "scrlptr.ngb", "dlg.pal" },
	{ 43, "scrl_t.ngb", "dlg.pal" },
	{ 44, "scrl_b.ngb", "dlg.pal" },
	{ 45, "tab_ar.ngb", "dlg.pal" },
	{ 46, "tab_al.ngb", "dlg.pal" },
	{ 47, "tab_pr.ngb", "dlg.pal" },
	{ 48, "tab_pl.ngb", "dlg.pal" },
	{ 49, "leg_sc.ngb", "dlg.pal" },
	{ 50, "img_save.dib", nullptr },
	{ 51, "img_load.dib", nullptr },
	{ 52, "msgtl.ngb", "msg.pal" },
	{ 53, "msgtr.ngb", "msg.pal" },
	{ 54, "msgbl.ngb", "msg.pal" },
	{ 55, "msgbr.ngb", "msg.pal" },
	{ 56, "msgtrx.ngb", "msg.pal" },
	{ 57, "msgslot.dib", "msg.pal" },
	{ 58, "msgpics.ngb", "msg.pal" },
	{ 59, "ci_leo.dib", nullptr },
	{ 60, "ci_mus.dib", nullptr },
	{ 61, "ci_roe.dib", nullptr },
	{ 62, "ci_der.dib", nullptr },
	{ 63, "cc_com.dib", nullptr },
	{ 64, "cc_poa.dib", nullptr },
	{ 65, "cc_edu.dib", nullptr },
	{ 66, "cc_evi.dib", nullptr },
	{ 67, "cc_fir.dib", nullptr },
	{ 68, "cc_fod.dib", nullptr },
	{ 69, "i3_leo.dib", nullptr },
	{ 70, "i1_leo.dib", nullptr },
	{ 71, "i3_poa.dib", nullptr },
	{ 72, "i1_poa.dib", nullptr },
	{ 73, "i3_edu.dib", nullptr },
	{ 74, "i1_edu.dib", nullptr },
	{ 75, "i3_emp.dib", nullptr },
	{ 76, "i1_emp.dib", nullptr },
	{ 77, "i3_fro.dib", nullptr },
	{ 78, "i1_fro.dib", nullptr },
	{ 79, "i3_fmu.dib", nullptr },
	{ 80, "i1_fmu.dib", nullptr },
	{ 81, "i3_sol.dib", nullptr },
	{ 82, "i1_sol.dib", nullptr },
	{ 83, "i3_soy.dib", nullptr },
	{ 84, "i1_soy.dib", nullptr },
	{ 85, "i3_fte.dib", nullptr },
	{ 86, "i1_fte.dib", nullptr },
	{ 87, "i3_fpr.dib", nullptr },
	{ 88, "i1_fpr.dib", nullptr },
	{ 89, "i3_brk.dib", nullptr },
	{ 90, "i1_brk.dib", nullptr },
	{ 91, "i3_gen.dib", nullptr },
	{ 92, "i1_gen.dib", nullptr },
	{ 93, "i3_prk.dib", nullptr },
	{ 94, "i1_prk.dib", nullptr },
	{ 95, "i3_eco.dib", nullptr },
	{ 96, "i1_eco.dib", nullptr },
	{ 97, "i3_ft2.dib", nullptr },
	{ 98, "i1_ft2.dib", nullptr },
	{ 99, "i3_rei.dib", nullptr },
	{ 100, "i1_rei.dib", nullptr },
	{ 101, "i3_vac.dib", nullptr },
	{ 102, "i1_vac.dib", nullptr },
	{ 103, "ix_rsv.dib", nullptr },
	{ 104, "apt_icn.ngb", "apt.pal" },
	{ 105, "apt_eqp.ngb", "apt.pal" },
	{ 106, "apt_dsb.ngb", "apt.pal" },
	{ 107, "apt_arl.ngb", "apt.pal" },
	{ 108, "apt_ard.ngb", "apt.pal" },
	{ 109, "apt_aru.ngb", "apt.pal" },
	{ 110, "apt_all.ngb", "apt.pal" },
	{ 111, "acc_mon.ngb", "apt.pal" },
	{ 112, "acc_stp.ngb", "apt.pal" },
	{ 113, "rsvstat.dib", "msg.pal" },
	{ 114, "funstat.dib", "msg.pal" },
	{ 115, "x3_rsv_1.ngb", "xx_tiles.pal" },
	{ 116, "x3_rsv_2.ngb", "xx_tiles.pal" },
	{ 117, "x3_rsv_3.ngb", "xx_tiles.pal" },
	{ 118, "x3_fir.ngb", "xx_tiles.pal" },
	{ 119, "x1_rsv_1.ngb", "xx_tiles.pal" },
	{ 120, "x1_rsv_2.ngb", "xx_tiles.pal" },
	{ 121, "x1_rsv_3.ngb", "xx_tiles.pal" },
	{ 122, "x1_fir.ngb", "xx_tiles.pal" },
	{ 123, "stat1.dib", nullptr },
	{ 124, "stat2.dib", nullptr },
	{ 125, "stat3.dib", nullptr },
	{ 126, "stat4.dib", nullptr },
	{ 127, "stat5.dib", nullptr },
	{ 128, "acc_com.dib", nullptr },
	{ 129, "acc_poa.dib", nullptr },
	{ 130, "acc_edu.dib", nullptr },
	{ 131, "acc_evi.dib", nullptr },
	{ 132, "acc_fir.dib", nullptr },
	{ 133, "acc_fod.dib", nullptr },
	{ 134, "ratsav.ngb", nullptr },
	{ 135, "ratmem.ngb", nullptr },
	{ 136, "layid.dib", nullptr },
};

const uint kImageTableSize = ARRAYSIZE(kImageTable);

const FontRow kFontTable[] = {
	{ 0, "comic.eft" },
	{ 1, "compact.eft" },
	{ 2, "small.eft" },
	{ 3, "thin.eft" },
	{ 4, "tiny.eft" },
};

const uint kFontTableSize = ARRAYSIZE(kFontTable);

const SoundRow kSoundTable[] = {
	{ 0, "checkvol.wav", false },
	{ 1, "map3_sbk.wav", true },
	{ 2, "map3_s1.wav", false },
	{ 3, "map3_s2.wav", false },
	{ 4, "map3_s3.wav", false },
	{ 5, "map3_s4.wav", false },
	{ 6, "map3_fbk.wav", true },
	{ 7, "map3_f1.wav", false },
	{ 8, "map3_f2.wav", false },
	{ 9, "map3_f3.wav", false },
	{ 10, "map3_f4.wav", false },
	{ 11, "map3_pbk.wav", true },
	{ 12, "map3_p1.wav", false },
	{ 13, "map3_p2.wav", false },
	{ 14, "map3_p3.wav", false },
	{ 15, "map1_sbk.wav", true },
	{ 16, "btn_cmn.wav", false },
	{ 17, "btn_acc.wav", false },
	{ 18, "btn_ofc.wav", false },
	{ 19, "msg.wav", false },
	{ 20, "vp_def.wav", false },
	{ 21, "vp_fir.wav", false },
	{ 22, "vp_epz.wav", false },
	{ 23, "vp_win.wav", false },
	{ 24, "vp_gov.wav", false },
};

const uint kSoundTableSize = ARRAYSIZE(kSoundTable);

const CursorRow kCursorTable[] = {
	{ 0, "scrl_u.cur" },
	{ 1, "scrl_d.cur" },
	{ 2, "scrl_l.cur" },
	{ 3, "scrl_r.cur" },
	{ 4, "area_s.cur" },
	{ 5, "arrow.cur" },
	{ 6, "wait.cur" },
	{ 7, "dir4.cur" },
	{ 8, "upfinger.cur" },
};

const uint kCursorTableSize = ARRAYSIZE(kCursorTable);

} // End of namespace AniGames

} // End of namespace NGI
