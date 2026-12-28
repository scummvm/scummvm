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

#ifndef DIRECTOR_LINGO_LINGO_FILTER_H
#define DIRECTOR_LINGO_LINGO_FILTER_H

#include "director/lingo/lingo-values.h"

namespace Director {

enum FilterType {
	kFilterBlur,
	kFilterDropShadow,
	kFilterGlow,
	kFilterBevel,
	kFilterGradientGlow,
	kFilterGradientBevel,
	kFilterAdjustColor,
	kFilterConvolution,
	kFilterDisplacement
};

struct FilterProp;

// 32-bit pixels as ARGB, not premultiplied. The last line is the first one here: the
// filters count from there, which decides the direction of angles and the like.
struct FilterImage {
	FilterImage(int width, int height) : w(width), h(height), pixels(width * height, 0) {}

	uint32 &at(int x, int y) { return pixels[y * w + x]; }
	uint32 at(int x, int y) const { return pixels[y * w + x]; }

	int w, h;
	Common::Array<uint32> pixels;
};

// newColorRatio(), the colors of the gradient filters, D11+
class ColorRatioObject : public ValueObject<ColorRatioObject> {
public:
	ColorRatioObject(uint32 rgb, int ratio, int alpha) : ValueObject("ColorRatio"), _rgb(rgb & 0xffffff), _ratio(ratio), _alpha(alpha) {}

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	uint32 _rgb;
	int _ratio;
	int _alpha;
};

// filter(), D11+
class FilterObject : public ValueObject<FilterObject> {
public:
	explicit FilterObject(FilterType type);
	FilterObject(const FilterObject &src);

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override { setValue(propName, value); }
	// Returns false after an error
	bool setValue(const Common::String &propName, const Datum &value);

	// Rectangles are left, top, right and bottom in the usual direction
	void apply(FilterImage &image, const Common::Rect &rect) const;
	// Where the filter draws, if there is a picture in the rectangle
	Common::Rect growRect(const Common::Rect &rect) const;
	// The same as long as the filter does the same
	Common::String getState() const;

	const FilterType _type;
	double _colorMatrix[20];	// Of adjustColorFilter: 4 rows for red, green, blue and alpha

private:
	const FilterProp *findProp(const Common::String &propName, int *index = nullptr) const;
	const Datum &get(const char *propName) const;
	int getInt(const char *propName) const { return get(propName).asInt(); }
	double getFloat(const char *propName) const { return get(propName).asFloat(); }
	uint32 getColor(const char *propName) const;
	void updateColorMatrix();
	void getShift(int &x, int &y, int &fractionX, int &fractionY) const;
	void getMargin(int &x, int &y) const;
	Common::Array<uint32> getGradient() const;

	void applyBlur(FilterImage &image, const Common::Rect &area) const;
	void applyShadow(FilterImage &image, const Common::Rect &area) const;
	void applyBevel(FilterImage &image, const Common::Rect &area) const;
	void applyColorMatrix(FilterImage &image, const Common::Rect &area) const;
	void applyConvolution(FilterImage &image, const Common::Rect &area) const;
	void applyDisplacement(FilterImage &image, const Common::Rect &area) const;

	Common::Array<Datum> _values;	// Of the properties
};

namespace LingoFilter {

void initMethods();
void cleanupMethods();

FilterObject *toFilter(const Datum &d);

// To be called for each new entry of a list. Returns false for something else than a
// filter in the filterList of a sprite.
bool prepareEntry(const Datum &list, Datum &value);

void m_imageApplyFilter(int nargs);

void b_filter(int nargs);
void b_newColorRatio(int nargs);

} // End of namespace LingoFilter

} // End of namespace Director

#endif
