# Memory, Part 5 — The ring buffer

You still type every line.

**One idea in this document:**

> A ring buffer turns a **fixed array** into an endless stream, by moving two
> **indices** instead of moving data. Nothing is ever allocated, nothing is ever
> copied along, and it cannot fail in any of the ways Parts 2–4 taught you to fear.

This is the first thing you'll build that has a *contract* — rules it promises to obey.
Which is exactly what makes it testable.

---

## Step 0 — Why not just an array?

Say you're buffering bytes arriving from a UART. Obvious first attempt:

```cpp
uint8_t buf[256];
int count = 0;

void push(uint8_t b) { buf[count++] = b; }

uint8_t pop() {
    uint8_t b = buf[0];
    for (int i = 0; i < count - 1; i++) buf[i] = buf[i + 1];   // shift everything down
    count--;
    return b;
}
```

Two problems, and the second is fatal:

1. **`pop()` is O(n).** Every read shifts up to 255 bytes. At 115200 baud that's ~11,000
   bytes/sec × 255 moves. You're burning the CPU to move data that never needed moving.
2. **`push` runs off the end.** After 256 pushes, `count` is 256 and `buf[256]` is out of
   bounds — Part 4, Step 5. Silent corruption of whatever sits next in RAM.

The insight: **the data doesn't need to move. The positions do.**

---

## Step 1 — Two indices

```cpp
#include <Arduino.h>

#define BUF_SIZE 8              // deliberately tiny, so we can watch it wrap

uint8_t buffer[BUF_SIZE];
uint8_t head = 0;               // where the NEXT write goes
uint8_t tail = 0;               // where the NEXT read comes from

void dump(const char* label) {
    Serial.printf("%-12s head=%u tail=%u | ", label, head, tail);
    for (int i = 0; i < BUF_SIZE; i++) Serial.printf("%3u ", buffer[i]);
    Serial.printf("\n");
}

void setup() {
    Serial.begin(115200);
    delay(2000);

    dump("empty");
}

void loop() {}
```

Two names to keep straight for the rest of this document:

| | |
|---|---|
| **head** | the write cursor. Producer moves it. |
| **tail** | the read cursor. Consumer moves it. |

They chase each other around the array. That's the whole design.

---

## Step 2 — Naive push and pop

```cpp
void push(uint8_t value) {
    buffer[head] = value;
    head++;
}

uint8_t pop() {
    uint8_t value = buffer[tail];
    tail++;
    return value;
}
```

In `setup()`:

```cpp
    push(10); dump("push 10");
    push(20); dump("push 20");
    push(30); dump("push 30");

    Serial.printf("popped: %u\n", pop()); dump("after pop");
    Serial.printf("popped: %u\n", pop()); dump("after pop");
```

```
empty        head=0 tail=0 |   0   0   0   0   0   0   0   0
push 10      head=1 tail=0 |  10   0   0   0   0   0   0   0
push 20      head=2 tail=0 |  10  20   0   0   0   0   0   0
push 30      head=3 tail=0 |  10  20  30   0   0   0   0   0
popped: 10
after pop    head=3 tail=1 |  10  20  30   0   0   0   0   0
popped: 20
after pop    head=3 tail=2 |  10  20  30   0   0   0   0   0
```

Look at the array on the right: **the 10 and 20 are still sitting there.** We popped
them and didn't erase anything — we just moved `tail` past them. Same as `free()` in
Part 3: "consumed" means *the bookkeeping says so*, not that the bytes changed.

`pop()` is now O(1). No shifting. That's the first problem solved.

---

## Step 3 — Watch it run off the end ⭐

Push nine values into an eight-slot array:

```cpp
    for (int i = 1; i <= 9; i++) {
        push(i * 10);
        dump("push");
    }
```

**Predict:** what happens on the ninth push?

```
push         head=1 tail=0 |  10   0   0   0   0   0   0   0
...
push         head=8 tail=0 |  10  20  30  40  50  60  70  80
push         head=9 tail=0 |  10  20  30  40  50  60  70  80      <- ???
```

The ninth push wrote to `buffer[8]`. Your array has indices 0–7. **You just corrupted
whatever variable lives next to `buffer` in RAM** — quite possibly `head` and `tail`
themselves.

No crash. No warning. Exactly Part 4, Step 5.

---

## Step 4 — Wrapping

The fix is one operator. When the index reaches the end, send it back to zero:

```cpp
void push(uint8_t value) {
    buffer[head] = value;
    head = (head + 1) % BUF_SIZE;      // <-- wrap
}

uint8_t pop() {
    uint8_t value = buffer[tail];
    tail = (tail + 1) % BUF_SIZE;      // <-- wrap
    return value;
}
```

Re-run the nine pushes:

