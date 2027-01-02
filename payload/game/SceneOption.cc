#include "SceneOption.hh"

#include "game/CardAgent.hh"
#include "game/GameAudioMain.hh"
#include "game/Kart2DCommon.hh"
#include "game/KartGamePad.hh"
#include "game/SceneFactory.hh"
#include "game/SequenceApp.hh"
#include "game/System.hh"
#include "game/SystemRecord.hh"

#include <jsystem/J2DAnmLoaderDataBase.hh>
#include <jsystem/J2DPicture.hh>

#include <portable/Algorithm.hh>

extern "C" {
#include <stdio.h>
#include <stdlib.h>
}

Array<bool, Option::Count> Option::AudioOptions() {
    Array<bool, Option::Count> options(false);
    options[Option::Menu] = true;
    options[Option::Sound] = options[Option::Volume] = options[Option::BGMVolume] = true;
    return options;
}

Array<bool, Option::Count> Option::ControlOptions() {
    Array<bool, Option::Count> options(false);
    options[Option::Menu] = options[Option::Rumble] = true;
    options[Option::P1RearView] = options[Option::P2RearView] = options[Option::P3RearView] =
            options[Option::P4RearView] = true;
    return options;
}

Array<bool, Option::Count> Option::GameplayOptions() {
    Array<bool, Option::Count> options(false);
    options[Option::Menu] = true;
    options[Option::Ghosts] = options[Option::Items] = options[Option::Laps] = true;
    return options;
}

Array<bool, Option::Count> Option::VisualOptions() {
    Array<bool, Option::Count> options(false);
    options[Option::Menu] = true;
    options[Option::AspectRatio] = options[Option::CourseSelectionOrder] = true;
    return options;
}

