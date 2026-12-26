# Contributing

Thanks for helping. The [general guide](https://github.com/NL-Retro-Decomps/.github/blob/main/CONTRIBUTING.md) has the rules for all our
repositories: no game or compiler files, no pasted machine code, and only claim what you have checked. This page has what is particular to
RedCat's Razende Rekenrace.

Every function already matches the original. So the work here is the port, and making the source easier to understand.
[docs/PLAN.md](docs/PLAN.md) lists what is left.

## Play and report

Play the game [in the browser](https://redcat-rrr.beroports.nl/) or on Linux with `port/play.sh`, using your own copy. Open an issue when
something is wrong, or different from the original. Phones, joysticks, Windows and macOS have had the least testing.

## Work on the port

You need CMake, a C compiler and SDL2, not the 1996 compiler. `tools/setup.sh --port` checks that. [port/README.md](port/README.md)
explains how the port stands in for DOS.

The port compiles the same `src/` as the original programs. If it needs different code there, put it in an `#ifdef PORT` and leave the
original's branch as it is.

## Work on the source

A better name, a comment that explains a function, or more natural C are all welcome, as long as the programs still build to the same
bytes. That check needs the game and the Watcom compiler ([README, Setup](README.md#setup)):

```sh
tools/check.sh
```

Can't run it? Open the pull request anyway and say so; a maintainer runs it. Names of variables without a starting value can move data,
because Watcom orders them by name, so a rename needs this check too.

[docs/MATCHING.md](docs/MATCHING.md) explains how matching works here.

## Research

`docs/research/` and `docs/reference/` hold what we know about the original. Give each finding a label (CONFIRMED, STRONGLY SUPPORTED,
LIKELY or SPECULATIVE) and the address or experiment it rests on.

## Pull requests

Fork the repository, make a branch from `main` and open a pull request. CI builds the port for Linux and the web and runs
`tools/lint.sh`. By opening it you agree to publish your contribution under the [MIT license](LICENSE).

AI assistants are welcome: [AGENTS.md](AGENTS.md) has their instructions. You stay responsible for the result, so check it yourself and
say in the description that one helped.
