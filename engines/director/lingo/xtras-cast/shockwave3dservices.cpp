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

#include "director/director.h"
#include "director/lingo/lingo.h"
#include "director/lingo/xtras-cast/shockwave3dservices.h"

namespace Director {

static const char *const rendererNames[] = { "auto", "openGL", "directX7_0", "directX5_2", "software", nullptr };
static const char *const formatNames[] = { "rgba8888", "rgba8880", "rgba5650", "rgba5551", "rgba5550", "rgba4444", nullptr };
static const char *const modifierNames[] = { "collision", "bonesPlayer", "keyframePlayer", "toon", "lod", "meshDeform", "sds", "inker", nullptr };
static const char *const primitiveNames[] = { "sphere", "box", "cylinder", "plane", "particle", nullptr };

static Datum makeSymbol(const Common::String &name) {
	Datum result(name);
	result.type = SYMBOL;
	return result;
}

static Datum makeList(const char *const *names) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;
	for (int i = 0; names[i]; i++)
		result.u.farr->arr.push_back(makeSymbol(names[i]));
	return result;
}

static Datum makeList(const Common::Array<int> &numbers) {
	Datum result;
	result.type = ARRAY;
	result.u.farr = new FArray;
	for (int number : numbers)
		result.u.farr->arr.push_back(Datum(number));
	return result;
}

// Returns nullptr if it is no symbol or none of the names
static const char *findSymbol(const Datum &value, const char *const *names, bool isStrict) {
	if (value.type != SYMBOL) {
		g_lingo->lingoError("Symbol expected");
		return nullptr;
	}

	for (int i = 0; names[i]; i++)
		if (value.u.s->equalsIgnoreCase(names[i]))
			return names[i];
	if (isStrict)
		g_lingo->lingoError("Invalid parameter");

	return nullptr;
}

RendererServicesObject *RendererServicesObject::get() {
	if (g_lingo->_rendererServices.type != OBJECT)
		g_lingo->_rendererServices = Datum(new RendererServicesObject());
	return static_cast<RendererServicesObject *>(g_lingo->_rendererServices.u.obj);
}

Common::String RendererServicesObject::asString() {
	return "renderServices( Global )";
}

static const char *const propNames[] = {
	"renderer", "rendererDeviceList", "modifiers", "primitives", "textureRenderFormat", "depthBufferDepth", "colorBufferDepth"
};

bool RendererServicesObject::hasProp(const Common::String &propName) {
	for (auto &name : propNames)
		if (propName.equalsIgnoreCase(name))
			return true;
	return propName.equalsIgnoreCase("multiTexturing") && g_director->getVersion() >= 1150;
}

Datum RendererServicesObject::getProp(const Common::String &propName) {
	static const char *const devices[] = { "software", nullptr };

	if (propName.equalsIgnoreCase("renderer"))
#ifdef USE_DIRECTOR_3D
		return makeSymbol("software");
#else
		return makeSymbol("auto");	// The active3dRenderer without the 3D xtra
#endif
	if (propName.equalsIgnoreCase("rendererDeviceList"))
		return makeList(devices);
	if (propName.equalsIgnoreCase("modifiers"))
		return makeList(modifierNames);
	if (propName.equalsIgnoreCase("primitives"))
		return makeList(primitiveNames);
	if (propName.equalsIgnoreCase("textureRenderFormat"))
		return makeSymbol(_textureRenderFormat);
	if (propName.equalsIgnoreCase("depthBufferDepth"))
		return Datum(_depthBufferDepth);
	if (propName.equalsIgnoreCase("colorBufferDepth"))
		return Datum(32);
	if (propName.equalsIgnoreCase("multiTexturing") && g_director->getVersion() >= 1150)
		return Datum(_multiTexturing);

	g_lingo->lingoError("Property not found: %s", propName.c_str());
	return Datum();
}

void RendererServicesObject::setProp(const Common::String &propName, const Datum &value, bool force) {
	if (propName.equalsIgnoreCase("renderer")) {
		findSymbol(value, rendererNames, true);
	} else if (propName.equalsIgnoreCase("textureRenderFormat")) {
		if (const char *format = findSymbol(value, formatNames, true))
			_textureRenderFormat = format;
	} else if (propName.equalsIgnoreCase("depthBufferDepth")) {
		_depthBufferDepth = value.asInt();
	} else if (propName.equalsIgnoreCase("multiTexturing") && g_director->getVersion() >= 1150) {
		if (value.isNumeric())
			_multiTexturing = value.asInt();
		else
			g_lingo->lingoError("Wrong type");
	} else {
		g_lingo->lingoError("Property not found: %s", propName.c_str());
	}
}

Datum RendererServicesObject::getPreferredRenderer() const {
	return makeSymbol(_preferredRenderer);
}

