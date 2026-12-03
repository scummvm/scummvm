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

#include "gk3/GK3/Scene/SceneInitFile.h"

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/GK3/Animation/GAS.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Rendering/Model.h"
#include "gk3/GK3/Actions/NVC.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/GK3/Scene/SceneAsset.h"
#include "gk3/Engine/Sheep/SheepManager.h"
#include "gk3/Engine/Rendering/Skybox.h"
#include "gk3/GK3/Audio/Soundtrack.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

Skybox *GeneralBlock::CreateSkybox() {
	// If we have any of the six skybox sides, we can make a skybox!
	bool hasSkyboxData = !skyboxLeftTextureName.empty() || !skyboxRightTextureName.empty() || !skyboxBackTextureName.empty() || !skyboxFrontTextureName.empty() || !skyboxDownTextureName.empty() || !skyboxUpTextureName.empty();
	if (!hasSkyboxData) {
		return nullptr;
	}

	SkyboxTextures textures;
	textures.named.left = gRenderer->LoadSceneTexture(skyboxLeftTextureName, AssetScope::Scene);
	textures.named.right = gRenderer->LoadSceneTexture(skyboxRightTextureName, AssetScope::Scene);
	textures.named.back = gRenderer->LoadSceneTexture(skyboxBackTextureName, AssetScope::Scene);
	textures.named.front = gRenderer->LoadSceneTexture(skyboxFrontTextureName, AssetScope::Scene);
	textures.named.bottom = gRenderer->LoadSceneTexture(skyboxDownTextureName, AssetScope::Scene);
	textures.named.top = gRenderer->LoadSceneTexture(skyboxUpTextureName, AssetScope::Scene);

	// GK3 does some non-standard stuff with the skybox textures.
	SceneAsset::FixGK3SkyboxTextures(textures);

	return new Skybox(textures);
}

void GeneralBlock::TakeOverridesFrom(const GeneralBlock &other) {
	// Go through each property and use it if not empty/default.
	if (!other.sceneAssetName.empty()) {
		sceneAssetName = other.sceneAssetName;
	}

	if (!other.floorModelName.empty()) {
		floorModelName = other.floorModelName;
	}
	if (!other.walkerBoundaryTextureName.empty()) {
		walkerBoundaryTextureName = other.walkerBoundaryTextureName;
	}
	if (!MathUtil::AreEqual(other.walkerBoundarySize, Math::Vector2d())) {
		walkerBoundarySize = other.walkerBoundarySize;
	}
	if (!MathUtil::AreEqual(other.walkerBoundaryOffset, Math::Vector2d())) {
		walkerBoundaryOffset = other.walkerBoundaryOffset;
	}

	// Unlike others here, "overriding" camera bounds models is additive!
	cameraBoundsModelNames.push_back(other.cameraBoundsModelNames);

	if (!MathUtil::AreEqual(other.globalLightPosition, Math::Vector3d())) {
		globalLightPosition = other.globalLightPosition;
	}
	if (!MathUtil::AreEqual(other.globalLightAmbient, Math::Vector3d())) {
		globalLightAmbient = other.globalLightAmbient;
	}

	if (!other.skyboxLeftTextureName.empty()) {
		skyboxLeftTextureName = other.skyboxLeftTextureName;
	}
	if (!other.skyboxRightTextureName.empty()) {
		skyboxRightTextureName = other.skyboxRightTextureName;
	}
	if (!other.skyboxBackTextureName.empty()) {
		skyboxBackTextureName = other.skyboxBackTextureName;
	}
	if (!other.skyboxFrontTextureName.empty()) {
		skyboxFrontTextureName = other.skyboxFrontTextureName;
	}
	if (!other.skyboxDownTextureName.empty()) {
		skyboxDownTextureName = other.skyboxDownTextureName;
	}
	if (!other.skyboxUpTextureName.empty()) {
		skyboxUpTextureName = other.skyboxUpTextureName;
	}
}

TYPEINFO_INIT(SceneInitFile, Asset, GENERATE_TYPE_ID) {
}

namespace {
template<typename T>
void DeleteConditions(Common::Array<ConditionalBlock<T>> &blocks) {
	for (auto &block : blocks) {
		delete block.condition;
	}
}
} // namespace

