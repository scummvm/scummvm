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

#include "common/hashmap.h"

#include "lasthalf/room.h"

#include "lasthalf/gamestate.h"
#include "lasthalf/command.h"
#include "lasthalf/sound.h"

namespace Lasthalf {

// Point of interest — shorthand macro to make examine commands more readable
#define POI(x1, y1, x2, y2, text) \
	if (Common::Rect(x1, y1, x2, y2).contains(x, y)) { r.reply = text; return true; }

// ----- room 0 — Front Yard -----
class Room0 : public Room {
public:
	Room0() : Room(
		1, 0,
		"Front Yard",
		"room000.pix",
		"The moonlight of a full moon illuminates the front of this ghostly mansion as a strong breeze "
		"causes the strange and eerie-looking trees to brush up against the house. There is a light on in "
		"the attic. Better check it out!",
		{
			Common::Rect(315, 140, 326, 151),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(206, 70, 265, 134, "What a scary tree!")
		POI(59, 117, 111, 166, "That sign looks as though it has been there a very long time.")
		POI(16, 36, 205, 143, "This house is in major need of some repairs!")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(2, 50, 100, 150).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

};

// ----- room 1 — Porch -----
class Room1 : public Room {
public:
	Room1() : Room(
		1, 1,
		"Porch",
		"room002.pix",
		"Memories of your aunt haunt you as you stand on this weatherbeaten, creepy old porch. Thoughts "
		"of her rocking in her rocking chair fill your head, as you can almost hear the sounds of the "
		"porch creak with each rock.",
		{
			Common::Rect(340, 140, 351, 151),
			Common::Rect(420, 160, 431, 171),
		},
		{
			Common::Rect(100, 50, 200, 100),
			Common::Rect(70, 20, 200, 140),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(74, 45, 102, 76, "The torch is unlit and very old.")
		POI(102, 20, 200, 136, "This door is made of strong oakwood and the knob has tarnished through the years of use.")
		POI(228, 20, 290, 81, "The window is covered with cobwebs and dust. Dust so thick you couldn't scrape it off with a knife.")
		POI(204, 20, 228, 186, "This weather beaten, misabused, termite infested, cracked pillar is the only thing keeping the porch roof from crashing down on you.")
		POI(228, 115, 290, 186, "Better not grab on too tight! It looks as though this rail could turn to dust.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if ((_doorRects[1].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::doorFront != 0) {
			r.targetRoom = 2;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(200, 70, 300, 140).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 0;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::doorFront == 0) {
			r.message = Command::kGoMsgCantWalk;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if ((Common::Rect(70, 50, 200, 140).contains(x, y) || Common::Rect(339, 139, 351, 151).contains(x, y))
			&& GameState::doorFront == 1) {
			r.message = "The door is already open!";
			return true;
		}
		if (Common::Rect(100, 50, 200, 150).contains(x, y) || Common::Rect(339, 139, 351, 151).contains(x, y)) {
			GameState::doorFront = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::doorFront == 1)
			g.drawSprite("DOOR1.PIX", 116, 28);
	}

};

// ----- room 2 — Entrance Hall -----
class Room2 : public Room {
public:
	Room2() : Room(
		1, 2,
		"Entrance Hall",
		"room001.pix",
		"Dust fills this hall as sheets once used to protect dust from ruining the furniture, now "
		"need protection themselves. Old paintings and antique fixtures decorate the hall with a grand "
		"staircase leading up into darkness.",
		{
			Common::Rect(315, 160, 326, 171),
			Common::Rect(385, 195, 396, 206),
			Common::Rect(380, 140, 391, 151),
		},
		{
			Common::Rect(20, 50, 100, 150),
			Common::Rect(10, 50, 100, 150),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(270, 29, 290, 94, "You notice a storm approaching through the open window.")
		POI(108, 22, 173, 50, "Rembrant definetly didn't paint this one! The brush strokes are sloppy, there's no depth, and the colors clash... a complete waste of paint.")
		POI(56, 33, 102, 116, "It's an old time grandfather clock. Too bad it doesn't keep time anymore.")
		POI(91, 20, 258, 122, "The stairs twist into darkness.")
		POI(184, 91, 290, 186, "An old sheet covers the chair.")
		POI(17, 127, 219, 186, "The rug was probably knitted by your aunt herself.")
		POI(15, 33, 43, 130, "The dark doorway leads into another hallway.")
		POI(2, 41, 14, 88, "A friend of your aunts, perhaps.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(265, 30, 290, 150).contains(x, y)) {
			r.message = "You can't go through the window!";
			return true;
		}
		if (_doorRects[1].contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 34;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 1;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(150, 20, 250, 150).contains(x, y) || _exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 40;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::doorEntranceHall == 0) {
			r.message = Command::kGoMsgCantWalk;
			return true;
		}
		return false;
	}

};

// ----- room 4 — Room of War -----
class Room4 : public Room {
public:
	Room4() : Room(
		1, 4,
		"Room of War",
		"room004.pix",
		"This room contains relics dating back to the eighteenth century. Your uncle was a collector of "
		"fine war weapons.",
		{
			Common::Rect(400, 140, 411, 151),
			Common::Rect(400, 195, 411, 206),
			Common::Rect(315, 180, 326, 191),
		},
		{
			Common::Rect(200, 50, 300, 120),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(257, 88, 290, 132, "This doorway leads into the dining room.")
		POI(225, 94, 243, 126, "A portrait of a wizard practicing his skills.")
		POI(149, 69, 159, 120, "This spear probably belonged to a Mohabi tribe.")
		POI(109, 79, 139, 109, "This shield depicts a symbolic lion.")
		POI(92, 69, 105, 120, "The spear looks as though it was crafted by the well known Mohabi tribe.")
		POI(82, 130, 155, 146, "Only a quality craftsman could have forged steel this strong. Its handle is made from solid gold.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 39;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 34;
			r.incrementTurn = true;
			return true;
		}
		// Note: In the original engine, the room can't be reentered while the dog is eating (dog == 2)
		// it will take a few turns until it clears again. The exit to room 9 simply refuses to work
		// which is confusing - no message either. This is probably an oversight in the original game.
		// We could deviate from the original by allowing entry on dog == 0 || 2.
		if (GameState::dog == 0 && _exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 9;
			r.incrementTurn = true;
			return true;
		}
		if (GameState::dog == 1 && _exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 77;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(88, 50, 200, 160).contains(x, y)) {
			r.message = "It is securely fastened to the wall.";
			return true;
		}
		return false;
	}

};

// ----- room 6 — Path -----
class Room6 : public Room {
public:
	Room6() : Room(
		1, 6,
		"Path",
		"room006.pix",
		"This path splits into two different directions, both twisting around mysterious strange-looking "
		"trees and leading into darkness. The night air here fills your senses with a unique mist that "
		"infiltrates your common sense and predictability.",
		{
			Common::Rect(400, 140, 411, 151),
			Common::Rect(315, 195, 326, 206),
			Common::Rect(410, 180, 421, 191),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(200, 50, 300, 150).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 7;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(1, 160, 150, 180).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 12;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(250, 150, 300, 200).contains(x, y) || _exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 10;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

};

// ----- room 7 — Path -----
class Room7 : public Room {
public:
	Room7() : Room(
		1, 7,
		"Path",
		"room007.pix",
		"A lighted torch illuminates this twisted path leading through a creepy old fence beyond the "
		"hill. Crackle sounds from the torch echo throughout the trees as embers float up into the "
		"night sky.",
		{
			Common::Rect(320, 195, 331, 206),
			Common::Rect(380, 140, 391, 151),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(133, 123, 154, 173, "The torch illuminates the dark path.")
		POI(102, 151, 290, 166, "On the other side of this twisted fence lies the cemetery.")
		POI(33, 91, 102, 164, "This tree is illuminated by the lighted torch.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 6;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(150, 100, 250, 160).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 13;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		g.drawAnimation("LIGHT1.PIX", "LIGHT2.PIX", 139, 123);
	}

};

// ----- room 8 — Attic -----
class Room8 : public Room {
public:
	Room8() : Room(
		1, 8,
		"Attic",
		"room008.pix",
		"This attic seems quite cozy, in which a burning fireplace creates sounds of crackling and "
		"sends its embers up into the sky.",
		{
			Common::Rect(340, 140, 351, 151),
			Common::Rect(400, 195, 411, 206),
			Common::Rect(320, 170, 331, 181),
		},
		{
			Common::Rect(50, 20, 100, 160),
			Common::Rect(36, 20, 100, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(198, 34, 290, 186, "The solid stone fireplace makes this room warm and cozy.")
		POI(129, 83, 183, 107, "This painting resembles a house from one of those horror movies.")
		if (GameState::doorAttic == 0) POI(36, 73, 111, 150, "This door is closed.")
		if (GameState::doorAttic != 0) POI(36, 73, 111, 150, "This doorway leads into darkness.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if ((_doorRects[1].contains(x, y) || _exitGlyphs[0].contains(x, y))
			&& GameState::doorAttic == 1
			&& GameState::girlState == 0) {
			r.targetRoom = 63;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[1].contains(x, y) || _exitGlyphs[0].contains(x, y))
			&& GameState::doorAttic == 1
			&& !(GameState::girlState <= 0)) {
			r.targetRoom = 76;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::doorAttic == 0) {
			r.message = Command::kGoMsgCantWalk;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 65;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 69;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if ((Common::Rect(36, 20, 100, 130).contains(x, y) || Common::Rect(339, 139, 351, 151).contains(x, y))
			&& GameState::doorAttic == 1) {
			r.message = "The door is already open!";
			return true;
		}
		if (Common::Rect(50, 20, 100, 130).contains(x, y) || Common::Rect(339, 139, 351, 151).contains(x, y)) {
			GameState::doorAttic = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::doorAttic == 1)
			g.drawSprite("DOOR11.PIX", 40, 78);
		// frame B blits the all-zero DOOR11.PIX placeholder — nullptr fileB draws nothing
		g.drawAnimation(nullptr, "FIRE1.PIX", 208, 140);
	}

};

// ----- room 9 — Hallway -----
class Room9 : public Room {
public:
	Room9() : Room(
		1, 9,
		"Hallway",
		"room009.pix",
		"A large vase stands here before an magnificent antique mirror. Its reflection gives an eerie "
		"ambience throughout the hall.",
		{
			Common::Rect(380, 195, 391, 206),
			Common::Rect(400, 170, 411, 181),
			Common::Rect(380, 140, 391, 151),
		},
		{
			Common::Rect(100, 20, 200, 180),
			Common::Rect(250, 20, 300, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		if (GameState::dog == 1) POI(100, 100, 200, 186, "This dog looks mean!")
		if (GameState::dog == 2) POI(100, 100, 200, 186, "The dog is busy nawing on the bone.")
		POI(247, 20, 290, 153, "This doorway leads into the trophy room.")
		POI(88, 20, 213, 132, "The doorway leads into darkness.")
		POI(36, 57, 64, 133, "This vase contains some dried sticks.")
		POI(8, 109, 89, 186, "It's just another one of your aunt's priceless antiques.")
		POI(10, 44, 52, 111, "The mirror gives a reflection of the dried sticks.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_doorRects[0].contains(x, y) || _exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 14;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 4;
			r.incrementTurn = true;
			return true;
		}
		if (_doorRects[1].contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 12;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::dog == 2)
			g.drawSprite("DOG1.PIX", 115, 117);
	}

};

// ----- room 10 — Shack -----
class Room10 : public Room {
public:
	Room10() : Room(
		1, 10,
		"Shack",
		"room010.pix",
		"This path leads straight into a quaint little shack up ahead. The trees around cast strange "
		"eerie shadows on the path and shack.",
		{
			Common::Rect(350, 140, 361, 151),
			Common::Rect(315, 195, 326, 206),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(150, 50, 200, 200).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 11;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(1, 150, 150, 200).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 6;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

};

// ----- room 11 — Dark Figure -----
class Room11 : public Room {
public:
	Room11() : Room(
		1, 11,
		"Dark Figure",
		"room011.pix",
		"A large dark figure stands here before you. He stands holding an axe, as though he was guarding "
		"the entrance. His other arm is held straight out with his finger pointing in the direction you "
		"came.",
		{
			Common::Rect(350, 195, 361, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(2, 20, 290, 180, "This guy looks angry.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 10;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool hit(int x, int y, CommandResult &r) override {
		if (Common::Rect(2, 20, 290, 186).contains(x, y)) {
			r.targetRoom = 20;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool speak(int x, int y, const Common::String &sentence, CommandResult &r) override {
		r.message = "The dark figure ignores you and grows angry with your presense here.";
		return true;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem != 8 && Common::Rect(1, 20, 300, 200).contains(x, y)) {
			r.targetRoom = 20;
			r.incrementTurn = true;
			return true;
		}
		if (GameState::selectedItem == 8 && Common::Rect(1, 20, 300, 180).contains(x, y)) {
			GameState::dropper = 1;
			r.targetRoom = 75;
			GameState::selectedItem = 0;
			GameState::inventoryChanged = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

};

// ----- room 12 — Room -----
class Room12 : public Room {
public:
	Room12() : Room(
		1, 12,
		"Room",
		"room012.pix",
		"This room is filled with stuffed animals located on the walls and on the floor. All these "
		"animals were the trophies collected by your late uncle.",
		{
			Common::Rect(350, 140, 361, 151),
			Common::Rect(350, 195, 361, 206),
		},
		{
			Common::Rect(100, 20, 200, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(240, 39, 290, 81, "He didn't have a chance.")
		POI(187, 44, 240, 139, "This door is made from solid oak.")
		POI(183, 103, 290, 186, "A old dusty sheet covers the chair.")
		POI(107, 52, 186, 131, "You can see a path in the distance.")
		POI(81, 20, 218, 49, "Nothing fishy here!")
		POI(73, 59, 91, 83, "This award was given to your late uncle for the most safety conscious rifle man in the entire Rifleman's Association. (Too bad he accidently shot himself!)")
		POI(64, 129, 197, 186, "Your uncle sure was proud of this baby! He used to tell stories about this one all night long.")
		POI(34, 84, 49, 108, "This is a picture of your uncle holding up a big fish.")
		POI(20, 20, 63, 61, "Your aunt loved that cat!")
		if (GameState::dropper == 0) POI(2, 61, 30, 70, "This sure is a strange place for a dropper.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 6;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 9;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 50, 30, 70).contains(x, y) && GameState::dropper == 0) {
			GameState::dropper = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::dropper == 0)
			g.drawSprite("TROPYDRP.PIX", 11, 64);
	}

};

// ----- room 13 — Cemetery -----
class Room13 : public Room {
public:
	Room13() : Room(
		1, 13,
		"Cemetery",
		"room013.pix",
		"The entrance gate into the cemetery is illuminated by an old caretaker's lantern. As he "
		"digs his faithful dog stands, shivering and wailing in terror.",
		{
			Common::Rect(315, 195, 326, 206),
			Common::Rect(380, 140, 391, 151),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(118, 58, 290, 147, "The cemetery gate is rusted in place.")
		POI(80, 91, 118, 157, "You wonder what the old caretaker is digging up.")
		POI(63, 139, 77, 157, "The lantern illuminates on the caretaker and his wimpering dog.")
		POI(25, 119, 63, 146, "The caretaker's dog stands wimpering, and shaking with fear.")
		POI(2, 61, 67, 171, "This twisted tree sways and cracks as the wind rushes by its branches.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(100, 60, 250, 180).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 29;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 7;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(20, 50, 110, 150).contains(x, y) && GameState::caretaker == 0) {
			r.targetRoom = 21;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(100, 60, 250, 150).contains(x, y)) {
			r.message = "You can squeeze through!";
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::caretaker == 0)
			g.drawSprite("CARETKR.PIX", 5, 69);
	}

};

// ----- room 14 — Hallway -----
class Room14 : public Room {
public:
	Room14() : Room(
		1, 14,
		"Hallway",
		"room014.pix",
		"This hall presents you with three choices into the unknown, two of which containsolid oakwood "
		"doors. It is here that the strongest of the prevailing presence of your late aunt surrounds your "
		"senses.",
		{
			Common::Rect(315, 170, 326, 181),
			Common::Rect(360, 140, 371, 151),
			Common::Rect(400, 170, 411, 181),
			Common::Rect(360, 195, 371, 206),
		},
		{
			Common::Rect(1, 20, 70, 160),
			Common::Rect(100, 62, 180, 155),
			Common::Rect(200, 20, 300, 160),
			Common::Rect(219, 20, 300, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		if (GameState::door14Right == 0) POI(216, 45, 285, 175, "This door is infested with termites.")
		if (GameState::door14Right != 0) POI(216, 45, 285, 175, "This doorway leads into the study.")
		if (GameState::door14Back == 0) POI(93, 57, 183, 155, "This door's hinges are tarnished.")
		if (GameState::door14Back != 0) POI(93, 57, 183, 155, "This doorway leads into darkness.")
		POI(14, 35, 69, 186, "This doorway leads into a small nursery.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 16;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[1].contains(x, y) || _exitGlyphs[1].contains(x, y)) && !(GameState::door14Right <= 0)) {
			r.targetRoom = 23;
			r.incrementTurn = true;
			return true;
		}
		if (((_doorRects[1].contains(x, y) || _exitGlyphs[1].contains(x, y)) && GameState::door14Right == 0)
			|| ((_doorRects[2].contains(x, y) || _exitGlyphs[2].contains(x, y)) && GameState::door14Back == 0)) {
			r.message = Command::kGoMsgCantWalk;
			return true;
		}
		if ((_exitGlyphs[2].contains(x, y) || _doorRects[3].contains(x, y))
			&& !(GameState::door14Back <= 0)
			&& GameState::studySelect == 0) {
			r.targetRoom = 32;
			r.incrementTurn = true;
			return true;
		}
		if ((_exitGlyphs[2].contains(x, y) || _doorRects[3].contains(x, y))
			&& !(GameState::door14Back <= 0)
			&& GameState::studySelect == 2) {
			r.targetRoom = 33;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[3].contains(x, y)) {
			r.targetRoom = 9;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if ((Common::Rect(100, 100, 150, 160).contains(x, y) && GameState::door14Right > 1)
			|| (Common::Rect(359, 139, 371, 151).contains(x, y) && GameState::door14Right > 0)
			|| ((Common::Rect(250, 20, 300, 160).contains(x, y) || Common::Rect(399, 169, 411, 181).contains(x, y)) && GameState::door14Back > 0)) {
			r.message = "The door is already open!";
			return true;
		}
		if (Common::Rect(100, 60, 180, 155).contains(x, y) || Common::Rect(359, 139, 371, 151).contains(x, y)) {
			GameState::door14Right = 1;
			r.graphicsReload = true;
			GameState::door14Right += 1;
			return true;
		}
		if (Common::Rect(200, 20, 300, 160).contains(x, y) || Common::Rect(399, 169, 411, 181).contains(x, y)) {
			GameState::door14Back = 1;
			r.graphicsReload = true;
			GameState::door14Back += 1;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::door14Right >= 1)
			g.drawSprite("D14AOPEN.PIX", 102, 64);
		if (GameState::door14Back >= 1)
			g.drawSprite("D14BOPEN.PIX", 226, 44);
	}

};

// ----- room 16 — Nursery -----
class Room16 : public Room {
public:
	Room16() : Room(
		1, 16,
		"Nursery",
		"room016.pix",
		"It was in this room, one hundred years ago tonight that your two great great great grand "
		"cousins were murdered by a vampire. Some still believe that their presence still exists in "
		"this very room.",
		{
			Common::Rect(400, 140, 411, 151),
			Common::Rect(360, 195, 371, 206),
		},
		{
			Common::Rect(200, 20, 270, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(229, 40, 290, 168, "This doorway leads into a closet.")
		POI(127, 62, 158, 106, "A painting of a rose lies within the center of this gold frame.")
		POI(121, 121, 168, 136, "The pillow is very soft.")
		POI(89, 118, 193, 180, "The bed sure would feel nice right now!")
		POI(17, 62, 57, 125, "It's hard to make out. A wizard perhaps.")
		if (GameState::twins == 1) POI(89, 120, 200, 180, "It appears that these nice little girls are playing a game of 'Patty Cake.'")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (GameState::twins == 1) {
			r.targetRoom = 79;
			r.incrementTurn = true;
			return true;
		}
		if (_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 71;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 14;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool hit(int x, int y, CommandResult &r) override {
		if (Common::Rect(2, 20, 290, 186).contains(x, y)) {
			r.targetRoom = 79;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool speak(int x, int y, const Common::String &sentence, CommandResult &r) override {
		if (GameState::twins == 1) {
			r.message = "The little girls ignore your words and continue in their games.";
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::twins == 1) {
			r.targetRoom = 79;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::twins == 1) {
			g.drawSprite("G1.PIX", 103, 120);
			g.drawAnimation(nullptr, "G2.PIX", 123, 140);
		}
	}

};

// ----- room 19 — Guest House -----
class Room19 : public Room {
public:
	Room19() : Room(
		1, 19,
		"Guest House",
		"room019.pix",
		"The guest house seems rather quiet tonight. The caretaker and his dog must be digging "
		"something up for dinner.",
		{
			Common::Rect(340, 140, 351, 151),
			Common::Rect(380, 195, 391, 206),
		},
		{
			Common::Rect(130, 20, 160, 160),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::doorGuestHouse == 1) {
			r.targetRoom = 58;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::doorGuestHouse == 0) {
			r.message = Command::kGoMsgCantWalk;
			return true;
		}
		if (Common::Rect(250, 160, 300, 180).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 29;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if ((Common::Rect(130, 20, 160, 160).contains(x, y) || Common::Rect(339, 139, 351, 151).contains(x, y))
			&& GameState::doorGuestHouse == 1) {
			r.message = "The door is already open!";
			return true;
		}
		if (Common::Rect(130, 20, 160, 160).contains(x, y) || Common::Rect(339, 139, 351, 151).contains(x, y)) {
			GameState::doorGuestHouse = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::doorGuestHouse == 1)
			g.drawSprite("D19OPEN.PIX", 131, 104);
	}

};

// ----- room 20 — Dark Figure -----
class Room20 : public Room {
public:
	Room20() : Room(
		1, 20,
		"Dark Figure",
		"room020.pix",
		"The dark figure seems unamused by your effort of destruction as he plunges his hand into your "
		"chest, pulling out your heart. He raises it in the air as you take your last look of this "
		"world and begin to enter his..."
	) {}

	bool death() override {
		Sound::playLH1Sound(Sound::kVoiceDeath);
		return true;
	}

};

// ----- room 21 — Caretaker -----
class Room21 : public Room {
public:
	Room21() : Room(
		1, 21,
		"Caretaker",
		"room021.pix",
		"'Why ya try ta take me lantern?' Says an old caretaker standing before you, as his dog "
		"continues to wail and shiver at his feet.",
		{
			Common::Rect(315, 195, 326, 206),
			Common::Rect(380, 140, 391, 151),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(100, 60, 250, 180).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 29;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 7;
			r.incrementTurn = true;
			return true;
		}
		if (GameState::caretakerBeheaded == 0) {
			r.targetRoom = 22;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(2, 20, 100, 150).contains(x, y) && GameState::caretakerBeheaded == 0 && GameState::shovel == 0) {
			r.targetRoom = 22;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(2, 20, 100, 150).contains(x, y) && GameState::caretakerBeheaded == 1 && GameState::shovel == 0) {
			GameState::shovel = 1;
			GameState::caretaker = 1;
			r.targetRoom = 13;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool speak(int x, int y, const Common::String &sentence, CommandResult &r) override {
		// Caretaker responds differently after the first time
		GameState::caretakerSpeakCounter += 1;
		if (GameState::caretakerSpeakCounter == 1) {
			r.message = "'Huh? Speak up!'";
			return true;
		}
		if (GameState::caretakerSpeakCounter == 2) {
			r.message = "'What? I can't hear a word you said.'";
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::caretakerBeheaded == 0 && GameState::selectedItem == 1 && Common::Rect(1, 20, 300, 180).contains(x, y)) {
			GameState::selectedItem = 0;
			GameState::caretakerBeheaded = 1;
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::caretakerBeheaded == 1)
			g.drawSprite("HEAD.PIX", 65, 48);
	}

};

// ----- room 22 — Hole -----
class Room22 : public Room {
public:
	Room22() : Room(
		1, 22,
		"Hole",
		"room022.pix",
		"The caretaker doesn't seem amused by your efforts of stealing his things. He pushes you into "
		"the hole and begins shoveling fresh soil into your grave as his laughter echos throughout the "
		"sky."
	) {}

	bool death() override {
		Sound::playLH1Sound(Sound::kVoiceDeath);
		return true;
	}

};

// ----- room 23 — Garden -----
class Room23 : public Room {
public:
	Room23() : Room(
		1, 23,
		"Garden",
		"room023.pix",
		"It is here where rare plants and trees bloom. The entire garden is filled with bushes, grass "
		"and shrubs from exotic seeds of centuries ago.",
		{
			Common::Rect(380, 195, 391, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(256, 69, 270, 166, "Just your average post.")
		POI(203, 80, 256, 166, "A cousin of the poinsettia family.")
		// Water can can still be examined after it has been picked up.
		// This is an original engine bug. Leaving it intact.
		POI(188, 158, 224, 180, "This water can is empty.")
		POI(159, 79, 206, 128, "Perhaps it's the Fountain of Youth.")
		POI(114, 78, 144, 122, "This looks like rare African 'Judeo Armo.'")
		POI(69, 68, 114, 89, "Just an average peach tree.")
		POI(55, 120, 81, 169, "This plant is an average fern.")
		POI(39, 69, 54, 166, "The moonlight bounces off of this post.")
		POI(39, 57, 272, 69, "It's a strong wooden beam.")
		POI(2, 48, 39, 107, "It's a 'Panzoria Fern.'")
		POI(2, 115, 39, 173, "Ouch! It's a poisonous 'Magonizona' thorn bush. Better wash that cut fast!")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 14;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(200, 140, 250, 180).contains(x, y) && GameState::wateringCan == 0) {
			GameState::wateringCan = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(379, 194, 391, 211).contains(x, y) && GameState::doorGarden == 1) {
			r.message = "The door is already open!";
			return true;
		}
		if (Common::Rect(379, 194, 391, 211).contains(x, y)) {
			GameState::doorGarden = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 10 && GameState::wateringCan != 0 && Common::Rect(100, 50, 200, 150).contains(x, y)) {
			GameState::wateringCan = 3;
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::wateringCan == 0)
			g.drawSprite("CAN.PIX", 190, 160);
		if (GameState::wateringCan != 0)
			g.drawAnimation("FTN2.PIX", "FTN1.PIX", 170, 84, 170, 86);
	}

};

// ----- room 28 — Attic -----
class Room28 : public Room {
public:
	Room28() : Room(
		1, 28,
		"Attic",
		"room028.pix",
		"As you move toward the door the coffin lid slides off onto the floor. A huge zombie-like "
		"creature gets out and begins to move towards you. Your fear freezes you, as he tears you apart, "
		"while your blood decorates his skin."
	) {}

	bool death() override {
		Sound::playLH1Sound(Sound::kVoiceNoEscape);
		return true;
	}

};

// ----- room 29 — Cemetery -----
class Room29 : public Room {
public:
	Room29() : Room(
		1, 29,
		"Cemetery",
		"room029.pix",
		"The eerie ambience from the strange sounds which echo throughout these trees send shivers up "
		"your back. Graves and headstones completely cover these grounds, making your journey through "
		"this ghostly place more difficult with each step.",
		{
			Common::Rect(315, 150, 326, 161),
			Common::Rect(380, 150, 391, 161),
			Common::Rect(315, 195, 326, 206),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 50, 150, 160).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 19;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(200, 100, 300, 160).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 55;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 13;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

};

// ----- room 32 — Study -----
class Room32 : public Room {
public:
	Room32() : Room(
		1, 32,
		"Study",
		"room032.pix",
		"This study is filled with books dating back to the eleventh century. Each book, once printed on "
		"clean white paper, now covered with dust and layered in cobwebs. Most pages so worn you can "
		"barely make out the words. On the table lies a skull with a lit candle inside it, providing a "
		"light in which to read by.",
		{
			Common::Rect(340, 195, 351, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(210, 41, 290, 186, "The bookcase contains mostly ghost stories.")
		POI(114, 52, 192, 169, "This bookcase is empty.")
		POI(80, 52, 110, 100, "The barometer predicts rain.")
		// book on the study table (bookmark reader)
		if (Common::Rect(31, 124, 101, 139).contains(x, y)) {
			r.special = kExSpecialBookReader;
			return true;
		}
		POI(10, 120, 40, 142, "The lit candle illuminates the skull's head.")
		POI(2, 141, 94, 186, "This table is made of oak and is very sturdy.")
		POI(14, 43, 70, 116, "It's just your average chalkboard.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(100, 20, 250, 160).contains(x, y)) {
			r.targetRoom = 33;
			GameState::studySelect = 1;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(1, 160, 300, 180).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 14;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(200, 20, 300, 180).contains(x, y)) {
			r.message = "There is no time for casual reading now!";
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(100, 20, 250, 160).contains(x, y)) {
			r.targetRoom = 33;
			GameState::studySelect = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		g.drawAnimation("CLIGHT2.PIX", "CLIGHT1.PIX", 18, 121);
	}

};

// ----- room 33 — Study -----
class Room33 : public Room {
public:
	Room33() : Room(
		1, 33,
		"Study",
		"room033.pix",
		"A secret passage is revealed behind the bare bookcase at the back of this room. A musty smell "
		"comes from within the secret doorway which leads into darkness.",
		{
			Common::Rect(340, 195, 351, 206),
			Common::Rect(340, 140, 351, 151),
		},
		{
			Common::Rect(100, 20, 250, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(210, 41, 290, 186, "The bookcase contains mostly ghost stories.")
		POI(80, 52, 110, 100, "The barometer predicts rain.")
		// book on the study table (bookmark reader)
		if (Common::Rect(31, 124, 101, 139).contains(x, y)) {
			r.special = kExSpecialBookReader;
			return true;
		}
		POI(10, 120, 40, 142, "The lit candle illuminates the skull's head.")
		POI(2, 141, 94, 186, "This table is made of oak and is very sturdy.")
		POI(14, 43, 70, 116, "It's just your average chalkboard.")
		POI(161, 53, 209, 169, "This bookcase is empty.")
		POI(104, 56, 161, 162, "A secret passage leads into darkness.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 160, 300, 180).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 14;
			r.incrementTurn = true;
			return true;
		}
		if (_doorRects[0].contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 49;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(200, 20, 300, 180).contains(x, y)) {
			r.message = "There is no time for casual reading now!";
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		// see room 32
		g.drawAnimation("CLIGHT2.PIX", "CLIGHT1.PIX", 18, 121);
	}

};

// ----- room 34 — Hallway -----
class Room34 : public Room {
public:
	Room34() : Room(
		1, 34,
		"Hallway",
		"room034.pix",
		"The decor in this haunting hall depicts a style from the fifteenth century. Its walls are "
		"covered with plaques and paintings from times unknown by anyone but your late aunt. Her "
		"presence lies within these walls of decor as memories haunt your mind from times long ago.",
		{
			Common::Rect(315, 170, 326, 181),
			Common::Rect(380, 140, 391, 151),
			Common::Rect(380, 195, 391, 206),
		},
		{
			Common::Rect(150, 20, 250, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(254, 20, 290, 85, "This flag looks like it's from the sixteenth century.")
		POI(229, 83, 290, 175, "This fireplace hasn't been used in years.")
		POI(224, 27, 245, 77, "A picture your aunt took while vacationing in Hawaii.")
		POI(130, 38, 221, 142, "This doorway leads into the kitchen.")
		POI(71, 46, 122, 103, "Old war relics from the World War II.")
		POI(60, 20, 130, 50, "It's just another fish your uncle caught.")
		POI(43, 88, 100, 170, "A dusty sheet protects the old chair.")
		POI(26, 145, 247, 186, "This rug is covered with dust.")
		POI(2, 41, 13, 88, "It's a portrait of someone you don't know.")
		if (GameState::room34Fire == 1) POI(229, 83, 290, 175, "The lit fire illuminates the room.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 20, 80, 180).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 4;
			r.incrementTurn = true;
			return true;
		}
		if (_doorRects[0].contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 35;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 2;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 5 && Common::Rect(230, 100, 280, 170).contains(x, y)) {
			GameState::room34Fire = 1;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 11 && Common::Rect(230, 100, 280, 160).contains(x, y)) {
			GameState::room34Fire = 0;
			GameState::wateringCan = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room34Fire != 0)
			g.drawAnimation("FPLACE2.PIX", "FPLACE1.PIX", 235, 93);
	}

};

// ----- room 35 — Kitchen -----
class Room35 : public Room {
public:
	Room35() : Room(
		1, 35,
		"Kitchen",
		"room035.pix",
		"The style in this kitchen is one of great mystery. It contains no stove or refrigerator, "
		"making it a mystery on how your aunt became a gourmet cook.",
		{
			Common::Rect(315, 140, 326, 151),
			Common::Rect(400, 170, 411, 181),
			Common::Rect(380, 195, 391, 206),
		},
		{
			Common::Rect(1, 20, 50, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(156, 34, 193, 75, "The fixture is from centuries ago.")
		POI(55, 61, 290, 110, "Some real quality made cabinetry. (Although, the hinges look a little rusty.)")
		POI(75, 112, 136, 169, "The sink is filled with dust and cobwebs and the faucet knob is labeled 'COLD.'")
		POI(140, 135, 290, 186, "There are millions of tiny cuts and scrapes engraved on the table's surface.")
		if (GameState::room35Cabinets != 1) POI(2, 62, 25, 186, "The doorway leads into the dining room.")
		if (GameState::room35Cabinets == 1 && GameState::key == 0) POI(10, 40, 60, 100, "This key is made of solid gold.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 160, 300, 180).contains(x, y) || _exitGlyphs[2].contains(x, y)) {
			r.targetRoom = 34;
			r.incrementTurn = true;
			return true;
		}
		if (_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 39;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 60;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(20, 20, 100, 100).contains(x, y) && GameState::room35KeyVisible == 1) {
			GameState::room35KeyVisible = 0;
			GameState::room35Cabinets = 2;
			GameState::key = 1;
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(50, 20, 150, 100).contains(x, y) && GameState::key == 0) {
			GameState::room35Cabinets = 1;
			GameState::room35KeyVisible = 1;
			r.graphicsReload = true;
			return true;
		}
		if (Common::Rect(50, 20, 150, 100).contains(x, y) && GameState::key == 1) {
			GameState::room35Cabinets = 2;
			GameState::room35KeyVisible = 0;
			r.graphicsReload = true;
			return true;
		}
		if (Common::Rect(150, 20, 300, 100).contains(x, y)) {
			GameState::room35Cabinets = 3;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool close(int x, int y, CommandResult &r) override {
		if (Common::Rect(20, 50, 150, 130).contains(x, y)) {
			GameState::room35Cabinets = 4;
			GameState::room35KeyVisible = 0;
			r.graphicsReload = true;
			return true;
		}
		if (Common::Rect(150, 50, 300, 130).contains(x, y)) {
			GameState::room35Cabinets = 5;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 0 && GameState::room35WaterValve == 0 && Common::Rect(50, 100, 120, 130).contains(x, y)) {
			GameState::room35WaterValve = 1;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 0 && GameState::room35WaterValve == 1 && Common::Rect(50, 100, 120, 130).contains(x, y)) {
			r.message = "The water won't shut off.";
			return true;
		}
		if (GameState::room35WaterValve == 1 && Common::Rect(50, 100, 100, 130).contains(x, y)) {
			GameState::wateringCan = 3;
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room35Cabinets == 1)
			g.drawSprite("CAB1KEY.PIX", 29, 51);
		if (GameState::room35Cabinets == 2)
			g.drawSprite("CAB1OPN.PIX", 29, 51);
		if (GameState::room35Cabinets == 3)
			g.drawSprite("CAB2OPN.PIX", 167, 52);
		if (GameState::room35Cabinets == 4)
			g.drawSprite("CAB1CLO.PIX", 28, 47);
		if (GameState::room35Cabinets == 5)
			g.drawSprite("CAB2CLO.PIX", 164, 52);
		if (GameState::room35WaterValve == 1)
			g.drawAnimation("WATER2.PIX", "WATER1.PIX", 93, 125);
	}

};

// ----- room 39 — Dining Room -----
class Room39 : public Room {
public:
	Room39() : Room(
		1, 39,
		"Dining Room",
		"room039.pix",
		"Memories of your aunt remind you of the haunting celebrations once held in this room. Strange "
		"sightings once seen from this glass window send shivers up your back as memories haunt you "
		"from long ago.",
		{
			Common::Rect(315, 140, 326, 151),
			Common::Rect(340, 195, 351, 206),
		},
		{
			Common::Rect(1, 20, 30, 180),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		if (GameState::room39PlatterCover == 0) POI(160, 100, 186, 117, "This shiny serving platter cover is the only thing that separates you from what might be FOOD!")
		POI(103, 97, 269, 180, "This solid wood table with matching chairs provided a meeting place at one time.")
		POI(229, 2, 290, 97, "A view of the cemetery is given through this window.")
		POI(80, 20, 204, 85, "The flags give a festive touch to this room.")
		POI(38, 60, 80, 146, "A 'middle age' knight statue stands in the dining room.")
		POI(2, 32, 21, 145, "This doorway leads into the Room of War.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 4;
			r.incrementTurn = true;
			return true;
		}
		if (Common::Rect(1, 160, 300, 180).contains(x, y) || _exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 35;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(150, 80, 200, 140).contains(x, y)) {
			r.message = "The serving platter seems to be secured to the table. Strange huh?";
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(150, 80, 200, 140).contains(x, y) && GameState::room39PlatterCover == 0) {
			GameState::room39PlatterCover = 1;
			r.graphicsReload = true;
			return true;
		}
		if (Common::Rect(150, 80, 200, 140).contains(x, y) && GameState::room39PlatterCover == 2) {
			GameState::room39PlatterCover = 3;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room39PlatterCover >= 2)
			g.drawSprite("GHOST4.PIX", 155, 24);
	}

};

// ----- room 40 — Hallway -----
class Room40 : public Room {
public:
	Room40() : Room(
		1, 40,
		"Hallway",
		"room040.pix",
		"This upstairs hallway provides access to four doors, of which behind each is unknown. The "
		"floorboards creak beneath your feet as you stand in decision of the door to be opened.",
		{
			Common::Rect(315, 140, 326, 151),
			Common::Rect(380, 140, 391, 151),
			Common::Rect(315, 175, 326, 186),
			Common::Rect(348, 195, 359, 206),
			Common::Rect(380, 175, 391, 186),
		},
		{
			Common::Rect(1, 20, 70, 160),
			Common::Rect(70, 20, 150, 160),
			Common::Rect(200, 20, 250, 160),
			Common::Rect(250, 20, 300, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		if (GameState::key < 3) POI(251, 25, 290, 173, "This door contains a padlock which is locked.")
		if (GameState::key == 3) POI(251, 25, 290, 173, "This door has been unlocked.")
		if (GameState::door40BackR == 0) POI(220, 36, 251, 137, "This door is closed.")
		if (GameState::door40BackR != 0) POI(220, 36, 251, 137, "This doorway leads into darkness.")
		if (GameState::door40BackL == 0) POI(73, 40, 109, 134, "This door is closed.")
		if (GameState::door40BackL != 0) POI(73, 40, 109, 134, "This doorway leads into a bedroom.")
		if (GameState::door40FrontL == 0) POI(17, 20, 68, 170, "Placed in the center of this closed door is the head of an animal of some sort.")
		if (GameState::door40FrontL != 0) POI(17, 20, 68, 170, "This doorway leads into darkness.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[2].contains(x, y))
			&& GameState::door40FrontL > 1
			&& GameState::bedroomSelect == 0) {
			r.targetRoom = 42;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[2].contains(x, y))
			&& GameState::door40FrontL > 1
			&& GameState::bedroomSelect == 1) {
			r.targetRoom = 43;
			r.incrementTurn = true;
			return true;
		}
		if (((_doorRects[0].contains(x, y) || _exitGlyphs[2].contains(x, y)) && GameState::door40FrontL == 0)
			|| ((_doorRects[1].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::door40BackL == 0)
			|| ((_doorRects[2].contains(x, y) || _exitGlyphs[1].contains(x, y)) && GameState::door40BackR == 0)
			|| ((_doorRects[3].contains(x, y) || _exitGlyphs[4].contains(x, y)) && GameState::door40FrontR == 0)) {
			r.message = Command::kGoMsgCantWalk;
			return true;
		}
		if ((_doorRects[1].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::door40BackL > 1) {
			r.targetRoom = 46;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[2].contains(x, y) || _exitGlyphs[1].contains(x, y)) && GameState::door40BackR > 1) {
			r.targetRoom = 52;
			r.incrementTurn = true;
			return true;
		}
		if ((_exitGlyphs[1].contains(x, y) && GameState::door40BackR > 1)
			|| (_exitGlyphs[2].contains(x, y) && GameState::door40FrontL > 1)) {
			r.message = Command::kGoMsgAlreadyOpen;
			return true;
		}
		if (_exitGlyphs[3].contains(x, y)) {
			r.targetRoom = 2;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[3].contains(x, y) || _exitGlyphs[4].contains(x, y)) && !(GameState::door40FrontR <= 0)) {
			r.targetRoom = 65;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (((Common::Rect(1, 20, 70, 160).contains(x, y) || Common::Rect(314, 169, 331, 181).contains(x, y)) && GameState::door40FrontL > 0)
			|| ((Common::Rect(70, 20, 150, 160).contains(x, y) || Common::Rect(314, 139, 331, 151).contains(x, y)) && GameState::door40BackL > 0)
			|| ((Common::Rect(200, 20, 250, 160).contains(x, y) || Common::Rect(379, 139, 391, 151).contains(x, y)) && GameState::door40BackR > 0)
			|| ((Common::Rect(250, 20, 300, 160).contains(x, y) || Common::Rect(379, 169, 391, 181).contains(x, y)) && GameState::door40FrontR > 0)) {
			r.message = "The door is already open!";
			return true;
		}
		if (Common::Rect(1, 20, 70, 160).contains(x, y) || Common::Rect(314, 169, 331, 181).contains(x, y)) {
			GameState::door40FrontL = 1;
			r.graphicsReload = true;
			GameState::door40FrontL += 1;
			return true;
		}
		if (Common::Rect(70, 20, 150, 160).contains(x, y) || Common::Rect(314, 139, 331, 151).contains(x, y)) {
			GameState::door40BackL = 1;
			r.graphicsReload = true;
			GameState::door40BackL += 1;
			return true;
		}
		if (Common::Rect(200, 20, 250, 160).contains(x, y) || Common::Rect(379, 139, 391, 151).contains(x, y)) {
			GameState::door40BackR = 1;
			r.graphicsReload = true;
			GameState::door40BackR += 1;
			return true;
		}
		if ((Common::Rect(250, 20, 300, 160).contains(x, y) || Common::Rect(379, 169, 391, 181).contains(x, y))
			&& GameState::key < 3) {
			r.message = "That door is locked!";
			return true;
		}
		if ((Common::Rect(250, 20, 300, 160).contains(x, y) || Common::Rect(379, 169, 391, 181).contains(x, y))
			&& GameState::key == 3) {
			GameState::door40FrontR = 1;
			r.graphicsReload = true;
			GameState::door40FrontR += 1;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 3 && GameState::key != 3 && (Common::Rect(250, 20, 300, 160).contains(x, y) || Common::Rect(379, 174, 391, 185).contains(x, y))) {
			GameState::key = 3;
			r.message = "The door is now unlocked.";
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::door40FrontL >= 1 && GameState::door40BackL == 0)
			g.drawSprite("D1OD2C.PIX", 19, 27);
		if (GameState::door40FrontL == 0 && GameState::door40BackL >= 1)
			g.drawSprite("D1CD2O.PIX", 19, 27);
		if (GameState::door40FrontL > 0 && GameState::door40BackL > 0)
			g.drawSprite("D1OD2O.PIX", 19, 27);
		if (GameState::door40FrontR == 0 && GameState::door40BackR >= 1)
			g.drawSprite("D3OD4C.PIX", 217, 30);
		if (GameState::door40FrontR >= 1 && GameState::door40BackR == 0)
			g.drawSprite("D3CD4O.PIX", 217, 30);
		if (GameState::door40FrontR > 0 && GameState::door40BackR > 0)
			g.drawSprite("D3OD4O.PIX", 217, 30);
	}

};

// ----- room 42 — Bedroom -----
class Room42 : public Room {
public:
	Room42() : Room(
		1, 42,
		"Bedroom",
		"room042.pix",
		"An antique closet stands in the middle of this ghostly room adding to its old english style "
		"decor. The walls are covered with paintings and pictures containing memories of your aunt and "
		"her friends.",
		{
			Common::Rect(315, 140, 326, 151),
			Common::Rect(340, 195, 351, 206),
		},
		{
			Common::Rect(1, 20, 70, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(256, 152, 290, 186, "There is nothing on the nightstand.")
		POI(222, 48, 236, 79, "This plaque contains a pressed leaf.")
		POI(206, 68, 222, 101, "This is a silhoutte of your aunt.")
		POI(116, 114, 290, 168, "The bed looks very soft.")
		POI(88, 53, 191, 148, "This antique closet must be worth a fortune.")
		POI(57, 148, 253, 186, "This looks like an contempory mosaic.")
		POI(38, 45, 64, 159, "This doorway leads into a bathroom.")
		POI(13, 54, 31, 101, "The picture resembles a ghost. Probably one of your aunt's friends.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::bathroomSelect == 0) {
			r.targetRoom = 44;
			r.incrementTurn = true;
			return true;
		}
		// Bug in the original version:
		// When the shower door is opened, the exit map leads to the room with the open shower
		// while clicking the door leads to the room with the closed shower. That bug is fixed here.
		// To restore original behaviour, remove the doorRect check from the line below.
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::bathroomSelect == 1) {
			r.targetRoom = 45;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 40;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(87, 51, 190, 150).contains(x, y)) {
			r.targetRoom = 43;
			GameState::bedroomSelect = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

};

// ----- room 43 — Bedroom -----
class Room43 : public Room {
public:
	Room43() : Room(
		1, 43,
		"Bedroom",
		"room043.pix",
		nullptr,
		{
			Common::Rect(315, 140, 326, 151),
			Common::Rect(340, 195, 351, 206),
		},
		{
			Common::Rect(1, 20, 70, 160),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(256, 152, 290, 186, "There is nothing on the nightstand.")
		POI(222, 48, 236, 79, "This plaque contains a pressed leaf.")
		POI(206, 68, 222, 101, "This is a silhoutte of your aunt.")
		POI(116, 114, 290, 168, "The bed looks very soft.")
		POI(57, 148, 253, 186, "This looks like an contempory mosaic.")
		POI(38, 45, 64, 159, "This doorway leads into a bathroom.")
		POI(13, 54, 31, 101, "The picture resembles a ghost. Probably one of your aunt's friends.")
		if (GameState::girlState != 1) POI(88, 53, 191, 148, "The antique closet is empty.")
		if (GameState::girlState == 1) POI(88, 53, 191, 148, "There is a dead girl inside this closet.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::bathroomSelect == 0) {
			r.targetRoom = 44;
			r.incrementTurn = true;
			return true;
		}
		// Bug in the original version:
		// When the shower door is opened, the exit map leads to the room with the open shower
		// while clicking the door leads to the room with the closed shower. That bug is fixed here.
		// To restore original behaviour, remove the doorRect check from the line below.
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::bathroomSelect == 1) {
			r.targetRoom = 45;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 40;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool close(int x, int y, CommandResult &r) override {
		if (Common::Rect(50, 20, 150, 160).contains(x, y)) {
			r.targetRoom = 42;
			GameState::bedroomSelect = 0;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::girlState == 1)
			g.drawSprite("GIRL.PIX", 91, 114);
	}

};

// ----- room 44 — Bathroom -----
class Room44 : public Room {
public:
	Room44() : Room(
		1, 44,
		"Bathroom",
		"room044.pix",
		"This bathroom contains a full size shower stall and a basin with a chrome faucet.The full "
		"moon casts its light through the open window onto the left side of the room, creating an eerie "
		"effect on the walls.",
		{
			Common::Rect(340, 195, 351, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(255, 40, 290, 114, "The moonlight shines through the window.")
		POI(182, 87, 240, 132, "This marble sink contains a faucet labeled 'COLD.'")
		POI(35, 33, 172, 173, "This shower probably hasn't been used in years.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (GameState::bedroomSelect == 0 && _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 42;
			r.incrementTurn = true;
			return true;
		}
		if (GameState::bedroomSelect == 1 && _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 43;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(20, 20, 150, 160).contains(x, y)) {
			r.targetRoom = 45;
			GameState::bathroomSelect = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 0 && GameState::room44Valve == 0 && Common::Rect(190, 80, 220, 110).contains(x, y)) {
			GameState::room44Valve = 1;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 0 && GameState::room44Valve == 1 && Common::Rect(190, 80, 220, 110).contains(x, y)) {
			r.message = "The water won't shut off.";
			return true;
		}
		if (GameState::selectedItem == 10 && GameState::room44Valve == 1 && Common::Rect(190, 80, 220, 110).contains(x, y)) {
			GameState::wateringCan = 3;
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room44Valve == 1)
			g.drawAnimation("WATER2.PIX", "WATER1.PIX", 209, 94);
	}

};

// ----- room 45 — Bathroom -----
class Room45 : public Room {
public:
	Room45() : Room(
		1, 45,
		"Bathroom",
		"room045.pix",
		nullptr,
		{
			Common::Rect(340, 195, 351, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(255, 40, 290, 114, "The moonlight shines through the window.")
		POI(182, 87, 240, 132, "This marble sink contains a faucet labeled 'COLD.'")
		POI(35, 33, 172, 173, "This shower probably hasn't been used in years.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (GameState::bedroomSelect == 0 && _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 42;
			r.incrementTurn = true;
			return true;
		}
		if (GameState::bedroomSelect == 1 && _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 43;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool close(int x, int y, CommandResult &r) override {
		if (Common::Rect(20, 20, 150, 160).contains(x, y)) {
			r.targetRoom = 44;
			GameState::bathroomSelect = 0;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 0 && GameState::room44Valve == 0 && Common::Rect(190, 80, 220, 110).contains(x, y)) {
			GameState::room44Valve = 1;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 0 && GameState::room44Valve == 1 && Common::Rect(190, 80, 220, 110).contains(x, y)) {
			r.message = "The water won't shut off.";
			return true;
		}
		if (GameState::selectedItem == 10 && GameState::room44Valve == 1 && Common::Rect(190, 80, 220, 110).contains(x, y)) {
			GameState::wateringCan = 3;
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		// see room 44
		if (GameState::room44Valve == 1)
			g.drawAnimation("WATER2.PIX", "WATER1.PIX", 209, 94);
	}

};

// ----- room 46 -----
class Room46 : public Room {
public:
	Room46() : Room(
		1, 46,
		nullptr,
		"room046.pix",
		"This antique bed provides evidence that this room is probably habited by a female. An "
		"antique mirror sits on a two drawer dresser located on the left side of the room. Strange "
		"paintings and pictures decorate the walls of family members unknown to you.",
		{
			Common::Rect(340, 195, 351, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(263, 47, 290, 96, "Just another one of your aunt's friends.")
		POI(91, 58, 242, 180, "This bed sure looks comfortable.")
		POI(2, 118, 81, 186, "This dresser contains two drawers.")
		if (GameState::room46Mirror == 0) POI(2, 56, 26, 125, "You look in the mirror only to find you haven't any reflection. The mirror is probably just not working today. (You hope!)")
		if (GameState::room46Mirror == 1) POI(2, 56, 26, 125, "The mirror is cracked.")
		if (GameState::room46DrawerB != 0) POI(12, 155, 65, 186, "This drawer is empty.")
		if (GameState::room46DrawerA != 0 && GameState::box == 0) POI(48, 135, 91, 174, "This drawer contains a box.")
		if (GameState::room46DrawerA != 0 && GameState::box != 0) POI(48, 135, 91, 174, "This drawer is empty.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 160, 300, 180).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 40;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(20, 80, 150, 160).contains(x, y) && GameState::box == 0 && GameState::room46DrawerB == 1) {
			GameState::box = 1;
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 80, 50, 180).contains(x, y)) {
			GameState::room46DrawerA = 1;
			r.graphicsReload = true;
			return true;
		}
		if (Common::Rect(49, 80, 100, 160).contains(x, y)) {
			GameState::room46DrawerB = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool close(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 80, 50, 180).contains(x, y) && GameState::room46DrawerA == 1) {
			GameState::room46DrawerA = 0;
			r.graphicsCounter = true;
			return true;
		}
		if (Common::Rect(49, 80, 100, 180).contains(x, y) && GameState::room46DrawerB == 1) {
			GameState::room46DrawerB = 0;
			r.graphicsCounter = true;
			return true;
		}
		return false;
	}

	bool hit(int x, int y, CommandResult &r) override {
		if (Common::Rect(2, 60, 50, 120).contains(x, y)) {
			GameState::room46Mirror = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 1 && Common::Rect(2, 60, 50, 120).contains(x, y)) {
			GameState::room46Mirror = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room46Mirror == 1)
			g.drawSprite("MIRROR.PIX", 2, 60);
		if (GameState::room46DrawerA == 1 && GameState::room46DrawerB == 0)
			g.drawSprite("DW2ODW1C.PIX", 2, 134);
		if (GameState::box > 0 && GameState::room46DrawerA == 1 && GameState::room46DrawerB == 1)
			g.drawSprite("DW2ODW1O.PIX", 2, 134);
		if (GameState::box == 0 && GameState::room46DrawerA == 1 && GameState::room46DrawerB == 1)
			g.drawSprite("DW2OBOX.PIX", 2, 134);
		if (GameState::box > 0 && GameState::room46DrawerA == 0 && GameState::room46DrawerB == 1)
			g.drawSprite("DW2CDW1O.PIX", 2, 134);
		if (GameState::box == 0 && GameState::room46DrawerA == 0 && GameState::room46DrawerB == 1)
			g.drawSprite("DW2CBOX.PIX", 2, 134);
	}

};

// ----- room 49 — Laboratory -----
class Room49 : public Room {
public:
	Room49() : Room(
		1, 49,
		"Laboratory",
		"room049.pix",
		"In this room is where your aunt performed her experiments of the unknown. A roomfilled with "
		"ideas and dreams of mystery and terror. A glass testtube stands a-  bove a container which "
		"houses a candle.",
		{
			Common::Rect(340, 195, 351, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(240, 91, 272, 109, "The filer is empty.")
		POI(210, 31, 290, 91, "This white lab coat is covered with blood.")
		POI(193, 32, 210, 41, "A white lab coat hangs from this coat rack.")
		POI(153, 69, 210, 110, "An inch of dust lays on the top of this computer.")
		POI(184, 117, 201, 127, "The computer is 'plugged' into an outlet.")
		POI(135, 102, 196, 172, "This chair is made from solid oak.")
		POI(116, 48, 145, 83, "This is a letter from the board of education requesting that your aunt teach chemistry next fall at the local high school.")
		POI(77, 86, 118, 112, "It's dot matrix printer complete with perforated printer paper.")
		POI(68, 38, 97, 71, "A plaque issued to your aunt, by the National Witchcraft Association, rewarding her for achieving excellence in the field of Magic.")
		POI(33, 122, 64, 170, "This stand holds a testtub over a candle.")
		POI(2, 41, 39, 67, "A dead mouse lies inside the cage.")
		if (GameState::fileCabinetExamine == 0) POI(235, 104, 290, 179, "This file cabinet looks new.")
		if (GameState::fileCabinetExamine == 1) POI(210, 104, 290, 179, "The open file cabinet is empty.")
		if (GameState::room49Ttube == 0) POI(65, 120, 80, 147, "The testtube contains a red liquid.")
		if (GameState::room49Ttube == 1) POI(68, 120, 80, 147, "The testtube contains a green liquid.")
		if (GameState::room49Candle == 0) POI(68, 147, 86, 169, "The candle is unlit.")
		if (GameState::room49Candle != 0) POI(67, 147, 86, 169, "The candle is lit.")
		// computer (access-code dialog)
		if (GameState::commandMode == 2 && Common::Rect(153, 69, 210, 110).contains(x, y)) {
			GameState::commandMode = 0;
			r.special = kExSpecialAccessCode;
			return true;
		}
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 33;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(220, 80, 300, 160).contains(x, y)) {
			GameState::room49Trap = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 7 && GameState::room49Ttube == 0 && Common::Rect(60, 127, 100, 150).contains(x, y)) {
			GameState::dropper = 3;
			r.message = "The dropper is filled with red liquid.";
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 7 && GameState::room49Candle == 1 && GameState::room49Ttube == 1 && Common::Rect(60, 127, 100, 150).contains(x, y)) {
			GameState::dropper = 5;
			r.message = "The dropper is filled with green liquid.";
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 5 && Common::Rect(60, 140, 120, 180).contains(x, y)) {
			GameState::room49Candle = 1;
			r.clearMessage = true;
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 11 && Common::Rect(60, 140, 120, 180).contains(x, y)) {
			GameState::room49Candle = 0;
			GameState::wateringCan = 1;
			GameState::room49Ttube = 0;
			r.clearMessage = true;
			GameState::selectedItem = 0;
			r.incrementTurn = true;
			return true;
		}
		if (GameState::selectedItem == 13 && GameState::room49Candle == 1 && Common::Rect(60, 127, 100, 150).contains(x, y)) {
			GameState::room49Ttube = 1;
			GameState::blossom = 0;
			r.message = "The liquid turns green.";
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		if (Common::Rect(153, 69, 210, 110).contains(x, y)) {
			GameState::commandMode = 2;
			r.chainExamine = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room49Trap == 1)
			g.drawSprite("SNAKE.PIX", 68, 56);
		if (GameState::room49Candle != 0)
			g.drawAnimation("LITFR2.PIX", "LITFIRE.PIX", 67, 140);
	}

	bool death() override {
		if (GameState::room49Trap == 1) {
			Sound::playLH1Sound(Sound::kVoiceDeath);
			return true;
		}
		return false;
	}

	const char *deathText() const override {
		return "It looks as though one of your strange aunt's experiments was trapped within the file cabinet. The large snake rewards your rescue by turning your head into a pin cushion with each strike to the head.";
	}

};

// ----- room 52 — Bedroom -----
class Room52 : public Room {
public:
	Room52() : Room(
		1, 52,
		"Bedroom",
		"room052.pix",
		"This room is probably the darkest room in the house. It contains a strange painting "
		"located above the bed, of which its lines are too hard to examine from this distance.",
		{
			Common::Rect(340, 195, 351, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(201, 68, 238, 106, "This dead plant once bloomed the rare Gi-Gi flower.")
		POI(101, 117, 206, 169, "You could sleep for days in this bed.")
		POI(55, 103, 245, 131, "The dresser contains several empty drawers.")
		POI(42, 138, 262, 186, "This rug is made from a heavy wool fabric.")
		POI(2, 45, 33, 116, "The window gives a complete view of the estate.")
		if (GameState::book == 0 && GameState::room52Painting == 1) POI(117, 46, 187, 93, "There is book inside a secret compartment behind the painting.")
		if (GameState::room52Painting == 0 && GameState::book == 0) POI(117, 46, 187, 93, "It is too hard to see what the painting is. It is covered with cobwebs and dust.")
		if (GameState::book != 0 || GameState::room52Painting == 1) POI(117, 46, 187, 93, "It is a painting of a forest.")
		if (GameState::room52Plant == 0) POI(65, 70, 91, 106, "This plant is almost dead.")
		if (GameState::room52Plant == 1) POI(65, 70, 91, 106, "This plant contains the rare Gi-Gi flower.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 40;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(59, 25, 100, 106).contains(x, y) && GameState::blossom == 0 && GameState::room52Plant == 1) {
			GameState::blossom = 1;
			GameState::inventoryChanged = 1;  // score event
			r.graphicsReload = true;
			return true;
		}
		if (Common::Rect(100, 45, 200, 80).contains(x, y) && GameState::room52Painting == 1) {
			GameState::room52Painting = 0;
			GameState::book = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(70, 100, 100, 130).contains(x, y)) {
			GameState::room52Drawer1 = 1;
			r.graphicsReload = true;
			GameState::room52Drawer1 += 1;
			return true;
		}
		if (Common::Rect(200, 100, 250, 120).contains(x, y) && GameState::room52Drawer3 == 0) {
			GameState::room52Drawer2 = 1;
			r.graphicsReload = true;
			GameState::room52Drawer2 += 1;
			return true;
		}
		if (Common::Rect(200, 119, 250, 130).contains(x, y) && GameState::room52Drawer2 == 0) {
			GameState::room52Drawer3 = 1;
			r.graphicsReload = true;
			GameState::room52Drawer3 += 1;
			return true;
		}
		return false;
	}

	bool close(int x, int y, CommandResult &r) override {
		if (Common::Rect(70, 100, 100, 130).contains(x, y) && GameState::room52Drawer1 > 0) {
			GameState::room52Drawer1 = 3;
			r.graphicsReload = true;
			GameState::room52Drawer1 = 0;
			return true;
		}
		if (Common::Rect(200, 100, 250, 130).contains(x, y) && GameState::room52Drawer2 > 0) {
			GameState::room52Drawer2 = 3;
			r.graphicsReload = true;
			GameState::room52Drawer2 = 0;
			return true;
		}
		if (Common::Rect(200, 119, 250, 130).contains(x, y) && GameState::room52Drawer3 > 0) {
			GameState::room52Drawer3 = 3;
			r.graphicsReload = true;
			GameState::room52Drawer3 = 0;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 11 && GameState::room52PlantWatered == 0 && Common::Rect(60, 70, 100, 106).contains(x, y)) {
			GameState::room52PlantWatered = 1;
			GameState::wateringCan = 1;
			r.message = "This plant sure was thirsty.";
			GameState::selectedItem = 0;
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 6 && GameState::book == 0 && GameState::room52Painting == 0 && Common::Rect(100, 50, 200, 80).contains(x, y)) {
			GameState::room52Painting = 1;
			GameState::selectedItem = 0;
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room52Drawer1 >= 1)
			g.drawSprite("DRAWER1.PIX", 56, 109);
		if (GameState::room52Drawer2 >= 1)
			g.drawSprite("DRAWER3.PIX", 203, 111);
		if (GameState::room52Drawer3 >= 1)
			g.drawSprite("DRAWER2.PIX", 201, 112);
		if (GameState::room52Plant == 1)
			g.drawSprite("PLANT.PIX", 59, 55);
		if (GameState::room52Painting == 1)
			g.drawSprite("PAINT.PIX", 101, 47);
	}

};

// ----- room 55 — Path -----
class Room55 : public Room {
public:
	Room55() : Room(
		1, 55,
		"Path",
		"room055.pix",
		"This is the grave of your late aunt. Her presense prevails the air around you, giving her "
		"grave an eerie ambience about it.",
		{
			Common::Rect(340, 195, 351, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(117, 101, 161, 144, "The headstone reads: Mrs. Hurst is gone and dead, she died asleep and in her bed. Her heir is here and will die too, before the night is over and thru...")
		POI(70, 145, 175, 180, "This firmly packed soil hides the unknown.")
		POI(2, 20, 145, 170, "Your aunt always said she wanted to be buried underneath an old oak tree.")
		if (GameState::room55Grave == 1) POI(70, 145, 175, 180, "The open grave reveals a closed box.")
		if (GameState::room55Grave == 2 && GameState::bone == 0) POI(70, 145, 175, 180, "There is an old bone inside the open box.")
		if (GameState::room55Grave == 2 && GameState::bone == 2) POI(70, 145, 175, 180, "The open box is empty.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(150, 160, 250, 180).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 29;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(91, 161, 129, 179).contains(x, y) && GameState::room55Grave == 2) {
			GameState::bone = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(64, 140, 170, 182).contains(x, y) && GameState::room55Grave == 1) {
			GameState::room55Grave = 2;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool close(int x, int y, CommandResult &r) override {
		if (Common::Rect(64, 140, 170, 182).contains(x, y) && GameState::room55Grave == 2) {
			GameState::room55Grave = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 12 && GameState::room55Grave == 0 && Common::Rect(60, 130, 177, 181).contains(x, y)) {
			GameState::room55Grave = 1;
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room55Grave == 1)
			g.drawSprite("GRVOPEN.PIX", 48, 145);
		if (GameState::room55Grave == 2)
			g.drawSprite("GRVBOX.PIX", 64, 154);
		if (GameState::room55Grave == 2 && GameState::bone == 0)
			g.drawSprite("GRVBONE.PIX", 99, 165);
	}

};

// ----- room 58 — Guest House -----
class Room58 : public Room {
public:
	Room58() : Room(
		1, 58,
		"Guest House",
		"room058.pix",
		"This room is filled with the odor of a wet dog and fresh mud. It is only obvious that the "
		"caretaker doesn't take as much pride in his home as he does in his holes.",
		{
			Common::Rect(380, 195, 391, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(210, 40, 225, 66, "Another one of your relatives.")
		POI(197, 59, 210, 89, "It's a picture of your aunt working in her garden.")
		POI(127, 114, 168, 138, "This nightstand is covered with dust.")
		POI(128, 142, 268, 186, "This rug is covered with dog hair.")
		POI(88, 46, 175, 83, "This painting shows real talent.")
		POI(31, 112, 127, 177, "This bed looks really dusty. You're tired, but not that tired!")
		POI(15, 51, 46, 108, "Looks like some kind of 'hick.' Probably another one of your relatives.")
		if (GameState::candle < 1) POI(146, 102, 161, 109, "It's a very dusty candle.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(150, 100, 250, 160).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 19;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(140, 100, 160, 120).contains(x, y) && GameState::candle == 0) {
			GameState::candle = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::candle == 0)
			g.drawSprite("RMCANDLE.PIX", 144, 103);
	}

};

// ----- room 60 — Pantry -----
class Room60 : public Room {
public:
	Room60() : Room(
		1, 60,
		"Pantry",
		"room060.pix",
		"Cobwebs cover the shelves of this dust bearing pantry. Its walls bare of wallpaper and its "
		"ceiling stained with dried water from the upstairs bathroom. The old tattered door is "
		"stuck, allowing the musty smell to escape into the prevailing air.",
		{
			Common::Rect(340, 195, 351, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		if (GameState::matches == 0) POI(1, 20, 300, 186, "Is your mind playing tricks on you or are these matches haunted...")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 160, 300, 180).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 35;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(100, 80, 200, 100).contains(x, y) && GameState::matches == 0) {
			GameState::matches = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::matches == 0)
			g.drawSlide("MATCHES.PIX", 90);
	}

};

// ----- room 63 — Bathroom -----
class Room63 : public Room {
public:
	Room63() : Room(
		1, 63,
		"Bathroom",
		"room063.pix",
		"A beautiful girl sits in a bathtub before you in horror. She screams and sinks below the "
		"water's surface. 'What are you doing in here? Can't a lady take a bath!' She says "
		"scoldingly. 'Please leave now!'",
		{
			Common::Rect(380, 195, 391, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(139, 63, 229, 72, "This shelf contains nothing but dust.")
		POI(77, 85, 213, 171, "It's not very polite to examine a naked girl in a hot tub very closely.")
		POI(2, 115, 65, 151, "This sink is made of marble.")
		if (GameState::towel == 0) POI(21, 63, 63, 84, "The towel rack contains a soft white fluffy towel.")
		if (GameState::towel != 0) POI(21, 63, 63, 84, "The towel rack is towelless.")		
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 8;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(20, 30, 100, 100).contains(x, y) && GameState::towel == 0) {
			GameState::towel = 1;
			GameState::inventoryChanged = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool speak(int x, int y, const Common::String &sentence, CommandResult &r) override {
		r.message = "'Get out!' Screams the girl.";
		return true;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 0 && GameState::room63Valve == 0 && Common::Rect(1, 110, 50, 130).contains(x, y)) {
			GameState::room63Valve = 1;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 0 && GameState::room63Valve == 1 && Common::Rect(1, 110, 50, 130).contains(x, y)) {
			r.message = "The water won't shut off.";
			return true;
		}
		if (GameState::selectedItem == 10 && GameState::room63Valve == 1 && Common::Rect(1, 110, 50, 130).contains(x, y)) {
			GameState::wateringCan = 3;
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::towel == 0)
			g.drawSprite("TOWEL.PIX", 32, 71);
		if (GameState::room63Valve == 1)
			g.drawAnimation("WATER2.PIX", "WATER1.PIX", 25, 123);
	}

};

// ----- room 65 — Stairs -----
class Room65 : public Room {
public:
	Room65() : Room(
		1, 65,
		"Stairs",
		"room065.pix",
		"This staircase leads up into darkness, believed to be the attic. There are foot-steps imprinted "
		"within the dust on the steps of the stairs.",
		{
			Common::Rect(380, 140, 391, 151),
			Common::Rect(380, 195, 391, 206),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(100, 20, 250, 160).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 8;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 40;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

};

// ----- room 69 — Attic -----
class Room69 : public Room {
public:
	Room69() : Room(
		1, 69,
		"Attic",
		"room069.pix",
		"This room contains a coffin covered with dust and cobwebs, in which a small stuffed animal "
		"sits on the coffin's lid. Strange paintings decor this room, showing just how strange your "
		"relatives were.",
		{
			Common::Rect(400, 140, 411, 151),
		},
		{
			Common::Rect(250, 20, 300, 180),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(267, 41, 290, 186, "This doorway leads into a cozy room.")
		POI(215, 46, 246, 86, "Who is this? Probably one of your relatives.")
		POI(38, 79, 88, 115, "Don't worry, it's stuffed! Some sort of rodent, perhaps.")
		POI(70, 39, 201, 101, "This large window gives a great view of the night sky.")
		POI(49, 103, 226, 147, "A large wooden coffin rests on a table in the center of the room. You wonder if... Na! There couldn't be. Well maybe?")
		POI(30, 139, 259, 186, "There is a large wooden coffin on this table, as if you hadn't noticed!")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::coffinLid == 0) {
			r.targetRoom = 8;
			r.incrementTurn = true;
			return true;
		}
		if ((_doorRects[0].contains(x, y) || _exitGlyphs[0].contains(x, y)) && GameState::coffinLid == 1) {
			r.targetRoom = 28;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool open(int x, int y, CommandResult &r) override {
		if (Common::Rect(50, 100, 250, 140).contains(x, y)) {
			GameState::coffinLid = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::coffinLid == 1)
			g.drawSprite("COFFIN.PIX", 38, 95);
	}

};

// ----- room 71 — Closet -----
class Room71 : public Room {
public:
	Room71() : Room(
		1, 71,
		"Closet",
		"room071.pix",
		"Several children's outfits hang from this closet rod, as a pair of children's shoes sit alone "
		"in the corner. Apparently someone was trying to hide something by boarding up a section of the "
		"wall.",
		{
			Common::Rect(360, 140, 371, 151),
			Common::Rect(360, 195, 371, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(220, 154, 251, 168, "The pair of children's shoes look very lonely.")
		POI(2, 57, 75, 131, "A complete wardrobe for a small child.")
		POI(2, 37, 290, 57, "The shelf contains nothing but a layer of dust.")
		if (GameState::room71Panel == 0) POI(86, 69, 187, 140, "Apparently someone was trying to hide something.")
		if (GameState::room71Panel == 1) POI(86, 69, 187, 140, "A secret passage, perhaps?")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if ((Common::Rect(1, 20, 300, 330).contains(x, y) || _exitGlyphs[0].contains(x, y))
			&& GameState::room71Panel == 1) {
			r.targetRoom = 73;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 16;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(1, 50, 150, 140).contains(x, y)) {
			r.message = "Since when did you wear a size 9 in childrens clothes?";
			return true;
		}
		if (Common::Rect(210, 140, 250, 180).contains(x, y)) {
			r.message = "Those shoes won't fit you! They're a size 5 in childrens.";
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 1 && GameState::room71Panel == 0 && Common::Rect(80, 80, 200, 140).contains(x, y)) {
			GameState::room71Panel = 1;
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::room71Panel == 1)
			g.drawSprite("BCRACKED.PIX", 81, 64);
	}

};

// ----- room 72 — Slab -----
class Room72 : public Room {
public:
	Room72() : Room(
		1, 72,
		"Slab",
		"room072.pix",
		"A slab of rock stands before you, as your passage way is halted by the surrounding moat. Deep "
		"crevices surround the entire slab, preventing your journey any further.",
		{
			Common::Rect(360, 140, 371, 151),
			Common::Rect(360, 195, 371, 206),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if ((Common::Rect(1, 20, 300, 160).contains(x, y) || _exitGlyphs[0].contains(x, y))
			&& GameState::magicWordsSpoken == 1) {
			r.targetRoom = 74;
			r.incrementTurn = true;
			return true;
		}
		if ((Common::Rect(1, 20, 300, 160).contains(x, y) || _exitGlyphs[0].contains(x, y))
			&& GameState::magicWordsSpoken == 0) {
			r.message = "It is too far to jump!";
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 73;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool speak(int x, int y, const Common::String &sentence, CommandResult &r) override {
		if (GameState::box == 2 && GameState::magicWordsSpoken != 1 && (sentence == "habacas ojeca misto" || sentence == "HABACAS OJECA MISTO")) {
			GameState::magicWordsSpoken = 1;
			GameState::inventoryChanged = 1;  // score event
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 9 && Common::Rect(1, 20, 300, 186).contains(x, y)) {
			GameState::dropper = 1;
			r.message = "You must get closer to reach the girl's lips.";
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::girlState == 2)
			g.drawSprite("GIRLLAY.PIX", 38, 109);
		if (GameState::girlState == 3)
			g.drawSprite("GIRLDEAD.PIX", 38, 109);
		if (GameState::magicWordsSpoken == 1)
			g.drawSprite("BOARD.PIX", 150, 162);
	}

	bool death() override {
		if (GameState::girlState == 3) {
			Sound::playLH1Sound(Sound::kVoiceDeath);
			return true;
		}
		return false;
	}

	const char *deathText() const override {
		return "Your tardiness has cost the life of your subject. You have failed your aunt's request. For shame!";
	}

};

// ----- room 73 — Passage -----
class Room73 : public Room {
public:
	Room73() : Room(
		1, 73,
		"Passage",
		"room073.pix",
		"The passage walls are illuminated by a small lit torch at the end of this dungeon. Greek "
		"pillars decor this passage way and large blocks of brick create thisancient hall of horror.",
		{
			Common::Rect(360, 140, 371, 151),
			Common::Rect(360, 195, 371, 206),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if (Common::Rect(100, 20, 250, 140).contains(x, y) || _exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 72;
			r.incrementTurn = true;
			return true;
		}
		if (_exitGlyphs[1].contains(x, y)) {
			r.targetRoom = 71;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		g.drawAnimation("PLIGHT2.PIX", "PLIGHT.PIX", 142, 80);
	}

};

// ----- room 74 — Slab -----
class Room74 : public Room {
public:
	Room74() : Room(
		1, 74,
		"Slab",
		"room074.pix",
		"The girl awaits your rescue as an obvious unknown substance has kidnapped and placed her here "
		"for reasons unknown.",
		{
			Common::Rect(400, 170, 411, 181),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 72;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool speak(int x, int y, const Common::String &sentence, CommandResult &r) override {
		r.message = "She can't hear you!";
		return true;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 9 && Common::Rect(1, 20, 300, 186).contains(x, y)) {
			GameState::girlSaved = 1;
			GameState::girlState = 4;
			GameState::dropper = 1;
			GameState::selectedItem = 0;
			GameState::inventoryChanged = 1;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::girlSaved == 1)
			g.drawSprite("GIRLEYES.PIX", 100, 82);
	}

};

// ----- room 75 — Dark Figure -----
class Room75 : public Room {
public:
	Room75() : Room(
		1, 75,
		"Dark Figure",
		"room075.pix",
		"The hooded figure lies in sleep as your view is unobstructed of the inside of the quaint "
		"little shack.",
		{
			Common::Rect(350, 195, 361, 206),
		}
	) {}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 10;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(230, 100, 300, 200).contains(x, y) && GameState::axe == 0) {
			GameState::axe = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::axe == 0)
			g.drawSprite("HOODAXE.PIX", 232, 99);
	}

};

// ----- room 76 -----
class Room76 : public Room {
public:
	Room76() : Room(
		1, 76,
		nullptr,
		"room076.pix",
		"This bathroom contains a very large hottub with a shelf above it and a basin on the left wall.",
		{
			Common::Rect(380, 195, 391, 206),
		}
	) {}

	bool examine(int x, int y, ExamineResult &r) override {
		POI(139, 63, 229, 72, "This shelf contains nothing but dust.")
		POI(77, 85, 213, 171, "The tub is filled with cold water.")
		POI(2, 115, 65, 151, "This sink is made of marble.")
		if (GameState::towel == 0) POI(21, 63, 63, 84, "The towel rack contains a soft white fluffy towel.")
		if (GameState::towel != 0) POI(21, 63, 63, 84, "The towel rack is towelless.")
		return false;
	}

	bool go(int x, int y, CommandResult &r) override {
		if (_exitGlyphs[0].contains(x, y)) {
			r.targetRoom = 8;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool take(int x, int y, CommandResult &r) override {
		if (Common::Rect(20, 30, 100, 100).contains(x, y) && GameState::towel == 0) {
			GameState::towel = 1;
			GameState::inventoryChanged = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 0 && GameState::room63Valve == 0 && Common::Rect(1, 110, 50, 130).contains(x, y)) {
			GameState::room63Valve = 1;
			r.graphicsReload = true;
			return true;
		}
		if (GameState::selectedItem == 0 && GameState::room63Valve == 1 && Common::Rect(1, 110, 50, 130).contains(x, y)) {
			r.message = "The water won't shut off.";
			return true;
		}
		if (GameState::selectedItem == 10 && GameState::room63Valve == 1 && Common::Rect(1, 110, 50, 130).contains(x, y)) {
			GameState::wateringCan = 3;
			GameState::selectedItem = 0;
			r.graphicsReload = true;
			return true;
		}
		return false;
	}

	void drawSprites(RoomGraphics &g) const override {
		if (GameState::towel == 0)
			g.drawSprite("TOWEL.PIX", 32, 71);
		// see room 63
		if (GameState::room63Valve == 1)
			g.drawAnimation("WATER2.PIX", "WATER1.PIX", 25, 123);
	}

};

// ----- room 77 — Hallway -----
class Room77 : public Room {
public:
	Room77() : Room(
		1, 77,
		"Hallway",
		"room077.pix",
		"A very angry-looking dog stands before you snarling and growling."
	) {}

	bool go(int x, int y, CommandResult &r) override {
		r.targetRoom = 78;
		r.incrementTurn = true;
		return true;
	}

	bool operate(int x, int y, CommandResult &r) override {
		if (GameState::selectedItem == 14 && Common::Rect(1, 20, 300, 186).contains(x, y)) {
			r.targetRoom = 9;
			GameState::selectedItem = 0;
			GameState::bone = 3;
			GameState::dog = 2;
			GameState::inventoryChanged = 1; // score event
			r.incrementTurn = true;
			return true;
		}
		if (GameState::selectedItem != 14 && Common::Rect(1, 20, 300, 186).contains(x, y)) {
			r.clearMessage = true;
			r.targetRoom = 78;
			GameState::inventoryChanged = 1;
			r.incrementTurn = true;
			return true;
		}
		return false;
	}

};

// ----- room 78 — Hallway -----
class Room78 : public Room {
public:
	Room78() : Room(
		1, 78,
		"Hallway",
		"room078.pix",
		"Your movement startles the dog as he jumps and rips your arm off. Blood rushes from your arm's "
		"socket and pours onto the floor. You watch your last glimpse of life of a dog holding your arm "
		"in its mouth."
	) {}

	bool death() override {
		Sound::playLH1Sound(Sound::kVoiceDeath);
		return true;
	}

};

// ----- room 79 — Nursery -----
class Room79 : public Room {
public:
	Room79() : Room(
		1, 79,
		"Nursery",
		"room079.pix",
		"The little girls are angered by the presence of an adult. One girl jumps at you with a sharp "
		"dagger and begins to stab continiously until the blood is drained from your body.				"
	) {}

	bool death() override {
		Sound::playLH1Sound(Sound::kVoiceDeath);
		return true;
	}

};

// One instance per room class, created on first use as a function-local
// static (no heap allocation, no static-init-order hazards) and registered
// under its room ID. IDs without a room are absent from the map.
template <typename T>
static T *roomInstance() {
	static T instance;
	return &instance;
}

static Common::HashMap<int, Room *> buildRoomRegistry() {
	Common::HashMap<int, Room *> m;
	m.setVal(0, roomInstance<Room0>());
	m.setVal(1, roomInstance<Room1>());
	m.setVal(2, roomInstance<Room2>());
	m.setVal(4, roomInstance<Room4>());
	m.setVal(6, roomInstance<Room6>());
	m.setVal(7, roomInstance<Room7>());
	m.setVal(8, roomInstance<Room8>());
	m.setVal(9, roomInstance<Room9>());
	m.setVal(10, roomInstance<Room10>());
	m.setVal(11, roomInstance<Room11>());
	m.setVal(12, roomInstance<Room12>());
	m.setVal(13, roomInstance<Room13>());
	m.setVal(14, roomInstance<Room14>());
	m.setVal(16, roomInstance<Room16>());
	m.setVal(19, roomInstance<Room19>());
	m.setVal(20, roomInstance<Room20>());
	m.setVal(21, roomInstance<Room21>());
	m.setVal(22, roomInstance<Room22>());
	m.setVal(23, roomInstance<Room23>());
	m.setVal(28, roomInstance<Room28>());
	m.setVal(29, roomInstance<Room29>());
	m.setVal(32, roomInstance<Room32>());
	m.setVal(33, roomInstance<Room33>());
	m.setVal(34, roomInstance<Room34>());
	m.setVal(35, roomInstance<Room35>());
	m.setVal(39, roomInstance<Room39>());
	m.setVal(40, roomInstance<Room40>());
	m.setVal(42, roomInstance<Room42>());
	m.setVal(43, roomInstance<Room43>());
	m.setVal(44, roomInstance<Room44>());
	m.setVal(45, roomInstance<Room45>());
	m.setVal(46, roomInstance<Room46>());
	m.setVal(49, roomInstance<Room49>());
	m.setVal(52, roomInstance<Room52>());
	m.setVal(55, roomInstance<Room55>());
	m.setVal(58, roomInstance<Room58>());
	m.setVal(60, roomInstance<Room60>());
	m.setVal(63, roomInstance<Room63>());
	m.setVal(65, roomInstance<Room65>());
	m.setVal(69, roomInstance<Room69>());
	m.setVal(71, roomInstance<Room71>());
	m.setVal(72, roomInstance<Room72>());
	m.setVal(73, roomInstance<Room73>());
	m.setVal(74, roomInstance<Room74>());
	m.setVal(75, roomInstance<Room75>());
	m.setVal(76, roomInstance<Room76>());
	m.setVal(77, roomInstance<Room77>());
	m.setVal(78, roomInstance<Room78>());
	m.setVal(79, roomInstance<Room79>());
	return m;
}

Room *getRoom(int id) {
	static const Common::HashMap<int, Room *> kRooms = buildRoomRegistry();
	return kRooms.contains(id) ? kRooms.getVal(id) : nullptr;
}

} // End of namespace Lasthalf
