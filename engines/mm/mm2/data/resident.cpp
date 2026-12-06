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

#include "common/array.h"
#include "common/endian.h"
#include "common/str.h"
#include "mm/mm2/data/resident.h"

namespace MM {
namespace MM2 {
namespace Data {

namespace {

class ResidentWriter {
	struct Text {
		Common::String text;
		uint16 offset;
	};
	struct Pointer {
		uint16 offset;
		Common::String text;
		uint index;
	};

	byte *_resident;
	uint _size;
	uint _position = 0;
	bool _valid = true;
	Common::Array<Text> _texts;
	Common::Array<Pointer> _pointers;

	void put(byte value) {
		if (_position < _size)
			_resident[_position] = value;
		else
			_valid = false;
		++_position;
	}

public:
	ResidentWriter(byte *resident, uint size) : _resident(resident), _size(size) {}

	void seek(uint16 offset) {
		_position = offset;
	}

	void bytes(std::initializer_list<byte> values) {
		for (byte value : values)
			put(value);
	}

	void word(uint16 value) {
		put(value & 0xff);
		put(value >> 8);
	}

	void text(const char *value) {
		Text t = { value, uint16(_position) };
		_texts.push_back(t);
		for (const char *c = value; *c; ++c)
			put(byte(*c));
		put(0);
	}

	void pointer(const char *value, uint index = 0) {
		Pointer p = { uint16(_position), value, index };
		_pointers.push_back(p);
		word(0);
	}

