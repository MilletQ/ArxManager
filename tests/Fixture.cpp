#ifndef VERSION
#define VERSION 1
#endif
extern "C" __declspec(dllexport) const char* ShowTest() {
    return VERSION == 1 ? "test1" : "test2";
}
