///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#pragma once
#ifndef _CORE_GUARD_DATA_H_
#define _CORE_GUARD_DATA_H_

// TODO 3: implement constexpr strright (other str* functions ?)
// TODO 3: add ToChars float precision parameter (+ search for 'PRINT("%f' and 'PRINT("%.')
// TODO 3: add compiled/included Windows SDK version to BuildLibrary string
// TODO 2: implement checks and proper handling for paths exceeding the max length (currently they are truncated and might throw "not enough buffer-space" errors on some APIs)
// TODO 1: handle distinction between user-folder (read+write) and data-folder (read only), for all platforms, and all file+directory functions
// TODO 2: implement locked/scoped temp-string return
// TODO 3: getpwuid_r and getlogin_r
// TODO 3: see if PRINT and wchar-conversion can be used with stack-only buffers (maybe even custom sized (static)), with the same API as now, but avoid alloca
// TODO 4: integral overloads of from_char and to_chars are constexpr (though to_chars uses a temp-string)
// TODO 2: find all functions which are not thread-safe and either change them or add a lock (e.g. nftw)
// TODO 2: improve all the unreliable file and directory checks (sub-paths, separator handling)
// TODO 4: when to use #else or individual platforms? #else for generic solutions, individual even for posix stuff? (though return-value at the bottom needs adjustment)
// TODO 3: posix_fadvise(iFileFrom, 0, iLen, POSIX_FADV_SEQUENTIAL);
// TODO 3: use MemAvailable from proc/meminfo to remove cache memory
// TODO 3: give own heap to ICU (u_setMemoryFunctions)
// TODO 3: read and parse /proc/cpuinfo only once


// ****************************************************************
/* data definitions */
#define CORE_DATA_STRING_NUM (32u)    // number of temp-strings
#define CORE_DATA_STRING_LEN (512u)   // length of each temp-string
#define CORE_DATA_MAX_PATH   (512u)   // maximum supported file-path length

STATIC_ASSERT(CORE_DATA_STRING_LEN >= CORE_DATA_MAX_PATH)

#if defined(_CORE_DEBUG_)
    #define PRINT(...) ([&]() {if(false) std::printf(__VA_ARGS__); return coreData::Print(__VA_ARGS__);}())   // enable format-specifier checking
#else
    #define PRINT(...) (coreData::Print(__VA_ARGS__))
#endif

#if defined(_CORE_DEBUG_)
    #define U8_NEXT_CORE(s,i,l,c) {U8_NEXT(s, i, l, c); ASSERT(((c) >= UCHAR_MIN_VALUE) && ((c) <= UCHAR_MAX_VALUE))}   // enable illegal sequence and string boundary checking
#else
    #define U8_NEXT_CORE(s,i,l,c) {U8_NEXT_UNSAFE(s, i, c); ASSERT(((c) >= UCHAR_MIN_VALUE) && ((c) <= UCHAR_MAX_VALUE))}
#endif

#define TIMEMAP_LOCAL(t) ([](const std::time_t iValue) {static std::tm s_Buffer = {}; return localtime_r(&iValue, &s_Buffer);}(t))
#define TIMEMAP_UTC(t)   ([](const std::time_t iValue) {static std::tm s_Buffer = {}; return gmtime_r   (&iValue, &s_Buffer);}(t))
#define TIMEMAP_CURRENT  (TIMEMAP_LOCAL(std::time(NULL)))

#define TO_UPPER(c)      (coreChar(std::toupper(coreUint8(c))))
#define TO_LOWER(c)      (coreChar(std::tolower(coreUint8(c))))
#define IS_UPPER(c)      (std::isupper(coreUint8(c)))
#define IS_LOWER(c)      (std::islower(coreUint8(c)))

#if defined(_CORE_MSVC_)
    #define strtok_r         strtok_s
    #define localtime_r(a,b) localtime_s(b, a), b
    #define gmtime_r(a,b)    gmtime_s(b, a), b
#endif

