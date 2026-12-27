// from matohero src/nu2api/nuwin32/cpuid.cpp
#include <windows.h>

/* The CPU feature detection (Intel's CPUID sample, with its names after the sample's fields:
 * ours). The globals are the PC layer's, kept at the addresses the exe has them. */

int cpu_vendor;
int cpu_amd_3dnow;
int cpu_sse;
int cpu_sse2;
unsigned int cpu_ext_max;
unsigned int cpu_ext_features;
int cpu_has_cpuid;
int cpu_max_level;
int cpu_type;
int cpu_family;
int cpu_model;
int cpu_stepping;
char cpu_brand_id;
int cpu_fpu;
int cpu_vme;
int cpu_de;
int cpu_pse;
int cpu_tsc;
int cpu_msr;
int cpu_pae;
int cpu_mce;
int cpu_cx8;
int cpu_apic;
int cpu_mtrr;
int cpu_pge;
int cpu_mca;
int cpu_cmov;
int cpu_mmx;
int cpu_detected;
char cpu_amd_string[16] = "AuthenticAMD";
char cpu_cyrix_string[16] = "CyrixInstead";
char cpu_vendor_string[16] = "????????????";
char cpu_no_cpuid_string[16] = "__No_CPUID__";
char cpu_intel_string[16] = "GenuineIntel";

