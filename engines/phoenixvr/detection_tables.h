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

#include "advancedDetector.h"
#include "phoenixvr/detection.h"

namespace PhoenixVR {

// clang-format off

const PlainGameDescriptor phoenixvrGames[] = {
	{"necrono", "Necronomicon: The Dawning of Darkness"},
	{"lochness", "The Cameron Files: The Secret at Loch Ness"},
	{"messenger", "The Messenger/Louvre: The Final Curse"},
	{"dracula1", "Dracula: Resurrection"},
	{"dracula2", "Dracula 2: The Last Sanctuary"},
	{"amerzone", "Amerzone: The Explorer's Legacy"},
	// V2 games
	{"mysteryofmummy", "Sherlock Holmes: The Mystery of the Mummy"},
	{"pharaohcurse", "The Cameron Files: Pharaoh's Curse"},
	{"omegastone", "The Omega Stone: Riddle of the Sphinx II"},
	{0, 0}
};

const ADGameDescription gameDescriptions[] = {
	{"necrono",
		"GOG/Steam release",
		AD_ENTRY3s("script.pak", "86294b9c445c3e06e24269c84036a207", 223,
				   "textes.txt", "f795f35b079cb8ef599724a2a7336c7e", 5319,
				   "NecroES/Data/Malette.vr", "af8eef0c3b9a71b7a64f786b0160338c", 149674),
		Common::EN_USA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

    {"necrono",
		nullptr,
		AD_ENTRY4s("script.pak", "da42a18dd02fc01f116228d5c219b2fd", 215,
				   "textes.txt", "f795f35b079cb8ef599724a2a7336c7e", 5319,
				   "cd1/Data/Script1.pak", "626cac1db5160142313fdcf483fda2bf", 57410,
				   "cd2/Data/Script3.pak", "4f122b65627903da15b3f15156252c8d", 63979),
		Common::EN_USA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD,
		GUIO1(GUIO_NONE)
	},

    {"necrono",
		nullptr,
		AD_ENTRY4s("script.pak", "da42a18dd02fc01f116228d5c219b2fd", 215,
				   "textes.txt", "c3af2d55b4fa55d200b047b6ec0d9f73", 5507,
				   "cd1/Data/Script1.pak", "626cac1db5160142313fdcf483fda2bf", 57410,
				   "cd2/Data/Script3.pak", "4252ea1b2458264e8d2a3afb67242820", 64012),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD,
		GUIO1(GUIO_NONE)
	},

    {"necrono",
		nullptr,
		AD_ENTRY4s("script.pak", "da42a18dd02fc01f116228d5c219b2fd", 215,
				   "textes.txt", "839362e45a668dc6c0031444ec4123aa", 5373,
				   "cd1/Data/Script1.pak", "626cac1db5160142313fdcf483fda2bf", 57410,
				   "cd2/Data/Script3.pak", "5d2a675dd314ccce7635ed5b16816f10", 64113),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD,
		GUIO1(GUIO_NONE)
	},

	{"necrono",
		"GOG/Steam release",
		AD_ENTRY3s("script.pak", "86294b9c445c3e06e24269c84036a207", 223,
				   "textes.txt", "542b626e7d56e4b3b5a73616e772a246", 5503,
				   "NecroES/Data/Malette.vr", "af8eef0c3b9a71b7a64f786b0160338c", 149674),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"necrono",
		"GOG/Steam release",
		AD_ENTRY3s("script.pak", "86294b9c445c3e06e24269c84036a207", 223,
				   "textes.txt", "8a6fde4fbe90262cad639903a0469863", 5394,
				   "NecroES/Data/Malette.vr", "af8eef0c3b9a71b7a64f786b0160338c", 149674),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"necrono",
		nullptr,
		AD_ENTRY3s("script.pak", "da42a18dd02fc01f116228d5c219b2fd", 215,
				   "textes.txt", "ab8efb7f5e92d2b76863c181bf2dbd10", 4959,
				   "Data/Malette.vr", "af8eef0c3b9a71b7a64f786b0160338c", 149674),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"necrono",
		"GOG/Steam release",
		AD_ENTRY3s("script.pak", "86294b9c445c3e06e24269c84036a207", 223,
				   "textes.txt", "c3af2d55b4fa55d200b047b6ec0d9f73", 5507,
				   "NecroES/Data/Malette.vr", "af8eef0c3b9a71b7a64f786b0160338c", 149674),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"necrono",
		"GOG/Steam release",
		AD_ENTRY3s("script.pak", "86294b9c445c3e06e24269c84036a207", 223,
				   "textes.txt", "e54b9e37d3b96b52f78e7ca266116c4b", 5423,
				   "NecroES/Data/Malette.vr", "af8eef0c3b9a71b7a64f786b0160338c", 149674),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"necrono",
		"GOG/Steam release",
		AD_ENTRY3s("script.pak", "86294b9c445c3e06e24269c84036a207", 223,
				   "textes.txt", "4a0055fb933c8f044a7fa1a321eac7db", 5265,
				   "NecroES/Data/Malette.vr", "af8eef0c3b9a71b7a64f786b0160338c", 149674),
		Common::PT_PRT,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Retail version",
		AD_ENTRY5s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "3f2deea06efed98a355ea03d69fd15ce", 1608,
                   "cd1/install/Lochness.exe", "400e046beb9de2acf5ca5c8b5fed1416", 196608,
                   "cd2/LEVEL5/N5L07E06W52.TST", "69df780dbdf32a0c89fb8aecadd4d16b", 148,
				   "N0C00.4Xm", "6f80cbbf26ec80d23c3c3ae3d489e1fc", 6757728),
		Common::EN_USA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Retail version",
		AD_ENTRY5s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "5ea7264941b31b5961860c7016537641", 1776,
                   "cd1/install/Lochness.exe", "b8f52b133294498a14aa1a7f82a3e822", 542883,
                   "cd2/LEVEL5/N5L07E06W52.TST", "69df780dbdf32a0c89fb8aecadd4d16b", 148,
				   "N0C00.4Xm", "6b79415bb604218f0de4c5d4e0b5897c", 4791962),
		Common::PT_PRT,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Retail version",
		AD_ENTRY5s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "b38570cda689d7994806635e0e34ed7f", 1825,
                   "cd1/install/Lochness.exe", "400e046beb9de2acf5ca5c8b5fed1416", 196608,
                   "cd2/LEVEL5/N5L07E06W52.TST", "69df780dbdf32a0c89fb8aecadd4d16b", 148,
				   "N0C00.4Xm", "6b79415bb604218f0de4c5d4e0b5897c", 4791962),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Nival",
		AD_ENTRY5s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "d1546d04243ee63f9ff6c5fc551082e1", 1763,
                   "cd1/install/Lochness.exe", "400e046beb9de2acf5ca5c8b5fed1416", 196608,
                   "cd2/LEVEL5/N5L07E06W52.TST", "69df780dbdf32a0c89fb8aecadd4d16b", 148,
				   "N0C00.4Xm", "befe689a043a50f9268b9daa306d9931", 8288474),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Steam release",
		AD_ENTRY3s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "294efb30581661615359ce234e2e85fb", 1596,
				   "N0C00.4Xm", "3938ffb9eebb012632d39ebf273726aa", 5160730),
		Common::EN_USA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Steam release",
		AD_ENTRY3s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "f1d44e0b71736e5b0e2516dbfe9bf7e3", 1770,
				   "N0C00.4Xm", "6b79415bb604218f0de4c5d4e0b5897c", 4791962),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Steam release",
		AD_ENTRY3s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "b38570cda689d7994806635e0e34ed7f", 1825,
				   "N0C00.4Xm", "6b79415bb604218f0de4c5d4e0b5897c", 4791962),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Steam release",
		AD_ENTRY3s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "640d6d3f53986b73f97e1eaad700093a", 1732,
				   "N0C00.4Xm", "6b79415bb604218f0de4c5d4e0b5897c", 4791962),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Steam release",
		AD_ENTRY3s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "4474a0c84b6e7363e1d65cc67278b923", 1769,
				   "N0C00.4Xm", "6b79415bb604218f0de4c5d4e0b5897c", 4791962),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Steam release",
		AD_ENTRY3s("script.pak", "a7ee3aae653658f93bba7f237bcf06f3", 1904,
				   "textes.txt", "5ea7264941b31b5961860c7016537641", 1776,
				   "N0C00.4Xm", "6b79415bb604218f0de4c5d4e0b5897c", 4791962),
		Common::PT_PRT,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"USA Retail version",
		AD_ENTRY3s("install.EXE", "872c13b9a3a7be96300d0fc4419e1569", 8048204,
				   "cd1/LEVEL1/script1.pak", "f0ee2e406999f2c983e4a5de2e6a25c5", 21132,
				   "cd2/LEVEL3/script3.pak", "c8ef637a44287b12de150407555ceaad", 26189),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"lochness",
		"Retail version",
		AD_ENTRY3s("install.EXE", "872c13b9a3a7be96300d0fc4419e1569", 6052828,
				   "cd1/LEVEL1/script1.pak", "f0ee2e406999f2c983e4a5de2e6a25c5", 21132,
				   "cd2/LEVEL3/script3.pak", "c8ef637a44287b12de150407555ceaad", 26189),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "1e0f9cb47bc203e9e2983b03ffa85174", 185,
				   "cd1/Install/Textes.txt", "23f577d1201bc3024ca49cb11f9f7347", 5261,
				   "cd1/Data/interface.vr", "110c55142ec95dcbdc0dd86a68013d2a", 188422,
				   "cd1/Data/Script1.pak", "f599fc4da33515e414ddb97d8ef9010c", 54920,
				   "cd2/Data/Script2.pak", "d7af7fa917912626c9d13503a2a1178c", 82085,
				   "cd1/Data/finlouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "0c9c4b2bfa3b1399b89f6b62063a2e80", 210,
				   "cd1/Install/Textes.txt", "05581fe00fde257e8088079320d38d53", 5449,
				   "cd1/Data/interface.vr", "c128d4c10122ae50ad50e2d3c4ccfbc5", 218081,
				   "cd1/Data/Script.pak", "b8bf0acf2202f1929ed34305346303d9", 54752,
				   "cd2/Data/Script2.pak", "01bccbbb33e901c9addfa0de51d1bea3", 81955,
				   "cd1/Data/FinLouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "0c9c4b2bfa3b1399b89f6b62063a2e80", 210,
				   "cd1/Install/Textes.txt", "69b57780ba15b99f2f020819c0831b7b", 5576,
				   "cd1/Data/interface.vr", "a11ca0314af1d863bbd289e3af4a52c9", 214009,
				   "cd1/Data/Script.pak", "62980f95be48448d738747a3cac9b2b2", 54944,
				   "cd2/Data/Script2.pak", "ea95c1be10f24c4ad5ad4cb4ad130699", 82104,
				   "cd1/Data/FinLouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "0c9c4b2bfa3b1399b89f6b62063a2e80", 210,
				   "cd1/Install/Textes.txt", "f5413303f497190811a703669bf75cef", 5664,
				   "cd1/Data/interface.vr", "2ac7f6bd19fb06975977da260ffcebf8", 196425,
				   "cd1/Data/Script.pak", "631d8d5f1bb0c691b6be02ae9aaca8cd", 54902,
				   "cd2/Data/Script2.pak", "3d0f268b184488f881a0836c1a800b4d", 82061,
				   "cd1/Data/FinLouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "0c9c4b2bfa3b1399b89f6b62063a2e80", 210,
				   "cd1/Install/Textes.txt", "05581fe00fde257e8088079320d38d53", 5438,
				   "cd1/Data/interface.vr", "53a1ef235ff78b724dca5a26996e9667", 207598,
				   "cd1/Data/Script.pak", "b026a1060ee235939bcd9bb98c05a5a1", 54903,
				   "cd2/Data/Script2.pak", "6af5db2e4bb05bc6098648b62a83a096", 82062,
				   "cd1/Data/FinLouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::PT_PRT,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "1e0f9cb47bc203e9e2983b03ffa85174", 185,
                   "cd1/Install/Textes.txt", "b3a05836ab3aa9a6e01d86549386f0de", 4746,
				   "cd1/Data/interface.vr", "23ccee9fa38fedc054d781312253d825", 325513,
				   "cd1/Data/Script1.pak", "c451dddc568dd9f91e5e381388bd6b58", 54909,
				   "cd2/Data/Script2.pak", "d7af7fa917912626c9d13503a2a1178c", 82085,
				   "cd1/Data/FinLouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::JA_JPN,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "1e0f9cb47bc203e9e2983b03ffa85174", 185,
                   "cd1/Install/Textes.txt", "a52f4c494c9a85d99d7ea08051d9f4d8", 3770,
				   "cd1/Data/interface.vr", "110c55142ec95dcbdc0dd86a68013d2a", 188422,
				   "cd1/Data/Script1.pak", "f599fc4da33515e414ddb97d8ef9010c", 54920,
				   "cd2/Data/Script2.pak", "d7af7fa917912626c9d13503a2a1178c", 82085,
				   "cd1/Data/finlouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::ZH_TWN,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "0c9c4b2bfa3b1399b89f6b62063a2e80", 210,
                   "cd1/Install/Textes.txt", "b2e470f0f004587ee89d9de1b25942d9", 5519,
				   "cd1/Data/interface.vr", "fb2e331301cb4b1861834fcda8aa6555", 205179,
				   "cd1/Data/Script.pak", "a110be7a25afd32077c70730d521fc56", 54908,
				   "cd2/Data/Script2.pak", "b7162c682cd1edf80271f05fd745ded1", 82066,
				   "cd1/Data/finlouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"Retail version",
		AD_ENTRY6s("cd1/Install/script.pak", "0c9c4b2bfa3b1399b89f6b62063a2e80", 210,
                   "cd1/Install/Textes.txt", "8b1385940f5ebb4a9c60a02bfe53d054", 5559,
				   "cd1/Data/interface.vr", "7f6c75887a394be51c7d995baaac4d34", 196503,
				   "cd1/Data/Script.pak", "0387741c115b90d42f46ea15bfcfdd47", 54904,
				   "cd2/Data/Script2.pak", "41de2c534143fa4a9772cb783e229ef7", 82060,
				   "cd1/Data/FinLouvre1.vr", "09a370e22fa665f8b974d68fd0d1cd19", 16245),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},

	{"messenger",
		"The game uses an unsupported engine",
		AD_ENTRY1s("MESSENGER1.DAT", "87cac299b35582245ac9d73add52b89d", 101769216),
		Common::EN_ANY,
		Common::kPlatformMacintosh,
		ADGF_UNSUPPORTED,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"GOG release",
		AD_ENTRY3s("script.lst", "78060b78cf403ddb7e22903ba7b269d6", 548,
				   "Interface.vr", "b51691a530ec7398bed8c0c094885225", 85245,
				   "0M1Script.lst", "ed93ae76f665be7059b023aed3c6b2f4", 242326),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		nullptr,
		AD_ENTRY3s("script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Interface.vr", "b51691a530ec7398bed8c0c094885225", 85245,
				   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"EU release",
		AD_ENTRY4s("Install/script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Data/Logo.vr", "d098ec163dcf6aff866300b1319913be", 39542,
				   "Interface.vr", "b51691a530ec7398bed8c0c094885225", 85245,
				   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"Dreamcatcher, v1.1",
		AD_ENTRY4s("Install/script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Data/Logo.vr", "43f7b756cb11c691d0eb21003af64e90", 50366,
				   "Interface.vr", "b51691a530ec7398bed8c0c094885225", 85245,
				   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"GOG release",
		AD_ENTRY3s("script.lst", "78060b78cf403ddb7e22903ba7b269d6", 548,
				   "Interface.vr", "70362765ee83bb822d5bb08948317f23", 98844,
				   "0M1Script.lst", "ed93ae76f665be7059b023aed3c6b2f4", 242326),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"GOG release",
		AD_ENTRY3s("script.lst", "78060b78cf403ddb7e22903ba7b269d6", 548,
				   "Interface.vr", "195a7b2b6185245b64145f3e43e4f508", 90805,
				   "0M1Script.lst", "ed93ae76f665be7059b023aed3c6b2f4", 242326),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		nullptr,
		AD_ENTRY4s("script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Interface.vr", "5d7d770a74d6035957c7deffc4865e12", 106762,
				   "Data/Logo.vr", "550554af67e34c76d4e678b3f3bf2fc3", 41097,
				   "Data/0M1Script.pak", "b5fb903802bc43709fd5f905a6150d37", 31879),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"GOG release",
		AD_ENTRY3s("script.lst", "78060b78cf403ddb7e22903ba7b269d6", 548,
				   "Interface.vr", "5d7d770a74d6035957c7deffc4865e12", 106762,
				   "0M1Script.lst", "ed93ae76f665be7059b023aed3c6b2f4", 242326),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"Retail version",
		AD_ENTRY5s("Install/script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Install/InsertCD.pak", "f2a35e531a4ef5895e972e3c98330752", 499,
				   "Interface.vr", "5d7d770a74d6035957c7deffc4865e12", 106762,
				   "Data/Logo.vr", "550554af67e34c76d4e678b3f3bf2fc3", 41097,
				   "Data/0M1Script.pak", "b5fb903802bc43709fd5f905a6150d37", 31879),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"Retail version",
		AD_ENTRY4s("Install/script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Interface.vr", "47099471f31f794be8a7e5a3c382bf62", 104304,
				   "Data/Logo.vr", "ec74610f3cae4194e300a6d5dcb5fae0", 38198,
				   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"Retail version",
		AD_ENTRY4s("Install/script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Install/InsertCD.vr", "f13b71b0b788be8d2157b9d5082cec87", 52394,
				   "Interface.vr", "195a7b2b6185245b64145f3e43e4f508", 90805,
				   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"Retail release",
		AD_ENTRY4s("script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Compiler.dat", "0f330d5d674bf01a1bc8512e4c5321cc", 58688,
                   "InsertCD.VR", "61fce3b4771785d50bad0580781bb8ed", 52282,
				   "0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::PT_PRT,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"Retail release",
		AD_ENTRY4s("Install/script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Interface.vr", "2269e15318885612f1479f0dc612ea83", 113619,
                   "Data/Logo.vr", "d942daf98e3d2c079550fcd99bda90f4", 52771,
				   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::PT_PRT,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"Retail version",
		AD_ENTRY5s("Install/script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Install/InsertCD.pak", "f2a35e531a4ef5895e972e3c98330752", 499,
				   "Interface.vr", "a5d5168f4623538484daa86fd93d8102", 169153,
				   "Data/Logo.vr", "5a872ba2b6c9a5b091b0db1bcaef2e35", 41680,
				   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::PL_POL,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"GOG release",
		AD_ENTRY3s("script.lst", "78060b78cf403ddb7e22903ba7b269d6", 548,
				   "Interface.vr", "47099471f31f794be8a7e5a3c382bf62", 104304,
				   "0M1Script.lst", "ed93ae76f665be7059b023aed3c6b2f4", 242326),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"7 Wolf, v1.1",
		AD_ENTRY3s("Install/script.pak", "6998262fcce9cb5d3cc8a555f8ee024a", 265,
				   "Interface.vr", "61c68db8bb7a9e22387d3f27fb24bad4", 107904,
                   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula1",
		"7 Wolf, v1.0",
		AD_ENTRY3s("script.lst", "78060b78cf403ddb7e22903ba7b269d6", 548,
				   "Interface.vr", "61c68db8bb7a9e22387d3f27fb24bad4", 107904,
                   "Data/0M1Script.pak", "ea2aa113f03c295299483cb54e43838d", 31879),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"GOG release",
		AD_ENTRY4s("script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "InsertCD.vr", "54d1ea71f27a849a4a088cf21ca64aff", 53817,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Retail version",
		AD_ENTRY5s("Install/script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Install/Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "Install/InsertCD.vr", "54d1ea71f27a849a4a088cf21ca64aff", 53817,
				   "First.exe", "403417a28a11a08deb8443dc08a2213c", 31770,
				   "DataM1/0M1Script.pak", "4079fc2f1a355288482d054c5823bdc3", 92666),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"GOG release",
		AD_ENTRY4s("script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "InsertCD.vr", "0bc196a016845e99d99a0bc634f51e9d", 53670,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"GOG release",
		AD_ENTRY4s("script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "InsertCD.vr", "699f7519cc1caa740fe27434f6ca9766", 54394,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"GOG release",
		AD_ENTRY4s("script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "InsertCD.vr", "21b1cb64d71010799368a8e7097c133b", 54210,
				   "DataM1/0M1Script.pak", "bc3b6a954f42ebf26f2ec7a8bb7c5ba5", 92442),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"GOG release",
		AD_ENTRY4s("script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "InsertCD.vr", "2d5d17124caeebad668661abaff0c8fc", 54442,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Retail release",
		AD_ENTRY4s("script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "InsertCD.vr", "be865f78d00c699e55e6e3bd2e83df26", 52983,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::PL_POL,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Retail version",
		AD_ENTRY5s("Install/script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Install/Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "Install/InsertCD.vr", "0bc196a016845e99d99a0bc634f51e9d", 53670,
				   "First.exe", "403417a28a11a08deb8443dc08a2213c", 31770,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Retail version",
		AD_ENTRY5s("Install/script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Install/Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "Install/InsertCD.vr", "be865f78d00c699e55e6e3bd2e83df26", 52983,
				   "First.exe", "4b106f5fffb4b3c033edcdaa0893d616", 16384,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::PL_POL,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Retail version",
		AD_ENTRY5s("Install/script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Install/Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "Install/InsertCD.vr", "7f54847d09c772d41c8726d5c5529a9a", 54005,
				   "First.exe", "403417a28a11a08deb8443dc08a2213c", 31770,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::PT_PRT,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Retail version",
		AD_ENTRY5s("Install/script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Install/Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "Install/InsertCD.vr", "21b1cb64d71010799368a8e7097c133b", 54210,
				   "First.exe", "403417a28a11a08deb8443dc08a2213c", 31770,
				   "DataM1/0M1Script.pak", "bc3b6a954f42ebf26f2ec7a8bb7c5ba5", 92442),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Russobit-M",
		AD_ENTRY5s("script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
                   "DataM1/Interface.vr", "6edc00c79e0d479a0c2dc5f6f438f222", 82265,
                   "DataM1/Credit.vr", "95fcba729cbc48faf38bce601f7f65d0", 446465,
				   "DataM1/0M1Script.pak", "bc3b6a954f42ebf26f2ec7a8bb7c5ba5", 92442),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Russobit-M, v1.1",
		AD_ENTRY5s("script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
                   "DataM1/Interface.vr", "6edc00c79e0d479a0c2dc5f6f438f222", 82265,
                   "DataM1/Credit.vr", "95fcba729cbc48faf38bce601f7f65d0", 446465,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	{"dracula2",
		"Retail version",
		AD_ENTRY5s("Install/script.pak", "ff52d2000eddc5c438f3c8ef50fea858", 277,
				   "Install/Compiler.dat", "ff30c7ea065af1e86182b428e1f2cc7b", 42650,
				   "Install/InsertCD.vr", "2d5d17124caeebad668661abaff0c8fc", 54442,
				   "First.exe", "403417a28a11a08deb8443dc08a2213c", 31770,
				   "DataM1/0M1Script.pak", "471876a55d87b265c7796f2c818468fc", 92624),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		GUIO1(GUIO_NONE)
	},

	// GOG release
	{"amerzone",
		"GOG release",
		AD_ENTRY3s("insertCD.vr", "715f238ae8265eebac84993715c93cf4", 75463,
				   "01VR_PHARE/INTERFACE.VR", "7852b9cb6edb918fd2dfcddd859ef09a", 73495,
				   "01VR_PHARE/AMERZONE.LST", "85da49d770959e6db34a7e2216f8b525", 163076
		),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},
	{"amerzone",
		"GOG release",
		AD_ENTRY3s("insertCD.vr", "230435b97354c12dfdf779b30c09da64", 329776,
				   "01VR_PHARE/INTERFACE.VR", "7414ac3110b3526ab720d62daaed9916", 76638,
				   "01VR_PHARE/AMERZONE.PAK", "2f538af7bdb1492c883a7333a6fb4141", 26404
		),
		Common::DE_DEU,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},
	{"amerzone",
		"GOG release",
		AD_ENTRY3s("insertCD.vr", "81d22d04f692614123eb4f2ccb9d645d", 332186,
				   "01VR_PHARE/INTERFACE.VR", "88b43006995ce0838e3744fe798678c3", 76150,
				   "01VR_PHARE/AMERZONE.LST", "85da49d770959e6db34a7e2216f8b525", 163076
		),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},
	{"amerzone",
		"GOG release",
		AD_ENTRY3s("insertCD.vr", "715f238ae8265eebac84993715c93cf4", 75463,
				   "01VR_PHARE/INTERFACE.VR", "ae1e3319e39303c612d3235fe8275dc2", 75275,
				   "01VR_PHARE/AMERZONE.LST", "85da49d770959e6db34a7e2216f8b525", 163076
		),
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},
	{"amerzone",
		"GOG release",
		AD_ENTRY3s("insertCD.vr", "c731e9fbf310817301506f1a12ad1f40", 331806,
				   "01VR_PHARE/INTERFACE.VR", "e4245d5b752e240c9755ff8ae40734fd", 78074,
				   "01VR_PHARE/AMERZONE.LST", "889448adc01b70ce9fa0b15dac86c2fc", 162502
		),
		Common::IT_ITA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING,
		GUIO1(GUIO_NONE)
	},
	{"amerzone",
		"USA CD release",
		AD_ENTRY3s("insertCD.vr", "924dcfe4417514d31e11225df2b5220d", 327976,
				   "01VR_PHARE/INTERFACE.VR", "7852b9cb6edb918fd2dfcddd859ef09a", 73495,
				   "01VR_PHARE/AMERZONE.PAK", "2f538af7bdb1492c883a7333a6fb4141", 26404
		),
		Common::EN_USA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING | ADGF_CD,
		GUIO1(GUIO_NONE)
	},
	{"amerzone",
		"Spanish CD release",
		AD_ENTRY3s("insertCD.vr", "81d22d04f692614123eb4f2ccb9d645d", 332186,
				   "01VR_PHARE/INTERFACE.VR", "88b43006995ce0838e3744fe798678c3", 76150,
				   "01VR_PHARE/AMERZONE.PAK", "2f538af7bdb1492c883a7333a6fb4141", 26404
		),
		Common::ES_ESP,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING | ADGF_CD,
		GUIO1(GUIO_NONE)
	},
	{"amerzone",
		"Swedish CD release",
		AD_ENTRY3s("insertCD.vr", "07ed318104096cace90dddcf48a5ad6c", 330092,
				   "01VR_PHARE/INTERFACE.VR", "52e6b786541ec0df95c00c2ae539ca0f", 77011,
				   "01VR_PHARE/AMERZONE.PAK", "2f538af7bdb1492c883a7333a6fb4141", 26404
		),
		Common::SV_SWE,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_TESTING | ADGF_CD,
		GUIO1(GUIO_NONE)
	},
	{"mysteryofmummy",
		"Steam release - V2 games are not yet supported",
		AD_ENTRY3s("Main_Menu.vr", "47561a674ad17d3facc4d87e169d6825", 97668,
				   "data/EN/items.txt", "80f72fc361e24420f45eaa3c31046e0f", 1067,
				   "Script.lst", "b5c2c9005c90a53c6efee063820f2152", 796
		),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | PHOENIXVR_V2 | ADGF_UNSUPPORTED,
		GUIO1(GUIO_NONE)
	},
	{"pharaohcurse",
		"USA CD release",
		AD_ENTRY3s(
			"Level_1/script.lst", "1bacc45e3ca6eea715ba5abd73986577", 211816,
			"install/Start/script.lst", "40b17997a4d319605f024303d1513039", 17142,
			"install/Start/L0P01R01S00.vr", "183dde040975248675338c24830e8ed5", 194569
		),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | PHOENIXVR_V2 | ADGF_UNSTABLE,
		GUIO1(GUIO_NONE)
	},
	{"pharaohcurse",
		"Retail CD release",
		AD_ENTRY2s(
			"script.lst", "559f73dabf49f60afa5983b75ed7a317", 850,
			"L0P01R01S00.vr", "92ca961d87b8bcdfefefb5e37773a19e", 207721
		),
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | PHOENIXVR_V2 | ADGF_UNSTABLE,
		GUIO1(GUIO_NONE)
	},
	{"pharaohcurse",
		"Demo",
		AD_ENTRY2s(
			"script.lst", "5a80c5ba5d3223dd14553964e96f1613", 45038,
			"L0P01R01S00.vr", "e20f37ea406b2ad7baac42f45d1bd6af", 16245
		),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_DEMO | PHOENIXVR_V2 | ADGF_UNSTABLE,
		GUIO1(GUIO_NONE)
	},

	{"omegastone",
		"Retail CD - The Omega Stone is not yet supported",
		AD_ENTRY2s("EI/EI_.lst", "6ee60cb45ba276782470404984577d74", 104871,
				   "EI/Warps/EI_A1.vr", "eec4050d795b4abd4663cb1e12269b94", 163654),
		Common::UNK_LANG,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM | ADGF_CD | PHOENIXVR_V2 | ADGF_UNSUPPORTED,
		GUIO1(GUIO_NONE)
	},

	AD_TABLE_END_MARKER
};
// clang-format on

} // End of namespace PhoenixVR
