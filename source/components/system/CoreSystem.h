///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#pragma once
#ifndef _CORE_GUARD_SYSTEM_H_
#define _CORE_GUARD_SYSTEM_H_

// TODO 5: some drivers may "merge" displays
// TODO 3: there should be no borderless window mode, only borderless fullscreen mode with adjusted resolution
// TODO 5: <old comment style>
// TODO 3: handle saving config on maximized window, also save last window position ?
// TODO 2: as of now, setting window position does not work on Wayland and returns false + SDL_GetError (in Wayland_SetWindowPosition)
// TODO 4: SDL_IsMainThread
// TODO 3: allow marking labels and rich-texts as not being affected by global scale (certain texts should stay as they are, like the title)
// TODO 3: setting SDL_SetWindowFullscreen to true on Gamescope will prevent resolution changes (after max res?) until the window is recreated
// TODO 2: Wayland returns something else on SDL_GetWindowSize (fix) as would be expected based on vWorkAreaRes, so g_vGameResolution in Eigengrau is not correct on a Reset
// TODO 2: SDL_GetDisplayUsableBounds on XWayland with non-100% content scale returns complete useless values (on both taskbar and non-taskbar displays) (way too low without any scale relationship, sometimes only one axis, sometimes both)
// TODO 3: handle SDL_EVENT_DISPLAY_MOVED (iDisplayID ?), SDL_EVENT_DISPLAY_DESKTOP_MODE_CHANGED (vDesktopRes + fDesktopRate), SDL_EVENT_DISPLAY_CONTENT_SCALE_CHANGED (fPixelDensity ?), SDL_EVENT_DISPLAY_USABLE_BOUNDS_CHANGED (vWorkAreaRes), SDL_EVENT_WINDOW_DISPLAY_SCALE_CHANGED (?)


// ****************************************************************
/* system definitions */
#define CORE_SYSTEM_TIMES          (4u)                  // number of dynamic frame times
#define CORE_SYSTEM_SMOOTHS        (4u)                  // number of frame time smoothing intermediate values (including the base value)
#define CORE_SYSTEM_WINDOW_BORDER  (36u)                 // border width used for restricting window size
#define CORE_SYSTEM_WINDOW_MINIMUM (128u)                // minimum size of the main window (per axis)
#define CORE_SYSTEM_TIME_DEFAULT   (CORE_SYSTEM_TIMES)   // dynamic frame time index for the unmodified default time
#define CORE_SYSTEM_TIME_MAXIMUM   (0.17)                // maximum last frame time (a higher value is considered a hang and the frame is skipped)

#define TIME (Core::System->GetTime())

enum coreSystemMode : coreUint8
{
    CORE_SYSTEM_MODE_WINDOWED   = 0u,   // window mode (with resizable border)
    CORE_SYSTEM_MODE_BORDERLESS = 1u,   // borderless fullscreen mode
    CORE_SYSTEM_MODE_FULLSCREEN = 2u    // exclusive fullscreen mode (with grabbed mouse)
};

enum coreSystemRoutine : coreUint8
{
    CORE_SYSTEM_ROUTINE_INIT   = 0u,   // still in initialization
    CORE_SYSTEM_ROUTINE_ENGINE = 1u,   // currently in engine routine
    CORE_SYSTEM_ROUTINE_MOVE   = 2u,   // currently in application move routine
    CORE_SYSTEM_ROUTINE_RENDER = 3u    // currently in application render routine
};


// ****************************************************************
/* main system component */
class CoreSystem final
{
private:
    /* display structure */
    struct coreDisplay final
    {
        SDL_DisplayID               iDisplayID;         // display instance ID
        coreSet<coreVector2>        avAvailableRes;     // all available screen resolutions (highest to lowest, primary on width)
        coreSet<coreSet<coreFloat>> aafAvailableRate;   // all available refresh rates (in Hz) (highest to lowest)
        coreVector2                 vDesktopRes;        // desktop resolution
        coreFloat                   fDesktopRate;       // desktop refresh rate (in Hz)
        coreVector2                 vWorkAreaRes;       // work area resolution (e.g. without task bar)
        coreVector2                 vMaximumRes;        // highest available resolution (primary on width)
        coreFloat                   fPixelDensity;      // desktop pixel-density
    };


private:
    SDL_Window* m_pWindow;                              // SDL main window object

