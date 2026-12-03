/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 2
 * of the License, or (at your option) any later version.

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 *
 */

#include "comet/detection.h"

namespace Comet {

const PlainGameDescriptor cometGames[] = {
	{"comet", "Shadow of the Comet"},
	{"musee", "Lovecraft Museum"},

	{0, 0}
};

const CometGameDescription gameDescriptions[] = {

	// Shadow Of The Comet - English Floppy Version
	{
		{
			"comet",
			"Floppy",
			{{"r00.cc4", 0, "b3a8616c12b87f8cddccd389e02d8a55", AD_NO_SIZE},
			 {  "e.cc4", 0, "5a5eeea3a5112a32009a3ec9c540554a", AD_NO_SIZE},
			 AD_LISTEND},
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO3(GAMEOPTION_COPY_PROTECTION, GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		GF_FLOPPY
	},

	// Shadow Of The Comet - English Version
	{
		{
			"comet",
			"CD",
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", AD_NO_SIZE},
			 {  "e.cc4", 0, "494620a4e5c27ca0b350f9a8b07911e8", AD_NO_SIZE},
			 AD_LISTEND},
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_CD,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		0
	},

	// Shadow Of The Comet - German Version
	{
		{
			"comet",
			"CD",
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", AD_NO_SIZE},
			 {  "d.cc4", 0, "84546199e56cb461cf6e130a052a72d8", AD_NO_SIZE},
			 AD_LISTEND},
			Common::DE_DEU,
			Common::kPlatformDOS,
			ADGF_CD,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		0
	},

	// Shadow Of The Comet - Italian Version
	{
		{
			"comet",
			"CD",
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", AD_NO_SIZE},
			 {  "i.cc4", 0, "542351b71e06e8610b6cc145b3123db2", AD_NO_SIZE},
			 AD_LISTEND},
			Common::IT_ITA,
			Common::kPlatformDOS,
			ADGF_CD,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		0
	},

	// Shadow Of The Comet - Spanish Version
	{
		{
			"comet",
			"CD",
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", AD_NO_SIZE},
			 {  "s.cc4", 0, "95d64f493878dd222864371f16d29ca7", AD_NO_SIZE},
			 AD_LISTEND},
			Common::ES_ESP,
			Common::kPlatformDOS,
			ADGF_CD,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		0
	},

	// Shadow Of The Comet - Spanish Version (CD, S.CC4 dated 1994-06-02)
	{
		{
			"comet",
			"CD",
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", AD_NO_SIZE},
			 {  "s.cc4", 0, "93d93611d46a1b199f79b0a615aaf51d", AD_NO_SIZE},
			 AD_LISTEND},
			Common::ES_ESP,
			Common::kPlatformDOS,
			ADGF_CD,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		0
	},

	// Shadow Of The Comet - Spanish Floppy Version
	{
		{
			"comet",
			"Floppy",
			{{"r00.cc4", 0, "b773649ece3e3a08ecba7948084126d1", AD_NO_SIZE},
			 {  "s.cc4", 0, "27cde492696add77026d1185fbad8988", AD_NO_SIZE},
			 AD_LISTEND},
			Common::ES_ESP,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO3(GAMEOPTION_COPY_PROTECTION, GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		GF_FLOPPY
	},

	// Shadow Of The Comet - French Version
	{
		{
			"comet",
			"CD",
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", AD_NO_SIZE},
			 {  "t.cc4", 0, "3f9be4f98216f425c24fad1c3d306dcb", AD_NO_SIZE},
			 AD_LISTEND},
			Common::FR_FRA,
			Common::kPlatformDOS,
			ADGF_CD,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		0
	},

	// Lovecraft Museum - English Version
	{
		{
			"musee",
			"English",
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", AD_NO_SIZE},
			 {  "e.cc4", 0, "420714a8cd2528095f11607ef470f9d4", AD_NO_SIZE},
			 AD_LISTEND},
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO1(GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_MUSEUM,
		0
	},

	// Lovecraft Museum - German Version
	{
		{
			"musee",
			"German",
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", AD_NO_SIZE},
			 {  "d.cc4", 0, "3177a1820fea95104d54cbe50d263af8", AD_NO_SIZE},
			 AD_LISTEND},
			Common::DE_DEU,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO1(GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_MUSEUM,
		0
	},

	// Lovecraft Museum - Italian Version
	{
		{
			"musee",
			"Italian",
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", AD_NO_SIZE},
			 {  "i.cc4", 0, "87ec8323d60e3cec3528129b88f2fea0", AD_NO_SIZE},
			 AD_LISTEND},
			Common::IT_ITA,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO1(GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_MUSEUM,
		0
	},

	// Lovecraft Museum - Spanish Version
	{
		{
			"musee",
			"Spanish",
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", AD_NO_SIZE},
			 {  "s.cc4", 0, "cd89e47044b52f59d8d2222a2ccf8a69", AD_NO_SIZE},
			 AD_LISTEND},
			Common::ES_ESP,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO1(GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_MUSEUM,
		0
	},

	// Lovecraft Museum - French Version
	{
		{
			"musee",
			"French",
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", AD_NO_SIZE},
			 {  "t.cc4", 0, "96ac6e5da5a2a187f403506ef1f53425", AD_NO_SIZE},
			 AD_LISTEND},
			Common::FR_FRA,
			Common::kPlatformDOS,
			ADGF_NO_FLAGS,
			GUIO1(GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_MUSEUM,
		0
	},

	{ AD_TABLE_END_MARKER, 0, 0 }
};

} // End of namespace Comet
