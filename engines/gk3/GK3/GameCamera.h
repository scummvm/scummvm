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

// Camera used to actually play the game. Obeys all game world laws.
//
// Because GK3 is technically a "3rd person" game and the player directly controls the camera,
// you can probably consider this to be the "player actor" or "player controller". So, most user inputs are checked here.
//
#ifndef GK3_GK3_GAMECAMERA_H
#define GK3_GK3_GAMECAMERA_H

#include "gk3/Engine/ObjectModel/Actor.h"

#include "gk3/Engine/Util/Function.h"
#include "common/array.h"
#include "math/quat.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "math/ray.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

namespace GK3 {

class Camera;
class GKObject;
class Model;
class OptionBar;
class PersistState;

class GameCamera : public Actor {
public:
	static void SetCameraGlideEnabled(bool enabled);
	static bool IsCameraGlideEnabled();

	static void SetCinematicsEnabled(bool enabled);
	static bool AreCinematicsEnabled();

	GameCamera();
	~GameCamera();

	void AddBounds(Model *model) { mBoundsModels.push_back(model); }
	void RemoveBounds(Model *model);
	void SetBoundsEnabled(bool enabled) { mBoundsEnabled = enabled; }

	void SetAngle(const Math::Vector2d &angle);
	void SetAngle(float yaw, float pitch);
	Math::Vector2d GetAngle() const;

	void SetForcedCinematicMode(bool forced) { mForcedCinematicMode = forced; }
	bool IsForcedCinematicMode() const { return mForcedCinematicMode; }

	void Glide(const Math::Vector3d &position, const Math::Vector2d &angle, Function<void()> callback);

	void Inspect(const Common::String &noun, const Math::Vector3d &position, const Math::Vector2d &angle, const Function<void()> &callback);
	void Uninspect(const Function<void()> &callback);
	const Common::String &GetInspectNoun() const { return mInspectNoun; }

	GKObject *RaycastIntoScene(bool interactiveOnly);
	Math::Ray GetSceneRayAtMousePos();
	bool IsSceneInteractAllowed() const;
	void SetSceneInteractEnabled(bool enabled) { mSceneInteractEnabled = enabled; }
	void SetSceneActive(bool active) { mSceneActive = active; }
	void SetIgnoreFloor(bool ignoreFloor) { mIgnoreFloor = true; }

	Camera *GetCamera() { return mCamera; }

	void SaveFov();
	void RestoreFov();

	void OnPersist(PersistState &ps);

protected:
	void OnUpdate(float deltaTime) override;

private:
	// Reference to underlying camera component.
	Camera *mCamera = nullptr;

	// Option bar - used to change settings, quit game, etc.
	OptionBar *mOptionBar = nullptr;

	// The last object hovered over. Used for toggling cursor highlight color.
	Common::String mLastHoveredNoun;

	// If true, scene is "active", so perform scene updates (e.g. camera movement).
	// When scene is not active, game camera still handles some user input stuff.
	bool mSceneActive = true;

	// In forced cinematic mode, the camera has two special behaviors:
	// 1) Even if cinematics are disabled, the camera will obey "cut to camera angle" sheep calls.
	// 2) All movement or rotation of the camera is disabled.
	bool mForcedCinematicMode = false;

	// Cutscenes sometimes set the camera FOV, but forget to set it back afterwards.
	// To combat this, we remember the FOV pre-action and revert it afterwards.
	// (After some testing, even the original game does this!)
	float mSavedCameraFOV = 0.0f;

	// If true, normal raycasting and interacting logic with the scene is enabled and allowed.
	bool mSceneInteractEnabled = true;

	//////////////////
	// MOVEMENT
	//////////////////
	// Camera movement speed in units/second.
	// A modifier key (alt) causes the camera to move even faster.
	// These values were derived from trial and error!
	const float kSpeed = 500.0f;
	const float kFastSpeedMultiplier = 2.0f;

	// Camera rotation speed in radians/second. Again, trial and error!
	// This is about half the speed of the original game (from my observations). But I think the original game turns way too fast though!
	const float kRotationSpeed = MathUtil::kPi;

	// How much you have to move the mouse (in pixels) to go as fast as keyboard keys. Derived from trial and error.
	// Smaller values make mouse movement more sensitive and speedier.
	const float kMouseRangePixels = 12.0f;

	// For collision, the camera is represented as a sphere. This is the sphere's radius.
	// This value was derived from trial & error.
	const float kCameraColliderRadius = 16.0f;

	// The camera's current yaw and pitch.
	// This is tracked separately from the transform mainly to enable clamping of pitch.
	float mYaw = 0.0f;
	float mPitch = 0.0f;

	// When mouse is clicked, this is start position of the click.
	// Used to determine when to enable mouse-based camera movement.
	Math::Vector2d mClickStartPos;
	bool mStartedClickForMouseLock = false;

	// Track if current mouse inputs were used for mouse lock. If so, must release all mouse buttons before doing other mouse actions.
	// This is helpful/necessary to avoid accidentally opening option bar when releasing mouse buttons after mouse lock.
	bool mUsedMouseInputsForMouseLock = false;

	// Height of camera above ground. Always try to maintain some height above ground.
	// So, if moving down a hill, the camera follows the slope, for example.
	// Default value is derived from trial and error!
	const float kDefaultHeight = 60.0f;
	float mHeight = kDefaultHeight;

	// If true, the camera code doesn't care about floor height and pretty much just ignores it entirely.
	bool mIgnoreFloor = false;

	//////////////////
	// COLLISION
	//////////////////
	// A model whose triangles are used as collision for the camera.
	Common::Array<Model *> mBoundsModels;

	// If true, camera bounds are turned on. If false, they are disabled.
	bool mBoundsEnabled = true;

	//////////////////
	// GLIDING
	//////////////////
	// If true, we are performing a glide operation.
	bool mGliding = false;

	// Start glide position/rotation.
	Math::Vector3d mGlideStartPos;
	Math::Quaternion mGlideStartRot;

	// End glide position/rotation.
	Math::Vector3d mGlidePosition;
	Math::Quaternion mGlideRotation;

	// Duration of the glide.
	// The original game uses an EXTREMELY short duration - imo it looks a bit better slower.
	const float kGlideDuration = 0.25f;
	float mGlideTimer = 0.0f;

	// Callback for end of glide.
	Function<void()> mEndGlideCallback = nullptr;

	//////////////////
	// INSPECTION
	//////////////////
	// The scene noun we are inspecting.
	Common::String mInspectNoun;

	// Start position/rotation when inspecting (so we can later do an uninspect).
	Math::Vector3d mInspectStartPos;
	Math::Vector3d mInspectStartYawPitch;

	void SceneUpdate(float deltaTime);
	void SceneUpdateMovement(float deltaTime);
	void SceneUpdateInteract(float deltaTime);

	GKObject *RaycastIntoScene(const Math::Ray &ray, bool interactiveOnly);

	Math::Vector3d ResolveCollisions(const Math::Vector3d &startPosition, const Math::Vector3d &moveOffset);
};

} // namespace GK3

#endif
