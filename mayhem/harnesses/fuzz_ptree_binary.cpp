// Binary property-tree deserialisation (createPTree(MemoryBuffer&), the Dali/MP wire and store format),
// then reads every attribute and value back so lazily compressed binary values get expanded.
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fuzzJlibInit(); return 0; }

static void walk(IPropertyTree &t, unsigned depth)
{
    if (depth > 64)
        return;
    MemoryBuffer v;
    t.getPropBin(nullptr, v);
    Owned<IAttributeIterator> ai = t.getAttributes();
    ForEach(*ai)
        ai->queryValue();
    Owned<IPropertyTreeIterator> it = t.getElements("*");
    ForEach(*it)
        walk(it->query(), depth + 1);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    MemoryBuffer mb;
    mb.append(size, data);
    try
    {
        Owned<IPropertyTree> t = createPTree(mb);
        if (t)
        {
            walk(*t, 0);
            StringBuffer out;
            toXML(t, out);
        }
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    return 0;
}
