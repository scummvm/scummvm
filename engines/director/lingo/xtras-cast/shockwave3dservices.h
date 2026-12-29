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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DSERVICES_H
#define DIRECTOR_LINGO_XTRAS_CAST_SHOCKWAVE3DSERVICES_H

#include "director/lingo/lingo-object.h"
#include "director/lingo/lingo-values.h"

namespace Director {

// getRendererServices(), there is only one. The renderer is always the software
// one, so most of its properties are only kept.
class RendererServicesObject : public ValueObject<RendererServicesObject> {
public:
	RendererServicesObject() : ValueObject("renderer") {}

	static RendererServicesObject *get();
	static void initMethods();

	Common::String asString() override;
	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;

	const Common::String &getTextureRenderFormat() const { return _textureRenderFormat; }
	Datum getPreferredRenderer() const;
	void setPreferredRenderer(const Datum &value);

private:
	Common::String _preferredRenderer = "auto";
	Common::String _textureRenderFormat = "rgba5551";
	int _depthBufferDepth = 24;
	int _multiTexturing = 1;
};

namespace LingoValues {

void b_getRendererServices(int nargs);
void b_bumpMapToNormalMap(int nargs);

} // End of namespace LingoValues

} // End of namespace Director

#endif
