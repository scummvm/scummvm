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

#include "gk3/GK3/GameCamera.h"

#include "gk3/GK3/Actions/ActionBar.h"
#include "gk3/GK3/Actions/ActionManager.h"
#include "gk3/Engine/Audio/AudioListener.h"
#include "gk3/Engine/Rendering/Camera.h"
#include "gk3/Engine/Primitives/Collisions.h"
#include "gk3/Engine/UI/CursorManager.h"
#include "gk3/Engine/Debug.h"
#include "gk3/GK3/UI/GK3UI.h"
#include "gk3/GK3/Actors/GKActor.h"
#include "gk3/GK3/GKObject.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/GK3/InventoryManager.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/Rendering/Model.h"
#include "gk3/GK3/UI/OptionBar.h"
#include "gk3/Engine/Persistence/PersistState.h"
#include "math/ray.h"
#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Primitives/Sphere.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Tools/Tools.h"
#include "gk3/Engine/Primitives/Triangle.h"
#include "gk3/GK3/Actions/VerbManager.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Math/MatrixUtil.h"
#include "gk3/Engine/Primitives/PrimitiveUtil.h"
#include "math/angle.h"

namespace GK3 {

/*static*/ void GameCamera::SetCameraGlideEnabled(bool enabled) {
	gSaveManager->GetPrefs()->Set(PREFS_ENGINE, PREF_CAMERA_GLIDE, enabled);
}

/*static*/ bool GameCamera::IsCameraGlideEnabled() {
	return gSaveManager->GetPrefs()->GetBool(PREFS_ENGINE, PREF_CAMERA_GLIDE, true);
}

/*static*/ void GameCamera::SetCinematicsEnabled(bool enabled) {
	gSaveManager->GetPrefs()->Set(PREFS_ENGINE, PREF_CINEMATICS, enabled);
}

/*static*/ bool GameCamera::AreCinematicsEnabled() {
	return gSaveManager->GetPrefs()->GetBool(PREFS_ENGINE, PREF_CINEMATICS, true);
}

GameCamera::GameCamera() : Actor("Camera") {
	mCamera = AddComponent<Camera>();
	AddComponent<AudioListener>();

	// Create option bar.
	mOptionBar = new OptionBar();

	// When the game camera's present, don't let the video player skip videos.
	// Instead, our action skip logic will skip videos.
	gGK3UI->GetVideoPlayer()->AllowSkip(false);
}

GameCamera::~GameCamera() {
	// When no game camera is present, the only way to skip videos is if the video player handles it.
	gGK3UI->GetVideoPlayer()->AllowSkip(true);
}

void GameCamera::RemoveBounds(Model *model) {
	auto it = Common::find(mBoundsModels.begin(), mBoundsModels.end(), model);
	if (it != mBoundsModels.end()) {
		mBoundsModels.erase(it);
	}
}

void GameCamera::SetAngle(const Math::Vector2d &angle) {
	SetAngle(angle.getX(), angle.getY());
}

void GameCamera::SetAngle(float yaw, float pitch) {
	// Save updated yaw and pitch.
	mYaw = yaw;
	mPitch = pitch;

	// Update transform rotation right away as well.
	SetRotation(Math::Quaternion(MathUtil::Vector3UnitY(), Math::Angle::fromRadians(yaw)) * Math::Quaternion(MathUtil::Vector3UnitX(), Math::Angle::fromRadians(pitch)));
}

Math::Vector2d GameCamera::GetAngle() const {
	return Math::Vector2d(mYaw, mPitch);
}

void GameCamera::Glide(const Math::Vector3d &position, const Math::Vector2d &angle, Function<void()> callback) {
	mGliding = true;
	mEndGlideCallback = callback;

	// Save glide to position/rotation.
	mGlidePosition = position;
	mGlideRotation = Math::Quaternion(MathUtil::Vector3UnitY(), Math::Angle::fromRadians(angle.getX())) * Math::Quaternion(MathUtil::Vector3UnitX(), Math::Angle::fromRadians(angle.getY()));

	// Save start glide pos/rot (for lerp start values).
	mGlideStartPos = GetTransform()->GetPosition();
	mGlideStartRot = GetTransform()->GetRotation();

	// Glides are done using Slerp on a quaternion, for smooth and correct movement.
	// But once the slerp is done, the yaw/pitch will be at the passed in angle.
	mYaw = angle.getX();
	mPitch = angle.getY();

	// Set timer to zero - we're at start of lerp.
	mGlideTimer = 0.0f;

	// A glide request would cancel any inspect that was occurring.
	mInspectNoun.clear();
}

void GameCamera::Inspect(const Common::String &noun, const Math::Vector3d &position, const Math::Vector2d &angle, const Function<void()> &callback) {
	// Save spot we were at when we started to inspect.
	mInspectStartPos = GetTransform()->GetPosition();
	mInspectStartYawPitch = Math::Vector2d(mYaw, mPitch).toVector3d();

	// Glide to the inspect position/angle.
	Glide(position, angle, callback);

	// We ARE inspecting something. (Do this after calling Glide b/c that clears this value).
	mInspectNoun = noun;
}

void GameCamera::Uninspect(const Function<void()> &callback) {
	if (!mInspectNoun.empty()) {
		// Glide back to start position and start yaw/pitch.
		Glide(mInspectStartPos, MathUtil::ToVector2(mInspectStartYawPitch), callback);

		// No longer inspecting this noun.
		mInspectNoun.clear();
	}
}

GKObject *GameCamera::RaycastIntoScene(bool interactiveOnly) {
	return RaycastIntoScene(GetSceneRayAtMousePos(), interactiveOnly);
}

Math::Ray GameCamera::GetSceneRayAtMousePos() {
	// Get mouse position, in screen space.
	Math::Vector2d mousePos = gInputManager->GetMousePosition();

	// Get near and far plane world points corresponding to that screen point.
	Math::Vector3d worldPos = mCamera->ScreenToWorldPoint(mousePos, 0.0f);
	Math::Vector3d worldPos2 = mCamera->ScreenToWorldPoint(mousePos, 1.0f);

	// Create a ray extending from the near plane point towards the far plane point.
	return Math::Ray(worldPos, MathUtil::Normalized(worldPos2 - worldPos));
}

bool GameCamera::IsSceneInteractAllowed() const {
	// There are various conditions under which scene interaction is disabled.
	// 1) We explicitly disable it.
	// 2) An action is playing.
	// 3) The mouse is locked (for mouse-based camera movement).
	// 4) The mouse cursor is over a UI element.
	return mSceneInteractEnabled && !gActionManager->IsActionPlaying() && !gInputManager->IsMouseLocked() && !UICanvas::DidWidgetEatInput();
}

void GameCamera::SaveFov() {
	mSavedCameraFOV = mCamera->GetCameraFovRadians();
}

void GameCamera::RestoreFov() {
	mCamera->SetCameraFovRadians(mSavedCameraFOV);
}

void GameCamera::OnPersist(PersistState &ps) {
	// Save/load camera position.
	// (I don't want to put OnPersist functions in every class, especially non-GK3 ones, so I use this approach sometimes.)
	Math::Vector3d position = GetTransform()->GetPosition();
	ps.Xfer(position);
	GetTransform()->SetPosition(position);

	// Save other camera state.
	ps.Xfer(mForcedCinematicMode);
	ps.Xfer(mSavedCameraFOV);
	ps.Xfer(mSceneInteractEnabled);

	ps.Xfer(mYaw);
	ps.Xfer(mPitch);
	ps.Xfer(mHeight);
	ps.Xfer(mIgnoreFloor);

	ps.Xfer(mBoundsEnabled);

	ps.Xfer(mGliding);
	ps.Xfer(mGlideStartPos);
	ps.Xfer(mGlideStartRot);
	ps.Xfer(mGlidePosition);
	ps.Xfer(mGlideRotation);
	ps.Xfer(mGlideTimer);

	ps.Xfer(mInspectNoun);
	ps.Xfer(mInspectStartPos);
	ps.Xfer(mInspectStartYawPitch);
}

void GameCamera::OnUpdate(float deltaTime) {
	/*
	{
		static Math::Vector3d sphereStartPos(50.0f, 40.0f, 150.0f);
		static Math::Vector3d sphereEndPos(100.0f, 80.0f, 300.0f);
		static Math::Vector3d sphereCurrentPos = sphereStartPos;

		if(!mBoundsModels.empty() && mBoundsEnabled)
		{
			 // Draw spheres for debug visualization.
			Sphere sphere(sphereStartPos, kCameraColliderRadius);
			Sphere sphereEnd(sphereEndPos, kCameraColliderRadius);

			Debug::DrawSphere(sphere, Color32::Blue);
			Debug::DrawSphere(sphereEnd, Color32::Red);
			Debug::DrawLine(sphereStartPos, sphereEndPos, Color32::White);

			// Test collision resolution code.
			//Vector3 collidePos = ResolveCollisions(sphereCurrentPos, sphereEndPos - sphereCurrentPos);
			//Sphere sphereCurrent(collidePos, kCameraColliderRadius);
			//Debug::DrawSphere(sphereCurrent, Color32::Green);

			Math::Vector3d moveOffset = MathUtil::Normalized(sphereEndPos - sphereStartPos) * 5.0f * deltaTime;
			sphereCurrentPos = ResolveCollisions(sphereCurrentPos, moveOffset);
			Sphere sphereCurrent(sphereCurrentPos, kCameraColliderRadius);
			Debug::DrawSphere(sphereCurrent, Color32::Green);
		}
	}
	*/

	// Perform scene-only updates (camera movement, click-to-interact), if scene is active and no action is playing.
	if (mSceneActive) {
		SceneUpdate(deltaTime);

		// If not gliding, keep the rotation updated with the yaw/pitch we're tracking internally.
		// We don't do this while gliding b/c rotation is controlled by a Quaternion::Slerp at that time.
		if (!mGliding) {
			SetRotation(Math::Quaternion(MathUtil::Vector3UnitY(), Math::Angle::fromRadians(mYaw)) * Math::Quaternion(MathUtil::Vector3UnitX(), Math::Angle::fromRadians(mPitch)));
		}
	}

	// Show options on right-click. This works even if an action is playing.
	if (!mUsedMouseInputsForMouseLock) {
		if (gInputManager->IsMouseButtonTrailingEdge(InputManager::MouseButton::Right)) {
			if (gActionManager->IsActionBarShowing() && gActionManager->GetActionBar()->CanDismiss()) {
				gActionManager->GetActionBar()->Dismiss();
			} else if (mOptionBar->CanShow() && !gActionManager->IsActionBarShowing()) {
				mOptionBar->Show();
			}
		}
	}

	// If no mouse button is pressed, we can clear the mouse locked with current inputs flag.
	if (mUsedMouseInputsForMouseLock) {
		if (!gInputManager->IsMouseButtonPressed(InputManager::MouseButton::Left) &&
			!gInputManager->IsMouseButtonPressed(InputManager::MouseButton::Right)) {
			mUsedMouseInputsForMouseLock = false;
		}
	}

	// BELOW HERE: logic for player's keyboard shortcuts.
	// Keyboard shortcut keys are only available if text input is not active.
	if (!gInputManager->IsTextInput()) {
		// Some keyboard shortcuts are only available when an action is not playing.
		bool actionPlaying = gActionManager->IsActionPlaying();
		if (!actionPlaying) {
			// If 'I' is pressed, toggle inventory.
			if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_i)) {
				// If the scene is active, show the inventory.
				// If the inventory is showing, hide it.
				if (mSceneActive) {
					gInventoryManager->ShowInventory();
				} else if (gInventoryManager->IsInventoryShowing()) {
					gInventoryManager->HideInventory();
				}
			}
		}

