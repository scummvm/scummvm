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

#ifndef HOLLYWOOD_RUNAWAY_RUNAWAY2_SCENES_SCENE_H
#define HOLLYWOOD_RUNAWAY_RUNAWAY2_SCENES_SCENE_H

#include "common/rect.h"

namespace Hollywood {
namespace Runaway2 {

enum SceneId { kRiver = 2030, kShelter = 2060, kOutside = 2070, kLookout = 2080 };
enum Item { kPhone = 1, kWallet, kSalmon, kClaw, kStick, kChainsaw, kMooseHead = 8, kAntlers,
	kBottle = 14, kKnife, kOilCan, kFirewood = 18, kBleach = 20 };
enum Flag {
	kMetJoshua, kMetWazowski, kNeedDisguise, kCutHead, kHeadCut, kHeadBleached,
	kGaveDisguise, kWazowskiAway, kSwitchedBottles, kBearGone, kMadeHole, kClawOnStick,
	kSawStick, kTookStick, kTookKnife, kTookOil, kTookSaw, kTookBleach, kTookBottle,
	kSawBleach, kSawClaw, kTookClaw, kExaminedKit, kKnowsBearScent, kVisitedRiver, kLeftShelter,
	kLookedBucket, kLookedBooks, kTriedFishing, kDinnerInvitation, kExaminedKitAgain, kFlagCount
};

struct Hotspot {
	const char *name;
	Common::Point approach, lookAt;
	uint16 look, use;
	int8 approachLook, approachUse;
	byte primaryVerb, secondaryVerb;
	const char *useCaption;
	bool usingSecondary(bool alternate) const { return (primaryVerb != 1) != alternate; }
};

struct ItemAction {
	byte item, hotspot;
	uint16 action;
	const char *caption;
};

struct Response {
	uint16 action;
	byte row;
};

struct Topic {
	byte page, slot, next, question, answer;
	bool available, once;
};

class RunawayEngine;
typedef bool (*ActionHandler)(RunawayEngine &, uint);
struct Room {
	SceneId id;
	uint width, height, chunkCount;
	struct { int16 left, top, right, bottom; } cameraLimits;
	const Hotspot *hotspots;
	uint hotspotCount;
	const ItemAction *items;
	uint itemCount;
	const Response *responses;
	uint responseCount;
	const Topic *topics;
	uint topicCount;
	ActionHandler action;
};

extern const Room kScene2030, kScene2060, kScene2070, kScene2080;
const Room *findRoom(uint entry);

} // End of namespace Runaway2
} // End of namespace Hollywood

#endif
