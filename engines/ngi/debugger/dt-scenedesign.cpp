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


#include "common/config-manager.h"
#include "common/events.h"
#include "common/system.h"
#include "common/textconsole.h"

#include "graphics/managed_surface.h"
#include "graphics/surface.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-scenedesign-data.h"

namespace NGI {
namespace DT {

namespace {

const int kTileSize = 2048;
const float kMinZoom = 0.02f;
const float kMaxZoom = 32.0f;

struct Tile {
	Common::String _key;
	int _x;
	int _y;
	int _w;
	int _h;
};

// the place of the scene on a screen: screen = _origin + scene * _scale
struct View {
	ImVec2 _origin;
	float _scale;
};

ImVec2 toScreen(const View &view, float x, float y) {
	return ImVec2(view._origin.x + x * view._scale, view._origin.y + y * view._scale);
}

uint32 withAlpha(uint32 color, float factor) {
	const uint32 alpha = (uint32)(((color >> 24) & 0xFF) * factor);

	return (color & 0x00FFFFFF) | (MIN<uint32>(alpha, 255) << 24);
}

} // End of anonymous namespace

struct SceneDesignState {
	SceneDesign _design;
	bool _valid = false;
	ImageCache _images;
	Common::Array<Tile> _tiles;
	SceneBackgroundOptions _options;
	bool _showBackground = true;
	bool _showGrids = true;
	bool _labels = false;
	bool _live = true;
	bool _showNotes = false;
	double _lastRefresh = 0;
	int _refreshCount = 0;

	bool _layerOn[kSdLayerCount];
	uint32 _layerColor[kSdLayerCount];

	float _zoom = 1.0f;
	ImVec2 _pan;
	bool _fitPending = true;

	int _selected = -1;
	Common::String _selectedKey;
	bool _scrollToSelected = false;
	char _filter[64];
	Common::Array<int> _rows;
	Common::Array<int> _hits;

	bool _overlay = false;
	float _overlayAlpha = 0.8f;
	float _overlayScale = 1.0f;
	float _overlayOffset[2] = { 0, 0 };
	float _overlayFit = 1.0f;

