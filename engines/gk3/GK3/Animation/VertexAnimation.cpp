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

#include "gk3/GK3/Animation/VertexAnimation.h"

#include "common/array.h"
#include "common/hashmap.h"
#include "common/memstream.h"

#include "gk3/Engine/IO/StreamUtil.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Math/MatrixUtil.h"

// #define DEBUG_OUTPUT

namespace GK3 {

VertexAnimationPose *VertexAnimationPose::GetForFrame(int frame) {
	VertexAnimationPose *pose = this;
	while (pose != nullptr) {
		// We found an exact frame match - done!
		if (pose->frameNumber == frame) {
			break;
		}

		// If there's no next pose, use this one.
		// Also if no pose exists for the exact frame, the rule is to use the closest previous pose instead.
		if (pose->next == nullptr || pose->next->frameNumber > frame) {
			break;
		}

		// This pose is no good - move to next one.
		pose = pose->next;
	}
	return pose;
}

void VertexAnimationPose::GetForTime(float time, int framesPerSecond, VertexAnimationPose *&outCurrent, VertexAnimationPose *&outNext, float &outT) {
	// Set out vars to defaults.
	outCurrent = this;
	outNext = nullptr;
	outT = 0.0f;

	// NOTE: we're assuming the time passed in is "local" - within the duration of the full animation.
	// Calculate how many seconds should be used for a single frame.
	float secondsPerFrame = 1.0f / framesPerSecond;

	// Determine between which two transform poses the desired local time is located.
	// E.g. if local time is 50% between frames 5 and 6, we want to interpolate 50% between the poses for those frames.
	float currentPoseTime = 0.0f;
	float nextPoseTime = 0.0f;
	while (outCurrent != nullptr && outCurrent->next != nullptr) {
		currentPoseTime = secondsPerFrame * outCurrent->frameNumber;
		nextPoseTime = secondsPerFrame * outCurrent->next->frameNumber;
		if (nextPoseTime > time) {
			break;
		}

		// Move on to next one.
		outCurrent = outCurrent->next;
	}

	// Make sure we found a valid current pose.
	if (outCurrent != nullptr) {
		// GK3 does a somewhat wasteful thing: poses are expected to be defined for all frames. If NOT, use the closes previous frame.
		// SO: if the next pose IS NOT for the next frame, we just use the current pose with no interpolation.
		outNext = outCurrent->next;
		if (outNext == nullptr || outNext->frameNumber != (outCurrent->frameNumber + 1)) {
			outNext = nullptr;
			return;
		}

		// Calculate a "t" value for interpolating between the two poses.
		if (!MathUtil::IsZero(nextPoseTime - currentPoseTime)) {
			outT = (time - currentPoseTime) / (nextPoseTime - currentPoseTime);
		}
		outT = CLIP(outT, 0.0f, 1.0f);
	}
}

TYPEINFO_INIT(VertexAnimation, Asset, GENERATE_TYPE_ID) {
	TYPEINFO_VAR(VertexAnimation, VariableType::Int, mFrameCount);
	TYPEINFO_VAR(VertexAnimation, VariableType::String, mModelName);
}

namespace {
void DeletePoseChain(VertexAnimationPose *pose) {
	while (pose != nullptr) {
		VertexAnimationPose *temp = pose;
		pose = pose->next;
		delete temp;
	}
}
} // namespace

VertexAnimation::~VertexAnimation() {
	FreePoses();
}

void VertexAnimation::FreePoses() {
	for (auto &outerEntry : mVertexPoses) {
		for (auto &innerEntry : outerEntry._value) {
			DeletePoseChain(innerEntry._value);
		}
	}
	mVertexPoses.clear();

	for (auto &pose : mTransformPoses) {
		DeletePoseChain(pose);
	}
	mTransformPoses.clear();

	for (auto &pose : mAABBPoses) {
		DeletePoseChain(pose);
	}
	mAABBPoses.clear();
}

void VertexAnimation::Load(AssetData &data) {
	// A corrupt file must not leave behind a partial animation.
	if (!ParseFromData(data.bytes.get(), data.length)) {
		FreePoses();
		mFrameCount = 0;
		mModelName.clear();
	}
}

VertexAnimationTransformPose VertexAnimation::SampleTransformPose(int frame, int meshIndex) {
	// Make sure we're in bounds.
	if (meshIndex >= 0 && static_cast<size_t>(meshIndex) < mTransformPoses.size() && mTransformPoses[meshIndex] != nullptr) {
		// Retrieve pose corresponding to the desired frame.
		VertexAnimationPose *pose = mTransformPoses[meshIndex]->GetForFrame(frame);
		if (pose != nullptr) {
			return *static_cast<VertexAnimationTransformPose *>(pose);
		}
	}

	// Error case: just return something invalid.
	VertexAnimationTransformPose invalidPose{};
	invalidPose.frameNumber = -1;
	return invalidPose;
}

VertexAnimationTransformPose VertexAnimation::SampleTransformPose(float time, int framesPerSecond, int meshIndex) {
	// Make sure we're in bounds.
	if (meshIndex >= 0 && static_cast<size_t>(meshIndex) < mTransformPoses.size() && mTransformPoses[meshIndex] != nullptr) {
		// Caller may pass in a global time that extends beyond the local time of this particular animation.
		// Desire here is for the animation to "loop", so we calculate how many seconds in we are.
		float duration = GetDuration(framesPerSecond);
		float localTime = time;
		if (localTime > duration) {
			localTime = fmodf(time, duration);
		}

		// Retrieve current/next poses based on the desired time.
		VertexAnimationPose *current;
		VertexAnimationPose *next;
		float t;
		mTransformPoses[meshIndex]->GetForTime(localTime, framesPerSecond, current, next, t);

		// We at least need a valid current pose.
		if (current != nullptr) {
			// If no next pose, we can just use the current pose directly.
			if (next == nullptr) {
				return *static_cast<VertexAnimationTransformPose *>(current);
			}

			// Finally, create a pose with lerp/slerp that is interpolated between the two poses.
			VertexAnimationTransformPose pose;
			pose.meshToLocalMatrix = MatrixUtil::Lerp(static_cast<VertexAnimationTransformPose *>(current)->meshToLocalMatrix,
													  static_cast<VertexAnimationTransformPose *>(next)->meshToLocalMatrix, t);
			return pose;
		}
	}

	// Error case: just return something invalid.
	VertexAnimationTransformPose invalidPose{};
	invalidPose.frameNumber = -1;
	return invalidPose;
}

VertexAnimationAABBPose VertexAnimation::SampleAABBPose(int frame, int meshIndex) {
	// Make sure we're in bounds.
	if (meshIndex >= 0 && static_cast<size_t>(meshIndex) < mAABBPoses.size() && mAABBPoses[meshIndex] != nullptr) {
		// Retrieve pose corresponding to the desired frame.
		VertexAnimationPose *pose = mAABBPoses[meshIndex]->GetForFrame(frame);
		if (pose != nullptr) {
			return *static_cast<VertexAnimationAABBPose *>(pose);
		}
	}

	// Error case: just return something invalid.
	VertexAnimationAABBPose invalidPose;
	invalidPose.frameNumber = -1;
	return invalidPose;
}

VertexAnimationAABBPose VertexAnimation::SampleAABBPose(float time, int framesPerSecond, int meshIndex) {
	// Make sure we're in bounds.
	if (meshIndex >= 0 && static_cast<size_t>(meshIndex) < mAABBPoses.size() && mAABBPoses[meshIndex] != nullptr) {
		// Caller may pass in a global time that extends beyond the local time of this particular animation.
		// Desire here is for the animation to "loop", so we calculate how many seconds in we are.
		float duration = GetDuration(framesPerSecond);
		float localTime = time;
		if (localTime > duration) {
			localTime = fmodf(time, duration);
		}

		// Retrieve current/next poses based on the desired time.
		VertexAnimationPose *current;
		VertexAnimationPose *next;
		float t;
		mAABBPoses[meshIndex]->GetForTime(localTime, framesPerSecond, current, next, t);

		// We at least need a valid current pose.
		if (current != nullptr) {
			return *static_cast<VertexAnimationAABBPose *>(current);

			/*
			// If no next pose, we can just use the current pose directly.
			if(next == nullptr)
			{
				return *static_cast<VertexAnimationAABBPose*>(current);
			}

			// Finally, create a pose with lerp/slerp that is interpolated between the two poses.
			VertexAnimationAABBPose pose;
			pose.meshToLocalMatrix = MatrixUtil::Lerp(static_cast<VertexAnimationTransformPose*>(current)->meshToLocalMatrix,
												   static_cast<VertexAnimationTransformPose*>(next)->meshToLocalMatrix, t);
			return pose;
			*/
		}
	}

	// Error case: just return something invalid.
	VertexAnimationAABBPose invalidPose;
	invalidPose.frameNumber = -1;
	return invalidPose;
}

VertexAnimationVertexPose VertexAnimation::SampleVertexPose(int frame, int meshIndex, int submeshIndex) {
	// Find the first vertex pose defined for this mesh/submesh.
	VertexAnimationVertexPose *firstVertexPose = nullptr;
	auto it = mVertexPoses.find(meshIndex);
	if (it != mVertexPoses.end()) {
		auto it2 = it->_value.find(submeshIndex);
		if (it2 != it->_value.end()) {
			firstVertexPose = it2->_value;
		}
	}

	// Make sure we found a valid pose.
	if (firstVertexPose != nullptr) {
		VertexAnimationPose *pose = firstVertexPose->GetForFrame(frame);
		if (pose != nullptr) {
			return *static_cast<VertexAnimationVertexPose *>(pose);
		}
	}

	// Error case: return something invalid.
	VertexAnimationVertexPose invalidPose;
	invalidPose.frameNumber = -1;
	return invalidPose;
}

VertexAnimationVertexPose VertexAnimation::SampleVertexPose(float time, int framesPerSecond, int meshIndex, int submeshIndex) {
	// Find the first vertex pose defined for this mesh/submesh.
	VertexAnimationVertexPose *firstVertexPose = nullptr;
	auto it = mVertexPoses.find(meshIndex);
	if (it != mVertexPoses.end()) {
		auto it2 = it->_value.find(submeshIndex);
		if (it2 != it->_value.end()) {
			firstVertexPose = it2->_value;
		}
	}

	// Make sure we found a pose.
	if (firstVertexPose != nullptr) {
		// Caller may pass in a global time that extends beyond the local time of this particular animation.
		// Desire here is for the animation to "loop", so we calculate how many seconds in we are.
		float duration = GetDuration(framesPerSecond);
		float localTime = time;
		if (localTime > duration) {
			localTime = fmodf(time, duration);
		}

		// Retrieve current/next poses based on the desired time.
		VertexAnimationPose *current;
		VertexAnimationPose *next;
		float t;
		firstVertexPose->GetForTime(localTime, framesPerSecond, current, next, t);

		// We at least need a valid current pose.
		if (current != nullptr) {
			// If no next pose, we can just use the current pose directly.
			if (next == nullptr) {
				return *static_cast<VertexAnimationVertexPose *>(current);
			}

			// Poses with different vertex counts can't be interpolated.
			VertexAnimationVertexPose *currentVertPose = static_cast<VertexAnimationVertexPose *>(current);
			VertexAnimationVertexPose *nextVertPose = static_cast<VertexAnimationVertexPose *>(next);
			if (currentVertPose->vertexPositions.size() != nextVertPose->vertexPositions.size()) {
				return *currentVertPose;
			}

			// Now calculate interpolated positions between current and next poses for this time t.
			VertexAnimationVertexPose pose;
			for (size_t i = 0; i < currentVertPose->vertexPositions.size(); i++) {
				pose.vertexPositions.push_back(Math::Vector3d::interpolate(currentVertPose->vertexPositions[i], nextVertPose->vertexPositions[i], t));
			}
			return pose;
		}
	}

	// Error case: return something invalid.
	VertexAnimationVertexPose invalidPose;
	invalidPose.frameNumber = -1;
	return invalidPose;
}

Math::Vector3d VertexAnimation::SampleVertexPosition(int frame, int meshIndex, int submeshIndex, int vertexIndex) {
	// Find the first vertex pose defined for this mesh/submesh.
	VertexAnimationVertexPose *firstVertexPose = nullptr;
	auto it = mVertexPoses.find(meshIndex);
	if (it != mVertexPoses.end()) {
		auto it2 = it->_value.find(submeshIndex);
		if (it2 != it->_value.end()) {
			firstVertexPose = it2->_value;
		}
	}

	// Make sure we found a pose.
	if (firstVertexPose != nullptr) {
		VertexAnimationPose *pose = firstVertexPose->GetForFrame(frame);
		if (pose != nullptr) {
			VertexAnimationVertexPose *vertexPose = static_cast<VertexAnimationVertexPose *>(pose);
			if (vertexIndex >= 0 && static_cast<size_t>(vertexIndex) < vertexPose->vertexPositions.size()) {
				return vertexPose->vertexPositions[vertexIndex];
			}
		}
	}
	return Math::Vector3d();
}

Math::Vector3d VertexAnimation::SampleVertexPosition(float time, int framesPerSecond, int meshIndex, int submeshIndex, int vertexIndex) {
	// Find the first vertex pose defined for this mesh/submesh.
	VertexAnimationVertexPose *firstVertexPose = nullptr;
	auto it = mVertexPoses.find(meshIndex);
	if (it != mVertexPoses.end()) {
		auto it2 = it->_value.find(submeshIndex);
		if (it2 != it->_value.end()) {
			firstVertexPose = it2->_value;
		}
	}

	// Make sure we found a valid first pose.
	if (firstVertexPose != nullptr) {
		float duration = GetDuration(framesPerSecond);
		float localTime = time;
		if (localTime > duration) {
			localTime = fmodf(time, duration);
		}

		// Retrieve current/next poses based on the desired time.
		VertexAnimationPose *current;
		VertexAnimationPose *next;
		float t;
		firstVertexPose->GetForTime(localTime, framesPerSecond, current, next, t);

		// We at least need a valid current pose.
		if (current != nullptr) {
			VertexAnimationVertexPose *currentVertPose = static_cast<VertexAnimationVertexPose *>(current);
			VertexAnimationVertexPose *nextVertPose = static_cast<VertexAnimationVertexPose *>(next);
			if (vertexIndex < 0 || static_cast<size_t>(vertexIndex) >= currentVertPose->vertexPositions.size()) {
				return Math::Vector3d();
			}

			// If no next pose (or it doesn't have this vertex), we can just use the current pose directly.
			if (nextVertPose == nullptr || static_cast<size_t>(vertexIndex) >= nextVertPose->vertexPositions.size()) {
				return currentVertPose->vertexPositions[vertexIndex];
			}

			// Now calculate interpolated positions between current and next poses for this time t.
			return Math::Vector3d::interpolate(currentVertPose->vertexPositions[vertexIndex], nextVertPose->vertexPositions[vertexIndex], t);
		}
	}
	return Math::Vector3d();
}

namespace {
// Returns true if a pose for the given frame can be appended to a pose chain whose last pose is "last".
// The first frame must start a new chain; later frames must extend an existing chain with a strictly increasing frame number.
bool CanAppendPose(const VertexAnimationPose *last, int frame) {
	if (frame == 0) {
		return last == nullptr;
	}
	return last != nullptr && last->frameNumber < frame;
}

template<class K, class P>
P *FindLastPose(const Common::HashMap<K, P *> &lookup, K key) {
	auto it = lookup.find(key);
	return it != lookup.end() ? it->_value : nullptr;
}
} // namespace

bool VertexAnimation::ParseFromData(uint8_t *data, uint32_t dataLength) {
	Common::MemoryReadStream reader(data, dataLength);

	// The fixed-size header is 52 bytes.
	if (dataLength < 52) {
		LOG_ERROR("ACT file %s is too small to hold a header.", mName.c_str());
		return false;
	}

	// First 4 bytes: file identifier "HTCA" (ACT backwards, but what's the H for?)
	Common::String identifier = ReadFixedString(reader, 4);
	if (identifier != "HTCA") {
		LOG_ERROR("ACT file %s does not have ACTH identifier!", mName.c_str());
		return false;
	}

	// 4 bytes: Unknown - probably a version number for the file format. Appears to always be "258".
	reader.readUint32LE();

	// 4 bytes: Number of keyframes in the animation.
	uint32_t frameCount = reader.readUint32LE();

	// 4 bytes: The number of mesh entries that exist for each keyframe in this animation.
	// This should 100% correlate to the mesh count for the model file itself.
	// If not, the animation probably won't play correctly.
	uint32_t meshCount = reader.readUint32LE();

	// File contents size after header info. Not important to us.
	reader.readUint32LE();

	// Name of .MOD file this animation data is for.
	// TODO: May want to hash and save this for verification before playback, to avoid mismatched model/anim playing.
	mModelName = ReadFixedString(reader, 32);

	// Next is a byte offset within the data for each keyframe, followed by the keyframes themselves.
	// Each keyframe has at least a 6 byte header for each mesh, so counts that can't fit in the file are bogus.
	uint64_t remaining = static_cast<uint64_t>(reader.size() - reader.pos());
	uint64_t bytesPerFrame = 4 + static_cast<uint64_t>(meshCount) * 6;
	if (frameCount > remaining / bytesPerFrame) {
		LOG_ERROR("ACT file %s has %u frames and %u meshes, which doesn't fit in the file.", mName.c_str(), frameCount, meshCount);
		return false;
	}
	mFrameCount = static_cast<int>(frameCount);

	// We read the keyframe data in order below, but the offsets are useful to check that we are aligned for each keyframe.
	Common::Array<uint32_t> offsets;
	for (int i = 0; i < mFrameCount; i++) {
		offsets.push_back(reader.readUint32LE());
	}

	// Read in data for each keyframe.
	// Vertex poses are keyed by mesh and submesh index.
	Common::HashMap<uint32_t, VertexAnimationVertexPose *> lastVertexPoseLookup;
	Common::HashMap<uint32_t, VertexAnimationTransformPose *> lastTransformPoseLookup;
	Common::HashMap<uint32_t, VertexAnimationAABBPose *> lastAABBPoseLookup;
	for (int i = 0; i < mFrameCount; i++) {
		// Validation: current reader offset should be at the offset defined at top of the file.
		if (reader.pos() != offsets[i]) {
			LOG_ERROR("ACT file %s frame %d is not at its expected offset.", mName.c_str(), i);
			return false;
		}

		// Every keyframe will have an entry for each mesh within the model.
		// However, it IS possible for there to be no data (byteCount == 0).
		// No data means there's no change for the vertex positions on this keyframe (use the same vertex data as last frame).
		for (uint32_t j = 0; j < meshCount; j++) {
			// 2 bytes: Index of mesh in MOD file.
			// It should always be ordered (0, 1, 2, 3).
			uint16_t meshIndex = reader.readUint16LE();

			// 4 bytes: Number of bytes of data for this mesh in this keyframe.
			// All bytes from here contain vertex or transform data for this mesh in this keyframe.
			int64_t byteCount = reader.readUint32LE();
			if (reader.eos() || meshIndex != j || byteCount > reader.size() - reader.pos()) {
				LOG_ERROR("ACT file %s frame %d has an invalid header for mesh %u.", mName.c_str(), i, j);
				return false;
			}

			while (byteCount > 0) {
				// 1 byte: A flag indicating what type of data is coming next.
				// 4 bytes: Number of bytes in this block.
				if (byteCount < 5) {
					LOG_ERROR("ACT file %s frame %d mesh %u has a truncated data block.", mName.c_str(), i, j);
					return false;
				}
				unsigned int dataId = reader.readByte();
				uint32_t blockByteCount = reader.readUint32LE();
				byteCount -= 5;
				if (blockByteCount > byteCount) {
					LOG_ERROR("ACT file %s frame %d mesh %u has a data block larger than its mesh data.", mName.c_str(), i, j);
					return false;
				}
				byteCount -= blockByteCount;
				int64_t blockEnd = reader.pos() + blockByteCount;

				// Identifier 0 is uncompressed vertex data.
				// Identifier 1 also is vertex data, but in a compressed format.
				if (dataId == 0 || dataId == 1) {
					// 2 bytes: Submesh within mesh this block refers to.
					// 2 bytes: Vertex count.
					if (blockByteCount < 4) {
						LOG_ERROR("ACT file %s frame %d mesh %u has a truncated vertex block.", mName.c_str(), i, j);
						return false;
					}
					uint16_t submeshIndex = reader.readUint16LE();
					uint16_t vertexCount = reader.readUint16LE();
					uint32_t blockBytesLeft = blockByteCount - 4;

					uint32_t key = (static_cast<uint32_t>(meshIndex) << 16) | submeshIndex;
					VertexAnimationVertexPose *lastPose = FindLastPose(lastVertexPoseLookup, key);

					// Create a vertex pose for this frame and stick it in our dictionary and linked list.
					// A compressed block is relative to the previous pose, so it can never start a chain.
					if (!CanAppendPose(lastPose, i) || (dataId == 1 && lastPose == nullptr)) {
						LOG_ERROR("ACT file %s frame %d mesh %u submesh %u has vertex data with no valid previous pose.", mName.c_str(), i, j, submeshIndex);
						return false;
					}

					if (dataId == 0) {
						// Three floats per vertex (X, Y, Z).
						if (static_cast<uint64_t>(vertexCount) * 12 > blockBytesLeft) {
							LOG_ERROR("ACT file %s frame %d mesh %u has a truncated vertex block.", mName.c_str(), i, j);
							return false;
						}

						VertexAnimationVertexPose *vertexPose = new VertexAnimationVertexPose();
						vertexPose->frameNumber = i;
						if (lastPose == nullptr) {
							mVertexPoses[meshIndex][submeshIndex] = vertexPose;
						} else {
							lastPose->next = vertexPose;
						}
						lastVertexPoseLookup[key] = vertexPose;

						for (int k = 0; k < vertexCount; k++) {
							float x = reader.readFloatLE();
							float y = reader.readFloatLE();
							float z = reader.readFloatLE();
							vertexPose->vertexPositions.push_back(Math::Vector3d(x, y, z));
						}
					} else {
						// Deltas are relative to the vertices of the previous pose.
						const Common::Array<Math::Vector3d> &prevPositions = lastPose->vertexPositions;
						if (vertexCount > prevPositions.size()) {
							LOG_ERROR("ACT file %s frame %d mesh %u submesh %u has more vertices than its previous pose.", mName.c_str(), i, j, submeshIndex);
							return false;
						}

						// Next ((VertexCount/4) + 1) bytes: Compression info for vertex data.
						// Every 2 bits indicates how the vertex at that index is compressed.
						uint32_t compressionInfoSize = (vertexCount / 4) + 1;
						if (compressionInfoSize > blockBytesLeft) {
							LOG_ERROR("ACT file %s frame %d mesh %u has a truncated vertex block.", mName.c_str(), i, j);
							return false;
						}
						Common::Array<unsigned char> compressionInfo(compressionInfoSize);
						reader.read(compressionInfo.data(), compressionInfoSize);

						VertexAnimationVertexPose *vertexPose = new VertexAnimationVertexPose();
						vertexPose->frameNumber = i;
						if (lastPose == nullptr) {
							mVertexPoses[meshIndex][submeshIndex] = vertexPose;
						} else {
							lastPose->next = vertexPose;
						}
						lastVertexPoseLookup[key] = vertexPose;

						// For each vertex, determine how it is stored (uncompressed, compressed, not present at all), and read it in.
						// Every compressed vertex is a 2 bit format value, four per byte, lowest bits first.
						for (int k = 0; k < vertexCount; k++) {
							unsigned int format = (compressionInfo[k / 4] >> ((k % 4) * 2)) & 0x3;

							// 0 means no vertex data, so just use whatever we had for the previous frame.
							// If the vertex data hasn't changed since last frame, it isn't stored, to save space.
							if (format == 0) {
								vertexPose->vertexPositions.push_back(prevPositions[k]);
							}
							// 1 means (X, Y, Z) are compressed in next 3 bytes.
							// This tends to be used for storing vertex position delta for internal vertices in a mesh.
							else if (format == 1) {
								float x = DecompressFloatFromByte(reader.readSByte());
								float y = DecompressFloatFromByte(reader.readSByte());
								float z = DecompressFloatFromByte(reader.readSByte());
								vertexPose->vertexPositions.push_back(prevPositions[k] + Math::Vector3d(x, y, z));
							}
							// 2 means (X, Y, Z) are compressed in next 3 ushorts.
							// This tends to be used for storing vertex position deltas where meshes meet (like a knee or elbow).
							else if (format == 2) {
								float x = DecompressFloatFromUShort(reader.readUint16LE());
								float y = DecompressFloatFromUShort(reader.readUint16LE());
								float z = DecompressFloatFromUShort(reader.readUint16LE());
								vertexPose->vertexPositions.push_back(prevPositions[k] + Math::Vector3d(x, y, z));
							}
							// 3 means (X, Y, Z) are not compressed - just floats.
							else {
								float x = reader.readFloatLE();
								float y = reader.readFloatLE();
								float z = reader.readFloatLE();
								vertexPose->vertexPositions.push_back(prevPositions[k] + Math::Vector3d(x, y, z));
							}
						}
					}
				}
				// Identifier 2 is transform matrix data.
				else if (dataId == 2) {
					// Should always be 48 bytes, for 12 floats, which is a 4x3 matrix of data.
					VertexAnimationTransformPose *lastPose = FindLastPose(lastTransformPoseLookup, static_cast<uint32_t>(meshIndex));
					if (blockByteCount != 48 || !CanAppendPose(lastPose, i)) {
						LOG_ERROR("ACT file %s frame %d mesh %u has an invalid transform block.", mName.c_str(), i, j);
						return false;
					}

					// 12 bytes: mesh's x-axis basis vector (i)
					// 12 bytes: mesh's z-axis basis vector (k)
					// 12 bytes: mesh's y-axis basis vector (j)
					Math::Vector3d iBasis = ReadVector3(reader);
					Math::Vector3d jBasis = ReadVector3(reader);
					Math::Vector3d kBasis = ReadVector3(reader);

					// 12 bytes: an (X, Y, Z) offset or position for placing this mesh.
					// Each mesh within the model has it's local offset from the model origin.
					// This if vital, for example, if a mesh contains a human's head, legs, arms...
					// want to position them all correctly relative to one another!
					Math::Vector3d meshPos = ReadVector3(reader);

					// Generate transform matrix from i/j/k bases and position.
					// This mesh allows us to go from "mesh space" to "local space" (i.e. local space of an Actor).
					VertexAnimationTransformPose *transformPose = new VertexAnimationTransformPose();
					transformPose->frameNumber = i;
					transformPose->meshToLocalMatrix = MatrixUtil::MakeFromAxes(iBasis, jBasis, kBasis, meshPos);
					if (lastPose == nullptr) {
						// Transform poses are indexed by mesh, even if some meshes have none.
						if (mTransformPoses.size() <= meshIndex) {
							mTransformPoses.resize(meshIndex + 1);
						}
						mTransformPoses[meshIndex] = transformPose;
					} else {
						lastPose->next = transformPose;
					}
					lastTransformPoseLookup[meshIndex] = transformPose;
				}
				// Identifier 3 is min/max data.
				else if (dataId == 3) {
					// Should always be 24 bytes, for 6 floats, which is two Vector3.
					VertexAnimationAABBPose *lastPose = FindLastPose(lastAABBPoseLookup, static_cast<uint32_t>(meshIndex));
					if (blockByteCount != 24 || !CanAppendPose(lastPose, i)) {
						LOG_ERROR("ACT file %s frame %d mesh %u has an invalid bounds block.", mName.c_str(), i, j);
						return false;
					}

					VertexAnimationAABBPose *aabbPose = new VertexAnimationAABBPose();
					aabbPose->frameNumber = i;
					if (lastPose == nullptr) {
						if (mAABBPoses.size() <= meshIndex) {
							mAABBPoses.resize(meshIndex + 1);
						}
						mAABBPoses[meshIndex] = aabbPose;
					} else {
						lastPose->next = aabbPose;
					}
					lastAABBPoseLookup[meshIndex] = aabbPose;

					// Assign min/max data.
					Math::Vector3d min = ReadVector3(reader);
					Math::Vector3d max = ReadVector3(reader);
					aabbPose->aabb = Math::AABB(min, max);
				} else {
					LOG_ERROR("ACT file %s unexpected data identifier %u.", mName.c_str(), dataId);
					return false;
				}

				// A block that read past its declared size would misinterpret everything after it.
				// One that read less is skipped to its declared end.
				if (reader.eos() || reader.pos() > blockEnd) {
					LOG_ERROR("ACT file %s frame %d mesh %u has a data block that overruns its size.", mName.c_str(), i, j);
					return false;
				}
				reader.seek(blockEnd);
			} // while(byteCount > 0)
		} // iterate mesh groups
	} // iterate keyframes
	return true;
}

float VertexAnimation::DecompressFloatFromByte(unsigned char val) {
	// Sign flag is 1 bit - masked by 1000 0000.
	unsigned int signFlag = (val & 0x80);
	float sign = (signFlag == 0) ? 1.0f : -1.0f;

	// Whole portion is 2 bits - masked by 0111 1111, then shift 5.
	float whole = static_cast<float>((val & 0x7F) >> 5);

	// Fractional portion is 5 bits - masked by 0001 1111.
	float frac = static_cast<float>(val & 0x1F) / 32.0f;
	return sign * (whole + frac);
}

float VertexAnimation::DecompressFloatFromUShort(unsigned short val) {
	// Sign flag is 1 bit - masked by 1000 0000 0000 0000.
	unsigned int signFlag = (val & 0x8000);
	float sign = (signFlag == 0) ? 1.0f : -1.0f;

	// Whole portion is 7 bits - masked by 0111 1111 1111 1111, then shift 8.
	float whole = static_cast<float>((val & 0x7FFF) >> 8);

	// Fractional portion is 8 bits - masked by 0000 0000 1111 1111.
	float frac = static_cast<float>(val & 0x00FF) / 256.0f;
	return sign * (whole + frac);
}

} // namespace GK3