		// If 'P' is pressed, this toggles game pause. Works even if action is ongoing.
		if (mSceneActive && gInputManager->IsKeyLeadingEdge(Common::KEYCODE_p)) {
			gGK3UI->ShowPauseScreen();

			// For debugging...
		}

		// Pressing escape acts as a "skip" or "cancel" action, depending on current state of the game.
		if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_ESCAPE)) {
			// If the action bar is showing, this will cancel the action bar.
			// Or if the option bar is showing, this will hide the option bar.
			// Otherwise, it will skip the current action.
			if (gActionManager->IsActionBarShowing() && gActionManager->GetActionBar()->CanDismiss()) {
				gActionManager->GetActionBar()->Dismiss();
			} else if (mOptionBar->IsActive()) {
				mOptionBar->Hide();
			} else if (gGK3UI->GetVideoPlayer()->IsPlaying()) {
				gGK3UI->GetVideoPlayer()->Stop();
			} else if (!gActionManager->IsSkippingCurrentAction()) {
				gSceneManager->GetScene()->SkipCurrentAction();
			}
		}
	}
}

void GameCamera::SceneUpdate(float deltaTime) {
	// Handle camera glide behavior.
	if (mGliding) {
		float t = CLIP(mGlideTimer / kGlideDuration, 0.0f, 1.0f);
		if (!IsCameraGlideEnabled()) {
			t = 1.0f;
		}

		// Interpolate towards desired position.
		GetTransform()->SetPosition(Math::Vector3d::interpolate(mGlideStartPos, mGlidePosition, t));

		// Rotate towards desired rotation.
		Math::Quaternion newRotation = mGlideStartRot.slerpQuat(mGlideRotation, t);
		GetTransform()->SetRotation(newRotation);

		// Increment timer.
		mGlideTimer += deltaTime;

		// If reached end of glide, stop.
		if (t >= 1.0f) {
			mGliding = false;
			if (mEndGlideCallback) {
				mEndGlideCallback();
			}
		}
		return;
	}

	// It's possible our height was changed due to a script moving the camera.
	// Make sure height is correct before we do our updates.
	float startFloorY = mIgnoreFloor ? 0.0f : gSceneManager->GetScene()->GetFloorY(GetPosition());
	mHeight = GetPosition().y() - startFloorY;

	// Update camera movement/rotation.
	SceneUpdateMovement(deltaTime);

	// Raycast to the ground and always maintain a desired height.
	// TODO: This does not apply when camera boundaries are disabled!
	// TODO: Doesn't apply when middle mouse button is held???
	Scene *scene = gSceneManager->GetScene();
	if (scene != nullptr) {
		Math::Vector3d pos = GetPosition();
		float floorY = mIgnoreFloor ? 0.0f : scene->GetFloorY(pos);
		pos.y() = floorY + mHeight;
		SetPosition(pos);
	}

	// Check for scene interaction based on mouse pointer position and mouse button presses.
	SceneUpdateInteract(deltaTime);

	// Clear camera lock if left mouse is not pressed.
	// Do this AFTER interact check to avoid interacting with things when exiting mouse locked movement mode.
	if (!gInputManager->IsMouseButtonPressed(InputManager::MouseButton::Left)) {
		gInputManager->UnlockMouse();
	}
}

