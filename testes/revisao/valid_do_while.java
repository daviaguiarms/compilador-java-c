class T {
    void f() {
        int i = 0;
        do {
            i++;
            if (i == 2) {
                continue;
            }
            if (i == 4) {
                break;
            }
        } while (i < 5);
    }
}
