// Parses the input as YAML into a jlib property tree (jptree.cpp), then serialises it back.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fuzzJlibInit(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    if (size > 0x100000)
        return -1;
    try
    {
        Owned<IPropertyTree> t = createPTreeFromYAMLString((unsigned)size, (const char *)data, ipt_none, ptr_none);
        if (t)
        {
            StringBuffer out;
            toYAML(t, out, 0, 0);
            MemoryBuffer mb;
            t->serialize(mb);
        }
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    return 0;
}
