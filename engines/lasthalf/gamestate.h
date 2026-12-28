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

#ifndef LASTHALF_GAMESTATE_H
#define LASTHALF_GAMESTATE_H

#include "common/scummsys.h"

namespace Common { class Serializer; }

namespace Lasthalf {

/**
 * GameState — all mutable game state, held as static class members.
 * Also manages the inventory.
 */
class GameState {
public:
	// ----- Flow / identity -----
	static int32 currentRoom;	// current room ID
	static int32 cursorX;	    // cursor X (screen pixels, clamped to [2,600])
	static int32 cursorY;	    // cursor Y (screen pixels, clamped to [2,330])
	static int32 turnCounter;	// turn counter (one per action, drives the timed events at turns 40/100/150/1000)
	static int32 scoreCount;	// score counter = number of dollar bills drawn
	static int32 commandMode;	// command mode: 0=examine, 1=load game, 2=computer access-code dialog (set by the room-49 operate rule)

	// ----- Doors and passages -----
	// For doors: 0=closed, Opening sets 1, drawing function increments to 2.
	// Sprite drawing checks for >1 - this is a quirk of the original engine,
	// does not really make sense here but it's kept to mirror original behaviour.
	static int32 doorFront;	        // room 1 (Porch) front door
	static int32 doorEntranceHall;	// room 2 (Entrance Hall) door
	static int32 door40FrontL;	// room 40 animal-head door
	static int32 door40BackL;	// room 40 bedroom door
	static int32 door40BackR;	// room 40 third door
	static int32 door40FrontR;	// room 40 padlocked door
	static int32 door14Right;	// room 14 termite-infested door
	static int32 door14Back;	// room 14 tarnished-hinges door
	static int32 doorGarden;	// garden door
	static int32 doorGuestHouse; // room 19 (Guest House) door
	static int32 doorAttic;	// room 8 (Attic) door
	static int32 coffinLid;	// room 69 (nice!) coffin lid (not nice)
	static int32 bedroomSelect;	// switches bedroom 42 (0) vs 43 (1) behind room40 door
	static int32 bathroomSelect;	// selects bathroom 44 (0) vs 45 (1)
	static int32 studySelect;	// selects study 32 (0/1) vs 33 (2) behind the room14 door

	// ----- Characters -----
	static int32 girlState;	        // girl state:
	   								// 0=alive in room 63
	  								// 1=screamed (turn 40; appears in the room 43 closet)
									// 2=dead on the slab (turn 100; room 72)
									// 3=tardy (turn 1000; entering room 72 -> death)
									// 4=saved (green liquid)
	static int32 magicWordsSpoken;	// magic words spoken in room 72: 1=spoken
	static int32 girlSaved;			// green liquid administered: 1=saved
	static int32 dog;				// dog state: 0=none, 1=barking, 2=fed
	static int32 caretaker;			// caretaker state: 0=digging, else gone
	static int32 caretakerBeheaded;	// room 21 caretaker: 0=alive, 1=beheaded
	static int32 caretakerSpeakCounter;	// speak-attempt counter caretaker (1="Huh? Speak up!", 2="What? I can't hear a word you said.")
	static int32 twins;				// room 16 twins: 1=present, 0=gone

	// ----- Inventory items (slot state machine: 0=not picked up, 1=taken, 2=in inventory; 3/5=pending, 4/6=variant) -----
	static int32 axe;
	static int32 box;
	static int32 key;	// 3=used
	static int32 matches;	// 3=open-pending, 4=open
	static int32 candle;	// 2=in inventory unlit, 3=lit-pending, 4=lit
	static int32 towel;
	static int32 dropper;	// 2=empty, 3=red-pending, 4=red liquid, 5=green-pending, 6=green liquid
	static int32 wateringCan;	// 2=in inventory empty, 3=filled-pending, 4=full
	static int32 book;	// 2=in inventory closed, 3=open-pending, 4=open
	static int32 bone;
	static int32 shovel;
	static int32 blossom;
	static int32 inventoryChanged;	// score trigger flag, set by scoring actions

