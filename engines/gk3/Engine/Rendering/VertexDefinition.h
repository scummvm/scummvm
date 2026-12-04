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

// When sending mesh data to the GPU, we need to specify the format of the vertex data.
//
// For example, one mesh's vertices might have only position & uv data, while another
// mesh might have position, uv, and normal data. One mesh may provide vertex data
// in blocks, while another may provide interleaved data.
//
// A "vertex definition" lets us specify the format used by a particular mesh
// in a flexible format. Rather than our VertexArray code only supporting certain
// layouts, that data can be encapsulated in the vertex definition object.
//
#ifndef GK3_ENGINE_RENDERING_VERTEXDEFINITION_H
#define GK3_ENGINE_RENDERING_VERTEXDEFINITION_H

#include "common/array.h"

namespace GK3 {

// The shader input name of each VertexAttribute::Semantic, in order, followed by a null terminator.
extern const char *const gAttributeNames[];

struct VertexAttribute {
	// Different combinations of type/count/etc allow for great flexibility in the format of an attribute.
	// That being said, there are several common attribute types that are used 99% of the time. Those are pre-defined here.
	static VertexAttribute Position;
	static VertexAttribute Normal;
	static VertexAttribute Color;
	static VertexAttribute UV1;
	static VertexAttribute UV2;

	// The semantic (aka meaning) the type/usage of the attribute.
	// There are some common semantics in this enum - but it's also possible to use custom integers.
	// No two attributes in a vertex definition should have the same semantic!
	enum class Semantic {
		Position,
		Normal,
		Color,
		UV1,
		UV2,
		SemanticCount
	};
	Semantic semantic;

	// The data type for the attribute.
	// See https://www.khronos.org/registry/OpenGL-Refpages/gl4/html/glVertexAttribPointer.xhtml for other possible types.
	enum class Type {
		Float
	};
	Type type;

	// The number of components of the type. For example, position data is 3 Floats.
	int count;

	// Should the data be normalized before use in shaders?
	// Some data (like colors) usually should be normalized, while others (like position) should not be.
	bool normalize;

	// The constructors are constexpr so the pre-defined attributes above are constant-initialized (no global constructors).
	constexpr VertexAttribute() : semantic(Semantic::Position), type(Type::Float), count(0), normalize(false) {}
	constexpr VertexAttribute(Semantic inSemantic, Type inType, int inCount, bool inNormalize) : semantic(inSemantic), type(inType), count(inCount), normalize(inNormalize) {}

	int GetSize() const;
	bool operator==(const VertexAttribute &other) const { return semantic == other.semantic; }
};

enum class VertexLayout {
	Interleaved, // [Vertex1Pos][Vertex1UV][Vertex2Pos][Vertex2UV]
	Packed       // [Vertex1Pos][Vertex2Pos][Vertex1UV][Vertex2UV]
};

struct VertexDefinition {
	// Layout of the vertex data.
	// I've read that interleaved data results in better GPU cache performance (since reading a single vertex requires no seeking).
	VertexLayout layout = VertexLayout::Interleaved;

	// A vertex definition consists of one or more attributes.
	// Order IS important!
	Common::Array<VertexAttribute> attributes;

	int CalculateSize() const;

	// "Stride" is the byte offset between attributes of the same type.
	// For packed data, this is zero. For interleaved data, it is essentially equal to the size of a single vertex.
	int CalculateStride() const;

	// Byte offset to the first instance of an attribute is required by GPU.
	// For packed data, the vertex count is required to properly calculate this.
	int CalculateAttributeOffset(int index, int vertexCount = 0) const;
};

} // namespace GK3

#endif
