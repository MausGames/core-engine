///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#pragma once
#ifndef _CORE_GUARD_MATH_H_
#define _CORE_GUARD_MATH_H_

// TODO 5: RETURN_NODISCARD and FORCEINLINE on every function in this class ?
// TODO 5: add integer-log (macro)
// TODO 5: use std::common_type for return values
// TODO 4: should HashCombine be moved to coreData? hashes are all defined in data-category
// TODO 3: std::byteswap (e.g. for MSVC constexpr)
// TODO 3: constexpr <cmath> with C++23
// TODO 3: clang: __builtin_align_up, __builtin_align_down, __builtin_is_aligned (for integers and pointers) (are they constexpr ?) (only works with power-of-two alignments)

// NOTE: {(x < y) ? x : y} -> int: cmp,cmovl -> float: _mm_min_ss


// ****************************************************************
/* math definitions */
#define EPSILON       (0.0001f)                                    // default floating-point precision

#define PI_D          (3.141592653589793238462643383279502884)     // Archimedes' constant
#define EU_D          (2.718281828459045235360287471352662498)     // Euler's number
#define GR_D          (1.618033988749894848204586834365638118)     // golden ratio ((a+b)/a = a/b)
#define GA_D          (2.399963229728653322231555506633613853)     // golden angle (radians, PI * (3 - SQRT(5)))
#define SQRT2_D       (1.414213562373095048801688724209698079)     // principal square root of 2
#define SQRT3_D       (1.732050807568877293527446341505872367)     // principal square root of 3

#define PI            (coreFloat(PI_D))
#define EU            (coreFloat(EU_D))
#define GR            (coreFloat(GR_D))
#define GA            (coreFloat(GA_D))
#define SQRT2         (coreFloat(SQRT2_D))
#define SQRT3         (coreFloat(SQRT3_D))

#define DEG_TO_RAD(x) ((x) * 0.0174532925199432957692369076848f)   // convert degrees to radians
#define RAD_TO_DEG(x) ((x) * 57.295779513082320876798154814105f)   // convert radians to degrees
#define KM_TO_MI(x)   ((x) * 0.6213711922373339696174341843633f)   // convert kilometers to miles
#define MI_TO_KM(x)   ((x) * 1.6093440000000000000000000000000f)   // convert miles to kilometers (exact)
#define M_TO_FT(x)    ((x) * 0.3048000000000000000000000000000f)   // convert meters to feet      (exact)
#define FT_TO_M(x)    ((x) * 3.2808398950131233595800524934383f)   // convert feet to meters
#define KG_TO_LB(x)   ((x) * 2.2046226218487758072297380134503f)   // convert kilograms to pounds
#define LB_TO_KG(x)   ((x) * 0.4535923700000000000000000000000f)   // convert pounds to kilograms (exact)

#define MIN     coreMath::Min                                       // for better visibility in formulas
#define MAX     coreMath::Max
#define MED     coreMath::Med
#define CLAMP   coreMath::Clamp
#define SIGN    coreMath::Sign
#define SIGNUM  coreMath::Signum
#define ABS     coreMath::Abs
#define POW2    coreMath::Pow2
#define POW3    coreMath::Pow3
#define POW4    coreMath::Pow4
#define POW5    coreMath::Pow5
#define LERP    coreMath::Lerp
#define LERPS   coreMath::LerpSmooth
#define LERPB   coreMath::LerpBreak
#define LERPBR  coreMath::LerpBreakRev
#define LERPH3  coreMath::LerpHermite3
#define LERPH5  coreMath::LerpHermite5
#define LERPE   coreMath::LerpExp
#define LERPP   coreMath::LerpPow
#define STEP    coreMath::Step
#define STEPS   coreMath::StepSmooth
#define STEPB   coreMath::StepBreak
#define STEPBR  coreMath::StepBreakRev
#define STEPH3  coreMath::StepHermite3
#define STEPH5  coreMath::StepHermite5
#define POS     coreMath::Positive
#define NEG     coreMath::Negative
#define FMODR   coreMath::FmodRepeat
#define FMODM   coreMath::FmodMirror
#define FMOD    coreMath::Fmod
#define TRUNC   coreMath::Trunc
#define FRACT   coreMath::Fract
#define CBRT    coreMath::Cbrt
#define SQRT    coreMath::Sqrt
#define RSQRT   coreMath::Rsqrt
#define RCP     coreMath::Rcp
#define POW     coreMath::Pow
#define LOG     coreMath::Log
#define LOGB    coreMath::LogB
#define LOG2    coreMath::Log2
#define LOG10   coreMath::Log10
#define EXP     coreMath::Exp
#define EXP2    coreMath::Exp2
#define EXP10   coreMath::Exp10
#define SIN     coreMath::Sin
#define COS     coreMath::Cos
#define TAN     coreMath::Tan
#define ASIN    coreMath::Asin
#define ACOS    coreMath::Acos
#define ATAN    coreMath::Atan
#define COT     coreMath::Cot
#define CEIL    coreMath::Ceil
#define FLOOR   coreMath::Floor
#define ROUND   coreMath::Round
#define MIN1    coreMath::Min1
#define MAX0    coreMath::Max0
#define CLAMP01 coreMath::Clamp01
#define BLENDS  coreMath::BlendSmooth
#define BLENDB  coreMath::BlendBreak
#define BLENDBR coreMath::BlendBreakRev
#define BLENDH3 coreMath::BlendHermite3
#define BLENDH5 coreMath::BlendHermite5
#define SIN01   coreMath::Sin01
#define SIN01R  coreMath::Sin01Rev
#define COS01   coreMath::Cos01
#define COS01R  coreMath::Cos01Rev


template <typename T> concept coreFloatingPoint = std::floating_point<T> || (std::is_class_v<T> && std::is_convertible_v<T, coreFloat>);


// ****************************************************************
/* math utility collection */
class INTERFACE coreMath final
{
public:
    DISABLE_CONSTRUCTION(coreMath)