	SceneDesignState() {
		for (int i = 0; i < kSdLayerCount; i++) {
			_layerOn[i] = true;
			_layerColor[i] = sceneLayerInfo(i)._color;
		}

		_filter[0] = 0;
	}
};

namespace {

SceneDesignState *state() {
	return _state->_sceneDesign;
}

// the key that follows an element through a refresh
Common::String elementKey(const SceneElement &element) {
	return Common::String::format("%d/%d/%d/%s/%s", element._layer, element._id, element._copy, element._name.c_str(), element._kind.c_str());
}

void findSelection(SceneDesignState *s) {
	s->_selected = -1;

	if (s->_selectedKey.empty())
		return;

	for (uint i = 0; i < s->_design._elements.size(); i++) {
		if (elementKey(s->_design._elements[i]) == s->_selectedKey) {
			s->_selected = i;
			return;
		}
	}
}

void select(SceneDesignState *s, int index) {
	s->_selected = index;
	s->_selectedKey = index >= 0 ? elementKey(s->_design._elements[index]) : Common::String();
}

void uploadBackground(SceneDesignState *s) {
	s->_images.clear();
	s->_tiles.clear();

	if (!s->_valid || s->_design._width <= 0 || s->_design._height <= 0)
		return;

	Graphics::ManagedSurface surface;

	if (!sceneDesignRenderBackground(s->_design, s->_options, surface) || surface.w <= 0)
		return;

	for (int y = 0; y < surface.h; y += kTileSize) {
		for (int x = 0; x < surface.w; x += kTileSize) {
			Tile tile;

			tile._x = x;
			tile._y = y;
			tile._w = MIN(kTileSize, surface.w - x);
			tile._h = MIN(kTileSize, surface.h - y);
			tile._key = Common::String::format("scenedesign:bg:%d:%d", x, y);

			const Graphics::Surface part = surface.rawSurface().getSubArea(Common::Rect(x, y, x + tile._w, y + tile._h));

			if (s->_images.put(tile._key, part).valid())
				s->_tiles.push_back(tile);
		}
	}

	debug(1, "DT scenedesign window: scene %d, %u textures of the background %d x %d", s->_design._sceneId, s->_tiles.size(), surface.w, surface.h);
}

// collects the scene again; the textures only when asked (a new scene, the Refresh button)
void refresh(SceneDesignState *s, bool background) {
	const bool had = s->_valid;
	const uint64 oldKey = s->_design._key;

	s->_valid = sceneDesignCollect(s->_design);
	s->_lastRefresh = ImGui::GetTime();
	s->_refreshCount++;

	if (!s->_valid) {
		s->_images.clear();
		s->_tiles.clear();
		select(s, -1);
		return;
	}

	findSelection(s);

	if (background || !had || oldKey != s->_design._key) {
		uploadBackground(s);

		if (!had || oldKey != s->_design._key)
			s->_fitPending = true;
	}
}

void fitView(SceneDesignState *s, const ImVec2 &size) {
	if (!s->_valid || s->_design._width <= 0 || s->_design._height <= 0 || size.x < 10 || size.y < 10)
		return;

	const float zoom = MIN(size.x / s->_design._width, size.y / s->_design._height) * 0.97f;

	s->_zoom = CLIP(zoom, kMinZoom, kMaxZoom);
	s->_pan = ImVec2((size.x - s->_design._width * s->_zoom) * 0.5f, (size.y - s->_design._height * s->_zoom) * 0.5f);
	s->_fitPending = false;
}

bool fillOf(int layer) {
	return layer == kSdHit || layer == kSdWalkZone || layer == kSdTrigger || layer == kSdPhysics || layer == kSdExit;
}

void drawGrid(ImDrawList *list, const View &view, const SceneGrid &grid, uint32 color, float alpha, bool lattice) {
	if (grid._cols <= 0 || grid._rows <= 0 || grid._corners.size() < (uint)((grid._cols + 1) * (grid._rows + 1)))
		return;

	const int stride = grid._cols + 1;
	const float cell = fabsf(grid._corners[1].x - grid._corners[0].x) * view._scale;

	if (lattice && cell > 6.0f) {
		const uint32 line = withAlpha(color, 0.35f * alpha);

		for (int row = 0; row <= grid._rows; row++) {
			ImVec2 a = toScreen(view, grid._corners[row * stride].x, grid._corners[row * stride].y);
			ImVec2 b = toScreen(view, grid._corners[row * stride + grid._cols].x, grid._corners[row * stride + grid._cols].y);

			list->AddLine(a, b, line);
		}

		for (int col = 0; col <= grid._cols; col++) {
			ImVec2 a = toScreen(view, grid._corners[col].x, grid._corners[col].y);
			ImVec2 b = toScreen(view, grid._corners[grid._rows * stride + col].x, grid._corners[grid._rows * stride + col].y);

			list->AddLine(a, b, line);
		}
	}

	for (int row = 0; row < grid._rows; row++) {
		for (int col = 0; col < grid._cols; col++) {
			const uint32 value = grid._colors[row * grid._cols + col];

			if (!(value >> 24))
				continue;

			ImVec2 quad[4] = {
				toScreen(view, grid._corners[row * stride + col].x, grid._corners[row * stride + col].y),
				toScreen(view, grid._corners[row * stride + col + 1].x, grid._corners[row * stride + col + 1].y),
				toScreen(view, grid._corners[(row + 1) * stride + col + 1].x, grid._corners[(row + 1) * stride + col + 1].y),
				toScreen(view, grid._corners[(row + 1) * stride + col].x, grid._corners[(row + 1) * stride + col].y)
			};

			list->AddConvexPolyFilled(quad, 4, withAlpha(value, alpha));
		}
	}
}

void drawShape(ImDrawList *list, const View &view, const SceneShape &shape, uint32 color, bool fill, bool selected, float alpha) {
	const uint32 outline = withAlpha(color, alpha);
	const uint32 inner = withAlpha(color, 0.18f * alpha);
	const float thick = selected ? 3.0f : 1.3f;
	const uint32 mark = selected ? withAlpha(sdColor(255, 255, 255), alpha) : outline;

	switch (shape._kind) {
	case SceneShape::kPoint: {
		const ImVec2 p = toScreen(view, shape._points[0].x, shape._points[0].y);
		const float r = selected ? 6.0f : 4.0f;

		list->AddCircleFilled(p, r, withAlpha(color, 0.5f * alpha));
		list->AddCircle(p, r, mark, 0, thick);
		list->AddLine(ImVec2(p.x - r - 2, p.y), ImVec2(p.x + r + 2, p.y), outline);
		list->AddLine(ImVec2(p.x, p.y - r - 2), ImVec2(p.x, p.y + r + 2), outline);
		break;
	}
	case SceneShape::kRect: {
		const ImVec2 a = toScreen(view, shape._points[0].x, shape._points[0].y);
		const ImVec2 b = toScreen(view, shape._points[1].x, shape._points[1].y);

		if (fill)
			list->AddRectFilled(a, b, inner);

		list->AddRect(a, b, mark, 0, 0, thick);
		break;
	}
	case SceneShape::kPolyline:
	case SceneShape::kPolygon: {
		ImVec2 points[64];
		uint count = MIN<uint>(shape._points.size(), 64);

		for (uint i = 0; i < count; i++)
			points[i] = toScreen(view, shape._points[i].x, shape._points[i].y);

		if (count < 2)
			break;

		if (shape._kind == SceneShape::kPolygon && fill && count >= 3)
			list->AddConcavePolyFilled(points, count, inner);

		list->AddPolyline(points, count, mark, shape._kind == SceneShape::kPolygon ? ImDrawFlags_Closed : 0, thick);
		break;
	}
	case SceneShape::kCircle: {
		const ImVec2 p = toScreen(view, shape._points[0].x, shape._points[0].y);

		if (fill)
			list->AddCircleFilled(p, shape._radius * view._scale, inner, 48);

		list->AddCircle(p, shape._radius * view._scale, mark, 48, thick);
		break;
	}
	default:
		break;
	}
}

// the elements of all the layers on the draw list; clip is the visible part of the screen
void drawDesign(SceneDesignState *s, ImDrawList *list, const View &view, const ImVec2 &clipMin, const ImVec2 &clipMax, float alpha) {
	const SceneDesign &design = s->_design;

	for (int layer = 0; layer < kSdLayerCount; layer++) {
		if (!s->_layerOn[layer] || !design._counts[layer])
			continue;

		int labels = 0;

		for (uint i = 0; i < design._elements.size(); i++) {
			const SceneElement &element = design._elements[i];

			if (element._layer != layer || element._shape._kind == SceneShape::kNone)
				continue;

			float left;
			float top;
			float right;
			float bottom;

			element._shape.bounds(left, top, right, bottom);

			const ImVec2 a = toScreen(view, left, top);
			const ImVec2 b = toScreen(view, right, bottom);

			if (b.x < clipMin.x - 8 || a.x > clipMax.x + 8 || b.y < clipMin.y - 8 || a.y > clipMax.y + 8)
				continue;

			const uint32 color = element._color ? element._color : s->_layerColor[layer];

			if (element._grid >= 0 && element._grid < (int)design._grids.size()) {
				if (s->_showGrids)
					drawGrid(list, view, design._grids[element._grid], color, alpha, (int)i == s->_selected);
			} else {
				drawShape(list, view, element._shape, color, fillOf(layer), (int)i == s->_selected, alpha);
			}

			if (s->_labels && labels < 400 && (b.x - a.x > 18 || element._shape._kind == SceneShape::kPoint) && view._scale > 0.15f) {
				char text[16];

				snprintf(text, sizeof(text), "%d", element._id);
				list->AddText(ImVec2(a.x + 3, a.y + 1), withAlpha(color, alpha), text);
				labels++;
			}
		}
	}

	if (s->_layerOn[kSdHero] && design._hasHero) {
		const ImVec2 p = toScreen(view, design._hero.x, design._hero.y);

		list->AddCircle(p, 9.0f, withAlpha(sdColor(255, 255, 255), alpha), 24, 1.5f);
	}

	// the selected grid: its place is outlined, the cells hide it
	if (s->_selected >= 0 && s->_selected < (int)design._elements.size())
		drawShape(list, view, design._elements[s->_selected]._shape, sdColor(255, 255, 255), false, true, alpha);
}

void showLayers(SceneDesignState *s) {
	ImGui::TextUnformatted("Layers");
	ImGui::Separator();

	for (int i = 0; i < kSdLayerCount; i++) {
		ImGui::PushID(i);
		ImGui::Checkbox("##on", &s->_layerOn[i]);
		ImGui::SameLine();

		ImVec4 color = ImGui::ColorConvertU32ToFloat4(s->_layerColor[i]);

		if (ImGui::ColorEdit4("##color", &color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel | ImGuiColorEditFlags_AlphaBar))
			s->_layerColor[i] = ImGui::ColorConvertFloat4ToU32(color);

		ImGui::SameLine();

		if (s->_design._counts[i])
			ImGui::Text("%s (%u)", sceneLayerInfo(i)._name, s->_design._counts[i]);
		else
			ImGui::TextDisabled("%s (0)", sceneLayerInfo(i)._name);

		ImGui::PopID();
	}

	ImGui::Separator();

	if (ImGui::SmallButton("All"))
		for (int i = 0; i < kSdLayerCount; i++)
			s->_layerOn[i] = true;

	ImGui::SameLine();

	if (ImGui::SmallButton("None"))
		for (int i = 0; i < kSdLayerCount; i++)
			s->_layerOn[i] = false;

	ImGui::SameLine();

	if (ImGui::SmallButton("Colors")) {
		for (int i = 0; i < kSdLayerCount; i++)
			s->_layerColor[i] = sceneLayerInfo(i)._color;
	}

	ImGui::Separator();
	ImGui::Checkbox("Background pictures", &s->_showBackground);
	ImGui::Checkbox("Grid cells", &s->_showGrids);
	ImGui::Checkbox("Id labels", &s->_labels);

	bool background = false;

	background |= ImGui::Checkbox("Hidden pictures", &s->_options._hiddenPictures);
	background |= ImGui::Checkbox("Animated objects", &s->_options._animations);

	if (background)
		uploadBackground(s);

	ImGui::Separator();

	if (ImGui::TreeNode("Notes")) {
		for (uint i = 0; i < s->_design._notes.size(); i++)
			ImGui::TextWrapped("%s", s->_design._notes[i].c_str());

		ImGui::TreePop();
	}
}

void showOverlayControls(SceneDesignState *s) {
	ImGui::Checkbox("Overlay on the game", &s->_overlay);

	if (!s->_overlay)
		return;

	ImGui::SameLine();
	ImGui::SetNextItemWidth(90);
	ImGui::SliderFloat("opacity", &s->_overlayAlpha, 0.1f, 1.0f);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(90);
	ImGui::DragFloat("scale", &s->_overlayScale, 0.002f, 0.2f, 5.0f);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(130);
	ImGui::DragFloat2("offset", s->_overlayOffset, 0.5f);
	ImGui::SameLine();

	if (ImGui::SmallButton("Reset")) {
		s->_overlayScale = 1.0f;
		s->_overlayOffset[0] = s->_overlayOffset[1] = 0;
	}

	ImGui::SameLine();

	// the game pixel under the mouse and the window pixel of ImGui are one point of the map
	if (ImGui::SmallButton("Align to mouse")) {
		const Common::Point game = g_system->getEventManager()->getMousePos();
		const ImVec2 mouse = ImGui::GetIO().MousePos;
		const ImGuiViewport *viewport = ImGui::GetMainViewport();
		const float gw = g_system->getWidth();
		const float gh = g_system->getHeight();
		const float scale = MIN(viewport->WorkSize.x / gw, viewport->WorkSize.y / gh) * s->_overlayScale;
		const float baseX = viewport->WorkPos.x + (viewport->WorkSize.x - gw * scale) * 0.5f;
		const float baseY = viewport->WorkPos.y + (viewport->WorkSize.y - gh * scale) * 0.5f;

		s->_overlayOffset[0] = mouse.x - (baseX + game.x * scale);
		s->_overlayOffset[1] = mouse.y - (baseY + game.y * scale);
	}
}

// the layers over the game (the game screen fitted and centered under the menu bar: looked at once)
void drawOverlay(SceneDesignState *s) {
	if (!s->_overlay || !s->_valid)
		return;

	Common::Rect screen;
	Common::Point offset;

	if (!sceneDesignCamera(screen, offset))
		return;

	const ImGuiViewport *viewport = ImGui::GetMainViewport();
	const float gw = g_system->getWidth();
	const float gh = g_system->getHeight();
	const float scale = MIN(viewport->WorkSize.x / gw, viewport->WorkSize.y / gh) * s->_overlayScale;
	const float baseX = viewport->WorkPos.x + (viewport->WorkSize.x - gw * scale) * 0.5f + s->_overlayOffset[0];
	const float baseY = viewport->WorkPos.y + (viewport->WorkSize.y - gh * scale) * 0.5f + s->_overlayOffset[1];
	View view;

	view._scale = scale;
	view._origin = ImVec2(baseX + (offset.x - screen.left) * scale, baseY + (offset.y - screen.top) * scale);

	ImDrawList *list = ImGui::GetForegroundDrawList(const_cast<ImGuiViewport *>(viewport));

	drawDesign(s, list, view, viewport->WorkPos, ImVec2(viewport->WorkPos.x + viewport->WorkSize.x, viewport->WorkPos.y + viewport->WorkSize.y), s->_overlayAlpha);
}

// the layer color as a small square (pale colors are unreadable as text on a bright window)
void layerSwatch(SceneDesignState *s, int layer) {
	const float side = ImGui::GetTextLineHeight();
	const ImVec2 pos = ImGui::GetCursorScreenPos();

	ImGui::Dummy(ImVec2(side, side));
	ImGui::GetWindowDrawList()->AddRectFilled(pos, ImVec2(pos.x + side, pos.y + side), s->_layerColor[layer] | 0xff000000);
}

void showTooltip(SceneDesignState *s, const ImVec2 &mouse, const View &view) {
	ImGui::BeginTooltip();
	ImGui::Text("scene %.0f, %.0f", (mouse.x - view._origin.x) / view._scale, (mouse.y - view._origin.y) / view._scale);

	for (uint i = 0; i < s->_hits.size() && i < 6; i++) {
		const SceneElement &element = s->_design._elements[s->_hits[i]];

		layerSwatch(s, element._layer);
		ImGui::SameLine();
		ImGui::TextUnformatted(sceneLayerInfo(element._layer)._name);
		ImGui::SameLine();
		ImGui::Text("%d %s [%s]", element._id, element._name.c_str(), element._kind.c_str());
	}

	if (s->_hits.size() > 6)
		ImGui::TextDisabled("and %u more", s->_hits.size() - 6);

	ImGui::EndTooltip();
}

void showCanvas(SceneDesignState *s, const ImVec2 &size) {
	if (!ImGui::BeginChild("canvas", size, ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
		ImGui::EndChild();
		return;
	}

	const ImVec2 origin = ImGui::GetCursorScreenPos();
	const ImVec2 avail = ImGui::GetContentRegionAvail();
	ImDrawList *list = ImGui::GetWindowDrawList();
	ImGuiIO &io = ImGui::GetIO();

	if (s->_fitPending)
		fitView(s, avail);

	ImGui::InvisibleButton("##surface", avail, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight | ImGuiButtonFlags_MouseButtonMiddle);

	const bool hovered = ImGui::IsItemHovered();

	if (ImGui::IsItemActive() && (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3.0f) || ImGui::IsMouseDragging(ImGuiMouseButton_Right, 0.0f) || ImGui::IsMouseDragging(ImGuiMouseButton_Middle, 0.0f))) {
		s->_pan.x += io.MouseDelta.x;
		s->_pan.y += io.MouseDelta.y;
	}

	if (hovered && io.MouseWheel != 0.0f) {
		const float old = s->_zoom;

		s->_zoom = CLIP(old * powf(1.15f, io.MouseWheel), kMinZoom, kMaxZoom);

		const ImVec2 local(io.MousePos.x - origin.x, io.MousePos.y - origin.y);
		const float k = s->_zoom / old;

		s->_pan.x = local.x - (local.x - s->_pan.x) * k;
		s->_pan.y = local.y - (local.y - s->_pan.y) * k;
	}

	View view;

	view._scale = s->_zoom;
	view._origin = ImVec2(origin.x + s->_pan.x, origin.y + s->_pan.y);

	const ImVec2 clipMax(origin.x + avail.x, origin.y + avail.y);

	list->PushClipRect(origin, clipMax, true);
	list->AddRectFilled(origin, clipMax, IM_COL32(24, 24, 28, 255));

	if (s->_valid) {
		const SceneDesign &design = s->_design;
		const ImVec2 sceneMin = toScreen(view, 0, 0);
		const ImVec2 sceneMax = toScreen(view, design._width, design._height);

		list->AddRectFilled(sceneMin, sceneMax, IM_COL32(48, 48, 56, 255));

		if (s->_showBackground) {
			for (uint i = 0; i < s->_tiles.size(); i++) {
				const Tile &tile = s->_tiles[i];
				const ImGuiImage &image = s->_images.get(tile._key);

				if (image.valid())
					list->AddImage(ImTextureRef(image.id), toScreen(view, tile._x, tile._y), toScreen(view, tile._x + tile._w, tile._y + tile._h));
			}
		}

		list->AddRect(sceneMin, sceneMax, IM_COL32(200, 200, 200, 255));
		drawDesign(s, list, view, origin, clipMax, 1.0f);

		if (hovered) {
			const float x = (io.MousePos.x - view._origin.x) / view._scale;
			const float y = (io.MousePos.y - view._origin.y) / view._scale;

			sceneDesignPick(design, s->_layerOn, x, y, 5.0f / view._scale, s->_hits);

			if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
				const ImVec2 drag = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left, 0.0f);

				if (drag.x * drag.x + drag.y * drag.y < 16.0f) {
					int next = s->_hits.empty() ? -1 : s->_hits[0];

					// a second click at the same place goes to the element below
					for (uint i = 0; i < s->_hits.size(); i++) {
						if (s->_hits[i] == s->_selected)
							next = s->_hits[(i + 1) % s->_hits.size()];
					}

					select(s, next);
					s->_scrollToSelected = next >= 0;
				}
			}

			if (!s->_hits.empty() && !ImGui::IsMouseDown(ImGuiMouseButton_Left))
				showTooltip(s, io.MousePos, view);
		}
	} else {
		list->AddText(ImVec2(origin.x + 12, origin.y + 12), IM_COL32(220, 220, 220, 255), "No scene is loaded");
	}

