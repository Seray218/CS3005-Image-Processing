#include "session.h"
#include "geometry.h"
#include "intensity.h"
#include "edges.h"
#include "filters.h"
#include "lbp.h"
#include "metrics.h"
#include "noise.h"
#include <errno.h>
#include <inttypes.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#define LINE 1024

static void help(void)
{
    puts("File: load PATH | save PATH | history PATH | undo | reset | exit");
    puts("Geometry: enlarge N | reduce N | rotate 90/180/270 | flipx | flipy | crop X Y W H");
    puts("Tone: negative | brightness DELTA | stretch | threshold T | equalize | hist PATH");
    puts("Analysis: stats | metrics | compare [PATH] | lbp");
    puts("Process: mean K | median K | gaussian K SIGMA | noise DENSITY SEED");
    puts("Edges: sobel [T] | prewitt [T] | canny K SIGMA LOW HIGH | help");
}

/* Consume exactly one line. Reject truncated and embedded-NUL commands. */
static int read_line(char *line)
{
    size_t n = 0;
    bool valid = true, cr = false;
    int c;
    while ((c = getchar()) != EOF && c != '\n') {
        /* Only allow CR as part of a final CRLF, never splice tokens. */
        if (cr)
            valid = false;
        if (c == '\r') {
            cr = true;
            continue;
        }
        if (n >= LINE - 1 || !c)
            valid = false;
        else
            line[n++] = (char)c;
    }
    line[n] = '\0';
    if (c == EOF && (!n || ferror(stdin)))
        return -1;
    return valid && n && (!cr || c == '\n') ? 1 : 0;
}

static bool number(const char *s, uintmax_t max, uintmax_t *v)
{
    if (!s || *s < '0' || *s > '9')
        return false;
    char *end;
    errno = 0;
    *v = strtoumax(s, &end, 10);
    return !errno && !*end && *v <= max;
}

static bool integer(const char *s, int *v)
{
    if (!s || !*s)
        return false;
    char *end;
    errno = 0;
    long x = strtol(s, &end, 10);
    if (errno || *end || x < INT_MIN || x > INT_MAX)
        return false;
    *v = (int)x;
    return true;
}

static bool real(const char *s, double *v)
{
    if (!s || !*s)
        return false;
    char *end;
    errno = 0;
    *v = strtod(s, &end);
    return !errno && !*end && isfinite(*v);
}

static Image *process(const Image *a, const char *op, char *args)
{
    char *p[5] = {0};
    int n = 0;
    for (char *t = strtok(args, " \t"); t; t = strtok(NULL, " \t")) {
        if (n == 4)
            return NULL;
        p[n++] = t;
    }
    int k = 0;
    double d, low, high;
    uintmax_t u[4];
    if (!n) {
        if (!strcmp(op, "negative")) return inten_negative(a);
        if (!strcmp(op, "stretch")) return inten_contrast_stretch(a);
        if (!strcmp(op, "equalize")) return inten_equalize_histogram(a);
        if (!strcmp(op, "flipx")) return geom_flip_horizontal(a);
        if (!strcmp(op, "flipy")) return geom_flip_vertical(a);
        if (!strcmp(op, "lbp")) return lbp_image(a);
    }
    if (n == 4 && !strcmp(op, "crop")) {
        for (int i = 0; i < 4; ++i)
            if (!number(p[i], SIZE_MAX, &u[i]))
                return NULL;
        return geom_crop(a, u[0], u[1], u[2], u[3]);
    }
    if (n == 1 && number(p[0], SIZE_MAX, u)) {
        if (!strcmp(op, "enlarge")) return geom_enlarge(a, *u);
        if (!strcmp(op, "reduce")) return geom_reduce(a, *u);
    }
    if (n == 2 && !strcmp(op, "noise") && real(p[0], &d) &&
        number(p[1], UINT64_MAX, u))
        return noise_salt_pepper(a, d, *u);
    if (n && !integer(p[0], &k))
        return NULL;
    if (n == 1) {
        if (!strcmp(op, "rotate")) return geom_rotate_cw(a, k);
        if (!strcmp(op, "brightness")) return inten_brightness(a, k);
        if (!strcmp(op, "threshold")) return inten_threshold(a, k);
        if (!strcmp(op, "mean")) return filter_mean(a, k);
        if (!strcmp(op, "median")) return filter_median(a, k);
    }
    if (!n || (n == 1 && k > 0)) {
        if (!strcmp(op, "sobel")) return edge_sobel(a, k);
        if (!strcmp(op, "prewitt")) return edge_prewitt(a, k);
    }
    if (n == 2 && !strcmp(op, "gaussian") && real(p[1], &d))
        return filter_gaussian(a, k, d);
    if (n == 4 && !strcmp(op, "canny") && real(p[1], &d) &&
        real(p[2], &low) && real(p[3], &high))
        return edge_canny(a, k, d, low, high);
    return NULL;
}

