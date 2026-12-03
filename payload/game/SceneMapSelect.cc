#include "SceneMapSelect.hh"

#include "game/ErrorViewApp.hh"
#include "game/GameAudioMain.hh"
#include "game/KartGamePad.hh"
#include "game/MenuBackground.hh"
#include "game/MenuTitleLine.hh"
#include "game/OnlineBackground.hh"
#include "game/OnlineInfo.hh"
#include "game/OnlineTimer.hh"
#include "game/RaceInfo.hh"
#include "game/ResMgr.hh"
#include "game/SceneFactory.hh"
#include "game/SequenceApp.hh"
#include "game/SequenceInfo.hh"
#include "game/System.hh"
#include "game/SystemRecord.hh"

#include <jsystem/J2DAnmLoaderDataBase.hh>
#include <jsystem/J2DPicture.hh>
#include <payload/CourseManager.hh>
#include <payload/Lock.hh>
#include <payload/crypto/CubeRandom.hh>
#include <payload/online/CubeClient.hh>
#include <portable/Algorithm.hh>

SceneMapSelect::SceneMapSelect(JKRArchive *archive, JKRHeap *heap)
    : Scene(archive, heap)
    , m_heap(heap) {
    SceneFactory *sceneFactory = SceneFactory::Instance();
    JKRArchive *backgroundArchive = sceneFactory->archive(SceneFactory::ArchiveType::Background);
    JKRArchive *titleLineArchive = sceneFactory->archive(SceneFactory::ArchiveType::TitleLine);
    JKRArchive *ghostDataArchive = sceneFactory->archive(SceneFactory::ArchiveType::GhostData);

    if (!SequenceInfo::Instance().m_isOnline) {
        MenuBackground::Create(backgroundArchive);
    }
    MenuTitleLine::Create(titleLineArchive, heap);

    m_mainScreen.set("SelectMapLayout.blo", 0x1040000, m_archive);
    m_gridScreen.set("SelectMapGrid.blo", 0x1040000, m_archive);
    for (u32 i = 0; i < m_mapScreens.count(); i++) {
        m_mapScreens[i].set("SelectMap1.blo", 0x1040000, m_archive);
    }
    m_arrowScreen.set("GDIndexLayout.blo", 0x20000, ghostDataArchive);

    for (u32 i = 0; i < m_mapScreens.count(); i++) {
        m_gridScreen.search("Map%u", i)->appendChild(&m_mapScreens[i]);
    }
    m_arrowScreen.search("NSaveGD")->m_isVisible = false;

    m_mainAnmTransform = J2DAnmLoaderDataBase::Load("SelectMapLayout.bck", m_archive);
    m_mainScreen.search("NSlMap")->setAnimation(m_mainAnmTransform);
    m_selectAnmTransform = J2DAnmLoaderDataBase::Load("SelectMapLayout.bck", m_archive);
    m_mainScreen.search("NRandom")->setAnimation(m_selectAnmTransform);
    m_mainScreen.search("OK_wb11")->setAnimation(m_selectAnmTransform);
    m_okAnmTextureSRTKey = J2DAnmLoaderDataBase::Load("SelectMapLayout.btk", m_archive);
    m_okAnmTextureSRTKey->searchUpdateMaterialID(&m_mainScreen);
    m_mainScreen.setAnimation(m_okAnmTextureSRTKey);
    m_okAnmColor = J2DAnmLoaderDataBase::Load("SelectMapLayout.bpk", m_archive);
    m_okAnmColor->searchUpdateMaterialID(&m_mainScreen);
    m_mainScreen.setAnimation(m_okAnmColor);
    m_gridAnmTransform = J2DAnmLoaderDataBase::Load("SelectMapGrid.bck", m_archive);
    m_gridScreen.setAnimation(m_gridAnmTransform);
    for (u32 i = 0; i < m_mapAnmTransforms.count(); i++) {
        m_mapAnmTransforms[i] = J2DAnmLoaderDataBase::Load("SelectMap1.bck", m_archive);
        m_mapScreens[i].search("NMap")->setAnimation(m_mapAnmTransforms[i]);
        m_mapScreens[i].search("Name")->setAnimation(m_mapAnmTransforms[i]);
    }
    for (u32 i = 0; i < m_highlightAnmTransforms.count(); i++) {
        m_highlightAnmTransforms[i] = J2DAnmLoaderDataBase::Load("SelectMap1.bck", m_archive);
        m_mapScreens[i].search("HighL")->setAnimation(m_highlightAnmTransforms[i]);
    }
    for (u32 i = 0; i < m_highlightAnmColors.count(); i++) {
        m_highlightAnmColors[i] = J2DAnmLoaderDataBase::Load("SelectMap1.bpk", m_archive);
        m_highlightAnmColors[i]->searchUpdateMaterialID(&m_mapScreens[i]);
        m_mapScreens[i].search("HighL")->setAnimation(m_highlightAnmColors[i]);
    }
    for (u32 i = 0; i < m_thumbnailAnmTevRegKeys.count(); i++) {
        m_thumbnailAnmTevRegKeys[i] = J2DAnmLoaderDataBase::Load("SelectMap1.brk", m_archive);
        m_thumbnailAnmTevRegKeys[i]->searchUpdateMaterialID(&m_mapScreens[i]);
        m_mapScreens[i].search("MapPict")->setAnimation(m_thumbnailAnmTevRegKeys[i]);
    }
    m_nameAnmTransform = J2DAnmLoaderDataBase::Load("SelectMap1.bck", m_archive);
    for (u32 i = 0; i < m_mapScreens.count(); i++) {
        m_mapScreens[i].search("NName")->setAnimation(m_nameAnmTransform);
    }
    for (u32 i = 0; i < m_nameAnmTevRegKeys.count(); i++) {
        m_nameAnmTevRegKeys[i] = J2DAnmLoaderDataBase::Load("SelectMap1.brk", m_archive);
        m_nameAnmTevRegKeys[i]->searchUpdateMaterialID(&m_mapScreens[i]);
        m_mapScreens[i].search("Name")->setAnimation(m_nameAnmTevRegKeys[i]);
    }
    m_arrowAnmTransform = J2DAnmLoaderDataBase::Load("SelectMapArrow.bck", m_archive);
    for (u32 i = 0; i < 2; i++) {
        m_arrowScreen.search("MArrow%02u", i + 1)->setAnimation(m_arrowAnmTransform);
    }

    m_okAnmTextureSRTKeyFrame = 0;
    m_okAnmColorFrame = 0;
    m_mapAnmTransformFrames.fill(0);
    m_highlightAnmTransformFrames.fill(0);
    m_highlightAnmColorFrames.fill(0);
    m_nameAnmTevRegKeyFrames.fill(0);
    m_arrowAnmTransformFrame = 0;
}

