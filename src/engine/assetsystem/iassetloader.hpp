#pragma once

namespace assets
{
    //-----------------------------------------------------------------------------

    struct Asset;

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    enum class AssetErrorCode
    {
        INVALID_FILESYSTEM,
        INVALID_ASSET,
        READ_FAILED,
        PARSE_FAILED,
        INVALID_FORMAT,
        INVALID_PARAMETER,
        INVALID_DATA,
        DEPENDENCY_NOT_FOUND,
        EXCEPTION
    };

    struct AssetError
    {
        AssetErrorCode Code;
        std::string Message;
        fs::Path Path;
    };

    //-----------------------------------------------------------------------------
    //
    //-----------------------------------------------------------------------------
    template<typename T>
    class IAssetLoader
    {
    public:
        virtual ~IAssetLoader() = default;

        std::expected<T*, AssetError> Load( fs::IFileSystem* fileSystem, const Asset* asset )
        {
            if ( !fileSystem )
                return std::unexpected(
                    AssetError{AssetErrorCode::INVALID_FILESYSTEM, "Filesystem is invalid", {}}
                );

            if ( !asset )
                return std::unexpected(
                    AssetError{AssetErrorCode::INVALID_ASSET, "Asset is invalid", {}}
                );

            try
            {
                return LoadImpl( fileSystem, asset );
            } catch ( const nlohmann::json::parse_error& e )
            {
                return std::unexpected( AssetError{
                    AssetErrorCode::PARSE_FAILED,
                    e.what(),
                    asset->Path
                } );
            } catch ( const nlohmann::json::exception& e )
            {
                return std::unexpected( AssetError{
                    AssetErrorCode::INVALID_FORMAT,
                    e.what(),
                    asset->Path
                } );
            } catch ( const std::exception& e )
            {
                return std::unexpected( AssetError{
                    AssetErrorCode::EXCEPTION,
                    e.what(),
                    asset->Path
                } );
            }
        }

        virtual std::expected<T*, AssetError> LoadImpl( fs::IFileSystem* fileSystem, const Asset* asset ) = 0;
    };
}
