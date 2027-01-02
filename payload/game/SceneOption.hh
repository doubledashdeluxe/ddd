#pragma once

#include "game/Scene.hh"
#include "game/SceneTitleLine.hh"

#include <portable/Array.hh>

class Option {
public:
    enum {
        Menu = 0,
        Sound = 1,
        Volume = 2,
        BGMVolume = 3,
        Rumble = 4,
        Ghosts = 5,
        Items = 6,
        Laps = 7,
        P1RearView = 8,
        P2RearView = 9,
        P3RearView = 10,
        P4RearView = 11,
        AspectRatio = 12,
        CourseSelectionOrder = 13,
        Count = 14,
    };

    static Array<bool, Option::Count> AudioOptions();
    static Array<bool, Option::Count> ControlOptions();
    static Array<bool, Option::Count> GameplayOptions();
    static Array<bool, Option::Count> VisualOptions();

private:
    Option();
};

class SceneOption : public Scene {
public:
    SceneOption(JKRArchive *archive, JKRHeap *heap);
    ~SceneOption() override;
    void init() override;
    void draw() override;
    void calc() override;

private:
    class Entry {
    public:
        enum {
            Count = Option::Count + 1,
        };

    private:
        Entry();
    };

    typedef void (SceneOption::*State)();

    void slideIn();
    void switchSlideIn();
    void switchSlideOut();
    void slideOut();
    void idle();
    void scrollUp();
    void scrollDown();
    void wait();
    void nextScene();

    void stateSlideIn();
    void stateSwitchSlideIn();
    void stateSwitchSlideOut();
    void stateSlideOut();
    void stateIdle();
    void stateScrollUp();
    void stateScrollDown();
    void stateWait();
    void stateNextScene();

    void readOptions();
    void writeOptions();
    void onOptionChange();
    void refreshOption(u32 index, const char **valueNames);
    void refreshOption(u32 index, const u32 *valueNames);
    void refreshOption(u32 index, s8 nameOffset);
    void refreshOption(const char *tag, const char *name);
    void refreshOption(const char *tag, u32 name);
    void refreshOption(const char *tag, u8 name);
    void showOptions();
    void showArrows();
    void hideArrows();
    u32 getOption(u8 pageIndex, u8 index) const;
    u32 getOption(u8 index) const;
    u32 currentOption() const;
    u8 getNextMenuScene(bool goingRight) const;
    void resetAnimationFrames();

    State m_state;
    u32 m_entryIndex;
    u32 m_rowIndex; // the entryIndex currently displayed at the top of the screen.
    Array<u8, Option::Count> m_savedValues;
    Array<u8, Option::Count> m_unsavedValues;
    u8 m_timeBeforeRumbleEnd;
    J2DScreen m_backgroundScreen;
    // Any J2D elements that are specific to a set of .blo/animation files
    // are all loaded at the constructor and kept in an array.
    const static int SceneOptionPageCount = 4;
    Array<J2DScreen, SceneOptionPageCount> m_mainScreens;
    J2DScreen m_arrowScreen;
    J2DAnmBase *m_backgroundAnmTextureSRTKey;
    Array<J2DAnmBase *, SceneOptionPageCount> m_mainAnmTransforms;
    Array<J2DAnmBase *, SceneOptionPageCount> m_scrollAnmTransforms;
    Array<J2DAnmBase *, SceneOptionPageCount> m_cursorAnmTransforms;
    Array<Array<J2DAnmBase *, Entry::Count>, SceneOptionPageCount> m_entryAnmTransforms;
    Array<Array<J2DAnmBase *, Option::Count>, SceneOptionPageCount> m_optionAnmTransforms;
    Array<Array<J2DAnmBase *, Option::Count>, SceneOptionPageCount> m_optionLeftAnmTransforms;
    Array<Array<J2DAnmBase *, Option::Count>, SceneOptionPageCount> m_optionLeftAnmTevRegKeys;
    Array<Array<J2DAnmBase *, Option::Count>, SceneOptionPageCount> m_optionRightAnmTransforms;
    Array<Array<J2DAnmBase *, Option::Count>, SceneOptionPageCount> m_optionRightAnmTevRegKeys;
    Array<Array<J2DAnmBase *, Option::Count>, SceneOptionPageCount> m_optionLoopAnmTransforms;
    Array<Array<J2DAnmBase *, Option::Count>, SceneOptionPageCount> m_optionLoopAnmTextureSRTKeys;
    Array<J2DAnmBase *, SceneOptionPageCount> m_volumeAnmTransforms;
    Array<J2DAnmBase *, SceneOptionPageCount> m_volumeAnmTextureSRTKeys;
    Array<J2DAnmBase *, SceneOptionPageCount> m_bgmAnmTransforms;
    Array<J2DAnmBase *, SceneOptionPageCount> m_bgmAnmTextureSRTKeys;
    J2DAnmBase *m_arrowAnmTransform;
    // All .blo relevant frames are reset whenever the displayed menu page loads.
    u16 m_backgroundAnmTextureSRTKeyFrame;
    u8 m_mainAnmTransformFrame;
    u8 m_scrollAnmTransformFrame;
    u8 m_cursorAnmTransformFrame;
    Array<u8, Entry::Count> m_entryAnmTransformFrames;
    Array<u8, Entry::Count> m_optionAnmTransformFrames;
    Array<u8, Entry::Count> m_optionLeftAnmTransformFrames;
    Array<u8, Entry::Count> m_optionLeftAnmTevRegKeyFrames;
    Array<u8, Entry::Count> m_optionRightAnmTransformFrames;
    Array<u8, Entry::Count> m_optionRightAnmTevRegKeyFrames;
    Array<u8, Entry::Count> m_optionLoopAnmTransformFrames;
    Array<u8, Entry::Count> m_optionLoopAnmTextureSRTKeyFrames;
    f32 m_volumeAnmTransformFrame;
    f32 m_volumeAnmTextureSRTKeyFrame;
    f32 m_bgmAnmTransformFrame;
    f32 m_bgmAnmTextureSRTKeyFrame;
    u8 m_arrowAnmTransformFrame;
    SceneTitleLine m_titleLine;
    s32 m_titleLineDirection;
    Array<u8, Option::Count> m_optionAlphas;
    Array<u8, 2> m_arrowAlphas;
    Array<Array<bool, Option::Count>, SceneOptionPageCount> m_options;
    Array<Array<u8, Option::Count>, SceneOptionPageCount>
            m_optionIndices;                        // maps index to the actual Option.
    Array<u8, SceneOptionPageCount> m_optionCounts; // Used for m_rowIndex / scrolling calculations.
    u8 m_optionPageIndex;
    s8 m_nextOptionPageIndex;
    bool m_optionPageMovementDirection;

    static const u32 ValueCounts[Option::Count];
    static const char *const EntryNames[Entry::Count];
};