SceneOption::SceneOption(JKRArchive *archive, JKRHeap *heap)
    : Scene(archive, heap)
    , m_titleLine(archive, heap, "option_title_line") {
    // m_entryIndex and m_rowIndex are indices into m_optionIndices
    // NOT the raw list of Options.
    m_entryIndex = 0;
    m_rowIndex = 0;
    m_optionPageIndex = 0;

    SceneFactory *sceneFactory = SceneFactory::Instance();
    JKRArchive *ghostDataArchive = sceneFactory->archive(SceneFactory::ArchiveType::GhostData);

    const char *assetBases[4] = {"Audio", "Controls", "Gameplay", "Visuals"};
    m_options[0] = Option::AudioOptions();
    m_options[1] = Option::ControlOptions();
    m_options[2] = Option::GameplayOptions();
    m_options[3] = Option::VisualOptions();
    for (u8 i = 0; i < 4; i++) {
        const char *assetBase = assetBases[i];
        char bloName[35] = "";
        snprintf(bloName, Count(bloName), "Option%s.blo", assetBase);
        char bckName[35] = "";
        snprintf(bckName, Count(bckName), "Option%s.bck", assetBase);
        char btkName[35] = "";
        snprintf(btkName, Count(btkName), "Option%s.btk", assetBase);
        char brkName[35] = "";
        snprintf(brkName, Count(brkName), "Option%s.brk", assetBase);

        m_mainScreens[i].set(bloName, 0x40000, m_archive);
        m_mainAnmTransforms[i] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
        m_mainScreens[i].search("NOpAll")->setAnimation(m_mainAnmTransforms[i]);
        m_scrollAnmTransforms[i] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
        m_mainScreens[i].search("NScroll")->setAnimation(m_scrollAnmTransforms[i]);
        m_cursorAnmTransforms[i] = J2DAnmLoaderDataBase::Load(bckName, m_archive);

        u8 optionCount = 0;
        for (u32 j = 0; j < Option::Count; j++) {
            if (m_options[i][j]) {
                m_optionIndices[i][optionCount] = j;
                optionCount++;
            }
        }
        m_optionCounts[i] = optionCount;

        for (u32 j = 0; j < optionCount + 1; j++) {
            m_mainScreens[i]
                    .search("%sCs", EntryNames[getOption(i, j)])
                    ->setAnimation(m_cursorAnmTransforms[i]);
        }

        for (u32 j = 0; j < optionCount + 1; j++) {
            m_entryAnmTransforms[i][j] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
            if (getOption(i, j) != Option::Menu) {
                m_mainScreens[i]
                        .search("%s_M", EntryNames[getOption(i, j)])
                        ->setAnimation(m_entryAnmTransforms[i][j]);
            }
            if (j < optionCount) {
                m_mainScreens[i]
                        .search("NSb%s", EntryNames[getOption(i, j)])
                        ->setAnimation(m_entryAnmTransforms[i][j]);
                if (getOption(i, j) == Option::Volume) {
                    m_mainScreens[i].search("NSbVol1")->setAnimation(m_entryAnmTransforms[i][j]);
                } else if (getOption(i, j) == Option::BGMVolume) {
                    m_mainScreens[i].search("NSbBGM1")->setAnimation(m_entryAnmTransforms[i][j]);
                }
            }
        }

        for (u32 j = 0; j < optionCount; j++) {
            m_optionAnmTransforms[i][j] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
            if (getOption(i, j) == Option::Volume) {
                for (u32 k = 0; k < 3; k++) {
                    m_mainScreens[i]
                            .search("SbVolw%u", k)
                            ->setAnimation(m_optionAnmTransforms[i][j]);
                }
            } else if (getOption(i, j) == Option::BGMVolume) {
                for (u32 k = 0; k < 3; k++) {
                    m_mainScreens[i]
                            .search("SbBGMw%u", k)
                            ->setAnimation(m_optionAnmTransforms[i][j]);
                }
            } else {
                m_mainScreens[i]
                        .search("Sb%s_M", EntryNames[getOption(i, j)])
                        ->setAnimation(m_optionAnmTransforms[i][j]);
            }
            if (getOption(i, j) == Option::Laps) {
                m_mainScreens[i].search("SbLp_M1")->setAnimation(m_optionAnmTransforms[i][j]);
            }
        }
        for (u32 j = 0; j < optionCount; j++) {
            m_optionLeftAnmTransforms[i][j] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
            m_mainScreens[i]
                    .search("NSb%sL2", EntryNames[getOption(i, j)])
                    ->setAnimation(m_optionLeftAnmTransforms[i][j]);
        }
        for (u32 j = 0; j < optionCount; j++) {
            m_optionLeftAnmTevRegKeys[i][j] = J2DAnmLoaderDataBase::Load(brkName, m_archive);
            m_optionLeftAnmTevRegKeys[i][j]->searchUpdateMaterialID(&m_mainScreens[i]);
            m_mainScreens[i]
                    .search("Sb%sL1", EntryNames[getOption(i, j)])
                    ->setAnimation(m_optionLeftAnmTevRegKeys[i][j]);
        }
        for (u32 j = 0; j < optionCount; j++) {
            m_optionRightAnmTransforms[i][j] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
            m_mainScreens[i]
                    .search("NSb%sR2", EntryNames[getOption(i, j)])
                    ->setAnimation(m_optionRightAnmTransforms[i][j]);
        }
        for (u32 j = 0; j < optionCount; j++) {
            m_optionRightAnmTevRegKeys[i][j] = J2DAnmLoaderDataBase::Load(brkName, m_archive);
            m_optionRightAnmTevRegKeys[i][j]->searchUpdateMaterialID(&m_mainScreens[i]);
            m_mainScreens[i]
                    .search("Sb%sR1", EntryNames[getOption(i, j)])
                    ->setAnimation(m_optionRightAnmTevRegKeys[i][j]);
        }
        for (u32 j = 0; j < optionCount; j++) {
            m_optionLoopAnmTransforms[i][j] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
            for (u32 k = 0; k < 2; k++) {
                m_mainScreens[i]
                        .search("NSb%s%c1", EntryNames[getOption(i, j)], "LR"[k])
                        ->setAnimation(m_optionLoopAnmTransforms[i][j]);
            }
        }
        for (u32 j = 0; j < optionCount; j++) {
            m_optionLoopAnmTextureSRTKeys[i][j] = J2DAnmLoaderDataBase::Load(btkName, m_archive);
            m_optionLoopAnmTextureSRTKeys[i][j]->searchUpdateMaterialID(&m_mainScreens[i]);
            for (u32 k = 0; k < 2; k++) {
                m_mainScreens[i]
                        .search("Sb%s%c2", EntryNames[getOption(i, j)], "LR"[k])
                        ->setAnimation(m_optionLoopAnmTextureSRTKeys[i][j]);
            }
        }
        if (m_options[i][Option::Volume]) {
            m_volumeAnmTransforms[i] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
            m_mainScreens[i].search("VolKnob")->setAnimation(m_volumeAnmTransforms[i]);
            m_volumeAnmTextureSRTKeys[i] = J2DAnmLoaderDataBase::Load(btkName, m_archive);
            m_volumeAnmTextureSRTKeys[i]->searchUpdateMaterialID(&m_mainScreens[i]);
            m_mainScreens[i].search("VolBar2")->setAnimation(m_volumeAnmTextureSRTKeys[i]);
        }
        if (m_options[i][Option::BGMVolume]) {
            m_bgmAnmTransforms[i] = J2DAnmLoaderDataBase::Load(bckName, m_archive);
            m_mainScreens[i].search("BGMKnob")->setAnimation(m_bgmAnmTransforms[i]);
            m_bgmAnmTextureSRTKeys[i] = J2DAnmLoaderDataBase::Load(btkName, m_archive);
            m_bgmAnmTextureSRTKeys[i]->searchUpdateMaterialID(&m_mainScreens[i]);
            m_mainScreens[i].search("BGMBar2")->setAnimation(m_bgmAnmTextureSRTKeys[i]);
        }
    }

    m_backgroundScreen.set("OptionBack.blo", 0x1040000, m_archive);
    m_arrowScreen.set("GDIndexLayout.blo", 0x20000, ghostDataArchive);

    m_backgroundScreen.search("Back")->setHasARScale(false, false);
    m_backgroundScreen.search("B_mozi")->setHasARScale(false, false);

    m_arrowScreen.search("NSaveGD")->m_isVisible = false;

    m_backgroundAnmTextureSRTKey = J2DAnmLoaderDataBase::Load("OptionBack.btk", m_archive);
    m_backgroundScreen.setAnimation(m_backgroundAnmTextureSRTKey);

    m_arrowAnmTransform = J2DAnmLoaderDataBase::Load("OptionArrow.bck", m_archive);
    for (u32 i = 0; i < 2; i++) {
        m_arrowScreen.search("MArrow%02u", i + 1)->setAnimation(m_arrowAnmTransform);
    }

    m_backgroundAnmTextureSRTKeyFrame = 0;
    resetAnimationFrames();
    m_arrowAnmTransformFrame = 0;
}

SceneOption::~SceneOption() {}

void SceneOption::init() {
    m_titleLine.init(8);

    readOptions();
    m_timeBeforeRumbleEnd = 0;

    slideIn();
}

