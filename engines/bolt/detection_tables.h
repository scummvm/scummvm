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

namespace Bolt {

const PlainGameDescriptor boltGames[] = {
	{ "carnival", "Cartoon Carnival" },
	{ "crete", "Labyrinth of Crete" },
	{ "merlin", "Merlin's Apprentice" },
	{ 0, 0 }
};

const ADGameDescription gameDescriptions[] = {
	{
		"carnival",
		nullptr,
		{
			{"BOOTHS.BLT", 0, "db13e86a850b9844bf1bab19e9ec2f6f", 1326163},
			{"SCOOBY.BLT", 0, "c0918e36e532a24e2fc4942261d907aa", 3733392},
			AD_LISTEND
		},
		Common::EN_USA,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO1(GAMEOPTION_EXTEND_SCREEN)
	},
	{
		"carnival",
		nullptr,
		{
			{"BOOTHS.BLT", 0, "c4d7ce39d1dd754a50bd909c1c2ed695", 1328201},
			{"SCOOBY.BLT", 0, "acf03553bc48c070adf57679307c900c", 3733392},
			AD_LISTEND
		},
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO1(GAMEOPTION_EXTEND_SCREEN)
	},
	{
		"carnival",
		"Demo",
		{
			{"BOOTHS.BLT", 0, "3fc80c0feaaa300720a3ed921496233a", 878177 },
			{"SCOOBY.BLT", 0, "4dfbdd87fdd2ec05fbdc7ae6435fb239", 677438 },
			AD_LISTEND
		},
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_TESTING | ADGF_DEMO,
		GUIO1(GAMEOPTION_EXTEND_SCREEN)
	},
	{
		"carnival",
		nullptr,
		{
			{"cc10.blt", 0, "354746f80c1a4fa7c61f6ca072b52fb6", 3640896},
			{"cc20.blt", 0, "29b9e572925c3fdb17761d6a65b5b818", 1641696},
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformCDi,
		ADGF_UNSTABLE,
		GUIO1(GAMEOPTION_CDI_TV_STANDARD)
	},
	{
		// CD-i files extracted with 2048 bytes per sector, which loses data:
		// detected so that starting the game explains how to extract them again...
		"carnival",
		nullptr,
		{
			{"cc10.blt", 0, "7921f1cf6b5d799fd6cd2c959f7b1747", 3170304},
			{"cc20.blt", 0, "3e37bc9422139c8daac1f651e51a0640", 1429504},
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformCDi,
		ADGF_UNSTABLE,
		GUIO1(GAMEOPTION_CDI_TV_STANDARD)
	},

	{
		"crete",
		 nullptr,
		 AD_ENTRY1s("BOLTLIB.BLT", "65ca78c913539abe0db5c3e255c6727c", 11724174),
		 Common::EN_ANY,
		 // Games were released for Win and Mac on the same CD-ROM. There are no
		 // notable differences between the Win and Mac versions.
		 Common::kPlatformWindows,
		 ADGF_UNSTABLE,
		 GUIO0()
	},

	{
		"merlin",
		 nullptr,
		 // FIXME: ScummVM will not detect BOLTLIB.BLT until you uncheck its
		 // "Hidden" property with Explorer.
		 AD_ENTRY1s("BOLTLIB.BLT", "58ef3e35e1f6369056272a30c67bb94d", 10452486),
		 Common::EN_ANY,
		 Common::kPlatformWindows,
		 ADGF_UNSTABLE,
		 GUIO0()
	},

	AD_TABLE_END_MARKER

};

} // End of namespace Bolt
