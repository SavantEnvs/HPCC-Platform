// decompressToBuffer (jlzw.cpp): the method byte selects the LZW/LZ4/LZ4HC/ZSTD(+ZSTD3/6/9 aliases)/
// FLZ/LZMA/... expander, which then decodes the rest of the buffer.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fuzzJlibInit(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    MemoryBuffer in;
    in.append(size, data);
    MemoryBuffer out;
    try
    {
        decompressToBuffer(out, in);
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    return 0;
}
