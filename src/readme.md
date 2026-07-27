
---

# Lesson 11 – Classes

Before we start, I want to tell you something that almost every C++ course gets wrong.

Most books begin with:

> "A class is like a blueprint."

Technically true.

Practically useless.

Instead, we're going to start with something you already know.

---

# 🎯 Objective

By the end of this lesson you'll understand:

* Why C++ has both `struct` and `class`.
* The real difference between them.
* Why almost every embedded library uses classes.
* Why classes are about **protecting data**, not just grouping it.

---

# 🔧 Engineering Problem

Let's start with your `Motor`.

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
```

Looks good.

Now imagine another programmer writes this:

```cpp
Motor leftMotor(18, "Left");

leftMotor.speed = 100000;
leftMotor.pin = -57;
leftMotor.name = "";
```

Question:

Should this be allowed?

---

## 🤔 Discover

Nothing in the struct stops them.

Even worse...

They can do this:

```cpp
leftMotor.pin = 9999;
```

Or

```cpp
leftMotor.speed = -500;
```

Or

```cpp
leftMotor.name = "";
```

The object is now in a nonsense state.

The constructor carefully initialized everything...

Then anyone could immediately break it.

---

### Think about a car

Imagine buying a car.

Should anyone be allowed to do this?

```text
car.engineRPM = 500000

car.airbagDeployed = true

car.fuelLevel = -10
```

No.

Cars don't let you reach inside and change everything.

Instead they give you controls.

```text
Accelerator

Brake

Steering Wheel
```

You ask the car to do something.

You don't manipulate its internals directly.

---

# This is the problem classes solve.

Not because `class` is magical.

Because we want to **protect the object**.

---

# First surprise

I want you to see something.

Take your struct.

Change only one word.

```cpp
class Motor
{
    int speed;
    int pin;
    String name;

public:

    Motor(int gpio, String motorName)
    {
        speed = 0;
        pin = gpio;
        name = motorName;
    }
};
```

That's it.

Question.

Will this compile?

```cpp
Motor leftMotor(18, "Left");

leftMotor.speed = 100;
```

---

## Prediction

Yes?

No?

Why?

---

# The Big Difference

Here's the difference.

| `struct`                          | `class`                            |
| --------------------------------- | ---------------------------------- |
| Members are **public** by default | Members are **private** by default |

That's it.

Seriously.

Most beginners expect a huge list of differences.

There isn't one.

Both can have:

* Variables
* Functions
* Constructors
* Destructors
* References
* Templates

The default access level is the main difference.

---

# What does `private` mean?

Imagine this:

```cpp
class Motor
{
    int speed;
};
```

Outside the class:

```cpp
Motor leftMotor;

leftMotor.speed = 100;
```

The compiler says:

> No.

> `speed` is private.

Only the class itself is allowed to touch it.

---

# But wait...

If nobody can touch `speed`...

How do we ever change it?

Good question.

We don't expose the variable.

We expose a function.

```cpp
class Motor
{
private:

    int speed;

public:

    void setSpeed(int newSpeed)
    {
        speed = newSpeed;
    }
};
```

Now people write

```cpp
leftMotor.setSpeed(100);
```

instead of

```cpp
leftMotor.speed = 100;
```

---

# Why is this better?

Because now we can validate the input.

```cpp
void setSpeed(int newSpeed)
{
    if(newSpeed < 0)
        newSpeed = 0;

    if(newSpeed > 255)
        newSpeed = 255;

    speed = newSpeed;
}
```

Now this:

```cpp
leftMotor.setSpeed(1000);
```

becomes

```text
255
```

The object protects itself.

---

# 🧠 Mental Model

Think about a vending machine.

You can't reach inside and move the snacks.

Instead, you press buttons.

```text
Button

↓

Machine decides

↓

Snack comes out
```

A class works the same way.

You ask it to perform actions.

You don't manipulate its internals directly.

---

# 🧪 Experiment

Write this.

```cpp
#include <Arduino.h>

class Motor
{
private:
    int speed;

public:
    Motor()
    {
        speed = 0;
    }

    void setSpeed(int value)
    {
        speed = value;
    }

    int getSpeed()
    {
        return speed;
    }
};

Motor leftMotor;

void setup()
{
    Serial.begin(115200);

    leftMotor.setSpeed(120);

    Serial.println(leftMotor.getSpeed());

    // Uncomment this:
    // leftMotor.speed = 500;
}

void loop()
{
}
```

---

## Prediction

If you uncomment

```cpp
leftMotor.speed = 500;
```

Will it compile?

Why?

---

# 🌍 Real World Connection

Think about the libraries you've used:

```cpp
WiFi.begin(...);
```

You don't do this:

```cpp
WiFi.connected = true;
```

---

Or:

```cpp
Serial.begin(115200);
```

You don't write:

```cpp
Serial.baudRate = 115200;
```

The library exposes **functions**, not its internal variables.

That's exactly what classes are designed for.

---

# 🎯 Challenge

Without compiling, answer these:

```cpp
class Battery
{
private:
    float voltage;

public:
    Battery()
    {
        voltage = 12.6;
    }

    void setVoltage(float v)
    {
        voltage = v;
    }

    float getVoltage()
    {
        return voltage;
    }
};

Battery battery;
```

### Questions

1. Can `battery.voltage = 10.5;` compile?
2. How should another programmer change the voltage?
3. Why is `voltage` private instead of public?
4. Does `Battery` still have a constructor?
5. Does `Battery` still receive a hidden `this` pointer?

---

# ⚠ Common Beginner Mistakes

### Mistake 1

Thinking `class` is a completely different language feature from `struct`.

It isn't.

A class is essentially a struct with a different default access level.

---

### Mistake 2

Making every variable public.

If anyone can freely modify your object's internal state, the object can't protect itself or enforce valid values.

---

### Mistake 3

Thinking `private` means the variable disappears.

It doesn't.

The variable is still inside every object in memory.

Only the compiler enforces who is allowed to access it.

---

# ✅ Key Takeaways

* `struct` and `class` are almost the same.
* The biggest difference is the default access level.
* Classes hide data and expose controlled operations.
* This protects objects from invalid states.
* Professional embedded libraries use classes because they provide safer interfaces.

---

# 🚀 Preview

Today's lesson introduced two new keywords:

```cpp
private:
```

and

```cpp
public:
```

Next lesson, we'll go much deeper into **access modifiers**.

We'll answer questions like:

* Why make a function `private`?
* When should a variable be `public`?
* What should a class expose, and what should it hide?
* How do you design an API that is easy to use but hard to misuse?

That lesson is less about C++ syntax and more about **thinking like a library designer**—which is exactly the mindset you'll need when we start building your own UART, sensor, and robotics libraries.
