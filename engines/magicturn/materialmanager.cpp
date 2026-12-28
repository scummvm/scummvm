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

#include "common/debug.h"
#include "common/textconsole.h"

#include "graphics/managed_surface.h"

#include "magicturn/detection.h"
#include "magicturn/materialmanager.h"

namespace MagicTurn {

MaterialManager::MaterialManager(Renderer &gfx) : _gfx(gfx), _textureArchive("textures.lib") {
	const NResArchive archive("materls.lib");
	for (const NResArchive::Entry &entry : archive.getEntries()) {
		Common::ScopedPtr<Common::SeekableReadStream> stream(archive.createReadStreamForEntry(entry));
		_materials[entry.name] = loadMaterial(*stream, entry);
	}
}

static Material::Kind getKind(const Common::String &name) {
	if (name.contains("MOUTH"))
		return Material::kKindMouth;
	if (name.contains("EYE"))
		return Material::kKindEyes;
	if (name.contains("SHADOW"))
		return Material::kKindShadow;
	if (name.contains("CCL"))
		return Material::kKindAnimated;
	return Material::kKindPlain;
}

Material MaterialManager::loadMaterial(Common::SeekableReadStream &stream, const NResArchive::Entry &entry) {
	const uint32 kFlagTransparent = 0xC;
	const int kHeaderSize = 14;
	const int kPhaseSize = 34;
	const int kTextureOffset = 18;

	const uint count = stream.readUint16LE();
	if (count == 0 || stream.size() < kHeaderSize + (int)count * kPhaseSize)
		error("Invalid material %s", entry.name.c_str());

	Material material;
	for (uint i = 0; i < count; i++) {
		stream.seek(kHeaderSize + i * kPhaseSize + kTextureOffset);
		material.textures.push_back(stream.readString(0, kPhaseSize - kTextureOffset));
	}

	// Apart from the texture, all the phases have the same properties
	stream.seek(kHeaderSize + 3);
	const byte opacity = stream.readByte(); // In percent
	const byte diffuse = stream.readByte();
	stream.skip(3);
	const byte specular = stream.readByte();
	stream.skip(3);
	const byte sparkle = stream.readByte();

	material.kind = getKind(entry.name);
	material.opacity = opacity * 255 / 100;
	material.diffuse = diffuse / 255.0f;
	material.specular = specular / 255.0f;
	material.shininess = 1.0f + sparkle / 13.0f;
	material.sparkleInterval = sparkle;
	material.isBackground = entry.name.equalsIgnoreCase("|vdrsl3_h09|"); // The horizon
	material.blendMode = entry.attribute1 & kFlagTransparent ? kBlendAlpha : kBlendNone;
	if (entry.name.contains("GLOW")) {
		material.blendMode = kBlendAdditive;
		material.opacity = 255;
	}
	return material;
}

const Material &MaterialManager::getMaterial(const Common::String &name) const {
	const MaterialMap::const_iterator material = _materials.find(name);
	if (material == _materials.end())
		error("Could not find material %s", name.c_str());
	return material->_value;
}

const Texture *MaterialManager::getTexture(const Common::String &name) {
	Common::SharedPtr<Texture> &texture = _textures[name];
	if (!texture) {
		debugC(kDebugLoading, "Loading texture %s", name.c_str());
		Common::ScopedPtr<Common::SeekableReadStream> stream(_textureArchive.createReadStreamForMember(Common::Path(name)));
		if (!stream)
			error("Could not find texture %s", name.c_str());
		texture.reset(loadTexture(*stream, _gfx));
	}
	return texture.get();
}

Texture *MaterialManager::loadTexture(Common::SeekableReadStream &stream, Renderer &gfx) {
	const uint kMaxSize = 256;
	const uint kMaxLevelCount = 9;
	const uint32 tag = stream.readUint32BE();
	const uint32 width = stream.readUint32LE();
	const uint32 height = stream.readUint32LE();
	const uint32 levelCount = stream.readUint32LE();
	stream.skip(3 * 4);
	const uint32 formatCode = stream.readUint32LE();
	if (tag != MKTAG('T', 'e', 'x', 'm') || width > kMaxSize || height > kMaxSize || levelCount == 0 || levelCount > kMaxLevelCount)
		error("Invalid texture");

	Graphics::PixelFormat format;
	switch (formatCode) {
	case 565:
		format = Graphics::PixelFormat(2, 5, 6, 5, 0, 11, 5, 0, 0);
		break;
	case 4444:
		format = Graphics::PixelFormat(2, 4, 4, 4, 4, 8, 4, 0, 12);
		break;
	default:
		error("Unknown texture format %d", formatCode);
	}

	Common::Array<Graphics::ManagedSurface> mipmaps(levelCount);
	for (uint level = 0; level < levelCount; level++) {
		Graphics::ManagedSurface &surface = mipmaps[level];
		surface.create(MAX<uint>(width >> level, 1), MAX<uint>(height >> level, 1), format);
		for (int y = 0; y < surface.h; y++) {
			for (int x = 0; x < surface.w; x++)
				*(uint16 *)surface.getBasePtr(x, y) = stream.readUint16LE();
		}
		surface.convertToInPlace(Graphics::PixelFormat::createFormatRGBA32());
	}
	return gfx.createTexture(mipmaps.data(), levelCount, true);
}

} // End of namespace MagicTurn
