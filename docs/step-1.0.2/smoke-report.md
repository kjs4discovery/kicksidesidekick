# 1.0.2 smoke test (tools/m102_test.py)

Package: /home/kjs/dev/fm1-accompaniment/build/1.0.2/fm1acc-1.0.2.fwsc

## m102

- PASS: 45 runs: no halt, no watchdog reset
- PASS: BASS: PLAY on the welcome screen only opens it (phase 3, rms 0); the next PLAY starts it (rms 492)
- PASS: CALL: PLAY on the welcome screen only opens it (phase 3, rms 0); the next PLAY starts it (rms 498)
- PASS: SAD: PLAY on the welcome screen only opens it (phase 3, rms 0); the next PLAY starts it (rms 620)
- PASS: CIRCLE: PLAY on the welcome screen only opens it (phase 3, rms 0); the next PLAY starts it (rms 1468)
- PASS: GAME: PLAY on the welcome screen only opens it (phase 3, rms 0); the next PLAY starts it (rms 1422)
- PASS: COMP: PLAY on the welcome screen only opens it (phase 3, rms 0); the next PLAY starts it (rms 761)
- PASS: the game: K1 before the first PLAY changes the level, silently ({'minor': 0, 'level': 2, 'state': 0, 'right': 0, 'wrong': 0, 'id': 65535, 'root': 15, 'of': 7, 'inv': 3, 'pat': 7, 'notes': 255})
- PASS: CALL & RESPONSE, the whole form: the ending celebrated (flags 3)
- PASS: rec-learn: REC opens the no-job pop-up (1)
- PASS: rec-zoom: REC opens the no-job pop-up (1)
- PASS: rec-bt: REC opens the no-job pop-up (1)
- PASS: after REC, SELECT is still the tempo (135 -> 231)
- PASS: REC changes no tempo in BACKTRACK (100)

**ALL PASS**