enum coreEnumType : coreUint8
{
    CORE_ENUM_TYPE_DEFAULT = 0x00u,   // enumerate simply
    CORE_ENUM_TYPE_TREE    = 0x01u,   // enumerate recursively (children first)
    CORE_ENUM_TYPE_STATS   = 0x02u    // query additional file info
};
ENABLE_BITWISE(coreEnumType)

struct coreFileStats final
{
    coreBool    bDirectory;        // directory state
    coreInt64   iSize;             // file size        (additional)
    std::time_t iLastAccessTime;   // last access time (additional)
    std::time_t iLastWriteTime;    // last write time  (additional)
    std::time_t iCreationTime;     // creation time    (additional)
};

struct coreFileMap final
{
    void*     pData;   // mapped file data
    coreUintW iSize;   // mapped file size
};

enum coreCpuType : coreUint8
{
    CORE_CPU_TYPE_AMD     = 1u,
    CORE_CPU_TYPE_INTEL   = 2u,
    CORE_CPU_TYPE_APPLE   = 3u,
    CORE_CPU_TYPE_UNKNOWN = 0xFFu
};

enum coreGpuType : coreUint8
{
    CORE_GPU_TYPE_AMD     = 1u,
    CORE_GPU_TYPE_NVIDIA  = 2u,
    CORE_GPU_TYPE_INTEL   = 3u,
    CORE_GPU_TYPE_APPLE   = 4u,
    CORE_GPU_TYPE_UNKNOWN = 0xFFu
};

STATIC_ASSERT(sizeof(std::time_t) == 8u)


// ****************************************************************
/* data utility collection */
class INTERFACE coreData final
{
private:
    /* temp-string structure */
    struct alignas(ALIGNMENT_CACHE) coreTempString final
    {
        coreChar  aacData[CORE_DATA_STRING_NUM][CORE_DATA_STRING_LEN];   // aligned temp-string buffer
        coreUintW iCurrent;                                              // current temp-string
    };

    /* internal types */
    using coreEnumFunc = void (*) (const coreChar*, const coreFileStats&, void*);


private:
    static THREAD_LOCAL coreTempString s_TempString;           // thread-local temp-string container

    static coreMapStrFull<const coreChar*> s_apcCommandLine;   // parsed command line arguments
    static coreString                      s_sUserFolder;      // selected user folder

    static ZSTD_CCtx* s_pCompressContext;                      // reusable compression context
    static ZSTD_DCtx* s_pDecompressContext;                    // reusable decompression context
    static coreLock   s_CompressLock;                          // compression context lock
    static coreLock   s_DecompressLock;                        // decompression context lock

    static UCaseMap* s_pCaseMap;                               // ICU case mapping function service object


public:
    DISABLE_CONSTRUCTION(coreData)

    /* create formatted string */
    static coreInt32 PrintBase (coreChar* OUTPUT pcOutput, const coreInt32 iOutputSize, SDL_PRINTF_FORMAT_STRING const coreChar* pcFormat, ...)           SDL_PRINTF_VARARG_FUNC (3);
    static coreInt32 PrintBaseV(coreChar* OUTPUT pcOutput, const coreInt32 iOutputSize, SDL_PRINTF_FORMAT_STRING const coreChar* pcFormat, va_list oArgs) SDL_PRINTF_VARARG_FUNCV(3);
    template <typename... A> static RETURN_RESTRICT const coreChar* Print(const coreChar* pcFormat, A&&... vArgs);
    static constexpr                RETURN_RESTRICT const coreChar* Print(const coreChar* pcFormat) {return pcFormat;}

    /* convert between trivial value and string */
    template <typename T, typename... A> static const coreChar* ToChars  (const T tValue,                                 A&&... vArgs);
    template <typename T, typename... A> static T               FromChars(const coreChar* pcBegin, const coreChar* pcEnd, A&&... vArgs);

