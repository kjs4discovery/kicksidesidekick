# Decisions, Milestone M13 (COMPING LAB), 2026-11-30

Judgment calls the plan (docs/plan-M13.md) did not spell out. Numbered in order made. The user is away for this build; every call is made
and recorded here, none is asked.

**M13-01 (Part 0) The push.** The plan and the HANDOFF note are committed (4ccad3d). The tag `pre-m13` is on d6a9dec (the M12 commit, 0.12.0-m12).
`git push origin main --tags` failed ("could not read Username": no GitHub credentials), as in M11 and M12. Local only; the user pushes:
`git push origin main && git push origin pre-m13`.

**M13-02 (Part 0) Baseline.** Nothing in firmware/ differs from d6a9dec, so the baseline is M12's recorded release build: image 569,252 B =
**16,476 B app space free**, RAM .data+.bss 91,072 B = 7,232 B free, CPU 20-24 %. The budget for this milestone: app free >= 10,240 B (so at most
6,236 B added; the plan's target for COMPING LAB is 6 KB), RAM free >= 4 KB, CPU <= 60 %.
