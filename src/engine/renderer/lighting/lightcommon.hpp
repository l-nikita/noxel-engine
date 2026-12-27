#pragma once

namespace render::lighting
{
    constexpr auto MAX_LIGHTS = 64;
    constexpr auto MAX_SHADOWS_MAPS = 4;
    constexpr auto SHADOW_MAP_SIZE = 2048;

    enum LightType
    {
        LIGHT_POINT,
        LIGHT_SPOT,
        LIGHT_DIRECTIONAL,
    };
}
