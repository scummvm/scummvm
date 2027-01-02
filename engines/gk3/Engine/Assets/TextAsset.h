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

// Sometimes, systems just need to load and read text files.
// This is just a simple wrapper around that text data.
//
#ifndef GK3_ENGINE_ASSETS_TEXTASSET_H
#define GK3_ENGINE_ASSETS_TEXTASSET_H

#include "common/scummsys.h"

#include "gk3/Engine/Assets/Asset.h"

namespace GK3 {

class TextAsset : public Asset {
	TYPEINFO_SUB(TextAsset, Asset);

public:
	TextAsset(const Common::String &name, AssetScope scope) : Asset(name, scope) {}
	~TextAsset() override;

	void Load(AssetData &data);

	uint8_t *GetText() const { return mText; }
	uint32_t GetTextLength() const { return mTextLength; }

private:
	// The text and text length. Owned by this object, deleted on destruct.
	uint8_t *mText = nullptr;
	uint32_t mTextLength = 0;
};

} // namespace GK3

#endif
