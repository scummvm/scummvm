/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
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

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// A UI element that displays some text.
//
#ifndef GK3_ENGINE_UI_UILABEL_H
#define GK3_ENGINE_UI_UILABEL_H

#include "gk3/Engine/UI/UIWidget.h"

#include "common/str.h"

#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/Engine/Rendering/Material.h"
#include "gk3/Engine/UI/TextLayout.h"
#include "math/vector2d.h"

namespace GK3 {

class Font;
class Mesh;

class UILabel : public UIWidget {
	TYPEINFO_SUB(UILabel, UIWidget);

public:
	UILabel(Actor *owner);
	~UILabel();

	void Render() override;

	void SetFont(Font *font);
	Font *GetFont() const { return mFont; }

	void SetColor(const Color32 &color);
	Color32 GetColor() const { return mColor; }

	void SetHorizonalAlignment(HorizontalAlignment ha) { mHorizontalAlignment = ha; }
	void SetVerticalAlignment(VerticalAlignment va) { mVerticalAlignment = va; }

	void SetHorizontalOverflow(HorizontalOverflow ho) { mHorizontalOverflow = ho; }
	void SetVerticalOverflow(VerticalOverflow vo) { mVerticalOverflow = vo; }

	void SetText(const Common::String &text);
	const Common::String &GetText() const { return mText; }

	void SetMasked(bool masked) { mMask = masked; }

	int GetLineCount();
	float GetTextWidth();
	float GetTextHeight();
	void FitRectTransformToText();

	Math::Vector2d GetCharPos(int index) const;
	Math::Vector2d GetNextCharPos() const { return mTextLayout.GetNextCharPos(); }

	void SetDirty() override { mNeedMeshRegen = true; }

protected:
	virtual void PopulateTextLayout(TextLayout &textLayout);

	void GenerateMesh();

private:
	// The font used to display the label.
	Font *mFont = nullptr;

	// Desired text alignment within the transform's rect.
	HorizontalAlignment mHorizontalAlignment = HorizontalAlignment::Left;
	VerticalAlignment mVerticalAlignment = VerticalAlignment::Bottom;

	// Desired word wrap and overflow settings.
	HorizontalOverflow mHorizontalOverflow = HorizontalOverflow::Overflow;
	VerticalOverflow mVerticalOverflow = VerticalOverflow::Overflow;

	// If true, the text mesh will be clamped based on the size of the label's rect.
	// Anything outside that rect will simply be cut off.
	bool mMask = false;

	// The text to be displayed by the label.
	Common::String mText;

	// Helper for laying out text within the available space with desired alignment/overflow.
	TextLayout mTextLayout;

	// Text color.
	Color32 mColor = Color32::White;

	// Material used for rendering.
	Material mMaterial;

	// Mesh used for rendering.
	// This is generated from the desired text before rendering.
	Mesh *mMesh = nullptr;
	bool mNeedMeshRegen = true;
};

} // namespace GK3

#endif
