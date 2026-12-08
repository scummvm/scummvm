/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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

#include "twine/parser/body.h"
#include "twine/renderer/renderer.h"
#include "common/memstream.h"

#define	INFO_TRI	1
#define	INFO_ANIM	2

// LBA2 body flags
#define MASK_OBJECT_VERSION 0xff
#define MASK_OBJECT_ANIMATED (1 << 8)

namespace TwinE {

void BodyData::scaleForHolomap(int factor, bool rotate) {
	for (BodyVertex &vertex : _vertices) {
		vertex.x = vertex.x * factor / 256;
		const int y = vertex.y * factor / 256;
		const int z = vertex.z * factor / 256;
		vertex.y = rotate ? -z : y;
		vertex.z = rotate ? y : z;
	}

	for (BodySphere &sphere : _spheres) {
		sphere.radius = sphere.radius * factor / 256;
	}
	if (rotate) {
		for (BodyNormal &normal : _normals) {
			const int y = normal.y;
			normal.y = -normal.z;
			normal.z = y;
		}
	}
	for (uint i = 0; i < getNumBones(); ++i) {
		BoneFrame &bone = _boneStates[i];
		if (bone.type == BoneType::TYPE_TRANSLATE) {
			bone.x = bone.x * factor / 256;
			const int y = bone.y * factor / 256;
			const int z = bone.z * factor / 256;
			bone.y = rotate ? -z : y;
			bone.z = rotate ? y : z;
		}
	}
}

void BodyData::reset() {
	_vertices.clear();
	_bones.clear();
	_normals.clear();
	_polygons.clear();
	_spheres.clear();
	_lines.clear();
	_textures.clear();
	_numVertexNormals = 0;
	_earlyLBA2 = false;
}

void BodyData::loadVertices(Common::SeekableReadStream &stream) {
	const uint16 numVertices = stream.readUint16LE();
	if (stream.eos())
		return;

	_vertices.reserve(numVertices);
	for (uint16 i = 0U; i < numVertices; ++i) {
		const int16 x = stream.readSint16LE();
		const int16 y = stream.readSint16LE();
		const int16 z = stream.readSint16LE();
		const uint16 bone = 0;
		_vertices.push_back({x, y, z, bone});
	}
}

void BodyData::loadBones(Common::SeekableReadStream &stream) {
	const uint16 numBones = stream.readUint16LE();
	if (stream.eos())
		return;

	_bones.reserve(numBones);
	for (uint16 i = 0; i < numBones; ++i) {
		const int16 firstPoint = stream.readSint16LE() / 6;
		const int16 numPoints = stream.readSint16LE();
		const int16 basePoint = stream.readSint16LE() / 6;
		const int16 baseElementOffset = stream.readSint16LE();
		BoneFrame boneframe;
		boneframe.type = (BoneType)stream.readSint16LE();
		boneframe.x = stream.readSint16LE();
		boneframe.y = stream.readSint16LE();
		boneframe.z = stream.readSint16LE();
		/*int16 unk1 =*/ stream.readSint16LE();
		const int16 numNormals = stream.readSint16LE();
		/*int16 unk2 =*/ stream.readSint16LE();
		/*int32 field_18 =*/ stream.readSint32LE();
		/*int32 y =*/ stream.readSint32LE();
		/*int32 field_20 =*/ stream.readSint32LE();
		/*int32 field_24 =*/ stream.readSint32LE();

		// PatchObjet in original sources
		BodyBone bone;
		bone.parent = baseElementOffset == -1 ? 0xffff : baseElementOffset / 38;
		bone.vertex = basePoint;
		bone.firstVertex = firstPoint;
		bone.numVertices = numPoints;
		bone.initalBoneState = boneframe;
		bone.numNormals = numNormals;

		// assign the bone index to the vertices
		for (int j = 0; j < numPoints; ++j) {
			_vertices[firstPoint + j].bone = i;
		}

		_bones.push_back(bone);
		_boneStates[i] = bone.initalBoneState;
	}
}

void BodyData::loadNormals(Common::SeekableReadStream &stream) {
	const uint16 numNormals = stream.readUint16LE();
	if (stream.eos())
		return;

	_normals.reserve(numNormals);
	for (uint16 i = 0; i < numNormals; ++i) {
		BodyNormal shape;
		shape.x = stream.readSint16LE();
		shape.y = stream.readSint16LE();
		shape.z = stream.readSint16LE();
		shape.prenormalizedRange = stream.readUint16LE();
		_normals.push_back(shape);
	}
}

void BodyData::loadPolygons(Common::SeekableReadStream &stream) {
	const uint16 numPolygons = stream.readUint16LE();
	if (stream.eos())
		return;

	_polygons.reserve(numPolygons);
	for (uint16 i = 0; i < numPolygons; ++i) {
		BodyPolygon poly;
		poly.materialType = stream.readByte();
		const uint8 numVertices = stream.readByte();

		poly.intensity = stream.readSint16LE();
		int16 normal = -1;
		if (poly.materialType == MAT_FLAT || poly.materialType == MAT_GRANIT) {
			// only one shade value is used
			normal = stream.readSint16LE();
		}

		poly.indices.reserve(numVertices);
		poly.normals.reserve(numVertices);
		for (int k = 0; k < numVertices; ++k) {
			if (poly.materialType >= MAT_GOURAUD) {
				normal = stream.readSint16LE();
			}
			// numPoint is point index precomupted * 6
			const uint16 vertexIndex = stream.readUint16LE() / 6;
			poly.indices.push_back(vertexIndex);
			poly.normals.push_back(normal);
		}

		_polygons.push_back(poly);
	}
}

void BodyData::loadLines(Common::SeekableReadStream &stream) {
	const uint16 numLines = stream.readUint16LE();
	if (stream.eos())
		return;

	_lines.reserve(numLines);
	for (uint16 i = 0; i < numLines; ++i) {
		BodyLine line;
		stream.skip(1);
		line.color = stream.readByte();
		stream.skip(2);
		// indexPoint is point index precomupted * 6
		line.vertex1 = stream.readUint16LE() / 6;
		line.vertex2 = stream.readUint16LE() / 6;
		_lines.push_back(line);
	}
}

void BodyData::loadSpheres(Common::SeekableReadStream &stream) {
	const uint16 numSpheres = stream.readUint16LE();
	if (stream.eos())
		return;

	_spheres.reserve(numSpheres);
	for (uint16 i = 0; i < numSpheres; ++i) {
		BodySphere sphere;
		sphere.fillType = stream.readByte();
		sphere.color = stream.readUint16LE();
		stream.readByte();
		sphere.radius = stream.readUint16LE();
		sphere.vertex = stream.readUint16LE() / 6;
		_spheres.push_back(sphere);
	}
}

bool BodyData::loadEarlyLBA2(Common::SeekableReadStream &stream) {
	const uint16 flags = stream.readUint16LE();
	animated = (flags & INFO_ANIM) != 0;
	_earlyLBA2 = true;
	bbox.mins.x = stream.readSint16LE();
	bbox.maxs.x = stream.readSint16LE();
	bbox.mins.y = stream.readSint16LE();
	bbox.maxs.y = stream.readSint16LE();
	bbox.mins.z = stream.readSint16LE();
	bbox.maxs.z = stream.readSint16LE();
	const uint16 scratchSize = stream.readUint16LE();
	if (!stream.skip(scratchSize) || stream.pos() + 2 > stream.size()) {
		return false;
	}
	const int64 vertexCountPos = stream.pos();
	const uint16 numVertices = stream.readUint16LE();
	if (!numVertices || numVertices > 800 || stream.pos() + 6 * numVertices > stream.size()) {
		return false;
	}
	stream.seek(vertexCountPos);
	loadVertices(stream);

	uint16 firstVertex = 0;
	uint32 totalGroupNormals = 0;
	const uint16 numBones = animated ? stream.readUint16LE() : 1;
	if (!numBones || numBones > 30 || stream.pos() + (animated ? numBones * 8 : 0) + 2 > stream.size()) {
		return false;
	}
	for (uint16 i = 0; i < numBones; ++i) {
		BodyBone bone{};
		bone.parent = 0xffff;
		if (animated) {
			bone.numVertices = stream.readUint16LE();
			const uint16 pivot = stream.readUint16LE();
			const uint16 matrixOffset = stream.readUint16LE();
			bone.numNormals = stream.readUint16LE();
			if (pivot % 6 || pivot / 6 >= numVertices || (!i && matrixOffset != 0xffff) ||
			    (i && (matrixOffset % 36 || matrixOffset / 36 >= i)) ||
			    bone.numVertices < 0 || firstVertex + bone.numVertices > numVertices) {
				return false;
			}
			bone.vertex = pivot / 6;
			if (i) {
				bone.parent = matrixOffset / 36;
			}
		} else {
			bone.numVertices = numVertices;
		}
		bone.firstVertex = firstVertex;
		bone.initalBoneState.type = BoneType::TYPE_ROTATE;
		for (int j = 0; j < bone.numVertices; ++j) {
			_vertices[firstVertex + j].bone = i;
		}
		firstVertex += bone.numVertices;
		totalGroupNormals += bone.numNormals;
		_bones.push_back(bone);
		_boneStates[i] = bone.initalBoneState;
	}
	const int64 normalCountPos = stream.pos();
	const uint16 numNormals = stream.readUint16LE();
	if (firstVertex != numVertices || (animated && totalGroupNormals != numNormals) ||
	    numNormals > 1200 || stream.pos() + 8 * numNormals + 2 > stream.size()) {
		return false;
	}
	if (!animated) {
		_bones[0].numNormals = numNormals;
	}
	stream.seek(normalCountPos);
	loadNormals(stream);
	for (const BodyNormal &normal : _normals) {
		if (normal.prenormalizedRange == 0) {
			return false;
		}
	}

	const uint16 numPolygons = stream.readUint16LE();
	for (uint16 i = 0; i < numPolygons; ++i) {
		const uint8 type = stream.readByte();
		const uint8 count = stream.readByte();
		const uint16 color = stream.readUint16LE();
		const bool textured = type >= 11 && type != 27 && type != 28;
		const bool environment = type >= 29;
		const uint8 textureMode = textured ? (type - (environment ? 29 : 11)) & 3 : 0;
		if (type > 36 || count < 3 || count > 16 || (textured && count > 4)) {
			return false;
		}
		BodyPolygon poly;
		poly.materialType = type;
		poly.intensity = color;
		if (textured) {
			poly.materialType = textureMode == 0 ? MAT_TRISTE : MAT_FLAT + (textureMode > 1 ? textureMode : 0);
			poly.polyType = environment ? 0x4008 : type - 3;
		} else if (type >= 9) {
			poly.materialType = type == 9 || type == 27 ? MAT_GOURAUD : MAT_DITHER;
			poly.intensity = (color & 0xFF) + (type >= 27 ? color >> 12 : 0);
		}
		const bool flat = poly.materialType == MAT_FLAT || poly.materialType == MAT_GRANIT;
		const bool gouraud = poly.materialType >= MAT_GOURAUD;
		if (flat) {
			const uint16 normal = stream.readUint16LE();
			if (normal >= numNormals) {
				return false;
			}
			poly.normals.push_back(normal);
		}
		for (uint8 j = 0; j < count; ++j) {
			if (textured || gouraud) {
				const uint16 normal = stream.readUint16LE();
				if (gouraud) {
					if (normal >= numNormals) {
						return false;
					}
					poly.normals.push_back(normal);
				}
			}
			const uint16 point = stream.readUint16LE();
			if (point % 6 || point / 6 >= numVertices) {
				return false;
			}
			poly.indices.push_back(point / 6);
		}
		if (textured) {
			poly.textureHandle = _textures.size();
			_textures.push_back(stream.readUint32LE());
			for (uint8 j = 0; j < count; ++j) {
				poly.uv[j][0] = stream.readUint16LE();
				poly.uv[j][1] = stream.readUint16LE();
			}
		}
		if (stream.err() || stream.eos()) {
			return false;
		}
		_polygons.push_back(poly);
	}

	loadLines(stream);
	loadSpheres(stream);
	for (const BodyLine &line : _lines) {
		if (line.vertex1 >= numVertices || line.vertex2 >= numVertices) {
			return false;
		}
	}
	for (BodySphere &sphere : _spheres) {
		if (sphere.vertex >= numVertices) {
			return false;
		}
		sphere.fillType = sphere.fillType == 5 ? POLYGONTYPE_TRANS : POLYGONTYPE_FLAT;
	}
	return !stream.err() && stream.pos() == stream.size();
}

bool BodyData::loadFromStream(Common::SeekableReadStream &stream, bool lba1) {
	reset();
	if (lba1) {
		const uint16 flags = stream.readUint16LE();
		animated = (flags & INFO_ANIM) != 0;
		bbox.mins.x = stream.readSint16LE();
		bbox.maxs.x = stream.readSint16LE();
		bbox.mins.y = stream.readSint16LE();
		bbox.maxs.y = stream.readSint16LE();
		bbox.mins.z = stream.readSint16LE();
		bbox.maxs.z = stream.readSint16LE();
		offsetToData = stream.readSint16LE();

		// using this value as the offset crashes the demo of lba1 - see https://bugs.scummvm.org/ticket/14294
		// stream.seek(offsetToData);
		stream.seek(0x1A);

		loadVertices(stream);
		loadBones(stream);
		loadNormals(stream);
		loadPolygons(stream);
		loadLines(stream);
		loadSpheres(stream);
	} else {
		// T_BODY_HEADER (lba2)
		const uint32 flags = stream.readUint32LE();
		if ((flags & 0xFFFF) <= 7 && stream.size() >= 18) {
			stream.seek(0);
			return loadEarlyLBA2(stream);
		}
		const uint16 headerSize = stream.readUint16LE();
		if ((flags & MASK_OBJECT_VERSION) != 0x10 || headerSize != 0x60 || stream.size() < headerSize) {
			return false;
		}
		animated = (flags & MASK_OBJECT_ANIMATED) != 0;
		stream.skip(2); // Dummy
		bbox.mins.x = stream.readSint32LE();
		bbox.maxs.x = stream.readSint32LE();
		bbox.mins.y = stream.readSint32LE();
		bbox.maxs.y = stream.readSint32LE();
		bbox.mins.z = stream.readSint32LE();
		bbox.maxs.z = stream.readSint32LE();

		// Offset table
		const int32 nbGroupes = stream.readSint32LE();
		const int32 offGroupes = stream.readSint32LE();
		const int32 nbPoints = stream.readSint32LE();
		const int32 offPoints = stream.readSint32LE();
		const int32 nbNormals = stream.readSint32LE();
		const int32 offNormals = stream.readSint32LE();
		const int32 nbNormFaces = stream.readSint32LE();
		const int32 offNormFaces = stream.readSint32LE();
		const int32 nbPolys = stream.readSint32LE();
		const int32 offPolys = stream.readSint32LE();
		const int32 nbLines = stream.readSint32LE();
		const int32 offLines = stream.readSint32LE();
		const int32 nbSpheres = stream.readSint32LE();
		const int32 offSpheres = stream.readSint32LE();
		const int32 nbTextures = stream.readSint32LE();
		const int32 offTextures = stream.readSint32LE();

		// Load vertices (4 x int16 per point: x, y, z, pad)
		stream.seek(offPoints);
		_vertices.reserve(nbPoints);
		for (int32 i = 0; i < nbPoints; ++i) {
			const int16 x = stream.readSint16LE();
			const int16 y = stream.readSint16LE();
			const int16 z = stream.readSint16LE();
			stream.skip(2); // padding
			_vertices.push_back({x, y, z, 0});
		}

		// Load bones/groupes (4 x uint16: OrgGroupe, OrgPoint, NbPts, NbNorm)
		_bones.reserve(MAX<int32>(1, nbGroupes));
		if (nbGroupes == 0) {
			BodyBone bone;
			bone.parent = 0xffff;
			bone.vertex = 0;
			bone.firstVertex = 0;
			bone.numVertices = nbPoints;
			bone.numNormals = nbNormFaces;
			bone.initalBoneState.type = BoneType::TYPE_ROTATE;
			bone.initalBoneState.x = 0;
			bone.initalBoneState.y = 0;
			bone.initalBoneState.z = 0;
			_bones.push_back(bone);
			_boneStates[0] = bone.initalBoneState;
		} else {
			stream.seek(offGroupes);
			int16 vertexOffset = 0;
			for (int32 i = 0; i < nbGroupes; ++i) {
				const uint16 orgGroupe = stream.readUint16LE();
				const uint16 orgPoint = stream.readUint16LE();
				const uint16 nbPts = stream.readUint16LE();
				const uint16 nbNorm = stream.readUint16LE();

				BodyBone bone;
				bone.parent = (i == 0) ? 0xffff : orgGroupe;
				bone.vertex = orgPoint;
				bone.firstVertex = vertexOffset;
				bone.numVertices = nbPts;
				bone.numNormals = nbNorm;
				bone.initalBoneState.type = BoneType::TYPE_ROTATE;
				bone.initalBoneState.x = 0;
				bone.initalBoneState.y = 0;
				bone.initalBoneState.z = 0;

				for (int j = 0; j < nbPts; ++j) {
					if (vertexOffset + j < (int)_vertices.size()) {
						_vertices[vertexOffset + j].bone = i;
					}
				}
				vertexOffset += nbPts;

				_bones.push_back(bone);
				_boneStates[i] = bone.initalBoneState;
			}
		}

		// Load vertex normals followed by face normals (4 x int16: x, y, z, grp)
		_normals.reserve(nbNormals + nbNormFaces);
		_numVertexNormals = (uint32)MAX<int32>(0, nbNormals);
		stream.seek(offNormals);
		for (int32 i = 0; i < nbNormals; ++i) {
			BodyNormal normal;
			normal.x = stream.readSint16LE();
			normal.y = stream.readSint16LE();
			normal.z = stream.readSint16LE();
			normal.prenormalizedRange = stream.readUint16LE();
			_normals.push_back(normal);
		}
		stream.seek(offNormFaces);
		for (int32 i = 0; i < nbNormFaces; ++i) {
			BodyNormal normal;
			normal.x = stream.readSint16LE();
			normal.y = stream.readSint16LE();
			normal.z = stream.readSint16LE();
			normal.prenormalizedRange = stream.readUint16LE();
			_normals.push_back(normal);
		}

		// Load polygons: typed polygon blocks starting with T_POLY_HEADER (TypePoly, NbPoly, OffNextType)
		stream.seek(offPolys);
		_polygons.reserve(nbPolys);
		while (stream.pos() + 8 <= offLines && !stream.eos()) {
			const uint16 rawTypePoly = stream.readUint16LE();
			const uint16 blockCount = stream.readUint16LE();
			/*const uint32 offNextType =*/ stream.readUint32LE();

			const bool isQuad = (rawTypePoly & 0x8000) != 0;
			const bool isEnv = (rawTypePoly & 0x4000) != 0;
			const uint8 baseType = rawTypePoly & 0xFF;

			int8 mappedMaterial = MAT_TRISTE;
			switch (baseType) {
			case 0:  // POLY_SOLID
			case 8:  // POLY_TEXTURE_SOLID
			case 12: // POLY_TEXTURE_SOLID_INC
			case 16: // POLY_TEXTUREZ_SOLID
			case 20: // POLY_TEXTUREZ_SOLID_INC
				mappedMaterial = MAT_TRISTE;
				break;
			case 1:  // POLY_FLAT
			case 9:  // POLY_TEXTURE_FLAT
			case 13: // POLY_TEXTURE_FLAT_INC
			case 17: // POLY_TEXTUREZ_FLAT
			case 21: // POLY_TEXTUREZ_FLAT_INC
				mappedMaterial = MAT_FLAT;
				break;
			case 2: // POLY_TRANSPARENT
				mappedMaterial = MAT_TRANS;
				break;
			case 3: // POLY_TRAME
				mappedMaterial = MAT_TRAME;
				break;
			case 4:  // POLY_GOURAUD
			case 6:  // POLY_GOURAUD_TABLE
			case 10: // POLY_TEXTURE_GOURAUD
			case 14: // POLY_TEXTURE_GOURAUD_INC
			case 18: // POLY_TEXTUREZ_GOURAUD
			case 22: // POLY_TEXTUREZ_GOURAUD_INC
				mappedMaterial = MAT_GOURAUD;
				break;
			case 5:  // POLY_DITHER
			case 7:  // POLY_DITHER_TABLE
			case 11: // POLY_TEXTURE_DITHER
			case 15: // POLY_TEXTURE_DITHER_INC
			case 19: // POLY_TEXTUREZ_DITHER
			case 23: // POLY_TEXTUREZ_DITHER_INC
				mappedMaterial = MAT_DITHER;
				break;
			default:
				break;
			}

			const int numVerts = isQuad ? 4 : 3;
			for (uint16 p = 0; p < blockCount; ++p) {
				BodyPolygon poly;
				poly.polyType = rawTypePoly;
				poly.materialType = mappedMaterial;
				poly.indices.reserve(numVerts);
				poly.normals.reserve(numVerts);

				uint16 p1 = stream.readUint16LE();
				uint16 p2 = stream.readUint16LE();
				uint16 p3 = stream.readUint16LE();
				uint16 p4 = 0;
				uint16 handle = 0;
				uint16 couleur = 0;
				uint16 normale = 0;

				if (isEnv) {
					if (isQuad) {
						p4 = stream.readUint16LE();
						couleur = stream.readUint16LE();
						normale = stream.readUint16LE();
						/*uint16 scale =*/ stream.readUint16LE();
						handle = stream.readUint16LE();
					} else {
						handle = stream.readUint16LE();
						couleur = stream.readUint16LE();
						normale = stream.readUint16LE();
						/*uint16 scale =*/ stream.readUint16LE();
						stream.skip(2);
					}
				} else if (baseType <= 7) {
					if (isQuad) {
						p4 = stream.readUint16LE();
					} else {
						stream.skip(2);
					}
					couleur = stream.readUint16LE();
					normale = stream.readUint16LE();
				} else {
					if (isQuad) {
						p4 = stream.readUint16LE();
						couleur = stream.readUint16LE();
						normale = stream.readUint16LE();
						for (int u = 0; u < 4; ++u) {
							poly.uv[u][0] = stream.readUint16LE();
							poly.uv[u][1] = stream.readUint16LE();
						}
						handle = stream.readUint16LE();
						stream.skip(2);
					} else {
						handle = stream.readUint16LE();
						couleur = stream.readUint16LE();
						normale = stream.readUint16LE();
						for (int u = 0; u < 3; ++u) {
							poly.uv[u][0] = stream.readUint16LE();
							poly.uv[u][1] = stream.readUint16LE();
						}
					}
				}

				poly.intensity = (int16)(couleur & 0xFF);
				poly.textureHandle = handle;

				poly.indices.push_back(p1);
				poly.indices.push_back(p2);
				poly.indices.push_back(p3);
				if (isQuad) {
					poly.indices.push_back(p4);
				}

				if (mappedMaterial >= MAT_GOURAUD) {
					for (int k = 0; k < numVerts; ++k) {
						poly.normals.push_back(poly.indices[k]);
					}
				} else if (mappedMaterial == MAT_FLAT) {
					poly.normals.push_back(normale);
				} else {
					poly.normals.push_back(0);
				}

				_polygons.push_back(poly);
			}
		}

		// Load lines (T_OBJ_LINE: Type, Coul, P1, P2)
		stream.seek(offLines);
		_lines.reserve(nbLines);
		for (int32 i = 0; i < nbLines; ++i) {
			BodyLine line;
			/*uint16 type =*/ stream.readUint16LE();
			line.color = (uint8)(stream.readUint16LE() & 0xFF);
			line.vertex1 = stream.readUint16LE();
			line.vertex2 = stream.readUint16LE();
			_lines.push_back(line);
		}

		// Load spheres (T_OBJ_SPHERE: Type, Coul, P1, Rayon)
		stream.seek(offSpheres);
		_spheres.reserve(nbSpheres);
		for (int32 i = 0; i < nbSpheres; ++i) {
			BodySphere sphere;
			const uint16 type = stream.readUint16LE();
			sphere.fillType = (type == 2) ? POLYGONTYPE_TRANS : POLYGONTYPE_FLAT;
			sphere.color = stream.readUint16LE() & 0xFF;
			sphere.vertex = stream.readUint16LE();
			sphere.radius = stream.readUint16LE();
			_spheres.push_back(sphere);
		}

		// Load texture handles
		if (nbTextures > 0) {
			stream.seek(offTextures);
			_textures.reserve(nbTextures);
			for (int32 i = 0; i < nbTextures; ++i) {
				_textures.push_back(stream.readUint32LE());
			}
		}
	}

	return !stream.err();
}

} // namespace TwinE