void SceneOption::draw() {
    m_graphContext->setViewport();

    m_backgroundScreen.draw(0.0f, 0.0f, m_graphContext);
    m_mainScreens[m_optionPageIndex].draw(0.0f, 0.0f, m_graphContext);

    m_titleLine.draw(m_graphContext);

    m_arrowScreen.draw(0.0f, 0.0f, m_graphContext);
}

void SceneOption::calc() {
    (this->*m_state)();

    if (m_timeBeforeRumbleEnd > 0) {
        m_timeBeforeRumbleEnd--;
        if (m_timeBeforeRumbleEnd == 0) {
            KartGamePad::GamePad(0)->stopMotor(true);
        }
    }

    m_backgroundAnmTextureSRTKeyFrame = (m_backgroundAnmTextureSRTKeyFrame + 1) % 540;
    m_cursorAnmTransformFrame = (m_cursorAnmTransformFrame + 1) % 90;
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex] + 1; i++) {
        if (i == m_entryIndex) {
            if (m_entryAnmTransformFrames[i] < 25) {
                m_entryAnmTransformFrames[i]++;
            }
        } else {
            if (m_entryAnmTransformFrames[i] > 20) {
                m_entryAnmTransformFrames[i]--;
            }
        }
    }
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        if (m_optionAnmTransformFrames[i] > 30) {
            m_optionAnmTransformFrames[i]++;
            if (m_optionAnmTransformFrames[i] == 38) {
                m_optionAnmTransformFrames[i] = 30;
            }
        }
        if (m_optionLeftAnmTransformFrames[i] > 30) {
            m_optionLeftAnmTransformFrames[i]++;
            if (m_optionLeftAnmTransformFrames[i] == 38) {
                m_optionLeftAnmTransformFrames[i] = 30;
            }
        }
        if (m_optionRightAnmTransformFrames[i] > 30) {
            m_optionRightAnmTransformFrames[i]++;
            if (m_optionRightAnmTransformFrames[i] == 38) {
                m_optionRightAnmTransformFrames[i] = 30;
            }
        }
        if (i == m_entryIndex) {
            if (m_optionLeftAnmTevRegKeyFrames[i] > 1 && m_optionLeftAnmTevRegKeyFrames[i] < 19) {
                m_optionLeftAnmTevRegKeyFrames[i]++;
            } else {
                m_optionLeftAnmTevRegKeyFrames[i] = 1;
            }
            if (m_optionRightAnmTevRegKeyFrames[i] > 1 && m_optionRightAnmTevRegKeyFrames[i] < 19) {
                m_optionRightAnmTevRegKeyFrames[i]++;
            } else {
                m_optionRightAnmTevRegKeyFrames[i] = 1;
            }
            m_optionLoopAnmTransformFrames[i]++;
            if (m_optionLoopAnmTransformFrames[i] > 70) {
                m_optionLoopAnmTransformFrames[i] = 40;
            }
            m_optionLoopAnmTextureSRTKeyFrames[i]++;
            if (m_optionLoopAnmTextureSRTKeyFrames[i] > 119) {
                m_optionLoopAnmTextureSRTKeyFrames[i] = 0;
            }
        } else {
            m_optionLeftAnmTevRegKeyFrames[i] = 0;
            m_optionRightAnmTevRegKeyFrames[i] = 0;
            m_optionLoopAnmTransformFrames[i] = 40;
            m_optionLoopAnmTextureSRTKeyFrames[i] = 0;
        }
    }
    if (m_options[m_optionPageIndex][Option::Volume]) {
        m_volumeAnmTransformFrame = 100.0f + m_unsavedValues[Option::Volume] * 99.0f / 20.0f;
        m_volumeAnmTextureSRTKeyFrame = m_unsavedValues[Option::Volume] * 99.0f / 20.0f;
    }
    if (m_options[m_optionPageIndex][Option::BGMVolume]) {
        m_bgmAnmTransformFrame = 100.0f + m_unsavedValues[Option::BGMVolume] * 99.0f / 20.0f;
        m_bgmAnmTextureSRTKeyFrame = m_unsavedValues[Option::BGMVolume] * 99.0f / 20.0f;
    }
    m_arrowAnmTransformFrame = (m_arrowAnmTransformFrame + 1) % 35;

    m_backgroundAnmTextureSRTKey->m_frame = m_backgroundAnmTextureSRTKeyFrame;
    m_mainAnmTransforms[m_optionPageIndex]->m_frame = m_mainAnmTransformFrame;
    m_scrollAnmTransforms[m_optionPageIndex]->m_frame = m_scrollAnmTransformFrame;
    m_cursorAnmTransforms[m_optionPageIndex]->m_frame = m_cursorAnmTransformFrame;
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex] + 1; i++) {
        m_entryAnmTransforms[m_optionPageIndex][i]->m_frame = m_entryAnmTransformFrames[i];
    }
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        m_optionAnmTransforms[m_optionPageIndex][i]->m_frame = m_optionAnmTransformFrames[i];
    }
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        m_optionLeftAnmTransforms[m_optionPageIndex][i]->m_frame =
                m_optionLeftAnmTransformFrames[i];
    }
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        m_optionLeftAnmTevRegKeys[m_optionPageIndex][i]->m_frame =
                m_optionLeftAnmTevRegKeyFrames[i];
    }
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        m_optionRightAnmTransforms[m_optionPageIndex][i]->m_frame =
                m_optionRightAnmTransformFrames[i];
    }
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        m_optionRightAnmTevRegKeys[m_optionPageIndex][i]->m_frame =
                m_optionRightAnmTevRegKeyFrames[i];
    }
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        m_optionLoopAnmTransforms[m_optionPageIndex][i]->m_frame =
                m_optionLoopAnmTransformFrames[i];
    }
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        m_optionLoopAnmTextureSRTKeys[m_optionPageIndex][i]->m_frame =
                m_optionLoopAnmTextureSRTKeyFrames[i];
    }
    if (m_options[m_optionPageIndex][Option::Volume]) {
        m_volumeAnmTransforms[m_optionPageIndex]->m_frame = m_volumeAnmTransformFrame;
        m_volumeAnmTextureSRTKeys[m_optionPageIndex]->m_frame = m_volumeAnmTextureSRTKeyFrame;
    }
    if (m_options[m_optionPageIndex][Option::BGMVolume]) {
        m_bgmAnmTransforms[m_optionPageIndex]->m_frame = m_bgmAnmTransformFrame;
        m_bgmAnmTextureSRTKeys[m_optionPageIndex]->m_frame = m_bgmAnmTextureSRTKeyFrame;
    }
    m_arrowAnmTransform->m_frame = m_arrowAnmTransformFrame;

    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        if (getOption(i) != Option::Menu) {
            m_mainScreens[m_optionPageIndex]
                    .search("%s_M", EntryNames[getOption(i)])
                    ->setAlpha(m_optionAlphas[i]);
        }
        m_mainScreens[m_optionPageIndex]
                .search("%sCs", EntryNames[getOption(i)])
                ->setAlpha(m_optionAlphas[i]);
        if (getOption(i) == Option::Volume) {
            for (u32 j = 0; j < 3; j++) {
                m_mainScreens[m_optionPageIndex].search("SbVolw%u", j)->setAlpha(m_optionAlphas[i]);
            }
            m_mainScreens[m_optionPageIndex].search("VolBar1")->setAlpha(m_optionAlphas[i]);
            m_mainScreens[m_optionPageIndex].search("VolBar2")->setAlpha(m_optionAlphas[i]);
            m_mainScreens[m_optionPageIndex].search("VolKnob")->setAlpha(m_optionAlphas[i]);
        } else if (getOption(i) == Option::BGMVolume) {
            for (u32 j = 0; j < 3; j++) {
                m_mainScreens[m_optionPageIndex].search("SbBGMw%u", j)->setAlpha(m_optionAlphas[i]);
            }
            m_mainScreens[m_optionPageIndex].search("BGMBar1")->setAlpha(m_optionAlphas[i]);
            m_mainScreens[m_optionPageIndex].search("BGMBar2")->setAlpha(m_optionAlphas[i]);
            m_mainScreens[m_optionPageIndex].search("BGMKnob")->setAlpha(m_optionAlphas[i]);
        } else {
            m_mainScreens[m_optionPageIndex]
                    .search("Sb%s_M", EntryNames[getOption(i)])
                    ->setAlpha(m_optionAlphas[i]);
        }
        if (getOption(i) == Option::Laps) {
            m_mainScreens[m_optionPageIndex].search("SbLp_M1")->setAlpha(m_optionAlphas[i]);
        }
        for (u32 j = 0; j < 2; j++) {
            for (u32 k = 0; k < 2; k++) {
                m_mainScreens[m_optionPageIndex]
                        .search("Sb%s%c%u", EntryNames[getOption(i)], "LR"[j], k + 1)
                        ->setAlpha(m_optionAlphas[i]);
            }
        }
    }
    for (u32 i = 0; i < m_arrowAlphas.count(); i++) {
        m_arrowScreen.search("MArrow%02u", i + 1)->setAlpha(m_arrowAlphas[i]);
    }

    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex] + 1; i++) {
        m_mainScreens[m_optionPageIndex].search("%sCs", EntryNames[getOption(i)])->m_isVisible =
                i == m_entryIndex;
    }

    if (m_options[m_optionPageIndex][Option::Volume]) {
        m_mainScreens[m_optionPageIndex].search("SbVolw0")->m_isVisible =
                m_unsavedValues[Option::Volume] == 10;
        m_mainScreens[m_optionPageIndex].search("SbVolw1")->m_isVisible =
                m_unsavedValues[Option::Volume] != 10;
        m_mainScreens[m_optionPageIndex].search("SbVolw2")->m_isVisible =
                m_unsavedValues[Option::Volume] != 10;
    }
    if (m_options[m_optionPageIndex][Option::BGMVolume]) {
        m_mainScreens[m_optionPageIndex].search("SbBGMw0")->m_isVisible =
                m_unsavedValues[Option::BGMVolume] == 10;
        m_mainScreens[m_optionPageIndex].search("SbBGMw1")->m_isVisible =
                m_unsavedValues[Option::BGMVolume] != 10;
        m_mainScreens[m_optionPageIndex].search("SbBGMw2")->m_isVisible =
                m_unsavedValues[Option::BGMVolume] != 10;
    }
    if (m_options[m_optionPageIndex][Option::Laps]) {
        m_mainScreens[m_optionPageIndex].search("SbLp_M")->m_isVisible =
                m_unsavedValues[Option::Laps] != 0;
        m_mainScreens[m_optionPageIndex].search("SbLp_M1")->m_isVisible =
                m_unsavedValues[Option::Laps] == 0;
    }

    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex] + 1; i++) {
        GXColor black, white;
        J2DPicture *picture = m_mainScreens[m_optionPageIndex]
                                      .search("CSel%u", i == m_entryIndex ? 1 : 2)
                                      ->downcast<J2DPicture>();
        picture->getBlackWhite(&black, &white);
        if (getOption(i) != Option::Menu) {
            picture = m_mainScreens[m_optionPageIndex]
                              .search("%s_M", EntryNames[getOption(i)])
                              ->downcast<J2DPicture>();
            picture->setBlackWhite(black, white);
        }

        if (getOption(i) == Option::Volume) {
            for (u32 j = 0; j < 3; j++) {
                picture = m_mainScreens[m_optionPageIndex]
                                  .search("SbVolw%u", j)
                                  ->downcast<J2DPicture>();
                picture->setBlackWhite(black, white);
            }
        } else if (getOption(i) == Option::BGMVolume) {
            for (u32 j = 0; j < 3; j++) {
                picture = m_mainScreens[m_optionPageIndex]
                                  .search("SbBGMw%u", j)
                                  ->downcast<J2DPicture>();
                picture->setBlackWhite(black, white);
            }
        } else if (i < m_optionCounts[m_optionPageIndex]) {
            picture = m_mainScreens[m_optionPageIndex]
                              .search("Sb%s_M", EntryNames[getOption(i)])
                              ->downcast<J2DPicture>();
            picture->setBlackWhite(black, white);
        }
        if (getOption(i) == Option::Laps) {
            picture = m_mainScreens[m_optionPageIndex].search("SbLp_M1")->downcast<J2DPicture>();
            picture->setBlackWhite(black, white);
        }
    }

    if (m_options[m_optionPageIndex][Option::Volume]) {
        refreshOption("SbVolw1", static_cast<u8>(abs(m_unsavedValues[Option::Volume] - 10)));
        refreshOption("SbVolw2", static_cast<u32>("-+"[m_unsavedValues[Option::Volume] > 10]));
    }
    if (m_options[m_optionPageIndex][Option::BGMVolume]) {
        refreshOption("SbBGMw1", static_cast<u8>(abs(m_unsavedValues[Option::BGMVolume] - 10)));
        refreshOption("SbBGMw2", static_cast<u32>("-+"[m_unsavedValues[Option::BGMVolume] > 10]));
    }
    const char *soundValueNames[] = {"Mono", "Stereo", "DolbySurround"};
    refreshOption(Option::Sound, soundValueNames);
    const char *rumbleValueNames[] = {"Off", "On"};
    refreshOption(Option::Rumble, rumbleValueNames);
    const char *ghostsValueNames[] = {"Off", "On"};
    refreshOption(Option::Ghosts, ghostsValueNames);
    const char *itemsValueNames[] = {"Standard", "Smash", "Super", "Simple"};
    refreshOption(Option::Items, itemsValueNames);
    refreshOption(Option::Laps, static_cast<s8>(0));
    // The last four entries are for '←', '→', '↓', '↑'.
    const u32 rearViewOptions[] = {'X', 'Y', 'L', 'R', 0x2190, 0x2192, 0x2193, 0x2191};
    refreshOption(Option::P1RearView, rearViewOptions);
    refreshOption(Option::P2RearView, rearViewOptions);
    refreshOption(Option::P3RearView, rearViewOptions);
    refreshOption(Option::P4RearView, rearViewOptions);
    const char *aspectRatioValueNames[] = {"Auto", "43", "1914", "32", "1610", "169", "3821",
            "219"};
    refreshOption(Option::AspectRatio, aspectRatioValueNames);
    const char *courseSelectionOrderNames[] = {"Default", "AtoZ"};
    refreshOption(Option::CourseSelectionOrder, courseSelectionOrderNames);

    m_backgroundScreen.animation();
    m_mainScreens[m_optionPageIndex].animation();
    m_arrowScreen.animation();

    m_titleLine.calcMatAnm();
    m_titleLine.calcAnm(m_titleLineDirection);
}

