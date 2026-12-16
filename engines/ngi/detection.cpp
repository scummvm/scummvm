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

#include "base/plugins.h"

#include "engines/advancedDetector.h"
#include "common/file.h"

#include "ngi/detection.h"
#include "ngi/ngi.h"

static const DebugChannelDef debugFlagList[] = {
	{NGI::kDebugPathfinding, "path", "Pathfinding"},
	{NGI::kDebugDrawing, "drawing", "Drawing"},
	{NGI::kDebugLoading, "loading", "Scene loading"},
	{NGI::kDebugAnimation, "animation", "Animation"},
	{NGI::kDebugBehavior, "behavior", "Behavior"},
	{NGI::kDebugMemory, "memory", "Memory management"},
	{NGI::kDebugEvents, "events", "Event handling"},
	{NGI::kDebugInventory, "inventory", "Inventory"},
	{NGI::kDebugSceneLogic, "scenelogic", "Scene Logic"},
	{NGI::kDebugInteractions, "interactions", "Interactions"},
	{NGI::kDebugXML, "xml", "XML"},
	{NGI::kDebugBounds, "bounds", "Outlines of the objects, hit regions and z controller"},
	{NGI::kDebugInfo, "info", "Log the state of Dude (movement, phase, position) whenever it changes"},
	{NGI::kDebugFast, "fast", "Six times faster game, for test runs"},
	{NGI::kDebugSkipIntro, "skipIntro", "Starts without the initial tutorial (the Skip button of it is pressed at the start)"},
	{NGI::kDebugNoRandom, "noRandom", "Repeatable runs for tests: fixed random seed, fixed update steps, no cursor in the Windows games, --start-movie=freeze=N stops the updates"},
	{NGI::kDebugSplash, "splash", "Shows the start screen (logos, progress bar) with --boot-param too"},
	{NGI::kDebugFrameTimes, "frametimes", "Logs the time of every pass of the main loop and of its parts, HITCH lines and a summary"},
	{NGI::kDebugClock, "clock", "Logs the game time (CLOCK t MS) at the start of every pass: the headless tests time the log lines with it"},
	DEBUG_CHANNEL_END
};