void RendererServicesObject::setPreferredRenderer(const Datum &value) {
	const char *name = findSymbol(value, rendererNames, false);
	if (value.type == SYMBOL)
		_preferredRenderer = name ? name : "auto";
}

static void m_getHardwareInfo(int nargs) {
	Datum result;
	result.type = PARRAY;
	result.u.parr = new PArray;

	Common::Array<PCell> &cells = result.u.parr->arr;
	cells.push_back(PCell(makeSymbol("present"), Datum(0)));
	cells.push_back(PCell(makeSymbol("vendor"), Datum("Unknown")));
	cells.push_back(PCell(makeSymbol("model"), Datum("Unknown")));
	cells.push_back(PCell(makeSymbol("version"), Datum("Unknown")));
	cells.push_back(PCell(makeSymbol("maxTextureSize"), makeList({ 4096, 4096 })));
	cells.push_back(PCell(makeSymbol("supportedTextureRenderFormats"), makeList(formatNames)));
	cells.push_back(PCell(makeSymbol("textureUnits"), Datum(1)));
	cells.push_back(PCell(makeSymbol("depthBufferRange"), makeList({ 16, 24, 32 })));
	cells.push_back(PCell(makeSymbol("colorBufferRange"), makeList({ 16, 32 })));
	g_lingo->push(result);
}

// services.modifiers.count
static void m_count(int nargs) {
	const Datum prop = g_lingo->pop();
	const Datum list = RendererServicesObject::get()->getProp(prop.asString());
	if (list.type != ARRAY)
		g_lingo->lingoError("List expected");
	g_lingo->push(Datum(list.type == ARRAY ? (int)list.u.farr->arr.size() : 0));
}

// services.modifiers[1] returns the whole list in Director
static void m_getProp(int nargs) {
	g_lingo->pop();
	const Datum prop = g_lingo->pop();
	g_lingo->push(RendererServicesObject::get()->getProp(prop.asString()));
}

static const MethodProto servicesMethods[] = {
	{ "count",				m_count,			1, 1, 850 },
	{ "getHardwareInfo",	m_getHardwareInfo,	0, 0, 850 },
	{ "getProp",			m_getProp,			2, 2, 850 },
	{ nullptr, nullptr, 0, 0, 0 }
};

void RendererServicesObject::initMethods() {
	ValueObject::initMethods(servicesMethods);
}

void LingoValues::b_getRendererServices(int nargs) {
	RendererServicesObject::get();
	g_lingo->push(g_lingo->_rendererServices);
}

// The byte of the pixel which is the first one in Windows
static int getHeight(const ImageObject &image, int x, int y) {
	const Graphics::Surface &surface = image.getSurface();
	if (x >= surface.w || y >= surface.h)
		return 0;

	const int depth = image.getDepth();
	if (depth > 16)
		return image.getColorAt(x, y) & 255;
	if (depth == 16)
		return ((image.getColorAt(x, y) >> 11 & 31) << 5 & 255) | (image.getColorAt(x, y) >> 3 & 31);

	// These are inverted, and up to eight of them are in one byte
	const int count = 8 / depth;
	int value = 0;
	for (int i = 0; i < count; i++) {
		uint32 pixel = 0;
		image.getPixel(x / count * count + i, y, pixel);
		value = value << depth | (pixel & ((1 << depth) - 1));
	}

	return 255 - value;
}

// bumpMapToNormalMap(image, bumpiness): the direction of the surface as a color
void LingoValues::b_bumpMapToNormalMap(int nargs) {
	Common::Array<Datum> args(nargs);
	for (int i = nargs - 1; i >= 0; i--)
		args[i] = g_lingo->pop();
	const ImageObject *source = nargs ? toImage(args[0]) : nullptr;
	if (nargs != 2 || !source || args[1].type != INT) {
		g_lingo->lingoError(nargs != 2 ? "Wrong number of parameters" : source ? "Integer expected" : "Object expected");
		return;
	}

	Graphics::Surface surface;
	surface.create(source->getSurface().w, source->getSurface().h, Graphics::PixelFormat::createFormatRGBA32());

	for (int y = 0; y < surface.h; y++) {
		for (int x = 0; x < surface.w; x++) {
			const int height = getHeight(*source, x, y);
			Math::Vector3d normal((height - getHeight(*source, x, y + 1)) * args[1].u.i / 255.0f, (height - getHeight(*source, x + 1, y)) * args[1].u.i / 255.0f, 1);
			normal.normalize();
			byte color[3];
			for (int i = 0; i < 3; i++)
				color[i] = (byte)((normal.getValue(i) + 1) * 127.5f);

			surface.setPixel(x, y, surface.format.RGBToColor(color[0], color[1], color[2]));
		}
	}

	ImageObject *image = new ImageObject(surface);
	image->setUseAlpha(true);
	surface.free();
	g_lingo->push(Datum(image));
}

} // End of namespace Director
