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

// A vertex animation for a particular model/mesh. For GK3, this is the in-memory representation of "ACT" file.
//
// For an animation to work, its vertex data must align with that of a particular model/mesh.
// This includes mesh count, submesh count, vertex count within submeshes, etc.
//
#ifndef GK3_GK3_ANIMATION_VERTEXANIMATION_H
#define GK3_GK3_ANIMATION_VERTEXANIMATION_H

#include "gk3/Engine/Assets/Asset.h"

#include "common/array.h"
#include "common/hashmap.h"
#include "math/aabb.h"
#include "math/matrix4.h"
#include "math/vector3d.h"

namespace GK3 {

struct VertexAnimationPose {
	int frameNumber = 0;
	VertexAnimationPose *next = nullptr;

	virtual ~VertexAnimationPose() = default;
	VertexAnimationPose *GetForFrame(int frame);
	void GetForTime(float time, int framesPerSecond, VertexAnimationPose *&outCurrent, VertexAnimationPose *&outNext, float &outT);
};

struct VertexAnimationVertexPose : public VertexAnimationPose {
	Common::Array<Math::Vector3d> vertexPositions;
};

struct VertexAnimationTransformPose : public VertexAnimationPose {
	Math::Matrix4 meshToLocalMatrix;
};

struct VertexAnimationAABBPose : public VertexAnimationPose {
	Math::AABB aabb;
};

class VertexAnimation : public Asset {
	TYPEINFO_SUB(VertexAnimation, Asset);

public:
	VertexAnimation(const Common::String &name, AssetScope scope) : Asset(name, scope) {}
	~VertexAnimation();

	void Load(AssetData &data);

	// Queries transform (position, rotation, scale) for a mesh at a frame/time.
	VertexAnimationTransformPose SampleTransformPose(int frame, int meshIndex);
	VertexAnimationTransformPose SampleTransformPose(float time, int framesPerSecond, int meshIndex);

	VertexAnimationAABBPose SampleAABBPose(int frame, int meshIndex);
	VertexAnimationAABBPose SampleAABBPose(float time, int framesPerSecond, int meshIndex);

	// Queries ALL vertices for a submesh at a frame/time.
	VertexAnimationVertexPose SampleVertexPose(int frame, int meshIndex, int submeshIndex);
	VertexAnimationVertexPose SampleVertexPose(float time, int framesPerSecond, int meshIndex, int submeshIndex);

	// Queries single vertex for a submesh at a frame/time.
	Math::Vector3d SampleVertexPosition(int frame, int meshIndex, int submeshIndex, int vertexIndex);
	Math::Vector3d SampleVertexPosition(float time, int framesPerSecond, int meshIndex, int submeshIndex, int vertexIndex);

	// Length and duration.
	int GetFrameCount() const { return mFrameCount; }
	float GetDuration(int framesPerSecond) const { return (float)mFrameCount / (float)framesPerSecond; }

	const Common::String &GetModelName() const { return mModelName; }

private:
	// The number of frames in this animation.
	int mFrameCount = 0;

	// The name of the model that is meant to play this animation.
	// If we ever play the animation on a mismatched model, the graphics will probably glitch out.
	Common::String mModelName;

	// Each array element is the FIRST vertex pose for each mesh/submesh index.
	// Subsequent poses for the mesh are stored in the "next" of the first pose.
	Common::HashMap<int, Common::HashMap<int, VertexAnimationVertexPose *>> mVertexPoses;

	// Each element of array is the FIRST transform poses for each mesh index.
	// Subsequent poses for the mesh are stored in the "next" of the first pose.
	Common::Array<VertexAnimationTransformPose *> mTransformPoses;

	Common::Array<VertexAnimationAABBPose *> mAABBPoses;

	// Returns false if the data is invalid.
	bool ParseFromData(uint8_t *data, uint32_t dataLength);
	void FreePoses();

	float DecompressFloatFromByte(unsigned char val);
	float DecompressFloatFromUShort(unsigned short val);
};

} // namespace GK3

#endif
