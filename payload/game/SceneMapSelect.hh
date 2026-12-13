#pragma once

#include "game/Scene.hh"

extern "C" {
#include <dolphin/OSMessage.h>
#include <dolphin/OSThread.h>
}
#include <jsystem/J2DScreen.hh>
#include <jsystem/ResTIMG.hh>
#include <payload/Mutex.hh>
#include <portable/Array.hh>
#include <portable/UniquePtr.hh>
#include <portable/online/ClientReadHandler.hh>
#include <portable/online/ClientStatePollWriteInfo.hh>

class SceneMapSelect
    : public Scene
    , private ClientReadHandler {
public:
    SceneMapSelect(JKRArchive *archive, JKRHeap *heap);
    ~SceneMapSelect() override;
    void init() override;
    void draw() override;
    void calc() override;

    // Copied from the decomp
    struct MapData {
        u32 courseID;
        const char *coName;
        const char *copName;
    };

    static const MapData MapData[16];

private:
    typedef void (SceneMapSelect::*State)();

    bool clientStatePoll(const ClientStatePollReadInfo &readInfo) override;
    void clientStateError(const ClientStateErrorReadInfo &readInfo) override;

    void slideIn();
    void slideOut();
    void idle();
    void scrollUp();
    void scrollDown();
    void spin();
    void selectIn();
    void selectOut();
    void select();
    void nextScene();
    void nextBattle();

    void stateSlideIn();
    void stateSlideOut();
    void stateIdle();
    void stateScrollUp();
    void stateScrollDown();
    void stateSpin();
    void stateSelectIn();
    void stateSelectOut();
    void stateSelect();
    void stateNextScene();
    void stateNextBattle();

    // Defined up here so that all the arrays can see it.
    // The compiler should be smart enough to recognize that these are constants
    static const u8 RowCount = 2;       // 2 rows visible on screen
    static const u8 LayoutRowCount = 3; // 4 rows in .blo/.bck
    static const u8 ColumnCount = 4;
    static const u8 DisplayCount = RowCount * ColumnCount;      // 8 courses visible on screen
    static const u8 LayoutCount = LayoutRowCount * ColumnCount; // 12 courses in .blo/.bck
    static const u8 TotalCount = (RowCount + 2) * ColumnCount;  // Curr indices + next indices

    void refreshSpin();
    void refreshMaps();
    void refreshMaps(const Array<u32, TotalCount> &nextMapIndices);
    void showMaps(s32 rowOffset);
    void showArrows(s32 rowOffset);
    void hideArrows();

    void *load();
    bool load(const Array<u32, TotalCount> &nextMapIndices);
    UniquePtr<ResTIMG> &findTexture(Array<UniquePtr<ResTIMG>, TotalCount> &textures,
            const Array<u32, TotalCount> &nextMapIndices, u32 mapIndex);

    static void *Load(void *param);

    JKRHeap *m_heap;
    State m_state;
    bool m_isOnline;
    bool m_ok;
    u32 m_mapCount;
    u32 m_mapIndex;
    u32 m_rowCount;
    u32 m_rowIndex; // The index of the row currently at the top of the screen.
    u32 m_spinFrame;
    u32 m_spinMapIndex;
    u32 m_spinRowIndex;
    ClientStatePollWriteInfo m_writeInfo;
    u32 m_nextScene;
    J2DScreen m_mainScreen;
    J2DScreen m_gridScreen;
    Array<J2DScreen, LayoutCount> m_mapScreens;
    J2DScreen m_arrowScreen;
    J2DAnmBase *m_mainAnmTransform;
    J2DAnmBase *m_selectAnmTransform;
    J2DAnmBase *m_okAnmTextureSRTKey;
    J2DAnmBase *m_okAnmColor;
    J2DAnmBase *m_gridAnmTransform;
    Array<J2DAnmBase *, LayoutCount> m_mapAnmTransforms;
    Array<J2DAnmBase *, LayoutCount> m_highlightAnmTransforms;
    Array<J2DAnmBase *, LayoutCount> m_highlightAnmColors;
    Array<J2DAnmBase *, LayoutCount> m_thumbnailAnmTevRegKeys;
    J2DAnmBase *m_nameAnmTransform;
    Array<J2DAnmBase *, LayoutCount> m_nameAnmTevRegKeys;
    J2DAnmBase *m_arrowAnmTransform;
    u8 m_mainAnmTransformFrame;
    u8 m_selectAnmTransformFrame;
    u8 m_okAnmTextureSRTKeyFrame;
    u8 m_okAnmColorFrame;
    u8 m_gridAnmTransformFrame;
    Array<u8, LayoutCount> m_mapAnmTransformFrames;
    Array<u8, LayoutCount> m_highlightAnmTransformFrames;
    Array<u8, LayoutCount> m_highlightAnmColorFrames;
    Array<u8, LayoutCount> m_thumbnailAnmTevRegKeyFrames;
    u8 m_nameAnmTransformFrame;
    Array<u8, LayoutCount> m_nameAnmTevRegKeyFrames;
    u8 m_arrowAnmTransformFrame;
    Array<u8, LayoutCount> m_mapAlphas;
    Array<u8, 2> m_arrowAlphas;
    bool m_loading;
    Mutex m_mutex;
    Array<u32, TotalCount> m_nextMapIndices;
    Array<u32, TotalCount> m_currMapIndices;
    Array<UniquePtr<ResTIMG>, TotalCount> m_thumbnails;
    Array<UniquePtr<ResTIMG>, TotalCount> m_nameImages;
    OSMessageQueue m_queue;
    Array<OSMessage, 1> m_messages;
    UniquePtr<u8[]> m_loadStack;
    OSThread m_loadThread;
};
