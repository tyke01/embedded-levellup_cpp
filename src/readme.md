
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


Perfect. And this lesson is where C++ starts feeling *really* useful for embedded systems.

Up until now, our constructors have always done the same thing:

```cpp
Motor()
{
    speed = 0;
}
```

But that's not how real hardware works.

A motor driver needs to know **which pin** it controls.

An OLED display needs to know **which I²C bus** it's on.

A UART needs to know **which baud rate** to use.

A servo needs to know **which PWM channel** it's attached to.

So today's question is:

> **How do we give an object information when it is born?**

---

# Lesson 8 - Parameterized Constructors

---

# 🎯 Objective

By the end of this lesson you'll understand:

* Why default constructors aren't always enough.
* How to pass values into a constructor.
* Why almost every embedded library uses parameterized constructors.
* How object creation differs from object configuration.

---

# 🔧 Engineering Problem

Let's build a simple motor.

```cpp
struct Motor
{
    int speed;
    int pin;

    Motor()
    {
        speed = 0;
        pin = ???;
    }
};
```

Question:

**What should `pin` be?**

18?

19?

25?

26?

The constructor has no idea.

---

Suppose we create two motors.

```cpp
Motor leftMotor;
Motor rightMotor;
```

The left motor is connected to GPIO 18.

The right motor is connected to GPIO 19.

How can one constructor magically know which pin belongs to which object?

It can't.

---

## The old solution

We manually configure everything.

```cpp
Motor leftMotor;
Motor rightMotor;

void setup()
{
    leftMotor.pin = 18;
    rightMotor.pin = 19;

    leftMotor.speed = 0;
    rightMotor.speed = 0;
}
```

Sound familiar?

It's exactly the same problem constructors solved in the previous lesson.

---

# 💡 Discover

Imagine if we could create the object like this:

```cpp
Motor leftMotor(18);
Motor rightMotor(19);
```

Now each object knows its own pin **immediately**.

No extra setup.

No forgetting.

---

# Building It

How could we write a constructor that accepts a number?

Maybe like a function?

```cpp
Motor(int gpio)
{
}
```

That should look familiar.

Functions can receive parameters.

Why not constructors?

---

## Implementation

```cpp
struct Motor
{
    int speed;
    int pin;

    Motor(int gpio)
    {
        speed = 0;
        pin = gpio;
    }
};
```

Notice:

The constructor now has a parameter.

```cpp
Motor(int gpio)
```

When we create the object:

```cpp
Motor leftMotor(18);
```

The compiler conceptually does:

```text
Allocate memory

↓

Call constructor

gpio = 18

↓

speed = 0
pin = 18

↓

Object ready
```

---

# 🧠 Mental Model

Think of the constructor like filling in a registration form.

Every new motor gets the same questions:

```
What's your GPIO pin?
```

The answers are different.

```
Left Motor → 18

Right Motor → 19
```

The constructor stores those answers inside each object.

---

# 🧪 Experiment

Create this.

```cpp
#include <Arduino.h>

struct Motor
{
    int speed;
    int pin;

    Motor(int gpio)
    {
        speed = 0;
        pin = gpio;
    }
};

Motor leftMotor(18);
Motor rightMotor(19);

void setup()
{
    Serial.begin(115200);

    Serial.printf("Left Pin : %d\n", leftMotor.pin);
    Serial.printf("Right Pin: %d\n", rightMotor.pin);
}

void loop()
{
}
```

---

## Before running...

Predict:

```
leftMotor.pin

rightMotor.pin

leftMotor.speed

rightMotor.speed
```

---

# 🧠 Memory View

```
leftMotor

+----------------+
| speed = 0      |
| pin = 18       |
+----------------+


rightMotor

+----------------+
| speed = 0      |
| pin = 19       |
+----------------+
```

Notice that **the constructor code is still shared**.

The only thing that changes is the value passed into it.

---

# Let's look behind the curtain

When you write

```cpp
Motor leftMotor(18);
```

The compiler behaves *conceptually* like this:

```
Allocate leftMotor

↓

Call constructor

this = &leftMotor

gpio = 18
```

Then inside the constructor:

```cpp
pin = gpio;
```

becomes

```cpp
this->pin = gpio;
```

Now create

```cpp
Motor rightMotor(19);
```

Exactly the same constructor runs.

The only differences are:

```
this = &rightMotor

gpio = 19
```

Everything else is identical.

---

# 🌍 Real World Connection

Think about libraries you've already seen.

For example, an LED driver might look like:

```cpp
Led statusLed(2);
```

A servo might look like:

```cpp
Servo steering(15);
```

A motor driver:

```cpp
Motor leftMotor(18);
```

They all follow the same pattern:

> **Tell the object everything it needs to know at the moment it is created.**

That makes it much harder to misuse.

---

# 🎯 Challenge

Without running the code, answer these:

```cpp
Motor frontLeft(4);
Motor frontRight(5);
Motor rearLeft(18);
Motor rearRight(19);
```

1. How many `pin` variables exist?
2. How many constructor functions exist?
3. How many times is the constructor executed?
4. During the creation of `rearLeft`, what are:

   * `this`
   * `gpio`

---

# ⭐ Bonus Challenge

Extend `Motor` so it also stores a **name**.

For example:

```cpp
Motor leftMotor("Left", 18);
Motor rightMotor("Right", 19);
```

Think about what the constructor would look like before you try to code it.

(Hint: constructors can take **multiple parameters**, just like functions.)

---

# ⚠ Common Beginner Mistakes

### Mistake 1

Thinking this calls the constructor later:

```cpp
leftMotor.Motor(18);
```

It doesn't.

Constructors only run **once**, when the object is created.

---

### Mistake 2

Trying to create an object like this:

```cpp
Motor motor;
```

When you've only defined:

```cpp
Motor(int gpio);
```

Ask yourself: if the constructor requires a GPIO pin, what value should the compiler invent? It can't, so this won't compile.

---

# ✅ Key Takeaways

* Constructors can accept parameters, just like functions.
* Parameterized constructors let each object start with different data.
* The constructor still exists only once in program memory.
* Each object gets its own member variables.
* `this` points to the object being created, while the constructor parameters carry the values you supplied.

---

# 🚀 Preview

After this lesson, you're going to hit a practical issue.

Imagine you have this:

```cpp
Motor leftMotor(18);
```

Now you write a function:

```cpp
void testMotor(Motor motor)
{
    ...
}
```

What actually happens when you pass `leftMotor` into that function?

Does C++ create a new `Motor`?

Does it copy all the data?

Or can we avoid copying altogether?

That naturally leads us to one of the most important features in modern C++ for embedded systems: **references (`&`)**. Once you understand references, you'll know when data is copied, when it isn't, and why passing large objects by reference is such a common pattern in embedded libraries.
