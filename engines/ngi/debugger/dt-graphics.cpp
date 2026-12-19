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

#include "common/algorithm.h"
#include "common/archive.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/hashmap.h"
#include "common/system.h"

#include "graphics/surface.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-graphics-data.h"
#include "ngi/debugger/dt-internal.h"

namespace NGI {
namespace DT {

namespace {

const char *const kPngSource = "(PNG textures)";
const uint kContactCap = 600;
const uint kThumbsPerFrame = 3;
const int kThumbSize = 96;

const Graphics::PixelFormat kArgbFormat(4, 8, 8, 8, 8, 16, 8, 0, 24);

enum ViewMode {
	kViewComposite, // the picture over the chess board
	kViewRgb,       // the colors without the alpha
	kViewAlpha,     // the alpha as gray
	kViewMask       // transparent magenta, opaque white
};

enum Source {
	kFromArchive,
	kFromScene
};

} // End of anonymous namespace

struct GraphicsState {
	int source = kFromArchive;
	bool archivesListed = false;

	// the archive pane
	Common::Array<Common::String> archives;
	int archiveIndex = -1;
	GfxArchive *archive = nullptr;
	bool pngMode = false;
	Common::Array<Common::String> pngFiles;
	Common::Array<uint> shown; // member indexes (png: index in pngFiles) that pass the filter
	char filter[64] = "";
	Common::String lastFilter;
	int selected = -1; // member index or png index

	// the scene pane
	GfxSceneInfo scene;
	int sceneSource = 0;
	Common::Array<Common::String> sceneSources;
	bool haveScene = false;
	int sceneSelected = -1;
	int sceneSignatureId = -1;
	uint sceneSignatureCount = 0;

	// the picture on show
	GfxPicture picture;
	bool havePicture = false;
	Common::String error;
	Common::String shownArchive;
	Common::String shownMember;
	int paletteSelection = 0;
	Common::String status;

	// the view
	int viewMode = kViewComposite;
	float zoom = 0.0f; // 0 = fit
	float panX = 0.0f;
	float panY = 0.0f;
	bool viewDirty = true;
	bool contactSheet = false;