SceneMapSelect::~SceneMapSelect() {
    m_loading = false;
    OSSendMessage(&m_queue, nullptr, OS_MESSAGE_NOBLOCK);
    OSJoinThread(&m_loadThread, nullptr);
}

void SceneMapSelect::init() {
    J2DPicture *iconPicture = m_mainScreen.search("BtlPict")->downcast<J2DPicture>();
    J2DPicture *namePicture = m_mainScreen.search("SubM")->downcast<J2DPicture>();
    SequenceInfo &sequenceInfo = SequenceInfo::Instance();
    const char *iconTextureName = sequenceInfo.modeIconTextureName();
    iconPicture->changeTexture(iconTextureName, 0);
    const char *nameTextureName = sequenceInfo.modeNameTextureName();
    namePicture->changeTexture(nameTextureName, 0);

    const RaceInfo &raceInfo = RaceInfo::Instance();
    CourseManager *courseManager = CourseManager::Instance();
    m_isOnline = sequenceInfo.m_isOnline;
    m_ok = true;
    m_mapCount =
            courseManager->courseCount(m_isOnline, raceInfo.isRace(), sequenceInfo.m_packIndex);
    m_mapIndex = sequenceInfo.m_lastChosenMapIndex;

    if (sequenceInfo.m_fromPause) {
        m_mapIndex = sequenceInfo.m_mapIndex;
        sequenceInfo.m_fromPause = false;
        System::GetDisplay()->startFadeIn(15);
        GameAudio::Main::Instance()->startSequenceBgm(SoundID::JA_BGM_SELECT);
        SequenceApp::Instance()->ready(SceneType::PackSelect);
    }
    m_rowCount = (m_mapCount + ColumnCount - 1) / ColumnCount;
    m_rowIndex = m_mapIndex / ColumnCount;
    m_rowIndex = Min(m_rowIndex, m_rowCount - Min<u32>(m_rowCount, RowCount));

    if (m_isOnline) {
        m_writeInfo.matchIndex = OnlineInfo::Instance().m_matchIndex;
        m_writeInfo.packCourseCount = m_mapCount;
        m_writeInfo.kartCount = raceInfo.getKartCount();
    }

    slideIn();
}

