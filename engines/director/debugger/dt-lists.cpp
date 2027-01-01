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
#include "common/archive.h"
#include "director/archive.h"
#include "director/cast.h"
#include "director/debugger.h"
#include "director/debugger/dt-internal.h"
#include "director/movie.h"
#include "director/overview.h"
#include "director/score.h"
#include "director/window.h"
#include "director/lingo/lingo-object.h"

#include "graphics/macgui/macwindow.h"

namespace Director {
namespace DT {

static void cacheVars() {
	// take a snapshot of the variables every 500 ms
	if ((g_director->getTotalPlayTime() - _state->_vars._lastTimeRefreshed) > 500) {
		_state->_vars._prevLocals = _state->_vars._locals;
		if (g_lingo->_state->localVars) {
			_state->_vars._locals = *g_lingo->_state->localVars;
		} else {
			_state->_vars._locals.clear();
		}

		_state->_vars._prevGlobals = _state->_vars._globals;
		_state->_vars._globals = g_lingo->_globalvars;
		_state->_vars._lastTimeRefreshed = g_director->getTotalPlayTime();
	}
}

void showVars() {
	if (!_state->_w.vars)
		return;

	cacheVars();

	Director::Lingo *lingo = g_director->getLingo();
	ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(300, 250), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Vars", &_state->_w.vars)) {
		Common::Array<Common::String> keyBuffer;
		_state->_vars._nameFilter.Draw("Filter");

		if (ImGui::CollapsingHeader("Global vars:", ImGuiTreeNodeFlags_DefaultOpen)) {
			for (auto &it : _state->_vars._globals) {
				keyBuffer.push_back(it._key);
			}
			Common::sort(keyBuffer.begin(), keyBuffer.end());

			uint32 id = 0;
			for (auto &i : keyBuffer) {
				if (!_state->_vars._nameFilter.PassFilter(i.c_str()))
					continue;
				ImGui::PushID(id);
				Datum &val = _state->_vars._globals.getVal(i);
				bool changed = !_state->_vars._prevGlobals.contains(i) || !(_state->_vars._globals.getVal(i) == _state->_vars._prevGlobals.getVal(i));
				displayVariable(i, changed);

				const Common::String label = getVariableLabelVW(i);
				if (!label.empty()) {
					ImGui::SameLine();
					ImGui::TextDisabled("%s", label.c_str());
				}

				ImGui::SameLine();
				ImGui::Text(" - [%s] %s", val.type2str(), formatStringForDump(val.asString(true)).c_str());
				if (ImGui::BeginPopupContextItem("v")) {
					if (ImGui::MenuItem("Copy value"))
						ImGui::SetClipboardText(val.asString(true).c_str());
					ImGui::EndPopup();
				}
				ImGui::PopID();
				id += 1;
			}
			keyBuffer.clear();
		}
		if (ImGui::CollapsingHeader("Local vars:", ImGuiTreeNodeFlags_None)) {
			if (!_state->_vars._locals.empty()) {
				for (auto &it : _state->_vars._locals) {
					keyBuffer.push_back(it._key);
				}
				Common::sort(keyBuffer.begin(), keyBuffer.end());

				uint32 id = 0;
				for (auto &i : keyBuffer) {
					if (!_state->_vars._nameFilter.PassFilter(i.c_str()))
						continue;
					ImGui::PushID(id);
					Datum &val = _state->_vars._locals.getVal(i);
					bool changed = !_state->_vars._prevLocals.contains(i) || !(_state->_vars._locals.getVal(i) == _state->_vars._prevLocals.getVal(i));
					displayVariable(i, changed);
					ImGui::SameLine();
					ImGui::Text(" - [%s] %s", val.type2str(), formatStringForDump(val.asString(true)).c_str());
					if (ImGui::BeginPopupContextItem("v")) {
						if (ImGui::MenuItem("Copy value"))
							ImGui::SetClipboardText(val.asString(true).c_str());
						ImGui::EndPopup();
					}
					ImGui::PopID();
					id += 1;
				}
				keyBuffer.clear();
			} else {
				ImGui::Text("  (no local vars)");
			}
		}
		if (ImGui::CollapsingHeader("Instance/property vars:", ImGuiTreeNodeFlags_None)) {
			if (lingo->_state->me.type == OBJECT && lingo->_state->me.u.obj->getObjType() & (kFactoryObj | kScriptObj)) {
				ScriptContext *script = static_cast<ScriptContext *>(lingo->_state->me.u.obj);
				for (uint32 i = 1; i <= script->getPropCount(); i++) {
					keyBuffer.push_back(script->getPropAt(i));
				}
				Common::sort(keyBuffer.begin(), keyBuffer.end());

				uint32 id = 0;
				for (auto &i : keyBuffer) {
					if (!_state->_vars._nameFilter.PassFilter(i.c_str()))
						continue;
					ImGui::PushID(id);
					Datum val = script->getProp(i);
					displayVariable(i, false);
					ImGui::SameLine();
					ImGui::Text(" - [%s] %s", val.type2str(), formatStringForDump(val.asString(true)).c_str());
					if (ImGui::BeginPopupContextItem("v")) {
						if (ImGui::MenuItem("Copy value"))
							ImGui::SetClipboardText(val.asString(true).c_str());
						ImGui::EndPopup();
					}
					ImGui::PopID();
					id += 1;
				}
				keyBuffer.clear();
			} else {
				ImGui::Text("  (no instance or property)");
			}
		}
	}
	ImGui::End();
}

void showWatchedVars() {
	if (!_state->_w.watchedVars)
		return;

	cacheVars();

	ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(300, 250), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Watched Vars", &_state->_w.watchedVars)) {
		int id = -1;
		for (auto &v : _state->_variables) {
			Datum name(v._key);
			name.type = VARREF;
			Datum val = g_lingo->varFetch(name, true);

			bool outOfScope = (val.type == VOID);

			id += 1;
			ImGui::PushID(id);
			displayVariable(v._key, false, outOfScope);

			ImGui::SameLine();
			ImGui::Text(" - [%s] %s", val.type2str(), formatStringForDump(val.asString(true)).c_str());
			if (ImGui::BeginPopupContextItem("v")) {
				if (ImGui::MenuItem("Copy value"))
					ImGui::SetClipboardText(val.asString(true).c_str());
				ImGui::EndPopup();
			}
			ImGui::PopID();
		}

		if (_state->_variables.empty())
			ImGui::Text("(no watched variables)");

		ImGui::Separator();
		if (ImGui::CollapsingHeader("Write Log")) {
			if (ImGui::BeginChild("##watchlog", ImVec2(0, 150), true)) {
				for (int i = (int)_state->_watchLog.size() - 1; i >= 0; i--) {
					ImGuiState::WatchLogEntry &entry = _state->_watchLog[i];
					ImGui::TextColored(
						ImVec4(1.0f, 0.4f, 0.4f, 1.0f),
						"write '%s': %s  [%s]",
						entry.varName.c_str(),
						entry.value.c_str(),
						entry.scriptRef.c_str()
					);
				}

				if (_state->_watchLog.empty())
					ImGui::Text("(no writes logged)");
			}
			ImGui::EndChild();

			if (ImGui::Button("Clear Log"))
				_state->_watchLog.clear();
		}
	}
	ImGui::End();
}

