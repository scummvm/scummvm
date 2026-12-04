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

// UI for the analyze subscreen of Sidney.
//
#ifndef GK3_GK3_UI_SIDNEY_ANALYZE_SIDNEYANALYZE_H
#define GK3_GK3_UI_SIDNEY_ANALYZE_SIDNEYANALYZE_H

#include "gk3/Engine/Rendering/Color32.h"
#include "gk3/GK3/UI/Sidney/Analyze/MapState.h"
#include "gk3/GK3/UI/Sidney/Components/SidneyMenuBar.h"
#include "gk3/Engine/UI/TextLayout.h" // HorizontalAlignment
#include "Vector2.h"

namespace GK3 {

class Actor;
class PersistState;
class Sidney;
class SidneyAnagramParser;
class SidneyButton;
class SidneyFakeInputPopup;
class SidneyFiles;
struct SidneyFile;
class SidneyPopup;
class SidneyTranslate;
class UIButton;
class UIImage;
class UILabel;
class UIScrollRect;
class UIVideoImage;

class SidneyAnalyze
{
public:
    void Init(Sidney* sidney, SidneyFiles* sidneyFiles, SidneyTranslate* sidneyTranslate);

    void Show(int openFileId = -1);
    void Hide();

    void OnUpdate(float deltaTime);

    void OnPersist(PersistState& ps);

private:
    // References to Sidney modules.
    Sidney* mSidney = nullptr;
    SidneyFiles* mSidneyFiles = nullptr;
    SidneyTranslate* mSidneyTranslate = nullptr;

    // Root of this subscreen.
    Actor* mRoot = nullptr;

    // The analyze screen menu bar.
    SidneyMenuBar mMenuBar;
    const size_t kFileDropdownIdx = 0;
    const size_t kTextDropdownIdx = 1;
    const size_t kGraphicDropdownIdx = 2;
    const size_t kMapDropdownIdx = 3;

    const size_t kTextDropdown_ExtractAnomaliesIdx = 0;
    const size_t kTextDropdown_TranslateIdx = 1;
    const size_t kTextDropdown_AnagramParserIdx = 2;
    const size_t kTextDropdown_AnalyzeTextIdx = 3;

    const size_t kGraphicDropdown_ViewGeometryIdx = 0;
    const size_t kGraphicDropdown_RotateShapeIdx = 1;
    const size_t kGraphicDropdown_ZoomClarifyIdx = 2;
    const size_t kGraphicDropdown_UseShapeIdx = 3;
    const size_t kGraphicDropdown_EraseShapeIdx = 4;

    // A file that has been selected for analysis.
    int mAnalyzeFileId = -1;

    // A button to press to perform analysis.
    SidneyButton* mAnalyzeButton = nullptr;

    // The current state of the Analyze screen.
    // The Analyze screen contains several "sub-screens" for analyzing different types of data.
    enum class State
    {
        Empty,
        PreAnalyze,
        Map,
        Image,
        Text,
        Audio
    };
    State mState = State::Empty;

    // Pre-analyze UI - displays the file name/image before you press the analyze button.
    Actor* mPreAnalyzeWindow = nullptr;
    UILabel* mPreAnalyzeTitleLabel = nullptr;
    UIImage* mPreAnalyzeItemImage = nullptr;

    // Message UI - shows a message in response to trying to analyze stuff.
    SidneyPopup* mAnalyzePopup = nullptr;

    // There are times when we need to show two popups at once. Sigh.
    SidneyPopup* mSecondaryAnalyzePopup = nullptr;

    // There's at least one time when a character enters input into a popup.
    SidneyFakeInputPopup* mSetTextPopup = nullptr;

    void OpenFile(int fileId);

    void SetState(State state);
    void SetStateFromFile();

    void OnAnalyzeButtonPressed();

    void ShowPreAnalyzeUI();
    void ShowAnalyzeMessage(const std::string& message, const Vector2& position = Vector2(), HorizontalAlignment textAlignment = HorizontalAlignment::Left, bool noButtons = false);

