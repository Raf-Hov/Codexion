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
- **Deadlock prevention (Coffman):** the circular-wait condition is broken with
  resource ordering. Every coder takes the lower-indexed dongle first, then the
  higher-indexed one, so no cycle of waiting coders can form. A lone coder
  (one dongle) never waits on a second dongle and simply burns out.
- **Starvation prevention:** each dongle keeps a priority queue of requests.
  With `edf` the coder with the earliest deadline
  (`last_compile_start + time_to_burnout`) is served first; ties are broken by
  arrival sequence and then coder id, which makes the policy deterministic.
  With `fifo` the order is the arrival sequence.
- **Cooldown:** on release a dongle stores `available_at = now + cooldown`. The
  winner of the queue sleeps on `pthread_cond_timedwait` until that time.
- **Precise burnout detection:** a separate monitor thread checks every coder
  about every 0.5 ms and prints the burnout message right away (well under 10 ms).
- **Log serialization:** one mutex protects the stop flag and `printf`, so
  lines never interleave and nothing is printed after the burnout line.

## Thread synchronization mechanisms
- `pthread_mutex_t` per dongle: protects `busy`, `available_at` and the request
  heap. A dongle can never be held by two coders.
- `pthread_cond_t` per dongle: coders wait for their turn. Release and
  simulation stop both call `pthread_cond_broadcast`.
- `pthread_mutex_t` per coder: protects `last_start` and `compiles`, which are
  written by the coder and read by the monitor.
- `pthread_mutex_t` in the simulation: protects the `stop` flag and the output.
  Lock order is always dongle mutex, then simulation mutex; the simulation mutex
  is never held while taking another lock, so no lock-order inversion exists.
- No lost wake-up on stop: the monitor sets `stop` and then locks each dongle
  mutex to broadcast. A waiting coder checks `stop` while holding the dongle
  mutex, so it either sees the flag or is already waiting when the broadcast comes.
- Long sleeps are sliced into 300 us steps that check `stop`, so threads exit quickly.

## Resources
- `man pthread_mutex_lock`, `man pthread_cond_timedwait`, `man gettimeofday`
- Dijkstra's dining philosophers problem; Coffman et al., "System Deadlocks"
- Liu and Layland, EDF scheduling
- AI usage: <describe honestly which tasks you used AI for, for example this
  scaffold, test ideas, README draft, and what you reviewed and understood>.
