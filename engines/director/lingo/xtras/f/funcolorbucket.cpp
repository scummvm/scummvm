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

#include "common/memstream.h"

#include "graphics/managed_surface.h"

#include "image/bmp.h"

#include "director/director.h"
#include "director/cast.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/window.h"
#include "director/castmember/bitmap.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-utils.h"
#include "director/lingo/lingo-values.h"
#include "director/lingo/xtras/f/fileio.h"
#include "director/lingo/xtras/f/funcolorbucket.h"

/**************************************************
 *
 * USED IN:
 * JumpStart Explorers
 *
 **************************************************/

/*
-- xtra funColorBucket
new object me
-- Template handlers --
* fbiPaintBucket integer x, integer y, integer red, integer grn, integer blue-- paint fill
* fbiScreenGrab integer left, integer top, integer right, integer bottom, string filenm
* fbiScreenGrabCast integer left, integer top, integer right, integer bottom, int membernum, * castlibnum
 */

namespace Director {

static const int kMaxGrabSize = 16384;	// Safety limit

const char *FunColorBucketXtra::xlibName = "funColorBucket";
const XlibFileDesc FunColorBucketXtra::fileNames[] = {
	{ "rmlpaint",	nullptr },
	{ nullptr,		nullptr },
};

static const MethodProto xlibMethods[] = {
	{ nullptr, nullptr, 0, 0, 0 }
};

static const BuiltinProto xlibBuiltins[] = {
	{ "fbiPaintBucket", FunColorBucketXtra::m_fbiPaintBucket, 5, 5, 500, HBLTIN },
	{ "fbiScreenGrab", FunColorBucketXtra::m_fbiScreenGrab, 5, 5, 500, HBLTIN },
	{ "fbiScreenGrabCast", FunColorBucketXtra::m_fbiScreenGrabCast, 6, 6, 500, HBLTIN },
	{ nullptr, nullptr, 0, 0, 0, VOIDSYM }
};

FunColorBucketXtraObject::FunColorBucketXtraObject(ObjectType objType) : Object<FunColorBucketXtraObject>("FunColorBucket") {
	_objType = objType;
}

bool FunColorBucketXtraObject::hasProp(const Common::String &propName) {
	return (propName == "name");
}

Datum FunColorBucketXtraObject::getProp(const Common::String &propName) {
	if (propName == "name")
		return Datum(FunColorBucketXtra::xlibName);
	warning("FunColorBucketXtra::getProp: unknown property '%s'", propName.c_str());
	return Datum();
}

void FunColorBucketXtra::open(ObjectType type, const Common::Path &path) {
	FunColorBucketXtraObject::initMethods(xlibMethods);
	FunColorBucketXtraObject *xobj = new FunColorBucketXtraObject(type);
	if (type == kXtraObj) {
		g_lingo->_openXtras.push_back(xlibName);
		g_lingo->_openXtraObjects.push_back(xobj);
	}

	g_lingo->exposeXObject(xlibName, xobj);
	g_lingo->initBuiltIns(xlibBuiltins);
}

void FunColorBucketXtra::close(ObjectType type) {
	FunColorBucketXtraObject::cleanupMethods();
	g_lingo->_globalvars[xlibName] = Datum();

}

// shortcut: pixels are repeated or left out, Windows also combines the lines it leaves out. Change it once a title makes pictures smaller.
ImageObject *FunColorBucketXtra::grabStage(const int *rect, int width, int height) {
	const ImageObject stage(g_director->getCurrentWindow());
	const int fullWidth = rect[2] - rect[0], fullHeight = rect[3] - rect[1];
	if (width <= 0 || height <= 0 || width > kMaxGrabSize || height > kMaxGrabSize)
		return nullptr;

	ImageObject *image = new ImageObject(width, height, stage.getDepth(), false, stage.getClut());
	image->fill(0, 0, width, height, image->isIndexed() ? 255 : 0xff000000);

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++) {
			uint32 pixel;
			if (stage.getPixel(rect[0] + (int64)x * fullWidth / width, rect[1] + (int64)y * fullHeight / height, pixel))
				image->storePixel(x, y, pixel);
		}
	}

	return image;
}

bool FunColorBucketXtra::writePicture(const Common::String &path, const ImageObject &image) {
	Common::MemoryWriteStreamDynamic stream(DisposeAfterUse::YES);
	Common::ScopedPtr<Graphics::Surface, Graphics::SurfaceDeleter> picture(image.getRGBImage());
	return Image::writeBMP(stream, *picture) && FileIOXtra::writeFile(path, Common::Array<byte>(stream.getData(), stream.size()));
}

bool FunColorBucketXtra::putPicture(const CastMemberID &id, const ImageObject &image) {
	Movie *movie = g_director->getCurrentMovie();
	Cast *cast = movie->getCast(id);
	if (!cast || id.member < 1 || !cast->createCastMember(id.member, "bitmap"))
		return false;
	static_cast<BitmapCastMember *>(cast->getCastMember(id.member))->setImage(image);
	movie->getScore()->refreshPointersForCastMemberID(id);
	return true;
}

static void popNumbers(int *numbers, int count) {
	while (count--)
		numbers[count] = g_lingo->pop().asInt();
}

// Fills on the stage itself, so the next change of the sprites removes it.
// Returns the old color.
void FunColorBucketXtra::m_fbiPaintBucket(int nargs) {
	int args[5];
	popNumbers(args, 5);
	Window *window = g_director->getCurrentWindow();
	Graphics::Surface *surface = window->getSurface()->surfacePtr();
	ImageObject stage(window);
	uint32 pixel;
	if (!stage.getPixel(args[0], args[1], pixel)) {
		g_lingo->push(Datum(-1));
		return;
	}

	const uint32 color = stage.getColorAt(args[0], args[1]);
	const uint32 oldPixel = surface->getPixel(args[0], args[1]);
	const uint32 newPixel = g_director->_wm->findBestColor(args[2] & 0xff, args[3] & 0xff, args[4] & 0xff);
	if (newPixel != oldPixel) {
		Graphics::FloodFill fill(surface, oldPixel, newPixel);
		fill.addSeed(args[0], args[1]);
		fill.fill();
		window->addDirtyRect(Common::Rect(surface->w, surface->h));
	}

	g_lingo->push(Datum((int)((color >> 16 & 0xff) | (color & 0xff00) | (color & 0xff) << 16)));
}

void FunColorBucketXtra::m_fbiScreenGrab(int nargs) {
	const Common::String path = g_lingo->pop().asString();
	int rect[4];
	popNumbers(rect, 4);
	g_lingo->pushVoid();

	Common::ScopedPtr<ImageObject> image(grabStage(rect, rect[2] - rect[0], rect[3] - rect[1]));
	if (image && !writePicture(path, *image))
		warning("FunColorBucketXtra::m_fbiScreenGrab(): Cannot write '%s'", path.c_str());
}

// Replaces the member
void FunColorBucketXtra::m_fbiScreenGrabCast(int nargs) {
	int args[6];
	popNumbers(args, 6);
	g_lingo->pushVoid();

	const CastMemberID id(args[4], args[5]);
	Common::ScopedPtr<ImageObject> image(grabStage(args, args[2] - args[0], args[3] - args[1]));
	if (!image || !putPicture(id, *image))
		warning("FunColorBucketXtra::m_fbiScreenGrabCast(): Cannot put the picture into %s", id.asString().c_str());
}

} // End of namespace Director
