///////////////////////////////////////////////////////////
//*-----------------------------------------------------*//
//| Part of the Core Engine (https://www.maus-games.at) |//
//*-----------------------------------------------------*//
//| Copyright (c) 2013 Martin Mauersics                 |//
//| Released under the zlib License                     |//
//*-----------------------------------------------------*//
///////////////////////////////////////////////////////////
#pragma once
#ifndef _CORE_GUARD_DATABUFFER_H_
#define _CORE_GUARD_DATABUFFER_H_

// TODO 5: improve vertex attribute array enable/disable for OGL (ES) 2.0 without vertex array objects, cache current enabled arrays, may need reset
// TODO 5: <old comment style>
// TODO 5: check for GL_ARB_map_buffer_alignment and ASSUME_ALIGNED
// TODO 3: flushing on SyncCreateRead might only be necessary when switching threads (but do I even need sync on the same thread? MapRead will stall and I should use multi-buffering then)
// TODO 2: binding vertex buffers with holes in the binding point indices could cause issues when mixing multiple VBOs with interleaved locations
// TODO 3: support copy buffers (for reading and writing and nothing ?)

// NOTE: superior objects have to handle resource-resets, to refill the buffers


// ****************************************************************
/* data buffer definitions */
#define CORE_VERTEX_SPEC_ZERO       (coreVertexSpec(0u,                              0u, 0u,  false))   // -
#define CORE_VERTEX_SPEC_FLOAT_011  (coreVertexSpec(GL_UNSIGNED_INT_10F_11F_11F_REV, 3u, 4u,  false))   // ARB_vertex_type_10f_11f_11f_rev
#define CORE_VERTEX_SPEC_FLOAT_2X16 (coreVertexSpec(GL_HALF_FLOAT,                   2u, 4u,  false))   // ARB_half_float_vertex
#define CORE_VERTEX_SPEC_FLOAT_4X16 (coreVertexSpec(GL_HALF_FLOAT,                   4u, 8u,  false))   // ARB_half_float_vertex
#define CORE_VERTEX_SPEC_FLOAT_1X32 (coreVertexSpec(GL_FLOAT,                        1u, 4u,  false))   // -
#define CORE_VERTEX_SPEC_FLOAT_2X32 (coreVertexSpec(GL_FLOAT,                        2u, 8u,  false))   // -
#define CORE_VERTEX_SPEC_FLOAT_3X32 (coreVertexSpec(GL_FLOAT,                        3u, 12u, false))   // -
#define CORE_VERTEX_SPEC_FLOAT_4X32 (coreVertexSpec(GL_FLOAT,                        4u, 16u, false))   // -
#define CORE_VERTEX_SPEC_UNORM_210  (coreVertexSpec(GL_UNSIGNED_INT_2_10_10_10_REV,  4u, 4u,  false))   // ARB_vertex_type_2_10_10_10_rev
#define CORE_VERTEX_SPEC_UNORM_4X8  (coreVertexSpec(GL_UNSIGNED_BYTE,                4u, 4u,  false))   // -
#define CORE_VERTEX_SPEC_UNORM_2X16 (coreVertexSpec(GL_UNSIGNED_SHORT,               2u, 4u,  false))   // -
#define CORE_VERTEX_SPEC_UNORM_4X16 (coreVertexSpec(GL_UNSIGNED_SHORT,               4u, 8u,  false))   // -
#define CORE_VERTEX_SPEC_SNORM_210  (coreVertexSpec(GL_INT_2_10_10_10_REV,           4u, 4u,  false))   // ARB_vertex_type_2_10_10_10_rev
#define CORE_VERTEX_SPEC_SNORM_4X8  (coreVertexSpec(GL_BYTE,                         4u, 4u,  false))   // -
#define CORE_VERTEX_SPEC_SNORM_2X16 (coreVertexSpec(GL_SHORT,                        2u, 4u,  false))   // -
#define CORE_VERTEX_SPEC_SNORM_4X16 (coreVertexSpec(GL_SHORT,                        4u, 8u,  false))   // -
#define CORE_VERTEX_SPEC_UINT_4X8   (coreVertexSpec(GL_UNSIGNED_BYTE,                4u, 4u,  true))    // EXT_gpu_shader4
#define CORE_VERTEX_SPEC_UINT_2X16  (coreVertexSpec(GL_UNSIGNED_SHORT,               2u, 4u,  true))    // EXT_gpu_shader4
#define CORE_VERTEX_SPEC_UINT_1X32  (coreVertexSpec(GL_UNSIGNED_INT,                 1u, 4u,  true))    // EXT_gpu_shader4
#define CORE_VERTEX_SPEC_INT_4X8    (coreVertexSpec(GL_BYTE,                         4u, 4u,  true))    // EXT_gpu_shader4
#define CORE_VERTEX_SPEC_INT_2X16   (coreVertexSpec(GL_SHORT,                        2u, 4u,  true))    // EXT_gpu_shader4
#define CORE_VERTEX_SPEC_INT_1X32   (coreVertexSpec(GL_INT,                          1u, 4u,  true))    // EXT_gpu_shader4

