#ifndef NYX_DAV1D_CONFIG_H
#define NYX_DAV1D_CONFIG_H

#ifdef __aarch64__
#define ARCH_AARCH64     1
#define ARCH_ARM         0
#else
#define ARCH_AARCH64     0
#define ARCH_ARM         1
#endif
#define ARCH_LOONGARCH   0
#define ARCH_LOONGARCH32 0
#define ARCH_LOONGARCH64 0
#define ARCH_PPC64LE     0
#define ARCH_RISCV       0
#define ARCH_RV32        0
#define ARCH_RV64        0
#define ARCH_X86         0
#define ARCH_X86_32      0
#define ARCH_X86_64      0

#define CONFIG_8BPC        1
#define CONFIG_16BPC       0
#define CONFIG_LOG         0
#define CONFIG_MACOS_KPERF 0

#define ENDIANNESS_BIG     0
#define HAVE_ASM           1
#define HAVE_AS_FUNC       1
#define HAVE_AS_ARCH_DIRECTIVE 0
#define HAVE_C11_GENERIC   1
#define TRIM_DSP_FUNCTIONS 1

/* CCPLEX doesn't have these extentions (A57) */
#define HAVE_DOTPROD 0
#define HAVE_I8MM    0
#define HAVE_SVE     0
#define HAVE_SVE2    0
#define HAVE_AS_ARCHEXT_DOTPROD_DIRECTIVE 0
#define HAVE_AS_ARCHEXT_I8MM_DIRECTIVE    0
#define HAVE_AS_ARCHEXT_SVE_DIRECTIVE     0
#define HAVE_AS_ARCHEXT_SVE2_DIRECTIVE    0

#define HAVE_MEMALIGN       1
#define HAVE_POSIX_MEMALIGN 0
#define HAVE_ALIGNED_ALLOC  0

#define HAVE_CLOCK_GETTIME         0
#define HAVE_DLSYM                 0
#define HAVE_ELF_AUX_INFO          0
#define HAVE_GETAUXVAL             0
#define HAVE_IO_H                  0
#define HAVE_PTHREAD_GETAFFINITY_NP 0
#define HAVE_PTHREAD_NP_H          0
#define HAVE_PTHREAD_SETAFFINITY_NP 0
#define HAVE_PTHREAD_SETNAME_NP    0
#define HAVE_PTHREAD_SET_NAME_NP   0
#define HAVE_SYS_TYPES_H           1
#define HAVE_UNISTD_H              0

#endif
