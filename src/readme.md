# Memory, Part 4 — Arrays, references, strings

You still type every line.

**One idea in this document:**

> An array is **N things laid end to end**, and nothing else. No header, no length,
> no bounds check. The moment you pass it to a function, it becomes a bare pointer
> and **the length is gone forever**.

Go's slices carry their length with them. C++ raw arrays do not. That single difference
is the source of more C++ bugs than everything in Parts 1–3 combined.

---

## Step 1 — An array is just things in a row

```cpp
#include <Arduino.h>

void setup() {
    Serial.begin(115200);
    delay(2000);

    int numbers[5] = {10, 20, 30, 40, 50};

    Serial.printf("sizeof(numbers): %u bytes\n", sizeof(numbers));

    for (int i = 0; i < 5; i++) {
        Serial.printf("  &numbers[%d] = %p\n", i, (void*)&numbers[i]);
    }
}

void loop() {}
```

```
sizeof(numbers): 20 bytes
  &numbers[0] = 0x3ffb2240
  &numbers[1] = 0x3ffb2244
  &numbers[2] = 0x3ffb2248
  &numbers[3] = 0x3ffb224c
  &numbers[4] = 0x3ffb2250
```

Exactly 4 bytes apart. No gaps, no metadata between them, nothing before element 0.
Twenty bytes of RAM containing five ints, and that's the *entire* representation.

That's it. That's the whole definition of an array.

---

## Step 2 — The array name is (almost) a pointer

Add:

```cpp
    int* p = numbers;          // no '&' needed. Look at that.

    Serial.printf("p        = %p\n", (void*)p);
    Serial.printf("&numbers[0] = %p\n", (void*)&numbers[0]);
    Serial.printf("*p       = %d\n", *p);
```

```
p        = 0x3ffb2240
&numbers[0] = 0x3ffb2240      <- identical
*p       = 10
```

Written in an expression, an array's name **decays** into a pointer to its first
element. `numbers` and `&numbers[0]` are the same value. You didn't need `&` because
the decay already happened.

---

## Step 3 — Pointer arithmetic scales for you ⭐

```cpp
    Serial.printf("*(p + 0) = %d\n", *(p + 0));
    Serial.printf("*(p + 1) = %d\n", *(p + 1));
    Serial.printf("*(p + 2) = %d\n", *(p + 2));

    Serial.printf("\n");
    Serial.printf("p     = %p\n", (void*)p);
    Serial.printf("p + 1 = %p\n", (void*)(p + 1));
```

**Predict:** `p` is `0x3ffb2240`. What is `p + 1`?

```
*(p + 0) = 10
*(p + 1) = 20
*(p + 2) = 30

p     = 0x3ffb2240
p + 1 = 0x3ffb2244      <- +4, not +1
```

`+ 1` moved **four bytes**, because `p` is an `int*` and `sizeof(int)` is 4. Pointer
arithmetic is always in units of *the thing pointed at*, never in bytes.

Prove it with a different type:

```cpp
    char  letters[5] = {'a','b','c','d','e'};
    char* cp = letters;

    Serial.printf("cp     = %p\n", (void*)cp);
    Serial.printf("cp + 1 = %p\n", (void*)(cp + 1));      // +1 byte
```

Same `+ 1`, different distance. The compiler multiplies by `sizeof(T)` for you.

And now the reveal:

```cpp
    Serial.printf("p[2]     = %d\n", p[2]);
    Serial.printf("*(p + 2) = %d\n", *(p + 2));
```

Both print 30, because **`p[2]` is *defined* as `*(p + 2)`**. Square brackets are pure
syntax sugar over pointer arithmetic. There is no separate "array indexing" machinery
in the language — indexing *is* pointer arithmetic, spelled prettily.

*(This is guaranteed by the language, not an optimization. It'll behave the same on
every compiler, at every optimization level.)*

---

## Step 4 — The betrayal ⭐⭐⭐

Add a function above `setup()`:

```cpp
void takesAnArray(int arr[5]) {
    Serial.printf("  sizeof(arr) INSIDE:  %u bytes\n", sizeof(arr));
}
```

Note the `[5]` in the parameter. We told the compiler the size. Call it:

```cpp
    Serial.printf("sizeof(numbers) OUTSIDE: %u bytes\n", sizeof(numbers));
    takesAnArray(numbers);
```

**Predict before flashing.**

```
sizeof(numbers) OUTSIDE: 20 bytes
  sizeof(arr) INSIDE:     4 bytes
```

