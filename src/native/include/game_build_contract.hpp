#pragma once

#include <cstdint>

namespace game_build_contract
{
    enum class Profile
    {
        Unsupported,
        LegacyNoResend,
        Steam20260711,
        Update280,
        Update330,
        Update391Era,
    };

    struct PeIdentity
    {
        std::uint32_t timestamp;
        std::uint32_t image_size;
        std::uint32_t checksum;
    };

    struct TextIdentity
    {
        std::uint32_t raw_size;
        std::uint64_t bridge_fnv1a64;
    };

    struct PackedRouteRvas
    {
        std::uintptr_t thunk;
        std::uintptr_t implementation;
        std::uintptr_t decoder;
        std::uintptr_t enqueue_inner;
        std::uintptr_t compact_stroke_expander;
        std::uintptr_t skeletal_preflight;
        std::uintptr_t component_context_resolver;
        std::uintptr_t manager_resolver;
        std::uintptr_t manager_enqueue;
        std::uintptr_t queue_coalescer;
    };

    struct NoResendRouteRvas
    {
        std::uintptr_t thunk;
        std::uintptr_t implementation;
        std::uintptr_t stroke_constructor;
        std::uintptr_t common;
    };

    constexpr PeIdentity LegacyNoResendPe{0x534F2F4Bu, 0x0AAFE000u, 0x0A735A7Cu};
    constexpr TextIdentity LegacyNoResendText{0x07AA3200u, 0x085F72BE8C58A9E6ULL};
    constexpr PeIdentity Steam20260711Pe{0xB76CD1AFu, 0x0AAFD000u, 0x0A7394E2u};
    constexpr TextIdentity Steam20260711Text{0x07AA2800u, 0x4200B2CAF330F8C3ULL};
    constexpr PeIdentity Update280Pe{0x047BA867u, 0x0AAFD000u, 0x0A7328BBu};
    constexpr TextIdentity Update280Text{0x07AA2800u, 0x079EDD688D78E96BULL};
    constexpr PeIdentity Update330Pe{0x20DD32B7u, 0x0AB27000u, 0x0A7606F1u};
    constexpr TextIdentity Update330Text{0x07AD2000u, 0xE50F7B8ACB0DCAEEULL};

    // Steam public Build 24779108, depot manifest 3743212327450105634,
    // published 2026-08-17 after the official 3.9.1 announcement.
    constexpr PeIdentity Update391EraPe{0x6F76EF41u, 0x0A57D000u, 0x0A1C289Du};
    constexpr TextIdentity Update391EraText{0x076EFC00u, 0x0B374C640377D084ULL};

    constexpr bool pe_matches(const PeIdentity& observed, const PeIdentity& expected)
    {
        return observed.timestamp == expected.timestamp &&
               observed.image_size == expected.image_size &&
               observed.checksum == expected.checksum;
    }

    constexpr bool text_matches(const TextIdentity& observed, const TextIdentity& expected)
    {
        return observed.raw_size == expected.raw_size &&
               observed.bridge_fnv1a64 == expected.bridge_fnv1a64;
    }

    constexpr Profile select_pe_profile(const PeIdentity& observed)
    {
        return pe_matches(observed, Update391EraPe)
                   ? Profile::Update391Era
                   : (pe_matches(observed, Update330Pe)
                          ? Profile::Update330
                          : (pe_matches(observed, Update280Pe)
                                 ? Profile::Update280
                                 : (pe_matches(observed, Steam20260711Pe)
                                        ? Profile::Steam20260711
                                        : (pe_matches(observed, LegacyNoResendPe)
                                               ? Profile::LegacyNoResend
                                               : Profile::Unsupported))));
    }

    constexpr bool text_matches_profile(Profile profile, const TextIdentity& observed)
    {
        switch (profile)
        {
            case Profile::LegacyNoResend:
                return text_matches(observed, LegacyNoResendText);
            case Profile::Steam20260711:
                return text_matches(observed, Steam20260711Text);
            case Profile::Update280:
                return text_matches(observed, Update280Text);
            case Profile::Update330:
                return text_matches(observed, Update330Text);
            case Profile::Update391Era:
                return text_matches(observed, Update391EraText);
            case Profile::Unsupported:
                return false;
        }
        return false;
    }

    constexpr bool packed_route_supported(Profile profile)
    {
        return profile == Profile::Steam20260711 || profile == Profile::Update280 ||
               profile == Profile::Update330 || profile == Profile::Update391Era;
    }

    constexpr bool no_resend_route_supported(Profile profile)
    {
        return profile != Profile::Unsupported;
    }

    constexpr bool uses_extended_body_type_layout(Profile profile)
    {
        return profile == Profile::Update330 || profile == Profile::Update391Era;
    }

    constexpr std::uintptr_t packed_source_id_offset(Profile profile)
    {
        return uses_extended_body_type_layout(profile)
                   ? 0x2E0u
                   : ((profile == Profile::Steam20260711 || profile == Profile::Update280)
                          ? 0x2A8u
                          : 0u);
    }

    constexpr PackedRouteRvas packed_route_rvas(Profile profile)
    {
        switch (profile)
        {
            case Profile::Steam20260711:
                return {0x50E40E0, 0x50FBD80, 0x5103A10, 0x50F5EE0, 0x50F65A0,
                        0x50F6110, 0x3AEAF10, 0x50E9170, 0x5109030, 0x5108E30};
            case Profile::Update280:
                return {0x50E39A0, 0x50FD9F0, 0x5105740, 0x50F5CF0, 0x50F63B0,
                        0x50F5F20, 0x3AEACE0, 0x50E8A70, 0x510AD60, 0x510AB60};
            case Profile::Update330:
                return {0x512EB30, 0x5158610, 0x5168C50, 0x514BAF0, 0x514C3F0,
                        0x5160660, 0x3AEA200, 0x5135B50, 0x5177000, 0x5176E00};
            case Profile::Update391Era:
                return {0x512CD60, 0x51597C0, 0x516B720, 0x514BF30, 0x514C830,
                        0x51626C0, 0x3ACC810, 0x5133D30, 0x5179AD0, 0x51798D0};
            case Profile::LegacyNoResend:
            case Profile::Unsupported:
                return {};
        }
        return {};
    }

    constexpr NoResendRouteRvas no_resend_route_rvas(Profile profile)
    {
        switch (profile)
        {
            case Profile::LegacyNoResend:
                return {0x50E59E0, 0x50FF650, 0x50DB260, 0x50EEC80};
            case Profile::Steam20260711:
                return {0x50E4E20, 0x50FEA90, 0x50DA6A0, 0x50EE0C0};
            case Profile::Update280:
                return {0x50E46E0, 0x5100700, 0x50D9F60, 0x50ED9C0};
            case Profile::Update330:
                return {0x512F880, 0x515C3E0, 0x51255D0, 0x5140540};
            case Profile::Update391Era:
                return {0x512DAB0, 0x515D750, 0x5121EB0, 0x513FB30};
            case Profile::Unsupported:
                return {};
        }
        return {};
    }
}