SceneInitFile::~SceneInitFile() {
	// Block conditions are compiled scripts that aren't tracked by the asset system, so this asset owns them.
	DeleteConditions(mActors);
	DeleteConditions(mModels);
	DeleteConditions(mPositions);
	DeleteConditions(mInspectCameras);
	DeleteConditions(mRoomCameras);
	DeleteConditions(mCinematicCameras);
	DeleteConditions(mDialogueCameras);
	DeleteConditions(mRegions);
	DeleteConditions(mTriggers);
	DeleteConditions(mSoundtracks);
	DeleteConditions(mConversations);
	DeleteConditions(mActions);
	for (auto &block : mGeneralBlocks) {
		delete block.condition;
	}
}

void SceneInitFile::Load(AssetData &data) {
	ParseFromData(data.bytes.get(), data.length);
}

const SceneActor *SceneInitFile::FindCurrentEgo() const {
	// Though rare, it's possible for multiple egos to be specified in a single SIF.
	// And it's possible for one to be in a block with a conditional.
	// Our rule for picking will be the one furthest down the file that has a passing condition.
	// Since actor block list is naturally ordered, it's really just the last one we find!
	const SceneActor *bestPick = nullptr;
	for (auto &actorBlock : mActors) {
		// Find any egos in this block.
		// In the off-chance (and probably error) there are two, just use the last one.
		const SceneActor *egoInBlock = nullptr;
		for (auto &actor : actorBlock.items) {
			if (actor.ego) {
				egoInBlock = &actor;
			}
		}

		// If we found an ego, just make sure the block condition passes. If so, we can use it.
		if (egoInBlock != nullptr) {
			if (gSheepManager->Evaluate(actorBlock.condition)) {
				bestPick = egoInBlock;
			}
		}
	}
	return bestPick;
}

GeneralBlock SceneInitFile::FindCurrentGeneralBlock() const {
	// General blocks have a unique property where each block in a SIF can specify individual properties and exclude others,
	// with later blocks overriding the values set in previous blocks, if any.

	// So, what we do here is start with a default block, iterate over all blocks, and fill in our working block
	// with any data specified if the condition for the block is met.
	GeneralBlock block;
	for (auto &gb : mGeneralBlocks) {
		// Only use this block if the condition passes.
		if (gSheepManager->Evaluate(gb.condition)) {
			block.TakeOverridesFrom(gb);
		}
	}

	// Return the constructed/filled in block.
	return block;
}

const SceneActor *SceneInitFile::FindActor(const Common::String &modelName) const {
	for (auto &sceneActorBlock : mActors) {
		for (auto &sceneActor : sceneActorBlock.items) {
			if (sceneActor.model->GetNameNoExtension().equalsIgnoreCase(modelName)) {
				return &sceneActor;
			}
		}
	}
	return nullptr;
}

const SceneModel *SceneInitFile::FindModel(const Common::String &modelName) const {
	for (auto &sceneModelBlock : mModels) {
		for (auto &sceneModel : sceneModelBlock.items) {
			if (sceneModel.name.equalsIgnoreCase(modelName)) {
				return &sceneModel;
			}
		}
	}
	return nullptr;
}