	list->PopClipRect();
	ImGui::EndChild();
}

bool matches(const SceneElement &element, const char *filter) {
	if (!filter[0])
		return true;

	Common::String text = Common::String::format("%s %s %d %s", element._name.c_str(), element._kind.c_str(), element._id, sceneLayerInfo(element._layer)._name);

	text.toLowercase();

	Common::String needle(filter);

	needle.toLowercase();

	return strstr(text.c_str(), needle.c_str()) != nullptr;
}

void showTable(SceneDesignState *s, const ImVec2 &size) {
	ImGui::SetNextItemWidth(-1);
	ImGui::InputTextWithHint("##filter", "filter by name, kind, id or layer", s->_filter, sizeof(s->_filter));

	s->_rows.clear();

	for (uint i = 0; i < s->_design._elements.size(); i++) {
		const SceneElement &element = s->_design._elements[i];

		if (s->_layerOn[element._layer] && matches(element, s->_filter))
			s->_rows.push_back(i);
	}

	ImGui::Text("%u of %u elements", s->_rows.size(), s->_design._elements.size());

	if (!ImGui::BeginTable("elements", 6, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollY | ImGuiTableFlags_Resizable | ImGuiTableFlags_SizingFixedFit, ImVec2(size.x, size.y - 40)))
		return;

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableSetupColumn("Layer", ImGuiTableColumnFlags_WidthFixed, 90);
	ImGui::TableSetupColumn("Id", ImGuiTableColumnFlags_WidthFixed, 44);
	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("Kind", ImGuiTableColumnFlags_WidthFixed, 110);
	ImGui::TableSetupColumn("Z", ImGuiTableColumnFlags_WidthFixed, 44);
	ImGui::TableSetupColumn("Place", ImGuiTableColumnFlags_WidthFixed, 150);
	ImGui::TableHeadersRow();

	ImGuiListClipper clipper;

	clipper.Begin(s->_rows.size());

	if (s->_scrollToSelected) {
		for (uint i = 0; i < s->_rows.size(); i++) {
			if (s->_rows[i] == s->_selected)
				clipper.IncludeItemByIndex(i);
		}
	}

	while (clipper.Step()) {
		for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++) {
			const int index = s->_rows[row];
			const SceneElement &element = s->_design._elements[index];

			ImGui::PushID(index);
			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			if (ImGui::Selectable(sceneLayerInfo(element._layer)._name, index == s->_selected, ImGuiSelectableFlags_SpanAllColumns))
				select(s, index);

			if (index == s->_selected && s->_scrollToSelected) {
				ImGui::SetScrollHereY();
				s->_scrollToSelected = false;
			}

			ImGui::TableNextColumn();
			ImGui::Text("%d", element._id);
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(element._name.c_str());
			ImGui::TableNextColumn();
			ImGui::TextUnformatted(element._kind.c_str());
			ImGui::TableNextColumn();

			if (element._hasZ)
				ImGui::Text("%g", element._z);

			ImGui::TableNextColumn();
			ImGui::TextUnformatted(sdShapeText(element._shape).c_str());
			ImGui::PopID();
		}
	}

