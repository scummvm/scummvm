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

#include "common/memstream.h"

#include "backends/imgui/IconsMaterialSymbols.h"
#include "director/director.h"
#include "director/debugger/dt-internal.h"
#include "director/debugger/debugtools.h"

#include "director/cast.h"
#include "director/castmember/castmember.h"
#include "director/channel.h"
#include "director/frame.h"
#include "director/movie.h"
#include "director/score.h"
#include "director/sprite.h"
#include "director/window.h"


namespace Director {
namespace DT {

enum { kModeMember, kModeBehavior, kModeLocation, kModeInk, kModeBlend, kModeExtended};
enum { kChTempo, kChPalette, kChTransition, kChSound1, kChSound2, kChScript };
const char *modes[] = { "Member", "Behavior", "Location", "Ink", "Blend", "Extended" };
const char *modes2[] = {
	ICON_MS_TIMER, "Tempo",					// timer
	ICON_MS_PALETTE, "Palette",				// palette
	ICON_MS_TRANSITION_FADE, "Transition",	// transition_fade
	ICON_MS_VOLUME_UP,"Sound 1",			// volume_up
	ICON_MS_VOLUME_DOWN,"Sound 2",			// volume_down
	ICON_MS_FORMS_APPS_SCRIPT, "Script",	// forms_apps_script
};

struct ScoreLayout {
	ImVec2 themeSelectorPos;
	ImVec2 labelBarPos;
	ImVec2 sidebar1Pos;
	ImVec2 mainChannelGridPos;
	ImVec2 modeSelectorPos;
	ImVec2 rulerPos;
	ImVec2 sidebar2Pos;
	ImVec2 gridPos;
	ImVec2 sliderPos;
	ImVec2 sliderYPos;
	ImVec2 centerButtonPos;
};

static ScoreLayout computeLayout(ImVec2 origin, ImGuiState::ScoreConfig &cfg) {
	ScoreLayout l;
	ImVec2 size = ImGui::GetWindowSize();
	float paddingX = cfg._sidebarWidth + 50.0f;
	float paddingY = cfg._rulerHeight + cfg._cellHeight * 7 + 150.0f;
	cfg._visibleFrames = MAX<int>((size.x - paddingX) / cfg._cellWidth, 10);
	cfg._visibleChannels = MAX<int>((size.y - paddingY) / cfg._cellHeight, 10);
	cfg._tableWidth = cfg._cellWidth * cfg._visibleFrames;
	cfg._tableHeight = cfg._cellHeight * cfg._visibleChannels;
	cfg._rulerWidth = cfg._tableWidth;
	cfg._sidebar1Height = cfg._cellHeight * 6;
	cfg._labelBarHeight = cfg._cellHeight;
	cfg._cellHeightExtended = 5 * cfg._cellHeight;

	l.themeSelectorPos = ImVec2(origin.x, origin.y);
	l.labelBarPos = ImVec2(origin.x + cfg._sidebarWidth, origin.y);
	l.sidebar1Pos = ImVec2(origin.x, origin.y + cfg._labelBarHeight);
	l.mainChannelGridPos = ImVec2(origin.x + cfg._sidebarWidth, origin.y + cfg._labelBarHeight);
	l.modeSelectorPos = ImVec2(origin.x, origin.y + cfg._sidebar1Height + cfg._labelBarHeight);
	l.rulerPos = ImVec2(origin.x + cfg._sidebarWidth, origin.y + cfg._sidebar1Height + cfg._labelBarHeight);
	l.sidebar2Pos = ImVec2(origin.x, origin.y + cfg._sidebar1Height + cfg._rulerHeight + cfg._labelBarHeight);
	l.gridPos = ImVec2(origin.x + cfg._sidebarWidth, origin.y + cfg._sidebar1Height + cfg._rulerHeight + cfg._labelBarHeight);
	l.sliderPos = ImVec2(origin.x + cfg._sidebarWidth, origin.y + cfg._labelBarHeight + cfg._sidebar1Height + cfg._rulerHeight + cfg._tableHeight + 8.0f);
	l.sliderYPos = ImVec2(origin.x + cfg._sidebarWidth + cfg._tableWidth + 8.0f, origin.y + cfg._sidebar1Height + cfg._labelBarHeight + cfg._rulerHeight);
	l.centerButtonPos = ImVec2(origin.x, origin.y + cfg._labelBarHeight + cfg._sidebar1Height + cfg._rulerHeight + cfg._tableHeight + 8.0f);
	return l;
}

// helper to convert color for drawlist
static inline ImU32 U32(const ImVec4 &c) {
	return ImGui::GetColorU32(c);
}



// help to draw tool tip with wrapped text
static void setTooltip(const char *fmt, ...) {
	va_list args;
	va_start(args, fmt);
	// format the string first
	Common::String text = Common::String::vformat(fmt, args);
	va_end(args);

	float textWidth = ImGui::CalcTextSize(text.c_str(), nullptr, false, 300.0f).x;
	ImGui::SetNextWindowSize(ImVec2(MIN(textWidth + 16.0f, 300.0f), 0.0f));
	ImGui::BeginTooltip();
	ImGui::TextWrapped("%s", text.c_str());
	ImGui::EndTooltip();
}

static Common::String clipText(const Common::String &text, float availWidth) {
	if (availWidth <= 0.0f || text.empty())
		return "";
	if (ImGui::CalcTextSize(text.c_str()).x <= availWidth)
		return text;
	float ellipsisW = ImGui::CalcTextSize("..").x;
	float budget = availWidth - ellipsisW;
	if (budget <= 0.0f)
		return "..";

	// binary search for the cut point instead of linear scan
	int lo = 0, hi = (int)text.size();
	while (lo < hi) {
		int mid = (lo + hi + 1) / 2;
		if (ImGui::CalcTextSize(text.substr(0, mid).c_str()).x <= budget)
			lo = mid;
		else
			hi = mid - 1;
	}
	if (lo == 0)
		return "..";
	return text.substr(0, lo) + "..";
}

static void buildContinuationData(Window *window) {
	if (_state->_loadedContinuationData == movieId(window->getCurrentMovie())) {
		return;
	}

	_state->_scorePageSlider = 0;
	_state->_continuationData.clear();

	Score *score = window->getCurrentMovie()->getScore();
	uint numFrames = score->_scoreCache.size();

	if (numFrames == 0)
		return;

	uint numChannels = score->_scoreCache[0]->_sprites.size();
	_state->_continuationData.resize(numChannels);

	for (int ch = 0; ch < (int)numChannels; ch++) {
		_state->_continuationData[ch].resize(numFrames);

		uint currentContinuation = 1;
		for (int f = 0; f < (int)numFrames; f++) {
			const Frame &frame = *score->_scoreCache[f];
			// not every frame is guaranteed to carry the same channel count
			if (ch >= (int)frame._sprites.size()) {
				_state->_continuationData[ch][f].first = f;
				currentContinuation = f;
				continue;
			}
			Sprite &sprite = *frame._sprites[ch];

			const Frame *prevFrame = (f == 0) ? nullptr : score->_scoreCache[f - 1];
			Sprite *prevSprite = (prevFrame && ch < (int)prevFrame->_sprites.size()) ? prevFrame->_sprites[ch] : nullptr;

			if (prevSprite) {
				if (!(*prevSprite == sprite)) {
					currentContinuation = f;
				}
			} else {
				currentContinuation = f;
			}

			_state->_continuationData[ch][f].first = currentContinuation;

#if 0
			if (ch == 3 && prevSprite && f >= 20 && f < 49) {
				warning("%02d: st: %d cid: %d sp: %d w: %d h: %d i: %d f: %d b: %d bl: %d in: %d t: %d",
					f,
					prevSprite->_spriteType == sprite._spriteType,
					prevSprite->_castId == sprite._castId,
					prevSprite->_startPoint == sprite._startPoint,
					prevSprite->Width == sprite.Width,
					prevSprite->Height == sprite.Height,
					prevSprite->_ink == sprite._ink,
					prevSprite->_foreColor == sprite._foreColor,
					prevSprite->_backColor == sprite._backColor,
					prevSprite->_blendAmount == sprite._blendAmount,
					prevSprite->_ink == sprite._ink,
					prevSprite->_thickness == sprite._thickness
				);
			}
#endif
		}

		currentContinuation = 1;
		for (int f = (int)numFrames - 1; f >= 0; f--) {
			const Frame &frame = *score->_scoreCache[f];
			if (ch >= (int)frame._sprites.size()) {
				_state->_continuationData[ch][f].second = f;
				currentContinuation = f;
				continue;
			}
			Sprite &sprite = *frame._sprites[ch];

			const Frame *nextFrame = (f == (int)numFrames - 1) ? nullptr : score->_scoreCache[f + 1];
			Sprite *nextSprite = (nextFrame && ch < (int)nextFrame->_sprites.size()) ? nextFrame->_sprites[ch] : nullptr;

			if (nextSprite) {
				if (!(*nextSprite == sprite)) {
					currentContinuation = f;
				}
			} else {
				currentContinuation = f;
			}
			_state->_continuationData[ch][f].second = currentContinuation;
		}
	}

	_state->_loadedContinuationData = movieId(window->getCurrentMovie());
}

static void drawSliderY(ImVec2 pos, int numChannels) {
	auto &cfg = _state->_scoreCfg;
	ImGui::SetCursorScreenPos(pos);
	ImGui::SetNextItemWidth(16.0f);
	int visibleChannels = (_state->_scoreMode == kModeExtended) ? (int)(cfg._tableHeight / cfg._cellHeightExtended) : cfg._visibleChannels;
	int maxScroll = MAX(1, numChannels - visibleChannels);
	ImGui::VSliderInt("##channelSlider", ImVec2(16.0f, cfg._tableHeight), &_state->_scoreState.channelScrollOffset, maxScroll, 1);
}

static void drawSidebar1(ImDrawList *dl, ImVec2 startPos, Score *score) {
	float toggleColWidth = 20.0f;
	float labelColWidth = 40.0f;
	float totalWidth = toggleColWidth + labelColWidth;
	auto &cfg = _state->_scoreCfg;

	for (int ch = 1; ch <= 6; ch++) {
		float y = startPos.y + (ch - 1) * cfg._cellHeight;
		ImVec2 rowMin = ImVec2(startPos.x, y);
		ImVec2 rowMax = ImVec2(startPos.x + totalWidth, y + cfg._cellHeight);

		dl->AddRectFilled(rowMin, rowMax, _state->theme->tableDarkColor);
		addThinRect(dl, rowMin, rowMax, _state->theme->borderColor);

		float radius = 5.0f;
		float pad  = cfg._cellHeight * 0.12f; // inner padding

		ImVec2 center(rowMin.x + pad + radius, rowMax.y - pad - radius);

		dl->AddCircleFilled(center, radius, _state->theme->channel_toggle);

		// channel number centered in the right column
		ImFont *iconFont = ImGui::GetIO().FontDefault;
		const char *icon = modes2[(ch - 1) * 2];
		float textlen = ImGui::CalcTextSize(icon).x;
		float textX = startPos.x + toggleColWidth + (labelColWidth - textlen) / 2.0f;
		float textY = y + (cfg._cellHeight - ImGui::GetTextLineHeight()) / 2.0f;
		dl->AddText(iconFont, 0.0f, ImVec2(textX, textY), _state->theme->sidebarTextColor, icon);

		// invisible button covering the row for interaction
		ImGui::SetCursorScreenPos(rowMin);
		ImGui::InvisibleButton(Common::String::format("##s1row%d", ch).c_str(), ImVec2(totalWidth, cfg._cellHeight));
		if (ImGui::IsItemHovered())
			setTooltip("%s", modes2[(ch - 1) * 2 + 1]);

	}
}

static void drawSidebar2(ImDrawList *dl, ImVec2 startPos, Score *score, Window *window) {
	float toggleColWidth = 20.0f;
	float labelColWidth  = 40.0f;
	float totalWidth = toggleColWidth + labelColWidth;
	auto &cfg = _state->_scoreCfg;
	float cellH = (_state->_scoreMode == kModeExtended) ? cfg._cellHeightExtended : cfg._cellHeight; // using this only for cell height, as only cell height changes in extended mode
	int visibleChannels = (_state->_scoreMode == kModeExtended) ? (int)(cfg._tableHeight / cfg._cellHeightExtended) : cfg._visibleChannels;


	for (int i = 0; i < visibleChannels; i++) {
		int ch = i + _state->_scoreState.channelScrollOffset;
		float y = startPos.y + i * cellH;
		ImVec2 rowMin = ImVec2(startPos.x, y);
		ImVec2 rowMax = ImVec2(startPos.x + totalWidth, y + cellH);

		if (ch >= (int)score->_channels.size()) break;


		dl->AddRectFilled(rowMin, rowMax, _state->theme->tableDarkColor);
		addThinRect(dl, rowMin, rowMax, _state->theme->borderColor);

		// toggle circle
		// small square at bottom-left of the cell (size relative to cell)
		float radius = 5.0f;   // square size
		float pad  = cfg._cellHeight * 0.12f;   // inner padding

		ImVec2 center(rowMin.x + pad + radius, rowMax.y - pad - radius);

		bool isEngineVis = score->_channels[ch]->_visible;
		bool isHiddenFromStage = score->_channels[ch]->_hideFromStage;

		if (isHiddenFromStage) {
			float offset = 6.0f;
			ImVec2 boxMin(center.x - offset, center.y - offset);
			ImVec2 boxMax(center.x + offset, center.y + offset);
			dl->AddRectFilled(boxMin, boxMax, _state->theme->channel_hide_bg);
		}

		if (isEngineVis)
			dl->AddCircleFilled(center, radius, _state->theme->channel_toggle);
		else
			dl->AddCircle(center, radius, _state->theme->channel_toggle);

		ImGui::SetCursorScreenPos(rowMin);
		ImGui::InvisibleButton(Common::String::format("##s2toggle%d", ch).c_str(), ImVec2(toggleColWidth, cellH));
		if (ImGui::IsItemHovered())
			setTooltip("Playback toggle");
		if (ImGui::IsItemClicked()) { // determines what happens on toggle of the button
			score->_channels[ch]->_hideFromStage = !isHiddenFromStage;
			_state->_windowToRedraw = window;
		}

		// channel num and extra stuff if extended mode
		Common::String chStr = Common::String::format("%d", ch);
		float textX  = startPos.x + toggleColWidth;

		if (_state->_scoreMode != kModeExtended) {
			float textY = y + (cellH - ImGui::GetTextLineHeight()) / 2.0f;
			dl->AddText(ImVec2(textX, textY), _state->theme->sidebarTextColor, chStr.c_str());
		} else { // draw channel number and labels
			dl->AddText(ImVec2(textX, y + 2.0f), _state->theme->sidebarTextColor, chStr.c_str());
			const char *subLabels[] = { "Member", "Behavior", "Ink", "Blend", "Location" };
			float lineH = ImGui::GetTextLineHeight();
			for (int s = 0; s < 5; s++) {
				float subX = textX - 17.0f;
				float subY = y + lineH + 2.0f + s * lineH; // offset below channel number
				dl->AddText(ImVec2(subX, subY), _state->theme->sidebarTextColor, subLabels[s]);
			}
		}
	}
}

static void drawRuler(ImDrawList *dl, ImVec2 startPos) {
	auto &cfg = _state->_scoreCfg;
	int start = _state->_scoreState.xSliderValue;
	ImVec2 p1 = startPos;
	ImVec2 p2 = {p1.x + cfg._rulerWidth, p1.y + cfg._rulerHeight};

	dl->AddRectFilled(p1, p2, _state->theme->tableDarkColor);
	addThinRect(dl, p1, p2, _state->theme->borderColor);

	float bigTickLen = cfg._rulerHeight * 0.4f;
	float smallTickLen = cfg._rulerHeight * 0.3f;

	// i is the real frame number (1-indexed), rulerX is its pixel position
	for (int i = start; i < start + cfg._visibleFrames; i++) {
		float rulerX = p1.x + (i - start) * cfg._cellWidth + cfg._cellWidth / 2.0f;
		float len = smallTickLen;
		float thickness = 1.0f;

		if (i % 5 == 0) {
			len = bigTickLen;
			thickness = 1.5f;
			Common::String frameStr = Common::String::format("%d", i);
			float textlen = ImGui::CalcTextSize(frameStr.c_str()).x;
			dl->AddText(ImVec2(rulerX - textlen / 2, p1.y + 4.0), U32(_state->theme->type_color), frameStr.c_str());
		}

		dl->AddLine(ImVec2(rulerX, p2.y), ImVec2(rulerX, p2.y - len), U32(_state->theme->line_color), thickness);
	}
}

static void drawModeSelector(ImVec2 startPos) {
	auto &cfg = _state->_scoreCfg;
	ImGui::SetNextItemWidth(cfg._sidebarWidth);
	ImGui::SetCursorScreenPos(startPos);
	if (ImGui::BeginCombo("##mode", modes[_state->_scoreMode])) {
		for (int i = 0; i < IM_ARRAYSIZE(modes); i++) {
			bool isSelected = (_state->_scoreMode == i);
			if (ImGui::Selectable(modes[i], isSelected))
				_state->_scoreMode = i;
			if (isSelected)
				ImGui::SetItemDefaultFocus();
		}
		ImGui::EndCombo();
	}
}

static void drawSpriteInspector(Score *score, Movie *movie, uint numFrames) {

	if (_state->_scoreFrameOffset >= (int)numFrames)
		_state->_scoreFrameOffset = 1;

	{ // Render sprite details
		Sprite *sprite = nullptr;
		CastMember *castMember = nullptr;
		bool shape = false;

		if (_state->_selectedScoreCast.frame != -1 && !_state->_selectedScoreCast.isMainChannel
				&& _state->_selectedScoreCast.frame < (int)score->_scoreCache.size()
				&& _state->_selectedScoreCast.channel < (int)score->_scoreCache[_state->_selectedScoreCast.frame]->_sprites.size())
			sprite = score->_scoreCache[_state->_selectedScoreCast.frame]->_sprites[_state->_selectedScoreCast.channel];

		if (sprite) {
			// resolve through the movie: the member can live in any cast lib
			// or the shared cast, not just the default one
			castMember = movie->getCastMember(sprite->_castId);

			shape = sprite->isQDShape();
		}

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		ImGui::BeginChild("Image", ImVec2(200.0f, 70.0f));

		if (castMember || shape) {
			ImGuiImage imgID = {};

			if (castMember) {
				switch (castMember->_type) {
				case kCastBitmap:
					imgID = getImageID(castMember);
					break;
				case kCastShape:
					imgID = getShapeID(castMember);
					break;
				case kCastText:
				case kCastButton:
				case kCastRichText:
					imgID = getTextID(castMember);
					break;

				default:
					break;
				}
			}

			if (castMember && imgID.id) {
				Common::String name(getDisplayName(castMember));
				showImage(imgID, name.c_str(), 32.f);
			} else {
				ImGui::InvisibleButton("##canvas", ImVec2(32.f, 32.f));
			}
			ImGui::SameLine();
			ImGui::BeginGroup();
			ImGui::Text("%s", sprite->_castId.asString().c_str());
			ImGui::Text("%s", spriteType2str(sprite->_spriteType));
			ImGui::Text("Script:"); ImGui::SameLine();
			if (sprite->_scriptId.member)
				displayScriptRef(sprite->_scriptId);
			else
				ImGui::TextDisabled("none");
			ImGui::EndGroup();
		}

		ImGui::PopStyleColor();
		ImGui::EndChild();

		ImGui::SameLine();
		ImGui::BeginChild("Details", ImVec2(500.0f, 70.0f));

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		ImGui::BeginChild("Ink", ImVec2(150.0f, 20.0f));

		if (castMember || shape) {
			ImGui::Text("%s", inkType2str(sprite->_ink));
			ImGui::SameLine(70);
			ImGui::SetItemTooltip("Ink");
			ImGui::Text("|");
			ImGui::SameLine();
			ImGui::Text("%d", sprite->_blendAmount);
			ImGui::SameLine();
			ImGui::SetItemTooltip("Blend");
		}
		ImGui::PopStyleColor();
		ImGui::EndChild();

		ImGui::SameLine();

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		ImGui::BeginChild("Range", ImVec2(100.0f, 20.0f));

		if ((castMember || shape)
				&& _state->_selectedScoreCast.channel < (int)_state->_continuationData.size()
				&& _state->_selectedScoreCast.frame < (int)_state->_continuationData[_state->_selectedScoreCast.channel].size()) {
			ImGui::TextUnformatted("\uf816"); ImGui::SameLine();	// line_start_circle
			// the continuation data is 0-indexed but the frames are 1-indexed
			ImGui::Text("%4d", _state->_continuationData[_state->_selectedScoreCast.channel][_state->_selectedScoreCast.frame].first + 1); ImGui::SameLine(50);
			ImGui::SetItemTooltip("Start Frame");
			ImGui::TextUnformatted("\uf819"); ImGui::SameLine();	// line_end_square
			// the continuation data is 0-indexed but the frames are 1-indexed
			ImGui::Text("%4d", _state->_continuationData[_state->_selectedScoreCast.channel][_state->_selectedScoreCast.frame].second + 1); ImGui::SameLine();
			ImGui::SetItemTooltip("End Frame");
		}

		ImGui::PopStyleColor();
		ImGui::EndChild();

		ImGui::SameLine();

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		ImGui::BeginChild("Flags", ImVec2(200.0f, 20.0f));

		if (castMember || shape) {
			ImGui::Checkbox(ICON_MS_LOCK, &sprite->_enabled); ImGui::SameLine();
			ImGui::SetItemTooltip("enabled");
			ImGui::Checkbox(ICON_MS_EDIT_NOTE, &sprite->_editable); ImGui::SameLine();
			ImGui::SetItemTooltip("editable");
			ImGui::Checkbox(ICON_MS_MOVE_SELECTION_RIGHT, &sprite->_moveable); ImGui::SameLine();
			ImGui::SetItemTooltip("moveable");
			ImGui::Checkbox(ICON_MS_DYNAMIC_FEED, &sprite->_trails);
			ImGui::SetItemTooltip("trails");
		}
		ImGui::PopStyleColor();
		ImGui::EndChild();

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		ImGui::BeginChild("Colors", ImVec2(150.0f, 50.0f));

		if (castMember || shape) {
			ImVec4 fg = convertColor(sprite->_foreColor);

			ImGui::ColorButton("foreColor", fg);
			ImGui::SameLine();
			ImGui::Text("#%02x%02x%02x", (int)(fg.x * 255), (int)(fg.y * 255), (int)(fg.z * 255));
			ImGui::SetItemTooltip("Foreground Color");
			ImVec4 bg = convertColor(sprite->_backColor);
			ImGui::ColorButton("backColor", bg);
			ImGui::SameLine();
			ImGui::Text("#%02x%02x%02x", (int)(bg.x * 255), (int)(bg.y * 255), (int)(bg.z * 255));
			ImGui::SameLine();
			ImGui::SetItemTooltip("Background Color");
		}

		ImGui::PopStyleColor();
		ImGui::EndChild();

		ImGui::SameLine();

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		ImGui::BeginChild("Coordinates", ImVec2(150.0f, 50.0f));

		if (castMember || shape) {
			ImGui::Text("X:"); ImGui::SameLine();
			ImGui::Text("%d", sprite->_startPoint.x); ImGui::SameLine(75);
			ImGui::SetItemTooltip("Reg Point Horizontal");
			ImGui::Text("W:"); ImGui::SameLine();
			ImGui::Text("%d", sprite->getWidth());
			ImGui::SetItemTooltip("Width");

			ImGui::Text("Y:"); ImGui::SameLine();
			ImGui::Text("%d", sprite->_startPoint.y); ImGui::SameLine(75);
			ImGui::SetItemTooltip("Reg Point Vertical");
			ImGui::Text("H:"); ImGui::SameLine();
			ImGui::Text("%d", sprite->getHeight()); ImGui::SameLine();
			ImGui::SetItemTooltip("Height");
		}
		ImGui::PopStyleColor();
		ImGui::EndChild();

		ImGui::SameLine();

		ImGui::PushStyleColor(ImGuiCol_ChildBg, ImGui::GetStyleColorVec4(ImGuiCol_FrameBg));
		ImGui::BeginChild("Bbox", ImVec2(150.0f, 50.0f));

		if (castMember || shape) {
			const Common::Rect &box = sprite->getBbox(true);

			ImGui::Text("l:"); ImGui::SameLine();
			ImGui::Text("%d", box.left); ImGui::SameLine(75);
			ImGui::SetItemTooltip("Left");
			ImGui::Text("r:"); ImGui::SameLine();
			ImGui::Text("%d", box.right);
			ImGui::SetItemTooltip("Right");

			ImGui::Text("t:"); ImGui::SameLine();
			ImGui::Text("%d", box.top); ImGui::SameLine(75);
			ImGui::SetItemTooltip("Top");
			ImGui::Text("b:"); ImGui::SameLine();
			ImGui::Text("%d", box.bottom);
			ImGui::SetItemTooltip("Bottom");
		}
		ImGui::PopStyleColor();
		ImGui::EndChild();

		ImGui::EndChild();
	}

}

static void drawSpriteGrid(ImDrawList *dl, ImVec2 startPos, Score *score, Window *window) {
	int total_frames = (int)score->_scoreCache.size();
	Movie *movie = window->getCurrentMovie();

	auto &cfg = _state->_scoreCfg;
	float cellH = (_state->_scoreMode == kModeExtended) ? cfg._cellHeightExtended : cfg._cellHeight;
	int visibleChannels = (_state->_scoreMode == kModeExtended) ? (int)(cfg._tableHeight / cfg._cellHeightExtended) : cfg._visibleChannels;
	int startFrame = MAX(0, _state->_scoreState.xSliderValue - 1);
	int numChannels = MIN<int>(score->_scoreCache[0]->_sprites.size(), score->_maxChannelsUsed + 10);

	ImVec2 gridMin = startPos;
	ImVec2 gridMax = ImVec2(startPos.x + cfg._tableWidth, startPos.y + cfg._tableHeight);
	dl->PushClipRect(gridMin, gridMax, false);

	for (int i = 0; i < visibleChannels; i++) {
		int ch = i + _state->_scoreState.channelScrollOffset;
		if (ch >= numChannels) break;
		float y = startPos.y + i * cellH;

		// pass 1: draw cell backgrounds
		for (int f = 0; f < cfg._visibleFrames; f++) {
			int rf = startFrame + f;
			float x = startPos.x + f * cfg._cellWidth;
			ImVec2 cellMin = ImVec2(x, y);
			ImVec2 cellMax = ImVec2(x + cfg._cellWidth, y + cellH);
			ImU32 col = ((rf + 1) % 5 == 0) ? _state->theme->tableDarkColor : _state->theme->tableLightColor;
			dl->AddRectFilled(cellMin, cellMax, col);
			addThinRect(dl, cellMin, cellMax, _state->theme->borderColor);
		}

		// pass 2: draw sprite span bars on top of cells
		for (int f = 0; f < cfg._visibleFrames; f++) {
			int rf = startFrame + f;
			if (rf >= total_frames) break;
			Frame &frame = *score->_scoreCache[rf];
			if (ch >= (int)frame._sprites.size()) continue;
			Sprite &sprite = *frame._sprites[ch];

			if (!sprite._castId.member && !sprite.isQDShape()) continue;
			if (ch >= (int)_state->_continuationData.size()) continue;
			if (rf >= (int)_state->_continuationData[ch].size()) break;

			int spanStart = _state->_continuationData[ch][rf].first;
			int spanEnd = _state->_continuationData[ch][rf].second;

			if (rf != spanStart && f != 0) continue;
			float x1 = startPos.x + MAX<float>(spanStart - startFrame, 0) * cfg._cellWidth;
			float x2 = MIN<float>(startPos.x + (spanEnd - startFrame + 1) * cfg._cellWidth, startPos.x + cfg._tableWidth);

			bool startVisible = spanStart >= startFrame;
			bool endVisible = spanEnd < startFrame + cfg._visibleFrames;

			float cy  = y + cellH * ((_state->_scoreMode == kModeExtended) ? 0.1 : 0.2);
			float pad = 0.0f;

			ImU32 color;
			bool isSelected = (_state->_selectedScoreCast.channel == ch &&
							   _state->_selectedScoreCast.frame >= spanStart &&
							   _state->_selectedScoreCast.frame <= spanEnd);
			bool isHovered  = (_state->_hoveredScoreCast.channel == ch &&
							   _state->_hoveredScoreCast.frame >= spanStart &&
							   _state->_hoveredScoreCast.frame <= spanEnd);

			if (isSelected)
				color = _state->theme->channelSelectedCol;
			else if (isHovered)
				color = _state->theme->channelHoveredCol;
			else {
				int colorIdx = sprite._colorcode & 0x07;
				if (colorIdx > 5) colorIdx = 0;
				color = _state->theme->contColors[colorIdx];
			}

			dl->AddRectFilled(ImVec2(x1, y + pad), ImVec2(x2 - 1.0f, y + cellH - pad), color, 0.0f);
			dl->AddLine(ImVec2(x1 + (startVisible ? 6.0f : 0.0f), cy), ImVec2(x2 - 6.0f, cy), U32(_state->theme->line_color), 1.0f);

			if (startVisible)
				dl->AddCircle(ImVec2(x1 + 4.0f, cy), 3.0f, U32(_state->theme->line_color), 0, 1.5f);
			if (endVisible)
				dl->AddRect(ImVec2(x2 - 7.0f, cy - 3.0f), ImVec2(x2 - 1.0f, cy + 3.0f), U32(_state->theme->line_color), 0.0f, 0, 1.5f);

			float spanWidth = x2 - x1 - 8.0f; // available width inside the span bar
			CastMember *cm = movie->getCastMember(sprite._castId);
			if (spanWidth < 4.0f) continue;

			if (_state->_scoreMode == kModeExtended && startVisible && (sprite._castId.member || sprite.isQDShape())) {
				float lineH = ImGui::GetTextLineHeight();
				float textX = x1 + 2.0f;
				float baseY = y + 15.0f;

				Common::String member = cm ? getDisplayName(cm) : (sprite.isQDShape() ? "Q" : "");
				Common::String behavior;
				if (sprite._scriptId.member) {
					CastMember *sc = movie->getCastMember(sprite._scriptId);
					if (sc) behavior = getDisplayName(sc);
				}
				Common::String ink = inkType2str(sprite._ink);
				Common::String blend = Common::String::format("%d", sprite._blendAmount);
				Common::String location = Common::String::format("%d,%d", sprite._startPoint.x, sprite._startPoint.y);

				// draw each row clipped to span width
				dl->AddText(ImVec2(textX, baseY), _state->theme->gridTextColor, clipText(member, spanWidth).c_str());
				dl->AddText(ImVec2(textX, baseY + lineH), _state->theme->gridTextColor, clipText(behavior, spanWidth).c_str());
				dl->AddText(ImVec2(textX, baseY + lineH*2), _state->theme->gridTextColor, clipText(ink, spanWidth).c_str());
				dl->AddText(ImVec2(textX, baseY + lineH*3), _state->theme->gridTextColor, clipText(blend, spanWidth).c_str());
				dl->AddText(ImVec2(textX, baseY + lineH*4), _state->theme->gridTextColor, clipText(location, spanWidth).c_str());
			}

			if (startVisible && _state->_scoreMode != kModeExtended) {
				Common::String label;
				switch (_state->_scoreMode) {
				case kModeMember:
					if (cm)
						label = getDisplayName(cm);
					else if (sprite.isQDShape())
						label = "Q";
					break;
				case kModeBehavior:
					if (sprite._scriptId.member) {
						CastMember *script = movie->getCastMember(sprite._scriptId);
						if (script) label = getDisplayName(script);
					}
					break;
				case kModeInk:
					label = inkType2str(sprite._ink);
					break;
				case kModeLocation:
					label = Common::String::format("%d,%d", sprite._startPoint.x, sprite._startPoint.y);
					break;
				case kModeBlend:
					label = Common::String::format("%d", sprite._blendAmount);
					break;
				default:
					break;
				}

				if (!label.empty()) {
					float textY = y + (cellH - ImGui::GetTextLineHeight()) / 2.0f;
					dl->AddText(ImVec2(x1 + 4.0f, textY), _state->theme->gridTextColor, clipText(label, spanWidth).c_str());
				}
			}
		}

		// pass 3: invisible buttons for interaction + tooltips
		for (int f = 0; f < cfg._visibleFrames; f++) {
			int rf = startFrame + f;
			if (rf >= total_frames) break;

			// recompute span info for tooltip
			if (ch < (int)_state->_continuationData.size() && rf < (int)_state->_continuationData[ch].size()
					&& ch < (int)score->_scoreCache[rf]->_sprites.size()) {
				Frame &frame = *score->_scoreCache[rf];
				Sprite &sprite = *frame._sprites[ch];
				int spanStart = _state->_continuationData[ch][rf].first;
				int spanEnd   = _state->_continuationData[ch][rf].second;
				float x1 = startPos.x + MAX<float>(spanStart - startFrame, 0) * cfg._cellWidth;
				float x2 = MIN<float>(startPos.x + (spanEnd - startFrame + 1) * cfg._cellWidth, startPos.x + cfg._tableWidth);
				float spanWidth = x2 - x1 - 8.0f;

				float x = startPos.x + f * cfg._cellWidth;
				ImGui::SetCursorScreenPos(ImVec2(x, y));
				ImGui::InvisibleButton(Common::String::format("##cell_%d_%d", ch, f).c_str(), ImVec2(cfg._cellWidth, cellH));

				if (ImGui::IsItemClicked()) {
					_state->_selectedScoreCast.frame = rf;
					_state->_selectedScoreCast.channel = ch;
					_state->_selectedScoreCast.isMainChannel = false;

					// Open cast member details window
					if (sprite._castId.member) {
						CastMember *clickedCM = movie->getCastMember(sprite._castId);
						if (clickedCM) {
							_state->_castDetails._castMemberID = CastMemberID(clickedCM->getID(), clickedCM->getCast()->_castLibID);
							_state->_castDetails._window = _state->_scoreWindow;
							_state->_w.castDetails = true;
						}
					}

					int playheadIdx = score->getCurrentFrameNum() - 1;
					if (playheadIdx >= spanStart && playheadIdx <= spanEnd) {
						_state->_selectedChannel = ch;
						_state->_windowToRedraw = window;
					}
				}

				if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
					score->_playState = kPlayStarted;

					Datum frameDatum(rf + 1);
					Datum movieDatum;
					g_lingo->func_goto(frameDatum, movieDatum, true);

					_state->_prevFrame = score->getCurrentFrameNum();

					Director::DT::setSelectedChannel(ch);
					_state->_windowToRedraw = window;
				}

				if (ImGui::IsItemHovered()) {
					_state->_hoveredScoreCast.frame = rf;
					_state->_hoveredScoreCast.channel = ch;

					if (sprite._castId.member || sprite.isQDShape()) {
						CastMember *cm = movie->getCastMember(sprite._castId);

						if (_state->_scoreMode == kModeExtended) {
							// build multi-line tooltip for extended mode
							Common::String member = cm ? getDisplayName(cm) : (sprite.isQDShape() ? "Q" : "");
							Common::String behavior;
							if (sprite._scriptId.member) {
								CastMember *sc = movie->getCastMember(sprite._scriptId);
								if (sc) behavior = getDisplayName(sc);
							}
							Common::String ink = inkType2str(sprite._ink);
							Common::String blend = Common::String::format("%d", sprite._blendAmount);
							Common::String location = Common::String::format("%d,%d", sprite._startPoint.x, sprite._startPoint.y);

							// check if any row is clipped
							bool anyClipped = ImGui::CalcTextSize(member.c_str()).x > spanWidth ||
											  ImGui::CalcTextSize(behavior.c_str()).x > spanWidth ||
											  ImGui::CalcTextSize(ink.c_str()).x > spanWidth;

							if (anyClipped) {
								setTooltip("Member: %s\nBehavior: %s\nInk: %s\nBlend: %s\nLocation: %s",
									member.c_str(), behavior.c_str(), ink.c_str(), blend.c_str(), location.c_str());
							}
						} else {
							Common::String label;
							switch (_state->_scoreMode) {
							case kModeMember:
								if (cm) label = getDisplayName(cm);
								else if (sprite.isQDShape()) label = "Q";
								break;
							case kModeBehavior:
								if (sprite._scriptId.member) {
									CastMember *sc = movie->getCastMember(sprite._scriptId);
									if (sc) label = getDisplayName(sc);
								}
								break;
							case kModeInk:
								label = inkType2str(sprite._ink);
								break;
							case kModeLocation:
								label = Common::String::format("%d,%d", sprite._startPoint.x, sprite._startPoint.y);
								break;
							case kModeBlend:
								label = Common::String::format("%d", sprite._blendAmount);
								break;
							default:
								break;
							}
							if (!label.empty() && ImGui::CalcTextSize(label.c_str()).x > spanWidth)
								setTooltip("%s", label.c_str());
						}
					}
					_state->_hoveredScoreCast.frame = rf;
					_state->_hoveredScoreCast.channel = ch;
				}
			} else {
				float x = startPos.x + f * cfg._cellWidth;
				ImGui::SetCursorScreenPos(ImVec2(x, y));
				ImGui::InvisibleButton(Common::String::format("##cell_%d_%d", ch, f).c_str(), ImVec2(cfg._cellWidth, cellH));
				if (ImGui::IsItemClicked()) {
					_state->_selectedScoreCast.frame = rf;
					_state->_selectedScoreCast.channel = ch;
					_state->_selectedScoreCast.isMainChannel = false;
				}
				if (ImGui::IsItemHovered()) {
					_state->_hoveredScoreCast.frame = rf;
					_state->_hoveredScoreCast.channel = ch;
				}
			}
		}
	}
	dl->PopClipRect();
}

static void drawSliderX(ImVec2 pos, Score *score) {
	auto &cfg = _state->_scoreCfg;
	ImGui::SetCursorScreenPos(pos);
	ImGui::SetNextItemWidth(cfg._rulerWidth);
	int totalFrames = (int)score->_scoreCache.size();
	int sliderMin = 1;
	int sliderMax = MAX(totalFrames - cfg._visibleFrames + 1, 1);
	ImGui::SliderInt("##frameSlider", &_state->_scoreState.xSliderValue, sliderMin, sliderMax);
	ImGui::SameLine();
	ImGui::Text("%d", totalFrames);
}

static void drawMainChannelGrid(ImDrawList *dl, ImVec2 startPos, Score *score) {
	auto &cfg = _state->_scoreCfg;
	int startFrame = MAX(0, _state->_scoreState.xSliderValue - 1);
	int total_frames = (int)score->_scoreCache.size();

	for (int ch = kChTempo; ch <= kChScript; ch++) {
		float y = startPos.y + ch * cfg._cellHeight;

		// pass 1, backgrounds
		for (int f = 0; f < cfg._visibleFrames; f++) {
			int rf = startFrame + f;
			float x = startPos.x + f * cfg._cellWidth;
			ImVec2 cellMin = ImVec2(x, y);
			ImVec2 cellMax = ImVec2(x + cfg._cellWidth, y + cfg._cellHeight);
			ImU32 col = ((rf + 1) % 5 == 0) ? _state->theme->tableDarkColor : _state->theme->tableLightColor;
			dl->AddRectFilled(cellMin, cellMax, col);
			addThinRect(dl, cellMin, cellMax, _state->theme->borderColor);
		}

		// pass 2, span bars
		int f = 0;
		while (f < cfg._visibleFrames) {
			int rf = startFrame + f;
			if (rf >= total_frames) break;

			// get label for this frame
			Frame &frame = *score->_scoreCache[rf];
			auto &mc = frame._mainChannels;
			Common::String label;
			switch (ch) {
			case kChTempo: if (mc.tempo) label = Common::String::format("%d", mc.tempo); break;
			case kChPalette: if (mc.palette.paletteId.member) label = Common::String::format("%d", mc.palette.paletteId.member); break;
			case kChTransition: if (mc.transType) label = Common::String::format("%d", mc.transType); break;
			case kChSound1: if (mc.sound1.member) label = Common::String::format("%d", mc.sound1.member); break;
			case kChSound2: if (mc.sound2.member) label = Common::String::format("%d", mc.sound2.member); break;
			case kChScript: if (mc.actionId.member) label = Common::String::format("%d", mc.actionId.member); break;
			}

			if (label.empty()) { f++; continue; }

			// find run end (same value)
			int runStart = rf, runEnd = rf;
			for (int nf = rf + 1; nf < total_frames && (nf - startFrame) < cfg._visibleFrames; nf++) {
				Common::String nextLabel;
				Frame &nframe = *score->_scoreCache[nf];
				auto &nmc = nframe._mainChannels;
				switch (ch) {
				case kChTempo: if (nmc.tempo) nextLabel = Common::String::format("%d", nmc.tempo); break;
				case kChPalette: if (nmc.palette.paletteId.member) nextLabel = Common::String::format("%d", nmc.palette.paletteId.member); break;
				case kChTransition: if (nmc.transType) nextLabel = Common::String::format("%d", nmc.transType); break;
				case kChSound1: if (nmc.sound1.member) nextLabel = Common::String::format("%d", nmc.sound1.member); break;
				case kChSound2: if (nmc.sound2.member) nextLabel = Common::String::format("%d", nmc.sound2.member); break;
				case kChScript: if (nmc.actionId.member) nextLabel = Common::String::format("%d", nmc.actionId.member); break;
				}
				if (label == nextLabel) runEnd = nf;
				else break;
			}

			bool startVisible = (runStart >= startFrame);
			bool endVisible = (runEnd < startFrame + cfg._visibleFrames);
			float x1 = startPos.x + MAX<float>(runStart - startFrame, 0) * cfg._cellWidth;
			float x2 = MIN<float>(startPos.x + (runEnd - startFrame + 1) * cfg._cellWidth, startPos.x + cfg._tableWidth);
			float cy = y + cfg._cellHeight * 0.2;
			float pad = 0.0f;

			dl->AddRectFilled(ImVec2(x1, y + pad), ImVec2(x2 - 1.0f, y + cfg._cellHeight - pad), _state->theme->contColors[ch % 6], 0.0f);
			dl->AddLine(ImVec2(x1 + (startVisible ? 6.0f : 0.0f), cy), ImVec2(x2 - 6.0f, cy), U32(_state->theme->line_color), 1.0f);
			if (startVisible)
				dl->AddCircle(ImVec2(x1 + 4.0f, cy), 3.0f,  U32(_state->theme->line_color), 0, 1.5f);
			if (endVisible)
				dl->AddRect(ImVec2(x2 - 7.0f, cy - 3.0f), ImVec2(x2 - 1.0f, cy + 3.0f), U32(_state->theme->line_color), 0.0f, 0, 1.5f);
			f = (runEnd - startFrame) + 1; // skip to after the run
		}

		// pass 3: invisible buttons for interaction
		for (f = 0; f < cfg._visibleFrames; f++) {
			int rf = startFrame + f;
			if (rf >= total_frames) break;
			float x = startPos.x + f * cfg._cellWidth;
			ImGui::SetCursorScreenPos(ImVec2(x, y));
			ImGui::InvisibleButton(
				Common::String::format("##maincell_%d_%d", ch, f).c_str(),
				ImVec2(cfg._cellWidth, cfg._cellHeight)
			);

			if (ImGui::IsItemClicked()) {
				_state->_selectedScoreCast.frame = rf;
				_state->_selectedScoreCast.channel = ch;
				_state->_selectedScoreCast.isMainChannel = true;
				Frame &clickedFrame = *score->_scoreCache[rf];
				auto &mc = clickedFrame._mainChannels;
				switch (ch) {
				case kChTempo:
					break;
				case kChPalette: // open cast window focused on palette member
					if (mc.palette.paletteId.member) {
						_state->_w.cast = true;
					}
					break;
				case kChTransition:
					break;
				case kChSound1: // open cast window
					if (mc.sound1.member)
						_state->_w.cast = true;
					break;
				case kChSound2:
					if (mc.sound2.member)
						_state->_w.cast = true;
					break;
				case kChScript: // open script in script editor
					if (mc.actionId.member) {
						ScriptContext *ctx = getScriptContext(mc.actionId);
						if (ctx) {
							for (auto &handler : ctx->_functionHandlers) {
								ImGuiScript script = toImGuiScript(kScoreScript, mc.actionId, handler._key);
								script.byteOffsets = ctx->_functionByteOffsets[script.handlerId];
								script.moviePath = g_director->getCurrentMovie()->getArchive()->getPathName().toString();
								script.handlerName = formatHandlerName(ctx->_scriptId, mc.actionId.member, handler._key, kScoreScript, false);
								addToOpenHandlers(script);
							}
						} else {
							ImGuiScript script;
							script.id = mc.actionId;
							script.type = kScoreScript;
							script.moviePath = g_director->getCurrentMovie()->getArchive()->getPathName().toString();
							script.handlerName = Common::String::format("Cast %d (source)", mc.actionId.member);
							addToOpenHandlers(script);
						}
					}
					break;
				}
			}

			if (ImGui::IsItemHovered()) {
				Common::String label;
				Frame &frame = *score->_scoreCache[rf];
				auto &mc = frame._mainChannels;
				switch (ch) {
				case kChTempo: if (mc.tempo) label = Common::String::format("%d", mc.tempo); break;
				case kChPalette: if (mc.palette.paletteId.member) label = Common::String::format("%d", mc.palette.paletteId.member); break;
				case kChTransition: if (mc.transType) label = Common::String::format("%d", mc.transType); break;
				case kChSound1: if (mc.sound1.member) label = Common::String::format("%d", mc.sound1.member); break;
				case kChSound2: if (mc.sound2.member) label = Common::String::format("%d", mc.sound2.member); break;
				case kChScript:
					if (mc.actionId.member) {
						label = Common::String::format("%d", mc.actionId.member);
						const Common::String action = getActionLabel(mc.actionId);
						if (!action.empty())
							label += "  " + action;
					}
					break;
				}
				if (!label.empty())
					setTooltip("%s: %s", modes2[(ch) * 2 + 1], label.c_str());
			}
		}
	}
}

static void drawPlayhead(ImDrawList *dl, ImVec2 rulerPos, ImVec2 mainChannelGridPos, ImVec2 gridPos, Score *score) {
	auto &cfg = _state->_scoreCfg;
	int start = _state->_scoreState.xSliderValue;
	uint currentFrameNum = score->getCurrentFrameNum();

	if ((int)currentFrameNum < start || (int)currentFrameNum >= start + cfg._visibleFrames)
		return;

	float px = rulerPos.x + (currentFrameNum - start) * cfg._cellWidth;
	float top = mainChannelGridPos.y; // top of main channel grid
	float bottom = gridPos.y + cfg._tableHeight; // bottom of sprite grid

	dl->AddLine(ImVec2(px, top), ImVec2(px, bottom), _state->theme->playhead_color, 2.0f);

	// triangle marker in the ruler
	dl->AddTriangleFilled(ImVec2(px - 5.0f, rulerPos.y), ImVec2(px + 5.0f, rulerPos.y), ImVec2(px, rulerPos.y + 8.0f), _state->theme->playhead_color);
}

static void handleScrolling(Score *score, int numChannels) {
	if (ImGui::IsWindowHovered()) {
		static float accumX = 0.0f;
		static float accumY = 0.0f;

		auto &cfg = _state->_scoreCfg;
		int visibleChannels = (_state->_scoreMode == kModeExtended) ? (int)(cfg._tableHeight / cfg._cellHeightExtended) : cfg._visibleChannels;
		int maxScroll = MAX(1, numChannels - visibleChannels);
		int totalFrames = (int)score->_scoreCache.size();
		int sliderMax = MAX(totalFrames - cfg._visibleFrames + 1, 1);

		float scrollY = ImGui::GetIO().MouseWheel;
		float scrollX = ImGui::GetIO().MouseWheelH;

		if (scrollY != 0.0f) {
			accumY -= scrollY;
			int steps = (int)accumY;
			if (steps != 0) {
				_state->_scoreState.channelScrollOffset += steps;
				_state->_scoreState.channelScrollOffset = CLIP(_state->_scoreState.channelScrollOffset, 1, maxScroll);
				accumY -= steps;
			}
		} else {
			accumY = 0.0f;
		}

		if (scrollX != 0.0f) {
			accumX -= scrollX;
			int steps = (int)accumX;
			if (steps != 0) {
				_state->_scoreState.xSliderValue += steps;
				_state->_scoreState.xSliderValue = CLIP(_state->_scoreState.xSliderValue, 1, sliderMax);
				accumX -= steps;
			}
		} else {
			accumX = 0.0f;
		}
	}
}

static void drawLabelBar(ImDrawList *dl, ImVec2 pos, Score *score) {
	auto &cfg = _state->_scoreCfg;
	int startFrame = MAX(0, _state->_scoreState.xSliderValue - 1);

	// draw background rectangle
	ImVec2 finalPos = ImVec2(pos.x + cfg._tableWidth, pos.y + cfg._labelBarHeight);
	dl->AddRectFilled(pos, finalPos, _state->theme->tableDarkColor);
	dl->AddRect(pos, finalPos, _state->theme->tableLightColor);

	for (int f = 0; f < cfg._visibleFrames; f++) {
		int rf = startFrame + f;
		// labels are stored with 1-based frame numbers, rf is 0-based
		Common::String labelName = score->getFrameLabel((uint)rf + 1);
		float x = cfg._cellWidth * (f + 0.5f) + pos.x;
		float y = pos.y;

		// Draw label triangle and add tooltip
		if (!labelName.empty()) {
			float textY = y + (cfg._labelBarHeight - ImGui::GetTextLineHeight()) / 2.0f;

			float iconW = ImGui::CalcTextSize(ICON_MS_BEENHERE).x;
			float textW = ImGui::CalcTextSize(labelName.c_str()).x;
			float totalW = iconW + 2.0f + textW;

			// draw background rect sized to icon + text
			ImVec2 rectMin = ImVec2(x, y);
			ImVec2 rectMax = ImVec2(MIN(x + totalW + 4.0f, finalPos.x), y + cfg._labelBarHeight);
			dl->AddRectFilled(rectMin, rectMax, _state->theme->tableDarkColor);

			// draw icon
			dl->AddText(ImVec2(x + 2.0f, textY), _state->theme->sidebarTextColor, ICON_MS_BEENHERE);

			// draw text if it fits
			float textX = x + 2.0f + iconW + 2.0f;
			if (textX + textW < finalPos.x)
				dl->AddText(ImVec2(textX, textY), _state->theme->sidebarTextColor, labelName.c_str());

			ImGui::SetCursorScreenPos(ImVec2(x, y));
			ImGui::InvisibleButton(Common::String::format("##labelcell_%d", f).c_str(), ImVec2(cfg._cellWidth, cfg._labelBarHeight));
			if (ImGui::IsItemHovered())
				setTooltip("%s", labelName.c_str());

		}
	}
}

static void drawCenterButton(ImVec2 pos, Score *score) {
	ImGui::SetCursorScreenPos(pos);
	int totalFrames = (int)score->_scoreCache.size();
	if (ImGui::Button(ICON_MS_ALIGN_JUSTIFY_CENTER)) {
		auto &cfg = _state->_scoreCfg;
		uint currentFrame = score->getCurrentFrameNum();
		int newStart = (int)currentFrame - cfg._visibleFrames / 2;
		int sliderMax = MAX(totalFrames - cfg._visibleFrames + 1, 1);
		_state->_scoreState.xSliderValue = CLIP(newStart, 1, sliderMax);
	}
	ImGui::SetItemTooltip("Center view to playhead");
}

void showScore() {
	if (!_state->_w.score)
		return;

	ImVec2 pos(40, 40);
	ImGui::SetNextWindowPos(pos, ImGuiCond_FirstUseEver);
	float sizeX = 900;
	float sizeY = 750;
	ImVec2 windowSize = ImVec2(pos.x + sizeX, pos.y + sizeY);
	ImGui::SetNextWindowSize(windowSize, ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Score", &_state->_w.score, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse)) {
		Window *selectedWindow = windowListCombo(&_state->_scoreWindow);

		if (!selectedWindow->getCurrentMovie()) {
			ImGui::Text("No movie loaded");
			ImGui::End();
			return;
		}

		buildContinuationData(selectedWindow);
		Movie *movie = selectedWindow->getCurrentMovie();
		Score *score = movie->getScore();
		uint numFrames = score->_scoreCache.size();

		if (!numFrames) {
			ImGui::Text("No frames");
			ImGui::End();
			return;
		}

		if (_state->_selectedScoreCast.frame >= (int)numFrames)
			_state->_selectedScoreCast.frame = 0;

		if (!numFrames || _state->_selectedScoreCast.channel >= (int)score->_scoreCache[0]->_sprites.size())
			_state->_selectedScoreCast.channel = 0;

		drawSpriteInspector(score, movie, numFrames);
		int numChannels = MIN<int>(score->_scoreCache[0]->_sprites.size(), score->_maxChannelsUsed + 10);
		handleScrolling(score, numChannels);

		ImDrawList *dl	= ImGui::GetWindowDrawList();
		ImVec2 origin = ImGui::GetCursorScreenPos();
		ScoreLayout layout = computeLayout(origin, _state->_scoreCfg);

		drawLabelBar(dl, layout.labelBarPos, score);
		drawSidebar1(dl, layout.sidebar1Pos, score);
		drawMainChannelGrid(dl, layout.mainChannelGridPos, score);
		drawModeSelector(layout.modeSelectorPos);
		drawRuler(dl, layout.rulerPos);
		drawSidebar2(dl, layout.sidebar2Pos, score, selectedWindow);
		drawSpriteGrid(dl, layout.gridPos, score, selectedWindow);
		drawPlayhead(dl, layout.rulerPos, layout.mainChannelGridPos, layout.gridPos, score);
		drawSliderX(layout.sliderPos, score);
		drawSliderY(layout.sliderYPos, numChannels);
		drawCenterButton(layout.centerButtonPos, score);

	}
	ImGui::End();
}

void showChannels() {
	if (!_state->_w.channels)
		return;

	ImVec2 pos(40, 40);
	ImGui::SetNextWindowPos(pos, ImGuiCond_FirstUseEver);

	ImVec2 windowSize = ImGui::GetMainViewport()->Size - pos - pos;
	ImGui::SetNextWindowSize(windowSize, ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Channels", &_state->_w.channels)) {
		Window *selectedWindow = windowListCombo(&_state->_channelsWindow);

		if (!selectedWindow->getCurrentMovie()) {
			ImGui::Text("No movie loaded");
			ImGui::End();
			return;
		}
		Score *score = selectedWindow->getCurrentMovie()->getScore();
		if (!score->_currentFrame) {
			ImGui::Text("No frame data");
			ImGui::End();
			return;
		}
		const Frame &frame = *score->_currentFrame;

		CastMemberID defaultPalette = selectedWindow->getCurrentMovie()->_defaultPalette;
		ImGui::Text("TMPO:   tempo: %d, skipFrameFlag: %d, blend: %d, currentFPS: %d",
			frame._mainChannels.tempo, frame._mainChannels.skipFrameFlag, frame._mainChannels.blend, score->_currentFrameRate);
		if (!frame._mainChannels.palette.paletteId.isNull()) {
			ImGui::Text("PAL:	paletteId: %s, firstColor: %d, lastColor: %d, flags: %d, cycleCount: %d, speed: %d, frameCount: %d, fade: %d, delay: %d, style: %d, currentId: %s, defaultId: %s",
				frame._mainChannels.palette.paletteId.asString().c_str(), frame._mainChannels.palette.firstColor, frame._mainChannels.palette.lastColor, frame._mainChannels.palette.flags,
				frame._mainChannels.palette.cycleCount, frame._mainChannels.palette.speed, frame._mainChannels.palette.frameCount,
				frame._mainChannels.palette.fade, frame._mainChannels.palette.delay, frame._mainChannels.palette.style, g_director->_lastPalette.asString().c_str(), defaultPalette.asString().c_str());
		} else {
			ImGui::Text("PAL:	paletteId: 000, currentId: %s, defaultId: %s\n", g_director->_lastPalette.asString().c_str(), defaultPalette.asString().c_str());
		}
		ImGui::Text("TRAN:   transType: %d, transDuration: %d, transChunkSize: %d",
			frame._mainChannels.transType, frame._mainChannels.transDuration, frame._mainChannels.transChunkSize);
		ImGui::Text("SND: 1  sound1: %d, soundType1: %d", frame._mainChannels.sound1.member, frame._mainChannels.soundType1);
		ImGui::Text("SND: 2  sound2: %d, soundType2: %d", frame._mainChannels.sound2.member, frame._mainChannels.soundType2);
		ImGui::Text("LSCR:   actionId: %s", frame._mainChannels.actionId.asString().c_str());

		int columns = 22;

		if (score->_version >= kFileVer600) {
			columns += 1; // sprite name
		}

		if (ImGui::BeginTable("Channels", columns, ImGuiTableFlags_Borders | ImGuiTableFlags_ScrollX | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg)) {
			ImGuiTableFlags flags = ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_AngledHeader;
			ImGui::TableSetupColumn("##toggle", flags);
			ImGui::TableSetupColumn("CH", flags);
			ImGui::TableSetupColumn("castId", flags);
			ImGui::TableSetupColumn("vis", flags);
			ImGui::TableSetupColumn("inkData", flags);
			ImGui::TableSetupColumn("ink", flags);
			ImGui::TableSetupColumn("trails", flags);
			ImGui::TableSetupColumn("stretch", flags);
			ImGui::TableSetupColumn("line", flags);
			ImGui::TableSetupColumn("dims", flags);
			ImGui::TableSetupColumn("type", flags);
			ImGui::TableSetupColumn("fg", flags);
			ImGui::TableSetupColumn("bg", flags);
			if (score->_version >= kFileVer600) {
				ImGui::TableSetupColumn("behaviors", flags);
			} else {
				ImGui::TableSetupColumn("script", flags);
			}
			if (score->_version >= kFileVer600)
				ImGui::TableSetupColumn("name", flags);
			ImGui::TableSetupColumn("colorcode", flags);
			ImGui::TableSetupColumn("blendAmount", flags);
			ImGui::TableSetupColumn("unk3", flags);
			ImGui::TableSetupColumn("constraint", flags);
			ImGui::TableSetupColumn("puppet", flags);
			ImGui::TableSetupColumn("moveable", flags);
			ImGui::TableSetupColumn("movieRate", flags);
			ImGui::TableSetupColumn("movieTime", flags);

			ImGui::TableAngledHeadersRow();

			for (int i = 0; i < MIN<int>(frame._numChannels, score->_maxChannelsUsed + 10); i++) {
				Channel &channel = *score->_channels[i + 1];
				Sprite &sprite = *channel._sprite;

				ImGui::TableNextRow();

				if (_state->_selectedChannel == i + 1 && _state->_scrollToChannel) {
					ImGui::SetScrollHereY(0.5f);
					_state->_scrollToChannel = false;
				}

				bool isEngineVis = channel._visible;
				bool isHiddenFromStage = channel._hideFromStage;

				{ // Playback toggle
					ImGui::TableNextColumn();

					ImGui::PushID(i + 20000);
					ImDrawList *dl = ImGui::GetWindowDrawList();
					const ImVec2 pos1 = ImGui::GetCursorScreenPos();
					const ImVec2 mid(pos1.x + 7, pos1.y + 7);

					ImGui::InvisibleButton("Line", ImVec2(16, ImGui::GetFontSize()));
					ImGui::SetItemTooltip("Playback toggle");

					if (ImGui::IsItemClicked(0)) {
						channel._hideFromStage = !isHiddenFromStage;
						_state->_windowToRedraw = selectedWindow;
					}

					if (isHiddenFromStage) {
						float offset = 6.0f;
						ImVec2 boxMin(mid.x - offset, mid.y - offset);
						ImVec2 boxMax(mid.x + offset, mid.y + offset);
						dl->AddRectFilled(boxMin, boxMax, _state->theme->channel_hide_bg);
					}

					if (isEngineVis)
						dl->AddCircleFilled(mid, 4.0f, _state->theme->channel_toggle);
					else
						dl->AddCircle(mid, 4.0f, _state->theme->channel_toggle);

					ImGui::PopID();
				}

				// Channel number
				ImGui::TableNextColumn();

				bool isSelected = (_state->_selectedChannel == i + 1);
				int numLines = (score->_version >= kFileVer600) ? MAX<int>(1, sprite._behaviors.size()) : 1;
				float rowHeight = (ImGui::GetTextLineHeightWithSpacing() * numLines) + (ImGui::GetStyle().CellPadding.y * 2);
				if (ImGui::Selectable(Common::String::format("%-3d", i + 1).c_str(), isSelected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap, ImVec2(0, rowHeight))) {
					if (isSelected) {
						_state->_selectedChannel = -1;
					 } else {
						_state->_selectedChannel = i + 1;
					 }

					_state->_windowToRedraw = selectedWindow;
				}

				// Cast ID
				ImGui::TableNextColumn();

				if (sprite._castId.member || sprite.isQDShape()) {
					Common::String chNum = Common::String::format("%d", i);
					Common::String colN;

					Common::Point position = channel.getPosition();
					ImGui::Text("%s", sprite._castId.asString().c_str());

					// visibility
					ImGui::TableNextColumn();
					colN = "##vis" + chNum;
					if (ImGui::Checkbox(colN.c_str(), &channel._visible)) {
						_state->_windowToRedraw = selectedWindow;
					}

					// inkData
					ImGui::TableNextColumn();
					ImGui::Text("0x%02x", sprite._inkData);

					// ink
					ImGui::TableNextColumn();
					ImGui::Text("%d (%s)", sprite._ink, inkType2str(sprite._ink));

					// trails
					ImGui::TableNextColumn();
					colN = "##trails" + chNum;
					ImGui::Checkbox(colN.c_str(), &sprite._trails);

					// stretch
					ImGui::TableNextColumn();
					colN = "##stretch" + chNum;
					ImGui::Checkbox(colN.c_str(), &sprite._stretch);

					// line
					ImGui::TableNextColumn();
					ImGui::Text("%d", sprite._thickness);

					// dims
					ImGui::TableNextColumn();
					ImGui::Text("%dx%d@%d,%d", channel.getWidth(), channel.getHeight(), position.x, position.y);

					// type
					ImGui::TableNextColumn();
					if (sprite._spriteType == kCastMemberSprite && sprite._cast)
						ImGui::Text("%d (%s)", sprite._spriteType, castType2str(sprite._cast->_type));
					else
						ImGui::Text("%d (%s)", sprite._spriteType, spriteType2str(sprite._spriteType));

					// fq
					ImGui::TableNextColumn();
					ImGui::PushID(i + 1);
					ImGui::Text("%3d", sprite._foreColor); ImGui::SameLine();
					ImGui::ColorButton("foreColor", convertColor(sprite._foreColor));
					ImGui::PopID();

					// bq
					ImGui::TableNextColumn();
					ImGui::PushID(i + 1);
					ImGui::Text("%3d", sprite._backColor); ImGui::SameLine();
					ImGui::ColorButton("backColor", convertColor(sprite._backColor));
					ImGui::PopID();

					// script
					ImGui::TableNextColumn();

					if (score->_version >= kFileVer600) {
						if (sprite._behaviors.size() > 0) {
							for (uint j = 0; j < sprite._behaviors.size(); j++) {
								displayScriptRef(sprite._behaviors[j].memberID);
								ImGui::SameLine();
								if (sprite._behaviors[j].initializerIndex) {
									ImGui::Text("(%s)", sprite._behaviors[j].initializerParams.c_str());
								} else {
									ImGui::Text("(\"\")");
								}
							}
						} else {
							ImGui::PushID(i + 1);
							ImGui::TextUnformatted("  ");
							ImGui::PopID();
						}
					} else {
						// Check early for non integer script ids
						if (sprite._scriptId.member) {
							displayScriptRef(sprite._scriptId);
						} else {
							ImGui::PushID(i + 1);
							ImGui::TextUnformatted("  ");
							ImGui::PopID();
						}
					}

					if (score->_version >= kFileVer600) {
						ImGui::TableNextColumn();
						if (sprite._spriteListIdx) {
							Common::MemoryReadStreamEndian *stream = score->getSpriteDetailsStream(sprite._spriteListIdx + 2);
							Common::String name;
							if (stream) {
								name = stream->readPascalString();
								delete stream;
							}
							ImGui::Text("%s", name.c_str());
						} else {
							ImGui::Text(" ");
						}
					}

					// colorcode
					ImGui::TableNextColumn();
					ImGui::Text("0x%x", sprite._colorcode);

					// blend amount
					ImGui::TableNextColumn();
					ImGui::Text("0x%x", sprite._blendAmount);

					// unk3
					ImGui::TableNextColumn();
					ImGui::Text("0x%x", sprite._unk3);

					// constraint
					ImGui::TableNextColumn();
					ImGui::Text("%d", channel._constraint);

					// puppet
					ImGui::TableNextColumn();
					colN = "##puppet" + chNum;
					ImGui::Checkbox(colN.c_str(), &sprite._puppet);

					// moveable
					ImGui::TableNextColumn();
					colN = "##moveable" + chNum;
					ImGui::Checkbox(colN.c_str(), &sprite._moveable);

					// movieRate
					ImGui::TableNextColumn();
					if (channel._movieRate)
						ImGui::Text("%f", channel._movieRate);
					else
						ImGui::Text("0");

					// movieTime
					ImGui::TableNextColumn();
					if (channel._movieRate)
						ImGui::Text("%d (%f)", channel._movieTime, (float)(channel._movieTime/60.0f));
					else
						ImGui::Text("0");
				} else {
					// invalid castID
					ImGui::Text("000");
				}
			}
			ImGui::EndTable();
		}
	}
	ImGui::End();
}

} // namespace DT
} // namespace Director