/* Asks the processor what it is (CPUID, if it has it) and whether its SSE works. */
extern "C" void CpuDetectFeatures(void) {
    __asm {
        pushfd
        pop eax
        mov ecx, eax
        xor eax, 0x200000
        push eax
        popfd
        pushfd
        pop eax
        xor eax, ecx
        jne L584154
        mov dword ptr [cpu_has_cpuid], 0x0
        mov dword ptr [cpu_max_level], 0x0
        mov ebx, dword ptr [cpu_no_cpuid_string]
        mov edx, dword ptr [cpu_no_cpuid_string+4]
        mov ecx, dword ptr [cpu_no_cpuid_string+8]
        mov dword ptr [cpu_vendor_string], ebx
        mov dword ptr [cpu_vendor_string+4], edx
        mov dword ptr [cpu_vendor_string+8], ecx
        jmp done
    L584154:
        mov dword ptr [cpu_has_cpuid], 0x1
        mov eax, 0x0
        cpuid
        mov dword ptr [cpu_max_level], eax
        mov dword ptr [cpu_vendor_string], ebx
        mov dword ptr [cpu_vendor_string+4], edx
        mov dword ptr [cpu_vendor_string+8], ecx
        cmp ebx, dword ptr [cpu_intel_string]
        jne L5841a0
        cmp edx, dword ptr [cpu_intel_string+4]
        jne L5841a0
        cmp ecx, dword ptr [cpu_intel_string+8]
        jne L5841a0
        mov dword ptr [cpu_vendor], 0x1
        jmp L5841f2
    L5841a0:
        cmp ebx, dword ptr [cpu_amd_string]
        jne L5841c4
        cmp edx, dword ptr [cpu_amd_string+4]
        jne L5841c4
        cmp ecx, dword ptr [cpu_amd_string+8]
        jne L5841c4
        mov dword ptr [cpu_vendor], 0x2
        jmp L5841f2
    L5841c4:
        cmp ebx, dword ptr [cpu_cyrix_string]
        jne L5841e8
        cmp edx, dword ptr [cpu_cyrix_string+4]
        jne L5841e8
        cmp ecx, dword ptr [cpu_cyrix_string+8]
        jne L5841e8
        mov dword ptr [cpu_vendor], 0x3
        jmp L5841f2
    L5841e8:
        mov dword ptr [cpu_vendor], 0x0
    L5841f2:
        cmp eax, 0x0
        je done
        mov eax, 0x1
        cpuid
        mov edi, eax
        and edi, 0x3000
        shr edi, 0xc
        mov dword ptr [cpu_type], edi
        mov edi, eax
        and edi, 0xf00
        shr edi, 0x8
        mov dword ptr [cpu_family], edi
        mov edi, eax
        and edi, 0xf0
        shr edi, 0x4
        mov dword ptr [cpu_model], edi
        mov edi, eax
        and edi, 0xf
        shr edi, 0x0
        mov dword ptr [cpu_stepping], edi
        mov byte ptr [cpu_brand_id], bl
        mov edi, edx
        and edi, 0x1
        shr edi, 0x0
        mov dword ptr [cpu_fpu], edi
        mov edi, edx
        and edi, 0x2
        shr edi, 1
        mov dword ptr [cpu_vme], edi
        mov edi, edx
        and edi, 0x1
        shr edi, 0x0
        mov dword ptr [cpu_fpu], edi
        mov edi, edx
        and edi, 0x4
        shr edi, 0x2
        mov dword ptr [cpu_de], edi
        mov edi, edx
        and edi, 0x8
        shr edi, 0x3
        mov dword ptr [cpu_pse], edi
        mov edi, edx
        and edi, 0x10
        shr edi, 0x4
        mov dword ptr [cpu_tsc], edi
        mov edi, edx
        and edi, 0x20
        shr edi, 0x5
        mov dword ptr [cpu_msr], edi
        mov edi, edx
        and edi, 0x40
        shr edi, 0x6
        mov dword ptr [cpu_pae], edi
        mov edi, edx
        and edi, 0x80
        shr edi, 0x7
        mov dword ptr [cpu_mce], edi
        mov edi, edx
        and edi, 0x100
        shr edi, 0x8
        mov dword ptr [cpu_cx8], edi
        mov edi, edx
        and edi, 0x200
        shr edi, 0x9
        mov dword ptr [cpu_apic], edi
        mov edi, edx
        and edi, 0x1000
        shr edi, 0xc
        mov dword ptr [cpu_mtrr], edi
        mov edi, edx
        and edi, 0x2000
        shr edi, 0xd
        mov dword ptr [cpu_pge], edi
        mov edi, edx
        and edi, 0x4000
        shr edi, 0xe
        mov dword ptr [cpu_mca], edi
        mov edi, edx
        and edi, 0x8000
        shr edi, 0xf
        mov dword ptr [cpu_cmov], edi
        mov edi, edx
        and edi, 0x800000
        shr edi, 0x17
        mov dword ptr [cpu_mmx], edi
        mov eax, dword ptr [cpu_vendor]
        cmp eax, 0x1
        je L584359
        cmp eax, 0x2
        je L58437d
        cmp eax, 0x3
        je L5843be
        jmp done
    L584359:
        mov edi, edx
        and edi, 0x2000000
        shr edi, 0x19
        mov dword ptr [cpu_sse], edi
        mov edi, edx
        and edi, 0x4000000
        shr edi, 0x1a
        mov dword ptr [cpu_sse2], edi
        jmp done
    L58437d:
        mov edi, edx
        and edi, 0x2000000
        shr edi, 0x19
        mov dword ptr [cpu_sse], edi
        mov eax, 0x80000000
        cpuid
        mov dword ptr [cpu_ext_max], eax
        test eax, eax
        je done
        mov eax, 0x80000001
        cpuid
        mov dword ptr [cpu_ext_features], edx
        mov edi, edx
        and edi, 0x80000000
        shr edi, 0x1f
        mov dword ptr [cpu_amd_3dnow], edi
        jmp done
    L5843be:
        mov eax, 0x80000000
        cpuid
        mov dword ptr [cpu_ext_max], eax
        cmp eax, 0x80000000
        jl done
        mov eax, 0x80000001
        cmp eax, dword ptr [cpu_ext_max]
        ja done
        cpuid
        mov dword ptr [cpu_ext_features], edx
        jmp done
    done:
    }
    if (cpu_vendor == 2 && cpu_sse != 0) {
        __try {
            __asm orps xmm0, xmm0
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            cpu_sse = 0;
        }
    }
    cpu_detected = 1;
}
