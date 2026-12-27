#pragma once

#include <cstdint>
#include <string>

namespace ClaudeSwitcher::Core
{
    // Sets the hover text of the notification-area icon that belongs to a
    // running Claude Desktop, which otherwise says "Claude" for every session.
    // Returns false when that process has no icon. Waits on Explorer, so call
    // it from a background thread.
    bool SetClaudeTrayTooltip(std::uint32_t processId, std::wstring const& text);
}
