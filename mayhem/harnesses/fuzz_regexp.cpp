// jlib's own regex compiler/matcher (RegExpr) and wildcard matchers (WildMatch, WildMatchReplace),
// used on user-supplied filters and file masks. Input: pattern NUL subject [NUL replacement].
#include "fuzz_common.hpp"

extern "C" int LLVMFuzzerInitialize(int *, char ***) { fuzzJlibInit(); return 0; }

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    std::string buf((const char *)data, size);
    buf.push_back('\0');
    buf.push_back('\0');
    buf.push_back('\0');
    const char *pat = buf.c_str();
    const char *subj = pat + strlen(pat) + 1;
    const char *repl = subj + strlen(subj) + 1;
    bool nocase = size && (data[size - 1] & 1);
    try
    {
        RegExpr r;
        if (r.init(pat, nocase))
        {
            // replace() edits the searched string in place, bounded by maxlen (jregexp.hpp), so search a
            // copy that has room for the replacement.
            size32_t sl = (size32_t)strlen(subj), rl = (size32_t)strlen(repl);
            std::string work(subj, sl);
            work.resize(sl + rl + 1, '\0');
            if (r.find(&work[0]))
            {
                StringBuffer s;
                r.findstr(s);
                r.replace(repl, (size32_t)work.size());
                r.findnext();
            }
        }
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    try
    {
        WildMatch(subj, pat, nocase);
        StringBuffer out;
        WildMatchReplace(subj, pat, repl, nocase, out);
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    return 0;
}
