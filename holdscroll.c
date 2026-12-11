#define _GNU_SOURCE
// holdscroll: hold the middle mouse button to scroll down fast.
// Build:  gcc -O2 -o holdscroll holdscroll.c
// Run:    sudo ./holdscroll [scrolls_per_second] [/dev/input/eventN]
// Stop:   Ctrl+C. The middle button still reaches other programs as usual.
#include <fcntl.h>
#include <linux/input.h>
#include <linux/uinput.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <time.h>
#include <unistd.h>

#define BIT(a, i) (((a)[(i) / 8] >> ((i) % 8)) & 1)

static volatile sig_atomic_t quit;
static void stop(int s) { (void)s; quit = 1; }

static long long now_ns(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}

static void emit(int u, int type, int code, int value) {
    struct input_event e = {.type = type, .code = code, .value = value};
    if (write(u, &e, sizeof e) < 0) quit = 1;
}

// First device that has a middle button and a scroll wheel (not our own copy).
static int find_mouse(void) {
    for (int i = 0; i < 64; i++) {
        char path[64], name[64] = "";
        unsigned char key[KEY_MAX / 8 + 1] = {0}, rel[REL_MAX / 8 + 1] = {0};
        snprintf(path, sizeof path, "/dev/input/event%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK);
        if (fd < 0) continue;
        ioctl(fd, EVIOCGNAME(sizeof name), name);
        ioctl(fd, EVIOCGBIT(EV_KEY, sizeof key), key);
        ioctl(fd, EVIOCGBIT(EV_REL, sizeof rel), rel);
        if (strcmp(name, "holdscroll virtual mouse") && BIT(key, BTN_MIDDLE) && BIT(rel, REL_WHEEL)) {
            printf("Using %s (%s)\n", path, name);
            return fd;
        }
        close(fd);
    }
    return -1;
}

int main(int argc, char **argv) {
    int hz = argc > 1 ? atoi(argv[1]) : 200;
    if (hz < 1 || hz > 5000) { fprintf(stderr, "Rate must be 1-5000 per second.\n"); return 1; }
    long long gap = 1000000000LL / hz;

    int in = argc > 2 ? open(argv[2], O_RDONLY | O_NONBLOCK) : find_mouse();
    if (in < 0) { fprintf(stderr, "No mouse found (are you running with sudo?).\n"); return 1; }
    int u = open("/dev/uinput", O_WRONLY | O_NONBLOCK);
    if (u < 0) { perror("/dev/uinput"); return 1; }

    // The virtual device only scrolls; the real mouse is left alone, so pointer speed is untouched.
    unsigned char rel[REL_MAX / 8 + 1] = {0};
    ioctl(in, EVIOCGBIT(EV_REL, sizeof rel), rel);
    int hires = BIT(rel, REL_WHEEL_HI_RES);
    ioctl(u, UI_SET_EVBIT, EV_KEY);
    ioctl(u, UI_SET_KEYBIT, BTN_LEFT);  // never used; makes the system treat this as a mouse
    ioctl(u, UI_SET_EVBIT, EV_REL);
    ioctl(u, UI_SET_RELBIT, REL_X);
    ioctl(u, UI_SET_RELBIT, REL_Y);
    ioctl(u, UI_SET_RELBIT, REL_WHEEL);
    if (hires) ioctl(u, UI_SET_RELBIT, REL_WHEEL_HI_RES);
    struct uinput_setup us = {.id = {.bustype = BUS_USB, .vendor = 1, .product = 1}};
    strcpy(us.name, "holdscroll virtual mouse");
    ioctl(u, UI_DEV_SETUP, &us);
    ioctl(u, UI_DEV_CREATE);

    signal(SIGINT, stop);
    signal(SIGTERM, stop);
    printf("Hold the middle button to scroll down at %d/second. Ctrl+C to stop.\n", hz);

    int held = 0;
    long long next = 0;
    struct pollfd p = {in, POLLIN, 0};
    while (!quit) {
        long long wait = held ? next - now_ns() : -1;
        if (held && wait <= 0) {
            if (hires) emit(u, EV_REL, REL_WHEEL_HI_RES, -120);
            emit(u, EV_REL, REL_WHEEL, -1);
            emit(u, EV_SYN, SYN_REPORT, 0);
            next = now_ns() + gap;
            continue;
        }
        struct timespec ts = {wait / 1000000000LL, wait % 1000000000LL};
        if (ppoll(&p, 1, held ? &ts : NULL, NULL) <= 0) continue;
        struct input_event e;
        while (read(in, &e, sizeof e) == sizeof e) {
            if (e.type == EV_KEY && e.code == BTN_MIDDLE) {
                held = e.value != 0;
                next = now_ns();
            }
        }
    }
    ioctl(u, UI_DEV_DESTROY);
    return 0;
}