```
push         head=1 tail=0 |  10   0   0   0   0   0   0   0
...
push         head=7 tail=0 |  10  20  30  40  50  60  70   0
push         head=0 tail=0 |  10  20  30  40  50  60  70  80     <- head wrapped to 0
push         head=1 tail=0 |  90  20  30  40  50  60  70  80     <- 90 landed in slot 0
```

There it is. `head` came back around and the 90 overwrote the 10.

**That's the "ring".** The array is still linear in memory — the addresses from Part 4
haven't changed — but the *indices* travel in a circle. The circle exists only in the
arithmetic.

But look at the last line and you'll see the real problem.

---

## Step 5 — The ambiguity ⭐⭐⭐

```
head=0 tail=0    <- after 8 pushes: the buffer is FULL
head=0 tail=0    <- at startup:     the buffer is EMPTY
```

**Identical state. Opposite meanings.**

Verify it:

```cpp
    // reset
    head = 0; tail = 0;
    dump("start");

    for (int i = 1; i <= 8; i++) push(i * 10);
    dump("8 pushes");
```

```
start        head=0 tail=0 |   0   0   0   0   0   0   0   0
8 pushes     head=0 tail=0 |  10  20  30  40  50  60  70  80
```

Two indices, `BUF_SIZE` slots, and **`BUF_SIZE + 1` possible fill levels** (0 through 8).
You cannot encode 9 states in 8 positions. That's not a bug in your code — it's
arithmetic. It's why every ring buffer implementation has to make a choice here.

Two standard answers:

| | |
|---|---|
| **Keep a count** | Add `uint8_t count`. Unambiguous, uses all slots. But now three variables must stay in sync — which becomes a genuine hazard once an ISR and a task are both touching it. |
| **Sacrifice one slot** | Declare `head == tail` to mean *empty*, and never let `head` catch up to `tail`. Capacity becomes `BUF_SIZE - 1`. Only two variables, and each is written by exactly one side. |

We'll sacrifice a slot. You give up one byte and get a property that matters enormously
later: **`head` is written only by the producer, `tail` only by the consumer.** That's
what makes this safe to share between an ISR and a task without a mutex — and it's why
this exact structure sits underneath `Serial`.

---

## Step 6 — The real implementation

```cpp
bool isEmpty() {
    return head == tail;
}

bool isFull() {
    return ((head + 1) % BUF_SIZE) == tail;    // full = one step behind tail
}

bool push(uint8_t value) {
    if (isFull()) return false;                // refuse. Don't corrupt.
    buffer[head] = value;
    head = (head + 1) % BUF_SIZE;
    return true;
}

bool pop(uint8_t* out) {
    if (isEmpty()) return false;
    *out = buffer[tail];                       // write through the pointer — Part 1, Step 5
    tail = (tail + 1) % BUF_SIZE;
    return true;
}

uint8_t available() {
    return (head - tail + BUF_SIZE) % BUF_SIZE;
}
```

Four things worth noticing:

**`push` returns `bool`.** Full is not an error, it's a *fact*, and the caller decides
what to do about it. This is the contract: *push never writes out of bounds, and tells
you if it didn't write.*

**`pop` takes `uint8_t* out`.** Why not just return the byte? Because every possible
`uint8_t` value is valid data — there's no spare value to mean "nothing". So the return
channel carries success, and the pointer carries the data. You'll see this pattern
everywhere in C.

**`available()` adds `BUF_SIZE` before the modulo.** Because `head - tail` can go
negative when head has wrapped and tail hasn't. Adding `BUF_SIZE` first keeps it
positive. Test it: push 6, pop 4, push 3, and check `available()` is 5.

**Nothing here can fail.** No `malloc`, so no leak (Part 3, Step 4), no fragmentation
(Step 6), no null return to check. The buffer exists from boot to power-off. This is the
payoff for everything in Part 3.

---

## Step 7 — Prove the wrap

```cpp
    head = 0; tail = 0;

    Serial.printf("full? %d  empty? %d  available=%u\n", isFull(), isEmpty(), available());

    for (int i = 1; i <= 10; i++) {
        bool ok = push(i * 10);
        Serial.printf("push %3d -> %s | available=%u\n", i * 10, ok ? "ok" : "FULL", available());
    }
```

**Predict:** eight slots. How many pushes succeed?

```
push  10 -> ok | available=1
...
push  70 -> ok | available=7
push  80 -> FULL | available=7
push  90 -> FULL | available=7
push 100 -> FULL | available=7
```

**Seven.** Not eight — that's the sacrificed slot from Step 5, and it's the correct
behaviour, not a bug. Now drain it and watch the indices lap each other:

```cpp
    uint8_t v;
    while (pop(&v)) {
        Serial.printf("popped %3u | head=%u tail=%u available=%u\n", v, head, tail, available());
    }

    Serial.printf("empty pop -> %d\n", pop(&v));   // 0. Refused, didn't crash.
```

