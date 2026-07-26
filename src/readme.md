
# Lesson 7 - Constructors

---

# 🎯 Objective

By the end of this lesson you will understand:

* What a constructor is.
* Why constructors exist.
* When they are automatically called.
* How they initialize an object.
* Why embedded libraries use constructors everywhere.

---

# 🔧 Engineering Problem

Let's go back to our ring buffer.

```cpp
struct RingBuffer
{
    uint8_t data[8];
    uint8_t head;
    uint8_t tail;
};

RingBuffer rxBuf;
```

Question:

**When `rxBuf` is created...**

What are

```cpp
head
```

and

```cpp
tail
```

?

---

## Think first.

Don't answer from experience.

Imagine you're the compiler.

Memory is allocated.

```text
+----------------------+
| data                 |
|                      |
| head                 |
| tail                 |
+----------------------+
```

Who put zeros there?

---

## Let's experiment

Create this program.

```cpp
#include <Arduino.h>

struct RingBuffer
{
    uint8_t data[8];
    uint8_t head;
    uint8_t tail;
};

RingBuffer rx;

void setup()
{
    Serial.begin(115200);

    Serial.printf("head = %d\n", rx.head);
    Serial.printf("tail = %d\n", rx.tail);
}

void loop()
{
}
```

### Prediction

Before running...

Write down what you think happens.

Do **not** rely on luck.

---

# 🤔 Why this is a problem

Suppose the values happen to be

```text
head = 146

tail = 88
```

Would your ring buffer work?

No.

The very first

```cpp
push()
```

would do

```cpp
data[146] = value;
```

Disaster.

---

So what do we normally do?

We manually initialise everything.

```cpp
RingBuffer rx;

void setup()
{
    rx.head = 0;
    rx.tail = 0;
}
```

Works.

Now create another.

```cpp
RingBuffer tx;

void setup()
{
    rx.head = 0;
    rx.tail = 0;

    tx.head = 0;
    tx.tail = 0;
}
```

Now ten buffers.

```cpp
imu.head = 0;
imu.tail = 0;

gps.head = 0;
gps.tail = 0;

can.head = 0;
can.tail = 0;

...
```

Notice what's happening?

We're repeating ourselves.

Even worse...

What if we forget one?

---

# 💡 Imagine buying a car

Suppose every time you bought a car you had to remember to do this:

```text
Install engine

Install steering wheel

Install seats

Install brakes
```

That would be terrible.

Instead...

The factory does it **before you receive the car.**

You simply get in and drive.

Wouldn't it be nice if a `RingBuffer` could do the same?

---

# 🏗 Discover

Imagine we could somehow tell the struct:

> "Whenever someone creates one of you...

> automatically set

```cpp
head = 0;
tail = 0;
```

before anyone uses it."

That's exactly the problem constructors solve.

---

# ✨ The Constructor

Here's one.

```cpp
struct RingBuffer
{
    uint8_t data[8];
    uint8_t head;
    uint8_t tail;

    RingBuffer()
    {
        head = 0;
        tail = 0;
    }
};
```

Notice something.

There is

* no return type

Not even

```cpp
void
```

Also...

Its name is exactly the same as the struct.

```cpp
RingBuffer()
```

That is the rule.

---

# 🤔 What happens now?

Suppose we write

```cpp
RingBuffer rx;
```

Question.

Do we call

```cpp
rx.RingBuffer();
```

?

No.

We never call it ourselves.

The compiler does.

Conceptually it behaves like this:

```text
Allocate memory

↓

Call constructor

↓

Object is ready
```

---

# 🧠 Mental Model

Think of a constructor as

> **the birth of an object.**

Before

```cpp
RingBuffer rx;
```

there is no object.

After that line

```text
Memory allocated

↓

Constructor runs

↓

Object is alive
```

Every object is born exactly once.

And every birth calls the constructor.

---

# 🧪 Experiment

```cpp
struct RingBuffer
{
    uint8_t head;
    uint8_t tail;

    RingBuffer()
    {
        Serial.println("Constructor called!");

        head = 0;
        tail = 0;
    }
};

RingBuffer rx;
RingBuffer tx;
RingBuffer gps;

void setup()
{
    Serial.begin(115200);
}
```

Don't run it yet.

### Prediction

How many times will

```text
Constructor called!
```

be printed?

---

# 🧠 Memory View

Suppose we write

```cpp
RingBuffer rx;
```

Conceptually

```text
Step 1

Allocate memory

+----------------+
| head           |
| tail           |
+----------------+

Step 2

Call constructor

head = 0
tail = 0

Step 3

Object ready
```

---

# ⚠ Common Beginner Mistakes

### Mistake 1

Thinking the constructor is a normal function.

It isn't.

You never call it directly.

---

### Mistake 2

Giving it a return type.

Wrong

```cpp
void RingBuffer()
{
}
```

Correct

```cpp
RingBuffer()
{
}
```

---

### Mistake 3

Thinking constructors live inside the object.

Remember yesterday?

There is still only **one copy** of the constructor code.

It also receives the hidden

```cpp
this
```

pointer.

Inside

```cpp
RingBuffer()
{
    head = 0;
}
```

the compiler actually sees something like

```cpp
this->head = 0;
```

Exactly like `push()`.

---

# 🌍 Real World Connection

Almost every embedded library you've used relies on constructors.

For example, when you write something like:

```cpp
SomeSensor sensor;
```

or

```cpp
SomeDisplay display;
```

the constructor is often setting up the object's internal state so it's safe to use later. It may initialise counters, configure default settings, or remember which pins or peripherals belong to that instance. The actual hardware setup is often done later with a `begin()` function, but the object itself starts life in a valid state because of its constructor.

---

# 🎯 Challenge

Before our next lesson, I want you to answer these questions **without running the code**.

```cpp
RingBuffer rx;
RingBuffer tx;
RingBuffer imu;
```

1. How many `head` variables exist?

2. How many constructors exist in Flash?

3. How many times will the constructor execute?

4. During the creation of `tx`, what does `this` point to?

---

# ✅ Key Takeaways

* A constructor solves the problem of object initialization.
* A constructor has the same name as the struct/class and **no return type**.
* The compiler calls the constructor automatically when an object is created.
* Each object has its own data, but all objects share the same constructor code.
* Constructors also receive the hidden `this` pointer.

---

# 🚀 Preview

Our first constructor always sets `head` and `tail` to zero.

But what if we wanted to create a ring buffer with a **name**, or a motor with a **default speed**, or an LED that already knows which **GPIO pin** it controls?

That leads to **parameterized constructors**, where we can pass information to an object at the moment it's created. That's the next natural step, and it's where embedded libraries start to become really elegant.
