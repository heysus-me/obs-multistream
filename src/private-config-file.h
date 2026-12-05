#pragma once

// POSIX-only credential file I/O. Never write secret bytes to a file before
// its permissions are 0600. Atomic rename preserves the old file on failure.
#include <cerrno>
#include <cstdlib>
#include <cstdio>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

namespace private_config {
enum class Result { Ok, Missing, Error };
inline constexpr size_t MaxSize = 32U * 1024U * 1024U;

inline Result OpenExisting(const std::string& path, int& fd)
{
    fd = open(path.c_str(), O_RDONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0)
        return errno == ENOENT ? Result::Missing : Result::Error;
    struct stat st {};
    if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) ||
        st.st_uid != geteuid() || st.st_nlink != 1 ||
        fchmod(fd, S_IRUSR | S_IWUSR) != 0) {
        close(fd);
        fd = -1;
        return Result::Error;
    }
    return Result::Ok;
}

inline Result Protect(const std::string& path)
{
    int fd = -1;
    auto result = OpenExisting(path, fd);
    if (fd >= 0)
        close(fd);
    return result;
}

inline Result Read(const std::string& path, std::string& content)
{
    content.clear();
    int fd = -1;
    const auto result = OpenExisting(path, fd);
    if (result != Result::Ok)
        return result;
    char buf[8192];
    bool ok = true;
    for (;;) {
        const auto n = read(fd, buf, sizeof(buf));
        if (n < 0 && errno == EINTR)
            continue;
        if (n < 0 || (n > 0 && static_cast<size_t>(n) > MaxSize - content.size())) {
            ok = false;
            break;
        }
        if (n == 0)
            break;
        content.append(buf, static_cast<size_t>(n));
    }
    if (close(fd) != 0)
        ok = false;
    if (!ok)
        content.clear();
    return ok ? Result::Ok : Result::Error;
}

inline bool Write(const std::string& path, const std::string& content)
{
    // Refuse pre-existing symlinks, hard links, non-regular files or files
    // not owned by the current account. Parent directory must be trusted.
    if (content.size() > MaxSize || Protect(path) == Result::Error)
        return false;
    std::string pattern = path + ".private-XXXXXX";
    std::vector<char> temp(pattern.begin(), pattern.end());
    temp.push_back('\0');
    int fd = mkstemp(temp.data());
    if (fd < 0)
        return false;
    bool ok = fcntl(fd, F_SETFD, FD_CLOEXEC) != -1 &&
        fchmod(fd, S_IRUSR | S_IWUSR) == 0;
    size_t offset = 0;
    while (ok && offset < content.size()) {
        const auto n = write(fd, content.data() + offset, content.size() - offset);
        if (n < 0 && errno == EINTR)
            continue;
        if (n <= 0) {
            ok = false;
            break;
        }
        offset += static_cast<size_t>(n);
    }
    if (ok && fsync(fd) != 0)
        ok = false;
    if (close(fd) != 0)
        ok = false;
    if (ok && rename(temp.data(), path.c_str()) != 0)
        ok = false;
    if (!ok)
        unlink(temp.data());
    return ok;
}
} // namespace private_config