void GameCamera::SceneUpdateMovement(float deltaTime) {
	bool allowCameraMovement = true;

	// No movements are allowed during forced cinematic mode.
	if (mForcedCinematicMode) {
		allowCameraMovement = false;
	}

	// Movement is not allowed during actions UNLESS cinematic camera is disabled.
	if (gActionManager->IsActionPlaying() && AreCinematicsEnabled()) {
		allowCameraMovement = false;
	}

	// However, if tools are enabled, DO allow camera movement, even if otherwise not allowed.
	if (Tools::Active()) {
		allowCameraMovement = true;
	}

	// If no camera movement allowed, we can early out now.
	if (!allowCameraMovement) {
		return;
	}

	// We don't move/turn unless some input causes it.
	float forwardSpeed = 0.0f;
	float strafeSpeed = 0.0f;
	float turnSpeed = 0.0f;
	float pitchSpeed = 0.0f;
	float verticalSpeed = 0.0f;

	// Pan/Pan modifiers are activated with CTRL/SHIFT keys.
	// These work EVEN IF text input is active.
	bool panModifierActive = gInputManager->IsKeyPressed(Common::KEYCODE_LCTRL) ||
							 gInputManager->IsKeyPressed(Common::KEYCODE_RCTRL);
	;
	bool pitchModifierActive = gInputManager->IsKeyPressed(Common::KEYCODE_LSHIFT) ||
							   gInputManager->IsKeyPressed(Common::KEYCODE_RSHIFT);

	// W/S/A/D and Up/Down/Left/Right only work if text input isn't stealing input.
	if (!gInputManager->IsTextInput()) {
		if (gInputManager->IsKeyPressed(Common::KEYCODE_w) ||
			gInputManager->IsKeyPressed(Common::KEYCODE_UP)) {
			if (pitchModifierActive) {
				pitchSpeed += kRotationSpeed;
			} else if (panModifierActive) {
				verticalSpeed += kSpeed;
			} else {
				forwardSpeed += kSpeed;
			}
		} else if (gInputManager->IsKeyPressed(Common::KEYCODE_s) ||
				   gInputManager->IsKeyPressed(Common::KEYCODE_DOWN)) {
			if (pitchModifierActive) {
				pitchSpeed -= kRotationSpeed;
			} else if (panModifierActive) {
				verticalSpeed -= kSpeed;
			} else {
				forwardSpeed -= kSpeed;
			}
		}

		if (gInputManager->IsKeyPressed(Common::KEYCODE_d) ||
			gInputManager->IsKeyPressed(Common::KEYCODE_RIGHT)) {
			if (pitchModifierActive) {
				turnSpeed += kRotationSpeed;
			} else if (panModifierActive) {
				strafeSpeed += kSpeed;
			} else {
				turnSpeed += kRotationSpeed;
			}
		}
		if (gInputManager->IsKeyPressed(Common::KEYCODE_a) ||
			gInputManager->IsKeyPressed(Common::KEYCODE_LEFT)) {
			if (pitchModifierActive) {
				turnSpeed -= kRotationSpeed;
			} else if (panModifierActive) {
				strafeSpeed -= kSpeed;
			} else {
				turnSpeed -= kRotationSpeed;
			}
		}

		// Handle spacebar input, which resets camera pitch/height.
		if (gInputManager->IsKeyLeadingEdge(Common::KEYCODE_SPACE)) {
			// Reset pitch and height.
			mPitch = 0.0f;
			mHeight = kDefaultHeight;
		}
	}

	// If left mouse button is held down, mouse movement contributes to camera movement.
	bool leftMousePressed = gInputManager->IsMouseButtonPressed(InputManager::MouseButton::Left);
	if (leftMousePressed && !UICanvas::DidWidgetEatInput()) {
		// Track click start position for turning on mouse-based camera movement.
		// To avoid mistakenly enabling this, you must move the mouse some distance before it enables.
		Math::Vector2d mousePosition = gInputManager->GetMousePosition();
		if (gInputManager->IsMouseButtonLeadingEdge(InputManager::MouseButton::Left)) {
			mClickStartPos = mousePosition;
			mStartedClickForMouseLock = true;
		} else if (mStartedClickForMouseLock && (mClickStartPos - mousePosition).getSquareMagnitude() > 5 * 5) {
			// Moved the mouse far enough, so enable mouse lock.
			mUsedMouseInputsForMouseLock = true;
			gInputManager->LockMouse();
		}

		// Do mouse-based movements if mouse lock is active.
		if (gInputManager->IsMouseLocked()) {
			// Pan modifier also activates if right mouse button is pressed.
			panModifierActive |= gInputManager->IsMouseButtonPressed(InputManager::MouseButton::Right);

			// Mouse delta is in pixels.
			// We normalize this by estimating "max pixel movement" per frame.
			Math::Vector2d mouseDelta = gInputManager->GetMouseDelta();
			mouseDelta /= kMouseRangePixels;

			// Mouse y-axis affect depends on modifiers.
			if (pitchModifierActive) {
				pitchSpeed += mouseDelta.getY() * kRotationSpeed;
			} else if (panModifierActive) {
				verticalSpeed += mouseDelta.getY() * kSpeed;
			} else {
				forwardSpeed += mouseDelta.getY() * kSpeed;
			}

			// Mouse x-axis affect also depends on modifiers.
			// Note that pitch modifier and no modifier do the same thing!
			if (pitchModifierActive) {
				turnSpeed += mouseDelta.getX() * kRotationSpeed;
			} else if (panModifierActive) {
				strafeSpeed += mouseDelta.getX() * kSpeed;
			} else {
				turnSpeed += mouseDelta.getX() * kRotationSpeed;
			}
		}
	}

	// If left mouse isn't pressed, reset the started click tracking var.
	if (!leftMousePressed) {
		mStartedClickForMouseLock = false;
	}

	// Alt keys just increase all speeds!
	if (gInputManager->IsKeyPressed(Common::KEYCODE_LALT) ||
		gInputManager->IsKeyPressed(Common::KEYCODE_RALT)) {
		forwardSpeed *= kFastSpeedMultiplier;
		strafeSpeed *= kFastSpeedMultiplier;
		turnSpeed *= kFastSpeedMultiplier;
		pitchSpeed *= kFastSpeedMultiplier;
		verticalSpeed *= kFastSpeedMultiplier;
	}

	// For forward movement, we want to disregard any y-facing; just move on X/Z plane.
	Math::Vector3d forward = GetForward();
	forward.y() = 0.0f;
	MathUtil::Normalize(forward);

	// Calculate desired position based on all speeds.
	// We may not actually move to this exact position, due to collision.
	Math::Vector3d position = GetPosition();
	position += forward * forwardSpeed * deltaTime;
	position += GetRight() * strafeSpeed * deltaTime;

	// Calculate new desired height and apply that to position y.
	float height = mHeight + verticalSpeed * deltaTime;
	float floorY = mIgnoreFloor ? 0.0f : gSceneManager->GetScene()->GetFloorY(position);
	position.y() = floorY + height;

	// Determine offset from start to end position.
	Math::Vector3d moveOffset = position - GetPosition();

	// Perform collision checks and resolutions.
	position = ResolveCollisions(GetPosition(), moveOffset);

	// Set position after resolving collisions.
	GetTransform()->SetPosition(position);

	// Height may also be affected by collision. After resolving,
	// we can see if our height changed and save it.
	float newFloorY = mIgnoreFloor ? 0.0f : gSceneManager->GetScene()->GetFloorY(position);
	float heightForReal = position.y() - newFloorY;
	mHeight = heightForReal;

	// Update yaw and pitch, clamping pitch to up/down extremes.
	// Clamping pitch not exactly at PiOver2 results in better camera movement behavior at this extremes.
	mYaw += turnSpeed * deltaTime;
	mPitch = CLIP(mPitch - pitchSpeed * deltaTime, -MathUtil::kPiOver2 + 0.01f, MathUtil::kPiOver2 - 0.01f);

	// If we were inspecting something, but we move the camera, that "breaks" the inspect state.
	if (moveOffset.getSquareMagnitude() > 1) {
		mInspectNoun.clear();
	}
}

