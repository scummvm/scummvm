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

#include "mm/mm2/data/messages.h"

namespace MM {
namespace MM2 {
namespace Data {

const char kEscapePrompt[] = "('ESC' to go back)";

const char kContinuePrompt[] = "('Space' to continue)";

const char kSearchPrompt[] = "Search...";

const char *const kTrainingGreetings[5][4] = {
	{
		"A page rolls rusty armor in a barrel",
		"of sand in order to clean it as burly",
		"squires practice fighting with wooden",
		"sticks.  Care to train (y/n)?",
	},
	{
		"Banners flutter loudly in the damp sea",
		"air while knights and gladiators test",
		"their fighting skills.  A muscular man",
		"offers training.  Join (y/n)?",
	},
	{
		"The sound of clashing swords",
		"permeates the chilly air.  A burly",
		"warrior asks if you would care to",
		"enlist for training (y/n?",
	},
	{
		"Covered in sweat from the heat and a",
		"tough workout, Phrand, the master",
		"trainer approaches and asks, \"Do you",
		"desire some rigorous training (y/n?\"",
	},
	{
		"As youths struggle and train in the",
		"distance, a man garbed in a loose",
		"robe tied with a swordbelt fluidly",
		"walks to you.  \"Care to train (y/n?\"",
	},
};

const char *const kChestNames[5][8] = {
	{
		" Wooden Crate ",
		" Tin Lockbox ",
		" Steel Safe ",
		" Copper Safe ",
		" Bronze Safe ",
		" Steel Safe ",
		" Gold Safe ",
		" Stasis Safe ",
	},
	{
		" Hidden Cache ",
		" Wicker Chest ",
		" Rusty Trunk ",
		" Copper Box ",
		" Bronze Box ",
		" Steel Box ",
		" Gold Box ",
		" Doomsday Box ",
	},
	{
		" Rotting Box ",
		" Rusty Chest ",
		" Stone Chest ",
		" Copper Chest ",
		" Bronze Chest ",
		" Steel Chest ",
		" Gold Chest ",
		" Statis Box ",
	},
	{
		" Wooden Chest ",
		" Rusty Chest ",
		" Copper Chest ",
		" Bronze Chest ",
		" Silver Chest ",
		" Gold Chest ",
		" Platinum Box ",
		" Doomsday Box ",
	},
	{
		" Ceramic Case ",
		" Lacquer Box ",
		" Jewelled Box ",
		" Copper Trunk ",
		" Bronze Trunk ",
		" Silver Trunk ",
		" Gold Trunk ",
		" Statis Box ",
	},
};

const char *const kTrapMessages[5][4][2] = {
	{
		{ "White-hot arcs of electricity explode", "from the trap!" },
		{ "Flames leap from the trap, scorching", "the party!" },
		{ "Noxious gas asphyxiates the party!", "" },
		{ "A barrage of spikes rips through the", "party!" },
	},
	{
		{ "A ball of lightning engulfs the party!", "" },
		{ "A fireball engulfs the party!", "" },
		{ "Toxic gas issues from tiny vents", "" },
		{ "A barrage of molten metal explodes!", "" },
	},
	{
		{ "A rushing torrent of pure energy tears", "through the party!" },
		{ "A roaring inferno engulfs the party!", "" },
		{ "A cloud of noxious gas boils out of a", "hidden grill!" },
		{ "The trap sends razor-sharp metal", "slivers into the party!" },
	},
	{
		{ "Forks of lightning leap from the", "trap into the party!" },
		{ "A ball of flame roasts the party!", "" },
		{ "A dark cloud of choking gas issues", "from the trap!" },
		{ "Deadly quarrels burst from the trap", "and slam into the party!" },
	},
	{
		{ "A generator within the trap unleashes", "a barrage of energy bolts!" },
		{ "Flame erupts from the trap broiling", "the party!" },
		{ "A haze of volatile gas settles on the", "party!" },
		{ "Iron quarrels hurtle from the trap", "and cut the party down!" },
	},
};

const char *const kInnGreetings[5][4] = {
	{
		"A jolly old innkeeper waves his quill",
		"in the air as he asks, \"Will you sign",
		"the registry (y/n)?\"",
		""
	},
	{
		"The well-groomed whiskers of the old",
		"concierge twitch as he proclaims, \"We",
		"have the finest suites.  Sign",
		"in (y/n)?\""
	},
	{
		"Ordigon, the elderly innkeeper, rubs",
		"his bushy white mustache and says,",
		"\"We have cozy, warm beds.  Sign-in",
		"(y/n)?\""
	},
	{
		"The aging host of the sleezy inn",
		"leers at you from behind his desk and",
		"asks, \"I suppose your party only wants",
		"one room.  Stay (y/n)?\""
	},
	{
		"The proprietor blows a pile of dust",
		"off the register and asks eagerly,",
		"\"Can I sign you in (y/n)?\"",
		""
	}
};

const char *const kQuestGreetings[2][4] = {
	{
		"The huge chamber is overstocked with",
		"many unusual items.  Lord Hoardall",
		"begs your party for a favor.  Will",
		"you gather more items for him (y/n)?"
	},
	{
		"Heads of monstrous beasts adorn the",
		"walls in this room.  Will you gather",
		"more trophies for Lord Slayer (y/n)?",
		""
	}
};

const char *const kFinalQuests[2][4] = {
	{
		"  Your party must bring me the three",
		"  hidden swords of chivalry: Valor,",
		"   Honor, and Nobility.  Good luck!",
		""
	},
	{
		"Your party must defeat the three royal",
		"envoys of evil that wreak havoc to the",
		" north.  One flies, one slithers, and",
		"      one crawls.  Good luck!"
	}
};

const char *const kQuestFarewells[2][2] = {
	{
		" and return it to me.  I wish you",
		"       luck, fair travelers!"
	},
	{
		" and destroy it.  I wish you luck,",
		"          fair travelers!"
	}
};

const char *const kQuestDifficultyPrompt[3] = {
	"At what level of",
	"difficulty do you",
	"wish to aid Lord"
};

const char *const kQuestRanks[4] = {
	"A) Page's Quest",
	"B) Squire's Quest",
	"C) Knight's Quest",
	"D) Lord's Quest"
};

const char *const kQuestReminder[2] = {
	"Your party has already been quested",
	" to seek out the "
};

const char *const kQuestReward[4] = {
	"Congratulations!  You have completed",
	"my quest for the ",
	"All who are worthy have increased",
	"    their experience by "
};

const char *const kDetoxGreeting[4] = {
	"The surgically garbed Cerebral",
	"Detoxification Specialist will cleanse",
	"a party member of all secondary skills",
	"for 100 gold.  Pay (y/n)?"
};

} // namespace Data
} // namespace MM2
} // namespace MM