// Make the UI compact because there are so many fields
static void PushStyleCompact() {
	ImGuiStyle &style = ImGui::GetStyle();
	ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(style.FramePadding.x, (float)(int)(style.FramePadding.y * 0.60f)));
	ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(style.ItemSpacing.x, (float)(int)(style.ItemSpacing.y * 0.60f)));
}

static void PopStyleCompact() {
	ImGui::PopStyleVar(2);
}

void showBreakpointList() {
	if (!_state->_w.bpList)
		return;

	ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(480, 240), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Breakpoints", &_state->_w.bpList)) {
		auto &bps = g_lingo->getBreakpoints();
		if (ImGui::BeginTable("BreakpointsTable", 6, ImGuiTableFlags_SizingFixedFit)) {
			for (uint i = 0; i < 6; i++)
				ImGui::TableSetupColumn(NULL, (i == 2 || i == 5) ? ImGuiTableColumnFlags_WidthStretch : ImGuiTableColumnFlags_NoHeaderWidth);

			for (uint i = 0; i < bps.size(); i++) {
				if (bps[i].type != kBreakpointFunction)
					continue;

				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				ImGui::PushID(i);

				ImDrawList *dl = ImGui::GetWindowDrawList();
				ImVec2 pos = ImGui::GetCursorScreenPos();
				const ImVec2 mid(pos.x + 7, pos.y + 7);

				ImVec4 color = bps[i].enabled ? _state->theme->bp_color_enabled : _state->theme->bp_color_disabled;
				ImGui::InvisibleButton("Line", ImVec2(16, ImGui::GetFontSize()));
				if (ImGui::IsItemClicked(0)) {
					if (bps[i].enabled) {
						bps[i].enabled = false;
						color = _state->theme->bp_color_disabled;
					} else {
						bps[i].enabled = true;
						color = _state->theme->bp_color_enabled;
					}
				}

				if (!bps[i].enabled && ImGui::IsItemHovered()) {
					color = _state->theme->bp_color_hover;
				}

				if (bps[i].enabled)
					dl->AddCircleFilled(mid, 4.0f, ImColor(color));
				else
					dl->AddCircle(mid, 4.0f, ImColor(_state->theme->line_color));

				// enabled column
				ImGui::TableNextColumn();
				PushStyleCompact();
				ImGui::Checkbox("", &bps[i].enabled);
				PopStyleCompact();

				// description
				ImGui::TableNextColumn();
				Common::String desc;
				if (bps[i].scriptId)
					desc = Common::String::format("%d: %s", bps[i].scriptId, bps[i].funcName.c_str());
				else
					desc = bps[i].funcName;
				ImGui::Text("%s", desc.c_str());

				// remove bp
				ImGui::TableNextColumn();
				pos = ImGui::GetCursorScreenPos();
				const bool del = ImGui::InvisibleButton("DelBp", ImVec2(16, ImGui::GetFontSize()));
				const bool hovered = ImGui::IsItemHovered();
				const float fontSize = ImGui::GetFontSize();
				const float cross_extent = ImGui::GetFontSize() * 0.5f * 0.7071f - 1.0f;
				const ImU32 cross_col = ImGui::GetColorU32(ImGuiCol_Text);
				const ImVec2 center = pos + ImVec2(0.5f + fontSize * 0.5f, 1.0f + fontSize * 0.5f);
				if (hovered)
					dl->AddCircleFilled(center, MAX(2.0f, fontSize * 0.5f + 1.0f), ImGui::GetColorU32(ImGuiCol_ButtonActive));
				dl->AddLine(center + ImVec2(+cross_extent, +cross_extent), center + ImVec2(-cross_extent, -cross_extent), cross_col, 1.0f);
				dl->AddLine(center + ImVec2(+cross_extent, -cross_extent), center + ImVec2(-cross_extent, +cross_extent), cross_col, 1.0f);

				// offset
				ImGui::TableNextColumn();
				ImGui::Text("%d", bps[i].funcOffset);

				// condition: fires only when this Lingo expression is true
				ImGui::TableNextColumn();
				char cond[128];
				Common::strlcpy(cond, bps[i].condition.c_str(), sizeof(cond));
				ImGui::SetNextItemWidth(-FLT_MIN);
				if (ImGui::InputTextWithHint("##cond", "condition", cond, sizeof(cond)))
					bps[i].condition = cond;

				ImGui::PopID();

				if (del) {
					g_lingo->delBreakpoint(bps[i].id);
					break;
				}
			}
			ImGui::EndTable();
		}
	}
	ImGui::End();
}

