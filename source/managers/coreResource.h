///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#pragma once
#ifndef _CORE_GUARD_RESOURCE_H_
#define _CORE_GUARD_RESOURCE_H_

// TODO 3: call OnLoad directly after load instead with delayed function callback ?
// TODO 4: resources exist only within handles, redefine all interfaces
// TODO 3: set textures which are still loaded to default values (default_white.webp, default_normal.webp) "placeholder", as those do not prevent rendering (like models and shaders), and cause flickering (because textures of previous render-calls are used), but how to handle IsLoaded/IsUsable state for situations where components wait on textures, maybe set manually, or use LOAD option
// TODO 3: set resources which could not be found (or loaded) to fallback values
// TODO 3: CORE_OK for non-automatic resource-handle constructor and nullify might be wrong (as it gets marked as successful) (also empty program proxies, but make sure CORE_BUSY will not try to load NULL resource on proxy)
// TODO 5: new async/batch file-read API, collect all resources currently loading, load all their files in parallel (explicit for high-throughput events (startup, restart, level loading)), or maybe LoadDataAsync in coreFile (but multi-threaded ref-counting would be required)
// TODO 4: turn virtual destructor of coreResourceRelation into non-virtual protected
// TODO 3: reduce startup time on persist-mode, by still waiting on all required resources (ref >= 2) but loading everything else async (ref == 1) (this doesn't work for individual persist resources) (not even trying to load !!) (persist resources are the only ones which require Finish() for programs and fonts)
// TODO 3: calling OnUsableOnce and then deleting the handle may crash (same for OnLoadedOnce ?)
// TODO 3: expose CORE_RESOURCE_TYPE_USER user-defined type marker similar to shader variables, but maybe as macro to check for overflows


// ****************************************************************
/* resource definitions */
#define CORE_RESOURCE_INDICES       (4096u)   // max number of concurrent resource indices
#define CORE_RESOURCE_KEEP_LOADED   (64u)     // max number of unreferenced resources to keep in memory
#define CORE_RESOURCE_INDEX_INVALID (0u)      // invalid/unused resource index value

#define CORE_RESOURCE_WAIT_DEFAULT  (1.0f)
#define CORE_RESOURCE_WAIT_STARTUP  ((Core::Config->GetBool(CORE_CONFIG_BASE_PERSISTMODE) || DEFINED(_CORE_SWITCH_)) ? 10.0f : 3.0f)

#define CORE_RESOURCE_CACHED(x)     ([]() {static coreResourceHandle* const A = Core::Manager::Resource->Get(x); ASSERT(A == Core::Manager::Resource->Get(x)) return A;}())

using coreResourceIndex = coreUint16;   // resource index type

enum coreResourceUpdate : coreUint8
{
    CORE_RESOURCE_UPDATE_MANUAL  = 0u,   // updated and managed by the developer
    CORE_RESOURCE_UPDATE_AUTO    = 1u,   // updated automatically by the resource manager
    CORE_RESOURCE_UPDATE_PERSIST = 2u    // loaded on startup and kept in memory
};

enum coreResourceReset : coreBool
{
    CORE_RESOURCE_RESET_EXIT = false,   // invoke shut down routine
    CORE_RESOURCE_RESET_INIT = true     // invoke start up routine
};

enum coreResourceType : coreUint16
{
    CORE_RESOURCE_TYPE_NONE            = 0x0000u,   // without any resource type
    CORE_RESOURCE_TYPE_FAMILY_GRAPHICS = 0x0001u,   // all graphics resources (require OpenGL context)
    CORE_RESOURCE_TYPE_FAMILY_AUDIO    = 0x0002u,   // all audio resources    (require OpenAL context)
    CORE_RESOURCE_TYPE_CLASS_MODEL     = 0x0004u,   // type for coreModel
    CORE_RESOURCE_TYPE_CLASS_TEXTURE   = 0x0008u,   // type for coreTexture
    CORE_RESOURCE_TYPE_CLASS_ANIMATION = 0x0010u,   // type for coreAnimation
    CORE_RESOURCE_TYPE_CLASS_SHADER    = 0x0020u,   // type for coreShader
    CORE_RESOURCE_TYPE_CLASS_PROGRAM   = 0x0040u,   // type for coreProgram
    CORE_RESOURCE_TYPE_CLASS_SOUND     = 0x0080u,   // type for coreSound
    CORE_RESOURCE_TYPE_CLASS_FONT      = 0x0100u,   // type for coreFont
    CORE_RESOURCE_TYPE_EVERYTHING      = 0x7FFFu,   // all resource types      (for comparisons)
    CORE_RESOURCE_TYPE_MODIFIED        = 0x8000u    // only modified resources (for comparisons)
};
ENABLE_BITWISE(coreResourceType)


