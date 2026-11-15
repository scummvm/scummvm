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

#include "common/config-manager.h"
#include "common/events.h"
#include "common/file.h"
#include "common/rendermode.h"
#include "common/str.h"
#include "common/system.h"
#include "engines/util.h"
#include "graphics/fonts/dosfont.h"
#include "graphics/managed_surface.h"
#include "graphics/framelimiter.h"
#include "mm/mm2/console.h"
#include "mm/mm2/formats/event_script.h"
#include "mm/mm2/formats/images.h"
#include "mm/mm2/formats/monster_record.h"
#include "mm/mm2/formats/sound_effect.h"
#include "mm/mm2/formats/spellcasting.h"
#include "mm/mm2/formats/text_input.h"
#include "mm/mm2/formats/wrapped_text.h"
#include "mm/mm2/formats/text_window.h"
#include "mm/mm2/gfx/gfx.h"
#include "mm/mm2/mm2.h"
#include "mm/mm2/sound.h"
#include "mm/mm2/timing.h"
#include "mm/mm2/views/views.h"
#include <functional>
#include "mm/mm2/play/play_services.h"

namespace MM {
namespace MM2 {

bool MM2Engine::processPlayCommand(Formats::PlayCommandAction action, uint16 argument) {
	Formats::ImageResource &automap = _playAutomap;
	RuntimeServices &services = *_playServices;
	ScriptServices &scriptServices = *_scriptServices;
	switch (action) {
	case Formats::kPlayCharacterDetails: {
		Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
		if (!screen) return false;
		if (screen->format.bytesPerPixel != 1 || screen->w != _playDisplayPage.w || screen->h != _playDisplayPage.h) {
			g_engine->getScreen()->markAllDirty(); return false;
		}
		for (int y = 0; y < screen->h; ++y)
			Common::copy((const byte *)screen->getBasePtr(0, y), (const byte *)screen->getBasePtr(0, y) + screen->w,
				(byte *)_playDisplayPage.getBasePtr(0, y));
		g_engine->getScreen()->markAllDirty();
		const Common::Array<byte> savedRoster = _menu2Roster;
		const byte savedMap = _playResidentState[0x392], savedX = _playResidentState[0x393], savedY = _playResidentState[0x394];
		_playResidentState[0x39b] = 0;
		_activeDisplayPage = 0;
		auto details = [&]() {
			byte *state = _playResidentState.data();
			const uint16 count = READ_LE_UINT16(state + 0x426);
			if (!count || count > 8) return false;
			_menu2Roster.resize(0x1860);
			auto updateArmor = [&]() {
				for (uint i = 0; i < count; ++i) {
					const uint16 slot = READ_LE_UINT16(state + 0x416 + i * 2);
					if (slot >= 48) return false;
					byte *character = state + 0x7e20 + slot * 0x82;
					byte modifier = 0xfd; uint16 index = 0;
					do { if (state[uint16(0x4d84 + index)] >= character[0x13]) break; ++index; ++modifier; } while (index);
					if (!index && state[0x4d84] < character[0x13]) return false;
					if (modifier >= 0xf0) modifier = 0;
					character[0x24] = byte(MIN<uint>(uint(character[0x1f]) + modifier, 255));
				}
				return true;
			};
			auto equipmentEffect = [&](byte *character, uint slot, bool add) {
				const byte id = character[0x28 + slot], attributes = character[0x34 + slot];
				const uint16 item = uint16(0x6960 + id * 0x14);
				const byte amount = state[item + 0x10];
				auto adjust = [&](byte &value, byte delta) {
					if (add) value = byte(MIN<uint>(uint(value) + delta, 255));
					else value = value < delta ? 0 : byte(value - delta);
				};
				if (id >= 1 && id <= 0x5b) { character[0x4c] = add ? amount : 0; character[0x4d] = add ? attributes & 0x3f : 0; }
				if (id >= 0x5c && id <= 0x72) { character[0x4e] = add ? amount : 0; character[0x4f] = add ? attributes & 0x3f : 0; }
				if (id >= 0x73 && id <= 0x9f) { adjust(character[0x1f], attributes & 0x3f); adjust(character[0x1f], amount); }
				const byte bonus = state[item + 0x0e], kind = bonus >> 4;
				if (bonus & 15) {
					const byte delta = byte((attributes & 0x3f) + (bonus & 15));
					adjust(character[0x10 + kind], delta);
					if (kind < 6) adjust(character[0x6b + kind], delta);
				}
				return updateArmor();
			};
			auto commandMessage = [&](const char *message) {
				clearMenu2Cells(1, 20, 38, 22);
				const Common::String text = Common::String("* ") + message + " *";
				drawText((40 - text.size()) >> 1, 20, text, state[0x346], false);
				g_engine->updateScreen(); waitPlayKeyboard(50);
			};
			uint16 key = argument;
			while (key != 0x1b) {
				if (key == 'Q') {
					clearMenu2Cells(0, 0, 39, 24);
					drawWindowRecordFrame(0, 0, 39, 23, state[0x33e]);
					drawTextHorizontalBorder(0, 39, 11, state[0x33e]);
					const byte color = state[0x346];
					drawText(1, 1, "#     Name    Hit Points  Spell Points", color, false);
					drawText(1, 12, "# Lvl SL AC Age Gems  Food Condition  ", color, false);
					static const char *const conditions[] = {
						"Good", "Cursed", "Silenced", "Diseased", "Poisoned", "Asleep",
						"Paralyzed", "Unconscious", "Dead", "Stone", "Eradicated"
					};
					for (uint i = 0; i < 8; ++i) {
						const uint16 roster = READ_LE_UINT16(state + 0x416 + i * 2);
						if (roster == 0xffff) break;
						if (roster >= 48) return false;
						const byte *character = state + 0x7e20 + roster * 0x82;
						Common::String name;
						for (uint j = 0; j < 11 && character[j]; ++j) name += char(character[j]);
						const uint hpRow = i + 3, statRow = i + 14;
						const Common::String prefix = Common::String::format("%u) ", i + 1);
						drawText(1, hpRow, prefix + name + " " + Common::String::format("%u", READ_LE_UINT16(character + 0x5e)), color, false);
						drawText(20, hpRow, Common::String::format("/%u", READ_LE_UINT16(character + 0x74)), color, false);
						drawText(27, hpRow, Common::String::format("%u", READ_LE_UINT16(character + 0x58)), color, false);
						drawText(32, hpRow, Common::String::format("/%u", READ_LE_UINT16(character + 0x5a)), color, false);
						drawText(1, statRow, prefix + Common::String::format("%u", character[0x71]), color, false);
						drawText(8, statRow, Common::String::format("%u", character[0x72]), color, false);
						drawText(10, statRow, Common::String::format("%u", character[0x24]), color, false);
						drawText(14, statRow, Common::String::format("%u", character[0x21]), color, false);
						drawText(18, statRow, Common::String::format("%u", READ_LE_UINT16(character + 0x5c)), color, false);
						drawText(24, statRow, Common::String::format("%u", character[0x25]), color, false);
						byte condition = character[0x26];
						uint conditionIndex = 0;
						if (condition >= 0x80) conditionIndex = condition == 0x81 ? 8 : condition == 0x82 ? 9 : 10;
						else while (condition) { ++conditionIndex; condition >>= 1; }
						drawText(28, statRow, conditions[conditionIndex], color, false);
					}
					drawText(11, 23, "('ESC' to go back)", color, false);
					g_engine->updateScreen();
				}
				if (key < '1' || key >= '1' + count) {
					do {
						if (shouldQuit()) return false;
						key = byte(pollPlayKeyboard());
						if (!key) g_engine->sleepMillis(1);
					} while (key != 0x1b && (key < '1' || key > 'q'));
					continue;
				}
				const uint partyIndex = key - '1';
				const uint16 slot = READ_LE_UINT16(state + 0x416 + partyIndex * 2);
				if (slot >= 48) return false;
				byte *member = state + 0x7e20 + slot * 0x82;
				state[0x395] = 0; state[0x397] = 1;
				for (;;) {
					if (state[0x397]) {
						Common::copy(member, member + 0x82, _menu2Roster.begin() + slot * 0x82);
						drawMenu2CharacterDetail('1' + partyIndex, slot); state[0x397] = 0;
					}
					const byte condition = member[0x26];
					if (state[0x3ce] == 2) drawText(10, 21, "'V' View spell book", state[0x346], false);
					else {
						drawText(1, 20, "'Q' Quick Ref  'C' Cast    'D' Drop   ", state[0x346], false);
						drawText(1, 21, "'E' Equip      'G' Gather  'R' Remove ", state[0x346], false);
						drawText(1, 22, "'S' Share      'T' Trade   'U' Use    ", state[0x346], false);
					}
					g_engine->updateScreen();
					Formats::TextWindowState window{0, 0, 39, 24, byte(state[0x3ce] == 2 ? 29 : 38), byte(state[0x3ce] == 2 ? 21 : 22), true};
					uint16 flags = READ_LE_UINT16(state + 0x4964), frameIndex = READ_LE_UINT16(state + 0x512);
					ScriptServices::WindowInput input(scriptServices, flags, window, state[0x346], 0);
					if (!scriptServices.readKeyRange('1', state[0x3ce] == 2 ? 'v' : 'z', key)) return false;
					if (state[uint16(0x482b + key)] & 2) key -= 0x20;
					if (state[0x3ce] == 2 && key == 'V') {
						showMenu2SpellGrid('1' + partyIndex, slot); state[0x397] = 1; continue;
					}
					if (key == 0x1b || key == 'Q' || (key >= '1' && key < '1' + count)) break;
					if (state[0x3ce] == 2 || (condition < 0x80 && (condition & 1) && key != 'C')) continue;
					const uint16 detailCommand = key;
					bool castFromItem = false; uint16 itemSpellId = 0xffff;
					if (key == 'D') {
						clearMenu2Cells(1, 20, 38, 22);
						drawText(12, 20, "Drop Which (A-F)?", state[0x346], false); g_engine->updateScreen();
						window.column = 29; window.row = 20;
						do {
							if (!scriptServices.readKeyRange('A', 'f', key)) return false;
							if (state[uint16(0x482b + key)] & 2) key -= 0x20;
						} while (key != 0x1b && (key < 'A' || key > 'F' || !member[0x3a + key - 'A']));
						if (key != 0x1b && !Formats::removeBackpackSlot(member, 0x82, key - 'A')) return false;
						state[0x397] = 1;
					} else if (key == 'E' || key == 'R') {
						const bool equip = key == 'E';
						if (!Formats::WorldData::loadResidentItemRecords(state, _playResidentState.size())) return false;
						clearMenu2Cells(1, 20, 38, 22);
						drawText(11, 20, equip ? "Equip Which (A-F)?" : "Remove Which (1-6)?", state[0x346], false);
						g_engine->updateScreen(); window.column = 29; window.row = 20;
						do {
							if (!scriptServices.readKeyRange(equip ? 'A' : '1', equip ? 'f' : '6', key)) return false;
							if (state[uint16(0x482b + key)] & 2) key -= 0x20;
						} while (key != 0x1b && (equip ? key < 'A' || key > 'F' || !member[0x3a + key - 'A'] :
							key < '1' || key > '6' || !member[0x28 + key - '1']));
						if (key != 0x1b) {
							const uint source = key - (equip ? 'A' : '1');
							uint destination = 0;
							while (destination < 6 && member[(equip ? 0x28 : 0x3a) + destination]) ++destination;
							if (destination == 6) commandMessage("Full");
							else if (!equip) {
								if (!equipmentEffect(member, source, false)) return false;
								member[0x3a + destination] = member[0x28 + source];
								member[0x46 + destination] = member[0x34 + source];
								member[0x40 + destination] = member[0x2e + source];
								for (uint i = source; i < 5; ++i) {
									member[0x28 + i] = member[0x29 + i]; member[0x2e + i] = member[0x2f + i]; member[0x34 + i] = member[0x35 + i];
								}
								member[0x2d] = member[0x33] = member[0x39] = 0;
							} else {
								const byte id = member[0x3a + source], attributes = member[0x46 + source];
								const uint16 item = uint16(0x6960 + id * 0x14);
								const char *message = nullptr;
								static const byte masks[] = {128,64,32,16,8,4,2,1};
								static const byte alignments[] = {0,2,0,1};
								if (attributes == 0xff) { member[0x26] |= 1; message = "CURSED"; }
								else {
									if (member[0x0f] >= ARRAYSIZE(masks)) return false;
									if (state[item + 0x0d] & masks[member[0x0f]]) message = "Wrong class";
									if ((attributes >> 6) && alignments[attributes >> 6] != member[0x6a]) message = "Wrong alignment";
									if (state[item + 0x0e] == 0xf0) message = "Not equippable";
									if (!message) {
										bool melee = false, twoHanded = false, missile = false, shield = false, armor = false, helm = false;
										for (uint i = 0; i < 6; ++i) {
											const byte equipped = member[0x28 + i];
											melee |= equipped >= 1 && equipped <= 0x5b; twoHanded |= equipped >= 0x42 && equipped <= 0x5b;
											missile |= equipped >= 0x5c && equipped <= 0x72; shield |= equipped >= 0x73 && equipped <= 0x7e;
											armor |= equipped >= 0x7f && equipped <= 0x9a; helm |= equipped >= 0x9b && equipped <= 0x9f;
										}
										if (id >= 1 && id <= 0x5b && melee) message = "Already have weapon";
										else if (id >= 0x42 && id <= 0x5b && shield) message = "Not with shield";
										else if (id >= 0x5c && id <= 0x72 && missile) message = "Already have missile weapon";
										else if (id >= 0x73 && id <= 0x7e && shield) message = "Already have shield";
										else if (id >= 0x73 && id <= 0x7e && twoHanded) message = "Not with 2 handed weapon";
										else if (id >= 0x7f && id <= 0x9a && armor) message = "Already wearing armor";
										else if (id >= 0x9b && id <= 0x9f && helm) message = "Already wearing helm";
									}
								}
								if (message) commandMessage(message);
								else {
									member[0x28 + destination] = id; member[0x2e + destination] = member[0x40 + source]; member[0x34 + destination] = attributes;
									if (!equipmentEffect(member, destination, true) || !Formats::removeBackpackSlot(member, 0x82, source) || !updateArmor()) return false;
								}
							}
						}
						state[0x397] = 1;
					} else if (key == 'T') {
						clearMenu2Cells(1, 20, 38, 22);
						auto tradeRead = [&](byte low, byte high, uint16 &value) {
							return scriptServices.readKeyRange(low, high, value);
						};
						auto plainMessage = [&](const char *message) {
							clearMenu2Cells(1, 20, 38, 22);
							const uint length = strlen(message);
							drawText((40 - length) >> 1, 20, message, state[0x346], false);
							g_engine->updateScreen(); waitPlayKeyboard(50);
						};
						for (;;) {
							drawText(8, 20, " Trade:  1) Gold  3) Food", state[0x346], false);
							drawText(17, 21, "2) Gems  4) Item", state[0x346], false);
							g_engine->updateScreen(); window.column = 33; window.row = 21;
							uint16 choice;
							do { if (!tradeRead('1', '4', choice)) return false; } while (choice == '1' && int16(slot) > 23);
							if (choice == 0x1b) break;
							clearMenu2Cells(1, 20, 38, 21);
							drawText(15, 20, Common::String::format("With (1-%u)?", count), state[0x346], false);
							g_engine->updateScreen(); window.column = 26; window.row = 20;
							uint16 recipient;
							if (!tradeRead('1', byte('0' + count), recipient)) return false;
							clearMenu2Cells(15, 20, 25, 20);
							if (recipient == 0x1b) continue;
							const int16 targetSlot = int16(READ_LE_UINT16(state + 0x416 + (recipient - '1') * 2));
							if (targetSlot < 0 || targetSlot >= 48) return false;
							byte *target = state + 0x7e20 + targetSlot * 0x82;
							if (choice == '4') {
								drawText(15, 20, "Which (A-F)?", state[0x346], false);
								g_engine->updateScreen(); window.column = 27; window.row = 20;
								uint16 itemKey;
								do {
									if (!tradeRead('A', 'f', itemKey)) return false;
									if (state[uint16(0x482b + itemKey)] & 2) itemKey -= 0x20;
								} while (itemKey != 0x1b && (itemKey < 'A' || itemKey > 'F' || !member[0x3a + itemKey - 'A']));
								if (itemKey == 0x1b) continue;
								uint targetItem = 0; while (targetItem < 6 && target[0x3a + targetItem]) ++targetItem;
								if (targetItem == 6) commandMessage("Full");
								else {
									const uint sourceItem = itemKey - 'A';
									target[0x3a + targetItem] = member[0x3a + sourceItem];
									target[0x40 + targetItem] = member[0x40 + sourceItem];
									target[0x46 + targetItem] = member[0x46 + sourceItem];
									member[0x3a + sourceItem] = member[0x40 + sourceItem] = member[0x46 + sourceItem] = 0;
									if (!Formats::removeBackpackSlot(member, 0x82, sourceItem)) return false;
								}
								break;
							}
							drawText(15, 20, "How Much? ", state[0x346], false);
							g_engine->updateScreen(); window.column = 25; window.row = 20;
							byte digits[4] = {}; uint length = 0; uint16 amount = 0;
							for (;;) {
								uint16 digit;
								const bool read = Formats::readAnimatedKey(flags, frameIndex, digit, input);
								WRITE_LE_UINT16(state + 0x4964, flags); WRITE_LE_UINT16(state + 0x512, frameIndex);
								if (!read) return false;
								const Formats::TextInputAction inputAction = Formats::processNumericInput(digit, digits, choice == '3' ? 2 : 4, length, amount);
								if (inputAction == Formats::kTextAppend) { if (!input.writeCharacter(byte(digit))) return false; }
								else if (inputAction == Formats::kTextErase) { if (!window.eraseCharacters(1, input)) return false; }
								else if (inputAction == Formats::kTextCancel || inputAction == Formats::kTextComplete) break;
							}
							if (choice == '1') {
								const uint32 gold = READ_LE_UINT32(member + 0x66);
								if (gold < amount) plainMessage("Too much!");
								else if (amount) {
									WRITE_LE_UINT32(member + 0x66, gold - amount);
									if (targetSlot < 24) WRITE_LE_UINT32(target + 0x66, READ_LE_UINT32(target + 0x66) + amount);
									else plainMessage("Hireling is happier!");
								}
							} else if (choice == '2') {
								const uint16 gems = READ_LE_UINT16(member + 0x5c);
								if (gems < amount) plainMessage("Too much!");
								else { WRITE_LE_UINT16(member + 0x5c, gems - amount); WRITE_LE_UINT16(target + 0x5c, READ_LE_UINT16(target + 0x5c) + amount); }
							} else {
								const byte portion = byte(amount), sum = byte(target[0x25] + portion);
								if (amount > 40 || member[0x25] < portion || sum < target[0x25] || sum > 40) plainMessage("Too much!");
								else { member[0x25] -= portion; target[0x25] += portion; }
							}
							break;
						}
						state[0x397] = 1;
					} else if (key == 'U') {
						if (!Formats::WorldData::loadResidentItemRecords(state, _playResidentState.size())) return false;
						clearMenu2Cells(1, 20, 38, 22);
						drawText(9, 20, "Use Which (A-F)/(1-6)?", state[0x346], false);
						g_engine->updateScreen(); window.column = 31; window.row = 20;
						do {
							if (!scriptServices.readKeyRange('1', 'f', key)) return false;
							if (state[uint16(0x482b + key)] & 2) key -= 0x20;
						} while (key != 0x1b && !((key >= '1' && key <= '6' && member[0x28 + key - '1']) ||
								(key >= 'A' && key <= 'F' && member[0x3a + key - 'A'])));
						if (key != 0x1b) {
							const bool backpack = key >= 'A';
							const uint itemSlot = key - (backpack ? 'A' : '1');
							const byte itemId = member[(backpack ? 0x3a : 0x28) + itemSlot];
							const byte effect = state[uint16(0x696f + itemId * 0x14)];
							byte &charges = member[(backpack ? 0x40 : 0x2e) + itemSlot];
							if (!effect) commandMessage("No special power");
							else if (!charges) commandMessage("No charges");
							else {
								if (backpack) {
									--charges;
									if (!charges) { member[0x3a + itemSlot] = 0xff; member[0x46 + itemSlot] = 0; }
								}
								if (effect > 0x7f) {
									itemSpellId = byte((effect & 0x7f) - 1); castFromItem = true;
								} else {
									static const byte targetOffsets[] = {0x75,0x6b,0x6e,0x6f,0x6a,0x71,0x72,0x58};
									const byte instance = member[(backpack ? 0x46 : 0x34) + itemSlot];
									const byte amount = byte(instance + (effect & 15));
									byte &target = member[targetOffsets[(effect >> 4) & 7]];
									target = byte(MIN<uint>(uint(target) + amount, 255));
									commandMessage(" Done ");
								}
							}
						}
						state[0x397] = 1;
					} else if (key == 'G' || key == 'S') {
						const bool sharing = key == 'S';
						clearMenu2Cells(1, 20, 38, 22);
						drawText(8, 20, sharing ? " Share:  1) Gold  3) Food" : "Gather:  1) Gold", state[0x346], false);
						drawText(17, 21, "2) Gems", state[0x346], false);
						g_engine->updateScreen();
						window.column = 24; window.row = 21;
						for (;;) {
							if (!scriptServices.readKeyRange('1', sharing ? '3' : '2', key)) return false;
							if (key == 0x1b) break;
							if (key == '1' && int16(slot) >= 24) continue;
							byte *members[8];
							int16 slots[8];
							for (uint i = 0; i < count; ++i) {
								slots[i] = int16(READ_LE_UINT16(state + 0x416 + i * 2));
								if (slots[i] < 0 || slots[i] >= 48) return false;
								members[i] = state + 0x7e20 + slots[i] * 0x82;
							}
							if (key == '1') {
								uint32 total = 0; uint eligible = 0;
								for (uint i = 0; i < count; ++i) if (slots[i] < 24) { total += READ_LE_UINT32(members[i] + 0x66); ++eligible; }
								if (sharing) {
									if (eligible > 1) {
										const uint32 share = total / eligible, remainder = total - share * eligible;
										for (uint i = 0; i < count; ++i) if (slots[i] < 24) WRITE_LE_UINT32(members[i] + 0x66, share);
										WRITE_LE_UINT32(member + 0x66, READ_LE_UINT32(member + 0x66) + remainder);
									}
								} else {
									for (uint i = 0; i < count; ++i) if (slots[i] < 24) WRITE_LE_UINT32(members[i] + 0x66, 0);
									WRITE_LE_UINT32(member + 0x66, total);
								}
							} else if (key == '2') {
								uint32 total = 0;
								for (uint i = 0; i < count; ++i) total += READ_LE_UINT16(members[i] + 0x5c);
								if (sharing) {
									const uint16 share = uint16(total / count); uint16 remaining = uint16(total);
									for (uint i = 0; i < count; ++i) { WRITE_LE_UINT16(members[i] + 0x5c, share); remaining -= share; }
									WRITE_LE_UINT16(member + 0x5c, READ_LE_UINT16(member + 0x5c) + remaining);
								} else {
									for (uint i = 0; i < count; ++i) WRITE_LE_UINT16(members[i] + 0x5c, 0);
									WRITE_LE_UINT16(member + 0x5c, uint16(total));
								}
							} else {
								uint16 remaining = 0;
								for (uint i = 0; i < count; ++i) remaining += members[i][0x25];
								const byte share = byte(remaining / count);
								for (uint i = 0; i < count; ++i) { members[i][0x25] = share; remaining -= share; }
								member[0x25] += byte(remaining);
							}
							const byte row = key == '1' ? 6 : key == '2' ? 7 : 8;
							if (sharing) clearMenu2Cells(29, row, 38, row);
							const uint32 value = key == '1' ? READ_LE_UINT32(member + 0x66) : key == '2' ? READ_LE_UINT16(member + 0x5c) : member[0x25];
							drawText(29, row, Common::String::format("%u", value), state[0x346], false);
							g_engine->updateScreen();
							break;
						}
					}
					if (detailCommand == 'C' || castFromItem) {
						if (!castFromItem && (!member[0x23] || condition >= 0x80 || (condition & 0x70))) continue;
						const byte castMap = state[0x392], castX = state[0x393], castY = state[0x394];
						Graphics::Surface *current = g_engine->getScreen()->surfacePtr();
						if (!current) return false;
						if (current->format.bytesPerPixel != 1 || current->w < 240 || current->h < 160) { g_engine->getScreen()->markAllDirty(); return false; }
						Common::Array<byte> savedGrid; savedGrid.resize(160 * 104);
						for (uint row = 0; row < 104; ++row) {
							const byte *pixels = (const byte *)current->getBasePtr(80, 56 + row);
							Common::copy(pixels, pixels + 160, savedGrid.begin() + row * 160);
						}
						g_engine->getScreen()->markAllDirty();
						if (!castFromItem) {
							drawMenu2SpellGrid(slot);
							clearMenu2Cells(1, 20, 38, 22);
							drawText(2, 21, "Cast Spell Level: ", state[0x346], false); g_engine->updateScreen();
							window.column = 20; window.row = 21;
						}
						auto castRead = [&](byte first, byte last, uint16 &value) {
							do {
								const bool read = Formats::readAnimatedKey(flags, frameIndex, value, input);
								WRITE_LE_UINT16(state + 0x4964, flags); WRITE_LE_UINT16(state + 0x512, frameIndex);
								if (!read) return false;
								value = byte(value);
							} while (value != 0x1b && (value < first || value > last));
							return true;
						};
						uint16 levelKey, numberKey = 0, spellId = castFromItem ? itemSpellId : 0xffff;
						if (!castFromItem) {
						state[0x428] = 0;
						if (!castRead('1', byte(member[0x72] + '0'), levelKey)) return false;
						if (levelKey != 0x1b) {
							if (!input.writeCharacter(byte(levelKey))) return false;
							drawText(12, 22, "Number: ", state[0x346], false); g_engine->updateScreen();
							window.column = 20; window.row = 22;
							do {
								if (!castRead('1', '7', numberKey)) return false;
								if (numberKey == 0x1b) break;
							} while (!Formats::getKnownSpellId(member, 0x82, byte(levelKey - '0'), byte(numberKey - '0'), spellId));
							if (numberKey != 0x1b && !input.writeCharacter(byte(numberKey))) return false;
						}
						}
						bool accepted = spellId != 0xffff && numberKey != 0x1b;
						if (accepted) {
							if (spellId >= 96 && !castFromItem) return false;
							const byte *attributes = _worldData.attributesForMap(state[0x392]);
							if (!attributes || state[0x393] > 15 || state[0x394] > 15) return false;
							const bool ceiling = (attributes[0x20 + state[0x394] * 2 + (state[0x393] > 7)] & (1 << (state[0x393] & 7))) != 0;
							byte spellError = 0;
							if (castFromItem) {
								const byte *metadata = state + 0x7d60 + spellId * 2;
								const byte restriction = metadata[0] >> 6;
								if (restriction == 3) accepted = false;
								else if (restriction == 1 && state[0x3ce] != 2) { accepted = false; spellError = 3; }
								else if (restriction == 2 && state[0x3ce] == 2) { accepted = false; spellError = 2; }
								else if ((metadata[1] & 0x80) && state[0x39d] != 1 && ceiling) { accepted = false; spellError = 4; }
							} else accepted = Formats::checkSpellRequirements(state, _playResidentState.size(), member, 0x82,
									state + 0x7d60 + spellId * 2, spellId, ceiling, spellError);
							if (!accepted && spellError) {
								static const char *const errors[] = {"", "", "Not in Combat", "Combat Only", "Outdoors Only", "Not Enough Gems", "Not Enough Pts"};
								if (spellError >= ARRAYSIZE(errors)) return false;
								clearMenu2Cells(1, 20, 38, 22);
								drawText(16 - strlen(errors[spellError]) / 2, 21, Common::String("*** ") + errors[spellError] + " ***", state[0x346], false);
								g_engine->updateScreen(); waitPlayKeyboard(50);
							}
						}
						if (accepted) {
							const bool statusSpell = spellId == 0 || spellId == 1 || spellId == 4 || spellId == 5 || spellId == 7 || spellId == 11 || spellId == 13 ||
								spellId == 19 || spellId == 23 || spellId == 29 || spellId == 49 || spellId == 52 || spellId == 59 ||
								spellId == 63 || spellId == 66 || spellId == 67 || spellId == 69 || spellId == 79 || spellId == 83 || spellId == 89;
							const bool targetSpell = spellId == 51 || spellId == 53 || spellId == 55 || spellId == 64 || spellId == 70 ||
								spellId == 71 || spellId == 78 || spellId == 80 || spellId == 81 || spellId == 87 || spellId == 94;
							const bool itemSpell = spellId == 34 || spellId == 37 || spellId == 47 || spellId == 95;
							const bool moveSpell = spellId == 10 || spellId == 12 || spellId == 15 || spellId == 30 ||
								spellId == 38 || spellId == 57 || spellId == 72 || spellId == 91;
							state[0x396] = 1; WRITE_LE_UINT16(state + 0x5dd6, uint16(member - state));
							if (castFromItem) state[0x694e] = 1;
							if (statusSpell || targetSpell || itemSpell || moveSpell) {
							auto spellMessage = [&](bool succeeded) {
								clearMenu2Cells(1, 20, 38, 22);
								drawText(succeeded ? 17 : 12, 21, succeeded ? "* Done *" : "* Spell Failed *", state[0x346], false);
								if (!succeeded) playPlaySoundEffect(9);
								g_engine->updateScreen(); waitPlayKeyboard(50);
								if (succeeded) state[0x428] = 1;
							};
							if (itemSpell) {
								g_engine->getScreen()->copyRectToSurface(savedGrid.data(), 160, 80, 56, 160, 104);
								drawText(24, 21, "On which (A-F)?", state[0x346], false); g_engine->updateScreen();
								uint16 itemKey;
								do {
									itemKey = pollPlayKeyboard();
									if (shouldQuit()) return false;
									if (state[uint16(0x482b + itemKey)] & 2) itemKey -= 0x20;
									if (!itemKey) g_engine->sleepMillis(1);
								} while (itemKey != 0x1b && (itemKey < 'A' || itemKey > 'F' || !member[0x3a + itemKey - 'A']));
								state[0x428] = itemKey != 0x1b;
								if (itemKey == 0x1b) { WRITE_LE_UINT16(state + 0x9e0c, 0); WRITE_LE_UINT16(state + 0x9e46, 0); }
								if (state[0x59c8] & 2) spellMessage(false);
								else if (itemKey != 0x1b) {
									const uint item = itemKey - 'A'; bool success = false;
									if (spellId == 34) {
										if (member[0x40 + item]) {
											Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14)); uint16 charges;
											if (!rng.range(1, 6, charges)) return false;
											WRITE_LE_UINT16(state + 0x4a14, rng.seed()); member[0x40 + item] += byte(charges); success = true;
										}
									} else if (spellId == 95) {
										if (member[0x40 + item] != 0xff) { member[0x40 + item] = 1; success = true; }
									} else if (spellId == 37) {
										uint destination = 0; while (destination < 6 && member[0x3a + destination]) ++destination;
										if (destination < 6 && member[0x3a + item] < 0xd0) {
											member[0x3a + destination] = member[0x3a + item]; member[0x40 + destination] = member[0x40 + item];
											member[0x46 + destination] = member[0x46 + item]; state[0x397] = 1; success = true;
										}
									} else {
										const byte attribute = member[0x46 + item]; byte bonus = attribute & 0x3f;
										const uint16 cost = bonus * 50; WRITE_LE_UINT16(state + 0x9e0c, cost);
										if (READ_LE_UINT16(member + 0x58) >= cost) { if (bonus < 0x40) ++bonus; member[0x46 + item] = bonus | (attribute & 0xc0); success = true; }
									}
									spellMessage(success);
								}
								if (state[0x428] && !castFromItem) {
									if (!Formats::applySpellCosts(state, _playResidentState.size(), member, 0x82)) return false;
									state[0x428] = 0; state[0x396] = 0;
								}
							} else {
							uint16 healing = spellId == 51 ? 8 : 15;
							if (spellId == 53 && !Formats::rollSpellHealing(state, _playResidentState.size(), member[0x71], healing)) return false;
							const bool single = !targetSpell || count == 1;
							if (targetSpell) state[0x428] = 0;
							if (single) {
								if (!castFromItem) drawText(22, 21, "'Return' to cast", state[0x346], false);
							} else drawText(24, 21, Common::String::format("On whom (1-%u)?", count), state[0x346], false);
							g_engine->updateScreen(); window.column = 38; window.row = 21;
							uint16 confirmation = 13;
							if (!(castFromItem && single) && !scriptServices.readKeyRange(single ? 13 : '1', single ? 13 : byte('0' + count), confirmation)) return false;
							if (!(castFromItem && single && !targetSpell)) state[0x428] = confirmation != 0x1b;
							bool blocked = confirmation != 0x1b && (state[0x59c8] & 2);
							if (single && blocked) spellMessage(false);
							if (castFromItem && single && targetSpell && blocked) state[0x428] = 0;
							if (targetSpell && (confirmation == 0x1b || (single && blocked))) {
								WRITE_LE_UINT16(state + 0x9e0c, 0); WRITE_LE_UINT16(state + 0x9e46, 0);
							}
							if (targetSpell && state[0x428] && blocked) spellMessage(false);
							if ((state[0x428] || (castFromItem && single && !targetSpell)) && !blocked) {
								bool succeeded = false;
								byte pendingX = 0, pendingY = 0; bool finishJump = false, showMessage = true;
								if (moveSpell && (spellId == 12 || spellId == 15 || spellId == 57 || spellId == 72 || spellId == 91)) {
									if (!(state[0x59a0] & 0x40)) {
										if (spellId == 72) {
											if (state[0x599c]) {
												state[0x393] = state[0x599c] & 15; state[0x394] = state[0x599c] >> 4;
												state[0x392] = state[0x599e]; state[0x39b] = 1; state[0x395] = 1; succeeded = true;
											}
										} else if (spellId == 57) {
											static const int16 days[] = {20,40,60,80,93,94,100,120,130,140,150,181,255};
											static const byte maps[] = {11,14,33,9,37,8,37,6,14,39,8,11,11,0};
											static const byte coordinates[] = {181,97,116,44,85,101,85,212,15,115,236,55,184,84};
											if (int16(READ_LE_UINT16(state + 0x3ca)) == 9) {
												const uint16 day = READ_LE_UINT16(state + 0x3b4); uint destination = 12;
												if (day & 1) { destination = 0; while (destination < 13 && int16(day) >= days[destination]) ++destination; }
												if (int16(day) > 149) { WRITE_LE_UINT16(state + 0x3ca, 8); destination = 11; }
												state[0x392] = maps[destination]; state[0x393] = coordinates[destination] & 15;
												state[0x394] = coordinates[destination] >> 4; state[0x430] = 1; state[0x395] = 1; succeeded = true;
											}
										} else if (spellId == 12) {
											clearMenu2Cells(1, 20, 38, 22);
											drawText(1, 21, "Beacon: 1) Set new 2) Teleport to last", state[0x346], false);
											g_engine->updateScreen(); window.column = 39; window.row = 21; uint16 selection;
											if (!scriptServices.readKeyRange('1', '2', selection)) return false;
											if (selection == '1') { state[0x3e8] = state[0x392]; state[0x3e9] = byte(state[0x394] * 16 + state[0x393]); succeeded = true; }
											else if (selection == '2') {
												state[0x392] = state[0x3e8]; state[0x393] = state[0x3e9] & 15; state[0x394] = state[0x3e9] >> 4;
												state[0x39b] = 1; state[0x395] = 1; succeeded = true;
											}
										} else if (spellId == 91) {
											clearMenu2Cells(1, 20, 38, 22); drawText(10, 21, "Town (1-5)?", state[0x346], false);
											g_engine->updateScreen(); window.column = 21; window.row = 21; uint16 selection;
											if (!scriptServices.readKeyRange('1', '5', selection)) return false;
											if (selection != 0x1b) {
												state[0x392] = byte(selection - '1'); state[0x393] = state[0x394] = 0xff;
												state[0x39b] = 1; state[0x395] = 1; succeeded = true;
											}
										} else {
											static const byte maps[] = {5,9,12,15,6,10,13,16,7,11,14,38,8,34,36,39,33,35,37,40};
											clearMenu2Cells(1, 20, 38, 22); drawText(4, 21, "Fly to (A-E)?", state[0x346], false); g_engine->updateScreen();
											uint16 letter;
											do {
												letter = pollPlayKeyboard(); if (shouldQuit()) return false;
												if (state[uint16(0x482b + letter)] & 2) letter -= 0x20;
												if (!letter) g_engine->sleepMillis(1);
											} while (letter != 0x1b && (letter < 'A' || letter > 'E'));
											if (letter != 0x1b) {
												drawText(17, 21, Common::String::format("%c", letter), state[0x346], false);
												drawText(11, 22, "(1-4)", state[0x346], false); g_engine->updateScreen();
												window.column = 16; window.row = 22; uint16 digit;
												if (!scriptServices.readKeyRange('1', '4', digit)) return false;
												if (digit != 0x1b) {
													if (!input.writeCharacter(byte(digit))) return false;
													state[0x392] = maps[(letter - 'A') * 4 + digit - '1']; state[0x393] = state[0x394] = 0xff;
													state[0x39b] = 1; state[0x395] = 1; succeeded = true;
												}
											}
										}
									}
								} else if (moveSpell) {
									int dx = 0, dy = 0;
									switch (state[0x3cf]) {
									case 'N': dy = 1; break; case 'S': dy = -1; break;
									case 'E': dx = 1; break; case 'W': dx = -1; break;
									default: services.missing = "uninitialized spell direction"; return false;
									}
									if (spellId == 38) {
										if (!(state[0x59a0] & 0x20)) {
											state[0x393] = byte((state[0x393] + dx) & 15); state[0x394] = byte((state[0x394] + dy) & 15);
											state[0x395] = 1; state[0x39b] = 0; succeeded = true;
										}
									} else if (spellId == 10) {
										const uint cell = state[0x393] + state[0x394] * 16;
										if (cell >= 256) return false;
										if (state[0x39d] != 1 && !(state[0x59c6] & state[0x59d6 + cell]) &&
												!(state[0x59c8] & state[0x59c6] & 0x55)) {
											const byte middleX = byte((state[0x393] + dx) & 15), middleY = byte((state[0x394] + dy) & 15);
											const uint middle = middleX + middleY * 16;
											if (!(state[0x59c6] & state[0x59d6 + middle]) && !(state[0x5ad6 + middle] & state[0x59c6] & 0x55)) {
												pendingX = byte((middleX + dx) & 15); pendingY = byte((middleY + dy) & 15);
												state[0x39b] = 1; state[0x395] = 1; succeeded = finishJump = true;
											}
										}
									} else if (!(state[0x59a0] & 0x10)) {
										clearMenu2Cells(1, 20, 38, 22); drawText(13, 21, "Squares: (1-9)?", state[0x346], false);
										g_engine->updateScreen(); window.column = 28; window.row = 21;
										uint16 distance; if (!scriptServices.readKeyRange('1', '9', distance)) return false;
										if (distance != 0x1b) {
											for (uint i = 0; i < uint(distance - '0'); ++i) {
												state[0x393] = byte((state[0x393] + dx) & 15); state[0x394] = byte((state[0x394] + dy) & 15);
											}
											state[0x39b] = 1; state[0x395] = 1; succeeded = true;
										}
									}
								} else if (spellId == 5) {
									g_engine->getScreen()->copyRectToSurface(savedGrid.data(), 160, 80, 56, 160, 104);
									if (!services.performPlayCommandAction(Formats::kPlayShowMap, 0)) return false;
									state[0x395] = 1; state[0x39b] = 0; succeeded = true; showMessage = false;
								} else if (spellId == 1) {
									g_engine->getScreen()->copyRectToSurface(savedGrid.data(), 160, 80, 56, 160, 104);
									drawText(1, 20, "Charges:", state[0x346], false);
									static const byte columns[] = {10,17,24,10,17,24};
									for (uint i = 0; i < 6; ++i)
										drawText(columns[i], 20 + i / 3, Common::String::format("%c-%u", 'A' + i, member[0x40 + i]), state[0x346], false);
									g_engine->updateScreen();
									while (!shouldQuit() && !pollPlayKeyboard()) g_engine->sleepMillis(1);
									if (shouldQuit()) return false;
									succeeded = true;
								} else if (statusSpell) {
									if (!Formats::applyCast1Status(state, _playResidentState.size(), member, 0x82, spellId, succeeded)) return false;
								} else {
									const byte targetIndex = single ? 0 : byte(confirmation - '1');
									const uint16 targetSlot = READ_LE_UINT16(state + 0x416 + targetIndex * 2);
									if (targetSlot >= 48) return false;
									byte *target = state + 0x7e20 + targetSlot * 0x82;
									if (spellId == 51 || spellId == 53 || spellId == 55) {
										if (!Formats::healSpellTarget(state, _playResidentState.size(), targetIndex, healing, succeeded)) return false;
									} else if (spellId == 64 || spellId == 70 || spellId == 78 || spellId == 81) {
										if (!Formats::cureSpellTarget(state, _playResidentState.size(), targetIndex, spellId, succeeded)) return false;
									} else if (spellId == 87) {
										if (!Formats::raiseSpellTarget(state, _playResidentState.size(), targetIndex, succeeded)) return false;
									} else if (spellId == 71) {
										target[0x6a] = target[0x0d]; succeeded = true;
										if (target == member) state[0x397] = 1;
									} else if (spellId == 80) {
										Formats::ResidentRandom rng(READ_LE_UINT16(state + 0x4a14)); uint16 years, outcome;
										if (!rng.range(1, 10, years) || !rng.range(1, 100, outcome)) return false;
										WRITE_LE_UINT16(state + 0x4a14, rng.seed());
										if (int16(outcome) < 50 && target[0x21] > 17) { target[0x21] -= byte(years); succeeded = true; }
										else { target[0x21] = byte(target[0x21] + years); if (target[0x21] > 200) target[0x21] = 200; }
									} else {
										if (target[0x26] >= 0x80) {
											member[0x21] = byte(member[0x21] + 1); if (member[0x21] > 200) member[0x21] = 200;
											target[0x21] = byte(target[0x21] + 5); if (target[0x21] > 200) target[0x21] = 200;
											if (target[0x27]) { --target[0x27]; target[0x73] = target[0x27]; target[0x26] = 0; succeeded = true; }
										}
									}
								}
								if (showMessage) spellMessage(succeeded);
								if (finishJump) { state[0x393] = pendingX; state[0x394] = pendingY; }
							}
							if (state[0x428] && !castFromItem) {
								if (!Formats::applySpellCosts(state, _playResidentState.size(), member, 0x82)) return false;
								state[0x428] = 0; state[0x396] = 0;
							}
							}
							}
						}
						g_engine->getScreen()->copyRectToSurface(savedGrid.data(), 160, 80, 56, 160, 104); g_engine->updateScreen();
						state[0x396] = 0;
						if (castFromItem) state[0x694e] = 0; else state[0x428] = 0;
						if (accepted && !castFromItem && (castMap != state[0x392] || castX != state[0x393] || castY != state[0x394])) {
							if (castMap == state[0x392]) {
								if (state[0x393] == 0xff) { state[0x393] = state[0x5994] & 15; state[0x394] = state[0x5994] >> 4; }
								services.refreshMapBoundary(); state[0x39b] = 1;
							} else {
								g_engine->getScreen()->copyRectToSurface((const byte *)_playDisplayPage.getPixels(), _playDisplayPage.pitch,
									0, 0, _playDisplayPage.w, _playDisplayPage.h);
								const byte newMap = state[0x392], x = state[0x393], y = state[0x394]; state[0x392] = 0xff;
								if (!Formats::WorldData::transitionPlayMap(newMap, x, y, state, _playResidentState.size(), scriptServices)) return false;
							}
							WRITE_LE_UINT16(state + 0x6050, 1); state[0x509] = 0;
						}
						if (state[0x395]) { key = 0x1b; break; }
					}
				}
			}
			if (savedMap != state[0x392]) {
				g_engine->getScreen()->copyRectToSurface((const byte *)_playDisplayPage.getPixels(), _playDisplayPage.pitch,
					0, 0, _playDisplayPage.w, _playDisplayPage.h);
				const byte newMap = state[0x392], x = state[0x393], y = state[0x394]; state[0x392] = 0xff;
				if (!Formats::WorldData::transitionPlayMap(newMap, x, y, state, _playResidentState.size(), scriptServices)) return false;
				WRITE_LE_UINT16(state + 0x6050, 1); state[0x509] = 0;
			} else if (savedX != state[0x393] || savedY != state[0x394]) {
				if (state[0x393] == 0xff) { state[0x393] = state[0x5994] & 15; state[0x394] = state[0x5994] >> 4; }
				services.refreshMapBoundary(); state[0x39b] = 1;
				WRITE_LE_UINT16(state + 0x6050, 1); state[0x509] = 0;
			}
			_activeDisplayPage = 1;
			if (state[0x3ce] != 2) {
				const uint16 timer = state[0x39d] == 1 ? 0x3e0 : 0x3e1;
				if (state[timer] || state[0x3da] || state[0x3d8] || state[0x3d9] || state[0x3d5] || state[0x3d6] || state[0x3d7]) {
					state[0x3ce] = 0; drawOutdoorPanel();
				}
				if (state[0x39b] && state[0x59c8] >= 0x80) state[0x42e] = 1;
			}
			g_engine->getScreen()->copyRectToSurface((const byte *)_playDisplayPage.getPixels(), _playDisplayPage.pitch,
				0, 0, _playDisplayPage.w, _playDisplayPage.h); g_engine->updateScreen();
			return true;
		};
		const bool result = details();
		_menu2Roster = savedRoster;
		return result;
	}
	case Formats::kPlayRefreshStatus: refreshStatus(); return true;
	case Formats::kPlayQuitConfirmation: {
		_activeDisplayPage = 0;
		scriptServices.drawTrainingEscape();
		scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(&_playResidentState[0x14f1]));
		uint16 flags = READ_LE_UINT16(&_playResidentState[0x4964]);
		uint16 frameIndex = READ_LE_UINT16(&_playResidentState[0x512]);
		ScriptServices::WindowInput input(scriptServices, flags, scriptServices.centeredWindow, scriptServices.textColor, 0);
		uint16 answer;
		do {
			do {
				uint16 key;
				const bool read = Formats::readAnimatedKey(flags, frameIndex, key, input);
				WRITE_LE_UINT16(&_playResidentState[0x4964], flags);
				WRITE_LE_UINT16(&_playResidentState[0x512], frameIndex);
				if (!read) return false;
				answer = byte(key);
			} while (answer != 0x1b && (answer < 'N' || answer > 'y'));
			if (_playResidentState[uint16(0x482b + answer)] & 2) answer -= 0x20;
			if (answer == 0x1b) answer = 'N';
		} while (answer != 'Y' && answer != 'N');
		if (answer == 'Y') { quitGame(); return false; }
		scriptServices.drawPlayStatusSeparator(); drawPlayStatusBar();
		_playResidentState[0x39a] = 0;
		return true;
	}
	case Formats::kPlayShowMap: {
		byte *resident = _playResidentState.data();
		const byte xPosition = resident[0x393], yPosition = resident[0x394];
		if (xPosition >= 16 || yPosition >= 16) { services.missing = "full-map stack image index"; return false; }
		uint16 facing;
		switch (resident[0x3cf]) {
		case 'N': facing = 0x20; break; case 'S': facing = 0x21; break;
		case 'E': facing = 0x22; break; case 'W': facing = 0x23; break;
		default: services.missing = "uninitialized full-map facing"; return false;
		}
		if (!resident[0x396]) _activeDisplayPage = 1;
		scriptServices.clearScreenRegion(4);
		drawWindowRecordFrame(0, 0, 39, 24, resident[0x33e]);
		drawText(0x11, 0, Common::String::format("(%u,%u)", xPosition, yPosition), resident[0x346], false);
		scriptServices.drawTrainingEscape();
		byte images[256];
		for (uint16 y = 0; y < 16; ++y) {
			const uint16 visited = READ_LE_UINT16(resident + uint16(0x968c + resident[0x392] * 0x20 + y * 2));
			for (uint16 x = 0; x < 16; ++x) {
				const uint16 mask = READ_LE_UINT16(resident + 0x1760 + x * 2);
				byte image = 0xff;
				if (visited & mask) {
					const byte tile = resident[0x59d6 + x + y * 16];
					if (resident[0x39d]) image = tile & 0x1f;
					else {
						image = resident[0x1720 + (tile >> 2)];
						if (resident[0x392] == 0x29) image = 8;
						else if (resident[0x392] == 0x2a || resident[0x392] == 0x2b) image = 4;
						else if (resident[0x392] == 0x2c) image = 5;
					}
				}
				images[y * 16 + x] = image;
			}
		}
		int top = 0xac;
		for (int y = 0; y < 16; ++y, top -= 11) {
			int left = 0x110;
			for (int x = 15; x >= 0; --x, left -= 16) {
				const uint index = y * 16 + x;
				if (images[index] == 0xff) continue;
				drawPlayFrame(automap, images[index], left, top);
				const byte feature = resident[0x59d6 + index] & 3;
				if (feature && !resident[0x39d]) drawPlayFrame(automap, resident[0x1780 + feature - 1], left - 16, top);
			}
		}
		const byte tile = images[yPosition * 16 + xPosition];
		if (!resident[0x396]) {
			Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
			if (!screen) return false;
			if (screen->format.bytesPerPixel != 1 || screen->w < 320 || screen->h < 200) {
				g_engine->getScreen()->markAllDirty(); return false;
			}
			for (uint y = 0; y < 200; ++y) {
				byte *front = static_cast<byte *>(screen->getBasePtr(0, y));
				byte *back = static_cast<byte *>(_playDisplayPage.getBasePtr(0, y));
				for (uint x = 0; x < 320; ++x) { const byte saved = front[x]; front[x] = back[x]; back[x] = saved; }
			}
			g_engine->getScreen()->markAllDirty(); _activeDisplayPage = 0;
		}
		const int left = xPosition * 16 + 0x20, positionTop = 0xac - yPosition * 11;
		bool showFacing = false;
		for (;;) {
			if (showFacing || tile != 0xff) drawPlayFrame(automap, showFacing ? facing : tile, left, positionTop);
			else fillPixelRectInclusive(left, positionTop, left + 15, positionTop + 10, 0);
			showFacing = !showFacing; g_engine->updateScreen();
			if (!scriptServices.waitScriptTimerTicks(0xfa)) return false;
			if (pollPlayKeyboard() == 0x1b) {
				if (!resident[0x396]) {
					_activeDisplayPage = 1;
					g_engine->getScreen()->copyRectToSurface(static_cast<const byte *>(_playDisplayPage.getPixels()), _playDisplayPage.pitch, 0, 0, 320, 200);
					g_engine->updateScreen();
				}
				return true;
			}
		}
	}
	case Formats::kPlayGameOptions: {
		byte *resident = _playResidentState.data();
		_activeDisplayPage = 0;
		Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
		if (!screen) return false;
		if (screen->format.bytesPerPixel != 1 || screen->w < 248 || screen->h < 168) {
			g_engine->getScreen()->markAllDirty(); return false;
		}
		Common::Array<byte> saved; saved.resize(176 * 144);
		for (uint row = 0; row < 144; ++row) {
			const byte *source = static_cast<const byte *>(screen->getBasePtr(72, 24 + row));
			Common::copy(source, source + 176, saved.begin() + row * 176);
		}
		g_engine->getScreen()->markAllDirty();
		const byte background = resident[0x342], color = resident[0x345];
		fillPixelRectInclusive(72, 24, 247, 167, background);
		drawText(9, 3, glyphString(0x10), color, background, false); drawText(30, 3, glyphString(0x11), color, background, false);
		drawText(9, 20, glyphString(0x12), color, background, false); drawText(30, 20, glyphString(0x13), color, background, false);
		for (uint col = 10; col < 30; ++col) {
			drawText(col, 3, glyphString(0x0e), color, background, false); drawText(col, 20, glyphString(0x0f), color, background, false);
		}
		for (uint row = 4; row < 20; ++row) {
			drawText(9, row, glyphString(0x14), color, background, false); drawText(30, row, glyphString(0x15), color, background, false);
		}
		auto optionText = [&](uint16 offset, byte column, byte row, bool highlight) {
			return drawPlayWrappedText(reinterpret_cast<const char *>(resident + offset), 9, 3, 30, 20,
				column, row, 0, highlight ? 0 : color, highlight ? color : background);
		};
		if (!optionText(0x2b0f, 7, 1, false) || !optionText(0x2b18, 1, 3, false) ||
				!optionText(0x2b2a, 1, 4, false) || !optionText(0x2b3c, 1, 6, false) ||
				!optionText(0x2b4c, 1, 12, false) || !optionText(0x2b55, 1, 14, false) ||
				!optionText(READ_LE_UINT16(resident + 0x4a0), 2, 16, false)) return false;
		bool sound = true, walk = true, disposition = true, delay = true;
		byte key;
		do {
			if (sound) {
				if (!optionText(0x2b69, 15, 3, resident[0x3d0] != 0) ||
						!optionText(0x2b6c, 18, 3, (resident[0x3d0] ^ 1) != 0)) return false;
			}
			if (walk) {
				if (!optionText(0x2b70, 15, 4, resident[0x3d1] != 0) ||
						!optionText(0x2b73, 18, 4, (resident[0x3d1] ^ 1) != 0)) return false;
			}
			if (disposition) {
				for (uint16 i = 0; i < 4; ++i)
					if (!optionText(READ_LE_UINT16(resident + 0x2b78 + i * 2), 6, byte(i + 7), i == resident[0x3d2])) return false;
			}
			if (delay) {
				for (uint16 i = 0; i < 10; ++i) {
					const bool selected = i == resident[0x3d3];
					drawText(19 + i, 15, glyphString(byte(i + '0')), selected ? 0 : color, selected ? color : background, false);
				}
			}
			sound = walk = disposition = delay = false;
			g_engine->updateScreen();
			do { if (shouldQuit()) return false; key = byte(pollPlayKeyboard()); }
			while (key != 0x1b && (key < '1' || key > '4'));
			if (key == '1') { resident[0x3d0] ^= 1; sound = true; }
			else if (key == '2') { resident[0x3d1] ^= 1; walk = true; }
			else if (key == '3') { if (++resident[0x3d2] > 3) resident[0x3d2] = 0; disposition = true; }
			else if (key == '4') { if (++resident[0x3d3] > 9) resident[0x3d3] = 0; delay = true; }
		} while (key != 0x1b);
		g_engine->getScreen()->copyRectToSurface(saved.data(), 176, 72, 24, 176, 144);
		g_engine->updateScreen(); _activeDisplayPage = 1;
		return true;
	}
	case Formats::kPlayDismissHireling: {
		byte *resident = _playResidentState.data();
		_activeDisplayPage = 0;
		scriptServices.drawTrainingEscape();
		const uint16 prompt = READ_LE_UINT16(resident + 0x2ab4);
		resident[uint16(prompt + 16)] = byte(resident[0x426] + '0');
		scriptServices.drawCenteredMessage(reinterpret_cast<const char *>(resident + prompt));
		resident[0x430] = 1;
		for (;;) {
			byte key;
			do {
				if (shouldQuit()) return false;
				key = byte(pollPlayKeyboard());
			} while (key != 0x1b && (key < '1' || key > byte(resident[0x426] + '0')));
			if (key == 0x1b) break;
			const uint16 partyIndex = key - '1';
			const int16 roster = int16(READ_LE_UINT16(resident + 0x416 + partyIndex * 2));
			if (roster >= 24) {
				if (!Formats::WorldData::removePartyRosterSlot(resident, _playResidentState.size(), uint16(roster))) return false;
				resident[0x430] = 3;
				break;
			}
		}
		scriptServices.drawPlayStatusSeparator();
		return Formats::WorldData::handleDirtyRegions(resident, _playResidentState.size(), scriptServices);
	}
	case Formats::kPlayReorderParty: {
		byte *resident = _playResidentState.data();
		const byte lastKey = byte(resident[0x426] + '0');
		const uint16 firstPrompt = READ_LE_UINT16(resident + 0x2ad4), secondPrompt = READ_LE_UINT16(resident + 0x2ad6);
		resident[uint16(firstPrompt + 14)] = lastKey;
		resident[uint16(secondPrompt + 10)] = lastKey;
		_activeDisplayPage = 0;
		Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
		if (!screen) return false;
		if (screen->format.bytesPerPixel != 1 || screen->w < 248 || screen->h < 112) {
			g_engine->getScreen()->markAllDirty(); return false;
		}
		Common::Array<byte> saved; saved.resize(176 * 48);
		for (uint row = 0; row < 48; ++row) {
			const byte *source = static_cast<const byte *>(screen->getBasePtr(72, 64 + row));
			Common::copy(source, source + 176, saved.begin() + row * 176);
		}
		g_engine->getScreen()->markAllDirty();
		const byte background = resident[0x342], color = resident[0x345];
		fillPixelRectInclusive(72, 64, 247, 111, background);
		drawText(9, 8, glyphString(0x10), color, background, false); drawText(30, 8, glyphString(0x11), color, background, false);
		drawText(9, 13, glyphString(0x12), color, background, false); drawText(30, 13, glyphString(0x13), color, background, false);
		for (uint col = 10; col < 30; ++col) {
			drawText(col, 8, glyphString(0x0e), color, background, false); drawText(col, 13, glyphString(0x0f), color, background, false);
		}
		for (uint row = 9; row < 13; ++row) {
			drawText(9, row, glyphString(0x14), color, background, false); drawText(30, row, glyphString(0x15), color, background, false);
		}
		auto promptText = [&](uint16 offset, byte column, byte row) {
			return drawPlayWrappedText(reinterpret_cast<const char *>(resident + offset), 9, 8, 30, 13,
				column, row, 0, color, background);
		};
		if (!promptText(firstPrompt, 2, 1) || !promptText(secondPrompt, 6, 2) ||
				!promptText(READ_LE_UINT16(resident + 0x4a0), 2, 4)) return false;
		g_engine->updateScreen();
		auto readSlot = [&]() {
			byte key;
			do { if (shouldQuit()) return byte(0x1b); key = byte(pollPlayKeyboard()); }
			while (key != 0x1b && (key < '1' || key > lastKey));
			return key;
		};
		byte first = readSlot(), second = 0x1b;
		if (first != 0x1b) {
			drawText(28, 9, glyphString(first), color, background, true);
			second = readSlot();
			if (second != 0x1b) {
				drawText(28, 10, glyphString(second), color, background, true);
				first -= '1'; second -= '1';
			}
		}
		g_engine->getScreen()->copyRectToSurface(saved.data(), 176, 72, 64, 176, 48);
		if (first != 0x1b && second != 0x1b) {
			if (first >= 8 || second >= 8) return false;
			const uint16 savedSlot = READ_LE_UINT16(resident + 0x416 + first * 2);
			WRITE_LE_UINT16(resident + 0x416 + first * 2, READ_LE_UINT16(resident + 0x416 + second * 2));
			WRITE_LE_UINT16(resident + 0x416 + second * 2, savedSlot);
			if (first != second) drawPlayPartyList();
		}
		g_engine->updateScreen();
		_activeDisplayPage = 1;
		return !shouldQuit();
	}
	case Formats::kPlayBashDoor: {
		byte *resident = _playResidentState.data();
		const uint16 cell = uint16(0x59d6 + resident[0x393] + resident[0x394] * 16);
		const byte terrain = (resident[cell] >> (resident[0x59c7] & 31)) & 3;
		auto moveForward = [&]() {
			return Formats::WorldData::moveParty(false, resident, _playResidentState.size(), services) &&
				services.performPlayCommandAction(Formats::kPlayAdvanceTime, 1);
		};
		if (resident[0x39d] == 1 || !terrain || !(resident[0x59c8] & resident[0x59c6] & 0x55))
			return moveForward();
		if (terrain != 2) { services.showBlockedMessage(1); return true; }
		const int16 count = int16(READ_LE_UINT16(resident + 0x426));
		if (count <= 0) return false;
		const uint16 first = READ_LE_UINT16(resident + 0x416);
		if (first >= 48) return false;
		byte might = resident[0x7e20 + first * 0x82 + 0x6b];
		if (count > 1) {
			const uint16 second = READ_LE_UINT16(resident + 0x418);
			if (second >= 48) return false;
			might += resident[0x7e20 + second * 0x82 + 0x6b];
		}
		Formats::ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
		uint16 value;
		if (!rng.range(10, 109, value)) return false;
		const byte roll = byte(value) / 10;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		if (roll != 5 && resident[0x5998] > byte(might + roll)) {
			services.showBlockedMessage(2);
			return true;
		}
		if (!rng.range(1, 100, value)) return false;
		WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
		if (byte(value) < 51) {
			_activeDisplayPage = 0;
			uint16 variant;
			if (!Formats::WorldData::showRandomTrap(resident, _playResidentState.size(), variant, scriptServices) ||
					!Formats::WorldData::applyPartyTrap(resident, _playResidentState.size(), byte(variant), 0, scriptServices))
				return false;
			resident[0x430] = 3;
			return Formats::WorldData::handleDirtyRegions(resident, _playResidentState.size(), scriptServices);
		}
		const uint16 tile = uint16(resident[0x394] * 16 + resident[0x393]);
		resident[0x59c8] = ((resident[0x59d6 + tile] & resident[0x59c6]) >> 1) ^ resident[0x59c8];
		resident[0x5ad6 + tile] = resident[0x59c8];
		return moveForward();
	}
	case Formats::kPlayUnlockDoor: {
		byte *resident = _playResidentState.data();
		_activeDisplayPage = 0;
		if (resident[0x39d]) return true;
		const uint16 cell = uint16(0x59d6 + resident[0x393] + resident[0x394] * 16);
		const byte facingBits = resident[cell] & resident[0x59c6];
		if ((facingBits >> (resident[0x59c7] & 31)) != 2) return true;
		uint16 message;
		if (!(resident[0x59c8] & (facingBits >> 1))) message = 3;
		else {
			uint16 selected;
			if (!scriptServices.readEligibleMember(selected)) return false;
			if (selected == 0x1b) { drawPlayStatusBar(); return true; }
			const uint16 slot = READ_LE_UINT16(resident + 0x416 + selected * 2);
			if (slot >= 48) return false;
			Formats::ResidentRandom rng(READ_LE_UINT16(resident + 0x4a14));
			uint16 random;
			if (!rng.range(1, 100, random)) return false;
			WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
			const byte roll = byte(random);
			if (roll < 96 && roll <= resident[0x7e20 + slot * 0x82 + 0x1e]) {
				const uint16 tile = uint16(resident[0x394] * 16 + resident[0x393]);
				resident[0x59c8] = ((resident[0x59d6 + tile] & resident[0x59c6]) >> 1) ^ resident[0x59c8];
				resident[0x5ad6 + tile] = resident[0x59c8];
				message = 4;
			} else {
				if (!rng.range(1, 100, random)) return false;
				WRITE_LE_UINT16(resident + 0x4a14, rng.seed());
				if (resident[0x5999] < byte(random)) {
					uint16 variant;
					if (!Formats::WorldData::showRandomTrap(resident, _playResidentState.size(), variant, scriptServices) ||
							!Formats::WorldData::applyPartyTrap(resident, _playResidentState.size(), byte(variant), 0, scriptServices))
						return false;
					resident[0x430] = 3;
					return Formats::WorldData::handleDirtyRegions(resident, _playResidentState.size(), scriptServices);
				}
				message = 2;
			}
		}
		services.showBlockedMessage(message);
		return true;
	}
	case Formats::kPlaySetPageZero: _activeDisplayPage = 0; return true;
	case Formats::kPlaySetPageOne: _activeDisplayPage = 1; return true;
	case Formats::kPlayDrawIndoorPanel: drawPlayIndoorSidePanel(); g_engine->updateScreen(); return true;
	case Formats::kPlayDrawOutdoorPanel: drawOutdoorPanel(); g_engine->updateScreen(); return true;
	case Formats::kPlayDrawPartyList: drawPlayPartyList(); g_engine->updateScreen(); return true;
	case Formats::kPlaySearch: return processPlaySearch();
	case Formats::kPlayRest:
		return Formats::WorldData::processRest(_playResidentState.data(), _playResidentState.size(), scriptServices);
	case Formats::kPlayScreenReset: {
		WRITE_LE_UINT16(&_playResidentState[0x4e04], 0);
		Graphics::Surface *screen = g_engine->getScreen()->surfacePtr();
		if (!screen) return false;
		if (screen->format.bytesPerPixel != 1 || screen->w < 320 || screen->h < 200) {
			g_engine->getScreen()->markAllDirty(); return false;
		}
		for (uint y = 0; y < 200; ++y) {
			const byte *source = static_cast<const byte *>(screen->getBasePtr(0, y));
			byte *destination = static_cast<byte *>(_playDisplayPage.getBasePtr(0, y));
			Common::copy(source, source + 320, destination);
		}
		g_engine->getScreen()->markAllDirty();
		_activeDisplayPage = 1;
		scriptServices.clearScreenRegion(8);
		drawPlayPartyList();
		if (READ_LE_UINT16(&_playResidentState[0x4e04])) drawPlayStatusBar();
		redrawPlayView();
		if (_playResidentState[0x3ce] == 1) drawOutdoorPanel(); else drawPlayIndoorSidePanel();
		g_engine->getScreen()->copyRectToSurface(static_cast<const byte *>(_playDisplayPage.getPixels()), _playDisplayPage.pitch, 0, 0, 320, 200);
		g_engine->updateScreen(); _activeDisplayPage = 1;
		WRITE_LE_UINT16(&_playResidentState[0x4e04], uint16(READ_LE_UINT16(&_playResidentState[0x4e04]) + 1));
		return true;
	}
	case Formats::kPlayTurn:
		return Formats::WorldData::turnParty(argument, _playResidentState.data(), _playResidentState.size(), services);
	case Formats::kPlayMove:
		return Formats::WorldData::moveParty(argument == 0xf3, _playResidentState.data(), _playResidentState.size(), services);
	case Formats::kPlayAdvanceTime: {
		uint16 slots[8];
		for (uint i = 0; i < ARRAYSIZE(slots); ++i)
			slots[i] = READ_LE_UINT16(&_playResidentState[0x416 + i * 2]);
		Formats::WorldTimeChanges changes;
		if (!Formats::WorldData::advanceTime(argument, _playResidentState.data(), _playResidentState.size(),
				_playResidentState.data() + 0x7e20, 0x1860, slots, ARRAYSIZE(slots),
				int16(READ_LE_UINT16(&_playResidentState[0x426])), changes, &services))
			return false;
		if (changes.redrawDate) {
			_activeDisplayPage = 0;
			drawPlayDateAndFacing();
			g_engine->updateScreen();
		}
		return true;
	}
	default: services.missing = "play command"; return false;
	}
}

} // namespace MM2
} // namespace MM