void showArchive() {
	if (!_state->_w.archive)
		return;

	ImVec2 pos(40, 40);
	ImGui::SetNextWindowPos(pos, ImGuiCond_FirstUseEver);

	ImVec2 windowSize = ImGui::GetMainViewport()->Size * 0.8f;
	ImGui::SetNextWindowSize(windowSize, ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Archive", &_state->_w.archive)) {
		{ // Left pane
			ImGui::BeginChild("ChildL", ImVec2(ImGui::GetContentRegionAvail().x * 0.3f, ImGui::GetContentRegionAvail().y), ImGuiChildFlags_None);

			for (auto &it : g_director->_allSeenResFiles) {
				Archive *archive = it._value.get();

				if (ImGui::TreeNode(archive->getPathName().toString().c_str())) {
					Common::Array<uint32> typeList = archive->getResourceTypeList();
					Common::sort(typeList.begin(), typeList.end());

					for (auto tag : typeList) {
						if (ImGui::TreeNode((void*)(intptr_t)tag, "%s", tag2str(tag))) {
							Common::Array<uint32> resList = archive->getResourceIDList(tag);
							Common::sort(resList.begin(), resList.end());

							for (auto id : resList) {
								if (ImGui::Selectable(Common::String::format("%d", id).c_str())) {
									_state->_archive.path = it._key;
									_state->_archive.resType = tag;
									_state->_archive.resId = id;

									free(_state->_archive.data);
									_state->_archive.data = nullptr;
									_state->_archive.dataSize = 0;

									Common::SeekableReadStreamEndian *res = archive->getResource(tag, id);
									if (res) {
										_state->_archive.data = (byte *)malloc(res->size());
										res->read(_state->_archive.data, res->size());
										_state->_archive.dataSize = res->size();

										delete res;
									}
								}
							}

							ImGui::TreePop();
						}
					}

					ImGui::TreePop();
				}
			}

			ImGui::EndChild();
		}

		ImGui::SameLine();

		{ // Right pane
			ImGui::BeginChild("ChildR", ImVec2(ImGui::GetContentRegionAvail().x, ImGui::GetContentRegionAvail().y), ImGuiChildFlags_Borders);

			ImGui::Text("Resource %s %d (%d bytes)", tag2str(_state->_archive.resType), _state->_archive.resId, _state->_archive.dataSize);

			ImGui::Separator();

			if (!_state->_archive.path.empty())
				_state->_archive.memEdit.DrawContents(_state->_archive.data, _state->_archive.dataSize);

			ImGui::EndChild();
		}

	}
	ImGui::End();
}

