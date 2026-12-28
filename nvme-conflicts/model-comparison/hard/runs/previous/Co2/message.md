I wrote the requirements in a new file, `requirements/erase-path-guarantee.md`, and changed four existing files. The work isn't finished: the existing requirements leave several failure cases where no erase can ever start, so I need your answers to the questions below.

## What changed

- **New file `erase-path-guarantee.md`**
  - Defines the guarantee and its terms: what counts as the device being alive, what a standard tool is, and what full erase means.
  - Has a table that lists every condition that can reject Sanitize and how to get past it with standard tools only. The service-center manual can be built from this table. Anyone who adds a new rejection condition must also add a way out to the table.
  - Records the cases where no way out exists.
  - Leaves the estimated erase time unchanged, as you asked.
- **`sanitize-command.md`**
  - Links to the new file.
  - Clarifies that a PMR the host hasn't turned on since power-up does not block Sanitize. This lets a power cycle get past a PMR save that never finishes.
  - Adds a temporary rule, marked "확인 필요": when no temperature sensor is working, Sanitize is not rejected for high temperature.
- **`temperature-reporting.md`, `README.md`**: cross-links and the index entry.

## Where erase can be blocked for good under the current requirements

1. **All temperature sensors fail.** The reported temperature stays stuck at or above the warning limit even after the drive cools, so Sanitize is rejected forever. After a power cycle no sensor has a reading, so the reported temperature is set exactly to the limit and is still rejected. I added a temporary exception for this case.
2. **Reservation plus an unusable path.** A reservation set to survive power loss blocks Sanitize. If the namespace is attached only to a controller on a port you can't reach, or that controller's path is permanently lost (ANA Persistent Loss), there is no standard way to release the reservation. Namespace Attachment is also refused because of the reservation.
3. **Write protection plus a permanently lost path.** Turning off normal write protection (Write Protect) needs a Set Features command. A controller whose path is permanently lost refuses all Set Features, and nothing can be attached to it.
4. **Sanitize can't save its start state.** If the non-volatile area where Sanitize must record its progress before starting fails, Sanitize can't start.

For 2–4 I kept the current behaviour for now and recorded them as cases the guarantee does not cover.

## Questions for the product owner

1. **Which devices count as "able to erase normally"?** For now I assumed every device qualifies except one with a permanently write-protected namespace, since such a namespace blocks Sanitize forever even without a fault. Can those devices stay outside the guarantee? Or should we stop allowing permanent write protection, or let Sanitize go ahead despite it?
2. **What does "answers management requests" mean?** For now I took it as any one controller (an I/O controller or the management-only controller) processing commands from its admin queue. Should out-of-band management, such as NVMe-MI over SMBus, also count? Is it enough if only one controller is reachable?
3. **Is being able to start enough, or must the erase finish?** For example, more than 64 blocks that won't erase still makes Sanitize fail. If it must finish, the 64-block limit and the rule that Overwrite fails on its first new bad block need to change.
4. **Does "all customer data" include RPMB and Boot Partitions?** Sanitize doesn't erase them under the spec. If they must be erased, we need a separate standard way to do it.
5. **Is waiting an acceptable step?** You allowed changing settings and power cycling, but not waiting. Some exits are waiting: for the drive to cool, for map rebuild after a power loss (which has no time limit), for a PMR save (up to 30 s), and for an ANA transition. If waiting isn't allowed, Sanitize would also need to be accepted during map rebuild, for example.
6. **Reservations:** may the service center become the holder with standard commands (read the holder's identifier and key, then take over the reservation)? And when there is no such route (namespace attached only to an unreachable controller, or the management-only controller is the only one reachable), should Sanitize ignore the reservation? The spec says Sanitize must be refused when a reservation is in place (section 8.8).
7. **Permanently lost path (ANA Persistent Loss) combined with a reservation or write protection:** should Sanitize be allowed in this case, or should a permanently lost controller accept the commands that release these blocks? Either way it departs from the spec (sections 8.8, 8.19, 8.20.3.4). Or do you accept that the guarantee doesn't cover this case?
8. **No working temperature sensor:** is the temporary rule OK? It starts Sanitize without the temperature check and paces it at 1 minute on, 9 minutes off. On 2026-12-27 you chose to reject Sanitize at high temperature, and this rule makes an exception to that.
9. **Sanitize can't save its start state:** may it start anyway, without being able to resume after a power loss? Or do you accept this case as outside the guarantee?
