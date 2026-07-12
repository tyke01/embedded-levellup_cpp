# Memory, Part 2 — The stack

Picks up from Part 1. You still type every line.

**One idea in this document:**

> Local variables live in a scratch area called the **stack**. It is handed out when
> a function is called and **taken straight back** when the function returns — and
> then handed to somebody else. Your bytes are not yours for long.

Everything below is a consequence of that one sentence.

---

## Step 1 — Three locals

Fresh `setup()`. Keep the `Serial.begin` + `delay`, drop the rest.

```cpp
#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    delay(2000);

    int a = 1;
    int b = 2;
    int c = 3;

    Serial.printf("&a: %p\n", (void*)&a);
    Serial.printf("&b: %p\n", (void*)&b);
    Serial.printf("&c: %p\n", (void*)&c);
}

void loop() {}
```

```
&a: 0x3ffb2214
&b: 0x3ffb2210
&c: 0x3ffb220c
```

Three ints, declared in order, and each address is **4 lower** than the one before.
(Your compiler may order them differently — that's allowed. But they'll be packed
tight, 4 bytes apart.)

They're not scattered. They're stacked, right against each other. Hence the name.

---

## Step 2 — What happens when you call a function

Add a function *above* `setup()`:

```cpp
void level1() {
    int marker = 11;
    Serial.printf("  level1 marker: %p\n", (void*)&marker);
}
```

And call it at the end of `setup()`:

```cpp
    Serial.printf("about to call level1\n");
    level1();
```

```
&a: 0x3ffb2214
&b: 0x3ffb2210
&c: 0x3ffb220c
about to call level1
  level1 marker: 0x3ffb21e0     <- lower still
```

`level1`'s local landed **below** `setup`'s locals. Not next to them, not on top —
below, in fresh territory.

**The mechanism:** the chip keeps one register called the **stack pointer**. It's just
a number: "the boundary of what's currently in use." Call a function, and the stack
pointer moves *down* to carve out room for that function's locals. That chunk is
called a **stack frame**.

---

## Step 3 — Deeper ⭐

Add two more, each calling the next:

```cpp
void level3() {
    int marker = 33;
    Serial.printf("      level3 marker: %p\n", (void*)&marker);
}

void level2() {
    int marker = 22;
    Serial.printf("    level2 marker: %p\n", (void*)&marker);
    level3();
}
```

and make `level1` call `level2()`.

**Predict:** will level3's address be higher or lower than level1's?

```
  level1 marker: 0x3ffb21e0
    level2 marker: 0x3ffb21c0
      level3 marker: 0x3ffb21a0
```

Each nested call carves out another frame, further down. The stack **grows downward**
on this chip. Nest 100 functions deep, and you are 100 frames — thousands of bytes —
below where you started.

That should immediately raise a question: *what's down there? What happens when I run
out?* Hold that thought until Step 7.

---

## Step 4 — The frames are given BACK ⭐⭐

This is the step that changes how you read code. Call `level1()` **twice** in a row:

```cpp
    level1();
    level1();
```

**Predict:** two calls, two different `marker` variables. Two different addresses?

```
  level1 marker: 0x3ffb21e0
  level1 marker: 0x3ffb21e0     <- THE SAME ADDRESS
```

The same bytes. Both times.

When `level1` returned the first time, the stack pointer moved back **up**. That memory
wasn't cleaned, or zeroed, or marked dead. It was simply declared *available again*.
The second call carved a frame in exactly the same place and reused the exact same bytes.

**This is why the stack is fast.** Allocating a local costs nothing — no bookkeeping,
no search for free space, no allocator. It's one register moving down. Freeing costs
nothing — that same register moves back up. That's it. That's the whole system.

And it's also why the stack is dangerous, which is Step 6.

---

## Step 5 — Scope: bytes die at the closing brace

Add this inside `setup()`:

```cpp
    {
        int inner = 5;
        Serial.printf("inner:  %p\n", (void*)&inner);
    }   // <-- 'inner' is destroyed HERE. Exactly here. At this brace.

    {
        int other = 6;
        Serial.printf("other:  %p\n", (void*)&other);
    }
```

```
inner:  0x3ffb2208
other:  0x3ffb2208     <- same slot, reused
```

`inner` and `other` never coexisted, so the compiler gave them the same bytes.

Two words that get confused constantly, and are **not the same thing**:

| | |
|---|---|
| **scope** | where the *name* is visible to you. A compile-time thing. |
| **lifetime** | when the *bytes* are valid. A run-time thing. |

`inner`'s scope ends at the brace. `inner`'s lifetime also ends at the brace. For
ordinary locals these line up, which is exactly why it's easy to assume they always do.