void showWindows() {
	if (!_state->_w.windows)
		return;

	ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(700, 280), ImGuiCond_FirstUseEver);

	if (!ImGui::Begin("Windows", &_state->_w.windows)) {
		ImGui::End();
		return;
	}

	// Stage is not in getWindowList() — it must be prepended separately
	Common::Array<Window *> allWindows;
	allWindows.push_back(g_director->getStage());
	for (auto w : *g_director->getWindowList())
		allWindows.push_back(w);

	float availH = ImGui::GetContentRegionAvail().y;
	ImVec2 tableSize(0, availH * 0.5f);
	if (ImGui::BeginTable("##windowtable", 6,
			ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
			ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable |
			ImGuiTableFlags_ScrollY, tableSize)) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("Title",       0, 100.f);
		ImGui::TableSetupColumn("Movie",       0, 130.f);
		ImGui::TableSetupColumn("Filename",    ImGuiTableColumnFlags_WidthStretch, 160.f);
		ImGui::TableSetupColumn("State",       0, 75.f);
		ImGui::TableSetupColumn("Frame",       0, 55.f);
		ImGui::TableSetupColumn("Shared Cast", ImGuiTableColumnFlags_WidthStretch, 140.f);
		ImGui::TableHeadersRow();

		for (uint i = 0; i < allWindows.size(); i++) {
			Window *window = allWindows[i];
			ImGui::PushID((int)i);
			ImGui::TableNextRow();

			ImGui::TableNextColumn();
			bool isStage = (window == g_director->getStage());
			const char *title = isStage ? "(stage)" :
				(window->getMacWindow() ? window->getMacWindow()->getTitle().c_str() : "");
			if (*title)
				ImGui::TextUnformatted(title);
			else
				ImGui::TextDisabled("(untitled)");

			Movie *movie = window->getCurrentMovie();

			ImGui::TableNextColumn();
			if (movie)
				ImGui::TextUnformatted(movie->getMacName().c_str());
			else
				ImGui::TextDisabled("(none)");

			ImGui::TableNextColumn();
			Common::String filename = window->getFileName();
			if (!filename.empty())
				ImGui::TextUnformatted(filename.c_str());
			else if (!window->getCurrentPath().empty())
				ImGui::TextUnformatted(window->getCurrentPath().c_str());
			else
				ImGui::TextDisabled("(none)");

			ImGui::TableNextColumn();
			if (movie) {
				Score *score = movie->getScore();
				if (score) {
					const char *stateStr = "unknown";
					switch (score->_playState) {
					case kPlayNotStarted:         stateStr = "not started"; break;
					case kPlayLoaded:             stateStr = "loaded";      break;
					case kPlayStarted:            stateStr = "playing";     break;
					case kPlayStopped:            stateStr = "stopped";     break;
					case kPlayPaused:             stateStr = "paused";      break;
					case kPlayPausedAfterLoading: stateStr = "paused (after load)"; break;
					}
					ImGui::TextUnformatted(stateStr);
				}
			} else {
				ImGui::TextDisabled("-");
			}

			ImGui::TableNextColumn();
			if (movie) {
				Score *score = movie->getScore();
				if (score)
					ImGui::Text("%d / %d", score->getCurrentFrameNum(), score->getFramesNum());
				else
					ImGui::TextDisabled("-");
			} else {
				ImGui::TextDisabled("-");
			}

			ImGui::TableNextColumn();
			Cast *sharedCast = movie ? movie->getSharedCast() : nullptr;
			if (sharedCast && sharedCast->getArchive())
				ImGui::TextUnformatted(sharedCast->getArchive()->getPathName().toString().c_str());
			else
				ImGui::TextDisabled("(none)");

			ImGui::PopID();
		}

		ImGui::EndTable();
	}

	ImGui::SeparatorText("All Movies");

	// .dir (D4+), .dxr (protected), .dcr (Shockwave), .mmm (D2/D3)
	static const char *moviePatterns[] = {
		"*.dir", "*.DIR", "*.dxr", "*.DXR",
		"*.dcr", "*.DCR", "*.mmm", "*.MMM",
	};
	Common::ArchiveMemberList dirFiles;
	for (auto pattern : moviePatterns)
		SearchMan.listMatchingMembers(dirFiles, pattern);

	// deduplicate by name
	Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> seen;
	Common::ArchiveMemberList uniqueFiles;
	for (auto &f : dirFiles) {
		if (!seen.contains(f->getName())) {
			seen[f->getName()] = true;
			uniqueFiles.push_back(f);
		}
	}

	ImGui::Text("%d movies found", (int)uniqueFiles.size());

	if (ImGui::BeginTable("##allfiles", 1,
			ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
			ImGuiTableFlags_SizingStretchProp | ImGuiTableFlags_ScrollY,
			ImVec2(0, ImGui::GetContentRegionAvail().y))) {
		ImGui::TableSetupScrollFreeze(0, 1);
		ImGui::TableSetupColumn("Filename", ImGuiTableColumnFlags_WidthStretch);
		ImGui::TableHeadersRow();

		for (auto &f : uniqueFiles) {
			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			if (ImGui::Selectable(f->getName().c_str(), false, ImGuiSelectableFlags_SpanAllColumns)) {
				Datum frame, movie;
				movie.type = STRING;
				movie.u.s = new Common::String(f->getName());
				// commandgo resets go-registered handlers on the movie swap
				g_lingo->func_goto(frame, movie, true);
			}
		}

		ImGui::EndTable();
	}

	ImGui::End();
}

