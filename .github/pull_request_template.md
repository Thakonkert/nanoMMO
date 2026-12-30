<!-- Thanks for the pull request! A few lines about the change help me read it. -->

What this changes, and why.

How you tried it, in the game or with a test.

<!-- Does the change alter something a player sees? Then drag a screenshot from the running game in here, with one of
before as well if it changes what was there. A short video is better for movement. -->

- [ ] The tests pass, as `docker build --target test .` or `ctest --preset release` runs them.
- [ ] The style checks pass, as `docker build --target lint .` runs them.
- [ ] A change in behaviour comes with a test, where a test can show it.
- [ ] The docs in `docs/` say what changed, where they described it.
- [ ] A change that players can see has a screenshot from the game above, or the change isn't visible in the game.
- [ ] New words the players see are in the translations, through `scripts/po.py extract` and
      `scripts/po.py update`.
