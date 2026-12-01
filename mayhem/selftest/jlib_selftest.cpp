// Known-answer checks over the jlib code the fuzz harnesses exercise. Prints "PASS <name>" or
// "FAIL <name>" per check; mayhem/test.sh counts them.
#include "jliball.hpp"
#include "jptree.hpp"
#include "jlzw.hpp"
#include "jregexp.hpp"
#include "jevent.hpp"
#include <cstdio>
#include <unistd.h>

static unsigned failures = 0;
static void check(const char *name, bool ok)
{
    printf("%s %s\n", ok ? "PASS" : "FAIL", name);
    if (!ok)
        failures++;
}
#define CHECK(name, expr) do { bool _ok = false; try { _ok = (expr); } catch (IException *e) { e->Release(); } check(name, _ok); } while (0)

static bool xmlParse()
{
    Owned<IPropertyTree> t = createPTreeFromXMLString("<R a='1'><I id='7'>hello &amp; bye</I><I id='8'>two</I></R>");
    return t && streq(t->queryProp("@a"), "1") && streq(t->queryProp("I[@id='7']"), "hello & bye")
        && t->getCount("I") == 2;
}
static bool xmlRoundTrip()
{
    Owned<IPropertyTree> t = createPTreeFromXMLString("<R><x>1</x></R>");
    StringBuffer s;
    toXML(t, s, 0, 0);
    return streq(s.str(), "<R><x>1</x></R>");
}
static bool jsonParse()
{
    Owned<IPropertyTree> t = createPTreeFromJSONString("{\"R\": {\"n\": 42, \"s\": \"a\\nb\", \"arr\": [1, 2, 3]}}");
    return t && t->getPropInt("R/n") == 42 && streq(t->queryProp("R/s"), "a\nb") && t->getCount("R/arr") == 3;
}
static bool yamlParse()
{
    Owned<IPropertyTree> t = createPTreeFromYAMLString("root:\n  name: abc\n  list:\n  - x: 1\n  - x: 2\n");
    return t && streq(t->queryProp("root/@name"), "abc") && t->getCount("root/list") == 2;
}
static bool binaryRoundTrip()
{
    Owned<IPropertyTree> t = createPTreeFromXMLString("<R a='q'><c>z</c></R>");
    MemoryBuffer mb;
    t->serialize(mb);
    Owned<IPropertyTree> t2 = createPTree(mb);
    return t2 && areMatchingPTrees(t, t2);
}
static bool compressRoundTrip(CompressionMethod method)
{
    MemoryBuffer in, compressed, out;
    for (unsigned i = 0; i < 5000; i++)
        in.append((byte)(i % 13));
    compressToBuffer(compressed, in.length(), in.toByteArray(), method);
    decompressToBuffer(out, compressed);
    return out.length() == in.length() && memcmp(out.toByteArray(), in.toByteArray(), in.length()) == 0;
}
static bool regexp()
{
    RegExpr r;
    if (!r.init("b+c"))
        return false;
    const char *f = r.find("aabbbcd");
    StringBuffer s;
    r.findstr(s);
    return f && streq(s.str(), "bbbc");
}
static bool wildmatch()
{
    return WildMatch("hello.txt", "h*.t?t") && !WildMatch("hello.txt", "*.dat");
}
static bool xpath()
{
    Owned<IPropertyTree> t = createPTreeFromXMLString("<R><I id='1'>a</I><I id='2'>b</I></R>");
    return streq(t->queryProp("I[@id='2']"), "b") && streq(t->queryProp("I[2]"), "b") && !t->hasProp("I[@id='3']");
}
static bool decoders()
{
    StringBuffer x, j;
    decodeXML("a&lt;b&#65;", x);
    decodeJSON("x\\ty\\u0041", j);
    MemoryBuffer b;
    JBASE64_Decode("aGVsbG8=", b);
    return streq(x.str(), "a<bA") && streq(j.str(), "x\tyA") && b.length() == 5 && memcmp(b.toByteArray(), "hello", 5) == 0;
}

class CountingVisitor : public CInterfaceOf<IEventVisitor>
{
public:
    unsigned events = 0;
    virtual bool visitFile(const EventFileProperties &) override { return true; }
    virtual bool visitEvent(CEvent &, const EventFileProperties &) override { events++; return true; }
    virtual void departFile(const EventFileProperties &) override {}
};
static bool eventRoundTrip()
{
    const char *path = "selftest-events.evt";
    EventRecorder &recorder = queryRecorder();
    if (!recorder.startRecording("traceid", path, nullptr, 0, 0, 0, false))
        return false;
    recorder.recordIndexCacheHit(1, 0x1000, 0 /* branch */, 0, 9876, 400);
    recorder.recordIndexCacheMiss(1, 0x2000, 1 /* leaf */, 0);
    recorder.recordIndexLoad(1, 0x2000, 1 /* leaf */, 0, 8192, 500, 300);
    recorder.recordIndexEviction(1, 0x1000, 0 /* branch */, 0, 8192);
    EventRecordingSummary summary;
    if (!recorder.stopRecording(&summary, false))
        return false;
    CountingVisitor v;
    bool ok = readEvents(path, v);
    unlink(path);
    return ok && summary.numEvents == 4 && v.events == 4;
}
static bool compressedFileRoundTrip()
{
    const char *path = "selftest-compressed.bin";
    MemoryBuffer in;
    for (unsigned i = 0; i < 100000; i++)
        in.append((byte)(i % 251));
    {
        Owned<IFile> f = createIFile(path);
        Owned<ICompressedFileIO> w = createCompressedFileWriter(f, false, true, nullptr, COMPRESS_METHOD_LZ4, 0, (size32_t)-1, IFEnone);
        w->write(0, in.length(), in.toByteArray());
        w->close();
    }
    Owned<IFile> f = createIFile(path);
    bool ok = isCompressedFile(f);
    MemoryBuffer out;
    if (ok)
    {
        Owned<ICompressedFileIO> r = createCompressedFileReader(f, nullptr, (size32_t)-1, false, IFEnone);
        out.ensureCapacity(in.length() + 16);
        size32_t got = r->read(0, in.length() + 16, (void *)out.bufferBase());
        ok = got == in.length() && memcmp(out.bufferBase(), in.toByteArray(), got) == 0;
    }
    unlink(path);
    return ok;
}

int main()
{
    InitModuleObjects();
    removeLog();
    CHECK("ptree_xml_parse", xmlParse());
    CHECK("ptree_xml_roundtrip", xmlRoundTrip());
    CHECK("ptree_json_parse", jsonParse());
    CHECK("ptree_yaml_parse", yamlParse());
    CHECK("ptree_binary_roundtrip", binaryRoundTrip());
    CHECK("compress_lz4", compressRoundTrip(COMPRESS_METHOD_LZ4));
    CHECK("compress_zstd", compressRoundTrip(COMPRESS_METHOD_ZSTDS));
    CHECK("compress_lzw", compressRoundTrip(COMPRESS_METHOD_LZW));
    CHECK("regexp_find", regexp());
    CHECK("wildmatch", wildmatch());
    CHECK("xpath", xpath());
    CHECK("decoders", decoders());
    CHECK("event_file_roundtrip", eventRoundTrip());
    CHECK("compressed_file_roundtrip", compressedFileRoundTrip());
    return failures ? 1 : 0;
}
