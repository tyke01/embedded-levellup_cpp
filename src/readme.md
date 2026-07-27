Perfect. This lesson is one of the most important in C++, especially for embedded systems.

After this lesson, things like this:

```cpp
const String&
const Motor&
const RingBuffer&
```

will finally make sense.

And later, pointers become much easier because references are really just a safer introduction to the same idea.

---

# Lesson 9 - References (`&`)

---

# 🎯 Objective

By the end of this lesson you'll understand:

* What a reference is.
* Why references exist.
* The difference between passing by value and passing by reference.
* Why almost every embedded library uses references.
* Why `const Motor&` is everywhere.

---

# 🔧 Engineering Problem

Let's go back to our `Motor`.

```cpp
struct Motor
{
    int speed;
    int pin;
    String name;

    Motor(int gpio, String motorName)
    {
        speed = 0;
        pin = gpio;
        name = motorName;
    }
};

Motor leftMotor(18, "Left");
```

Now we write a function.

```cpp
void printMotor(Motor motor)
{
    Serial.println(motor.pin);
}
```

Then call

```cpp
printMotor(leftMotor);
```

Simple question.

---

## 🤔 Discover

When the function begins...

How many `Motor` objects exist?

Think before answering.

Do we have

```text
leftMotor
```

only?

Or does the function create another one?

---

Let's investigate.

---

# 🧪 Experiment 1

We'll use memory addresses.

```cpp
#include <Arduino.h>

struct Motor
{
    int speed;
    int pin;
    String name;

    Motor(int gpio, String motorName)
    {
        speed = 0;
        pin = gpio;
        name = motorName;
    }
};

Motor leftMotor(18, "Left");

void printMotor(Motor motor)
{
    Serial.printf("Inside function : %p\n", &motor);
}

void setup()
{
    Serial.begin(115200);

    Serial.printf("Original object : %p\n", &leftMotor);

    printMotor(leftMotor);
}

void loop()
{
}
```

---

## Prediction

Before running...

Question:

Will the two addresses be

the same?

or

different?

Don't guess.

Reason it out.

---

# 🧠 Imagine a photocopier

Suppose you have a blueprint.

```
Original Blueprint
```

Now someone says

> I need to inspect it.

Option 1

Give them the original.

Option 2

Photocopy it.

Which one is safer?

The copy.

---

That's exactly what C++ does by default.

When you write

```cpp
void printMotor(Motor motor)
```

the parameter

```cpp
motor
```

is **a copy**.

Not the original.

---

So memory looks like

```
leftMotor

+----------------+
| speed          |
| pin            |
| name           |
+----------------+


motor

+----------------+
| speed          |
| pin            |
| name           |
+----------------+
```

Two completely separate objects.

---

# Let's prove it

Modify the function.

```cpp
void printMotor(Motor motor)
{
    motor.speed = 999;
}
```

Then

```cpp
printMotor(leftMotor);

Serial.println(leftMotor.speed);
```

Prediction.

Will it print

```text
999
```

or

```text
0
```

?

---

## Think carefully

If `motor` is a copy...

Changing it should not affect

```cpp
leftMotor
```

---

# Why is this bad?

Imagine this struct.

```cpp
struct Robot
{
    Motor motors[4];

    float imu[100];

    float lidar[500];

    RingBuffer telemetry;
};
```

That's a pretty large object.

Now suppose we write

```cpp
void updateRobot(Robot robot)
{
}
```

Every time we call

```cpp
updateRobot(myRobot);
```

the compiler copies

the **entire robot**.

Thousands of bytes.

Just to call one function.

On an ESP32...

That's expensive.

---

# 💡 There has to be a better way

Instead of giving someone a photocopy...

What if we simply gave them the original?

Not a copy.

The actual object.

That's what a reference does.

---

# Meet `&`

Now we write

```cpp
void printMotor(Motor& motor)
{
}
```

Notice only one change.

```cpp
&
```

Question.

What does that mean?

It means

> **motor is another name for an existing object.**

Not a copy.

No new memory.

---

Think of it like a nickname.

Suppose your friend is called

```
Christopher
```

You call him

```
Chris
```

How many people exist?

One.

Two names.

Same person.

That's a reference.

---

Now memory looks like

```
leftMotor

+----------------+
| speed          |
| pin            |
| name           |
+----------------+

motor
   │
   │
   └──────────────► leftMotor
```

No copy.

---

# Experiment 2

```cpp
void printMotor(Motor& motor)
{
    Serial.printf("%p\n", &motor);
}
```

Prediction.

Will the addresses now be

the same

or

different?

---

# Another experiment

```cpp
void printMotor(Motor& motor)
{
    motor.speed = 999;
}
```

Then

```cpp
printMotor(leftMotor);

Serial.println(leftMotor.speed);
```

Prediction.

999?

0?

Why?

---

# 🧠 Mental Model

Passing by value

```
leftMotor

↓

COPY

↓

motor
```

Two objects.

---

Passing by reference

```
leftMotor

▲
│
│
motor
```

One object.

Two names.

---

# 🌍 Real World Connection

Imagine your drone.

```cpp
struct DroneState
{
    IMU imu;
    GPS gps;
    Battery battery;
    Motors motors;
};
```

Suppose this object is

4 KB.

Passing by value

```cpp
void update(DroneState drone)
```

copies

4 KB

every function call.

Passing by reference

```cpp
void update(DroneState& drone)
```

copies

nothing.

Just another name.

Huge performance improvement.

---

# 🎯 Challenge

Without compiling, answer these.

```cpp
Motor leftMotor(18, "Left");

void stopMotor(Motor& motor)
{
    motor.speed = 0;
}

void setup()
{
    leftMotor.speed = 120;

    stopMotor(leftMotor);
}
```

1. How many `Motor` objects exist after `stopMotor(leftMotor)` is called?
2. Is a new `Motor` created?
3. What is `leftMotor.speed` after the function returns?
4. If you printed `&leftMotor` and `&motor` inside `stopMotor`, would the addresses match?

---

# ⚠ Common Beginner Mistakes

### Mistake 1

Thinking `&` always means "address of."

You already know this usage:

```cpp
&leftMotor
```

That means:

> Give me the address.

But here:

```cpp
Motor& motor
```

the `&` is part of the **type declaration**.

It means:

> This variable is a reference.

Same symbol.

Different meaning depending on the context.

We'll explore why C++ reused the same symbol in a later lesson.

---

### Mistake 2

Thinking a reference creates another object.

It doesn't.

It creates another **name** for the same object.

---

# ✅ Key Takeaways

* Passing by value creates a copy.
* Passing by reference creates no copy.
* A reference is another name for an existing object.
* References improve performance for large objects.
* Modifying a reference modifies the original object.

---

# 🚀 Preview

There is still one danger with references.

Suppose you write:

```cpp
void printMotor(Motor& motor)
{
    Serial.println(motor.pin);
}
```

This function only wants to **read** the motor.

But because it's a non-const reference, it could accidentally do this:

```cpp
motor.speed = 999;
```

How can we tell the compiler:

> "I want the efficiency of a reference, but I promise not to modify the object."

That leads us naturally to one of the most common patterns in modern C++:

```cpp
const Motor& motor
```

Once you understand that, you'll finally know why nearly every professional embedded API uses `const` references.
