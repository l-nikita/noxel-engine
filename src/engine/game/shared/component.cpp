#include "game/shared/component.hpp"
#include "game/shared/entity.hpp"

namespace game
{
    Entity& Component::GetOwner() const noexcept
    {
        return *m_owner;
    }

    Scene& Component::GetScene() const noexcept
    {
        return m_owner->GetScene();
    }
}