// ****************************************************************
/* resource interface */
class INTERFACE coreResource
{
protected:
    coreString m_sName;   // resource name from the resource manager


public:
    constexpr coreResource()noexcept : m_sName ("") {}
    virtual ~coreResource() = default;

    ENABLE_COPY(coreResource)

    /* load and unload resource data */
    virtual coreStatus Load(coreFile* pFile) = 0;
    virtual coreStatus Unload()              = 0;

    /* get resource type */
    static constexpr coreResourceType GetResourceType() = delete;

    /* assign resource name */
    inline void AssignName(const coreChar* pcName) {m_sName = pcName;}

    /* get object properties */
    inline const coreChar* GetName()const {return m_sName.c_str();}
};


// ****************************************************************
/* resource dummy class */
class coreResourceDummy final : public coreResource
{
public:
    /* load and unload dummy resource data (without any effect) */
    coreStatus Load(coreFile* pFile)final {return CORE_OK;}
    coreStatus Unload()final              {return CORE_OK;}

    /* get dummy resource type */
    static constexpr coreResourceType GetResourceType() {return CORE_RESOURCE_TYPE_NONE;}
};


// ****************************************************************
/* resource handle class */
class alignas(ALIGNMENT_CACHE) coreResourceHandle final
{
private:
    coreResource* m_pResource;             // handled resource object
    coreFile*     m_pFile;                 // pointer to resource file

    coreString m_sName;                    // identifier of this resource handle
    coreBool   m_bAutomatic : 1;           // updated automatically by the resource manager
    coreBool   m_bPersist   : 1;           // loaded on startup and kept in memory
    coreBool   m_bProxy     : 1;           // resource proxy without own resource
    coreBool   m_bLoad      : 1;           // forwarded loading state
    coreBool   m_bUnload    : 1;           // forwarded unloading state

    coreResourceIndex m_iIndex;            // unique resource index
    coreResourceType  m_eType;             // cached resource type

    coreLock               m_UpdateLock;   // lock to prevent concurrent resource loading
    coreAtomic<coreStatus> m_eStatus;      // current resource status
    coreAtomic<coreUint16> m_iRefCount;    // simple reference-counter

#if defined(_CORE_DEBUG_)
    std::time_t m_iFileTime;               // last write time of resource file
#endif


private:
    coreResourceHandle(coreResource* pResource, coreFile* pFile, const coreChar* pcName, const coreBool bAutomatic, const coreBool bPersist, const coreResourceType eType)noexcept;
    ~coreResourceHandle();


public:
    FRIEND_CLASS(coreResourceManager)
    DISABLE_COPY(coreResourceHandle)

    /* access resource object and status */
    inline coreResource* GetRawResource()const {return m_pResource;}
    inline coreBool      IsAutomatic   ()const {return m_bAutomatic;}
    inline coreBool      IsProxy       ()const {return m_bProxy;}
    inline coreBool      IsSuccessful  ()const {return (m_eStatus == CORE_OK);}
    inline coreBool      IsLoaded      ()const {return (m_eStatus != CORE_BUSY);}
    inline coreBool      IsLoading     ()const {return (!this->IsLoaded() && m_iRefCount);}

    /* control the reference-counter */
    inline void RefIncrease() {if(!m_iRefCount.FetchAdd(1u) && !m_bProxy) m_bLoad = true; ASSERT(m_iRefCount)}
    inline void RefDecrease() {ASSERT(m_iRefCount) if(!m_iRefCount.SubFetch(1u) && !m_bProxy) m_bUnload = true;}

    /* handle resource loading */
    inline coreBool Update () {if(!m_bProxy) {const coreLocker oLocker(&m_UpdateLock); if(this->IsLoading() && !m_bAutomatic)      {m_eStatus = m_pResource->Load(m_pFile); this->__UpdateModified(); return true;}} return false;}
    inline coreBool Reload () {if(!m_bProxy) {const coreLocker oLocker(&m_UpdateLock); m_pResource->Unload(); if(this->IsLoaded()) {m_eStatus = m_pResource->Load(m_pFile); this->__UpdateModified(); return true;}} return false;}
    inline coreBool Nullify() {if(!m_bProxy) {const coreLocker oLocker(&m_UpdateLock); m_pResource->Unload(); if(this->IsLoaded()) {m_eStatus = (m_pFile || m_bAutomatic) ? CORE_BUSY : CORE_OK;      return true;}} return false;}