static const PlainGameDescriptor ngiGames[] = {
	{"ngi", 		"Nikita Game Interface game"},
	{"twigger", "Twigger"},
	{"happy2", "Happy Birthday 2"}, // С днём рождения 2
	{"mdream",		"Magic Dream"},
	{"newrobinson", "New Robinson"}, // Новый Робинзон
	{"newbarmalei", "New Barmaley"}, // Новый Бармалей
	{"barmalei2000", "Barmaley Returns"}, // Бармалей возвращается
	{"halge", "Halge"}, // Hälge
	{"anigames", "Save the Leopard"}, // Спасти леопарда

	{"fullpipe", "Full Pipe"}, // Полная труба

	// qdEngine
	// "Pilot Brothers. The Other Side of the Earth", // Братья Пилоты. Обратная сторона Земли

	{"pilot7", "Pilot Brothers. The Olympiad"}, // Братья Пилоты. Олимпиада
	{"popovich", "The Three Bogatyrs: Alesha Popovich and Tugarin the Serpent"}, // 3 богатыря. Алеша Попович и Тугарин Змей
	{"lostpilots", "Pilot Brothers. The Mystery of Atlantic Herring"}, // Братья Пилоты. Загадка атлантической сельди
	{"dobrynya", "The Three Bogatyrs: Dobrynia Nikitich and the Serpent Gorynych"}, // 3 богатыря. Добрыня Никитич и Змей Горыныч
	{"vladimir", "Prince Vladimir"}, // Князь Владимир
	{"luntik", "Moonzy. Getting Ready for School"}, // Лунтик. Подготовка к школе
	{"luntik2", "Moonzy. Mathematics for Kids"}, // Лунтик. Математика для малышей
	{"luntik3", "Moonzy. Russian for Kids"}, // Лунтик. Русский язык для малышей
	{"luntik4", "Moonzy. English for Kids"}, // Лунтик. Английский язык для малышей
	{"38_parrots", "38 Parrots. Getting Ready for School"}, // 38 попугаев. Подготовка к школе
	{"luntik5", "Moonzy. Education Games for Kids"}, // Лунтик. Развивающие задания для малышей
	{"38_parrots2", "38 Parrots. Mathematics"}, // 38 попугаев. Математика
	{"fullkatya", "UmaNetto. Hullo There!"}, // UmaNetto. Полный превед!
	{"muromets", "The Three Bogatyrs: Ilya Muromets and the Nightingale-Robber"}, // 3 богатыря. Илья Муромец и Соловей-разбойник
	{"luntik6", "Moonzy Learns Letters"}, // Лунтик учит буквы
	{"luntik7", "Moonzy Learns Numbers"}, // Лунтик учит цифры

	// OGRE engine
	// "Ranetki", // Ранетки

	// LithTech engine by Monolith Inc.
	// "Ghosts from Bookland or A Book Adventure", // Привидения из Букленда или книжное приключение

	{"luntik8", "Moonzy Explores the World"}, // Лунтик познает мир
	{"luntik9", "Moonzy Learns to Draw"}, // Лунтик учится рисовать
	{"luntik10", "Moonzy Studies Rules"}, // Лунтик учит правила
	{"masterbook", "The Book Of Masters"}, // Книга мастеров
	{"38_parrots3", "38 Parrots. Starship Troopers"}, // 38 попугаев. Звездный десант
	{"luntik11", "Moonzy. Want to Know"}, // Лунтик. Хочу всё знать
	{"luntik12", "Moonzy. Training Memory and Attention"}, // Лунтик. Тренируем память и внимание
	{"luntik13", "Moonzy. Geography for Kids"}, // Лунтик. География для малышей
	{"winx2", "Winx Club 2. Stella's Date"}, // Winx Club. Свидание Стеллы
	{"masha01", "Masha and The Bear. Getting Ready for School"}, // Маша и медведь. Подготовка к школе
	{"trybog", "The Three Bogatyrs and the Shamakhan Queen"}, // 3 богатыря и Шамаханская царица
	{"winx4", "Winx Club 4. Bloom's Birthday"}, // Winx Club. День рождения Блум
	{"masha02", "Masha and The Bear. Education Activities for Kids"}, // Маша и медведь. Развивающие задания для малышей
	{"winx_pets", "Winx Club 6. Flora's Pets"}, // Winx Club. Флора и ее питомцы
	{"winx_turmoil", "Winx Club 7. Turmoil in the Virtuality"}, // Winx Club. Переполох в виртуальности
	{"winx_party", "Winx Club 8. The Party"}, // Winx Club. Вечеринка
	{"vasilisa", "Ivan Tsarevich and the Gray Wolf"}, // Иван Царевич и серый волк
	{"vasilisa2", "Ivan Tsarevich. Vasilisa's Wedding"}, // Иван Царевич. Свадьба Василисы
	{"barboskins_1", "Barboskiny. First Exposure"}, // Барбоскины. Первое знакомство
	{"masha03", "Masha and The Bear. Hide-and-seek"}, // Маша и медведь. Прятки
	{"barboskins_2", "Barboskiny. Burying the Truth"}, // Барбоскины. Заметая следы
	{"masha04", "Masha and The Bear. Let's Be Friends"}, // Маша и медведь. Давайте дружить
	{"phineasferb", "Phineas and Ferb. New Inventions"}, // Финес и Ферб. Новые изобретения
	{"masha05", "Masha and The Bear. Active Games"}, // Маша и Медведь. Активные игры
	{nullptr, nullptr}
};

namespace NGI {

// Games that can be detected but are not supported yet
#define NGI_GAME(id, file, md5, size, lang, version, line) { \
	{ id, nullptr, AD_ENTRY1s(file, md5, size), \
	  lang, Common::kPlatformWindows, ADGF_UNSUPPORTED | ADGF_DROPPLATFORM, GUIO1(GUIO_NOMIDI) }, \
	0, version, line \
}
// The same with a second file, for the variants that share the first one
#define NGI_GAME2(id, file, md5, size, file2, md52, size2, lang, version, line) { \
	{ id, nullptr, AD_ENTRY2s(file, md5, size, file2, md52, size2), \
	  lang, Common::kPlatformWindows, ADGF_UNSUPPORTED | ADGF_DROPPLATFORM, GUIO1(GUIO_NOMIDI) }, \
	0, version, line \
}

// The same with a second file and a game id
#define NGI_GAME2_GID(id, file, md5, size, file2, md52, size2, lang, gid, version, line) { \
	{ id, nullptr, AD_ENTRY2s(file, md5, size, file2, md52, size2), \
	  lang, Common::kPlatformWindows, ADGF_UNSTABLE | ADGF_DROPPLATFORM, GUIO1(GUIO_NOMIDI) }, \
	gid, version, line \
}

// The same with a game id, for the games that run (one file)
#define NGI_GAME_GID(id, file, md5, size, lang, gid, version, line) { \
	{ id, nullptr, AD_ENTRY1s(file, md5, size), \
	  lang, Common::kPlatformWindows, ADGF_UNSTABLE | ADGF_DROPPLATFORM, GUIO1(GUIO_NOMIDI) }, \
	gid, version, line \
}