    /* special operations */
    template <typename T, typename... A>       static constexpr T Min         (const T x, const t_ident<T> y, const t_ident<T> z, A&&... vArgs) {return MIN(x, MIN(y, z, std::forward<A>(vArgs)...));}
    template <typename T, typename... A>       static constexpr T Max         (const T x, const t_ident<T> y, const t_ident<T> z, A&&... vArgs) {return MAX(x, MAX(y, z, std::forward<A>(vArgs)...));}
    template <typename T>                      static constexpr T Min         (const T x, const t_ident<T> y)                                   {return (x < y) ? x : y;}
    template <typename T>                      static constexpr T Max         (const T x, const t_ident<T> y)                                   {return (x > y) ? x : y;}
    template <typename T>                      static constexpr T Med         (const T x, const t_ident<T> y, const t_ident<T> z)               {return MAX(MIN(MAX(x, y), z), MIN(x, y));}
    template <typename T>                      static constexpr T Clamp       (const T x, const t_ident<T> a, const t_ident<T> b)               {return MIN(MAX(x, a), b);}                        // (a > b) always returns b
    template <typename T>                      static constexpr T Sign        (const T x)                                                       {return (x < T(0)) ? T(-1) : T(1);}                // never returns 0
    template <typename T>                      static constexpr T Signum      (const T x)                                                       {return (x) ? SIGN(x) : T(0);}
    template <coreFloatingPoint    T>          static constexpr T Abs         (const T x)                                                       {return std::is_constant_evaluated() ? ((x < T(0)) ? T(-x) : T(x)) : T(std::abs(x));}
    template <std::signed_integral T>          static constexpr T Abs         (const T x)                                                       {return std::is_constant_evaluated() ? ((x < T(0)) ? T(-x) : T(x)) : T(std::abs(MAX(x, -std::numeric_limits<T>::max())));}
    template <typename T>                      static constexpr T Pow2        (const T x)                                                       {return (x * x);}
    template <typename T>                      static constexpr T Pow3        (const T x)                                                       {return (x * x) * (x);}
    template <typename T>                      static constexpr T Pow4        (const T x)                                                       {return (x * x) * (x * x);}                        // braces for sub-expression elimination
    template <typename T>                      static constexpr T Pow5        (const T x)                                                       {return (x * x) * (x * x) * (x);}
    template <typename T, coreFloatingPoint S> static constexpr T Lerp        (const T x, const T y, const S s)                                 {return x * (S(1) - s) + y * s;}                   // better precision than (x + (y - x) * s)
    template <typename T, coreFloatingPoint S> static constexpr T LerpSmooth  (const T x, const T y, const S s)                                 {return LERP(x, y, coreMath::EasePow2InOut(s));}
    template <typename T, coreFloatingPoint S> static constexpr T LerpBreak   (const T x, const T y, const S s)                                 {return LERP(x, y, coreMath::EasePow2Out  (s));}
    template <typename T, coreFloatingPoint S> static constexpr T LerpBreakRev(const T x, const T y, const S s)                                 {return LERP(x, y, coreMath::EasePow2In   (s));}
    template <typename T, coreFloatingPoint S> static constexpr T LerpHermite3(const T x, const T y, const S s)                                 {return LERP(x, y, (S(3) - S(2) * s) * s * s);}
    template <typename T, coreFloatingPoint S> static constexpr T LerpHermite5(const T x, const T y, const S s)                                 {return LERP(x, y, (S(10) + (S(-15) + S(6) * s) * s) * s * s * s);}
    template <typename T, coreFloatingPoint S> static inline    T LerpExp     (const T x, const T y, const S s)                                 {return POW(x, S(1) - s) * POW(y, s);}
    template <typename T, coreFloatingPoint S> static inline    T LerpPow     (const T x, const T y, const S s, const S k)                      {return LERP(x, y, POW(s, k));}                    // inverted curve with (k < 1)
    template <coreFloatingPoint T>             static constexpr T Step        (const T a, const t_ident<T> b, const t_ident<T> x)               {return CLAMP01((x - a) / (b - a));}               // linearstep, (a > b) is defined for all step functions
    template <coreFloatingPoint T>             static constexpr T StepSmooth  (const T a, const t_ident<T> b, const t_ident<T> x)               {return LERPS (T(0), T(1), STEP(a, b, x));}
    template <coreFloatingPoint T>             static constexpr T StepBreak   (const T a, const t_ident<T> b, const t_ident<T> x)               {return LERPB (T(0), T(1), STEP(a, b, x));}
    template <coreFloatingPoint T>             static constexpr T StepBreakRev(const T a, const t_ident<T> b, const t_ident<T> x)               {return LERPBR(T(0), T(1), STEP(a, b, x));}
    template <coreFloatingPoint T>             static constexpr T StepHermite3(const T a, const t_ident<T> b, const t_ident<T> x)               {return LERPH3(T(0), T(1), STEP(a, b, x));}        // smoothstep
    template <coreFloatingPoint T>             static constexpr T StepHermite5(const T a, const t_ident<T> b, const t_ident<T> x)               {return LERPH5(T(0), T(1), STEP(a, b, x));}        // smootherstep
    template <coreFloatingPoint T>             static inline    T Friction    (const T tRate, const T tTime)                                    {return EXP(-tRate * tTime);}                      // lerp(to, from, friction)
    template <typename T = coreFloat>          static constexpr T Positive    (const coreBool bCond)                                            {return bCond ? T( 1) : T(-1);}
    template <typename T = coreFloat>          static constexpr T Negative    (const coreBool bCond)                                            {return bCond ? T(-1) : T( 1);}

    /* base operations */
    template <coreFloatingPoint T> static inline T FmodRepeat(const T tNum, const t_ident<T> tFrom, const t_ident<T> tTo);
    template <coreFloatingPoint T> static inline T FmodMirror(const T tNum, const t_ident<T> tFrom, const t_ident<T> tTo);
    template <coreFloatingPoint T> static inline T Fmod      (const T tNum, const t_ident<T> tDenom) {return std::fmod (tNum, tDenom);}
    template <coreFloatingPoint T> static inline T Trunc     (const T tInput)                        {return std::trunc(tInput);}
    template <coreFloatingPoint T> static inline T Fract     (const T tInput)                        {return tInput - TRUNC(tInput);}   // FMOD(x, 1)
    template <coreFloatingPoint T> static inline T Cbrt      (const T tInput)                        {return std::cbrt (tInput);}
    template <coreFloatingPoint T> static inline T Sqrt      (const T tInput)                        {return std::sqrt (tInput);}
    static constexpr coreFloat                     Sqrt      (const coreFloat fInput);
    static constexpr coreFloat                     Rsqrt     (const coreFloat fInput);
    static constexpr coreFloat                     Rcp       (const coreFloat fInput);

    /* exponential operations */
    template <coreFloatingPoint T> static inline T Pow  (const T tBase,  const t_ident<T> tExp)  {return std::pow  (tBase, tExp);}
    template <coreFloatingPoint T> static inline T LogB (const T tValue, const t_ident<T> tBase) {return LOG(tValue) / LOG(tBase);}
    template <coreFloatingPoint T> static inline T Log  (const T tInput)                         {return std::log  (tInput);}
    template <coreFloatingPoint T> static inline T Log2 (const T tInput)                         {return std::log2 (tInput);}
    template <coreFloatingPoint T> static inline T Log10(const T tInput)                         {return std::log10(tInput);}
    template <coreFloatingPoint T> static inline T Exp  (const T tInput)                         {return std::exp  (tInput);}
    template <coreFloatingPoint T> static inline T Exp2 (const T tInput)                         {return std::exp2 (tInput);}
    template <coreFloatingPoint T> static inline T Exp10(const T tInput)                         {return POW(T(10), tInput);}

