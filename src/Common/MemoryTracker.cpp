#include "Common/MemoryTracker.h"

#include <algorithm>

namespace {

constexpr std::array<const char*, MemoryTracker::module_count> module_names{
    "Unknown", "Core",  "Storage", "Query",      "Execution",
    "IO",      "Cache", "Network", "Background", "System",
};

}  // namespace

MemoryTracker total_memory_tracker{nullptr, MemoryTrackerModule::System};

const char* memoryTrackerModuleName(MemoryTrackerModule module) {
    return module_names[MemoryTracker::module_count <=
                                static_cast<std::size_t>(module)
                            ? 0
                            : static_cast<std::size_t>(module)];
}

MemoryTracker::MemoryTracker(MemoryTrackerModule module_)
    : MemoryTracker(&total_memory_tracker, module_) {}

MemoryTracker::MemoryTracker(MemoryTracker* parent_,
                             MemoryTrackerModule module_)
    : parent(parent_), module(module_) {}

void MemoryTracker::alloc(i64 size) {
    allocImpl(size, getModule(), true);
}

void MemoryTracker::allocNoThrow(i64 size) noexcept {
    try {
        allocImpl(size, getModule(), false);
    } catch (...) {
    }
}

void MemoryTracker::free(i64 size) noexcept {
    freeImpl(size, getModule());
}

void MemoryTracker::realloc(i64 old_size, i64 new_size) {
    const i64 delta = new_size - old_size;
    if (delta > 0) {
        allocImpl(delta, getModule(), true);
    } else if (delta < 0) {
        freeImpl(-delta, getModule());
    }
}

void MemoryTracker::check() const {
    checkLimit(get());
}

i64 MemoryTracker::get() const noexcept {
    return amount.load(std::memory_order_relaxed);
}

i64 MemoryTracker::getPeak() const noexcept {
    return peak.load(std::memory_order_relaxed);
}

i64 MemoryTracker::getHardLimit() const noexcept {
    return hard_limit.load(std::memory_order_relaxed);
}

void MemoryTracker::setHardLimit(i64 value) noexcept {
    hard_limit.store(std::max<i64>(0, value), std::memory_order_relaxed);
}

void MemoryTracker::setOrRaiseHardLimit(i64 value) noexcept {
    value = std::max<i64>(0, value);
    i64 current = hard_limit.load(std::memory_order_relaxed);
    while (current < value &&
           !hard_limit.compare_exchange_weak(current, value,
                                             std::memory_order_relaxed)) {
    }
}

MemoryTracker* MemoryTracker::getParent() const noexcept {
    return parent.load(std::memory_order_relaxed);
}

void MemoryTracker::setParent(MemoryTracker* parent_) noexcept {
    parent.store(parent_, std::memory_order_relaxed);
}

MemoryTrackerModule MemoryTracker::getModule() const noexcept {
    return module.load(std::memory_order_relaxed);
}

void MemoryTracker::setModule(MemoryTrackerModule module_) noexcept {
    module.store(module_, std::memory_order_relaxed);
}

i64 MemoryTracker::getModuleUsage(MemoryTrackerModule module_) const noexcept {
    return amount_by_module[moduleIndex(module_)].load(std::memory_order_relaxed);
}

i64 MemoryTracker::getModulePeak(MemoryTrackerModule module_) const noexcept {
    return peak_by_module[moduleIndex(module_)].load(std::memory_order_relaxed);
}

MemoryTracker::Snapshot MemoryTracker::snapshot() const noexcept {
    Snapshot result;
    result.current = get();
    result.peak = getPeak();
    result.hard_limit = getHardLimit();
    for (std::size_t i = 0; i < module_count; ++i) {
        result.current_by_module[i] =
            amount_by_module[i].load(std::memory_order_relaxed);
        result.peak_by_module[i] =
            peak_by_module[i].load(std::memory_order_relaxed);
    }
    return result;
}

void MemoryTracker::reset() noexcept {
    amount.store(0, std::memory_order_relaxed);
    peak.store(0, std::memory_order_relaxed);
    for (std::size_t i = 0; i < module_count; ++i) {
        amount_by_module[i].store(0, std::memory_order_relaxed);
        peak_by_module[i].store(0, std::memory_order_relaxed);
    }
}

void MemoryTracker::allocImpl(i64 size, MemoryTrackerModule origin_module,
                              bool enforce_limit) {
    if (size <= 0) {
        return;
    }

    const i64 will_be = amount.fetch_add(size, std::memory_order_relaxed) + size;
    updatePeak(will_be);
    addModuleUsage(origin_module, size);

    try {
        if (enforce_limit) {
            checkLimit(will_be);
        }

        if (auto* parent_tracker = getParent()) {
            parent_tracker->allocImpl(size, origin_module, enforce_limit);
        }
    } catch (...) {
        freeLocal(size, origin_module);
        throw;
    }
}

void MemoryTracker::freeImpl(i64 size, MemoryTrackerModule origin_module) noexcept {
    if (size <= 0) {
        return;
    }

    freeLocal(size, origin_module);

    if (auto* parent_tracker = getParent()) {
        parent_tracker->freeImpl(size, origin_module);
    }
}

void MemoryTracker::freeLocal(i64 size,
                              MemoryTrackerModule origin_module) noexcept {
    amount.fetch_sub(size, std::memory_order_relaxed);
    addModuleUsage(origin_module, -size);
}

void MemoryTracker::addModuleUsage(MemoryTrackerModule module_,
                                   i64 delta) noexcept {
    const std::size_t index = moduleIndex(module_);
    const i64 value =
        amount_by_module[index].fetch_add(delta, std::memory_order_relaxed) +
        delta;

    if (delta <= 0) {
        return;
    }

    i64 current_peak = peak_by_module[index].load(std::memory_order_relaxed);
    while (value > current_peak &&
           !peak_by_module[index].compare_exchange_weak(
               current_peak, value, std::memory_order_relaxed)) {
    }
}

void MemoryTracker::updatePeak(i64 value) noexcept {
    i64 current_peak = peak.load(std::memory_order_relaxed);
    while (value > current_peak &&
           !peak.compare_exchange_weak(current_peak, value,
                                       std::memory_order_relaxed)) {
    }
}

void MemoryTracker::checkLimit(i64 value) const {
    const i64 limit = hard_limit.load(std::memory_order_relaxed);
    if (limit > 0 && value > limit) {
        throw std::bad_alloc();
    }
}

std::size_t MemoryTracker::moduleIndex(MemoryTrackerModule module_) noexcept {
    const auto index = static_cast<std::size_t>(module_);
    return index < module_count ? index : 0;
}