static bool report_file(PgmStatus status)
{
    if (status != PGM_OK)
        puts(pgm_status_message(status));
    return status == PGM_OK;
}

static bool allow_replace(Session *s)
{
    if (!session_dirty(s))
        return true;
    puts("Unsaved changes. Type save PATH, discard or cancel.");
    char line[LINE];
    if (read_line(line) != 1)
        return false;
    if (!strcmp(line, "discard"))
        return true;
    return !strncmp(line, "save ", 5) && line[5] &&
           report_file(session_save(s, line + 5));
}

static bool execute(Session *s, const char *command)
{
    char line[LINE];
    strcpy(line, command);
    char *args = line + strcspn(line, " \t");
    if (*args)
        *args++ = '\0';
    args += strspn(args, " \t");
    if (!strcmp(line, "load") && *args)
        return allow_replace(s) && report_file(session_load(s, args));
    if (!strcmp(line, "history") && *args)
        return session_export_history(s, args);
    Image *a = s->current;
    if (!a)
        return false;
    if (!strcmp(line, "save") && *args)
        return report_file(session_save(s, args));
    if (!strcmp(line, "hist") && *args)
        return inten_save_histogram_csv(a, args);
    if (!strcmp(command, "undo"))
        return session_undo(s);
    if (!strcmp(command, "reset"))
        return allow_replace(s) && session_reset(s);
    if (!strcmp(command, "stats")) {
        ImageStats st;
        if (!inten_compute_stats(a, &st))
            return false;
        printf("%zux%zu max_gray=%d min=%d max=%d mean=%.6f stddev=%.6f\n",
               a->width, a->height, a->max_gray, st.min_val, st.max_val,
               st.mean, st.stddev);
        return true;
    }
    if (!strcmp(command, "metrics")) {
        double mse, db;
        if (!metrics_mse(a, s->original, &mse) || !metrics_psnr(a, s->original, &db)) {
            puts("Metrics require original dimensions and max_gray.");
            return false;
        }
        printf("MSE=%.9g PSNR=%.9g dB\n", mse, db);
        return true;
    }
    if (!strcmp(line, "compare")) {
        Image *b = NULL;
        if (*args && !report_file(pgm_load(args, &b)))
            return false;
        double distance;
        bool ok = lbp_compare(a, b ? b : s->original, &distance);
        if (ok)
            printf("LBP L1=%.9g (smaller means closer descriptors)\n", distance);
        image_free(&b);
        return ok;
    }
    return session_apply_edit(s, process(a, line, args), command);
}

void session_run_menu(Session *s)
{
    char line[LINE];
    help();
    for (;;) {
        printf("%s> ", session_dirty(s) ? "modified" : "image");
        fflush(stdout);
        int status = read_line(line);
        if (status < 0) {
            if (session_dirty(s))
                fputs("Input ended with unsaved changes.\n", stderr);
            return;
        }
        if (!status) {
            puts("Invalid or overlong line.");
            continue;
        }
        if (!strcmp(line, "exit")) {
            if (allow_replace(s))
                return;
        } else if (!strcmp(line, "help")) {
            help();
        } else {
            puts(execute(s, line) ? "OK" : "Rejected or cancelled. Check image, parameters and path.");
        }
    }
}
