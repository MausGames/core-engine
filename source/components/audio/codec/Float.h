///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#pragma once
#ifndef _CORE_GUARD_FLOAT_H_
#define _CORE_GUARD_FLOAT_H_


// ****************************************************************
/* floating-point encoding function */
template <coreFloatingPoint T> inline void coreEncodeFloat(const coreByte* pInput, const coreUint32 iInputSize, coreByte** OUTPUT ppOutput, coreUint32* OUTPUT piOutputSize)
{
    const coreUint32 iCount   = iInputSize / sizeof(coreInt16);
    T*               ptBuffer = new T[iCount];

    for(coreUintW i = 0u, ie = iCount; i < ie; ++i)
    {
        ptBuffer[i] = T(I_TO_F(r_cast<const coreInt16*>(pInput)[i])) / T(32768);   // like OpenAL Soft
    }

    (*ppOutput)     = r_cast<coreByte*>(ptBuffer);
    (*piOutputSize) = iCount * sizeof(T);
}


// ****************************************************************
/* floating-point decoding function */
template <coreFloatingPoint T> inline void coreDecodeFloat(const coreByte* pInput, const coreUint32 iInputSize, coreByte** OUTPUT ppOutput, coreUint32* OUTPUT piOutputSize)
{
    const coreUint32 iCount   = iInputSize / sizeof(T);
    coreInt16*       piBuffer = new coreInt16[iCount];

    for(coreUintW i = 0u, ie = iCount; i < ie; ++i)
    {
        piBuffer[i] = F_TO_SI(CLAMP(r_cast<const T*>(pInput)[i] * T(32768), T(-32768), T(32767)));   // like OpenAL Soft
    }

    (*ppOutput)     = r_cast<coreByte*>(piBuffer);
    (*piOutputSize) = iCount * sizeof(coreInt16);
}


#endif /* _CORE_GUARD_FLOAT_H_ */