void SceneMapSelect::draw() {
    m_graphContext->setViewport();

    if (m_isOnline) {
        OnlineBackground::Instance()->draw(m_graphContext);
    } else {
        MenuBackground::Instance()->draw(m_graphContext);
    }
    MenuTitleLine::Instance()->draw(m_graphContext);

    m_mainScreen.draw(0.0f, 0.0f, m_graphContext);
    m_gridScreen.draw(0.0f, 0.0f, m_graphContext);
    m_arrowScreen.draw(0.0f, 0.0f, m_graphContext);

    if (m_isOnline) {
        OnlineTimer::Instance()->draw(m_graphContext);
    }
}

void SceneMapSelect::calc() {
    CubeClient *client = CubeClient::Instance();
    if (m_isOnline) {
        client->read(*this);
    }

    (this->*m_state)();

    for (u32 i = 0; i < m_mapScreens.count(); i++) {
        Lock<Mutex> lock(m_mutex);
        u32 mapIndex = m_rowIndex * ColumnCount + i;
        if (mapIndex >= m_mapCount) {
            break;
        }
        u32 j;
        for (j = 0; j < m_nextMapIndices.count(); j++) {
            if (m_nextMapIndices[j] == mapIndex) {
                break;
            }
        }
        if (j == m_nextMapIndices.count()) {
            continue;
        }
        ResTIMG *thumbnail = nullptr, *nameImage = nullptr;
        for (u32 j = 0; j < m_currMapIndices.count(); j++) {
            if (m_currMapIndices[j] == mapIndex) {
                thumbnail = m_thumbnails[j].get();
                nameImage = m_nameImages[j].get();
                break;
            }
        }
        if (thumbnail) {
            J2DPicture *picture = m_mapScreens[i].search("MapPict")->downcast<J2DPicture>();
            picture->m_isVisible = true;
            picture->changeTexture(thumbnail, 0);
        }
        if (nameImage) {
            J2DPicture *picture = m_mapScreens[i].search("Name")->downcast<J2DPicture>();
            picture->m_isVisible = true;
            picture->changeTexture(nameImage, 0);
        }
    }

    if (m_isOnline) {
        OnlineBackground::Instance()->calc();
    } else {
        MenuBackground::Instance()->calc();
    }
    MenuTitleLine::Instance()->calc();

    m_okAnmTextureSRTKeyFrame = (m_okAnmTextureSRTKeyFrame + 1) % 120;
    m_okAnmColorFrame = (m_okAnmColorFrame + 1) % 120;
    for (u32 i = 0; i < LayoutCount; i++) {
        u32 mapIndex = m_rowIndex * ColumnCount + i;
        if (mapIndex == m_mapIndex) {
            if (m_mapAnmTransformFrames[i] < 8) {
                m_mapAnmTransformFrames[i]++;
            }
            m_highlightAnmTransformFrames[i] = (m_highlightAnmTransformFrames[i] + 1) % 60;
            m_highlightAnmColorFrames[i] = (m_highlightAnmColorFrames[i] + 1) % 60;
            m_nameAnmTevRegKeyFrames[i] = 1 + m_nameAnmTevRegKeyFrames[i] % 59;
        } else {
            if (m_mapAnmTransformFrames[i] > 0) {
                m_mapAnmTransformFrames[i]--;
            }
            m_highlightAnmTransformFrames[i] = 0;
            m_highlightAnmColorFrames[i] = 0;
            m_nameAnmTevRegKeyFrames[i] = 0;
        }
    }
    m_arrowAnmTransformFrame = (m_arrowAnmTransformFrame + 1) % 35;

    m_mainAnmTransform->m_frame = m_mainAnmTransformFrame;
    m_selectAnmTransform->m_frame = m_selectAnmTransformFrame;
    m_okAnmTextureSRTKey->m_frame = m_okAnmTextureSRTKeyFrame;
    m_okAnmColor->m_frame = m_okAnmColorFrame;
    m_gridAnmTransform->m_frame = m_gridAnmTransformFrame;
    for (u32 i = 0; i < m_mapAnmTransforms.count(); i++) {
        m_mapAnmTransforms[i]->m_frame = m_mapAnmTransformFrames[i];
    }
    for (u32 i = 0; i < m_highlightAnmTransforms.count(); i++) {
        m_highlightAnmTransforms[i]->m_frame = m_highlightAnmTransformFrames[i];
    }
    for (u32 i = 0; i < m_highlightAnmColors.count(); i++) {
        m_highlightAnmColors[i]->m_frame = m_highlightAnmColorFrames[i];
    }
    for (u32 i = 0; i < m_thumbnailAnmTevRegKeys.count(); i++) {
        m_thumbnailAnmTevRegKeys[i]->m_frame = m_thumbnailAnmTevRegKeyFrames[i];
    }
    m_nameAnmTransform->m_frame = m_nameAnmTransformFrame;
    for (u32 i = 0; i < m_nameAnmTevRegKeys.count(); i++) {
        m_nameAnmTevRegKeys[i]->m_frame = m_nameAnmTevRegKeyFrames[i];
    }
    m_arrowAnmTransform->m_frame = m_arrowAnmTransformFrame;

    for (u32 i = 0; i < m_mapAlphas.count(); i++) {
        m_mapScreens[i].search("MapPict")->setAlpha(m_mapAlphas[i]);
        m_mapScreens[i].search("WMap")->setAlpha(m_mapAlphas[i]);
        m_mapScreens[i].search("Name")->setAlpha(m_mapAlphas[i]);
        if (m_mapAlphas[i] != 255) {
            m_highlightAnmColors[i]->m_frame = (255 - m_mapAlphas[i]) * 59 / 255;
        }
    }
    for (u32 i = 0; i < m_arrowAlphas.count(); i++) {
        m_arrowScreen.search("MArrow%02u", i + 1)->setAlpha(m_arrowAlphas[i]);
    }

    m_mainScreen.animation();
    m_gridScreen.animation();
    for (u32 i = 0; i < m_mapScreens.count(); i++) {
        m_mapScreens[i].animationMaterials();
    }
    m_arrowScreen.animation();

    if (m_isOnline) {
        OnlineTimer::Instance()->calc();

        client->write(m_writeInfo);
    }
}

