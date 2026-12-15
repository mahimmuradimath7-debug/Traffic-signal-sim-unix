# Live Demo Script (about 5 minutes)

1. `make` – show that it builds with no warnings.
2. `./traffic_signal -g 4 -y 2 -r 1` – explain the screen: 4 light processes, PIDs, phase, countdown.
3. In a **second terminal**: `ps --forest -o pid,ppid,stat,cmd -C traffic_signal`
   – show the process tree (1 controller, 1 monitor, 4 lights).
4. Same terminal: `kill -USR2 <controller pid>` – pedestrian request; show the WALK phase.
5. `kill -USR1 <controller pid>` – emergency vehicle; everything goes RED, then the cycle resumes.
6. Press **Ctrl-C** – show the shutdown messages ("exited, status 0") and the summary.
7. `ps` again – no zombie or leftover processes.
8. `cat traffic_signal.log` – show the time-stamped log.
9. `./traffic_signal -d` – automatic demo mode (scripted pedestrians and emergencies).
10. `make test` – (or show the saved result) 23 automated checks pass.
