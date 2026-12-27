// from matohero src/nu2api/nuwin32/cpuid.cpp
/* What the CPU feature detection finds (Intel's CPUID sample; the names are ours). The function that fills them,
 * CpuDetectFeatures at 0x5840e0, was inline asm in the original and is not written. */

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
