int not_main()
{
    int i = 0;
    while (i < 10) {
        if (i == 5) {
            i += 3;
        } else if (i == 0) {
            i += 2;
        }
        i++;
    }
    return 0;
}