	ImageCache images;
	Common::HashMap<Common::String, bool> thumbFailed;
	uint thumbCount = 0;
};

namespace {

Common::String memberLabel(const GfxMember &member) {
	Common::String text = toUtf8(member.name);

	if (member.kind == kGfxBitmap)
		text += Common::String::format("  %dx%d %s", member.width, member.height, gfxTypeName(member.type).c_str());
	else if (member.kind == kGfxTga)
		text += "  TGA";
	else if (member.kind == kGfxPalette)
		text += "  palette";

	return text;
}

bool matchesFilter(const Common::String &text, const char *filter) {
	Common::String haystack = text;
	Common::String needle = filter;

	haystack.toLowercase();
	needle.toLowercase();

	return haystack.contains(needle);
}

bool entryMatches(const GfxSceneEntry &entry, const char *filter) {
	return !filter[0] || matchesFilter(entry.group + " " + entry.label + " " + entry.member, filter);
}

void rebuildShown(GraphicsState *state) {
	state->shown.clear();
	state->lastFilter = state->filter;

	if (state->pngMode) {
		for (uint i = 0; i < state->pngFiles.size(); i++) {
			if (matchesFilter(state->pngFiles[i], state->filter))
				state->shown.push_back(i);
		}

		return;
	}

	if (!state->archive)
		return;

	for (uint i = 0; i < state->archive->pictures.size(); i++) {
		const uint index = state->archive->pictures[i];

		if (matchesFilter(state->archive->members[index].name, state->filter))
			state->shown.push_back(index);
	}
}

void selectArchiveIndex(GraphicsState *state, int index) {
	state->archiveIndex = index;
	state->archive = nullptr;
	state->pngMode = false;
	state->selected = -1;
	state->paletteSelection = 0;

	state->images.clear();
	state->thumbFailed.clear();
	state->thumbCount = 0;

	if (index < 0 || index >= (int)state->archives.size())
		return;

	if (state->archives[index] == kPngSource) {
		state->pngMode = true;
		state->pngFiles = gfxListPngFiles();
	} else {
		state->archive = gfxOpenArchive(state->archives[index]);

		gfxClassify(*state->archive);
	}

	rebuildShown(state);
}

void refreshArchives(GraphicsState *state) {
	state->archivesListed = true;
	state->archives.clear();

	if (g_ngi && g_ngi->usesXMLProject())
		state->archives.push_back(kPngSource);

	const Common::Array<Common::String> names = gfxListArchives();

	for (uint i = 0; i < names.size(); i++)
		state->archives.push_back(names[i]);

	selectArchiveIndex(state, state->archives.empty() ? -1 : 0);

	// a running game shows its scene first: the first archive is rarely the one to look at
	if (g_ngi && (g_ngi->_game->runningScene() || g_ngi->_game->hasRepositoryScenes()))
		state->source = kFromScene;
}

GfxPaletteChoice paletteChoice(const GraphicsState *state) {
	GfxPaletteChoice choice;

	if (state->haveScene)
		choice.scene = state->scene.palette;

	// 0 auto, 1 gray, 2 scene, 3.. the .COL members of the archive
	if (state->paletteSelection == 1) {
		choice.kind = GfxPaletteChoice::kGray;
	} else if (state->paletteSelection == 2) {
		choice.kind = GfxPaletteChoice::kScene;
	} else if (state->paletteSelection >= 3 && state->archive) {
		const int which = state->paletteSelection - 3;

		if (which < (int)state->archive->palettes.size()) {
			choice.kind = GfxPaletteChoice::kArchive;
			choice.archive = state->archive->name;
			choice.member = state->archive->members[state->archive->palettes[which]].name;
		}
	}

	return choice;
}

void resetView(GraphicsState *state) {
	state->zoom = 0.0f;
	state->panX = 0.0f;
	state->panY = 0.0f;
	state->viewDirty = true;
}

void showPicture(GraphicsState *state, const Common::String &archive, const Common::String &member, const GfxPalette *own) {
	state->shownArchive = archive;
	state->shownMember = member;
	state->error.clear();
	state->status.clear();

	const bool ok = gfxLoadPicture(archive, member, own, paletteChoice(state), state->picture, state->error);

	state->havePicture = ok && state->picture.valid();

	state->images.drop("view");
	state->viewDirty = true;
	resetView(state);
}

void loadArchiveSelection(GraphicsState *state) {
	if (state->selected < 0)
		return;

	if (state->pngMode) {
		showPicture(state, Common::String(), state->pngFiles[state->selected], nullptr);

		return;
	}

	showPicture(state, state->archive->name, state->archive->members[state->selected].name, nullptr);
}

void loadSceneSelection(GraphicsState *state) {
	if (state->sceneSelected < 0 || state->sceneSelected >= (int)state->scene.entries.size())
		return;

	const GfxSceneEntry &entry = state->scene.entries[state->sceneSelected];
	Common::String archive;

	// the XML engine reads PNG files by path, the others find the file in the archive of the scene
	if (!(g_ngi && g_ngi->usesXMLProject())) {
		int index;
		GfxArchive *found = gfxFindMemberArchive(entry.member, entry.sceneId, index);

		if (found)
			archive = found->name;
	}

	showPicture(state, archive, entry.member, entry.ownPalette ? &entry.palette : nullptr);

	if (!state->havePicture && archive.empty() && !(g_ngi && g_ngi->usesXMLProject()))
		state->error = "the picture is in no archive of the game folder";
}

void refreshScene(GraphicsState *state) {
	Common::String keepGroup, keepLabel, keepMember;

	if (state->sceneSelected >= 0 && state->sceneSelected < (int)state->scene.entries.size()) {
		keepGroup = state->scene.entries[state->sceneSelected].group;
		keepLabel = state->scene.entries[state->sceneSelected].label;
		keepMember = state->scene.entries[state->sceneSelected].member;
	}

	state->sceneSources = gfxSceneSources();

	if (state->sceneSource >= (int)state->sceneSources.size())
		state->sceneSource = 0;

	state->haveScene = gfxCollectScene(state->scene, state->sceneSource);
	state->sceneSelected = -1;

	// the thumbnails are keyed by the entry number
	state->images.clear();
	state->thumbFailed.clear();
	state->thumbCount = 0;
	state->viewDirty = true;

	if (!state->haveScene)
		return;

	state->sceneSignatureId = state->scene.sceneId;
	state->sceneSignatureCount = state->scene.sceneCount;

	for (uint i = 0; i < state->scene.entries.size(); i++) {
		const GfxSceneEntry &entry = state->scene.entries[i];

		if (entry.group == keepGroup && entry.label == keepLabel && entry.member == keepMember)
			state->sceneSelected = i;
	}
}

// the view with the chess board baked in (the textures of some backends have no alpha)
void bakeView(const GfxPicture &picture, int mode, Common::Array<uint32> &out, int cell) {
	out.resize(picture.pixels.size());

	for (int y = 0; y < picture.height; y++) {
		for (int x = 0; x < picture.width; x++) {
			const uint32 pixel = picture.pixels[y * picture.width + x];
			const uint a = pixel >> 24;
			uint r = (pixel >> 16) & 0xff;
			uint g = (pixel >> 8) & 0xff;
			uint b = pixel & 0xff;

			if (mode == kViewRgb) {
				// the colors as they are
			} else if (mode == kViewAlpha) {
				r = g = b = a;
			} else if (mode == kViewMask) {
				if (a == 0) {
					r = 255;
					g = 0;
					b = 255;
				} else if (a == 255) {
					r = g = b = 255;
				} else {
					r = 255;
					g = 160;
					b = 0;
				}
			} else {
				const uint chess = (((x / cell) + (y / cell)) & 1) ? 215 : 180;

				r = (r * a + chess * (255 - a)) / 255;
				g = (g * a + chess * (255 - a)) / 255;
				b = (b * a + chess * (255 - a)) / 255;
			}

			out[y * picture.width + x] = 0xff000000u | (r << 16) | (g << 8) | b;
		}
	}
}

void putPixels(ImageCache &cache, const Common::String &key, Common::Array<uint32> &pixels, int width, int height) {
	Graphics::Surface surface;

	surface.init(width, height, width * 4, pixels.data(), kArgbFormat);

	cache.put(key, surface);
}

void ensureViewTexture(GraphicsState *state) {
	if (!state->havePicture)
		return;

	if (!state->viewDirty && state->images.has("view"))
		return;

	Common::Array<uint32> pixels;

	bakeView(state->picture, state->viewMode, pixels, 8);
	putPixels(state->images, "view", pixels, state->picture.width, state->picture.height);

	state->viewDirty = false;
}

// A thumbnail of the picture, made by the nearest pixel, with the chess board baked in
bool makeThumbnail(GraphicsState *state, const Common::String &key, const Common::String &archive, const Common::String &member,
		const GfxPalette *own) {
	GfxPicture picture;
	Common::String error;

	if (!gfxLoadPicture(archive, member, own, paletteChoice(state), picture, error) || !picture.valid())
		return false;

	const float scale = MIN(1.0f, MIN((float)kThumbSize / picture.width, (float)kThumbSize / picture.height));
	const int width = MAX(1, (int)(picture.width * scale));
	const int height = MAX(1, (int)(picture.height * scale));

	GfxPicture small;

	small.width = width;
	small.height = height;
	small.pixels.resize(width * height);

	for (int y = 0; y < height; y++) {
		for (int x = 0; x < width; x++)
			small.pixels[y * width + x] = picture.pixels[(y * picture.height / height) * picture.width + x * picture.width / width];
	}

	Common::Array<uint32> pixels;

	bakeView(small, kViewComposite, pixels, 6);
	putPixels(state->images, key, pixels, width, height);

	return true;
}

void showFactRow(const char *label, const Common::String &text) {
	ImGui::TableNextRow();
	ImGui::TableNextColumn();
	ImGui::TextDisabled("%s", label);
	ImGui::TableNextColumn();
	ImGui::TextWrapped("%s", text.c_str());
}

void showFacts(GraphicsState *state) {
	const GfxFacts &facts = state->picture.facts;

	if (!state->havePicture) {
		if (!state->error.empty())
			ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.1f, 1.0f), "%s", state->error.c_str());

		if (!state->shownMember.empty())
			ImGui::Text("%s", toUtf8(state->shownMember).c_str());

		return;
	}