    /* lock direct resource object access */
    template <typename F> inline void LockResource(F&& nFunction) {const coreLocker oLocker(&m_UpdateLock); nFunction(d_cast<typename TRAIT_ARG_TYPE(F, 0u)>(m_pResource));}   // [](coreResource* OUTPUT pResource) -> void

    /* attach asynchronous callbacks */
    template <typename F> coreThreadToken OnLoadedOnce(F&& nFunction, const coreThreadToken iDependency = CORE_THREAD_TOKEN_INVALID)const;   // [](void) -> void

    /* get object properties */
    inline const coreChar*          GetName    ()const {return m_sName.c_str();}
    inline const coreResourceIndex& GetIndex   ()const {return m_iIndex;}
    inline const coreResourceType&  GetType    ()const {return m_eType;}
    inline       coreStatus         GetStatus  ()const {return m_eStatus;}
    inline       coreUint16         GetRefCount()const {return m_iRefCount;}


private:
    /* handle automatic resource loading */
    inline coreBool __CanAutoUpdate() {if(!m_bProxy) {if(m_UpdateLock.TryLock()) {if(this->IsLoading() && m_bAutomatic) return true; m_UpdateLock.Unlock();}} return false;}
    inline void     __AutoUpdate   () {m_eStatus = m_pResource->Load(m_pFile); this->__UpdateModified(); m_UpdateLock.Unlock();}

    /* handle disk modifications */
    coreBool __CheckModified ()const;
    void     __UpdateModified();
};


// ****************************************************************
/* relation interface */
class INTERFACE coreResourceRelation
{
public:
    coreResourceRelation()noexcept;
    coreResourceRelation(const coreResourceRelation& c)noexcept;
    virtual ~coreResourceRelation();

    FRIEND_CLASS(coreResourceManager)
    CUSTOM_COPY(coreResourceRelation)


private:
    /* reset with the resource manager */
    virtual void __Reset(const coreResourceReset eInit) = 0;

    /* reshape with the resource manager */
    virtual void __Reshape();
};


// ****************************************************************
/* resource manager */
class coreResourceManager final : public coreThread
{
private:
    coreMapStr<coreResourceHandle*> m_apHandle;                            // resource handles

    coreMapStr<coreArchive*> m_apArchive;                                  // archives with resource files
    coreMapStr<coreFile*>    m_apDirectFile;                               // direct resource files

    coreMap<coreResourceHandle*, coreResourceHandle*> m_apProxy;           // resource proxies pointing to foreign handles <proxy, foreign>

    coreSet<coreResourceRelation*> m_apRelation;                           // objects to reset with the resource manager

    coreSet<coreResourceIndex> m_aiUnloadQueue;                            // unreferenced resources waiting to be unloaded

    coreUint16 m_iNumUnmanaged;                                            // current number of unmanaged resource handles

    coreLock m_ResourceLock;                                               // lock to prevent invalid resource handle access
    coreLock m_FileLock;                                                   // lock to prevent invalid resource file access
    coreBool m_bActive;                                                    // current management status

    static coreResourceHandle* s_apHandleTable  [CORE_RESOURCE_INDICES];   // resource handle index table
    static coreResource*       s_apResourceTable[CORE_RESOURCE_INDICES];   // resource object index table (to remove one indirection)
    static coreResourceIndex   s_iTableStart;                              // next index table entry to check


private:
    coreResourceManager()noexcept;
    ~coreResourceManager()final;


public:
    FRIEND_CLASS(Core)
    FRIEND_CLASS(CoreDebug)
    FRIEND_CLASS(coreResourceRelation)
    DISABLE_COPY(coreResourceManager)

    /* update the resource manager */
    void UpdateResources(const coreFloat fBudgetSec = FLT_MAX);
    void UpdateWait     (const coreFloat fWaitSec   = CORE_RESOURCE_WAIT_DEFAULT);
    inline coreBool  IsLoading   ()const {return std::any_of  (m_apHandle.begin(), m_apHandle.end(), [](const coreResourceHandle* pHandle) {return pHandle->IsLoading();});}
    inline coreUintW IsLoadingNum()const {return std::count_if(m_apHandle.begin(), m_apHandle.end(), [](const coreResourceHandle* pHandle) {return pHandle->IsLoading();});}

