#include "file.hpp"

#ifndef _GNU_SOURCE
# sdefine _GNU_SOURCE
#endif

#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/mman.h>

#include <linux/memfd.h>

// Check constants
static_assert(O_RDONLY == fd::open_flags::read_only, "O_RDONLY does not match fd::open_flags::read_only");
static_assert(O_WRONLY == fd::open_flags::write_only, "O_WRONLY does not match fd::open_flags::write_only");
static_assert(O_RDWR == fd::open_flags::read_write, "O_RDWR does not match fd::open_flags::read_write");
static_assert(O_CREAT == fd::open_flags::create, "O_CREAT does not match fd::open_flags::create");
static_assert(O_EXCL == fd::open_flags::exclusive, "O_EXCL does not match fd::open_flags::exclusive");
static_assert(O_TRUNC == fd::open_flags::truncate, "O_TRUC does not match fd::open_flags::truncate");
static_assert(O_APPEND == fd::open_flags::append, "O_APPEND does not match fd::open_flags::append");
static_assert(O_NONBLOCK == fd::open_flags::nonblocking, "O_NONBLOCK does not match fd::open_flags::nonblocking");
static_assert(O_CLOEXEC == fd::open_flags::close_on_exec, "O_CLOEXEC does not match fd::open_flags::close_on_exec");


static_assert(fd::open_mode::read_by_owner == S_IRUSR, "S_IRUSR does not match fd::open_mode::read_by_owner");
static_assert(fd::open_mode::write_by_owner == S_IWUSR, "S_IWUSR does not match fd::open_mode::read_by_owner");
static_assert(fd::open_mode::exec_by_owner == S_IXUSR, "S_IXUSR does not match fd::open_mode::read_by_owner");
static_assert(fd::open_mode::all_by_owner == S_IRWXU, "S_IRWXU does not match fd::open_mode::read_by_owner");

static_assert(fd::open_mode::read_by_group == S_IRGRP, "S_IRGRP does not match fd::open_mode::read_by_group");
static_assert(fd::open_mode::write_by_group == S_IWGRP, "S_IWGRP does not match fd::open_mode::write_by_group");
static_assert(fd::open_mode::exec_by_group == S_IXGRP, "S_IXGRP does not match fd::open_mode::exec_by_group");
static_assert(fd::open_mode::all_by_group == S_IRWXG, "S_IRWXG does not match fd::open_mode::all_by_group");

static_assert(fd::open_mode::read_by_others == S_IROTH, "S_IROTH does not match fd::open_mode::read_by_others");
static_assert(fd::open_mode::write_by_others == S_IWOTH, "S_IWOTH does not match fd::open_mode::write_by_others");
static_assert(fd::open_mode::exec_by_others == S_IXOTH, "S_IXOTH does not match fd::open_mode::exec_by_others");
static_assert(fd::open_mode::all_by_others == S_IRWXO, "S_IRWXO does not match fd::open_mode::all_by_others");

static_assert(static_cast<int32_t>(fd::seek_position::set) == SEEK_SET, "SEEK_SET does not match fd::seek_position::set");
static_assert(static_cast<int32_t>(fd::seek_position::current) == SEEK_CUR, "SEEK_CUR does not match fd::seek_position::current");
static_assert(static_cast<int32_t>(fd::seek_position::end) == SEEK_END, "SEEK_END does not match fd::seek_position::end");
static_assert(static_cast<int32_t>(fd::seek_position::data) == SEEK_DATA, "SEEK_DATA does not match fd::seek_position::data");
static_assert(static_cast<int32_t>(fd::seek_position::hole) == SEEK_HOLE, "SEEK_HOLE does not match fd::seek_position::hole");
static_assert(static_cast<int32_t>(fd::memory_map_access::read) == PROT_READ, "PROT_READ does not match fd::memory_map_access::read");
static_assert(static_cast<int32_t>(fd::memory_map_access::write) == PROT_WRITE, "PROT_WRITE does not match fd::memory_map_access::write");
static_assert(static_cast<int32_t>(fd::memory_map_access::readwrite) == (PROT_READ | PROT_WRITE), "PROT_READ | PROT_WRITE does not match fd::memory_map_access::readwrite");
static_assert(static_cast<int32_t>(fd::memory_map_sync_flags::async) == MS_ASYNC, "MS_ASYNC does not match fd::memory_map_sync_flags::async");
static_assert(static_cast<int32_t>(fd::memory_map_sync_flags::sync) == MS_SYNC, "MS_SYNC does not match fd::memory_map_sync_flags::sync");
static_assert(static_cast<int32_t>(fd::memory_map_sync_flags::invalidate) == MS_INVALIDATE, "MS_INVALIDATE does not match fd::memory_map_sync_flags::invalidate");


