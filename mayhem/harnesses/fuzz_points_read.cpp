// Point-cloud readers (Points::AscReader / PlyReader / PcdReader), which take a file name: the
// first input byte picks the reader, the rest is written to a scratch file under $TMPDIR.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <memory>
#include <string>
#include <unistd.h>

#include <Base/Exception.h>
#include <Mod/Points/App/PointsAlgos.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    if (size < 1) {
        return -1;
    }
    const char* tmp = getenv("TMPDIR");
    std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/fuzz_points_XXXXXX";
    int fd = mkstemp(path.data());
    if (fd < 0) {
        return 0;
    }
    const uint8_t* p = data + 1;
    size_t left = size - 1;
    while (left > 0) {
        ssize_t n = write(fd, p, left);
        if (n <= 0) {
            break;
        }
        p += n;
        left -= static_cast<size_t>(n);
    }
    close(fd);

    std::unique_ptr<Points::Reader> reader;
    switch (data[0] % 3) {
        case 0:
            reader = std::make_unique<Points::AscReader>();
            break;
        case 1:
            reader = std::make_unique<Points::PlyReader>();
            break;
        default:
            reader = std::make_unique<Points::PcdReader>();
            break;
    }
    try {
        reader->read(path);
        (void)reader->getPoints().size();
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    unlink(path.c_str());
    return 0;
}
