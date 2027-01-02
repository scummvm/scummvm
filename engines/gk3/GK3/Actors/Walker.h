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

// The walker (Texas Ranger) takes care of the intricacies of moving an actor's legs
// and walking from point to point in the game world.
//
// A Walker Component is always attached to a GKActor Actor. It is safe to make this assumption.
//
#ifndef GK3_GK3_ACTORS_WALKER_H
#define GK3_GK3_ACTORS_WALKER_H

#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/ObjectModel/Component.h"

#include "gk3/Engine/Util/Function.h"
#include "common/array.h"
#include "math/vector3d.h"

namespace GK3 {

class Animation;
struct CharacterConfig;
class GKActor;
class GKObject;
class GKProp;
class Heading;
class PersistState;
class Texture;
class VertexAnimation;
class WalkerBoundary;

class Walker : public Component {
	TYPEINFO_SUB(Walker, Component);

public:
	Walker(Actor *owner);
	~Walker();

	void SetWalkerBoundary(WalkerBoundary *walkerBoundary);
	void SetCharacterConfig(const CharacterConfig &characterConfig);
	void SetWalkAnims(Animation *startAnim, Animation *loopAnim,
					  Animation *startTurnLeftAnim, Animation *startTurnRightAnim);

	void WalkToBestEffort(const Math::Vector3d &position, const Heading &heading, const Function<void()> &finishCallback);
	void WalkToExact(const Math::Vector3d &position, const Heading &heading, const Function<void()> &finishCallback, bool allowFrustumPathSkip = true);
	void WalkToGas(const Math::Vector3d &position, const Heading &heading, const Function<void()> &finishCallback);
	void WalkToSee(GKObject *target, const Function<void()> &finishCallback);

	void WalkOutOfRegion(int regionIndex, const Math::Vector3d &exitPosition, const Heading &exitHeading, const Function<void()> &finishCallback);

	void SetAllowSkip(bool allow) { mAllowWalkSkip = allow; }
	void SkipToEnd(bool alsoSkipWalkEndAnim = false);
	void StopWalk();

	bool AtPosition(const Math::Vector3d &position, float maxDistance = kAtNodeDist);
	bool IsWalking() const { return !mWalkActions.empty(); }
	bool IsWalkingExceptTurn() const { return IsWalking() && mWalkActions.back() != WalkOp::TurnToFace; }
	Math::Vector3d GetDestination() const { return !mPath.empty() ? mPath.front() : Math::Vector3d(); }

	bool IsWalkAnimation(VertexAnimation *vertexAnim) const;

	void OnPersist(PersistState &ps);

protected:
	void OnEnable() override;
	void OnDisable() override;
	void OnUpdate(float deltaTime) override;

private:
	// When this close to a position/heading, we say you are "at" the position/heading.
	static constexpr float kAtNodeDist = 12.25f;
	static constexpr float kAtNodeDistSq = kAtNodeDist * kAtNodeDist;
	static constexpr float kAtHeadingRadians = 4.0f * (MathUtil::kPi / 180.0f);

	// Turn speeds. When walking, turn faster when the next path node is very close - slower when farther away.
	// A faster speed is used for turning in place when not walking.
	static constexpr float kWalkTurnSpeedMin = MathUtil::kPiOver2;
	static constexpr float kWalkTurnSpeedMax = MathUtil::k2Pi * 1.5f;
	static constexpr float kTurnSpeed = MathUtil::k2Pi;

	// CONFIG
	// Walker's owner, as a GKActor.
	GKActor *mGKOwner = nullptr;

	// Config is vital for walker to function - contains things like walk anims and hip position data.
	const CharacterConfig *mCharConfig = nullptr;

	// Walker boundary currently being used.
	WalkerBoundary *mWalkerBoundary = nullptr;

	// Walk animations currently in use.
	// Need to store separate from CharacterConfig because they can be overridden in some circumstances.
	Animation *mWalkStartAnim = nullptr;
	Animation *mWalkLoopAnim = nullptr;
	Animation *mWalkStartTurnLeftAnim = nullptr;
	Animation *mWalkStartTurnRightAnim = nullptr;

	// WALK PLANNING
	// When a walk begins, a "plan" is generated and stored in the walk ops vector.
	// Ex: we may calculate plan: turn right, then follow path, then end move, then turn to face heading.
	enum class WalkOp {
		None,
		FollowPathStart,
		FollowPathStartTurnLeft,
		FollowPathStartTurnRight,
		FollowPath,
		FollowPathEnd,
		TurnToFace
	};
	Common::Array<WalkOp> mWalkActions; // Walk ops are in reverse - next action to perform is back().

	// In at least one case, it's helpful to know what the previous walk operation was.
	WalkOp mPrevWalkOp = WalkOp::None;

	// The amount of time spent on the current walk action.
	float mCurrentWalkActionTimer = 0.0f;

	// The path to follow when in the FollowPath state.
	// Note that this path is BACKWARDS - the goal is front() and next node to go to is back().
	Common::Array<Math::Vector3d> mPath;

	// The final position to be at when the walk ends.
	// This usually matches mPath.front(), but kept separate so we can use it after the path has been followed.
	Math::Vector3d mFinalPosition;

	// The facing direction to use in the TurnToFace state.
	Math::Vector3d mTurnToFaceDir = MathUtil::Vector3UnitX();

	// A target (e.g. model) that we are walking to see when using "Walk To See".
	GKObject *mWalkToSeeTarget = nullptr;

	// A callback for when the current walk plan has completed (we've reached our destination).
	Function<void()> mFinishedPathCallback = nullptr;

	// Is this a walk command from an autoscript?
	// If true, we tell the animation system this is an autoscript animation, and we don't restart idle autoscript when done.
	bool mFromAutoscript = false;

	// If true, need to continue walk anim during next update loop.
	bool mNeedContinueWalkAnim = false;

	// If true, actor is allowed to skip walks during action skip. Otherwise, the whole walk must be simulated.
	// Only use case is the demon in the final fight so far.
	bool mAllowWalkSkip = true;

	// If false, the walker must follow the full path (e.g. when walking to an animation start pose).
	bool mAllowFrustumPathSkip = true;

	// REGION SUPPORT
	// A callback for exiting a region.
	int mExitRegionIndex = -1;
	Function<void()> mExitRegionCallback = nullptr;

	void WalkToInternal(const Math::Vector3d &position, const Heading &heading, const Function<void()> &finishCallback, bool fromAutoscript, bool mustReachDestination, bool allowFrustumPathSkip = true);

	void PopAndNextAction();
	void NextAction();

	WalkOp GetCurrentWalkOp() const { return mWalkActions.empty() ? WalkOp::None : mWalkActions.back(); }
	void OnWalkToFinished();

	bool IsWalkToSeeTargetInView(Math::Vector3d &outTurnToFaceDir) const;
	bool IsWalkToSeeTargetInView(const Math::Vector3d &headPosition, Math::Vector3d &outTurnToFaceDir) const;
	int FindPathNodeWhereWalkToSeeIsInView(Math::Vector3d &outInViewPos, Math::Vector3d &outTurnToFaceDir);

	int FindEarliestPathNodeInsideActiveTriggerRegion(Math::Vector3d &outEnterTriggerRegionPos);
	bool SkipPathNodesOutsideFrustum();

	bool AdvancePath();

	float GetWalkTurnSpeed(const Math::Vector3d &toNext);
	bool TurnToFace(float deltaTime, const Math::Vector3d &desiredDir, float turnSpeed);

	void PlayWalkLoopAnim(bool fromWalkStart);
	void StopAllWalkAnimations();
};

} // namespace GK3

#endif
