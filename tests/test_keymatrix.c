/* The keyboard matrix read both ways round: a key held pulls its row low when its column is driven low (port A out,
 * port B in, the usual way), and pulls its column low when its row is driven low (port B out, port A in). Klax checks
 * every key both ways ($FA1E), so a joystick in port 1 can't pass for a key. Needs no game data. */
#include "c64/machine.h"
#include <stdio.h>
#include <string.h>
static int fails;
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fails++; } else printf("ok:   %s\n", #c); } while (0)
static int held_col = 7, held_row = 4;   /* Space */
static u8 keys(u8 col, u16 pc) { (void)pc; return (u8)(held_col >= 0 && !(col & (1 << held_col)) ? ~(1 << held_row) : 0xFF); }
static u8 joy(u16 pc) { (void)pc; return 0xFF; }
int main(void) {
    machine_reset(); memset(machine_hooks, 0, sizeof machine_hooks);
    H.read_keys = keys; H.read_joy2 = joy;
    /* the usual way: column 7 driven low, row 4 reads low */
    bus_write(0xDC02, 0xFF); bus_write(0xDC03, 0x00); bus_write(0xDC00, 0x7F);
    CHECK(bus_read(0xDC01) == 0xEF);
    bus_write(0xDC00, 0xFE);
    CHECK(bus_read(0xDC01) == 0xFF);
    /* the other way: row 4 driven low, column 7 reads low */
    bus_write(0xDC02, 0x00); bus_write(0xDC03, 0xFF); bus_write(0xDC01, 0xEF);
    CHECK(bus_read(0xDC00) == 0x7F);
    bus_write(0xDC01, 0xFE);                              /* another row: nothing */
    CHECK(bus_read(0xDC00) == 0xFF);
    /* nothing held: nothing either way */
    held_col = -1;                                        /* no key held */
    bus_write(0xDC01, 0x00);
    CHECK(bus_read(0xDC00) == 0xFF);
    printf("%d failures\n", fails);
    return fails != 0;
}