	if (ImGui::BeginTable("facts", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingStretchProp)) {
		ImGui::TableSetupColumn("what", ImGuiTableColumnFlags_WidthFixed, 130.0f);
		ImGui::TableSetupColumn("value");

		showFactRow("File", toUtf8(facts.member));
		showFactRow("Archive", facts.archive.empty() ? Common::String("(a file of the game folder)") : facts.archive);
		showFactRow("Size in bytes", Common::String::format("%u (%s)", facts.fileSize, formatSize(facts.fileSize).c_str()));

		if (!facts.archive.empty())
			showFactRow("Position / FAT", Common::String::format("pos %u  flags 0x%x  extVal %u", facts.pos, facts.fatFlags, facts.extVal));

		showFactRow("Format", facts.format);
		showFactRow("Decoded", Common::String::format("%d x %d, %s%s", state->picture.width, state->picture.height,
			facts.indexed ? "8 bit with a palette" : "32 bit", facts.hasAlpha ? ", has alpha" : ", opaque"));

		if (facts.hasHeader) {
			showFactRow("Bitmap type", Common::String::format("%s  (0x%08x)", facts.typeName.c_str(), facts.type));
			showFactRow("Header size", Common::String::format("%d x %d", facts.headerWidth, facts.headerHeight));
			showFactRow("Bitmap x, y", Common::String::format("%d, %d", facts.bitmapX, facts.bitmapY));
			showFactRow("Bitmap flags", gfxFlagsText(facts.bitmapFlags));
			showFactRow("Data size", Common::String::format("%u", facts.dataSize));
			showFactRow("Flipping", facts.flipping ? Common::String::format("%d", facts.flipping) : Common::String("none (the engine flips when it draws)"));
			showFactRow("Color key", facts.keyed ? Common::String::format("yes, color %d", facts.keyIndex) : Common::String("no"));
			showFactRow("Mask", facts.hasMask ? "yes (RB: the pixels that the stream draws)" : "no");
		}

		showFactRow("Palette", facts.palette);
		showFactRow("Checksum", Common::String::format("%08x", state->picture.checksum()));

		if (!facts.note.empty())
			showFactRow("Note", facts.note);

		if (state->source == kFromScene && state->sceneSelected >= 0 && state->sceneSelected < (int)state->scene.entries.size()) {
			const GfxSceneEntry &entry = state->scene.entries[state->sceneSelected];

			showFactRow("Scene object", toUtf8(entry.group) + " / " + toUtf8(entry.label));
			showFactRow("Texture x, y, z", Common::String::format("%d, %d, %d  alpha %d%s", entry.textureX, entry.textureY, entry.textureZ, entry.alpha,
				entry.ownPalette ? "  own palette" : ""));

			if (!entry.info.empty())
				showFactRow("Object", toUtf8(entry.info));
		}

		ImGui::EndTable();
	}
}

void showPalette(GraphicsState *state, int hoverIndex) {
	if (!state->havePicture || !state->picture.indexed) {
		ImGui::TextDisabled("The picture has no palette (true color).");

		return;
	}

	const GfxPalette &palette = state->picture.palette;
	const float cell = 14.0f;
	const ImVec2 origin = ImGui::GetCursorScreenPos();
	ImDrawList *list = ImGui::GetWindowDrawList();

	ImGui::Dummy(ImVec2(cell * 16, cell * 16));

	const ImVec2 mouse = ImGui::GetMousePos();

	for (int i = 0; i < 256; i++) {
		const float x = origin.x + (i % 16) * cell;
		const float y = origin.y + (i / 16) * cell;
		const uint32 color = palette.argb(i);
		const ImU32 col = IM_COL32((color >> 16) & 0xff, (color >> 8) & 0xff, color & 0xff, 255);

		list->AddRectFilled(ImVec2(x, y), ImVec2(x + cell - 1, y + cell - 1), col);

		if (i == hoverIndex)
			list->AddRect(ImVec2(x - 1, y - 1), ImVec2(x + cell, y + cell), IM_COL32(255, 255, 0, 255));

		if (mouse.x >= x && mouse.x < x + cell && mouse.y >= y && mouse.y < y + cell && ImGui::IsWindowHovered()) {
			ImGui::BeginTooltip();
			ImGui::Text("index %d (0x%02x)  #%06x  word 0x%04x", i, i, color & 0xffffff, palette.words[i] & 0xffff);
			ImGui::EndTooltip();
		}
	}
}

Common::String pixelText(const GfxPicture &picture, int x, int y) {
	const uint32 pixel = picture.pixels[y * picture.width + x];
	Common::String text = Common::String::format("x %d  y %d  RGBA %d, %d, %d, %d  #%08x", x, y, (pixel >> 16) & 0xff, (pixel >> 8) & 0xff,
		pixel & 0xff, pixel >> 24, pixel);

	if (picture.indexed)
		text += Common::String::format("  index %d (0x%02x)", picture.indices[y * picture.width + x], picture.indices[y * picture.width + x]);

	if (picture.facts.hasHeader)
		text += Common::String::format("  at %d, %d with the bitmap x, y", x + picture.facts.bitmapX, y + picture.facts.bitmapY);

	return text;
}

// the canvas: wheel zoom, drag pan; returns the palette index under the mouse (-1 none)
int showCanvas(GraphicsState *state, float height, Common::String &pixelInfo) {
	int hoverIndex = -1;

	ImGui::BeginChild("view", ImVec2(0, height), ImGuiChildFlags_Borders, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

	const ImVec2 origin = ImGui::GetCursorScreenPos();
	ImVec2 size = ImGui::GetContentRegionAvail();

	size.x = MAX(size.x, 16.0f);
	size.y = MAX(size.y, 16.0f);

	ImGui::InvisibleButton("canvas", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonMiddle);

	const bool hovered = ImGui::IsItemHovered();
	const bool active = ImGui::IsItemActive();

	if (state->havePicture) {
		ensureViewTexture(state);

		const ImGuiImage &image = state->images.get("view");
		ImGuiIO &io = ImGui::GetIO();
		const float fit = MIN(8.0f, MIN((size.x - 8.0f) / state->picture.width, (size.y - 8.0f) / state->picture.height));
		const float oldZoom = state->zoom > 0.0f ? state->zoom : fit;
		float zoom = oldZoom;

		const ImVec2 center(origin.x + size.x * 0.5f, origin.y + size.y * 0.5f);

		if (hovered && io.MouseWheel != 0.0f) {
			zoom = CLIP(oldZoom * (io.MouseWheel > 0 ? 1.15f : 1.0f / 1.15f), 0.05f, 64.0f);

			// the point under the mouse stays under the mouse
			const float rx = io.MousePos.x - center.x - state->panX;
			const float ry = io.MousePos.y - center.y - state->panY;

			state->panX -= rx * (zoom / oldZoom - 1.0f);
			state->panY -= ry * (zoom / oldZoom - 1.0f);
			state->zoom = zoom;
		} else if (state->zoom == 0.0f) {
			zoom = fit;
		}

		if (active && (ImGui::IsMouseDragging(ImGuiMouseButton_Left) || ImGui::IsMouseDragging(ImGuiMouseButton_Middle))) {
			state->panX += io.MouseDelta.x;
			state->panY += io.MouseDelta.y;
		}

		const ImVec2 p0(center.x + state->panX - state->picture.width * zoom * 0.5f, center.y + state->panY - state->picture.height * zoom * 0.5f);
		const ImVec2 p1(p0.x + state->picture.width * zoom, p0.y + state->picture.height * zoom);
		ImDrawList *list = ImGui::GetWindowDrawList();

		list->PushClipRect(origin, ImVec2(origin.x + size.x, origin.y + size.y), true);

		if (image.valid())
			list->AddImage(image.id, p0, p1);

		list->AddRect(p0, p1, IM_COL32(255, 255, 255, 120));

		if (hovered) {
			const float fx = (io.MousePos.x - p0.x) / zoom;
			const float fy = (io.MousePos.y - p0.y) / zoom;
			const int px = fx < 0.0f ? -1 : (int)fx;
			const int py = fy < 0.0f ? -1 : (int)fy;

			if (px >= 0 && py >= 0 && px < state->picture.width && py < state->picture.height) {
				pixelInfo = pixelText(state->picture, px, py);

				if (state->picture.indexed)
					hoverIndex = state->picture.indices[py * state->picture.width + px];

				if (zoom >= 4.0f)
					list->AddRect(ImVec2(p0.x + px * zoom, p0.y + py * zoom), ImVec2(p0.x + (px + 1) * zoom, p0.y + (py + 1) * zoom), IM_COL32(255, 255, 0, 255));
			}
		}

		list->PopClipRect();

		state->panX = CLIP(state->panX, -size.x - state->picture.width * zoom, size.x + state->picture.width * zoom);
		state->panY = CLIP(state->panY, -size.y - state->picture.height * zoom, size.y + state->picture.height * zoom);
	} else {
		ImGui::SetCursorScreenPos(ImVec2(origin.x + 8, origin.y + 8));

		if (!state->error.empty())
			ImGui::TextColored(ImVec4(0.8f, 0.2f, 0.1f, 1.0f), "Cannot show the picture: %s", state->error.c_str());
		else
			ImGui::TextDisabled("Pick a picture on the left.");
	}

	ImGui::EndChild();

	return hoverIndex;
}

struct ContactItem {
	Common::String key;
	Common::String archive;
	Common::String member;
	Common::String label;
	const GfxPalette *own;
	int sceneId;
	int selectIndex; // member index, or index in the scene entries
};

void collectContactItems(GraphicsState *state, Common::Array<ContactItem> &items) {
	if (state->source == kFromArchive) {
		for (uint i = 0; i < state->shown.size() && items.size() < kContactCap; i++) {
			ContactItem item;

			item.selectIndex = state->shown[i];
			item.own = nullptr;
			item.sceneId = -1;

			if (state->pngMode) {
				item.member = state->pngFiles[state->shown[i]];
				item.label = item.member;
			} else {
				item.archive = state->archive->name;
				item.member = state->archive->members[state->shown[i]].name;
				item.label = toUtf8(item.member);
			}

			item.key = "t|" + item.archive + "|" + item.member;
			items.push_back(item);
		}

		return;
	}

	for (uint i = 0; i < state->scene.entries.size() && items.size() < kContactCap; i++) {
		const GfxSceneEntry &entry = state->scene.entries[i];

		if (!entryMatches(entry, state->filter))
			continue;

		ContactItem item;

		item.selectIndex = i;
		item.own = entry.ownPalette ? &entry.palette : nullptr;
		item.member = entry.member;
		item.label = toUtf8(entry.member) + "  " + toUtf8(entry.label);
		item.key = Common::String::format("s|%d|%s|%d", entry.sceneId, entry.member.c_str(), (int)i);

		item.sceneId = entry.sceneId;

		items.push_back(item);
	}
}

void showContactSheet(GraphicsState *state, float height) {
	Common::Array<ContactItem> items;

	collectContactItems(state, items);

	ImGui::BeginChild("contact", ImVec2(0, height), ImGuiChildFlags_Borders);

	const float cellWidth = kThumbSize + 12.0f;
	const int columns = MAX(1, (int)(ImGui::GetContentRegionAvail().x / cellWidth));
	const int rows = (items.size() + columns - 1) / columns;
	uint made = 0;
	int clicked = -1;

	ImGuiListClipper clipper;

	clipper.Begin(rows);

	while (clipper.Step()) {
		for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++) {
			for (int col = 0; col < columns; col++) {
				const uint index = row * columns + col;

				if (index >= items.size())
					break;

				const ContactItem &item = items[index];

				if (col)
					ImGui::SameLine();

				ImGui::PushID(index);
				ImGui::BeginGroup();

				if (!state->images.has(item.key) && !state->thumbFailed.contains(item.key) && made < kThumbsPerFrame && state->thumbCount < kContactCap) {
					made++;

					Common::String archive = item.archive;

					// a scene picture is looked for in the archives when it is made
					if (item.sceneId >= 0 && !(g_ngi && g_ngi->usesXMLProject())) {
						int found;
						GfxArchive *arch = gfxFindMemberArchive(item.member, item.sceneId, found);

						if (arch)
							archive = arch->name;
					}

					if (makeThumbnail(state, item.key, archive, item.member, item.own))
						state->thumbCount++;
					else
						state->thumbFailed[item.key] = true;
				}

				const ImGuiImage &thumb = state->images.get(item.key);
				const ImVec2 box(kThumbSize, kThumbSize);

				if (thumb.valid()) {
					if (ImGui::ImageButton("##thumb", thumb.id, ImVec2(thumb.width, thumb.height)))
						clicked = index;
				} else {
					if (ImGui::Button(state->thumbFailed.contains(item.key) ? "?" : "...", box))
						clicked = index;
				}

				ImGui::TextUnformatted(item.label.substr(0, 14).c_str());
				ImGui::EndGroup();

				if (ImGui::IsItemHovered())
					ImGui::SetTooltip("%s", item.label.c_str());

				ImGui::PopID();
			}
		}
	}

	if (clicked >= 0) {
		if (state->source == kFromArchive) {
			state->selected = items[clicked].selectIndex;
			loadArchiveSelection(state);
		} else {
			state->sceneSelected = items[clicked].selectIndex;
			loadSceneSelection(state);
		}

		state->contactSheet = false;
	}

	if (items.size() >= kContactCap)
		ImGui::TextDisabled("The first %u pictures are shown, narrow the filter.", kContactCap);

	ImGui::EndChild();
}

// the next or previous picture of the list that is on show
void stepPicture(GraphicsState *state, int direction) {
	if (state->source == kFromArchive) {
		if (state->shown.empty())
			return;

		int at = -1;

		for (uint i = 0; i < state->shown.size(); i++) {
			if ((int)state->shown[i] == state->selected)
				at = i;
		}

		at = CLIP<int>(at + direction, 0, state->shown.size() - 1);

		state->selected = state->shown[at];
		loadArchiveSelection(state);

		return;
	}

	int at = state->sceneSelected;
	const int count = state->scene.entries.size();

	for (int i = at + direction; i >= 0 && i < count; i += direction) {
		const GfxSceneEntry &entry = state->scene.entries[i];

		if (entryMatches(entry, state->filter)) {
			state->sceneSelected = i;
			loadSceneSelection(state);

			return;
		}
	}
}

void showArchivePane(GraphicsState *state) {
	if (state->archives.empty()) {
		ImGui::TextDisabled("No archives in the game folder.");

		return;
	}

	ImGui::SetNextItemWidth(-1);

	const char *current = state->archiveIndex >= 0 ? state->archives[state->archiveIndex].c_str() : "";

	if (ImGui::BeginCombo("##archive", current)) {
		for (uint i = 0; i < state->archives.size(); i++) {
			if (ImGui::Selectable(state->archives[i].c_str(), (int)i == state->archiveIndex))
				selectArchiveIndex(state, i);
		}

		ImGui::EndCombo();
	}

	ImGui::SetNextItemWidth(-1);

	if (ImGui::InputTextWithHint("##filter", "filter", state->filter, sizeof(state->filter)) || state->lastFilter != state->filter)
		rebuildShown(state);

	if (state->archive) {
		ImGui::TextDisabled("%u pictures of %u files, %u palettes%s", state->archive->pictures.size(), state->archive->members.size(),
			state->archive->palettes.size(), state->archive->valid ? "" : " (not an NGI archive)");
	} else if (state->pngMode) {
		ImGui::TextDisabled("%u PNG files", state->pngFiles.size());
	}

	ImGui::BeginChild("members", ImVec2(0, 0), ImGuiChildFlags_Borders);

	ImGuiListClipper clipper;

	clipper.Begin(state->shown.size());

	while (clipper.Step()) {
		for (int i = clipper.DisplayStart; i < clipper.DisplayEnd; i++) {
			const uint index = state->shown[i];
			const Common::String label = state->pngMode ? state->pngFiles[index] : memberLabel(state->archive->members[index]);

			ImGui::PushID(i);

			if (ImGui::Selectable(label.c_str(), (int)index == state->selected)) {
				state->selected = index;
				loadArchiveSelection(state);
			}

			ImGui::PopID();
		}
	}

	ImGui::EndChild();
}

void showScenePane(GraphicsState *state) {
	int id;
	uint count;

	if (state->sceneSources.empty())
		state->sceneSources = gfxSceneSources();

	if (gfxSceneSignature(id, count, state->sceneSource) && (!state->haveScene || id != state->sceneSignatureId || count != state->sceneSignatureCount))
		refreshScene(state);

	if (state->sceneSources.size() > 1) {
		ImGui::SetNextItemWidth(-1);

		if (ImGui::BeginCombo("##scenesource", state->sceneSources[MIN<uint>(state->sceneSource, state->sceneSources.size() - 1)].c_str())) {
			for (uint i = 0; i < state->sceneSources.size(); i++) {
				if (ImGui::Selectable(state->sceneSources[i].c_str(), (int)i == state->sceneSource)) {
					state->sceneSource = i;
					state->sceneSelected = -1;
					refreshScene(state);
				}
			}

			ImGui::EndCombo();
		}
	}

	if (ImGui::Button(ICON_MS_REFRESH " Refresh"))
		refreshScene(state);

	ImGui::SameLine();

	ImGui::SetNextItemWidth(-1);
	ImGui::InputTextWithHint("##scenefilter", "filter", state->filter, sizeof(state->filter));

	if (!state->haveScene) {
		ImGui::TextDisabled("There is no scene.");

		return;
	}

	ImGui::BeginChild("sceneentries", ImVec2(0, 0), ImGuiChildFlags_Borders);

	const Common::String root = Common::String::format("Scene %d %s (%u pictures)", state->scene.sceneId, toUtf8(state->scene.name).c_str(),
		state->scene.entries.size());

	if (ImGui::TreeNodeEx(root.c_str(), ImGuiTreeNodeFlags_DefaultOpen)) {
		bool groupOpen = false;
		bool groupShown = false;
		Common::String group;

		for (uint i = 0; i < state->scene.entries.size(); i++) {
			const GfxSceneEntry &entry = state->scene.entries[i];

			// the entries of a closed group are skipped at once
			if (groupShown && !groupOpen && entry.group == group)
				continue;

			if (!entryMatches(entry, state->filter))
				continue;

			if (!groupShown || entry.group != group) {
				if (groupShown && groupOpen)
					ImGui::TreePop();

				group = entry.group;
				groupShown = true;
				groupOpen = ImGui::TreeNodeEx((toUtf8(group) + "##group").c_str(), state->filter[0] ? ImGuiTreeNodeFlags_DefaultOpen : 0);
			}

			if (!groupOpen)
				continue;

			ImGui::PushID(i);

			if (ImGui::Selectable((toUtf8(entry.label) + "  " + toUtf8(entry.member)).c_str(), (int)i == state->sceneSelected)) {
				state->sceneSelected = i;
				loadSceneSelection(state);
			}

			ImGui::PopID();
		}

		if (groupShown && groupOpen)
			ImGui::TreePop();

		ImGui::TreePop();
	}

	ImGui::EndChild();
}

// the next widget goes on the same line when it fits, else on a new one
void nextOnLine() {
	const float right = ImGui::GetWindowPos().x + ImGui::GetWindowContentRegionMax().x;

	if (ImGui::GetItemRectMax().x + ImGui::GetStyle().ItemSpacing.x + 140.0f < right)
		ImGui::SameLine();
}

void showToolbar(GraphicsState *state) {
	if (ImGui::Button(ICON_MS_SKIP_PREVIOUS))
		stepPicture(state, -1);

	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Previous picture");

	nextOnLine();

	if (ImGui::Button(ICON_MS_SKIP_NEXT))
		stepPicture(state, 1);

	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Next picture");

	nextOnLine();

	if (ImGui::Button("Fit")) {
		state->zoom = 0.0f;
		state->panX = state->panY = 0.0f;
	}

	static const float zooms[] = { 1.0f, 2.0f, 4.0f };
	static const char *const zoomNames[] = { "1x", "2x", "4x" };

	for (int i = 0; i < 3; i++) {
		nextOnLine();

		if (ImGui::Button(zoomNames[i])) {
			state->zoom = zooms[i];
			state->panX = state->panY = 0.0f;
		}
	}

	nextOnLine();

	static const char *const modeNames[] = { "Chess board", "RGB", "Alpha", "Key mask" };

	for (int i = 0; i < 4; i++) {
		if (i)
			nextOnLine();

		if (ImGui::RadioButton(modeNames[i], state->viewMode == i)) {
			state->viewMode = i;
			state->viewDirty = true;
		}
	}

	nextOnLine();

	if (ImGui::Button(ICON_MS_SAVE " Save as PNG") && state->havePicture) {
		const Common::String name = "dt_" + state->shownArchive + "_" + state->shownMember + ".png";

		if (gfxSavePng(state->picture, name))
			state->status = "Saved " + gfxExportDir() + "/" + name;
		else
			state->status = "Could not write " + name + " into " + gfxExportDir();
	}

	nextOnLine();

	ImGui::Checkbox(ICON_MS_GRID_VIEW " Contact sheet", &state->contactSheet);

	// the palette to decode 8 bit pictures with
	if (state->havePicture && state->picture.indexed) {
		nextOnLine();
		ImGui::SetNextItemWidth(200);

		Common::Array<Common::String> names;

		names.push_back("Palette: auto");
		names.push_back("Palette: gray");
		names.push_back("Palette: scene");

		if (state->archive) {
			for (uint i = 0; i < state->archive->palettes.size(); i++)
				names.push_back("Palette: " + state->archive->members[state->archive->palettes[i]].name);
		}

		if (ImGui::BeginCombo("##palette", names[CLIP<int>(state->paletteSelection, 0, names.size() - 1)].c_str())) {
			for (uint i = 0; i < names.size(); i++) {
				if (ImGui::Selectable(names[i].c_str(), (int)i == state->paletteSelection)) {
					state->paletteSelection = i;

					if (state->source == kFromArchive)
						loadArchiveSelection(state);
					else
						loadSceneSelection(state);
				}
			}

			ImGui::EndCombo();
		}
	}
}

} // End of anonymous namespace

