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

// Installed Windows releases use the tail of RESOURCE.000 because the original
// game writes settings and chapter progress to its header (bug #17554).

	// English retail release. Hospital, museum and chapter-three shack.
	{
		"runaway",
		nullptr,
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 110312868,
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
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 110716101,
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
	// Spanish DVD, FX digital release (bug #17528) and Steam with the Spanish
	// patch (guide 2859508183) match once the settings header is ignored.
	{
		"runaway",
		nullptr,
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 110312901,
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
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 111391301,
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
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 111060677,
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
		AD_ENTRY3s("RESOURCE.000", "t:57a2ce941ab4600fbc8a5da597db44b4", 111063766,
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
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 110773701,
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
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 110463301,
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
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 110900644,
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
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 111003860,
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
		AD_ENTRY3s("RESOURCE.000", "t:6bf95a48f366bdf8af3a198c7b723c77", 112512486,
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
		AD_ENTRY3s("RESOURCE.000", "t:3270749094716a63c6d5c85e7ac3e2cc", 112920901,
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