    /* get application properties */
    static              coreUint32 ProcessID    ();
    static              coreUint64 ProcessMemory();
    static        const coreChar*  ProcessPath  ();
    static inline const coreChar*  ProcessName  () {return coreData::StrFilename (coreData::ProcessPath());}
    static inline const coreChar*  ProcessDir   () {return coreData::StrDirectory(coreData::ProcessPath());}

    /* get operating system properties */
    static       coreBool    SystemMemory    (coreUint64* OUTPUT piAvailable, coreUint64* OUTPUT piTotal);
    static       coreBool    SystemSpace     (coreUint64* OUTPUT piAvailable, coreUint64* OUTPUT piTotal);
    static const coreChar*   SystemOsName    ();
    static       coreUint32  SystemUserID    ();
    static const coreChar*   SystemUserName  ();
    static const coreChar*   SystemHostName  ();
    static const coreChar*   SystemCpuVendor ();
    static const coreChar*   SystemCpuBrand  ();
    static       coreCpuType SystemCpuType   ();
    static       coreUint32  SystemCpuCores  ();
    static const coreChar*   SystemDirAppData();
    static const coreChar*   SystemDirTemp   ();

    /* get build properties */
    static const coreChar* BuildCompiler  ();
    static const coreChar* BuildLibraryC  ();
    static const coreChar* BuildLibraryCpp();

    /* detect special conditions */
    static coreBool DetectDebugger     ();
    static coreBool DetectRemoteSession();
    static coreBool DetectMobile       ();
    static coreBool DetectRenderDoc    ();
    static coreBool DetectSteamDeck    ();
    static coreBool DetectX11          ();
    static coreBool DetectWayland      ();
    static coreBool DetectGamescope    ();
    static coreBool DetectWine         ();

    /* control current working directory */
    static coreStatus      SetCurDir(const coreChar* pcPath);
    static const coreChar* GetCurDir();

    /* control command line arguments */
    static void            LogCommandLine();
    static void            SetCommandLine(const coreInt32 iArgc, const coreChar* const* ppcArgv);
    static const coreChar* GetCommandLine(const coreHashString& sArgument);

    /* control environment variables */
    static void            LogEnvironment();
    static coreStatus      SetEnvironment(const coreChar* pcName, const coreChar* pcValue);
    static const coreChar* GetEnvironment(const coreChar* pcName);

    /* control default folders */
    static void            InitDefaultFolders();
    static const coreChar* UserFolderShared  (const coreChar* pcPath);
    static const coreChar* UserFolderPrivate (const coreChar* pcPath);

    /* handle dynamic libraries */
    static coreBool   TestLibrary (const coreChar* pcName);
    static void*      OpenLibrary (const coreChar* pcName);
    static coreStatus CloseLibrary(void* pLibrary);
    static void*      GetAddress  (void* pLibrary, const coreChar* pcName);

    /* handle dynamic memory */
    static                 void* HeapCreate (const coreBool bThreadSafe);
    static                 void  HeapDestroy(void* pHeap);
    static RETURN_RESTRICT void* HeapMalloc (void* pHeap, const coreUintW iSize);
    static RETURN_RESTRICT void* HeapCalloc (void* pHeap, const coreUintW iNum, const coreUintW iSize);
    static                 void  HeapRealloc(void* pHeap, void** OUTPUT ppPointer, const coreUintW iSize);
    static                 void  HeapFree   (void* pHeap, void** OUTPUT ppPointer);

