// jlib text decoders applied to request bodies: XML entity decoding, JSON string unescaping, base64.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fuzzJlibInit(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    std::string s((const char *)data, size);
    const char *x = s.c_str();
    try { StringBuffer o; decodeXML(x, o); } catch (IException *e) { releaseException(e); }
    try { StringBuffer o; decodeXML(x, o, nullptr, nullptr, false); } catch (IException *e) { releaseException(e); }
    try { StringBuffer o; decodeJSON(x, o); } catch (IException *e) { releaseException(e); }
    try { MemoryBuffer m; JBASE64_Decode(x, m); } catch (IException *e) { releaseException(e); }
    try { StringBuffer o; JBASE64_Decode((size32_t)size, x, o); } catch (IException *e) { releaseException(e); }
    return 0;
}