void SceneOption::slideIn() {
    m_mainAnmTransformFrame = 0;
    m_titleLineDirection = 1;
    System::GetDisplay()->startFadeIn(15);
    GameAudio::Main::Instance()->startSequenceBgm(SoundID::JA_BGM_OPTION);
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        m_optionAlphas[i] = i - m_rowIndex < 6 ? 255 : 0;
    }
    m_arrowAlphas.fill(0);
    m_state = &SceneOption::stateSlideIn;
}

void SceneOption::switchSlideIn() {
    m_mainAnmTransformFrame = m_optionPageMovementDirection ? 80 : 15;
    m_state = &SceneOption::stateSwitchSlideIn;
}

void SceneOption::switchSlideOut() {
    m_mainAnmTransformFrame = m_optionPageMovementDirection ? 0 : 95;
    if (m_entryIndex == m_optionCounts[m_optionPageIndex]) {
        m_entryIndex = m_optionCounts[m_nextOptionPageIndex];
    } else if (m_entryIndex >= m_optionCounts[m_nextOptionPageIndex] - 1) {
        m_entryIndex = m_optionCounts[m_nextOptionPageIndex] - 1;
    }
    // Reset the scene
    resetAnimationFrames();
    m_optionPageIndex = m_nextOptionPageIndex;
    m_state = &SceneOption::stateSwitchSlideOut;
}