    /* handle physical files and directories */
    static std::FILE*    FileOpen         (const coreChar* pcPath, const coreChar* pcMode);
    static coreBool      FileExists       (const coreChar* pcPath);
    static coreInt64     FileSize         (const coreChar* pcPath);
    static coreFileStats FileStats        (const coreChar* pcPath);
    static coreStatus    FileCopy         (const coreChar* pcFrom, const coreChar* pcTo);
    static coreStatus    FileMove         (const coreChar* pcFrom, const coreChar* pcTo);
    static coreStatus    FileDelete       (const coreChar* pcPath);
    static coreStatus    FileMap          (const coreChar* pcPath, const coreInt64 iOffset, const coreInt64 iLength, coreFileMap* OUTPUT pMap);
    static coreStatus    FileUnmap        (const coreFileMap* pMap);
    static coreBool      DirectoryExists  (const coreChar* pcPath);
    static coreBool      DirectoryWritable(const coreChar* pcPath);
    static coreStatus    DirectoryCopy    (const coreChar* pcFrom, const coreChar* pcTo);
    static coreStatus    DirectoryMove    (const coreChar* pcFrom, const coreChar* pcTo);
    static coreStatus    DirectoryDelete  (const coreChar* pcPath, const coreBool bWithContent);
    static coreStatus    DirectoryCreate  (const coreChar* pcPath);
    static coreStatus    DirectoryScan    (const coreChar* pcPath, const coreChar* pcFilter, coreList<coreString>* OUTPUT pasOutput);
    static coreStatus    DirectoryScanTree(const coreChar* pcPath, const coreChar* pcFilter, coreList<coreString>* OUTPUT pasOutput);
    static coreStatus    DirectoryEnum    (const coreChar* pcPath, const coreChar* pcFilter, const coreEnumType eEnumType, void* pEnumData, const coreEnumFunc nEnumFunc);   // [](const coreChar* pcPath, const coreFileStats& oStats, void* pData) -> void
    static coreStatus    SymlinkCreate    (const coreChar* pcPath, const coreChar* pcTarget);

    /* check for system errors */
    static coreBool CheckLastError();

    /* retrieve date and time */
    static        void            DateTimeValue (coreUint16* OUTPUT piYea, coreUint16* OUTPUT piMon, coreUint16* OUTPUT piDay, coreUint16* OUTPUT piHou, coreUint16* OUTPUT piMin, coreUint16* OUTPUT piSec, const std::tm* pTimeMap = TIMEMAP_CURRENT);
    static        const coreChar* DateTimePrint (const coreChar* pcFormat, const std::tm* pTimeMap = TIMEMAP_CURRENT);
    static inline const coreChar* DateTimeString(const std::tm* pTimeMap = TIMEMAP_CURRENT) {return coreData::DateTimePrint("%Y-%m-%d %H:%M:%S", pTimeMap);}
    static inline const coreChar* DateString    (const std::tm* pTimeMap = TIMEMAP_CURRENT) {return coreData::DateTimePrint("%Y-%m-%d",          pTimeMap);}
    static inline const coreChar* TimeString    (const std::tm* pTimeMap = TIMEMAP_CURRENT) {return coreData::DateTimePrint("%H:%M:%S",          pTimeMap);}

    /* compress and decompress data */
    static coreBool   IsCompressed(const coreByte* pInput, const coreUint32 iInputSize);
    static coreStatus Compress    (const coreByte* pInput, const coreUint32 iInputSize, coreByte** OUTPUT ppOutput, coreUint32* OUTPUT piOutputSize, const coreInt32  iLevel = ZSTD_CLEVEL_DEFAULT);
    static coreStatus Compress    (const coreByte* pInput, const coreUint32 iInputSize, coreByte*  OUTPUT pOutput,  coreUint32* OUTPUT piOutputSize, const coreInt32  iLevel = ZSTD_CLEVEL_DEFAULT);
    static coreStatus Decompress  (const coreByte* pInput, const coreUint32 iInputSize, coreByte** OUTPUT ppOutput, coreUint32* OUTPUT piOutputSize, const coreUint32 iLimit = UINT32_MAX);
    static coreStatus Decompress  (const coreByte* pInput, const coreUint32 iInputSize, coreByte*  OUTPUT pOutput,  coreUint32* OUTPUT piOutputSize);
    static void       Scramble    (coreByte* OUTPUT pData, const coreUintW iSize, const coreUint64 iKey = 0u);
    static void       Unscramble  (coreByte* OUTPUT pData, const coreUintW iSize, const coreUint64 iKey = 0u);

