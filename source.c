int main(void)
{
    for (int i = 0; i < 10; i++) {
        if (i % 2 == 0) {
            i += 2;
        } else {
            continue;
        }

        if (i == 3) {
            break;
        }
    }
    int i;
    while (1) {
        if (i % 2 == 0) {
            i += 2;
        } else {
            continue;
        }

        if (i == 3) {
            break;
        }
    }

    do {
        if (i % 2 == 0) {
            i += 2;
        } else {
            continue;
        }

        if (i == 3) {
            break;
        }
    } while (1);
    return 0;
}