void SceneOption::slideOut() {
    m_mainAnmTransformFrame = 80;
    m_titleLineDirection = -1;
    GameAudio::Main::Instance()->fadeOutAll(15);
    System::GetDisplay()->startFadeOut(15);
    m_state = &SceneOption::stateSlideOut;
}

void SceneOption::idle() {
    m_titleLineDirection = 0;
    m_state = &SceneOption::stateIdle;
}

void SceneOption::scrollUp() {
    m_entryIndex--;
    m_rowIndex--;
    m_scrollAnmTransformFrame--;
    m_state = &SceneOption::stateScrollUp;
}

void SceneOption::scrollDown() {
    m_entryIndex++;
    m_rowIndex++;
    m_scrollAnmTransformFrame++;
    m_state = &SceneOption::stateScrollDown;
}

void SceneOption::wait() {
    CardAgent::Ask(CardAgent::Command::WriteSystemFile, 0);
    m_state = &SceneOption::stateWait;
}

void SceneOption::nextScene() {
    m_state = &SceneOption::stateNextScene;
}

void SceneOption::stateSlideIn() {
    if (m_mainAnmTransformFrame < 15) {
        m_mainAnmTransformFrame++;
        if (m_mainAnmTransformFrame > 10) {
            showArrows();
        }
    } else {
        idle();
    }
}

