/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

#include "gk3/GK3/Actions/NVC.h"

#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/GK3/Timeblock.h"

namespace GK3 {

TYPEINFO_INIT(NVC, Asset, GENERATE_TYPE_ID) {
}

NVC::~NVC() {
	// The compiled scripts are not tracked by the asset system, so this asset owns them.
	for (auto &nounActions : mNounToActions) {
		for (auto &action : nounActions._value) {
			delete action.script.script;
		}
	}
	for (auto &caseLogic : mCaseLogic) {
		delete caseLogic._value.script;
	}
}

void NVC::Load(AssetData &data) {
	ParseFromData(data.bytes.get(), data.length);
}

const Common::Array<Action> &NVC::GetActions(const Common::String &noun) const {
	auto it = mNounToActions.find(noun);
	if (it != mNounToActions.end()) {
		return it->_value;
	} else {
		static Common::Array<Action> mEmptyActions;
		return mEmptyActions;
	}
}

Common::Array<const Action *> NVC::GetActions(const Common::String &noun, const Common::String &verb) const {
	// Find any exact matches for this noun/verb combo.
	Common::Array<const Action *> actions;
	const Common::Array<Action> &actionsForNoun = GetActions(noun);
	for (auto &action : actionsForNoun) {
		if (action.verb.equalsIgnoreCase(verb)) {
			actions.push_back(&action);
		}
	}
	return actions;
}

int NVC::GetActionsCount(const Common::String &noun, const Common::String &verb) const {
	// Similar logic to GetActions above, just doesn't create/return a list.
	int count = 0;
	const Common::Array<Action> &actionsForNoun = GetActions(noun);
	for (auto &action : actionsForNoun) {
		if (action.verb.equalsIgnoreCase(verb)) {
			++count;
		}
	}
	return count;
}

const Action *NVC::GetAction(const Common::String &noun, const Common::String &verb) const {
	// Similar to GetActions, but only returns a single Action.
	const Common::Array<Action> &actionsForNoun = GetActions(noun);
	for (auto &action : actionsForNoun) {
		// This action matches if the action's verb exactly matches the passed in verb.
		if (action.verb.equalsIgnoreCase(verb)) {
			return &action;
		}
	}
	return nullptr;
}

void NVC::ParseFromData(uint8_t *data, uint32_t dataLength) {
	IniReader parser(data, dataLength);
	parser.ReadAll();

	// For all actions in this NVC, figure out what their priority will be.
	// The rule is that a more specific NVC should override a less specific NVC.
	ActionType type = ActionType::Global;
	{
		Timeblock start;
		Timeblock end;
		Timeblock::ParseTimeblockRange(mName, start, end);

		if (start.GetDay() == end.GetDay() && start.GetHour24() == 0 && end.GetHour24() == 23) {
			type = ActionType::Day;
		} else if (start.GetDay() == end.GetDay() && start.GetHour24() != end.GetHour24()) {
			type = ActionType::TimeblockRange;
		} else if (start == end) {
			type = ActionType::Timeblock;
		}
	}

	// Main section contains all the Noun/Verb/Cases on individual lines.
	IniSection mainSection = parser.GetSection("");
	for (auto &line : mainSection.lines) {
		// Each line needs at least a noun, verb, and case.
		if (line.entries.size() < 3) {
			LOG_WARNING("In NVC %s, skipping line with too few entries.", mName.c_str());
			continue;
		}

		Action action;
		action.type = type;

		// The first entry is the noun.
		IniKeyValue &first = line.entries.front();
		action.noun = first.key;

		// Second entry is the verb.
		IniKeyValue &second = line.entries[1];
		action.verb = second.key;

		// Third entry is always the case (requires a bit of trimming/conditioning sometimes).
		IniKeyValue &third = line.entries[2];
		Common::String caseLabel = third.key;
		StringUtil::RemoveAll(caseLabel, '\t'); // TODO: Still needed? We also do this in IniParser layer now.
		caseLabel.trim();
		action.caseLabel = caseLabel;

		// From here, we have some optional stuff.
		for (size_t i = 3; i < line.entries.size(); ++i) {
			IniKeyValue &keyValue = line.entries[i];

			// TODO: Still needed? We also do this in IniParser layer now.
			StringUtil::RemoveAll(keyValue.key, '\t');
			keyValue.key.trim();

			if (keyValue.key.equalsIgnoreCase("Approach")) {
				if (keyValue.value.equalsIgnoreCase("None")) {
					// Do nothing.
				} else if (keyValue.value.equalsIgnoreCase("WalkTo")) {
					action.approach = Action::Approach::WalkTo;
				} else if (keyValue.value.equalsIgnoreCase("Anim")) {
					action.approach = Action::Approach::Anim;
				} else if (keyValue.value.equalsIgnoreCase("Near")) {
					action.approach = Action::Approach::Near;
				} else if (keyValue.value.equalsIgnoreCase("NearModel")) {
					action.approach = Action::Approach::NearModel;
				} else if (keyValue.value.equalsIgnoreCase("Region")) {
					action.approach = Action::Approach::Region;
				} else if (keyValue.value.equalsIgnoreCase("TurnTo")) {
					action.approach = Action::Approach::TurnTo;
				} else if (keyValue.value.equalsIgnoreCase("TurnToModel")) {
					action.approach = Action::Approach::TurnToModel;
				} else if (keyValue.value.equalsIgnoreCase("WalkToSee")) {
					action.approach = Action::Approach::WalkToSee;
				} else {
					LOG_WARNING("In NVC %s, invalid approach: %s", mName.c_str(), keyValue.value.c_str());
				}
			} else if (keyValue.key.hasPrefixIgnoreCase("Targe")) // accommodates typo in at least one NVC file
			{
				action.target = keyValue.value;
			} else if (keyValue.key.equalsIgnoreCase("TalkTo")) {
				action.talkTo = keyValue.value;
			} else if (keyValue.key.equalsIgnoreCase("Script")) {
				// A sheep expression to be evaluated for this item.
				// TODO: Should we compile this immediately, or save it as a string and compile/execute on-demand?
				// TODO: Based on debug output from GK3, the string value is stored SOMEWHERE in memory for debug and dump purposes.
				action.script.text = keyValue.value;

				// Some NVC scripts actually have a typo - missing close bracket.
				// If that's the case, let's add it...might also be able to deal with this by adjusting parser/grammer.
				if (action.script.text.lastChar() != '}') {
					action.script.text.push_back('}');
				}

				// Compile and save script.
				action.script.script = gSheepManager->Compile("Case Evaluation", action.script.text);
			}
		}

		// If a target was specified, but no approach, default to "Walk To" approach.
		if (action.approach == Action::Approach::None && !action.target.empty()) {
			action.approach = Action::Approach::WalkTo;
		}

		// Add item to map.
		auto it = mNounToActions.find(action.noun);
		if (it == mNounToActions.end()) {
			mNounToActions[action.noun] = Common::Array<Action>();
		}
		mNounToActions[action.noun].push_back(action);
	}

	// After all actions have been read in, iterate and save pointers to each in a vector.
	// When action set will be used, we must iterate all actions to map nouns and verbs.
	// Perhaps I can make this more efficient at some point...
	for (auto &mNounToAction : mNounToActions) {
		Common::Array<Action> &actions = mNounToAction._value;
		for (auto &action : actions) {
			mActions.push_back(&action);
		}
	}

	// Some "CASE" values are special, and handled by the system (like ALL, GABE_ALL, GRACE_ALL)
	// But an NVC item can also specify a custom case value. In that case,
	// this section maps the case value to a sheep expression to evaluate, to see whether the case is met.
	IniSection logicSection = parser.GetSection("LOGIC");
	for (auto &line : logicSection.lines) {
		if (line.entries.empty()) {
			continue;
		}

		// Only add this case entry if it isn't a duplicate entry.
		IniKeyValue &first = line.entries.front();
		Common::String caseLabel = first.key;

		// We need to trim the case label to get the right label value.
		// These are often formatted as "CASE    = blah" (note the extra whitespaces after the case label).
		caseLabel.trim(); // TODO: Still needed?

		// Add case to dictionary, if not already in there.
		// Multiple cases are considered an error - only the first is kept.
		auto it = mCaseLogic.find(caseLabel);
		if (it == mCaseLogic.end()) {
			SheepScriptAndText caseLogic;
			caseLogic.text = first.value;

			// Some case conditions have a typo - an extra close bracket at the end (e.g. NOT_DAY1_12P_DIALOGUE_LEFT in R33_ALL.NVC).
			// Drop unmatched trailing close brackets, or the condition fails to compile.
			Common::String condition = first.value;
			int braceDepth = 0;
			for (uint32 i = 0; i < condition.size(); ++i) {
				if (condition[i] == '{') {
					++braceDepth;
				} else if (condition[i] == '}') {
					--braceDepth;
				}
			}
			while (braceDepth < 0 && !condition.empty() && condition.lastChar() == '}') {
				condition.deleteLastChar();
				++braceDepth;
			}
			caseLogic.script = gSheepManager->CompileEval(condition);
			mCaseLogic[caseLabel] = caseLogic;
		} else {
			LOG_WARNING("In NVC %s, multiple case labels exist for %s.", mName.c_str(), caseLabel.c_str());
		}
	}
}

} // namespace GK3
