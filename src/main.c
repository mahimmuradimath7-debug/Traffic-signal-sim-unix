/*
 * Traffic Signal Simulation Using Unix Processes
 * Unix System Programming - Macro Project, Topic #20
 *
 * Process tree:
 *
 *     controller (parent)  -- timing plan, signal handling
 *        |-- monitor       -- reads pipe, draws display, writes log
 *        |-- light N/S/E/W -- four processes driven by signals
 *        '-- demo          -- optional scripted "traffic" (--demo)
 */
#include "common.h"
#include "controller.h"

#include <limits.h>

static void usage(const char *prog)
{
    fprintf(stderr,
"Usage: %s [options]\n"
"  -g SECS   green phase length            (default 6)\n"
"  -y SECS   yellow phase length           (default 2)\n"
"  -r SECS   all-red clearance interval    (default 1)\n"
"  -e SECS   emergency override length     (default 5)\n"
"  -p SECS   pedestrian crossing length    (default 5)\n"
"  -c N      stop after N full cycles      (default 0 = run until Ctrl-C)\n"
"  -l FILE   log file                      (default traffic_signal.log)\n"
"  -d        demo mode: scripted pedestrians and emergency vehicles\n"
"  -n        plain text output (no ANSI screen redraw)\n"
"  -h        show this help\n"
"\n"
"While running, from another terminal:\n"
"  kill -USR1 <controller pid>   emergency vehicle\n"
"  kill -USR2 <controller pid>   pedestrian request\n"
"  kill -INT  <controller pid>   graceful shutdown (same as Ctrl-C)\n",
            prog);
}

static int parse_int(const char *s, int min, int max, const char *what)
{
    char *end;
    long v;

    errno = 0;
    v = strtol(s, &end, 10);
    if (errno != 0 || end == s || *end != '\0' || v < min || v > max) {
        fprintf(stderr, "Invalid value '%s' for %s (allowed %d..%d)\n",
                s, what, min, max);
        exit(EXIT_FAILURE);
    }
    return (int)v;
}

int main(int argc, char *argv[])
{
    config_t cfg = {
        .green_secs = 6, .yellow_secs = 2, .allred_secs = 1,
        .emergency_secs = 5, .ped_secs = 5, .cycles = 0,
        .demo = 0, .plain = 0, .logfile = "traffic_signal.log"
    };
    int opt;

    while ((opt = getopt(argc, argv, "g:y:r:e:p:c:l:dnh")) != -1) {
        switch (opt) {
        case 'g': cfg.green_secs     = parse_int(optarg, 1, 3600, "-g"); break;
        case 'y': cfg.yellow_secs    = parse_int(optarg, 1, 3600, "-y"); break;
        case 'r': cfg.allred_secs    = parse_int(optarg, 1, 3600, "-r"); break;
        case 'e': cfg.emergency_secs = parse_int(optarg, 1, 3600, "-e"); break;
        case 'p': cfg.ped_secs       = parse_int(optarg, 1, 3600, "-p"); break;
        case 'c': cfg.cycles         = parse_int(optarg, 0, INT_MAX, "-c"); break;
        case 'l': cfg.logfile        = optarg; break;
        case 'd': cfg.demo           = 1; break;
        case 'n': cfg.plain          = 1; break;
        case 'h': usage(argv[0]); return EXIT_SUCCESS;
        default:  usage(argv[0]); return EXIT_FAILURE;
        }
    }
    if (optind < argc) {
        fprintf(stderr, "Unexpected argument: %s\n", argv[optind]);
        usage(argv[0]);
        return EXIT_FAILURE;
    }

    return controller_run(&cfg);
}