	bool finish() {
		for (const Pointer &p : _pointers) {
			uint found = 0;
			bool resolved = false;
			for (const Text &t : _texts) {
				if (t.text == p.text && found++ == p.index) {
					WRITE_LE_UINT16(_resident + p.offset, t.offset);
					resolved = true;
					break;
				}
			}
			if (!resolved)
				return false;
		}
		return _valid;
	}
};

typedef void (*ResidentSetupProc)(ResidentWriter &w);

struct ResidentSetup {
	const char *name;
	ResidentSetupProc proc;
};

static void setupAnimation(ResidentWriter &w) {
	w.seek(0x50f8);
	w.bytes({0, 64, 0, 32, 0, 255, 255, 253});
}

static void setupAttributeThresholds(ResidentWriter &w) {
	w.seek(0x4d84);
	w.bytes({4, 6, 9, 13, 15, 17, 19, 22, 26, 30, 45, 60, 75, 90, 105, 120});
	w.bytes({135, 150, 175, 200, 225, 250, 255});
}

static void setupBrain(ResidentWriter &w) {
	w.seek(0x3f9a);
	w.text("Who will be cleansed (1- )? ");
	w.text("The surgically garbed Cerebral");
	w.text("Detoxification Specialist will cleanse");
	w.text("a party member of all secondary skills");
	w.text("for 100 gold.  Pay (y/n)?");
	w.text("A scale!  Who will step on (1- )?");
	w.text("Sorry, but you must have a ticket to");
	w.text("compete in these games.");
	w.text("The games master accepts your ticket.");
	w.text(" Let the battle begin!");
	w.text("Winner, you receive ");
	w.text(" gold");
	w.bytes({0});
	w.pointer("Who will be cleansed (1- )? ");
	w.pointer("The surgically garbed Cerebral");
	w.pointer("Detoxification Specialist will cleanse");
	w.pointer("a party member of all secondary skills");
	w.pointer("for 100 gold.  Pay (y/n)?");
	w.pointer("A scale!  Who will step on (1- )?");
	w.bytes({0, 2, 0, 0, 1, 0, 200, 0, 0, 0, 220, 5, 0, 0, 244, 1});
	w.bytes({0, 0, 208, 7, 0, 0, 136, 19, 0, 0, 184, 11, 0, 0, 88, 27});
	w.bytes({0, 0, 152, 58, 0, 0, 16, 39, 0, 0, 32, 78, 0, 0, 80, 195});
	w.bytes({0, 0, 48, 117, 0, 0, 5, 5, 5, 5, 5, 5, 6, 6, 6, 6});
	w.bytes({6, 6, 1, 2, 4, 8, 16, 32, 32, 64, 1, 2, 4, 8});
	w.text("Magic ------- ");
	w.text("Energy ------ ");
	w.text("Fire -------- ");
	w.text("Sleep ------- ");
	w.text("Electricity - ");
	w.text("Poison ------ ");
	w.text("Cold -------- ");
	w.text("Acid -------- ");
	w.text("Sorry, you must have 100 gold.");
	w.text("Their secondary skills are gone.");
	w.bytes({10, 0, 50, 0, 100, 0, 232, 3, 208, 7, 184, 11, 200, 0, 100, 0});
	w.bytes({232, 3});
}

static void setupCaves(ResidentWriter &w) {
	w.seek(0x3a36);
	w.text("The huge chamber is overstocked with");
	w.text("many unusual items.  Lord Hoardall");
	w.text("begs your party for a favor.  Will");
	w.text("you gather more items for him (y/n)?");
	w.text("Heads of monstrous beasts adorn the");
	w.text("walls in this room.  Will you gather");
	w.text("more trophies for Lord Slayer (y/n)?");
	w.bytes({0});
	w.text("  Your party must bring me the three");
	w.text("  hidden swords of chivalry: Valor,");
	w.text("   Honor, and Nobility.  Good luck!");
	w.bytes({0});
	w.text("Your party must defeat the three royal");
	w.text("envoys of evil that wreak havoc to the");
	w.text(" north.  One flies, one slithers, and");
	w.text("      one crawls.  Good luck!");
	w.text(" and return it to me.  I wish you");
	w.text("       luck, fair travelers!");
	w.text(" and destroy it.  I wish you luck,");
	w.text("          fair travelers!");
	w.text("At what level of");
	w.text("difficulty do you");
	w.text("wish to aid Lord");
	w.text("A) Page's Quest");
	w.text("B) Squire's Quest");
	w.text("C) Knight's Quest");
	w.text("D) Lord's Quest");
	w.text("Your party has already been quested");
	w.text(" to seek out the ");
	w.text("Congratulations!  You have completed");
	w.text("my quest for the ");
	w.text("All who are worthy have increased");
	w.text("    their experience by ");
	w.bytes({0});
	w.pointer("The huge chamber is overstocked with");
	w.pointer("many unusual items.  Lord Hoardall");
	w.pointer("begs your party for a favor.  Will");
	w.pointer("you gather more items for him (y/n)?");
	w.pointer("Heads of monstrous beasts adorn the");
	w.pointer("walls in this room.  Will you gather");
	w.pointer("more trophies for Lord Slayer (y/n)?");
	w.bytes({52, 59});
	w.pointer("  Your party must bring me the three");
	w.pointer("  hidden swords of chivalry: Valor,");
	w.pointer("   Honor, and Nobility.  Good luck!");
	w.bytes({162, 59});
	w.pointer("Your party must defeat the three royal");
	w.pointer("envoys of evil that wreak havoc to the");
	w.pointer(" north.  One flies, one slithers, and");
	w.pointer("      one crawls.  Good luck!");
	w.pointer(" and return it to me.  I wish you");
	w.pointer("       luck, fair travelers!");
	w.pointer(" and destroy it.  I wish you luck,");
	w.pointer("          fair travelers!");
	w.pointer("At what level of");
	w.pointer("difficulty do you");
	w.pointer("wish to aid Lord");
	w.pointer("A) Page's Quest");
	w.pointer("B) Squire's Quest");
	w.pointer("C) Knight's Quest");
	w.pointer("D) Lord's Quest");
	w.pointer("Your party has already been quested");
	w.pointer(" to seek out the ");
	w.bytes({1, 66, 92, 115, 127, 155, 25, 79, 98, 118, 135, 157, 54, 85, 105, 125});
	w.bytes({150, 159, 56, 24, 13, 6, 3, 8, 2, 1, 66, 29, 6, 7, 7, 15});
	w.bytes({2, 1, 37, 12, 7, 10, 2, 5, 1, 1, 48, 64, 48, 0, 31, 79});
	w.bytes({143, 0, 48, 64, 80, 96, 112, 128, 144, 160, 176, 192, 208, 7, 0, 0});
	w.bytes({160, 15, 0, 0, 136, 19, 0, 0, 88, 27, 0, 0, 16, 39, 0, 0});
	w.bytes({152, 58, 0, 0, 168, 97, 0, 0, 80, 195, 0, 0, 160, 134, 1, 0});
	w.bytes({144, 208, 3, 0, 0, 0, 0, 0});
	w.pointer("Congratulations!  You have completed");
	w.pointer("my quest for the ");
	w.pointer("All who are worthy have increased");
	w.pointer("    their experience by ");
	w.text("The quest I have decided upon for your");
	w.text(" party, is to seek the ");
	w.text("You have done everyone a great service");
	w.text("and you shall be rewarded. ");
	w.text("  experience points!");
	w.text("three beasts.");
	w.text("three swords.");
	w.text("Begone until you have completed");
	w.text("your quest!");
	w.text("monsters.dat");
	w.text("Hoardall (A-D)?");
	w.text("Slayer (A-D)?");
	w.text("Then begone, knave!");
}

static void setupCharacterClasses(ResidentWriter &w) {
	w.seek(0x482b);
	w.bytes({32, 32, 32, 32, 32, 32, 32, 32, 32, 40, 40, 40, 40, 40, 32, 32});
	w.bytes({32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32, 32});
	w.bytes({72, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16});
	w.bytes({132, 132, 132, 132, 132, 132, 132, 132, 132, 132, 16, 16, 16, 16, 16, 16});
	w.bytes({16, 129, 129, 129, 129, 129, 129, 1, 1, 1, 1, 1, 1, 1, 1, 1});
	w.bytes({1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 16, 16, 16, 16, 16});
	w.bytes({16, 130, 130, 130, 130, 130, 130, 2, 2, 2, 2, 2, 2, 2, 2, 2});
	w.bytes({2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 16, 16, 16, 16, 32});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0});
}

static void setupColorsEga(ResidentWriter &w) {
	w.seek(0x033e);
	w.bytes({4, 10, 2, 9, 1, 11, 8, 14, 15});
}

static void setupCombatTables(ResidentWriter &w) {
	w.seek(0x0c34);
	w.text(" which (A - x)?");
	w.seek(0x0fc4);
	w.bytes({0, 1, 2, 5});
	w.seek(0x1010);
	w.pointer(" which (A - x)?");
	w.bytes({1, 1, 1, 3, 4, 2, 2, 1, 4, 4, 5, 7, 10, 5, 5, 4});
	w.seek(0x1036);
	w.bytes({3, 9, 24, 255, 40, 45, 50, 55, 60, 65, 70, 75, 80, 90, 100, 120});
	w.bytes({150, 250, 100, 200, 20, 30, 40, 50, 60, 70, 80, 90, 95, 96, 97, 98});
	w.bytes({99, 110, 100, 100});
	w.seek(0x10ea);
	w.bytes({25, 40, 50, 55, 70, 75, 100, 0, 5, 60, 200, 0, 0, 24, 53, 65});
	w.bytes({65, 13, 19, 26, 91, 6, 13, 19, 114, 3, 10, 12, 126, 8, 23, 28});
	w.bytes({154, 2, 4, 5, 159, 22, 34, 48});
	w.seek(0x4db8);
	w.bytes({1, 0, 10, 0, 100, 0, 232, 3, 0, 10, 20, 35, 50, 75, 90, 100});
	w.bytes({69, 110, 99, 111, 117, 110, 116, 101});
}

static void setupEventFacingMasks(ResidentWriter &w) {
	w.seek(0x16d2);
	w.bytes({16, 0, 32, 0, 64, 0, 128, 0});
}

static void setupInitialState(ResidentWriter &w) {
	w.seek(0x0392);
	w.bytes({255, 255, 255});
	w.seek(0x0399);
	w.bytes({255});
	w.seek(0x039b);
	w.bytes({1, 7, 2});
	w.seek(0x03a0);
	w.bytes({255, 255});
	w.seek(0x03cf);
	w.bytes({78});
	w.seek(0x042a);
	w.bytes({255, 255, 255, 255, 1});
	w.seek(0x04a4);
	w.bytes({1, 0});
	w.seek(0x4964);
	w.bytes({1, 0});
	w.seek(0x4a14);
	w.bytes({57, 23});
	w.seek(0x4e04);
	w.bytes({1, 0});
}

static void setupInnText(ResidentWriter &w) {
	w.seek(0x1e88);
	w.text("A jolly old innkeeper waves his quill");
	w.text("in the air as he asks, \"Will you sign");
	w.text("the registry (y/n)?\"");
	w.bytes({0});
	w.text("The well-groomed whiskers of the old");
	w.text("concierge twitch as he proclaims, \"We");
	w.text("have the finest suites.  Sign");
	w.text("in (y/n)?\"");
	w.text("Ordigon, the elderly innkeeper, rubs");
	w.text("his bushy white mustache and says,");
	w.text("\"We have cozy, warm beds.  Sign-in");
	w.text("(y/n)?\"");
	w.text("The aging host of the sleezy inn");
	w.text("leers at you from behind his desk and");
	w.text("asks, \"I suppose your party only wants");
	w.text("one room.  Stay (y/n)?\"");
	w.text("The proprietor blows a pile of dust");
	w.text("off the register and asks eagerly,");
	w.text("\"Can I sign you in (y/n)?\"");
	w.bytes({0});
	w.pointer("A jolly old innkeeper waves his quill");
	w.pointer("in the air as he asks, \"Will you sign");
	w.pointer("the registry (y/n)?\"");
	w.bytes({233, 30});
	w.pointer("The well-groomed whiskers of the old");
	w.pointer("concierge twitch as he proclaims, \"We");
	w.pointer("have the finest suites.  Sign");
	w.pointer("in (y/n)?\"");
	w.pointer("Ordigon, the elderly innkeeper, rubs");
	w.pointer("his bushy white mustache and says,");
	w.pointer("\"We have cozy, warm beds.  Sign-in");
	w.pointer("(y/n)?\"");
	w.pointer("The aging host of the sleezy inn");
	w.pointer("leers at you from behind his desk and");
	w.pointer("asks, \"I suppose your party only wants");
	w.pointer("one room.  Stay (y/n)?\"");
	w.pointer("The proprietor blows a pile of dust");
	w.pointer("off the register and asks eagerly,");
	w.pointer("\"Can I sign you in (y/n)?\"");
	w.bytes({185, 32});
}

static void setupMapView(ResidentWriter &w) {
	w.seek(0x1720);
	w.bytes({0, 5, 6, 5, 3, 11, 13, 11, 4, 12, 14, 12, 3, 11, 13, 11});
	w.bytes({1, 15, 17, 15, 7, 19, 22, 19, 9, 21, 25, 21, 7, 19, 22, 19});
	w.bytes({2, 16, 18, 16, 8, 20, 24, 20, 10, 23, 26, 23, 8, 20, 24, 20});
	w.bytes({1, 15, 17, 15, 7, 19, 22, 19, 9, 21, 25, 21, 7, 19, 22, 19});
	w.bytes({0, 128, 0, 64, 0, 32, 0, 16, 0, 8, 0, 4, 0, 2, 0, 1});
	w.bytes({128, 0, 64, 0, 32, 0, 16, 0, 8, 0, 4, 0, 2, 0, 1, 0});
	w.bytes({27, 28, 27});
}

static void setupMonsterTables(ResidentWriter &w) {
	w.seek(0x4b92);
	w.bytes({1, 1, 2, 1, 3, 1, 255, 1, 5, 2, 5, 1, 5, 0, 5, 255});
	w.bytes({3, 5, 4, 5, 5, 5, 0, 5, 5, 5, 0, 5, 255, 1, 5, 2});
	w.bytes({5, 0, 5, 255, 6, 8, 7, 12, 29, 32, 33, 34, 35, 37, 38, 39});
	w.bytes({40, 41, 42, 43, 44, 56, 58, 60, 62, 63, 66, 67});
}

static void setupOutdoorDraw(ResidentWriter &w) {
	w.seek(0x1596);
	w.bytes({184, 0, 160, 0, 136, 0, 112, 0, 20, 0, 35, 0, 50, 0, 60, 0});
	w.bytes({0, 0, 1, 2, 40, 0, 40, 0, 64, 0, 88, 0, 21, 0, 21, 0});
	w.bytes({42, 0, 50, 0, 4, 0, 5, 0, 2, 0, 3, 0, 8, 0, 16, 0});
	w.bytes({32, 0, 88, 0, 36, 0, 46, 0, 50, 0, 58, 0, 6, 7, 2, 3});
	w.bytes({176, 0, 152, 0, 136, 0, 120, 0, 36, 0, 46, 0, 50, 0, 58, 0});
}

static void setupOutdoorTerrain(ResidentWriter &w) {
	w.seek(0x16da);
	w.bytes({255});
	w.seek(0x16dc);
	w.bytes({12, 9, 11, 10});
}

static void setupPromptCursor(ResidentWriter &w) {
	w.seek(0x050a);
	w.bytes({28, 29, 5, 31, 28, 29, 5, 31});
}

static void setupRest(ResidentWriter &w) {
	w.seek(0x2a3e);
	w.text("Rest complete, no encounters.");
	w.text("Too dangerous!");
	w.text("Rest here? (Y/N)");
	w.text("Not enough gold - Dismiss hirelings");
	w.text("Dismiss whom (1- )?");
	w.pointer("Dismiss whom (1- )?");
	w.text("Exchange (1 - x)");
	w.text("with (1 -  )");
	w.pointer("Exchange (1 - x)");
	w.pointer("with (1 -  )");
	w.text(" Inconspicuous ");
	w.text(" Average ");
	w.text(" Aggressive ");
	w.text(" Thrill Seeker ");
	w.text("Controls");
	w.text("1) Sounds       /");
	w.text("2) Walk Beep    /");
	w.text("3) Disposition:");
	w.text("4) Delay");
	w.text("Press 1-4 to toggle");
	w.text("ON");
	w.text("OFF");
	w.text("ON");
	w.text("OFF");
	w.bytes({0});
	w.pointer(" Inconspicuous ");
	w.pointer(" Average ");
	w.pointer(" Aggressive ");
	w.pointer(" Thrill Seeker ");
}

static void setupRewardText(ResidentWriter &w) {
	w.seek(0x01c7);
	w.text("('Space' to continue)");
	w.seek(0x04a2);
	w.pointer("('Space' to continue)");
	w.seek(0x295b);
	w.text("Backpacks full!");
	w.text(" found ");
	w.text("Each share = ");
	w.text(" Gold");
	w.bytes({32, 43, 32, 0});
	w.text(" Gems");
	w.text("Who Will Try (1 - x) ");
	w.bytes({0});
	w.pointer("Who Will Try (1 - x) ");
	w.text("It Opens!");
	w.bytes({0});
	w.text("Contents magical (");
	w.text("), has trap (");
	w.text("1) Open It");
	w.text("2) Find Trap");
	w.text("3) Detect Magic");
	w.text("4) Leave it");
	w.text("Search...");
	w.text("The Party Has");
	w.text("found a:");
	w.text("Treasure!");
	w.bytes({0});
}

static void setupSearchText(ResidentWriter &w) {
	w.seek(0x14f1);
	w.text("Quit to DOS without game save (y/n)?");
	w.seek(0x4d9b);
	w.bytes({0});
	w.text("Search...");
	w.text("Nothing Here!");
}

static void setupTerrainClasses(ResidentWriter &w) {
	w.seek(0x52b2);
	w.bytes({0, 1, 1, 2, 3, 4, 4, 4, 4, 4, 4, 4, 4, 0, 0, 0});
	w.bytes({0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 4, 0, 0, 0});
}

static void setupTerrainImages(ResidentWriter &w) {
	w.seek(0x164c);
	w.bytes({70, 62, 63, 66, 67, 68, 65, 2, 19, 26, 51, 54, 53, 12, 60, 27});
	w.bytes({39, 4, 45, 37, 57, 47, 73, 33, 42, 43, 17, 14, 69, 34, 9, 26});
	w.bytes({24, 52, 53, 21, 25, 28, 44, 49, 11, 31, 55, 36, 1, 61, 18, 47});
	w.bytes({72, 16, 10, 23, 6, 51, 15, 8, 5, 49, 40, 11, 30, 39, 4, 46});
	w.bytes({20, 36, 1, 57, 13, 58, 18, 47, 74, 42, 2, 17, 14, 69, 19, 34});
	w.bytes({9, 26, 24, 52, 54, 8, 21, 25, 3, 29, 44, 50, 27, 39, 61, 48});
	w.bytes({71, 59, 33, 19, 35, 10, 24, 6, 75, 51, 15, 7, 60, 56, 29, 5});
	w.bytes({22, 50, 30, 41, 46, 37, 58, 32});
}

static void setupTraining(ResidentWriter &w) {
	w.seek(0x01b4);
	w.text("('ESC' to go back)");
	w.seek(0x04a0);
	w.pointer("('ESC' to go back)");
	w.seek(0x2b80);
	w.text("A page rolls rusty armor in a barrel");
	w.text("of sand in order to clean it as burly");
	w.text("squires practice fighting with wooden");
	w.text("sticks.  Care to train (y/n)?");
	w.text("Banners flutter loudly in the damp sea");
	w.text("air while knights and gladiators test");
	w.text("their fighting skills.  A muscular man");
	w.text("offers training.  Join (y/n)?");
	w.text("The sound of clashing swords");
	w.text("permeates the chilly air.  A burly");
	w.text("warrior asks if you would care to");
	w.text("enlist for training (y/n?");
	w.text("Covered in sweat from the heat and a");
	w.text("tough workout, Phrand, the master");
	w.text("trainer approaches and asks, \"Do you");
	w.text("desire some rigorous training (y/n?\"");
	w.text("As youths struggle and train in the");
	w.text("distance, a man garbed in a loose");
	w.text("robe tied with a swordbelt fluidly");
	w.text("walks to you.  \"Care to train (y/n?\"");
	w.pointer("A page rolls rusty armor in a barrel");
	w.pointer("of sand in order to clean it as burly");
	w.pointer("squires practice fighting with wooden");
	w.pointer("sticks.  Care to train (y/n)?");
	w.pointer("Banners flutter loudly in the damp sea");
	w.pointer("air while knights and gladiators test");
	w.pointer("their fighting skills.  A muscular man");
	w.pointer("offers training.  Join (y/n)?");
	w.pointer("The sound of clashing swords");
	w.pointer("permeates the chilly air.  A burly");
	w.pointer("warrior asks if you would care to");
	w.pointer("enlist for training (y/n?");
	w.pointer("Covered in sweat from the heat and a");
	w.pointer("tough workout, Phrand, the master");
	w.pointer("trainer approaches and asks, \"Do you");
	w.pointer("desire some rigorous training (y/n?\"");
	w.pointer("As youths struggle and train in the");
	w.pointer("distance, a man garbed in a loose");
	w.pointer("robe tied with a swordbelt fluidly");
	w.pointer("walks to you.  \"Care to train (y/n?\"");
	w.bytes({220, 5, 0, 0, 184, 11, 0, 0, 112, 23, 0, 0, 224, 46, 0, 0});
	w.bytes({192, 93, 0, 0, 128, 187, 0, 0, 0, 119, 1, 0, 0, 238, 2, 0});
	w.bytes({0, 220, 5, 0, 208, 7, 0, 0, 160, 15, 0, 0, 64, 31, 0, 0});
	w.bytes({128, 62, 0, 0, 0, 125, 0, 0, 0, 250, 0, 0, 0, 244, 1, 0});
	w.bytes({0, 232, 3, 0, 0, 208, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0});
	w.bytes({220, 5, 0, 0, 184, 11, 0, 0, 112, 23, 0, 0, 224, 46, 0, 0});
	w.bytes({192, 93, 0, 0, 128, 187, 0, 0, 0, 119, 1, 0, 0, 238, 2, 0});
	w.bytes({0, 220, 5, 0, 0, 0, 0, 0, 0, 0, 0, 0, 208, 7, 0, 0});
	w.bytes({160, 15, 0, 0, 64, 31, 0, 0, 128, 62, 0, 0, 0, 125, 0, 0});
	w.bytes({0, 250, 0, 0, 0, 244, 1, 0, 0, 232, 3, 0, 0, 208, 7, 0});
	w.bytes({1, 0, 5, 0, 2, 0, 3, 0, 2, 0, 2, 0, 5, 0, 3, 0});
	w.bytes({4, 0, 3, 0, 12, 0, 10, 0, 10, 0, 8, 0, 6, 0, 8, 0});
	w.bytes({8, 0, 15, 0, 1, 2, 4, 8, 16, 32, 64, 128, 1, 3, 4, 5});
	w.bytes({8, 10, 11, 128, 15, 16, 18, 128, 23, 24, 25, 128, 29, 30, 128, 128});
	w.bytes({32, 34, 128, 128, 38, 39, 128, 128, 40, 43, 128, 128, 50, 51, 52, 54});
	w.bytes({55, 58, 60, 128, 63, 64, 65, 128, 68, 70, 72, 128, 75, 77, 128, 128});
	w.bytes({80, 81, 128, 128, 86, 87, 128, 128, 91, 128, 128, 128});
	w.text("You have to be well");
	w.text("   to train here.");
	w.text("Sorry - you need");
	w.text("   more gold.");
	w.text("You gained ");
	w.text(" hit points");
	w.text("and new spells");
	w.bytes({41, 32, 0});
	w.text("Gold=");
	w.text("G-Gather Gold");
	w.text("Cost=");
	w.text("  Training  ");
	w.text("#-Other Char");
	w.text("Train for level ");
	w.text("  You need ");
	w.text("more experience.");
	w.text("Cost in gold = ");
	w.text("free");
	w.text("Press 'T' to train");
	w.bytes({0});
}

static void setupTraps(ResidentWriter &w) {
	w.seek(0x22ba);
	w.text(" Wooden Crate ");
	w.text(" Tin Lockbox ");
	w.text(" Steel Safe ");
	w.text(" Copper Safe ");
	w.text(" Bronze Safe ");
	w.text(" Steel Safe ");
	w.text(" Gold Safe ");
	w.text(" Stasis Safe ");
	w.text(" Hidden Cache ");
	w.text(" Wicker Chest ");
	w.text(" Rusty Trunk ");
	w.text(" Copper Box ");
	w.text(" Bronze Box ");
	w.text(" Steel Box ");
	w.text(" Gold Box ");
	w.text(" Doomsday Box ");
	w.text(" Rotting Box ");
	w.text(" Rusty Chest ");
	w.text(" Stone Chest ");
	w.text(" Copper Chest ");
	w.text(" Bronze Chest ");
	w.text(" Steel Chest ");
	w.text(" Gold Chest ");
	w.text(" Statis Box ");
	w.text(" Wooden Chest ");
	w.text(" Rusty Chest ");
	w.text(" Copper Chest ");
	w.text(" Bronze Chest ");
	w.text(" Silver Chest ");
	w.text(" Gold Chest ");
	w.text(" Platinum Box ");
	w.text(" Doomsday Box ");
	w.text(" Ceramic Case ");
	w.text(" Lacquer Box ");
	w.text(" Jewelled Box ");
	w.text(" Copper Trunk ");
	w.text(" Bronze Trunk ");
	w.text(" Silver Trunk ");
	w.text(" Gold Trunk ");
	w.text(" Statis Box ");
	w.text("White-hot arcs of electricity explode");
	w.text("from the trap!");
	w.text("Flames leap from the trap, scorching");
	w.text("the party!");
	w.text("Noxious gas asphyxiates the party!");
	w.bytes({0});
	w.text("A barrage of spikes rips through the");
	w.text("party!");
	w.text("A ball of lightning engulfs the party!");
	w.bytes({0});
	w.text("A fireball engulfs the party!");
	w.bytes({0});
	w.text("Toxic gas issues from tiny vents");
	w.bytes({0});
	w.text("A barrage of molten metal explodes!");
	w.bytes({0});
	w.text("A rushing torrent of pure energy tears");
	w.text("through the party!");
	w.text("A roaring inferno engulfs the party!");
	w.bytes({0});
	w.text("A cloud of noxious gas boils out of a");
	w.text("hidden grill!");
	w.text("The trap sends razor-sharp metal");
	w.text("slivers into the party!");
	w.text("Forks of lightning leap from the");
	w.text("trap into the party!");
	w.text("A ball of flame roasts the party!");
	w.bytes({0});
	w.text("A dark cloud of choking gas issues");
	w.text("from the trap!");
	w.text("Deadly quarrels burst from the trap");
	w.text("and slam into the party!");
	w.text("A generator within the trap unleashes");
	w.text("a barrage of energy bolts!");
	w.text("Flame erupts from the trap broiling");
	w.text("the party!");
	w.text("A haze of volatile gas settles on the");
	w.text("party!");
	w.text("Iron quarrels hurtle from the trap");
	w.text("and cut the party down!");
	w.text("Yes");
	w.text("No");
	w.pointer(" Wooden Crate ");
	w.pointer(" Tin Lockbox ");
	w.pointer(" Steel Safe ");
	w.pointer(" Copper Safe ");
	w.pointer(" Bronze Safe ");
	w.pointer(" Steel Safe ", 1);
	w.pointer(" Gold Safe ");
	w.pointer(" Stasis Safe ");
	w.pointer(" Hidden Cache ");
	w.pointer(" Wicker Chest ");
	w.pointer(" Rusty Trunk ");
	w.pointer(" Copper Box ");
	w.pointer(" Bronze Box ");
	w.pointer(" Steel Box ");
	w.pointer(" Gold Box ");
	w.pointer(" Doomsday Box ");
	w.pointer(" Rotting Box ");
	w.pointer(" Rusty Chest ");
	w.pointer(" Stone Chest ");
	w.pointer(" Copper Chest ");
	w.pointer(" Bronze Chest ");
	w.pointer(" Steel Chest ");
	w.pointer(" Gold Chest ");
	w.pointer(" Statis Box ");
	w.pointer(" Wooden Chest ");
	w.pointer(" Rusty Chest ", 1);
	w.pointer(" Copper Chest ", 1);
	w.pointer(" Bronze Chest ", 1);
	w.pointer(" Silver Chest ");
	w.pointer(" Gold Chest ", 1);
	w.pointer(" Platinum Box ");
	w.pointer(" Doomsday Box ", 1);
	w.pointer(" Ceramic Case ");
	w.pointer(" Lacquer Box ");
	w.pointer(" Jewelled Box ");
	w.pointer(" Copper Trunk ");
	w.pointer(" Bronze Trunk ");
	w.pointer(" Silver Trunk ");
	w.pointer(" Gold Trunk ");
	w.pointer(" Statis Box ", 1);
	w.pointer("White-hot arcs of electricity explode");
	w.pointer("from the trap!");
	w.pointer("Flames leap from the trap, scorching");
	w.pointer("the party!");
	w.pointer("Noxious gas asphyxiates the party!");
	w.bytes({115, 37});
	w.pointer("A barrage of spikes rips through the");
	w.pointer("party!");
	w.pointer("A ball of lightning engulfs the party!");
	w.bytes({199, 37});
	w.pointer("A fireball engulfs the party!");
	w.bytes({230, 37});
	w.pointer("Toxic gas issues from tiny vents");
	w.bytes({8, 38});
	w.pointer("A barrage of molten metal explodes!");
	w.bytes({45, 38});
	w.pointer("A rushing torrent of pure energy tears");
	w.pointer("through the party!");
	w.pointer("A roaring inferno engulfs the party!");
	w.bytes({141, 38});
	w.pointer("A cloud of noxious gas boils out of a");
	w.pointer("hidden grill!");
	w.pointer("The trap sends razor-sharp metal");
	w.pointer("slivers into the party!");
	w.pointer("Forks of lightning leap from the");
	w.pointer("trap into the party!");
	w.pointer("A ball of flame roasts the party!");
	w.bytes({83, 39});
	w.pointer("A dark cloud of choking gas issues");
	w.pointer("from the trap!", 1);
	w.pointer("Deadly quarrels burst from the trap");
	w.pointer("and slam into the party!");
	w.pointer("A generator within the trap unleashes");
	w.pointer("a barrage of energy bolts!");
	w.pointer("Flame erupts from the trap broiling");
	w.pointer("the party!", 1);
	w.pointer("A haze of volatile gas settles on the");
	w.pointer("party!", 1);
	w.pointer("Iron quarrels hurtle from the trap");
	w.pointer("and cut the party down!");
	w.pointer("Yes");
	w.pointer("No");
	w.bytes({3, 0, 4, 0, 4, 0, 5, 0, 6, 0});
	w.text("Explosion!");
	w.seek(0x2a36);
	w.bytes({214, 41, 225, 41, 238, 41, 254, 41});
}

static const ResidentSetup SETUPS[] = {
	{ "animation", setupAnimation },
	{ "attribute_thresholds", setupAttributeThresholds },
	{ "brain", setupBrain },
	{ "caves", setupCaves },
	{ "character_classes", setupCharacterClasses },
	{ "colors_ega", setupColorsEga },
	{ "combat_tables", setupCombatTables },
	{ "event_facing_masks", setupEventFacingMasks },
	{ "initial_state", setupInitialState },
	{ "inn_text", setupInnText },
	{ "map_view", setupMapView },
	{ "monster_tables", setupMonsterTables },
	{ "outdoor_draw", setupOutdoorDraw },
	{ "outdoor_terrain", setupOutdoorTerrain },
	{ "prompt_cursor", setupPromptCursor },
	{ "rest", setupRest },
	{ "reward_text", setupRewardText },
	{ "search_text", setupSearchText },
	{ "terrain_classes", setupTerrainClasses },
	{ "terrain_images", setupTerrainImages },
	{ "training", setupTraining },
	{ "traps", setupTraps },
};

} // namespace

bool setupResidentData(const char *name, byte *resident, uint size) {
	for (const ResidentSetup &setup : SETUPS) {
		if (!strcmp(setup.name, name)) {
			ResidentWriter w(resident, size);
			setup.proc(w);
			return w.finish();
		}
	}
	return false;
}

} // namespace Data
} // namespace MM2
} // namespace MM