std::error_code fd::basic_file::open(std::string_view path, int32_t flags, int32_t mode/* = 0*/) noexcept {
    descriptor_ = ::open(path.data(), flags, mode);

    if (descriptor_.load() == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    return {};
}

int64_t fd::basic_file::size() const noexcept {
    if (descriptor_.load() == -1) {
        return -1;
    }

    struct stat st {};
    if (::fstat(descriptor_.load(), &st) == -1) {
        return -1;
    }

    return static_cast<int64_t>(st.st_size);
}

std::error_code fd::basic_file::truncate(std::size_t size) const noexcept {
    if (descriptor_.load() == -1) {
        return std::make_error_code(std::errc::bad_file_descriptor);
    }

    auto const result = ::ftruncate(descriptor_.load(), static_cast<off_t>(size));
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    return {};
}

std::error_code fd::basic_file::seek(seek_position position, int64_t offset, int64_t &new_offset) const noexcept {
    new_offset = 0;

    if (descriptor_.load() == -1) {
        return std::make_error_code(std::errc::bad_file_descriptor);
    }

    auto const result = ::lseek(descriptor_.load(), static_cast<off_t>(offset), static_cast<int32_t>(position));
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    new_offset = static_cast<int64_t>(result);
    return {};
}

std::error_code fd::file::memory_map(memory_map_access access, std::size_t size/* = 0644*/) noexcept {
    if (descriptor_.load() == -1) {
        return std::make_error_code(std::errc::bad_file_descriptor);
    }

    struct stat st {};
    if (::fstat(descriptor_.load(), &st) == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    if (memory_map_addr_ != nullptr) {
        // Memory is already mapped
        auto const unmap_result = ::munmap(memory_map_addr_, memory_map_length_);
        if (unmap_result == -1) {
            return std::make_error_code(static_cast<std::errc>(errno));
        }
    }

    memory_map_addr_ = nullptr;
    memory_map_length_ = 0;

    if (st.st_size >= 0 && size > static_cast<std::size_t>(st.st_size)) {
        // If the requested size is greater than the current file size, truncate the file
        auto const truncate_result = ::ftruncate(descriptor_.load(), static_cast<off_t>(size));
        if (truncate_result == -1) {
            return std::make_error_code(static_cast<std::errc>(errno));
        }
    }

    const std::size_t length = size == 0 ? static_cast<std::size_t>(st.st_size) : size;

    auto const result = ::mmap( nullptr, length,
                                static_cast<int32_t>(access),
                                MAP_SHARED, descriptor_.load(), 0);

    if (result == MAP_FAILED) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    memory_map_addr_ = result;
    memory_map_length_ = length;

    return {};
}

std::error_code fd::file::memory_unmap() noexcept {
    if (memory_map_addr_ == nullptr) {
        return {}; // Nothing to unmap
    }

    auto const result = ::munmap(memory_map_addr_, memory_map_length_);
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    memory_map_addr_ = nullptr;
    memory_map_length_ = 0;

    return {};
}

std::error_code fd::file::memory_sync(memory_map_sync_flags flags) noexcept {
    if (memory_map_addr_ == nullptr) {
        return {}; // Nothing to sync
    }

    auto const result = ::msync(memory_map_addr_, memory_map_length_, static_cast<int32_t>(flags));
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    return {};
}

std::error_code fd::file::memory_lock(std::size_t size/* = 0*/) noexcept {
    if (memory_map_addr_ == nullptr) {
        return {}; // Nothing to lock
    }

    const std::size_t length = size == 0 ? memory_map_length_ : size;

    auto const result = ::mlock2(memory_map_addr_, length, MLOCK_ONFAULT);
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    memory_lock_length_ = length;

    return {};
}

std::error_code fd::file::memory_unlock() noexcept {
    if (memory_map_addr_ == nullptr || memory_lock_length_ == 0) {
        return {}; // Nothing to unlock
    }

    auto const result = ::munlock(memory_map_addr_, memory_lock_length_);
    if (result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    memory_lock_length_ = 0;

    return {};
}


static_assert(MFD_CLOEXEC == fd::memory_file_flags::close_on_exec, "MFD_CLOEXEC does not match fd::memory_file_flags::close_on_exec");
static_assert(MFD_ALLOW_SEALING == fd::memory_file_flags::allow_sealing, "MFD_ALLOW_SEALING does not match fd::memory_file_flags::allow_sealing");
static_assert(MFD_HUGETLB == fd::memory_file_flags::huge_table, "MFD_HUGE_TABLE does not match fd::memory_file_flags::huge_table");

static_assert(fd::memory_file_flags::huge_64KB	== HUGETLB_FLAG_ENCODE_64KB ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_512KB	== HUGETLB_FLAG_ENCODE_512KB,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_1MB	== HUGETLB_FLAG_ENCODE_1MB  ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_2MB	== HUGETLB_FLAG_ENCODE_2MB  ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_8MB	== HUGETLB_FLAG_ENCODE_8MB  ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_16MB	== HUGETLB_FLAG_ENCODE_16MB ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_32MB	== HUGETLB_FLAG_ENCODE_32MB ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_256MB	== HUGETLB_FLAG_ENCODE_256MB,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_512MB	== HUGETLB_FLAG_ENCODE_512MB,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_1GB	== HUGETLB_FLAG_ENCODE_1GB  ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_2GB	== HUGETLB_FLAG_ENCODE_2GB  ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");
static_assert(fd::memory_file_flags::huge_16GB	== HUGETLB_FLAG_ENCODE_16GB ,
              "fd::memory_file_flags::huge_64KB does not match HUGETLB_FLAG_ENCODE_64KB");


std::error_code fd::memory_file::open(std::string_view path, int32_t flags, int32_t) noexcept {
    descriptor_ = ::memfd_create(path.data(), static_cast<unsigned int>(flags));

    if (descriptor_.load() == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    return {};
}

// Utility functions
std::error_code fd::make_fifo(std::string_view filename, int32_t mode) noexcept {
    if (const int32_t result = ::mkfifo(filename.data(), mode); result == -1) {
        return std::make_error_code(static_cast<std::errc>(errno));
    }

    return {};
}