bool SceneMapSelect::clientStatePoll(const ClientStatePollReadInfo &readInfo) {
    m_ok = m_ok && readInfo.ok;
    if (readInfo.ready) {
        OnlineTimer::Instance()->init(0);
    }
    return true;
}

void SceneMapSelect::clientStateError(const ClientStateErrorReadInfo & /* readInfo */) {
    ErrorViewApp::Call(6);
}

void SceneMapSelect::slideIn() {
    RaceInfo &raceInfo = RaceInfo::Instance();
    if (raceInfo.isRace()) {
        MenuTitleLine::Instance()->drop(MenuTitleLine::Title::SelectCourse);
    } else {
        MenuTitleLine::Instance()->drop(MenuTitleLine::Title::SelectMap);
    }
    m_mainAnmTransformFrame = 0;
    m_selectAnmTransformFrame = 0;
    if (m_mapIndex / ColumnCount == m_rowIndex) {
        m_gridAnmTransformFrame = 11;
    } else {
        m_gridAnmTransformFrame = 10;
    }
    m_thumbnailAnmTevRegKeyFrames.fill(1);
    m_nameAnmTransformFrame = raceInfo.isRace() ? 0 : 6;
    for (u32 i = 0; i < m_mapAlphas.count(); i++) {
        u32 mapIndex = m_rowIndex * ColumnCount + i;
        if (i < DisplayCount && mapIndex < m_mapCount) {
            m_mapAlphas[i] = 255;
        } else {
            m_mapAlphas[i] = 0;
        }
    }
    m_arrowAlphas.fill(0);
    m_loading = true;
    m_currMapIndices.fill(UINT32_MAX);
    OSInitMessageQueue(&m_queue, m_messages.values(), m_messages.count());
    u32 stackSize = 64 * 1024;
    m_loadStack.reset(new (m_heap, 0x8) u8[stackSize]);
    OSCreateThread(&m_loadThread, Load, this, m_loadStack.get() + stackSize, stackSize, 25, 0);
    OSResumeThread(&m_loadThread);
    refreshMaps();
    m_state = &SceneMapSelect::stateSlideIn;
}

void SceneMapSelect::slideOut() {
    MenuTitleLine::Instance()->lift();
    if (m_mapIndex / ColumnCount == m_rowIndex) {
        m_gridAnmTransformFrame = 21;
    } else {
        m_gridAnmTransformFrame = 0;
    }
    m_loading = false;
    OSSendMessage(&m_queue, nullptr, OS_MESSAGE_NOBLOCK);
    m_state = &SceneMapSelect::stateSlideOut;
}

void SceneMapSelect::idle() {
    m_state = &SceneMapSelect::stateIdle;
}

void SceneMapSelect::moveUp() {
    m_mapIndex -= ColumnCount;
    m_gridAnmTransformFrame = 28;
    m_state = &SceneMapSelect::stateMoveUp;
}

void SceneMapSelect::moveDown() {
    m_mapIndex = Min(m_mapIndex + ColumnCount, m_mapCount - 1);
    m_gridAnmTransformFrame = 22;
    m_state = &SceneMapSelect::stateMoveDown;
}