static Common::String getOverviewKind(const OverviewIcon &icon) {
	switch (icon.kind) {
	case kOverviewMovie:		return "movie";
	case kOverviewSound:		return Common::String::format("sound %d, %d", icon.values[0], icon.values[1]);
	case kOverviewMacPaint:		return "MacPaint";
	case kOverviewTimer:		return "timer";
	case kOverviewPict:			return "PICT";
	case kOverviewGlue:			return "Glue";
	case kOverviewAccelerator:	return "accelerator";
	case kOverviewNested:		return "overview";
	case kOverviewBulletChart:	return "bullet chart";
	default:
		if (icon.kind > kOverviewTransition && icon.kind < kOverviewBulletChart)
			return Common::String::format("transition %d", icon.kind - kOverviewTransition);

		return Common::String::format("unknown %d", icon.kind);
	}
}

static Common::String getOverviewFlags(uint16 flags) {
	static const struct {
		uint16 flag;
		const char *name;
	} names[] = {
		{ kOverviewNoSound, "no sound" }, { kOverviewUseTimer, "timer" }, { kOverviewShowFirst, "show first" },
		{ kOverviewKeepLast, "keep last" }, { kOverviewHasPosition, "position" }
	};

	Common::String res;
	for (auto &it : names)
		if (flags & it.flag)
			res += (res.empty() ? "" : ", ") + Common::String(it.name);

	return res;
}

