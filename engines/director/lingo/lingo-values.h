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
#ifndef DIRECTOR_LINGO_LINGO_VALUES_H
#define DIRECTOR_LINGO_LINGO_VALUES_H

#include "common/ptr.h"

#include "graphics/surface.h"

#include "math/matrix4.h"
#include "math/vector3d.h"

#include "director/shape-mask.h"
#include "director/lingo/lingo.h"
#include "director/lingo/lingo-object.h"

namespace Director {

// Data types which look like built-in ones, but are objects for the interpreter.
// As with lists, assigning them does not make a copy, duplicate() does.
template <typename Derived>
class ValueObject : public Object<Derived> {
public:
	ValueObject(const char *name) : Object<Derived>(name) {
		this->_objType = kValueObj;
	}
	ValueObject(const ValueObject &src) : Object<Derived>(src) {}

	// Makes this the value of a property of another object, which changes
	// together with it
	void setOwner(const Datum &owner, const Common::String &prop) {
		_owner = owner;
		_ownerProp = prop;
	}

protected:
	void changed() {
		if (_owner.type == OBJECT)
			_owner.u.obj->setProp(_ownerProp, Datum(this));
	}

	Datum _owner;
	Common::String _ownerProp;
};

// rgb(), paletteIndex() and color(), D7+
class ColorObject : public ValueObject<ColorObject> {
public:
	ColorObject(byte r, byte g, byte b);
	ColorObject(byte paletteIndex);
	ColorObject(const ColorObject &src);

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool equals(const AbstractObject *obj) const override;
	bool binaryOp(char op, const Datum &d1, const Datum &d2, Datum &result) override;

	void getRGB(byte &r, byte &g, byte &b) const;
	int getPaletteIndex() const { return _isPaletteIndex ? _paletteIndex : -1; }	// -1 for RGB colors

private:
	bool _isPaletteIndex;
	byte _paletteIndex = 0;
	byte _rgb[3] = {};
};

// date() and the systemDate, D7+
class DateObject : public ValueObject<DateObject> {
public:
	DateObject(int day, int seconds = 0);

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool equals(const AbstractObject *obj) const override;
	bool binaryOp(char op, const Datum &d1, const Datum &d2, Datum &result) override;

	int getDay() const { return _day; }

private:
	int _day;		// Since the start of the year 0
	int _seconds;	// Not looked at by comparisons
};

// vector(), D8.5+
class VectorObject : public ValueObject<VectorObject> {
public:
	VectorObject(const Math::Vector3d &vector);
	VectorObject(const VectorObject &src);

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool equals(const AbstractObject *obj) const override;
	bool binaryOp(char op, const Datum &d1, const Datum &d2, Datum &result) override;

	void set(int index, float value);
	void set(const Math::Vector3d &vector);

	Math::Vector3d _vector;
};

// transform(), D8.5+
class TransformObject : public ValueObject<TransformObject> {
public:
	TransformObject(const Math::Matrix4 &matrix);
	// Shows and changes a matrix which belongs to the owner
	TransformObject(Math::Matrix4 *matrix, const Datum &owner);
	TransformObject(const TransformObject &src);

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	Datum getPropRef(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool equals(const AbstractObject *obj) const override;
	bool binaryOp(char op, const Datum &d1, const Datum &d2, Datum &result) override;

	// Math::Matrix4 has the axes and the position in its columns
	Math::Matrix4 &matrix() const { return *_matrix; }

private:
	Math::Matrix4 _value;
	Math::Matrix4 *_matrix;
};

class FilterObject;
class ImageObject;

// The bytes of a pixel for image.getPixels() and setPixels(), D11.5+. The offsets are the ones of the colors, alpha is -1 without one
struct ImageByteOrder {
	const char *name;
	int size;
	int red, green, blue, alpha;
};

// The optional parameters of image.copyPixels()
struct ImageCopyOptions {
	int ink = kInkTypeCopy;
	int blend = 256;	// Of 256. Without blend the ink is used.
	uint32 foreColor = 0xff000000;
	uint32 backColor = 0xffffffff;
	int foreIndex = -1;	// If the color was given as one
	int backIndex = -1;
	bool useFastQuads = false;
	bool isDithered = false;	// For images with 8 and 16 bits
	const ImageObject *mask = nullptr;
	int maskOffsetX = 0;
	int maskOffsetY = 0;
};

// image() and the image of a member or window, D8+. The ones of a bitmap member and a
// window are references: they are looked up for each access, and changing them changes
// the member or what is shown in the window.
// shortcut: the one of other members is a copy, change it once there is a movie
// which draws into them
class ImageObject : public ValueObject<ImageObject> {
public:
	typedef Common::SharedPtr<Graphics::Surface> SurfacePtr;

	// White. The palette is also used for the indexes given for RGB images.
	ImageObject(int width, int height, int depth, bool hasAlpha, const CastMemberID &clut);
	// A copy of a 32-bit RGBA surface
	explicit ImageObject(const Graphics::Surface &surface);
	explicit ImageObject(const CastMemberID &memberID);
	explicit ImageObject(Window *window);
	ImageObject(const ImageObject &src);
	// The rectangle has to be inside of the image
	ImageObject(const ImageObject &src, const Common::Rect &rect);

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	bool equals(const AbstractObject *obj) const override;

	// Looks up the image of the member. Returns false if there is none any more,
	// the image is empty then.
	bool update();
	const Graphics::Surface &getSurface() const { return *_surface; }
	const CastMemberID &getClut() const { return _clut; }
	bool getUseAlpha() const { return _hasAlpha; }