void SceneMapSelect::scrollUp() {
    m_mapIndex -= ColumnCount;
    m_rowIndex--;
    m_gridAnmTransformFrame = 39;
    m_mapAnmTransformFrames.rotateRight(ColumnCount);
    m_highlightAnmTransformFrames.rotateRight(ColumnCount);
    m_highlightAnmColorFrames.rotateRight(ColumnCount);
    m_thumbnailAnmTevRegKeyFrames.rotateRight(ColumnCount);
    m_nameAnmTevRegKeyFrames.rotateRight(ColumnCount);
    m_mapAlphas.rotateRight(ColumnCount);
    refreshMaps();
    m_state = &SceneMapSelect::stateScrollUp;
}

void SceneMapSelect::scrollDown() {
    m_mapIndex = Min(m_mapIndex + ColumnCount, m_mapCount - 1);
    m_gridAnmTransformFrame = 30;
    m_state = &SceneMapSelect::stateScrollDown;
}

void SceneMapSelect::spin() {
    m_spinFrame = 1;
    refreshSpin();
    if (m_gridAnmTransformFrame > 21) {
        m_gridAnmTransformFrame--;
    }
    m_state = &SceneMapSelect::stateSpin;
}

void SceneMapSelect::selectIn() {
    m_selectAnmTransformFrame = 1;
    if (m_mapIndex / ColumnCount == m_rowIndex) {
        if (m_gridAnmTransformFrame > 21) {
            m_gridAnmTransformFrame--;
        }
    } else {
        if (m_gridAnmTransformFrame < 29) {
            m_gridAnmTransformFrame++;
        }
    }
    for (u32 i = 0; i < m_thumbnailAnmTevRegKeyFrames.count(); i++) {
        u32 mapIndex = m_rowIndex * ColumnCount + i;
        m_thumbnailAnmTevRegKeyFrames[i] = mapIndex == m_mapIndex;
    }
    showMaps(0);
    m_state = &SceneMapSelect::stateSelectIn;
}

void SceneMapSelect::selectOut() {
    m_selectAnmTransformFrame = 8;
    for (u32 i = 0; i < m_thumbnailAnmTevRegKeyFrames.count(); i++) {
        u32 mapIndex = m_rowIndex * ColumnCount + i;
        if (mapIndex != m_mapIndex) {
            m_thumbnailAnmTevRegKeyFrames[i] = 1;
        }
    }
    m_state = &SceneMapSelect::stateSelectOut;
}

void SceneMapSelect::select() {
    m_state = &SceneMapSelect::stateSelect;
}

void SceneMapSelect::nextScene() {
    for (u32 i = 0; i < m_thumbnails.count(); i++) {
        m_thumbnails[i].reset();
    }
    for (u32 i = 0; i < m_nameImages.count(); i++) {
        m_nameImages[i].reset();
    }
    refreshMaps();
    m_state = &SceneMapSelect::stateNextScene;
}

void SceneMapSelect::nextBattle() {
    RaceInfo::Instance().m_vsLapNum = SystemRecord::Instance().m_vsLapNum;
    m_state = &SceneMapSelect::stateNextBattle;
}

void SceneMapSelect::stateSlideIn() {
    if (m_mainAnmTransformFrame < 15) {
        m_mainAnmTransformFrame++;
        if (m_mainAnmTransformFrame <= 10) {
            if (m_mapIndex / ColumnCount == m_rowIndex) {
                m_gridAnmTransformFrame = 11 + m_mainAnmTransformFrame;
            } else {
                m_gridAnmTransformFrame = 10 - m_mainAnmTransformFrame;
            }
        } else {
            showArrows(0);
        }
    } else {
        idle();
    }
}

void SceneMapSelect::stateSlideOut() {
    if (m_mainAnmTransformFrame > 0) {
        m_mainAnmTransformFrame--;
        if (m_mainAnmTransformFrame >= 10) {
            hideArrows();
        } else {
            if (m_mapIndex / ColumnCount == m_rowIndex) {
                m_gridAnmTransformFrame = 11 + m_mainAnmTransformFrame;
            } else {
                m_gridAnmTransformFrame = 10 - m_mainAnmTransformFrame;
            }
        }
        if (m_isOnline) {
            if (m_nextScene == SceneType::CoursePoll) {
                OnlineTimer::Instance()->setAlpha(m_mainAnmTransformFrame * 17);
            }
        }
    } else {
        if (OSIsThreadTerminated(&m_loadThread)) {
            OSDetachThread(&m_loadThread);
            m_loadStack.reset();
            if (m_nextScene == SceneType::None) {
                nextBattle();
            } else {
                nextScene();
            }
        }
    }
}