    /* trigonometric operations */
    template <coreFloatingPoint T> static inline T Sin (const T tInput) {return std::sin (tInput);}
    template <coreFloatingPoint T> static inline T Cos (const T tInput) {return std::cos (tInput);}
    template <coreFloatingPoint T> static inline T Tan (const T tInput) {return std::tan (tInput);}
    template <coreFloatingPoint T> static inline T Asin(const T tInput) {return std::asin(tInput);}
    template <coreFloatingPoint T> static inline T Acos(const T tInput) {return std::acos(tInput);}
    template <coreFloatingPoint T> static inline T Atan(const T tInput) {return std::atan(tInput);}
    template <coreFloatingPoint T> static inline T Cot (const T tInput) {return TAN(T(PI_D) / T(2) - tInput);}

    /* rounding operations */
    template <std::integral     T> static constexpr T  DivUp        (const T  tNum, const t_ident<T> tDenom)   {ASSERT((tNum >= T(0)) && (tDenom > T(0))) return (tNum + tDenom - T(1)) / tDenom;}
    template <coreFloatingPoint T> static inline    T  Ceil         (const T  tInput)                          {return std::ceil (tInput);}
    template <coreFloatingPoint T> static inline    T  Floor        (const T  tInput)                          {return std::floor(tInput);}
    template <coreFloatingPoint T> static inline    T  Round        (const T  tInput)                          {return std::round(tInput);}
    template <coreFloatingPoint T> static inline    T  CeilFactor   (const T  tInput, const T tFactor)         {return CEIL (tInput / tFactor) * tFactor;}
    template <coreFloatingPoint T> static inline    T  FloorFactor  (const T  tInput, const T tFactor)         {return FLOOR(tInput / tFactor) * tFactor;}
    template <coreFloatingPoint T> static inline    T  RoundFactor  (const T  tInput, const T tFactor)         {return ROUND(tInput / tFactor) * tFactor;}
    template <std::integral     T> static constexpr T  CeilPot      (const T  tInput)                          {ASSERT(tInput >= T(0)) return std::bit_ceil (std::make_unsigned_t<T>(tInput));}
    template <std::integral     T> static constexpr T  FloorPot     (const T  tInput)                          {ASSERT(tInput >= T(0)) return std::bit_floor(std::make_unsigned_t<T>(tInput));}
    template <std::integral     T> static constexpr T  CeilAlign    (const T  tInput,  const coreUintW iAlign) {ASSERT(tInput >= T(0)) const T k = tInput + iAlign - T(1); return k - (k % iAlign);}
    template <std::integral     T> static constexpr T  FloorAlign   (const T  tInput,  const coreUintW iAlign) {ASSERT(tInput >= T(0)) const T k = tInput;                 return k - (k % iAlign);}
    template <typename          T> static constexpr T* CeilAlignPtr (const T* ptInput, const coreUintW iAlign) {ASSERT(coreMath::IsPot(iAlign)) const coreUintW k = iAlign - 1u; return s_cast<T*>(I_TO_P((P_TO_UI(ptInput) + k) & ~k));}
    template <typename          T> static constexpr T* FloorAlignPtr(const T* ptInput, const coreUintW iAlign) {ASSERT(coreMath::IsPot(iAlign)) const coreUintW k = iAlign - 1u; return s_cast<T*>(I_TO_P((P_TO_UI(ptInput))     & ~k));}

    /* analyzing operations */
    template <std::integral T> static constexpr coreBool IsPot    (const T tInput)                                             {ASSERT(tInput >= T(0)) return (tInput && !(tInput & (tInput - T(1))));}
    template <std::integral T> static constexpr coreBool IsAligned(const T tInput,  const coreUintW iAlign)                    {ASSERT(tInput >= T(0)) return ((coreUintW(tInput) % iAlign) == 0u);}
    template <typename      T> static constexpr coreBool IsNear   (const T tValue1, const T tValue2, const T tRange = EPSILON) {ASSERT(tRange >  T(0)) return (ABS(tValue1 - tValue2) <= tRange);}

    /* shortcut operations */
    template <coreFloatingPoint T> static constexpr T Min1         (const T x) {return MIN   (x, T(1));}
    template <coreFloatingPoint T> static constexpr T Max0         (const T x) {return MAX   (x, T(0));}
    template <coreFloatingPoint T> static constexpr T Clamp01      (const T x) {return CLAMP (x, T(0), T(1));}
    template <coreFloatingPoint T> static constexpr T BlendSmooth  (const T x) {return LERPS (T(0), T(1), x);}
    template <coreFloatingPoint T> static constexpr T BlendBreak   (const T x) {return LERPB (T(0), T(1), x);}
    template <coreFloatingPoint T> static constexpr T BlendBreakRev(const T x) {return LERPBR(T(0), T(1), x);}
    template <coreFloatingPoint T> static constexpr T BlendHermite3(const T x) {return LERPH3(T(0), T(1), x);}
    template <coreFloatingPoint T> static constexpr T BlendHermite5(const T x) {return LERPH5(T(0), T(1), x);}
    template <coreFloatingPoint T> static inline    T Sin01        (const T x) {return T(0.5) + T(0.5) * SIN(x);}   // 0.5 | 1   | 0.5 | 0
    template <coreFloatingPoint T> static inline    T Sin01Rev     (const T x) {return T(0.5) - T(0.5) * SIN(x);}   // 0.5 | 0   | 0.5 | 1
    template <coreFloatingPoint T> static inline    T Cos01        (const T x) {return T(0.5) + T(0.5) * COS(x);}   // 1   | 0.5 | 0   | 0.5
    template <coreFloatingPoint T> static inline    T Cos01Rev     (const T x) {return T(0.5) - T(0.5) * COS(x);}   // 0   | 0.5 | 1   | 0.5

