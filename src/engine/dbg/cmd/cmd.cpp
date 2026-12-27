#include <algorithm>
#include <charconv>
#include <chrono>
#include <format>
#include <optional>

#include "cmd.hpp"

#include <iostream>

namespace cmd
{
    void CMD::Setup()
    {
        RegisterCommand( "help", "", [this]()
        {
            LogHelp();
        } );

        RegisterCommand( "clear", "Clear console logs.", [this]()
        {
            ClearLogs();
        } );

        RegisterVar( "test_var", "test", false );
        RegisterVar( "test_var_str", "test", "Sex" );
        RegisterVar( "test_var_int", "test", 100 );
        RegisterVar( "test_var_fl", "test", 3.0f );
    }

    void CMD::RegisterCommand( const std::string& name, const std::string& desc, const std::function<void()>& func )
    {
        if ( IsCommandExist( name ) )
        {
            LogMsg( "Couldn't register command [" + name + "] because it already exists.", WARNING, CONSOLE );
            return;
        }

        m_commands.emplace( name, Command( name, desc, func ) );
    }

    bool CMD::IsCommandExist( const std::string& name )
    {
        if ( auto it = m_commands.find( name ); it != m_commands.end() )
            return true;

        return false;
    }

    void CMD::Execute( const std::string& name )
    {
        auto tokens = Tokenize( name );
        if ( tokens.empty() )
            return;

        const std::string& cmd = tokens[ 0 ];

        bool isCommand = IsCommandExist( cmd );
        bool isConVar = IsVarExist( cmd );

        if ( !isCommand && !isConVar )
        {
            LogMsg( "Unknown command: " + cmd, DEFAULT, CONSOLE );
            return;
        }

        LogMsg( "] " + name, DEFAULT, CONSOLE );

        if ( isCommand )
        {
            m_commands[ cmd ].Func();
        } else if ( isConVar )
        {
            if ( tokens.size() == 1 )
            {
                auto& var = m_vars[ cmd ];
                LogMsg( cmd + " = " + var.ValueToString(), DEFAULT, CONSOLE );
            } else
            {
                const std::string& valueStr = tokens[ 1 ];
                const auto& current = m_vars[ cmd ].Value;

                auto value = ConvertStringToVarValue( valueStr );
                if ( std::holds_alternative<std::string>( current ) )
                    value = valueStr;
                else if ( std::holds_alternative<float>( current ) && std::holds_alternative<int>( value ) )
                    value = static_cast<float>(std::get<int>( value ));

                SetVar( cmd, value );
            }
        }
    }

    void CMD::RegisterVar( const std::string& name, const std::string& desc, const VarValue& defValue,
                           const VarCallback& callback )
    {
        if ( IsVarExist( name ) )
        {
            LogMsg( "Couldn't register console var [" + name + "] because it already exists.", WARNING, CONSOLE );
            return;
        }

        m_vars.emplace( name, Var( name, desc, defValue, callback ) );
    }

    bool CMD::IsVarExist( const std::string& name )
    {
        if ( auto it = m_vars.find( name ); it != m_vars.end() )
            return true;

        return false;
    }

    void CMD::SetVar( const std::string& name, const VarValue& value )
    {
        if ( !IsVarExist( name ) )
            return;

        auto& var = m_vars[ name ];

        if ( var.Value.index() != value.index() )
        {
            LogMsg( "Type mismatch for variable [" + name + "]", WARNING, CONSOLE );
            return;
        }

        if ( var.Callback )
            var.Callback( var.Value, value );

        var.Value = value;
    }

    std::optional<VarValue> CMD::GetVarValue( const std::string& name ) const
    {
        auto it = m_vars.find( name );
        if ( it != m_vars.end() )
            return it->second.Value;

        return std::nullopt;
    }

    Commands& CMD::GetCommands()
    {
        return m_commands;
    }

    Vars& CMD::GetVars()
    {
        return m_vars;
    }

    Logs& CMD::GetLogs()
    {
        return m_logs;
    }

