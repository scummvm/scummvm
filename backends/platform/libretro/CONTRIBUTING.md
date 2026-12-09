# Libretro contribution workflow

1. Open pull requests against [`libretro/scummvm:staging_master`](https://github.com/libretro/scummvm/tree/staging_master) for libretro CI/CD testing.
2. After review and merge, the team submits the commits to [`scummvm/scummvm:master`](https://github.com/scummvm/scummvm/tree/master) by cherry-picking them.
3. [`libretro/scummvm:master`](https://github.com/libretro/scummvm/tree/master) is then synchronized with upstream master.
