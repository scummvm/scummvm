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

/*
 * This code is based on Broken Sword 2.5 engine
 *
 * Copyright (c) Malte Thiesen, Daniel Queteschiner and Michael Elsdoerfer
 *
 * Licensed under GNU GPL v2
 *
 */

// -----------------------------------------------------------------------------
// Includes
// -----------------------------------------------------------------------------

#include "common/formats/swf.h"
#include "sword25/gfx/image/art.h"
#include "sword25/gfx/image/vectorimage.h"
#include "sword25/gfx/image/renderedimage.h"

namespace Sword25 {

// -----------------------------------------------------------------------------
// Constants and utility functions
// -----------------------------------------------------------------------------

namespace {
// -----------------------------------------------------------------------------
// Constants
// -----------------------------------------------------------------------------

const uint32 MAX_ACCEPTED_FLASH_VERSION = 3;   // The maximum flash file version that is accepted by the loader


// -----------------------------------------------------------------------------
// Calculate the bounding box of a BS_VectorImageElement
// -----------------------------------------------------------------------------

Common::Rect CalculateBoundingBox(const VectorImageElement &vectorImageElement) {
	double x0 = 0.0, y0 = 0.0, x1 = 0.0, y1 = 0.0;

	for (int j = vectorImageElement.getPathCount() - 1; j >= 0; j--) {
		ArtBpath *bez = vectorImageElement.getPathInfo(j).getVec();
		ArtVpath *vec = art_bez_path_to_vec(bez, 0.5);

		if (vec[0].code == ART_END) {
			free(vec);
			continue;
		} else {
			x0 = x1 = vec[0].x;
			y0 = y1 = vec[0].y;
			for (int i = 1; vec[i].code != ART_END; i++) {
				if (vec[i].x < x0) x0 = vec[i].x;
				if (vec[i].x > x1) x1 = vec[i].x;
				if (vec[i].y < y0) y0 = vec[i].y;
				if (vec[i].y > y1) y1 = vec[i].y;
			}
		}
		free(vec);
	}

	return Common::Rect(static_cast<int>(x0), static_cast<int>(y0), static_cast<int>(x1) + 1, static_cast<int>(y1) + 1);
}

}


// -----------------------------------------------------------------------------
// Construction
// -----------------------------------------------------------------------------

VectorImage::VectorImage(const byte *pFileData, uint fileSize, bool &success, const Common::String &fname) : _pixelData(0), _fname(fname) {
	success = false;
	_bgColor = 0;

	Common::SWFReader reader(pFileData, fileSize);

	// Check SWF signature
	if (reader.readByte() != 'F' || reader.readByte() != 'W' || reader.readByte() != 'S') {
		error("File is not a valid SWF-file");
		return;
	}

	// Check the version
	uint32 version = reader.readByte();
	if (version > MAX_ACCEPTED_FLASH_VERSION) {
		error("File is of version %d. Highest accepted version is %d.", version, MAX_ACCEPTED_FLASH_VERSION);
		return;
	}

	// Readout filesize and compare with the actual size
	if (reader.readUint32LE() != fileSize) {
		error("File is not a valid SWF-file");
		return;
	}

	// Size, frame rate and frame count are not needed
	reader.readRect();
	reader.readUint16LE();
	reader.readUint16LE();

	// Because we are only interested in the first DefineShape-Tag...
	Common::SWFTag tag;
	while (reader.readTag(tag)) {
		switch (tag.type) {
		case Common::kSWFDefineShape:
		case Common::kSWFDefineShape2:
			success = readShape(reader, 2);
			return;
		case Common::kSWFDefineShape3:
			success = readShape(reader, 3);
			return;
		case Common::kSWFSetBackgroundColor:
			_bgColor = reader.readColor(false);
			break;
		default:
			warning("Ignoring tag: %d, %d bytes", tag.type, tag.size);
			break;
		}
		reader.seek(tag.offset + tag.size);
	}

	error("The SWF-file %s has no shape", fname.c_str());
}

VectorImage::~VectorImage() {
	for (int j = _elements.size() - 1; j >= 0; j--)
		for (int i = _elements[j].getPathCount() - 1; i >= 0; i--)
			if (_elements[j].getPathInfo(i).getVec())
				free(_elements[j].getPathInfo(i).getVec());

	free(_pixelData);
}


static ArtBpath *makeBez(const Common::SWFPath &path) {
	ArtBpath *bez = art_new(ArtBpath, path.edges.size() + 2);
	if (!bez)
		error("[makeBez] Cannot allocate memory");

	double curX = path.from.x;
	double curY = path.from.y;
	bez[0].code = ART_MOVETO_OPEN;
	bez[0].x3 = curX;
	bez[0].y3 = curY;

	uint node = 1;
	for (const Common::SWFEdge &edge : path.edges) {
		bez[node].code = edge.isCurve ? ART_CURVETO : ART_LINETO;
		if (edge.isCurve) {
#define WEIGHT (2.0/3.0)
			bez[node].x1 = WEIGHT * edge.control.x + (1 - WEIGHT) * curX;
			bez[node].y1 = WEIGHT * edge.control.y + (1 - WEIGHT) * curY;
			bez[node].x2 = WEIGHT * edge.control.x + (1 - WEIGHT) * edge.to.x;
			bez[node].y2 = WEIGHT * edge.control.y + (1 - WEIGHT) * edge.to.y;
		}
		curX = edge.to.x;
		curY = edge.to.y;
		bez[node].x3 = curX;
		bez[node].y3 = curY;
		node++;
	}
	bez[node].code = ART_END;

	return bez;
}


// -----------------------------------------------------------------------------

bool VectorImage::readShape(Common::SWFReader &reader, int shapeVersion) {
	Common::SWFShape shape;
	if (!shape.read(reader, shapeVersion))
		return false;

	_boundingBox = Common::Rect(shape.bounds.left, shape.bounds.top, shape.bounds.right + 1, shape.bounds.bottom + 1);

	for (const Common::SWFShapeLayer &layer : shape.layers) {
		_elements.push_back(VectorImageElement());
		VectorImageElement &element = _elements.back();

		for (const Common::SWFFillStyle &fill : layer.fills) {
			// Only "solid fill" is supported.
			if (fill.type != Common::SWFFillStyle::kSolid)
				return false;
			element._fillStyles.push_back(fill.color);
		}
		for (const Common::SWFLineStyle &line : layer.lines)
			element._lineStyles.push_back(VectorImageElement::LineStyleType(line.width, line.color));
		for (const Common::SWFPath &path : layer.paths)
			element._pathInfos.push_back(VectorPathInfo(makeBez(path), path.edges.size() + 1, path.line, path.fill0, path.fill1));

		element._boundingBox = CalculateBoundingBox(element);
	}

	return true;
}


// -----------------------------------------------------------------------------

bool VectorImage::fill(const Common::Rect *pFillRect, uint color) {
	error("Fill() is not supported.");
	return false;
}


// -----------------------------------------------------------------------------

uint VectorImage::getPixel(int x, int y) {
	error("GetPixel() is not supported. Returning black.");
	return 0;
}

// -----------------------------------------------------------------------------

bool VectorImage::setContent(const byte *pixeldata, uint size, uint offset, uint stride) {
	error("SetContent() is not supported.");
	return 0;
}

bool VectorImage::blit(int posX, int posY,
					   int flipping,
					   Common::Rect *pPartRect,
					   uint color,
					   int width, int height,
					   RectangleList *updateRects) {
	static VectorImage *oldThis = 0;
	static int              oldWidth = -2;
	static int              oldHeight = -2;

	// If width or height to 0, nothing needs to be shown.
	if (width == 0 || height == 0)
		return true;

	// Determine if the old image in the cache can not be reused and must be recalculated
	if (!(oldThis == this && oldWidth == width && oldHeight == height)) {
		render(width, height);

		oldThis = this;
		oldHeight = height;
		oldWidth = width;
	}

	RenderedImage *rend = new RenderedImage();

	rend->replaceContent(_pixelData, width, height);
	rend->blit(posX, posY, flipping, pPartRect, color, width, height, updateRects);

	delete rend;

	return true;
}

} // End of namespace Sword25
