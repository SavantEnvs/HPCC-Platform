// jlib event-trace file reader (jevent.cpp readEvents, what tools/evtool reads): file header,
// attribute decoding and optional compression, on a file built from the input.
#include "fuzz_common.hpp"
#include "jevent.hpp"

class NullVisitor : public CInterfaceOf<IEventVisitor>
{
public:
    unsigned events = 0;
    virtual bool visitFile(const EventFileProperties &) override { return true; }
    virtual bool visitEvent(CEvent &, const EventFileProperties &) override { return ++events < 100000; }
    virtual void departFile(const EventFileProperties &) override {}
};

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fuzzJlibInit(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    std::string path = writeTempInput(data, size);
    if (path.empty())
        return 0;
    try
    {
        NullVisitor visitor;
        readEvents(path.c_str(), visitor);
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    unlink(path.c_str());
    return 0;
}
