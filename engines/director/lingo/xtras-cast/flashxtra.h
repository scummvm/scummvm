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

#ifndef DIRECTOR_LINGO_XTRAS_CAST_FLASHXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_FLASHXTRA_H

#include "director/flash/player.h"
#include "director/lingo/xtras-cast/assetxtra.h"

namespace Director {

namespace AssetXtra {

AssetXtraCastMember *createFlash(Cast *cast, uint16 castId, XtraCastMember &source, const AssetInfo *asset);

void m_flashCallFrame(int nargs);
void m_flashClearError(int nargs);
void m_flashClearLayer(int nargs);
void m_flashCreateVariable(int nargs);
void m_flashEndTellTarget(int nargs);
void m_flashFindLabel(int nargs);
void m_flashFlashToStage(int nargs);
void m_flashFrameReady(int nargs);
void m_flashFullPause(int nargs);
void m_flashGetError(int nargs);
void m_flashGetFlashProperty(int nargs);
void m_flashGetFrameLabel(int nargs);
void m_flashGetVariable(int nargs);
void m_flashGoToFrame(int nargs);
void m_flashHitTest(int nargs);
void m_flashHold(int nargs);
void m_flashLoadLayer(int nargs);
void m_flashNewObject(int nargs);
void m_flashPlay(int nargs);
void m_flashPrint(int nargs);
void m_flashPrintAsBitmap(int nargs);
void m_flashRewind(int nargs);
void m_flashSetCallback(int nargs);
void m_flashSetFlashProperty(int nargs);
void m_flashSettingsPanel(int nargs);
void m_flashSetVariable(int nargs);
void m_flashShowProps(int nargs);
void m_flashStageToFlash(int nargs);
void m_flashStop(int nargs);
void m_flashStream(int nargs);
void m_flashTellTarget(int nargs);

struct FlashSpriteState : public AssetSpriteState {
	Common::SharedPtr<Flash::Movie> movie;	// Which the player shows
	Flash::Player player;
	bool isPaused = false;	// With all its sprites
	bool isWaiting = false;	// It was paused at the start
	bool isButtonHeld = false;
	bool wasButton = false, wasLeft = false;	// At the last click: a button was there, or it was released outside of it
	Common::Point mousePos;	// Where the movie saw the mouse last
	bool isRewound = false;
	uint rewindStep = 0;
	uint32 nextTime = 0;
	uint step = 0;
	Common::SharedPtr<Flash::Clip> target;	// Of tellTarget, or null
	bool hasAutoTab = true;
	int propDirectAccess = 0;
};

} // End of namespace AssetXtra

// shortcut: nobody can type into texts, and Lingo cannot use the objects of a movie
class FlashCastMember : public AssetXtraCastMember {
public:
	FlashCastMember(Cast *cast, uint16 castId, XtraCastMember &source, const AssetXtra::AssetInfo *asset) : AssetXtraCastMember(cast, castId, source, asset) {}
	FlashCastMember(Cast *cast, uint16 castId, FlashCastMember &source) : AssetXtraCastMember(cast, castId, source), _movie(source._movie), _error(source._error) { _loaded = source._loaded; }

	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new FlashCastMember(cast, castId, *this)); }

	void load() override;
	void runEvents() override;
	bool isModified() override;
	bool isDirectToStage() override { return _props["directToStage"].asInt() != 0; }
	bool canBeTurned() override { return true; }
	bool handleMouse(Channel *channel, const Common::Point &pos, bool isDown) override;
	void trackKey(Channel *channel, const Common::KeyState &key, bool isDown) override;
	bool getMouseTest(Channel *channel, const Common::Point &pos, bool &isInside) override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	void setField(int field, const Datum &value) override;
	bool hasSpriteProp(const Common::String &propName) override;
	Datum getSpriteProp(int spriteId, const Common::String &propName) override;
	void setSpriteProp(int spriteId, const Common::String &propName, const Datum &value) override;
	Graphics::MacWidget *createWidget(Common::Rect &bbox, Channel *channel, SpriteType spriteType) override;

	// Goes on to the frame of this moment
	AssetXtra::FlashSpriteState &update(Channel *channel);
	void play(Channel *channel);
	void stop(Channel *channel, bool isSilent);
	void rewind(Channel *channel);
	void goToFrame(Channel *channel, int frame);
	void callFrame(Channel *channel, int frame);
	int findLabel(Channel *channel, const Common::String &label);	// Or -1
	Common::String getVariable(Channel *channel, const Common::String &path);
	void setVariable(Channel *channel, const Common::String &path, const Common::String &value);
	Datum getFlashProperty(Channel *channel, const Common::String &path, int property);	// Numbered as in Flash::clipProperties
	void setFlashProperty(Channel *channel, const Common::String &path, int property, const Datum &value);
	Datum convertPoint(Channel *channel, const Datum &point, bool isToStage);
	enum Hit { kHitNothing, kHitPicture, kHitButton };
	Hit hitTest(Channel *channel, const Common::Point &pos);
	const Flash::Movie &getMovie() { load(); return *_movie; }

	Common::String _error;	// The symbol for getError()

protected:
	void fitToContent() override;
	Graphics::Surface *getImage() override;
	AssetXtra::AssetSpriteState *createState() override;

private:
	Common::SharedPtr<Flash::Clip> findButton(AssetXtra::FlashSpriteState &state, Channel *channel, const Common::Point &pos, bool *isOnPicture = nullptr);
	void pressButton(AssetXtra::FlashSpriteState &state, Channel *channel, const Common::Point &pos, bool isDown);
	void trackMovie(AssetXtra::FlashSpriteState &state, Channel *channel, const Common::Point &pos, bool isDown);
	void openLinks(AssetXtra::FlashSpriteState &state, Channel *channel);
	void moveMouse(AssetXtra::FlashSpriteState &state, Channel *channel);
	Graphics::Surface *render(Flash::Player &player, const AssetXtra::ShapeView &view);

	Common::SharedPtr<Flash::Movie> _movie{new Flash::Movie()};
	uint _step = 0;		// Counts the steps of the playhead
};

} // End of namespace Director

#endif
