// E57 point-cloud reader (Points::E57Reader over the bundled libE57Format): binary header, paged
// CRC-checked file, XML section and compressed-vector decoders. The reader takes a file name, so
// the input is written to a scratch file under $TMPDIR.
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <exception>
#include <string>
#include <unistd.h>

#include <Base/Exception.h>
#include <Mod/Points/App/PointsAlgos.h>

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size)
{
    const char* tmp = getenv("TMPDIR");
    std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/fuzz_e57_XXXXXX";
    int fd = mkstemp(path.data());
    if (fd < 0) {
        return 0;
    }
    const uint8_t* p = data;
    size_t left = size;
    while (left > 0) {
        ssize_t n = write(fd, p, left);
        if (n <= 0) {
            break;
        }
        p += n;
        left -= static_cast<size_t>(n);
    }
    close(fd);
    try {
        Points::E57Reader reader(true, true, 0.0);
        reader.read(path);
        (void)reader.getPoints().size();
    }
    catch (const Base::Exception&) {
    }
    catch (const std::exception&) {
    }
    catch (...) {  // e57::E57Exception does not derive from std::exception
    }
    unlink(path.c_str());
    return 0;
}
