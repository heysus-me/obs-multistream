#include "../src/private-config-file.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
using namespace private_config;
int main()
{
    char dir[] = "/tmp/multi-rtmp-private-test-XXXXXX";
    assert(mkdtemp(dir));
    const std::string root(dir), path = root + "/profile.json";
    umask(0);
    const std::string value = "{\"key\":\"disposable-test-secret\"}";
    assert(Write(path, value));
    struct stat st {};
    assert(stat(path.c_str(), &st) == 0 && (st.st_mode & 0777) == 0600);
    assert(chmod(path.c_str(), 0644) == 0);
    std::string read;
    assert(Read(path, read) == Result::Ok && read == value);
    assert(stat(path.c_str(), &st) == 0 && (st.st_mode & 0777) == 0600);
    assert(symlink(path.c_str(), (root + "/symlink").c_str()) == 0);
    assert(!Write(root + "/symlink", "replacement"));
    assert(link(path.c_str(), (root + "/hardlink").c_str()) == 0);
    assert(!Write(path, "replacement"));
    assert(unlink((root + "/hardlink").c_str()) == 0);
    assert(mkfifo((root + "/fifo").c_str(), 0600) == 0);
    assert(!Write(root + "/fifo", "replacement"));
    assert(Read(path, read) == Result::Ok && read == value);
    assert(Read(root + "/missing", read) == Result::Missing);
    assert(!Write(path, std::string(MaxSize + 1, 'x')));
    assert(Read(path, read) == Result::Ok && read == value);
    // A failed temporary-file creation must preserve the original bytes.
    if (geteuid() != 0) {
        assert(chmod(root.c_str(), 0500) == 0);
        assert(!Write(path, "replacement"));
        assert(Read(path, read) == Result::Ok && read == value);
        assert(chmod(root.c_str(), 0700) == 0);
    }
    umask(077);
    assert(Write(path, "new"));
    assert(Read(path, read) == Result::Ok && read == "new");
    assert(stat(path.c_str(), &st) == 0 && (st.st_mode & 0777) == 0600);
    std::filesystem::remove_all(root);
    std::cout << "private config file tests passed\n";
}
