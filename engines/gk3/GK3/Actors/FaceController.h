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

// Controls facial elements, such as eye movement, blinking, lip movement,
// and expressions, etc.
//
#ifndef GK3_GK3_ACTORS_FACECONTROLLER_H
#define GK3_GK3_ACTORS_FACECONTROLLER_H

#include "gk3/Engine/ObjectModel/Component.h"

#include <string>

#include "Vector2.h"

namespace GK3 {

class Animation;
struct CharacterConfig;
class Texture;

enum class FaceElement
{
    Forehead,
    Eyelids,
    Mouth,
    LeftEye,
    RightEye
};

enum class EyeType
{
    Left,
    Right
};

class FaceController : public Component
{
    TYPEINFO_SUB(FaceController, Component);
public:
    FaceController(Actor* owner);
    ~FaceController();

    void SetCharacterConfig(const CharacterConfig& characterConfig);

    void Set(FaceElement element, Texture* texture);
    void Clear(FaceElement element);

    void SetMouth(Texture* texture);
    void ClearMouth();

    void SetEyelids(Texture* texture);
    void ClearEyelids();

    void SetEyes(Texture* texture);
    void ClearEyes();

    void SetEye(EyeType type, Texture* texture);
    void ClearEye(EyeType type);

    void SetForehead(Texture* texture);
    void ClearForehead();

    void Blink();
    void Blink(const std::string& animName);

    void SetEyeJitterEnabled(bool enabled);
    void EyeJitter();

    void DoExpression(const std::string& expression);

    void SetMood(const std::string& mood);
    void ClearMood();

protected:
    void OnUpdate(float deltaTime) override;

private:
    // The character config assigned by owner.
    const CharacterConfig* mCharacterConfig = nullptr;

    // The "final" face texture, which is written to for the final result.
    // Currently, we just write directly into the face asset from disk...maybe not smart.
    Texture* mFaceTexture = nullptr;

    // Whatever is currently set for each texture, so we can reconstruct the face whenever we need to.
    Texture* mCurrentMouthTexture = nullptr;
    Texture* mCurrentEyelidsTexture = nullptr;
    Texture* mCurrentForeheadTexture = nullptr;
    Texture* mCurrentLeftEyeTexture = nullptr;
    Texture* mCurrentRightEyeTexture = nullptr;

    // Default mouth/eyelids/forehead textures, for clearing expressions.
    Texture* mDefaultMouthTexture = nullptr;
    Texture* mDefaultEyelidsTexture = nullptr;
    Texture* mDefaultForeheadTexture = nullptr;
    Texture* mDefaultLeftEyeTexture = nullptr;
    Texture* mDefaultRightEyeTexture = nullptr;

    // Eye textures are fairly large (100x104) and are downsampled to 1/4th the size before being copied to the final face texture.
    const int kDownSampledEyeWidth = 25;
    const int kDownSampledEyeHeight = 26;
    Texture* mDownsampledLeftEyeTexture = nullptr;
    Texture* mDownsampledRightEyeTexture = nullptr;

    // A timer for how frequently the face should blink.
    // Set randomly based on interval specified in face config.
    bool mBlinkEnabled = true;
    float mBlinkTimer = 0.0f;

    // If true, eyes move slightly every few seconds, to make the character feel more real/alive.
    // The offset is a small amount of movement applied to the eye's current position right before downsampling.
    bool mEyeJitterEnabled = true;
    float mEyeJitterTimer = 0.0f;
    Vector2 mEyeJitterOffset;

    // A mood for the actor, if any. Default is "no mood" (aka "normal").
    // Actors can enter and exit moods. This requires "on" and "off" anims to exist.
    std::string mMood;
    Animation* mEnterMoodAnimation = nullptr;
    Animation* mExitMoodAnimation = nullptr;

    void RollBlinkTimer();
    void RollEyeJitterTimer();

    void UpdateFaceTexture();
    void UpdateEyeOnFaceTexture(Texture* eyeTexture, Texture* downsampledTexture, const Vector2& offset, const Vector2& bias);
    void DownsampleEyeTexture(Texture* src, Texture* dst, const Vector2& offset);
};

} // namespace GK3

#endif
