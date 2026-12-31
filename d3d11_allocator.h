/*
 * Copyright (c) 2013, INTEL CORPORATION
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without modification,
 * are permitted provided that the following conditions are met:
 *
 * Redistributions of source code must retain the above copyright notice,
 * this list of conditions and the following disclaimer.
 * Redistributions in binary form must reproduce the above copyright notice,
 * this list of conditions and the following disclaimer in the documentation and/or
 * other materials provided with the distribution.
 * Neither the name of INTEL CORPORATION nor the names of its contributors may
 * be used to endorse or promote products derived from this software without specific
 * prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
 * IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
 * INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
 * NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA,
 * OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

#pragma once

#include "base_allocator.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <list>
#include <vector>

// application can provide either generic mid from surface or this wrapper
// wrapper distinguishes from generic mid by highest 1 bit
// if it set then remained pointer points to extended structure of memid
// 64 bits system layout
/*----+-----------------------------------------------------------+
|b63=1|63 bits remained for pointer to extended structure of memid|
|b63=0|63 bits from original mfxMemId                             |
+-----+----------------------------------------------------------*/
// 32 bits system layout
/*--+---+--------------------------------------------+
|b31=1|31 bits remained for pointer to extended memid|
|b31=0|31 bits remained for surface pointer          |
+---+---+-------------------------------------------*/
// #pragma warning (disable:4293)
class MFXReadWriteMid
{
    static const std::uintptr_t bits_offset = std::numeric_limits<std::uintptr_t>::digits - 1U;
    static const std::uintptr_t clear_mask = ~(static_cast<std::uintptr_t>(1U) << bits_offset);

  public:
    enum
    {
        // if flag not set it means that read and write
        not_set = 0,
        reuse = 1,
        read = 2,
        write = 4,
    };
    // here mfxmemid might be as MFXReadWriteMid or mfxMemId memid
    explicit MFXReadWriteMid(mfxMemId mid, mfxU8 flag = not_set)
    {
        // setup mid
        m_mid_to_report = reinterpret_cast<mfxMemId>(reinterpret_cast<std::uintptr_t>(&m_mid) |
                                                     (static_cast<std::uintptr_t>(1U) << bits_offset));
        if (0U != (reinterpret_cast<std::uintptr_t>(mid) >> bits_offset))
        {
            // it points to extended structure
            mfxMedIdEx* pMemIdExt = reinterpret_cast<mfxMedIdEx*>(reinterpret_cast<std::uintptr_t>(mid) & clear_mask);
            m_mid.pId = pMemIdExt->pId;
            if (reuse == flag)
            {
                m_mid.read_write = pMemIdExt->read_write;
            }
            else
            {
                m_mid.read_write = flag;
            }
        }
        else
        {
            m_mid.pId = mid;
            if (reuse == flag)
            {
                m_mid.read_write = not_set;
            }
            else
            {
                m_mid.read_write = flag;
            }
        }
    }
    [[nodiscard]] bool isRead() const noexcept { return (0U != (m_mid.read_write & read)) || !m_mid.read_write; }
    [[nodiscard]] bool isWrite() const noexcept { return (0U != (m_mid.read_write & write)) || !m_mid.read_write; }
    /// returns original memid without read write flags
    [[nodiscard]] mfxMemId raw() const noexcept { return m_mid.pId; }
    operator mfxMemId() const { return m_mid_to_report; }

  private:
    struct mfxMedIdEx
    {
        mfxMemId pId;
        mfxU8 read_write;
    };

    mfxMedIdEx m_mid;
    mfxMemId m_mid_to_report;
};

struct ID3D11VideoDevice;
struct ID3D11VideoContext;

struct D3D11AllocatorParams : mfxAllocatorParams
{
    ID3D11Device* pDevice;
    bool bUseSingleTexture;
    DWORD uncompressedResourceMiscFlags;

    explicit D3D11AllocatorParams()
        : pDevice{nullptr}
        , bUseSingleTexture{false}
        , uncompressedResourceMiscFlags{0U}
    {
    }
};

class D3D11FrameAllocator : public BaseFrameAllocator
{
  public:
    explicit D3D11FrameAllocator();
    virtual ~D3D11FrameAllocator();

