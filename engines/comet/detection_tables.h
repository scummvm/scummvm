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
			ADGF_UNSTABLE,
			GUIO4(GAMEOPTION_COPY_PROTECTION, GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD, GUIO_NOSPEECH)
		},
		GID_COMET,
		GF_FLOPPY
	},

	// Shadow Of The Comet - English Version
	{
		{
			"comet",
			"CD",
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", 36992},
			 {  "e.cc4", 0, "494620a4e5c27ca0b350f9a8b07911e8", 128575},
			 AD_LISTEND},
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_CD | ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", 36992},
			 {  "d.cc4", 0, "84546199e56cb461cf6e130a052a72d8", 153603},
			 AD_LISTEND},
			Common::DE_DEU,
			Common::kPlatformDOS,
			ADGF_CD | ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", 36992},
			 {  "i.cc4", 0, "542351b71e06e8610b6cc145b3123db2", 132857},
			 AD_LISTEND},
			Common::IT_ITA,
			Common::kPlatformDOS,
			ADGF_CD | ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", 36992},
			 {  "s.cc4", 0, "95d64f493878dd222864371f16d29ca7", AD_NO_SIZE},
			 AD_LISTEND},
			Common::ES_ESP,
			Common::kPlatformDOS,
			ADGF_CD | ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", 36992},
			 {  "s.cc4", 0, "93d93611d46a1b199f79b0a615aaf51d", 130816},
			 AD_LISTEND},
			Common::ES_ESP,
			Common::kPlatformDOS,
			ADGF_CD | ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "b773649ece3e3a08ecba7948084126d1", 32531},
			 {  "s.cc4", 0, "27cde492696add77026d1185fbad8988", 180367},
			 AD_LISTEND},
			Common::ES_ESP,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO4(GAMEOPTION_COPY_PROTECTION, GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD, GUIO_NOSPEECH)
		},
		GID_COMET,
		GF_FLOPPY
	},

	// Shadow Of The Comet - French Version
	{
		{
			"comet",
			"CD",
			{{"r00.cc4", 0, "f664b9cf60c9895f6f460d9432d45d85", 36992},
			 {  "t.cc4", 0, "3f9be4f98216f425c24fad1c3d306dcb", 146474},
			 AD_LISTEND},
			Common::FR_FRA,
			Common::kPlatformDOS,
			ADGF_CD | ADGF_UNSTABLE,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_COMET,
		0
	},

	// Shadow Of The Comet - English Playable Demo
	{
		{
			"comet",
			"Demo",
			{{"r00.cc4", 0, "a46311d277bcc44015686f725901ce1b", 4108},
			 {  "e.cc4", 0, "4b8efe65c99522569aeed4661c16fe08", 4630},
			 AD_LISTEND},
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_DEMO | ADGF_UNSTABLE,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GUIO_NOSPEECH)
		},
		GID_COMET,
		GF_DEMO | GF_FLOPPY
	},

	// Shadow Of The Comet - French Playable Demo
	{
		{
			"comet",
			"Demo",
			{{"r00.cc4", 0, "a46311d277bcc44015686f725901ce1b", 4108},
			 {  "t.cc4", 0, "c7f2405131bc4b6c77960371fb4de5ea", 5942},
			 AD_LISTEND},
			Common::FR_FRA,
			Common::kPlatformDOS,
			ADGF_DEMO | ADGF_UNSTABLE,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GUIO_NOSPEECH)
		},
		GID_COMET,
		GF_DEMO | GF_FLOPPY
	},

	// Shadow Of The Comet - English Early Playable Demo
	{
		{
			"comet",
			"Early Demo",
			{{"r00.cc4", 0, "1b37d3e411ead9831bea1f43b5f86f86", 5681},
			 {  "a.cc4", 0, "adf29138836b33fbb914beb7f6ce59d3", 6503},
			 AD_LISTEND},
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_DEMO | ADGF_UNSTABLE,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GUIO_NOSPEECH)
		},
		GID_COMET,
		GF_DEMO | GF_DEMO_EARLY | GF_FLOPPY
	},

	// Shadow Of The Comet - French Early Playable Demo
	{
		{
			"comet",
			"Early Demo",
			{{"r00.cc4", 0, "1b37d3e411ead9831bea1f43b5f86f86", 5681},
			 {  "t.cc4", 0, "357609013918baf4b35a45db79867def", 7013},
			 AD_LISTEND},
			Common::FR_FRA,
			Common::kPlatformDOS,
			ADGF_DEMO | ADGF_UNSTABLE,
			GUIO2(GAMEOPTION_INVERT_INVENTORY_ARROWS, GUIO_NOSPEECH)
		},
		GID_COMET,
		GF_DEMO | GF_DEMO_EARLY | GF_FLOPPY
	},

	// Lovecraft Museum - English Version
	{
		{
			"musee",
			"English",
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", 4093},
			 {  "e.cc4", 0, "420714a8cd2528095f11607ef470f9d4", 7255},
			 AD_LISTEND},
			Common::EN_ANY,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", 4093},
			 {  "d.cc4", 0, "3177a1820fea95104d54cbe50d263af8", 9342},
			 AD_LISTEND},
			Common::DE_DEU,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", 4093},
			 {  "i.cc4", 0, "87ec8323d60e3cec3528129b88f2fea0", 7757},
			 AD_LISTEND},
			Common::IT_ITA,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", 4093},
			 {  "s.cc4", 0, "cd89e47044b52f59d8d2222a2ccf8a69", 7387},
			 AD_LISTEND},
			Common::ES_ESP,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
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
			{{"r00.cc4", 0, "7219f01576e81fc9d5a9330de898b21a", 4093},
			 {  "t.cc4", 0, "96ac6e5da5a2a187f403506ef1f53425", 7409},
			 AD_LISTEND},
			Common::FR_FRA,
			Common::kPlatformDOS,
			ADGF_UNSTABLE,
			GUIO1(GAMEOPTION_ORIGINAL_SAVELOAD)
		},
		GID_MUSEUM,
		0
	},

	{ AD_TABLE_END_MARKER, 0, 0 }
};

} // End of namespace Comet
