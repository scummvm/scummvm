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

#include "detection.h"

namespace Nancy {

static const PlainGameDescriptor nancyGames[] = {
	// Games
	{ "vampirediaries", "The Vampire Diaries" },
	{ "nancy1",  "Nancy Drew: Secrets Can Kill" },
	{ "nancy2",  "Nancy Drew: Stay Tuned for Danger" },
	{ "nancy3",  "Nancy Drew: Message in a Haunted Mansion" },
	{ "nancy4",  "Nancy Drew: Treasure in the Royal Tower" },
	{ "nancy5",  "Nancy Drew: The Final Scene" },
	{ "nancy6",  "Nancy Drew: Secret of the Scarlet Hand" },
	{ "nancy7",  "Nancy Drew: Ghost Dogs of Moon Lake" },
	{ "nancy8",  "Nancy Drew: The Haunted Carousel" },
	{ "nancy9",  "Nancy Drew: Danger on Deception Island" },
	{ "nancy10", "Nancy Drew: The Secret of Shadow Ranch" },
	{ "nancy11", "Nancy Drew: Curse of Blackmoor Manor" },
	{ "nancy12", "Nancy Drew: Secret of the Old Clock" },
	{ "nancy13", "Nancy Drew: Last Train to Blue Moon Canyon" },
	{ "nancy14", "Nancy Drew: Danger by Design" },
	{ "nancy15", "Nancy Drew: The Creature of Kapu Cave" },
	{ "nancy16", "Nancy Drew: The White Wolf of Icicle Creek" },
	{ "nancy17", "Nancy Drew: Legend of the Crystal Skull" },
	{ "nancy18", "Nancy Drew: The Phantom of Venice" },
	{ "nancy19", "Nancy Drew: The Haunting of Castle Malloy" },
	{ "nancydossier1", "Nancy Drew Dossier: Lights, Camera, Curses!" },
	{ "nancy20", "Nancy Drew: Ransom of the Seven Ships" },		// Discontinued
	{ "nancydossier2", "Nancy Drew Dossier: Resorting to Danger!" },
	{ "nancy21", "Nancy Drew: Warnings at Waverly Academy" },
	{ "nancy22", "Nancy Drew: Trail of the Twister" },
	{ "nancy1new", "Nancy Drew: Secrets Can Kill Remastered" },
	{ "nancy23", "Nancy Drew: Shadow at the Water's Edge" },
	{ "nancy24", "Nancy Drew: The Captive Curse" },
	{ "nancy25", "Nancy Drew: Alibi in Ashes" },
	{ "nancy26", "Nancy Drew: Tomb of the Lost Queen" },
	{ "nancy27", "Nancy Drew: The Deadly Device" },
	{ "nancy28", "Nancy Drew: Ghost of Thornton Hall" },
	{ "nancy29", "Nancy Drew: The Silent Spy" },
	{ "nancy30", "Nancy Drew: The Shattered Medallion" },
	{ "nancy31", "Nancy Drew: Labyrinth of Lies" },
	{ "nancy32", "Nancy Drew: Sea of Darkness" },
	// Midnight in Salem was made with Unity
	// Mystery of the Seven Keys was made with Unity
	{ nullptr, nullptr }
};

#define NANCY_ENTRY_LF(id, md5, size, lang, flags, guiOptions) \
	{                                                          \
		id, nullptr,                                           \
		AD_ENTRY1s("ciftree.dat", md5, size),                  \
		lang,                                                  \
		Common::kPlatformWindows,                              \
		(flags) | ADGF_DROPPLATFORM,                           \
		guiOptions                                             \
	}

#define NANCY_ENTRY_L(id, md5, size, lang, guiOptions) \
	NANCY_ENTRY_LF(id, md5, size, lang, ADGF_NO_FLAGS, guiOptions)

#define NANCY_ENTRY(id, md5, size, guiOptions) \
	NANCY_ENTRY_L(id, md5, size, Common::EN_ANY, guiOptions)

// Games with the common GUI options (Nancy8 and later)
#define NANCY_COMMON_ENTRY_L(id, md5, size, lang) \
	NANCY_ENTRY_L(id, md5, size, lang, NANCY_GUIOPTIONS)

#define NANCY_COMMON_ENTRY(id, md5, size) \
	NANCY_COMMON_ENTRY_L(id, md5, size, Common::EN_ANY)

#define NANCY_COMMON_ENTRY_TESTING_L(id, md5, size, lang) \
	NANCY_ENTRY_LF(id, md5, size, lang, ADGF_TESTING, NANCY_GUIOPTIONS)

#define NANCY_COMMON_ENTRY_TESTING(id, md5, size) \
	NANCY_COMMON_ENTRY_TESTING_L(id, md5, size, Common::EN_ANY)

// Games with a bonus edition (Nancy22 and later)
#define NANCY_BONUS_ENTRY_TESTING_L(id, md5, size, lang) \
	NANCY_ENTRY_LF(id, md5, size, lang, ADGF_TESTING, NANCY_BONUS_GUIOPTIONS)

#define NANCY_BONUS_ENTRY_TESTING(id, md5, size) \
	NANCY_BONUS_ENTRY_TESTING_L(id, md5, size, Common::EN_ANY)

#define NANCY_BONUS_ENTRY_UNSTABLE_L(id, md5, size, lang) \
	NANCY_ENTRY_LF(id, md5, size, lang, ADGF_UNSTABLE, NANCY_BONUS_GUIOPTIONS)

#define NANCY_BONUS_ENTRY_UNSTABLE(id, md5, size) \
	NANCY_BONUS_ENTRY_UNSTABLE_L(id, md5, size, Common::EN_ANY)

#define VAMPIRE_GUIOPTIONS GUIO4(GUIO_NOLANG, GAMEOPTION_PLAYER_SPEECH, GAMEOPTION_CHARACTER_SPEECH, GAMEOPTION_ORIGINAL_SAVELOAD)
#define NANCY1_GUIOPTIONS GUIO3(GAMEOPTION_PLAYER_SPEECH, GAMEOPTION_CHARACTER_SPEECH, GAMEOPTION_ORIGINAL_SAVELOAD)
#define NANCY2_GUIOPTIONS GUIO5(GAMEOPTION_PLAYER_SPEECH, GAMEOPTION_CHARACTER_SPEECH, GAMEOPTION_FIX_SOFTLOCKS, GAMEOPTION_NANCY2_TIMER, GAMEOPTION_ORIGINAL_SAVELOAD)
#define NANCY5_GUIOPTIONS GUIO4(GAMEOPTION_PLAYER_SPEECH, GAMEOPTION_CHARACTER_SPEECH, GAMEOPTION_FIX_SOFTLOCKS, GAMEOPTION_ORIGINAL_SAVELOAD)
#define NANCY6_7_GUIOPTIONS GUIO3(GAMEOPTION_AUTO_MOVE, GAMEOPTION_FIX_SOFTLOCKS, GAMEOPTION_ORIGINAL_SAVELOAD)
#define NANCY_GUIOPTIONS GUIO2(GAMEOPTION_AUTO_MOVE, GAMEOPTION_ORIGINAL_SAVELOAD)
#define NANCY_BONUS_GUIOPTIONS GUIO3(GAMEOPTION_AUTO_MOVE, GAMEOPTION_ORIGINAL_SAVELOAD, GAMEOPTION_BONUS_EDITION)

static const ADGameDescription gameDescriptions[] = {
	{ // MD5 by fracturehill
		"vampirediaries", nullptr,
		AD_ENTRY1s("boot.iff", "66d3b6fe9a90d35de7a28950870719ec", 20340),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPLANGUAGE | ADGF_DROPPLATFORM,
		VAMPIRE_GUIOPTIONS
	},
	NANCY_ENTRY("nancy1", "9f89e0b53717515ae0eb82d14ffe0e88", 4317962, NANCY1_GUIOPTIONS), // MD5 by waltervn
	NANCY_ENTRY_L("nancy1", "e1cd21841ab1b83a0ea0755ce0254cbc", 4480956, Common::RU_RUS, NANCY1_GUIOPTIONS), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy1", nullptr,
		{
		{ "data1.hdr", 0, "39b33ad649d3e7261508d3c6907f237f", 139814 },
		{ "data1.cab", 0, "f900861c47b0cb88191f5c6189db6cb1", 1916153 },
		{ "data2.cab", 0, "9c652edb9846a721839cb7e1dcc94a3e", 462008320 },
		{ "data3.cab", 0, "3053edb46a2574e118c4d4347a25a949", 626903743 },
		{ "is:data1.cab:ciftree.dat", 0, "A:e1cd21841ab1b83a0ea0755ce0254cbc", 4480956 },
		AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY1_GUIOPTIONS
	},
	NANCY_ENTRY("nancy2", "fa4293d728a1b31407961cd82e86a015", 7784516, NANCY2_GUIOPTIONS), // MD5 by waltervn
	NANCY_ENTRY_L("nancy2", "c19f4a1193b58939ab1a7e314e9a550e", 7756789, Common::RU_RUS, NANCY2_GUIOPTIONS), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy2", nullptr,
		{
		{ "data1.hdr", 0, "af916152b6cbf1810076517897585f62", 227999 },
		{ "data1.cab", 0, "8139908ecba23f6cf58711ebd59c5b8b", 3854339 },
		{ "data2.cab", 0, "99926a30ced5af845220a96d3b657498", 459982848 },
		{ "data3.cab", 0, "39d396865ab10f908d55eb2ec733cb45", 60604580 },
		{ "is:data1.cab:ciftree.dat", 0, "A:c19f4a1193b58939ab1a7e314e9a550e", 7756789 },
		AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY2_GUIOPTIONS
	},
	NANCY_ENTRY("nancy3", "ee5f8832226567c3610556497c451b09", 16256355, NANCY1_GUIOPTIONS), // MD5 by waltervn
	NANCY_ENTRY("nancy3", "6b379f9d8edfb2d439062122e08f785c", 16161115, NANCY1_GUIOPTIONS), // Steam version
	{ // MD5 by fracturehill
		"nancy3", nullptr,
		{
			{ "data1.hdr", 0, "f05167f20c11972f17e6abf7db0034b3", 207514 },
			{ "data1.cab", 0, "cb5d147affbd1f2f70b436c166d35e5b", 1595638 },
			{ "data2.cab", 0, "1ea22dabe4a5cff022dac123577188e7", 137304516 },
			{ "is:data1.cab:ciftree.dat", 0, "A:6b379f9d8edfb2d439062122e08f785c", 16161115 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY1_GUIOPTIONS
	},
	{ // MD5 by waltervn
		"nancy3", nullptr,
		{
			{ "data1.hdr", 0, "44906f3d2242f73f16feb8eb6a5161cb", 207327 },
			{ "data1.cab", 0, "e258cc871e5de5ae004d03c4e31431c7", 1555916 },
			{ "data2.cab", 0, "364dfd25677026da505f1fa6edd5571f", 137373135 },
			{ "is:data1.cab:ciftree.dat", 0, "A:ee5f8832226567c3610556497c451b09", 16256355 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY1_GUIOPTIONS
	},
	NANCY_ENTRY_L("nancy3", "6b379f9d8edfb2d439062122e08f785c", 16161148, Common::RU_RUS, NANCY1_GUIOPTIONS), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy3", nullptr,
		{
			{ "data1.hdr", 0, "9da72fec24e1ca4f8f6b563bbdab3276", 237686 },
			{ "data1.cab", 0, "a7a259e45ae643aed63fa958531cc318", 3473219 },
			{ "data2.cab", 0, "cb709fba73605814f9dda823b1cfaf85", 433625036 },
			{ "is:data1.cab:ciftree.dat", 0, "A:6b379f9d8edfb2d439062122e08f785c", 16161148 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY1_GUIOPTIONS
	},
	NANCY_ENTRY("nancy4", "e9d45f7db453b0d8f37d202fc979537c", 8742289, NANCY1_GUIOPTIONS), // MD5 by waltervn
	NANCY_ENTRY("nancy4", "3ad55cd8f9a3b010a19de44ff4ce7edf", 8786300, NANCY1_GUIOPTIONS), // Steam version
	{ // MD5 by fracturehill
		"nancy4", nullptr,
		{
			{ "data1.hdr", 0, "1cfe79efba356d1b5545f9b0cca99f31", 256336 },
			{ "data1.cab", 0, "31ad655a6de1f16c8990b94f4f094cc2", 1598815 },
			{ "data2.cab", 0, "9e134ed2dd0ce262b1c93bc91ce67d95", 59466427 },
			{ "is:data1.cab:ciftree.dat", 0, "A:3ad55cd8f9a3b010a19de44ff4ce7edf", 8786300 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY1_GUIOPTIONS
	},
	{ // MD5 by waltervn
		"nancy4", nullptr,
		{
			{ "data1.hdr", 0, "fa4e7a1c411053557169a7731f287012", 263443 },
			{ "data1.cab", 0, "8f689f92fcca443d6a03faa5de7e2f1c", 1568756 },
			{ "data2.cab", 0, "5525aa428041f3f1421a6fb5d1b8dba1", 140518758 },
			{ "is:data1.cab:ciftree.dat", 0, "A:e9d45f7db453b0d8f37d202fc979537c", 8742289 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY1_GUIOPTIONS
	},
	{ // MD5 by eriktorbjorn
		"nancy4", nullptr,
		{
			{ "data1.hdr", 0, "9febd79adc61148088b464140a124172", 263445 },
			{ "data1.cab", 0, "af5e06e381473fdc3ff6f7cac5619e32", 1569396 },
			{ "data2.cab", 0, "ed0ca7ba3cc315f705e48fe604d53523", 140562769 },
			{ "is:data1.cab:ciftree.dat", 0, "A:3ad55cd8f9a3b010a19de44ff4ce7edf", 8786300 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY1_GUIOPTIONS
	},
	NANCY_ENTRY_L("nancy4", "a1090497f5fefce17494804bd1d624e1", 9991442, Common::RU_RUS, NANCY1_GUIOPTIONS), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy4", nullptr,
		{
			{ "data1.hdr", 0, "694d11d7ebdf2c96cd395f4baf938c10", 256535 },
			{ "data1.cab", 0, "9c9c9c60c5344e877e033e54564c6e6e", 4892300 },
			{ "data2.cab", 0, "05ef8fac76a227f829479719f40522b5", 458917888 },
			{ "data3.cab", 0, "9b266564726664befe1770754150f5d8", 65795720 },
			{ "is:data1.cab:ciftree.dat", 0, "A:a1090497f5fefce17494804bd1d624e1", 9991442 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY1_GUIOPTIONS
	},
	NANCY_ENTRY("nancy5", "21fa81f322595c3100d8d58d100852d5", 8187692, NANCY5_GUIOPTIONS), // MD5 by waltervn
	{ // MD5 by waltervn
		"nancy5", nullptr,
		{
			{ "data1.hdr", 0, "261105fba2a1226eedb090c2ce79fd35", 284091 },
			{ "data1.cab", 0, "7d27bb947ef7305831f1faaf1512a598", 1446301 },
			{ "data2.cab", 0, "00719c86cab733c1094b27079ce030f3", 145857935 },
			{ "is:data1.cab:ciftree.dat", 0, "A:21fa81f322595c3100d8d58d100852d5", 8187692 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY5_GUIOPTIONS
	},
	{ // MD5 by fracturehill
		"nancy5", nullptr,
		{
			{ "data1.hdr", 0, "0db3fb5bc002eb875eebb872969a22ca", 278505 },
			{ "data1.cab", 0, "b5d2d218ded5683b5ca2eafcdc1ed76e", 1720654 },
			{ "data2.cab", 0, "d379a879fb23b3013f78537927ac6cfe", 548761463 },
			{ "is:data1.cab:ciftree.dat", 0, "A:21fa81f322595c3100d8d58d100852d5", 8187692 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY5_GUIOPTIONS
	},
	/* Temporarily disabled; needs ciftree.dat
	{ // MD5 by clone2727
		"nancy5", nullptr,
		{
			{ "data1.hdr", 0, "258e27792fa7cc7a7125fd74d89f8487", 284091 },
			{ "data1.cab", 0, "70433b30b6114031d54d0c991ad44577", 1446301 },
			{ "data2.cab", 0, "66f47e4f5e6d431f815aa5250eb044bc", 145857937 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY5_GUIOPTIONS
	},*/
	NANCY_ENTRY_L("nancy5", "8645fad8c3fb8c0ee13e7a0a75902782", 9714463, Common::RU_RUS, NANCY5_GUIOPTIONS), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy5", nullptr,
		{
			{ "data1.hdr", 0, "229ab8e318a0fd0f0db366d854be2a20", 277512 },
			{ "data1.cab", 0, "156a26646f48e73c578373694cfd632d", 3466411 },
			{ "data2.cab", 0, "3db8fcd5414be1b704bef52d300a7fc1", 460324864 },
			{ "data3.cab", 0, "8e40909e6946cd45aa949e3db1b970ac", 127118355 },
			{ "is:data1.cab:ciftree.dat", 0, "A:8645fad8c3fb8c0ee13e7a0a75902782", 9714463 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY5_GUIOPTIONS
	},
	{ // MD5 by Strangerke
		"nancy6", nullptr,
		{
			{ "ciftree.dat", 0, "a97b848651fdcf38f5cad7092d98e4a1", 28888006 },
			{ "amfid.avf", 0, "5f39a351a9fdd13fc24efbcb841cb059", 207695 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY6_7_GUIOPTIONS
	},
	{ // MD5 by eriktorbjorn
		"nancy6", nullptr,
		{
			{ "data1.hdr", 0, "6a45cdf632301ae1b55fd7474bec3650", 298551 },
			{ "data1.cab", 0, "399b83b188bfc05077d81cc1eadd456c", 4470086 },
			{ "data2.cab", 0, "30ca94b596f6b5971a22c111b24d6764", 206382511 },
			{ "is:data1.cab:ciftree.dat", 0, "A:a97b848651fdcf38f5cad7092d98e4a1", 28888006 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY6_7_GUIOPTIONS
	},
	{
		"nancy6", nullptr,
		{
			{ "data1.hdr", 0, "9c8b51b33a652b2faeec0d952bd4675a", 298551 },
			{ "data1.cab", 0, "f9aea73829703169a5200c7c9def06b0", 4470086 },
			{ "data2.cab", 0, "6b25be9f6aab19d5f6f95d45b47ea73d", 206382676 },
			{ "is:data1.cab:ciftree.dat", 0, "A:a97b848651fdcf38f5cad7092d98e4a1", 28888006 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY6_7_GUIOPTIONS
	},
	{ // MD5 by fracturehill
		"nancy6", nullptr,
		{
			{ "data1.hdr", 0, "fe9ccf3ac298dfdba50c27971eb17758", 275738 },
			{ "data1.cab", 0, "44379edf93cc7132e69800558c84c1a5", 4470232 },
			{ "data2.cab", 0, "e0552258607ac7d8ed89890768b705ae", 404327022 },
			{ "ciftree.dat", 0, "a97b848651fdcf38f5cad7092d98e4a1", 28888006 }, // ciftree is outside of cabfiles
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY6_7_GUIOPTIONS
	},
	NANCY_ENTRY_L("nancy6", "e1a4db8cbac3de50d8e808f06d673b36", 29643931, Common::RU_RUS, NANCY6_7_GUIOPTIONS), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy6", nullptr,
		{
			{ "data1.hdr", 0, "4a95296bcc54c1376661496d17f2eeb1", 276630 },
			{ "data1.cab", 0, "67f1f05f7ddfae3f63fc2f208e7b6e5d", 6634156 },
			{ "data2.cab", 0, "299c8165f5f7dacfcb6e625ffeac47b4", 457154560 },
			{ "is:data1.cab:ciftree.dat", 0, "A:e1a4db8cbac3de50d8e808f06d673b36", 29643931 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY6_7_GUIOPTIONS
	},
	NANCY_ENTRY("nancy7", "e49e6f56a47c363e2651bd19a70ff557", 55835579, NANCY6_7_GUIOPTIONS), // MD5 by fracturehill
	{ // MD5 by eriktorbjorn
		"nancy7", nullptr,
		{
			{ "data1.hdr", 0, "f58175e4647e635e96d73dde49deb871", 335485 },
			{ "data1.cab", 0, "6b48a626a8c6c12c9d7f68ee6c80212a", 4693602 },
			{ "data2.cab", 0, "0aec46d4a59ea0279228ab25bfb3fcd5", 144613827 },
			{ "is:data1.cab:ciftree.dat", 0, "A:e49e6f56a47c363e2651bd19a70ff557", 55835579 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY6_7_GUIOPTIONS
	},
	{
		"nancy7", nullptr,
		{
			{ "data1.hdr", 0, "5a46f9e4ca159c86081b6c72020be14a", 335873 },
			{ "data1.cab", 0, "09af417c0e8d8456596b6240a4fe7e64", 4693602 },
			{ "data2.cab", 0, "8bc09053961e51f7d0a0b2cac9ccecee", 144617595 },
			{ "is:data1.cab:ciftree.dat", 0, "A:e49e6f56a47c363e2651bd19a70ff557", 55835579 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY6_7_GUIOPTIONS
	},
	NANCY_ENTRY_L("nancy7", "a2001796b82a88d36693d087b15526e1", 56580014, Common::RU_RUS, NANCY6_7_GUIOPTIONS), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy7", nullptr,
		{
			{ "data1.hdr", 0, "32708e36d0250cfd031a82b7534aebb9", 327394 },
			{ "data1.cab", 0, "41681a27e35123a5edfcf45a58101295", 4805355 },
			{ "data2.cab", 0, "4e5644ac2e0d523f5aaf343d115889a7", 460975235 },
			{ "is:data1.cab:ciftree.dat", 0, "A:a2001796b82a88d36693d087b15526e1", 56580014 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY6_7_GUIOPTIONS
	},
	NANCY_COMMON_ENTRY("nancy8", "d85192a942a207017ebf0a19207ac698", 19498032), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy8", nullptr,
		{
			{ "data1.hdr", 0, "463f68bd7b09bafcfed40c7875b775cc", 318378 },
			{ "data1.cab", 0, "6dd3805a1e2f5dd4c81726acf77e3869", 5451563 },
			{ "data2.cab", 0, "14dde9855a10ed9ee6622aea53477ba6", 159239822 },
			{ "is:data1.cab:ciftree.dat", 0, "A:d85192a942a207017ebf0a19207ac698", 19498032 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	NANCY_COMMON_ENTRY_L("nancy8", "9ed40f0bcc1d9e3e38e127bfbc6797d7", 20358011, Common::RU_RUS), // MD5 by fracturehill
	{ // MD5 by fracturehill
		"nancy8", nullptr,
		{
			{ "data1.cab", 0, "d9cc1694249e2084ccf5afa2a2398f80", 3297523 },
			{ "data1.hdr", 0, "e2440f9e2ce02bc1aace6a376c9a9939", 303244 },
			{ "data2.cab", 0, "448974e37758bd91f81f92f508cbffd5", 379253931 },
			{ "is:data1.cab:ciftree.dat", 0, "A:9ed40f0bcc1d9e3e38e127bfbc6797d7", 20358011 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{ // MD5 by fracturehill
		"nancy9", nullptr,
		{
			{ "ciftree.dat", 0, "3a756e09631f4a2c8f48bf316e77b5d5", 26610718 },
			{ "andyfid.avf", 0, "4e11e5237e6776e342df6262fc930142", 1171821 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{ // MD5 by fracturehill
		"nancy9", nullptr,
		{
			{ "data1.hdr", 0, "6dcc79a737b5275d431087b36fb81c88", 403996 },
			{ "data1.cab", 0, "1b1c1067b46ead0771485948bcfd8320", 6874331 },
			{ "data2.cab", 0, "d0c4a054d38de8dc85e9fde9667fff31", 115877879 },
			{ "ciftree.dat", 0, "3a756e09631f4a2c8f48bf316e77b5d5", 26610718 }, // ciftree is outside of cabfiles
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{ // MD5 by BacchusEmperor
		"nancy9", nullptr,
		{
			{"ciftree.dat", 0, "aa4148aa2f443b9c73ae6a86d2d4c524", 27850353},
			{"andyfid.avf", 0, "4e11e5237e6776e342df6262fc930142", 1171821},
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{
		"nancy10", nullptr,
		{
			{ "ciftree.dat", 0, "270133c5e89b8538caef08041598d049", 29413095 },
			{ "den_cal_back16.avf", 0, "ee6c779d1bc61a6483f9166aa20e4545", 324644 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{
		"nancy10", nullptr,
		{
			{ "data1.hdr", 0, "fb73756ee951627e97f859ff27182e6f", 394467 },
			{ "data1.cab", 0, "d72b503642cb2533bcc6ce2b0ca463ac", 7510894 },
			{ "data2.cab", 0, "63b9d6400a241fc0777ec8ad3e3c4076", 150997862 },
			{ "ciftree.dat", 0, "270133c5e89b8538caef08041598d049", 29413095 }, // ciftree is outside of cabfiles
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{ // v1.01, MD5 by eientei95
		"nancy10", nullptr,
		{
			{ "data1.hdr", 0, "f8a023c14d04ffdae08f1a0bb8a1fd2a", 394956 },
			{ "data1.cab", 0, "829ab79c4a5c49f918b7c22186eb7365", 7510894 },
			{ "data2.cab", 0, "a4af0fb92bd2d91d5ec7b2f9233a7355", 150997862 },
			{ "ciftree.dat", 0, "270133c5e89b8538caef08041598d049", 29413095 }, // ciftree is outside of cabfiles
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{ // v1.01 from Nancy Drew: Ultimate Dare, MD5 by eientei95
		"nancy10", nullptr,
		{
			{ "data1.hdr", 0, "0f9223c701af38398f101e4c29c71d27", 392284 },
			{ "data1.cab", 0, "752ccf625189520d8221eafd5c896845", 7513583 },
			{ "data2.cab", 0, "8b481aac1b07838bdb4d578a8aeb9676", 574477161 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{	// MD5 by BacchusEmperor
		"nancy10", nullptr,
		{
			{ "ciftree.dat", 0, "67dcb5e1e4c92fc0676fd388dac54a3a", 30400802 },
			{ "den_cal_back16.avf", 0, "ee6c779d1bc61a6483f9166aa20e4545", 324644 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{	// MD5 by bluegr
		"nancy10", nullptr,
		{
			{ "data1.hdr", 0, "7abaa03cb0cf1a064c0e729ca42792a8", 421564 },
			{ "data1.cab", 0, "897a74f32eb8720685f53f7cbbab3456", 3204160 },
			{ "data2.cab", 0, "45ec22fa05a0b80589bca9bcde8f2196", 612636835 },
			{"is:data1.cab:ciftree.dat", 0, "A:67dcb5e1e4c92fc0676fd388dac54a3a", 30400802},
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{
		"nancy11", nullptr,
		{
			{ "ciftree.dat", 0, "3c406d4f391b6536982c6081f2dd1f4e", 55960641 },
			{ "gre_oil_cinematic.bik", 0, "28a2b6f939f1c7795e47a99337d7343a", 21514180 },
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{	// French Steam version from cedricl31 in bug #17426
		"nancy11", nullptr,
		{
			{ "ciftree.dat", 0, "822cdaa603871a1786824cffd0b7bca8", 56370839 },
			{ "gre_oil_cinematic.bik", 0, "28a2b6f939f1c7795e47a99337d7343a", 21514180 },
			AD_LISTEND
		},
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{
		"nancy11", nullptr,
		{
			{ "data1.hdr", 0, "ac8c62e5db77edff6265d80238c0f2c5", 375104 },
			{ "data1.cab", 0, "17aed043f3f1247a97f32ce950ec1cab", 8055234 },
			{ "data2.cab", 0, "42756dd5c89779d03bfcf4636912ef73", 149200126 },
			{ "ciftree.dat", 0, "3c406d4f391b6536982c6081f2dd1f4e", 55960641 }, // ciftree is outside of cabfiles
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{	// MD5 by BacchusEmperor
		"nancy11", nullptr,
		{
			{ "ciftree.dat", 0, "8998deb416fc243a6dd9b19a776919dc", 57486384 },
			{ "gre_oil_cinematic.bik", 0, "28a2b6f939f1c7795e47a99337d7343a", 21514180 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	NANCY_COMMON_ENTRY("nancy12", "b71cc174ce0481be835360395864eeb1", 43101199), // MD5 by bluegr
	NANCY_COMMON_ENTRY_L("nancy12", "816db22b5c4d5211336b742fee8ea080", 45822011, Common::FR_FRA), // MD5 by tunnelsociety from bug #17000
	NANCY_COMMON_ENTRY_L("nancy12", "e8c66d9f9569bf35bf77ca5bdfd8423f", 40988114, Common::RU_RUS), // MD5 by BacchusEmperor
	NANCY_COMMON_ENTRY("nancy13", "9d39bd2ff549c83a8300fae70e057593", 58580545), // MD5 by bluegr
	NANCY_COMMON_ENTRY("nancy13", "c8eb114bff0b700c3ab805f02a2f0d0f", 58578828), // MD5 by owow126 from bug #17262 - version from Big Fish Games
	NANCY_COMMON_ENTRY("nancy13", "9d39bd2ff549c83a8300fae70e057593", 58580611), // MD5 by webangel3 from bug #17397
	NANCY_COMMON_ENTRY_L("nancy13", "7d79b72e58d942f2fce00e90fb9b5dc3", 72327850, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17316
	NANCY_COMMON_ENTRY_L("nancy13", "0e92ef4b2d1367fa5f9fd7b5675362bf", 68375805, Common::FR_FRA), // MD5 by fezsczaca from bug #17566
	NANCY_COMMON_ENTRY("nancy14", "731ae1a9e194757c6d23fda799142bd7", 44679840), // MD5 by bluegr
	NANCY_COMMON_ENTRY_L("nancy14", "e0743aa7285852d10e95ca2480260e59", 48288815, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17317
	NANCY_COMMON_ENTRY("nancy15", "9c5af8a00225a528fe03f52d3664740d", 38659635), // MD5 by bluegr
	{ // MD5 by bluegr
		"nancy15", nullptr,
		{
			{"data1.cab", 0, "64a4c8a731ca8e66f3ce09ca54511c77", 10632067},
			{"data1.hdr", 0, "5ab2f3e387907796e8c177c0d15b92c3", 444368},
			{"data2.cab", 0, "5c6e80b06e9fb2387002cdc48585fad0", 669384704},
			{"data3.cab", 0, "2a8515f92971875f847dbaf58cc3f7e5", 344245326},
			{"is:data1.cab:ciftree.dat", 0, "A:9c5af8a00225a528fe03f52d3664740d", 38659635},
			AD_LISTEND
		},
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	NANCY_COMMON_ENTRY_L("nancy15", "981b1d2c25be2de48cd09d42329acd1f", 90838797, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17318
	{ // MD5 by fzg from bug #17477
		"nancy15", nullptr,
		{
			{ "data1.hdr", 0, "45d45a98ce1c611b8574b6b3cad2384a", 453930 },
			{ "data1.cab", 0, "925a8b67ed87eceb9c7f7821cc0fa6d6", 4294312 },
			{ "data2.cab", 0, "0d015825db3876bbff31a47905283735", 608972800 },
			{ "data3.cab", 0, "28901283e9c883de57a0122e4bc119d6", 378132844 },
			{ "is:data1.cab:ciftree.dat", 0, "A:eae0cf0f6a3fd3fb6830abd2343751a2", 37686942 },
			AD_LISTEND
		},
		Common::FR_FRA,
		Common::kPlatformWindows,
		ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	NANCY_ENTRY_LF("nancy15", "68a88d2f43d2da0e883ba454f76e3b3d", 13598320, Common::EN_ANY, ADGF_DEMO | ADGF_TESTING, NANCY_GUIOPTIONS), // Steam demo, MD5 by tunnelsociety from bug #17348
	NANCY_COMMON_ENTRY_TESTING("nancy16", "4014eba84276281456cdba1fa9c03389", 45713842), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING_L("nancy16", "20a2ae279d8e846d5ab11b82ff94a75f", 86862652, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17571
	{ // MD5 by bluegr
		"nancy16", nullptr,
		{
			{ "data1.hdr", 0, "c01cf0a5f1156e0095e9276b263c44ee", 510756 },
			{ "data1.cab", 0, "77878bbbe34cc14d9687427ba03d41ed", 11505469 },
			{ "data2.cab", 0, "26f073d8e6144eebef5091e787f652f9", 452055040 },
			{ "data3.cab", 0, "a4d102a00f7323d4412f4610478d9459", 530835851 },
			{ "is:data1.cab:ciftree.dat", 0, "A:20a2ae279d8e846d5ab11b82ff94a75f", 86862652 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_TESTING | ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	{ // MD5 by eientei95
		"nancy16", nullptr,
		AD_ENTRY1s("ciftree.dat", "dcc8ab339061dbd855ff158548543dcc", 1257169),
		Common::EN_ANY,
		Common::kPlatformWii,
		ADGF_UNSUPPORTED | ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	NANCY_COMMON_ENTRY_TESTING("nancy17", "039950bfb8d1d614727ace5359ba6e20", 55775218), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING_L("nancy17", "1567a6aa1bd0fb666420214d4e78b00e", 70391122, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17572
	NANCY_ENTRY_LF("nancy17", "baeb290e3f8b5f373ddb085639cca5f6", 22062158, Common::EN_ANY, ADGF_DEMO | ADGF_TESTING, NANCY_GUIOPTIONS), // Steam demo, MD5 by tunnelsociety from bug #17382
	NANCY_COMMON_ENTRY_TESTING("nancy18", "f414a802b64d3a9e28ba8e69e953a2b8", 50123969), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING_L("nancy18", "f414a802b64d3a9e28ba8e69e953a2b8", 51415951, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17573
	NANCY_COMMON_ENTRY_TESTING_L("nancy18", "f414a802b64d3a9e28ba8e69e953a2b8", 50300855, Common::DE_DEU), // MD5 by f99q7djrst-collab from bug #17565
	NANCY_ENTRY_LF("nancy18", "f414a802b64d3a9e28ba8e69e953a2b8", 8393635, Common::EN_ANY, ADGF_DEMO | ADGF_TESTING, NANCY_GUIOPTIONS), // Steam demo, MD5 by tunnelsociety from bug #17383
	NANCY_COMMON_ENTRY_TESTING("nancy19", "e1d50b6fc3b72335863a45fdaf6f3da7", 53613856), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING_L("nancy19", "e1d50b6fc3b72335863a45fdaf6f3da7", 52736088, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17574
	{ // MD5 by bluegr
		"nancy19", nullptr,
		{
			{ "data1.hdr", 0, "d7d10c308fc6f99f512bbfd28cb4d245", 368251 },
			{ "data1.cab", 0, "93a5c01818e093c75b2132f4c961b056", 14402375 },
			{ "data2.cab", 0, "16e26adbd64187f631960a79e46865b0", 449298432 },
			{ "data3.cab", 0, "ef2aef2f1d1bce7bd47a415444cfc1b7", 531510746 },
			{ "is:data1.cab:ciftree.dat", 0, "A:e1d50b6fc3b72335863a45fdaf6f3da7", 52736088 },
			AD_LISTEND
		},
		Common::RU_RUS,
		Common::kPlatformWindows,
		ADGF_TESTING | ADGF_DROPPLATFORM,
		NANCY_GUIOPTIONS
	},
	NANCY_COMMON_ENTRY_TESTING("nancydossier1", "a5b3d086cbb73a7dbaefcff8a35461d5", 114106816), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING("nancy20", "02d56eb098f317a02ed9a675f40a4468", 91315479), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING_L("nancy20", "fe867586426f003ea8b9868eb61b2650", 92269667, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17575
	NANCY_COMMON_ENTRY_TESTING("nancydossier2", "0f4131f8f21fcfd15d49211849c8f84d", 141854986), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING("nancy21", "25249fabe11f2b865203284e798b8c09", 58348182), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING_L("nancy21", "25249fabe11f2b865203284e798b8c09", 59433436, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17576
	NANCY_BONUS_ENTRY_TESTING("nancy22", "2aa05fbc4f06f71ed98d092b60043c0e", 109670993), // MD5 by bluegr
	NANCY_BONUS_ENTRY_TESTING_L("nancy22", "c87649acf2d243d41418b17951c5b456", 112943445, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17577
	NANCY_COMMON_ENTRY_TESTING("nancy1new", "27dc04f52f2022c7eae8028b0b0dd215", 15296357), // MD5 by bluegr
	NANCY_COMMON_ENTRY_TESTING_L("nancy1new", "2f0c77c84bb5533f5bc6ec824ddf4c31", 14936536, Common::ES_ESP), // MD5 by mmogas
	NANCY_BONUS_ENTRY_TESTING("nancy23", "f4924338a66dd2cf65953c2d6856ca40", 65354322), // MD5 by bluegr
	NANCY_BONUS_ENTRY_TESTING_L("nancy23", "f4924338a66dd2cf65953c2d6856ca40", 65507949, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17578
	NANCY_BONUS_ENTRY_TESTING("nancy24", "1a418226443084fc802f20a8465b6605", 78604194), // MD5 by bluegr
	NANCY_BONUS_ENTRY_TESTING_L("nancy24", "1a418226443084fc802f20a8465b6605", 79276082, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17580
	NANCY_BONUS_ENTRY_TESTING("nancy25", "1bd3132fb7ad8998d31e2b64c5978c25", 86918002), // MD5 by bluegr
	NANCY_BONUS_ENTRY_TESTING("nancy25", "1bd3132fb7ad8998d31e2b64c5978c25", 86918018), // MD5 by abogard from bug #17588
	NANCY_BONUS_ENTRY_TESTING_L("nancy25", "0a34b9d7c5a662ea94885f9b3f043c0e", 87138355, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17581
	NANCY_BONUS_ENTRY_UNSTABLE("nancy26", "a3ee96dab1e23c0ed0279cbf17826aca", 187384114), // MD5 by bluegr
	NANCY_BONUS_ENTRY_UNSTABLE_L("nancy26", "4fd6cdd367f9ed535bdf8cf349173bdf", 195021965, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17582
	NANCY_BONUS_ENTRY_UNSTABLE("nancy27", "3fad2155442ea49861fe00d4050a8a8e", 202097045), // MD5 by bluegr
	NANCY_BONUS_ENTRY_UNSTABLE_L("nancy27", "3fad2155442ea49861fe00d4050a8a8e", 194388816, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17583 - fan translation
	NANCY_BONUS_ENTRY_UNSTABLE("nancy28", "3fad2155442ea49861fe00d4050a8a8e", 182654641), // MD5 by bluegr
	NANCY_BONUS_ENTRY_UNSTABLE_L("nancy28", "3fad2155442ea49861fe00d4050a8a8e", 182654657, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17584 - fan translation
	NANCY_BONUS_ENTRY_UNSTABLE("nancy29", "6b90e2634f4c162a21996a2e1c57bc36", 220400655), // MD5 by bluegr
	NANCY_BONUS_ENTRY_UNSTABLE_L("nancy29", "6b90e2634f4c162a21996a2e1c57bc36", 220400749, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17585 - fan translation
	NANCY_BONUS_ENTRY_UNSTABLE("nancy30", "3bb107b4d494bcee2ec61066632757af", 198488111), // MD5 by bluegr
	NANCY_BONUS_ENTRY_UNSTABLE_L("nancy30", "d915d8f2832ca6e477e8d3394213285a", 203322745, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17586 - fan translation
	NANCY_BONUS_ENTRY_UNSTABLE("nancy31", "7bf7132f5a54bff1392759850202bf09", 276599945), // MD5 by bluegr
	NANCY_BONUS_ENTRY_UNSTABLE_L("nancy31", "733dd8328c451547005adde8e488990d", 280662510, Common::RU_RUS), // MD5 by BacchusEmperor from bug #17587 - fan translation
	{ // MD5 by bluegr. The game has no ciftree, only loose .cif files
		"nancy32", nullptr,
		AD_ENTRY1s("InventoryInit_SC.cif", "387280ac49ad84d0db85440e7bd54353", 6096),
		Common::EN_ANY,
		Common::kPlatformWindows,
		ADGF_UNSTABLE | ADGF_DROPPLATFORM,
		NANCY_BONUS_GUIOPTIONS
	},

	// Do not delete
	AD_TABLE_END_MARKER
};

} // End of namespace Nancy
