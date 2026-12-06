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

// Provides configuration data about the various characters in the game.
//
#ifndef GK3_GK3_ACTORS_CHARACTERMANAGER_H
#define GK3_GK3_ACTORS_CHARACTERMANAGER_H

#include "common/hashmap.h"
#include "common/hash-str.h"
#include "common/str.h"
#include "common/util.h"

#include "gk3/Engine/Util/StringUtil.h"
#include "math/vector2d.h"
#include "math/vector3d.h"
#include "math/vector4d.h"

namespace GK3 {

class Animation;
class Texture;

struct FaceConfig {
	Common::String identifier;

	// Default textures for face/eyelids/forehead.
	Texture *faceTexture = nullptr;
	Texture *eyelidsTexture = nullptr;
	Texture *foreheadTexture = nullptr;
	Texture *mouthTexture = nullptr;

	// Left and right eye textures.
	Texture *leftEyeTexture = nullptr;
	Texture *rightEyeTexture = nullptr;

	// Offset (in pixels) of top-left corner of eyes in the face texture.
	Math::Vector2d leftEyeOffset;
	Math::Vector2d rightEyeOffset;

	// ???
	Math::Vector2d leftEyeBias;
	Math::Vector2d rightEyeBias;

	// Max distance left/right eyes can move, in pixels.
	Math::Vector2d maxEyeLookDistance;

	// Frequency of eye jitters in milliseconds.
	// And max jitter distance in each direction, in subpixels.
	Math::Vector2d eyeJitterFrequency;
	Math::Vector2d maxEyeJitterDistance;

	// Horizontal & vertical FOV, in degrees.
	// Second one is used to determine whether to move head.
	Math::Vector2d eyeFieldOfView;
	Math::Vector2d eyeShortFieldOfView;

	// How far apart eyes are, in inches.
	float eyeSeparation = 0.0f;

	// Approximate head radius, in inches.
	// And an offset to "virtual" head center, in inches (everyone just uses (0,0,0)).
	float headRadius = 0.0f;
	Math::Vector3d headCenterOffset;

	// Offset (in pixels) of top-left corner of forehead in the face texture.
	Math::Vector2d foreheadOffset;

	// Offset (in pixels) of top-left corner of eyelids in the face texture.
	Math::Vector2d eyelidsOffset;

	// An optional(?) alpha channel for the eyelids.
	// Seems to be used to determine where eye textures should show?
	Texture *eyelidsAlphaChannel = nullptr;

	// Up to two possible blink anims with different probabilities.
	Animation *blinkAnim1 = nullptr;
	int blinkAnim1Probability = 0;
	Animation *blinkAnim2 = nullptr;
	int blinkAnim2Probability = 0;

	// Min and max period between blinks, in milliseconds.
	Math::Vector2d blinkFrequency;

	// Offset (in pixels) of top-left corner of mouth in the face texture.
	// Plus, mouth size? But mouth textures all match this size anyway.
	Math::Vector2d mouthOffset;
	Math::Vector2d mouthSize;
};

struct CharacterConfig {
	Common::String identifier;

	int8_t headMeshIndex = -1;
	Math::Vector4d headFov; // left, top, right, bottom
	Math::Vector4d headComfortableFov;

	int8_t hipAxesMeshIndex = -1;
	int8_t hipAxesGroupIndex = -1;
	int16_t hipAxesPointIndex = -1;

	int8_t leftShoeAxesMeshIndex = -1;
	int8_t leftShoeAxesGroupIndex = -1;
	int16_t leftShoeAxesPointIndex = -1;

	int8_t rightShoeAxesMeshIndex = -1;
	int8_t rightShoeAxesGroupIndex = -1;
	int16_t rightShoeAxesPointIndex = -1;

	float walkerHeight = 72.0f;
	float shoeThickness = 0.75f;
	Common::String shoeType = "Male Boot";

	Animation *walkStartAnim = nullptr;
	Animation *walkStartTurnRightAnim = nullptr;
	Animation *walkStartTurnLeftAnim = nullptr;

	uint16_t walkStartTurnRightFrame = 0;
	uint16_t walkStartTurnLeftFrame = 0;

	Animation *walkLoopAnim = nullptr;
	Animation *walkStopAnim = nullptr;

	FaceConfig *faceConfig = nullptr;

	// Characters can have up to three "sets of clothes."
	// The clothes anim will perform texture swaps on the model.
	// To determine which to apply, the animation name is queried:
	// *Default = use if no other applies
	// *TimeBlockStr = use if at or after this timeblock
	static const int kMaxClothesAnims = 3;
	Common::Pair<Common::String, Animation *> clothesAnims[kMaxClothesAnims];
};

class CharacterManager {
public:
	void Init();

	CharacterConfig &GetCharacterConfig(const Common::String &identifier);

	bool IsValidName(const Common::String &name);

private:
	// Set of valid nouns referring to characters.
	// Used to verify sheep commands are valid.
	Common::HashMap<Common::String, bool> mCharacterNouns;

	// Face configs, keyed by the 3-letter "face" identifiers.
	// Usually, the face identifier is equal to the character identifer (e.g. GAB/GAB, GRA/GRA).
	// However, they can differ for character variants - e.g. MO2 (Mosely w/ Newspaper) uses face MOS.
	string_map_ci<FaceConfig> mFaceConfigs;
	FaceConfig mDefaultFaceConfig;

	// Character configs, keyed by the 3-letter character identifier.
	string_map_ci<CharacterConfig> mCharacterConfigs;

	// A default character config, in case you request one that doesn't exist.
	CharacterConfig mDefaultCharacterConfig;
};

extern CharacterManager *gCharacterManager;

} // namespace GK3

#endif