    /* create and delete resource and resource handle */
    template <typename T, typename... A>                 coreResourceHandle* Load        (const coreHashString& sName, const coreResourceUpdate eUpdate, const coreHashString& sPath, A&&... vArgs);
    template <typename T, typename... A> RETURN_RESTRICT coreResourceHandle* LoadNew     (A&&... vArgs);
    inline                                               coreResourceHandle* LoadProxy   (const coreHashString& sName);
    inline                               RETURN_RESTRICT coreResourceHandle* LoadProxyNew();
    template <typename T>                                void                Free        (coreResourcePtr<T>* OUTPUT pptResourcePtr);

    /* get existing resource handle */
    inline coreResourceHandle* Get   (const coreHashString& sName)const {if(!sName) return NULL; WARN_IF(!m_apHandle.count_bs(sName)) return NULL; return m_apHandle.at_bs(sName);}
    inline coreBool            Exists(const coreHashString& sName)const {return m_apHandle.count_bs(sName);}

    /* retrieve archives and resource files */
    coreArchive* RetrieveArchive(const coreHashString& sPath);
    coreFile*    RetrieveFile   (const coreHashString& sPath);
    coreBool     FileExists     (const coreHashString& sPath)const;
    void         DirectoryScan  (const coreChar* pcPath, const coreChar* pcFilter, coreList<coreString>* OUTPUT pasOutput)const;

    /* point resource proxy to foreign handle */
    void        AssignProxy(coreResourceHandle*   pProxy, coreResourceHandle*   pForeign);
    inline void AssignProxy(coreResourceHandle*   pProxy, const coreHashString& sForeign) {this->AssignProxy(pProxy,            this->Get(sForeign));}
    inline void AssignProxy(const coreHashString& sProxy, coreResourceHandle*   pForeign) {this->AssignProxy(this->Get(sProxy), pForeign);}
    inline void AssignProxy(const coreHashString& sProxy, const coreHashString& sForeign) {this->AssignProxy(this->Get(sProxy), this->Get(sForeign));}

    /* refresh resource proxy */
    void        RefreshProxy(coreResourceHandle*   pProxy);
    inline void RefreshProxy(const coreHashString& sProxy) {this->RefreshProxy(this->Get(sProxy));}

    /* unload all unreferenced resources */
    void ApplyNullify();

    /* reset all resources and relation-objects */
    void Reset(const coreResourceReset eInit, const coreResourceType eType);
    void Reset(const coreResourceType eType);

    /* reshape all resources and relation-objects */
    void Reshape();

    /* manage resource index table */
    static void AllocIndex(coreResourceHandle* OUTPUT pHandle);
    static void FreeIndex (coreResourceHandle* OUTPUT pHandle);
    static inline coreResourceHandle* FetchHandle  (const coreResourceIndex iIndex) {ASSERT(iIndex < CORE_RESOURCE_INDICES) return s_apHandleTable  [iIndex];}
    static inline coreResource*       FetchResource(const coreResourceIndex iIndex) {ASSERT(iIndex < CORE_RESOURCE_INDICES) return s_apResourceTable[iIndex];}


private:
    /* resource thread implementations */
    coreStatus __InitThread()final;
    coreStatus __RunThread ()final;
    void       __ExitThread()final;

    /* load all relevant default resources */
    void __LoadDefault();

    /* bind and unbind relation-objects */
    inline void __BindRelation  (coreResourceRelation* pRelation) {ASSERT(!m_apRelation.count_bs(pRelation)) m_apRelation.insert_bs(pRelation);}
    inline void __UnbindRelation(coreResourceRelation* pRelation) {ASSERT( m_apRelation.count_bs(pRelation)) m_apRelation.erase_bs (pRelation);}
};


