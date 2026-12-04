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

#include "gk3/GK3/Actions/ActionManager.h"

#include "common/util.h"

#include "gk3/GK3/Actions/ActionBar.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Actors/DialogueManager.h"
#include "gk3/GK3/GameProgress.h"
#include "gk3/GK3/GameCamera.h"
#include "gk3/Engine/GEngine.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/Engine/Util/Timers.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/GK3/Timeblock.h"
#include "gk3/GK3/Actions/VerbManager.h"

namespace GK3 {

namespace {
int GetNounVerbCount(const Common::String &noun, const Common::String &verb, VerbType verbType) {
	if (verbType == VerbType::Topic) {
		return gGameProgress->GetTopicCount(noun, verb);
	} else if (verb.equalsIgnoreCase("Z_CHAT")) {
		return gGameProgress->GetChatCount(noun);
	} else {
		return gGameProgress->GetNounVerbCount(noun, verb);
	}
}
} // namespace

ActionManager *gActionManager = nullptr;

ActionManager::~ActionManager() {
	// Clean up any leftover script in the custom action.
	if (mCustomAction.script.script != nullptr) {
		delete mCustomAction.script.script;
	}
}

void ActionManager::Init() {
	// Create action bar, which will be used to choose nouns/verbs by the player.
	mActionBar = new ActionBar();
	mActionBar->SetIsDestroyOnLoad(false);

	// Configure actions report stream.
	ReportStream &actions = gReportManager->GetReportStream("Actions");
	actions.AddOutput(ReportOutput::Debugger | ReportOutput::SharedMemory | ReportOutput::Console);
	actions.AddContent(ReportContent::AllButDateMachineUser);
}

void ActionManager::AddActionSet(const Common::String &assetName) {
	// Read in the asset.
	NVC *actionSet = gAssetManager->LoadAsset<NVC>(assetName, AssetScope::Scene);
	if (actionSet == nullptr) {
		return;
	}

	// Log that we're parsing this NVC.
	gReportManager->Log("Generic", Common::String::format("Reading NVC file: %s", assetName.c_str()));

	// Populate actions map.
	const Common::Array<Action *> &actions = actionSet->GetActions();
	for (auto &action : actions) {
		// Retrieve innermost map for this noun/verb combo.
		string_map_ci<Action *> &actionsForNounVerb = mActions[action->noun][action->verb];

		// Make sure there isn't already an exact noun/verb/case combo present.
		// This is considered an error, and any duplicates are ignored - only the first instance is used.
		auto it = actionsForNounVerb.find(action->caseLabel);
		if (it != actionsForNounVerb.end()) {
			// TODO: ERROR!
			continue;
		}

		// Add action to map.
		actionsForNounVerb[action->caseLabel] = action;

		// Add nouns & verbs to lists/maps.
		// This allows us to convert a noun/verb to a unique integer-based ID, and back again.
		// Doing this primarily to support n$ and v$ requirement in Sheep eval logic...
		auto nounIt = mNounToEnum.find(action->noun);
		if (nounIt == mNounToEnum.end()) {
			mNounToEnum[action->noun] = (int)mNouns.size();
			mNouns.push_back(action->noun);
		}
		auto verbIt = mVerbToEnum.find(action->verb);
		if (verbIt == mVerbToEnum.end()) {
			mVerbToEnum[action->verb] = (int)mVerbs.size();
			mVerbs.push_back(action->verb);
		}
	}

	// Also build custom case logic map.
	const string_map_ci<SheepScriptAndText> &caseLogic = actionSet->GetCases();
	for (const auto &entry : caseLogic) {
		mCaseLogic[entry._key] = entry._value;
	}
}

void ActionManager::AddActionSetIfForTimeblock(const Common::String &assetName, const Timeblock &timeblock) {
	if (IsActionSetForTimeblock(assetName, timeblock)) {
		AddActionSet(assetName);
	}
}

void ActionManager::AddGlobalActionSets(const Timeblock &timeblock) {
	for (auto &actionSet : kGlobalActionSets) {
		AddActionSetIfForTimeblock(actionSet, timeblock);
	}
}

void ActionManager::AddInventoryActionSets(const Timeblock &timeblock) {
	for (auto &actionSet : kInventoryActionSets) {
		AddActionSetIfForTimeblock(actionSet, timeblock);
	}
}

void ActionManager::ClearActionSets() {
	mActions.clear();
	mCaseLogic.clear();
	mNounToEnum.clear();
	mNouns.clear();
	mVerbToEnum.clear();
	mVerbs.clear();
}

bool ActionManager::ExecuteAction(const Common::String &noun, const Common::String &verb, Function<void(const Action *)> finishCallback) {
	// For this noun/verb pair, find the best Action to use in the current scenario.
	Action *action = GetHighestPriorityAction(noun, verb, VerbType::Normal);

	// Execute the action. This handles the null case internally.
	ExecuteActionInternal(action, finishCallback, true, true);

	// Return true if we actually played an action, false if not.
	return action != nullptr;
}

void ActionManager::ExecuteAction(const Action *action, Function<void(const Action *)> finishCallback, bool log) {
	ExecuteActionInternal(action, finishCallback, true, log);
}

bool ActionManager::ExecuteBackgroundAction(const Common::String &noun, const Common::String &verb) {
	Action *action = GetHighestPriorityAction(noun, verb, VerbType::Normal);
	ExecuteActionInternal(action, nullptr, false, true);
	return action != nullptr;
}

void ActionManager::ExecuteSheepAction(const Common::String &sheepName, const Common::String &functionName, Function<void(const Action *)> finishCallback) {
	// Calls a specific function on a specific Sheepscript.
	ExecuteSheepAction("wait CallSheep(\"" + sheepName + "\", \"" + functionName + "\")", finishCallback);
}

void ActionManager::ExecuteSheepAction(const Common::String &sheepScriptText, Function<void(const Action *)> finishCallback) {
	// This is just a custom action using specific NOUN/VERB/CASE values.
	ExecuteCustomAction("SHEEP_COMMAND", "NONE", "NONE", sheepScriptText, finishCallback);
}

void ActionManager::ExecuteCustomAction(const Common::String &noun, const Common::String &verb, const Common::String &caseLabel, const Common::String &sheepScriptText, Function<void(const Action *)> finishCallback) {
	// We should only execute one action at a time.
	if (mCurrentAction != nullptr) {
		// Kind of a HACK, but we need a temp custom object in this case.
		Action tempAction;
		tempAction.noun = noun;
		tempAction.verb = verb;
		tempAction.caseLabel = caseLabel;
		tempAction.script.text = sheepScriptText;
		gReportManager->Log("Actions", Common::String::format("Skipping NVC %s - another action is in progress", tempAction.ToString().c_str()));
		return;
	}

	// Clean up any leftover script from last run.
	if (mCustomAction.script.script != nullptr) {
		delete mCustomAction.script.script;
		mCustomAction.script.script = nullptr;
	}

	// Populate action.
	mCustomAction.noun = noun;
	mCustomAction.verb = verb;
	mCustomAction.caseLabel = caseLabel;

	// Compile script.
	mCustomAction.script.text = sheepScriptText;
	mCustomAction.script.script = gSheepManager->Compile("ActionSheep", "{ " + sheepScriptText + " }");

	// Use normal action flow from here.
	ExecuteActionInternal(&mCustomAction, finishCallback, true, true);
}

void ActionManager::ExecuteDialogueAction(const Common::String &licensePlate, int lineCount, Function<void(const Action *)> finishCallback) {
	ExecuteSheepAction(Common::String::format("wait StartDialogue(\"%s\", %d)", licensePlate.c_str(), lineCount), finishCallback);
}

void ActionManager::WaitForActionsToComplete(const Function<void()> &callback) {
	if (mCurrentAction == nullptr && !IsSkippingCurrentAction()) {
		if (callback != nullptr) {
			callback();
		}
		return;
	} else {
		mAllActionsFinishedCallbacks.push_back(callback);
	}
}

void ActionManager::PerformPendingActionSkip() {
	// Only run this code if we want to do an action skip.
	if (!mWantsActionSkip) {
		return;
	}
	mWantsActionSkip = false;

	// Nothing to do if we don't have an action to skip!
	if (mCurrentAction == nullptr) {
		return;
	}

	// Avoid recursive calls.
	if (mSkipInProgress) {
		return;
	}
	mSkipInProgress = true;

	// Stop any VO or SFX that started playing on or after the start of the action.
	// Assuming that all VO/SFX playing were DUE TO the current action...may not be 100% true. If it's a problem, may have to "tag" sounds somehow.
	gAudioManager->StopOnOrAfterFrame(mCurrentActionStartFrame);

	// The idea here is that the game's execution should immediately "skip" to the end of the current action.
	// The most "global" and unintrusive way I can think to do that is...just run update in a loop until the action is done!
	// So, the game is essentially running in fast-forward, in the background, and not rendering anything until the action has resolved.
	Stopwatch stopwatch;
	int skipCount = 0;
	while (mCurrentAction != nullptr) {
		// When testing the original game, they seem to fast forward in 10 second increments (which is part of the reason action skip breaks the "5 minute timer" part of the game).
		// TODO: Changed this to one when testing, things seemed to work better in some cases. Need to re-investigate the best time here.
		GEngine::Instance()->UpdateGameWorld(0.1f);
		++skipCount;
	}
	gReportManager->Log("Console", Common::String::format("skipped %i times, skip duration: %i msec", skipCount, static_cast<int>(stopwatch.GetMilliseconds())));

	// Do this again AFTER skipping to stop any audio that may have been triggered during the forced updates.
	// TODO: The audio system, or Sheep system, could mayyyybe not play audio during skips. But that might be quite intrusive.
	gAudioManager->StopOnOrAfterFrame(mCurrentActionStartFrame);

	// Also hide any subtitles, since we skipped everything.
	gGK3UI->HideAllCaptions();

	// Done skipping.
	mSkipInProgress = false;

	// If anyone was waiting for all actions to complete before doing something, now they can do it.
	SendAllActionsFinishedCallbacks();
}

const Action *ActionManager::GetAction(const Common::String &noun, const Common::String &verb) const {
	// For any noun/verb pair, there is only ONE possible action that can be performed at any given time.
	// Keep track of the candidate as we iterate from most general/broad to most specific.
	// The most specific valid action will be our candidate.
	const Action *candidate = nullptr;

	// If the verb is an inventory item, handle ANY_OBJECT/ANY_INV_ITEM wildcards for noun/verb.
	Action *action = nullptr;
	bool verbIsInventoryItem = gVerbManager->IsInventoryItem(verb);
	if (verbIsInventoryItem) {
		action = GetHighestPriorityAction("ANY_OBJECT", "ANY_INV_ITEM", VerbType::Normal);
		if (action != nullptr) {
			candidate = action;
		}
	}

	// Find any matches for "ANY_OBJECT" and this verb next.
	action = GetHighestPriorityAction("ANY_OBJECT", verb, VerbType::Normal);
	if (action != nullptr) {
		candidate = action;
	}

	// If the verb is an inventory item, handle noun/ANY_INV_ITEM combo.
	if (verbIsInventoryItem) {
		action = GetHighestPriorityAction(noun, "ANY_INV_ITEM", VerbType::Normal);
		if (action != nullptr) {
			candidate = action;
		}
	}

	// Finally, check for any exact noun/verb matches.
	action = GetHighestPriorityAction(noun, verb, VerbType::Normal);
	if (action != nullptr) {
		candidate = action;
	}
	return candidate;
}

Common::Array<const Action *> ActionManager::GetActions(const Common::String &noun, VerbType verbType) const {
	// "ANY_OBJECT" is a wildcard. Any action with a noun of "ANY_OBJECT" can be valid for any noun passed in.
	// These are lowest-priority, so we do them first (they might be overwritten later).
	Common::HashMap<Common::String, const Action *> verbToAction;
	AddActionsToMap("ANY_OBJECT", verbType, verbToAction);

	// Next, get specific actions for this particular noun.
	Common::HashMap<Common::String, const Action *> verbToActionSpecific;
	AddActionsToMap(noun, verbType, verbToActionSpecific);

	// Combine the two maps.
	// If a verb exists in both maps, the specific version overwrites the more general ANY_OBJECT version.
	for (auto &entry : verbToActionSpecific) {
		verbToAction[entry._key] = entry._value;
	}

	// SO...in GK3, the nouns LADY_HOWARD & ESTELLE both mysteriously also match the noun LADY_H_ESTELLE.
	// I haven't found any data-driven spot where this equivalence is defined. It *may* be hard-coded in the original game?
	// Anyway, either of these nouns should also match LADY_H_ESTELLE noun.
	if (noun.equalsIgnoreCase("LADY_HOWARD") || noun.equalsIgnoreCase("ESTELLE")) {
		verbToActionSpecific.clear();
		AddActionsToMap("LADY_H_ESTELLE", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// Also GRACE and MOSELY both matching GRACE_N_MOSE...
	if (noun.equalsIgnoreCase("GRACE") || noun.equalsIgnoreCase("MOSELY")) {
		verbToActionSpecific.clear();
		AddActionsToMap("GRACE_N_MOSE", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// Also GABRIEL and MOSELY both matching GABE_N_MOSE...
	if (noun.equalsIgnoreCase("GABRIEL") || noun.equalsIgnoreCase("MOSELY")) {
		verbToActionSpecific.clear();
		AddActionsToMap("GABE_N_MOSE", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// Also WILKES and BUCHELLI both matching WILKES_N_BUCHELLI...
	if (noun.equalsIgnoreCase("WILKES") || noun.equalsIgnoreCase("BUCHELLI")) {
		verbToActionSpecific.clear();
		AddActionsToMap("WILKES_N_BUCHELLI", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// Also MALLORY and MACDOUGALL both matching TWO_MEN...
	if (noun.equalsIgnoreCase("MALLORY") || noun.equalsIgnoreCase("MACDOUGALL")) {
		verbToActionSpecific.clear();
		AddActionsToMap("TWO_MEN", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// Also MOSELY, BUTHANE, and BUCHELLI match BUTHANE_MOSE_BUCHELLI...
	if (noun.equalsIgnoreCase("MOSELY") ||
		noun.equalsIgnoreCase("BUTHANE") ||
		noun.equalsIgnoreCase("BUCHELLI")) {
		verbToActionSpecific.clear();
		AddActionsToMap("BUTHANE_MOSE_BUCHELLI", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// Also a boat load of exceptions at Day 2, 2PM, Devil's Armchair...
	if (noun.equalsIgnoreCase("DEAD_CLOTHES_HE1") || noun.equalsIgnoreCase("DEAD_CLOTHES_HE2")) {
		verbToActionSpecific.clear();
		AddActionsToMap("DEAD_CLOTHES", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}
	if (noun.equalsIgnoreCase("DEAD_THROAT_HE1") || noun.equalsIgnoreCase("DEAD_THROAT_HE2")) {
		verbToActionSpecific.clear();
		AddActionsToMap("DEAD_THROATS", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}
	if (noun.equalsIgnoreCase("DEAD_FACES_HE1") || noun.equalsIgnoreCase("DEAD_FACES_HE2")) {
		verbToActionSpecific.clear();
		AddActionsToMap("DEAD_FACES", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// Same thing for the angles in the Church.
	if (noun.equalsIgnoreCase("FOUR_ANGELS1") || noun.equalsIgnoreCase("FOUR_ANGELS2") ||
		noun.equalsIgnoreCase("FOUR_ANGELS3") || noun.equalsIgnoreCase("FOUR_ANGELS4")) {
		verbToActionSpecific.clear();
		AddActionsToMap("FOUR_ANGELS", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// When clicking on an LSR passage (e.g. "LSR_VIRGO"), we also show the actions for LSR as a whole.
	if (noun.hasPrefixIgnoreCase("LSR_")) {
		verbToActionSpecific.clear();
		AddActionsToMap("LSR", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// There's exactly one spot in the entire game (Wine Tasting Room in Day 2, 12PM) where the noun BUTHANE is expected to correlate to MADELINE. Geez.
	if (noun.hasPrefixIgnoreCase("BUTHANE")) {
		verbToActionSpecific.clear();
		AddActionsToMap("MADELINE", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// And another instance (Dining Room in Day 2, 5PM) where the noun BRIDGE_PLAYERS corresponds to four character nouns.
	if (noun.hasPrefixIgnoreCase("LADY_HOWARD") ||
		noun.equalsIgnoreCase("ESTELLE") ||
		noun.equalsIgnoreCase("EMILIO") ||
		noun.equalsIgnoreCase("BUCHELLI")) {
		verbToActionSpecific.clear();
		AddActionsToMap("BRIDGE_PLAYERS", verbType, verbToActionSpecific);
		for (auto &entry : verbToActionSpecific) {
			verbToAction[entry._key] = entry._value;
		}
	}

	// The "Chat" action is only valid if the "Talk" option is not present. Remove "Chat" if "Talk" is present.
	// Not sure where else to check that - this seems like an OK spot.
	auto talkIt = verbToAction.find("TALK");
	if (talkIt != verbToAction.end()) {
		auto chatIt = verbToAction.find("Z_CHAT");
		if (chatIt != verbToAction.end()) {
			verbToAction.erase(chatIt);
		}
	}

	// Finally, convert our map to a vector to return.
	Common::Array<const Action *> viableActions;
	for (auto entry : verbToAction) {
		viableActions.push_back(entry._value);
	}
	return viableActions;
}

bool ActionManager::HasTopicsLeft(const Common::String &noun) const {
	return GetActions(noun, VerbType::Topic).size() > 0;
}

bool ActionManager::IsActionAllowed(const Common::String &noun, const Common::String &verb, const Common::String &caseLabel) {
	return IsCaseMet(noun, verb, caseLabel);
}

Common::String &ActionManager::GetNoun(int nounEnum) {
	return mNouns[MIN((int)mNouns.size() - 1, MAX(nounEnum, 0))];
}

Common::String &ActionManager::GetVerb(int verbEnum) {
	return mVerbs[MIN((int)mVerbs.size() - 1, MAX(verbEnum, 0))];
}

void ActionManager::ShowActionBar(const Common::String &noun, bool centerOnPointer, Function<void(const Action *)> selectCallback) {
	Common::Array<const Action *> actions = GetActions(noun, VerbType::Normal);
	mActionBar->Show(noun, VerbType::Normal, actions, selectCallback, [this]() { OnActionBarCanceled(); }, centerOnPointer);
}

void ActionManager::ShowTopicBar(const Common::String &noun, bool centerOnPointer, Function<void(const Action *)> selectCallback) {
	// See if we have any more topics to discuss with this noun (person).
	// If not, we will pre-emptively cancel the bar and return.
	Common::Array<const Action *> actions = GetActions(noun, VerbType::Topic);
	if (actions.empty()) {
		OnActionBarCanceled();
		return;
	}

	// Rarely, a custom "CANCEL" action exists for this noun (person). One example is talking with Mosely at Devil's Armchair.
	// This applies to normal action bars, but it also applies to topic bars too.
	const Action *cancelAction = GetAction(noun, "CANCEL");
	if (cancelAction != nullptr) {
		actions.push_back(cancelAction);
	}

	// Show topics.
	mActionBar->Show(noun, VerbType::Topic, actions, selectCallback, [this]() { OnActionBarCanceled(); }, centerOnPointer);
}

bool ActionManager::IsActionBarShowing() const {
	return mActionBar->IsShowing();
}

void ActionManager::HideActionBar(bool cancel) const {
	return mActionBar->Hide(cancel);
}

void ActionManager::OnPersist(PersistState &ps) {
	ps.Xfer(mPlayedTopics);
	ps.Xfer(mActionId);

	// Since we aren't going to allow saving/loading during actions,
	// we don't have to worry about saving/loading *most* stuff in here...I hope.
}

bool ActionManager::IsActionSetForTimeblock(const Common::String &assetName, const Timeblock &timeblock) {
	Timeblock start;
	Timeblock end;
	Timeblock::ParseTimeblockRange(assetName, start, end);
	return start <= timeblock && timeblock <= end;
}

bool ActionManager::IsCaseMet(const Common::String &noun, const Common::String &verb, const Common::String &caseLabel, VerbType verbType) const {
	// Empty condition is automatically met.
	if (caseLabel.empty()) {
		return true;
	}

	// Is this custom case logic? If so, check the custom case!
	auto it = mCaseLogic.find(caseLabel);
	if (it != mCaseLogic.end()) {
		// For topics, the case logic indicates when a topic should be available, but it DOES NOT indicate when it should no longer be available!
		// As a general rule, topics should only be discussable once (when the case is met), and then they do not appear again after being discussed.
		if (verbType == VerbType::Topic) {
			// However, there are exceptions...these topics are allowed to appear multiple times magically.
			// TODO: Unsure how the original game differentiates these...might be related to cancel button presence?
			static const char *const kIgnoreImplicitTopicCount[] = {
				"T_HANDSHAKE_A",
				"T_HANDSHAKE_B",
				"T_HANDSHAKE_C",
				"T_HANDSHAKE_D",
				"T_HANDSHAKE_E",
				"T_DEAD_GUYS_X"};
			bool ignoreImplicitTopicCount = false;
			for (const char *ignored : kIgnoreImplicitTopicCount) {
				if (verb.equalsIgnoreCase(ignored)) {
					ignoreImplicitTopicCount = true;
					break;
				}
			}
			if (!ignoreImplicitTopicCount) {
				// If we've already discussed this topic, the noun/verb/case combo will exist in this set.
				// If already present, we should NOT show this topic.
				auto it1 = mPlayedTopics.find(noun);
				if (it1 != mPlayedTopics.end()) {
					auto it2 = it1->_value.find(verb);
					if (it2 != it1->_value.end()) {
						if (it2->_value.contains(caseLabel) > 0) {
							return false;
						}
					}
				}
			}
		}

		// Case evaluation logic may have magic variables n$ and v$.
		// These variables should hold int-based identifiers for the noun/verb of the action we're evaluating.
		// So, look those up and save the indexes!
		int n = mNounToEnum.getVal(noun);
		int v = mVerbToEnum.getVal(verb);

		// Evaluate our condition logic with our n$ and v$ values.
		return gSheepManager->Evaluate(it->_value.script, n, v);
	}

	// Check global case conditions.
	if (caseLabel.equalsIgnoreCase("ALL") ||
		caseLabel.equalsIgnoreCase("GABE_ALL") ||
		caseLabel.equalsIgnoreCase("GRACE_ALL")) {
		// For topics, "ALL" has some strange behavior. Despite appearances, it is not ALWAYS available! It is the last thing to be said about a topic.
		// For example, take JEAN:T_TWO_MEN in Lobby on Day 1, 10AM. If you don't do this special logic, the last dialogue can be played forever.
		// So, get total things that can be said about this topic, and if we are one away from that, this condition is met.
		if (verbType == VerbType::Topic) {
			int topicCount = 0;
			auto it2 = mActions.find(noun);
			if (it2 != mActions.end()) {
				auto it3 = it2->_value.find(verb);
				if (it3 != it2->_value.end()) {
					topicCount = it3->_value.size();
				}
			}
			return gGameProgress->GetTopicCount(noun, verb) == (topicCount - 1);
		}

		// "ALL" is always met!
		if (caseLabel.equalsIgnoreCase("GABE_ALL")) {
			return Common::String(Scene::GetEgoName()).equalsIgnoreCase("Gabriel");
		} else if (caseLabel.equalsIgnoreCase("GRACE_ALL")) {
			return Common::String(Scene::GetEgoName()).equalsIgnoreCase("Grace");
		}
		return true;
	} else if (caseLabel.equalsIgnoreCase("1ST_TIME")) {
		// Condition is met if this is the first time we've executed this action (noun/verb combo).
		return GetNounVerbCount(noun, verb, verbType) == 0;
	} else if (caseLabel.equalsIgnoreCase("2CD_TIME") || caseLabel.equalsIgnoreCase("2ND_TIME")) {
		// A surprising way to abbreviate "2nd time"...
		// Condition is met if this is the 2nd time we did the action.
		return GetNounVerbCount(noun, verb, verbType) == 1;
	} else if (caseLabel.equalsIgnoreCase("3RD_TIME")) {
		// And again for good measure. True if this is the 3rd time we did the action.
		return GetNounVerbCount(noun, verb, verbType) == 2;
	} else if (caseLabel.equalsIgnoreCase("OTR_TIME")) {
		// Condition is met if this IS NOT the first time we've executed this action (noun/verb combo).
		// However, if 2nd/3rd time actions exist, they will have higher priority than this one.
		return GetNounVerbCount(noun, verb, verbType) > 0;
	} else if (caseLabel.equalsIgnoreCase("DIALOGUE_TOPICS_LEFT")) {
		// Condition is met if there are any "topic" type actions available for this noun.
		return HasTopicsLeft(noun);
	} else if (caseLabel.equalsIgnoreCase("NOT_DIALOGUE_TOPICS_LEFT")) {
		// Condition is met if there are no more "topic" type actions available for this noun.
		return !HasTopicsLeft(noun);
	} else if (caseLabel.equalsIgnoreCase("TIME_BLOCK")) {
		// This condition always returns true.
		// In an NVC file, it typically signifies a variant action for the specific timeblock that overrides one of the general SIF actions.
		return true;
	} else if (caseLabel.equalsIgnoreCase("TIME_BLOCK_OVERRIDE")) {
		// This condition is identical to TIME_BLOCK, but it has higher priority when multiple actions can be used.
		return true;
	} else if (caseLabel.equalsIgnoreCase("EGG")) {
		// TODO: Return true if easter eggs are enabled.
		return false;
	}
	// TODO: Add any more global conditions.

	// Assume any not found case is false by default.
	LOG_WARNING("Unknown NVC case %s", caseLabel.c_str());
	return false;
}

Action *ActionManager::GetHighestPriorityAction(const Common::String &noun, const Common::String &verb, VerbType verbType) const {
	// The action to return - we'll figure this out as we iterate.
	Action *action = nullptr;

	// Find the maps for this noun/verb. If they don't exist, we return nullptr.
	auto nounEntry = mActions.find(noun);
	if (nounEntry != mActions.end()) {
		auto verbEntry = nounEntry->_value.find(verb);
		if (verbEntry != nounEntry->_value.end()) {
			// For a single noun/verb combo, we only want to return a *single* action.
			// HOWEVER, there may be multiple Actions whose cases are met under current game conditions.
			// To resolve this, we must assign different cases different priorities, and return the highest priority valid one at this time!
			int highestScore = 0;
			for (auto &entry : verbEntry->_value) {
				// The case must be met, for one.
				bool caseMet = IsCaseMet(noun, verb, entry._key, verbType);
				if (!caseMet) {
					continue;
				}

				// OK, this Action is totally valid!
				// The only reason we wouldn't use it is if a higher-priority case is met.

				// Determine a "score" value for this action's CASE label. A higher score means the CASE has higher priority.
				// CASE Priority (Lowest to Highest):
				// ALL
				// GABE_ALL / GRACE_ALL
				// TIME_BLOCK
				// OTR_TIME
				// DIALOGUE_TOPICS_LEFT / NOT_DIALOGUE_TOPICS_LEFT
				// TIME_BLOCK_OVERRIDE
				// Custom Logic - action type, and then alphabetical order
				// 1ST_TIME / 2CD_TIME / 2ND_TIME / 3RD_TIME
				int caseScore = 0;
				auto caseLogicIt = mCaseLogic.find(entry._key);
				if (entry._key.equalsIgnoreCase("ALL") ||
					entry._key.equalsIgnoreCase("ALL_INV")) {
					caseScore = 1;
				} else if (entry._key.equalsIgnoreCase("GABE_ALL") ||
						   entry._key.equalsIgnoreCase("GRACE_ALL") ||
						   entry._key.equalsIgnoreCase("GABE_ALL_INV") ||
						   entry._key.equalsIgnoreCase("GRACE_ALL_INV")) {
					caseScore = 2;
				} else if (entry._key.equalsIgnoreCase("TIME_BLOCK")) {
					caseScore = 3;
				} else if (entry._key.equalsIgnoreCase("OTR_TIME")) {
					caseScore = 4;
				} else if (entry._key.equalsIgnoreCase("DIALOGUE_TOPICS_LEFT") ||
						   entry._key.equalsIgnoreCase("NOT_DIALOGUE_TOPICS_LEFT")) {
					caseScore = 5;
				} else if (entry._key.equalsIgnoreCase("TIME_BLOCK_OVERRIDE")) {
					caseScore = 6;
				} else if (entry._key.hasPrefixIgnoreCase("1ST_TIME") ||
						   entry._key.hasPrefixIgnoreCase("2CD_TIME") ||
						   entry._key.hasPrefixIgnoreCase("2ND_TIME") ||
						   entry._key.hasPrefixIgnoreCase("3RD_TIME")) {
					caseScore = 8;
				} else if (caseLogicIt != mCaseLogic.end()) {
					// Custom case logic is only overridden by 1st/2nd/3rd time cases.
					caseScore = 7;

					// If we already encountered a valid custom case, AND this custom case is also valid, we have a tie.
					// Each action has a type - more specific types (e.g. timeblock vs global) win out.
					//
					// But what if we have two valid custom actions, same type?
					// Incredibly, the game seems to just do an alphabetical check at that point (with some customizations).
					if (action != nullptr && highestScore == 7) {
						if (entry._value->type > action->type) {
							action = entry._value;
						} else if (entry._value->type == action->type) {
							if (action->caseLabel.equalsIgnoreCase(entry._key)) {
								// This would be a weird edge case (two actions with the exact same noun/verb/case?).
								// In that scenario, I guess just use the new action.
								action = entry._value;
							} else {
								// Cases differ, so we need to compare them alphabetically.
								// We can't just use strcmp because the sorting logic is a bit more complex.
								// Basically, numbers sort before underscores, and underscores sort before letters.
								Common::String prevCase = action->caseLabel;
								prevCase.toUppercase();
								Common::String newCase = entry._key;
								newCase.toUppercase();
								int prevCaseLength = (int)prevCase.size();
								int newCaseLength = (int)newCase.size();

								int length = prevCaseLength > newCaseLength ? prevCaseLength : newCaseLength;
								for (int i = 0; i < length; ++i) {
									// The two have identical prefixes, but one is longer than the other.
									// In this case, the shorter action is used.
									if (i >= prevCaseLength) {
										break;
									} else if (i >= newCaseLength) {
										action = entry._value;
										break;
									} else if (prevCase[i] != newCase[i]) {
										// When the characters don't match, we use the one that comes first in an alphabetical sorting.
										// However, the sorting used does have some special logic.
										// A number 0-9 takes priority over a non-number.
										// If both are numbers, the smaller number takes priority.
										// Underscore takes priority over non-underscore.
										// If both are letters, an earlier letter in alphabet takes priority.
										bool prevIsDigit = Common::isDigit(prevCase[i]);
										bool newIsDigit = Common::isDigit(newCase[i]);

										bool useNewCase = (newIsDigit && !prevIsDigit) ||
														  (newIsDigit && prevIsDigit && newCase[i] < prevCase[i]) ||
														  (newCase[i] == '_' && prevCase[i] != '_' && !prevIsDigit) ||
														  (newCase[i] < prevCase[i] && prevCase[i] != '_' && !prevIsDigit);
										if (useNewCase) {
											action = entry._value;
										}
										break;
									}
								}
							}
						}
					}
				} else {
					LOG_ERROR("Unaccounted for case label %s!", entry._key.c_str());
				}

				// If we found a case with a higher score, we'll use that instead.
				if (caseScore > highestScore) {
					highestScore = caseScore;
					action = entry._value;
				}
			}
		}
	}
	return action;
}

void ActionManager::AddActionsToMap(const Common::String &noun, VerbType verbType, Common::HashMap<Common::String, const Action *> &map) const {
	// Find this noun in the action map.
	auto nounEntry = mActions.find(noun);
	if (nounEntry != mActions.end()) {
		// Iterate over each verb entry, and try to find ONE valid action per verb.
		// In the situation a verb has multiple valid actions, some tie-breaking logic is used.
		for (auto &verbEntry : nounEntry->_value) {
			// The "ANY_INV_ITEM" wildcard verb only matches if a specific verb was provided.
			// This function doesn't let you specify a verb, so this should never match.
			bool isWildcardInvItem = verbEntry._key.equalsIgnoreCase("ANY_INV_ITEM");
			if (isWildcardInvItem) {
				continue;
			}

			// The verb must be of the correct type for us to use it.
			bool validType = false;
			switch (verbType) {
			case VerbType::Normal:
				validType = gVerbManager->IsVerb(verbEntry._key);
				break;
			case VerbType::Inventory:
				validType = gVerbManager->IsInventoryItem(verbEntry._key);
				break;
			case VerbType::Topic:
				validType = gVerbManager->IsTopic(verbEntry._key);
				break;
			}
			if (!validType) {
				continue;
			}

			// OK, this noun/verb combo seems fine.
			// Now, iterate all possible *cases* for this noun/verb combo, and settle on a single one that we'll use.
			Action *action = GetHighestPriorityAction(noun, verbEntry._key, verbType);

			// Map verb to action.
			if (action != nullptr) {
				map[verbEntry._key] = action;
			}
		}
	}
}

void ActionManager::OnActionBarCanceled() {
	// In the original game, this appears to be called every time the action bar disables, regardless of whether it was for a conversation.
	// This in turn calls EndConversation, which calls to DialogueManager::EndConversation.
	ExecuteSheepAction("GLB_ALL", "CodeCallEndConv$", nullptr);
}

void ActionManager::ExecuteActionInternal(const Action *action, Function<void(const Action *)> finishCallback, bool userInitiated, bool log) {
	// Early out if action is null.
	if (action == nullptr) {
		if (finishCallback != nullptr) {
			finishCallback(action);
		}
		return;
	}

	// We should only execute one action at a time.
	if (mCurrentAction != nullptr) {
		gReportManager->Log("Actions", Common::String::format("Skipping NVC %s - another action is in progress", action->ToString().c_str()));
		return;
	}
	mCurrentAction = action;
	mCurrentActionFinishCallback = finishCallback;
	mCurrentActionIsUserInitiated = userInitiated;

	// Log it!
	// This is conditional b/c scene actions are actually logged earlier (before the approach finishes).
	if (log) {
		gReportManager->Log("Actions", Common::String::format("Playing NVC %s", action->ToString().c_str()));
	}

	// Increment action ID.
	++mActionId;

	// Remember current camera FOV.
	gSceneManager->GetScene()->GetCamera()->SaveFov();

	// Save frame this action was started on.
	mCurrentActionStartFrame = GEngine::Instance()->GetFrameNumber();

	// If no script is associated with the action, that might be an error...
	// But for now, we'll just treat it as action is immediately over.
	if (action->script.script != nullptr) {
		// Execute action in Sheep system, call finished function when done.
		// Note that the finish callback *could* be called immediately, if the script doesn't yield/wait and finishes immediately.
		gSheepManager->Execute(action->script.script, [this]() { OnActionExecuteFinished(); }, "SceneLayer");
	} else {
		OnActionExecuteFinished();
	}
}

void ActionManager::OnActionExecuteFinished() {
	// This function should only be called if an action is playing.
	assert(mCurrentAction != nullptr);

	// Clear current action.
	// Do this BEFORE callback and topic bar checks, as those may want to start an action themselves.
	mLastAction = mCurrentAction;
	mCurrentAction = nullptr;

	// Restore current camera FOV.
	gSceneManager->GetScene()->GetCamera()->RestoreFov();

	// If this is a topic, automatically increment topic counts.
	if (gVerbManager->IsTopic(mLastAction->verb)) {
		// Increment topic count automatically.
		gGameProgress->IncTopicCount(mLastAction->noun, mLastAction->verb);

		// Make a record that this topic action was performed.
		mPlayedTopics[mLastAction->noun][mLastAction->verb][mLastAction->caseLabel] = true;
	}

	// If this is a chat, automatically increment chat counts.
	if (mLastAction->verb.equalsIgnoreCase("Z_CHAT")) {
		gGameProgress->IncChatCount(mLastAction->noun);
	}

	// Execute finish callback if specified.
	if (mCurrentActionFinishCallback != nullptr) {
		auto callback = mCurrentActionFinishCallback;
		mCurrentActionFinishCallback = nullptr;
		callback(mLastAction);
	}

	// If this was a user-initiated action, see if we need to do anything after the action is over.
	if (mCurrentActionIsUserInitiated) {
		// When a "talk" action ends, try to show the topic bar.
		if (mLastAction->verb.equalsIgnoreCase("TALK")) {
			ShowTopicBar(mLastAction->noun, false, nullptr);
		} else if (!mLastAction->talkTo.empty()) {
			const Action *talkAction = GetAction(mLastAction->talkTo, "TALK");
			if (talkAction != nullptr && HasTopicsLeft(mLastAction->talkTo)) {
				ExecuteAction(talkAction);
			} else {
				ShowTopicBar(mLastAction->talkTo, false, nullptr);
			}
		} else if (gVerbManager->IsTopic(mLastAction->verb)) {
			ShowTopicBar(mLastAction->noun, false, nullptr);
		} else if (mLastAction->verb.equalsIgnoreCase("Z_CHAT")) // chatting always seems to end the current convo/action bar.
		{
			OnActionBarCanceled();
		} else if (gDialogueManager->InConversation()) // *seems* necessary to end conversations started during cutscenes (ex: Gabe/Mosely scene in Dining Room)
		{
			if (!mLastAction->talkTo.empty()) {
				ShowTopicBar(mLastAction->talkTo, false, nullptr);
			} else {
				ShowTopicBar(mLastAction->noun, false, nullptr);
			}
		}
	}

	// If this action completed and didn't trigger any other action, we can send the "all actions finished" callbacks.
	// One exception: if doing an action skip DON'T trigger these here - instead trigger when action skip code finishes.
	if (mCurrentAction == nullptr && !IsSkippingCurrentAction()) {
		SendAllActionsFinishedCallbacks();
	}
}

void ActionManager::SendAllActionsFinishedCallbacks() {
	// All actions have completed - see if any callbacks exist for callers waiting for this to be the case.
	if (!mAllActionsFinishedCallbacks.empty()) {
		// Creating a copy, clearing, and then iterating avoids any problems with the callbacks adding to the callbacks list themselves.
		auto completeCallbacks = mAllActionsFinishedCallbacks;
		mAllActionsFinishedCallbacks.clear();
		for (auto &callback : completeCallbacks) {
			callback();
		}
	}
}

} // namespace GK3