void initGraphics() {
	_state->_graphics = new GraphicsState();
}

namespace {

// --start-movie=gfxui=1: the window opens by itself and goes through a few states (a smoke test of
// the UI code in a headless run)
void uiSmokeStep(GraphicsState *state) {
	static int frame = 0;
	static int enabled = -1;

	if (enabled < 0)
		enabled = ConfMan.hasKey("start_movie") && ConfMan.get("start_movie").contains("gfxui=1") ? 1 : 0;

	if (!enabled)
		return;

	frame++;

	if (frame == 3) {
		_state->_showGraphics = true;
		refreshArchives(state);

		for (uint i = 0; i < state->archives.size(); i++) {
			if (state->archives[i].hasSuffixIgnoreCase(".nl")) {
				selectArchiveIndex(state, i);

				if (!state->shown.empty())
					break;
			}
		}

		debug("DT graphics ui archive %s shown=%u", state->archive ? state->archive->name.c_str() : "-", state->shown.size());
	} else if (frame == 6 && !state->shown.empty()) {
		state->selected = state->shown[state->shown.size() / 2];
		loadArchiveSelection(state);

		debug("DT graphics ui picture %s valid=%d", state->shownMember.c_str(), state->havePicture);
	} else if (frame == 9) {
		state->viewMode = kViewAlpha;
		state->viewDirty = true;
		state->zoom = 4.0f;
	} else if (frame == 12) {
		state->viewMode = kViewMask;
		state->viewDirty = true;
		state->zoom = 0.0f;
	} else if (frame == 15) {
		state->contactSheet = true;
	} else if (frame == 30) {
		debug("DT graphics ui thumbnails=%u images=%u", state->thumbCount, state->images.size());

		state->contactSheet = false;
		state->source = kFromScene;
		state->sceneSources = gfxSceneSources();

		// lostpilots and vladimir: the first repository that is loaded
		for (uint i = 0; i < state->sceneSources.size(); i++) {
			int id;
			uint count;

			if (gfxSceneSignature(id, count, i)) {
				state->sceneSource = i;
				refreshScene(state);

				break;
			}
		}
	} else if (frame == 33 && state->haveScene && !state->scene.entries.empty()) {
		state->sceneSelected = state->scene.entries.size() / 2;
		loadSceneSelection(state);

		debug("DT graphics ui scene picture %s valid=%d", state->shownMember.c_str(), state->havePicture);
	} else if (frame == 36) {
		stepPicture(state, 1);
		state->contactSheet = true;
	} else if (frame == 45 && state->archive && !state->archive->pictures.empty()) {
		// the call of the Archives window
		graphicsOpen(Common::Path(state->archive->name), state->archive->members[state->archive->pictures.back()].name);

		debug("DT graphics ui open %s/%s valid=%d", state->shownArchive.c_str(), state->shownMember.c_str(), state->havePicture);
	} else if (frame == 50) {
		debug("DT graphics ui thumbnails=%u images=%u", state->thumbCount, state->images.size());
		debug("DT graphics ui done");

		g_ngi->quitGame();
	}
}

} // End of anonymous namespace