	ImGui::EndTable();
	s->_scrollToSelected = false;
}

void showDetails(SceneDesignState *s) {
	if (s->_selected < 0 || s->_selected >= (int)s->_design._elements.size()) {
		ImGui::TextDisabled("Click an element of the scene or a row of the table");
		return;
	}

	const SceneElement &element = s->_design._elements[s->_selected];

	layerSwatch(s, element._layer);
	ImGui::SameLine();
	ImGui::TextUnformatted(sceneLayerInfo(element._layer)._name);
	ImGui::SameLine();
	ImGui::Text("%s", element._kind.c_str());
	ImGui::Text("id %d, copy %d, name \"%s\"", element._id, element._copy, element._name.c_str());

	if (element._hasZ)
		ImGui::Text("z %g", element._z);

	if (!element._flagsText.empty())
		ImGui::Text("flags %s", element._flagsText.c_str());

	ImGui::Text("place %s", sdShapeText(element._shape).c_str());

	if (element._shape._kind == SceneShape::kPolygon || element._shape._kind == SceneShape::kPolyline) {
		Common::String points;

		for (uint i = 0; i < element._shape._points.size() && i < 12; i++)
			points += Common::String::format("%s(%g, %g)", i ? " " : "", element._shape._points[i].x, element._shape._points[i].y);

		ImGui::TextWrapped("%u points: %s%s", element._shape._points.size(), points.c_str(), element._shape._points.size() > 12 ? " ..." : "");
	}

	ImGui::Separator();

	for (uint i = 0; i < element._details.size(); i++)
		ImGui::TextWrapped("%s", element._details[i].c_str());
}

} // End of anonymous namespace