#define CORE_VERTEXBUFFER_ATTRIBUTES (16u)   // max number of vertex attribute locations (OpenGL minimum, and same as vertex buffer binding point indices)

enum coreDataBufferStorage : coreUint8
{
    CORE_DATABUFFER_STORAGE_UNDEFINED          = 0x00u,   // not yet defined
    CORE_DATABUFFER_STORAGE_STATIC             = 0x01u,   // fast static buffer        (1 -> N, STATIC_DRAW)
    CORE_DATABUFFER_STORAGE_DYNAMIC            = 0x02u,   // writable dynamic buffer   (N -> N, DYNAMIC_DRAW), normal mapped if supported
    CORE_DATABUFFER_STORAGE_DYNAMIC_PERSISTENT = 0x06u,   // writable dynamic buffer   (N -> N, DYNAMIC_DRAW), persistent mapped if supported
    CORE_DATABUFFER_STORAGE_STREAM             = 0x08u,   // temporary buffer          (1 -> 1, STREAM_DRAW)
    CORE_DATABUFFER_STORAGE_READ               = 0x10u    // readable temporary buffer (1 <- 1, STREAM_READ)
};
ENABLE_BITWISE(coreDataBufferStorage)

enum coreDataBufferMap : coreUint8
{
    CORE_DATABUFFER_MAP_INVALIDATE_ALL = GL_MAP_INVALIDATE_BUFFER_BIT,                             // invalidate complete buffer   (best for complete updates)
    CORE_DATABUFFER_MAP_UNSYNCHRONIZED = GL_MAP_INVALIDATE_RANGE_BIT | GL_MAP_UNSYNCHRONIZED_BIT   // map and unmap unsynchronized (best for partial updates)
};


// ****************************************************************
/* vertex specification structure */
struct coreVertexSpec final
{
    coreUint16 iType;         // vertex data type (e.g. GL_FLOAT)
    coreUint8  iComponents;   // number of components
    coreUint8  iBytes;        // size per instance
    coreBool   bInteger;      // handled as pure integer attribute (instead of UNORM/SNORM)

    coreVertexSpec() = default;
    constexpr coreVertexSpec(const GLenum iType, const coreUint8 iComponents, const coreUint8 iBytes, const coreBool bInteger)noexcept;
};


// ****************************************************************
/* data buffer class */
class coreDataBuffer
{
private:
    GLuint                m_iIdentifier;        // data buffer identifier
    coreDataBufferStorage m_eStorageType;       // storage type

    coreUint16 m_iTarget;                       // buffer target (e.g. GL_ARRAY_BUFFER)
    coreUint32 m_iSize;                         // data size in bytes
    coreUint32 m_iFallbackSize;                 // current size of fallback memory (if regular mapping is not supported)

    coreByte*  m_pPersistentBuffer;             // pointer to persistent mapped buffer (or fallback memory)
    coreUint32 m_iMapOffset;                    // current mapping offset
    coreUint32 m_iMapLength;                    // current mapping length

    coreSync m_Sync;                            // sync object for reliable access (unsynchronized, persistent mapped)

    static coreMap<GLenum, GLuint> s_aiBound;   // data buffer objects currently associated with buffer targets <target, identifier>


public:
    constexpr coreDataBuffer()noexcept;
    inline coreDataBuffer(coreDataBuffer&& m)noexcept;
    ~coreDataBuffer();

