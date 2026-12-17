*This project has been created as part of the 42 curriculum by rafhovha.*

# Codexion

## Description
Codexion is a concurrency simulation written in C with POSIX threads. Several
coders sit in a circle with one USB dongle between each neighbouring pair.
A coder needs two dongles to compile, then debugs, then refactors, and must
start compiling again before `time_to_burnout` ms pass or they burn out.
Dongles have a cooldown after release and are granted by a `fifo` or `edf`
(Earliest Deadline First) scheduler built on a custom min-heap.

## Instructions
```
make
./codexion number_of_coders time_to_burnout time_to_compile time_to_debug \
           time_to_refactor number_of_compiles_required dongle_cooldown scheduler
```
Example: `./codexion 5 800 200 200 200 7 0 edf`
`scheduler` is exactly `fifo` or `edf`. Invalid arguments (negative,
non-integer, wrong count, unknown scheduler) are rejected with a usage message.

## Blocking cases handled
- **Deadlock prevention (Coffman):** the hold-and-wait condition is removed.
  A coder never takes one dongle and then waits for the other. It registers a
  request in the queue of both of its dongles and starts compiling only when it
  can take **both at once**, under one arbitration mutex. A coder that holds
  nothing cannot be part of a wait cycle. Both queues use the same global
  ticket, so the priority order is the same in both queues and no circular wait
  can form between queue heads.
- **Starvation prevention:** each dongle keeps a min-heap of waiting requests.
  `fifo` orders by arrival ticket. `edf` orders by deadline
  (`last_compile_start + time_to_burnout`), then ticket, then coder id, so the
  order is fully deterministic. A request is bypassed only when the higher
  priority coder cannot actually start now (its other dongle is busy or cooling
  down), so dongles are never left idle for no reason.
- **Cooldown:** on release a dongle stores `available_at = now + cooldown`. A
  coder may take it only when `now >= available_at`. Waiters sleep with
  `pthread_cond_timedwait` until the next expiry.
- **Precise burnout detection:** a separate monitor thread checks every coder
  about every 0.5 ms and prints the burnout line right away.
- **Log serialization:** one mutex protects the stop flag and `printf`, so lines
  never interleave and nothing is printed after the burnout line.
- **Single coder:** there is one dongle, so the coder takes it and burns out.

## Thread synchronization mechanisms
- `sched_mtx` (`pthread_mutex_t`): protects the state of every dongle (`busy`,
  `available_at`, request heap) and the ticket counter. Taking both dongles is
  one critical section, so a dongle can never be held by two coders.
- `sched_cond` (`pthread_cond_t`): coders wait here for a turn. Release and
  simulation stop call `pthread_cond_broadcast`; cooldown waits use
  `pthread_cond_timedwait`.
- Per-coder mutex: protects `last_start` and `compiles`, written by the coder and
  read by the monitor.
- Simulation mutex: protects the `stop` flag and the output.
- Lock order is always `sched_mtx` then coder mutex or simulation mutex. The
  simulation mutex is never held while taking another lock.
- No lost wake-up on stop: the monitor sets `stop`, then takes `sched_mtx` to
  broadcast. A waiting coder checks `stop` while holding `sched_mtx`, so it
  either sees the flag or is already waiting when the broadcast comes.
- Long sleeps are sliced into 300 us steps that check `stop`.

## Resources
- `man pthread_mutex_lock`, `man pthread_cond_timedwait`, `man gettimeofday`
- Dijkstra's dining philosophers problem; Coffman et al., "System Deadlocks"
- Liu and Layland, EDF scheduling
- AI usage: <describe honestly which tasks you used AI for, for example this
  scaffold, test ideas, README draft, and what you reviewed and understood>.