	// ----- Room features and puzzle state -----
	static int32 room39PlatterCover;	// 0x18de — room 39 serving platter cover: 0=on, 1=off (ghost event), 2=ghost event stage 2
	static int32 room35KeyVisible;	// 0x18ee — room 35: 1=key visible in the open cabinet (take requires ==1; taking clears it and sets kitchenCabinets=2, key=1)
	static int32 room46DrawerA;	// 0x18f2 — room 46 drawer A (box drawer): 0=closed, !=0=open
	static int32 room46DrawerB;	// 0x18f6 — room 46 drawer B: 0=closed, !=0=open (empty)
	static int32 room35WaterValve;	// 0x18fe — room 35 water valve: 0=off, 1=on ("The water won't shut off.")
	static int32 room44Valve;	// 0x1902 — rooms 44/45 water valve: 0=off, 1=on
	static int32 room63Valve;	// 0x1906 — rooms 63/76 water valve: 0=off, 1=on
	static int32 room35Cabinets;	// 0x190a — room 35 cabinet state: 1=key visible, 2=cab1 open, 3=cab2 open, 4=cab1 closed, 5=cab2 closed
	static int32 room52Drawer1;	// 0x191a — room 52 dresser drawer 1: 0=closed, 1=open, 3=closed (after an open/close cycle)
	static int32 room52Drawer2;	// 0x191e — room 52 dresser drawer 2: 0=closed, 1=open, 3=closed; opening requires room52Drawer3==0
	static int32 room52Drawer3;	// 0x1922 — room 52 dresser drawer 3: 0=closed, 1=open, 3=closed; opening requires room52Drawer2==0
	static int32 room71Panel;	// 0x1942 — room 71 wall panel: 0=hidden, 1=secret passage revealed (axe); opens go 71->73
	static int32 room49Candle;	// 0x197a — room 49 candle: 0=unlit, 1=lit
	static int32 room52PlantWatered;	// 0x197e — room 52 plant watered with the full water can: 1=watered (the Gi-Gi blooms)
	static int32 room52Plant;	// 0x1986 — room 52 plant: 0=almost dead, 1=contains the Gi-Gi flower
	static int32 room52Painting;	// 0x1996 — room 52 painting: 0=unmoved, 1=moved (secret compartment behind)
	static int32 room49Ttube;	// 0x199e — room 49 testtube: 0=red liquid, 1=green liquid
	static int32 room34Fire;	// 0x19a2 — room 34 fireplace: 0=unlit, 1=lit
	static int32 room55Grave;	// 0x19a6 — room 55 grave: 0=closed, 1=open grave (box inside), 2=open box
	static int32 room46Mirror;	// 0x19d2 — room 46 mirror: 0=intact, 1=cracked (hit or axe)
	static int32 room49Trap;	// 0x19fc — room 49 file cabinet trap: 1=sprung (SNAKE.PIX; DEATH on the next composer pass)
	static int32 selectedItem;	// 0x2b7a — inventory item selected for Operate (item ID, 0=none): 1=axe, 2=box, 3=key, 5=matches, 6=towel, 7/8/9=dropper empty/red/green, 10/11=water can empty/full, 12=shovel, 14=bone, 15/16=book closed/open, 17/18=candle unlit/lit

