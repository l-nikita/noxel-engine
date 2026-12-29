#pragma once

#include "common/transform.hpp"

//-----------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
template<typename T>
class Transformable
{
public:
    Transform m_Transform;

    glm::mat4 GetTransformMatrix() const
    {
        return m_Transform.GetTransformMatrix();
    }

    const Transform& GetTransform() const
    {
        return m_Transform;
    }

    T& SetTransform( const Transform& transform )
    {
        m_Transform = transform;
        return static_cast<T &>(*this);
    }

    glm::vec3 GetPosition() const
    {
        return m_Transform.Position;
    }

    T& SetPosition( const glm::vec3& pos )
    {
        m_Transform.Position = pos;
        return static_cast<T &>(*this);
    }

    glm::quat GetRotation() const
    {
        return m_Transform.Rotation;
    }

    T& SetRotation( const glm::quat& rot )
    {
        m_Transform.Rotation = rot;
        return static_cast<T &>(*this);
    }

    glm::vec3 GetScale() const
    {
        return m_Transform.Scale;
    }

    T& SetScale( const glm::vec3& scale )
    {
        m_Transform.Scale = scale;
        return static_cast<T &>(*this);
    }

    T& SetScale( float scale )
    {
        m_Transform.Scale = glm::vec3( scale, scale, scale );
        return static_cast<T &>(*this);
    }

    T& LookAt( const glm::vec3& target, const glm::vec3& up = TRANSFORM_UP )
    {
        m_Transform.LookAt( target, up );
        return static_cast<T &>(*this);
    }

    T& RotateAround( const glm::vec3& pivot, float angle, const glm::vec3& offset, const glm::vec3& axis )
    {
        m_Transform.RotateAround( pivot, angle, offset, axis );
        return static_cast<T &>(*this);
    }

    glm::vec3 Forward() const
    {
        return m_Transform.Forward();
    }

    glm::vec3 Backward() const
    {
        return m_Transform.Backward();
    }

    glm::vec3 Right() const
    {
        return m_Transform.Right();
    }

    glm::vec3 Left() const
    {
        return m_Transform.Left();
    }

    glm::vec3 Up() const
    {
        return m_Transform.Up();
    }

    glm::vec3 Down() const
    {
        return m_Transform.Down();
    }
};
