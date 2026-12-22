int g;
int arr[10];

int add(int a, int b)
{
    return a + b * 2;
}

void run(void)
{
    int i = 0;
    for (;;) {
        i++;
    }
    while (i < 10) {
        i += 1;
    }
    do {
        i--;
    } while (i > 0);
    if (i % 2 == 0) {
        arr[0] = add(1, 2);
    } else {
        ;
    }
}
