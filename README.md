# BytePlatform

Windows, events and input for the ByteEngine family in C++23 (namespace `bytee::platform`): keyboard, mouse, text and
gamepads as plain data, independent of any renderer or game. The implementation is chosen at build time: a program
links `bytee::platform_glfw` (GLFW) or `bytee::platform_fake` (scripted, for tests). The API depends only on
[ByteMath](https://github.com/guardeat/ByteMath).

**Status:** design (Step 0). There is no code yet.

- Rules: [`CLAUDE.md`](CLAUDE.md)
- Design: [`docs/architecture.md`](docs/architecture.md)
- Plan: [`docs/roadmap.md`](docs/roadmap.md)

## License
MIT — see [LICENSE](LICENSE).
