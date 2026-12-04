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

// A (noun, verb, case) file, also called an "action" file.
// Specifies actions available to player in a specific location
// during a specific time or range of times.
//
// In-memory representation of .NVC assets.
//
#ifndef GK3_GK3_ACTIONS_NVC_H
#define GK3_GK3_ACTIONS_NVC_H

#include "gk3/Engine/Assets/Asset.h"

#include <vector>

#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

class GKActor;
class SheepScript;

struct SheepScriptAndText
{
    // The sheep text; unfortunately required in some cases to check script contents.
    std::string text;

    // The compiled script.
    SheepScript* script = nullptr;
};

enum class ActionType
{
    Global,
    Day,
    TimeblockRange,
    Timeblock
};

struct Action
{
    // The noun is the thing we are interacting with.
    std::string noun;

    // The verb is what action we perform on the noun.
    std::string verb;

    // The "case" for this action. A label that refers to a case under which this action is valid.
    // The label can refer to arbitrary SheepScript that evaluates to true/false in the NVC file.
    // Or, it can refer to a hard-coded global condition (e.g. ALL, GABE_ALL, GRACE_ALL).
    std::string caseLabel;

    // If desired, an approach can be specified. Ego will "approach" the target
    // before executing the associated script.
    enum class Approach
    {
        None,		// no approach; execute immediately
        WalkTo,		// target will be name of a position (as defined in SIF)
        Anim,		// target will be an animation name (.anm file)
        Near,		// target will be name of a position (as defined in SIF)
        NearModel,	// target will be name of a model
        Region,		// target will be name of a region (as defined in SIF)
        TurnTo,		// target will be name of a position (as defined in SIF)
        TurnToModel,// target will be name of a model
        WalkToSee	// target will be name of a model
    };
    Approach approach = Approach::None;

    // A target for the approach; interpreted differently depending on the approach specified.
    std::string target;

    // If specified, executing this action begins talking to this person.
    std::string talkTo;

    // A script to run when this action is executed.
    SheepScriptAndText script;

    // Actions are pulled from different types of NVC files - some are global, some are for specific timeblocks, etc.
    // In some cases, this is relevant to resolve conflicts between actions. A more specific action overrides a global action for example.
    ActionType type = ActionType::Global;

    std::string ToString() const { return "'" + noun + ":" + verb + ":" + caseLabel + "': " + script.text; }
};

class NVC : public Asset
{
    TYPEINFO_SUB(NVC, Asset);
public:
    NVC(const std::string& name, AssetScope scope) : Asset(name, scope) { }

    void Load(AssetData& data);

    const std::vector<Action*>& GetActions() const { return mActions; }
    const std::vector<Action>& GetActions(const std::string& noun) const;
    std::vector<const Action*> GetActions(const std::string& noun, const std::string& verb) const;
    int GetActionsCount(const std::string& noun, const std::string& verb) const;
    const Action* GetAction(const std::string& noun, const std::string& verb) const;

    const std::string_map_ci<SheepScriptAndText>& GetCases() const { return mCaseLogic; }

private:
    // A list of all actions contained in this NVC (not sorted in any particular way).
    // Pointers into the noun-to-action map.
    std::vector<Action*> mActions;

    // Mapping of noun to actions.
    std::string_map_ci<std::vector<Action>> mNounToActions;

    // Mapping of case name to sheep script to eval.
    std::string_map_ci<SheepScriptAndText> mCaseLogic;

    void ParseFromData(uint8_t* data, uint32_t dataLength);
};

} // namespace GK3

#endif
