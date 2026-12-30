#pragma once

#include <Common/interface/RefCntAutoPtr.hpp>

#include "assetsystem/meshdata.hpp"
#include "renderer/rendersystem.hpp"

namespace render
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class Mesh
    {
    public:
        Mesh( IRenderDevice* device, const assets::MeshData& data );

        IBuffer* GetVertexBuffer() const;
        IBuffer* GetIndexBuffer() const;
        std::size_t GetIndexCount() const;

        void Draw( IDeviceContext* context ) const;

    private:
        Diligent::RefCntAutoPtr<IBuffer> m_vertexBuffer;
        Diligent::RefCntAutoPtr<IBuffer> m_indexBuffer;
        std::size_t m_indexCount;

    private:
        void CreateVertexBuffer( IRenderDevice* device, const assets::MeshData& data );
        void CreateIndexBuffer( IRenderDevice* device, const assets::MeshData& data );
    };
}