void SceneOption::stateSwitchSlideIn() {
    if (m_optionPageMovementDirection) {
        if (m_mainAnmTransformFrame >= 80 && m_mainAnmTransformFrame < 95) {
            m_mainAnmTransformFrame++;
        } else if (m_mainAnmTransformFrame == 95) {
            switchSlideOut();
        }
    } else {
        if (m_mainAnmTransformFrame <= 15 && m_mainAnmTransformFrame > 0) {
            m_mainAnmTransformFrame--;
        } else if (m_mainAnmTransformFrame == 0) {
            switchSlideOut();
        }
    }
}

void SceneOption::stateSwitchSlideOut() {
    showOptions();
    showArrows();

    // Slide back in
    if (m_optionPageMovementDirection) {
        if (m_mainAnmTransformFrame < 15) {
            m_mainAnmTransformFrame++;
        } else {
            idle();
        }
    } else {
        if (m_mainAnmTransformFrame > 80) {
            m_mainAnmTransformFrame--;
        } else {
            idle();
        }
    }
}

void SceneOption::stateSlideOut() {
    if (m_mainAnmTransformFrame < 95) {
        m_mainAnmTransformFrame++;
        hideArrows();
    } else {
        nextScene();
    }
}

void SceneOption::stateIdle() {
    const JUTGamePad::CButton &button = KartGamePad::GamePad(0)->button();
    if (button.risingEdge() & PAD_BUTTON_A) {
        if (m_entryIndex == m_optionCounts[m_optionPageIndex]) {
            bool hasChanged = false;
            for (u32 i = 0; i < Option::Count; i++) {
                if (m_unsavedValues[i] != m_savedValues[i]) {
                    hasChanged = true;
                    break;
                }
            }
            if (hasChanged) {
                writeOptions();
                wait();
            } else {
                GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_DECIDE);
                slideOut();
            }
        }
    } else if (button.risingEdge() & PAD_BUTTON_B) {
        GameAudio::Main::Instance()->setOutputMode(m_savedValues[Option::Sound]);
        GameAudio::Main::Instance()->setMasterVolume(m_savedValues[Option::Volume] - 10);
        GameAudio::Main::Instance()->setBgmVolume(m_savedValues[Option::BGMVolume] - 10);
        System::SetAspectRatio(m_savedValues[Option::AspectRatio]);
        slideOut();
    } else if (button.repeat() & JUTGamePad::PAD_MSTICK_UP) {
        if (m_entryIndex >= 1) {
            GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
            if (m_entryIndex == m_rowIndex) {
                scrollUp();
            } else {
                m_entryIndex--;
            }
        }
    } else if (button.repeat() & JUTGamePad::PAD_MSTICK_DOWN) {
        if (m_entryIndex < m_optionCounts[m_optionPageIndex]) {
            GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
            if (m_entryIndex == m_rowIndex + 5 &&
                    m_entryIndex + 1 != m_optionCounts[m_optionPageIndex]) {
                scrollDown();
            } else {
                m_entryIndex++;
            }
        }
    } else if (button.repeat() & JUTGamePad::PAD_MSTICK_LEFT) {
        if (currentOption() == Option::Menu) {
            m_optionPageMovementDirection = false;
            m_nextOptionPageIndex = getNextMenuScene(false);
            switchSlideIn();
        } else if (m_entryIndex < m_optionCounts[m_optionPageIndex]) {
            if (m_unsavedValues[currentOption()] > 0) {
                m_unsavedValues[currentOption()]--;
                onOptionChange();
            } else if (currentOption() != Option::Volume && currentOption() != Option::BGMVolume) {
                m_unsavedValues[currentOption()] = ValueCounts[currentOption()] - 1;
                onOptionChange();
            }
            m_optionAnmTransformFrames[m_entryIndex] = 31;
            m_optionLeftAnmTransformFrames[m_entryIndex] = 31;
            m_optionLeftAnmTevRegKeyFrames[m_entryIndex] = 2;
        }
    } else if (button.repeat() & JUTGamePad::PAD_MSTICK_RIGHT) {
        if (currentOption() == Option::Menu) {
            m_optionPageMovementDirection = true;
            m_nextOptionPageIndex = getNextMenuScene(true);
            switchSlideIn();
        } else if (m_entryIndex < m_optionCounts[m_optionPageIndex]) {
            if (m_unsavedValues[currentOption()] < ValueCounts[currentOption()] - 1) {
                m_unsavedValues[currentOption()]++;
                onOptionChange();
            } else if (currentOption() != Option::Volume && currentOption() != Option::BGMVolume) {
                m_unsavedValues[currentOption()] = 0;
                onOptionChange();
            }
            m_optionAnmTransformFrames[m_entryIndex] = 31;
            m_optionRightAnmTransformFrames[m_entryIndex] = 31;
            m_optionRightAnmTevRegKeyFrames[m_entryIndex] = 2;
        }
    } else if (button.level() & (button.level() & PAD_TRIGGER_L)) {
        m_optionPageMovementDirection = false;
        m_nextOptionPageIndex = getNextMenuScene(false);
        switchSlideIn();
    } else if (button.level() & (button.level() & PAD_TRIGGER_R)) {
        m_optionPageMovementDirection = true;
        m_nextOptionPageIndex = getNextMenuScene(true);
        switchSlideIn();
    }
}