Four. Not twenty.

**The `[5]` is a lie the language permits you to write.** In a parameter list, C++
silently rewrites `int arr[5]` into `int* arr`. The size is discarded. You can write
`int arr[999]` and it makes no difference — try it. It compiles, and `sizeof` is still 4.

You didn't pass an array. **You cannot pass an array.** You passed a pointer to its
first element, and the length stayed behind in the calling function.

This is why every C API in existence looks like this:

```cpp
void takesAnArray(int* arr, size_t count);    // the honest version
```

The length must travel as a *separate argument*, because the array cannot carry it.
`memcpy(dst, src, n)`. `Serial.write(buf, len)`. `snprintf(buf, size, ...)`. Every one
of them. Now you know why.

> Coming from Go: a slice is a struct — `{pointer, length, capacity}`. It knows how big
> it is because someone bolted the length on. C++ raw arrays are just the pointer part.

---

## Step 5 — Nothing is checking

```cpp
    volatile int idx = 900;       // volatile so the compiler can't fold this away
    Serial.printf("numbers[900] = %d\n", p[idx]);
```

```
numbers[900] = 1073192544
```

Your array has 5 elements. You read element 900 — that's 3600 bytes past the end — and
got a number back. No error. No exception. No crash. It read whatever bytes were sitting
there and handed them over with a completely straight face.

Now the dangerous direction:

```cpp
    p[idx] = 42;                  // WRITING 3600 bytes past your array
```

You just overwrote something. Another variable, a stack frame, a return address — you
don't know, and nothing will tell you. The program keeps running and fails later,
somewhere unrelated.

**This is the bug class that eats weeks.** Not because it's hard to fix, but because the
crash happens nowhere near the cause.

*(The `volatile` matters: without it the compiler may notice `p[900]` is out of bounds
— that's UB — and do something else entirely, exactly like it did with your dangling
pointer in Part 2.)*

---

## Step 6 — References: a second name for the same bytes

C++ adds something Go doesn't have.

```cpp
    int  original = 10;
    int& alias    = original;     // a REFERENCE
    int* pointer  = &original;    // a pointer, for comparison

    Serial.printf("&original = %p\n", (void*)&original);
    Serial.printf("&alias    = %p\n", (void*)&alias);
    Serial.printf("&pointer  = %p\n", (void*)&pointer);
```

**Predict:** how many distinct addresses?

```
&original = 0x3ffb2230
&alias    = 0x3ffb2230      <- IDENTICAL
&pointer  = 0x3ffb2234      <- different: it's a variable of its own
```

`alias` has no address of its own, because **a reference is not an object.** It's a
second *name* for storage that already exists. `pointer`, by contrast, is a real
variable with real bytes holding a real address (Part 1, Step 4).

```cpp
    alias = 20;
    Serial.printf("after alias = 20:  original = %d\n", original);

    *pointer = 30;
    Serial.printf("after *pointer = 30: original = %d\n", original);
```

Both print the updated value. Note the syntax difference: `alias = 20` needs no `*`.
You're just... assigning to `original`, under a different name.

Three rules that follow from "it's a name, not an object":

- A reference **must** be initialised. `int& r;` won't compile — a name for nothing is meaningless.
- A reference **cannot be null**. There's no way to make one.
- A reference **cannot be reseated**. `alias = other;` assigns *to original*; it does not point `alias` somewhere new.

> **When to use which:** reference when the thing must exist. Pointer when "nothing" is
> a legitimate answer, or when you need to change what you're pointing at, or when a C
> API forces you.

---

## Step 7 — Proving that passing copies

Three functions above `setup()`:

```cpp
void byValue(int v)     { Serial.printf("  byValue     &v = %p\n", (void*)&v); }
void byReference(int& v){ Serial.printf("  byReference &v = %p\n", (void*)&v); }
void byPointer(int* v)  { Serial.printf("  byPointer    v = %p\n", (void*)v);  }
```

```cpp
    Serial.printf("&original      = %p\n", (void*)&original);
    byValue(original);
    byReference(original);
    byPointer(&original);
```

```
&original      = 0x3ffb2230
  byValue     &v = 0x3ffb21f0      <- DIFFERENT. A copy, in the callee's frame.
  byReference &v = 0x3ffb2230      <- same bytes. No copy.
  byPointer    v = 0x3ffb2230      <- same bytes. No copy.
```

`byValue` got its own variable in its own stack frame (Part 2). Changing it changes
nothing back home. The other two are working on the original.

