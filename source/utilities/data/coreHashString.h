///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#pragma once
#ifndef _CORE_GUARD_HASHSTRING_H_
#define _CORE_GUARD_HASHSTRING_H_

// TODO 3: add debug-logging to catch global hash-collisions (currently only in map-container)
// TODO 3: get constexpr evaluation in implicit contructors working on MSVC (and GCC) (>90% of all hash-strings benefit from compile-time hashing)
// TODO 4: expose coreUint32 for only the hash as new typedef
// TODO 4: get rid of stbsp_snprintf and use coreData::PrintBase somehow (but include ordering is problematic)
// TODO 4: should not use const references for hash-string function parameters anymore


// ****************************************************************
/* hash-string definitions */
#define CORE_HASHSTRING_FUNC        coreHashXXH32                                             // default hash-string hashing function
#define CORE_HASHSTRING_LIST(s,n,v) static const coreHashStringList<n, coreStrLen(s)> v(s);   // create static hash-string list

extern "C" coreInt32 stbsp_snprintf(coreChar* __restrict pcBuffer, const coreInt32 iCount, const coreChar* pcFormat, ...);


// ****************************************************************
/* hash-string class */
class coreHashString final
{
private:
    coreUint32      m_iHash;      // calculated hash-value
    const coreChar* m_pcString;   // original string


public:
    constexpr coreHashString(const coreChar* pcString = NULL)noexcept;

    ENABLE_COPY(coreHashString)

    /* access hash-value directly */
    constexpr operator coreUint32 ()const {return m_iHash;}

    /* get object properties */
    constexpr const coreUint32& GetHash  ()const {return m_iHash;}
    constexpr const coreChar*   GetString()const {return m_pcString;}
};


// ****************************************************************
/* hash-string list class */
template <coreUintW iNum, coreUintW iLength> class coreHashStringList final
{
private:
    coreChar       m_aacCharArray[iNum][iLength];   // base string buffer
    coreHashString m_asHashString[iNum];            // hash-strings


public:
    explicit coreHashStringList(const coreChar* pcString)noexcept;

    DISABLE_COPY(coreHashStringList)
    DISABLE_HEAP

    /* access hash-string */
    constexpr const coreHashString& operator [] (const coreUintW iIndex)const {ASSERT(iIndex < iNum) return m_asHashString[iIndex];}
};


// ****************************************************************
/* constructor */
constexpr coreHashString::coreHashString(const coreChar* pcString)noexcept
: m_iHash    (pcString ? CORE_HASHSTRING_FUNC(pcString) : 0u)
, m_pcString (pcString)
{
}


// ****************************************************************
/* constructor */
template <coreUintW iNum, coreUintW iLength> inline coreHashStringList<iNum, iLength>::coreHashStringList(const coreChar* pcString)noexcept
: m_aacCharArray {}
, m_asHashString {}
{
    ASSERT(std::strstr(pcString, "%zu"))

    // assemble numbered base strings and convert to hash-strings
    for(coreUintW i = 0u; i < iNum; ++i)
    {
        WARN_IF(coreUintW(stbsp_snprintf(m_aacCharArray[i], iLength, pcString, i)) >= iLength) {}
        m_asHashString[i] = m_aacCharArray[i];
    }
}


#endif /* _CORE_GUARD_HASHSTRING_H_ */