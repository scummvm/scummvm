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

#include "graphics/managed_surface.h"

#include "ngi/ngi.h"
#include "ngi/scene.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-animations-data.h"

namespace NGI {
namespace DT {

enum SpeedMode {
	kSpeedDelays,	// the delays of the movement (what the game does)
	kSpeedFixed		// fixed frames per second
};

struct AnimationsState {
	AnimData data;
	ImageCache images;
	Common::HashMap<Common::String, bool> failed;

	// the scene, the objects, the lists of the expanded object
	Common::Array<AnimSceneInfo> scenes;
	Common::Array<AnimObjectInfo> objects;
	int sceneId = -1;
	bool followScene = true;
	uint refreshAt = 0;
	uint frame = 0;
	char filter[64] = {0};
	Common::String status;
	// the statics and movements of the objects that were opened, by object
	struct ObjectLists {
		Common::Array<AnimStaticsInfo> statics;
		Common::Array<AnimMovementInfo> movements;
	};
	Common::HashMap<Common::String, ObjectLists> lists;

	// the selection
	AnimRef ref;
	bool hasRef = false;
	bool isMovement = false;
	int itemId = 0;
	Common::String itemName;
	Common::String itemLabel;
	Common::Array<AnimPhaseInfo> phases;

	// the player
	int phase = 0;
	bool playing = false;
	bool loop = true;
	float accumulated = 0.0f;
	int speedMode = kSpeedDelays;
	float fps = 12.0f;
	float speed = 1.0f;
	float zoom = 1.0f;
	bool onion = false;
	int onionCount = 1;
	bool showPath = true;
	bool showAnchor = true;
	bool showBox = true;
	bool scrollToPhase = false;
};

void initAnimations() {
	_state->_animations = new AnimationsState();
}

namespace {

Common::String pictureKey(const AnimRef &ref, bool movement, int itemId, int phase) {
	return Common::String::format("%d:%d:%d:%c%d:%d", ref.sceneId, ref.objectId, ref.copyId, movement ? 'm' : 's', itemId, phase);
}

// The texture of one picture: made once and kept (null when the game has no picture for it)
const ImGuiImage *picture(AnimationsState *state, const AnimRef &ref, bool movement, int itemId, int phase) {
	const Common::String key = pictureKey(ref, movement, itemId, phase);

	if (state->images.has(key))
		return &state->images.get(key);

	if (state->failed.contains(key))
		return nullptr;

	// the game may be busy with other textures: do not keep an endless amount
	if (state->images.size() > 600)
		state->images.clear();

	Graphics::ManagedSurface surface;
	const bool ok = movement ? state->data.renderPhase(ref, itemId, phase, surface) : state->data.renderStatics(ref, itemId, surface);

	if (!ok) {
		state->failed[key] = true;

		return nullptr;
	}

	const ImGuiImage &image = putManaged(state->images, key, surface);

	if (!image.valid()) {
		state->failed[key] = true;

		return nullptr;
	}

	return &image;
}

void clearPictures(AnimationsState *state) {
	state->images.clear();
	state->failed.clear();
}

void forgetSelection(AnimationsState *state);

void refreshScenes(AnimationsState *state) {
	state->scenes = state->data.scenes();

	if (state->sceneId < 0 || state->followScene) {
		for (const AnimSceneInfo &scene : state->scenes) {
			if (scene.current && scene.sceneId != state->sceneId) {
				state->sceneId = scene.sceneId;
				state->objects.clear();
				state->refreshAt = 0;
				forgetSelection(state);
				clearPictures(state);
			}
		}
	}
}

void refreshObjects(AnimationsState *state) {
	state->refreshAt = state->frame + 30;

	if (state->sceneId < 0)
		return;

	if (!state->data.objects(state->sceneId, state->objects)) {
		state->status = state->data.lastError();
		state->objects.clear();
	} else {
		state->status.clear();
	}
}

Common::String objectKey(const AnimRef &ref) {
	return Common::String::format("%d:%d:%d", ref.sceneId, ref.objectId, ref.copyId);
}

const AnimationsState::ObjectLists &listsOf(AnimationsState *state, const AnimRef &ref) {
	const Common::String key = objectKey(ref);

	if (!state->lists.contains(key)) {
		AnimationsState::ObjectLists &lists = state->lists[key];

		state->data.statics(ref, lists.statics);
		state->data.movements(ref, lists.movements);
	}

	return state->lists[key];
}

void forgetSelection(AnimationsState *state) {
	state->hasRef = false;
	state->phases.clear();
	state->playing = false;
	state->lists.clear();
}

void loadPhases(AnimationsState *state) {
	state->phases.clear();
	state->phase = 0;
	state->accumulated = 0.0f;
	state->playing = false;

	if (!state->hasRef)
		return;

	if (state->isMovement) {
		state->data.phases(state->ref, state->itemId, state->phases);

		for (const AnimMovementInfo &movement : listsOf(state, state->ref).movements) {
			if (movement.id == state->itemId)
				state->itemLabel = movement.label;
		}
	} else {
		for (const AnimStaticsInfo &statics : listsOf(state, state->ref).statics) {
			if (statics.id != state->itemId)
				continue;

			AnimPhaseInfo info;

			info.size = statics.size;
			info.anchor = statics.anchor;
			info.rect = statics.rect;
			info.flags = statics.flags;
			info.loaded = statics.loaded;
			info.end = true;
			state->phases.push_back(info);
			state->itemLabel = statics.mirror ? Common::String::format("Statics (the mirror of %d)", statics.mirrorBase) : Common::String("Statics");
		}
	}
}

void selectItem(AnimationsState *state, const AnimRef &ref, bool movement, int id, const Common::String &name) {
	state->ref = ref;
	state->hasRef = true;
	state->isMovement = movement;
	state->itemId = id;
	state->itemName = name;
	loadPhases(state);
}

bool matchesFilter(const char *filter, const Common::String &text) {
	if (!*filter)
		return true;

	Common::String haystack = text;
	Common::String needle = filter;

	haystack.toLowercase();
	needle.toLowercase();

	return haystack.contains(needle);
}

const char *sourceText(AnimSceneSource source) {
	switch (source) {
	case kAnimSceneMemory:
		return "in memory";
	case kAnimScenePrivate:
		return "read from the archive";
	default:
		return "not available";
	}
}

void showSceneBar(AnimationsState *state) {
	Common::String current = "none";

	for (const AnimSceneInfo &scene : state->scenes) {
		if (scene.sceneId == state->sceneId)
			current = Common::String::format("%d  %s%s", scene.sceneId, scene.name.c_str(), scene.current ? "  (running)" : "");
	}

	ImGui::SetNextItemWidth(320);

	if (ImGui::BeginCombo("Scene", current.c_str())) {
		for (const AnimSceneInfo &scene : state->scenes) {
			const Common::String text = Common::String::format("%d  %s%s  [%s]", scene.sceneId, scene.name.c_str(), scene.current ? "  (running)" : "", sourceText(scene.source));

			ImGui::BeginDisabled(scene.source == kAnimSceneNone);

			if (ImGui::Selectable(text.c_str(), scene.sceneId == state->sceneId)) {
				state->sceneId = scene.sceneId;
				state->followScene = scene.current;
				state->objects.clear();
				forgetSelection(state);
				clearPictures(state);
				refreshObjects(state);
			}

			ImGui::EndDisabled();
		}

		ImGui::EndCombo();
	}

	ImGui::SameLine();

	if (ImGui::Checkbox("Follow the running scene", &state->followScene))
		refreshScenes(state);

	ImGui::SameLine();

	if (ImGui::Button(ICON_MS_REFRESH " Refresh")) {
		clearPictures(state);
		state->data.dropPrivate();
		refreshScenes(state);
		state->lists.clear();
		refreshObjects(state);

		if (state->hasRef)
			loadPhases(state);
	}

	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Reads the scene again; a private copy of a scene is freed and read again");

	ImGui::TextDisabled("%s", state->data.describeSupport().c_str());

	if (!state->status.empty())
		ImGui::TextColored(ImVec4(0.75f, 0.25f, 0.0f, 1.0f), "%s", state->status.c_str());
}

void showTree(AnimationsState *state) {
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::InputTextWithHint("##filter", "filter by name or id", state->filter, sizeof(state->filter));

	ImGui::BeginChild("tree", ImVec2(0, 0), ImGuiChildFlags_Borders);

	for (uint i = 0; i < state->objects.size(); i++) {
		const AnimObjectInfo &object = state->objects[i];
		const Common::String idText = Common::String::format("%d", object.ref.objectId);

		if (!matchesFilter(state->filter, object.name + " " + idText))
			continue;

		ImGui::PushID(i);

		Common::String label = Common::String::format("%s  #%d", object.name.c_str(), object.ref.objectId);

		if (object.ref.copyId)
			label += Common::String::format(" copy %d", object.ref.copyId);

		label += Common::String::format("  (%u / %u)", object.staticsCount, object.movementsCount);

		if (object.hero)
			label += "  hero";

		const bool open = ImGui::TreeNodeEx(label.c_str(), ImGuiTreeNodeFlags_SpanAvailWidth);

		if (ImGui::IsItemHovered()) {
			ImGui::SetTooltip("pos %d, %d  z %g  flags %x  object flags %x%s%s\nstatics %u  movements %u", object.pos.x, object.pos.y, object.z, object.flags, object.objectFlags,
				object.mirror ? "  MIRROR" : "", object.visible ? "" : "  hidden", object.staticsCount, object.movementsCount);
		}

		if (open) {
			const AnimationsState::ObjectLists &lists = listsOf(state, object.ref);

			if (ImGui::TreeNodeEx("Statics", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth)) {
				for (uint j = 0; j < lists.statics.size(); j++) {
					const AnimStaticsInfo &statics = lists.statics[j];
					const Common::String text = Common::String::format("%d  %s  %dx%d%s", statics.id, statics.name.c_str(), statics.size.x, statics.size.y, statics.mirror ? "  mirror" : "");
					const bool selected = state->hasRef && !state->isMovement && state->ref == object.ref && state->itemId == statics.id;

					ImGui::PushID(j);

					if (ImGui::Selectable(text.c_str(), selected))
						selectItem(state, object.ref, false, statics.id, statics.name);

					ImGui::PopID();
				}

				ImGui::TreePop();
			}

			if (ImGui::TreeNodeEx("Movements", ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanAvailWidth)) {
				for (uint j = 0; j < lists.movements.size(); j++) {
					const AnimMovementInfo &movement = lists.movements[j];
					const Common::String text = Common::String::format("%d  %s  (%u ph)%s", movement.id, movement.name.c_str(), movement.phases, movement.mirrorOfId ? "  mirror" : "");
					const bool selected = state->hasRef && state->isMovement && state->ref == object.ref && state->itemId == movement.id;

					ImGui::PushID(j);

					if (ImGui::Selectable(text.c_str(), selected))
						selectItem(state, object.ref, true, movement.id, movement.name);

					if (ImGui::IsItemHovered())
						ImGui::SetTooltip("%s", movement.label.c_str());

					ImGui::PopID();
				}

				ImGui::TreePop();
			}

			ImGui::TreePop();
		}

		ImGui::PopID();
	}

	ImGui::EndChild();
}

// The timer: the delay of the phase (or the fixed rate) decides when the next one comes
void updatePlayer(AnimationsState *state) {
	if (!state->playing || state->phases.size() < 2)
		return;

	state->accumulated += ImGui::GetIO().DeltaTime * 1000.0f * state->speed;

	for (int guard = 0; guard < 64; guard++) {
		const float duration = state->speedMode == kSpeedFixed ? 1000.0f / MAX(state->fps, 0.5f) : MAX(1, state->phases[state->phase].durationMs);

		if (state->accumulated < duration)
			break;

		state->accumulated -= duration;

		if (state->phase + 1 < (int)state->phases.size()) {
			state->phase++;
		} else if (state->loop) {
			state->phase = 0;
		} else {
			state->playing = false;
			state->accumulated = 0.0f;

			break;
		}

		state->scrollToPhase = true;
	}
}

void showControls(AnimationsState *state) {
	const int count = state->phases.size();
	const int last = MAX(0, count - 1);

	if (ImGui::Button(ICON_MS_FIRST_PAGE)) {
		state->phase = 0;
		state->playing = false;
		state->scrollToPhase = true;
	}

	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Rewind: the first phase");

	ImGui::SameLine();

	if (ImGui::Button(ICON_MS_SKIP_PREVIOUS)) {
		state->phase = state->phase > 0 ? state->phase - 1 : (state->loop ? last : 0);
		state->playing = false;
		state->scrollToPhase = true;
	}

	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Step back");

	ImGui::SameLine();

	if (ImGui::Button(state->playing ? ICON_MS_PAUSE : ICON_MS_PLAY_ARROW)) {
		if (!state->playing && state->phase >= last && !state->loop)
			state->phase = 0;

		state->playing = !state->playing;
		state->accumulated = 0.0f;
	}

	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Play / pause");

	ImGui::SameLine();

	if (ImGui::Button(ICON_MS_SKIP_NEXT)) {
		state->phase = state->phase < last ? state->phase + 1 : (state->loop ? 0 : last);
		state->playing = false;
		state->scrollToPhase = true;
	}

	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Step forward");

	ImGui::SameLine();

	if (ImGui::Button(ICON_MS_LAST_PAGE)) {
		state->phase = last;
		state->playing = false;
		state->scrollToPhase = true;
	}

	if (ImGui::IsItemHovered())
		ImGui::SetTooltip("Fast forward: the last phase");

	ImGui::SameLine();
	ImGui::Checkbox(ICON_MS_LOOP " Loop", &state->loop);

	ImGui::SetNextItemWidth(ImGui::GetContentRegionAvail().x - 150);

	if (ImGui::SliderInt("##phase", &state->phase, 0, last, "phase %d")) {
		state->playing = false;
		state->scrollToPhase = true;
	}

	ImGui::SameLine();
	ImGui::SetNextItemWidth(70);

	if (ImGui::InputInt("##frame", &state->phase, 0, 0)) {
		state->phase = CLIP(state->phase, 0, last);
		state->playing = false;
		state->scrollToPhase = true;
	}

	ImGui::SameLine();
	ImGui::Text("of %d", last);

	ImGui::SetNextItemWidth(160);
	ImGui::Combo("Speed", &state->speedMode, "movement delays\0fixed rate\0");

	ImGui::SameLine();

	if (state->speedMode == kSpeedFixed) {
		ImGui::SetNextItemWidth(120);
		ImGui::SliderFloat("fps", &state->fps, 1.0f, 60.0f, "%.0f");
	} else {
		ImGui::SetNextItemWidth(120);
		ImGui::SliderFloat("x", &state->speed, 0.1f, 8.0f, "%.1f", ImGuiSliderFlags_Logarithmic);
	}

	ImGui::SameLine();
	ImGui::SetNextItemWidth(120);
	ImGui::SliderFloat("Zoom", &state->zoom, 0.25f, 8.0f, "%.2f", ImGuiSliderFlags_Logarithmic);

	ImGui::Checkbox("Onion skin", &state->onion);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(80);
	ImGui::SliderInt("##onion", &state->onionCount, 1, 4, "%d phases");
	ImGui::SameLine();
	ImGui::Checkbox("Path", &state->showPath);
	ImGui::SameLine();
	ImGui::Checkbox("Anchor", &state->showAnchor);
	ImGui::SameLine();
	ImGui::Checkbox("Box", &state->showBox);
}

// The phases where the movement puts them (phase 0 at 0, 0), the anchor and its path
void showCanvas(AnimationsState *state, float height) {
	if (state->phases.empty()) {
		ImGui::TextDisabled("Pick a statics or a movement in the list");

		return;
	}

	int minX = 0;
	int minY = 0;
	int maxX = 1;
	int maxY = 1;

	for (const AnimPhaseInfo &info : state->phases) {
		minX = MIN<int>(minX, info.topLeft.x);
		minY = MIN<int>(minY, info.topLeft.y);
		maxX = MAX<int>(maxX, info.topLeft.x + info.size.x);
		maxY = MAX<int>(maxY, info.topLeft.y + info.size.y);
	}

	const float margin = 16.0f;
	const float zoom = state->zoom;
	const ImVec2 canvasSize((maxX - minX) * zoom + 2 * margin, (maxY - minY) * zoom + 2 * margin);

	ImGui::BeginChild("canvas", ImVec2(0, height), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar);

	const ImVec2 origin = ImGui::GetCursorScreenPos();
	ImDrawList *list = ImGui::GetWindowDrawList();
	const ImVec2 end(origin.x + MAX(canvasSize.x, ImGui::GetContentRegionAvail().x), origin.y + MAX(canvasSize.y, ImGui::GetContentRegionAvail().y));

	list->AddRectFilled(origin, end, IM_COL32(45, 45, 50, 255));
	ImGui::Dummy(canvasSize);

	auto toScreen = [&](float x, float y) {
		return ImVec2(origin.x + margin + (x - minX) * zoom, origin.y + margin + (y - minY) * zoom);
	};

	// the origin of the movement
	list->AddLine(toScreen(minX - 8, 0), toScreen(maxX + 8, 0), IM_COL32(80, 80, 90, 255));
	list->AddLine(toScreen(0, minY - 8), toScreen(0, maxY + 8), IM_COL32(80, 80, 90, 255));

	const int count = state->phases.size();
	const int current = CLIP(state->phase, 0, count - 1);
	const bool movement = state->isMovement;

	auto draw = [&](int index, ImU32 tint) {
		const AnimPhaseInfo &info = state->phases[index];
		const ImGuiImage *image = picture(state, state->ref, movement, state->itemId, movement ? index : 0);
		const ImVec2 a = toScreen(info.topLeft.x, info.topLeft.y);
		const ImVec2 b(a.x + info.size.x * zoom, a.y + info.size.y * zoom);

		if (image)
			list->AddImage(image->id, a, b, ImVec2(0, 0), ImVec2(1, 1), tint);
		else
			list->AddRect(a, b, IM_COL32(200, 60, 60, 255));
	};

	if (state->onion) {
		for (int i = 1; i <= state->onionCount; i++) {
			if (current - i >= 0)
				draw(current - i, IM_COL32(255, 120, 120, 150 / i));

			if (current + i < count)
				draw(current + i, IM_COL32(120, 160, 255, 150 / i));
		}
	}

	draw(current, IM_COL32_WHITE);

	const AnimPhaseInfo &now = state->phases[current];

	if (state->showBox) {
		const ImVec2 a = toScreen(now.topLeft.x, now.topLeft.y);

		list->AddRect(a, ImVec2(a.x + now.size.x * zoom, a.y + now.size.y * zoom), IM_COL32(255, 255, 0, 200));

		// the rectangle of the phase (CPhase rect: the part that counts for the ground)
		if (now.rect.width() > 0 && now.rect.height() > 0)
			list->AddRect(ImVec2(a.x + now.rect.left * zoom, a.y + now.rect.top * zoom), ImVec2(a.x + now.rect.right * zoom, a.y + now.rect.bottom * zoom), IM_COL32(60, 220, 120, 200));
	}

	if (state->showPath && count > 1) {
		ImVec2 previous;

		for (int i = 0; i < count; i++) {
			const AnimPhaseInfo &info = state->phases[i];
			const ImVec2 point = toScreen(info.topLeft.x + info.anchor.x, info.topLeft.y + info.anchor.y);

			if (i > 0)
				list->AddLine(previous, point, IM_COL32(255, 160, 40, 220), 1.0f);

			list->AddCircleFilled(point, i == current ? 4.0f : 2.0f, i == current ? IM_COL32(255, 80, 40, 255) : IM_COL32(255, 160, 40, 220));
			previous = point;
		}
	}

	if (state->showAnchor) {
		const ImVec2 point = toScreen(now.topLeft.x + now.anchor.x, now.topLeft.y + now.anchor.y);

		list->AddLine(ImVec2(point.x - 8, point.y), ImVec2(point.x + 8, point.y), IM_COL32(255, 60, 60, 255), 2.0f);
		list->AddLine(ImVec2(point.x, point.y - 8), ImVec2(point.x, point.y + 8), IM_COL32(255, 60, 60, 255), 2.0f);
	}

	ImGui::EndChild();
}

void showPhaseTable(AnimationsState *state, float height) {
	const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable;

	if (!ImGui::BeginTable("phases", 13, flags, ImVec2(0, height)))
		return;

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableSetupColumn("#", ImGuiTableColumnFlags_WidthFixed, 40);
	ImGui::TableSetupColumn("dx");
	ImGui::TableSetupColumn("dy");
	ImGui::TableSetupColumn("x");
	ImGui::TableSetupColumn("y");
	ImGui::TableSetupColumn("size");
	ImGui::TableSetupColumn("anchor");
	ImGui::TableSetupColumn("rect");
	ImGui::TableSetupColumn("delay");
	ImGui::TableSetupColumn("ms");
	ImGui::TableSetupColumn("flags");
	ImGui::TableSetupColumn("f7C");
	ImGui::TableSetupColumn("command / sound");
	ImGui::TableHeadersRow();

	for (int i = 0; i < (int)state->phases.size(); i++) {
		const AnimPhaseInfo &info = state->phases[i];

		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::PushID(i);

		if (ImGui::Selectable(Common::String::format("%d%s", info.index, info.end && state->isMovement ? " end" : "").c_str(), i == state->phase, ImGuiSelectableFlags_SpanAllColumns)) {
			state->phase = i;
			state->playing = false;
		}

		if (i == state->phase && state->scrollToPhase) {
			ImGui::SetScrollHereY();
			state->scrollToPhase = false;
		}

		ImGui::PopID();

		ImGui::TableNextColumn();
		ImGui::Text("%g", info.dx);
		ImGui::TableNextColumn();
		ImGui::Text("%g", info.dy);
		ImGui::TableNextColumn();
		ImGui::Text("%d", info.topLeft.x);
		ImGui::TableNextColumn();
		ImGui::Text("%d", info.topLeft.y);
		ImGui::TableNextColumn();
		ImGui::Text("%dx%d", info.size.x, info.size.y);
		ImGui::TableNextColumn();
		ImGui::Text("%d, %d", info.anchor.x, info.anchor.y);
		ImGui::TableNextColumn();
		ImGui::Text("%d,%d - %d,%d", info.rect.left, info.rect.top, info.rect.right, info.rect.bottom);
		ImGui::TableNextColumn();
		ImGui::Text("%d", info.delay);
		ImGui::TableNextColumn();
		ImGui::Text("%d", info.durationMs);
		ImGui::TableNextColumn();
		ImGui::Text("0x%x", info.flags);
		ImGui::TableNextColumn();
		ImGui::Text("%d", info.field7C);
		ImGui::TableNextColumn();

		if (info.commandKind >= 0)
			ImGui::Text("cmd %d msg %d", info.commandKind, info.commandMessage);
		else if (info.message || info.secondMessage)
			ImGui::Text("msg %d, then %d", info.message, info.secondMessage);
		else if (info.soundId)
			ImGui::Text("sound %d", info.soundId);
		else
			ImGui::TextDisabled("-");
	}

	ImGui::EndTable();
}

// What the real object shows now (read only), next to the picture of the player
void showLive(AnimationsState *state) {
	if (!state->hasRef) {
		ImGui::TextDisabled("Select an object");

		return;
	}

	const AnimLiveState live = state->data.live(state->ref);

	if (!live.found) {
		ImGui::TextDisabled("The object is not in the running scene");

		return;
	}

	ImGui::Text("pos %d, %d  flags 0x%x%s", live.pos.x, live.pos.y, live.flags, live.mirror ? "  MIRROR" : "");

	if (live.moving) {
		ImGui::Text("Movement %d  phase %d of %d%s%s", live.movementId, live.frame, live.frames - 1, live.cycled ? "  cycled" : "", live.reverse ? "  reverse" : "");

		if (ImGui::Button("Take it")) {
			selectItem(state, state->ref, true, live.movementId, Common::String());
			state->phase = CLIP(live.frame, 0, MAX(0, (int)state->phases.size() - 1));
		}

		const ImGuiImage *image = live.frame >= 0 ? picture(state, state->ref, true, live.movementId, live.frame) : nullptr;

		if (image)
			showImage(*image, state->zoom);
	} else {
		ImGui::Text("Statics %d", live.staticsId);

		if (ImGui::Button("Take it"))
			selectItem(state, state->ref, false, live.staticsId, Common::String());

		const ImGuiImage *image = picture(state, state->ref, false, live.staticsId, 0);

		if (image)
			showImage(*image, state->zoom);
	}
}

} // End of anonymous namespace

void showAnimations() {
	if (!_state->_showAnimations)
		return;

	AnimationsState *state = _state->_animations;

	state->frame++;

	ImGui::SetNextWindowSize(ImVec2(1100, 760), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Animations", &_state->_showAnimations)) {
		if (state->scenes.empty() || state->frame % 60 == 0)
			refreshScenes(state);

		if (state->sceneId >= 0 && state->frame >= state->refreshAt && (state->objects.empty() || state->followScene))
			refreshObjects(state);

		showSceneBar(state);

		if (ImGui::BeginTable("split", 2, ImGuiTableFlags_Resizable | ImGuiTableFlags_BordersInnerV)) {
			ImGui::TableSetupColumn("objects", ImGuiTableColumnFlags_WidthFixed, 380);
			ImGui::TableSetupColumn("player", ImGuiTableColumnFlags_WidthStretch);
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			showTree(state);
			ImGui::TableNextColumn();

			updatePlayer(state);

			if (state->hasRef) {
				ImGui::Text("%s  #%d  %s", state->itemName.c_str(), state->itemId, state->isMovement ? "movement" : "statics");

				if (!state->itemLabel.empty())
					ImGui::TextDisabled("%s", state->itemLabel.c_str());

				showControls(state);
			}

			const float avail = ImGui::GetContentRegionAvail().y;

			if (ImGui::BeginTable("playerSplit", 2, ImGuiTableFlags_Resizable)) {
				ImGui::TableSetupColumn("copy", ImGuiTableColumnFlags_WidthStretch, 3.0f);
				ImGui::TableSetupColumn("live", ImGuiTableColumnFlags_WidthStretch, 1.0f);
				ImGui::TableNextRow();
				ImGui::TableNextColumn();
				showCanvas(state, avail * 0.55f);
				ImGui::TableNextColumn();
				ImGui::SeparatorText("Live object");
				showLive(state);
				ImGui::EndTable();
			}

			if (state->hasRef)
				showPhaseTable(state, MAX(120.0f, ImGui::GetContentRegionAvail().y));

			ImGui::EndTable();
		}
	}

	ImGui::End();
}

// one object: its statics and movements, the first phases, the first and the last picture
static void selfTestObject(AnimData &data, const AnimObjectInfo &object, int maxMovements) {
	Common::Array<AnimStaticsInfo> statics;
	Common::Array<AnimMovementInfo> movements;

	data.statics(object.ref, statics);
	data.movements(object.ref, movements);

	debug("DT animations obj %s id %d copy %d statics %u movements %u pos %d,%d z %g flags %x%s", object.name.c_str(), object.ref.objectId, object.ref.copyId,
		object.staticsCount, object.movementsCount, object.pos.x, object.pos.y, object.z, object.flags, object.hero ? " hero" : "");

	for (uint i = 0; i < statics.size() && i < 3; i++) {
		Graphics::ManagedSurface picture;
		const bool ok = data.renderStatics(object.ref, statics[i].id, picture);

		debug("DT animations statics %d %s size %dx%d anchor %d,%d flags %x picture %s sum %08x", statics[i].id, statics[i].name.c_str(), statics[i].size.x, statics[i].size.y,
			statics[i].anchor.x, statics[i].anchor.y, statics[i].flags, ok ? "ok" : "none", ok ? AnimData::checksum(picture) : 0);
	}

	for (uint i = 0; i < movements.size() && (int)i < maxMovements; i++) {
		const AnimMovementInfo &movement = movements[i];
		Common::Array<AnimPhaseInfo> phases;

		data.phases(object.ref, movement.id, phases);

		debug("DT animations mov %d %s phases %u loop %d ms %d link %d from %d to %d mirrorOf %d dur %d", movement.id, movement.name.c_str(), movement.phases,
			movement.loopDelay, movement.durationMs, movement.link, movement.fromId, movement.toId, movement.mirrorOfId, movement.durationMs);

		for (uint j = 0; j < phases.size() && j < 4; j++)
			debug("DT animations phase %d %g %g %dx%d anchor %d,%d top %d,%d delay %d flags %x", phases[j].index, phases[j].dx, phases[j].dy, phases[j].size.x, phases[j].size.y,
				phases[j].anchor.x, phases[j].anchor.y, phases[j].topLeft.x, phases[j].topLeft.y, phases[j].delay, phases[j].flags);

		if (phases.empty())
			continue;

		Graphics::ManagedSurface first, last;
		const bool okFirst = data.renderPhase(object.ref, movement.id, 0, first);
		const bool okLast = data.renderPhase(object.ref, movement.id, phases.size() - 1, last);

		debug("DT animations sum mov %d first %s %08x last %s %08x", movement.id, okFirst ? "ok" : "none", okFirst ? AnimData::checksum(first) : 0,
			okLast ? "ok" : "none", okLast ? AnimData::checksum(last) : 0);
	}
}

static void selfTestScene(AnimData &data, int sceneId, int maxObjects, int maxMovements) {
	Common::Array<AnimObjectInfo> objects;

	if (!data.objects(sceneId, objects)) {
		debug("DT animations scene %d not available: %s", sceneId, data.lastError().c_str());

		return;
	}

	debug("DT animations scene %d objects %u", sceneId, objects.size());

	for (uint i = 0; i < objects.size() && (int)i < maxObjects; i++)
		selfTestObject(data, objects[i], maxMovements);

	// the first mirrored movement of the scene (the pictures of the other one, reversed)
	for (const AnimObjectInfo &object : objects) {
		Common::Array<AnimMovementInfo> movements;

		data.movements(object.ref, movements);

		for (const AnimMovementInfo &movement : movements) {
			if (!movement.mirrorOfId)
				continue;

			Common::Array<AnimPhaseInfo> phases;
			Graphics::ManagedSurface mirrored, original;

			data.phases(object.ref, movement.id, phases);

			const bool okMirrored = data.renderPhase(object.ref, movement.id, 0, mirrored);
			const bool okOriginal = data.renderPhase(object.ref, movement.mirrorOfId, 0, original);

			debug("DT animations mirror obj %s mov %d of %d phases %u first x %d,%d last x %d,%d pic %s/%s sum %08x/%08x", object.name.c_str(), movement.id, movement.mirrorOfId,
				movement.phases, phases.empty() ? 0 : phases[0].topLeft.x, phases.empty() ? 0 : phases[0].anchor.x, phases.empty() ? 0 : phases.back().topLeft.x,
				phases.empty() ? 0 : phases.back().anchor.x, okMirrored ? "ok" : "none", okOriginal ? "ok" : "none", okMirrored ? AnimData::checksum(mirrored) : 0,
				okOriginal ? AnimData::checksum(original) : 0);

			return;
		}
	}
}

void selfTestAnimations() {
	AnimData data;
	const Common::Array<AnimSceneInfo> scenes = data.scenes();
	int current = 0;

	debug("DT animations game %d version %u scenes %u: %s", g_ngi->getGameGID(), g_ngi->_gameVersion, scenes.size(), data.describeSupport().c_str());

	for (const AnimSceneInfo &scene : scenes) {
		debug("DT animations scene-list %d %s source %d%s", scene.sceneId, scene.name.c_str(), (int)scene.source, scene.current ? " current" : "");

		if (scene.current)
			current = scene.sceneId;
	}

	if (!current && g_ngi->_game->runningScene())
		current = g_ngi->_game->runningScene()->_sceneId;

	selfTestScene(data, current, 6, 3);

	// the other scenes that are in memory (the repositories of the arcade games)
	for (const AnimSceneInfo &scene : scenes) {
		if (scene.source == kAnimSceneMemory && !scene.current)
			selfTestScene(data, scene.sceneId, 2, 2);
	}

	// a scene that is not in memory
	for (const AnimSceneInfo &scene : scenes) {
		if (scene.source == kAnimScenePrivate && !scene.current) {
			selfTestScene(data, scene.sceneId, 3, 2);
			break;
		}
	}

	data.dropPrivate();
}

void cleanupAnimations() {
	delete _state->_animations;
	_state->_animations = nullptr;
}

} // namespace DT
} // namespace NGI
