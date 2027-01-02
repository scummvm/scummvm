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

#include "lasthalf/command.h"

#include "common/rect.h"

#include "lasthalf/gamestate.h"
#include "lasthalf/room.h"

namespace Lasthalf {

// ----- message texts -----

const char Command::kExamineFallback[] =
	"Try repositioning the cursor on an 'interesting' object.";

const char *const Command::kBookReaderPages[4] = {
	"BOOKMARK 1 (pg. 78): Red of liquid, heat of flame. Give a drop to become quite  tame.",
	"BOOKMARK 2 (pg. 121): Blossom green of sweet Gi-Gi. Add to red and heat up      thee.",
	"BOOKMARK 3 (pg. 158): Give a drop to girl soon dead. Blossom drop will raise herhead.",
	"BOOKMARK 4 (pg. 249): Secret lab just over there. Right behind the case of bare."
};
const char Command::kBookReaderPrompt[] = "Press T to turn to the next bookmark or Q to stop reading the book.";

// ----- access-code dialog texts -----

const char Command::kAccessCodePrompt[] = "Enter Access Code: ";
const char Command::kAccessCodeDenied[] = "Access Denied!";
const char Command::kAccessCodeSuccessLine1[] = "Potions spoil, mixtures leak. Save the girl or futures bleak. Girl so far and";
const char Command::kAccessCodeSuccessLine2[] = "yet so near, say these words to go over there: HABACAS OJECA MISTO.";
const char Command::kAccessCodeUpper[] = "EVARG";
const char Command::kAccessCodeLower[] = "evarg";

// ----- go-command messages -----

const char Command::kGoMsgCantWalk[] = "You can't walk through the door!";
const char Command::kGoMsgAlreadyOpen[] = "The door is already open!";
const char Command::kGoMsgReposition[] = "Reposition the cursor inside the exit box.";
const char Command::kGoMsgBounds[] = "That command can only be used within the view screen or exit box.";
const char Command::kGoMsgExitMap[] = "Refer to the exit map for all possible exits.";
const char Command::kSpeakPrompt[] = "Enter your sentence:";


static bool examineGlobal(GameState &gs, int x, int y, ExamineResult &r) {
	// Boundary check: fires when the cursor
	// is outside both the view screen and the inventory box — no lower y bound in original.
	if (!((Common::Rect(300, 2, 450, 110).contains(x, y)) || (Common::Rect(1, 20, 300, 180).contains(x, y)))) {
		r.reply = "That command can only be used within the view screen or inventory box.";
		return true;
	}
	
	if (Common::Rect(345, 45, 400, 70).contains(x, y) && gs.axe == 2) {
		r.reply = "This axe is made from the finest steel.";
		return true;
	}
	if (gs.examineInvFlag == 0)
	{
		// Examining inventory items
		if (Common::Rect(325, 25, 350, 50).contains(x, y) && gs.box == 2) {
			r.reply = "The box is locked.";
			return true;
		}
		
		if (Common::Rect(315, 65, 325, 75).contains(x, y) && gs.key > 1) {
			r.reply = "The key is made of solid gold.";
			return true;
		}
		
		if (Common::Rect(380, 25, 420, 55).contains(x, y) && gs.matches == 2) {
			r.reply = "The box of matches is closed.";
			return true;
		}
		
		if (Common::Rect(380, 25, 420, 55).contains(x, y) && gs.matches == 4) {
			r.reply = "The box of matches is open.";
			return true;
		}
		
		if (Common::Rect(390, 70, 420, 100).contains(x, y) && gs.towel == 2) {
			r.reply = "This is a fluffy white towel.";
			return true;
		}
		
		if (Common::Rect(405, 100, 430, 110).contains(x, y) && gs.dropper == 2) {
			r.reply = "The dropper is empty.";
			return true;
		}
		
		if (Common::Rect(405, 100, 430, 110).contains(x, y) && gs.dropper == 4) {
			r.reply = "The dropper is filled with a red liquid.";
			return true;
		}
		
		if (Common::Rect(405, 100, 430, 110).contains(x, y) && gs.dropper == 6) {
			r.reply = "The dropper is filled with a green liquid.";
			return true;
		}
		
		if (Common::Rect(425, 20, 450, 35).contains(x, y) && gs.bone == 2) {
			r.reply = "It's a bone!";
			return true;
		}
		
		if (Common::Rect(405, 25, 450, 100).contains(x, y) && gs.shovel == 2) {
			r.reply = "The shovel is covered with fresh dirt.";
			return true;
		}
		
		if (Common::Rect(300, 80, 330, 110).contains(x, y) && gs.book == 2) {
			r.reply = "The outside of this book looks real old.";
			return true;
		}
		
		if (Common::Rect(300, 80, 600, 110).contains(x, y) && gs.book == 4) {
			r.reply = "The book contains many spells, and hocas pocas nonsense. The second paragraph   from the bottom contains some sort of riddle.\n\nCode for girl you must save, mirror image of the GRAVE.";
			return true;
		}
		
		if (Common::Rect(300, 20, 600, 40).contains(x, y) && gs.blossom == 2) {
			r.reply = "This is the rare Gi-Gi blossom.";
			return true;
		}
	}
	return false;
}

void Command::runExamine(GameState &gs, Room *room, int x, int y, ExamineResult &r) {
	r.reply = nullptr;
	r.special = kExSpecialNone;

	// Global entries first (boundary check, then inventory box). Equivalent to
	// the original order because room hotspots (x < 300) and inventory
	// hotspots (x > 300) never overlap.
	if (examineGlobal(gs, x, y, r))
		return;

	// Room-specific entries: implemented by the current room's class
	// examine() method (rooms.cpp).
	if (room && room->examine(x, y, r))
		return;

	// No entry matched
	r.reply = kExamineFallback;
}

void Command::runGo(GameState &, Room *room, int x, int y, CommandResult &r) {
	r.message = nullptr;
	r.targetRoom = -1;
	r.incrementTurn = false;
	r.graphicsReload = false;
	r.graphicsCounter = false;
	r.clearMessage = false;
	r.chainExamine = false;

	// Room-specific exits first. Implemented by the current room's class go() method.
	if (room && room->go(x, y, r))
		return;

	if (y > 120 && y < 210 && x < 450 && x > 300) {
		r.message = kGoMsgReposition;
		return;
	}
	if ((y > 1 && x > 280) || (y > 180 && x < 280 && x > 1)) {
		r.message = kGoMsgBounds;
		return;
	}
	r.message = kGoMsgExitMap;
}

void Command::runTake(GameState &, Room *room, int x, int y, CommandResult &r) {
	r.message = nullptr;
	r.targetRoom = -1;
	r.incrementTurn = false;
	r.graphicsReload = false;
	r.graphicsCounter = false;
	r.clearMessage = false;
	r.chainExamine = false;

	if (room && room->take(x, y, r))
		return;

	// No rule matched: original fallback, back
	// to the main loop (no turn increment).
	r.message = "You can't take that!";
}

// Global open rules: inventory
// panel hotspots — the box, the matchbox and the book. Evaluated before
// the room rules.
static bool openGlobal(GameState &gs, int x, int y, CommandResult &r) {
	if (Common::Rect(325, 25, 355, 55).contains(x, y) && gs.box == 2) {
		r.message = "The box is locked!";
		return true;
	}
	if (Common::Rect(380, 25, 410, 55).contains(x, y) && gs.matches == 2) {
		gs.matches = 3;
		r.graphicsReload = true;
		return true;
	}
	if (Common::Rect(300, 80, 330, 110).contains(x, y) && gs.book == 2) {
		gs.book = 3;
		r.graphicsReload = true;
		return true;
	}
	return false;
}

void Command::runOpen(GameState &gs, Room *room, int x, int y, CommandResult &r) {
	r.message = nullptr;
	r.targetRoom = -1;
	r.incrementTurn = false;
	r.graphicsReload = false;
	r.graphicsCounter = false;
	r.clearMessage = false;
	r.chainExamine = false;

	if (openGlobal(gs, x, y, r))
		return;

	if (room && room->open(x, y, r))
		return;

	// No rule matched: original fallback, back
	// to the main loop (no turn increment).
	r.message = "You can't open that!";
}

// Global close rules:
// inventory panel hotspots — the matchbox and the book. Evaluated
// before the room rules
static bool closeGlobal(GameState &gs, int x, int y, CommandResult &r) {
	// lm0xc83e
	if (Common::Rect(380, 25, 410, 55).contains(x, y) && gs.matches == 4) {
		gs.matches = 1;
		r.graphicsReload = true;
		return true;
	}
	// lm0xc89d
	if (Common::Rect(300, 80, 330, 110).contains(x, y) && gs.book == 4) {
		gs.book = 1;
		r.graphicsReload = true;
		return true;
	}
	return false;
}

void Command::runClose(GameState &gs, Room *room, int x, int y, CommandResult &r) {
	r.message = nullptr;
	r.targetRoom = -1;
	r.incrementTurn = false;
	r.graphicsReload = false;
	r.graphicsCounter = false;
	r.clearMessage = false;
	r.chainExamine = false;

	if (closeGlobal(gs, x, y, r))
		return;

	if (room && room->close(x, y, r))
		return;

	// No rule matched: original fallback, back
	// to the main loop (no turn increment).
	r.message = "You can't close that!";
}

// Global hit rule: boundary check (the cursor is outside the view screen).
static bool hitGlobal(int x, int y, CommandResult &r) {
	// lm0xeaaa
	if (!Common::Rect(1, 20, 300, 180).contains(x, y)) {
		r.message = "That command can only be used within the view screen.";
		return true;
	}
	return false;
}

void Command::runHit(GameState &, Room *room, int x, int y, CommandResult &r) {
	r.message = nullptr;
	r.targetRoom = -1;
	r.incrementTurn = false;
	r.graphicsReload = false;
	r.graphicsCounter = false;
	r.clearMessage = false;
	r.chainExamine = false;

	if (hitGlobal(x, y, r))
		return;

	// Original engine: the message window is cleared before the room rules run,
	// even when the matching rule prints nothing. Preserved here for completeness.
	r.clearMessage = true;

	if (room && room->hit(x, y, r))
		return;

	// No rule matched: original fallback, back
	// to the main loop (no turn increment).
	r.message = "Nothing was damaged.";
}

// Original speak handler entry: the cursor must be inside
// the view screen — outside, the boundary message is shown and no
// sentence prompt follows. Returns true when the message was set.
bool Command::speakBoundary(int x, int y, CommandResult &r) {
	// lm0xe866
	if (!Common::Rect(1, 20, 300, 180).contains(x, y)) {
		r.message = "That command can only be used within the view screen.";
		return true;
	}
	return false;
}

// Silence check: an empty or single-space sentence is
// "(Silence is spoken.)" — evaluated before the room rules.
static bool speakGlobal(const Common::String &sentence, CommandResult &r) {
	if ((sentence.empty() || sentence == " ")) {
		r.message = "(Silence is spoken.)";
		return true;
	}
	return false;
}

void Command::runSpeak(GameState &, Room *room, int x, int y, const Common::String &sentence, CommandResult &r) {
	r.message = nullptr;
	r.targetRoom = -1;
	r.incrementTurn = false;
	r.graphicsReload = false;
	r.graphicsCounter = false;
	r.clearMessage = false;
	r.chainExamine = false;

	if (speakGlobal(sentence, r))
		return;

	if (room && room->speak(x, y, sentence, r))
		return;

	// No rule matched: original fallback, back
	// to the main loop (no turn increment).
	r.message = "Your words go on un-noticed.";
}

// ----- operate command -----
// Two-phase command: phase 1 selects an inventory item by clicking its
// panel slot (selectedItem = item ID, prompt printed); phase 2 uses the
// selected item on a scene hotspot, another panel slot, or nothing. The
// selection persists across clicks while Operate stays armed.
// Scan order preserved from the original engine

// Item names by selectedItem ID 
static const char *const kOperateItemNames[19] = {
	nullptr,	// 0 = no item selected
	"AXE",
	"BOX",
	"KEY",
	"BOX OF MATCHES",
	"MATCH",
	"TOWEL",
	"DROPPER",
	"DROPPER WITH RED LIQUID",
	"DROPPER WITH GREEN LIQUID",
	"EMPTY WATER CAN",
	"FILLED WATER CAN",
	"SHOVEL",
	"GI-GI BLOSSOM",
	"BONE",
	"BOOK",
	"OPEN BOOK",
	"UNLIT CANDLE",
	"LIT CANDLE",
};

// Selection prompt per item
static const char *const kOperateSelectPrompt[19] = {
	nullptr,	// 0 = no item selected
	"Click on the object you wish to use the AXE on.",
	"Click on the object you wish to use the BOX on.",
	"Click on the object you wish to use the KEY on.",
	"Click on the object you wish to use the BOX OF MATCHES on.",
	"Click on the object you wish to use the MATCH on.",
	"Click on the object you wish to use the TOWEL on.",
	"Click on the object you wish to use the DROPPER on.",
	"Click on the object you wish to use the DROPPER WITH RED LIQUID on.",
	"Click on the object you wish to use the DROPPER WITH GREEN LIQUID on.",
	"Click on the object you wish to use the EMPTY WATER CAN on.",
	"Click on the object you wish to use the FILLED WATER CAN on.",
	"Click on the object you wish to use the SHOVEL on.",
	"Click on the object you wish to use the GI-GI BLOSSOM on.",
	"Click on the object you wish to use the BONE on.",
	"Click on the object you wish to use the BOOK on.",
	"Click on the object you wish to use the OPEN BOOK on.",
	"Click on the object you wish to use the UNLIT CANDLE on.",
	"Click on the object you wish to use the LIT CANDLE on.",
};

// Tail message per item 
static const char *const kOperateNothingHappened[19] = {
	nullptr,	// 0 = no item selected
	"Nothing happened when you used the AXE on that!",
	"Nothing happened when you used the BOX on that!",
	"Nothing happened when you used the KEY on that!",
	"Nothing happened when you used the BOX OF MATCHES on that!",
	"Nothing happened when you used the MATCH on that!",
	"Nothing happened when you used the TOWEL on that!",
	"Nothing happened when you used the DROPPER on that!",
	"Nothing happened when you used the DROPPER WITH RED LIQUID on that!",
	"Nothing happened when you used the DROPPER WITH GREEN LIQUID on that!",
	"Nothing happened when you used the EMPTY WATER CAN on that!",
	"Nothing happened when you used the FILLED WATER CAN on that!",
	"Nothing happened when you used the SHOVEL on that!",
	"Nothing happened when you used the GI-GI BLOSSOM on that!",
	"Nothing happened when you used the BONE on that!",
	"Nothing happened when you used the BOOK on that!",
	"Nothing happened when you used the OPEN BOOK on that!",
	"Nothing happened when you used the UNLIT CANDLE on that!",
	"Nothing happened when you used the LIT CANDLE on that!",
};

// Operate handler tail, reached when no rule matched.
// Prints the appropriate message.
static void operateTail(GameState &gs, CommandResult &r) {
	if (gs.selectedItem == 0) {
		r.message = "Nothing happened!";
		return;
	}
	const int id = gs.selectedItem;
	r.message = (id >= 1 && id <= 18) ? kOperateNothingHappened[id] : "Nothing happened!";
	gs.selectedItem = 0;
}

void Command::runOperate(GameState &gs, Room *room, int x, int y, CommandResult &r) {
	r.message = nullptr;
	r.targetRoom = -1;
	r.incrementTurn = false;
	r.graphicsReload = false;
	r.graphicsCounter = false;
	r.clearMessage = false;
	r.chainExamine = false;

	// with a liquid dropper selected the original engine
	// clears the message window and prints "The dropper is empty."
	// then proceeds to the room rules
	if (gs.selectedItem == 8 || gs.selectedItem == 9)
		r.message = "The dropper is empty.";

	// Room rules: the current room's class operate() method
	if (room && room->operate(x, y, r))
		return;

	// spill rule: liquid dropper selected, no room rule matched —
	// the liquid is spent
	if (gs.selectedItem == 8 || gs.selectedItem == 9) {
		gs.dropper = 1;
		gs.selectedItem = 0;
		r.graphicsReload = true;
		return;
	}

	// spill rule: filled water can selected, no room rule
	// matched — the water is poured out
	if (gs.selectedItem == 11) {
		gs.wateringCan = 1;
		gs.selectedItem = 0;
		r.message = "The water can is empty.";
		r.graphicsReload = true;
		return;
	}

	// panel boundary: clicking outside the inventory panel jumps to the end
	if (!Common::Rect(300, 20, 450, 110).contains(x, y)) {
		operateTail(gs, r);
		return;
	}

	// carry check
	if (gs.axe == 0 && gs.key == 0 && gs.box == 0 &&
	    gs.matches == 0 && gs.wateringCan == 0 && gs.candle == 0 &&
	    gs.towel == 0 && gs.dropper == 0 && gs.shovel == 0 &&
	    gs.blossom == 0 && gs.bone == 0) {
		r.message = "You aren't carrying anything!";
		return;
	}

	// inventory item selection rules
	if (gs.selectedItem == 0) {
		if (Common::Rect(345, 45, 400, 70).contains(x, y) && gs.axe == 2) {
			gs.selectedItem = 1;
			r.message = kOperateSelectPrompt[1];
			return;
		}
		if (Common::Rect(325, 25, 350, 50).contains(x, y) && gs.box == 2) {
			gs.selectedItem = 2;
			r.message = kOperateSelectPrompt[2];
			return;
		}
		if (Common::Rect(315, 65, 325, 81).contains(x, y) && gs.key > 1) {
			gs.selectedItem = 3;
			r.message = kOperateSelectPrompt[3];
			return;
		}
		if (Common::Rect(380, 25, 410, 55).contains(x, y) && gs.matches == 2) {
			gs.selectedItem = 4;
			r.message = kOperateSelectPrompt[4];
			return;
		}
		if (Common::Rect(380, 25, 410, 55).contains(x, y) && gs.matches == 4) {
			gs.selectedItem = 5;
			r.message = kOperateSelectPrompt[5];
			return;
		}
		if (Common::Rect(325, 75, 350, 100).contains(x, y) && gs.candle == 2) {
			gs.selectedItem = 17;
			r.message = kOperateSelectPrompt[17];
			return;
		}
		if (Common::Rect(325, 75, 350, 100).contains(x, y) && gs.candle == 4) {
			gs.selectedItem = 18;
			r.message = kOperateSelectPrompt[18];
			return;
		}
		if (Common::Rect(390, 65, 425, 92).contains(x, y) && gs.towel == 2) {
			gs.selectedItem = 6;
			r.message = kOperateSelectPrompt[6];
			return;
		}
		if (Common::Rect(400, 91, 430, 110).contains(x, y) && gs.dropper == 2) {
			gs.selectedItem = 7;
			r.message = kOperateSelectPrompt[7];
			return;
		}
		if (Common::Rect(400, 91, 430, 110).contains(x, y) && gs.dropper == 4) {
			gs.selectedItem = 8;
			r.message = kOperateSelectPrompt[8];
			return;
		}
		if (Common::Rect(400, 91, 430, 110).contains(x, y) && gs.dropper == 6) {
			gs.selectedItem = 9;
			r.message = kOperateSelectPrompt[9];
			return;
		}
		if (Common::Rect(360, 80, 400, 100).contains(x, y) && gs.wateringCan == 2) {
			gs.selectedItem = 10;
			r.message = kOperateSelectPrompt[10];
			return;
		}
		if (Common::Rect(360, 80, 400, 100).contains(x, y) && gs.wateringCan == 4) {
			gs.selectedItem = 11;
			r.message = kOperateSelectPrompt[11];
			return;
		}
		if (Common::Rect(300, 88, 340, 110).contains(x, y) && gs.book == 2) {
			gs.selectedItem = 15;
			r.message = kOperateSelectPrompt[15];
			return;
		}
		if (Common::Rect(300, 88, 340, 110).contains(x, y) && gs.book == 4) {
			gs.selectedItem = 16;
			r.message = kOperateSelectPrompt[16];
			return;
		}
		if (Common::Rect(430, 20, 450, 40).contains(x, y) && gs.bone == 2) {
			gs.selectedItem = 14;
			r.message = kOperateSelectPrompt[14];
			return;
		}
		if (Common::Rect(420, 25, 450, 100).contains(x, y) && gs.shovel == 2) {
			gs.selectedItem = 12;
			r.message = kOperateSelectPrompt[12];
			return;
		}
		if (Common::Rect(300, 20, 320, 40).contains(x, y) && gs.blossom == 2) {
			gs.selectedItem = 13;
			r.message = kOperateSelectPrompt[13];
			return;
		}
	}

	// item-on-item rules
	if (gs.selectedItem == 1 && Common::Rect(330, 25, 350, 50).contains(x, y)) {
		r.message = "The axe didn't damage the box.";
		gs.selectedItem = 0;
		return;
	}
	if (gs.selectedItem == 3 && Common::Rect(325, 25, 350, 50).contains(x, y)) {
		r.message = "The key doesn't unlock the box.";
		gs.selectedItem = 0;
		return;
	}
	if (gs.selectedItem == 4 && Common::Rect(325, 75, 350, 90).contains(x, y)) {
		r.message = "The box does nothing to the candle.";
		gs.selectedItem = 0;
		return;
	}
	if (gs.selectedItem == 5 && Common::Rect(325, 75, 350, 100).contains(x, y)) {
		r.message = "The match lights the candle.";
		gs.selectedItem = 0;
		gs.candle = 3;
		r.incrementTurn = true;
		return;
	}

	// no rule matched
	operateTail(gs, r);
}

} // End of namespace Lasthalf