    coreList<coreDisplay> m_aDisplayData;               // all available displays
    coreUint8             m_iDisplayIndex;              // current display index

    coreVector2    m_vResolution;                       // width and height of the window
    coreFloat      m_fRefreshRate;                      // refresh rate (in Hz)
    coreSystemMode m_eMode;                             // fullscreen mode

    coreDouble m_dTotalTime;                            // total time since start of the application
    coreDouble m_dTotalTimeBefore;                      // total time of the previous frame
    coreDouble m_adSmoothTime[CORE_SYSTEM_SMOOTHS];     // frame time smoothing intermediate values
    coreFloat  m_fLastTime;                             // smoothed and rounded last frame time
    coreFloat  m_afTime     [CORE_SYSTEM_TIMES + 1u];   // dynamic frame times (and additional unmodified default time)
    coreFloat  m_afTimeSpeed[CORE_SYSTEM_TIMES];        // speed factor for the dynamic frame times

    coreUint32 m_iCurFrame;                             // current frame number since start of the application
    coreUint8  m_iSkipFrame;                            // skip frame status

    coreDouble m_dPerfFrequency;                        // high-precision time coefficient
    coreUint64 m_iPerfTime;                             // high-precision time value

    coreFloat   m_fCanonBase;                           // canonical base resolution (major axis)
    coreVector2 m_vCanonSize;                           // canonical transform size
    coreFloat   m_fFontFactor;                          // global font factor (relative to current base resolution)
    coreVector2 m_vCoordSize;                           // window coordinate size (without pixel-density)

    SDL_ThreadID      m_iMainThread;                    // thread-ID of the main-thread
    coreSystemRoutine m_eCurRoutine;                    // current game routine

    coreBool m_bWinFocusLost;                           // window/application lost focus (through event)
    coreBool m_bWinPosChanged;                          // window position changed (through event)
    coreBool m_bWinSizeChanged;                         // window size changed (through event)
    coreBool m_bWinVisible;                             // window currently visible
    coreBool m_bWinFocused;                             // window currently focused
    coreBool m_bTerminated;                             // application will be terminated


private:
    CoreSystem()noexcept;
    ~CoreSystem();


public:
    FRIEND_CLASS(Core)
    DISABLE_COPY(CoreSystem)

    /* control window */
    void SetWindowTitle     (const coreChar*   pcTitle);
    void SetWindowIcon      (const coreChar*   pcPath);
    void SetWindowProgress  (const coreFloat   fProgress);
    void SetWindowResolution(const coreVector2 vResolution);
    void SetWindowAll       (const coreUint8   iDisplayIndex, const coreVector2 vResolution, const coreFloat fRefreshRate, const coreSystemMode eMode);

    /* control time */
    inline void SetTimeSpeed(const coreUintW iID, const coreFloat fTimeSpeed) {ASSERT(iID < CORE_SYSTEM_TIMES) m_afTimeSpeed[iID] = fTimeSpeed;}
    inline void OverrideTime(const coreFloat fTime)                           {m_fLastTime = fTime; m_afTime[CORE_SYSTEM_TIME_DEFAULT] = fTime;}
    inline void OverrideTime(const coreUintW iID, const coreFloat fTime)      {ASSERT(iID < CORE_SYSTEM_TIMES) m_afTime[iID] = fTime;}
    inline void SkipFrame   ()                                                {m_iSkipFrame = 1u;}

    /* terminate the application */
    inline void Quit() {m_bTerminated = true;}

