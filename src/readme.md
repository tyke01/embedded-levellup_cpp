# Memory, Part 1 — Where does a variable live?

You type every line. Nothing appears in your file that you didn't put there yourself.

**Only one idea in this whole document:**

> Every variable sits at some numbered slot in memory. That number is its *address*.
> Different kinds of variables land in different *neighbourhoods* of numbers.
> Read the address, and you know which neighbourhood.

That's all. Stack, heap, arrays, strings — all later. Get this one first.

---

## Setup

```
mkdir memory-lab && cd memory-lab
pio project init --board esp32dev
```

Open `platformio.ini` and add one line so the serial monitor speed matches your code:

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino

monitor_speed = 115200
```

Now create `src/main.cpp`, empty. We build it up from nothing.

---

## Step 1 — Prove the chip is alive

Type this. All of it. Nothing more.

```cpp
#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    delay(2000);

    Serial.println("alive");
}

void loop() {}
```

```
pio run -t upload -t monitor
```

You should see `alive`.

**Why `delay(2000)`?** The USB serial port takes a moment to come up after the chip
resets. Without the delay, your first prints go out before anything is listening and
you just... never see them. This wastes an hour of everyone's life exactly once.

If `alive` didn't appear, stop here and fix it. Nothing below works otherwise.

---

## Step 2 — A variable, and its value

Add two lines inside `setup()`, after the `alive`:

```cpp
    int x = 42;
    Serial.printf("value of x: %d\n", x);
```

Output:

```
value of x: 42
```

Nothing surprising. `%d` means "put an integer here". This is just so `printf` is
familiar before we ask it to do something stranger.

---

## Step 3 — The address of that variable ⭐

This is the step that matters. Add one more line:

```cpp
    Serial.printf("address of x: %p\n", (void*)&x);
```

Predict: what will that print? Write down a guess.

Now flash it.

```
value of x: 42
address of x: 0x3ffb2210
```

(Your exact number will differ. That's fine — and worth noticing on its own.)

**Read that carefully.** `x` is not floating in some abstract cloud. `x` is a name
for **four specific bytes**, sitting at slot number `0x3ffb2210` in the chip's memory.
The compiler picked that slot. From now on, `x` means "the bytes at 0x3ffb2210".

Two new pieces of syntax:

| | |
|---|---|
| `&x` | "the address of x" — asks *where does x live?* |
| `%p` | printf's format for an address (prints it as hex) |
| `(void*)` | shuts up a compiler warning; `%p` officially wants a `void*`. Ignore it for now. |

**You already know `&` from Go.** Same meaning. Nothing new. What's new is that C++
lets you *look at the number*, and the number turns out to be meaningful.

---

## Step 4 — Storing an address in a variable

An address is just a number. Numbers can be stored in variables. A variable that
stores an address is called a **pointer**.

```cpp
    int* p = &x;

    Serial.printf("p holds:      %p\n", (void*)p);
    Serial.printf("address of p: %p\n", (void*)&p);
    Serial.printf("p points to:  %d\n", *p);
```

Output:

```
p holds:      0x3ffb2210     <- same as &x. Of course. That's what we put in it.
address of p: 0x3ffb220c     <- DIFFERENT. p is its own variable, in its own slot!
p points to:  42
```

Sit with the middle line for a second. **`p` is a variable too.** It has its own four
bytes, at its own address. Those four bytes happen to contain the *number* `0x3ffb2210`.
That's the entire mechanism. A pointer is a variable holding a number, and we've agreed
to treat that number as a location.

`int*` reads as "pointer to int". The `*` is part of the *type*.

And one more piece of syntax:

| | |
|---|---|
| `*p` | "go to the address stored in p, and use what's there" |

So `&` and `*` are opposites. `&x` gets a location from a value. `*p` gets a value
from a location.

---

## Step 5 — Prove it goes both ways

Add:

```cpp
    *p = 99;
    Serial.printf("x is now: %d\n", x);