void SceneOption::stateScrollUp() {
    m_scrollAnmTransformFrame--;
    showOptions();
    showArrows();
    if (m_scrollAnmTransformFrame % 8 == 0) {
        idle();
    }
}

void SceneOption::stateScrollDown() {
    m_scrollAnmTransformFrame++;
    showOptions();
    showArrows();
    if (m_scrollAnmTransformFrame % 8 == 0) {
        idle();
    }
}

void SceneOption::stateWait() {
    if (!CardAgent::IsReady()) {
        return;
    }

    CardAgent::Ack(SoundID::JA_SE_TR_DECIDE);
    slideOut();
}

void SceneOption::stateNextScene() {
    u32 nextScene = SceneType::Title;
    if (!SequenceApp::Instance()->ready(nextScene)) {
        return;
    }

    SequenceApp::Instance()->setNextScene(nextScene);
}

void SceneOption::readOptions() {
    SystemRecord &systemRecord = SystemRecord::Instance();
    if (systemRecord.m_soundMode >= 1 && systemRecord.m_soundMode <= 2) {
        m_savedValues[Option::Sound] = systemRecord.m_soundMode / 2 * 2;
    } else {
        m_savedValues[Option::Sound] = 1;
    }
    m_savedValues[Option::Volume] = systemRecord.m_volume + 10;
    m_savedValues[Option::BGMVolume] = systemRecord.m_bgmVolume + 10;
    m_savedValues[Option::Rumble] = !systemRecord.m_noRumble;
    m_savedValues[Option::Ghosts] = !systemRecord.m_noTAGhosts;
    if (systemRecord.m_itemSlotType >= 1 && systemRecord.m_itemSlotType <= 3) {
        m_savedValues[Option::Items] = 1 + (systemRecord.m_itemSlotType + 1) % 3;
    } else {
        m_savedValues[Option::Items] = 0;
    }
    m_savedValues[Option::Laps] = systemRecord.m_vsLapNum;
    for (u32 i = 0; i < 4; i++) {
        m_savedValues[Option::P1RearView + i] = (systemRecord.m_rearViewButtons >> (3 * i)) % 8;
    }
    m_savedValues[Option::AspectRatio] = systemRecord.m_aspectRatio;
    m_savedValues[Option::CourseSelectionOrder] = systemRecord.m_courseSelectionOrder;

    m_unsavedValues = m_savedValues;
}

void SceneOption::writeOptions() {
    SystemRecord &systemRecord = SystemRecord::Instance();
    if (m_unsavedValues[Option::Sound] >= 1 && m_unsavedValues[Option::Sound] <= 2) {
        systemRecord.m_soundMode = m_unsavedValues[Option::Sound] / 2 * 2;
    } else {
        systemRecord.m_soundMode = 1;
    }
    systemRecord.m_volume = m_unsavedValues[Option::Volume] - 10;
    systemRecord.m_bgmVolume = m_unsavedValues[Option::BGMVolume] - 10;
    systemRecord.m_noRumble = !m_unsavedValues[Option::Rumble];
    systemRecord.m_noTAGhosts = !m_unsavedValues[Option::Ghosts];
    systemRecord.m_vsLapNum = m_unsavedValues[Option::Laps];
    if (m_unsavedValues[Option::Items] >= 1 && m_unsavedValues[Option::Items] <= 3) {
        systemRecord.m_itemSlotType = 1 + (m_unsavedValues[Option::Items] - 1) % 3;
    } else {
        systemRecord.m_itemSlotType = 0;
    }
    systemRecord.m_rearViewButtons = 0;
    for (u32 i = 0; i < 4; i++) {
        systemRecord.m_rearViewButtons |= m_unsavedValues[Option::P1RearView + i] << (3 * i);
    }
    systemRecord.m_aspectRatio = m_unsavedValues[Option::AspectRatio];
    systemRecord.m_courseSelectionOrder = m_unsavedValues[Option::CourseSelectionOrder];

    m_savedValues = m_unsavedValues;
}

void SceneOption::onOptionChange() {
    if (currentOption() == Option::Sound) {
        GameAudio::Main::Instance()->setOutputMode(m_unsavedValues[Option::Sound]);
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_SOUNDTEST);
    } else if (currentOption() == Option::Volume) {
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
        GameAudio::Main::Instance()->setMasterVolume(m_unsavedValues[Option::Volume] - 10);
    } else if (currentOption() == Option::BGMVolume) {
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
        f32 bgmVolume = m_unsavedValues[Option::BGMVolume] / 10.0f;
        GameAudio::Main::Instance()->setBgmVolume(bgmVolume);
    } else {
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_DECIDE_LITTLE2);
    }
    if (currentOption() == Option::Rumble && m_unsavedValues[Option::Rumble]) {
        KartGamePad::GamePad(0)->startMotor();
        m_timeBeforeRumbleEnd = 10;
    }
    if (currentOption() == Option::AspectRatio) {
        System::SetAspectRatio(m_unsavedValues[Option::AspectRatio]);
    }
}

