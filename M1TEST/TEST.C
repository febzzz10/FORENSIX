#include <stdio.h>

extern int asm_add(int a, int b);

int main(void) {
    int sz_int = (int)sizeof(int);
    int sz_long = (int)sizeof(long);
    int sum = asm_add(1234, 4321);

    printf("sizeof(int)  = %d\n", sz_int);
    printf("sizeof(long) = %d\n", sz_long);
    printf("asm_add(1234, 4321) = %d\n", sum);

    if (sz_int == 2 && sz_long == 4 && sum == 5555) {
        printf("STATUS: PASS\n");
        return 0;
    }

    printf("STATUS: FAIL\n");
    return 1;
}
