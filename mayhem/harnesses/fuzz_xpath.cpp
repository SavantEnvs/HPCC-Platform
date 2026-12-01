// jptree's xpath-subset parser and matcher: the input is an xpath evaluated against a fixed tree
// (queryProp, getElements, and setProp/removeProp on a fresh copy, so no state crosses inputs).
#include "fuzz_common.hpp"

static const char *treeXml =
    "<Root a='1' b='two'><Item id='1' name='x'><Sub>v1</Sub></Item><Item id='2' name='y'><Sub>v2</Sub>"
    "<Sub k='z'>v3</Sub></Item><Other>text</Other><Num>42</Num></Root>";
static Owned<IPropertyTree> base;

extern "C" int LLVMFuzzerInitialize(int *, char ***)
{
    fuzzJlibInit();
    base.setown(createPTreeFromXMLString(treeXml));
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t *data, size_t size)
{
    std::string xp((const char *)data, size);
    const char *x = xp.c_str();
    try
    {
        base->queryProp(x);
        base->hasProp(x);
        Owned<IPropertyTreeIterator> it = base->getElements(x);
        ForEach(*it)
            it->query().queryName();
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    try
    {
        Owned<IPropertyTree> copy = createPTreeFromIPT(base);
        copy->setProp(x, "v");
        copy->addProp(x, "w");
        copy->removeProp(x);
    }
    catch (IException *e)
    {
        releaseException(e);
    }
    return 0;
}
