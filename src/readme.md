# Memory, Part 3 — The heap

You still type every line.

**One idea in this document:**

> The **heap** is memory you ask for by hand. Nobody takes it back for you. It lives
> exactly as long as you say it does — which means it can outlive the function that
> created it, and it means forgetting to release it is *your* problem, forever.

The stack was automatic and safe and short-lived. The heap is manual and dangerous and
lasts as long as you want. That trade is the entire subject.

---

## Step 0 — Why we're here

Remember the ghost from Part 2:

```cpp
int* makeGhost() {
    int localValue = 12345;
    return &localValue;      // BROKEN: frame dies at the brace
}
```

The problem was never the pointer. It was that the *bytes* were on the stack, and the
stack takes its bytes back the moment the function returns.

So: what if the bytes weren't on the stack?

That's it. That's what the heap is for.

---

## Step 1 — Asking for memory

Fresh `setup()`.

```cpp
#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    delay(2000);

    int* p = (int*)malloc(sizeof(int));   // "give me 4 bytes"
    *p = 12345;                           // write into them

    Serial.printf("p:   %p\n", (void*)p);
    Serial.printf("*p:  %d\n", *p);

    free(p);                              // "I'm done, take them back"
}

void loop() {}
```

```
p:   0x3ffb8c1c
*p:  12345
```

Three new things:

| | |
|---|---|
| `malloc(n)` | ask for `n` bytes. Returns the address of the block, or `nullptr` if it can't. |
| `sizeof(int)` | 4. Always ask for `sizeof(T)`, never a hardcoded number. |
| `free(p)` | hand the block back. **You** must do this. Nobody else will. |

`malloc` returns a `void*` — "a pointer to *something*, I don't know what." You cast it
to `int*` to say what you intend to treat it as. The heap doesn't know or care about
types; it deals in bytes.

Note the address: `0x3ffb8c1c`. Still DRAM — same neighbourhood as your stack, from
Part 1. **The heap is not different silicon.** It's a different *bookkeeping discipline*
applied to the same RAM.

---

## Step 2 — The ghost, fixed ⭐

Now do the thing that was broken.

```cpp
int* makeGhost() {
    int* value = (int*)malloc(sizeof(int));
    *value = 12345;
    return value;              // returning a HEAP address. Totally fine.
}
```

and in `setup()`:

```cpp
    int* ghost = makeGhost();

    Serial.printf("ghost:  %p\n", (void*)ghost);
    Serial.printf("read:   %d\n", *ghost);

    somethingElse();           // the function that clobbered us last time

    Serial.printf("again:  %d\n", *ghost);

    free(ghost);
```

```
ghost:  0x3ffb8c1c
read:   12345
(somethingElse ran)
again:  12345          <- it SURVIVED
```

No warning from the compiler. No null. No corruption. The block outlived `makeGhost()`
because **you** decided when it dies, and you haven't said so yet.

This is the whole reason the heap exists: *data whose lifetime doesn't match any
function's.*

But look at what you now owe. `makeGhost` allocated. `setup` must free. The
responsibility crossed a function boundary — and it exists nowhere in the code, only in
your head. Hold that thought.

---

## Step 3 — What it actually costs

```cpp
    Serial.printf("free heap:              %u\n", ESP.getFreeHeap());

    void* block = malloc(10000);
    Serial.printf("after malloc(10000):    %u\n", ESP.getFreeHeap());

    free(block);
    Serial.printf("after free:             %u\n", ESP.getFreeHeap());
```

**Predict:** how much does the middle number drop by?

```
free heap:              298000
after malloc(10000):    287984      <- dropped by 10016, not 10000
after free:             298000      <- fully returned
```

You asked for 10000 and paid ~10016. The allocator keeps a small **header** next to
every block — how big am I, am I free, where's my neighbour — and rounds sizes up for
alignment.

So `malloc` is not free, and it is not instant. It has to *search* for a suitable gap.
Compare with the stack, where allocation was one register moving. That's the cost you're
paying for manual lifetime.

---

## Step 4 — The leak

```cpp
    for (int i = 0; i < 10; i++) {
        void* leaked = malloc(1000);
        (void)leaked;                    // ...and we never free it
        Serial.printf("leak %2d | free heap: %u\n", i + 1, ESP.getFreeHeap());
    }
```

```
leak  1 | free heap: 296984
leak  2 | free heap: 295968
...
leak 10 | free heap: 287840
```

Each time round the loop, `leaked` goes out of scope at the closing brace — **the
pointer dies, but the block doesn't.** Those 1000 bytes are now allocated, unreachable,
and unfreeable. There is no way to get them back. Ever. Not until reboot.

The compiler said nothing. It's not a bug in the language's eyes. You allocated memory,
which is allowed, and then chose not to free it, which is also allowed.

**This is how embedded devices die.** Not with a crash — with a slow bleed. It runs
perfectly for three weeks and then stops allocating. Every "just reboot it weekly" IoT
product in the world has one of these in it somewhere.

---

## Step 5 — Use after free ⭐⭐

This is the heap's version of the ghost, and it's much worse.

```cpp
    int* q = (int*)malloc(sizeof(int));
    *q = 777;

    Serial.printf("before free: %d\n", *q);

    free(q);                            // block goes back to the allocator

    Serial.printf("after free:  %d\n", *q);      // q still HOLDS the address...

    int* r = (int*)malloc(sizeof(int)); // someone else asks for 4 bytes
    *r = 999;

    Serial.printf("q now:       %d\n", *q);
    Serial.printf("r is at:     %p\n", (void*)r);
    Serial.printf("q is at:     %p\n", (void*)q);
```