void SceneMapSelect::stateIdle() {
    const JUTGamePad::CButton &button = KartGamePad::GamePad(0)->button();
    if (button.risingEdge() & PAD_BUTTON_A ||
            (m_isOnline && OnlineTimer::Instance()->hasExpired())) {
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_DECIDE_LITTLE);
        selectIn();
    } else if (button.risingEdge() & PAD_BUTTON_B || !m_ok) {
        if (m_isOnline) {
            if (OnlineInfo::Instance().m_spectating) {
                m_nextScene = SceneType::PlayerList;
            } else {
                m_nextScene = SceneType::CharacterSelect;
            }
        } else {
            m_nextScene = SceneType::PackSelect;
        }
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CANCEL_LITTLE);
        slideOut();
    } else if (button.repeat() & JUTGamePad::PAD_MSTICK_UP) {
        if (m_mapIndex / ColumnCount >= 1) {
            GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
            if (m_mapIndex / ColumnCount == m_rowIndex) {
                scrollUp();
            } else {
                moveUp();
            }
        }
    } else if (button.repeat() & JUTGamePad::PAD_MSTICK_DOWN) {
        if (m_mapIndex / ColumnCount + 1 < (m_mapCount + ColumnCount - 1) / ColumnCount) {
            GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
            if (m_mapIndex / ColumnCount == m_rowIndex + 1) {
                scrollDown();
            } else {
                moveDown();
            }
        }
    } else if (button.repeat() & JUTGamePad::PAD_MSTICK_LEFT) {
        u32 colIndex = m_mapIndex % ColumnCount;
        colIndex = colIndex == 0 ? ColumnCount - 1 : colIndex - 1;
        m_mapIndex = m_mapIndex / ColumnCount * ColumnCount + colIndex;
        m_mapIndex = Min(m_mapIndex, m_mapCount - 1);
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
    } else if (button.repeat() & JUTGamePad::PAD_MSTICK_RIGHT) {
        u32 colIndex = m_mapIndex % ColumnCount;
        colIndex = colIndex == ColumnCount - 1 ? 0 : colIndex + 1;
        m_mapIndex = m_mapIndex / ColumnCount * ColumnCount + colIndex;
        m_mapIndex = Min(m_mapIndex, m_mapCount - 1);
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
    } else if ((button.level() & PAD_TRIGGER_R) && (button.level() & PAD_TRIGGER_L)) {
        spin();
    }
}

void SceneMapSelect::stateMoveUp() {
    m_gridAnmTransformFrame--;
    if (m_gridAnmTransformFrame == 21) {
        idle();
    }
}

void SceneMapSelect::stateMoveDown() {
    m_gridAnmTransformFrame++;
    if (m_gridAnmTransformFrame == 29) {
        idle();
    }
}

void SceneMapSelect::stateScrollUp() {
    m_gridAnmTransformFrame++;
    showMaps(0);
    showArrows(0);
    if (m_gridAnmTransformFrame == 46) {
        m_gridAnmTransformFrame = 21;
        idle();
    }
}

void SceneMapSelect::stateScrollDown() {
    m_gridAnmTransformFrame++;
    showMaps(1);
    showArrows(1);
    if (m_gridAnmTransformFrame == 37) {
        m_rowIndex++;
        m_gridAnmTransformFrame = 29;
        m_mapAnmTransformFrames.rotateLeft(ColumnCount);
        m_highlightAnmTransformFrames.rotateLeft(ColumnCount);
        m_highlightAnmColorFrames.rotateLeft(ColumnCount);
        m_thumbnailAnmTevRegKeyFrames.rotateLeft(ColumnCount);
        m_nameAnmTevRegKeyFrames.rotateLeft(ColumnCount);
        m_mapAlphas.rotateLeft(ColumnCount);
        refreshMaps();
        idle();
    }
}

void SceneMapSelect::stateSpin() {
    if (m_gridAnmTransformFrame > 21) {
        m_gridAnmTransformFrame--;
    }
    hideArrows();
    m_spinFrame++;
    bool isSpinning = m_spinFrame < 30;
    if (!isSpinning) {
        const JUTGamePad::CButton &button = KartGamePad::GamePad(0)->button();
        isSpinning = button.level() & PAD_TRIGGER_R && button.level() & PAD_TRIGGER_L;
    }
    if (m_isOnline) {
        if (OnlineTimer::Instance()->hasExpired() || !m_ok) {
            isSpinning = false;
        }
    }
    if (isSpinning) {
        if (m_spinFrame % 5 == 0) {
            m_mapIndex = m_spinMapIndex;
            m_rowIndex = m_spinRowIndex;
            refreshSpin();
            GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CURSOL);
        }
        showMaps(0);
    } else {
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_RANDOM_KETTEI);
        selectIn();
    }
}

