#pragma once

#include "ifilesystem.hpp"

namespace fs
{
    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    class FileSystem : public IFileSystem
    {
    public:
        SYSTEM_METADATA( FILESYSTEM, "FileSystem" );

    public:
        explicit FileSystem( const std::vector<Path>& roots );

        SysInit Initialize() override;
        void Shutdown() override;

        bool Exists( const Path& path ) const override;
        bool IsDirectory( const Path& path ) const override;

        Path Relative( const Path& path, const Path& basePath ) const override;
        Path Relative( const Path& path ) const override;

        Path Absolute( const Path& path ) const override;

        std::expected<ByteBuffer, std::string> Read( const Path& path ) const override;
        std::expected<std::string, std::string> ReadText( const Path& path ) const override;

        bool Write( const Path& path, const ByteBuffer& data ) const override;
        bool WriteText( const Path& path, std::string_view text ) const override;

        void SearchFiles() override;
        const Files& GetAllFiles() const override;

        const std::vector<Path>& GetRoots() const override;

    private:
        Files m_files;
        std::vector<Path> m_roots;
    };
}