    /* check current execution scope */
    inline coreBool InMainThread   ()const {return (m_iMainThread == SDL_GetCurrentThreadID());}
    inline coreBool InMoveRoutine  ()const {ASSERT(this->InMainThread()) return (m_eCurRoutine == CORE_SYSTEM_ROUTINE_MOVE);}
    inline coreBool InRenderRoutine()const {ASSERT(this->InMainThread()) return (m_eCurRoutine == CORE_SYSTEM_ROUTINE_RENDER);}

    /* get component properties */
    inline       SDL_Window*     GetWindow         ()const                       {return m_pWindow;}
    inline const coreDisplay&    GetDisplayData    ()const                       {return m_aDisplayData[m_iDisplayIndex];}
    inline const coreDisplay&    GetDisplayData    (const coreUintW iID)const    {ASSERT(iID < m_aDisplayData.size()) return m_aDisplayData[iID];}
    inline       coreUintW       GetDisplayCount   ()const                       {return m_aDisplayData.size();}
    inline const coreUint8&      GetDisplayIndex   ()const                       {return m_iDisplayIndex;}
    inline const coreVector2&    GetResolution     ()const                       {return m_vResolution;}
    inline const coreFloat&      GetRefreshRate    ()const                       {return m_fRefreshRate;}
    inline const coreSystemMode& GetMode           ()const                       {return m_eMode;}
    inline const coreDouble&     GetTotalTime      ()const                       {return m_dTotalTime;}
    inline const coreDouble&     GetTotalTimeBefore()const                       {return m_dTotalTimeBefore;}
    inline       coreFloat       GetTotalTimeFloat (const coreDouble dLoop)const {return coreFloat(FMOD(m_dTotalTime, dLoop));}
    inline const coreFloat&      GetTime           ()const                       {return m_fLastTime;}
    inline const coreFloat&      GetTime           (const coreUintW iID)const    {ASSERT(iID < CORE_SYSTEM_TIMES + 1u) return m_afTime     [iID];}
    inline const coreFloat&      GetTimeSpeed      (const coreUintW iID)const    {ASSERT(iID < CORE_SYSTEM_TIMES)      return m_afTimeSpeed[iID];}
    inline const coreUint32&     GetCurFrame       ()const                       {return m_iCurFrame;}
    inline const coreDouble&     GetPerfFrequency  ()const                       {return m_dPerfFrequency;}
    inline const coreUint64&     GetPerfTime       ()const                       {return m_iPerfTime;}
    inline const coreFloat&      GetCanonBase      ()const                       {return m_fCanonBase;}
    inline const coreVector2&    GetCanonSize      ()const                       {return m_vCanonSize;}
    inline const coreFloat&      GetFontFactor     ()const                       {return m_fFontFactor;}
    inline const coreVector2&    GetCoordSize      ()const                       {return m_vCoordSize;}
    inline const coreBool&       GetWinFocusLost   ()const                       {return m_bWinFocusLost;}
    inline const coreBool&       GetWinPosChanged  ()const                       {return m_bWinPosChanged;}
    inline const coreBool&       GetWinSizeChanged ()const                       {return m_bWinSizeChanged;}
    inline const coreBool&       GetWinVisible     ()const                       {return m_bWinVisible;}
    inline const coreBool&       GetWinFocused     ()const                       {return m_bWinFocused;}
    inline const coreBool&       GetTerminated     ()const                       {return m_bTerminated;}


private:
    /* update the event system */
    void __UpdateEvents();

    /* update the main window */
    void __UpdateWindow();

    /* update the high-precision time */
    void __UpdateTime();

    /* apply remaining window adjustments */
    void __FinishWindowSetup();

    /* refresh canonical aspect ratio */
    void __RefreshCanonAspectRatio();

    /* handle displays */
    coreUintW __GetDisplayIndex(const SDL_DisplayID iID)const;
};


#endif /* _CORE_GUARD_SYSTEM_H_ */