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

#include "gk3/GK3/Actors/CharacterManager.h"

#include "common/tokenizer.h"

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Util/Loader.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Rendering/Texture.h"

namespace GK3 {

CharacterManager *gCharacterManager = nullptr;

void CharacterManager::Init() {
	Loader::Load([this]() {
		// Read in faces first, as character configs reference these.
		{
			// Get FACES text file as a raw buffer.
			TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("FACES.TXT", AssetScope::Manual);

			// Pass that along to INI parser, since it is plain text and in INI format.
			IniReader facesParser(textFile->GetText(), textFile->GetTextLength());
			facesParser.SetMultipleKeyValuePairsPerLine(false); // Stops splitting on commas.

			// All face configs start from this template.
			// Note that the DEFAULTS section occurs before any face config instance, so that's why this works.
			FaceConfig defaultFaceConfig;

			// Read in each section of the FACES file.
			IniSection section;
			while (facesParser.ReadNextSection(section)) {
				// Default section contains some values to use if not defined for a particular character.
				if (section.name.equalsIgnoreCase("Default")) {
					for (auto &line : section.lines) {
						IniKeyValue &entry = line.entries.front();
						if (entry.key.equalsIgnoreCase("Max Look Distance")) {
							defaultFaceConfig.maxEyeLookDistance = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Jitter Frequency")) {
							defaultFaceConfig.eyeJitterFrequency = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Max Jitter Distance")) {
							defaultFaceConfig.maxEyeJitterDistance = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Eye Field of View")) {
							defaultFaceConfig.eyeFieldOfView = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Eye Short Field of View")) {
							defaultFaceConfig.eyeShortFieldOfView = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Eye Separation")) {
							defaultFaceConfig.eyeSeparation = entry.GetValueAsFloat();
						} else if (entry.key.equalsIgnoreCase("Head Radius")) {
							defaultFaceConfig.headRadius = entry.GetValueAsFloat();
						} else if (entry.key.equalsIgnoreCase("Head Center Offset")) {
							defaultFaceConfig.headCenterOffset = entry.GetValueAsVector3();
						} else if (entry.key.equalsIgnoreCase("Blink Frequency")) {
							defaultFaceConfig.blinkFrequency = entry.GetValueAsVector2();
						}
					}

					// Save as a fallback for characters who don't have faces defined for one reason or another.
					mDefaultFaceConfig = defaultFaceConfig;
				} else if (section.name.equalsIgnoreCase("Eyes")) {
					// Eyes section contains eye definitions.
					// But they are all the same...<bitmap> = 4x4, DownSampleOnly
					// No need to read in.
				} else {
					// Must be an instance of a face config.
					// If a config with this name already exists, it is kept as-is (first definition wins).
					bool isNewConfig = !mFaceConfigs.contains(section.name);
					FaceConfig &faceConfig = mFaceConfigs[section.name];
					if (isNewConfig) {
						faceConfig = defaultFaceConfig;
					}
					faceConfig.identifier = section.name;

					// First, try to load the entry's face/eyelid/forehead textures.
					// These are derived from the section name.
					faceConfig.faceTexture = gRenderer->LoadSceneTexture(section.name + "_face");
					faceConfig.eyelidsTexture = gAssetManager->LoadAsset<Texture>(section.name + "_eyelids");
					faceConfig.foreheadTexture = gAssetManager->LoadAsset<Texture>(section.name + "_forehead");
					faceConfig.mouthTexture = gAssetManager->LoadAsset<Texture>(section.name + "_mouth00");

					// Each entry is a face property for the character.
					for (auto &line : section.lines) {
						IniKeyValue &entry = line.entries.front();
						if (entry.key.equalsIgnoreCase("Left Eye Name")) {
							faceConfig.leftEyeTexture = gAssetManager->LoadAsset<Texture>(entry.value);
						} else if (entry.key.equalsIgnoreCase("Right Eye Name")) {
							faceConfig.rightEyeTexture = gAssetManager->LoadAsset<Texture>(entry.value);
						} else if (entry.key.equalsIgnoreCase("Left Eye Offset")) {
							faceConfig.leftEyeOffset = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Right Eye Offset")) {
							faceConfig.rightEyeOffset = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Left Eye Bias")) {
							faceConfig.leftEyeBias = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Right Eye Bias")) {
							faceConfig.rightEyeBias = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Max Look Distance")) {
							faceConfig.maxEyeLookDistance = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Jitter Frequency")) {
							faceConfig.eyeJitterFrequency = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Max Jitter Distance")) {
							faceConfig.maxEyeJitterDistance = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Eye Field of View")) {
							faceConfig.eyeFieldOfView = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Eye Short Field of View")) {
							faceConfig.eyeShortFieldOfView = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Eye Separation")) {
							faceConfig.eyeSeparation = entry.GetValueAsFloat();
						} else if (entry.key.equalsIgnoreCase("Head Radius")) {
							faceConfig.headRadius = entry.GetValueAsFloat();
						} else if (entry.key.equalsIgnoreCase("Head Center Offset")) {
							faceConfig.headCenterOffset = entry.GetValueAsVector3();
						} else if (entry.key.equalsIgnoreCase("Forehead Offset")) {
							faceConfig.foreheadOffset = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Eyelids Offset")) {
							faceConfig.eyelidsOffset = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Eyelids Alpha Channel")) {
							faceConfig.eyelidsAlphaChannel = gAssetManager->LoadAsset<Texture>(entry.value);

							// If we have eyelids and an alpha channel, just apply it right away, why not?
							if (faceConfig.eyelidsTexture != nullptr && faceConfig.eyelidsAlphaChannel != nullptr) {
								faceConfig.eyelidsTexture->ApplyAlphaChannel(*faceConfig.eyelidsAlphaChannel);
							}
						} else if (entry.key.equalsIgnoreCase("Blink Anims")) {
							// Value will be a comma-separated list of elements. Gotta split them up.
							Common::Array<Common::String> tokens = Common::StringTokenizer(entry.value, ",").split();

							// First element is an animation name, second is a probability, and so on.
							// Technically, I think the system was meant to support a variable-sized list of anims and probabilities.
							// But in practice, it seems to only have ever supported 2 blink anims per character.
							for (size_t i = 0; i < tokens.size(); i += 2) {
								if (i == 0) {
									faceConfig.blinkAnim1 = gAssetManager->LoadAsset<Animation>(tokens[i]);
									faceConfig.blinkAnim1Probability = (i + 1 < tokens.size()) ? StringUtil::ToInt(tokens[i + 1]) : 0;
								} else {
									faceConfig.blinkAnim2 = gAssetManager->LoadAsset<Animation>(tokens[i]);
									faceConfig.blinkAnim2Probability = (i + 1 < tokens.size()) ? StringUtil::ToInt(tokens[i + 1]) : 0;
								}
							}
						} else if (entry.key.equalsIgnoreCase("Blink Frequency")) {
							faceConfig.blinkFrequency = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Mouth Offset")) {
							faceConfig.mouthOffset = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Mouth Size")) {
							faceConfig.mouthSize = entry.GetValueAsVector2();
						} else if (entry.key.equalsIgnoreCase("Face Name")) {
							// In some cases, the face texture name doesn't follow convention and is obtained from a specific key in the ini section.
							faceConfig.faceTexture = gRenderer->LoadSceneTexture(entry.value);
						}
					}
				}
			}

			// Done with this asset.
			delete textFile;
		}

		// Read in characters.
		{
			// Get CHARACTERS text file as a raw buffer.
			TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("CHARACTERS.TXT", AssetScope::Manual);

			// Pass that along to INI parser, since it is plain text and in INI format.
			IniReader parser(textFile->GetText(), textFile->GetTextLength());

			// Read one section at a time.
			// Each section correlates to one character.
			// The section name is the character's three-letter code (GAB, ABE, GRA, etc).
			IniSection section;
			while (parser.ReadNextSection(section)) {
				// If a config with this name already exists, it is kept as-is (first definition wins).
				CharacterConfig &config = mCharacterConfigs[section.name];
				config.identifier = section.name;

				// Use character identifier as face identifier, by default.
				// An override may be specified while parsing this section.
				Common::String faceIdentifer = config.identifier;

				// Each entry in a section is some property about the character.
				for (auto &line : section.lines) {
					IniKeyValue &entry = line.entries.front();
					if (entry.key.equalsIgnoreCase("WalkerHeight")) {
						config.walkerHeight = entry.GetValueAsFloat();
					} else if (entry.key.equalsIgnoreCase("ShoeThickness")) {
						config.shoeThickness = entry.GetValueAsFloat();
					} else if (entry.key.equalsIgnoreCase("ShoeType")) {
						config.shoeType = entry.value;
					} else if (entry.key.equalsIgnoreCase("StartAnim")) {
						config.walkStartAnim = gAssetManager->LoadAsset<Animation>(entry.value);
					} else if (entry.key.equalsIgnoreCase("ContAnim")) {
						config.walkLoopAnim = gAssetManager->LoadAsset<Animation>(entry.value);
					} else if (entry.key.equalsIgnoreCase("StopAnim")) {
						config.walkStopAnim = gAssetManager->LoadAsset<Animation>(entry.value);
					} else if (entry.key.equalsIgnoreCase("StartTurnRightAnim")) {
						config.walkStartTurnRightAnim = gAssetManager->LoadAsset<Animation>(entry.value);
					} else if (entry.key.equalsIgnoreCase("StartTurnLeftAnim")) {
						config.walkStartTurnLeftAnim = gAssetManager->LoadAsset<Animation>(entry.value);
					} else if (entry.key.equalsIgnoreCase("HipAxesMeshIndex")) {
						config.hipAxesMeshIndex = static_cast<int8_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("HipAxesGroupIndex")) {
						config.hipAxesGroupIndex = static_cast<int8_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("HipAxesPointIndex")) {
						config.hipAxesPointIndex = static_cast<int16_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("LShoeAxesMeshIndex")) {
						config.leftShoeAxesMeshIndex = static_cast<int8_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("LShoeAxesGroupIndex")) {
						config.leftShoeAxesGroupIndex = static_cast<int8_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("LShoeAxesPointIndex")) {
						config.leftShoeAxesPointIndex = static_cast<int16_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("RShoeAxesMeshIndex")) {
						config.rightShoeAxesMeshIndex = static_cast<int8_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("RShoeAxesGroupIndex")) {
						config.rightShoeAxesGroupIndex = static_cast<int8_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("RShoeAxesPointIndex")) {
						config.rightShoeAxesPointIndex = static_cast<int16_t>(entry.GetValueAsInt());
					} else if (entry.key.equalsIgnoreCase("HeadMeshIndex")) {
						config.headMeshIndex = static_cast<int8_t>(entry.GetValueAsInt());
					} else if (entry.key.hasPrefixIgnoreCase("Clothes")) {
						// Get portion of key after "Clothes" - this indicates WHEN this clothing anim applies (e.g. day 1 10am).
						Common::String timeblockStr = entry.key.substr(7);

						// Find an empty slot for this clothes anim. If no empty slot, this entry is discarded.
						for (int i = 0; i < CharacterConfig::kMaxClothesAnims; ++i) {
							if (config.clothesAnims[i].first.empty()) {
								config.clothesAnims[i].first = timeblockStr;
								config.clothesAnims[i].second = gAssetManager->LoadAsset<Animation>(entry.value);
								break;
							}
						}
					} else if (entry.key.equalsIgnoreCase("MouthName")) {
						faceIdentifer = entry.value;
					}
				}

				// Try to assign a face config.
				auto faceIt = mFaceConfigs.find(faceIdentifer);
				if (faceIt != mFaceConfigs.end()) {
					config.faceConfig = &faceIt->_value;
				} else {
					config.faceConfig = &mDefaultFaceConfig;
				}
			}

			// Done with this asset.
			delete textFile;
		}

		// Load in valid actors list.
		{
			TextAsset *textFile = gAssetManager->LoadAsset<TextAsset>("Actors.txt", AssetScope::Manual);

			// Parse as INI file.
			IniReader actorsParser(textFile->GetText(), textFile->GetTextLength());
			actorsParser.ReadAll();

			IniSection actors = actorsParser.GetSection("ACTORS");
			for (auto &line : actors.lines) {
				IniKeyValue &entry = line.entries.front();
				mCharacterNouns[entry.key] = true;
			}

			// Done with this asset.
			delete textFile;
		}
	});
}

CharacterConfig &CharacterManager::GetCharacterConfig(const Common::String &identifier) {
	auto it = mCharacterConfigs.find(identifier);
	if (it != mCharacterConfigs.end()) {
		return it->_value;
	}
	return mDefaultCharacterConfig;
}

bool CharacterManager::IsValidName(const Common::String &name) {
	Common::String key = name;
	key.toUppercase();

	if (!mCharacterNouns.contains(key)) {
		gReportManager->Log("Error", Common::String::format("Error: who the hell is '%s'?", name.c_str()));
		return false;
	}
	return true;
}

} // namespace GK3
