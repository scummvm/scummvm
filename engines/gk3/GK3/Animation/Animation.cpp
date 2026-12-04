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

#include "gk3/GK3/Animation/Animation.h"

#include "common/util.h"

#include "gk3/Engine/Audio/Audio.h"
#include "gk3/GK3/Animation/AnimationNodes.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Platform/FileSystem.h"
#include "gk3/Engine/IO/Ini/IniReader.h"
#include "gk3/Engine/Localizer.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/GK3/Animation/VertexAnimation.h"

namespace GK3 {

TYPEINFO_INIT(Animation, Asset, GENERATE_TYPE_ID) {
	TYPEINFO_VAR(Animation, VariableType::Int, mFrameCount);
	TYPEINFO_VAR(Animation, VariableType::Int, mFramesPerSecond);
}

Animation::~Animation() {
	// Be sure to delete dynamically allocated memory.
	for (auto &frameEntry : mFrames) {
		for (auto &frameAnimNode : frameEntry._value) {
			delete frameAnimNode;
		}
	}
}

void Animation::Load(AssetData &data) {
	ParseFromData(data.bytes.get(), data.length);
}

Common::Array<AnimNode *> *Animation::GetFrame(int frameNumber) {
	if (mFrames.find(frameNumber) != mFrames.end()) {
		return &mFrames[frameNumber];
	}
	return nullptr;
}

bool Animation::ContainsVertexAnimation(VertexAnimation *vertexAnim) const {
	for (VertexAnimNode *vertexAnimNode : mVertexAnimNodes) {
		if (vertexAnimNode->vertexAnimation == vertexAnim) {
			return true;
		}
	}
	return false;
}

VertexAnimNode *Animation::GetVertexAnimationOnFrameForModel(int frameNumber, const Common::String &modelName) {
	for (auto &node : mVertexAnimNodes) {
		if (node->frameNumber == frameNumber &&
			node->vertexAnimation != nullptr &&
			node->vertexAnimation->GetModelName().equalsIgnoreCase(modelName)) {
			return node;
		}
	}
	return nullptr;
}

VertexAnimNode *Animation::GetFirstVertexAnimationForModel(const Common::String &modelName) {
	int earliestFrameNumber = GetFrameCount();
	VertexAnimNode *vertexAnimNode = nullptr;
	for (auto &node : mVertexAnimNodes) {
		if (node->vertexAnimation != nullptr && node->vertexAnimation->GetModelName().equalsIgnoreCase(modelName)) {
			if (vertexAnimNode == nullptr || node->frameNumber < earliestFrameNumber) {
				earliestFrameNumber = node->frameNumber;
				vertexAnimNode = node;
			}
		}
	}
	return vertexAnimNode;
}

void Animation::ParseFromData(uint8_t *data, uint32_t dataLength) {
	IniReader parser(data, dataLength);
	IniSection section;
	while (parser.ReadNextSection(section)) {
		// Header section has only one value: number of frames.
		if (section.name.equalsIgnoreCase("HEADER")) {
			if (!section.lines.empty() && !section.lines[0].entries.empty()) {
				mFrameCount = section.lines[0].entries.front().GetValueAsInt();
			}
		}
		// Actions section contains vertex animations to start playing on certain frames.
		else if (section.name.equalsIgnoreCase("ACTIONS")) {
			// First line is number of action entries...but we can just determine that from the number of lines!
			// Read in 2+ lines as actions.
			for (size_t i = 1; i < section.lines.size(); ++i) {
				IniLine &line = section.lines[i];

				// Each line has up to 10 (!!!) fields. Most are optional, but they must be in a certain order.

				if (line.entries.size() < 2) {
					LOG_WARNING("In animation %s, ACTIONS line %u has too few entries.", mName.c_str(), static_cast<unsigned int>(i));
					continue;
				}

				// Frame number must be specified.
				// <frame_num>, <act_name>, <x1>, <y1>, <z1>, <angle1>, <x2>, <y2>, <z2>, <angle2>
				// <frame_num>, <act_name>, ABSOLUTE
				int frameNumber = line.entries[0].GetValueAsInt();

				// Vertex animation must be specified.
				VertexAnimation *vertexAnim = gAssetManager->LoadAsset<VertexAnimation>(line.entries[1].key, GetScope());
				if (vertexAnim == nullptr) {
					// The original game asset MONCS3OPNWINDO.ANM has a typo: it references the nonexistent vertex animation
					// "cs3_wndwfrm_opn01_MonCs3OpnWindo", while the game data only contains "cs3_wndwfrm_opn01_MonCs3OpnWind".
					// The original engine ignored the broken entry. We correct this one known case in code instead of shipping a modified asset.
					if (GetNameNoExtension().equalsIgnoreCase("MonCs3OpnWindo") &&
						line.entries[1].key.equalsIgnoreCase("cs3_wndwfrm_opn01_MonCs3OpnWindo")) {
						vertexAnim = gAssetManager->LoadAsset<VertexAnimation>("cs3_wndwfrm_opn01_MonCs3OpnWind", GetScope());
					}
				}
				if (vertexAnim == nullptr) {
					LOG_WARNING("Failed to load vertex animation %s!", line.entries[1].key.c_str());
					continue;
				}

				// Create and push back the animation node. Remaining fields are optional.
				VertexAnimNode *node = new VertexAnimNode();
				node->frameNumber = frameNumber;
				node->vertexAnimation = vertexAnim;

				// HACK: If this is a facing direction helper (DOR), make sure it animated *before* other objects.
				// HACK: Some logic in GKActor for calculating facing direction only works if the DOR gets sampled first.
				bool isDor = vertexAnim->GetName().hasPrefixIgnoreCase("DOR_");
				if (isDor) {
					mFrames[frameNumber].insert(mFrames[frameNumber].begin(), node);
					mVertexAnimNodes.insert(mVertexAnimNodes.begin(), node);
				} else {
					mFrames[frameNumber].push_back(node);
					mVertexAnimNodes.push_back(node);
				}

				/*
				// A very select few animations use the ABSOLUTE keyword here, which I guessed was a shorthand for "0, 0, 0, 0, 0, 0, 0, 0" which is frequently used for absolute anims.
				// BUT NO! This code screws up some animations where it's used (such as Grace in the hotel room during Day 1, 6PM).
				// I have no idea what it does, but so far it seems like it isn't needed.
				if(line.entries.size() > 2 && line.entries[2].value.equalsIgnoreCase("ABSOLUTE"))
				{
					node->absolute = true;
					continue;
				}
				*/

				// See if there are enough args for the (x1, y1, z1) and (angle1) values.
				if (line.entries.size() < 6) {
					continue;
				}

				// If an animation defines more entries, it means it is an absolute animation.
				node->absolute = true;

				// (x1, y1, z1) and (angle1) represent an offset/heading used to calculate position to play absolute anim.
				// The offset in the asset goes "actor to model" but we need it to be "model to actor" later. So, that's why we negate them!
				// Note z/y are flipped due to Maya->Game conversion.
				node->absoluteModelToActorOffset.x() = -line.entries[2].GetValueAsFloat();
				node->absoluteModelToActorOffset.z() = -line.entries[3].GetValueAsFloat();
				node->absoluteModelToActorOffset.y() = -line.entries[4].GetValueAsFloat();
				node->absoluteModelToActorHeading = line.entries[5].GetValueAsFloat();

				// Enough args for the final set of arguments?
				if (line.entries.size() < 10) {
					continue;
				}

				// Next are (x2, z2, y2) and (angle2). These represent an offset/heading ALSO used to calculate position to play absolute anims.
				// The previous vector is rotated by this heading and then added to this offset to get final position - crazy stuff!
				// Note z/y are flipped due to Maya->Game conversion.
				node->absoluteWorldToModelOffset.x() = line.entries[6].GetValueAsFloat();
				node->absoluteWorldToModelOffset.z() = line.entries[7].GetValueAsFloat();
				node->absoluteWorldToModelOffset.y() = line.entries[8].GetValueAsFloat();
				node->absoluteWorldToModelHeading = line.entries[9].GetValueAsFloat();
			}
		}
		// "STextures" changes textures on a scene (BSP) model.
		else if (section.name.equalsIgnoreCase("STEXTURES")) {
			// First line is number of entries...but we can just determine that from the number of lines!
			for (size_t i = 1; i < section.lines.size(); ++i) {
				IniLine &line = section.lines[i];

				if (line.entries.size() < 4) {
					LOG_WARNING("In animation %s, STEXTURES line %u has too few entries.", mName.c_str(), static_cast<unsigned int>(i));
					continue;
				}

				// <frame_num>, <scn_name>, <scn_model_name>, <texture_name>
				int frameNumber = line.entries[0].GetValueAsInt();

				// Read the scene name.
				Common::String sceneName = line.entries[1].key;

				// Read the scene model name.
				Common::String sceneModelName = line.entries[2].key;

				// Read the texture name.
				Common::String textureName = line.entries[3].key;

				// Create and add the anim node.
				SceneTextureAnimNode *node = new SceneTextureAnimNode();
				node->frameNumber = frameNumber;
				node->sceneName = sceneName;
				node->sceneModelName = sceneModelName;
				node->textureName = textureName;
				mFrames[frameNumber].push_back(node);
			}
		}
		// "SVisibility" changes the visibility of a scene (BSP) model.
		else if (section.name.equalsIgnoreCase("SVISIBILITY")) {
			// First line is number of entries...but we can just determine that from the number of lines!
			// Read in 2+ lines as actions.
			for (size_t i = 1; i < section.lines.size(); i++) {
				IniLine &line = section.lines[i];

				if (line.entries.size() < 4) {
					LOG_WARNING("In animation %s, SVISIBILITY line %u has too few entries.", mName.c_str(), static_cast<unsigned int>(i));
					continue;
				}

				// <frame_num>, <scn_name>, <scn_model_name>, <on/off>
				int frameNumber = line.entries[0].GetValueAsInt();

				// Read the scene name.
				Common::String sceneName = line.entries[1].key;

				// Read the scene model name.
				Common::String sceneModelName = line.entries[2].key;

				// Read the on/off value.
				bool visible = line.entries[3].GetValueAsBool();

				// Create and add the anim node.
				SceneModelVisibilityAnimNode *node = new SceneModelVisibilityAnimNode();
				node->sceneName = sceneName;
				node->sceneModelName = sceneModelName;
				node->visible = visible;
				mFrames[frameNumber].push_back(node);
			}
		}
		// "MTextures" changes textures on a model or actor.
		else if (section.name.equalsIgnoreCase("MTEXTURES")) {
			// First line is number of entries...but we can just determine that from the number of lines!
			// Read in 2+ lines as actions.
			for (size_t i = 1; i < section.lines.size(); i++) {
				IniLine &line = section.lines[i];

				if (line.entries.size() < 5) {
					LOG_WARNING("In animation %s, MTEXTURES line %u has too few entries.", mName.c_str(), static_cast<unsigned int>(i));
					continue;
				}

				// <frame_num>, <model_name>, <mesh_index>, <group_index>, <texture_name>
				int frameNumber = line.entries[0].GetValueAsInt();

				// Read the model name.
				Common::String modelName = line.entries[1].key;

				// Read the model mesh index.
				int meshIndex = line.entries[2].GetValueAsInt();

				// Read the model mesh group index.
				int submeshIndex = line.entries[3].GetValueAsInt();

				// Read the texture name.
				Common::String textureName = line.entries[4].key;

				// Create and add node.
				ModelTextureAnimNode *node = new ModelTextureAnimNode();
				node->modelName = modelName;
				node->meshIndex = static_cast<unsigned char>(meshIndex);
				node->submeshIndex = static_cast<unsigned char>(submeshIndex);
				node->textureName = textureName;
				mFrames[frameNumber].push_back(node);
			}
		}
		// "MVisibility" changes visibility on a model or actor.
		else if (section.name.equalsIgnoreCase("MVISIBILITY")) {
			// First line is number of entries...but we can just determine that from the number of lines!
			// Read in 2+ lines as actions.
			for (size_t i = 1; i < section.lines.size(); ++i) {
				IniLine &line = section.lines[i];

				// Two possible formats:
				// <frame_num>, <model_name>, <on/off>
				// <frame_num>, <model_name>, <mesh_index>, <submesh_index>, <on/off>
				if (line.entries.size() != 3 && line.entries.size() < 5) {
					LOG_WARNING("In animation %s, MVISIBILITY line %u has the wrong number of entries.", mName.c_str(), static_cast<unsigned int>(i));
					continue;
				}
				int frameNumber = line.entries[0].GetValueAsInt();

				// Read the model name.
				Common::String modelName = line.entries[1].key;

				// Create and add node.
				ModelVisibilityAnimNode *node = new ModelVisibilityAnimNode();
				node->modelName = modelName;
				mFrames[frameNumber].push_back(node);

				// Read specific mesh/submesh visibility version vs. whole model version.
				if (line.entries.size() >= 5) {
					node->meshIndex = static_cast<signed char>(line.entries[2].GetValueAsInt());
					node->submeshIndex = static_cast<signed char>(line.entries[3].GetValueAsInt());
					node->visible = line.entries[4].GetValueAsBool();
				} else {
					node->visible = line.entries[2].GetValueAsBool();
				}
			}
		}
		// Triggers sounds to play on certain frames at certain locations.
		else if (section.name.equalsIgnoreCase("SOUNDS")) {
			// First line is number of entries...but we can just determine that from the number of lines!
			// Read in lines 2+ as sounds.
			for (size_t i = 1; i < section.lines.size(); i++) {
				IniLine &line = section.lines[i];

				// Possible versions of these lines:
				// <frame_num>, <sound_name>, <volume> (2D sound)
				// <frame_num>, <sound_name>, <volume>, <model_name> (3D sound attached to model)
				// <frame_num>, <sound_name>, <volume>, <model_name>, <min_dist>, <max_dist> (3D sound attached to model w/ min/max distances)
				// <frame_num>, <sound_name>, <volume>, <x>, <y>, <z> (3D sound at position)
				// <frame_num>, <sound_name>, <volume>, <x>, <y>, <z>, <min_dist>, <max_dist> (3D sound at position w/ min/max distances)
				if (line.entries.size() < 3) {
					LOG_WARNING("In animation %s, SOUNDS line %u has too few entries.", mName.c_str(), static_cast<unsigned int>(i));
					continue;
				}

				// Read frame number.
				int frameNumber = line.entries[0].GetValueAsInt();

				// Read the sound name.
				Common::String soundName = line.entries[1].key;

				// Read the volume.
				int volume = line.entries[2].GetValueAsInt();

				// Create node.
				SoundAnimNode *node = new SoundAnimNode();
				node->frameNumber = frameNumber;
				node->audio = gAssetManager->LoadAsset<Audio>(soundName, GetScope());
				node->volume = volume;

				// Remaining arguments are optional.
				if (line.entries.size() >= 4) {
					// If any optional arguments are present, this is a 3D sound.
					node->is3d = true;

					// HACK: the next argument might be a model name OR a sound position (x, y, z).
					// To determine, let's just see if the first char is a digit.
					// Probably a better way to do this is add IniParser logic to check entry type (int, float, string, etc).
					// Also, a position requires at least 6 arguments total.
					bool usesPosition = Common::isDigit(line.entries[3].value.c_str()[0]) && line.entries.size() >= 6;
					size_t distIndex = 0;
					if (!usesPosition) {
						node->modelName = line.entries[3].key;
						distIndex = 4;
					} else {
						float x = line.entries[3].GetValueAsFloat();
						float y = line.entries[4].GetValueAsFloat();
						float z = line.entries[5].GetValueAsFloat();
						node->position = Math::Vector3d(x, y, z);
						distIndex = 6;
					}

					// Read in min/max distance for sound, if entries are present.
					if (distIndex < line.entries.size()) {
						node->minDistance = line.entries[distIndex].GetValueAsFloat();
					}
					if (distIndex + 1 < line.entries.size()) {
						node->maxDistance = line.entries[distIndex + 1].GetValueAsFloat();
					}
				}

				// Put node in frames map.
				mFrames[frameNumber].push_back(node);
			}
		}
		// Allows specifying of additional options that affect the entire animation.
		else if (section.name.equalsIgnoreCase("OPTIONS")) {
			// First line is number of entries...but we can just determine that from the number of lines!
			for (size_t i = 1; i < section.lines.size(); i++) {
				IniLine &line = section.lines[i];

				// <frame_num>, <option>, <value>

				if (line.entries.size() < 2) {
					LOG_WARNING("In animation %s, OPTIONS line %u has too few entries.", mName.c_str(), static_cast<unsigned int>(i));
					continue;
				}

				// Read frame number.
				// int frameNumber = line.entries[0].GetValueAsInt();

				// Read in the option.
				Common::String option = line.entries[1].key;
				if (option.equalsIgnoreCase("SIMPLE")) {
					// int simpleValue = entry->GetValueAsInt();
				} else if (option.equalsIgnoreCase("NOINTERPOLATE")) {

				}
				// Allows us to dictate the rate at which the animation proceeds.
				else if (option.equalsIgnoreCase("FRAMERATE")) {
					// In theory, the engine supports the ability to CHANGE an animations frame rate DURING the animation!
					// From my modern game dev perspective, that seems like a complicated and unnecessary thing to support.
					// Also, in practice, GK3 only has one animation that does that, and I can't find any indication it's actually used in the final game.
					// So...let's just assume that a FRAMERATE option applies to the entire animation uniformly.
					if (line.entries.size() < 3) {
						LOG_WARNING("In animation %s, FRAMERATE option has no value.", mName.c_str());
						continue;
					}
					mFramesPerSecond = line.entries[2].GetValueAsInt();
				} else {
					LOG_WARNING("In animation %s, unexpected option: %s.", mName.c_str(), option.c_str());
				}
			}
		}
		// Contains some options specifically for GK3. I imagine this engine
		// was initially meant to be reused on future projects, so they tried
		// to isolate extremely specific to GK3 stuff here?
		else if (section.name.equalsIgnoreCase("GK3")) {
			for (size_t i = 1; i < section.lines.size(); i++) {
				IniLine &line = section.lines[i];

				if (line.entries.size() < 2) {
					LOG_WARNING("In animation %s, GK3 line %u has too few entries.", mName.c_str(), static_cast<unsigned int>(i));
					continue;
				}

				// Read frame number.
				int frameNumber = line.entries[0].GetValueAsInt();

				// Read in the option.
				Common::String keyword = line.entries[1].key;
				if (keyword.equalsIgnoreCase("FOOTSTEP")) {
					// [FRAME] FOOTSTEP [NOUN]
					if (line.entries.size() >= 3) {
						Common::String actorNoun = line.entries[2].key;

						// Create and add node.
						FootstepAnimNode *node = new FootstepAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("FOOTSCUFF")) {
					// [FRAME] FOOTSCUFF [NOUN]
					if (line.entries.size() >= 3) {
						Common::String actorNoun = line.entries[2].key;

						// Create and add node.
						FootscuffAnimNode *node = new FootscuffAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("STOPSOUNDTRACK")) {
					// [FRAME] STOPSOUNDTRACK [STK_NAME]
					if (line.entries.size() >= 3) {
						Common::String soundtrackName = line.entries[2].key;

						// Create and add node.
						StopSoundtrackAnimNode *node = new StopSoundtrackAnimNode();
						node->frameNumber = frameNumber;
						node->soundtrackName = soundtrackName;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("PLAYSOUNDTRACK")) {
					// [FRAME] PLAYSOUNDTRACK [STK_NAME]
					if (line.entries.size() >= 3) {
						// Create and add node.
						PlaySoundtrackAnimNode *node = new PlaySoundtrackAnimNode();
						node->frameNumber = frameNumber;
						node->soundtrackName = line.entries[2].key;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("PLAYSOUNDTRACKTBS")) {
					// [FRAME] PLAYSOUNDTRACKTBS [STK_NAME]
					if (line.entries.size() >= 3) {
						// Create and add node.
						PlaySoundtrackAnimNode *node = new PlaySoundtrackAnimNode();
						node->frameNumber = frameNumber;
						node->soundtrackName = line.entries[2].key;
						node->nonLooping = true;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("STOPALLSOUNDTRACKS")) {
					// Create and add node.
					StopSoundtrackAnimNode *node = new StopSoundtrackAnimNode();
					node->frameNumber = frameNumber;
					mFrames[frameNumber].push_back(node);
				} else if (keyword.equalsIgnoreCase("CAMERA")) {
					// [FRAME] CAMERA [CAM_NAME] (GLIDE)
					if (line.entries.size() >= 3) {
						// Create and add node.
						CameraAnimNode *node = new CameraAnimNode();
						node->frameNumber = frameNumber;
						node->cameraPositionName = line.entries[2].key;

						// If there is any additional GLIDE keyword, it means the camera should glide.
						for (size_t j = 3; j < line.entries.size(); ++j) {
							if (line.entries[j].key.equalsIgnoreCase("GLIDE")) {
								node->glide = true;
								break;
							}
						}

						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("LIPSYNCH")) {
					// [FRAME] LIPSYNCH [NOUN] [TEXTURE]
					if (line.entries.size() >= 4) {
						Common::String actorNoun = line.entries[2].key;
						Common::String mouthTexName = line.entries[3].key;

						// Create and add node.
						LipSyncAnimNode *node = new LipSyncAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;
						node->mouthTextureName = mouthTexName;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("FACETEX")) {
					// [FRAME] FACETEX [NOUN] [TEXTURE] [FACE_ELEMENT]
					if (line.entries.size() >= 5) {
						// Read the actor name.
						Common::String actorNoun = line.entries[2].key;

						// Read texture name.
						// This sometimes has a forward slash in it, which
						// indicates "tex"/"alpha_tex".
						Common::String textureName = line.entries[3].key;

						// A value indicating what part of the face is changed. Always H, E, M.
						// M = mouth
						// E = eye
						// H = head/forehead
						Common::String facePart = line.entries[4].key;
						facePart.toLowercase();
						FaceElement faceElement = FaceElement::Mouth;
						switch (facePart.c_str()[0]) {
						case 'm':
							faceElement = FaceElement::Mouth;
							break;
						case 'e':
							faceElement = FaceElement::Eyelids;
							break;
						case 'h':
							faceElement = FaceElement::Forehead;
							break;
						case 'l':
							faceElement = FaceElement::LeftEye;
							break;
						case 'r':
							faceElement = FaceElement::RightEye;
							break;
						}

						// Create and add node.
						FaceTexAnimNode *node = new FaceTexAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;
						node->textureName = textureName;
						node->faceElement = faceElement;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("UNFACETEX")) {
					// [FRAME] UNFACETEX [NOUN] [FACE_ELEMENT]
					if (line.entries.size() >= 4) {
						// Read the actor name.
						Common::String actorNoun = line.entries[2].key;

						// A value indicating what part of the face is changed. Always H, E, M.
						// M = mouth
						// E = eye
						// H = head/forehead
						Common::String facePart = line.entries[3].key;
						facePart.toLowercase();
						FaceElement faceElement = FaceElement::Mouth;
						switch (facePart.c_str()[0]) {
						case 'm':
							faceElement = FaceElement::Mouth;
							break;
						case 'e':
							faceElement = FaceElement::Eyelids;
							break;
						case 'h':
							faceElement = FaceElement::Forehead;
							break;
						}

						// Create and add node.
						UnFaceTexAnimNode *node = new UnFaceTexAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;
						node->faceElement = faceElement;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("GLANCE")) {
					// [FRAME] GLANCE [NOUN] [X] [Y] [Z]
					if (line.entries.size() >= 6) {
						// Read the actor name.
						Common::String actorNoun = line.entries[2].key;

						// X/Y/Z position.
						float x = line.entries[3].GetValueAsFloat();
						float y = line.entries[4].GetValueAsFloat();
						float z = line.entries[5].GetValueAsFloat();

						// Create and add node.
						GlanceAnimNode *node = new GlanceAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;
						node->position = Math::Vector3d(x, y, z);
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("MOOD")) {
					// [FRAME] MOOD [NOUN] [MOOD]
					if (line.entries.size() >= 4) {
						// Read the actor name.
						Common::String actorNoun = line.entries[2].key;

						// Read the mood name.
						Common::String moodName = line.entries[3].key;

						// Create and add node.
						MoodAnimNode *node = new MoodAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;
						node->moodName = moodName;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("EXPRESSION")) {
					// [FRAME] EXPRESSION [NOUN] [EXPRESSION]
					if (line.entries.size() >= 4) {
						// Read the actor name.
						Common::String actorNoun = line.entries[2].key;

						// Read the expression name.
						Common::String expressionName = line.entries[3].key;

						// Create and add node.
						ExpressionAnimNode *node = new ExpressionAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;
						node->expressionName = expressionName;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("SPEAKER")) {
					// [FRAME] SPEAKER [NOUN]
					if (line.entries.size() >= 3) {
						// Read actor name.
						Common::String actorNoun = line.entries[2].key;

						// Create and add node.
						SpeakerAnimNode *node = new SpeakerAnimNode();
						node->frameNumber = frameNumber;
						node->actorNoun = actorNoun;

						// When CAPTION and SPEAKER nodes exist on the same frame, it's important the SPEAKER nodes are processed first.
						// To help with that, we'll always put SPEAKER nodes at the beginning of the node list.
						mFrames[frameNumber].insert(mFrames[frameNumber].begin(), node);
					}
				} else if (keyword.equalsIgnoreCase("CAPTION")) {
					// [FRAME] CAPTION [CAPTION]
					if (line.entries.size() >= 3) {
						// Read caption.
						// Unfortunately, the caption *may* contain commas, which interfers with the INI parser. Need to loop to populate.
						Common::String caption = line.entries[2].key;
						for (size_t j = 3; j < line.entries.size(); ++j) {
							caption += ", ";
							caption += line.entries[j].key;
						}

						// Create and add node.
						CaptionAnimNode *node = new CaptionAnimNode();
						node->frameNumber = frameNumber;
						node->caption = caption;
						mFrames[frameNumber].push_back(node);
					}
				} else if (keyword.equalsIgnoreCase("SPEAKERCAPTION")) {
					// [FRAME] SPEAKERCAPTION [END_FRAME] [NOUN] [CAPTION]
					// NOTE: The caption can be missing entirely (e.g. Italian 207AEND.YAK and INTRO.YAK), in which case there's nothing to show.
					if (line.entries.size() >= 5) {
						// Read end frame.
						int endFrame = line.entries[2].GetValueAsInt();

						// Read actor who is doing the caption.
						Common::String actorNoun = line.entries[3].key;

						// Read caption.
						// Unfortunately, the caption *may* contain commas, which interfers with the INI parser. Need to loop to populate.
						Common::String caption = line.entries[4].key;
						for (size_t j = 5; j < line.entries.size(); ++j) {
							caption += ", ";
							caption += line.entries[j].key;
						}

						SpeakerCaptionAnimNode *node = new SpeakerCaptionAnimNode();
						node->frameNumber = frameNumber;
						node->endFrameNumber = endFrame;
						node->speaker = actorNoun;
						node->caption = caption;
						mFrames[frameNumber].push_back(node);
					}
				}
				// In at least one case, (E091MO44411.YAK in Polish), there's an errant word appended (DIALOGUECUEEmpty.)
				// To make that work correctly, we should use "StartsWithIgnoreCase".
				else if (keyword.hasPrefixIgnoreCase("DIALOGUECUE")) {
					// No options for this one.

					// Create and add node.
					DialogueCueAnimNode *node = new DialogueCueAnimNode();
					node->frameNumber = frameNumber;
					mFrames[frameNumber].push_back(node);
				} else if (keyword.equalsIgnoreCase("DIALOGUE")) {
					// [FRAME] DIALOGUE [YAK_NAME]
					if (line.entries.size() >= 3) {
						// Create and add node.
						DialogueAnimNode *node = new DialogueAnimNode();
						node->frameNumber = frameNumber;
						mFrames[frameNumber].push_back(node);

						// The YAK name is *almost* always prefixed with the language code (E). *Almost* always.
						// We want to store the name *without* the language code, so detect and remove it if it's there.
						// NOTE: In the french version YAK name is prefixed with f (in lowercase)
						// NOTE: Localized files sometimes kept the English prefix (e.g. Italian ICOLLIDE.MOM references "e1EK6L3WHI2").
						// License plate plus sequence number is always 10 characters, so an 11 character name starting with E is prefixed too.
						const Common::String &yakName = line.entries[2].key;
						char yakPrefix = static_cast<char>(toupper(yakName.c_str()[0]));
						if (yakPrefix == Localizer::GetLocalePrefix()[0] || (yakPrefix == 'E' && yakName.size() == 11)) {
							node->licensePlate = yakName.substr(1);
						} else {
							node->licensePlate = yakName;
						}
					}
				} else {
					LOG_ERROR("In animation %s, unexpected GK3 animation keyword: %s.", mName.c_str(), keyword.c_str());
				}
			}
		} else if (section.name.equalsIgnoreCase("SETTINGS")) {
			// All MOM animations have a "SETTINGS" section, but no keys present in the section.
			// Just putting this here to silence the unexpected header warning.
		} else {
			LOG_ERROR("In animation %s, unexpected animation header: %s.", mName.c_str(), section.name.c_str());
		}
	}

	// On rare occasions, there are data entry errors - such as a node specifying a frame number that's out of bounds.
	// To fix this, first find nodes with out of bounds frame number.
	// We need to do this in two loops, since we can't modify a map while iterating it.
	Common::Array<AnimNode *> problemNodes;
	for (auto &entry : mFrames) {
		for (auto &animNode : entry._value) {
			if (animNode->frameNumber >= mFrameCount) {
				problemNodes.push_back(animNode);
			}
		}
	}

	// For each out of bounds node, clamp the frame number within range and re-insert in the frames map.
	for (AnimNode *node : problemNodes) {
		// We need to remove the node from its previous spot, to avoid double-deleting it when the Animation is destroyed.
		auto &nodesOnFrame = mFrames[node->frameNumber];
		auto it = Common::find(nodesOnFrame.begin(), nodesOnFrame.end(), node);
		if (it != nodesOnFrame.end()) {
			nodesOnFrame.erase(it);
		}

		// Clamp frame number, insert it in frames list.
		node->frameNumber = MIN(mFrameCount - 1, MAX(node->frameNumber, 0));
		mFrames[node->frameNumber].push_back(node);
	}
}

} // namespace GK3
