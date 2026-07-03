#include "base/mremap.h"

#include <algorithm>
#include <cerrno>
#include <cstring>

void* mremap_fallback(void* old_address, size_t old_size, size_t new_size,
                      int /*flags*/, int mmap_prot, int mmap_flags,
                      int mmap_fd, off_t mmap_offset) {
    void* new_address =
        mmap(nullptr, new_size, mmap_prot, mmap_flags, mmap_fd, mmap_offset);
    if (new_address == MAP_FAILED) {
        return MAP_FAILED;
    }

    if (old_address != nullptr && old_size != 0) {
        std::memcpy(new_address, old_address, std::min(old_size, new_size));
        if (munmap(old_address, old_size) != 0) {
            const int saved_errno = errno;
            munmap(new_address, new_size);
            errno = saved_errno;
            return MAP_FAILED;
        }
    }

    return new_address;
}