    /* easing operations */
    template <coreFloatingPoint T> static inline    T EaseSinIn       (const T x)                                                      {return T(1) - COS(x * (T(PI_D) * T(0.5)));}
    template <coreFloatingPoint T> static inline    T EaseSinOut      (const T x)                                                      {return SIN(x * (T(PI_D) * T(0.5)));}
    template <coreFloatingPoint T> static inline    T EaseSinInOut    (const T x)                                                      {return T(0.5) - T(0.5) * COS(x * T(PI_D));}
    template <coreFloatingPoint T> static constexpr T EasePow2In      (const T x)                                                      {return POW2(x);}
    template <coreFloatingPoint T> static constexpr T EasePow2Out     (const T x)                                                      {return x * (T(2) - x);}
    template <coreFloatingPoint T> static constexpr T EasePow2InOut   (const T x)                                                      {return (x < T(0.5)) ? (T(2) * POW2(x)) : (T(1) - T(2) * POW2(T(1) - x));}
    template <coreFloatingPoint T> static constexpr T EasePow3In      (const T x)                                                      {return POW3(x);}
    template <coreFloatingPoint T> static constexpr T EasePow3Out     (const T x)                                                      {return T(1) - POW3(T(1) - x);}
    template <coreFloatingPoint T> static constexpr T EasePow3InOut   (const T x)                                                      {return (x < T(0.5)) ? (T(4) * POW3(x)) : (T(1) - T(4) * POW3(T(1) - x));}
    template <coreFloatingPoint T> static constexpr T EasePow4In      (const T x)                                                      {return POW4(x);}
    template <coreFloatingPoint T> static constexpr T EasePow4Out     (const T x)                                                      {return T(1) - POW4(T(1) - x);}
    template <coreFloatingPoint T> static constexpr T EasePow4InOut   (const T x)                                                      {return (x < T(0.5)) ? (T(8) * POW4(x)) : (T(1) - T(8) * POW4(T(1) - x));}
    template <coreFloatingPoint T> static constexpr T EasePow5In      (const T x)                                                      {return POW5(x);}
    template <coreFloatingPoint T> static constexpr T EasePow5Out     (const T x)                                                      {return T(1) - POW5(T(1) - x);}
    template <coreFloatingPoint T> static constexpr T EasePow5InOut   (const T x)                                                      {return (x < T(0.5)) ? (T(16) * POW5(x)) : (T(1) - T(16) * POW5(T(1) - x));}
    template <coreFloatingPoint T> static constexpr T EaseCircleIn    (const T x)                                                      {return T(1) - SQRT(T(1) - x * x);}
    template <coreFloatingPoint T> static constexpr T EaseCircleOut   (const T x)                                                      {return SQRT(x * (T(2) - x));}
    template <coreFloatingPoint T> static constexpr T EaseCircleInOut (const T x)                                                      {return (x < T(0.5)) ? (T(0.5) * coreMath::EaseCircleIn(x * T(2))) : (T(0.5) + T(0.5) * coreMath::EaseCircleOut(x * T(2) - T(1)));}
    template <coreFloatingPoint T> static constexpr T EaseOverIn      (const T x, const t_ident<T> a = T(1.7))                         {return ((a + T(1)) * x - a) * x * x;}
    template <coreFloatingPoint T> static constexpr T EaseOverOut     (const T x, const t_ident<T> a = T(1.7))                         {return T(1) - coreMath::EaseOverIn(T(1) - x, a);}
    template <coreFloatingPoint T> static constexpr T EaseOverInOut   (const T x, const t_ident<T> a = T(1.7))                         {return (x < T(0.5)) ? (T(0.5) * coreMath::EaseOverIn(x * T(2), a)) : (T(0.5) + T(0.5) * coreMath::EaseOverOut(x * T(2) - T(1), a));}
    template <coreFloatingPoint T> static inline    T EaseElasticIn   (const T x, const t_ident<T> a = T(10), const coreUint32 b = 6u) {return SIN(((T(I_TO_F(b)) + T(0.5)) * T(NEG(b % 2u)) * T(PI_D)) * x) * POW(T(2), (x - T(1)) * a);}
    template <coreFloatingPoint T> static inline    T EaseElasticOut  (const T x, const t_ident<T> a = T(10), const coreUint32 b = 6u) {return SIN(((T(I_TO_F(b)) + T(0.5)) * T(POS(b % 2u)) * T(PI_D)) * (x + T(1))) * POW(T(2), x * -a) + T(1);}
    template <coreFloatingPoint T> static inline    T EaseElasticInOut(const T x, const t_ident<T> a = T(10), const coreUint32 b = 6u) {return (x < T(0.5)) ? (T(0.5) * coreMath::EaseElasticIn(x * T(2), a, b)) : (T(0.5) + T(0.5) * coreMath::EaseElasticOut(x * T(2) - T(1), a, b));}
    template <coreFloatingPoint T> static constexpr T EaseBounceIn    (const T x, const t_ident<T> a = T(1))                           {return T(1) - coreMath::EaseBounceOut(T(1) - x, a);}
    template <coreFloatingPoint T> static constexpr T EaseBounceOut   (const T x, const t_ident<T> a = T(1))                           {if(x < T(40)/T(110)) return POW2(x) * T(7.5625); if(x < T(80)/T(110)) return POW2(x - T(60)/T(110)) * (T(7.5625) * a) + (T(1) - T(0.25) * a); if(x < T(100)/T(110)) return POW2(x - T(90)/T(110)) * (T(7.5625) * POW2(a)) + (T(1) - POW2(T(0.25) * a)); return POW2(x - T(105)/T(110)) * (T(7.5625) * POW3(a)) + (T(1) - POW3(T(0.25) * a));}
    template <coreFloatingPoint T> static constexpr T EaseBounceInOut (const T x, const t_ident<T> a = T(1))                           {return (x < T(0.5)) ? (T(0.5) * coreMath::EaseBounceIn(x * T(2), a)) : (T(0.5) + T(0.5) * coreMath::EaseBounceOut(x * T(2) - T(1), a));}

    /* bit operations */
    static constexpr coreUint32 PopCount      (const coreUint64 iInput);
    static constexpr coreUint32 BitScanFwd    (const coreUint64 iInput);
    static constexpr coreUint32 BitScanRev    (const coreUint64 iInput);
    static constexpr coreUint32 RotateLeft32  (const coreUint32 iInput, const coreUint8 iShift);
    static constexpr coreUint64 RotateLeft64  (const coreUint64 iInput, const coreUint8 iShift);
    static constexpr coreUint32 RotateRight32 (const coreUint32 iInput, const coreUint8 iShift);
    static constexpr coreUint64 RotateRight64 (const coreUint64 iInput, const coreUint8 iShift);
    static constexpr coreUint8  ReverseBits8  (const coreUint8  iInput);
    static constexpr coreUint16 ReverseBits16 (const coreUint16 iInput);
    static constexpr coreUint32 ReverseBits32 (const coreUint32 iInput);
    static constexpr coreUint64 ReverseBits64 (const coreUint64 iInput);
    static constexpr coreUint16 ReverseBytes16(const coreUint16 iInput);
    static constexpr coreUint32 ReverseBytes32(const coreUint32 iInput);
    static constexpr coreUint64 ReverseBytes64(const coreUint64 iInput);

    /* hash operations */
    static constexpr coreUint32 HashCombine32(const coreUint32 a, const coreUint32 b);
    static constexpr coreUint64 HashCombine64(const coreUint64 a, const coreUint64 b);

    /* converting operations */
    static constexpr coreUint32 FloatToBits(const coreFloat  fInput);
    static constexpr coreFloat  BitsToFloat(const coreUint32 iInput);
    static constexpr coreUint16 Float32To16(const coreFloat  fInput);
    static constexpr coreFloat  Float16To32(const coreUint16 iInput);
    static constexpr coreUint16 Float32To11(const coreFloat  fInput);
    static constexpr coreFloat  Float11To32(const coreUint16 iInput);
    static constexpr coreUint16 Float32To10(const coreFloat  fInput);
    static constexpr coreFloat  Float10To32(const coreUint16 iInput);

    /* miscellaneous functions */
    static inline void ControlExceptions(const coreBool bEnabled);
    static inline void EnableRoundToNearest();
    static inline void DisableDenormals();
};


