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

#include "gk3/Engine/Math/MatrixUtil.h"
#include "math/matrix4.h"
#include "gk3/Engine/Rendering/Model.h"

#include "common/memstream.h"

#include "gk3/Engine/IO/StreamUtil.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Rendering/Submesh.h"
#include "math/vector2d.h"
#include "math/vector3d.h"
#include "math/vector4d.h"

namespace GK3 {

TYPEINFO_INIT(Model, Asset, GENERATE_TYPE_ID) {
	TYPEINFO_VAR(Model, VariableType::Bool, mBillboard);
}

Model::~Model() {
	for (auto &mesh : mMeshes) {
		delete mesh;
	}
}

void Model::Load(AssetData &data) {
	ParseFromData(data.bytes.get(), data.length);
}

void Model::ParseFromData(uint8_t *data, uint32_t dataLength) {
	Common::MemoryReadStream reader(data, dataLength);

	// First 4 bytes: file identifier "LDOM" (MODL backwards).
	Common::String identifier = ReadFixedString(reader, 4);
	if (identifier != "LDOM") {
		LOG_ERROR("MOD file %s does not have MODL identifier!", mName.c_str());
		return;
	}

	// 2 bytes: A major/minor version number.
	reader.readByte(); // minor
	reader.readByte(); // major

	// 2 bytes: Unknown (always 0 so far)
	reader.readUint16LE();

	// 4 bytes: Number of meshes in this model.
	uint32_t numMeshes = reader.readUint32LE();

	// 4 bytes: Size of the model data in bytes.
	// Always 48 bytes LESS than the total size (b/c header data is 48 bytes).
	// Not really needed to parse everything.
	reader.readUint32LE();

	// 4 bytes: unknown - usually zero, but not always (GAB.MOD had 0x0000C842).
	// Could maybe be a floating-point value? 0x000C842 = 100.0f
	reader.readUint32LE();

	// 4 bytes: unknown
	reader.skip(4);

	// 24 bytes: mostly unknown - most files have had zeros here thus far.
	// These are likely flags of some sort - will document as I figure it out.
	{
		// A value of "2" indicates that this model should render as a billboard.
		unsigned int flags = reader.readUint32LE();
		if ((flags & 2) != 0) {
			mBillboard = true;
		}

		reader.skip(16);

		// 4 bytes: unknown - has thus far always been the number 8.
		reader.skip(4);
	}

	// Now, we iterate over each mesh in the file.
	for (uint32_t i = 0; i < numMeshes; i++) {
		// 4 bytes: mesh block identifier "HSEM" (MESH backwards).
		identifier = ReadFixedString(reader, 4);
		if (identifier != "HSEM") {
			LOG_ERROR("MOD file %s expected MESH identifier on mesh %u of %u", mName.c_str(), i, numMeshes);
			return;
		}

		// 36 bytes: i/j/k bases (aka x/y/z axes of mesh coordinate system).
		// GK3 uses Y-Up, while models are Z-Up.
		// But this matrix already has that transformation baked into it, so it's taken care of!
		Math::Vector3d iBasis = ReadVector3(reader);
		Math::Vector3d jBasis = ReadVector3(reader);
		Math::Vector3d kBasis = ReadVector3(reader);

		// 12 bytes: an (X, Y, Z) position of the axes in local space.
		// Ex: if a human model has arms, legs, etc - this positions them all correctly relative to one another.
		Math::Vector3d meshPos = ReadVector3(reader);

		// Generate transform matrix from i/j/k bases and position.
		// This mesh allows us to go from "mesh space" to "local space" (i.e. local space of an Actor).
		Math::Matrix4 meshToLocalMatrix;
		meshToLocalMatrix = MatrixUtil::MakeFromAxes(iBasis, jBasis, kBasis, meshPos);

		// Create mesh.
		Mesh *mesh = new Mesh();
		mesh->SetMeshToLocalMatrix(meshToLocalMatrix);
		mMeshes.push_back(mesh);

		// 4 bytes: Number of submeshes in this mesh.
		uint32_t numSubMeshes = reader.readUint32LE();

		// 24 bytes: min & max bounds for the mesh.
		Math::Vector3d min = ReadVector3(reader);
		Math::Vector3d max = ReadVector3(reader);
		mesh->SetAABB(Math::AABB(min, max));

		// We are going to use this matrix to transform some normals in a bit.
		// But for that purpose, it needs to be transposed.
		meshToLocalMatrix.transpose();

		// Now, iterate over each submesh in this mesh.
		for (uint32_t j = 0; j < numSubMeshes; j++) {
			// 4 bytes: submesh block identifier "PRGM" (MGRP backwards).
			// I think GK3 called these "mesh groups", which is why the identifier is "MGRP".
			identifier = ReadFixedString(reader, 4);
			if (identifier != "PRGM") {
				LOG_ERROR("MOD file %s expected MGRP identifier on submesh %u of %u in mesh %u", mName.c_str(), j, numSubMeshes, i);
				return;
			}

			// 32 bytes: the name of the texture for this submesh.
			Common::String textureName = ReadFixedString(reader, 32);

			// 4 bytes: a color/tint for this submesh (in 0xAABBGGRR format).
			// Note: alpha value always seems to be 0x00 here - we actually want to us 0xFF or the object will be invisible!
			// Note: unclear if there would ever be a semi-transparent object, or if the alpha can always be ignored.
			uint32_t colorInt = reader.readUint32LE();
			uint8_t r = colorInt & 0xFF;
			uint8_t g = (colorInt >> 8) & 0xFF;
			uint8_t b = (colorInt >> 16) & 0xFF;
			// uint8_t a = (colorInt >> 24) & 0xFF;
			Color32 color(r, g, b, 255u);

			// 4 bytes: unknown - seems to usually be 1, sometimes 0.
			reader.readUint32LE();

			// 4 bytes: Vertex count for this submesh.
			uint32_t vertexCount = reader.readUint32LE();

			// 4 bytes: Face count, for drawing indexed mesh. Each face has 3 vertices (triangles).
			uint32_t faceCount = reader.readUint32LE();
			if (reader.err()) {
				LOG_ERROR("MOD file %s is truncated in submesh %u of mesh %u", mName.c_str(), j, i);
				return;
			}

			// 4 bytes: Number of LODK blocks in this submesh. Often 0.
			// My guess: this is for level-of-detail variants for the submesh?
			uint32_t lodkCount = reader.readUint32LE();

			// 4 bytes: unknown - usually zero, sometimes one (see R25 closet doors for example).
			reader.readUint32LE();

			// Make sure the file really contains the data these counts promise before allocating anything.
			// Per vertex: position, normal (3 floats each) and UV (2 floats). Per face: 4 uint16 values.
			uint64_t requiredBytes = static_cast<uint64_t>(vertexCount) * 32 + static_cast<uint64_t>(faceCount) * 8;
			if (reader.err() || requiredBytes > static_cast<uint64_t>(reader.size() - reader.pos())) {
				LOG_ERROR("MOD file %s has invalid vertex/face counts (%u/%u) in submesh %u of mesh %u", mName.c_str(), vertexCount, faceCount, j, i);
				return;
			}

			// Based on counts, we can allocate some arrays for data.
			float *vertexPositions = new float[vertexCount * 3];
			float *vertexNormals = new float[vertexCount * 3];
			float *vertexUVs = new float[vertexCount * 2];
			unsigned short *vertexIndexes = new unsigned short[faceCount * 3];

			// Next we have vertex positions.
			for (uint32_t k = 0; k < vertexCount; k++) {
				Math::Vector3d vertex = ReadVector3(reader);
				vertexPositions[k * 3] = vertex.x();
				vertexPositions[k * 3 + 1] = vertex.y();
				vertexPositions[k * 3 + 2] = vertex.z();
			}

			// So here's an incredible HACK!
			// Lighting on humanoid character models looks correct if normals are transformed.
			// But it looks wrong on props? So, need some way to distinguish between the two.
			// PROBABLY there's a better way, but this works...for now.
			bool isActor = GetNameNoExtension().size() == 3;

			// Then we have vertex normals.
			for (uint32_t k = 0; k < vertexCount; k++) {
				Math::Vector3d normal = ReadVector3(reader);

				/*
				 For reasons I don't quite understand, normals seem to be in "local space"
				 (whereas vertex positions are in "mesh space"). Perhaps some optimization in the original game?

				 For consistency, it seems better for these to also be in "mesh space". In fact,
				 it makes the lighting look better for some animations.

				 The matrix that transforms from mesh->local for points also transform
				 from local->mesh for normals. So, we can just transpose that matrix (done above)
				 and treat the normal as a vector to achieve the desired transformation
				 without expensive inverse calculations.
				*/
				if (isActor) {
					normal = MatrixUtil::TransformVector(meshToLocalMatrix, normal);
				}

				vertexNormals[k * 3] = normal.x();
				vertexNormals[k * 3 + 1] = normal.y();
				vertexNormals[k * 3 + 2] = normal.z();
			}

			// Vertex UV coordinates.
			for (uint32_t k = 0; k < vertexCount; k++) {
				Math::Vector2d uv = ReadVector2(reader);
				vertexUVs[k * 2] = uv.getX();
				vertexUVs[k * 2 + 1] = uv.getY();
			}

			// Next comes vertex indexes for drawing from an IBO.
			// Common sequence would be (2, 1, 0) or (5, 4, 3), referring to vertex indexes above.
			for (uint32_t k = 0; k < faceCount; k++) {
				vertexIndexes[k * 3] = reader.readUint16LE();
				vertexIndexes[k * 3 + 1] = reader.readUint16LE();
				vertexIndexes[k * 3 + 2] = reader.readUint16LE();

				// Every 4th number seems out of place - not sure what they mean.
				// Seen: 0xF100 (241), 0x0000 (0), 0x0701 (263), 0x7F3F (16255), 0x56B1 (45398),
				// 0x9B3E (16027), 0x583F (16216), 0xCC0D (3532), 0xCD0D (3533)
				reader.readUint16LE(); // WHAT IS IT!?
			}

			// Indexes must refer to real vertices, or drawing would read out of bounds.
			bool valid = !reader.err();
			for (uint32_t k = 0; valid && k < faceCount * 3; k++) {
				valid = vertexIndexes[k] < vertexCount;
			}
			if (!valid) {
				LOG_ERROR("MOD file %s has invalid index data in submesh %u of mesh %u", mName.c_str(), j, i);
				delete[] vertexPositions;
				delete[] vertexNormals;
				delete[] vertexUVs;
				delete[] vertexIndexes;
				return;
			}

			// Generate mesh.
			// Since vertex anims are prevalent in GK3, I think Dynamic makes sense.
			// But ideally, use Static for any model that doesn't animate.
			MeshDefinition meshDefinition(MeshUsage::Dynamic, vertexCount);
			meshDefinition.SetVertexLayout(VertexLayout::Packed);

			meshDefinition.AddVertexData(VertexAttribute::Position, vertexPositions);
			meshDefinition.AddVertexData(VertexAttribute::Normal, vertexNormals);
			meshDefinition.AddVertexData(VertexAttribute::UV1, vertexUVs);

			meshDefinition.SetIndexData(faceCount * 3, vertexIndexes);

			// Create submesh.
			// Submesh takes ownership of the arrays passed in, so don't delete it!
			Submesh *submesh = mesh->AddSubmesh(meshDefinition);

			// Save texture name.
			submesh->SetTextureName(textureName);

			// Save color.
			submesh->SetColor(color);

			// Next comes LODK blocks for this mesh group.
			// Not totally sure what these are for, but maybe LOD groups?
			for (uint32_t k = 0; k < lodkCount; k++) {
				// Identifier should be "KDOL" for this block.
				identifier = ReadFixedString(reader, 4);
				if (identifier != "KDOL") {
					LOG_ERROR("MOD file %s expected LODK identifier on LODK block %u of %u", mName.c_str(), k, lodkCount);
					return;
				}

				// First three values in LODK block are counts for how much data to read after.
				uint32_t unknownCount1 = reader.readUint32LE();
				uint32_t unknownCount2 = reader.readUint32LE();
				uint32_t unknownCount3 = reader.readUint32LE();

				// Read in all values. Currently don't know what they are though.
				uint64_t lodkBytes = static_cast<uint64_t>(unknownCount1) * 8 + static_cast<uint64_t>(unknownCount2) * 4 + static_cast<uint64_t>(unknownCount3) * 2;
				if (reader.err() || lodkBytes > static_cast<uint64_t>(reader.size() - reader.pos())) {
					LOG_ERROR("MOD file %s has invalid LODK block %u of %u", mName.c_str(), k, lodkCount);
					return;
				}
				for (uint32_t l = 0; l < unknownCount1; l++) {
					reader.readUint16LE();
					reader.readUint16LE();
					reader.readUint16LE();
					reader.readUint16LE();
				}
				for (uint32_t l = 0; l < unknownCount2; l++) {
					reader.readUint16LE();
					reader.readUint16LE();
				}
				for (uint32_t l = 0; l < unknownCount3; l++) {
					reader.readUint16LE();
				}
			}
		}
	}

	// After all meshes and mesh groups, there is some additional data.
	// 4 bytes: identifier "XDOM" (MODX backwards).
	identifier = ReadFixedString(reader, 4);
	if (identifier != "XDOM") {
		LOG_ERROR("MOD file %s expected MODX identifier", mName.c_str());
		return;
	}

	/*
	// There seems to always be exactly one GRPX block for each MGRP block earlier.
	// Each GRPX block's size correlates in some way to the size of the earlier MGRP block...
	for(int i = 0; i < meshGroupCount; i++)
	{
		// 4 bytes: identifier "XPRG" (GRPX backwards).
		identifier = ReadFixedString(reader, 4);
		if(identifier != "XPRG")
		{
			cout << "Expected GRPX identifier." << endl;
			return;
		}

		// 4 bytes: vertex count (why, what good is that?)
		unsigned int vertexCount = reader.readUint32LE();

		// The next n bytes represent a certain number of ushort values.
		// Not yet clear how to derive the size of this block, however.
	}
	*/
}

} // namespace GK3
