#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <time.h>

#define STATE_SIZE 12058552
#define OFFSET_OUT 3403864
#define OFFSET_WAD 3669944

// Exported by libdoom.a (compiled from doom.blood)
extern void tick(void *g, uint32_t keys, float turn);

static struct termios orig_termios;

static void disable_raw_mode(void) {
    printf("\x1b[?25h\x1b[0m\x1b[2J\x1b[H"); // Show cursor, reset colors, clear
    fflush(stdout);
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &orig_termios);
}

static void enable_raw_mode(void) {
    tcgetattr(STDIN_FILENO, &orig_termios);
    atexit(disable_raw_mode);
    struct termios raw = orig_termios;
    raw.c_iflag &= ~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= ~(OPOST);
    raw.c_cflag |= (CS8);
    raw.c_lflag &= ~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSAFLUSH, &raw);
    printf("\x1b[?25l\x1b[2J\x1b[H"); // Hide cursor, clear screen
    fflush(stdout);
}

int main(int argc, char **argv) {
    const char *wad_path = "doom1.wad";
    int test_frame_mode = 0;
    if (argc > 1 && strcmp(argv[1], "--test-frame") == 0) {
        test_frame_mode = 1;
        wad_path = argc > 2 ? argv[2] : "doom1.wad";
    } else if (argc > 1) {
        wad_path = argv[1];
    }

    FILE *f = fopen(wad_path, "rb");
    if (!f) {
        fprintf(stderr, "Could not open %s\n", wad_path);
        return 1;
    }

    fseek(f, 0, SEEK_END);
    long wad_size = ftell(f);
    fseek(f, 0, SEEK_SET);

    void *g = calloc(1, STATE_SIZE);
    if (!g) {
        fprintf(stderr, "Could not allocate state\n");
        fclose(f);
        return 1;
    }

    if (fread((char*)g + OFFSET_WAD, 1, wad_size, f) != (size_t)wad_size) {
        fprintf(stderr, "Could not read WAD\n");
        free(g);
        fclose(f);
        return 1;
    }
    fclose(f);

    if (!test_frame_mode) {
        enable_raw_mode();
    }

    // Determine terminal dimensions
    struct winsize ws;
    int term_cols = 80;
    int term_rows = 24;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        term_cols = ws.ws_col;
        term_rows = ws.ws_row;
    }

    // We render into cols x rows*2 virtual pixels (since each char is 1x2 half-blocks)
    int render_cols = term_cols > 160 ? 160 : (term_cols > 80 ? term_cols : 80);
    int render_rows = (term_rows - 1) * 2; // Leave 1 line for status
    if (render_rows > 200) render_rows = 200;

    uint32_t *fb = (uint32_t*)((char*)g + OFFSET_OUT);

    // Boot the game (skip intro screen)
    for (int i = 0; i < 84; i++) {
        uint32_t k = (i == 80 || i == 82) ? 64 : 0;
        tick(g, k, 0.0f);
    }

    // Framebuffer output buffer for stdout to minimize syscalls
    char *out_buf = malloc(render_cols * (render_rows / 2) * 64 + 1024);

    int running = 1;
    uint32_t keys = 0;
    float turn = 0.0f;

    struct timespec last_time;
    clock_gettime(CLOCK_MONOTONIC, &last_time);

    while (running) {
        // Read input
        char c;
        keys = 0;
        turn = 0.0f;
        while (read(STDIN_FILENO, &c, 1) == 1) {
            if (c == 'q' || c == 'Q' || c == 27) { // q or ESC to quit
                running = 0;
                break;
            }
            if (c == 'w' || c == 'W') keys |= 1;    // Forward
            if (c == 's' || c == 'S') keys |= 2;    // Back
            if (c == 'a' || c == 'A') keys |= 16;   // Strafe Left
            if (c == 'd' || c == 'D') keys |= 32;   // Strafe Right
            if (c == 'j' || c == 'J') turn += 0.12f; // Turn Left
            if (c == 'l' || c == 'L') turn -= 0.12f; // Turn Right
            if (c == ' ') keys |= 64;               // Fire
            if (c == 'e' || c == 'E') keys |= 128;  // Use
            if (c == '1') keys |= 512;
            if (c == '2') keys |= 1024;
            if (c == '3') keys |= 1536;
            if (c == 'm' || c == 'M') keys |= 4096; // Map
        }

        if (!running) break;

        // Advance Doom engine by 1 tick
        tick(g, keys, turn);

        // Render frame to terminal with 24-bit ANSI truecolor
        char *ptr = out_buf;
        ptr += sprintf(ptr, "\x1b[H"); // Cursor to home (0,0)

        for (int y = 0; y < render_rows; y += 2) {
            int src_y1 = (y * 200) / render_rows;
            int src_y2 = ((y + 1) * 200) / render_rows;
            uint32_t last_fg = 0xffffffff;
            uint32_t last_bg = 0xffffffff;

            for (int x = 0; x < render_cols; x++) {
                int src_x = (x * 320) / render_cols;
                uint32_t p1 = fb[src_y1 * 320 + src_x];
                uint32_t p2 = fb[src_y2 * 320 + src_x];

                // Extract RGB
                int r1 = p1 & 0xff;
                int g1 = (p1 >> 8) & 0xff;
                int b1 = (p1 >> 16) & 0xff;

                int r2 = p2 & 0xff;
                int g2 = (p2 >> 8) & 0xff;
                int b2 = (p2 >> 16) & 0xff;

                // ANSI 24-bit FG (top half) and BG (bottom half)
                ptr += sprintf(ptr, "\x1b[38;2;%d;%d;%dm\x1b[48;2;%d;%d;%dm▀", r1, g1, b1, r2, g2, b2);
            }
            ptr += sprintf(ptr, "\x1b[0m\r\n");
        }

        // Status line
        ptr += sprintf(ptr, "\x1b[1;37;40m [DOOM in Blood Terminal] WASD: Move | J/L: Turn | Space: Fire | E: Use | Q: Quit \x1b[0m");

        write(STDOUT_FILENO, out_buf, ptr - out_buf);

        if (test_frame_mode) {
            printf("\n[DOOM Test Frame rendered successfully!]\n");
            break;
        }

        // Cap at ~35 FPS (~28 ms per frame)
        usleep(28000);
    }

    free(out_buf);
    free(g);
    return 0;
}
