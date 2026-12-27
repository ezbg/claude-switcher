#include "Core/TrayTooltip.h"

#include <windows.h>
#include <shellapi.h>

namespace ClaudeSwitcher::Core
{
    namespace
    {
        // Electron's notify_icon_host.cc: the window that owns the icon, and
        // the id of its first icon. Each re-created icon takes the next id.
        constexpr wchar_t TrayWindowClass[] = L"Electron_NotifyIconHostWindow";
        constexpr UINT FirstIconId = 3;
        // shortcut: gives up after 64 ids, raise it if Claude re-creates its icon more often than that.
        constexpr UINT IconIdCount = 64;
    }

    bool SetClaudeTrayTooltip(std::uint32_t processId, std::wstring const& text)
    {
        NOTIFYICONDATAW data{};
        data.cbSize = sizeof(data);
        data.uFlags = NIF_TIP;
        wcsncpy_s(data.szTip, text.c_str(), _TRUNCATE);

        while ((data.hWnd = FindWindowExW(nullptr, data.hWnd, TrayWindowClass, nullptr)) != nullptr)
        {
            DWORD owner = 0;
            GetWindowThreadProcessId(data.hWnd, &owner);
            if (owner != processId)
            {
                continue;
            }
            for (data.uID = FirstIconId; data.uID < FirstIconId + IconIdCount; ++data.uID)
            {
                SetLastError(ERROR_SUCCESS);
                if (Shell_NotifyIconW(NIM_MODIFY, &data))
                {
                    return true;
                }
                if (GetLastError() == ERROR_TIMEOUT)
                {
                    // Explorer is not answering; every further id would wait too.
                    return false;
                }
            }
        }
        return false;
    }
}