void SceneMapSelect::stateSelectIn() {
    m_selectAnmTransformFrame++;
    if (m_mapIndex / ColumnCount == m_rowIndex) {
        if (m_gridAnmTransformFrame > 21) {
            m_gridAnmTransformFrame--;
        }
    } else {
        if (m_gridAnmTransformFrame < 29) {
            m_gridAnmTransformFrame++;
        }
    }
    showMaps(0);
    hideArrows();
    if (m_selectAnmTransformFrame == 9) {
        select();
    }
}

void SceneMapSelect::stateSelectOut() {
    m_selectAnmTransformFrame--;
    showArrows(0);
    if (m_selectAnmTransformFrame == 0) {
        idle();
    }
}

void SceneMapSelect::stateSelect() {
    const JUTGamePad::CButton &button = KartGamePad::GamePad(0)->button();
    if (button.risingEdge() & PAD_BUTTON_A ||
            (m_isOnline && OnlineTimer::Instance()->hasExpired())) {
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_DECIDE);
        SequenceInfo &sequenceInfo = SequenceInfo::Instance();
        sequenceInfo.m_mapIndex = m_mapIndex;
        sequenceInfo.m_lastChosenMapIndex = m_mapIndex;
        if (m_isOnline) {
            m_nextScene = SceneType::CoursePoll;
        } else {
            m_nextScene = SceneType::None;
            GameAudio::Main::Instance()->fadeOutAll(15);
            System::GetDisplay()->startFadeOut(15);
            const CourseManager *courseManager = CourseManager::Instance();
            const RaceInfo &raceInfo = RaceInfo::Instance();
            const CourseManager::Course &course = courseManager->courseByName(m_isOnline,
                    raceInfo.isRace(), sequenceInfo.m_packIndex, m_mapIndex);
            ResMgr::LoadExtendedCourseData(&course, 2);
        }
        slideOut();
    } else if (button.risingEdge() & PAD_BUTTON_B || !m_ok) {
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CANCEL_LITTLE);
        selectOut();
    }
}

void SceneMapSelect::stateNextScene() {
    if (m_nextScene != SceneType::Title && !m_ok) {
        m_nextScene = SceneType::Title;
        GameAudio::Main::Instance()->fadeOutAll(15);
        GameAudio::Main::Instance()->startSystemSe(SoundID::JA_SE_TR_CANCEL);
        System::GetDisplay()->startFadeOut(15);
    }

    if (!SequenceApp::Instance()->ready(m_nextScene)) {
        return;
    }

    SequenceApp::Instance()->setNextScene(m_nextScene);
}

void SceneMapSelect::refreshSpin() {
    CubeRandom *random = CubeRandom::Instance();
    m_spinMapIndex = random->get(m_mapCount);
    m_spinRowIndex = m_spinMapIndex / ColumnCount;
    if (m_spinRowIndex > 0) {
        m_spinRowIndex -= random->get(RowCount);
    }
    if (m_rowCount >= RowCount && m_spinRowIndex == m_rowCount - 1) {
        m_spinRowIndex--;
    }
    Array<u32, TotalCount> nextMapIndices;
    for (u32 i = 0; i < DisplayCount; i++) {
        nextMapIndices[0 + i] = m_rowIndex * ColumnCount + i;
    }
    for (u32 i = 0; i < DisplayCount; i++) {
        nextMapIndices[DisplayCount + i] = m_spinRowIndex * ColumnCount + i;
    }
    refreshMaps(nextMapIndices);
}

void SceneMapSelect::refreshMaps() {
    Array<u32, TotalCount> nextMapIndices;
    u32 rowIndex = Max<u32>(m_rowIndex, 1) - 1;
    for (u32 i = 0; i < nextMapIndices.count(); i++) {
        nextMapIndices[i] = rowIndex * ColumnCount + i;
    }
    refreshMaps(nextMapIndices);
}

void SceneMapSelect::refreshMaps(const Array<u32, TotalCount> &nextMapIndices) {
    for (u32 i = 0; i < m_mapScreens.count(); i++) {
        Array<const char *, 2> names;
        names[0] = "MapPict";
        names[1] = "Name";
        for (u32 j = 0; j < names.count(); j++) {
            J2DPicture *picture = m_mapScreens[i].search(names[j])->downcast<J2DPicture>();
            picture->m_isVisible = false;
            picture->changeTexture("SelCourse_Pict_Box1.bti", 0);
        }
    }

    Lock<Mutex> m_lock(m_mutex);
    m_nextMapIndices = nextMapIndices;
    OSSendMessage(&m_queue, nullptr, OS_MESSAGE_NOBLOCK);
}