	// ----- Counters and loop variables -----
	static int32 animCounter;	// 0x18fa — main-loop animation frame counter (lm0x4cb1-0x4e5b): incremented once per main-loop iteration in rooms with animated features (guards per room, see ANIMATIONS in gen_rooms.mjs); keyframe blits fire at ==1 and ==100, wraps 200->1. Zeroed at new game (lm0xed12)
	static int32 slideCounter;	// 0x1966 — room-60 matchbox slide counter (lm0x4d80 increment under guard room==60 & matches==0, wrap ==100->1 at lm0x4ef7 with an extra position step): the slide position v18ae (0x18ae, init 150.0 at new game lm0x784) moves -1 per iteration while slideCounter<50 and +1 while >49, blitting MATCHES.PIX at (v18ae,90) each iteration (lm0x51a3/0x51fc); the engine derives the position from this counter (x = 150-c for c<=49, c+52 for c>=50) instead of storing v18ae
	static int32 plantGrowCounter;	// 0x1982 — hub-tail plant-growth counter (lm0x0997-0x09c4): while plant52Watered==1, counts event-hub passes; at 5 the Gi-Gi blooms (plant52=1)
	static int32 dogFedCounter;	// 0x19b2 — composer-pass dog-fed counter (lm0x49dc-0x4a0c): while dog==2 (fed the bone), counts composer passes; at 5 the dog leaves (dog=0)
	static int32 delayCounter;	// 0x1f9a — loop/delay counter: hit-handler loop to 5 (lm0xeec4), ending delay loop to 20000 (lm0x47a7)
	static int32 hitLoopCounter;	// 0x368c — hit-handler loop counter (lm0xee7b: incremented until >15)

	// ----- lasthalf.exe composer-local variables (outside the shared block) -----
	static int32 girlClosetFlag;	// 0x26b2 — composer-local flag (DS:0x26b2, outside the shared block): set when the composer draws GIRL.PIX in the room-43 closet (room==43 & girlState==1, lm0x25ab-0x25ed); the next composer pass clears it and sets girlState=2 (lm0x258c-0x25a8)

	// ----- examine.exe-local variables (outside the shared lasthalf.exe block) -----
	static int32 fileCabinetExamine;	// 0x2c9c — examine.exe-local file cabinet state (examine.exe DS:0x2c9c, outside the shared block): 0=closed ("looks new"), 1=open ("empty"); NOT the lasthalf-side trap var (fileCabinetTrap)
	static int32 examineInvFlag;	// 0x4688 — examine.exe-local flag (DS:0x4688): ==0 required for most inventory-box examines; semantics unknown

	// ----- inventory slot table (original composer lm0x2c82-0x314a) -----
	// One displayable state of an inventory slot. Only the steady even states
	// (2/4/6) have sprites; a pending odd state (1/3/5) shows the next even
	// state's sprite and is promoted to it by the composer pass
	// (LasthalfEngine::drawInventory).
	struct InventorySlotState {
		int state;        // slot var value this sprite represents
		const char *pix;  // sprite file
		int x, y;         // draw position: screen pixels, top-left corner
		                  // (original composer RT3E_137; panel space is absolute,
		                  // verified against the examine/operate slot hotspots)
	};

	struct InventorySlot {
		int32 *var;                     // GameState slot variable
		int numStates;
		const InventorySlotState *states;  // ascending by state
	};

	// Inventory slots in original composer order (lm0x2c82..0x314a).
	static const InventorySlot kInventorySlots[];
	static const int kNumInventorySlots;

	// New game: zero all variables, then apply the original non-zero
	// inits (original: lm0xec85+, lm0x04f2-0x04fe, lm0xee14-0xee2a).
	static void reset();

	// Savegame serialization (ScummVM framework): walks the same
	// variable pointer table as reset(), so the payload stays in sync with the
	// variable list. Wrapped with a version header and the engine-level
	// state by LasthalfEngine::saveGameStream/loadGameStream (lasthalf.cpp).
	static void saveLoad(Common::Serializer &ser);

	// Turn counter (original: the event-hub tail lm0x0986). The score
	// counter is incremented by the composer bill block (lm0x31a2-0x31ac),
	// replicated in LasthalfEngine::applyPostAction.
	static void incrementTurn() { turnCounter++; }

};

} // End of namespace Lasthalf

#endif // LASTHALF_GAMESTATE_H
