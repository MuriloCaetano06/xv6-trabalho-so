#ifndef SYSDATA_H
#define SYSDATA_H

struct
  sysdata { // A definição da estrutura sysdata, que é conhecida por ambos os lados (kernel e user) do sistema operacional.
  char sysname[64];    // Nome do sistema (xv6)
  char sysversion[64]; // Versao do sistema
  char sysarq
    [64]; // Arquitetura do sistema (riscv64 ou riscv32, unknown se não reconhecido)
};

#define SYSNAME "xv6"

#define STR_HELPER(x) #x
#define STR(x)        STR_HELPER(x)

#if defined(__riscv) && __riscv_xlen == 64
#define SYSARCH "riscv" STR(__riscv_xlen)
#elif defined(__riscv) && __riscv_xlen == 32
#define SYSARCH "riscv" STR(__riscv_xlen)
#else
#define SYSARCH "unknown"
#endif

#endif
