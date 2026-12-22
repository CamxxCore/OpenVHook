// Resolve only the indexed class-ID records supplied by the companion exporter.
#include <windows.h>
#include <dia2.h>
#include <diacreate.h>
#include <dbghelp.h>
#include <cstdio>
#include <stdexcept>

static void check(HRESULT hr, const char* name) {
    if (hr != S_OK) {
        std::fprintf(stderr, "%s: HRESULT 0x%08lx\n", name, (unsigned long)hr);
        throw std::runtime_error(name);
    }
}

static void emit(IDiaSession* session, DWORD rva, enum SymTagEnum tag, wchar_t kind) {
    IDiaSymbol* symbol = nullptr;
    check(session->findSymbolByRVA(rva, tag, &symbol), "findSymbolByRVA");
    DWORD actual = 0;
    check(symbol->get_relativeVirtualAddress(&actual), "get_relativeVirtualAddress");
    if (actual != rva)
        throw std::runtime_error("DIA returned a nearby symbol");
    BSTR name = nullptr, pretty = nullptr, type_name = nullptr;
    check(symbol->get_name(&name), "get_name");
    if (tag == SymTagPublicSymbol) {
        check(symbol->get_undecoratedNameEx(UNDNAME_NAME_ONLY, &pretty), "undecorate");
    } else {
        IDiaSymbol* type = nullptr;
        check(symbol->get_type(&type), "get_type");
        check(type->get_name(&type_name), "get_type_name");
        ULONGLONG length = 0;
        check(type->get_length(&length), "get_type_length");
        if (length != 4)
            throw std::runtime_error("unexpected storage width");
        type->Release();
    }
    std::wprintf(L"%lc\t%08lx\t%ls\t%ls\t%ls\n", kind, rva, name,
                 pretty ? pretty : L"", type_name ? type_name : L"");
    SysFreeString(name);
    SysFreeString(pretty);
    SysFreeString(type_name);
    symbol->Release();
}

int wmain(int argc, wchar_t** argv) {
    if (argc != 5)
        return 2;
    try {
        check(CoInitializeEx(nullptr, COINIT_MULTITHREADED), "CoInitializeEx");
        GUID guid;
        check(CLSIDFromString(argv[3], &guid), "CLSIDFromString");
        IDiaDataSource* source = nullptr;
        check(NoRegCoCreate(argv[1], __uuidof(DiaSource), __uuidof(IDiaDataSource),
                            reinterpret_cast<void**>(&source)), "NoRegCoCreate");
        check(source->loadAndValidateDataFromPdb(argv[2], &guid, 0, wcstoul(argv[4], nullptr, 10)),
              "loadAndValidateDataFromPdb");
        IDiaSession* session = nullptr;
        check(source->openSession(&session), "openSession");
        char line[64];
        while (std::fgets(line, sizeof(line), stdin)) {
            DWORD rva = strtoul(line, nullptr, 16);
            emit(session, rva, SymTagPublicSymbol, L'P');
            emit(session, rva, SymTagData, L'D');
        }
        session->Release();
        source->Release();
        CoUninitialize();
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
    return 0;
}