void SceneMapSelect::showMaps(s32 rowOffset) {
    for (u32 i = 0; i < m_mapAlphas.count(); i++) {
        u32 mapIndex = m_rowIndex * ColumnCount + i;
        if (static_cast<s32>(i) >= rowOffset * ColumnCount &&
                static_cast<s32>(i) < DisplayCount + rowOffset * ColumnCount &&
                mapIndex < m_mapCount) {
            if (m_mapAlphas[i] < 255) {
                m_mapAlphas[i] += 51;
            }
        } else {
            if (m_mapAlphas[i] > 0) {
                m_mapAlphas[i] -= 51;
            }
        }
    }
}

void SceneMapSelect::showArrows(s32 rowOffset) {
    if (m_rowIndex + rowOffset > 0) {
        if (m_arrowAlphas[0] < 255) {
            m_arrowAlphas[0] += 51;
        }
    } else {
        if (m_arrowAlphas[0] > 0) {
            m_arrowAlphas[0] -= 51;
        }
    }
    if (m_rowIndex + rowOffset + RowCount < m_rowCount) {
        if (m_arrowAlphas[1] < 255) {
            m_arrowAlphas[1] += 51;
        }
    } else {
        if (m_arrowAlphas[1] > 0) {
            m_arrowAlphas[1] -= 51;
        }
    }
}

void SceneMapSelect::hideArrows() {
    for (u32 i = 0; i < m_arrowAlphas.count(); i++) {
        if (m_arrowAlphas[i] > 0) {
            m_arrowAlphas[i] -= 51;
        }
    }
}

void *SceneMapSelect::load() {
    while (m_loading) {
        OSReceiveMessage(&m_queue, nullptr, OS_MESSAGE_BLOCK);

        while (m_loading) {
            Array<u32, TotalCount> nextMapIndices;
            {
                Lock<Mutex> lock(m_mutex);
                nextMapIndices = m_nextMapIndices;
            }

            if (load(nextMapIndices)) {
                break;
            }
        }
    }
    return nullptr;
}

bool SceneMapSelect::load(const Array<u32, TotalCount> &nextMapIndices) {
    const SequenceInfo &sequenceInfo = SequenceInfo::Instance();
    const CourseManager *courseManager = CourseManager::Instance();
    const RaceInfo &raceInfo = RaceInfo::Instance();
    for (u32 i = 0; i < nextMapIndices.count(); i++) {
        u32 mapIndex = nextMapIndices[i];
        if (mapIndex >= m_mapCount) {
            continue;
        }
        const CourseManager::Course &course = courseManager->courseByName(m_isOnline,
                raceInfo.isRace(), sequenceInfo.m_packIndex, mapIndex);
        UniquePtr<ResTIMG> &thumbnail = findTexture(m_thumbnails, nextMapIndices, mapIndex);
        if (!thumbnail.get()) {
            void *texture = course.loadThumbnail(m_heap);
            {
                Lock<Mutex> lock(m_mutex);
                thumbnail.reset(static_cast<ResTIMG *>(texture));
            }
            return false;
        }
        UniquePtr<ResTIMG> &nameImage = findTexture(m_nameImages, nextMapIndices, mapIndex);
        if (!nameImage.get()) {
            void *texture = course.loadNameImage(m_heap);
            {
                Lock<Mutex> lock(m_mutex);
                nameImage.reset(static_cast<ResTIMG *>(texture));
            }
            return false;
        }
    }
    return true;
}

UniquePtr<ResTIMG> &SceneMapSelect::findTexture(Array<UniquePtr<ResTIMG>, TotalCount> &textures,
        const Array<u32, TotalCount> &nextMapIndices, u32 mapIndex) {
    for (u32 i = 0; i < m_currMapIndices.count(); i++) {
        if (m_currMapIndices[i] == mapIndex) {
            return textures[i];
        }
    }
    u32 i;
    for (i = 0; i < m_currMapIndices.count(); i++) {
        u32 j;
        for (j = 0; j < nextMapIndices.count(); j++) {
            if (nextMapIndices[j] == m_currMapIndices[i]) {
                break;
            }
        }
        if (j == nextMapIndices.count()) {
            break;
        }
    }
    assert(i < m_currMapIndices.count());
    Lock<Mutex> lock(m_mutex);
    m_thumbnails[i].reset();
    m_nameImages[i].reset();
    m_currMapIndices[i] = mapIndex;
    return textures[i];
}

void *SceneMapSelect::Load(void *param) {
    return static_cast<SceneMapSelect *>(param)->load();
}