    // ANALYZE IMAGE
    Actor* mAnalyzeImageWindow = nullptr;
    UIImage* mAnalyzeImage = nullptr;
    UIVideoImage* mAnalyzeVideoImages[3] = { 0 };

    void AnalyzeImage_Init();
    void AnalyzeImage_EnterState();
    void AnalyzeImage_OnAnalyzeButtonPressed();

    void AnalyzeImage_OnExtractAnomoliesPressed();
    void AnalyzeImage_OnAnalyzeTextPressed();

    void AnalyzeImage_OnViewGeometryButtonPressed();
    void AnalyzeImage_OnRotateShapeButtonPressed();
    void AnalyzeImage_OnZoomClarifyButtonPressed();

    void AnalyzeImage_ResetVideoImage(UIVideoImage* image);
    void AnalyzeImage_PlayVideo(const std::string& videoName, UIVideoImage* image, const std::string& finalTextureName, Color32 finalTextureTransparentColor, const std::function<void()>& finishCallback);

    // ANALYZE TEXT
    Actor* mAnalyzeTextWindow = nullptr;
    UILabel* mAnalyzeTextFileNameLabel = nullptr;
    UILabel* mAnalyzeTextLabel = nullptr;

    // The anagram parser.
    SidneyAnagramParser* mAnagramParser = nullptr;

    void AnalyzeText_Init();
    void AnalyzeText_EnterState();
    void AnalyzeText_ExitState();

    void AnalyzeText_OnAnalyzeButtonPressed();
    void AnalyzeText_OnTranslateButtonPressed();
    void AnalyzeText_OnAnagramParserPressed();

    // ANALYZE MAP
    Actor* mAnalyzeMapWindow = nullptr;

    // A status label that confirms certain map actions (e.g. placing points).
    UILabel* mMapStatusLabel = nullptr;
    float mMapStatusLabelTimer = 0.0f;

    // The map screen is quite complex, so this helper class helps manage its state.
    MapState mMap;

    void AnalyzeMap_Init();
    void AnalyzeMap_EnterState();

    void AnalyzeMap_Update(float deltaTime);
    void AnalyzeMap_UpdateZoomedOutMap(float deltaTime);
    void AnalyzeMap_UpdateZoomedInMap(float deltaTime);

    void AnalyzeMap_OnAnalyzeButtonPressed();
    void AnalyzeMap_OnUseShapePressed();
    void AnalyzeMap_OnEraseShapePressed();
    void AnalyzeMap_OnEnterPointsPressed();
    void AnalyzeMap_OnClearPointsPressed();
    void AnalyzeMap_OnDrawGridPressed();
    void AnalyzeMap_OnEraseGridPressed();

    void AnalyzeMap_SetStatusText(const std::string& text, float duration = 5.0f);
    void AnalyzeMap_SetPointStatusText(const std::string& baseMessage, const Vector2& zoomedInMapPos);

    void AnalyzeMap_CheckAquariusCompletion();                          // Sunrise Line from Rennes le Chateau to Chateau de Blanchfort
    void AnalyzeMap_CheckPiscesCompletion();                            // Place Circle
    void AnalyzeMap_CheckAriesCompletion();                             // Place Square around Circle
    void AnalyzeMap_CheckTaurusMeridianLine();                          // Line from Meridian to Chateau de Serres
    void AnalyzeMap_CheckTaurusCompletion();                            // Rotate Square to align with Meridian Line
    void AnalyzeMap_CheckGeminiAndCancerCompletion(float gridSize);     // Fill Square with 8x8 grid
    bool AnalyzeMap_CheckLeoCompletion();                               // Line from L'Ermitage to Poussin's Tomb
    void AnalyzeMap_CheckVirgoCompletion();                             // Place temple boundaries
    void AnalyzeMap_CheckLibraCompletion();                             // Place Hexagram
    bool AnalyzeMap_CheckScorpioPlaceTempleDivisions();                 // Place temple divisions
    void AnalyzeMap_CheckScorpioCompletion(const Vector2& point);       // Placed "The Site"
    bool AnalyzeMap_CheckSagitariusCompletion();                        // Placed serpent

    void AnalyzeMap_FixOldSaveGames();
};

} // namespace GK3

#endif