void initSceneDesign() {
	_state->_sceneDesign = new SceneDesignState();

	// smoke test without a display: --start-movie=dtui=scenedesign or dtui=scenedesign-overlay
	const Common::String movie = ConfMan.hasKey("start_movie") ? ConfMan.get("start_movie") : Common::String();

	if (movie.contains("dtui=scenedesign")) {
		_state->_showSceneDesign = true;
		_state->_sceneDesign->_overlay = movie.contains("dtui=scenedesign-overlay");
	}
}

void showSceneDesign() {
	SceneDesignState *s = state();

	if (!s)
		return;

	if (_state->_showSceneDesign || s->_overlay) {
		// a new scene is noticed each frame (cheap); the rest of the refresh is the live option
		const uint64 key = sceneDesignKey();

		if (key != s->_design._key || (!s->_valid && key)) {
			refresh(s, true);
		} else if (s->_valid && s->_live && ImGui::GetTime() - s->_lastRefresh > 0.4) {
			refresh(s, false);
		}
	}

	drawOverlay(s);

	if (!_state->_showSceneDesign)
		return;

	ImGui::SetNextWindowSize(ImVec2(1200, 760), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Scene design", &_state->_showSceneDesign)) {
		if (ImGui::Button("Fit"))
			s->_fitPending = true;

		ImGui::SameLine();

		if (ImGui::Button("1:1"))
			s->_zoom = 1.0f;

		ImGui::SameLine();

		if (ImGui::Button("Refresh"))
			refresh(s, true);

		ImGui::SameLine();
		ImGui::Checkbox("Live", &s->_live);
		ImGui::SameLine();
		showOverlayControls(s);

		if (s->_valid) {
			const SceneDesign &design = s->_design;

			ImGui::Text("%s: scene %d \"%s\", %d x %d, screen %d, %d, %d x %d, zoom %.2f", design._family.c_str(), design._sceneId, design._sceneName.c_str(), design._width, design._height,
				design._screen.left, design._screen.top, design._screen.width(), design._screen.height(), s->_zoom);
		} else {
			ImGui::TextDisabled("no scene");
		}

		const ImVec2 avail = ImGui::GetContentRegionAvail();
		const float layersWidth = 230.0f;
		const float tableWidth = CLIP(avail.x * 0.34f, 300.0f, 520.0f);
		const float canvasWidth = MAX(100.0f, avail.x - layersWidth - tableWidth - 2 * ImGui::GetStyle().ItemSpacing.x);

		if (ImGui::BeginChild("layers", ImVec2(layersWidth, avail.y), ImGuiChildFlags_Borders)) {
			showLayers(s);
		}

		ImGui::EndChild();
		ImGui::SameLine();
		showCanvas(s, ImVec2(canvasWidth, avail.y));
		ImGui::SameLine();

		if (ImGui::BeginChild("elements", ImVec2(tableWidth, avail.y), ImGuiChildFlags_Borders)) {
			showTable(s, ImVec2(tableWidth - 16, avail.y * 0.6f));

			if (ImGui::BeginChild("details", ImVec2(0, 0), ImGuiChildFlags_Borders))
				showDetails(s);

			ImGui::EndChild();
		}

		ImGui::EndChild();
	}

	ImGui::End();
}