// ****************************************************************
/* loop value within specific range (repeated) */
template <coreFloatingPoint T> inline T coreMath::FmodRepeat(const T tNum, const t_ident<T> tFrom, const t_ident<T> tTo)
{
    ASSERT(tFrom < tTo)

    if(tNum >= tTo)   return FMOD(tNum - tFrom, tTo   - tFrom) + tFrom;
    if(tNum <  tFrom) return FMOD(tNum - tTo,   tFrom - tTo)   + tTo;

    return tNum;
}


// ****************************************************************
/* loop value within specific range (mirrored) */
template <coreFloatingPoint T> inline T coreMath::FmodMirror(const T tNum, const t_ident<T> tFrom, const t_ident<T> tTo)
{
    ASSERT(tFrom < tTo)

    const T tOutput = FMODR(tNum, tFrom, tTo * T(2) - tFrom);
    return (tOutput > tTo) ? (tTo * T(2) - tOutput) : tOutput;
}


// ****************************************************************
/* calculate square root */
constexpr coreFloat coreMath::Sqrt(const coreFloat fInput)
{
    ASSERT(fInput >= 0.0f)

    if(!std::is_constant_evaluated())
    {
#if defined(_CORE_SSE_)

        // optimized calculation with SSE
        return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(fInput)));

#elif defined(_CORE_NEON_)

        // optimized calculation with NEON
        return vget_lane_f32(vsqrt_f32(vdup_n_f32(fInput)), 0);

#else

        // normal calculation
        return std::sqrt(fInput);

#endif
    }

    // compile-time calculation
    coreFloat fPrev   = 0.0f;
    coreFloat fOutput = fInput;
    while(fPrev != fOutput)
    {
        fPrev   = fOutput;
        fOutput = 0.5f * (fOutput + fInput / fOutput);
    }
    return fOutput;
}


// ****************************************************************
/* calculate approximate inverse square root (without Newton-Raphson) */
constexpr coreFloat coreMath::Rsqrt(const coreFloat fInput)
{
    ASSERT(fInput > 0.0f)

    if(!std::is_constant_evaluated())
    {
#if defined(_CORE_SSE_)

        // optimized calculation with SSE
        return _mm_cvtss_f32(_mm_rsqrt_ss(_mm_set_ss(fInput)));

#elif defined(_CORE_NEON_)

        // optimized calculation with NEON
        return vrsqrtes_f32(fInput);

#endif
    }

    // normal calculation (# this is worse than dividing directly)
    return 1.0f / SQRT(fInput);
}


// ****************************************************************
/* calculate approximate reciprocal (without Newton-Raphson) */
constexpr coreFloat coreMath::Rcp(const coreFloat fInput)
{
    ASSERT(fInput)

    if(!std::is_constant_evaluated())
    {
#if defined(_CORE_SSE_)

        // optimized calculation with SSE
        return _mm_cvtss_f32(_mm_rcp_ss(_mm_set_ss(fInput)));

#elif defined(_CORE_NEON_)

        // optimized calculation with NEON
        return vrecpes_f32(fInput);

#endif
    }

    // normal calculation (# this is worse than dividing directly)
    return 1.0f / fInput;
}


// ****************************************************************
/* count the number of one-bits (population count) */
constexpr coreUint32 coreMath::PopCount(const coreUint64 iInput)
{
#if defined(_CORE_SSE_)

    if(!std::is_constant_evaluated() && coreCPUID::POPCNT())
    {
        // optimized calculation with POPCNT
    #if defined(_CORE_64BIT_)
        return _mm_popcnt_u64(iInput);
    #else
        return _mm_popcnt_u32(iInput) + _mm_popcnt_u32(iInput >> 32u);
    #endif
    }

#endif

    // normal calculation
    coreUint64 iOutput = iInput;
    iOutput = (iOutput)                       - ((iOutput >> 1u) & 0x5555555555555555u);
    iOutput = (iOutput & 0x3333333333333333u) + ((iOutput >> 2u) & 0x3333333333333333u);
    return  (((iOutput + (iOutput >> 4u)) & 0x0F0F0F0F0F0F0F0Fu) * 0x0101010101010101u) >> 56u;
}


// ****************************************************************
/* get index of the least significant one-bit (smallest) */
constexpr coreUint32 coreMath::BitScanFwd(const coreUint64 iInput)
{
    if(!iInput) return 64u;

#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        DWORD iOutput; BitScanForward64(&iOutput, iInput);
        return iOutput;
    }

#else

    // calculation with other intrinsic
    return __builtin_ctzll(iInput);

#endif

    // normal calculation
    constexpr coreUint32 aiTable[] =
    {
        0u, 47u,  1u, 56u, 48u, 27u,  2u, 60u,
       57u, 49u, 41u, 37u, 28u, 16u,  3u, 61u,
       54u, 58u, 35u, 52u, 50u, 42u, 21u, 44u,
       38u, 32u, 29u, 23u, 17u, 11u,  4u, 62u,
       46u, 55u, 26u, 59u, 40u, 36u, 15u, 53u,
       34u, 51u, 20u, 43u, 31u, 22u, 10u, 45u,
       25u, 39u, 14u, 33u, 19u, 30u,  9u, 24u,
       13u, 18u,  8u, 12u,  7u,  6u,  5u, 63u
    };

    return aiTable[((iInput ^ (iInput - 1u)) * 0x03F79D71B4CB0A89u) >> 58u];
}


// ****************************************************************
/* get index of the most significant one-bit (biggest) */
constexpr coreUint32 coreMath::BitScanRev(const coreUint64 iInput)
{
    if(!iInput) return 64u;

#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        DWORD iOutput; BitScanReverse64(&iOutput, iInput);
        return iOutput;
    }

#else

    // calculation with other intrinsic
    return 63u - __builtin_clzll(iInput);

#endif

    // normal calculation
    constexpr coreUint32 aiTable[] =
    {
        0u, 47u,  1u, 56u, 48u, 27u,  2u, 60u,
       57u, 49u, 41u, 37u, 28u, 16u,  3u, 61u,
       54u, 58u, 35u, 52u, 50u, 42u, 21u, 44u,
       38u, 32u, 29u, 23u, 17u, 11u,  4u, 62u,
       46u, 55u, 26u, 59u, 40u, 36u, 15u, 53u,
       34u, 51u, 20u, 43u, 31u, 22u, 10u, 45u,
       25u, 39u, 14u, 33u, 19u, 30u,  9u, 24u,
       13u, 18u,  8u, 12u,  7u,  6u,  5u, 63u
    };

    coreUint64 A = iInput;
    A |= A >> 1u; A |= A >>  2u; A |= A >>  4u;
    A |= A >> 8u; A |= A >> 16u; A |= A >> 32u;
    return aiTable[(A * 0x03F79D71B4CB0A89u) >> 58u];
}


// ****************************************************************
/* rotate bits to the left in a 32-bit sequence */
constexpr coreUint32 coreMath::RotateLeft32(const coreUint32 iInput, const coreUint8 iShift)
{
    ASSERT(iShift < 32u)

#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        return _rotl(iInput, iShift);
    }

