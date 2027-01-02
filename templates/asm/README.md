# {{title}}

Trace a parcel through an x86-64 sorting machine. Calculate the time
it spends inside, then predict which lane it will take.

Install Python 3.10+, `uv` and LLVM with `llvm-mc` and the x86, AArch64
and RISC-V targets. Run these commands from the repository root in a
terminal that permits JIT execution.

```sh
uv sync --locked --project runners/asm
./orrery {{workshop}} doctor
./orrery {{workshop}}
```

Read about [registers](docs/registers.md) and
[following a trace](docs/traces.md).