void GameCamera::SceneUpdateInteract(float deltaTime) {
	// Early out if not allowed to interact, for various reasons.
	if (!IsSceneInteractAllowed()) {
		mLastHoveredNoun.clear();
		return;
	}

	// If we can interact with whatever we are pointing at, highlight the cursor.
	// We call "UseHighlightCursor" when start hovering OR we switch hover to new object - this toggles the red/blue highlight.
	Math::Ray ray = GetSceneRayAtMousePos();
	GKObject *hovering = RaycastIntoScene(ray, true);
	if (hovering != nullptr) {
		if (!hovering->GetNoun().equalsIgnoreCase(mLastHoveredNoun)) {
			// See if the hovered item has a custom verb with an associated custom cursor.
			Cursor *customCursor = nullptr;
			if (!hovering->GetVerb().empty()) {
				customCursor = gVerbManager->GetVerbIcon(hovering->GetVerb()).cursor;
			}

			// Set cursor appropriately.
			// Use a greater-than-zero priority so that any call to "UseDefaultCursor" elsewhere doesn't override this.
			if (customCursor != nullptr) {
				gCursorManager->UseCustomCursor(customCursor, 1);
			} else {
				gCursorManager->UseHighlightCursor(1);
			}
			mLastHoveredNoun = hovering->GetNoun();
		}
	} else {
		gCursorManager->UseDefaultCursor();
		mLastHoveredNoun.clear();
	}

	// If left mouse button is released, try to interact with whatever it is over.
	// Need to do this, even if canInteract==false, because floor can be clicked to move around.
	if (gInputManager->IsMouseButtonTrailingEdge(InputManager::MouseButton::Left)) {
		gSceneManager->GetScene()->Interact(ray, hovering);
	}
}

