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

#include "gk3/Engine/Rendering/Model.h"

#include <fstream>
#include <iostream>
#include <bitset>

#include "BinaryReader.h"
#include "gk3/Engine/Rendering/Mesh.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Rendering/Submesh.h"
#include "Vector2.h"
#include "Vector3.h"
#include "Vector4.h"

//#define DEBUG_OUTPUT
#if defined(DEBUG_OUTPUT)
#define DEBUG_MODEL_OUTPUT
#define DEBUG_MESH_OUTPUT
#define DEBUG_SUBMESH_OUTPUT
#endif

namespace GK3 {

TYPEINFO_INIT(Model, Asset, GENERATE_TYPE_ID)
{
    TYPEINFO_VAR(Model, VariableType::Bool, mBillboard);
}

Model::~Model()
{
    for(auto& mesh : mMeshes)
    {
        delete mesh;
    }
}

void Model::Load(AssetData& data)
{
    ParseFromData(data.bytes.get(), data.length);
}

void Model::WriteToObjFile(const std::string& filePath)
{
    std::ofstream out(filePath, std::ios::out);
    if(!out.good())
    {
        LOG_ERROR("Can't write to file %s!", filePath.c_str());
        return;
    }

    // Don't write out scientific notation.
    out << std::fixed;

    int count = 0;

    // Write out vertices.
    out << "# Vertices\n";
    for(auto& mesh : mMeshes)
    {
        Matrix4 localTransformMatrix = mesh->GetMeshToLocalMatrix();
        for(auto& submesh : mesh->GetSubmeshes())
        {
            float* positions = submesh->GetPositions();
            if(positions != nullptr)
            {
                int vertexCount = submesh->GetVertexCount();
                for(int i = 0; i < vertexCount; ++i)
                {
                    Vector3 vertex(positions[i * 3], positions[i * 3 + 1], positions[i * 3 + 2]);
                    vertex = localTransformMatrix.TransformPoint(vertex);

                    out << "v " << vertex.x;
                    out << " "  << vertex.y;
                    out << " "  << vertex.z << "\n";
                    ++count;
                }
            }
        }
    }

    // Write out texture coordinates.
    out << "# Texture Coordinates\n";
    for(auto& mesh : mMeshes)
    {
        for(auto& submesh : mesh->GetSubmeshes())
        {
            float* uvs = submesh->GetUV1s();
            if(uvs != nullptr)
            {
                int vertexCount = submesh->GetVertexCount();
                for(int i = 0; i < vertexCount; ++i)
                {
                    out << "vt " << uvs[i * 2] << " " << uvs[i * 2 + 1] << "\n";
                }
            }
        }
    }

    // Write out normals.
    out << "# Normals\n";
    for(auto& mesh : mMeshes)
    {
        for(auto& submesh : mesh->GetSubmeshes())
        {
            float* normals = submesh->GetNormals();
            if(normals != nullptr)
            {
                int vertexCount = submesh->GetVertexCount();
                for(int i = 0; i < vertexCount; ++i)
                {
                    out << "vn " << normals[i * 3] << " " << normals[i * 3 + 1] << " " << normals[i * 3 + 2] << "\n";
                }
            }
        }
    }

    // Write out faces.
    out << "# Faces\n";
    int submeshOffset = 1;
    for(auto& mesh : mMeshes)
    {
        for(auto& submesh : mesh->GetSubmeshes())
        {
            unsigned short* indexes = submesh->GetIndexes();
            if(indexes != nullptr)
            {
                int indexCount = submesh->GetIndexCount();
                for(int i = 0; i < indexCount; i += 3)
                {
                    int f1 = submeshOffset + indexes[i];
                    int f2 = submeshOffset + indexes[i + 1];
                    int f3 = submeshOffset + indexes[i + 2];

                    if(f1 < 1 || f1 > count || f2 < 1 || f2 > count || f3 < 1 || f3 > count)
                    {
                        LOG_WARNING("Using face index %i which is greater than max of %i.", f1, count);
                    }

                    out << "f " << f1;
                    out << " " << f2;
                    out << " " << f3 << "\n";
                }
                submeshOffset += submesh->GetVertexCount();
            }
        }
    }
}

void Model::ParseFromData(uint8_t* data, uint32_t dataLength)
{
    #ifdef DEBUG_MODEL_OUTPUT
    std::cout << "MOD " << mName << std::endl;
    #endif
    BinaryReader reader(data, dataLength);

    // First 4 bytes: file identifier "LDOM" (MODL backwards).
    std::string identifier = reader.ReadString(4);
    if(identifier != "LDOM")
    {
        LOG_ERROR("MOD file %s does not have MODL identifier!", mName.c_str());
        return;
    }

    // 2 bytes: A major/minor version number.
    reader.ReadByte(); // minor
    reader.ReadByte(); // major

    // 2 bytes: Unknown (always 0 so far)
    reader.ReadUShort();
    //printf("%s unknown %u\n", mName.c_str(), unknown);

    // 4 bytes: Number of meshes in this model.
    uint32_t numMeshes = reader.ReadUInt();
    #ifdef DEBUG_MODEL_OUTPUT
    std::cout << "  Mesh Count: " << numMeshes << std::endl;
    #endif

    // 4 bytes: Size of the model data in bytes.
    // Always 48 bytes LESS than the total size (b/c header data is 48 bytes).
    // Not really needed to parse everything.
    reader.ReadUInt();

    // 4 bytes: unknown - usually zero, but not always (GAB.MOD had 0x0000C842).
    // Could maybe be a floating-point value? 0x000C842 = 100.0f
    reader.ReadUInt();

    // 4 bytes: unknown
    reader.Skip(4);

    // 24 bytes: mostly unknown - most files have had zeros here thus far.
    // These are likely flags of some sort - will document as I figure it out.
    {
        // A value of "2" indicates that this model should render as a billboard.
        unsigned int flags = reader.ReadUInt();
        //std::cout << mName << ": " << std::bitset<32>(flags) << std::endl;
        if((flags & 2) != 0)
        {
            //std::cout << "  Billboard Model!" << std::endl;
            mBillboard = true;
        }

        /*
        flags = reader.ReadUInt();
        std::cout << mName << ": " << std::bitset<32>(flags) << std::endl;

        flags = reader.ReadUInt();
        std::cout << mName << ": " << std::bitset<32>(flags) << std::endl;

        flags = reader.ReadUInt();
        std::cout << mName << ": " << std::bitset<32>(flags) << std::endl;

        flags = reader.ReadUInt();
        std::cout << mName << ": " << std::bitset<32>(flags) << std::endl;
        */
        reader.Skip(16);

        // 4 bytes: unknown - has thus far always been the number 8.
        reader.Skip(4);
    }

    // Now, we iterate over each mesh in the file.
    for(uint32_t i = 0; i < numMeshes; i++)
    {
        #ifdef DEBUG_MESH_OUTPUT
        std::cout << "  Mesh " << i << std::endl;
        #endif

        // 4 bytes: mesh block identifier "HSEM" (MESH backwards).
        identifier = reader.ReadString(4);
        if(identifier != "HSEM")
        {
            LOG_ERROR("MOD file %s expected MESH identifier on mesh %u of %u", mName.c_str(), i, numMeshes);
            return;
        }

        // 36 bytes: i/j/k bases (aka x/y/z axes of mesh coordinate system).
        // GK3 uses Y-Up, while models are Z-Up.
        // But this matrix already has that transformation baked into it, so it's taken care of!
        Vector3 iBasis = reader.ReadVector3();
        Vector3 jBasis = reader.ReadVector3();
        Vector3 kBasis = reader.ReadVector3();

        // 12 bytes: an (X, Y, Z) position of the axes in local space.
        // Ex: if a human model has arms, legs, etc - this positions them all correctly relative to one another.
        Vector3 meshPos = reader.ReadVector3();
        #ifdef DEBUG_MESH_OUTPUT
        std::cout << "    Mesh Position: " << meshPos << std::endl;
        #endif

        // Generate transform matrix from i/j/k bases and position.
        // This mesh allows us to go from "mesh space" to "local space" (i.e. local space of an Actor).
        Matrix4 meshToLocalMatrix;
        meshToLocalMatrix.SetColumns(Vector4(iBasis), Vector4(jBasis), Vector4(kBasis), Vector4(meshPos, 1.0f));
        #ifdef DEBUG_MESH_OUTPUT
        //std::cout << "    Matrix: " << meshToLocalMatrix << std::endl;
        #endif

        // Create mesh.
        Mesh* mesh = new Mesh();
        mesh->SetMeshToLocalMatrix(meshToLocalMatrix);
        mMeshes.push_back(mesh);

        // 4 bytes: Number of submeshes in this mesh.
        uint32_t numSubMeshes = reader.ReadUInt();

        // 24 bytes: min & max bounds for the mesh.
        Vector3 min = reader.ReadVector3();
        Vector3 max = reader.ReadVector3();
        mesh->SetAABB(AABB(min, max));
        #ifdef DEBUG_MESH_OUTPUT
        //std::cout << "    Min: " << min << std::endl;
        //std::cout << "    Max: " << max << std::endl;
        #endif

        // We are going to use this matrix to transform some normals in a bit.
        // But for that purpose, it needs to be transposed.
        meshToLocalMatrix.Transpose();

        // Now, iterate over each submesh in this mesh.
        for(uint32_t j = 0; j < numSubMeshes; j++)
        {
            #ifdef DEBUG_SUBMESH_OUTPUT
            std::cout << "    Submesh " << j << std::endl;
            #endif

            // 4 bytes: submesh block identifier "PRGM" (MGRP backwards).
            // I think GK3 called these "mesh groups", which is why the identifier is "MGRP".
            identifier = reader.ReadString(4);
            if(identifier != "PRGM")
            {
                LOG_ERROR("MOD file %s expected MGRP identifier on submesh %u of %u in mesh %u", mName.c_str(), j, numSubMeshes, i);
                return;
            }

            // 32 bytes: the name of the texture for this submesh.
            std::string textureName = reader.ReadString(32);
            #ifdef DEBUG_SUBMESH_OUTPUT
            std::cout << "      Texture name: " << textureName << std::endl;
            #endif

            // 4 bytes: a color/tint for this submesh (in 0xAABBGGRR format).
            // Note: alpha value always seems to be 0x00 here - we actually want to us 0xFF or the object will be invisible!
            // Note: unclear if there would ever be a semi-transparent object, or if the alpha can always be ignored.
            uint32_t colorInt = reader.ReadUInt();
            uint8_t r = colorInt & 0xFF;
            uint8_t g = (colorInt >> 8)  & 0xFF;
            uint8_t b = (colorInt >> 16) & 0xFF;
            //uint8_t a = (colorInt >> 24) & 0xFF;
            Color32 color(r, g, b, 255u);

            // 4 bytes: unknown - seems to usually be 1, sometimes 0.
            reader.ReadUInt();

            // 4 bytes: Vertex count for this submesh.
            int vertexCount = reader.ReadUInt();
            #ifdef DEBUG_SUBMESH_OUTPUT
            std::cout << "      Vertex count: " << vertexCount << std::endl;
            #endif

            // Based on vertex count, we can allocate some arrays for data.
            float* vertexPositions = new float[vertexCount * 3];
            float* vertexNormals = new float[vertexCount * 3];
            float* vertexUVs = new float[vertexCount * 2];

            // 4 bytes: Face count, for drawing indexed mesh. Each face has 3 vertices (triangles).
            int faceCount = reader.ReadUInt();
            unsigned short* vertexIndexes = new unsigned short[faceCount * 3];
            #ifdef DEBUG_SUBMESH_OUTPUT
            std::cout << "      Face count: " << faceCount << std::endl;
            #endif

            // 4 bytes: Number of LODK blocks in this submesh. Often 0.
            // My guess: this is for level-of-detail variants for the submesh?
            uint32_t lodkCount = reader.ReadUInt();
            #ifdef DEBUG_SUBMESH_OUTPUT
            std::cout << "      LODK count: " << lodkCount << std::endl;
            #endif

            // 4 bytes: unknown - usually zero, sometimes one (see R25 closet doors for example).
            reader.ReadUInt();

            // Next we have vertex positions.
            for(int k = 0; k < vertexCount; k++)
            {
                Vector3 vertex = reader.ReadVector3();
                vertexPositions[k * 3] = vertex.x;
                vertexPositions[k * 3 + 1] = vertex.y;
                vertexPositions[k * 3 + 2] = vertex.z;
            }

            // So here's an incredible HACK!
            // Lighting on humanoid character models looks correct if normals are transformed.
            // But it looks wrong on props? So, need some way to distinguish between the two.
            // PROBABLY there's a better way, but this works...for now.
            bool isActor = GetNameNoExtension().size() == 3;

            // Then we have vertex normals.
            for(int k = 0; k < vertexCount; k++)
            {
                Vector3 normal = reader.ReadVector3();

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
                if(isActor)
                {
                    normal = meshToLocalMatrix.TransformVector(normal);
                }

                vertexNormals[k * 3] = normal.x;
                vertexNormals[k * 3 + 1] = normal.y;
                vertexNormals[k * 3 + 2] = normal.z;
            }

            // Vertex UV coordinates.
            for(int k = 0; k < vertexCount; k++)
            {
                Vector2 uv = reader.ReadVector2();
                vertexUVs[k * 2] = uv.x;
                vertexUVs[k * 2 + 1] = uv.y;
            }

            // Next comes vertex indexes for drawing from an IBO.
            // Common sequence would be (2, 1, 0) or (5, 4, 3), referring to vertex indexes above.
            for(int k = 0; k < faceCount; k++)
            {
                vertexIndexes[k * 3] = reader.ReadUShort();
                vertexIndexes[k * 3 + 1] = reader.ReadUShort();
                vertexIndexes[k * 3 + 2] = reader.ReadUShort();

                // Every 4th number seems out of place - not sure what they mean.
                // Seen: 0xF100 (241), 0x0000 (0), 0x0701 (263), 0x7F3F (16255), 0x56B1 (45398),
                // 0x9B3E (16027), 0x583F (16216), 0xCC0D (3532), 0xCD0D (3533)
                reader.ReadUShort(); // WHAT IS IT!?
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
            Submesh* submesh = mesh->AddSubmesh(meshDefinition);

            // Save texture name.
            submesh->SetTextureName(textureName);

            // Save color.
            submesh->SetColor(color);

            // Next comes LODK blocks for this mesh group.
            // Not totally sure what these are for, but maybe LOD groups?
            for(uint32_t k = 0; k < lodkCount; k++)
            {
                // Identifier should be "KDOL" for this block.
                identifier = reader.ReadString(4);
                if(identifier != "KDOL")
                {
                    LOG_ERROR("MOD file %s expected LODK identifier on LODK block %u of %u", mName.c_str(), k, lodkCount);
                    return;
                }

                // First three values in LODK block are counts for how much data to read after.
                uint32_t unknownCount1 = reader.ReadUInt();
                uint32_t unknownCount2 = reader.ReadUInt();
                uint32_t unknownCount3 = reader.ReadUInt();
                //std::cout << k << ": " << unknownCount1 << ", " << unknownCount2 << ", " << unknownCount3 << std::endl;

                // Read in all values. Currently don't know what they are though.
                for(uint32_t l = 0; l < unknownCount1; l++)
                {
                    reader.ReadUShort();
                    reader.ReadUShort();
                    reader.ReadUShort();
                    reader.ReadUShort();
                }
                for(uint32_t l = 0; l < unknownCount2; l++)
                {
                    reader.ReadUShort();
                    reader.ReadUShort();
                }
                for(uint32_t l = 0; l < unknownCount3; l++)
                {
                    reader.ReadUShort();
                }
            }
        }
    }

    // After all meshes and mesh groups, there is some additional data.
    // 4 bytes: identifier "XDOM" (MODX backwards).
    identifier = reader.ReadString(4);
    if(identifier != "XDOM")
    {
        LOG_ERROR("MOD file %s expected MODX identifier", mName.c_str());
        return;
    }

    /*
    // There seems to always be exactly one GRPX block for each MGRP block earlier.
    // Each GRPX block's size correlates in some way to the size of the earlier MGRP block...
    for(int i = 0; i < meshGroupCount; i++)
    {
        // 4 bytes: identifier "XPRG" (GRPX backwards).
        identifier = reader.ReadString(4);
        if(identifier != "XPRG")
        {
            cout << "Expected GRPX identifier." << endl;
            return;
        }

        // 4 bytes: vertex count (why, what good is that?)
        unsigned int vertexCount = reader.ReadUInt();

        // The next n bytes represent a certain number of ushort values.
        // Not yet clear how to derive the size of this block, however.
    }
    */
}

} // namespace GK3
