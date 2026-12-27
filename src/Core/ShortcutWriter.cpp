#include "Core/ShortcutWriter.h"

#include "Core/KnownFolders.h"
#include "Core/SystemError.h"

#include <windows.h>
#include <shobjidl_core.h>
#include <shlguid.h>
#include <propsys.h>

#include <wil/com.h>

#include <system_error>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "uuid.lib")

namespace ClaudeSwitcher::Core
{
    namespace
    {
        wil::com_ptr_nothrow<IShellLinkW> MakeLink(ShortcutSpec const& spec)
        {
            wil::com_ptr_nothrow<IShellLinkW> link;
            ThrowIfFailed(
                CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link)),
                "Creating the shortcut");
            ThrowIfFailed(link->SetPath(spec.Target.c_str()), "Setting the shortcut target");
            ThrowIfFailed(link->SetArguments(spec.Arguments.c_str()), "Setting the shortcut arguments");
            ThrowIfFailed(link->SetDescription(spec.Description.c_str()), "Setting the shortcut description");
            ThrowIfFailed(link->SetWorkingDirectory(spec.WorkingDirectory.c_str()), "Setting the shortcut folder");
            if (!spec.IconPath.empty())
            {
                ThrowIfFailed(link->SetIconLocation(spec.IconPath.c_str(), 0), "Setting the shortcut icon");
            }
            return link;
        }

        void SetLinkTitle(wil::com_ptr_nothrow<IShellLinkW> const& link, std::wstring const& title)
        {
            // PKEY_Title, the text a jump list shows for the link.
            constexpr PROPERTYKEY TitleKey{ { 0xF29F85E0, 0x4FF9, 0x1068, { 0xAB, 0x91, 0x08, 0x00, 0x2B, 0x27, 0xB3, 0xD9 } }, 2 };
            auto const properties = link.try_query<IPropertyStore>();
            if (!properties)
            {
                ThrowIfFailed(E_NOINTERFACE, "Naming the jump list entry");
            }
            PROPVARIANT value{};
            value.vt = VT_LPWSTR;
            value.pwszVal = const_cast<wchar_t*>(title.c_str()); // SetValue copies it, so it is never cleared here.
            ThrowIfFailed(properties->SetValue(TitleKey, value), "Naming the jump list entry");
            ThrowIfFailed(properties->Commit(), "Naming the jump list entry");
        }
    }

    std::wstring SanitizeFileName(std::wstring_view name)
    {
        constexpr std::wstring_view Forbidden = L"<>:\"/\\|?*";
        std::wstring sanitized;
        sanitized.reserve(name.size());
        for (auto const c : name)
        {
            auto const replace = c < 0x20 || Forbidden.find(c) != std::wstring_view::npos;
            sanitized.push_back(replace ? L'_' : c);
        }
        for (auto i = sanitized.size(); i > 0 && (sanitized[i - 1] == L'.' || sanitized[i - 1] == L' '); --i)
        {
            sanitized[i - 1] = L'_';
        }
        return sanitized.empty() ? std::wstring{ L"_" } : sanitized;
    }

    std::wstring ShortcutFileNameFor(std::wstring_view profileName)
    {
        return L"Claude (" + SanitizeFileName(profileName) + L").lnk";
    }

    std::filesystem::path ShortcutFolderFor(ShortcutLocation location)
    {
        switch (location)
        {
        case ShortcutLocation::Desktop:
            return GetKnownFolderPath(KnownFolder::Desktop);
        case ShortcutLocation::StartMenu:
            return GetKnownFolderPath(KnownFolder::StartMenuPrograms) / L"Claude Profiles";
        }
        return GetKnownFolderPath(KnownFolder::Desktop);
    }

    std::filesystem::path ShortcutPathFor(ShortcutLocation location, std::wstring_view profileName)
    {
        return ShortcutFolderFor(location) / ShortcutFileNameFor(profileName);
    }

    void WriteShortcut(ShortcutSpec const& spec)
    {
        std::error_code folderError;
        std::filesystem::create_directories(spec.Location.parent_path(), folderError);
        if (folderError)
        {
            throw std::system_error(folderError, "Creating the shortcut folder");
        }

        auto const link = MakeLink(spec);
        auto const file = link.try_query<IPersistFile>();
        if (!file)
        {
            ThrowIfFailed(E_NOINTERFACE, "Saving the shortcut");
        }
        ThrowIfFailed(file->Save(spec.Location.c_str(), TRUE), "Saving the shortcut");
    }

    void WriteJumpList(std::wstring const& appUserModelId, std::vector<JumpListEntry> const& entries)
    {
        wil::com_ptr_nothrow<IObjectCollection> links;
        ThrowIfFailed(
            CoCreateInstance(CLSID_EnumerableObjectCollection, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&links)),
            "Creating the jump list");
        for (auto const& entry : entries)
        {
            auto const link = MakeLink(entry.Shortcut);
            SetLinkTitle(link, entry.Title);
            ThrowIfFailed(links->AddObject(link.get()), "Filling the jump list");
        }

        wil::com_ptr_nothrow<ICustomDestinationList> list;
        ThrowIfFailed(
            CoCreateInstance(CLSID_DestinationList, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&list)),
            "Creating the jump list");
        ThrowIfFailed(list->SetAppID(appUserModelId.c_str()), "Creating the jump list");
        UINT slots = 0;
        wil::com_ptr_nothrow<IObjectArray> removed;
        ThrowIfFailed(list->BeginList(&slots, IID_PPV_ARGS(&removed)), "Creating the jump list");
        ThrowIfFailed(list->AddUserTasks(links.get()), "Filling the jump list");
        ThrowIfFailed(list->CommitList(), "Saving the jump list");
    }

    std::optional<std::wstring> ReadShortcutArguments(std::filesystem::path const& location)
    {
        wil::com_ptr_nothrow<IShellLinkW> link;
        if (FAILED(CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&link))))
        {
            return std::nullopt;
        }
        auto const file = link.try_query<IPersistFile>();
        if (!file || FAILED(file->Load(location.c_str(), STGM_READ)))
        {
            return std::nullopt;
        }

        // INFOTIPSIZE (1024) is the documented upper bound for shortcut arguments.
        constexpr std::size_t MaxArguments = 1024;
        std::wstring arguments(MaxArguments, L'\0');
        if (FAILED(link->GetArguments(arguments.data(), static_cast<int>(arguments.size()))))
        {
            return std::nullopt;
        }
        arguments.resize(wcsnlen(arguments.c_str(), arguments.size()));
        return arguments;
    }

    bool CanWriteShortcut(std::filesystem::path const& location, std::wstring_view arguments)
    {
        return GetFileAttributesW(location.c_str()) == INVALID_FILE_ATTRIBUTES || ReadShortcutArguments(location) == arguments;
    }
}
