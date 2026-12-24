///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#pragma once
#ifndef _CORE_GUARD_RAND_H_
#define _CORE_GUARD_RAND_H_

// TODO 4: add assertions ?, (min <= max) (though Int violates this when forwarding to Uint) (Float is bi-directional) (actually wrap-around is intended), (0.0f <= chance <= 1.0f)
// TODO 4: use coreData::RangeShuffle for __Shuffle (but include ordering is problematic)

// NOTE: LCG 32/15 {m_iSeed = 214013u * m_iSeed + 2531011u; return (m_iSeed >> 16u) & 0x7FFFu;}


// ****************************************************************
/* random number definitions */
#define CORE_RAND_MAX         (0xFFFFFFFFu)                                                // max raw random number (32 bit)
#define CORE_RAND_SEED        (DEFINED(_CORE_DEBUG_) ? 0u : SDL_GetPerformanceCounter())   // use current time to seed the generator (but not in debug mode)
#define CORE_RAND_SEED_ALWAYS (SDL_GetPerformanceCounter())                                // always use current time to seed the generator

#define CORE_RAND_RUNTIME     (coreUint32(SDL_GetPerformanceCounter() & 0xFFFFFFFFu))
#define CORE_RAND_COMPILE     (FORCE_COMPILE_TIME(coreHashXXH32(__DATE__ __TIME__)))


// ****************************************************************
/* random number class */
class coreRand final
{
private:
    coreUint64 m_iSeed;   // current seed value (state)


public:
    constexpr explicit coreRand(const coreUint64 iSeed = CORE_RAND_SEED)noexcept : m_iSeed (iSeed) {}

    ENABLE_COPY(coreRand)

    /* generate raw random number */
    constexpr coreUint32 Raw();

    /* generate bounded random number */
    constexpr coreInt32  Int  (const coreInt32  iMax)                        {return coreInt32(this->Uint(iMax));}                                    // min = 0, wrap-around on negative input
    constexpr coreInt32  Int  (const coreInt32  iMin, const coreInt32  iMax) {return coreInt32(this->Uint(iMin, iMax));}
    constexpr coreUint32 Uint (const coreUint32 iMax)                        {return this->Raw() % (iMax        + 1u);}                               // min = 0u
    constexpr coreUint32 Uint (const coreUint32 iMin, const coreUint32 iMax) {return this->Raw() % (iMax - iMin + 1u) + iMin;}
    constexpr coreFloat  Float(const coreFloat  fMax)                        {return (coreFloat(this->Raw()) / coreFloat(CORE_RAND_MAX)) * (fMax);}   // min = 0.0f
    constexpr coreFloat  Float(const coreFloat  fMin, const coreFloat  fMax) {return (coreFloat(this->Raw()) / coreFloat(CORE_RAND_MAX)) * (fMax - fMin) + fMin;}
    constexpr coreBool   Bool ()                                             {return (this->Raw() & 0x01u);}
    constexpr coreBool   Bool (const coreFloat fChance)                      {return (this->Float(1.0f - EPSILON) < fChance);}

    /* set object properties */
    constexpr void SetSeed     (const coreUint64 iSeed) {m_iSeed = iSeed;}
    constexpr void SetSeedMixed(const coreUint64 iSeed) {m_iSeed = iSeed; this->Raw();}

    /* get object properties */
    constexpr const coreUint64& GetSeed()const {return m_iSeed;}
};


// ****************************************************************
/* random bag class */
template <typename T, coreUintW iSize> class coreRandBag final
{
private:
    T                         m_atValue[iSize];   // pre-defined shuffled values (marbles)
    TIGHTEST_UINT_TYPE(iSize) m_iCurIndex;        // index of the current value

    coreRand m_Rand;                              // own random number generator


public:
    constexpr explicit coreRandBag(const coreUint64 iSeed = CORE_RAND_SEED)noexcept : m_atValue {}, m_iCurIndex (0u), m_Rand (iSeed) {}

    ENABLE_COPY(coreRandBag)

    /* fill with pre-defined values */
    template <typename... A> constexpr void Fill(A&&... vArgs);

    /* pick next random value */
    constexpr T Pick();

    /* set object properties */
    constexpr void SetSeed     (const coreUint64 iSeed) {m_Rand.SetSeed     (iSeed);}
    constexpr void SetSeedMixed(const coreUint64 iSeed) {m_Rand.SetSeedMixed(iSeed);}

    /* get object properties */
    constexpr const coreUint64& GetSeed()const {return m_Rand.GetSeed();}


private:
    /* shuffle all values */
    constexpr void __Shuffle() {for(coreUintW i = iSize; i-- > 1u; ) std::swap(m_atValue[i], m_atValue[m_Rand.Uint(i)]);}
};


// ****************************************************************
/* generate raw random number (PCG-XSH-RR 64/32) */
constexpr coreUint32 coreRand::Raw()
{
    const coreUint64 iCurrent = m_iSeed;
    m_iSeed = m_iSeed * 6364136223846793005u + 1442695040888963407u;

    return coreMath::RotateRight32(((iCurrent >> 18u) ^ iCurrent) >> 27u, iCurrent >> 59u);
}


// ****************************************************************
/* fill with acceptable values */
template <typename T, coreUintW iSize> template <typename... A> constexpr void coreRandBag<T, iSize>::Fill(A&&... vArgs)
{
    // replicate provided values (if desired)
    constexpr coreUintW iNum = iSize / sizeof...(A);
    STATIC_ASSERT(sizeof...(A) * iNum == iSize)

    // allow variadic argument iteration
    const T atValue[] = {vArgs...};

    // insert all provided values
    for(coreUintW i = 0u; i < iNum; ++i)
    {
        std::memcpy(m_atValue + sizeof...(A) * i, atValue, sizeof(atValue));
    }

    // trigger initial shuffle
    m_iCurIndex = iSize - 1u;
}


// ****************************************************************
/* pick next random value */
template <typename T, coreUintW iSize> constexpr T coreRandBag<T, iSize>::Pick()
{
    // increase current index and shuffle on loop
    if(++m_iCurIndex >= iSize)
    {
        m_iCurIndex = 0u;
        this->__Shuffle();
    }

    // return value
    return m_atValue[m_iCurIndex];
}


#endif /* _CORE_GUARD_RAND_H_ */