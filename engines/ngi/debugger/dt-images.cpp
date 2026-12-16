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


#include "common/system.h"
#include "common/str-enc.h"
#include "common/textconsole.h"

#include "graphics/managed_surface.h"
#include "graphics/surface.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"

namespace NGI {
namespace DT {

const ImGuiImage &ImageCache::get(const Common::String &key) const {
	Common::HashMap<Common::String, ImGuiImage>::const_iterator it = _images.find(key);

	return it == _images.end() ? _none : it->_value;
}

const ImGuiImage &ImageCache::put(const Common::String &key, const Graphics::Surface &surface, const byte *palette, int palCount) {
	drop(key);

	void *texture = g_system->getImGuiTexture(surface, palette, palCount);
	if (!texture)
		return _none;

	ImGuiImage image;
	image.id = (ImTextureID)texture;
	image.width = surface.w;
	image.height = surface.h;
	_images[key] = image;

	return _images[key];
}

void ImageCache::drop(const Common::String &key) {
	Common::HashMap<Common::String, ImGuiImage>::iterator it = _images.find(key);
	if (it == _images.end())
		return;

	g_system->freeImGuiTexture((void *)it->_value.id);
	_images.erase(it);
}

void ImageCache::clear() {
	for (Common::HashMap<Common::String, ImGuiImage>::iterator it = _images.begin(); it != _images.end(); ++it)
		g_system->freeImGuiTexture((void *)it->_value.id);

	_images.clear();
}

const ImGuiImage &putManaged(ImageCache &cache, const Common::String &key, Graphics::ManagedSurface &surface) {
	return cache.put(key, surface.rawSurface());
}

ImVec2 showImage(const ImGuiImage &image, float zoom, bool chessBoard) {
	const ImVec2 size(image.width * zoom, image.height * zoom);
	const ImVec2 pos = ImGui::GetCursorScreenPos();

	if (chessBoard) {
		ImDrawList *list = ImGui::GetWindowDrawList();
		const float cell = 8.0f;

		for (float y = 0; y < size.y; y += cell) {
			for (float x = 0; x < size.x; x += cell) {
				const bool odd = ((int)(x / cell) + (int)(y / cell)) & 1;

				list->AddRectFilled(ImVec2(pos.x + x, pos.y + y), ImVec2(MIN(pos.x + x + cell, pos.x + size.x), MIN(pos.y + y + cell, pos.y + size.y)),
					odd ? IM_COL32(215, 215, 215, 255) : IM_COL32(180, 180, 180, 255));
			}
		}
	}

	ImGui::Image(image.id, size);
	ImGui::GetWindowDrawList()->AddRect(pos, ImVec2(pos.x + size.x, pos.y + size.y), IM_COL32(255, 255, 255, 255));

	return pos;
}

Common::String toUtf8(const Common::String &gameText) {
	// the XML projects (201501 on) are UTF-8 already
	if (g_ngi && g_ngi->usesXMLProject())
		return gameText;

	return Common::U32String(gameText, Common::kWindows1251).encode(Common::kUtf8);
}

Common::String formatSize(uint64 bytes) {
	if (bytes < 1024)
		return Common::String::format("%u B", (uint)bytes);
	if (bytes < 1024 * 1024)
		return Common::String::format("%.1f KB", bytes / 1024.0);

	return Common::String::format("%.2f MB", bytes / (1024.0 * 1024.0));
}

} // namespace DT
} // namespace NGI
