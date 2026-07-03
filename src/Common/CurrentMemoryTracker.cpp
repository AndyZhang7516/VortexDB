/**
 * MIT License
 *
 * Copyright (c) 2025 EVA Project
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#include "Common/CurrentMemoryTracker.h"

namespace CurrentMemoryTracker {

namespace {
thread_local MemoryTracker* current_memory_tracker = nullptr;

MemoryTracker* getMemoryTracker() {
    if (current_memory_tracker) {
        return current_memory_tracker;
    }

    return &total_memory_tracker;
}
}  // namespace

MemoryTracker* get() {
    return getMemoryTracker();
}

void set(MemoryTracker* tracker) {
    current_memory_tracker = tracker;
}

void reset() {
    current_memory_tracker = nullptr;
}

void alloc(i64 size) {
    if (auto* tracker = getMemoryTracker()) {
        tracker->alloc(size);
    }
};

void allocNoThrow(i64 size) {
    if (auto* tracker = getMemoryTracker()) {
        tracker->allocNoThrow(size);
    }
}

void realloc(i64 old_size, i64 new_size) {
    if (auto* tracker = getMemoryTracker()) {
        tracker->realloc(old_size, new_size);
    }
}

void free(i64 size) {
    if (auto* tracker = getMemoryTracker()) {
        tracker->free(size);
    }
}

void check() {
    if (auto* tracker = getMemoryTracker()) {
        tracker->check();
    }
}

};  // end of namespace CurrentMemoryTracker
