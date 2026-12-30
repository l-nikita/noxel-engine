#pragma once

#include <cstdint>
#include <string_view>
#include <type_traits>

#include <entt/meta/factory.hpp>
#include <entt/meta/meta.hpp>
#include <entt/meta/resolve.hpp>

#include "common/utils.hpp"
#include "reflection/names.hpp"

//-----------------------------------------------------------------------------
// Purpose: Runtime info about types and their fields. Describe your class like this:
//
//     static void Reflect( refl::Builder<Door>& type )
//     {
//         type.Field<&Door::m_open>( refl::NET | refl::SAVE );
//     }
//-----------------------------------------------------------------------------
namespace refl
{
    enum Flags : std::uint8_t
    {
        NONE = 0,
        NET = 1 << 0, // networked to the client
        SAVE = 1 << 1, // goes into save games
    };

    DEFINE_ENUM_FLAG_OPERATORS( Flags );

    using Type = entt::meta_type;
    using Value = entt::meta_any;

    // Registers the type on first use
    template<typename T>
    Type TypeOf();

    // Works for both types and fields
    bool HasFlag( const auto& item, const Flags flag )
    {
        return ( item.template traits<Flags>() & flag ) != 0;
    }

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    template<typename T>
    class Builder final
    {
    public:
        Builder() { entt::meta_factory<T>{}.type( TypeName<T>() ); }

        // Inherit fields of the base class
        template<typename Parent>
        void Base()
        {
            if ( HasFlag( TypeOf<Parent>(), NET ) )
                Networked();

            entt::meta_factory<T>{}.template base<Parent>();
        }

        template<auto Member>
        void Field( const Flags flags = NONE )
        {
            using FieldType = std::remove_cvref_t<decltype( std::declval<T &>().*Member )>;
            static_assert( !std::is_pointer_v<FieldType>, "A pointer cannot be sent or saved" );

            if ( flags & NET )
                Networked();

            entt::meta_factory<T>{}.template data<Member>( FieldName<Member>() ).template traits<Flags>( flags );
        }

        // Network the entity even if there are no NET fields in it and its components
        void Networked() { entt::meta_factory<T>{}.template traits<Flags>( NET ); }
    };

    template<typename T>
    Type TypeOf()
    {
        static const Type type = []
        {
            Builder<T> builder;
            T::Reflect( builder );
            return entt::resolve<T>();
        }();

        return type;
    }

    //-----------------------------------------------------------------------------
    // Purpose: Visit all fields, including the ones from base classes
    // Input  : fn - called as fn( field, owner ), owner is the class that declares it
    //-----------------------------------------------------------------------------
    void ForEachField( const Type& type, auto&& fn )
    {
        for ( const auto& [ id, field ]: type.data() )
            fn( field, type );

        for ( const auto& [ id, parent ]: type.base() )
            ForEachField( parent, fn );
    }

    //-----------------------------------------------------------------------------
    // Purpose: Set a field by name
    // Output : false if there is no such field or the value has a different type
    //-----------------------------------------------------------------------------
    inline bool SetField( const Type& type, void* object, const std::string_view name, const Value& value )
    {
        const auto field = type.data( entt::hashed_string::value( name.data(), name.size() ) );
        auto instance = type.from_void( object );
        return field && field.type() == value.type() && field.set( instance, value );
    }
}
