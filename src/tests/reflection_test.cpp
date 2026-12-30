#include <cstdlib>
#include <print>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "reflection/reflection.hpp"

#define CHECK(expr)                                               \
    if ( !( expr ) )                                              \
    {                                                             \
        std::println( "line {}: failed: {}", __LINE__, #expr );   \
        return EXIT_FAILURE;                                      \
    }

struct Padding
{
    virtual ~Padding() = default;
    int Value = 7;
};

class Machine
{
public:
    static void Reflect( refl::Builder<Machine>& type ) { type.Field<&Machine::m_health>( refl::NET ); }

    virtual ~Machine() = default;
    int GetHealth() const { return m_health; }

private:
    int m_health = 100;
};

// The machine is not at the beginning of the object
class Lift final : public Padding, public Machine
{
public:
    static void Reflect( refl::Builder<Lift>& type )
    {
        type.Base<Machine>();
        type.Field<&Lift::m_open>( refl::NET | refl::SAVE );
        type.Field<&Lift::m_name>( refl::SAVE );
        type.Field<&Lift::m_target>();
    }

    bool IsOpen() const { return m_open; }

private:
    bool m_open = false;
    std::string m_name = "lift";
    glm::vec3 m_target = {1.0f, 2.0f, 3.0f};
};

struct Settings
{
    float Volume = 1.0f;
    static void Reflect( refl::Builder<Settings>& type ) { type.Field<&Settings::Volume>( refl::SAVE ); }
};

class OnlyDeclared;
static_assert( std::string_view( refl::TypeName<OnlyDeclared>() ) == "OnlyDeclared" );
static_assert( std::string_view( refl::TypeName<Settings>() ) == "Settings" );

int main()
{
    const auto type = refl::TypeOf<Lift>();
    CHECK( std::string_view( type.name() ) == "Lift" );

    // Own fields first, then the ones of the parent
    std::vector<std::string> all, sent;
    refl::ForEachField( type, [&]( const auto& field, const refl::Type& owner )
    {
        all.emplace_back( std::string( owner.name() ) + "." + field.name() );
        if ( refl::HasFlag( field, refl::NET ) )
            sent.emplace_back( field.name() );
    } );
    CHECK( ( all == std::vector<std::string>{"Lift.m_open", "Lift.m_name", "Lift.m_target", "Machine.m_health"} ) );
    CHECK( ( sent == std::vector<std::string>{"m_open", "m_health"} ) );

    // A type with NET fields is networked itself
    CHECK( refl::HasFlag( type, refl::NET ) && refl::HasFlag( refl::TypeOf<Machine>(), refl::NET ) );
    CHECK( !refl::HasFlag( refl::TypeOf<Settings>(), refl::NET ) );

    Lift lift;
    CHECK( refl::SetField( type, &lift, "m_open", true ) && lift.IsOpen() );
    CHECK( refl::SetField( type, &lift, "m_health", 42 ) && lift.GetHealth() == 42 );
    CHECK( lift.Value == 7 );

    // Nothing is converted silently and nothing crashes
    CHECK( !refl::SetField( type, &lift, "m_open", 0 ) && lift.IsOpen() );
    CHECK( !refl::SetField( type, &lift, "m_health", std::string( "a lot" ) ) );
    CHECK( !refl::SetField( type, &lift, "m_missing", 1 ) );
    CHECK( !refl::SetField( type, &lift, "m_open", refl::Value{} ) );
    CHECK( !refl::SetField( type, nullptr, "m_open", false ) );

    return EXIT_SUCCESS;
}