For an `int` the copy is 4 bytes and irrelevant. For a 200-byte struct passed in a loop,
that copy is real work and real stack space — which is why you'll see `const Config&`
everywhere in C++ code. It means *"I need to read this and I promise not to change it,
and please don't copy 200 bytes."*

---

## Step 8 — A string is an array with a zero on the end

```cpp
    char word[] = "PIO";

    Serial.printf("sizeof(\"PIO\") = %u\n", sizeof(word));

    for (size_t i = 0; i < sizeof(word); i++) {
        Serial.printf("  word[%u] = %3d  '%c'\n",
                      i, word[i], word[i] ? word[i] : '.');
    }
```

**Predict:** three letters. What's `sizeof`?

```
sizeof("PIO") = 4
  word[0] =  80  'P'
  word[1] =  73  'I'
  word[2] =  79  'O'
  word[3] =   0  '.'      <- the terminator
```

**Four bytes for three letters.** There is no length stored anywhere — the *only* thing
marking the end of a C string is a zero byte. Every string function (`strlen`, `printf`,
`Serial.println`) works by walking forward until it finds one.

So what happens if there isn't one?

```cpp
    char bad[3] = {'a', 'b', 'c'};    // exactly 3 chars, NO room for '\0'
    Serial.println(bad);
```

```
abc±?Vÿ...
```

`println` walked past the end of your array, straight into whatever came next in RAM,
and kept printing until it happened to hit a zero byte. Same class of bug as Step 5 —
the array had no length, so nothing could stop the read.

*(Your exact garbage will differ, and it might even print cleanly if the next byte
happens to be zero. That's what makes it nasty: it can look fine on your bench and fail
on someone else's board.)*

---

## Step 9 — Why embedded code avoids `String`

Arduino's `String` class is friendly. Watch what it costs.

```cpp
    Serial.printf("free heap before: %u\n", ESP.getFreeHeap());

    String s = "start";
    for (int i = 0; i < 20; i++) {
        s += "-more";
    }

    Serial.printf("free heap after:  %u\n", ESP.getFreeHeap());
    Serial.printf("sizeof(String) object: %u\n", sizeof(String));
```

Every `+=` that outgrows the current buffer does: `malloc` a bigger one, copy everything
across, `free` the old one. Twenty appends is up to twenty allocate/free cycles of
*varying sizes* — which is the fragmentation engine from Part 3, Step 6, running in a
loop.

Note `sizeof(String)` is small (~16 bytes). The object is a handle; the characters are
on the heap. That's why a `String` member in a struct looks cheap and isn't.

**The embedded answer:**

```cpp
    char buf[64];
    snprintf(buf, sizeof(buf), "temp=%d hum=%d", 25, 60);
    Serial.println(buf);
```

Fixed 64 bytes, on the stack, allocated once, cannot fragment, cannot leak, cannot fail.
`snprintf` takes the size as a separate argument — Step 4 again — and **will not write
past it.** That's the entire safety mechanism: you told it the length, because the array
couldn't.

Always `sizeof(buf)`, never a hardcoded `64`. Change the array size later and the call
updates itself.

---

## Step 10 — The modern escape hatch

C++ does have arrays that remember their size:

```cpp
#include <array>

    std::array<int, 5> arr = {10, 20, 30, 40, 50};

    Serial.printf("size(): %u\n", arr.size());     // the length travels WITH it
```

`std::array` is exactly as fast and exactly as big as a raw array — zero overhead — but
it doesn't decay, so `sizeof` and `.size()` survive being passed around. Use it where you
can. You still need to understand raw arrays, because every C API, every ESP-IDF
function, and every driver you'll ever touch speaks in `(pointer, length)`.

---

## Checkpoint

1. `int a[5]`. Why is `sizeof(a)` 20 here but 4 inside a function you passed it to?
2. `p` is an `int*` holding `0x1000`. What is `p + 1`? What if `p` were a `char*`?
3. What is `p[3]` *defined* as?
4. Why does every C function that takes an array also take a length?
5. `int& r = x;` — why does `&r` equal `&x`?
6. Why is `sizeof("PIO")` 4?
7. You pass a 200-byte struct by value into a function called every loop. What's the cost?
8. Why can a fixed `char buf[64]` never fragment the heap?

---

**Next:** the ring buffer. A fixed `uint8_t[256]`, a head, a tail — no heap, no
fragmentation, no failure mode. And because it makes *promises*, it gets tests.