    CUSTOM_COPY(coreDataBuffer)

    /* assignment operations */
    coreDataBuffer& operator = (coreDataBuffer&& m)noexcept;

    /* control the data buffer object */
    void Create(const GLenum iTarget, const coreUint32 iSize, const void* pData, const coreDataBufferStorage eStorageType);
    void Delete();

    /* bind and unbind the data buffer object */
    inline void       Bind     ()const                                                                             {ASSERT(m_iIdentifier)        coreDataBuffer::Bind     (m_iTarget, m_iIdentifier);}
    inline coreStatus BindBase (const coreUint8 iBinding)const                                                     {ASSERT(m_iIdentifier) return coreDataBuffer::BindBase (m_iTarget, m_iIdentifier, iBinding);}
    inline coreStatus BindRange(const coreUint8 iBinding, const coreUint32 iOffset, const coreUint32 iLength)const {ASSERT(m_iIdentifier) return coreDataBuffer::BindRange(m_iTarget, m_iIdentifier, iBinding, iOffset, iLength);}
    static void       Bind     (const GLenum iTarget, const GLuint iIdentifier);
    static coreStatus BindBase (const GLenum iTarget, const GLuint iIdentifier, const coreUint8 iBinding);
    static coreStatus BindRange(const GLenum iTarget, const GLuint iIdentifier, const coreUint8 iBinding, const coreUint32 iOffset, const coreUint32 iLength);
    static void       Unbind   (const GLenum iTarget, const coreBool bFull);

    /* map buffer memory */
    RETURN_RESTRICT coreByte* MapWrite(const coreUint32 iOffset, const coreUint32 iLength, const coreDataBufferMap eMapType);
    RETURN_RESTRICT coreByte* MapRead (const coreUint32 iOffset, const coreUint32 iLength);
    void                      Unmap   ();

    /* copy buffer memory */
    coreStatus Copy(const coreUint32 iReadOffset, const coreUint32 iWriteOffset, const coreUint32 iLength, coreDataBuffer* OUTPUT pDestination)const;

    /* protect buffer memory up to now */
    inline void       SyncCreateWrite(const coreDataBufferMap eMapType) {ASSERT(this->IsWritable()) if(CORE_GL_SUPPORT(ARB_map_buffer_range) && ((eMapType == CORE_DATABUFFER_MAP_UNSYNCHRONIZED) || this->IsPersistent())) m_Sync.Create(CORE_SYNC_CREATE_NORMAL);}
    inline void       SyncCreateRead ()                                 {ASSERT(this->IsReadable()) m_Sync.Create(CORE_SYNC_CREATE_FLUSHED);}
    inline coreStatus SyncCheck      (const coreUint64 iNanoWait)       {return m_Sync.Check(iNanoWait);}

    /* reset content of the data buffer object */
    coreStatus Clear(const coreTextureSpec oTextureSpec, const void* pData = NULL);
    coreStatus Invalidate();

    /* check for current buffer status */
    inline coreBool IsWritable  ()const {return HAS_FLAG(m_eStorageType, CORE_DATABUFFER_STORAGE_DYNAMIC);}
    inline coreBool IsReadable  ()const {return HAS_FLAG(m_eStorageType, CORE_DATABUFFER_STORAGE_READ);}
    inline coreBool IsPersistent()const {return (m_pPersistentBuffer && !m_iFallbackSize);}
    inline coreBool IsMapped    ()const {return (m_iMapLength  != 0u);}
    inline coreBool IsValid     ()const {return (m_iIdentifier != 0u);}

    /* get object properties */
    inline const GLuint&                GetIdentifier ()const {return m_iIdentifier;}
    inline const coreDataBufferStorage& GetStorageType()const {return m_eStorageType;}
    inline       GLenum                 GetTarget     ()const {return m_iTarget;}
    inline const coreUint32&            GetSize       ()const {return m_iSize;}
};


// ****************************************************************
/* vertex buffer class */
class coreVertexBuffer final : public coreDataBuffer
{
private:
    /* vertex attribute array structure */
    struct coreAttribute final
    {
        coreVertexSpec oSpec;           // vertex specification (format)
        coreUint8      iLocation;       // attribute location
        coreUint8      iBufferOffset;   // offset within the vertex buffer (multiplied with number of vertices)
        coreUint8      iVertexOffset;   // offset within the vertex
    };

