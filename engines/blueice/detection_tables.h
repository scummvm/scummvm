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

namespace BlueIce {

const PlainGameDescriptor blueIceGames[] = {
	{"blueice", "Eriktorbjorn's BlueIce"},
	{nullptr, nullptr}
};


const ADGameDescription gameDescriptions[] = {
	// The DOS and Windows releases share the same data files and only differ by
	// their executable, which the engine does not use. All five languages ship
	// together (the installer writes the selected one to LANG.TXT), so there is
	// one entry per language, keyed on its own INTRO.xxx file.

	// English DOS + Windows
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("INTRO.ENG", "13e2e4181eabb549fce1facc56fc8b29", 3048192),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// French DOS + Windows
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("INTRO.FRE", "13d3fe7faef4c8b7eca027cd44daa49b", 3048192),
		Common::FR_FRA,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// German DOS + Windows
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("INTRO.GER", "0cb1320b77951cb2a087d32762dbe6b0", 3048192),
		Common::DE_DEU,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// Italian DOS + Windows
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("INTRO.ITA", "b6eb03da6452465e99bfa04a1eafc827", 3048192),
		Common::IT_ITA,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// Spanish DOS + Windows
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("INTRO.SPA", "c6e599a0ab474b4c2eedbee8472fc091", 3048192),
		Common::ES_ESP,
		Common::kPlatformDOS,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// The Macintosh release ships the same room data, but its voices, music and intro
	// soundtrack are AIFF files (<lang>intro.aif instead of INTRO.xxx), and move.raw and the
	// saves are big-endian. Its CD has the English, French, German and Italian folders (and a
	// Spanish intro soundtrack, but no Spanish folder).

	// English Macintosh
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("engintro.aif", "9a5d528c14a2c10e0d7beb4f91842141", 3048244),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// French Macintosh
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("freintro.aif", "708fd64f8f1c1c0bba31e7eb7b1a0d2e", 3048244),
		Common::FR_FRA,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// German Macintosh
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("gerintro.aif", "0849b32b2998b11f83210c0d0d579071", 3048244),
		Common::DE_DEU,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// Italian Macintosh
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("itaintro.aif", "edfb8039c7f1b5d9b2cc74f0dc4b2b7d", 3048244),
		Common::IT_ITA,
		Common::kPlatformMacintosh,
		ADGF_UNSTABLE,
		GUIO2(GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_ORIGINAL_SFX)
	},

	// "Hybrid" cracked DOS release: the intro files are missing, and the music
	// and voices are replaced by short silent stubs ("ripped" sound tracks)
	{
		"blueice",
		nullptr,
		AD_ENTRY1s("blueice/music/music00.raw", "df2aff68c574619f729a6eb7a254face", 73098),
		Common::EN_ANY,
		Common::kPlatformDOS,
		ADGF_PIRATED,
		GUIO0()
	},

	AD_TABLE_END_MARKER
};

} // End of namespace BlueIce
