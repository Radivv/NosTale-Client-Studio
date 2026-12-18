#include "Diag.h"
#include "../core/Utils/Logger.h"

namespace
{
    DWORD g_mainThreadId = 0;

    void DescribeAddr(DWORD addr, char* out, size_t n)
    {
        HMODULE m = nullptr;
        char name[MAX_PATH] = "?";
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)addr, &m) && m)
        {
            GetModuleFileNameA(m, name, MAX_PATH);
            const char* b = strrchr(name, '\\');
            snprintf(out, n, "%s+%lx", b ? b + 1 : name, (unsigned long)(addr - (DWORD)m));
        }
        else
            snprintf(out, n, "%lx", (unsigned long)addr);
    }

    bool IsCode(DWORD a)
    {
        MEMORY_BASIC_INFORMATION mbi{};
        if (!VirtualQuery((LPCVOID)a, &mbi, sizeof(mbi))) return false;
        if (mbi.State != MEM_COMMIT || mbi.Type != MEM_IMAGE) return false;
        return (mbi.Protect & (PAGE_EXECUTE | PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY)) != 0;
    }

    LONG CALLBACK Veh(PEXCEPTION_POINTERS e)
    {
        static volatile LONG count = 0;
        const DWORD code = e->ExceptionRecord->ExceptionCode;
        if (code == 0x0EEDFADE || code == 0x406D1388 || code == DBG_PRINTEXCEPTION_C || code == 0xE06D7363) return EXCEPTION_CONTINUE_SEARCH;
        if (InterlockedIncrement(&count) > 8) return EXCEPTION_CONTINUE_SEARCH;
        CONTEXT* cx = e->ContextRecord;
        char buf[2048]; int len = 0; char d[128]; char d2[128];
        DescribeAddr((DWORD)e->ExceptionRecord->ExceptionAddress, d, sizeof(d));
        len += snprintf(buf + len, sizeof(buf) - len, "[EXCEPTION] code=%08lx address=%s thread=%lu eax=%08lx ecx=%08lx edx=%08lx ebx=%08lx esi=%08lx edi=%08lx",
            (unsigned long)code, d, (unsigned long)GetCurrentThreadId(), cx->Eax, cx->Ecx, cx->Edx, cx->Ebx, cx->Esi, cx->Edi);
        if (code == 0xC0000005)
        {
            DescribeAddr((DWORD)e->ExceptionRecord->ExceptionInformation[1], d2, sizeof(d2));
            len += snprintf(buf + len, sizeof(buf) - len, " %s=%s", e->ExceptionRecord->ExceptionInformation[0] ? "write" : "read", d2);
        }
        len += snprintf(buf + len, sizeof(buf) - len, " stos:");
        int shown = 0;
        for (int i = 0; i < 200 && shown < 12; i++)
        {
            DWORD* p = (DWORD*)(cx->Esp + i * 4);
            if (IsBadReadPtr(p, 4)) break;
            if (IsCode(*p)) { DescribeAddr(*p, d2, sizeof(d2)); len += snprintf(buf + len, sizeof(buf) - len, " %s", d2); shown++; }
        }
        Logger::Log("%s", buf);
        return EXCEPTION_CONTINUE_SEARCH;
    }
}

void RGDiagStart(DWORD mainThreadId)
{
    g_mainThreadId = mainThreadId;
    AddVectoredExceptionHandler(1, Veh);
}