They don't. Next step.

---

## Step 6 — The bug ⭐⭐⭐

This is the one. Add this function above `setup()`:

```cpp
int* makeGhost() {
    int localValue = 12345;
    return &localValue;        // return the ADDRESS of a local
}
```

Your compiler will warn you here. **Read the warning.** Then keep going anyway — we're
doing this on purpose, once, so you never do it by accident.

And a second, totally unrelated function:

```cpp
void somethingElse() {
    int junk[8];
    for (int i = 0; i < 8; i++) junk[i] = 777;
    Serial.printf("(somethingElse ran)\n");
}
```

Now, in `setup()`:

```cpp
    int* ghost = makeGhost();

    Serial.printf("ghost points to: %p\n", (void*)ghost);
    Serial.printf("read it now:     %d\n", *ghost);

    somethingElse();

    Serial.printf("read it again:   %d\n", *ghost);
```

**Predict before you flash.** Does it crash? Does it print 12345? Something else?

```
ghost points to: 0x3ffb21e0
read it now:     12345          <- ...it worked?!
(somethingElse ran)
read it again:   777            <- garbage
```

Go through what happened, slowly:

1. `makeGhost()` got a frame. `localValue` was put at `0x3ffb21e0`.
2. `makeGhost()` **returned**. The stack pointer moved up. `0x3ffb21e0` is now marked
   available — **but nobody erased it.** The number 12345 is still sitting in those bytes.
3. We read it immediately. It says 12345. *It looks like it worked.*
4. Then we called `somethingElse()`. It got a frame — **in the same place**, exactly as
   Step 4 taught us. Its `junk` array wrote 777 over those bytes.
5. Now `*ghost` reads 777. Or whatever. Depends entirely on what ran in between.

**The pointer was never wrong.** `0x3ffb21e0` was a perfectly valid address the whole
time. The pointer held the address of something that had **stopped existing**.

Nothing told you. No crash, no exception, no null check that would have caught it. The
first read even *worked*, which is the cruellest part — this is the kind of bug that
passes your testing and fails in the field.

**This is the difference between Go and C++.** In Go, escape analysis notices you
returned `&localValue`, quietly moves it to the heap, and the GC keeps it alive. Your
code is correct. In C++, nobody is watching. The stack frame is gone, and the language
assumes you knew that.

> **The rule:** never return the address of a local. Never store a pointer to a local
> anywhere that outlives the function. Once you've internalised *why* — the frame gets
> reused — you won't need the rule.

---

## Step 7 — Running out ⭐

Back to the question from Step 3: what happens when frames keep going down?

Add:

```cpp
void eatStack(int depth) {
    char buffer[256];          // 256 bytes gone, every single call
    buffer[0] = (char)depth;

    if (depth % 4 == 0) {
        Serial.printf("depth %3d | free stack: %u\n",
                      depth, uxTaskGetStackHighWaterMark(NULL));
        Serial.flush();
    }

    eatStack(depth + 1);       // no exit condition. That's the point.
}
```

Add `monitor_filters = esp32_exception_decoder` to `platformio.ini` first — it turns
the crash dump from hex into readable function names.

`uxTaskGetStackHighWaterMark(NULL)` = *the fewest free bytes this code has ever had.*
It's your smoke alarm.

Your code runs inside a task with **8192 bytes** of stack. Each call eats 256.
**Predict the depth at which it dies.** Then call `eatStack(0)` and watch.

```
depth   0 | free stack: 7100
depth   4 | free stack: 6076
depth   8 | free stack: 5052
...
Guru Meditation Error: Core 1 panic'ed (Unhandled debug exception)
Debug exception reason: Stack canary watchpoint triggered (loopTask)
```

**"Stack canary."** The system put a known magic value just below your stack. When
something overwrites it, the chip knows your stack overflowed and panics deliberately.

Without that canary, you'd have kept going — writing your locals over the top of
whatever memory sits below, silently, and crashing minutes later somewhere unrelated.
Which is precisely the kind of bug that makes people believe hardware is haunted.

---

## Checkpoint

1. Why did calling `level1()` twice give the same address for `marker`?
2. What is the difference between scope and lifetime?
3. `int* f() { int x = 5; return &x; }` — why is this broken, and why is it *worse*
   that it sometimes appears to work?
4. What does "the stack grows downward" actually mean, in terms of a number?
5. Why is allocating a local variable essentially free?
6. What is a stack canary protecting you from?

---

**Part 3** is the heap: the memory you ask for by hand, that *doesn't* get taken back
automatically — and what happens when you forget to give it back.