#elif defined(_CORE_CLANG_)

    // calculation with Clang intrinsic
    return __builtin_rotateleft32(iInput, iShift);

#endif

    // normal calculation
    return iShift ? (iInput << iShift) | (iInput >> (32u - iShift)) : iInput;
}


// ****************************************************************
/* rotate bits to the left in a 64-bit sequence */
constexpr coreUint64 coreMath::RotateLeft64(const coreUint64 iInput, const coreUint8 iShift)
{
    ASSERT(iShift < 64u)

#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        return _rotl64(iInput, iShift);
    }

#elif defined(_CORE_CLANG_)

    // calculation with Clang intrinsic
    return __builtin_rotateleft64(iInput, iShift);

#endif

    // normal calculation
    return iShift ? (iInput << iShift) | (iInput >> (64u - iShift)) : iInput;
}


// ****************************************************************
/* rotate bits to the right in a 32-bit sequence */
constexpr coreUint32 coreMath::RotateRight32(const coreUint32 iInput, const coreUint8 iShift)
{
    ASSERT(iShift < 32u)

#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        return _rotr(iInput, iShift);
    }

#elif defined(_CORE_CLANG_)

    // calculation with Clang intrinsic
    return __builtin_rotateright32(iInput, iShift);

#endif

    // normal calculation
    return iShift ? (iInput >> iShift) | (iInput << (32u - iShift)) : iInput;
}


// ****************************************************************
/* rotate bits to the right in a 64-bit sequence */
constexpr coreUint64 coreMath::RotateRight64(const coreUint64 iInput, const coreUint8 iShift)
{
    ASSERT(iShift < 64u)

#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        return _rotr64(iInput, iShift);
    }

#elif defined(_CORE_CLANG_)

    // calculation with Clang intrinsic
    return __builtin_rotateright64(iInput, iShift);

#endif

    // normal calculation
    return iShift ? (iInput >> iShift) | (iInput << (64u - iShift)) : iInput;
}


// ****************************************************************
/* reverse bit-order of a 8-bit sequence */
constexpr coreUint8 coreMath::ReverseBits8(const coreUint8 iInput)
{
#if defined(_CORE_CLANG_)

    // calculation with Clang intrinsic
    return __builtin_bitreverse8(iInput);

#else

    // normal calculation
    coreUint16 iOutput = iInput;
    iOutput = ((iOutput >> 4u) & 0x0Fu) | ((iOutput << 4u) & 0xF0u);
    iOutput = ((iOutput >> 2u) & 0x33u) | ((iOutput << 2u) & 0xCCu);
    iOutput = ((iOutput >> 1u) & 0x55u) | ((iOutput << 1u) & 0xAAu);
    return iOutput;

#endif
}


// ****************************************************************
/* reverse bit-order of a 16-bit sequence */
constexpr coreUint16 coreMath::ReverseBits16(const coreUint16 iInput)
{
#if defined(_CORE_CLANG_)

    // calculation with Clang intrinsic
    return __builtin_bitreverse16(iInput);

#else

    // normal calculation
    coreUint16 iOutput = iInput;
    iOutput = ((iOutput >> 8u) & 0x00FFu) | ((iOutput << 8u) & 0xFF00u);
    iOutput = ((iOutput >> 4u) & 0x0F0Fu) | ((iOutput << 4u) & 0xF0F0u);
    iOutput = ((iOutput >> 2u) & 0x3333u) | ((iOutput << 2u) & 0xCCCCu);
    iOutput = ((iOutput >> 1u) & 0x5555u) | ((iOutput << 1u) & 0xAAAAu);
    return iOutput;

#endif
}


// ****************************************************************
/* reverse bit-order of a 32-bit sequence */
constexpr coreUint32 coreMath::ReverseBits32(const coreUint32 iInput)
{
#if defined(_CORE_CLANG_)

    // calculation with Clang intrinsic
    return __builtin_bitreverse32(iInput);

#else

    // normal calculation
    coreUint32 iOutput = iInput;
    iOutput = ((iOutput >> 16u) & 0x0000FFFFu) | ((iOutput << 16u) & 0xFFFF0000u);
    iOutput = ((iOutput >>  8u) & 0x00FF00FFu) | ((iOutput <<  8u) & 0xFF00FF00u);
    iOutput = ((iOutput >>  4u) & 0x0F0F0F0Fu) | ((iOutput <<  4u) & 0xF0F0F0F0u);
    iOutput = ((iOutput >>  2u) & 0x33333333u) | ((iOutput <<  2u) & 0xCCCCCCCCu);
    iOutput = ((iOutput >>  1u) & 0x55555555u) | ((iOutput <<  1u) & 0xAAAAAAAAu);
    return iOutput;

#endif
}


// ****************************************************************
/* reverse bit-order of a 64-bit sequence */
constexpr coreUint64 coreMath::ReverseBits64(const coreUint64 iInput)
{
#if defined(_CORE_CLANG_)

    // calculation with Clang intrinsic
    return __builtin_bitreverse64(iInput);

#else

    // normal calculation
    coreUint64 iOutput = iInput;
    iOutput = ((iOutput >> 32u) & 0x00000000FFFFFFFFu) | ((iOutput << 32u) & 0xFFFFFFFF00000000u);
    iOutput = ((iOutput >> 16u) & 0x0000FFFF0000FFFFu) | ((iOutput << 16u) & 0xFFFF0000FFFF0000u);
    iOutput = ((iOutput >>  8u) & 0x00FF00FF00FF00FFu) | ((iOutput <<  8u) & 0xFF00FF00FF00FF00u);
    iOutput = ((iOutput >>  4u) & 0x0F0F0F0F0F0F0F0Fu) | ((iOutput <<  4u) & 0xF0F0F0F0F0F0F0F0u);
    iOutput = ((iOutput >>  2u) & 0x3333333333333333u) | ((iOutput <<  2u) & 0xCCCCCCCCCCCCCCCCu);
    iOutput = ((iOutput >>  1u) & 0x5555555555555555u) | ((iOutput <<  1u) & 0xAAAAAAAAAAAAAAAAu);
    return iOutput;

#endif
}


// ****************************************************************
/* reverse byte-order of a 2-byte sequence */
constexpr coreUint16 coreMath::ReverseBytes16(const coreUint16 iInput)
{
#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        return _byteswap_ushort(iInput);
    }

#else

    // calculation with other intrinsic
    return __builtin_bswap16(iInput);

#endif

    // normal calculation
    coreUint16 iOutput = iInput;
    iOutput = ((iOutput >> 8u) & 0x00FFu) | ((iOutput << 8u) & 0xFF00u);
    return iOutput;
}


// ****************************************************************
/* reverse byte-order of a 4-byte sequence */
constexpr coreUint32 coreMath::ReverseBytes32(const coreUint32 iInput)
{
#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        return _byteswap_ulong(iInput);
    }

#else

    // calculation with other intrinsic
    return __builtin_bswap32(iInput);

