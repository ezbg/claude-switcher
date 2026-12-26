#pragma once

#include "ProfileCardViewModel.g.h"

#include <winrt/Microsoft.UI.Xaml.Data.h>
#include <winrt/Windows.UI.h>

#include <cstdint>
#include <string>

namespace winrt::ClaudeSwitcher::implementation
{
    struct CardPlacement
    {
        // Counted from 1; Ctrl and this digit open the card.
        std::uint32_t Position = 1;
        bool CanMoveLeft = false;
        bool CanMoveRight = false;
    };

    // Display state of one card. UI-thread only; ProfilesViewModel owns the
    // instances and pushes changes through the setters below.
    struct ProfileCardViewModel : ProfileCardViewModelT<ProfileCardViewModel>
    {
        ProfileCardViewModel(
            winrt::hstring id,
            winrt::hstring name,
            winrt::hstring note,
            winrt::hstring accentColorHex,
            bool isDefault,
            CardPlacement placement);

        [[nodiscard]] winrt::hstring Id() const;
        [[nodiscard]] winrt::hstring Name() const;
        [[nodiscard]] winrt::hstring Note() const;
        [[nodiscard]] winrt::hstring AccentColorHex() const;
        [[nodiscard]] winrt::Windows::UI::Color AccentColor() const noexcept;
        [[nodiscard]] winrt::hstring Initial() const;
        [[nodiscard]] winrt::Windows::UI::Color InitialColor() const noexcept;
        [[nodiscard]] bool IsDefault() const noexcept;
        [[nodiscard]] bool IsRunning() const noexcept;
        [[nodiscard]] bool CanLaunch() const noexcept;
        [[nodiscard]] bool CanMoveLeft() const noexcept;
        [[nodiscard]] bool CanMoveRight() const noexcept;
        [[nodiscard]] winrt::hstring PrimaryActionText() const;
        [[nodiscard]] winrt::hstring PrimaryActionName() const;
        [[nodiscard]] winrt::hstring MoreOptionsName() const;
        [[nodiscard]] Microsoft::UI::Xaml::Visibility RunningVisibility() const noexcept;
        [[nodiscard]] Microsoft::UI::Xaml::Visibility ManageVisibility() const noexcept;

        winrt::event_token PropertyChanged(Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
        void PropertyChanged(winrt::event_token const& token) noexcept;

        void SetRunning(bool running);
        void SetCanLaunch(bool canLaunch);

    private:
        void Raise(wchar_t const* propertyName);

        winrt::hstring m_id;
        winrt::hstring m_name;
        winrt::hstring m_note;
        winrt::hstring m_accentColorHex;
        winrt::Windows::UI::Color m_accentColor{};
        bool m_isDefault = false;
        CardPlacement m_placement;
        bool m_isRunning = false;
        bool m_canLaunch = true;
        winrt::event<Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
    };
}
