#include <stddef.h>
#include <sys/types.h>
extern char _end;static char*brk_=0;void*_sbrk(ptrdiff_t n){if(!brk_)brk_=&_end;char*o=brk_;brk_+=n;return o;}void*sbrk(ptrdiff_t n){return _sbrk(n);}
static long ec(long n,long a,long b){register long a0 asm("a0")=a,a1 asm("a1")=b,a7 asm("a7")=n;asm volatile("ecall":"+r"(a0):"r"(a1),"r"(a7):"memory");return a0;}
int _write(int f,const char*p,int n){ec(6,(long)p,n);return n;}int write(int f,const void*p,size_t n){return _write(f,p,n);}
void _exit(int c){ec(5,c,0);for(;;);}int _close(int f){return -1;}int _read(int f,char*p,int n){return 0;}int _lseek(int f,int o,int w){return 0;}int _fstat(int f,void*s){return -1;}int _isatty(int f){return 1;}int _kill(int a,int b){return -1;}int _getpid(void){return 1;}
void _init(void){}void _fini(void){}
#include <reent.h>
static struct _reent R=_REENT_INIT(R);struct _reent*__getreent(void){return &R;}
static void*tls[8];static int nk;int pthread_key_create(unsigned*k,void(*d)(void*)){*k=nk++;return 0;}int pthread_key_delete(unsigned k){return 0;}void*pthread_getspecific(unsigned k){return tls[k];}int pthread_setspecific(unsigned k,const void*v){tls[k]=(void*)v;return 0;}
int pthread_mutex_lock(void*m){return 0;}int pthread_mutex_unlock(void*m){return 0;}int pthread_mutex_destroy(void*m){return 0;}int pthread_mutex_init(void*m,void*a){return 0;}
int _open(const char*p,int f,int m){return -1;}int _getentropy(void*b,size_t n){return -1;}