// ****************************************************************
/* resource access class */
template <typename T> class coreResourcePtr final
{
private:
    coreResourceIndex m_iIndex;   // resource index


public:
    constexpr coreResourcePtr(std::nullptr_t p = NULL)noexcept;
    coreResourcePtr(coreResourceHandle* pHandle)noexcept;
    coreResourcePtr(const coreResourcePtr& c)noexcept;
    coreResourcePtr(coreResourcePtr&&      m)noexcept;
    ~coreResourcePtr();

    CUSTOM_COPY(coreResourcePtr)

    /* assignment operations */
    coreResourcePtr& operator = (coreResourcePtr o)noexcept;

    /* access resource object and resource handle */
    inline T*                       GetResource()const {return d_cast<T*>(coreResourceManager::FetchResource(m_iIndex));}
    inline coreResourceHandle*      GetHandle  ()const {return coreResourceManager::FetchHandle(m_iIndex);}
    inline const coreResourceIndex& GetIndex   ()const {return m_iIndex;}
    inline explicit operator coreBool          ()const {return m_iIndex != CORE_RESOURCE_INDEX_INVALID;}
    inline T*       operator ->                ()const {return  this->GetResource();}
    inline T&       operator *                 ()const {return *this->GetResource();}

    /* check for usable resource object */
    inline coreBool IsUsable()const {return (m_iIndex != CORE_RESOURCE_INDEX_INVALID) && this->GetHandle()->IsSuccessful();}

    /* attach asynchronous callbacks */
    template <typename F> coreThreadToken OnUsableOnce(F&& nFunction, const coreThreadToken iDependency = CORE_THREAD_TOKEN_INVALID)const;   // [](void) -> void
};


// ****************************************************************
/* dummy resource access type */
using coreDummyPtr = coreResourcePtr<coreResourceDummy>;


// ****************************************************************
/* attach asynchronous callbacks */
template <typename F> coreThreadToken coreResourceHandle::OnLoadedOnce(F&& nFunction, const coreThreadToken iDependency)const
{
    if(this->IsLoaded() && ((iDependency == CORE_THREAD_TOKEN_INVALID) || !Core::Manager::Resource->GetNumFunctions()))
    {
        // call function immediately
        nFunction();
        return CORE_THREAD_TOKEN_INVALID;
    }
    else
    {
        // attach wrapper to the resource thread
        return Core::Manager::Resource->AttachFunction([this, nFunction = std::forward<F>(nFunction)]()
        {
            if(this->IsLoaded())
            {
                // call and remove function when loaded
                nFunction();
                return CORE_OK;
            }
            if(!this->IsLoading())
            {
                // remove function when not loading anymore
                return CORE_OK;
            }
            return CORE_BUSY;
        },
        iDependency);
    }
}


// ****************************************************************
/* create resource and resource handle */
template <typename T, typename... A> coreResourceHandle* coreResourceManager::Load(const coreHashString& sName, const coreResourceUpdate eUpdate, const coreHashString& sPath, A&&... vArgs)
{
    // check for existing resource handle
    if(m_apHandle.count_bs(sName)) return m_apHandle.at_bs(sName);

    // create new resource handle
    coreResourceHandle* pNewHandle = MANAGED_NEW(coreResourceHandle, std::is_same_v<T, coreResourceDummy> ? NULL : new T(std::forward<A>(vArgs)...), sPath ? this->RetrieveFile(sPath) : NULL, sName.GetString(), (eUpdate != CORE_RESOURCE_UPDATE_MANUAL), (eUpdate == CORE_RESOURCE_UPDATE_PERSIST), T::GetResourceType());

    m_ResourceLock.Lock();
    {
        // add resource handle to manager
        m_apHandle.emplace_bs(sName, pNewHandle);
    }
    m_ResourceLock.Unlock();

    return pNewHandle;
}

template <typename T, typename... A> RETURN_RESTRICT coreResourceHandle* coreResourceManager::LoadNew(A&&... vArgs)
{
    // increase number of unmanaged resource handles
    m_iNumUnmanaged += 1u;
    ASSERT(m_iNumUnmanaged)

    // create unique unmanaged resource handle
    return MANAGED_NEW(coreResourceHandle, std::is_same_v<T, coreResourceDummy> ? NULL : new T(std::forward<A>(vArgs)...), NULL, "", false, false, T::GetResourceType());
}

inline coreResourceHandle* coreResourceManager::LoadProxy(const coreHashString& sName)
{
    // check for existing resource proxy
    if(m_apHandle.count_bs(sName))
    {
        ASSERT(m_apProxy.count(m_apHandle.at_bs(sName)))
        return m_apHandle.at_bs(sName);
    }

    // create new resource proxy without own resource
    coreResourceHandle* pNewProxy = this->Load<coreResourceDummy>(sName, CORE_RESOURCE_UPDATE_MANUAL, NULL);

    // mark as resource proxy
    pNewProxy->m_bProxy = true;

    // add resource proxy to manager
    m_apProxy.emplace(pNewProxy, NULL);

    return pNewProxy;
}

