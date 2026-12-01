int global_a = 4;

int func_c(int x) {
    return x < 0 ? -2 * x : x << 5;
}

void _start(void) {
    global_a = func_c(global_a);
    for (;;)
        ;
}

// arm-none-eabi-gcc -O2 -mthumb -mcpu=cortex-m4 -nostdlib -o thumb.elf thumb.c