    std::vector<std::string> CMD::Tokenize( const std::string& input )
    {
        std::vector<std::string> tokens;
        bool inQuotes = false;
        std::string current;

        for ( char c: input )
        {
            if ( c == '"' )
            {
                inQuotes = !inQuotes;
                continue; // skip the quote itself
            }

            if ( c == ' ' && !inQuotes )
            {
                if ( !current.empty() )
                {
                    tokens.push_back( current );
                    current.clear();
                }
            } else
                current += c;
        }

        if ( !current.empty() )
            tokens.push_back( current );

        return tokens;
    }

    VarValue CMD::ConvertStringToVarValue( const std::string& input )
    {
        std::string trimmed = input;
        trimmed.erase( 0, trimmed.find_first_not_of( " \t\n\r" ) );
        trimmed.erase( trimmed.find_last_not_of( " \t\n\r" ) + 1 );

        std::string lower = trimmed;
        std::ranges::transform( lower, lower.begin(), ::tolower );

        // Bool check
        if ( lower == "true" )
            return true;

        if ( lower == "false" )
            return false;

        // Try int
        int intVal;
        auto [ p1, ec1 ] = std::from_chars( trimmed.data(), trimmed.data() + trimmed.size(), intVal );
        if ( ec1 == std::errc() && p1 == trimmed.data() + trimmed.size() )
            return intVal;

        // Try float
        try
        {
            size_t idx;
            float floatVal = std::stof( trimmed, &idx );
            if ( idx == trimmed.size() )
                return floatVal;
        } catch ( ... )
        {
        }

        return trimmed;
    }

    void CMD::LogMsg( const std::string& msg, LogType type, LogCategory category,
                      TimePoint time )
    {
        auto timeT = std::chrono::system_clock::to_time_t( time );
        m_logs.emplace_back( msg, timeT, type, category );

        auto localTime = std::chrono::current_zone()->to_local( time );

        auto typeStr = LogTypeToString( type );
        auto categoryStr = ( category != NONE ) ? LogCategoryToString( category ) : "";

        auto formatedMsg = std::format( "[ {:8} | {:12} | {:%F %T} ] {}", typeStr, categoryStr, localTime, msg );
        if ( type == FATAL_ERROR )
            std::cerr << formatedMsg << std::endl;
        else
            std::cout << formatedMsg << std::endl;
    }

    void CMD::ClearLogs()
    {
        m_logs.clear();
    }

    void CMD::LogHelp()
    {
        LogMsg( "//-------- COMMANDS --------", DEFAULT, CONSOLE );
        for ( auto it = m_commands.begin(); it != m_commands.end(); ++it )
        {
            if ( it->first != "help" )
            {
                auto& desc = it->second.Desc;
                if ( desc.empty() )
                    LogMsg( it->first, DEFAULT, CONSOLE );
                else
                    LogMsg( it->first + " - " + it->second.Desc, DEFAULT, CONSOLE );
            }
        }

        LogMsg( "//-------- VARS --------", DEFAULT, CONSOLE );
        for ( auto it = m_vars.begin(); it != m_vars.end(); ++it )
        {
            auto& desc = it->second.Desc;
            if ( desc.empty() )
                LogMsg( it->first + " = " + it->second.ValueToString(), DEFAULT, CONSOLE );
            else
                LogMsg(
                    it->first + " = " + it->second.ValueToString() + " [ default: " + it->second.DefValueToString() +
                    " ] - " + it->second.Desc, DEFAULT, CONSOLE );
        }
    }

    void RegisterCommand( const std::string& name, const std::string& desc, const std::function<void()>& func )
    {
        CMD::Get().RegisterCommand( name, desc, func );
    }

    void RegisterVar( const std::string& name, const std::string& desc, const VarValue& defValue,
                      const VarCallback& callback )
    {
        CMD::Get().RegisterVar( name, desc, defValue, callback );
    }

    void Execute( const std::string& name )
    {
        CMD::Get().Execute( name );
    }
}