```

```
x is now: 99
```

We never wrote `x`. We wrote *through* `p`. But `p` held x's address, so we edited
x's bytes. This is why you can pass a pointer into a function and have that function
change your variable — the function knows *where* the variable lives, so it can go
there and write.

That's the whole reason pointers exist. Everything else is detail.

---

## Step 6 — A pointer is always the same size

```cpp
    Serial.printf("sizeof(int):    %d\n", sizeof(int));
    Serial.printf("sizeof(int*):   %d\n", sizeof(int*));
    Serial.printf("sizeof(char*):  %d\n", sizeof(char*));
    Serial.printf("sizeof(double*): %d\n", sizeof(double*));
```

```
sizeof(int):     4
sizeof(int*):    4
sizeof(char*):   4
sizeof(double*): 4
```

A pointer to a 1-byte `char` and a pointer to an 8-byte `double` are both **4 bytes**.
Because a pointer doesn't contain the thing — it contains a *slot number*, and slot
numbers on a 32-bit chip are 4 bytes. Always. Every pointer, forever, on this chip.

---

## Step 7 — Neighbourhoods ⭐

Now the payoff. Add **one variable outside** `setup()`, at the very top of the file,
just under the `#include`:

```cpp
int g = 7;          // outside any function
```

And inside `setup()`:

```cpp
    const char* text = "hello";

    Serial.printf("\n");
    Serial.printf("local x:         %p\n", (void*)&x);
    Serial.printf("global g:        %p\n", (void*)&g);
    Serial.printf("the word hello:  %p\n", (void*)text);
    Serial.printf("setup() itself:  %p\n", (void*)&setup);
```

**Predict first.** Will these four numbers be close together or far apart?

```
local x:         0x3ffb2210
global g:        0x3ffc0018
the word hello:  0x3f400f24     <- whoa
setup() itself:  0x400d1234     <- whoa
```

Look at the **first three hex digits** of each:

| | starts with | |
|---|---|---|
| local `x` | `0x3ffb...` | |
| global `g` | `0x3ffc...` | close to x — same neighbourhood |
| `"hello"` | `0x3f40...` | **different neighbourhood** |
| the code of `setup` | `0x400d...` | **different again** |

These aren't random. The ESP32 wires different address ranges to different physical
memory. The address itself tells you what you're looking at:

| Address range | What it is |
|---|---|
| `0x3F40_0000` – `0x3F7F_FFFF` | **FLASH** — read-only. Your constants and string literals. |
| `0x3FF8_0000` – `0x3FFF_FFFF` | **RAM** — writable. Your variables. |
| `0x400D_0000` – `0x40BF_FFFF` | **FLASH** — your compiled code. |

So, from those four numbers alone, you now know:

- `x` and `g` are in **RAM**. They're variables; you can change them; they cost you
  RAM, which the chip has very little of (~320KB).
- The characters `h-e-l-l-o` are in **FLASH**. They cost you **zero RAM**. You cannot
  change them.
- Your *program itself* is in **flash**, and it's just bytes at addresses like
  everything else. `&setup` is the address of code.

**Flash is megabytes. RAM is kilobytes.** That ratio is basically the entire job of
embedded programming. Anything you can keep in flash instead of RAM is a win, and
knowing *which* one something landed in is now just... reading a number.

---

## Checkpoint

Your `main.cpp` is about 25 lines and you typed all of it.

You should now be able to answer, without hedging:

1. What does `&x` give you?
2. What does `*p` give you?
3. If `p` holds `0x3ffb2210`, what is `&p`?
4. Why is `sizeof(char*)` not 1?
5. I show you an address `0x3f401a08`. RAM or flash? How do you know?
6. Why does `const char* s = "hi";` cost zero RAM for the characters?

If any of those wobble, say which one and we'll dig in before moving on.

---

**Part 2** is the stack: why `x`'s address was `0x3ffb2210` and not something else,
what happens to those bytes when `setup()` ends, and the first way this can hurt you.