Then push and pop alternately, forever, and watch `head` and `tail` chase each other
around the ring indefinitely. Nothing accumulates. Nothing grows. It will run for a
decade.

---

## Step 8 — Bundle it into a struct

Right now `buffer`, `head`, and `tail` are globals — so you can only ever have **one**.
Group them:

```cpp
struct RingBuffer {
    uint8_t data[BUF_SIZE];
    uint8_t head = 0;
    uint8_t tail = 0;

    bool isEmpty() const { return head == tail; }
    bool isFull()  const { return ((head + 1) % BUF_SIZE) == tail; }

    bool push(uint8_t value) {
        if (isFull()) return false;
        data[head] = value;
        head = (head + 1) % BUF_SIZE;
        return true;
    }

    bool pop(uint8_t* out) {
        if (isEmpty()) return false;
        *out = data[tail];
        tail = (tail + 1) % BUF_SIZE;
        return true;
    }

    uint8_t available() const { return (head - tail + BUF_SIZE) % BUF_SIZE; }
};
```

Now:

```cpp
    RingBuffer rxBuf;
    RingBuffer txBuf;

    rxBuf.push(42);
    Serial.printf("rx available: %u, tx available: %u\n",
                  rxBuf.available(), txBuf.available());
```

```
rx available: 1, tx available: 0
```

Two independent buffers. Same code.

Check the size, and think about where it lives:

```cpp
    Serial.printf("sizeof(RingBuffer): %u\n", sizeof(RingBuffer));
```

10 bytes — 8 of data, 2 of indices. And `rxBuf` is a **local variable**, so it's on the
stack (Part 2). Declare it global and it's in `.bss`. Either way: **allocated once, at a
known moment, with a known size.** You know exactly what this costs. Try saying that
about a `String`.

`const` on `isEmpty`, `isFull`, `available` means *"this method doesn't modify the
object."* The compiler enforces it. It's free documentation that can't go stale.

---

## Step 9 — Overflow is a design decision

`push` currently **refuses** when full. That's one of two valid policies:

```cpp
    bool pushOverwrite(uint8_t value) {
        if (isFull()) {
            uint8_t discard;
            pop(&discard);          // drop the OLDEST byte to make room
        }
        return push(value);
    }
```

| Policy | Loses | Right for |
|---|---|---|
| **Refuse** (current) | the newest data | commands, packets — where dropping a byte corrupts a message |
| **Overwrite oldest** | the oldest data | sensor telemetry, logs — where the latest reading is what matters |

There is no default. Your drone's IMU stream wants overwrite; its command channel wants
refuse. Pick deliberately, and write down which one you picked — because this is exactly
the kind of thing a test should pin down.

---

## Step 10 — What you just built

This structure is under almost everything you use:

- `Serial` — a UART ISR pushes each arriving byte; your `Serial.read()` pops.
- FreeRTOS queues — the same idea, plus blocking and locking (Part 3 of the plan).
- Audio and DMA buffers, keyboard scan codes, log ring buffers.

And it's the reason `Serial.available()` exists at all — it's this `available()`,
reporting the gap between two indices.

---

## Bonus — the power-of-two trick, and an honest caveat

You'll see this everywhere in embedded code:

```cpp
    head = (head + 1) & (BUF_SIZE - 1);      // instead of % BUF_SIZE
```

When `BUF_SIZE` is a power of two, `x % 256` and `x & 255` give identical results for
unsigned values. The masking version is a single CPU instruction; division is many.

**The caveat, given our track record in this series:** with `BUF_SIZE` a compile-time
constant power of two, GCC *already* performs this substitution for you. Write `%`,
inspect the disassembly, and you'll find an `AND`. So the folklore that you *must* hand-
write the mask is, for this case, out of date — the same lesson as your vanishing
`malloc`, from the other direction: **stop guessing what the compiler emits and go look.**

```
pio run -t nm       # or: xtensa-esp32-elf-objdump -d .pio/build/esp32dev/firmware.elf
```

It still matters when the size is a runtime variable, and it's still a good habit —
but now you know *why*, rather than because someone told you.

The one thing that genuinely matters: **make your buffer size a power of two anyway.**
It costs nothing and keeps the option open.

---

## Checkpoint

1. Why is `pop()` O(1) here but O(n) in the naive array version?
2. What does `head == tail` mean — and why is that a problem?
3. Why does a 8-slot buffer only hold 7 bytes?
4. Why does `pop` take `uint8_t*` instead of returning the byte?
5. Why can this buffer never fragment the heap?
6. `head` is 2, `tail` is 6, `BUF_SIZE` is 8. What is `available()`?
7. Which overflow policy would you pick for GPS telemetry? For a Modbus command frame?
8. Why does it matter that `head` is only ever written by the producer?

---

**Next:** you'll pull this out of `main.cpp` into a real PlatformIO library, and write
tests that run on your laptop in milliseconds — no board required. That's where your
list of promises turns into code that checks them.