void showGraphics() {
	uiSmokeStep(_state->_graphics);

	if (!_state->_showGraphics)
		return;

	GraphicsState *state = _state->_graphics;

	ImGui::SetNextWindowSize(ImVec2(1100, 700), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Graphics", &_state->_showGraphics)) {
		if (!state->archivesListed)
			refreshArchives(state);

		ImGui::BeginChild("left", ImVec2(CLIP(ImGui::GetContentRegionAvail().x * 0.36f, 340.0f, 640.0f), 0), ImGuiChildFlags_None);

		if (ImGui::RadioButton("Archive", state->source == kFromArchive))
			state->source = kFromArchive;

		ImGui::SameLine();

		if (ImGui::RadioButton("Current scene", state->source == kFromScene))
			state->source = kFromScene;

		if (state->source == kFromArchive)
			showArchivePane(state);
		else
			showScenePane(state);

		ImGui::EndChild();

		ImGui::SameLine();
		ImGui::BeginGroup();

		showToolbar(state);

		Common::String pixelInfo;
		int hoverIndex = -1;
		const float lower = 190.0f;
		const float height = MAX(120.0f, ImGui::GetContentRegionAvail().y - lower);

		if (state->contactSheet)
			showContactSheet(state, height);
		else
			hoverIndex = showCanvas(state, height, pixelInfo);

		ImGui::TextUnformatted(pixelInfo.empty() ? "Move the mouse over the picture for a pixel." : pixelInfo.c_str());

		if (!state->status.empty())
			ImGui::TextDisabled("%s", state->status.c_str());

		if (ImGui::BeginTabBar("graphicstabs")) {
			if (ImGui::BeginTabItem("Facts")) {
				ImGui::BeginChild("factspane", ImVec2(0, 0), ImGuiChildFlags_None);
				showFacts(state);
				ImGui::EndChild();
				ImGui::EndTabItem();
			}

			if (ImGui::BeginTabItem("Palette")) {
				showPalette(state, hoverIndex);
				ImGui::EndTabItem();
			}

			ImGui::EndTabBar();
		}

		ImGui::EndGroup();
	}

	ImGui::End();
}