    /* vertex stream structure */
    struct coreStream final
    {
        coreUint8 iBinding;   // vertex buffer binding point index
        coreUint8 iStride;    // stride between vertices
    };


private:
    coreUint32 m_iNumVertices;                     // number of vertices
    coreUint8  m_iVertexSize;                      // size of each vertex in bytes

    coreList<coreAttribute>        m_aAttribute;   // defined vertex attribute arrays
    coreMap<coreUint8, coreStream> m_aStream;      // accumulated vertex streams <buffer offset, data>


public:
    coreVertexBuffer()noexcept;
    coreVertexBuffer(coreVertexBuffer&& m)noexcept;
    ~coreVertexBuffer();

    CUSTOM_COPY(coreVertexBuffer)

    /* assignment operations */
    coreVertexBuffer& operator = (coreVertexBuffer&& m)noexcept;

    /* control the vertex buffer object */
    void Create(const coreUint32 iNumVertices, const coreUint8 iVertexSize, const void* pVertexData, const coreDataBufferStorage eStorageType);
    void Delete();

    /* define and activate the vertex structure */
    void DefineAttribute(const coreUint8 iLocation, const coreVertexSpec oSpec, const coreUint8 iBufferOffset, const coreUint8 iVertexOffset);
    void Activate       (const coreUint8 iDivisor);

    /* get object properties */
    inline const coreUint32& GetNumVertices()const {return m_iNumVertices;}
    inline const coreUint8&  GetVertexSize ()const {return m_iVertexSize;}
};


// ****************************************************************
/* uniform buffer class */
class coreUniformBuffer final : public coreDataBuffer
{
private:
    coreUint8  m_iBinding;    // uniform buffer binding point index
    coreUint32 m_iBaseSize;   // size of the buffer base in bytes


public:
    coreUniformBuffer()noexcept;
    coreUniformBuffer(coreUniformBuffer&& m)noexcept;
    ~coreUniformBuffer();

    CUSTOM_COPY(coreUniformBuffer)

    /* assignment operations */
    coreUniformBuffer& operator = (coreUniformBuffer&& m)noexcept;

    /* control the uniform buffer object */
    coreStatus Create(const coreUint8 iBinding, const coreUint32 iBaseSize);
    void       Delete();

    /* map and bind buffer base */
    RETURN_RESTRICT coreByte* MapWriteBase();

    /* get object properties */
    inline const coreUint8&  GetBinding ()const {return m_iBinding;}
    inline const coreUint32& GetBaseSize()const {return m_iBaseSize;}
};


// ****************************************************************
/* constructor */
constexpr coreVertexSpec::coreVertexSpec(const GLenum iType, const coreUint8 iComponents, const coreUint8 iBytes, const coreBool bInteger)noexcept
: iType       (iType)
, iComponents (iComponents)
, iBytes      (iBytes)
, bInteger    (bInteger)
{
    ASSERT(iType <= UINT16_MAX)
}


// ****************************************************************
/* constructor */
constexpr coreDataBuffer::coreDataBuffer()noexcept
: m_iIdentifier       (0u)
, m_eStorageType      (CORE_DATABUFFER_STORAGE_UNDEFINED)
, m_iTarget           (0u)
, m_iSize             (0u)
, m_iFallbackSize     (0u)
, m_pPersistentBuffer (NULL)
, m_iMapOffset        (0u)
, m_iMapLength        (0u)
, m_Sync              ()
{
}

inline coreDataBuffer::coreDataBuffer(coreDataBuffer&& m)noexcept
: m_iIdentifier       (std::exchange(m.m_iIdentifier, 0u))
, m_eStorageType      (m.m_eStorageType)
, m_iTarget           (m.m_iTarget)
, m_iSize             (m.m_iSize)
, m_iFallbackSize     (m.m_iFallbackSize)
, m_pPersistentBuffer (m.m_pPersistentBuffer)
, m_iMapOffset        (m.m_iMapOffset)
, m_iMapLength        (m.m_iMapLength)
, m_Sync              (std::move(m.m_Sync))
{
}


#endif /* _CORE_GUARD_DATABUFFER_H_ */