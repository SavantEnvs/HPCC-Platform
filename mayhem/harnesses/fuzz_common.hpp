// Shared setup for the jlib fuzz harnesses: start jlib once, silence its logging.
#pragma once
#include "jliball.hpp"
#include "jptree.hpp"
#include "jlzw.hpp"
#include "jregexp.hpp"
#include <cstdint>
#include <cstddef>
#include <string>

static void fuzzJlibInit()
{
    InitModuleObjects();
    removeLog();   // jlib logs every parse error to stderr; the log level is not changed per input
}

static inline void releaseException(IException *e) { e->Release(); }

#include <unistd.h>
#include <stdlib.h>

// Writes the input to a fresh file under $TMPDIR (fallback /tmp) for file-reading entry points.
// Returns the path, or an empty string if the file could not be created.
static std::string writeTempInput(const uint8_t *data, size_t size)
{
    const char *tmp = getenv("TMPDIR");
    std::string path = std::string(tmp && *tmp ? tmp : "/tmp") + "/hpccfuzzXXXXXX";
    int fd = mkstemp(&path[0]);
    if (fd < 0)
        return std::string();
    size_t done = 0;
    while (done < size)
    {
        ssize_t w = write(fd, data + done, size - done);
        if (w <= 0)
            break;
        done += (size_t)w;
    }
    close(fd);
    return path;
}
