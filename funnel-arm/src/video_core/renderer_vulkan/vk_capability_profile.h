// SPDX-FileCopyrightText: Copyright 2024-2026 Funnel ARM contributors
// SPDX-License-Identifier: GPL-2.0-or-later

// The single source of truth for Vulkan capability routes and driver quirks.
//
// Renderer, presenter and the shader recompiler may only consume this profile
// and HasQuirk(). Vendor IDs, device IDs and driver families are compared here
// and nowhere else. See docs/ANDROID_VULKAN_CAPABILITY_BRIDGE.md.

#pragma once

#include <algorithm>
#include <string_view>

#include "common/types.h"

namespace Vulkan {

// Mobile vendor identities. These constants exist only so this header can name
// them; no other translation unit may branch on them.
constexpr u32 ArmVendorId = 0x13b5;
constexpr u32 QualcommVendorId = 0x5143;

// Adreno 750 (SM8650). Exact identity, not a family wildcard.
constexpr u32 Adreno750DeviceId = 0x44050a31;

// A capability is either provided by the core version, by an enabled extension
// whose feature bit and entry point were verified, or not at all.
enum class CapabilityRoute : u32 {
    Unavailable = 0,
    Legacy,
    Core,
    KhrExtension,
};

constexpr std::string_view CapabilityRouteName(CapabilityRoute route) {
    switch (route) {
    case CapabilityRoute::Unavailable:
        return "unavailable";
    case CapabilityRoute::Legacy:
        return "legacy";
    case CapabilityRoute::Core:
        return "core";
    case CapabilityRoute::KhrExtension:
        return "khr";
    }
    return "unknown";
}

// A promotion is only taken when the device API version, the enabled extension
// and the resolved device entry point all agree. Otherwise the caller-provided
// fallback route stays active; a half-promoted path is never allowed.
constexpr CapabilityRoute SelectPromotedRoute(u32 device_api_version, u32 promoted_version,
                                              bool extension_enabled, bool entry_point_present,
                                              CapabilityRoute fallback) {
    if (device_api_version >= promoted_version) {
        return entry_point_present ? CapabilityRoute::Core : fallback;
    }
    return extension_enabled && entry_point_present ? CapabilityRoute::KhrExtension : fallback;
}

// Auxiliary renderer shaders (RectList/QuadList) must target the same SPIR-V
// version as guest shaders. The target is derived from the device API only.
constexpr u32 SpirvVersionForVulkan(u32 api_version) {
    constexpr u32 Spirv10 = (1u << 16) | (0u << 8);
    constexpr u32 Spirv13 = (1u << 16) | (3u << 8);
    constexpr u32 Spirv15 = (1u << 16) | (5u << 8);
    constexpr u32 Spirv16 = (1u << 16) | (6u << 8);
    if (api_version >= (1u << 22 | 3u << 12)) {
        return Spirv16;
    }
    if (api_version >= (1u << 22 | 2u << 12)) {
        return Spirv15;
    }
    if (api_version >= (1u << 22 | 1u << 12)) {
        return Spirv13;
    }
    return Spirv10;
}

enum class MobileDriverFamily : u32 {
    Unknown = 0,
    QualcommProprietary,
    MesaTurnip,
    ArmProprietary,
    MesaPanvk,
};

enum class MobileGpuGeneration : u32 {
    Unknown = 0,
    Adreno7xx,
    Adreno8xx,
    MaliValhall,
    MaliFifthGen,
};

enum class MobileDriverBuild : u32 {
    Unknown = 0,
    MesaTurnipA750Da14d65e44Ib32RolloverBoStats,
};

// The combination of GPU identity and driver stack that a compatibility policy
// applies to. It never grants a capability; it only selects diagnostics and
// conservative fallbacks.
enum class GpuCompatibilityRoute : u32 {
    Standard = 0,
    Adreno750QualcommProprietary,
    Adreno750MesaTurnip,
    Adreno750OtherDriver,
    MaliArmProprietary,
};

// Named driver quirks. A quirk only ever selects a more conservative route; it
// never claims that a capability is missing. Every enumerator is documented in
// docs/ANDROID_VULKAN_CAPABILITY_BRIDGE.md.
enum class CapabilityQuirk : u64 {
    AvoidInRenderingBarrier = 1ull << 0,
    RequireStaticDepthStencil = 1ull << 1,
    DisablePhysicalDrsResolve = 1ull << 2,
    DisablePs5WaveShader = 1ull << 3,
    DeferAsyncPipelineReplacement = 1ull << 4,
    ForegroundPipelineWithoutDisableOptimization = 1ull << 5,
    BrokenSpirvFloatControls = 1ull << 6,
    RequirePostBindDynamicState = 1ull << 7,
    AllowManualBufferBoundsOverride = 1ull << 8,
    CompactLegacyUnusedColorAttachments = 1ull << 9,
    ConservativeImageTransitionStages = 1ull << 10,
    ExplicitFullImageSubresourceCounts = 1ull << 11,
    ReadOnlyDepthStencilAccess = 1ull << 12,
    SplitDepthStencilImageBarriers = 1ull << 13,
    RequireStorageBufferReadWriteBarrier = 1ull << 14,
    AvoidRequiredSubgroupSizeForSubgroupIndependentCompute = 1ull << 15,
    DeferFormattedBufferTypesUntilLowering = 1ull << 16,
    LowerAliasedSharedU64ToU32 = 1ull << 17,
    LowerNon32BitSharedToU32 = 1ull << 18,
    ElideCpuCompletionSidecarBarrier = 1ull << 19,
};

constexpr u64 QuirkMask(CapabilityQuirk quirk) {
    return static_cast<u64>(quirk);
}

constexpr bool HasQuirk(u64 quirks, CapabilityQuirk quirk) {
    return (quirks & QuirkMask(quirk)) != 0;
}

// Quirks that change a runtime barrier/transition decision. They are folded
// into the enabled-route mask, not into the on-disk pipeline identity.
constexpr u64 RuntimeOnlyBarrierQuirks(u64 quirks) {
    constexpr u64 mask = static_cast<u64>(CapabilityQuirk::ConservativeImageTransitionStages) |
                         static_cast<u64>(CapabilityQuirk::ExplicitFullImageSubresourceCounts) |
                         static_cast<u64>(CapabilityQuirk::ReadOnlyDepthStencilAccess) |
                         static_cast<u64>(CapabilityQuirk::SplitDepthStencilImageBarriers) |
                         static_cast<u64>(CapabilityQuirk::RequireStorageBufferReadWriteBarrier);
    return quirks & mask;
}

// Quirks that must participate in the pipeline/disk cache identity because they
// change generated code or pipeline state.
constexpr u64 PipelineStorageDriverQuirks(u64 quirks) {
    constexpr u64 mask = QuirkMask(CapabilityQuirk::AvoidInRenderingBarrier) |
                         QuirkMask(CapabilityQuirk::RequireStaticDepthStencil) |
                         QuirkMask(CapabilityQuirk::DisablePs5WaveShader) |
                         QuirkMask(CapabilityQuirk::BrokenSpirvFloatControls) |
                         QuirkMask(CapabilityQuirk::RequirePostBindDynamicState) |
                         QuirkMask(CapabilityQuirk::AllowManualBufferBoundsOverride) |
                         QuirkMask(CapabilityQuirk::CompactLegacyUnusedColorAttachments) |
                         QuirkMask(CapabilityQuirk::AvoidRequiredSubgroupSizeForSubgroupIndependentCompute) |
                         QuirkMask(CapabilityQuirk::DeferFormattedBufferTypesUntilLowering) |
                         QuirkMask(CapabilityQuirk::LowerAliasedSharedU64ToU32) |
                         QuirkMask(CapabilityQuirk::LowerNon32BitSharedToU32);
    return quirks & mask;
}

constexpr MobileDriverFamily MobileDriverFamilyFromVendorId(u32 vendor_id) {
    switch (vendor_id) {
    case QualcommVendorId:
        return MobileDriverFamily::QualcommProprietary;
    case ArmVendorId:
        return MobileDriverFamily::ArmProprietary;
    default:
        return MobileDriverFamily::Unknown;
    }
}

constexpr MobileGpuGeneration ResolveMobileGpuGeneration(MobileDriverFamily family,
                                                         u32 device_id) {
    if (family == MobileDriverFamily::QualcommProprietary ||
        family == MobileDriverFamily::MesaTurnip) {
        if (device_id == Adreno750DeviceId) {
            return MobileGpuGeneration::Adreno7xx;
        }
        return MobileGpuGeneration::Adreno8xx;
    }
    if (family == MobileDriverFamily::ArmProprietary ||
        family == MobileDriverFamily::MesaPanvk) {
        return MobileGpuGeneration::MaliValhall;
    }
    return MobileGpuGeneration::Unknown;
}

constexpr bool IsExactProprietaryAdreno750(MobileDriverFamily family, u32 vendor_id,
                                           u32 device_id) {
    return family == MobileDriverFamily::QualcommProprietary && vendor_id == QualcommVendorId &&
           device_id == Adreno750DeviceId;
}

constexpr GpuCompatibilityRoute ResolveGpuCompatibilityRoute(MobileDriverFamily family,
                                                             u32 vendor_id, u32 device_id,
                                                             MobileDriverBuild build) {
    if (device_id == Adreno750DeviceId && vendor_id == QualcommVendorId) {
        if (family == MobileDriverFamily::QualcommProprietary) {
            return GpuCompatibilityRoute::Adreno750QualcommProprietary;
        }
        if (family == MobileDriverFamily::MesaTurnip &&
            build == MobileDriverBuild::MesaTurnipA750Da14d65e44Ib32RolloverBoStats) {
            return GpuCompatibilityRoute::Adreno750MesaTurnip;
        }
        return GpuCompatibilityRoute::Adreno750OtherDriver;
    }
    if (family == MobileDriverFamily::ArmProprietary) {
        return GpuCompatibilityRoute::MaliArmProprietary;
    }
    return GpuCompatibilityRoute::Standard;
}

// A compatibility route is usable only when the build it was derived from is
// still the one that was validated on device.
constexpr bool RuntimeCompatible(GpuCompatibilityRoute route, MobileDriverBuild build) {
    if (route == GpuCompatibilityRoute::Adreno750MesaTurnip) {
        return build == MobileDriverBuild::MesaTurnipA750Da14d65e44Ib32RolloverBoStats;
    }
    return true;
}

// Marker-gated A/B quirk set for the exact proprietary Adreno 750 ICD. The
// marker only ever narrows the route; an unrecognised identity gets nothing.
constexpr u64 ExactProprietaryAdreno750Quirks(MobileDriverFamily family, u32 vendor_id,
                                              u32 device_id, bool conservative_stages,
                                              bool explicit_subresources, bool readonly_depth,
                                              bool split_depth_stencil) {
    if (!IsExactProprietaryAdreno750(family, vendor_id, device_id)) {
        return 0;
    }
    u64 quirks = 0;
    if (conservative_stages) {
        quirks |= QuirkMask(CapabilityQuirk::ConservativeImageTransitionStages);
    }
    if (explicit_subresources) {
        quirks |= QuirkMask(CapabilityQuirk::ExplicitFullImageSubresourceCounts);
    }
    if (readonly_depth) {
        quirks |= QuirkMask(CapabilityQuirk::ReadOnlyDepthStencilAccess);
    }
    if (split_depth_stencil) {
        quirks |= QuirkMask(CapabilityQuirk::SplitDepthStencilImageBarriers);
    }
    return quirks;
}

constexpr u64 ExactProprietaryAdreno750Quirks(u32 vendor_id, u32 device_id,
                                              bool conservative_stages, bool explicit_subresources,
                                              bool readonly_depth, bool split_depth_stencil) {
    return ExactProprietaryAdreno750Quirks(MobileDriverFamily::QualcommProprietary, vendor_id,
                                           device_id, conservative_stages, explicit_subresources,
                                           readonly_depth, split_depth_stencil);
}

static_assert(ExactProprietaryAdreno750Quirks(
                  ArmVendorId, 0x44050a31, true, true, true, true) == 0,
              "non-Qualcomm vendors never receive proprietary Adreno 750 quirks");

// Runtime barrier cover for the exact proprietary Adreno 750 ICD. It is
// correctness cover for a confirmed ICD crash, but it still has to be requested
// explicitly: an un-requested profile carries no runtime barrier quirk at all.
constexpr u64 ExactProprietaryAdreno750RuntimeQuirks(MobileDriverFamily family, u32 vendor_id,
                                                     u32 device_id,
                                                     bool require_read_write_barrier) {
    if (!require_read_write_barrier ||
        !IsExactProprietaryAdreno750(family, vendor_id, device_id)) {
        return 0;
    }
    return static_cast<u64>(CapabilityQuirk::RequireStorageBufferReadWriteBarrier);
}

// The identity probe form reports the runtime quirk mask that is active before
// any marker is honoured, which is none.
constexpr u64 ExactProprietaryAdreno750RuntimeQuirks(MobileDriverFamily family, u32 vendor_id,
                                                     u32 device_id) {
    return ExactProprietaryAdreno750RuntimeQuirks(family, vendor_id, device_id, false);
}

static_assert(ExactProprietaryAdreno750RuntimeQuirks(
                  MobileDriverFamily::QualcommProprietary, QualcommVendorId, 0x44050a31) == 0,
              "runtime barrier cover stays off until the A/B marker requests it");

static_assert(ExactProprietaryAdreno750RuntimeQuirks(
                  MobileDriverFamily::MesaTurnip, QualcommVendorId,
                  Adreno750DeviceId) == 0,
              "Turnip on Adreno 750 must keep the generic synchronization route");

constexpr u32 Adreno750TurnipDa14d65e44Ib32 = 0xda14d65e;
constexpr u32 Adreno750TurnipRolloverBoStatsBuild = 0x1b32;

constexpr bool IsExactA750TurnipD9RolloverBuild(MobileDriverFamily family, u32 vendor_id,
                                               u32 device_id, bool bo_stats_rollover) {
    return family == MobileDriverFamily::MesaTurnip && vendor_id == QualcommVendorId &&
           device_id == Adreno750DeviceId && bo_stats_rollover;
}

static_assert(IsExactA750TurnipD9RolloverBuild(MobileDriverFamily::MesaTurnip, QualcommVendorId, Adreno750DeviceId, true),
              "exact A750 Turnip rollover build resolves to its own compatibility route");

constexpr bool EnableExactA750TurnipD9ResidencyTelemetry(GpuCompatibilityRoute route,
                                                         MobileDriverBuild build,
                                                         bool requested) {
    return requested && route == GpuCompatibilityRoute::Adreno750MesaTurnip &&
           build == MobileDriverBuild::MesaTurnipA750Da14d65e44Ib32RolloverBoStats;
}

constexpr bool EnableExactProprietaryAdreno750BarrierCapture(u32 vendor_id, u32 device_id,
                                                             bool requested) {
    return requested && vendor_id == QualcommVendorId && device_id == Adreno750DeviceId;
}

static_assert(EnableExactProprietaryAdreno750BarrierCapture(QualcommVendorId, 0x44050a31, true),
              "barrier capture is available for the exact proprietary Adreno 750 only");

// Per-family quirk defaults. A quirk is added here only after a defect was
// localised on device and a safe fallback exists.
constexpr u64 DriverQuirksForFamily(MobileDriverFamily family) {
    switch (family) {
    case MobileDriverFamily::QualcommProprietary:
        return 0;
    case MobileDriverFamily::MesaTurnip:
        return 0;
    case MobileDriverFamily::ArmProprietary:
        return QuirkMask(CapabilityQuirk::AvoidInRenderingBarrier) |
               QuirkMask(CapabilityQuirk::RequirePostBindDynamicState);
    case MobileDriverFamily::MesaPanvk:
        return QuirkMask(CapabilityQuirk::AvoidInRenderingBarrier);
    case MobileDriverFamily::Unknown:
        break;
    }
    return 0;
}

struct PipelineWarmupPolicy {
    u32 maximum_pipelines = 0;
    u32 time_budget_ms = 0;
    bool allow_background_warmup = false;
};

struct GraphicsLookupPolicy {
    bool structural_signature_reuse_default = true;
    bool allow_generation_guarded_reuse_ab = false;
};

struct ImGuiUploadPolicy {
    bool allow_persistent_mapping_ab = false;
};

struct DescriptorBindingPolicy {
    bool allow_exact_write_dedup_ab = false;
};

struct AggregateMemoryPressurePolicy {
    bool cache_pressure_active = false;
    bool combined_gc = false;
    bool proprietary_vma_sampling = false;
    bool coordinated_turnip_retirement = false;
};

struct CompletionSidecarPolicy {
    bool diagnostic_allowed = false;
    bool elide_by_default = false;
};

constexpr GraphicsLookupPolicy ResolveGraphicsLookupPolicy(GpuCompatibilityRoute route) {
    GraphicsLookupPolicy policy{};
    policy.structural_signature_reuse_default = true;
    policy.allow_generation_guarded_reuse_ab =
        route == GpuCompatibilityRoute::Adreno750QualcommProprietary;
    return policy;
}

constexpr AggregateMemoryPressurePolicy ResolveAggregateMemoryPressurePolicy(
    MobileGpuGeneration generation) {
    AggregateMemoryPressurePolicy policy{};
    policy.cache_pressure_active = true;
    policy.combined_gc = generation == MobileGpuGeneration::Adreno7xx ||
                         generation == MobileGpuGeneration::Adreno8xx;
    policy.proprietary_vma_sampling = generation == MobileGpuGeneration::Adreno7xx;
    policy.coordinated_turnip_retirement = generation == MobileGpuGeneration::Adreno7xx;
    return policy;
}

constexpr PipelineWarmupPolicy ResolvePipelineWarmupPolicy(u32 api_version) {
    PipelineWarmupPolicy policy{};
    policy.maximum_pipelines = api_version >= (1u << 22 | 2u << 12) ? 64u : 24u;
    policy.time_budget_ms = 250u;
    policy.allow_background_warmup = true;
    return policy;
}

// The whole renderer consumes this one aggregate. Fields are filled once, while
// VkDevice is created, and are never re-derived per draw.
struct CapabilityProfile {
    u32 api_version = 0;
    u32 spirv_version = 0;
    CapabilityRoute physical_device_features2 = CapabilityRoute::Unavailable;
    CapabilityRoute timeline_semaphore = CapabilityRoute::Unavailable;
    CapabilityRoute buffer_device_address = CapabilityRoute::Unavailable;
    CapabilityRoute dynamic_rendering = CapabilityRoute::Unavailable;
    CapabilityRoute synchronization2 = CapabilityRoute::Unavailable;
    CapabilityRoute maintenance4 = CapabilityRoute::Unavailable;
    CapabilityRoute push_descriptors = CapabilityRoute::Unavailable;
    CapabilityRoute dispatch_base = CapabilityRoute::Unavailable;
    bool fragment_shading_rate = false;
    bool separate_depth_stencil_layouts = false;
    MobileDriverFamily mobile_driver_family = MobileDriverFamily::Unknown;
    MobileGpuGeneration mobile_gpu_generation = MobileGpuGeneration::Unknown;
    MobileDriverBuild mobile_driver_build = MobileDriverBuild::Unknown;
    GpuCompatibilityRoute gpu_compatibility_route = GpuCompatibilityRoute::Standard;
    u64 driver_quirks = 0;
    bool exact_proprietary_adreno750 = false;
    PipelineWarmupPolicy pipeline_warmup{};
    GraphicsLookupPolicy graphics_lookup{};
    ImGuiUploadPolicy imgui_upload{};
    DescriptorBindingPolicy descriptor_binding{};
    AggregateMemoryPressurePolicy aggregate_pressure_policy{};
    CompletionSidecarPolicy completion_sidecar{};
    bool diagnostic_a750_residency_telemetry = false;
    bool diagnostic_a750_barrier_capture = false;
    bool diagnostic_a750_present_source_submit_split = false;
    bool diagnostic_a750_videoout_candidate_uid = false;
    bool diagnostic_a750_videoout_slot0_tracking = false;
};

// Diagnostics are opt-in, explicit and non-behavioural by default.
static_assert(!CapabilityProfile{}.diagnostic_a750_residency_telemetry);
static_assert(!CapabilityProfile{}.diagnostic_a750_videoout_candidate_uid);
static_assert(!CapabilityProfile{}.diagnostic_a750_videoout_slot0_tracking);
static_assert(!CapabilityProfile{}.diagnostic_a750_present_source_submit_split);
static_assert(!CapabilityProfile{}.exact_proprietary_adreno750);

constexpr bool HasQuirk(const CapabilityProfile& profile, CapabilityQuirk quirk) {
    return HasQuirk(profile.driver_quirks, quirk);
}

} // namespace Vulkan
