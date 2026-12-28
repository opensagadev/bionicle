// from matohero src/nu2api/nuwin32/cpuid.cpp
/* What the CPU feature detection finds (Intel's CPUID sample; the names are ours). The function that fills them
 * was inline assembly in the original; it is saga-pc's, which has the same function. */

#include <excpt.h>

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

/* Detects the CPU with a hand-written inline assembly block; the shifts by
   zero come from its uniform field-extraction pattern. */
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
        jne has_cpuid
        mov cpu_has_cpuid, 0
        mov cpu_max_level, 0
        mov ebx, dword ptr cpu_no_cpuid_string[0]
        mov edx, dword ptr cpu_no_cpuid_string[4]
        mov ecx, dword ptr cpu_no_cpuid_string[8]
        mov dword ptr cpu_vendor_string[0], ebx
        mov dword ptr cpu_vendor_string[4], edx
        mov dword ptr cpu_vendor_string[8], ecx
        jmp done
    has_cpuid:
        mov cpu_has_cpuid, 1
        mov eax, 0
        cpuid
        mov cpu_max_level, eax
        mov dword ptr cpu_vendor_string[0], ebx
        mov dword ptr cpu_vendor_string[4], edx
        mov dword ptr cpu_vendor_string[8], ecx
        cmp ebx, dword ptr cpu_intel_string[0]
        jne not_intel
        cmp edx, dword ptr cpu_intel_string[4]
        jne not_intel
        cmp ecx, dword ptr cpu_intel_string[8]
        jne not_intel
        mov cpu_vendor, 1
        jmp vendor_known
    not_intel:
        cmp ebx, dword ptr cpu_amd_string[0]
        jne not_amd
        cmp edx, dword ptr cpu_amd_string[4]
        jne not_amd
        cmp ecx, dword ptr cpu_amd_string[8]
        jne not_amd
        mov cpu_vendor, 2
        jmp vendor_known
    not_amd:
        cmp ebx, dword ptr cpu_cyrix_string[0]
        jne not_cyrix
        cmp edx, dword ptr cpu_cyrix_string[4]
        jne not_cyrix
        cmp ecx, dword ptr cpu_cyrix_string[8]
        jne not_cyrix
        mov cpu_vendor, 3
        jmp vendor_known
    not_cyrix:
        mov cpu_vendor, 0
    vendor_known:
        cmp eax, 0
        je done
        mov eax, 1
        cpuid
        mov edi, eax
        and edi, 0x3000
        shr edi, 12
        mov cpu_type, edi
        mov edi, eax
        and edi, 0xf00
        shr edi, 8
        mov cpu_family, edi
        mov edi, eax
        and edi, 0xf0
        shr edi, 4
        mov cpu_model, edi
        mov edi, eax
        and edi, 0xf
        shr edi, 0
        mov cpu_stepping, edi
        mov cpu_brand_id, bl
        mov edi, edx
        and edi, 0x1
        shr edi, 0
        mov cpu_fpu, edi
        mov edi, edx
        and edi, 0x2
        shr edi, 1
        mov cpu_vme, edi
        mov edi, edx
        and edi, 0x1
        shr edi, 0
        mov cpu_fpu, edi
        mov edi, edx
        and edi, 0x4
        shr edi, 2
        mov cpu_de, edi
        mov edi, edx
        and edi, 0x8
        shr edi, 3
        mov cpu_pse, edi
        mov edi, edx
        and edi, 0x10
        shr edi, 4
        mov cpu_tsc, edi
        mov edi, edx
        and edi, 0x20
        shr edi, 5
        mov cpu_msr, edi
        mov edi, edx
        and edi, 0x40
        shr edi, 6
        mov cpu_pae, edi
        mov edi, edx
        and edi, 0x80
        shr edi, 7
        mov cpu_mce, edi
        mov edi, edx
        and edi, 0x100
        shr edi, 8
        mov cpu_cx8, edi
        mov edi, edx
        and edi, 0x200
        shr edi, 9
        mov cpu_apic, edi
        mov edi, edx
        and edi, 0x1000
        shr edi, 12
        mov cpu_mtrr, edi
        mov edi, edx
        and edi, 0x2000
        shr edi, 13
        mov cpu_pge, edi
        mov edi, edx
        and edi, 0x4000
        shr edi, 14
        mov cpu_mca, edi
        mov edi, edx
        and edi, 0x8000
        shr edi, 15
        mov cpu_cmov, edi
        mov edi, edx
        and edi, 0x800000
        shr edi, 23
        mov cpu_mmx, edi
        mov eax, cpu_vendor
        cmp eax, 1
        je intel_features
        cmp eax, 2
        je amd_features
        cmp eax, 3
        je cyrix_features
        jmp done
    intel_features:
        mov edi, edx
        and edi, 0x2000000
        shr edi, 25
        mov cpu_sse, edi
        mov edi, edx
        and edi, 0x4000000
        shr edi, 26
        mov cpu_sse2, edi
        jmp done
    amd_features:
        mov edi, edx
        and edi, 0x2000000
        shr edi, 25
        mov cpu_sse, edi
        mov eax, 0x80000000
        cpuid
        mov cpu_ext_max, eax
        test eax, eax
        je done
        mov eax, 0x80000001
        cpuid
        mov cpu_ext_features, edx
        mov edi, edx
        and edi, 0x80000000
        shr edi, 31
        mov cpu_amd_3dnow, edi
        jmp done
    cyrix_features:
        mov eax, 0x80000000
        cpuid
        mov cpu_ext_max, eax
        cmp eax, 0x80000000
        jl done
        mov eax, 0x80000001
        cmp eax, cpu_ext_max
        ja done
        cpuid
        mov cpu_ext_features, edx
        jmp done
    done:
    }
    if (cpu_vendor == 2 && cpu_sse != 0) {
        // Executing an SSE instruction faults when the OS has not enabled SSE state saving.
        __try {
            __asm orps xmm0, xmm0
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            cpu_sse = 0;
        }
    }
    cpu_detected = 1;
}