#endif

    // normal calculation
    coreUint32 iOutput = iInput;
    iOutput = ((iOutput >> 16u) & 0x0000FFFFu) | ((iOutput << 16u) & 0xFFFF0000u);
    iOutput = ((iOutput >>  8u) & 0x00FF00FFu) | ((iOutput <<  8u) & 0xFF00FF00u);
    return iOutput;
}


// ****************************************************************
/* reverse byte-order of a 8-byte sequence */
constexpr coreUint64 coreMath::ReverseBytes64(const coreUint64 iInput)
{
#if defined(_CORE_MSVC_)

    if(!std::is_constant_evaluated())
    {
        // calculation with MSVC intrinsic
        return _byteswap_uint64(iInput);
    }

#else

    // calculation with other intrinsic
    return __builtin_bswap64(iInput);

#endif

    // normal calculation
    coreUint64 iOutput = iInput;
    iOutput = ((iOutput >> 32u) & 0x00000000FFFFFFFFu) | ((iOutput << 32u) & 0xFFFFFFFF00000000u);
    iOutput = ((iOutput >> 16u) & 0x0000FFFF0000FFFFu) | ((iOutput << 16u) & 0xFFFF0000FFFF0000u);
    iOutput = ((iOutput >>  8u) & 0x00FF00FF00FF00FFu) | ((iOutput <<  8u) & 0xFF00FF00FF00FF00u);
    return iOutput;
}


// ****************************************************************
/* combine two 32-bit hash-values */
constexpr coreUint32 coreMath::HashCombine32(const coreUint32 a, const coreUint32 b)
{
    coreUint32 x = a + b + 0x9E3779B9u;

    x ^= x >> 16u;
    x *= 0x21F0AAADu;
    x ^= x >> 15u;
    x *= 0x735A2D97u;
    x ^= x >> 15u;

    return x;
}


// ****************************************************************
/* combine two 64-bit hash-values */
constexpr coreUint64 coreMath::HashCombine64(const coreUint64 a, const coreUint64 b)
{
    coreUint64 x = a + b + 0x9E3779B97F4A7C15u;

    x ^= x >> 32u;
    x *= 0x0E9846AF9B1A615Du;
    x ^= x >> 32u;
    x *= 0x0E9846AF9B1A615Du;
    x ^= x >> 28u;

    return x;
}


// ****************************************************************
/* safely convert float into bit-representation */
constexpr coreUint32 coreMath::FloatToBits(const coreFloat fInput)
{
    return std::bit_cast<coreUint32>(fInput);
}


// ****************************************************************
/* safely convert bit-representation into float */
constexpr coreFloat coreMath::BitsToFloat(const coreUint32 iInput)
{
    return std::bit_cast<coreFloat>(iInput);
}


// ****************************************************************
/* convert single-precision float into half-precision */
constexpr coreUint16 coreMath::Float32To16(const coreFloat fInput)
{
#if defined(_CORE_SSE_)

    if(!std::is_constant_evaluated() && coreCPUID::F16C())
    {
        // optimized calculation with F16C
        return _mm_cvtsi128_si32(_mm_cvtps_ph(_mm_set_ss(fInput), _MM_FROUND_CUR_DIRECTION));
    }

#elif defined(_CORE_NEON_)

    // optimized calculation with NEON
    return std::bit_cast<coreUint16>(__fp16(fInput));

#endif

    // normal calculation
    return [](const coreInt32 A)
    {
        coreInt32 s = ((A >> 16) & 0x00008000);
        coreInt32 e = ((A >> 23) & 0x000000FF) - (127 - 15);
        coreInt32 m = ((A)       & 0x007FFFFF);

        if(e <= 0)
        {
            if(e <= -11)
            {
                return s;
            }
            else
            {
                m = m | 0x00800000;

                const coreInt32 t = 14 - e;
                const coreInt32 a = (1 << (t - 1)) - 1;
                const coreInt32 b = (m >> t) & 1;

                return s | ((m + a + b) >> t);
            }
        }
        else if(e == 0xFF - (127 - 15))
        {
            if(m == 0)
            {
                return s | 0x7C00;
            }
            else
            {
                return s | 0x7C00 | MAX(m >> 13, 1);
            }
        }
        else
        {
            m = m + 0x00000FFF + ((m >> 13) & 1);

            if(m & 0x00800000)
            {
                m = 0;
                e = e + 1;
            }

            if(e >= 31)
            {
                return s | 0x7C00;
            }
            else
            {
                return s | (e << 10) | (m >> 13);
            }
        }
    }(coreMath::FloatToBits(fInput));
}


// ****************************************************************
/* convert half-precision float into single-precision */
constexpr coreFloat coreMath::Float16To32(const coreUint16 iInput)
{
#if defined(_CORE_SSE_)

    if(!std::is_constant_evaluated() && coreCPUID::F16C())
    {
        // optimized calculation with F16C
        return _mm_cvtss_f32(_mm_cvtph_ps(_mm_cvtsi32_si128(iInput)));
    }

#elif defined(_CORE_NEON_)

    // optimized calculation with NEON
    return coreFloat(std::bit_cast<__fp16>(iInput));

#endif

    // normal calculation
    return coreMath::BitsToFloat([](const coreInt32 A)
    {
        coreInt32 s = (A << 16) & 0x80000000;
        coreInt32 e = (A >> 10) & 0x0000001F;
        coreInt32 m = (A)       & 0x000003FF;

        if(e == 0)
        {
            if(m == 0)
            {
                return s;
            }
            else
            {
                while(!(m & 0x00000400))
                {
                    e = e -  1;
                    m = m << 1;
                }

                e = e +  1;
                m = m & ~0x00000400;
            }
        }
        else if(e == 31)
        {
            return s | 0x7F800000 | (m << 13);
        }

        e = e + (127 - 15);

        return s | (e << 23) | (m << 13);
    }(iInput));
}


// ****************************************************************
/* convert single-precision float into unsigned 11-bit */
constexpr coreUint16 coreMath::Float32To11(const coreFloat fInput)
{
    ASSERT(fInput >= 0.0f)

    return [](const coreInt32 A)
    {
        coreInt32 e = ((A >> 23) & 0x000000FF) - (127 - 15);
        coreInt32 m = ((A)       & 0x007FFFFF);

        if(e <= 0)
        {
            if(e <= -11)
            {
                return 0;
            }
            else
            {
                m = m | 0x00800000;

                const coreInt32 t = 18 - e;
                const coreInt32 a = (1 << (t - 1)) - 1;
                const coreInt32 b = (m >> t) & 1;

                return (m + a + b) >> t;
            }
        }
        else if(e == 0xFF - (127 - 15))
        {
            if(m == 0)
            {
                return 0x07C0;
            }
            else
            {
                return 0x07C0 | MAX(m >> 17, 1);
            }
        }
        else
        {
            m = m + 0x00000FFF + ((m >> 17) & 1);

            if(m & 0x00800000)
            {
                m = 0;
                e = e + 1;
            }

            if(e >= 31)
            {
                return 0x07C0;
            }
            else
            {
                return (e << 6) | (m >> 17);
            }
        }
    }(coreMath::FloatToBits(fInput));
}


