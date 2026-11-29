# TODO

## Cancellation / lifetime (needed before `race` can safely drop losers)
- [ ] `FDService`: support deregistering an operation by handle (or fd), so destroying a suspended coroutine doesn't leave a dangling handle in `operations` that `poll()` later posts.
- [ ] `FDService`: `close()` timer fds when an operation completes, is cancelled, or on `shutdown()` (currently leaked).
- [ ] Decide race loser policy: detach (shared state must outlive parent), cancel (token / destroy frame), or cancel-then-join (structured concurrency, safest).

## Frame ownership
- [ ] `Context::spawn` emplaces the raw handle and never destroys it on completion; `post` does. Make spawned frames self-destroy or route them through the same done/destroy logic.
- [ ] `Context` move constructor doesn't move `services` (only `ready_tasks`).

## join / race
- [ ] Deduce `join` result type (`std::tuple<...>` of child results; `void` -> `std::monostate`).
- [ ] Shared state for join: remaining counter, parent continuation, per-child result/exception slots.
- [ ] Last finisher resumes parent via `context.post(parent)`, not inline.
- [ ] Take child tasks by value (not forwarding refs) so they can't dangle across suspension.
- [ ] `Task<void>` has no `value`; result slots need `std::monostate` or an optional specialization.
- [ ] `race`: winner flag + first-result slot; later finishers are no-ops.
