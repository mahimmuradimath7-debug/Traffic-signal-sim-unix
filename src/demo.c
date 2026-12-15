#include "demo.h"
#include "common.h"

#include <signal.h>

void demo_run(void)
{
    static const struct { unsigned delay; int sig; } script[] = {
        {  7, SIGUSR2 },   /* pedestrian presses the button      */
        {  9, SIGUSR1 },   /* ambulance approaches               */
        { 12, SIGUSR2 },   /* another pedestrian                 */
        { 15, SIGUSR1 },   /* fire engine                        */
    };
    struct sigaction sa;
    pid_t parent = getppid();
    size_t i;

    memset(&sa, 0, sizeof sa);
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("demo: sigaction");
        _exit(1);
    }

    for (;;) {
        for (i = 0; i < sizeof script / sizeof script[0]; i++) {
            unsigned left = script[i].delay;

            while (left > 0)
                left = sleep(left);     /* resumes if interrupted */

            if (getppid() != parent || kill(parent, script[i].sig) == -1)
                _exit(0);               /* controller is gone */
        }
    }
}
