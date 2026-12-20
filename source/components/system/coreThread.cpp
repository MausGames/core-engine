///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#include "Core.h"


// ****************************************************************
/* constructor */
coreThread::coreThread(const coreChar* pcName, const coreUint32 iStackSize)noexcept
: m_pThread      (NULL)
, m_sName        (pcName)
, m_iStackSize   (iStackSize)
, m_fFrequency   (0.0f)
, m_bActive      (false)
, m_anFuncNew    {}
, m_anFuncActive {}
, m_iFuncNum     (0u)
, m_LockNew      ()
, m_LockActive   ()
, m_iTokenCount  (0u)
{
}


// ****************************************************************
/* destructor */
coreThread::~coreThread()
{
    // kill the thread
    this->KillThread();

    // clear memory
    m_anFuncNew   .clear();
    m_anFuncActive.clear();
}


// ****************************************************************
/* start the thread */
SDL_Thread* coreThread::StartThread()
{
#if !defined(_CORE_SINGLE_)

    if(!m_pThread)
    {
        // reset thread status
        m_bActive = true;

        // set function properties
        coreProperties oProps;
        SDL_SetPointerProperty(oProps, SDL_PROP_THREAD_CREATE_ENTRY_FUNCTION_POINTER, r_cast<void*>(coreThreadMain));
        SDL_SetPointerProperty(oProps, SDL_PROP_THREAD_CREATE_USERDATA_POINTER,       this);
        SDL_SetStringProperty (oProps, SDL_PROP_THREAD_CREATE_NAME_STRING,            m_sName.c_str());
        SDL_SetNumberProperty (oProps, SDL_PROP_THREAD_CREATE_STACKSIZE_NUMBER,       m_iStackSize);

        // create thread object
        m_pThread = SDL_CreateThreadWithProperties(oProps);
        WARN_IF(!m_pThread)
        {
            Core::Log->Warning("Thread (%s) could not be started (SDL: %s)", m_sName.c_str(), SDL_GetError());
            m_bActive = false;
        }

        ASSERT(SDL_GetThreadState(m_pThread) == SDL_THREAD_ALIVE)
    }

#endif

    return m_pThread;
}


// ****************************************************************
/* kill the thread */
void coreThread::KillThread()
{
#if !defined(_CORE_SINGLE_)

    if(m_pThread)
    {
        // signal thread to shut down
        m_bActive = false;

        // wait for thread to finish
        SDL_WaitThread(m_pThread, NULL);
        m_pThread = NULL;
    }

#endif
}


// ****************************************************************
/* detach custom function */
coreBool coreThread::DetachFunction(const coreThreadToken iToken)
{
    if(iToken == CORE_THREAD_TOKEN_INVALID) return false;

    if(!m_anFuncNew.empty())
    {
        const coreLocker oLocker(&m_LockNew);

        // search through new custom functions
        FOR_EACH(it, m_anFuncNew)
        {
            if(it->iToken == iToken)
            {
                // remove function from list
                m_anFuncNew.erase(it);
                this->__FuncDecrease();

                return true;
            }
        }
    }

    if(!m_anFuncActive.empty())
    {
        const coreLocker oLocker(&m_LockActive);

        // search through active custom functions
        FOR_EACH(it, m_anFuncActive)
        {
            if(it->iToken == iToken)
            {
                // remove function from list
                m_anFuncActive.erase(it);
                this->__FuncDecrease();

                return true;
            }
        }
    }

    return false;
}


// ****************************************************************
/* call and manage custom functions */
void coreThread::UpdateFunctions()
{
    const coreLocker oLocker(&m_LockActive);

    if(!m_anFuncNew.empty())
    {
        const coreLocker oLocker2(&m_LockNew);

        // collect new custom functions
        FOR_EACH(it, m_anFuncNew) m_anFuncActive.push_back(std::move(*it));
        m_anFuncNew.clear();
    }

    // loop trough all functions
    FOR_EACH_DYN(it, m_anFuncActive)
    {
        // execute only after dependency finished
        if((it->iDependency != CORE_THREAD_TOKEN_INVALID) && std::any_of(m_anFuncActive.begin(), it, [&](const coreCustomFunc& A) {return (A.iToken == it->iDependency);})) continue;

        // call function and remove when finished
        if(it->nFunction() == CORE_BUSY) {DYN_KEEP  (it, m_anFuncActive)}
                                    else {DYN_REMOVE(it, m_anFuncActive) this->__FuncDecrease();}
    }
}


// ****************************************************************
/* execute the thread */
coreStatus coreThread::__Main()
{
#if !defined(_CORE_SINGLE_)

    coreUint64 iBeforeTime = 0u;
    coreUint64 iAfterTime  = 0u;   // first iteration does not wait
    coreDouble dWait       = 0.0;

    // call init-routine
    Core::Log->Info("Thread (%s, %04lX) started", m_sName.c_str(), SDL_GetCurrentThreadID());
    coreStatus eReturn = this->__InitThread();

    // cache time coefficient (# also to handle engine reset)
    const coreDouble dPerfFrequency = Core::System->GetPerfFrequency();
    ASSERT(dPerfFrequency)

    // begin main-loop
    while(eReturn == CORE_OK)
    {
        if(m_fFrequency)
        {
            // handle thread-overhead
            iBeforeTime = SDL_GetPerformanceCounter();
            dWait      -= coreDouble(iBeforeTime - iAfterTime) / dPerfFrequency;

            // wait for next iteration
            dWait = MAX0(dWait + (1.0 / coreDouble(m_fFrequency)));
            SDL_DelayNS(coreUint64(dWait * 1.0e09));

            // handle waiting-overhead
            iAfterTime = SDL_GetPerformanceCounter();
            dWait     -= coreDouble(iAfterTime - iBeforeTime) / dPerfFrequency;
        }
        else
        {
            // always yield
            CORE_LOCK_YIELD
        }

        // check for shut down
        if(!m_bActive) break;

        // call and manage custom functions
        this->UpdateFunctions();

        // call run-routine
        eReturn = this->__RunThread();
    }

    // call exit-routine
    this->__ExitThread();
    Core::Log->Info("Thread (%s, %04lX, exit code %d) finished", m_sName.c_str(), SDL_GetCurrentThreadID(), eReturn);

    m_bActive = false;
    return eReturn;

#else

    return CORE_ERROR_SYSTEM;

#endif
}


// ****************************************************************
/* entry-point function */
coreInt32 SDLCALL coreThreadMain(void* pData)
{
    // retrieve thread object
    coreThread* pThread = s_cast<coreThread*>(pData);

    // set floating-point behavior
    coreMath::ControlExceptions(true);
    coreMath::EnableRoundToNearest();
    coreMath::DisableDenormals();

    // execute the thread
    return pThread->__Main();
}