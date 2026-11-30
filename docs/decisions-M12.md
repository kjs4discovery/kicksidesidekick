# Decisions, Milestone M12 (THEORY PLAYGROUND), 2026-11-30

Judgment calls the plan (docs/plan-M12.md) did not spell out. Numbered in order made. The user is away for this build; every call is made
and recorded here, none is asked.

**M12-01 (Part 0) The push.** `git push origin main` and `git push origin pre-m12` fail here ("could not read Username": no GitHub
credentials), as in M11. The tag `pre-m12` is local (on b07d70f, the M11 commit); the user pushes: `git push origin main && git push origin pre-m12`.

**M12-02 (Part 0/1) Baseline and space freed.** Dev build before any change (the M11 tree): image 568,900 B, app space free 16,828 B
(capacity 585,728 B), RAM .data+.bss 90,496 B (7,808 B free). After Part 1 (M11's THEORY removed, a stub in its place, plus the player's new
mood / gap / note-log code): image 561,556 B (**7,344 B freed**, app space free 24,172 B), RAM 90,976 B (7,328 B free: the player's 128-entry
note-on log costs 528 B). That leaves **7,788 B of code** for THEORY PLAYGROUND if the MUST of 16,384 B free is to hold.