static const NGIGameDescription gameDescriptions[] = {

	// Twigger. No .gam file; both languages are on one CD
	// 1996/10. Nikita
	NGI_GAME2("twigger", "TWIGGER.MV", "7acef9bb2634b38486d2acf6e665ff38", 884090,
			  "DIGR.EXE", "ca30696befcc6d7ebf6537cc0964267e", 4307456,
			  Common::RU_RUS, 199610, kLineClassic),
	NGI_GAME2("twigger", "TWIGGER.MV", "7acef9bb2634b38486d2acf6e665ff38", 884090,
			  "DIGE.EXE", "bb1fcedbf54e898bd7f31bc4fcb406f7", 4308480,
			  Common::EN_ANY, 199610, kLineClassic),

	// С днём рождения 2. Script driven, no .gam file; both languages are on one CD
	// 1997/01. Nikita
	NGI_GAME2("happy2", "CDDATA/DATAS/INTRO.MV", "1df7a8e743f9c183801e3de9e92971a0", 1143134,
			  "HAPPY2_R.EXE", "594cde7fbf2c3c7b12959a86c3e5f306", 245760,
			  Common::RU_RUS, 199701, kLineClassic),
	NGI_GAME2("happy2", "CDDATA/DATAS/INTRO.MV", "1df7a8e743f9c183801e3de9e92971a0", 1143134,
			  "HAPPY2_E.EXE", "b1177074d246a4a7b9fe42d18e48a8ef", 245760,
			  Common::EN_ANY, 199701, kLineClassic),

	// Magic Dream Russian version
	// Волшебный сон
	// 1997/05. Nikita
	{
		{
			"mdream",
			nullptr,
			AD_ENTRY1s("new.gam", "62ea12ab209b78fbd62ec3afd560489a", 53),
			Common::RU_RUS,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_MDREAM, 199705, kLineClassic
	},

	// Magic Dream Czech version
	// 1999/07. Nikita
	{
		{
			"mdream",
			nullptr,
			AD_ENTRY2s("new.gam", "3d79cd451a46d277dba58825c3ba1e79", 53,
						"mdream.exe", "52a4e27089f0c142695691a5b8f595b3", 423936),
			Common::CS_CZE,
			Common::kPlatformWindows,
			ADGF_UNSUPPORTED | ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_MDREAM, 199907, kLineClassic
	},

	// Magic Dream re-release, with the archives unpacked into directories
	// 2004/04. Nikita
	{
		{
			"mdream",
			"Rerelease",
			AD_ENTRY2s("new.gam", "3d79cd451a46d277dba58825c3ba1e79", 53,
						"ddrun.exe", "294d4d1ca68234c1c8de721f7b0725fe", 393216),
			Common::RU_RUS,
			Common::kPlatformWindows,
			ADGF_UNSUPPORTED | ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_MDREAM, 200404, kLineClassic
	},

	// New Robinson Czech version. Script driven, no .gam file
	// 1999/09. Nikita
	NGI_GAME2("newrobinson", "MAP.DAT", "6e733283de3e04756432567f1d0620d1", 276685,
			  "Roby.exe", "5d1149598a1c8f2970738597acd1a45a", 526336,
			  Common::CS_CZE, 199909, kLineClassic),

	// Новый Робинзон
	// 1999/11. Nikita
	NGI_GAME2("newrobinson", "MAP.DAT", "6e733283de3e04756432567f1d0620d1", 276685,
			  "Roby.exe", "cd1cc1c0a5cadb6ed7acb33572bfbd1a", 525312,
			  Common::RU_RUS, 199911, kLineClassic),

	// New Robinson Italian version, "L'Isola di Robinson"
	// 2000/07. Nikita
	NGI_GAME2("newrobinson", "MAP.DAT", "6e733283de3e04756432567f1d0620d1", 276685,
			  "Roby.exe", "7526167d04a22d28170fcbcbbb0111a6", 526336,
			  Common::IT_ITA, 200007, kLineClassic),

	// Новый Бармалей
	// 2000/08. Nikita
	NGI_GAME2("newbarmalei", "new.gam", "468ea0671b745c333958865efb949c77", 269,
			  "bar99.exe", "b7ce04a5ba36e5b59fc035adc3271657", 1064448,
			  Common::RU_RUS, 200008, kLineClassic),

	// Бармалей возвращается ("Barmalei-2000"), Polish demo
	// 2000/10. Nikita
	{
		{
			"barmalei2000",
			"Demo",
			AD_ENTRY1s("b2000.gam", "c18d646b86035a5f5be1e123b81e7fb4", 160),
			Common::PL_POL,
			Common::kPlatformWindows,
			ADGF_UNSUPPORTED | ADGF_DROPPLATFORM | ADGF_DEMO,
			GUIO1(GUIO_NOMIDI)
		},
		0, 200010, kLineClassic
	},

	// Бармалей возвращается
	// 2000/10. Nikita
	NGI_GAME2("barmalei2000", "b2000.gam", "4e0d838f34fced1dc7a3412ca77a8729", 430,
			  "dlg.st", "0a30405e540cce520e2ec9a3b54db3dd", 746,
			  Common::RU_RUS, 200010, kLineClassic),

	// Бармалей возвращается, Lithuanian version
	// 2000/10. Nikita
	NGI_GAME2("barmalei2000", "b2000.gam", "4e0d838f34fced1dc7a3412ca77a8729", 430,
			  "dlg.st", "975cf08235ff68ffa64da6f96603a7f6", 849,
			  Common::LT_LTU, 200010, kLineClassic),

	// New Barmaley Lithuanian version
	// 2001/03. Nikita
	NGI_GAME2("newbarmalei", "new.gam", "468ea0671b745c333958865efb949c77", 269,
			  "bar99.exe", "8513405df6bb60a0457a2163b02909d5", 1065472,
			  Common::LT_LTU, 200103, kLineClassic),

	// Hälge. The languages share Halge.gam, their texts tell them apart
	// 2001/10. Nikita
	NGI_GAME2("halge", "Halge.gam", "5acfb5909f8d5456c5d6c1a472166a9a", 403,
			  "text/center.hlp", "b75add06fc33f62612739ceba129c7ae", 855,
			  Common::SV_SWE, 200110, kLineClassic),
	NGI_GAME2("halge", "Halge.gam", "5acfb5909f8d5456c5d6c1a472166a9a", 403,
			  "text/center.hlp", "79253bf24a7cdbe7c510b0284f7c04f7", 1030,
			  Common::DE_DEU, 200110, kLineClassic),
	NGI_GAME2("halge", "Halge.gam", "5acfb5909f8d5456c5d6c1a472166a9a", 403,
			  "text/center.hlp", "293159e78b671f76a0d5fdebdf16ca9e", 897,
			  Common::DA_DNK, 200110, kLineClassic),
	NGI_GAME2("halge", "Halge.gam", "5acfb5909f8d5456c5d6c1a472166a9a", 403,
			  "text/center.hlp", "a273efe41b1827ca9cf8278304a5fff6", 876,
			  Common::FI_FIN, 200110, kLineClassic),
	NGI_GAME2("halge", "Halge.gam", "5acfb5909f8d5456c5d6c1a472166a9a", 403,
			  "text/center.hlp", "651b32e2c78caccf286ab9e067cbd3fa", 842,
			  Common::NB_NOR, 200110, kLineClassic),
	NGI_GAME2("halge", "Halge.gam", "5acfb5909f8d5456c5d6c1a472166a9a", 403,
			  "text/center.hlp", "25277af425f54c7b12c5bd9760b3a2d9", 927,
			  Common::EN_GRB, 200110, kLineClassic),

	// Спасти леопарда (WWF)
	// 2002/12. Nikita
	NGI_GAME("anigames", "AniGames/AniGames.gam", "3d700f03dc9139bd0f6043af2e758391", 424, Common::RU_RUS, 200212, kLineClassic),

	// Full Pipe Russian version, 1.1.12 (2003) and 1.1.15 Special Edition (2004)
	// Полная труба
	// 2003/11. Pipe Studio
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("fullpipe.gam", "34fa714ee44f1e60f4fe40caebfcf1d3", 251206,
					   "4620.sc2", "a1a8f3ed731b0dfea43beaa3016fdc71", 554),
			Common::RU_RUS,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe Russian version patched to 1.1.14 or 1.1.15 (2004)
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("fullpipe.gam", "fe01a22e735a4baf62de16c173baaee7", 251245,
					   "4620.sc2", "a1a8f3ed731b0dfea43beaa3016fdc71", 554),
			Common::RU_RUS,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe Russian version, 1.2.23 (2007)
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("fullpipe.gam", "34fa714ee44f1e60f4fe40caebfcf1d3", 257651,
					   "4620.sc2", "a1a8f3ed731b0dfea43beaa3016fdc71", 554),
			Common::RU_RUS,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe German version, 1.2.23 (2007)
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("fullpipe.gam", "34fa714ee44f1e60f4fe40caebfcf1d3", 257651,
					   "4620.sc2", "e4f24ffe4dc84cafc648b951e66c1fb3", 554),
			Common::DE_DEU,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe Estonian version, 1.1.15 (2004)
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("fullpipe.gam", "fe01a22e735a4baf62de16c173baaee7", 251245,
					   "4620.sc2", "571f6b4b68b02003e35bc12c1a1d3fe3", 466),
			Common::ET_EST,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe Lithuanian version, 1.1.9 (2003)
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("fullpipe.gam", "34fa714ee44f1e60f4fe40caebfcf1d3", 251206,
					   "4620.sc2", "599bb585a1863733d0010cb37d838d51", 510),
			Common::LT_LTU,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe English version, 1.2.23 (2007)
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("fullpipe.gam", "34fa714ee44f1e60f4fe40caebfcf1d3", 257651,
					   "4620.sc2", "bffea807345fece14089768fc141af83", 510),
			Common::EN_ANY,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe English Steam version, 1.2.x (2007)
	{
		{
			"fullpipe",
			"Steam",
			AD_ENTRY2s("fullpipe.gam", "34fa714ee44f1e60f4fe40caebfcf1d3", 257651,
					   "4620.sc2", "66ef399644434e88f3951acd882742b6", 510),
			Common::EN_ANY,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe Russian Demo version, 1.0 (2003)
	{
		{
			"fullpipe",
			"Demo",
			AD_ENTRY1s("fullpipe.gam", "34fa714ee44f1e60f4fe40caebfcf1d3", 251782),
			Common::RU_RUS,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM | ADGF_DEMO,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe Russian 1997 Demo version (0.0)
	// Contains General MIDI file
	{
		{
			"fullpipe",
			"Demo",
			AD_ENTRY1s("iv.gam", "1d055d0b532b406d97966fce6bf0d5ca", 44),
			Common::RU_RUS,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM | ADGF_DEMO,
			nullptr
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe German Demo version, 1.2.22 (2007)
	{
		{
			"fullpipe",
			"Demo",
			AD_ENTRY1s("fullpipe.gam", "34fa714ee44f1e60f4fe40caebfcf1d3", 246839),
			Common::DE_DEU,
			Common::kPlatformWindows,
			ADGF_DROPPLATFORM | ADGF_DEMO,
			GUIO1(GUIO_NOMIDI)
		},
		GID_FULLPIPE, 200311, kLineClassic
	},

	// Full Pipe Android version
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("com.absolutist.fullpipe.apk", "71f99c6d83f68169695aa30f055d2bab", 48598381,
					   "main.7.com.absolutist.fullpipepremium.obb", "e5570f4162cd1bbbe457eadc5875bcf2", 162825463),
			Common::UNK_LANG,
			Common::kPlatformAndroid,
			ADGF_NO_FLAGS,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_WIDESCREEN)
		},
		GID_FULLPIPE, 201509, kLineMobile
	},

	// Full Pipe Android version, 1.0.0 build 8
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("com.absolutist.fullpipe.apk", "2cbc931146cc64b3645d23496c53853d", 48568331,
					   "main.8.com.absolutist.fullpipepremium.obb", "bcf5076bd5c3f8c1cf3fc0516104d3fd", 162853071),
			Common::UNK_LANG,
			Common::kPlatformAndroid,
			ADGF_NO_FLAGS,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_WIDESCREEN)
		},
		GID_FULLPIPE, 201509, kLineMobile
	},

	// Full Pipe Android version, 1.0.3
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("com.absolutist.fullpipe.apk", "e70f5203387488c9b82a1c218a1f271a", 51048301,
					   "main.17.com.absolutist.fullpipepremium.obb", "fd31a13a0a3196dd6b676c7cc49976f8", 164850531),
			Common::UNK_LANG,
			Common::kPlatformAndroid,
			ADGF_UNSTABLE,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_WIDESCREEN)
		},
		GID_FULLPIPE, 201611, kLineMobile
	},

	// Full Pipe Android version, 1.0.4
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("com.absolutist.fullpipe.apk", "b0c9c959c86eeceb4e462e2acafeb673", 48670566,
					   "main.20.com.absolutist.fullpipe.obb", "37dd44dca6cbfba5f6ae516befa43b3f", 164850531),
			Common::UNK_LANG,
			Common::kPlatformAndroid,
			ADGF_NO_FLAGS,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_WIDESCREEN)
		},
		GID_FULLPIPE, 201611, kLineMobile
	},

	// Full Pipe Android version, 1.0.5
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("com.absolutist.fullpipe.apk", "f891ac374fc34f582e461f6eebd9ad4a", 49416908,
					   "main.33.com.absolutist.fullpipe.obb", "2ea5eb439c3fd9459e1f785bfab28e08", 165264090),
			Common::UNK_LANG,
			Common::kPlatformAndroid,
			ADGF_NO_FLAGS,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_WIDESCREEN)
		},
		GID_FULLPIPE, 201908, kLineMobile
	},

	// Full Pipe Android version, 1.0.11
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("com.absolutist.fullpipe.apk", "aa7ca15cda8eb20b798cc2ae17483529", 49458683,
					   "main.42.com.absolutist.fullpipe.obb", "8f1e95baf11b1f1e446db47f40b87255", 165445688),
			Common::UNK_LANG,
			Common::kPlatformAndroid,
			ADGF_NO_FLAGS,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_WIDESCREEN)
		},
		GID_FULLPIPE, 202104, kLineMobile
	},

	// Full Pipe iOS version, 1.5: the Mach-O binary and data/ of the unpacked .app
	{
		{
			"fullpipe",
			nullptr,
			AD_ENTRY2s("FullPipe", "b6ee9208cf7d3b30e1374c79e1efa9a8", 3039408,
					   "data/FullPipe.xml", "e1c1cf8b31128276bb8758e0044d46ee", 5321),
			Common::UNK_LANG,
			Common::kPlatformIOS,
			ADGF_NO_FLAGS,
			GUIO2(GUIO_NOMIDI, GAMEOPTION_WIDESCREEN)
		},
		GID_FULLPIPE, 201503, kLineMobile
	},

	// Братья Пилоты. Обратная сторона Земли
	// 2004/06. Pipe Studio
	// qdengine:pilots3

	// Братья Пилоты. Олимпиада
	// 2004/08. Pipe Studio
	NGI_GAME2_GID("pilot7", "pilot7.gam", "b57cdb0f4aa94167af58b0cadedd558d", 28778,
			  "0302.nl", "179c8729b86db5cc96a4fb485106accf", 6511417,
			  Common::RU_RUS, GID_PILOT7, 200408, kLineClassic),

	// Estonian
	NGI_GAME2_GID("pilot7", "pilot7.gam", "b57cdb0f4aa94167af58b0cadedd558d", 28778,
			  "0302.nl", "a59fb20eb7fc5c29f15ec34817b31bc3", 6521369,
			  Common::ET_EST, GID_PILOT7, 200408, kLineClassic),

	// 3 богатыря. Алеша Попович и Тугарин Змей
	// 2005/02. Pipe Studio
	NGI_GAME_GID("popovich", "popovich.xml", "5332882d385ee6287f0071f3ec712616", 671344,
				 Common::RU_RUS, GID_POPOVICH, 200502, kLineClassic),

	// Братья Пилоты. Загадка атлантической сельди
	// 2006/01. Pipe Studio
	NGI_GAME_GID("lostpilots", "repocmn.xml", "b96bf30ab7b1ba8f532537afd81bc937", 152650,
				 Common::RU_RUS, GID_LOSTPILOTS, 200601, kLineClassic),

	// Братья Пилоты. Загадка атлантической сельди, demo (from a 2006 cover disc, its own build month is not known)
	// 2006/01. Pipe Studio
	{
		{
			"lostpilots",
			"Demo",
			AD_ENTRY1s("repocmn.xml", "4fa95bbaa991777ee8823c9098cafe99", 152636),
			Common::RU_RUS,
			Common::kPlatformWindows,
			ADGF_UNSUPPORTED | ADGF_DROPPLATFORM | ADGF_DEMO,
			GUIO1(GUIO_NOMIDI)
		},
		0, 200601, kLineClassic
	},

	// 3 богатыря. Добрыня Никитич и Змей Горыныч
	// 2006/03. Pipe Studio
	NGI_GAME_GID("dobrynya", "dobrynya.xml", "b5882843c598e35a2f118b0654127694", 677215,
				 Common::RU_RUS, GID_DOBRYNYA, 200603, kLineClassic),

	// the patch 1.01 of dobrynya.exe (04/2006)
	NGI_GAME2_GID("dobrynya", "dobrynya.xml", "b5882843c598e35a2f118b0654127694", 677215,
				  "dobrynya.exe", "7a0b8a6326547d12dd6810340974128d", 610304,
				  Common::RU_RUS, GID_DOBRYNYA, 200604, kLineClassic),

	// Князь Владимир
	// 2006/05. Pipe Studio
	NGI_GAME_GID("vladimir", "repocmn.xml", "7f1fba104a3df14994176bec2d5890cc", 254010,
				 Common::RU_RUS, GID_VLADIMIR, 200605, kLineClassic),

	// Лунтик. Подготовка к школе
	// 2006/11. Pipe Studio
	NGI_GAME_GID("luntik", "luntik.xml", "61305658f65e0836982ed28bf7619ece", 37621,
				 Common::RU_RUS, GID_LUNTIK, 200611, kLineClassic),

	// Лунтик. Математика для малышей
	// 2007/03. Pipe Studio
	NGI_GAME("luntik2", "luntik2.xml", "f2beaab5a9a7cf1325e6fe3e64f1c7da", 36931, Common::RU_RUS, 200703, kLineClassic),

	// Лунтик. Русский язык для малышей
	// 2007/06. Pipe Studio
	NGI_GAME("luntik3", "luntik3.xml", "b9fdf9796260df1a2ee0cb3fcc429154", 22939, Common::RU_RUS, 200706, kLineClassic),

	// Лунтик. Английский язык для малышей
	// 2007/09. Pipe Studio
	NGI_GAME("luntik4", "luntik4.xml", "4dbc65e16559f8892569bf1b100b8f00", 20720, Common::RU_RUS, 200709, kLineClassic),

	// 38 попугаев. Подготовка к школе
	// 2007/09. Pipe Studio
	NGI_GAME("38_parrots", "38_Parrots.xml", "ee130e3cba267e6ad143f65611bde79b", 21823, Common::RU_RUS, 200709, kLineClassic),

	// Лунтик. Развивающие задания для малышей
	// 2007/10. Pipe Studio
	NGI_GAME("luntik5", "luntik5.xml", "4dbc65e16559f8892569bf1b100b8f00", 25925, Common::RU_RUS, 200710, kLineClassic),

	// 38 попугаев. Математика
	// 2007/11. Pipe Studio
	NGI_GAME("38_parrots2", "38_Parrots.xml", "73a7b8b7dca674a0b79e1479215f1764", 60990, Common::RU_RUS, 200711, kLineClassic),

	// UmaNetto. Полный превед!
	// 2007/12. Pipe Studio
	NGI_GAME("fullkatya", "fullkatya.xml", "8fdb7971e8f892add6feae1ca5c910c4", 213895, Common::RU_RUS, 200712, kLineClassic),

	// 3 богатыря. Илья Муромец и Соловей-разбойник
	// 2007/12. Pipe Studio
	NGI_GAME("muromets", "muromets.xml", "3a75aad00c1f965abe25de17e01b283e", 469567, Common::RU_RUS, 200712, kLineClassic),

	// Лунтик учит буквы
	// 2008/08. Pipe Studio
	NGI_GAME("luntik6", "luntik6.xml", "038b51770eb6aee0c417476959238bed", 20079, Common::RU_RUS, 200808, kLineClassic),

	// Лунтик учит цифры
	// 2008/10. Pipe Studio
	NGI_GAME("luntik7", "luntik7.xml", "fc8d7f843a3f2fa2e0f49f9009649e58", 26716, Common::RU_RUS, 200810, kLineClassic),

	// Лунтик познает мир
	// 2009/01. Pipe Studio
	NGI_GAME("luntik8", "luntik8.xml", "7e77709192207e915e3b5a1826de0d23", 50568, Common::RU_RUS, 200901, kLineClassic),

	// Лунтик учится рисовать
	// 2009/04. Pipe Studio
	NGI_GAME("luntik9", "luntik9.xml", "2b52e5cacdcd66007ff9f28602f00950", 27627, Common::RU_RUS, 200904, kLineClassic),

	// Лунтик учит правила
	// 2009/08. Pipe Studio
	NGI_GAME("luntik10", "luntik10.xml", "7e77709192207e915e3b5a1826de0d23", 56305, Common::RU_RUS, 200908, kLineClassic),

	// Книга мастеров
	// 2009/10. Pipe Studio
	NGI_GAME("masterbook", "masterbook.xml", "73042d27b24b4768f2fe7a020e01fb0d", 411695, Common::RU_RUS, 200910, kLineD3D9),

	// 38 попугаев. Звездный десант
	// 2009/11. Pipe Studio
	NGI_GAME("38_parrots3", "38_Parrots.xml", "e0d6f0d4ab1f16d33da7668d8d82c259", 29018, Common::RU_RUS, 200911, kLineClassic),

	// Лунтик. Хочу всё знать
	// 2010/02. Pipe Studio
	NGI_GAME("luntik11", "luntik11.xml", "8c149be85b298cec2fa8764cb3fca2d1", 45251, Common::RU_RUS, 201002, kLineClassic),

	// Лунтик. Тренируем память и внимание
	// 2010/04. Pipe Studio
	NGI_GAME("luntik12", "luntik12.xml", "bddf99162a128f6451a6a39ded40ba31", 21592, Common::RU_RUS, 201004, kLineClassic),

	// Лунтик. География для малышей
	// 2010/08. Pipe Studio
	NGI_GAME("luntik13", "luntik13.xml", "872bf17d823de7c404a6f223949658fd", 22770, Common::RU_RUS, 201008, kLineClassic),

	// Winx Club. Свидание Стеллы
	// 2010/11. Pipe Studio
	NGI_GAME("winx2", "winx_y.xml", "bb6557f4e51a241d2c416b7ceb4949fa", 3906, Common::RU_RUS, 201011, kLineD3D9),

	// Маша и медведь. Подготовка к школе
	// 2010/12. Pipe Studio
	NGI_GAME("masha01", "masha01.xml", "9dd487e3e16563dc02d13161d9edd23d", 1750, Common::RU_RUS, 201012, kLineD3D9),

	// 3 богатыря и Шамаханская царица
	// 2010/12. Pipe Studio
	NGI_GAME("trybog", "trybog.xml", "73cb410eff1dea5443f38d6c54380737", 596601, Common::RU_RUS, 201012, kLineClassic),

	// Winx Club. День рождения Блум
	// 2011/03. Pipe Studio
	NGI_GAME("winx4", "winx_y.xml", "fb7b5031b41527c1579fc53a43c73e18", 1840, Common::RU_RUS, 201103, kLineD3D9),

	// Маша и медведь. Развивающие задания для малышей
	// 2011/04. Pipe Studio
	NGI_GAME("masha02", "masha02.xml", "17e9704bf2172ec58b787476bac9ca0b", 1904, Common::RU_RUS, 201104, kLineD3D9),

	// Winx Club. Флора и ее питомцы
	// 2011/08. Pipe Studio
	// StarForce
	NGI_GAME("winx_pets", "winx_pets.xml", "0c4a78496e23fcc9a895a6c5f8199de9", 1956, Common::RU_RUS, 201108, kLineD3D9),

	// Winx Club. Переполох в виртуальности
	// 2011/10. Pipe Studio
	// StarForce
	NGI_GAME("winx_turmoil", "winx_stir.xml", "58f77d3a6660856c8f537f51fcdb768f", 1848, Common::RU_RUS, 201110, kLineD3D9),

	// Winx Club. Вечеринка
	// 2011/10. Pipe Studio
	// StarForce
	NGI_GAME("winx_party", "winx_party.xml", "3485fc576b70ef4b6376e49ad6667f58", 2005, Common::RU_RUS, 201110, kLineD3D9),

	// Иван Царевич и серый волк
	// 2011/12. Pipe Studio
	NGI_GAME("vasilisa", "vasilisa.xml", "807d177374b6358fb2e733efb3aa75a2", 371172, Common::RU_RUS, 201112, kLineClassic),

	// Иван Царевич. Свадьба Василисы
	// 2011/12. Pipe Studio
	NGI_GAME("vasilisa2", "vasilisa2.xml", "0e4b8c19d2acc9a22afc63dd97ae09ee", 3331, Common::RU_RUS, 201112, kLineD3D9),

	// Барбоскины. Первое знакомство
	// 2012/05. Pipe Studio
	NGI_GAME("barboskins_1", "Barboskins_1.xml", "420da50fb4475866fd3c8378e95aa67d", 3400, Common::RU_RUS, 201205, kLineD3D9),

	// Маша и медведь. Прятки
	// 2012/08. Pipe Studio
	NGI_GAME("masha03", "masha03.xml", "45b8e2ee8eef49db213f3ab8ed3bb538", 3426, Common::RU_RUS, 201208, kLineD3D9),

	// Барбоскины. Заметая следы
	// 2012/10. Pipe Studio
	NGI_GAME("barboskins_2", "Barboskins_2.xml", "072c81f942af81205f06a37f0370c90e", 2735, Common::RU_RUS, 201210, kLineD3D9),

	// Маша и медведь. Давайте дружить
	// 2012/12. Pipe Studio
	NGI_GAME("masha04", "masha04.xml", "8f58d1a33a063e0f584185c0510a4779", 3047, Common::RU_RUS, 201212, kLineD3D9),

	// Финес и Ферб. Новые изобретения
	// 2012/12. Pipe Studio
	NGI_GAME("phineasferb", "PhineasFerb.xml", "9304217fa52b48ca10f42f122205a34e", 2843, Common::RU_RUS, 201212, kLineD3D9),

	// Маша и Медведь. Активные игры
	// 2013/04. Pipe Studio
	NGI_GAME("masha05", "masha05.xml", "466b523adc36e0476f744b98e58b8eca", 1921, Common::RU_RUS, 201304, kLineD3D9),

	{ AD_TABLE_END_MARKER, 0, 0, kLineClassic }
};