    virtual mfxStatus Init(mfxAllocatorParams* pParams);
    virtual mfxStatus Close();
    [[nodiscard]] virtual ID3D11Device* GetD3D11Device() { return m_initParams.pDevice; };
    virtual mfxStatus LockFrame(mfxMemId mid, mfxFrameData* ptr);
    virtual mfxStatus UnlockFrame(mfxMemId mid, mfxFrameData* ptr);
    virtual mfxStatus GetFrameHDL(mfxMemId mid, mfxHDL* handle);

  protected:
    static DXGI_FORMAT ConverColortFormat(mfxU32 fourcc);
    virtual mfxStatus CheckRequestType(mfxFrameAllocRequest* request);
    virtual mfxStatus ReleaseResponse(mfxFrameAllocResponse* response);
    virtual mfxStatus AllocImpl(mfxFrameAllocRequest* request, mfxFrameAllocResponse* response);

    D3D11AllocatorParams m_initParams;
    ID3D11DeviceContext* m_pDeviceContext;

    struct TextureResource
    {
        std::vector<mfxMemId> outerMids;
        std::vector<ID3D11Texture2D*> textures;
        std::vector<ID3D11Texture2D*> stagingTexture;
        bool bAlloc;

        explicit TextureResource()
            : bAlloc{true}
        {
        }

        static bool isAllocated(TextureResource& that) { return that.bAlloc; }
        ID3D11Texture2D* GetTexture(mfxMemId id)
        {
            if (outerMids.empty())
            {
                return nullptr;
            }

            return textures[(reinterpret_cast<std::uintptr_t>(id) -
                             reinterpret_cast<std::uintptr_t>(outerMids.front())) %
                            textures.size()];
        }
        UINT GetSubResource(mfxMemId id)
        {
            if (outerMids.empty())
            {
                return 0U;
            }

            return static_cast<UINT>(
                (reinterpret_cast<std::uintptr_t>(id) - reinterpret_cast<std::uintptr_t>(outerMids.front())) /
                textures.size());
        }
        void Release()
        {
            for (std::size_t i{0U}; i < textures.size(); ++i)
            {
                textures[i]->Release();
            }
            textures.clear();

            for (std::size_t i{0U}; i < stagingTexture.size(); ++i)
            {
                stagingTexture[i]->Release();
            }
            stagingTexture.clear();

            // marking texture as deallocated
            bAlloc = false;
        }
    };
    class TextureSubResource
    {
        TextureResource* m_pTarget;
        ID3D11Texture2D* m_pTexture;
        ID3D11Texture2D* m_pStaging;
        UINT m_subResource;

      public:
        explicit TextureSubResource(TextureResource* pTarget = nullptr, mfxMemId id = 0)
            : m_pTarget(pTarget)
            , m_pTexture{nullptr}
            , m_pStaging{nullptr}
            , m_subResource{0U}
        {
            if ((nullptr != m_pTarget) && !m_pTarget->outerMids.empty())
            {
                const std::ptrdiff_t idx =
                    static_cast<std::ptrdiff_t>(reinterpret_cast<std::uintptr_t>(MFXReadWriteMid(id).raw()) -
                                                reinterpret_cast<std::uintptr_t>(m_pTarget->outerMids.front()));
                m_pTexture = m_pTarget->textures[static_cast<std::size_t>(idx) % m_pTarget->textures.size()];
                m_subResource = static_cast<UINT>(idx / static_cast<std::ptrdiff_t>(m_pTarget->textures.size()));
                m_pStaging = m_pTarget->stagingTexture.empty()
                                 ? nullptr
                                 : m_pTarget->stagingTexture[static_cast<std::size_t>(idx)];
            }
        }
        [[nodiscard]] ID3D11Texture2D* GetStaging() const noexcept { return m_pStaging; }
        [[nodiscard]] ID3D11Texture2D* GetTexture() const noexcept { return m_pTexture; }
        [[nodiscard]] UINT GetSubResource() const noexcept { return m_subResource; }
        void Release()
        {
            if (nullptr != m_pTarget)
            {
                m_pTarget->Release();
            }
        }
    };

    TextureSubResource GetResourceFromMid(mfxMemId);

    std::list<TextureResource> m_resourcesByRequest; // each alloc request generates new item in list

    using referenceType = std::list<TextureResource>::iterator;
    std::vector<referenceType> m_memIdMap;
};