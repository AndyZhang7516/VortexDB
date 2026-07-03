#pragma once

#ifndef EVA_COMMON_MEMORY_TRACKER_H
#define EVA_COMMON_MEMORY_TRACKER_H

#include <array>
#include <atomic>
#include <cstddef>
#include <stdexcept>

#include "Common/TypesDef.h"

enum class MemoryTrackerModule : u8 {
    Unknown = 0,
    Core,
    Storage,
    Query,
    Execution,
    IO,
    Cache,
    Network,
    Background,
    System,
    Count,
};

const char* memoryTrackerModuleName(MemoryTrackerModule module);

class MemoryTracker {
   public:
    static constexpr std::size_t module_count =
        static_cast<std::size_t>(MemoryTrackerModule::Count);

    struct Snapshot {
        i64 current = 0;
        i64 peak = 0;
        i64 hard_limit = 0;
        std::array<i64, module_count> current_by_module{};
        std::array<i64, module_count> peak_by_module{};
    };

    explicit MemoryTracker(MemoryTrackerModule module_ =
                               MemoryTrackerModule::Unknown);
    explicit MemoryTracker(MemoryTracker* parent_,
                           MemoryTrackerModule module_ =
                               MemoryTrackerModule::Unknown);

    void alloc(i64 size);
    void allocNoThrow(i64 size) noexcept;
    void free(i64 size) noexcept;
    void realloc(i64 old_size, i64 new_size);
    void check() const;

    i64 get() const noexcept;
    i64 getPeak() const noexcept;
    i64 getHardLimit() const noexcept;
    void setHardLimit(i64 value) noexcept;
    void setOrRaiseHardLimit(i64 value) noexcept;

    MemoryTracker* getParent() const noexcept;
    void setParent(MemoryTracker* parent_) noexcept;

    MemoryTrackerModule getModule() const noexcept;
    void setModule(MemoryTrackerModule module_) noexcept;

    i64 getModuleUsage(MemoryTrackerModule module_) const noexcept;
    i64 getModulePeak(MemoryTrackerModule module_) const noexcept;
    Snapshot snapshot() const noexcept;
    void reset() noexcept;

   private:
    void allocImpl(i64 size, MemoryTrackerModule origin_module,
                   bool enforce_limit);
    void freeImpl(i64 size, MemoryTrackerModule origin_module) noexcept;
    void freeLocal(i64 size, MemoryTrackerModule origin_module) noexcept;
    void addModuleUsage(MemoryTrackerModule module_, i64 delta) noexcept;
    void updatePeak(i64 value) noexcept;
    void checkLimit(i64 value) const;

    static std::size_t moduleIndex(MemoryTrackerModule module_) noexcept;

    std::atomic<i64> amount{0};
    std::atomic<i64> peak{0};
    std::atomic<i64> hard_limit{0};
    std::atomic<MemoryTracker*> parent{nullptr};
    std::atomic<MemoryTrackerModule> module{MemoryTrackerModule::Unknown};
    std::array<std::atomic<i64>, module_count> amount_by_module{};
    std::array<std::atomic<i64>, module_count> peak_by_module{};
};

extern MemoryTracker total_memory_tracker;

#endif