// ****************************************************************
/* convert unsigned 11-bit float into single-precision */
constexpr coreFloat coreMath::Float11To32(const coreUint16 iInput)
{
    return coreMath::BitsToFloat([](const coreInt32 A)
    {
        coreInt32 e = (A >> 6) & 0x0000001F;
        coreInt32 m = (A)      & 0x0000003F;

        if(e == 0)
        {
            if(m == 0)
            {
                return 0;
            }
            else
            {
                while(!(m & 0x00000040))
                {
                    e = e -  1;
                    m = m << 1;
                }

                e = e +  1;
                m = m & ~0x00000040;
            }
        }
        else if(e == 31)
        {
            return 0x7F800000 | (m << 17);
        }

        e = e + (127 - 15);

        return (e << 23) | (m << 17);
    }(iInput));
}


// ****************************************************************
/* convert single-precision float into unsigned 10-bit */
constexpr coreUint16 coreMath::Float32To10(const coreFloat fInput)
{
    ASSERT(fInput >= 0.0f)

    return [](const coreInt32 A)
    {
        coreInt32 e = ((A >> 23) & 0x000000FF) - (127 - 15);
        coreInt32 m = ((A)       & 0x007FFFFF);

        if(e <= 0)
        {
            if(e <= -11)
            {
                return 0;
            }
            else
            {
                m = m | 0x00800000;

                const coreInt32 t = 19 - e;
                const coreInt32 a = (1 << (t - 1)) - 1;
                const coreInt32 b = (m >> t) & 1;

                return (m + a + b) >> t;
            }
        }
        else if(e == 0xFF - (127 - 15))
        {
            if(m == 0)
            {
                return 0x03E0;
            }
            else
            {
                return 0x03E0 | MAX(m >> 18, 1);
            }
        }
        else
        {
            m = m + 0x00000FFF + ((m >> 18) & 1);

            if(m & 0x00800000)
            {
                m = 0;
                e = e + 1;
            }

            if(e >= 31)
            {
                return 0x03E0;
            }
            else
            {
                return (e << 5) | (m >> 18);
            }
        }
    }(coreMath::FloatToBits(fInput));
}


// ****************************************************************
/* convert unsigned 10-bit float into single-precision */
constexpr coreFloat coreMath::Float10To32(const coreUint16 iInput)
{
    return coreMath::BitsToFloat([](const coreInt32 A)
    {
        coreInt32 e = (A >> 5) & 0x0000001F;
        coreInt32 m = (A)      & 0x0000001F;

        if(e == 0)
        {
            if(m == 0)
            {
                return 0;
            }
            else
            {
                while(!(m & 0x00000020))
                {
                    e = e -  1;
                    m = m << 1;
                }

                e = e +  1;
                m = m & ~0x00000020;
            }
        }
        else if(e == 31)
        {
            return 0x7F800000 | (m << 18);
        }

        e = e + (127 - 15);

        return (e << 23) | (m << 18);
    }(iInput));
}


// ****************************************************************
/* control relevant floating-point exceptions (per thread) */
inline void coreMath::ControlExceptions(const coreBool bEnabled)
{
#if defined(_CORE_DEBUG_)

    #if defined(_CORE_SSE_)

        // set in the MXCSR control register (for SSE)
        _MM_SET_EXCEPTION_MASK(bEnabled ? (~(_MM_MASK_OVERFLOW | _MM_MASK_DIV_ZERO | _MM_MASK_INVALID) & _MM_MASK_MASK) : _MM_MASK_MASK);

    #elif defined(_CORE_NEON_)

        // set in the FPCR control register (for NEON, on 64-bit only)
        coreUint64 iValue;
        asm volatile("mrs %0, fpcr" : "=r" (iValue));

        SET_BIT(iValue, 10u, bEnabled)   // OFE (overflow)
        SET_BIT(iValue, 9u,  bEnabled)   // DZE (divide by zero)
        SET_BIT(iValue, 8u,  bEnabled)   // IOE (invalid operation)

        asm volatile("msr fpcr, %0" :: "r" (iValue));

    #endif

    #if defined(_CORE_WINDOWS_)

        // set with Windows function (for x87 and SSE)
        _controlfp(bEnabled ? (~(_EM_OVERFLOW | _EM_ZERODIVIDE | _EM_INVALID) & _MCW_EM) : _MCW_EM, _MCW_EM);

    #elif defined(_CORE_LINUX_)

        // set with Linux/glibc function (for x87 and SSE)
        if(bEnabled) feenableexcept (FE_OVERFLOW | FE_DIVBYZERO | FE_INVALID);
                else fedisableexcept(FE_OVERFLOW | FE_DIVBYZERO | FE_INVALID);

    #endif

#endif
}


// ****************************************************************
/* enable floating-point rounding to nearest even value (per thread) */
inline void coreMath::EnableRoundToNearest()
{
#if defined(_CORE_SSE_)

    // enable in the MXCSR control register (for SSE)
    _MM_SET_ROUNDING_MODE(_MM_ROUND_NEAREST);

#elif defined(_CORE_NEON_)

    // enable in the FPCR control register (for NEON, on 64-bit only)
    coreUint64 iValue;
    asm volatile("mrs %0, fpcr" : "=r" (iValue));

    SET_BITVALUE(iValue, 2u, 22u, 0u)   // RMode (bits [23:22], 0 = round to nearest)

    asm volatile("msr fpcr, %0" :: "r" (iValue));

#endif

#if defined(_CORE_WINDOWS_)

    // enable with Windows function (for x87 and SSE)
    _controlfp(_RC_NEAR, _MCW_RC);

#endif

    // enable with standard function
    std::fesetround(FE_TONEAREST);
}


// ****************************************************************
/* disable denormal results and inputs (per thread) */
inline void coreMath::DisableDenormals()
{
#if defined(_CORE_SSE_)

    // disable in the MXCSR control register (for SSE)
    _MM_SET_FLUSH_ZERO_MODE    (_MM_FLUSH_ZERO_ON);       // calculation results
    _MM_SET_DENORMALS_ZERO_MODE(_MM_DENORMALS_ZERO_ON);   // instruction inputs

#elif defined(_CORE_NEON_)

    // disable in the FPCR control register (for NEON, on 64-bit only)
    coreUint64 iValue;
    asm volatile("mrs %0, fpcr" : "=r" (iValue));

    ADD_BIT(iValue, 24u)   // FZ   (single and double)
    ADD_BIT(iValue, 19u)   // FZ16 (half)

    asm volatile("msr fpcr, %0" :: "r" (iValue));

#endif

#if defined(_CORE_WINDOWS_)

    // disable with Windows function (for x87 and SSE)
    _controlfp(_DN_FLUSH, _MCW_DN);

#endif
}


#endif /* _CORE_GUARD_MATH_H_ */