    /* get compile-time type information */
    template <typename T> static const     coreChar*  TypeName();
    template <typename T> static constexpr coreUint32 TypeId();

    /* operate with string data */
    template <typename F> static const coreChar* StrProcess     (const coreChar* pcInput,                              F&& nFunction);   // [](const coreChar cChar)   -> coreChar
    template <typename F> static void            StrForEachToken(const coreChar* pcInput, const coreChar* pcDelimiter, F&& nFunction);   // [](coreChar*      pcToken) -> void
    static inline       coreBool  StrCmpLike    (const coreChar* s, const coreChar* t) {ASSERT(s && t)  return ((*t) == '*') ? StrCmpLike(s, t+1u) || ((*s) && StrCmpLike(s+1u, t)) : (*s) ? (((*t) == '?') || (TO_LOWER(*s) == TO_LOWER(*t))) && StrCmpLike(s+1u, t+1u) : !(*t);}
    static inline const coreChar* StrToUpper    (const coreChar* pcInput)              {ASSERT(pcInput) return coreData::StrProcess(pcInput, [](const coreChar c) {return TO_UPPER(c);});}
    static inline const coreChar* StrToLower    (const coreChar* pcInput)              {ASSERT(pcInput) return coreData::StrProcess(pcInput, [](const coreChar c) {return TO_LOWER(c);});}
    static inline       coreBool  StrIsUpper    (const coreChar* pcInput)              {ASSERT(pcInput) while(*pcInput) if(IS_LOWER(*(pcInput++))) return false; return true;}
    static inline       coreBool  StrIsLower    (const coreChar* pcInput)              {ASSERT(pcInput) while(*pcInput) if(IS_UPPER(*(pcInput++))) return false; return true;}
    static const coreChar*        StrToUpperUTF8(const coreChar* pcInput);
    static const coreChar*        StrToLowerUTF8(const coreChar* pcInput);
    static       coreBool         StrIsUpperUTF8(const coreChar* pcInput);
    static       coreBool         StrIsLowerUTF8(const coreChar* pcInput);
    static const coreChar*        StrLeft       (const coreChar* pcInput, const coreUintW iNum);
    static const coreChar*        StrLeftRev    (const coreChar* pcInput, const coreUintW iNum);
    static const coreChar*        StrRight      (const coreChar* pcInput, const coreUintW iNum);
    static const coreChar*        StrRightRev   (const coreChar* pcInput, const coreUintW iNum);
    static const coreChar*        StrFilename   (const coreChar* pcInput, const coreBool bExtension = true);
    static const coreChar*        StrDirectory  (const coreChar* pcInput);
    static const coreChar*        StrExtension  (const coreChar* pcInput);
    static       corePoint3U8     StrVersion    (const coreChar* pcInput);
    static       coreUintW        StrCopy       (coreChar* OUTPUT pcOutput, const coreUintW iOutputSize, const coreChar* pcInput, const coreUintW iNum = SIZE_MAX);

    /* operate with containers and arrays */
    template <typename T>             static inline    void      RangeShuffle   (const T tBegin, const T tEnd, coreRand* OUTPUT pRand = Core::Rand) {for(coreUintW i = tEnd - tBegin; i-- > 1u; ) std::swap(tBegin[i], tBegin[pRand->Uint(i)]);}
    template <typename T, typename S> static constexpr T         RangeClosest   (const T tBegin, const T tEnd, const S& tValue)                     {return (std::min_element(tBegin, tEnd, [&](const S& A, const S& B) {return (ABS(A - tValue) < ABS(B - tValue));}));}
    template <typename T, typename S> static constexpr coreBool  RangeContains  (const T tBegin, const T tEnd, const S& tValue)                     {return (std::find   (tBegin, tEnd, tValue)                     != tEnd);}
    template <typename T, typename F> static constexpr coreBool  RangeContainsIf(const T tBegin, const T tEnd, F&&      nFunction)                  {return (std::find_if(tBegin, tEnd, std::forward<F>(nFunction)) != tEnd);}
    template <typename T, typename S> static constexpr coreUintW RangeIndex     (const T tBegin, const T tEnd, const S& tValue)                     {return (std::find   (tBegin, tEnd, tValue)                     - tBegin);}
    template <typename T, typename F> static constexpr coreUintW RangeIndexIf   (const T tBegin, const T tEnd, F&&      nFunction)                  {return (std::find_if(tBegin, tEnd, std::forward<F>(nFunction)) - tBegin);}


private:
    /* access next temp-string */
    static RETURN_RESTRICT coreChar*  __NextTempString();
    static RETURN_RESTRICT coreWchar* __NextTempStringWide();