#undef NGI_GAME
#undef NGI_GAME2

} // End of namespace NGI

class NGIMetaEngineDetection : public AdvancedMetaEngineDetection<NGI::NGIGameDescription> {
public:
	NGIMetaEngineDetection() : AdvancedMetaEngineDetection(NGI::gameDescriptions, ngiGames) {
		// some entries name a file in a subdirectory
		_flags = kADFlagMatchFullPaths;
	}

	const char *getName() const override {
		return "ngi";
	}

	const char *getEngineName() const override {
		return "Nikita Game Interface";
	}

	const char *getOriginalCopyright() const override {
		return "Full Pipe (C) Pipe Studio";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}

	DetectedGame toDetectedGame(const ADDetectedGame &adGame, ADDetectedGameExtraInfo *extraInfo) const override {
		DetectedGame game = AdvancedMetaEngineDetection::toDetectedGame(adGame, extraInfo);

		// The data of the mobile Full Pipe has the resources of three languages (data/res_en, res_de, res_ru):
		// the Game Options list them and the choice goes to the language key (NGIEngine::getResourceLocale)
		const NGI::NGIGameDescription *description = reinterpret_cast<const NGI::NGIGameDescription *>(adGame.desc);
		if (description->gameId == NGI::GID_FULLPIPE && description->engineLine == NGI::kLineMobile) {
			game.appendGUIOptions(Common::getGameGUIOptionsDescriptionLanguage(Common::EN_ANY));
			game.appendGUIOptions(Common::getGameGUIOptionsDescriptionLanguage(Common::DE_DEU));
			game.appendGUIOptions(Common::getGameGUIOptionsDescriptionLanguage(Common::RU_RUS));
		}

		return game;
	}
};

REGISTER_PLUGIN_STATIC(NGI_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, NGIMetaEngineDetection);