void SceneOption::refreshOption(u32 index, const char **valueNames) {
    if (!m_options[m_optionPageIndex][index]) {
        return;
    }
    Array<char, 9> tag;
    snprintf(tag.values(), tag.count(), "Sb%s_M", EntryNames[index]);
    Array<char, 32> name;
    snprintf(name.values(), name.count(), "Mozi_%s.bti", valueNames[m_unsavedValues[index]]);
    refreshOption(tag.values(), name.values());
}

void SceneOption::refreshOption(u32 index, const u32 *valueNames) {
    if (!m_options[m_optionPageIndex][index]) {
        return;
    }
    Array<char, 9> tag;
    snprintf(tag.values(), tag.count(), "Sb%s_M", EntryNames[index]);
    u32 name = valueNames[m_unsavedValues[index]];
    refreshOption(tag.values(), name);
}

void SceneOption::refreshOption(u32 index, s8 nameOffset) {
    if (!m_options[m_optionPageIndex][index]) {
        return;
    }
    Array<char, 9> tag;
    snprintf(tag.values(), tag.count(), "Sb%s_M", EntryNames[index]);
    u8 name = m_unsavedValues[index] + nameOffset;
    refreshOption(tag.values(), name);
}

void SceneOption::refreshOption(const char *tag, const char *name) {
    J2DPicture *picture =
            m_mainScreens[m_optionPageIndex].search("%s", tag)->downcast<J2DPicture>();
    picture->changeTexture(name, 0);
}

void SceneOption::refreshOption(const char *tag, u32 name) {
    J2DPicture *picture =
            m_mainScreens[m_optionPageIndex].search("%s", tag)->downcast<J2DPicture>();
    Kart2DCommon *kart2DCommon = Kart2DCommon::Instance();
    picture->changeTexture(kart2DCommon->getUnicodeTexture(name), 0);
}

void SceneOption::refreshOption(const char *tag, u8 name) {
    J2DPicture *picture =
            m_mainScreens[m_optionPageIndex].search("%s", tag)->downcast<J2DPicture>();
    Kart2DCommon *kart2DCommon = Kart2DCommon::Instance();
    picture->changeTexture(kart2DCommon->getNumberTexture(name), 0);
}

void SceneOption::showOptions() {
    for (u32 i = 0; i < m_optionCounts[m_optionPageIndex]; i++) {
        if (i - m_rowIndex < 6) {
            if (m_optionAlphas[i] < 255) {
                m_optionAlphas[i] += 51;
            }
        } else {
            if (m_optionAlphas[i] > 0) {
                m_optionAlphas[i] -= 51;
            }
        }
    }
}

void SceneOption::showArrows() {
    if (m_rowIndex > 0) {
        if (m_arrowAlphas[0] < 255) {
            m_arrowAlphas[0] += 51;
        }
    } else {
        if (m_arrowAlphas[0] > 0) {
            m_arrowAlphas[0] -= 51;
        }
    }
    if (m_rowIndex + 6 < m_optionCounts[m_optionPageIndex]) {
        if (m_arrowAlphas[1] < 255) {
            m_arrowAlphas[1] += 51;
        }
    } else {
        if (m_arrowAlphas[1] > 0) {
            m_arrowAlphas[1] -= 51;
        }
    }
}

void SceneOption::hideArrows() {
    for (u32 i = 0; i < m_arrowAlphas.count(); i++) {
        if (m_arrowAlphas[i] > 0) {
            m_arrowAlphas[i] -= 51;
        }
    }
}

u32 SceneOption::getOption(u8 pageIndex, u8 index) const {
    if (index == m_optionCounts[pageIndex]) {
        return Option::Count;
    }
    return m_optionIndices[pageIndex][index];
}

u32 SceneOption::getOption(u8 index) const {
    return getOption(m_optionPageIndex, index);
}

u32 SceneOption::currentOption() const {
    return getOption(m_entryIndex);
}

u8 SceneOption::getNextMenuScene(bool goingRight) const {
    return goingRight ? (m_optionPageIndex + 1) % SceneOptionPageCount
                      : (m_optionPageIndex - 1 + SceneOptionPageCount) % SceneOptionPageCount;
}

void SceneOption::resetAnimationFrames() {
    m_scrollAnmTransformFrame = 200;
    m_cursorAnmTransformFrame = 0;
    m_entryAnmTransformFrames.fill(20);
    m_optionAnmTransformFrames.fill(30);
    m_optionLeftAnmTransformFrames.fill(30);
    m_optionLeftAnmTevRegKeyFrames.fill(0);
    m_optionRightAnmTransformFrames.fill(30);
    m_optionRightAnmTevRegKeyFrames.fill(0);
    m_optionLoopAnmTransformFrames.fill(40);
    m_optionLoopAnmTextureSRTKeyFrames.fill(0);
}

const u32 SceneOption::ValueCounts[Option::Count] = {1, 3, 21, 21, 2, 2, 4, 10, 8, 8, 8, 8, 8, 2};
const char *const SceneOption::EntryNames[Entry::Count] = {"Op", "Sd", "Vol", "BGM", "Rm", "Gh",
        "Is", "Lp", "Re1", "Re2", "Re3", "Re4", "As", "Crs", "ReTtl"};