**Predict** before flashing. What does the last pair of addresses look like?

```
before free: 777
after free:  777        <- still there! free() doesn't erase anything.
q now:       999        <- ...that's r's value.
r is at:     0x3ffb8c1c
q is at:     0x3ffb8c1c <- THE SAME BLOCK
```

`free()` does not wipe memory. It just tells the allocator "this gap is available."
The very next `malloc` of the same size handed the block straight back out — to `r`.

Now `q` and `r` point at the same 4 bytes, and **neither of them knows.** Write through
`q`, and `r`'s value changes. Two unrelated parts of your program, silently sharing
storage.

Notice what didn't happen: no crash. No warning. No null. The compiler that was so eager
to protect you in Part 2 has nothing to say here, because `free(q)` is a *runtime* event
— it's a normal function call, invisible to the compiler's static reasoning.

> **The habit:** `free(q); q = nullptr;`
> A null pointer crashes *loudly and immediately* when you use it. A dangling pointer
> corrupts *quietly* and surfaces somewhere else entirely. Always trade a quiet bug for
> a loud one.

Try `free(q)` a second time, too. That one usually *does* crash — you've told the
allocator to release a block that's already free, and its bookkeeping list gets corrupted.

---

## Step 6 — Fragmentation ⭐⭐⭐

The one that actually kills products. Add the include at the top:

```cpp
#include <esp_heap_caps.h>
```

Then:

```cpp
    // Grab 200 small blocks
    void* blocks[200];
    for (int i = 0; i < 200; i++) blocks[i] = malloc(100);

    // Free every OTHER one — leaving holes
    for (int i = 0; i < 200; i += 2) free(blocks[i]);

    Serial.printf("total free heap:    %u\n", ESP.getFreeHeap());
    Serial.printf("largest free block: %u\n",
                  heap_caps_get_largest_free_block(MALLOC_CAP_8BIT));

    void* big = malloc(5000);
    Serial.printf("malloc(5000) -> %s\n", big ? "OK" : "FAILED");
```

**Predict:** you have ~10,000 bytes free from those 100 freed blocks. Does `malloc(5000)`
succeed?

```
total free heap:    290000
largest free block: 100          <- !!!
malloc(5000) -> FAILED
```

You have plenty of free memory and you cannot use any of it.

The freed blocks are **100 bytes each, separated by still-allocated 100-byte blocks.**
Your free space is confetti. `malloc` needs 5000 *contiguous* bytes and there is no gap
that big — even though the total is thirty times what you asked for.

That's **fragmentation.** And it is a one-way street: every allocate/free cycle with
mixed sizes makes it a little worse, and nothing ever tidies it up.

> **This is the real reason embedded code looks so unfriendly.** `char buf[64]` and
> `snprintf()` and fixed-size arrays aren't machismo or nostalgia. They're the version
> that *cannot fragment*, because they never allocate. A fixed buffer that fits at boot
> fits forever. That's a guarantee the heap can never give you.

---

## Step 7 — C++ hands you a safety net

C++ has its own pair: `new` and `delete`. Same idea, but they also run constructors
and know the type, so no cast:

```cpp
    int* n = new int(555);
    Serial.printf("new int: %d\n", *n);
    delete n;
```

Never mix them. `malloc` pairs with `free`. `new` pairs with `delete`. `new[]` pairs
with `delete[]`. Crossing the streams is undefined behaviour.

But the real answer is: **stop calling `delete` yourself.**

```cpp
#include <memory>

void safeVersion() {
    std::unique_ptr<int> ptr(new int(555));

    Serial.printf("value: %d\n", *ptr);

    // no delete. no free. nothing.
}   // <-- ptr is a stack object. It dies at this brace, exactly like any local.
    //     Its destructor runs. Its destructor calls delete. Automatically. Always.
```

Read that closing brace again. `unique_ptr` is a **local variable on the stack** whose
destructor frees the heap block it owns. So heap cleanup rides on the stack's automatic,
guaranteed, can't-forget-it lifetime rules — the ones from Part 2.

That's **RAII**, and it's the single best idea in C++: *tie the lifetime of a resource
to the lifetime of an object on the stack.* You cannot leak it. You cannot double-free
it. Return early, throw, whatever — the brace runs the destructor.

Call it and watch the free-heap number go back to where it started, without you writing
a single `delete`.

---

## Step 8 — So when do you actually use the heap?

Blunt answer, for embedded:

**Use the heap when** the size isn't known until runtime, or the lifetime genuinely
doesn't fit a function — and allocate it **once, at startup**, and keep it forever.
A buffer you malloc in `setup()` and never free cannot fragment and cannot leak.

**Don't use the heap** in anything that runs repeatedly: your `loop()`, an ISR (never,
ever — `malloc` can block), a FreeRTOS task's inner cycle, a callback that fires 100×/sec.
Allocate/free cycles in a hot path are a fragmentation engine with a timer on it.

That's why the next project is a **fixed-size ring buffer**: `uint8_t buf[256]`, sitting
in a struct, allocated exactly once. It cannot leak, cannot fragment, cannot fail. And
because it can't fail, you can write down what it *promises* — which is what a test is.

---

## Checkpoint

1. Why can `makeGhost()` safely return a heap pointer but not a stack pointer?
2. `free(p)` — what actually happens to the bytes?
3. Why is a use-after-free bug harder to find than a null-pointer crash?
4. You have 290KB free heap and `malloc(5000)` fails. What happened?
5. What does `unique_ptr` use to guarantee cleanup — and which Part 2 rule is it
   leaning on?
6. Why is calling `malloc()` inside `loop()` a bad idea even if you always `free()` it?

---

**Next:** the ring buffer — and your first tests.