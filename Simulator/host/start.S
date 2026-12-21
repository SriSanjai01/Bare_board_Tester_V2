.globl _start
_start:
 .option push
 .option norelax
 la gp, __global_pointer$
 .option pop
 li sp, 0x03fffff0
 la tp, tls_area
 call __libc_init_array
 call main
 li a7, 5
 ecall
.bss
.balign 16
tls_area: .space 4096
