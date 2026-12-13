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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY1_DETECTION_TABLES_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY1_DETECTION_TABLES_H

// Included in the shared ADGameDescription array in hollywood/detection.cpp.
	// English retail release. Hospital, museum and chapter-three shack.
	{
		"runaway",
		nullptr,
		AD_ENTRY3s("RESOURCE.000", "f23900dd41f74bfaf71578b66821e228", 110312868,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// English GOG release, with Bink movies.
	{
		"runaway",
		"GOG",
		AD_ENTRY3s("RESOURCE.000", "22f373594fc346cf2d739b454ca5c789", 110716101,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// iOS 1.1. The five subtitle languages share the English voice recordings.
	{
		"runaway",
		"Multilingual",
		AD_ENTRY3s("RESOURCE.000", "70ac68a2a7e2f1d7c60d771921b93c89", 110312868,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::UNK_LANG,
		Common::kPlatformIOS,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// English CD release
	{
		"runaway",
		"CD",
		AD_ENTRY3s("data1.hdr", "2e59c0d6f67cf9ae0749a26de6818c75", 14311,
			"data2.ps", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// English DVD release, with Bink movies
	{
		"runaway",
		"DVD",
		AD_ENTRY3s("data1.hdr", "e203b65d5b5f10fedb745ae6fa1dfa38", 14414,
			"data2.ps", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Spanish DVD release, with Bink movies.
	{
		"runaway",
		"DVD",
		AD_ENTRY3s("RESOURCE.000", "7484159230d1a921bda9927be4bd54ca", 110312901,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Steam release with the Spanish text/voice restoration patch applied
	// (Steam Community guide id=2859508183).
	{
		"runaway",
		"Steam (Spanish patch)",
		AD_ENTRY3s("RESOURCE.000", "0e4b508403afbd5241ff017cc1f7b665", 110312901,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Spanish FX DVD release; the free FX digital release from 2020 has the same files (bug #17528).
	{
		"runaway",
		"DVD",
		AD_ENTRY3s("RESOURCE.000", "0abe6feb35ca8730ae2b856d250f474e", 110312901,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// French DVD release, run directly from the disc. RESOURCE.003 is data2.ps;
	// the remaining installed resources are read from the InstallShield cabinets.
	{
		"runaway",
		"DVD",
		AD_ENTRY3s("data1.hdr", "1e1809bc51ec85e3b42ecd276609b439", 14582,
			"data2.ps", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// The same French DVD release, already installed.
	{
		"runaway",
		"DVD",
		AD_ENTRY3s("RESOURCE.000", "2ff284d730060b7fe6382394c1bdd07c", 111391301,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// German Special Edition DVD, run directly from the disc.
	{
		"runaway",
		"Special Edition",
		AD_ENTRY3s("data1.hdr", "ef964935b9e6ceeb9215244ba7a6774c", 14478,
			"data2.ps", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Polish retail CD release.
	{
		"runaway",
		nullptr,
		AD_ENTRY3s("RESOURCE.000", "440857f3d74e1c09c0db561c8a34b9e1", 111060677,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::PL_POL,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Czech release distributed on the SCORE 136 DVD.
	{
		"runaway",
		nullptr,
		AD_ENTRY3s("RESOURCE.000", "edc3a80ac660978228500df9b7edac68", 111063766,
			"RESOURCE.003", "bf2376caa11471261cd4659ffacc6442", 7332908,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::CS_CZE,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Italian FX DVD release, with its cabinet resources extracted.
	{
		"runaway",
		"DVD",
		AD_ENTRY3s("RESOURCE.000", "f9426272522713e5217e91f78814ca61", 110773701,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Hungarian DVD release, with Bink movies.
	{
		"runaway",
		"DVD",
		AD_ENTRY3s("RESOURCE.000", "dc4a6a449ca6db5d2a43e46143790c48", 110463301,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::HU_HUN,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Hungarian DVD, read directly from the InstallShield cabinets.
	{
		"runaway",
		"DVD",
		AD_ENTRY3s("data1.hdr", "09a8771303a33ec34499467b1eb5bb7a", 14101,
			"data2.ps", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::HU_HUN,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// Dutch three-CD release. The interface uses English until the original captions are available.
	{
		"runaway",
		"CD",
		AD_ENTRY3s("RESOURCE.000", "561611dddd286d8d6c14b3b6d9aaf209", 110900644,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::NL_NLD,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// The same Dutch release, read directly from the InstallShield cabinets.
	{
		"runaway",
		"CD",
		AD_ENTRY3s("data1.hdr", "6c28b1cc7f06d8ee32a25187d25b4ba9", 14366,
			"data2.ps", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::NL_NLD,
		Common::kPlatformWindows,
		ADGF_UNSTABLE,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// French CD release.
	{
		"runaway",
		"CD",
		AD_ENTRY3s("RESOURCE.000", "3613f3f93d3f40713bc0afc9fdc6cb13", 111003860,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// French CD release, read directly from the InstallShield cabinets.
	{
		"runaway",
		"CD",
		AD_ENTRY3s("data1.hdr", "4fabc95e4fd155bf000fa5899ffb99de", 14481,
			"data2.ps", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// German CD release.
	{
		"runaway",
		"CD",
		AD_ENTRY3s("RESOURCE.000", "ebdcd69b15e3bd8c630f7cadfb56b8df", 112512486,
			"RESOURCE.003", "bf2376caa11471261cd4659ffacc6442", 7332908,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// German CD release, read directly from the InstallShield cabinets.
	{
		"runaway",
		"CD",
		AD_ENTRY3s("data1.hdr", "1682be04891cf7b6c5bb843d9c7b78e0", 14296,
			"data2.ps", "bf2376caa11471261cd4659ffacc6442", 7332908,
			"RESOURCE.B02", "088b730c4be3dfb4ac7c38e1fc215ef7", 8161628),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// German Special Edition DVD with its cabinet resources extracted.
	{
		"runaway",
		"Special Edition",
		AD_ENTRY3s("RESOURCE.000", "1bbc403be1772ecd7ead4e452d033c5a", 112920901,
			"RESOURCE.003", "8aa07584175fc9d28c1aff5fa5f93a5f", 7340291,
			"RESOURCE.B02", "486eace90c76d8772d751a879466cc39", 8352653),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},
	// English museum demo (2000), with TM2A movies and text-only dialogue.
	{
		"runaway",
		"Museum demo",
		AD_ENTRY3s("RESOURCE.D06", "f1048f161dca69a3be6ffad173c3db43", 10608050,
			"RESOURCE.003", "a25c71fc759558e81aae49290b0cfdfc", 965642,
			"RESOURCE.000", "f1690b1de499e0555498173ad7916415", 3662162),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DEMO | ADGF_TESTING | GF_RUNAWAY_MUSEUM_DEMO,
		GUIO3(GUIO_NOMIDI, GUIO_NOSPEECH, GAMEOPTION_RESTORED_CONTENT)
	},
	// Spanish chapter-three demo (July 2001 build, Micromania 80).
	{
		"runaway",
		"Demo",
		AD_ENTRY3s("RESOURCE.E03", "df350293b7dab8f39aead666dcedce72", 41872288,
			"RESOURCE.003", "b9fb386d4af6ef7cc535ed4089e32aff", 7330982,
			"RESOURCE.000", "231c7a354e1452246c89d816f8df4833", 34789119),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DEMO | ADGF_TESTING,
		GUIO1(GUIO_NOMIDI)
	},
	// German Runaway demo, starting in the shack (scene 5030).
	{
		"runaway",
		"Demo",
		AD_ENTRY3s("RESOURCE.E03", "df350293b7dab8f39aead666dcedce72", 41872288,
			"RESOURCE.003", "6e7e639375a14c5b694879c88a8aeaa6", 444292,
			"RESOURCE.000", "3ccd0619e1475efd4f1212b92db25843", 38045367),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DEMO | ADGF_TESTING,
		GUIO1(GUIO_NOMIDI)
	},
	// French Runaway demo (February 2003 build), also starting in scene 5030.
	{
		"runaway",
		"Demo",
		AD_ENTRY3s("RESOURCE.E03", "df350293b7dab8f39aead666dcedce72", 41872288,
			"RESOURCE.003", "c6f4c7e73599d5f43978a377e1881144", 662916,
			"RESOURCE.000", "16d32881d3f34fdf0da3c03c31f8f1ba", 35512149),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DEMO | ADGF_TESTING,
		GUIO2(GUIO_NOMIDI, GAMEOPTION_RESTORED_CONTENT)
	},

#endif // HOLLYWOOD_RUNAWAY_RUNAWAY1_DETECTION_TABLES_H
