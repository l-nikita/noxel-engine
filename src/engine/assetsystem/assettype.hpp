#pragma once

namespace assets
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    enum class Type
    {
        INVALID = 0,
        MATERIAL,
        TEXTURE,
        SHADER,
        MESH, // model source
        MODEL,
        FONT,
        SOUND,
        SOUND_EVENT,
    };
}
