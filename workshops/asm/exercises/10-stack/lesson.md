# 10 · Keep a value across a call

The camera spends two seconds reading out each frame. Run
`./orrery asm run 10`. Three 20-second exposures should take 66 seconds.
Why does the first calculation use a frame count of two?

## A function is also a caller

The System V AMD64 calling convention specifies which registers a
function must preserve. A C++ compiler normally handles this for you.

- `rcx` is caller-saved. The helper can use it for scratch work.
- `rbx` is callee-saved. A function may use it if it restores its
  incoming value before returning.

Here `observe` calls `.Lhelper`, so it has both responsibilities. The
helper can change `ecx`, which also clears the upper half of `rcx`.
If you keep the frame count in `rbx`, the helper must preserve it.
In turn, `observe` owes its own caller the original value of `rbx`.

## Follow the stack pointer

For this call, `rsp` must be a multiple of 16 immediately before
`call`. The instruction pushes an eight-byte return address, so each
function starts with `rsp` eight bytes away from that alignment.
`ret` takes the return address off the stack.

A push also subtracts eight from `rsp` when saving a 64-bit register.
A matching pop loads the saved value and advances `rsp` by eight.

```asm
push r12
mov r12, rsi
call .Lmeasure
add rax, r12
pop r12
```

Here the push both preserves the caller's `r12` and aligns the stack
for the call. The pop comes after the last use of the saved input.

## Your edit

In `x86_64.s`, keep the frame count from `rdi` in `rbx` across the call.
Pass the exposure length from `rsi` to the supplied helper in `rdi`.
Multiply its return value by the frame count and return the total time
in `rax`. Keep the helper and its call intact.

Save and restore the original `rbx`. Replace the starter's stack
adjustments so the stack stays aligned at the call and returns to its
entry position before the final `ret`.

Run `./orrery asm check 10`. In `./orrery asm lint 10`, find the
instruction that will execute when the helper returns.
