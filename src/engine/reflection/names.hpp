#pragma once

#include <array>
#include <cstddef>
#include <string_view>

namespace refl
{
    //-----------------------------------------------------------------------------
    // Purpose: Get type and field names from the compiler so we don't type them by hand
    //-----------------------------------------------------------------------------
    namespace detail
    {
        template<auto Member>
        consteval std::string_view FindFieldName()
        {
#if defined( _MSC_VER ) && !defined( __clang__ )
            // ...FindFieldName<&Door::m_open>(void)
            std::string_view name = __FUNCSIG__;
            name = name.substr( 0, name.rfind( ">(" ) );
#else
            // ...[Member = &Door::m_open], GCC adds more after a semicolon
            std::string_view name = __PRETTY_FUNCTION__;
            name.remove_prefix( name.find( "Member = " ) );
            name = name.substr( 0, name.find_first_of( ";]" ) );
#endif
            return name.substr( name.rfind( "::" ) + 2 );
        }

        template<typename Type>
        consteval std::string_view FindTypeName()
        {
#if defined( _MSC_VER ) && !defined( __clang__ )
            // ...FindTypeName<class Door>(void)
            constexpr std::string_view start = "FindTypeName<";
            std::string_view name = __FUNCSIG__;
            name = name.substr( 0, name.rfind( ">(" ) );
#else
            constexpr std::string_view start = "Type = ";
            std::string_view name = __PRETTY_FUNCTION__;
            name = name.substr( 0, name.find_first_of( ";]", name.find( start ) ) );
#endif
            name.remove_prefix( name.find( start ) + start.size() );

            for ( const std::string_view prefix: {"class ", "struct ", "enum "} )
            {
                if ( name.starts_with( prefix ) )
                    name.remove_prefix( prefix.size() );
            }

            return name;
        }

        template<std::size_t Size>
        consteval auto ToCString( const std::string_view text )
        {
            std::array<char, Size + 1> result{};
            for ( std::size_t i = 0; i < Size; ++i )
                result[ i ] = text[ i ];

            return result;
        }

        template<auto Member>
        inline constexpr auto FIELD_NAME = ToCString<FindFieldName<Member>().size()>( FindFieldName<Member>() );

        template<typename Type>
        inline constexpr auto TYPE_NAME = ToCString<FindTypeName<Type>().size()>( FindTypeName<Type>() );
    }

    // &Door::m_open -> "m_open"
    template<auto Member>
    constexpr const char* FieldName() { return detail::FIELD_NAME<Member>.data(); }

    // Door -> "Door". A forward declaration is enough
    template<typename Type>
    constexpr const char* TypeName() { return detail::TYPE_NAME<Type>.data(); }
}