inline RETURN_RESTRICT coreResourceHandle* coreResourceManager::LoadProxyNew()
{
    // create unique unmanaged resource proxy without own resource
    coreResourceHandle* pNewProxy = this->LoadNew<coreResourceDummy>();

    // mark as resource proxy
    pNewProxy->m_bProxy = true;

    // add resource proxy to manager
    m_apProxy.emplace(pNewProxy, NULL);

    return pNewProxy;
}


// ****************************************************************
/* delete resource and resource handle */
template <typename T> void coreResourceManager::Free(coreResourcePtr<T>* OUTPUT pptResourcePtr)
{
    ASSERT(pptResourcePtr)

    // retrieve resource handle
    coreResourceHandle* pHandle = pptResourcePtr->GetHandle();
    if(pHandle)
    {
        if(!pHandle->m_sName.empty())
        {
            m_ResourceLock.Lock();
            {
                // remove resource handle from manager
                m_apHandle.erase_bs(pHandle->m_sName.c_str());
            }
            m_ResourceLock.Unlock();
        }
        else
        {
            // decrease number of unmanaged resource handles
            ASSERT(m_iNumUnmanaged)
            m_iNumUnmanaged -= 1u;
        }

        // delete possible resource proxy
        if(m_apProxy.count(pHandle))
        {
            this->AssignProxy(pHandle, NULL);
            m_apProxy.erase(pHandle);
        }

        // wait on possible resource loading
        while(pHandle->m_UpdateLock.IsLocked()) CORE_LOCK_YIELD   // # locked again in destructor

        // delete resource handle
        (*pptResourcePtr) = NULL;
        MANAGED_DELETE(pHandle)
    }
}


// ****************************************************************
/* constructor */
template <typename T> constexpr coreResourcePtr<T>::coreResourcePtr(std::nullptr_t)noexcept
: m_iIndex (CORE_RESOURCE_INDEX_INVALID)
{
}

template <typename T> coreResourcePtr<T>::coreResourcePtr(coreResourceHandle* pHandle)noexcept
: m_iIndex (pHandle ? pHandle->GetIndex() : CORE_RESOURCE_INDEX_INVALID)
{
    if(m_iIndex != CORE_RESOURCE_INDEX_INVALID) pHandle->RefIncrease();
}

template <typename T> coreResourcePtr<T>::coreResourcePtr(const coreResourcePtr& c)noexcept
: m_iIndex (c.m_iIndex)
{
    if(m_iIndex != CORE_RESOURCE_INDEX_INVALID) this->GetHandle()->RefIncrease();
}

template <typename T> coreResourcePtr<T>::coreResourcePtr(coreResourcePtr&& m)noexcept
: m_iIndex (std::exchange(m.m_iIndex, CORE_RESOURCE_INDEX_INVALID))
{
}


// ****************************************************************
/* destructor */
template <typename T> coreResourcePtr<T>::~coreResourcePtr()
{
    if(m_iIndex != CORE_RESOURCE_INDEX_INVALID) this->GetHandle()->RefDecrease();
}


// ****************************************************************
/* assignment operations */
template <typename T> coreResourcePtr<T>& coreResourcePtr<T>::operator = (coreResourcePtr o)noexcept
{
    // swap properties
    std::swap(m_iIndex, o.m_iIndex);

    return *this;
}


// ****************************************************************
/* attach asynchronous callbacks */
template <typename T> template <typename F> coreThreadToken coreResourcePtr<T>::OnUsableOnce(F&& nFunction, const coreThreadToken iDependency)const
{
    WARN_IF(m_iIndex == CORE_RESOURCE_INDEX_INVALID) return CORE_THREAD_TOKEN_INVALID;

    // retrieve resource handle
    const coreResourceHandle* pHandle = this->GetHandle();

    // attach wrapper to the resource handle
    return pHandle->OnLoadedOnce([=, nFunction = std::forward<F>(nFunction)]()
    {
        if(pHandle->IsSuccessful()) nFunction();
    },
    iDependency);
}


// ****************************************************************
/* additional checks */
STATIC_ASSERT((sizeof(coreResourceHandle) <= ALIGNMENT_CACHE) || DEFINED(_CORE_DEBUG_))


#endif /* _CORE_GUARD_RESOURCE_H_ */