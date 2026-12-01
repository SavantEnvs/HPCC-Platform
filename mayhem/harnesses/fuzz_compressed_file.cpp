// jlib compressed-file reader (jlzw.cpp): the CompressedFileTrailer, block index and per-method
// expanders, on a file built from the input, exactly as Thor/Roxie open a compressed logical file.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fuzzJlibInit(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    std::string path = writeTempInput(data, size);
    if (path.empty())
        return 0;
    try
    {
        Owned<IFile> f = createIFile(path.c_str());
        Owned<IPropertyTree> details = getBlockedFileDetails(f);
        if (isCompressedFile(f))
        {
            Owned<ICompressedFileIO> io = createCompressedFileReader(f, nullptr, (size32_t)-1, false, IFEnone);
            if (io)
            {
                char buf[4096];
                offset_t pos = 0;
                for (unsigned i = 0; i < 4096; i++)
                {
                    size32_t got = io->read(pos, sizeof(buf), buf);
                    if (!got)
                        break;
                    pos += got;
                }
            }
        }
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    unlink(path.c_str());
    return 0;
}
