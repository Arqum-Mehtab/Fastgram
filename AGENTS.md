# FASTagram development

- Build with C++17, the standard library and raylib. Use custom controls.
- Follow the layer order app → ui → services → models → core. Keep model headers independent of raylib.
- Put each class in a named header/source pair. Use owning smart pointers for screen and polymorphic record ownership.
- Route mutations and visibility checks through services. Identify stored relationships by ID.
- Keep disk reads bounded, write through temporary files and preserve recoverable data.
- Use isolated data directories for tests. Build and run Debug and Release x64. Verify GUI workflows separately.
- Update REQUIREMENTS.md and PROGRESS.md from observed results. Keep AI assistance visible in the documentation.
