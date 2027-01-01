#include "physics/jolt/jphysicsworld.hpp"

#include <algorithm>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/CapsuleShape.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Collision/Shape/RotatedTranslatedShape.h>
#include <Jolt/Physics/Collision/Shape/SphereShape.h>

#include "dbg/debug.hpp"

namespace phys
{
    //-----------------------------------------------------------------------------
    static JPH::Shape::ShapeResult CreateShape( const BoxShape& box )
    {
        // Jolt rejects boxes thinner than their rounding
        const auto& size = box.HalfExtents;
        const float rounding = std::min( {JPH::cDefaultConvexRadius, size.x, size.y, size.z} );

        return JPH::BoxShapeSettings( utils::JPH_Vec3_GLM( size ), rounding ).Create();
    }

    static JPH::Shape::ShapeResult CreateShape( const SphereShape& sphere )
    {
        return JPH::SphereShapeSettings( sphere.Radius ).Create();
    }

    static JPH::Shape::ShapeResult CreateShape( const CapsuleShape& capsule )
    {
        return JPH::CapsuleShapeSettings( 0.5f * capsule.Height - capsule.Radius, capsule.Radius ).Create();
    }

    static JPH::Shape::ShapeResult CreateShape( const MeshShape& mesh )
    {
        // Jolt doesn't check these
        const bool isValid = mesh.Indices.size() % 3 == 0 && std::ranges::all_of( mesh.Indices, [&]( const auto index )
        {
            return index < mesh.Vertices.size();
        } );

        if ( !isValid )
        {
            JPH::Shape::ShapeResult error;
            error.SetError( "Mesh has invalid indices" );
            return error;
        }

        JPH::VertexList vertices;
        for ( const auto& vertex: mesh.Vertices )
            vertices.push_back( {vertex.x, vertex.y, vertex.z} );

        JPH::IndexedTriangleList triangles;
        for ( std::size_t i = 0; i < mesh.Indices.size(); i += 3 )
            triangles.push_back( {mesh.Indices[ i ], mesh.Indices[ i + 1 ], mesh.Indices[ i + 2 ], 0} );

        return JPH::MeshShapeSettings( std::move( vertices ), std::move( triangles ) ).Create();
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    BodyId JPhysicsWorld::CreateBody( const BodyDesc& desc, const glm::vec3& position, const glm::quat& rotation )
    {
        if ( desc.Type != BodyType::STATIC && std::holds_alternative<MeshShape>( desc.Shape ) )
        {
            CMD_ERROR( "Only static bodies can have a mesh shape", cmd::PHYSICS );
            return {};
        }

        auto shape = std::visit( []( const auto& value ) { return CreateShape( value ); }, desc.Shape );

        const bool hasOffset = desc.Offset != glm::vec3( 0.0f )
                               || desc.OffsetRotation != glm::identity<glm::quat>();

        if ( shape.IsValid() && hasOffset )
        {
            shape = JPH::RotatedTranslatedShapeSettings(
                utils::JPH_Vec3_GLM( desc.Offset ),
                utils::JPH_Quat_GLM( glm::normalize( desc.OffsetRotation ) ),
                shape.Get() ).Create();
        }

        if ( !shape.IsValid() )
        {
            CMD_ERROR( "Failed to create body shape: " + std::string( shape.GetError() ), cmd::PHYSICS );
            return {};
        }

        const auto motionType = desc.Type == BodyType::STATIC
                                    ? JPH::EMotionType::Static
                                    : desc.Type == BodyType::KINEMATIC
                                          ? JPH::EMotionType::Kinematic
                                          : JPH::EMotionType::Dynamic;

        JPH::BodyCreationSettings settings(
            shape.Get(),
            utils::JPH_Vec3_GLM( position ),
            utils::JPH_Quat_GLM( glm::normalize( rotation ) ),
            motionType,
            desc.Type == BodyType::STATIC ? Layers::NON_MOVING : Layers::MOVING );
        settings.mUserData = desc.UserData;

        const auto id = m_system.GetBodyInterface().CreateAndAddBody( settings, JPH::EActivation::Activate );
        if ( id.IsInvalid() )
            CMD_ERROR( "Failed to create body: too many bodies in the world", cmd::PHYSICS );

        return {id.GetIndexAndSequenceNumber()};
    }
}
