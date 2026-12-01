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

 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.

 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "common/algorithm.h"
#include "common/serializer.h"
#include "common/stack.h"
#include "common/config-manager.h"
#include "common/random.h"

#include "graphics/fontman.h"

#include "engines/nancy/nancy.h"
#include "engines/nancy/input.h"
#include "engines/nancy/sound.h"
#include "engines/nancy/font.h"
#include "engines/nancy/graphics.h"

#include "engines/nancy/puzzledata.h"

#include "engines/nancy/action/actionmanager.h"
#include "engines/nancy/action/actionrecord.h"

#include "engines/nancy/action/secondarymovie.h"
#include "engines/nancy/action/soundrecords.h"

#include "engines/nancy/state/scene.h"
namespace Nancy {
namespace Action {

ActionManager::~ActionManager() {
	clearActionRecords();
}

void ActionManager::handleInput(NancyInput &input) {
	bool setHoverCursor = false;
	for (auto &rec : _records) {
		if (rec->_isActive && !rec->_isDone) {
			// First, loop through all records and handle special cases.
			// This needs to be a separate loop to handle Overlays as a special case
			// (see note in Overlay::handleInput())
			rec->handleInput(input);
		}
	}

	for (auto &rec : _records) {
		if (	rec->_isActive &&
				!rec->_isDone &&
				rec->_hasHotspot &&
				rec->_hotspot.isValidRect() && // Needed for nancy2 scene 1600
				NancySceneState.getViewport().convertViewportToScreen(rec->_hotspot).contains(input.mousePos)) {
			if (!setHoverCursor) {
				// Hotspots may overlap, but we want the hover cursor for the first one we encounter
				// This fixes the stairs in nancy3
				g_nancy->_cursor->setCursorType(rec->getHoverCursor(), rec->cursorSetFromScript());
				setHoverCursor = true;
			}

			if (input.input & NancyInput::kLeftMouseButtonUp) {
				input.input &= ~NancyInput::kLeftMouseButtonUp;

				rec->_cursorDependency = nullptr;
				processDependency(rec->_dependencies, *rec, false);

				if (!rec->_dependencies.satisfied) {
					if (rec->_cursorDependency != nullptr) {
						NancySceneState.playItemCantSound(
							rec->_cursorDependency->label,
							(g_nancy->getGameType() <= kGameTypeNancy2 && rec->_cursorDependency->condition == kCursInvNotHolding));
					} else {
						continue;
					}
				} else {
					rec->_state = ActionRecord::ExecutionState::kActionTrigger;
					if (rec->runsOnClick()) {
						rec->execute();
					}

					input.eatMouseInput();

					if (rec->_cursorDependency) {
						int16 item = rec->_cursorDependency->label;

						// Re-add the object to the inventory unless it's marked as a one-time use
						if (item == NancySceneState.getHeldItem() && item != -1) {
							auto *inventoryData = GetEngineData(INV);
							assert(inventoryData);

							switch (inventoryData->itemDescriptions[item].keepItem) {
							case kInvItemKeepAlways :
								if (g_nancy->getGameType() >= kGameTypeNancy3) {
									// In nancy3 and up this means the object remains in hand, so do nothing
									// Older games had the kInvItemReturn behavior instead
									break;
								}

								// fall through
							case kInvItemReturn :
								NancySceneState.addItemToInventory(item);
								// fall through
							case kInvItemUseThenLose :
								NancySceneState.setHeldItem(-1);
								break;
							}
						}

						rec->_cursorDependency = nullptr;
					}

				}

				break;
			}
		}
	}
}

// Timer dependencies that can take their seconds from the BSUM timer durations table
static bool isTimerDurationDependency(DependencyType type) {
	return g_nancy->getGameType() >= kGameTypeNancy9 && g_nancy->getGameType() <= kGameTypeNancy11 &&
		(type == DependencyType::kTimerLessThanDependencyTime || type == DependencyType::kTimerGreaterThanDependencyTime);
}

void ActionManager::addNewActionRecord(Common::SeekableReadStream &inputData, const Common::String &includeSource) {
	ActionRecord *newRecord = createAndLoadNewRecord(inputData);
	if (!newRecord) {
		inputData.seek(0x30);
		byte ARType = inputData.readByte();

		warning("Action Record type %i is unimplemented or invalid!", ARType);
		return;
	}
	newRecord->_includeSource = includeSource;
	_records.push_back(newRecord);
}

ActionRecord *ActionManager::createAndLoadNewRecord(Common::SeekableReadStream &inputData) {
	inputData.seek(0);
	char descBuf[0x30];
	inputData.read(descBuf, 0x30);
	descBuf[0x2F] = '\0';
	byte ARType = inputData.readByte();
	byte execType = inputData.readByte();

	if (g_nancy->getGameType() >= kGameTypeNancy16) {
		// Nancy16 moved the dependencies in front of the record data, where they
		// are preceded by their count and followed by an end marker
		ActionRecord *newRecord = createActionRecord(ARType, &inputData);
		if (!newRecord) {
			newRecord = new Unimplemented();
		}

		newRecord->_description = descBuf;
		newRecord->_type = ARType;
		newRecord->_execType = (ActionRecord::ExecutionType)execType;

		uint32 numDependencies = inputData.readUint32LE();
		if (numDependencies) {
			readDependencies(inputData, *newRecord, numDependencies, 16);
		} else {
			newRecord->_isActive = true;
		}

		char endMarker[0x21] = {};
		inputData.read(endMarker, 0x20);
		if (Common::String(endMarker) != "EndOfDeps") {
			warning("Action record type %u has malformed dependency data, description:\n%s", ARType, descBuf);
		}

		newRecord->readData(inputData);
		return newRecord;
	}

	ActionRecord *newRecord = createActionRecord(ARType, &inputData);

	if (!newRecord) {
		newRecord = new Unimplemented();
	}

	newRecord->_description = descBuf;
	newRecord->_type = ARType;
	newRecord->_execType = (ActionRecord::ExecutionType)execType;

	newRecord->readData(inputData);

	// If the remaining data is less than the total data, there must be dependencies at the end of the chunk
	int64 dataRemaining = inputData.size() - inputData.pos();
	if (dataRemaining > 0 && newRecord->getRecordTypeName() != "Unimplemented") {
		// Each dependency is 12 (up to nancy2) or 16 (nancy3 and up) bytes long
		uint singleDepSize = g_nancy->getGameType() <= kGameTypeNancy2 ? 12 : 16;
		uint numDependencies = dataRemaining / singleDepSize;
		if (dataRemaining % singleDepSize) {
			warning("Action record type %u, %s has incorrect read size!\ndescription:\n%s",
				newRecord->_type,
				newRecord->getRecordTypeName().c_str(),
				newRecord->_description.c_str());

				delete newRecord;

				newRecord = new Unimplemented();
				newRecord->_description = descBuf;
				newRecord->_type = ARType;
				newRecord->_execType = (ActionRecord::ExecutionType)execType;
		}

		if (numDependencies == 0) {
			newRecord->_dependencies.satisfied = true;
		}

		readDependencies(inputData, *newRecord, numDependencies, singleDepSize);
	} else {
		// Set new record to active if it doesn't depend on anything
		newRecord->_isActive = true;
	}

	return newRecord;
}

void ActionManager::readDependencies(Common::SeekableReadStream &inputData, ActionRecord &record, uint numDependencies, uint singleDepSize) {
	Common::Stack<DependencyRecord *> depStack;
	depStack.push(&record._dependencies);

	// Initialize the dependencies data
	for (uint16 i = 0; i < numDependencies; ++i) {
		depStack.top()->children.push_back(DependencyRecord());
		DependencyRecord &dep = depStack.top()->children.back();

		if (singleDepSize == 12) {
			dep.type = (DependencyType)inputData.readByte();
			dep.label = inputData.readByte();
			dep.condition = inputData.readByte();
			dep.orFlag = inputData.readByte();
		} else if (singleDepSize == 16) {
			dep.type = (DependencyType)inputData.readUint16LE();
			dep.label = inputData.readUint16LE();
			dep.condition = inputData.readUint16LE();
			dep.orFlag = inputData.readUint16LE();
		}

		dep.hours = inputData.readSint16LE();
		dep.minutes = inputData.readSint16LE();
		dep.seconds = inputData.readSint16LE();
		dep.milliseconds = inputData.readSint16LE();

		switch (dep.type) {
		case DependencyType::kElapsedPlayerTime:
		case DependencyType::kSceneCount:
			// These keep their own data in the time fields, which isn't a duration
			break;
		case DependencyType::kOpenParenthesis:
			depStack.push(&dep);
			break;
		case DependencyType::kCloseParenthesis:
			depStack.top()->children.pop_back();
			depStack.pop();
			break;
		default:
			if (dep.hours != -1 || dep.minutes != -1 || dep.seconds != -1) {
				int16 seconds = dep.seconds;
				if (seconds >= kTimerDurationIndexBase && isTimerDurationDependency(dep.type)) {
					auto *bootSummary = GetEngineData(BSUM);
					assert(bootSummary);

					uint index = seconds - kTimerDurationIndexBase;
					if (index < bootSummary->timerDurations.size()) {
						seconds = bootSummary->timerDurations[index];
					}
				}

				dep.timeData = ((dep.hours * 60 + dep.minutes) * 60 + seconds) * 1000 + dep.milliseconds;
			}

			break;
		}
	}
}

void ActionManager::processActionRecords() {
	_activatedRecordsThisFrame.clear();

	for (auto record : _records) {
		if (record->_isDone) {
			continue;
		}

		// Process dependencies every call. We make sure to ignore cursor dependencies,
		// as they are only handled when calling from handleInput(). Nancy16 checks
		// them every frame, like any other dependency.
		processDependency(record->_dependencies, *record,
			record->canHaveHotspot() && g_nancy->getGameType() <= kGameTypeNancy15);
		record->_isActive = _previousRecordWasExecuted = record->_dependencies.satisfied;

		if (record->_isActive) {
			_executedRecordTypes[record->_type] = true;

			if(record->_state == ActionRecord::kBegin) {
				_activatedRecordsThisFrame.push_back(record);
			}

			record->execute();
		}

		// changeScene() must have been called, abort any further processing.
		// Both old and new behavior is needed (nancy3 intro narration, nancy4 garden gate).
		// Nancy17 runs the rest of the records first, and changes the scene in the
		// next frame (scene 2075, where Bess puts on the costume and a record after
		// the scene change marks that she's wearing it)
		if (g_nancy->getGameType() >= kGameTypeNancy4 && g_nancy->getGameType() < kGameTypeNancy17 &&
				NancySceneState.getState() == State::Scene::kLoad) {
			return;
		}
	}

	synchronizeMovieWithSound();
	debugDrawHotspots();
}

// How a player time dependency compares the clock against its time. Titles
// before nancy3 have no condition, and always wait for the time to pass.
enum PlayerTimeComparison {
	kPlayerTimeAfter	= 0,
	kPlayerTimeBefore	= 1,
	kPlayerTimeEqual	= 2,
	kPlayerTimeBetween	= 3		// Nancy11+
};

// A value-table test dependency with this in its hours field compares against
// another value instead of a constant
static const int16 kValueTestAgainstValue = 1;

// A value index that doesn't point to any value
static const int16 kNoValueIndex = 0xFF;

// Reads a value for a value-table test dependency. Combo values are truncated,
// and an invalid index leaves the given default in place.
static int32 getValueTestValue(const TableData &table, int16 index, int32 defaultValue) {
	if (index == kNoValueIndex) {
		return defaultValue;
	}

	uint numSingleValues = table.getNumSingleValues();
	if ((uint16)index < numSingleValues) {
		return table.getSingleValue(index);
	}

	return (int32)table.getComboValue(index - numSingleValues);
}

// Nancy14 repurposed dependency type 13 as a value-table test: the label is a
// value index, the milliseconds field the threshold, and the condition the
// comparison (value OP threshold). The rooftop fight's win/lose scene changes use
// it against the fighters' health. Type 13 was Nancy11's software-timer less-than
// check; Nancy12 moved the timer checks to types 22-25, freeing it. Type 14 is
// unused from Nancy12 on (the original aborts on it).
static bool evaluateValueTestDependency(const DependencyRecord &dep) {
	TableData *table = (TableData *)NancySceneState.getPuzzleData(TableData::getTag());
	assert(table);

	// The threshold is the raw milliseconds field, matching the type-10 resource
	// test (kElapsedPlayerDay) that shares this layout. When the hours field is
	// kValueTestAgainstValue, the milliseconds field is a value index instead.
	int32 threshold = dep.milliseconds;

	// Nancy16 indexes every value with a signed byte (-1 is the day), and
	// reads unset values as 0
	if (g_nancy->getGameType() >= kGameTypeNancy16) {
		if (dep.hours == kValueTestAgainstValue) {
			threshold = table->getValueOrZero((byte)dep.milliseconds);
		}

		return TableData::compare(table->getValueOrZero((byte)dep.label), threshold, dep.condition);
	}

	if (dep.hours == kValueTestAgainstValue) {
		threshold = getValueTestValue(*table, dep.milliseconds, threshold);
	}

	int32 value = getValueTestValue(*table, dep.label, 0);

	// Nancy14 compares unset values as they are, Nancy15 fails the test
	if (g_nancy->getGameType() >= kGameTypeNancy15 && (value == kNoTableValue || threshold == kNoTableValue)) {
		return false;
	}

	return TableData::compare(value, threshold, dep.condition);
}

// Nancy15+ dependencies that act on a player character name them in the
// otherwise unused hours field, with kPlayerCharacterActive standing for
// whoever is being played at the time.
static uint dependencyCharacter(const DependencyRecord &dep) {
	if (g_nancy->getGameType() >= kGameTypeNancy15 && dep.hours >= 0 && dep.hours != kPlayerCharacterActive) {
		return dep.hours;
	}

	return g_nancy->getPlayerCharacter();
}

void ActionManager::processDependency(DependencyRecord &dep, ActionRecord &record, bool doNotCheckCursor) {
	if (dep.children.size()) {
		// Recursively process child dependencies
		for (uint i = 0; i < dep.children.size(); ++i) {
			processDependency(dep.children[i], record, doNotCheckCursor);
		}

		// An orFlag marks that its corresponding dependency and the one after it
		// mutually satisfy each other; if one is satisfied, so is the other. The effect
		// can be chained indefinitely (for example, the chiming clock in nancy3)
		for (uint i = 0; i < dep.children.size(); ++i) {
			if (dep.children[i].orFlag) {
				// Found an orFlag, start going down the chain of dependencies with orFlags
				bool foundSatisfied = false;
				for (uint j = i; j < dep.children.size(); ++j) {
					if (dep.children[j].satisfied) {
						// A dependency has been satisfied
						foundSatisfied = true;
						break;
					}

					if (!dep.children[j].orFlag) {
						// orFlag chain ended, no satisfied dependencies
						break;
					}
				}

				if (foundSatisfied) {
					for (; i < dep.children.size(); ++i) {
						dep.children[i].satisfied = true;
						if (!dep.children[i].orFlag) {
							// Last element of orFlag chain
							break;
						}
					}
				}
			}
		}

		// If all children are satisfied, so is the parent
		dep.satisfied = true;
		for (uint i = 0; i < dep.children.size(); ++i) {
			if (!dep.children[i].satisfied) {
				dep.satisfied = false;
				break;
			}
		}
	} else {
		// Vampire, nancy1 and nancy2 stop evaluating a dependency once it's satisfied.
		// Cursor dependencies are exempt, since they're handled when clicking on a hotspot
		if (g_nancy->getGameType() <= kGameTypeNancy2 && dep.satisfied && dep.type != DependencyType::kCursorType) {
			return;
		}

		switch (dep.type) {
		case DependencyType::kNone:
			dep.satisfied = true;
			break;
		case DependencyType::kInventory:
			dep.satisfied = NancySceneState.hasCharacterItem(dependencyCharacter(dep), dep.label) == dep.condition;

			break;
		case DependencyType::kEvent:
			if (NancySceneState.getEventFlag(dep.label, dep.condition)) {
				// nancy1 has code for some timer array that never gets used
				// and is discarded from nancy2 onward
				dep.satisfied = true;
			} else {
				dep.satisfied = false;
			}

			break;
		case DependencyType::kLogic:
			if (g_nancy->getGameType() <= kGameTypeNancy2) {
				// First few games used 2 for false and 1 for true, but we store them the
				// other way around here. So, we need to check for inequality
				if (!NancySceneState.getLogicCondition(dep.label, dep.condition)) {
					// Wait for specified time before satisfying dependency condition
					Time elapsed = NancySceneState._timers.lastTotalTime - NancySceneState.getLogicConditionTimestamp(dep.label);

					if (elapsed >= dep.timeData) {
						dep.satisfied = true;
					} else {
						dep.satisfied = false;
					}
				} else {
					dep.satisfied = false;
				}
			} else {
				dep.satisfied = NancySceneState.getLogicCondition(dep.label, dep.condition);
			}

			break;
		case DependencyType::kElapsedGameTime:
			if (NancySceneState._timers.lastTotalTime >= dep.timeData) {
				dep.satisfied = true;
			} else {
				dep.satisfied = false;
			}

			break;
		case DependencyType::kElapsedSceneTime:
			if (NancySceneState._timers.sceneTime >= dep.timeData) {
				dep.satisfied = true;
			} else {
				dep.satisfied = false;
			}

			break;
		case DependencyType::kElapsedPlayerTime: {
			// We're only interested in the hours and minutes
			int32 playerMinutes = NancySceneState.getPlayerTimeMinutes();
			int32 depMinutes = dep.hours * 60 + dep.minutes;

			if (g_nancy->getGameType() <= kGameTypeNancy2) {
				// Hours and minutes are compared separately
				Time playerTime = NancySceneState.getPlayerTime();
				dep.satisfied = dep.hours <= playerTime.getHours() && dep.minutes <= playerTime.getMinutes();
				break;
			}

			switch (dep.condition) {
			case kPlayerTimeAfter:
				dep.satisfied = depMinutes <= playerMinutes;
				break;
			case kPlayerTimeBefore:
				dep.satisfied = depMinutes >= playerMinutes;
				break;
			case kPlayerTimeEqual:
				dep.satisfied = depMinutes == playerMinutes;
				break;
			case kPlayerTimeBetween: {
				// The end time is stored in the seconds and milliseconds fields.
				// A range that ends before it starts wraps around midnight.
				int32 endMinutes = dep.seconds * 60 + dep.milliseconds;
				if (depMinutes <= endMinutes) {
					dep.satisfied = playerMinutes >= depMinutes && playerMinutes <= endMinutes;
				} else {
					dep.satisfied = (playerMinutes >= depMinutes && playerMinutes < 24 * 60) ||
									(playerMinutes >= 0 && playerMinutes <= endMinutes);
				}

				break;
			}
			default:
				dep.satisfied = false;
				break;
			}

			break;
		}
		case DependencyType::kSceneCount: {
			// Check how many times a scene has been visited.
			// This dependency type keeps its data in the time variables
			// Note: nancy7 completely flipped the meaning of 1 and 2
			int count = NancySceneState.getSceneCounts(dep.hours);

			if (g_nancy->getGameType() >= kGameTypeNancy16) {
				// Nancy16 compares the count the same way it compares resources
				switch (dep.milliseconds) {
				case 0:
					dep.satisfied = count == dep.minutes;
					break;
				case 1:
					dep.satisfied = count > dep.minutes;
					break;
				case 2:
					dep.satisfied = count >= dep.minutes;
					break;
				case 3:
					dep.satisfied = count < dep.minutes;
					break;
				case 4:
					dep.satisfied = count <= dep.minutes;
					break;
				case 5:
					dep.satisfied = count != dep.minutes;
					break;
				default:
					dep.satisfied = false;
					break;
				}

				break;
			}

			switch (dep.milliseconds) {
			case 1:
				if (	(dep.minutes < count && g_nancy->getGameType() <= kGameTypeNancy6) ||
						(dep.minutes > count && g_nancy->getGameType() >= kGameTypeNancy7)) {
					dep.satisfied = true;
				} else {
					dep.satisfied = false;
				}

				break;
			case 2:
				if (	(dep.minutes > count && g_nancy->getGameType() <= kGameTypeNancy6) ||
						(dep.minutes < count && g_nancy->getGameType() >= kGameTypeNancy7)) {
					dep.satisfied = true;
				} else {
					dep.satisfied = false;
				}

				break;
			case 3:
				if (dep.minutes == count) {
					dep.satisfied = true;
				} else {
					dep.satisfied = false;
				}

				break;
			}

			break;
		}
		case DependencyType::kElapsedPlayerDay:
			if (g_nancy->getGameType() >= kGameTypeNancy12) {
				// Nancy12 repurposed dependency type 10 as a resource check (e.g. the
				// car's gas gauge): resource value vs. threshold, by condition modifier.
				int32 resVal = NancySceneState.getCharacterUIResource(dependencyCharacter(dep), dep.label);
				int32 threshold = dep.milliseconds;
				switch (dep.condition) {
				case 0:	// equal
					dep.satisfied = (resVal == threshold);
					break;
				case 1:	// resource greater than the threshold
					dep.satisfied = (resVal > threshold);
					break;
				case 2:	// resource greater than or equal to the threshold
					dep.satisfied = (resVal >= threshold);
					break;
				case 3:	// resource less than the threshold
					dep.satisfied = (resVal < threshold);
					break;
				case 4:	// resource less than or equal to the threshold
					dep.satisfied = (resVal <= threshold);
					break;
				default:
					dep.satisfied = false;
					break;
				}

				break;
			}

			// Satisfied as soon as it's evaluated. Vampire, nancy1 and nancy2 also reset
			// player time dependencies on a day change, but that code can't run, since this
			// dependency is never evaluated again once it's satisfied. Nancy7 to nancy11
			// don't support this dependency at all.
			dep.satisfied = true;
			break;
		case DependencyType::kCursorType: {
			if (g_nancy->getGameType() >= kGameTypeNancy16) {
				// Holding (condition true) or not holding the item. Nothing plays
				// a "can't" sound, and using the item never takes it out of the hand.
				dep.satisfied = (NancySceneState.getHeldItem() == dep.label) == (dep.condition == g_nancy->_true);
				break;
			}

			if (doNotCheckCursor) {
				dep.satisfied = true;
			} else {
				bool isSatisfied = false;
				int heldItem = NancySceneState.getHeldItem();
				if (heldItem == -1 && dep.label == kCursStandard) {
					isSatisfied = true;
				} else {
					if (g_nancy->getGameType() <= kGameTypeNancy2 && dep.condition == kCursInvNotHolding) {
						// Activate if _not_ holding the specified item. Dropped in nancy3
						if (heldItem != dep.label) {
							isSatisfied = true;
						}
					} else {
						// Activate if holding the specified item.
						if (heldItem == dep.label) {
							isSatisfied = true;
						}
					}
				}

				dep.satisfied = isSatisfied;

				if (isSatisfied) {
					// A satisfied dependency must be moved into the _cursorDependency slot, to make sure
					// the remove from/re-add to inventory logic works correctly
					record._cursorDependency = &dep;
				} else {
					if (record._cursorDependency == nullptr) {
						// However, if the current dependency was not satisfied, we only move it into
						// the _cursorDependency slot if nothing else was there before. This ensures
						// the "can't" sound played is the first dependency's
						record._cursorDependency = &dep;
					}
				}
			}

			break;
		}
		case DependencyType::kPlayerTOD:
			if (dep.label == NancySceneState.getPlayerTOD()) {
				dep.satisfied = true;
			} else {
				dep.satisfied = false;
			}

			break;
		case DependencyType::kTimerLessThanDependencyTime:
			if (g_nancy->getGameType() >= kGameTypeNancy14) {
				dep.satisfied = evaluateValueTestDependency(dep);
			} else if (g_nancy->getGameType() >= kGameTypeNancy11) {
				// Nancy11+ checks a software-timer slot (label = slot index)
				dep.satisfied = NancySceneState.isSoftwareTimerActive(dep.label) &&
					NancySceneState.getSoftwareTimerElapsed(dep.label) <= (uint32)dep.timeData;
			} else {
				dep.satisfied = NancySceneState._timers.timerTime <= dep.timeData;
			}

			break;
		case DependencyType::kTimerGreaterThanDependencyTime:
			if (g_nancy->getGameType() >= kGameTypeNancy11) {
				dep.satisfied = NancySceneState.isSoftwareTimerActive(dep.label) &&
					(uint32)dep.timeData < NancySceneState.getSoftwareTimerElapsed(dep.label);
			} else {
				dep.satisfied = NancySceneState._timers.timerTime > dep.timeData;
			}

			break;
		case DependencyType::kTimerIsActive:
			if (g_nancy->getGameType() >= kGameTypeNancy16) {
				// Nancy16 compares the slot's state against the one in the hours field
				dep.satisfied = (NancySceneState.getSoftwareTimerState(dep.label) == dep.hours) == (dep.condition != 0);
			} else {
				// Nancy11+ only: satisfied while the software-timer slot is active
				dep.satisfied = NancySceneState.isSoftwareTimerActive(dep.label);
			}

			break;
		case DependencyType::kTimerEqualsDependencyTime:
		case DependencyType::kTimerBelowDependencyTime:
		case DependencyType::kTimerAboveDependencyTime: {
			// A stopped slot leaves the dependency as it was rather than
			// failing it, so a record armed while the timer ran stays armed
			if (!NancySceneState.isSoftwareTimerActive(dep.label)) {
				break;
			}

			uint32 elapsed = NancySceneState.getSoftwareTimerElapsed(dep.label);

			if (dep.type == DependencyType::kTimerEqualsDependencyTime) {
				dep.satisfied = elapsed == (uint32)dep.timeData;
			} else if (dep.type == DependencyType::kTimerBelowDependencyTime) {
				dep.satisfied = elapsed < (uint32)dep.timeData;
			} else {
				dep.satisfied = (uint32)dep.timeData < elapsed;
			}

			break;
		}
		case DependencyType::kDifficultyLevel:
			if (dep.condition == NancySceneState.getDifficulty()) {
				dep.satisfied = true;
			} else {
				dep.satisfied = false;
			}

			break;
		case DependencyType::kClosedCaptioning:
			if (ConfMan.getBool("subtitles")) {
				if (dep.condition == 2) {
					dep.satisfied = true;
				} else {
					dep.satisfied = false;
				}
			} else {
				if (dep.condition == 1) {
					dep.satisfied = true;
				} else {
					dep.satisfied = false;
				}
			}

			break;
		case DependencyType::kSound:
			if (g_nancy->_sound->isSoundPlaying(dep.label)) {
				dep.satisfied = dep.condition == 1;
			} else {
				dep.satisfied = dep.condition == 0;
			}

			break;
		case DependencyType::kRandom:
			// Pick a random number and compare it with the value in condition
			// This is only executed once
			if (!dep.stopEvaluating) {
				if ((int)g_nancy->_randomSource->getRandomNumber(99) < dep.condition) {
					dep.satisfied = true;
				} else {
					dep.satisfied = false;
				}

				dep.stopEvaluating = true;
			}

			break;
		case DependencyType::kDefaultAR:
			if (g_nancy->getGameType() >= kGameTypeNancy14) {
				// Satisfied while no record of this record's own type, nor of any of
				// the (up to four) extra types listed in the time fields, has executed
				// in the current scene. Once satisfied, it stays satisfied.
				if (!dep.stopEvaluating) {
					const int16 extraTypes[] = { dep.hours, dep.minutes, dep.seconds, dep.milliseconds };
					dep.satisfied = !_executedRecordTypes[record._type];
					for (uint i = 0; i < ARRAYSIZE(extraTypes) && dep.satisfied && extraTypes[i] != 0; ++i) {
						dep.satisfied = !_executedRecordTypes[(byte)extraTypes[i]];
					}

					dep.stopEvaluating = dep.satisfied;
				}
			} else {
				dep.satisfied = !_previousRecordWasExecuted;
			}

			break;
		case DependencyType::kPlayerCharacter:
			// Nancy15+ only: gates a record on who is being played, so the
			// three protagonists can share a scene and each get their own ARs
			dep.satisfied = (g_nancy->getPlayerCharacter() == (uint)dep.label) == (dep.condition != 0);

			break;
		default:
			warning("Unimplemented Dependency type %i", (int)dep.type);
			break;
		}
	}
}

void ActionManager::clearActionRecords(bool nextIsNoArt) {
	for (auto it = _records.begin(); it != _records.end(); ) {
		if ((*it)->survivesSceneChange(nextIsNoArt)) {
			++it;
			continue;
		}
		delete *it;
		it = _records.erase(it);
	}
	_activatedRecordsThisFrame.clear();
	_previousRecordWasExecuted = false;
	memset(_executedRecordTypes, 0, sizeof(_executedRecordTypes));
}

void ActionManager::onPause(bool pause) {
	for (auto &r : _records) {
		if (r->_isActive && !r->_isDone) {
			r->onPause(pause);
		}
	}
}

static bool dependsOnFlags(const DependencyRecord &dependency, const Common::Array<int16> &flags) {
	if (dependency.type == DependencyType::kEvent && Common::find(flags.begin(), flags.end(), dependency.label) != flags.end()) {
		return true;
	}

	for (const DependencyRecord &child : dependency.children) {
		if (dependsOnFlags(child, flags)) {
			return true;
		}
	}

	return false;
}

// The sounds that the frames of a skipped movie start are a part of it, like
// its music, and stop with it; so does the speech that plays when it gets skipped.
// A stopped sound lets its record finish on its own, the same way it would at the
// end of the line. Sounds that change the scene play out.
void ActionManager::stopSkippedMovieSounds(const Common::Array<int16> &movieFlags, bool stopsSpeech) {
	const Common::Array<byte> &speechChannels = g_nancy->getStaticData().soundChannelInfo.speechChannels;
	bool stoppedCaptionedSound = false;

	for (ActionRecord *record : _records) {
		PlaySound *sound = dynamic_cast<PlaySound *>(record);
		if (!sound || !sound->_isActive || sound->_isDone || sound->_state != ActionRecord::kRun ||
				sound->_sceneChange.sceneID != kNoScene || !g_nancy->_sound->isSoundPlaying(sound->_sound)) {
			continue;
		}

		bool isStopped = dependsOnFlags(sound->_dependencies, movieFlags);
		if (stopsSpeech && !isStopped) {
			isStopped = Common::find(speechChannels.begin(), speechChannels.end(), (byte)sound->_sound.channelID) != speechChannels.end();
		}

		if (isStopped) {
			g_nancy->_sound->stopSound(sound->_sound);
			stoppedCaptionedSound |= !sound->_ccText.empty();
		}
	}

	if (stoppedCaptionedSound) {
		NancySceneState.getTextbox().clear();
	}
}

void ActionManager::synchronize(Common::Serializer &ser) {
	// When loading, the records should already have been initialized by scene
	for (auto &rec : _records) {
		ser.syncAsByte(rec->_isActive);
		ser.syncAsByte(rec->_isDone);

		if (ser.isLoading()) {
			// Records restart fresh on load, just like a normal scene entry: clearing
			// _isDone lets one-shot records run again -- chained tutorial narration
			// sounds, conversations, overlays, etc. Anything that must stay "done" is
			// gated by its own dependencies (event flags, scene counts, inventory),
			// which are restored separately. Without this, a sound or conversation
			// that had finished before the save stays silent on load (e.g. the
			// Nancy 10 movement tutorial). _isActive is recomputed from the record's
			// dependencies on the next frame.
			rec->_isDone = false;
		}
	}
}

void ActionManager::synchronizeMovieWithSound() {
	// Improvement:

	// The original engine had really bad timing issues with AVF videos,
	// as it set the next frame time by adding the frame length to the current evaluation
	// time, instead of to the time the previous frame was drawn. As a result, all
	// movie (and SecondaryVideos) frames play about 12 ms slower than they should.
	// This results in some unfortunate issues in nancy4: if we do as the original
	// engine did and just make frames 12 ms slower, some dialogue scenes (like scene 1400)
	// are very visibly not in sync; also, the entire videocam sequence suffers from
	// visible stitches where the scene changes not at the time it was intended to.
	// On the other hand, if instead we don't add those 12ms, that same videocam
	// sequence has a really nasty sound cutoff in the middle of a character speaking.

	// This function intends to fix this issue by subtly manipulating the playback rate
	// of the movie so its length ends up matching that of the sound; if the sound rate was
	// changed instead, we would get slightly off-pitch dialogue, which would be undesirable.

	// The heuristic for catching these cases relies on the scene having a movie and a sound
	// record start at the same frame, and have a (valid) scene change to the same scene.
	PlaySecondaryMovie *movie = nullptr;
	PlaySound *sound = nullptr;

	for (uint i = 0; i < _activatedRecordsThisFrame.size(); ++i) {
		byte type = _activatedRecordsThisFrame[i]->_type;
		// Rely on _type for cheaper type check
		if (type == 53) {
			movie = dynamic_cast<PlaySecondaryMovie *>(_activatedRecordsThisFrame[i]);
		} else if (type == 150 || type == 151 || type == 157) {
			sound = dynamic_cast<PlaySound *>(_activatedRecordsThisFrame[i]);
		}

		if (movie && sound) {
			break;
		}
	}

	if (movie && sound && movie->_sound.name != "NO SOUND") {
		// A movie and a sound both got activated this frame, check if their scene changes match
		if (	movie->_videoSceneChange == PlaySecondaryMovie::kMovieSceneChange &&
				movie->_sceneChange.sceneID == sound->_sceneChange.sceneID &&
				movie->_sceneChange.sceneID != kNoScene) {
			// They match, check how long the sound is...
			Audio::Timestamp length = g_nancy->_sound->getLength(sound->_sound);

			if (length.msecs() != 0) {
				// ..and set the movie's playback speed to match
				movie->_decoder.setRate(Common::Rational(movie->_decoder.getDuration().msecs(), length.msecs()));
			}
		}
	}
}

void ActionManager::debugDrawHotspots() {
	// Draws a rectangle around (non-puzzle) hotspots as well as the id
	// and type of the owning ActionRecord. Hardcoded to font 0 since that's
	// the smallest one available in the engine.
	// The scene clears the picture once a frame, and shows or hides it
	RenderObject &obj = NancySceneState._hotspotDebug;
	if (ConfMan.getBool("debug_hotspots", Common::ConfigManager::kTransientDomain)) {
		const Font *font = g_nancy->_graphics->getFont(0);
		assert(font);
		uint16 yOffset = NancySceneState.getViewport().getCurVerticalScroll();

		for (uint i = 0; i < _records.size(); ++i) {
			ActionRecord *rec = _records[i];
			if (rec->_isActive && !rec->_isDone && rec->_hasHotspot) {
				Common::Rect hotspot = rec->_hotspot;
				hotspot.translate(0, -yOffset);
				hotspot.clip(obj._drawSurface.getBounds());

				if (!hotspot.isEmpty()) {
					const Common::String label = Common::String::format("%u, %s", i, rec->getRecordTypeName().c_str());

					// The fonts of Nancy16 and up are Windows fonts, which have no letters of their
					// own, and the first one isn't always set up, so ScummVM's font draws the names
					if (g_nancy->getGameType() >= kGameTypeNancy16) {
						const Graphics::Font *guiFont = FontMan.getFontByUsage(Graphics::FontManager::kGUIFont);
						guiFont->drawString(&obj._drawSurface, label, hotspot.left, hotspot.bottom - guiFont->getFontHeight() - 2,
							hotspot.width(), obj._drawSurface.format.ARGBToColor(255, 255, 255, 255), Graphics::kTextAlignCenter, 0, true);
					} else {
						font->drawString(&obj._drawSurface, label, hotspot.left, hotspot.bottom - font->getFontHeight() - 2,
							hotspot.width(), 0, Graphics::kTextAlignCenter, 0, true);
					}

					obj._drawSurface.frameRect(hotspot, g_nancy->getGameType() <= kGameTypeNancy12 ? 0xFFFFFF : 0xFFFFFFFF);
				}
			}
		}
	}
}

} // End of namespace Action
} // End of namespace Nancy
