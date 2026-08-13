#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>

/* Forward declarations from main.c */
extern void uart_putc(char c);
extern int __io_getchar(void);

int _write(int file, char *ptr, int len) {
    (void)file;
    for (int i = 0; i < len; i++) {
        uart_putc(ptr[i]);
    }
    return len;
}

int _read(int file, char *ptr, int len) {
    (void)file;
    if (len > 0) {
        *ptr = (char)__io_getchar();
        return 1;
    }
    return 0;
}

int _fstat(int file, struct stat *st) {
    (void)file;
    st->st_mode = S_IFCHR;
    return 0;
}

int _lseek(int file, int ptr, int dir) {
    (void)file; (void)ptr; (void)dir;
    return 0;
}

int _isatty(int file) {
    (void)file;
    return 1;
}

int _close(int file) {
    (void)file;
    return -1;
}

extern char _ebss;
static char *heap_end = 0;

caddr_t _sbrk(int incr) {
    char *prev_heap_end;

    if (heap_end == 0) {
        heap_end = &_ebss;
    }
    prev_heap_end = heap_end;

    /* A proper implementation would check RAM limits here */
    heap_end += incr;
    return (caddr_t) prev_heap_end;
}

void _exit(int status) {
    (void)status;
    while (1);
}

int _kill(int pid, int sig) {
    (void)pid; (void)sig;
    errno = EINVAL;
    return -1;
}

int _getpid(void) {
    return 1;
}