    /* prepare path for system directory */
    static const coreChar* __PrepareSystemDir(const coreChar* pcPath);

    /* transform between 8-bit ANSI and 16-bit Unicode (for Windows API) */
    static const coreWchar* __ToWideChar(const coreChar*  pcText);
    static const coreChar*  __ToAnsiChar(const coreWchar* pcText);

    /* transform to fully normalized path (for Windows API) */
    static const coreWchar* __ToNormalizedPath(const coreChar* pcPath);

    /* read all possible file data */
    static coreBool __FileReadAll(const coreChar* pcPath, coreChar* OUTPUT pcData, const coreUintW iSize);

    /* initialize ICU library */
    static void __SetupICU();

    /* get memory mapping alignment */
    static coreUintW __GetMapAlign();
};


// ****************************************************************
/* create formatted string */
template <typename... A> RETURN_RESTRICT const coreChar* coreData::Print(const coreChar* pcFormat, A&&... vArgs)
{
    coreChar* pcString = coreData::__NextTempString();

    // forward arguments and assemble string
    const coreUint32 iReturn = coreData::PrintBase(pcString, CORE_DATA_STRING_LEN, pcFormat, std::forward<A>(vArgs)...);
    ASSERT(iReturn < CORE_DATA_STRING_LEN)

    return pcString;
}


// ****************************************************************
/* convert trivial value to string */
template <typename T, typename... A> const coreChar* coreData::ToChars(const T tValue, A&&... vArgs)
{
    coreChar* pcString = coreData::__NextTempString();

    // use high-performance conversion
    const std::to_chars_result oResult = std::to_chars(pcString, pcString + CORE_DATA_STRING_LEN - 1u, tValue, std::forward<A>(vArgs)...);
    WARN_IF(oResult.ec != std::errc()) return "";

    // always null-terminate
    (*oResult.ptr) = '\0';

    return pcString;
}

#if defined(_CORE_MACOS_) && (MAC_OS_X_VERSION_MIN_REQUIRED < MAC_OS_X_VERSION_10_15)
    template <> inline const coreChar* coreData::ToChars(const coreInt16  tValue) {return PRINT("%d",  tValue);}
    template <> inline const coreChar* coreData::ToChars(const coreInt32  tValue) {return PRINT("%d",  tValue);}
    template <> inline const coreChar* coreData::ToChars(const coreUint16 tValue) {return PRINT("%u",  tValue);}
    template <> inline const coreChar* coreData::ToChars(const coreUint32 tValue) {return PRINT("%u",  tValue);}
    template <> inline const coreChar* coreData::ToChars(const coreUintW  tValue) {return PRINT("%zu", tValue);}
    template <> inline const coreChar* coreData::ToChars(const coreFloat  tValue) {return PRINT("%f",  tValue);}
#endif


// ****************************************************************
/* convert string to trivial value */
template <typename T, typename... A> T coreData::FromChars(const coreChar* pcBegin, const coreChar* pcEnd, A&&... vArgs)
{
    ASSERT(pcBegin && pcEnd)

    T tValue;

    // use high-performance conversion
    const std::from_chars_result oResult = std::from_chars(pcBegin, pcEnd, tValue, std::forward<A>(vArgs)...);
    WARN_IF(oResult.ec != std::errc()) return T(0);

    return tValue;
}

