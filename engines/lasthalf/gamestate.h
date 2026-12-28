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
	static int32 room39PlatterCover;	// room 39 serving platter cover: 0=on, 1=off (ghost event), 2=ghost event stage 2
	static int32 room35KeyVisible;	// room 35: 1=key visible in the open cabinet (take requires ==1; taking clears it and sets kitchenCabinets=2, key=1)
	static int32 room46DrawerA;	// room 46 drawer A (box drawer): 0=closed, !=0=open
	static int32 room46DrawerB;	// room 46 drawer B: 0=closed, !=0=open (empty)
	static int32 room35WaterValve;	// room 35 water valve: 0=off, 1=on
	static int32 room44Valve;	// rooms 44/45 water valve: 0=off, 1=on
	static int32 room63Valve;	// rooms 63/76 water valve: 0=off, 1=on
	static int32 room35Cabinets;	// room 35 cabinet state: 1=key visible, 2=cab1 open, 3=cab2 open, 4=cab1 closed, 5=cab2 closed
	static int32 room52Drawer1;	// room 52 dresser drawer 1: 0=closed, 1=open, 3=closed (after an open/close cycle)
	static int32 room52Drawer2;	// room 52 dresser drawer 2: 0=closed, 1=open, 3=closed; opening requires room52Drawer3==0
	static int32 room52Drawer3;	// room 52 dresser drawer 3: 0=closed, 1=open, 3=closed; opening requires room52Drawer2==0
	static int32 room71Panel;	// room 71 wall panel: 0=hidden, 1=secret passage revealed
	static int32 room49Candle;	// room 49 candle: 0=unlit, 1=lit
	static int32 room52PlantWatered;	// room 52 plant (1=watered)
	static int32 room52Plant;	// room 52 plant: 0=almost dead, 1=blooming
	static int32 room52Painting;	// room 52 painting: 0=unmoved, 1=moved
	static int32 room49Ttube;	// room 49 testtube: 0=red liquid, 1=green liquid
	static int32 room34Fire;	// room 34 fireplace: 0=unlit, 1=lit
	static int32 room55Grave;	// room 55 grave: 0=closed, 1=open grave, 2=box opened
	static int32 room46Mirror;	// room 46 mirror: 0=intact, 1=cracked
	static int32 room49Trap;	// room 49 file cabinet trap: 1=sprung
	static int32 selectedItem;	// inventory item selected for Operate (item ID, 0=none):
								// 1=axe, 2=box, 3=key, 5=matches, 6=towel, 7/8/9=dropper empty/red/green,
								// 10/11=water can empty/full, 12=shovel, 14=bone, 15/16=book closed/open,
								// 17/18=candle unlit/lit

	// ----- Counters and loop variables -----
	static int32 animCounter;	// main-loop animation frame counter, incremented once per main-loop iteration
	static int32 slideCounter;	// room-60 matchbox slide counter
	static int32 plantGrowCounter;	// watered plant growth counter
	static int32 dogFedCounter;	// dog eating counter
	static int32 delayCounter;	// loop/delay counter
	static int32 hitLoopCounter;	// hit-handler loop counter

	static int32 girlClosetFlag;	// state of body in the closet

	// ----- examine-specific variables -----
	static int32 fileCabinetExamine;	// file cabinet state
	static int32 examineInvFlag;	// ==0 required for most inventory-box examines; semantics unknown, preserved from the original engine

	// ----- inventory slot table -----
	struct InventorySlotState {
		int state;        // slot var value this sprite represents
		const char *pix;  // sprite file
		int x, y;         // draw position: screen pixels, top-left corner
	};

	struct InventorySlot {
		int32 *var;                     // GameState slot variable
		int numStates;
		const InventorySlotState *states;  // ascending by state
	};

	// Inventory slots in original order
	static const InventorySlot kInventorySlots[];
	static const int kNumInventorySlots;

	// New game: zero all variables, then apply the original non-zero inits
	static void reset();

	// Savegame serialization for ScummVM framework
	static void saveLoad(Common::Serializer &ser);

	// increment the turn counter
	static void incrementTurn() { turnCounter++; }

};

} // End of namespace Lasthalf

#endif // LASTHALF_GAMESTATE_H
