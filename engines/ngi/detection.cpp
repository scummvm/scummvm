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
#include "ngi/detection_tables.h"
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
