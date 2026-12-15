#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define SYS_SCICOREOS_HELLO 548
#define SYS_SCICOREOS_SUM   549

int main(void) {
errno = 0;
long hello_ret = syscall(SYS_SCICOREOS_HELLO);
if (hello_ret == -1) {
    printf("scicoreos_hello failed: %s\n", strerror(errno));
    return 1;
}
printf("scicoreos_hello returned: %ld\n", hello_ret);

errno = 0;
long sum_ret = syscall(SYS_SCICOREOS_SUM, 15L, 27L);
if (sum_ret == -1) {
    printf("scicoreos_sum failed: %s\n", strerror(errno));
    return 1;
}
printf("scicoreos_sum(15, 27) returned: %ld\n", sum_ret);

return 0;
}