void SceneInitFile::ParseFromData(uint8_t *data, uint32_t dataLength) {
	IniReader parser(data, dataLength);
	parser.ReadAll();

	// Read in general section.
	Common::Array<IniSection> generals = parser.GetSections("GENERAL");
	for (auto &section : generals) {
		mGeneralBlocks.emplace_back();
		GeneralBlock &general = mGeneralBlocks.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			// Why is this called "Int Evaluation"? Not sure - but testing in GK3 seems to suggest it is...
			general.conditionText = section.condition;
			general.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Handle all key/value pairs in this block.
		for (auto &line : section.lines) {
			IniKeyValue &first = line.entries.front();
			if (first.key.equalsIgnoreCase("scene")) {
				general.sceneAssetName = first.value;
			} else if (first.key.equalsIgnoreCase("floor")) {
				general.floorModelName = first.value;
			} else if (first.key.equalsIgnoreCase("boundary")) {
				// First value is name of a texture defining walk bounds.
				general.walkerBoundaryTextureName = first.value;

				// Remaining key/values are size/offset of the texture in 3D space.
				// This is used as a 2D overlay on the X/Z plane to determine walkable area.
				for (size_t i = 1; i < line.entries.size(); ++i) {
					IniKeyValue &keyValue = line.entries[i];
					if (keyValue.key.equalsIgnoreCase("size")) {
						general.walkerBoundarySize = keyValue.GetValueAsVector2();
					} else if (keyValue.key.equalsIgnoreCase("offset")) {
						general.walkerBoundaryOffset = keyValue.GetValueAsVector2();
					}
				}
			} else if (first.key.equalsIgnoreCase("cameraBounds")) {
				// Add to bounds model names.
				general.cameraBoundsModelNames.push_back(first.value);

				// One possible option: a type.
				if (line.entries.size() > 1) {
					IniKeyValue &keyValue = line.entries[1];

					// TODO: Based on search of assets, this behavior seems never to be used (even though it is documented). So...get rid of it?
					if (keyValue.key.equalsIgnoreCase("type")) {
						general.cameraBoundsDynamic = (keyValue.value.equalsIgnoreCase("dynamic"));
					}
				}
			} else if (first.key.equalsIgnoreCase("globalLight")) {
				for (size_t i = 1; i < line.entries.size(); ++i) {
					IniKeyValue &keyValue = line.entries[i];
					if (keyValue.key.equalsIgnoreCase("pos")) {
						general.globalLightPosition = keyValue.GetValueAsVector3();
					} else if (keyValue.key.equalsIgnoreCase("ambient")) {
						// TODO: I think ambient is probably meant to be a color, so we should save as Color32 I think?
						general.globalLightAmbient = keyValue.GetValueAsVector3();
					}
				}
			} else if (first.key.equalsIgnoreCase("skybox")) {
				for (size_t i = 1; i < line.entries.size(); ++i) {
					IniKeyValue &keyValue = line.entries[i];
					if (keyValue.key.equalsIgnoreCase("left")) {
						general.skyboxLeftTextureName = keyValue.value;
					} else if (keyValue.key.equalsIgnoreCase("right")) {
						general.skyboxRightTextureName = keyValue.value;
					} else if (keyValue.key.equalsIgnoreCase("front")) {
						general.skyboxFrontTextureName = keyValue.value;
					} else if (keyValue.key.equalsIgnoreCase("back")) {
						general.skyboxBackTextureName = keyValue.value;
					} else if (keyValue.key.equalsIgnoreCase("up")) {
						general.skyboxUpTextureName = keyValue.value;
					} else if (keyValue.key.equalsIgnoreCase("down")) {
						general.skyboxDownTextureName = keyValue.value;
					}
				}
			}
		}
	}

	// Read in cameras.
	Common::Array<IniSection> inspectCameras = parser.GetSections("INSPECT_CAMERAS");
	for (auto &section : inspectCameras) {
		mInspectCameras.emplace_back();
		ConditionalBlock<SceneCamera> &cameraBlock = mInspectCameras.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			cameraBlock.conditionText = section.condition;
			cameraBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Handle creation of each camera in this block.
		for (auto &line : section.lines) {
			cameraBlock.items.emplace_back();
			SceneCamera &camera = cameraBlock.items.back();

			for (auto &keyValue : line.entries) {
				if (keyValue.key.equalsIgnoreCase("noun") || keyValue.key.equalsIgnoreCase("model")) {
					camera.label = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("pos")) {
					camera.position = keyValue.GetValueAsVector3();
				} else if (keyValue.key.equalsIgnoreCase("angle")) {
					// Angle will be in degrees, but we want it in radians for internal use.
					Math::Vector2d angleDeg = keyValue.GetValueAsVector2();
					camera.angle.setX(Math::deg2rad(angleDeg.getX()));
					camera.angle.setY(Math::deg2rad(angleDeg.getY()));
				} else if (keyValue.key.equalsIgnoreCase("fov")) {
					camera.fov = keyValue.GetValueAsFloat();
				}
			}
		}
	}

	Common::Array<IniSection> roomCameras = parser.GetSections("ROOM_CAMERAS");
	for (auto &section : roomCameras) {
		mRoomCameras.emplace_back();
		ConditionalBlock<RoomSceneCamera> &cameraBlock = mRoomCameras.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			cameraBlock.conditionText = section.condition;
			cameraBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Handle creation of each camera in this block.
		for (auto &line : section.lines) {
			cameraBlock.items.emplace_back();
			RoomSceneCamera &camera = cameraBlock.items.back();

			// First keyword for room cameras is always the camera name.
			IniKeyValue &first = line.entries.front();
			camera.label = first.key;

			// Followed by one or more optional attributes.
			for (size_t i = 1; i < line.entries.size(); ++i) {
				IniKeyValue &keyValue = line.entries[i];
				if (keyValue.key.equalsIgnoreCase("pos")) {
					camera.position = keyValue.GetValueAsVector3();
				} else if (keyValue.key.equalsIgnoreCase("angle")) {
					// Angle is in degrees, but we use radians internally.
					Math::Vector2d angleDeg = keyValue.GetValueAsVector2();
					camera.angle.setX(Math::deg2rad(angleDeg.getX()));
					camera.angle.setY(Math::deg2rad(angleDeg.getY()));
				} else if (keyValue.key.equalsIgnoreCase("fov")) {
					camera.fov = keyValue.GetValueAsFloat();
				} else if (keyValue.key.equalsIgnoreCase("default")) {
					camera.isDefault = true;
					// Save index for default room camera. Equals size, since about to add to list.
					// mDefaultRoomCameraIndex = (int)mRoomCameras.size();
				}
			}
		}
	}

	Common::Array<IniSection> cinematicCameras = parser.GetSections("CINEMATIC_CAMERAS");
	for (auto &section : cinematicCameras) {
		mCinematicCameras.emplace_back();
		ConditionalBlock<SceneCamera> &cameraBlock = mCinematicCameras.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			cameraBlock.conditionText = section.condition;
			cameraBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Handle creation of each camera in this block.
		for (auto &line : section.lines) {
			cameraBlock.items.emplace_back();
			SceneCamera &camera = cameraBlock.items.back();

			// First keyword for cinematic cameras is always the camera name.
			IniKeyValue &first = line.entries.front();
			camera.label = first.key;

			// Followed by one or more optional attributes.
			for (size_t i = 1; i < line.entries.size(); ++i) {
				IniKeyValue &keyValue = line.entries[i];
				if (keyValue.key.equalsIgnoreCase("pos")) {
					camera.position = keyValue.GetValueAsVector3();
				} else if (keyValue.key.equalsIgnoreCase("angle")) {
					// Angle is in degrees, but we use radians internally.
					Math::Vector2d angleDeg = keyValue.GetValueAsVector2();
					camera.angle.setX(Math::deg2rad(angleDeg.getX()));
					camera.angle.setY(Math::deg2rad(angleDeg.getY()));
				} else if (keyValue.key.equalsIgnoreCase("fov")) {
					camera.fov = keyValue.GetValueAsFloat();
				}
			}
		}
	}

	Common::Array<IniSection> DialogueSceneCameras = parser.GetSections("DIALOGUE_CAMERAS");
	for (auto &section : DialogueSceneCameras) {
		mDialogueCameras.emplace_back();
		ConditionalBlock<DialogueSceneCamera> &cameraBlock = mDialogueCameras.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			cameraBlock.conditionText = section.condition;
			cameraBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Create each camera in this block.
		for (auto &line : section.lines) {
			cameraBlock.items.emplace_back();
			DialogueSceneCamera &camera = cameraBlock.items.back();

			// First keyword for dialogue cameras is always the camera name.
			IniKeyValue &first = line.entries.front();
			camera.label = first.key;

			// Followed by one or more optional attributes.
			for (size_t i = 1; i < line.entries.size(); ++i) {
				IniKeyValue &keyValue = line.entries[i];
				if (keyValue.key.equalsIgnoreCase("pos")) {
					camera.position = keyValue.GetValueAsVector3();
				} else if (keyValue.key.equalsIgnoreCase("angle")) {
					// Angle is in degrees, but we use radians internally.
					Math::Vector2d angleDeg = keyValue.GetValueAsVector2();
					camera.angle.setX(Math::deg2rad(angleDeg.getX()));
					camera.angle.setY(Math::deg2rad(angleDeg.getY()));
				} else if (keyValue.key.equalsIgnoreCase("fov")) {
					camera.fov = keyValue.GetValueAsFloat();
				} else if (keyValue.key.equalsIgnoreCase("dialogue")) {
					camera.dialogueName = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("set")) {
					camera.setName = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("show")) {
					camera.showInToolbar = true;
				} else if (keyValue.key.equalsIgnoreCase("initial")) {
					camera.isInitial = true;
				} else if (keyValue.key.equalsIgnoreCase("final")) {
					camera.isFinal = true;
				}
				// TODO: FOV?
			}
		}
	}

	// Read in positions.
	Common::Array<IniSection> positionSections = parser.GetSections("POSITIONS");
	for (auto &section : positionSections) {
		mPositions.emplace_back();
		ConditionalBlock<ScenePosition> &positionBlock = mPositions.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			positionBlock.conditionText = section.condition;
			positionBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Create each scene position.
		for (auto &line : section.lines) {
			positionBlock.items.emplace_back();
			ScenePosition &position = positionBlock.items.back();

			// First pair is always the identifier.
			IniKeyValue &first = line.entries.front();
			position.label = first.key;

			// Followed by one or more optional attributes.
			for (size_t i = 1; i < line.entries.size(); ++i) {
				IniKeyValue &keyValue = line.entries[i];
				if (keyValue.key.equalsIgnoreCase("pos")) {
					position.position = keyValue.GetValueAsVector3();
				} else if (keyValue.key.equalsIgnoreCase("heading")) {
					position.heading = Heading::FromDegrees(keyValue.GetValueAsFloat());
				} else if (keyValue.key.equalsIgnoreCase("camera")) {
					position.cameraName = keyValue.value;
				}
			}
		}
	}

	// Read in actors.
	Common::Array<IniSection> actorSections = parser.GetSections("ACTORS");
	for (auto &section : actorSections) {
		mActors.emplace_back();
		ConditionalBlock<SceneActor> &actorBlock = mActors.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			actorBlock.conditionText = section.condition;
			actorBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Create each actor defined in the block.
		for (auto &line : section.lines) {
			actorBlock.items.emplace_back();
			SceneActor &actor = actorBlock.items.back();

			for (auto &keyValue : line.entries) {
				if (keyValue.key.equalsIgnoreCase("model")) {
					actor.model = gAssetManager->LoadAsset<Model>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("noun")) {
					actor.noun = keyValue.value;
					actor.noun.toUppercase();
				} else if (keyValue.key.equalsIgnoreCase("pos")) {
					actor.positionName = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("idle")) {
					actor.idleGas = gAssetManager->LoadAsset<GAS>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("talk")) {
					actor.talkGas = gAssetManager->LoadAsset<GAS>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("listen")) {
					actor.listenGas = gAssetManager->LoadAsset<GAS>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("initAnim")) {
					actor.initAnim = gAssetManager->LoadAsset<Animation>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("hidden")) {
					actor.hidden = true;
				} else if (keyValue.key.equalsIgnoreCase("ego")) {
					actor.ego = true;
				}
			}
		}
	}

	// Read in models.
	Common::Array<IniSection> modelSections = parser.GetSections("MODELS");
	for (auto &section : modelSections) {
		mModels.emplace_back();
		ConditionalBlock<SceneModel> &modelBlock = mModels.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			modelBlock.conditionText = section.condition;
			modelBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Create each model defined in block.
		for (auto &line : section.lines) {
			modelBlock.items.emplace_back();
			SceneModel &model = modelBlock.items.back();

			for (auto &keyValue : line.entries) {
				if (keyValue.key.equalsIgnoreCase("model")) {
					model.name = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("noun")) {
					model.noun = keyValue.value;
					model.noun.toUppercase();
				} else if (keyValue.key.equalsIgnoreCase("type")) {
					if (keyValue.value.equalsIgnoreCase("scene")) {
						model.type = SceneModel::Type::Scene;
					} else if (keyValue.value.equalsIgnoreCase("prop")) {
						model.type = SceneModel::Type::Prop;
					} else if (keyValue.value.equalsIgnoreCase("hittest")) {
						model.type = SceneModel::Type::HitTest;
					} else if (keyValue.value.equalsIgnoreCase("gasprop")) {
						model.type = SceneModel::Type::GasProp;
					}
				} else if (keyValue.key.equalsIgnoreCase("verb")) {
					model.verb = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("initanim")) {
					model.initAnim = gAssetManager->LoadAsset<Animation>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("hidden")) {
					model.hidden = true;
				} else if (keyValue.key.equalsIgnoreCase("gas")) {
					model.gas = gAssetManager->LoadAsset<GAS>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("fullColor")) {
					// In this instance, the color is specified as a 3D vector. So, parse and convert to color.
					Math::Vector3d colorVec = keyValue.GetValueAsVector3();
					model.fixedLightingColor = Color32(static_cast<int>(colorVec.x()), static_cast<int>(colorVec.y()), static_cast<int>(colorVec.z()));
				} else if (keyValue.key.equalsIgnoreCase("fullLighting")) {
					model.fixedLightingColor = Color32::White;
				} else if (keyValue.key.equalsIgnoreCase("ambientrange")) {
					// TODO: This might not be needed at all, as it seems to only be used in the software renderer in the original game?
					// model.ambient = keyValue.GetValueAsFloat();
				}
			}

			// After parsing all the data, if this is a prop, load the model.
			// For non-props, we don't load a model - the model is baked into the BSP.
			if (!model.name.empty() &&
				(model.type == SceneModel::Type::Prop ||
				 model.type == SceneModel::Type::GasProp)) {
				model.model = gAssetManager->LoadAsset<Model>(model.name, GetScope());
			}
		}
	}

	// Read in regions and triggers.
	Common::Array<IniSection> regionSections = parser.GetSections("REGIONS");
	for (auto &section : regionSections) {
		mRegions.emplace_back();
		ConditionalBlock<SceneRegionOrTrigger> &regionBlock = mRegions.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			regionBlock.conditionText = section.condition;
			regionBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Create each region.
		for (auto &line : section.lines) {
			regionBlock.items.emplace_back();
			SceneRegionOrTrigger &region = regionBlock.items.back();

			// First pair is always the identifier.
			IniKeyValue &first = line.entries.front();
			region.label = first.key;

			// Followed by one or more optional attributes.
			for (size_t i = 1; i < line.entries.size(); ++i) {
				IniKeyValue &keyValue = line.entries[i];
				if (keyValue.key.equalsIgnoreCase("rect")) {
					region.rect = keyValue.GetValueAsRect();
				}
			}
		}
	}

	Common::Array<IniSection> triggerSections = parser.GetSections("TRIGGERS");
	for (auto &section : triggerSections) {
		mTriggers.emplace_back();
		ConditionalBlock<SceneRegionOrTrigger> &triggerBlock = mTriggers.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			triggerBlock.conditionText = section.condition;
			triggerBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Create each trigger defined.
		for (auto &line : section.lines) {
			triggerBlock.items.emplace_back();
			SceneRegionOrTrigger &region = triggerBlock.items.back();

			for (auto &keyValue : line.entries) {
				if (keyValue.key.equalsIgnoreCase("noun")) {
					region.label = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("rect")) {
					region.rect = keyValue.GetValueAsRect();
				}
			}
		}
	}

	Common::Array<IniSection> ambientSections = parser.GetSections("AMBIENT");
	for (auto &section : ambientSections) {
		mSoundtracks.emplace_back();
		ConditionalBlock<Soundtrack *> &soundtrackBlock = mSoundtracks.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			soundtrackBlock.conditionText = section.condition;
			soundtrackBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Add soundtracks.
		for (auto &line : section.lines) {
			Soundtrack *soundtrack = gAssetManager->LoadAsset<Soundtrack>(line.entries[0].key, GetScope());
			if (soundtrack != nullptr) {
				soundtrackBlock.items.push_back(soundtrack);
			}
		}
	}

	Common::Array<IniSection> conversationSections = parser.GetSections("LISTENERS");
	for (auto &section : conversationSections) {
		mConversations.emplace_back();
		ConditionalBlock<SceneConversation> &conversationBlock = mConversations.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			conversationBlock.conditionText = section.condition;
			conversationBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		// Add conversation settings.
		for (auto &line : section.lines) {
			conversationBlock.items.emplace_back();
			SceneConversation &convo = conversationBlock.items.back();

			for (auto &keyValue : line.entries) {
				if (keyValue.key.equalsIgnoreCase("dialogue")) {
					convo.name = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("actor")) {
					convo.actorName = keyValue.value;
				} else if (keyValue.key.equalsIgnoreCase("talk")) {
					convo.talkGas = gAssetManager->LoadAsset<GAS>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("listen")) {
					convo.listenGas = gAssetManager->LoadAsset<GAS>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("enter")) {
					convo.enterAnim = gAssetManager->LoadAsset<Animation>(keyValue.value, GetScope());
				} else if (keyValue.key.equalsIgnoreCase("exit")) {
					convo.exitAnim = gAssetManager->LoadAsset<Animation>(keyValue.value, GetScope());
				}
			}
		}
	}

	Common::Array<IniSection> actionSections = parser.GetSections("ACTIONS");
	for (auto &section : actionSections) {
		mActions.emplace_back();
		ConditionalBlock<NVC *> &actionBlock = mActions.back();

		// Compile and save condition.
		if (!section.condition.empty()) {
			actionBlock.conditionText = section.condition;
			actionBlock.condition = gSheepManager->Compile("Int Evaluation", section.condition);
		}

		for (auto &line : section.lines) {
			NVC *nvc = gAssetManager->LoadAsset<NVC>(line.entries[0].key, GetScope());
			if (nvc != nullptr) {
				actionBlock.items.push_back(nvc);
			}
		}
	}
}

} // namespace GK3