	// A copy as 32-bit RGBA. The caller has to free it.
	Graphics::Surface *getRGBImage() const;

	// Return false outside of the image
	bool getPixel(int x, int y, uint32 &pixel) const;
	bool setPixel(int x, int y, uint32 pixel);
	// For the ones of getPixels(), 32-bit images only. Missing pixels at the end stay as they are.
	void setPixels(const byte *data, uint size, const ImageByteOrder &order);
	bool fill(int left, int top, int right, int bottom, uint32 pixel);
	void floodFill(int x, int y, uint32 pixel);
	// The lines are inside of the rectangle. They are left, top, right and bottom.
	void drawShape(ImageShapeType type, const int *rect, int lineSize, uint32 linePixel, const uint32 *fillPixel);
	void drawLine(const int *rect, int lineSize, uint32 pixel);
	// The rectangles are left, top, right and bottom. The corners of the quad are the
	// ones for left top, right top, right bottom and left bottom of the source.
	void copyPixels(const ImageObject &src, const int *dstRect, const int *srcRect, const ImageCopyOptions &options);
	void copyPixels(const ImageObject &src, const double *dstQuad, const int *srcRect, const ImageCopyOptions &options);

	// For positions inside of the image
	uint32 getColorAt(int x, int y) const;	// As ARGB
	void storePixel(int x, int y, uint32 pixel) { _surface->setPixel(x, y, getSurfacePixel(pixel)); }
	uint32 getPaletteColor(byte index) const { return 0xff000000 | _palette[index * 3] << 16 | _palette[index * 3 + 1] << 8 | _palette[index * 3 + 2]; }
	bool hasSamePalette(const ImageObject &other) const { return _depth == other._depth && _clut == other._clut; }

	bool isIndexed() const { return _depth <= 8; }
	int getDepth() const { return _depth; }

	// Whether the alpha channel is used. All 32-bit images have one.
	void setUseAlpha(bool useAlpha);
	// The other image has to have 8 bits and the same size
	bool setAlpha(const ImageObject &alpha);
	bool setAlpha(byte alpha);
	// Returns a grayscale image, or 0 if there is no alpha channel
	Datum extractAlpha() const;

	// Return a mask. There is none for the pixels of 16-bit images, this returns 0.
	Datum createMask() const;
	// Everything but the white which is connected to the edges
	Datum createMatte(byte alphaThreshold) const;
	Datum trimWhiteSpace() const;
	// D11+
	void applyFilter(const FilterObject &filter, const Common::Rect &rect);

	// Between colors and pixels, which are palette indexes or ARGB
	Datum getColor(uint32 pixel) const;
	bool getPixel(const Datum &color, uint32 &pixel) const;

private:
	void setClut(const CastMemberID &clut);
	void setPaletteRef(const Datum &value);
	void setModified();
	uint32 getSurfacePixel(uint32 pixel) const;
	void drawMacLine(int x1, int y1, int x2, int y2, int lineSize, uint32 pixel);

	CastMemberID _memberID;	// Null for an image of its own
	Datum _window;	// If it is the one of a window
	CastMemberID _clut;
	SurfacePtr _surface;
	Common::Array<byte> _palette;
	int _depth;
	bool _hasAlpha = false;
};

// createMask() and createMatte() of images, D8+. Lingo can only pass it to copyPixels().
class MaskObject : public ValueObject<MaskObject> {
public:
	explicit MaskObject(const ImageObject &image) : ValueObject("mask"), _image(image) {}

	Common::String asString() override;
	bool equals(const AbstractObject *obj) const override;

	const ImageObject _image;
};

namespace LingoValues {

void initMethods();
void cleanupMethods();

// Return nullptr for values of any other type
ColorObject *toColor(const Datum &d);
VectorObject *toVector(const Datum &d);
TransformObject *toTransform(const Datum &d);
DateObject *toDate(const Datum &d);
// Seconds since 1970, in local time
uint32 getSystemTime();
Datum getDate(uint32 time);
ImageObject *toImage(const Datum &d);

Common::Array<Datum> popArgs(int nargs);

// The method setProp(#name, value) of an object
void m_setProp(int nargs);

Math::Vector3d getMatrixScale(const Math::Matrix4 &matrix);
// In degrees
float getAxisAngle(const Math::Matrix4 &matrix, Math::Vector3d &axis);
// Keeps the position and the scale
void setRotation(Math::Matrix4 &matrix, const Math::Vector3d &axis, float degrees);
// The tiny angles the rounding left between the axes. Director does it for each node it shows.
void removeShear(Math::Matrix4 &matrix);

// The arguments of translate(), rotate() and scale() as a matrix. They are three
// numbers or a vector, and also a point, an axis and an angle for rotate().
bool getTranslation(const Common::Array<Datum> &args, Math::Matrix4 &matrix);
bool getRotation(const Common::Array<Datum> &args, Math::Matrix4 &matrix);
bool getScale(const Common::Array<Datum> &args, Math::Matrix4 &matrix);

void b_color(int nargs);
void b_date(int nargs);
void b_getPixel(int nargs);
void b_image(int nargs);
void b_paletteIndex(int nargs);
void b_rgb(int nargs);
void b_transform(int nargs);
void b_randomVector(int nargs);
void b_vector(int nargs);

} // End of namespace LingoValues

} // End of namespace Director

#endif