#if defined(_CORE_MACOS_) || defined(_CORE_EMSCRIPTEN_) || defined(_CORE_SWITCH_)
    template <> inline coreFloat coreData::FromChars(const coreChar* pcBegin, const coreChar* pcEnd) {ASSERT(pcBegin && pcEnd) return coreFloat(std::atof(pcBegin));}
#endif


// ****************************************************************
/* get compile-time type name (with run-time extraction) */
template <typename T> const coreChar* coreData::TypeName()
{
    coreChar* pcString = coreData::__NextTempString();

#if defined(_CORE_MSVC_)

    // analyze function signature (const char* __cdecl coreData::TypeName<int>(void))
    static const coreChar* s_pcBase = __FUNCSIG__;
    static const coreChar* s_pcFrom = std::strchr (s_pcBase, '<') + 1u; WARN_IF(s_pcFrom - 1u == NULL) return "";
    static const coreChar* s_pcTo   = std::strrchr(s_pcFrom, '>');      WARN_IF(s_pcTo        == NULL) return "";

#elif defined(_CORE_GCC_) || defined(_CORE_CLANG_)

    // analyze function signature (const char* coreData::TypeName() [with T = int])
    static const coreChar* s_pcBase = __PRETTY_FUNCTION__;
    static const coreChar* s_pcFrom = std::strchr (s_pcBase, '=') + 2u; WARN_IF(s_pcFrom - 2u == NULL) return "";
    static const coreChar* s_pcTo   = std::strrchr(s_pcFrom, ']');      WARN_IF(s_pcTo        == NULL) return "";

#endif

    // calculate name length
    static const coreUintW s_iLen = MIN(coreUintW(s_pcTo - s_pcFrom), CORE_DATA_STRING_LEN - 1u);

    // extract name from the function signature
    std::memcpy(pcString, s_pcFrom, s_iLen);
    pcString[s_iLen] = '\0';

    return pcString;
}


// ****************************************************************
/* get compile-time type identifier (not deterministic) */
template <typename T> constexpr coreUint32 coreData::TypeId()
{
#if defined(_CORE_MSVC_)

    return FORCE_COMPILE_TIME(coreHashXXH32(__FUNCDNAME__));

#elif defined(_CORE_GCC_) || defined(_CORE_CLANG_)

    return FORCE_COMPILE_TIME(coreHashXXH32(__PRETTY_FUNCTION__));

#endif
}


// ****************************************************************
/* process string with custom sub-function */
template <typename F> const coreChar* coreData::StrProcess(const coreChar* pcInput, F&& nFunction)
{
    ASSERT(pcInput)

    coreChar* pcString = coreData::__NextTempString();
    coreChar* pcCursor = pcString;

    // define max string position
    const coreChar* pcEnd = pcInput + CORE_DATA_STRING_LEN - 1u;
    ASSERT(coreStrLen(pcInput) < CORE_DATA_STRING_LEN)

    // process all characters individually
    for(; ((*pcInput) != '\0') && (pcInput != pcEnd); ++pcCursor, ++pcInput)
        (*pcCursor) = nFunction(*pcInput);
    (*pcCursor) = '\0';

    return pcString;
}


// ****************************************************************
/* call function for each valid string token */
template <typename F> void coreData::StrForEachToken(const coreChar* pcInput, const coreChar* pcDelimiter, F&& nFunction)
{
    ASSERT(pcInput && pcDelimiter)

    coreChar  acString[1024];
    coreChar* pcContext = NULL;

    // make local copy
    coreData::StrCopy(acString, ARRAY_SIZE(acString), pcInput);

    // tokenize string and forward to function
    coreChar* pcToken = strtok_r(acString, pcDelimiter, &pcContext);
    while(pcToken != NULL)
    {
        nFunction(pcToken);
        pcToken = strtok_r(NULL, pcDelimiter, &pcContext);
    }
}


#endif /* _CORE_GUARD_DATA_H_ */