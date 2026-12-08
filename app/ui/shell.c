/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal */
/* The template's helpers, kept from fm1-base's template app (CHRYSALITH, 2026-11-22: moved here out of the bring-up
 * app.c, the play page around them now): text without libc, a short message over the header (and to a screen reader),
 * Bluetooth on / off and a Bluetooth MIDI device (lib/btdev). Part of app.c's unity build: settings_t set, set_dirty
 * and ui/play.c's redraw flag come from around it. */

static struct {
    char msg[2][24];                     /* a short message over the header */
    uint32_t msg_until;
    uint8_t looking;                     /* Bluetooth MIDI devices: the scan's list up (lib/btdev) */
} sh;
static uint8_t sh_redraw;                /* something to draw (ui/play.c) */

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        sh.msg[0][i] = a[i];
    sh.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        sh.msg[1][i] = b[i];
    sh.msg[1][i] = 0;
    sh.msg_until = plat_ms() + 1300u;
    sh_redraw = 1;
    if (ann_on()) {                          /* and to a screen reader (announce.c, fm1-reader) */
        t[0] = 0;
        text_cat(t, sh.msg[0]);
        if (sh.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, sh.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

static void note_name(int32_t note, char *b)
{
    static const char *const N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char o[12];
    b[0] = 0;
    text_cat(b, N[note % 12]);
    int_text(note / 12 - 1, o);
    text_cat(b, o);
}

/* Bluetooth off or on (kept with the settings, so it stays so at the next power-on) */
static void ble_toggle(void)
{
    set.ble_off = (uint8_t)!set.ble_off;
    set_dirty = 1;
    plat_ble_enable(!set.ble_off);
    app_say("BLUETOOTH", set.ble_off ? "OFF" : "ON");
}

/* a Bluetooth MIDI device (FM1B_BLE_CENTRAL, lib/btdev): look for devices, then connect to the one ALGORITHM picks,
 * then let it go */
static void ble_device_say(void)
{
    char name[21];
    if (btdev_found(btdev_pick(), name, 0))
        app_say("DEVICE", name);
    else
        app_say("BLE", "SCANNING");
}
static void ble_device_button(void)
{
    int ev;
    if (!btdev_busy() && !sh.looking) {
        sh.looking = 1;
        app_say("BLE", "SCANNING");
        return;
    }
    ev = btdev_save();
    sh.looking = 0;
    app_say(ev == BTDEV_CONNECTING ? btdev_word(ev) : "BLE", ev == BTDEV_CONNECTING ? btdev_name() : btdev_word(ev));
}

/* each frame: a device found is named at once (DEVICE connects to it); connected, given up or lost said */
static void ble_dev_poll(void)
{
    if (FM1B_BLE_CENTRAL) {
        static int found;
        int n = sh.looking ? btdev_count() : 0, ev;
        btdev_page(sh.looking && !set.ble_off);
        if (n > found && btdev_pick() < n)
            ble_device_say();
        found = n;
        while ((ev = btdev_event()) != BTDEV_NONE)
            if (ev == BTDEV_CONNECTED || ev == BTDEV_NO_ANSWER || ev == BTDEV_LOST)
                app_say("DEVICE", btdev_word(ev));
    }
}