GKObject *GameCamera::RaycastIntoScene(const Math::Ray &ray, bool interactiveOnly) {
	// Cast that ray into the scene, returning any result.
	return gSceneManager->GetScene()->Raycast(GetSceneRayAtMousePos(), interactiveOnly).hitObject;
}

Math::Vector3d GameCamera::ResolveCollisions(const Math::Vector3d &startPosition, const Math::Vector3d &moveOffset) {
	// No bounds model = no collision.
	// Bounds may also be purposely disabled for debugging purposes.
	if (mBoundsModels.empty() || !mBoundsEnabled || gInputManager->IsKeyPressed(Common::KEYCODE_SPACE)) {
		return startPosition + moveOffset;
	}

	// No movement means no need to resolve collisions.
	if (MathUtil::IsZero(moveOffset.getSquareMagnitude())) {
		return startPosition;
	}

	// Ok, we begin at the start position.
	Math::Vector3d currentPosition = startPosition;
	Math::Vector3d currentMoveOffset = moveOffset;

	// We need to check for collisions with any triangles along the path from camera's start to end point this frame.
	// If a collision occurs, the velocity is "redirected" along the collided surface, and collisions must then be checked again (i.e. iteratively/recursively).
	// So, that's why we must loop here until the velocity gets close to zero (or we detect no more collisions).
	int passCount = 0;
	while (currentMoveOffset.getSquareMagnitude() > 0.0f && passCount < 2) {
		++passCount;

		// Assume, by default, we haven't collided with anything.
		// "t" represents % of velocity we will move, so a default of 1 means "didn't collide with anything => move full amount".
		bool collided = false;
		float smallestT = 1.0f;
		Math::Vector3d collisionNormal;
		Triangle collideTriangle;

		// Create sphere at current position.
		Sphere sphere(currentPosition, kCameraColliderRadius);

		/*
		{
			Math::Vector3d p0 = MathUtil::Vector3UnitZ() * 200.0f + MathUtil::Vector3UnitY() * 10.0f;
			Math::Vector3d p1 = p0 + (MathUtil::Vector3UnitY() * 100.0f);
			Math::Vector3d p2 = p0 + (MathUtil::Vector3UnitX() * 250.0f);
			Math::Vector3d p3 = p2 + (MathUtil::Vector3UnitY() * 100.0f);

			Triangle t1(p0, p1, p2);
			Debug::DrawTriangle(t1, Color32::Yellow);
			Debug::DrawLine(t1.GetCenter(), t1.GetCenter() + t1.GetNormal() * 10.0f, Color32::Yellow);

			//Triangle t2(p1, p3, p2);
			//Debug::DrawTriangle(t2, Color32::Yellow);
			//Debug::DrawLine(t2.GetCenter(), t2.GetCenter() + t2.GetNormal() * 10.0f, Color32::Yellow);
			Common::Array<Triangle> tris { t1 }; // t2 };
			for(auto& tri : tris)
			{
				// Check collision and record the t/normal if it's smaller than any previously discovered one.
				float sphereT = 0.0f;
				Math::Vector3d normal;
				if(Collide::SphereTriangle(sphere, tri, currentMoveOffset, sphereT, normal))
				{
					if(sphereT < smallestT)
					{
						collided = true;
						smallestT = sphereT;
						collisionNormal = normal;
						collideTriangle = tri;
					}
				}
			}
		}
		*/

		// Check collision against each individual triangle of each bounds model.
		for (auto &model : mBoundsModels) {
			auto &meshes = model->GetMeshes();
			for (auto &mesh : meshes) {
				// Bounds model is positioned at (0,0,0) in world space (so no need to multiply local to world...it's identity).
				Math::Matrix4 meshToWorld = mesh->GetMeshToLocalMatrix();

				auto submeshes = mesh->GetSubmeshes();
				for (auto &submesh : submeshes) {
					int triangleCount = submesh->GetTriangleCount();
					for (int i = 0; i < triangleCount; ++i) {
						Math::Vector3d p0, p1, p2;
						if (submesh->GetTriangle(i, p0, p1, p2)) {
							// Transform triangle to world space.
							p0 = MatrixUtil::TransformPoint(meshToWorld, p0);
							p1 = MatrixUtil::TransformPoint(meshToWorld, p1);
							p2 = MatrixUtil::TransformPoint(meshToWorld, p2);
							Triangle triangle(p0, p1, p2);

							// Check collision and record the t/normal if it's smaller than any previously discovered one.
							float sphereT = 0.0f;
							Math::Vector3d normal;
							if (Collide::SphereTriangle(sphere, triangle, currentMoveOffset, sphereT, normal)) {
								// If a triangle reports a negative-t collision, it means we are already intersecting it.
								// We better be actively intersecting in this case.
								// TODO: Probably Collide::SphereTriangle should handle this internally?
								Math::Vector3d intersectPoint;
								if (sphereT < 0.0f && !Intersect::TestSphereTriangle(sphere, triangle, intersectPoint)) {
									continue;
								}

								if (sphereT < smallestT) {
									collided = true;
									smallestT = sphereT;
									collisionNormal = normal;
									collideTriangle = triangle;
								}
							}
						}
					}
				}
			}
		}

		// Move sphere.
		Math::Vector3d moveFrom = currentPosition;
		currentPosition += currentMoveOffset * smallestT;
		// Debug::DrawLine(moveFrom, currentPosition, Color32::Cyan);

		// If we didn't collide with anything, we are done.
		if (!collided) {
			break;
		}

		// Debug::DrawTriangle(collideTriangle, Color32::Yellow);
		// Debug::DrawLine(collideTriangle.GetCenter(), collideTriangle.GetCenter() + collideTriangle.GetNormal() * 5.0f, Color32::Yellow);

		// We DID collide with something, so the camera's movement was cut short. This means only a portion of its velocity was utilized.
		// If we just stopped here, the camera's movement would be quite jerky and hard to control.
		// To have it "glide" along walls and obstacles, we must "redirect" remaining velocity in a new direction and then do collision checks again.

		// Calculate a plane representing the surface of the triangle we collided with.
		Math::Plane tangentPlane = PrimitiveUtil::PlaneFromNormalAndPoint(collisionNormal, currentPosition);
		// Debug::DrawPlane(tangentPlane, currentPosition, Color32::Magenta);

		// Project velocity onto tangent plane, which then gives us a new velocity.
		// The "size" of the velocity is dictated by how much we were facing the wall - head on gives small velocity, at a steep angle gives larger velocity.
		// But the velocity *should* always grow smaller each iteration.
		Math::Vector3d tangentPoint = PrimitiveUtil::GetClosestPoint(tangentPlane, moveFrom + currentMoveOffset);

		// Debug::DrawLine(moveFrom, moveFrom + currentMoveOffset, Color32::Magenta, 10.0f);
		// Debug::DrawLine(moveFrom + currentMoveOffset, tangentPoint, Color32::Blue, 10.0f);
		// Debug::DrawLine(currentPosition, tangentPoint, Color32::White, 10.0f);

		currentMoveOffset = tangentPoint - currentPosition;
		// Debug::DrawLine(currentPosition, currentPosition + currentMoveOffset, Color32::Red);
	}

	// Return whatever our final position was!
	return currentPosition;
}

} // namespace GK3