// ---- the self test: the data layer without ImGui ----

void selfTestSceneDesign() {
	SceneDesign design;

	if (!sceneDesignCollect(design)) {
		debug("DT scenedesign no scene");
		return;
	}

	debug("DT scenedesign scene %d name \"%s\" family %s size %d x %d screen %d, %d, %d x %d elements %u grids %u", design._sceneId, design._sceneName.c_str(), design._family.c_str(),
		design._width, design._height, design._screen.left, design._screen.top, design._screen.width(), design._screen.height(), design._elements.size(), design._grids.size());

	for (int layer = 0; layer < kSdLayerCount; layer++) {
		debug("DT scenedesign scene %d layer %s count %u", design._sceneId, sceneLayerInfo(layer)._name, design._counts[layer]);

		int shown = 0;

		for (uint i = 0; i < design._elements.size() && shown < 3; i++) {
			const SceneElement &element = design._elements[i];

			if (element._layer != layer)
				continue;

			debug("DT scenedesign   %s id %d name \"%s\" place %s z %g flags %s", element._kind.c_str(), element._id, element._name.c_str(), sdShapeText(element._shape).c_str(),
				element._z, element._flagsText.c_str());

			for (uint k = 0; k < element._details.size() && k < 3 && shown == 0; k++)
				debug("DT scenedesign     detail %s", element._details[k].c_str());

			shown++;
		}
	}

	for (uint i = 0; i < design._notes.size(); i++)
		debug("DT scenedesign note %s", design._notes[i].c_str());

	Graphics::ManagedSurface surface;
	const SceneBackgroundOptions options;

	if (sceneDesignRenderBackground(design, options, surface)) {
		uint opaque = 0;

		for (int y = 0; y < surface.h; y++) {
			const uint32 *row = (const uint32 *)surface.getBasePtr(0, y);

			for (int x = 0; x < surface.w; x++) {
				if (row[x] >> 24)
					opaque++;
			}
		}

		debug("DT scenedesign scene %d background %d x %d, %u of %u pixels not transparent", design._sceneId, surface.w, surface.h, opaque, (uint)(surface.w * surface.h));
	} else {
		debug("DT scenedesign scene %d background not drawn", design._sceneId);
	}

	if (design._hasHero) {
		Common::Array<int> hits;

		sceneDesignPick(design, nullptr, design._hero.x, design._hero.y, 3.0f, hits);
		debug("DT scenedesign pick at the hero %g, %g: %u elements", design._hero.x, design._hero.y, hits.size());

		for (uint i = 0; i < hits.size() && i < 4; i++)
			debug("DT scenedesign   pick %s %s id %d", sceneLayerInfo(design._elements[hits[i]]._layer)._name, design._elements[hits[i]]._kind.c_str(), design._elements[hits[i]]._id);
	}
}

void cleanupSceneDesign() {
	delete _state->_sceneDesign;
	_state->_sceneDesign = nullptr;
}

} // namespace DT
} // namespace NGI