void graphicsOpen(const Common::Path &archive, const Common::String &member) {
	_state->_showGraphics = true;

	GraphicsState *state = _state->_graphics;
	const Common::String name = archive.getLastComponent().toString();

	if (!state->archivesListed)
		refreshArchives(state);

	state->source = kFromArchive;

	for (uint i = 0; i < state->archives.size(); i++) {
		if (state->archives[i].equalsIgnoreCase(name)) {
			if ((int)i != state->archiveIndex)
				selectArchiveIndex(state, i);

			break;
		}
	}

	if (state->archive) {
		const int index = state->archive->findMember(member);

		if (index >= 0) {
			state->selected = index;
			state->filter[0] = 0;
			rebuildShown(state);

			loadArchiveSelection(state);
		}
	} else if (state->pngMode) {
		for (uint i = 0; i < state->pngFiles.size(); i++) {
			if (state->pngFiles[i].equalsIgnoreCase(member)) {
				state->selected = i;
				loadArchiveSelection(state);
			}
		}
	}
}

void cleanupGraphics() {
	delete _state->_graphics;
	_state->_graphics = nullptr;

	gfxCleanup();
}

// ---- the self test: the data layer without a window ----

namespace {

void logPicture(const Common::String &prefix, const GfxPicture &picture, const Common::String &member) {
	const GfxFacts &facts = picture.facts;
	static uint saved = 0;

	// the first pictures of a run are written as PNG to look at (in the save path)
	if (saved < 60 && picture.width * picture.height > 4 && gfxSavePng(picture, Common::String::format("dttest_%02u_", saved) + member + ".png"))
		saved++;

	debug("DT graphics %s %dx%d type=%s bytes=%u crc=%08x alpha=%d indexed=%d mask=%d key=%d palette=%s", prefix.c_str(), picture.width, picture.height,
		facts.hasHeader ? facts.typeName.c_str() : facts.format.c_str(), facts.fileSize, picture.checksum(), facts.hasAlpha, facts.indexed, facts.hasMask,
		facts.keyed, facts.palette.c_str());
}

void testArchives(int wanted) {
	const Common::Array<Common::String> names = gfxListArchives();
	// --start-movie=gfxall=1 decodes every picture of every archive (and logs only the failures)
	const bool everything = ConfMan.hasKey("start_movie") && ConfMan.get("start_movie").contains("gfxall=1");
	int done = 0;
	uint nl = 0;
	uint bitmaps = 0;
	uint tga = 0;
	uint png = 0;
	uint palettes = 0;
	Common::HashMap<Common::String, uint> census;
	uint scanned = 0;

	debug("DT graphics archives found=%u", names.size());

	for (uint i = 0; i < names.size(); i++) {
		if (!names[i].hasSuffixIgnoreCase(".nl"))
			continue;

		nl++;

		GfxArchive *archive = gfxOpenArchive(names[i]);

		if (!archive->valid) {
			debug("DT graphics %s is not a readable NGI archive", names[i].c_str());

			continue;
		}

		gfxClassify(*archive);
		scanned++;

		for (uint k = 0; k < archive->pictures.size(); k++) {
			const GfxMember &member = archive->members[archive->pictures[k]];

			if (member.kind == kGfxBitmap) {
				bitmaps++;
				census[gfxTypeName(member.type)]++;
			} else if (member.kind == kGfxTga) {
				tga++;
			} else if (member.kind == kGfxPng) {
				png++;
			}
		}

		palettes += archive->palettes.size();

		if (archive->pictures.empty() || (done >= wanted && !everything))
			continue;

		done++;

		debug("DT graphics archive %s members=%u pictures=%u palettes=%u bytes=%u", archive->name.c_str(), archive->members.size(), archive->pictures.size(),
			archive->palettes.size(), archive->fileSize);

		uint ok = 0;
		uint failed = 0;

		// the first archives are decoded whole, the others only their first pictures
		const uint limit = done <= 2 || everything ? archive->pictures.size() : MIN<uint>(3, archive->pictures.size());

		for (uint k = 0; k < limit; k++) {
			const GfxMember &member = archive->members[archive->pictures[k]];
			GfxPicture picture;
			Common::String error;

			if (gfxLoadPicture(archive->name, member.name, nullptr, GfxPaletteChoice(), picture, error)) {
				ok++;

				if (!everything && (k < 3 || done > 2))
					logPicture(archive->name + "/" + member.name, picture, member.name);
			} else {
				failed++;

				debug("DT graphics %s/%s FAILED %s type=%s %dx%d bytes=%u", archive->name.c_str(), member.name.c_str(), error.c_str(),
					gfxTypeName(member.type).c_str(), member.width, member.height, member.size);
			}
		}

		debug("DT graphics decode %s ok=%u failed=%u of %u", archive->name.c_str(), ok, failed, archive->pictures.size());
	}

	debug("DT graphics census nl=%u scanned=%u bitmaps=%u tga=%u png=%u palettes=%u", nl, scanned, bitmaps, tga, png, palettes);

	for (Common::HashMap<Common::String, uint>::const_iterator it = census.begin(); it != census.end(); ++it)
		debug("DT graphics census type %s count=%u", it->_key.c_str(), it->_value);

	// a picture of every type, to check each decoder (the first one of the type in the archives)
	Common::HashMap<Common::String, bool> doneTypes;

	for (uint i = 0; i < names.size(); i++) {
		if (!names[i].hasSuffixIgnoreCase(".nl"))
			continue;

		GfxArchive *archive = gfxOpenArchive(names[i]);

		if (!archive->valid)
			continue;

		gfxClassify(*archive);

		for (uint k = 0; k < archive->pictures.size(); k++) {
			const GfxMember &member = archive->members[archive->pictures[k]];

			if (member.kind != kGfxBitmap && member.kind != kGfxTga)
				continue;

			const Common::String type = member.kind == kGfxTga ? Common::String("TGA") : gfxTypeName(member.type);

			if (doneTypes.contains(type))
				continue;

			doneTypes[type] = true;

			GfxPicture picture;
			Common::String error;

			if (gfxLoadPicture(archive->name, member.name, nullptr, GfxPaletteChoice(), picture, error))
				logPicture("type " + type + " " + archive->name + "/" + member.name, picture, member.name);
			else
				debug("DT graphics type %s %s/%s FAILED %s", type.c_str(), archive->name.c_str(), member.name.c_str(), error.c_str());
		}
	}
}

void testScene(int source, const Common::String &sourceName) {
	GfxSceneInfo info;

	if (!gfxCollectScene(info, source)) {
		debug("DT graphics scene none for %s", sourceName.c_str());

		return;
	}

	debug("DT graphics scene source=%s id=%d name=%s entries=%u palette=%u", sourceName.c_str(), info.sceneId, info.name.c_str(), info.entries.size(), info.palette.count);

	uint ok = 0;
	uint failed = 0;
	uint missing = 0;
	Common::HashMap<Common::String, uint> groups;

	for (uint i = 0; i < info.entries.size(); i++) {
		const GfxSceneEntry &entry = info.entries[i];
		Common::String archiveName;

		groups[entry.group.substr(0, entry.group.findFirstOf(' '))]++;

		if (!g_ngi->usesXMLProject()) {
			int index;
			GfxArchive *archive = gfxFindMemberArchive(entry.member, entry.sceneId, index);

			// the loose build has the pictures as files of the folder, without an archive name
			if (!archive && !gfxHasLooseFile(entry.member)) {
				missing++;

				if (missing <= 5)
					debug("DT graphics scene entry %s / %s -> %s is in no archive", entry.group.c_str(), entry.label.c_str(), entry.member.c_str());

				continue;
			}

			if (archive)
				archiveName = archive->name;
		}

		GfxPicture picture;
		Common::String error;
		GfxPaletteChoice choice;

		choice.scene = info.palette;

		if (gfxLoadPicture(archiveName, entry.member, entry.ownPalette ? &entry.palette : nullptr, choice, picture, error)) {
			ok++;

			if (ok <= 12)
				logPicture("scene " + entry.group + " / " + entry.label + " -> " + archiveName + "/" + entry.member, picture, entry.member);
		} else {
			failed++;

			if (failed <= 8)
				debug("DT graphics scene %s / %s -> %s/%s FAILED %s", entry.group.c_str(), entry.label.c_str(), archiveName.c_str(), entry.member.c_str(), error.c_str());
		}
	}

	for (Common::HashMap<Common::String, uint>::const_iterator it = groups.begin(); it != groups.end(); ++it)
		debug("DT graphics scene group %s count=%u", it->_key.c_str(), it->_value);

	debug("DT graphics scene decode ok=%u failed=%u not-in-archive=%u of %u", ok, failed, missing, info.entries.size());
}

void testFiles() {
	const Common::Array<Common::String> pngs = gfxListPngFiles();

	debug("DT graphics png files=%u", pngs.size());

	uint ok = 0;

	for (uint i = 0; i < pngs.size() && i < 20; i++) {
		GfxPicture picture;
		Common::String error;

		if (gfxLoadPicture(Common::String(), pngs[i], nullptr, GfxPaletteChoice(), picture, error)) {
			ok++;

			if (i < 5)
				logPicture("png " + pngs[i], picture, pngs[i]);
		} else {
			debug("DT graphics png %s FAILED %s", pngs[i].c_str(), error.c_str());
		}
	}

	if (!pngs.empty())
		debug("DT graphics png decode ok=%u of %u", ok, MIN<uint>(20, pngs.size()));

	Common::ArchiveMemberList list;

	SearchMan.listMatchingMembers(list, "*.tga");

	debug("DT graphics tga files in the game folder=%u", list.size());

	for (Common::ArchiveMemberList::const_iterator it = list.begin(); it != list.end(); ++it) {
		GfxPicture picture;
		Common::String error;
		const Common::String name = (*it)->getName();

		if (gfxLoadPicture(Common::String(), name, nullptr, GfxPaletteChoice(), picture, error))
			logPicture("file " + name, picture, name);
		else
			debug("DT graphics file %s FAILED %s", name.c_str(), error.c_str());
	}
}

} // End of anonymous namespace

void selfTestGraphics() {
	debug("DT graphics game=%d version=%d", g_ngi->getGameGID(), g_ngi->_gameVersion);

	if (!g_ngi->usesXMLProject())
		testArchives(8);

	testFiles();

	const Common::Array<Common::String> sources = gfxSceneSources();

	for (uint i = 0; i < sources.size(); i++)
		testScene(i, sources[i]);

	gfxCleanup();
}

} // namespace DT
} // namespace NGI
