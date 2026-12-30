#include "renderer/mesh.hpp"

namespace render
{
    using namespace Diligent;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    Mesh::Mesh( IRenderDevice* device, const assets::MeshData& data )
        : m_indexCount( data.Indices.size() )
    {
        CreateVertexBuffer( device, data );
        CreateIndexBuffer( device, data );

        assert( m_vertexBuffer && m_indexBuffer );
    }

    //-----------------------------------------------------------------------------
    IBuffer* Mesh::GetVertexBuffer() const
    {
        return m_vertexBuffer;
    }

    IBuffer* Mesh::GetIndexBuffer() const
    {
        return m_indexBuffer;
    }

    std::size_t Mesh::GetIndexCount() const
    {
        return m_indexCount;
    }

    //-----------------------------------------------------------------------------
    void Mesh::Draw( IDeviceContext* context ) const
    {
        IBuffer* vertexBuffers[ ] = {m_vertexBuffer};
        constexpr std::uint64_t offsets[ ] = {0};

        context->SetVertexBuffers( 0, std::size( vertexBuffers ), vertexBuffers, offsets,
                                   RESOURCE_STATE_TRANSITION_MODE_TRANSITION, SET_VERTEX_BUFFERS_FLAG_RESET );

        context->SetIndexBuffer( m_indexBuffer, 0, RESOURCE_STATE_TRANSITION_MODE_TRANSITION );

        DrawIndexedAttribs drawAttribs;
        drawAttribs.NumIndices = static_cast<std::uint32_t>(m_indexCount);
        drawAttribs.IndexType = VT_UINT32;

#ifdef _DEBUG
        drawAttribs.Flags = DRAW_FLAG_VERIFY_ALL;
#endif

        context->DrawIndexed( drawAttribs );
    }

    //-----------------------------------------------------------------------------
    void Mesh::CreateVertexBuffer( IRenderDevice* device, const assets::MeshData& data )
    {
        BufferDesc vbDesc;
        vbDesc.Name = "Mesh Vertex Buffer";
        vbDesc.Size = data.Vertices.size() * sizeof( assets::Vertex );
        vbDesc.Usage = USAGE_IMMUTABLE;
        vbDesc.BindFlags = BIND_VERTEX_BUFFER;

        BufferData vbData;
        vbData.pData = data.Vertices.data();
        vbData.DataSize = data.Vertices.size() * sizeof( assets::Vertex );

        device->CreateBuffer( vbDesc, &vbData, &m_vertexBuffer );
    }

    void Mesh::CreateIndexBuffer( IRenderDevice* device, const assets::MeshData& data )
    {
        BufferDesc ibDesc;
        ibDesc.Name = "Mesh Index Buffer";
        ibDesc.Size = data.Indices.size() * sizeof( std::uint32_t );
        ibDesc.Usage = USAGE_IMMUTABLE;
        ibDesc.BindFlags = BIND_INDEX_BUFFER;

        BufferData ibData;
        ibData.pData = data.Indices.data();
        ibData.DataSize = data.Indices.size() * sizeof( std::uint32_t );

        device->CreateBuffer( ibDesc, &ibData, &m_indexBuffer );
    }
}