// The slide lists of VideoWorks II and Director 1 and 2, the innermost one is playing
void showOverview() {
	if (!_state->_w.overview)
		return;

	ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(640, 320), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Overview", &_state->_w.overview)) {
		const Common::Array<Overview *> &overviews = g_director->getStage()->getOverviews();
		if (overviews.empty())
			ImGui::TextDisabled("No overview is playing");

		for (uint i = 0; i < overviews.size(); i++) {
			const Common::Array<OverviewIcon> &icons = overviews[i]->getIcons();
			// The column which plays ends before the next icon
			uint playing = overviews[i]->getNextIcon();
			while (playing > 1 && !(icons[playing - 1].flags & kOverviewNewColumn))
				playing--;

			ImGui::PushID(i);
			ImGui::SeparatorText(overviews[i]->_path.baseName().c_str());

			if (ImGui::BeginTable("##icons", 6, ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_Resizable)) {
				ImGui::TableSetupColumn("Column");
				ImGui::TableSetupColumn("Kind");
				ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
				ImGui::TableSetupColumn("Delay");
				ImGui::TableSetupColumn("Repeats");
				ImGui::TableSetupColumn("Flags");
				ImGui::TableHeadersRow();

				int column = 0;
				for (uint k = 0; k < icons.size(); k++) {
					const OverviewIcon &icon = icons[k];
					const bool isNew = !k || (icon.flags & kOverviewNewColumn);
					column += isNew;
					ImGui::TableNextRow();
					if (k + 1 >= playing && k < overviews[i]->getNextIcon())
						ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, _state->theme->current_statement_bg);

					ImGui::TableNextColumn();
					if (isNew)
						ImGui::Text("%d", column);

					ImGui::TableNextColumn();
					ImGui::TextUnformatted(getOverviewKind(icon).c_str());
					ImGui::TableNextColumn();
					ImGui::TextUnformatted(icon.name.c_str());
					ImGui::TableNextColumn();
					ImGui::Text("%d", icon.delay);
					ImGui::TableNextColumn();
					ImGui::Text("%d", icon.repeats);
					ImGui::TableNextColumn();
					ImGui::TextUnformatted(getOverviewFlags(icon.flags).c_str());
				}

				ImGui::EndTable();
			}

			ImGui::PopID();
		}
	}

	ImGui::End();
}

} // namespace DT
} // namespace Director
